#include "mem2reg.h"

#include <algorithm>

#include "cfg.h"
#include "dominators.h"
#include <vector>
#include <cstdint>
#include <utility>
#include <optional>

namespace compiler {
    ValueId resolveValue(ValueId valueId, const std::vector<std::optional<ValueId>>& replacements) {
        while (replacements[valueId.id].has_value()) {
            valueId = *replacements[valueId.id];
        }
        return valueId;
    }

    void renameBlock(BlockId blockId, FunctionIR& function, const CFG& cfg, const DominatorInfo& dominators, const std::vector<std::uint8_t>& promotable, const std::vector<std::vector<std::size_t>>& phiSlots, std::vector<std::vector<ValueId>>& currentDefinitions, std::vector<std::optional<ValueId>>& replacements) {
    BasicBlock& block = function.blocks[blockId.id];
    std::vector<std::size_t> pushedSlots;

    for (std::size_t i = 0; i < phiSlots[blockId.id].size(); i++) {
        std::size_t slot = phiSlots[blockId.id][i];

        const auto& phi = std::get<PhiInstruction>(block.instructions[i]);

        currentDefinitions[slot].push_back(phi.resultId);
        pushedSlots.push_back(slot);
    }

    for (const Instruction& inst : block.instructions) {
        if (const auto* instr = std::get_if<StoreInstruction>(&inst)) {
            std::size_t slot = instr->slotId.id;

            if (promotable[slot]) {
                currentDefinitions[slot].push_back(instr->valueId);
                pushedSlots.push_back(slot);
            }
        } else if (const auto* instr = std::get_if<LoadInstruction>(&inst)) {
            std::size_t slot = instr->slotId.id;

            if (promotable[slot]) {
                replacements[instr->resultId.id] = currentDefinitions[slot].back();
            }
        }
    }

    for (BlockId successor : cfg.successors[blockId.id]) {
        BasicBlock& successorBlock = function.blocks[successor.id];

        for (std::size_t i = 0; i < phiSlots[successor.id].size(); i++) {
            std::size_t slot = phiSlots[successor.id][i];

            auto& phi = std::get<PhiInstruction>(successorBlock.instructions[i]);

            phi.operands.push_back(PhiOperand{blockId, currentDefinitions[slot].back()});
        }
    }

    for (BlockId child : dominators.children[blockId.id]) {
        renameBlock(
            child,
            function,
            cfg,
            dominators,
            promotable,
            phiSlots,
            currentDefinitions,
            replacements
        );
    }

    for (std::size_t slot : pushedSlots) {
        currentDefinitions[slot].pop_back();
    }
}

