#include "cfg.h"
#include <stdexcept>

namespace compiler {
    CFG buildCFG(const FunctionIR& function) {
        CFG cfg;

        std::size_t block_count = function.blocks.size();

        cfg.predecessors.resize(block_count);
        cfg.successors.resize(block_count);

        for (const BasicBlock& block : function.blocks) {
            BlockId source = block.blockId;
            if (!block.exit.has_value()) {
                throw std::logic_error("Block without terminator");
            }

            if (const auto* exit = std::get_if<JumpExit>(&*block.exit)) {
                cfg.predecessors[exit->targetBlockId.id].push_back(source);
                cfg.successors[source.id].push_back(exit->targetBlockId);

            }else if (const auto* exit = std::get_if<BranchExit>(&*block.exit)) {
                cfg.predecessors[exit->trueBlockId.id].push_back(source);
                cfg.successors[source.id].push_back(exit->trueBlockId);

                if (exit->trueBlockId.id != exit->falseBlockId.id) {
                    cfg.predecessors[exit->falseBlockId.id].push_back(source);
                    cfg.successors[source.id].push_back(exit->falseBlockId);
                }
            }
        }

        return cfg;
    }

    void removeUnreachableBlocks(FunctionIR& function) {
        CFG cfg = buildCFG(function);

        std::size_t size = function.blocks.size();
        std::vector<std::uint8_t> visited(size, 0);

        std::vector<BlockId> stack;
        stack.reserve(size);

        stack.push_back(function.entryBlockId);
        visited[function.entryBlockId.id] = 1;

        while (!stack.empty()) {
            BlockId blockId = stack.back();
            stack.pop_back();

            for (BlockId block : cfg.successors[blockId.id]) {
                if (visited[block.id] == 0) {
                    visited[block.id] = 1;
                    stack.push_back(block);
                }
            }
        }

        std::vector<std::optional<BlockId>> oldToNew(size);
        std::uint32_t newId = 0;

        for (const BasicBlock& block : function.blocks) {
            if (visited[block.blockId.id]) {
                oldToNew[block.blockId.id] = BlockId{newId};
                newId++;
            }
        }

        if (newId == size) {
            return;
        }

        std::vector<BasicBlock> newBlocks;
        newBlocks.reserve(newId);

        for (BasicBlock& block : function.blocks) {
            if (!visited[block.blockId.id]) {
                continue;
            }

            block.blockId = *oldToNew[block.blockId.id];
            newBlocks.push_back(std::move(block));
        }

        for (BasicBlock& block : newBlocks) {
            if (auto* exit = std::get_if<JumpExit>(&*block.exit)) {
                exit->targetBlockId = *oldToNew[exit->targetBlockId.id];

            } else if (auto* exit = std::get_if<BranchExit>(&*block.exit)) {
                exit->trueBlockId = *oldToNew[exit->trueBlockId.id];
                exit->falseBlockId = *oldToNew[exit->falseBlockId.id];
            }
        }

        for (BasicBlock& block : newBlocks) {
            for (Instruction& instruction : block.instructions) {
                if (auto* phi = std::get_if<PhiInstruction>(&instruction)) {
                    std::erase_if(phi->operands, [&visited](const PhiOperand& operand) {
                        return visited[operand.blockId.id] == 0;
                    });

                    for (PhiOperand& operand : phi->operands) {
                        operand.blockId = *oldToNew[operand.blockId.id];
                    }
                }
            }
        }

        function.entryBlockId = *oldToNew[function.entryBlockId.id];
        function.blocks = std::move(newBlocks);
    }

}
