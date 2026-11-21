#ifndef COMPILER_IR_BUILDER_H
#define COMPILER_IR_BUILDER_H

#include "ir.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace compiler {
    class IRBuilder {
    public:
        IRBuilder(FunctionIR& function)
            : function_(function)
        {}

        ValueId createParameter(TypeIR type);
        LocalSlotId createLocalSlot(TypeIR type);
        BlockId createBlock();

        void setCurrentBlockId(BlockId blockId);
        void clearCurrentBlock();

        bool hasCurrentBlock() const;
        BlockId getCurrentBlock() const;
        bool currentBlockHasExit() const;

        ValueId emitConstI64(std::int64_t value);
        ValueId emitConstBool(bool value);
        ValueId emitLoad(LocalSlotId slotId);
        void emitStore(LocalSlotId slotId, ValueId valueId);

        ValueId emitUnary(UnaryOpIR operation, ValueId operandId);
        ValueId emitBinary(BinaryOpIR operation, ValueId leftId, ValueId rightId);
        std::optional<ValueId> emitCall(FunctionId functionId, std::vector<ValueId> argumentIds, TypeIR returnType);

        void emitReturn(std::optional<ValueId> valueId);
        void emitJump(BlockId targetBlock);
        void emitBranch(ValueId conditionId, BlockId trueBlockId, BlockId falseBlockId);
    private:
        ValueId createValue(TypeIR type);

        BasicBlock& currentBasicBlock();

        FunctionIR& function_;
        std::optional<BlockId> currentBlockId_;
    };
}

#endif //COMPILER_IR_BUILDER_H