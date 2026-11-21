#include "mir_builder.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace compiler {
    VirtualRegisterId MIRBuilder::createVirtualRegister(RegisterClass regClass) {
        VirtualRegisterId id{static_cast<uint32_t>(function_.virtualRegisters.size())};

        function_.virtualRegisters.push_back({id, regClass});

        return id;
    }

    MachineBlockId MIRBuilder::createBlock() {
        MachineBlockId id{static_cast<uint32_t>(function_.blocks.size())};

        function_.blocks.push_back({id, {}});
        return id;
    }

    void MIRBuilder::setCurrentBlock(MachineBlockId blockId) {
        if (blockId.id >= function_.blocks.size()) {
            throw std::out_of_range("Invalid machine block ID");
        }
        currentBlockId_ = blockId;
    }

    FrameSlotId MIRBuilder::createFrameSlot(uint32_t size, uint32_t alignment) {
        FrameSlotId id{static_cast<uint32_t>(function_.frameSlots.size())};

        function_.frameSlots.push_back({id, size, alignment});

        return id;
    }

    void MIRBuilder::emitCopy(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        if (destination.id >= function_.virtualRegisters.size() || source.id >= function_.virtualRegisters.size()) {
            throw std::out_of_range("Invalid virtual register");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Copy, {destination, source}});
    }

    void MIRBuilder::emitMov64ri(VirtualRegisterId destination, std::int64_t immediate) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        if (destination.id >= function_.virtualRegisters.size()) {
            throw std::out_of_range("Invalid virtual register");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Mov64ri,{destination, immediate}});
    }

    void MIRBuilder::emitLoad64(VirtualRegisterId destination, FrameSlotId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Load64,{destination, source}});
    }

    void MIRBuilder::emitStore64(FrameSlotId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Store64,{destination, source}});
    }

    void MIRBuilder::emitAdd64rr(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        if (destination.id >= function_.virtualRegisters.size() || source.id >= function_.virtualRegisters.size()) {
            throw std::out_of_range("Invalid virtual register");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Add64rr,{destination, source}});
    }

    void MIRBuilder::emitSub64rr(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        if (destination.id >= function_.virtualRegisters.size() || source.id >= function_.virtualRegisters.size()) {
            throw std::out_of_range("Invalid virtual register");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Sub64rr,{destination, source}});
    }

    void MIRBuilder::emitMul64rr(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Mul64rr,{destination, source}});
    }

    void MIRBuilder::emitDiv64rr(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Div64rr,{destination, source}});
    }

    void MIRBuilder::emitRem64rr(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Rem64rr,{destination, source}});
    }

    void MIRBuilder::emitNeg64r(VirtualRegisterId destination) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Neg64r,{destination}});
    }

    void MIRBuilder::emitLogicalNot64(VirtualRegisterId destination, VirtualRegisterId source) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::LogicalNot64,{destination, source}});
    }

    void MIRBuilder::emitCmpEq64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::CmpEq64,{destination, lhs, rhs}});
    }

    void MIRBuilder::emitCmpNe64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::CmpNe64,{destination, lhs, rhs}});
    }

    void MIRBuilder::emitCmpLt64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::CmpLt64,{destination, lhs, rhs}});
    }

    void MIRBuilder::emitCmpLe64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::CmpLe64,{destination, lhs, rhs}});
    }

    void MIRBuilder::emitCmpGt64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::CmpGt64,{destination, lhs, rhs}});
    }

    void MIRBuilder::emitCmpGe64(VirtualRegisterId destination, VirtualRegisterId lhs, VirtualRegisterId rhs) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::CmpGe64,{destination, lhs, rhs}});
    }

    void MIRBuilder::emitParameter(VirtualRegisterId destination, uint32_t index) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Parameter,{destination, static_cast<std::int64_t>(index)}});
    }

    void MIRBuilder::emitCall(std::optional<VirtualRegisterId> destination, MachineFunctionId callee, std::vector<VirtualRegisterId>& arguments) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        MachineInstr instruction{destination.has_value() ? MachineOpcode::Call : MachineOpcode::CallVoid,{}};

        instruction.operands.reserve(arguments.size() + (destination.has_value() ? 2 : 1));

        if (destination.has_value()) {
            instruction.operands.push_back(*destination);
        }

        instruction.operands.push_back(callee);

        for (VirtualRegisterId argument : arguments) {
            instruction.operands.push_back(argument);
        }

        function_.blocks[currentBlockId_->id].instructions.push_back(std::move(instruction));
    }

    void MIRBuilder::emitReturn(std::optional<VirtualRegisterId> value) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        MachineInstr instruction{MachineOpcode::Return, {}};

        if (value.has_value()) {
            instruction.operands.push_back(*value);
        }

        function_.blocks[currentBlockId_->id].instructions.push_back(std::move(instruction));
    }

    void MIRBuilder::emitJump(MachineBlockId target) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Jump,{target}});
    }

    void MIRBuilder::emitBranch(VirtualRegisterId condition, MachineBlockId trueBlock, MachineBlockId falseBlock) {
        if (!currentBlockId_.has_value()) {
            throw std::logic_error("No current machine block");
        }

        function_.blocks[currentBlockId_->id].instructions.push_back({MachineOpcode::Branch,{condition, trueBlock, falseBlock}});
    }
}