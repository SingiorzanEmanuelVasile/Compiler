#include <dominators.h>
#include <algorithm>
#include <cstdint>

namespace compiler {
    void dfs(BlockId blockId, const CFG& cfg, std::vector<BlockId>& blocks, std::vector<uint8_t>& visited) {
        visited[blockId.id] = 1;

        for (BlockId succesor : cfg.successors[blockId.id]) {
            if (!visited[succesor.id]) {
                dfs(succesor, cfg, blocks, visited);
            }
        }

        blocks.push_back(blockId);
    }

    DominatorInfo buildDominators(const FunctionIR& function, const CFG& cfg) {
        DominatorInfo info;
        std::size_t size = function.blocks.size();

        info.immediateDominators.resize(size);
        info.children.resize(size);
        info.dominanceFrontiers.resize(size);

        std::vector<BlockId> blocks{};
        blocks.reserve(size);
        std::vector<std::uint8_t> visited(size, 0);

        dfs(function.entryBlockId, cfg, blocks, visited);

        std::reverse(blocks.begin(), blocks.end());

        std::vector<std::vector<std::uint8_t>> dominators(size, std::vector<std::uint8_t>(size, 0));
        for (BlockId blockId : blocks) {
            if (blockId.id == function.entryBlockId.id) {
                dominators[blockId.id][blockId.id] = 1;
            }else {
                for (BlockId candidate : blocks) {
                    dominators[blockId.id][candidate.id] = 1;
                }
            }
        }

        bool changed = true;
        do {
            changed = false;

            for (std::size_t i = 1; i < blocks.size(); i++) {
                BlockId blockId = blocks[i];
                std::vector<std::uint8_t> newDominators(size, 1);

                for (BlockId predecessor : cfg.predecessors[blockId.id]) {
                    if (!visited[predecessor.id]) {
                        continue;
                    }

                    for (std::size_t j = 0; j < size; j++) {
                        newDominators[j] &= dominators[predecessor.id][j];
                    }
                }
                newDominators[blockId.id] = 1;

                if (newDominators != dominators[blockId.id]) {
                    dominators[blockId.id] = newDominators;
                    changed = true;
                }
            }
        }while (changed);

        for (std::size_t i = 1; i < blocks.size(); i++) {
            BlockId blockId = blocks[i];

            for (std::size_t j = i; j > 0; j--) {
                BlockId candidate = blocks[j - 1];
                if (dominators[blockId.id][candidate.id]) {
                    info.immediateDominators[blockId.id] = candidate;
                    break;
                }
            }
        }

        for (std::size_t i = 1; i < blocks.size(); i++) {
            BlockId blockId = blocks[i];
            BlockId dominator = *info.immediateDominators[blockId.id];

            info.children[dominator.id].push_back(blockId);
        }

        for (BlockId blockId : blocks) {
            for (BlockId predecessor : cfg.predecessors[blockId.id]) {
                if (!visited[predecessor.id]) {
                    continue;
                }

                std::optional<BlockId> runner = predecessor;
                while (runner.has_value()) {
                    if (info.immediateDominators[blockId.id].has_value() && runner->id == info.immediateDominators[blockId.id]->id) {
                        break;
                    }
                    auto& frontier = info.dominanceFrontiers[runner->id];

                    if (!frontier.empty() && frontier.back().id == blockId.id) {
                        break;
                    }
                    frontier.push_back(blockId);

                    runner = info.immediateDominators[runner->id];
                }
            }
        }

        return info;
    }
}