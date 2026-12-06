#ifndef COMPILER_MIR_H
#define COMPILER_MIR_H

#include <cstdint>
#include <variant>
#include <vector>
#include <string>

namespace compiler {
    struct VirtualRegisterId {
        std::uint32_t id{};
    };

    struct MachineBlockId {
        std::uint32_t id{};
    };

    struct MachineFunctionId {
        std::uint32_t id{};
    };

    struct FrameSlotId {
        std::uint32_t id{};
    };

    enum class RegisterClass {
        GPR64
    };

    struct VirtualRegisterInfo {
        VirtualRegisterId id;
        RegisterClass regClass;
    };

    struct FrameSlotInfo {
        FrameSlotId id;
        std::uint32_t size;
        std::uint32_t alignment;
    };

    using MachineOperand = std::variant<VirtualRegisterId, std::int64_t, FrameSlotId, MachineBlockId, MachineFunctionId>;

    enum class MachineOpcode {
        Copy,
        Mov64ri,
        Load64,
        Store64,
        Lea64,
        ElementAddress64,
        LoadIndirect64,
        StoreIndirect64,
        Add64rr,
        Sub64rr,
        Mul64rr,
        Div64rr,
        Rem64rr,
        Neg64r,
        LogicalNot64,
        And64rr,
        Or64rr,
        Xor64rr,
        Not64r,
        Shl64rr,
        Sar64rr,
        CmpEq64,
        CmpNe64,
        CmpLt64,
        CmpLe64,
        CmpGt64,
        CmpGe64,
        Parameter,
        Call,
        CallVoid,
        Jump,
        Branch,
        Return
    };

    struct MachineInstr {
        MachineOpcode opcode;
        std::vector<MachineOperand> operands;
    };

    struct MachineBasicBlock {
        MachineBlockId id;
        std::vector<MachineInstr> instructions;
    };

    struct MachineFunction {
        std::string name;

        std::vector<VirtualRegisterInfo> virtualRegisters;
        std::vector<FrameSlotInfo> frameSlots;
        std::vector<MachineBasicBlock> blocks;

        MachineBlockId entryBlockId;
    };

    struct MachineModule {
        std::vector<MachineFunction> functions;
    };
}

#endif //COMPILER_MIR_H