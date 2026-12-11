// Regression suite: alignment contract.
//
// AP_PRE(isPowerOfTwo(alignment)) is a plain assert() (see Contract.h),
// so an actual violation aborts the process rather than something a
// test can safely trigger. This suite instead pins correct behavior at
// the boundaries of what's valid, and confirms blockStride() — not just
// a single returned pointer — consistently reflects the alignment
// contract across many blocks.

#include <support/framework.h>

#include <cstdint>

using namespace PoolPro;

// Verifies alignment == 1 (the smallest power of two) is accepted and
// packs blocks with no padding.
static void minimum_valid_alignment_succeeds() {
    Pool<> pool(sizeof(void*), 4, 1);
    CHK(pool.blockStride() == sizeof(void*));
    CHK(pool.allocate() != nullptr);
}

// Verifies a large power-of-two alignment is honored by returned pointers.
static void large_alignment_is_honored() {
    constexpr std::size_t alignment = 256;
    Pool<> pool(sizeof(void*), 4, alignment);

    void* p = pool.allocate();
    CHK(reinterpret_cast<std::uintptr_t>(p) % alignment == 0);
}

// Verifies blockStride() — not just the first pointer — consistently
// reflects the alignment contract: every block in a multi-block pool
// must land on an alignment boundary, not just block 0.
static void every_block_in_pool_honors_alignment() {
    constexpr std::size_t alignment = 32;
    Pool<> pool(sizeof(void*), 5, alignment);

    for (int i = 0; i < 5; ++i) {
        void* p = pool.allocate();
        CHK(p != nullptr);
        CHK(reinterpret_cast<std::uintptr_t>(p) % alignment == 0);
    }
}

// Verifies an alignment below alignof(void*) is raised to it: every free block
// holds a pointer, so every block must be aligned for one. Blocks of 9 bytes at
// alignment 1 would otherwise sit at addresses that are not multiples of 8.
static void alignment_below_pointer_alignment_is_raised() {
    for (std::size_t alignment : {std::size_t{1}, std::size_t{2}, std::size_t{4}}) {
        Pool<> pool(sizeof(void*) + 1, 5, alignment);
        CHK(pool.blockStride() % alignof(void*) == 0);
        CHK(pool.blockStride() >= sizeof(void*) + 1);

        void* blocks[5];
        for (void*& b : blocks) {
            b = pool.allocate();
            CHK(b != nullptr);
            CHK(reinterpret_cast<std::uintptr_t>(b) % alignof(void*) == 0);
        }
        // Freeing writes a free-list pointer into each block, and reuse reads it back.
        for (void* b : blocks)
            pool.deallocate(b);
        for (int i = 4; i >= 0; --i)
            CHK(pool.allocate() == blocks[i]);
    }
}

// Verifies an alignment that is already large enough is left alone.
static void alignment_at_or_above_pointer_alignment_is_unchanged() {
    Pool<> pool(sizeof(void*) + 1, 4, 2 * alignof(void*));
    CHK(pool.blockStride() == 2 * alignof(void*));
}

// Executes all alignment-contract test cases.
static void run_tests() {
    RUN(minimum_valid_alignment_succeeds);
    RUN(large_alignment_is_honored);
    RUN(alignment_below_pointer_alignment_is_raised);
    RUN(alignment_at_or_above_pointer_alignment_is_unchanged);
    RUN(every_block_in_pool_honors_alignment);
}

REGISTER_TEST_SUITE();
