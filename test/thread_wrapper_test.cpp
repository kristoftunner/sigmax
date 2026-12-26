#include <gtest/gtest.h>

#include "thread_wrapper.hpp"

using namespace sigmax;

TEST(ThreadWrapper, TestSimpleThreadWrapper)
{
    auto f = [] { std::cout << "Hello from simple" << std::endl; };
    auto t{ CreateThread(-1, "simple", [] { std::cout << "Hello wordl" << std::endl; }) };
    EXPECT_TRUE(t);
    t->join();
}
void ExampleFunc(int a, int b, bool sleep)
{
    std::cout << "Hello from ExampleFunc: " << a << " " << b << " " << sleep << std::endl;
    if (sleep) {
        using namespace std::literals::chrono_literals;
        std::this_thread::sleep_for(1s);
    }

    std::cout << "ExampleFuncEnd" << std::endl;
}
TEST(ThreadWrapper, TestSimpleWithInputs)
{
    auto t{ CreateThread(-1, "ExampleFunc", ExampleFunc, 1, 2, true) };
    EXPECT_TRUE(t);
    t->join();
}
