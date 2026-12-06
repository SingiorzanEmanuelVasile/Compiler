#include "x86_64_emitter.h"
#include "stack_frame.h"
#include <stdexcept>

namespace compiler {
    void emitFunction(const MachineModule& module, std::size_t functionIndex, std::ostream& out) {
        const MachineFunction& function = module.functions[functionIndex];
        StackFrameLayout layout = computeStackFrameLayout(function);

        const char* argumentRegisters[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};

        out << ".globl " << function.name << '\n';
        out << function.name << ":\n";

        out << "push rbp\n";
        out << "mov rbp, rsp\n";

        if (layout.frameSize != 0) {
            out << "sub rsp, " << layout.frameSize << '\n';
        }

        for (const MachineBasicBlock& block : function.blocks) {
            out << ".L" << functionIndex << "_block" << block.id.id<< ":\n";

            for (const MachineInstr& instruction : block.instructions) {
                switch (instruction.opcode) {
                    case MachineOpcode::Mov64ri: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);

                        std::int64_t source = std::get<std::int64_t>(instruction.operands[1]);

                        std::uint32_t offset = layout.offsets[destination.id];

                        out << "mov r10, " << source << '\n';
                        out << "mov QWORD PTR [rbp - " << offset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::Copy: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov r10, QWORD PTR [rbp - " << sourceOffset << "]\n";
                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::Load64: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        FrameSlotId slot = std::get<FrameSlotId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t slotOffset = layout.offsets[function.virtualRegisters.size() + slot.id];

                        out << "mov r10, QWORD PTR [rbp - " << slotOffset << "]\n";
                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::Store64: {
                        FrameSlotId slot = std::get<FrameSlotId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t slotOffset = layout.offsets[function.virtualRegisters.size() + slot.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov r10, QWORD PTR [rbp - " << sourceOffset << "]\n";
                        out << "mov QWORD PTR [rbp - " << slotOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::Lea64: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        FrameSlotId slot = std::get<FrameSlotId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t slotOffset = layout.offsets[function.virtualRegisters.size() + slot.id];

                        out << "lea r10, [rbp - " << slotOffset << "]\n";
                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::ElementAddress64: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId base = std::get<VirtualRegisterId>(instruction.operands[1]);
                        VirtualRegisterId index = std::get<VirtualRegisterId>(instruction.operands[2]);
                        std::int64_t elementSize = std::get<std::int64_t>(instruction.operands[3]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t baseOffset = layout.offsets[base.id];
                        std::uint32_t indexOffset = layout.offsets[index.id];

                        out << "mov r10, QWORD PTR [rbp - " << baseOffset << "]\n";
                        out << "mov r11, QWORD PTR [rbp - " << indexOffset << "]\n";
                        if (elementSize == 1 || elementSize == 2 || elementSize == 4 || elementSize == 8) {
                            out << "lea r10, [r10 + r11 * " << elementSize << "]\n";
                        } else {
                            out << "imul r11, " << elementSize << '\n';
                            out << "add r10, r11\n";
                        }

                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";
                        break;
                    }

                    case MachineOpcode::LoadIndirect64: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId address = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t addressOffset = layout.offsets[address.id];

                        out << "mov r10, QWORD PTR [rbp - " << addressOffset << "]\n";
                        out << "mov r10, QWORD PTR [r10]\n";
                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::StoreIndirect64: {
                        VirtualRegisterId address = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t addressOffset = layout.offsets[address.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov r10, QWORD PTR [rbp - " << addressOffset << "]\n";
                        out << "mov r11, QWORD PTR [rbp - " << sourceOffset << "]\n";
                        out << "mov QWORD PTR [r10], r11\n";

                        break;
                    }

                    case MachineOpcode::Add64rr:
                    case MachineOpcode::Sub64rr:
                    case MachineOpcode::Mul64rr:
                    case MachineOpcode::And64rr:
                    case MachineOpcode::Or64rr:
                    case MachineOpcode::Xor64rr: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov r10, QWORD PTR [rbp - " << destinationOffset << "]\n";
                        out << "mov r11, QWORD PTR [rbp - " << sourceOffset << "]\n";

                        if (instruction.opcode == MachineOpcode::Add64rr) {
                            out << "add r10, r11\n";
                        }else if (instruction.opcode == MachineOpcode::Sub64rr) {
                            out << "sub r10, r11\n";
                        }else if (instruction.opcode == MachineOpcode::Mul64rr){
                            out << "imul r10, r11\n";
                        }else if (instruction.opcode == MachineOpcode::And64rr) {
                            out << "and r10, r11\n";
                        }else if (instruction.opcode == MachineOpcode::Or64rr) {
                            out << "or r10, r11\n";
                        }else if (instruction.opcode == MachineOpcode::Xor64rr) {
                            out << "xor r10, r11\n";
                        }

                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode:: Div64rr:
                    case MachineOpcode:: Rem64rr: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov rax, QWORD PTR [rbp - " << destinationOffset << "]\n";
                        out << "mov r11, QWORD PTR [rbp - " << sourceOffset << "]\n";

                        out << "cqo\n";
                        out << "idiv r11\n";

                        if (instruction.opcode == MachineOpcode::Div64rr) {
                            out << "mov QWORD PTR [rbp - " << destinationOffset << "], rax\n";
                        }else {
                            out << "mov QWORD PTR [rbp - " << destinationOffset << "], rdx\n";
                        }
                        break;
                    }

                    case MachineOpcode::Neg64r:
                    case MachineOpcode::Not64r:{
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);

                        std::uint32_t offset = layout.offsets[destination.id];

                        out << "mov r10, QWORD PTR [rbp - " << offset << "]\n";

                        if (instruction.opcode == MachineOpcode::Neg64r) {
                            out << "neg r10\n";
                        } else {
                            out << "not r10\n";
                        }

                        out << "mov QWORD PTR [rbp - " << offset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::LogicalNot64: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov r10, QWORD PTR [rbp - " << sourceOffset << "]\n";

                        out << "test r10, r10\n";
                        out << "sete al\n";
                        out << "movzx r10, al\n";

                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::Shl64rr:
                    case MachineOpcode::Sar64rr: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId source = std::get<VirtualRegisterId>(instruction.operands[1]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t sourceOffset = layout.offsets[source.id];

                        out << "mov r10, QWORD PTR [rbp - " << destinationOffset << "]\n";
                        out << "mov rcx, QWORD PTR [rbp - " << sourceOffset << "]\n";

                        if (instruction.opcode == MachineOpcode::Shl64rr) {
                            out << "shl r10, cl\n";
                        }else {
                            out << "sar r10, cl\n";
                        }

                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::CmpEq64:
                    case MachineOpcode::CmpNe64:
                    case MachineOpcode::CmpLt64:
                    case MachineOpcode::CmpLe64:
                    case MachineOpcode::CmpGt64:
                    case MachineOpcode::CmpGe64: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        VirtualRegisterId lhs = std::get<VirtualRegisterId>(instruction.operands[1]);
                        VirtualRegisterId rhs = std::get<VirtualRegisterId>(instruction.operands[2]);

                        std::uint32_t destinationOffset = layout.offsets[destination.id];
                        std::uint32_t lhsOffset = layout.offsets[lhs.id];
                        std::uint32_t rhsOffset = layout.offsets[rhs.id];

                        out << "mov r10, QWORD PTR [rbp - " << lhsOffset << "]\n";

                        out << "mov r11, QWORD PTR [rbp - " << rhsOffset << "]\n";

                        out << "cmp r10, r11\n";

                        switch (instruction.opcode) {
                            case MachineOpcode::CmpEq64:
                                out << "sete al\n";
                                break;

                            case MachineOpcode::CmpNe64:
                                out << "setne al\n";
                                break;

                            case MachineOpcode::CmpLt64:
                                out << "setl al\n";
                                break;

                            case MachineOpcode::CmpLe64:
                                out << "setle al\n";
                                break;

                            case MachineOpcode::CmpGt64:
                                out << "setg al\n";
                                break;

                            case MachineOpcode::CmpGe64:
                                out << "setge al\n";
                                break;

                            default:
                                break;
                        }

                        out << "movzx r10, al\n";
                        out << "mov QWORD PTR [rbp - " << destinationOffset << "], r10\n";

                        break;
                    }

                    case MachineOpcode::Parameter: {
                        VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);
                        std::int64_t index = std::get<std::int64_t>(instruction.operands[1]);

                        std::uint32_t offset = layout.offsets[destination.id];

                        if (index < 6) {
                            out << "mov QWORD PTR [rbp - " << offset << "], " << argumentRegisters[index] << '\n';
                        }else {
                            out << "mov r10, QWORD PTR [rbp + " << 16 + 8 * (index - 6) << "]\n";
                            out << "mov QWORD PTR [rbp - " << offset << "], r10\n";
                        }

                        break;
                    }

                    case MachineOpcode::Call:
                    case MachineOpcode::CallVoid: {
                        bool hasResult = instruction.opcode == MachineOpcode::Call;

                        std::size_t calleeIndex = hasResult ? 1 : 0;
                        std::size_t firstArgument = calleeIndex + 1;

                        MachineFunctionId callee = std::get<MachineFunctionId>(instruction.operands[calleeIndex]);
                        std::size_t argumentCount = instruction.operands.size() - firstArgument;

                        std::size_t stackArguments = argumentCount > 6 ? argumentCount - 6 : 0;
                        std::size_t stackBytes = stackArguments * 8;

                        if (stackBytes % 16 != 0) {
                            stackBytes += 16 - stackBytes % 16;
                        }

                        if (stackBytes != 0) {
                            out << "sub rsp, " << stackBytes << '\n';
                        }

                        for (std::size_t i = 0; i < argumentCount && i < 6; i++) {
                            VirtualRegisterId argument = std::get<VirtualRegisterId>(instruction.operands[firstArgument + i]);

                            std::uint32_t offset = layout.offsets[argument.id];

                            out << "mov " << argumentRegisters[i] <<", QWORD PTR [rbp - " << offset <<"]\n";
                        }

                        for (std::size_t i = 6; i < argumentCount; i++) {
                            VirtualRegisterId argument = std::get<VirtualRegisterId>(instruction.operands[firstArgument + i]);

                            std::uint32_t offset = layout.offsets[argument.id];

                            out << "mov r10, QWORD PTR [rbp - " << offset <<"]\n";
                            out << "mov QWORD PTR [rsp + " << 8 * (i - 6) << "], r10\n";
                        }

                        out << "call " << module.functions[callee.id].name << "\n";

                        if (stackBytes != 0) {
                            out << "add rsp, " << stackBytes << '\n';
                        }

                        if (hasResult) {
                            VirtualRegisterId destination = std::get<VirtualRegisterId>(instruction.operands[0]);

                            std::uint32_t offset = layout.offsets[destination.id];

                            out << "mov QWORD PTR [rbp - " << offset << "], rax\n";
                        }

                        break;
                    }

                    case MachineOpcode::Jump: {
                        MachineBlockId target = std::get<MachineBlockId>(instruction.operands[0]);

                        out << "jmp .L" << functionIndex << "_block" << target.id << '\n';

                        break;
                    }

                    case MachineOpcode::Branch: {
                        VirtualRegisterId condition = std::get<VirtualRegisterId>(instruction.operands[0]);
                        MachineBlockId trueBlock = std::get<MachineBlockId>(instruction.operands[1]);
                        MachineBlockId falseBlock = std::get<MachineBlockId>(instruction.operands[2]);

                        std::uint32_t offset = layout.offsets[condition.id];

                        out << "mov r10, QWORD PTR [rbp - " << offset << "]\n";
                        out << "test r10, r10\n";
                        out << "jne .L" << functionIndex << "_block" << trueBlock.id << '\n';
                        out << "jmp .L" << functionIndex << "_block" << falseBlock.id << '\n';

                        break;
                    }

                    case MachineOpcode::Return: {
                        if (!instruction.operands.empty()) {
                            VirtualRegisterId value = std::get<VirtualRegisterId>(instruction.operands[0]);
                            std::uint32_t offset = layout.offsets[value.id];

                            out << "mov rax, QWORD PTR [rbp - " << offset << "]\n";
                        }

                        out << "leave\n";
                        out << "ret\n";
                        break;
                    }

                    default:
                        throw std::logic_error("Unsupported machine opcode");
                }
            }
        }
    }

    void emitX86_64(const MachineModule& module, std::ostream& out) {
        out << ".intel_syntax noprefix\n";
        out << ".text\n";

        for (std::size_t i = 0; i < module.functions.size(); i++) {
            emitFunction(module, i, out);
        }

        out << ".section .note.GNU-stack,\"\",@progbits\n";
    }
}