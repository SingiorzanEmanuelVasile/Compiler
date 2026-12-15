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

    static BlockId intersect(BlockId finger1, BlockId finger2, const std::vector<std::optional<BlockId>>& idom, const std::vector<std::size_t>& rpoIndex) {
        while (finger1.id != finger2.id) {
            if (rpoIndex[finger1.id] > rpoIndex[finger2.id]) {
                finger1 = *idom[finger1.id];
            } else {
                finger2 = *idom[finger2.id];
            }
        }

        return finger1;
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

        std::vector<std::size_t> rpoIndex(size);

        for (std::size_t i = 0; i < blocks.size(); i++) {
            rpoIndex[blocks[i].id] = i;
        }

        std::vector<std::optional<BlockId>>& idom = info.immediateDominators;
        idom[function.entryBlockId.id] = function.entryBlockId;

        while (true) {
            bool changed = false;

            for (BlockId blockId : blocks) {
                if (blockId.id == function.entryBlockId.id) {
                    continue;
                }

                std::optional<BlockId> newIdom;

                for (BlockId predecessor : cfg.predecessors[blockId.id]) {
                    if (!idom[predecessor.id].has_value()) {
                        continue;
                    }

                    if (!newIdom.has_value()) {
                        newIdom = predecessor;
                    } else {
                        newIdom = intersect(*newIdom, predecessor, idom, rpoIndex);
                    }
                }

                if (newIdom.has_value() && (!idom[blockId.id].has_value() || idom[blockId.id]->id != newIdom->id)) {
                    idom[blockId.id] = newIdom;
                    changed = true;
                }
            }

            if (!changed) {
                break;
            }
        }

        idom[function.entryBlockId.id] = std::nullopt;
        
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