#ifndef COMPILER_DOMINATORS_H
#define COMPILER_DOMINATORS_H

#include <optional>
#include <vector>
#include "cfg.h"

namespace compiler {
    struct DominatorInfo {
        std::vector<std::optional<BlockId>> immediateDominators;
        std::vector<std::vector<BlockId>> children;
        std::vector<std::vector<BlockId>> dominanceFrontiers;
    };

    DominatorInfo buildDominators(const FunctionIR& function, const CFG& cfg);
}

#endif //COMPILER_DOMINATORS_H