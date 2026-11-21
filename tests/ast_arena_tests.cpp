#include "../src/parsing/ast_arena.h"

#include <cassert>
#include <cstdint>
#include <iostream>

struct TestNode {
    int x;
    int y;

    TestNode(int x, int y)
        :x(x), y(y){}
};

struct DestructionTest {
    bool* destroyed;

    DestructionTest(bool* destroyed)
        :destroyed(destroyed){}

    ~DestructionTest() {
        *destroyed = true;
    }
};

// A small object that moves the arena's used offset forward,
// so the following aligned object may require padding.
struct SmallTest {
    char value;
};

struct alignas(16) AlignedTest {
    std::uint64_t a;
    std::uint64_t b;
};

int main() {
    // Test 1: make<T>() constructs the object correctly.
    {
        compiler::AstArena arena;

        TestNode* node = arena.make<TestNode>(10, 20);

        assert(node != nullptr);
        assert(node->x == 10);
        assert(node->y == 20);
    }

    // Test 2: non-trivial destructors are called when the arena dies.
    {
        bool destroyed = false;

        {
            compiler::AstArena arena;

            arena.make<DestructionTest>(&destroyed);

            // The object is still alive here.
            assert(!destroyed);
        }

        // AstArena has now been destroyed, so DestructionTest's
        // destructor should have been called.
        assert(destroyed);
    }

    // Test 3: allocated objects satisfy their alignment requirement.
    {
        compiler::AstArena arena;

        // Move the current allocation position forward by a small amount.
        arena.make<SmallTest>();

        AlignedTest* node = arena.make<AlignedTest>();

        std::uintptr_t address = reinterpret_cast<std::uintptr_t>(node);

        assert(address % alignof(AlignedTest) == 0);
    }

    std::cout<<"All arena tests passed!";
    return 0;
}