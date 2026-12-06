#ifndef COMPILER_MIR_BUILDER_H
#define COMPILER_MIR_BUILDER_H

#include "mir.h"

#include <optional>

namespace compiler{
    class MIRBuilder {
    public:
        MIRBuilder(MachineFunction& function)
            :function_(function)
        {}

        VirtualRegisterId createVirtualRegister(RegisterClass regClass);
        MachineBlockId createBlock();

        void setCurrentBlock(MachineBlockId blockId);

        FrameSlotId createFrameSlot(uint32_t size, uint32_t alignment);

        void emitCopy(VirtualRegisterId destination, VirtualRegisterId source);
        void emitStore64(FrameSlotId destination, VirtualRegisterId source);
        void emitMov64ri(VirtualRegisterId destination, std::int64_t immediate);

        void emitLea64(VirtualRegisterId destination, FrameSlotId slotId);
        void emitElementAddress64(VirtualRegisterId destination, VirtualRegisterId base, VirtualRegisterId index, std::uint32_t size);
        void emitLoadIndirect64(VirtualRegisterId destination, VirtualRegisterId address);
        void emitStoreIndirect64(VirtualRegisterId address, VirtualRegisterId source);

        void emitAdd64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitSub64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitMul64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitDiv64rr(VirtualRegisterId destination, VirtualRegisterId source);

        void emitRem64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitNeg64r(VirtualRegisterId destination);
        void emitLogicalNot64(VirtualRegisterId destination, VirtualRegisterId source);

        void emitAnd64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitOr64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitXor64rr(VirtualRegisterId destination, VirtualRegisterId source);

        void emitNot64r(VirtualRegisterId destination);

        void emitShl64rr(VirtualRegisterId destination, VirtualRegisterId source);
        void emitSar64rr(VirtualRegisterId destination, VirtualRegisterId source);

        void emitCmpEq64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs);
        void emitCmpNe64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs);
        void emitCmpLt64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs);
        void emitCmpLe64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs);
        void emitCmpGt64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs);
        void emitCmpGe64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs);

        void emitParameter(VirtualRegisterId destination, uint32_t index);
        void emitCall(std::optional<VirtualRegisterId> destination, MachineFunctionId callee, std::vector<VirtualRegisterId>& arguments);
        void emitLoad64(VirtualRegisterId destination, FrameSlotId source);
        void emitReturn(std::optional<VirtualRegisterId> value);

        void emitJump(MachineBlockId target);
;       void emitBranch(VirtualRegisterId condition, MachineBlockId trueBlock, MachineBlockId falseBlock);

    private:
        MachineFunction& function_;

        std::optional<MachineBlockId> currentBlockId_;
    };

}

#endif //COMPILER_MIR_BUILDER_H