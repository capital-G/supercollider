#pragma once
#include <iostream>
#include <thread>

#include "SC_Bridge.h"
#include "VMGlobals.h"
#include "boost/interprocess/shared_memory_object.hpp"

class SC_BridgeLang {
public:
    static void Init();

    SC_BridgeLang(VMGlobals* vmGlobals, PyrObject* bridgeObj): g(vmGlobals), mBridgeObj(bridgeObj) {}

    int startThread();
    int stopThread();

    std::atomic<bool> mBridgeActive;

protected:
    VMGlobals* g;
    SC_Bridge* mBridge;
    boost::interprocess::mapped_region* mRegion;
    PyrObject* mBridgeObj;
    std::thread mBridgeThread;
    boost::interprocess::shared_memory_object mBridgeShm;

    int watchForCalls();
};
