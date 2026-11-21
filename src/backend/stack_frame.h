#ifndef COMPILER_STACK_FRAME_H
#define COMPILER_STACK_FRAME_H

#include "../mir/mir.h"

#include <vector>
#include <cstdint>

namespace compiler {
    struct StackFrameLayout {
        std::vector<std::uint32_t> offsets;
        uint32_t frameSize{};
    };

    StackFrameLayout computeStackFrameLayout(const MachineFunction& function);
}

#endif //COMPILER_STACK_FRAME_H