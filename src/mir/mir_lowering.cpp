#include "mir_lowering.h"

#include "../sema/type.h"
#include "mir_builder.h"

#include <stdexcept>
#include <limits>

namespace compiler {
    MachineFunction MIRLowering::lowerFunction(const FunctionIR& function) {
        valueRegisters_.clear();
        valueRegisters_.reserve(function.valueInformation.size());

        MachineFunction machineFunction{};
        machineFunction.name = function.name;
        machineFunction.virtualRegisters.reserve(function.valueInformation.size());
        machineFunction.blocks.reserve(function.blocks.size());
        machineFunction.frameSlots.reserve(function.localSlots.size());

        MIRBuilder builder(machineFunction);

        for (std::size_t i = 0; i < function.valueInformation.size(); i++) {
            valueRegisters_.push_back(builder.createVirtualRegister(RegisterClass::GPR64));
        }

        blockMapping_.clear();
        blockMapping_.reserve(function.blocks.size());

        for (std::size_t i = 0; i < function.blocks.size(); i++) {
            blockMapping_.push_back(builder.createBlock());
        }

        machineFunction.entryBlockId = blockMapping_[function.entryBlockId.id];

        slotMapping_.clear();
        slotMapping_.reserve(function.localSlots.size());

        for (std::size_t i = 0; i < function.localSlots.size(); i++) {
            slotMapping_.push_back(builder.createFrameSlot(function.localSlots[i].size, function.localSlots[i].alignment));
        }

        builder.setCurrentBlock(machineFunction.entryBlockId);

        for (std::size_t i = 0; i < function.parameters.size(); i++) {
            builder.emitParameter(valueRegisters_[function.parameters[i].valueId.id], static_cast<uint32_t>(i));
        }

        for (const BasicBlock& block : function.blocks) {
            builder.setCurrentBlock(blockMapping_[block.blockId.id]);

            for (const Instruction& instruction : block.instructions) {
                if (const auto* instr = std::get_if<ConstI64Instruction>(&instruction)) {
                    builder.emitMov64ri(valueRegisters_[instr->resultId.id], instr->value);
                }
                else if (const auto* instr = std::get_if<ConstBoolInstruction>(&instruction)) {
                    builder.emitMov64ri(valueRegisters_[instr->resultId.id], instr->value ? 1 : 0);
                }
                else if (const auto* instr = std::get_if<LoadInstruction>(&instruction)) {
                    builder.emitLoad64(valueRegisters_[instr->resultId.id], slotMapping_[instr->slotId.id]);
                }
                else if (const auto* instr = std::get_if<StoreInstruction>(&instruction)) {
                    builder.emitStore64(slotMapping_[instr->slotId.id], valueRegisters_[instr->valueId.id]);
                }else if (const auto* instr = std::get_if<AddressOfInstruction>(&instruction)) {
                    builder.emitLea64(valueRegisters_[instr->resultId.id], slotMapping_[instr->slotId.id]);
                }else if (const auto* instr = std::get_if<LoadIndirectInstruction>(&instruction)) {
                    builder.emitLoadIndirect64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->addressId.id]);
                }else if (const auto* instr = std::get_if<StoreIndirectInstruction>(&instruction)) {
                    builder.emitStoreIndirect64(valueRegisters_[instr->addressId.id], valueRegisters_[instr->valueId.id]);
                }else if (const auto* instr = std::get_if<ElementAddressInstruction>(&instruction)) {
                    builder.emitElementAddress64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->baseAddressId.id], valueRegisters_[instr->indexId.id], instr->elementSize);
                }

                else if (const auto* instr = std::get_if<UnaryOperation>(&instruction)) {
                    switch (instr->operation) {
                        case UnaryOpIR::Negate:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->operandId.id]);
                            builder.emitNeg64r(valueRegisters_[instr->resultId.id]);
                            break;

                        case UnaryOpIR::LogicalNot:
                            builder.emitLogicalNot64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->operandId.id]);
                            break;

                        case UnaryOpIR::BitwiseNot:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->operandId.id]);
                            builder.emitNot64r(valueRegisters_[instr->resultId.id]);
                            break;

                        default:
                            throw std::logic_error("Unsupported unary operation");
                    }
                }

                else if (const auto* instr = std::get_if<BinaryOperation>(&instruction)) {
                    switch (instr->operation) {
                        case BinaryOpIR::Add:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitAdd64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;
                        case BinaryOpIR::Substract:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitSub64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::Multiply:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitMul64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::Divide:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitDiv64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::Remainder:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitRem64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::BitwiseAnd:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitAnd64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::BitwiseOr:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitOr64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::BitwiseXor:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitXor64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::ShiftLeft:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitShl64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::ShiftRight:
                            builder.emitCopy(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id]);
                            builder.emitSar64rr(valueRegisters_[instr->resultId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::Equal:
                            builder.emitCmpEq64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::NotEqual:
                            builder.emitCmpNe64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::Less:
                            builder.emitCmpLt64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::LessEqual:
                            builder.emitCmpLe64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::Greater:
                            builder.emitCmpGt64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id], valueRegisters_[instr->rightId.id]);
                            break;

                        case BinaryOpIR::GreaterEqual:
                            builder.emitCmpGe64(valueRegisters_[instr->resultId.id], valueRegisters_[instr->leftId.id], valueRegisters_[instr->rightId.id]);
                            break;
                        default:
                            throw std::runtime_error("Unsupported binary operation");
                    }
                }
                else if (const auto* instr = std::get_if<CallInstruction>(&instruction)) {
                    std::vector<VirtualRegisterId> arguments;
                    arguments.reserve(instr->argumentIds.size());

                    for (ValueId argument : instr->argumentIds) {
                        arguments.push_back(valueRegisters_[argument.id]);
                    }

                    std::optional<VirtualRegisterId> destination;

                    if (instr->resultId.has_value()) {
                        destination = valueRegisters_[instr->resultId->id];
                    }

                    builder.emitCall(destination, MachineFunctionId{instr->functionId.id}, arguments);
                }else {
                    throw std::logic_error("Unsupported IR instruction");
                }
            }

            if (!block.exit.has_value()) {
                throw std::logic_error("IR block has no terminator");
            }

            if (const auto* exit = std::get_if<ReturnExit>(&*block.exit)) {
                if (exit->valueId.has_value()) {
                    builder.emitReturn(valueRegisters_[exit->valueId->id]);
                } else {
                    builder.emitReturn(std::nullopt);
                }
            }else if (const auto* exit = std::get_if<JumpExit>(&*block.exit)) {
                builder.emitJump(blockMapping_[exit->targetBlockId.id]);
            }else if (const auto* exit = std::get_if<BranchExit>(&*block.exit)) {
                builder.emitBranch(valueRegisters_[exit->conditionId.id], blockMapping_[exit->trueBlockId.id], blockMapping_[exit->falseBlockId.id]);
            }else{
                throw std::runtime_error("Unsupported IR block exit");
            }
        }

        return machineFunction;
    }

    MachineModule MIRLowering::lowerModule(const ModuleIR& module) {
        MachineModule machineModule{};

        machineModule.functions.reserve(module.functions.size());

        for (const FunctionIR& function : module.functions) {
            machineModule.functions.push_back(lowerFunction(function));
        }

        return machineModule;
    }
}
