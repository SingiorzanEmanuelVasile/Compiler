#ifndef COMPILER_MIR_LOWERING_H
#define COMPILER_MIR_LOWERING_H

#include "ir.h"
#include "mir.h"

#include <optional>
#include <vector>

namespace compiler {

    class MIRLowering {
    public:
        MachineFunction lowerFunction(const FunctionIR& function);
        MachineModule lowerModule(const ModuleIR& module);

    private:
        MachineFunction function_;
        std::vector<VirtualRegisterId> valueRegisters_;
        std::vector<MachineBlockId> blockMapping_;
        std::vector<FrameSlotId> slotMapping_;
    };

}

#endif // COMPILER_MIR_LOWERING_H