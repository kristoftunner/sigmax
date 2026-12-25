#include <gtest/gtest.h>

#include "mempool.hpp"

using namespace sigmax;

struct Data{int i; float f; double d;};

TEST(MempoolTests, TestSimple)
{
    MemPool<Data> data_mem_pool(64);
    MemPool<Data> data_mem_pool_empty(0);

    EXPECT_FALSE(data_mem_pool_empty.allocate());
    for(int i{0}; i < 64; i++)
    {
        EXPECT_TRUE(data_mem_pool.allocate(1, 2.3F, 3.4));
    }
    EXPECT_FALSE(data_mem_pool.allocate());

}