    void mem2reg(FunctionIR& function) {
        removeUnreachableBlocks(function);

        CFG cfg = buildCFG(function);
        DominatorInfo dominators = buildDominators(function, cfg);

        std::size_t slotCount = function.localSlots.size();
        std::vector<std::uint8_t> promotable(slotCount, 1);

        for (const auto& slot : function.localSlots) {
            if (slot.type == TypeIR::Array) {
                promotable[slot.slotId.id] = 0;
            }
        }

        for (const BasicBlock& block : function.blocks) {
            for (const Instruction& inst : block.instructions) {
                if (const auto* instr = std::get_if<AddressOfInstruction>(&inst)) {
                    promotable[instr->slotId.id] = 0;
                }
            }
        }

        std::vector<std::vector<BlockId>> definitionBlocks(slotCount);
        for (const auto& block : function.blocks) {
            for (const Instruction& inst : block.instructions) {
                if (const auto* instr = std::get_if<StoreInstruction>(&inst)) {
                    if (promotable[instr->slotId.id] && (definitionBlocks[instr->slotId.id].empty() || definitionBlocks[instr->slotId.id].back().id != block.blockId.id)) {
                        definitionBlocks[instr->slotId.id].push_back(block.blockId);
                    }
                }
            }
        }

        std::vector<std::vector<BlockId>> useBlocks(slotCount);
        for (const auto& block : function.blocks) {
            std::vector<std::uint8_t> firstAcces(slotCount, 0);
            for (const Instruction& inst : block.instructions) {
                if (const auto* instr = std::get_if<LoadInstruction>(&inst)) {
                    if (promotable[instr->slotId.id] && firstAcces[instr->slotId.id] == 0) {
                        firstAcces[instr->slotId.id] = 1;

                        useBlocks[instr->slotId.id].push_back(block.blockId);
                    }
                }else if (const auto* instr = std::get_if<StoreInstruction>(&inst)) {
                    if (promotable[instr->slotId.id] && firstAcces[instr->slotId.id] == 0) {
                        firstAcces[instr->slotId.id] = 2;
                    }
                }
            }
        }

        std::size_t blockCount = function.blocks.size();
        std::vector<std::vector<BlockId>> phiBlocks(slotCount);
        for (std::size_t slot = 0; slot < slotCount; slot++) {
            if (!promotable[slot]) {
                continue;
            }

            std::vector<std::uint8_t> liveIn(blockCount, 0);
            std::vector<std::uint8_t> hasDefinition(blockCount, 0);

            for (BlockId blockId : definitionBlocks[slot]) {
                hasDefinition[blockId.id] = 1;
            }

            std::vector<BlockId> stack;

            for (BlockId blockId : useBlocks[slot]) {
                liveIn[blockId.id] = 1;
                stack.push_back(blockId);
            }

            while (!stack.empty()) {
                BlockId blockId = stack.back();
                stack.pop_back();

                for (BlockId predecessor : cfg.predecessors[blockId.id]) {
                    if (!liveIn[predecessor.id] && !hasDefinition[predecessor.id]) {
                        liveIn[predecessor.id] = 1;
                        stack.push_back(predecessor);
                    }
                }
            }

            std::vector<std::uint8_t> hasPhi(blockCount, 0);

            stack = definitionBlocks[slot];

            while (!stack.empty()) {
                BlockId blockId = stack.back();
                stack.pop_back();

                for (BlockId frontier : dominators.dominanceFrontiers[blockId.id]) {
                    if (liveIn[frontier.id] && !hasPhi[frontier.id]) {
                        hasPhi[frontier.id] = 1;
                        phiBlocks[slot].push_back(frontier);

                        if (!hasDefinition[frontier.id]) {
                            stack.push_back(frontier);
                        }
                    }
                }
            }
        }

        std::vector<std::vector<std::size_t>> phiSlots(blockCount);
        for (std::size_t slot = 0; slot < slotCount; slot++) {
            for (BlockId blockId : phiBlocks[slot]) {
                ValueId resultId{static_cast<std::uint32_t>(function.valueInformation.size())};
                function.valueInformation.push_back(ValueInfo{function.localSlots[slot].type});

                PhiInstruction phi{resultId, {}};
                phi.operands.reserve(cfg.predecessors[blockId.id].size());

                function.blocks[blockId.id].instructions.push_back(std::move(phi));
                phiSlots[blockId.id].push_back(slot);
            }
        }

        for (BasicBlock& block : function.blocks) {
            std::size_t phiCount = phiSlots[block.blockId.id].size();
            if (phiCount == 0) {
                continue;
            }
            std::rotate(block.instructions.begin(), block.instructions.end() - phiCount, block.instructions.end());
        }

        std::vector<std::vector<ValueId>> currentDefinitions(slotCount);
        std::vector<std::optional<ValueId>> replacements(function.valueInformation.size());

        renameBlock(
            function.entryBlockId,
            function,
            cfg,
            dominators,
            promotable,
            phiSlots,
            currentDefinitions,
            replacements
        );

        for (BasicBlock& block : function.blocks) {
            for (Instruction& inst : block.instructions) {
                if (auto* instr = std::get_if<StoreInstruction>(&inst)) {
                    instr->valueId = resolveValue(instr->valueId, replacements);

                } else if (auto* instr = std::get_if<UnaryOperation>(&inst)) {
                    instr->operandId = resolveValue(instr->operandId, replacements);

                } else if (auto* instr = std::get_if<BinaryOperation>(&inst)) {
                    instr->leftId = resolveValue(instr->leftId, replacements);
                    instr->rightId = resolveValue(instr->rightId, replacements);

                } else if (auto* instr = std::get_if<LoadIndirectInstruction>(&inst)) {
                    instr->addressId = resolveValue(instr->addressId, replacements);

                } else if (auto* instr = std::get_if<StoreIndirectInstruction>(&inst)) {
                    instr->addressId = resolveValue(instr->addressId, replacements);
                    instr->valueId = resolveValue(instr->valueId, replacements);

                } else if (auto* instr = std::get_if<ElementAddressInstruction>(&inst)) {
                    instr->baseAddressId = resolveValue(instr->baseAddressId, replacements);
                    instr->indexId = resolveValue(instr->indexId, replacements);

                } else if (auto* instr = std::get_if<CallInstruction>(&inst)) {
                    for (ValueId& argumentId : instr->argumentIds) {
                        argumentId = resolveValue(argumentId, replacements);
                    }

                } else if (auto* instr = std::get_if<PhiInstruction>(&inst)) {
                    for (PhiOperand& operand : instr->operands) {
                        operand.valueId = resolveValue(operand.valueId, replacements);
                    }
                }
            }

            if (auto* exit = std::get_if<ReturnExit>(&*block.exit)) {
                if (exit->valueId.has_value()) {
                    exit->valueId = resolveValue(*exit->valueId, replacements);
                }
            } else if (auto* exit = std::get_if<BranchExit>(&*block.exit)) {
                exit->conditionId = resolveValue(exit->conditionId, replacements);
            }
        }

        for (BasicBlock& block : function.blocks) {
            std::size_t writeIndex = 0;

            for (std::size_t i = 0; i < block.instructions.size(); i++) {
                Instruction& inst = block.instructions[i];

                if (const auto* instr = std::get_if<StoreInstruction>(&inst)) {
                    if (promotable[instr->slotId.id]) {
                        continue;
                    }
                }else if (auto* instr = std::get_if<LoadInstruction>(&inst)) {
                    if (promotable[instr->slotId.id]) {
                        continue;
                    }
                }

                if (writeIndex != i) {
                    block.instructions[writeIndex] = std::move(inst);
                }
                writeIndex++;
            }
            block.instructions.resize(writeIndex);
        }

        std::vector<std::optional<LocalSlotId>> oldToNew(slotCount);
        std::size_t writeIndex = 0;

        for (std::size_t i = 0; i < slotCount; i++) {
            if (promotable[i]) {
                continue;
            }

            LocalSlotId newId{static_cast<std::uint32_t>(writeIndex)};
            oldToNew[i] = newId;
            function.localSlots[i].slotId = newId;

            if (writeIndex != i) {
                function.localSlots[writeIndex] = std::move(function.localSlots[i]);
            }

            writeIndex++;
        }
        function.localSlots.resize(writeIndex);

        for (BasicBlock& block : function.blocks) {
            for (Instruction& inst : block.instructions) {
                if (auto* instr = std::get_if<LoadInstruction>(&inst)) {
                    instr->slotId = *oldToNew[instr->slotId.id];

                } else if (auto* instr = std::get_if<StoreInstruction>(&inst)) {
                    instr->slotId = *oldToNew[instr->slotId.id];

                } else if (auto* instr = std::get_if<AddressOfInstruction>(&inst)) {
                    instr->slotId = *oldToNew[instr->slotId.id];
                }
            }
        }
    }
}