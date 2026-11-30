#pragma once
#include "boost/atomic/atomic.hpp"
#include "boost/atomic/atomic_flag.hpp"
#include "boost/atomic/ipc_atomic.hpp"
#include "boost/atomic/ipc_atomic_flag.hpp"

constexpr const char* SHM_BRIDGE_NAME = "scbridge";

enum BrigdeState {
    BRIDGE_UNINITIALIZED = 0,
    BRIDGE_IDLE = 1, // sclang can consume calls
    BRIDGE_REQUEST_READY = 2, // scsynth wrote, waiting for sclang
    BRIDGE_RESPONSE_READY = 3, // sclang wrote, waiting for scsynth
    BRIDGE_SHUTDOWN = 4, // sclang shut down
};

enum ReturnType {
    RETURN_NONE = 0, // does nothing
    RETURN_FLOATS = 1, // used as value within the synth
    RETURN_STRING = 2, // trigger a synthdef - but how to pass args :?
};

constexpr size_t MAX_NUM_VALUES = 64;
constexpr size_t MAX_NUM_RETURN_ARGS = 64;

struct SC_Bridge {
    boost::ipc_atomic<BrigdeState> state { BRIDGE_UNINITIALIZED };
    boost::ipc_atomic_flag lock = BOOST_ATOMIC_FLAG_INIT;

    int32_t functionId;
    int32_t counter;
    int32_t sampleOffset;
    uint32_t numValues;
    float values[MAX_NUM_VALUES];

    ReturnType returnType;
    int numReturnValues;
    float returnValues[MAX_NUM_RETURN_ARGS];
};
