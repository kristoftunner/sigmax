#include <cstdint>
#include <random>
#include <set>
#include <vector>

#include <gtest/gtest.h>

#include "mempool.hpp"

using namespace sigmax;

namespace {

struct Data
{
    int i;
    float f;
    double d;
};

/// counts live instances to check that the pool constructs and destroys exactly what it should
struct Tracked
{
    static inline int alive{ 0 };
    int value;

    explicit Tracked(int v) : value{ v } { ++alive; }
    ~Tracked() { --alive; }
    Tracked(const Tracked &) = delete;
    Tracked &operator=(const Tracked &) = delete;
};

struct NoDefaultCtor
{
    NoDefaultCtor() = delete;
    explicit NoDefaultCtor(int v) : value{ v } {}
    int value;
};

struct alignas(64) OverAligned
{
    char c;
};

}// namespace

class MempoolTests : public ::testing::Test
{
protected:
    void SetUp() override { Logger::Init(); }
};

TEST_F(MempoolTests, TestSimple)
{
    MemPool<Data> data_mem_pool(64);
    MemPool<Data> data_mem_pool_empty(0);

    EXPECT_FALSE(data_mem_pool_empty.allocate());
    for (int i{ 0 }; i < 64; i++) { EXPECT_TRUE(data_mem_pool.allocate(1, 2.3F, 3.4)); }
    EXPECT_FALSE(data_mem_pool.allocate());
}

TEST_F(MempoolTests, EmptyPool)
{
    MemPool<Data> pool(0);
    EXPECT_EQ(pool.capacity(), 0U);
    EXPECT_TRUE(pool.empty());
    EXPECT_TRUE(pool.full());
    EXPECT_EQ(pool.allocate(), nullptr);
    EXPECT_FALSE(pool.free(nullptr));
}

TEST_F(MempoolTests, AllocateForwardsConstructorArguments)
{
    MemPool<Data> pool(4);
    Data *const data{ pool.allocate(7, 1.5F, 2.25) };
    ASSERT_NE(data, nullptr);
    EXPECT_EQ(data->i, 7);
    EXPECT_FLOAT_EQ(data->f, 1.5F);
    EXPECT_DOUBLE_EQ(data->d, 2.25);
    EXPECT_EQ(pool.size(), 1U);
    EXPECT_EQ(pool.available(), 3U);
}

TEST_F(MempoolTests, AllocateUntilFullGivesDistinctPointers)
{
    constexpr std::size_t kCapacity{ 16 };
    MemPool<Data> pool(kCapacity);
    std::set<Data *> seen;
    for (std::size_t i{ 0 }; i < kCapacity; ++i) {
        Data *const data{ pool.allocate(static_cast<int>(i), 0.0F, 0.0) };
        ASSERT_NE(data, nullptr);
        EXPECT_TRUE(seen.insert(data).second) << "pointer handed out twice";
    }
    EXPECT_TRUE(pool.full());
    EXPECT_EQ(pool.allocate(), nullptr);
    // earlier allocations are not overwritten by later ones
    for (Data *const data : seen) { EXPECT_LT(data->i, static_cast<int>(kCapacity)); }
}

TEST_F(MempoolTests, FreedSlotIsReusedWhenFull)
{
    MemPool<Data> pool(3);
    Data *const a{ pool.allocate() };
    Data *const b{ pool.allocate() };
    Data *const c{ pool.allocate() };
    ASSERT_TRUE(a && b && c);
    ASSERT_EQ(pool.allocate(), nullptr);

    EXPECT_TRUE(pool.free(b));
    EXPECT_EQ(pool.size(), 2U);
    EXPECT_EQ(pool.allocate(), b);
    EXPECT_EQ(pool.allocate(), nullptr);
}

TEST_F(MempoolTests, FreeEverythingThenRefill)
{
    constexpr std::size_t kCapacity{ 8 };
    MemPool<Data> pool(kCapacity);
    std::vector<Data *> ptrs;
    for (std::size_t i{ 0 }; i < kCapacity; ++i) { ptrs.push_back(pool.allocate()); }
    for (Data *const data : ptrs) { EXPECT_TRUE(pool.free(data)); }
    EXPECT_TRUE(pool.empty());
    for (std::size_t i{ 0 }; i < kCapacity; ++i) { EXPECT_NE(pool.allocate(), nullptr); }
    EXPECT_TRUE(pool.full());
}

