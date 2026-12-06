#include "ir_builder.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace compiler {
    ValueId IRBuilder::createValue(TypeIR type) {
        if (type == TypeIR::Void) {
            throw std::logic_error("void cannot have a ValueId");
        }
        if (type == TypeIR::Array) {
            throw std::logic_error("array cannot have a ValueId");
        }

        if (function_.valueInformation.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::overflow_error("too many IR values");
        }

        ValueId valueId{static_cast<std::uint32_t>(function_.valueInformation.size())};
        function_.valueInformation.push_back(ValueInfo{type});

        return valueId;
    }

    ValueId IRBuilder::createParameter(TypeIR type) {
        ValueId valueId = createValue(type);

        function_.parameters.push_back(ParameterIR{valueId});

        return valueId;
    }

    LocalSlotId IRBuilder::createLocalSlot(TypeIR type, std::uint32_t size, std::uint32_t alignment) {
        if (type == TypeIR::Void) {
            throw std::logic_error("void cannot be stored in a local slot");
        }

        if (size == 0) {
            throw std::logic_error("local slot size must be greater than zero");
        }

        if (alignment == 0) {
            throw std::logic_error("local slot alignment must be greater than zero");
        }

        if (function_.localSlots.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::overflow_error("too many local slots");
        }

        LocalSlotId slotId{static_cast<std::uint32_t>(function_.localSlots.size())};
        function_.localSlots.push_back(LocalSlot{slotId, type, size, alignment});

        return slotId;
    }

    BlockId IRBuilder::createBlock() {
        if (function_.blocks.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::overflow_error("too many basic blocks");
        }

        BlockId blockId{static_cast<std::uint32_t>(function_.blocks.size())};

        function_.blocks.push_back(BasicBlock{blockId, {}, std::nullopt});

        return blockId;
    }

    void IRBuilder::setCurrentBlockId(BlockId blockId) {
        if (blockId.id >= function_.blocks.size()) {
            throw std::out_of_range("Block doesn't exist");
        }

        currentBlockId_ = blockId;
    }

    void IRBuilder::clearCurrentBlock() {
        currentBlockId_ = std::nullopt;
    }

    bool IRBuilder::hasCurrentBlock() const {
        return currentBlockId_.has_value();
    }

    BlockId IRBuilder::getCurrentBlock() const {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("IRBuilder has no current block");
        }

        return *currentBlockId_;
    }

    BasicBlock& IRBuilder::currentBasicBlock() {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("IRBuilder has no current block");
        }

        return function_.blocks.at(currentBlockId_->id);
    }

    bool IRBuilder::currentBlockHasExit() const {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("IRBuilder has no current block");
        }

        return function_.blocks.at(currentBlockId_->id).exit.has_value();
    }

    ValueId IRBuilder::emitConstI64(std::int64_t value) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        ValueId resultId = createValue(TypeIR::I64);

        currentBasicBlock().instructions.push_back(ConstI64Instruction{resultId, value});

        return resultId;
    }

    ValueId IRBuilder::emitConstBool(bool value) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        ValueId resultId = createValue(TypeIR::Bool);

        currentBasicBlock().instructions.push_back(ConstBoolInstruction{resultId, value});

        return resultId;
    }

    ValueId IRBuilder::emitLoad(LocalSlotId slotId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR slotType = function_.localSlots.at(slotId.id).type;

        ValueId resultId = createValue(slotType);

        currentBasicBlock().instructions.push_back(LoadInstruction{resultId, slotId});

        return resultId;
    }

    void IRBuilder::emitStore(LocalSlotId slotId, ValueId valueId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR slotType = function_.localSlots.at(slotId.id).type;
        TypeIR valueType = function_.valueInformation.at(valueId.id).type;

        if (slotType != valueType) {
            throw std::logic_error("store type mismatch");
        }

        currentBasicBlock().instructions.push_back(StoreInstruction{slotId, valueId});
    }

    ValueId IRBuilder::emitAddressOf(LocalSlotId slotId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        ValueId resultId = createValue(TypeIR::Pointer);
        currentBasicBlock().instructions.push_back(AddressOfInstruction{resultId, slotId});

        return resultId;
    }

    ValueId IRBuilder::emitLoadIndirect(ValueId addressId, TypeIR type) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR addressType = function_.valueInformation.at(addressId.id).type;
        if (addressType != TypeIR::Pointer) {
            throw std::logic_error("indirect load requires pointer");
        }
        if (type == TypeIR::Void) {
            throw std::logic_error("cannot load void");
        }

        ValueId resultId = createValue(type);
        currentBasicBlock().instructions.push_back(LoadIndirectInstruction{resultId, addressId});

        return resultId;
    }

    void IRBuilder::emitStoreIndirect(ValueId addressId, ValueId valueId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR addressType = function_.valueInformation.at(addressId.id).type;
        if (addressType != TypeIR::Pointer) {
            throw std::logic_error("indirect store requires pointer");
        }

        TypeIR valueType = function_.valueInformation.at(valueId.id).type;
        if (valueType == TypeIR::Void) {
            throw std::logic_error("cannot store void");
        }

        currentBasicBlock().instructions.push_back(StoreIndirectInstruction{addressId, valueId});
    }

    ValueId IRBuilder::emitElementAddress(ValueId baseAddressId, ValueId indexId, std::uint32_t elementSize) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR baseType = function_.valueInformation.at(baseAddressId.id).type;
        TypeIR indexType = function_.valueInformation.at(indexId.id).type;
        if (baseType != TypeIR::Pointer) {
            throw std::logic_error("element address requires a pointer");
        }
        if (indexType != TypeIR::I64) {
            throw std::logic_error("element index must be i64");
        }
        if (elementSize == 0) {
            throw std::logic_error("element size must be greater than zero");
        }

        ValueId resultId = createValue(TypeIR::Pointer);
        currentBasicBlock().instructions.push_back(ElementAddressInstruction{resultId, baseAddressId, indexId, elementSize});

        return resultId;
    }

    ValueId IRBuilder::emitUnary(UnaryOpIR operation, ValueId operandId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR operandType = function_.valueInformation.at(operandId.id).type;

        TypeIR resultType;

        switch (operation) {
            case UnaryOpIR::Negate: {
                if (operandType != TypeIR::I64) {
                    throw std::logic_error("negate requires an i64 operand");
                }

                resultType = TypeIR::I64;
                break;
            }

            case UnaryOpIR::LogicalNot: {
                if (operandType != TypeIR::Bool) {
                    throw std::logic_error("logical not requires a bool operand");
                }

                resultType = TypeIR::Bool;
                break;
            }

            case UnaryOpIR::BitwiseNot: {
                if (operandType != TypeIR::I64) {
                    throw std::logic_error("bitwise not requires an i64 operand");
                }

                resultType = TypeIR::I64;
                break;
            }

            default:
                throw std::logic_error("invalid unary operation");
        }

        ValueId resultId = createValue(resultType);

        currentBasicBlock().instructions.push_back(UnaryOperation{operation, resultId, operandId});

        return resultId;
    }

    ValueId IRBuilder::emitBinary(BinaryOpIR operation, ValueId leftId, ValueId rightId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        TypeIR leftType = function_.valueInformation.at(leftId.id).type;

        TypeIR rightType = function_.valueInformation.at(rightId.id).type;

        TypeIR resultType;

        switch (operation) {
            case BinaryOpIR::Add:
            case BinaryOpIR::Substract:
            case BinaryOpIR::Multiply:
            case BinaryOpIR::Divide:
            case BinaryOpIR::Remainder:
            case BinaryOpIR::BitwiseAnd:
            case BinaryOpIR::BitwiseOr:
            case BinaryOpIR::BitwiseXor:
            case BinaryOpIR::ShiftLeft:
            case BinaryOpIR::ShiftRight:
                if (leftType != TypeIR::I64 || rightType != TypeIR::I64) {
                    throw std::logic_error("arithmetic operation requires i64 operands");
                }

                resultType = TypeIR::I64;
                break;

            case BinaryOpIR::Equal:
            case BinaryOpIR::NotEqual:
                if (leftType != rightType) {
                    throw std::logic_error("equality operation requires operands of the same type");
                }

                if (leftType != TypeIR::I64 && leftType != TypeIR::Bool && leftType != TypeIR::Pointer) {
                    throw std::logic_error("type cannot be compared for equality");
                }

                resultType = TypeIR::Bool;
                break;

            case BinaryOpIR::Less:
            case BinaryOpIR::LessEqual:
            case BinaryOpIR::Greater:
            case BinaryOpIR::GreaterEqual:
                if (leftType != TypeIR::I64 || rightType != TypeIR::I64) {
                    throw std::logic_error("comparison requires i64 operands");
                }

                resultType = TypeIR::Bool;
                break;

            default:
                throw std::logic_error("invalid binary operation");
        }

        ValueId resultId = createValue(resultType);

        currentBasicBlock().instructions.push_back(BinaryOperation{operation, resultId, leftId, rightId});

        return resultId;
    }

    std::optional<ValueId> IRBuilder::emitCall(FunctionId functionId, std::vector<ValueId> argumentIds, TypeIR returnType) {
        if (currentBlockHasExit()) {
            throw std::logic_error("cannot emit instruction after block exit");
        }

        // Validate that every argument refers to an existing IR value.
        for (ValueId argumentId : argumentIds) {
            function_.valueInformation.at(argumentId.id);
        }

        if (returnType == TypeIR::Void) {
            currentBasicBlock().instructions.push_back(CallInstruction{std::nullopt, functionId, std::move(argumentIds)});

            return std::nullopt;
        }

        ValueId resultId = createValue(returnType);

        currentBasicBlock().instructions.push_back(CallInstruction{resultId, functionId, std::move(argumentIds)});

        return resultId;
    }

    void IRBuilder::emitReturn(std::optional<ValueId> valueId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("block already has an exit");
        }

        if (function_.returnType == TypeIR::Void) {
            if (valueId.has_value()) {
                throw std::logic_error("void function cannot return a value");
            }
        }else {
            if (!valueId.has_value()) {
                throw std::logic_error("non-void function must return a value");
            }

            TypeIR valueType = function_.valueInformation.at(valueId->id).type;

            if (valueType != function_.returnType) {
                throw std::logic_error("return type mismatch");
            }
        }

        currentBasicBlock().exit = ReturnExit{valueId};
    }

    void IRBuilder::emitJump(BlockId targetBlockId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("block already has an exit");
        }

        currentBasicBlock().exit = JumpExit{targetBlockId};
    }

    void IRBuilder::emitBranch(ValueId conditionId, BlockId trueBlockId, BlockId falseBlockId) {
        if (currentBlockHasExit()) {
            throw std::logic_error("block already has an exit");
        }

        TypeIR conditionType = function_.valueInformation.at(conditionId.id).type;

        if (conditionType != TypeIR::Bool) {
            throw std::logic_error("branch condition must be bool");
        }

        currentBasicBlock().exit = BranchExit{conditionId, trueBlockId, falseBlockId};
    }
}