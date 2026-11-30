#include <iostream>

#include "SC_Bridge.h"
#include "SC_InterfaceTable.h"
#include "SC_PlugIn.hpp"
#include "boost/interprocess/mapped_region.hpp"
#include "boost/interprocess/shared_memory_object.hpp"

static InterfaceTable* ft;

namespace {
std::unique_ptr<boost::interprocess::mapped_region> gRegion;
SC_Bridge* gBridge = nullptr;
}

class SC_BridgeSynth : public SCUnit {
public:
    SC_BridgeSynth() {
        mNumParams = in0(2);
        set_calc_function<SC_BridgeSynth, &SC_BridgeSynth::next>();
    }

private:
    void next(int numSamples) {
        for (int i = 0; i < numSamples; ++i) {
            if (in(1)[i] > 0.0f) {
                callSclang(static_cast<int>(in0(0)), i);
            }
            out(0)[i] = mLastValue;
        }
    }

    void callSclang(int funcNum, int sample) {
        gBridge->functionId = funcNum;
        gBridge->numValues = mNumParams;

        for (int i = 0; i < mNumParams; ++i) {
            gBridge->values[i] = mInBuf[i + 3][sample];
        }

        gBridge->state.store(BRIDGE_REQUEST_READY);
        gBridge->state.notify_one();

        auto _ = gBridge->state.wait(BRIDGE_REQUEST_READY);
        gBridge->state.store(BRIDGE_IDLE);

        if (gBridge->returnType == RETURN_FLOATS) {
            mLastValue = gBridge->returnValues[0];
        };
    }

    int mNumParams = 0;
    float mLastValue = 0.0f;
};

bool setupShm() {
    using namespace boost::interprocess;

    try {
        shared_memory_object bridgeShm(open_only, SHM_BRIDGE_NAME, read_write);
        auto region = std::make_unique<mapped_region>(bridgeShm, read_write);

        if (region->get_size() < sizeof(SC_Bridge)) {
            std::cerr << "Synth: Could not get access to SC Bridge" << std::endl;
            return false;
        }

        gRegion = std::move(region);

        gBridge = static_cast<SC_Bridge*>(gRegion->get_address());
        return true;
    } catch (const interprocess_exception& e) {
        std::cerr << e.what() << std::endl;
        return false;
    }
}

PluginLoad(SCBridgeUGen) {
    ft = inTable;
    setupShm();

    registerUnit<SC_BridgeSynth>(ft, "Bridge", false);
}