// Regression suite: alignment contract.
//
// AP_PRE(isPowerOfTwo(alignment)) is a plain assert() (see Contract.h),
// so an actual violation aborts the process rather than something a
// test can safely trigger. This suite instead pins correct behavior at
// the boundaries of what's valid, and confirms blockStride() — not just
// a single returned pointer — consistently reflects the alignment
// contract across many blocks.

#include <gtest/gtest.h>

#include <PoolPro/Pool.h>

#include <cstddef>
#include <cstdint>

using namespace PoolPro;

// Verifies alignment == 1 (the smallest power of two) is accepted and
// packs blocks with no padding.
TEST(AlignmentContract, MinimumValidAlignmentSucceeds) {
    Pool<> pool(sizeof(void*), 4, 1);
    EXPECT_EQ(pool.blockStride(), sizeof(void*));
    EXPECT_NE(pool.allocate(), nullptr);
}

// Verifies a large power-of-two alignment is honored by returned pointers.
TEST(AlignmentContract, LargeAlignmentIsHonored) {
    constexpr std::size_t alignment = 256;
    Pool<> pool(sizeof(void*), 4, alignment);

    void* p = pool.allocate();
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % alignment, 0u);
}

// Verifies blockStride() — not just the first pointer — consistently
// reflects the alignment contract: every block in a multi-block pool
// must land on an alignment boundary, not just block 0.
TEST(AlignmentContract, EveryBlockInPoolHonorsAlignment) {
    constexpr std::size_t alignment = 32;
    Pool<> pool(sizeof(void*), 5, alignment);

    for (int i = 0; i < 5; ++i) {
        void* p = pool.allocate();
        EXPECT_NE(p, nullptr);
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % alignment, 0u);
    }
}

// Verifies an alignment below alignof(void*) is raised to it: every free block
// holds a pointer, so every block must be aligned for one. Blocks of 9 bytes at
// alignment 1 would otherwise sit at addresses that are not multiples of 8.
TEST(AlignmentContract, AlignmentBelowPointerAlignmentIsRaised) {
    for (std::size_t alignment : {std::size_t{1}, std::size_t{2}, std::size_t{4}}) {
        Pool<> pool(sizeof(void*) + 1, 5, alignment);
        EXPECT_EQ(pool.blockStride() % alignof(void*), 0u);
        EXPECT_GE(pool.blockStride(), sizeof(void*) + 1);

        void* blocks[5];
        for (void*& b : blocks) {
            b = pool.allocate();
            ASSERT_NE(b, nullptr);
            EXPECT_EQ(reinterpret_cast<std::uintptr_t>(b) % alignof(void*), 0u);
        }
        // Freeing writes a free-list pointer into each block, and reuse reads it back.
        for (void* b : blocks)
            pool.deallocate(b);
        for (int i = 4; i >= 0; --i)
            EXPECT_EQ(pool.allocate(), blocks[i]);
    }
}

// Verifies an alignment that is already large enough is left alone.
TEST(AlignmentContract, AlignmentAtOrAbovePointerAlignmentIsUnchanged) {
    Pool<> pool(sizeof(void*) + 1, 4, 2 * alignof(void*));
    EXPECT_EQ(pool.blockStride(), 2 * alignof(void*));
}
