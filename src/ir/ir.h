#ifndef COMPILER_IR_H
#define COMPILER_IR_H

#include <cstdint>
#include <vector>
#include <optional>
#include <variant>
#include <string>

namespace compiler {
    enum class UnaryOpIR {
        Negate,
        LogicalNot,
        BitwiseNot
    };

    enum class BinaryOpIR {
        Add,
        Substract,
        Multiply,
        Divide,
        Remainder,

        Equal,
        NotEqual,
        Less,
        LessEqual,
        Greater,
        GreaterEqual,

        BitwiseAnd,
        BitwiseOr,
        BitwiseXor,
        ShiftLeft,
        ShiftRight
    };

    enum class TypeIR {
        I64,
        Bool,
        Void,
        Pointer,
        Array
    };

    struct ValueId {
        std::uint32_t id{};
    };

    struct LocalSlotId {
        std::uint32_t id{};
    };

    struct BlockId {
        std::uint32_t id{};
    };

    struct FunctionId {
        std::uint32_t id{};
    };


    struct ConstI64Instruction {
        ValueId resultId;
        std::int64_t value{};
    };

    struct ConstBoolInstruction {
        ValueId resultId;
        bool value{};
    };

    struct LoadInstruction {
        ValueId resultId;
        LocalSlotId slotId;
    };

    struct StoreInstruction {
        LocalSlotId slotId;
        ValueId valueId;
    };

    struct UnaryOperation {
        UnaryOpIR operation;
        ValueId resultId;
        ValueId operandId;
    };

    struct BinaryOperation {
        BinaryOpIR operation;
        ValueId resultId;
        ValueId leftId;
        ValueId rightId;
    };

    struct CallInstruction {
        std::optional<ValueId> resultId;
        FunctionId functionId;
        std::vector<ValueId> argumentIds;
    };

    struct AddressOfInstruction {
        ValueId resultId;
        LocalSlotId slotId;
    };

    struct LoadIndirectInstruction {
        ValueId resultId;
        ValueId addressId;
    };

    struct StoreIndirectInstruction {
        ValueId addressId;
        ValueId valueId;
    };

    struct ElementAddressInstruction {
        ValueId resultId;
        ValueId baseAddressId;
        ValueId indexId;
        std::uint32_t elementSize;
    };

    struct PhiOperand {
        BlockId blockId;
        ValueId valueId;
    };

    struct PhiInstruction {
        ValueId resultId;
        std::vector<PhiOperand> operands;
    };

    using Instruction = std::variant<
        ConstI64Instruction,
        ConstBoolInstruction,
        LoadInstruction,
        StoreInstruction,
        AddressOfInstruction,
        LoadIndirectInstruction,
        StoreIndirectInstruction,
        ElementAddressInstruction,
        UnaryOperation,
        BinaryOperation,
        CallInstruction,
        PhiInstruction
    >;

    struct ReturnExit {
        std::optional<ValueId> valueId;
    };

    struct JumpExit {
        BlockId targetBlockId;
    };

    struct BranchExit {
        ValueId conditionId;
        BlockId trueBlockId;
        BlockId falseBlockId;
    };

    using Exit = std::variant<
        ReturnExit,
        JumpExit,
        BranchExit
    >;

    struct BasicBlock {
        BlockId blockId;
        std::vector<Instruction> instructions;

        std::optional<Exit> exit;
    };

    struct ValueInfo {
        TypeIR type;
    };

    struct ParameterIR {
        ValueId valueId;
    };

    struct LocalSlot {
        LocalSlotId slotId;
        TypeIR type;

        std::uint32_t size{};
        std::uint32_t alignment{};
    };

    struct FunctionIR {
        FunctionId functionId;
        TypeIR returnType;

        std::string name;

        std::vector<ValueInfo> valueInformation;
        std::vector<ParameterIR> parameters;
        std::vector<LocalSlot> localSlots;
        std::vector<BasicBlock> blocks;

        BlockId entryBlockId;
    };

    struct ModuleIR {
        std::vector<FunctionIR> functions;
    };
}

#endif // COMPILER_IR_H