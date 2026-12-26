#include <gtest/gtest.h>

#include <sched.h>

#include "thread_wrapper.hpp"

using namespace sigmax;

class ThreadWrapperTests : public ::testing::Test
{
protected:
    void SetUp() override { Logger::Init(); }
};

void ExampleFunc(int a, int b, bool sleep)
{
    std::cout << "Hello from ExampleFunc: " << a << " " << b << " " << sleep << std::endl;
    if (sleep) {
        using namespace std::literals::chrono_literals;
        std::this_thread::sleep_for(10ms);
    }

    std::cout << "ExampleFuncEnd" << std::endl;
    return;
}

TEST_F(ThreadWrapperTests, TestSimpleWithInputs)
{
    auto t{ CreateThread(-1, "ExampleFunc", ExampleFunc, 1, 2, true) };
    EXPECT_TRUE(t);
    t->join();
}

TEST_F(ThreadWrapperTests, TestSimpleThreadWrapper)
{
    auto f = [] { std::cout << "Hello from simple" << std::endl; };
    auto t{ CreateThread(-1, "simple", f) };
    EXPECT_TRUE(t);
    t->join();
}

TEST_F(ThreadWrapperTests, TestCpuAffinity)
{
    cpu_set_t set;
    int possible_cpus{ 0 };
    if (sched_getaffinity(0, sizeof(set), &set) == 0) {
        possible_cpus = CPU_COUNT(&set);// CPU_ISSET(id, &set) tests one ID
    }
    LOG_INFO("Found {:d} number of CPUs", possible_cpus);

    std::vector<std::atomic<size_t>> allocated_cpus(static_cast<size_t>(possible_cpus));
    std::vector<std::thread *> threads(static_cast<size_t>(possible_cpus), nullptr);
    for (size_t i{ 0 }; i < static_cast<size_t>(possible_cpus); i++) {
        auto f = [&allocated_cpus, i] {
            allocated_cpus[i].store(i);
            return;
        };
        threads[i] = CreateThread(static_cast<int>(i), "simple", f);
        EXPECT_TRUE(threads[i]);
    }
    for (size_t i{ 0 }; i < static_cast<size_t>(possible_cpus); i++) {
        threads[i]->join();
        EXPECT_EQ(i, allocated_cpus[i]);
    }
}

TEST_F(ThreadWrapperTests, TestFailedCpuAffinity)
{
    cpu_set_t set;
    int possible_cpus{ 0 };
    if (sched_getaffinity(0, sizeof(set), &set) == 0) {
        possible_cpus = CPU_COUNT(&set);// CPU_ISSET(id, &set) tests one ID
    }
    LOG_INFO("Found {:d} number of CPUs", possible_cpus);

    auto f = [] {
        std::cout <<  "Hello from lambda" << std::endl;
        return;
    };
    EXPECT_FALSE(CreateThread(possible_cpus, "simple", f));
}
