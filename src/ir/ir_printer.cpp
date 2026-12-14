#include "ir_printer.h"

#include <stdexcept>

namespace compiler {
    static const char* typeToString(TypeIR type) {
        switch (type) {
            case TypeIR::I64:     return "i64";
            case TypeIR::Bool:    return "bool";
            case TypeIR::Void:    return "void";
            case TypeIR::Pointer: return "ptr";
            case TypeIR::Array:   return "array";
        }

        throw std::logic_error("Unknown IR type");
    }

    static const char* unaryOpToString(UnaryOpIR operation) {
        switch (operation) {
            case UnaryOpIR::Negate:     return "neg";
            case UnaryOpIR::LogicalNot: return "logical_not";
            case UnaryOpIR::BitwiseNot: return "bitwise_not";
        }

        throw std::logic_error("Unknown IR unary operation");
    }

    static const char* binaryOpToString(BinaryOpIR operation) {
        switch (operation) {
            case BinaryOpIR::Add:           return "add";
            case BinaryOpIR::Substract:     return "sub";
            case BinaryOpIR::Multiply:      return "mul";
            case BinaryOpIR::Divide:        return "div";
            case BinaryOpIR::Remainder:     return "rem";

            case BinaryOpIR::Equal:         return "eq";
            case BinaryOpIR::NotEqual:      return "ne";
            case BinaryOpIR::Less:          return "lt";
            case BinaryOpIR::LessEqual:     return "le";
            case BinaryOpIR::Greater:       return "gt";
            case BinaryOpIR::GreaterEqual:  return "ge";

            case BinaryOpIR::BitwiseAnd:    return "and";
            case BinaryOpIR::BitwiseOr:     return "or";
            case BinaryOpIR::BitwiseXor:    return "xor";
            case BinaryOpIR::ShiftLeft:     return "shl";
            case BinaryOpIR::ShiftRight:    return "sar";
        }

        throw std::logic_error("Unknown IR binary operation");
    }

    static void printInstruction(const Instruction& instruction, std::ostream& out) {
        out << "        ";

        if (const auto* instr = std::get_if<ConstI64Instruction>(&instruction)) {
            out << "%" << instr->resultId.id << " = const_i64 " << instr->value;

        }else if (const auto* instr = std::get_if<ConstBoolInstruction>(&instruction)) {
            out << "%" << instr->resultId.id << " = const_bool " << (instr->value ? "true" : "false");

        } else if (const auto* instr = std::get_if<LoadInstruction>(&instruction)) {
            out << "%" << instr->resultId.id << " = load slot" << instr->slotId.id;

        } else if (const auto* instr = std::get_if<StoreInstruction>(&instruction)) {
            out << "store slot" << instr->slotId.id << ", %" << instr->valueId.id;

        } else if (const auto* instr = std::get_if<AddressOfInstruction>(&instruction)) {
            out << "%" << instr->resultId.id << " = address_of slot" << instr->slotId.id;

        } else if (const auto* instr = std::get_if<LoadIndirectInstruction>(&instruction)) {
            out << "%" << instr->resultId.id << " = load_indirect %" << instr->addressId.id;

        } else if (const auto* instr = std::get_if<StoreIndirectInstruction>(&instruction)) {
            out << "store_indirect %" << instr->addressId.id << ", %" << instr->valueId.id;

        } else if (const auto* instr = std::get_if<ElementAddressInstruction>(&instruction)) {
            out << "%" << instr->resultId.id << " = element_address %" << instr->baseAddressId.id << ", %" << instr->indexId.id << ", " << instr->elementSize;

        } else if (const auto* instr = std::get_if<UnaryOperation>(&instruction)) {
            out << "%" << instr->resultId.id << " = " << unaryOpToString(instr->operation) << " %" << instr->operandId.id;

        } else if (const auto* instr = std::get_if<BinaryOperation>(&instruction)) {
            out << "%" << instr->resultId.id << " = " << binaryOpToString(instr->operation) << " %" << instr->leftId.id << ", %" << instr->rightId.id;

        } else if (const auto* instr = std::get_if<CallInstruction>(&instruction)) {
            if (instr->resultId.has_value()) {
                out << "%" << instr->resultId->id << " = ";
            }
            out << "call fn" << instr->functionId.id << "(";

            for (std::size_t i = 0; i < instr->argumentIds.size(); i++) {
                if (i != 0) {
                    out << ", ";
                }

                out << "%" << instr->argumentIds[i].id;
            }
            out << ")";

        }else if (const auto* phi = std::get_if<PhiInstruction>(&instruction)) {
            out << "%" << phi->resultId.id << " = phi ";

            for (std::size_t i = 0; i < phi->operands.size(); i++) {
                const PhiOperand& operand = phi->operands[i];

                if (i != 0) {
                    out << ", ";
                }

                out << "[%" << operand.valueId.id << ", B" << operand.blockId.id << "]";
            }
        }else {
            throw std::logic_error("Unknown IR instruction");
        }

        out << '\n';
    }

    static void printExit(const Exit& exit, std::ostream& out) {
        out << "        ";

        if (const auto* instr = std::get_if<ReturnExit>(&exit)) {
            out << "return";
            if (instr->valueId.has_value()) {
                out << " %" << instr->valueId->id;
            }

        } else if (const auto* instr = std::get_if<JumpExit>(&exit)) {
            out << "jump block" << instr->targetBlockId.id;

        } else if (const auto* instr = std::get_if<BranchExit>(&exit)) {
            out << "branch %" << instr->conditionId.id << ", block" << instr->trueBlockId.id << ", block" << instr->falseBlockId.id;

        } else {
            throw std::logic_error("Unknown IR exit");
        }

        out << '\n';
    }

    static void printBlock(const BasicBlock& block, std::ostream& out) {
        out << "    block" << block.blockId.id << ":\n";

        for (const Instruction& instruction : block.instructions) {
            printInstruction(instruction, out);
        }

        if (block.exit.has_value()) {
            printExit(*block.exit, out);
        } else {
            out << "        <missing terminator>\n";
        }

        out << '\n';
    }

    static void printFunction(const FunctionIR& function, std::ostream& out) {
        out << "fn" << function.functionId.id << " " << function.name << "(";

        for (std::size_t i = 0; i < function.parameters.size(); i++) {
            if (i != 0) {
                out << ", ";
            }

            ValueId valueId = function.parameters[i].valueId;
            out << "%" << valueId.id << ": " << typeToString(function.valueInformation.at(valueId.id).type);
        }

        out << ") -> " << typeToString(function.returnType) << " {\n";
        for (const LocalSlot& slot : function.localSlots) {
            out << "    slot" << slot.slotId.id << ": " << typeToString(slot.type) << ", size=" << slot.size << ", align=" << slot.alignment << '\n';
        }

        out << "\n    entry: block" << function.entryBlockId.id << "\n\n";
        for (const BasicBlock& block : function.blocks) {
            printBlock(block, out);
        }

        out << "}\n\n";
    }

    void printIR(const ModuleIR& module, std::ostream& out) {
        for (const FunctionIR& function : module.functions) {
            printFunction(function, out);
        }
    }
}