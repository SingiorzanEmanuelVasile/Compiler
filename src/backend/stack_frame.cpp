#include "stack_frame.h"
#include <stdexcept>

namespace compiler {
    StackFrameLayout computeStackFrameLayout(const MachineFunction& function) {
        StackFrameLayout layout{};

        layout.offsets.reserve(function.virtualRegisters.size() + function.frameSlots.size());
        std::uint32_t size = 0;

        for (std::size_t i = 0; i < function.virtualRegisters.size(); i++) {
            size += 8;
            if (size > INT32_MAX) {
                throw std::overflow_error("stack frame is too large");
            }
            layout.offsets.push_back(size);
        }

        for (auto slot : function.frameSlots) {
            size += slot.size;

            std::size_t remainder = size % slot.alignment;
            if (remainder != 0) {
                size += slot.alignment - remainder;
            }

            if (size > INT32_MAX) {
                throw std::overflow_error("stack frame is too large");
            }
            layout.offsets.push_back(size);
        }

        std::size_t remainder = size % 16;
        if (remainder != 0) {
            size += 16 - remainder;
        }

        if (size > INT32_MAX) {
            throw std::overflow_error("stack frame is too large");
        }

        layout.frameSize = size;

        return layout;
    }
}