TEST_F(MempoolTests, DoubleFreeIsRejected)
{
    MemPool<Data> pool(2);
    Data *const data{ pool.allocate() };
    EXPECT_TRUE(pool.free(data));
    EXPECT_FALSE(pool.free(data));
    EXPECT_EQ(pool.size(), 0U);
}

TEST_F(MempoolTests, ForeignPointersAreRejected)
{
    MemPool<Data> pool(2);
    MemPool<Data> other(2);
    Data *const mine{ pool.allocate() };
    Data *const theirs{ other.allocate() };
    Data on_stack{};

    EXPECT_FALSE(pool.free(nullptr));
    EXPECT_FALSE(pool.free(&on_stack));
    EXPECT_FALSE(pool.free(theirs));
    // pointer into the middle of an allocated object, not to its start
    EXPECT_FALSE(pool.free(reinterpret_cast<const Data *>(reinterpret_cast<const std::byte *>(mine) + 1)));
    EXPECT_EQ(pool.size(), 1U);
    EXPECT_TRUE(pool.free(mine));
}

TEST_F(MempoolTests, FreeingNeverAllocatedSlotIsRejected)
{
    MemPool<Data> pool(2);
    Data *const first{ pool.allocate() };
    Data *const second{ pool.allocate() };
    EXPECT_TRUE(pool.free(second));
    // `second` points to a valid slot of this pool, but it is free now
    EXPECT_FALSE(pool.free(second));
    EXPECT_TRUE(pool.free(first));
}

TEST_F(MempoolTests, ConstructsOnlyOnAllocateAndDestroysOnFree)
{
    Tracked::alive = 0;
    {
        MemPool<Tracked> pool(10);
        EXPECT_EQ(Tracked::alive, 0) << "no object should be built before allocate()";

        Tracked *const a{ pool.allocate(1) };
        Tracked *const b{ pool.allocate(2) };
        Tracked *const c{ pool.allocate(3) };
        EXPECT_EQ(Tracked::alive, 3);
        EXPECT_EQ(b->value, 2);

        EXPECT_TRUE(pool.free(b));
        EXPECT_EQ(Tracked::alive, 2);
        EXPECT_FALSE(pool.free(b));
        EXPECT_EQ(Tracked::alive, 2) << "double free must not run the destructor again";
        (void)a;
        (void)c;
    }
    EXPECT_EQ(Tracked::alive, 0) << "pool destructor must destroy the objects still allocated";
}

TEST_F(MempoolTests, SupportsTypesWithoutDefaultConstructor)
{
    MemPool<NoDefaultCtor> pool(2);
    NoDefaultCtor *const obj{ pool.allocate(42) };
    ASSERT_NE(obj, nullptr);
    EXPECT_EQ(obj->value, 42);
    EXPECT_TRUE(pool.free(obj));
}

TEST_F(MempoolTests, RespectsAlignment)
{
    MemPool<OverAligned> pool(4);
    for (int i{ 0 }; i < 4; ++i) {
        OverAligned *const obj{ pool.allocate() };
        ASSERT_NE(obj, nullptr);
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(obj) % alignof(OverAligned), 0U);
    }
}

TEST_F(MempoolTests, RandomAllocateFreeMatchesModel)
{
    constexpr std::size_t kCapacity{ 32 };
    MemPool<Data> pool(kCapacity);
    std::vector<Data *> live;
    std::mt19937 rng{ 1234 };

    for (int step{ 0 }; step < 10'000; ++step) {
        const bool do_allocate{ live.empty() || (rng() % 2 == 0) };
        if (do_allocate) {
            Data *const data{ pool.allocate(step, 0.0F, 0.0) };
            if (live.size() == kCapacity) {
                EXPECT_EQ(data, nullptr);
            } else {
                ASSERT_NE(data, nullptr);
                for (Data *const other : live) { ASSERT_NE(other, data) << "live pointer handed out again"; }
                live.push_back(data);
            }
        } else {
            const std::size_t victim{ rng() % live.size() };
            ASSERT_TRUE(pool.free(live[victim]));
            live[victim] = live.back();
            live.pop_back();
        }
        ASSERT_EQ(pool.size(), live.size());
    }
}
