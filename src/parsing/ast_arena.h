#ifndef COMPILER_AST_ARENA_H
#define COMPILER_AST_ARENA_H

#include <cstddef>
#include <memory>
#include <vector>
#include <type_traits>
#include <utility>
#include <vector>
namespace compiler {

class AstArena {
public:
    template <typename T, typename... Args>
    T* make(Args&&... args) {
        std::byte* storage = allocate(sizeof(T), alignof(T));

        T* node = std::construct_at(reinterpret_cast<T*>(storage), std::forward<Args>(args)...);

        if constexpr(!std::is_trivially_destructible_v<T>) {
            try {
                destructors_.push_back(DestructorEntry{node, &destroyNode<T>});
            } catch (...) {
                std::destroy_at(node);
                throw;
            }
        }

        return node;
    }

    ~AstArena() {
        for (auto it = destructors_.rbegin(); it != destructors_.rend(); ++it) {
            (*it).destroy((*it).pointer);;
        }
    }

private:
    static constexpr std::size_t default_block_size_ = 64 * 1024;

    struct Block {
        std::unique_ptr<std::byte[]> memory;

        std::size_t capacity{};

        std::size_t used{};

        Block(std::size_t capacity)
            : memory(new std::byte[capacity]),
              capacity(capacity)
        {}
    };

    std::vector<Block> blocks_;

    std::byte* tryAllocate(Block& block, std::size_t size, std::size_t alignment) {
        std::byte* current = block.memory.get() + block.used;

        std::size_t space = block.capacity - block.used;

        void* ptr = current;

        std::byte* aligned = static_cast<std::byte*>(std::align(alignment, size, ptr, space));
        if (aligned == nullptr) {
            return nullptr;
        }

        block.used = static_cast<std::size_t>(aligned - block.memory.get()) + size;

        return aligned;
    }

    std::byte* allocate(std::size_t size, std::size_t alignment) {
        if (!blocks_.empty()) {
            std::byte* storage = tryAllocate(blocks_.back(), size, alignment);
            if (storage != nullptr) {
                return storage;
            }
        }

        std::size_t block_size = std::max(default_block_size_, size + alignment - 1);
        blocks_.push_back(Block(block_size));

        return tryAllocate(blocks_.back(), size, alignment);
    }

    struct DestructorEntry {
        void* pointer{};
        void (*destroy)(void*){};
    };

    template <typename T>
    static void destroyNode(void* pointer) {
        std::destroy_at(static_cast<T*>(pointer));
    }

    std::vector<DestructorEntry> destructors_;
};

}

#endif // COMPILER_AST_ARENA_H