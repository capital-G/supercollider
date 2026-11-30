#include "SC_BridgeLang.h"
#include "../../common/SC_Bridge.h"
#include "SC_LanguageClient.h"

#include <iostream>
#include <thread>

#include "GC.h"
#include "PyrInterpreter.h"
#include "PyrObject.h"
#include "PyrPrimitive.h"
#include "PyrSched.h"
#include "PyrSymbolTable.h"
#include "boost/interprocess/mapped_region.hpp"
#include "boost/interprocess/shared_memory_object.hpp"

// this needs to be bound to ports in case there are multiple servers

namespace {
SC_BridgeLang* gScBridgeLang = nullptr;
}


int SC_BridgeLang::startThread() {
    std::cout << "Starting bridge" << std::endl;
    mBridgeThread = std::thread(&SC_BridgeLang::watchForCalls, this);
    return errNone;
}

int SC_BridgeLang::stopThread() {
    std::cout << "Shutting down bridge" << std::endl;
    mBridgeActive.store(false);

    if (mBridge != nullptr) {
        mBridge->state.store(BRIDGE_SHUTDOWN);
        mBridge->state.notify_all();
    }

    if (mBridgeThread.joinable()) {
        std::cout << "Closing bridge thread" << std::endl;
        mBridgeThread.join();
    }
    return errNone;
}

int SC_BridgeLang::watchForCalls() {
    using namespace boost::interprocess;
    std::cout << "Start watching out" << std::endl;

    mBridgeActive.store(true);

    mBridgeShm = shared_memory_object(open_or_create, SHM_BRIDGE_NAME, read_write);
    mBridgeShm.truncate(sizeof(SC_Bridge));

    mRegion = new boost::interprocess::mapped_region(mBridgeShm, read_write);
    if (mRegion->get_size() < sizeof(SC_Bridge)) {
        std::cerr << "Could not get access to SC Bridge" << std::endl;
        return errCantCallOS;
    }

    mBridge = new (mRegion->get_address()) SC_Bridge {};
    mBridge->state = BRIDGE_IDLE;

    // atomics go brrrrr
    while (mBridgeActive.load()) {
        auto bridgeState = mBridge->state.load();

        if (bridgeState == BRIDGE_SHUTDOWN || !mBridgeActive.load()) {
            break;
        }

        if (bridgeState != BRIDGE_REQUEST_READY) {
            auto foo = mBridge->state.wait(bridgeState);
            continue;
        }

        // we run in the scsynth rt thread here - be responsbile ;)
        {
            gLangMutex.lock();
            g->gc->Pause();

            // simply to avoid really nasty stuff in the RT thread
            g->canCallOS = false;

            // prepare payload
            ++g->sp;
            SetObject(g->sp, mBridgeObj);
            ++g->sp;
            SetInt(g->sp, mBridge->functionId);

            for (int i = 0; i < mBridge->numValues; i++) {
                ++g->sp;
                SetFloat(g->sp, mBridge->values[i]);
            }

            runInterpreter(g, getsym("prCallFunc"), 2 + mBridge->numValues);

            float result;
            auto err = slotFloatVal(&g->result, &result);
            if (err == 0) {
                mBridge->returnValues[0] = result;
                mBridge->numReturnValues = 1;
                mBridge->returnType = RETURN_FLOATS;
            } else {
                mBridge->numReturnValues = 0;
                mBridge->returnType = RETURN_NONE;
            }

            g->canCallOS = true;

            mBridge->state.store(BRIDGE_RESPONSE_READY);
            mBridge->state.notify_one();

            g->gc->Resume();
            gLangMutex.unlock();
        }
    }

    mBridge = nullptr;
    shared_memory_object::remove(SHM_BRIDGE_NAME);

    return errNone;
}


static int prBridgeStart(VMGlobals* g, int numArgsPushed) {
    PyrSlot* bridgeObj = g->sp;

    if (gScBridgeLang != nullptr) {
        return errBadPrimitive;
    }

    gScBridgeLang = new SC_BridgeLang(g, slotRawObject(bridgeObj));
    auto error = gScBridgeLang->startThread();

    return error;
}

static int prShutdownBridge(VMGlobals* g, int numArgsPushed) {
    if (gScBridgeLang == nullptr) {
        return errBadPrimitive;
    }

    gScBridgeLang->stopThread();
    delete gScBridgeLang;
    gScBridgeLang = nullptr;

    return errNone;
}


void initBridgePrimitives() {
    int base, index = 0;
    base = nextPrimitiveIndex();

    definePrimitive(base, index++, "_BridgeStart", prBridgeStart, 1, 0);
    definePrimitive(base, index++, "_BridgeShutdown", prShutdownBridge, 1, 0);
}
