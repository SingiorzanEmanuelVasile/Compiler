#ifndef COMPILER_CFG_H
#define COMPILER_CFG_H

#include "ir.h"
#include <vector>
#include <optional>

namespace compiler {
    struct CFG {
        std::vector<std::vector<BlockId>> predecessors;
        std::vector<std::vector<BlockId>> successors;
    };

    CFG buildCFG(const FunctionIR& function);

    void removeUnreachableBlocks(FunctionIR& function);
}

#endif //COMPILER_CFG_H