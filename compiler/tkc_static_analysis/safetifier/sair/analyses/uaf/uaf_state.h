#pragma once
#include "safetifier/state/memory_state.h"
#include "safetifier/sair/cfg/engine/edge.hxx"

enum class UAFResult {
    SAFE,
    USE_AFTER_FREE,
    DOUBLE_FREE,
    POSSIBLE_UAF,
    UNKNOWN
};


struct FreeInfo {
    cfg::blockId block;
};

struct UAFDiagnostic {
    UAFResult result;

    VariableId pointer;
    AllocationId allocation;

    cfg::blockId block;
};

enum class uaf_results {
    HAVE_UAFS,
    HAVE_UNKOWNS,
    HAVE_UAFS_AND_UNKOWNS,
    ALL_SAFES
};

