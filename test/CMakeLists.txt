add_executable(
    unit_tests
    binance_api_test.cpp
    mempool_test.cpp
    thread_wrapper_test.cpp
    mpsc_test.cpp
    fatal_exit_test.cpp)
target_link_libraries(unit_tests PRIVATE sigmax GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(unit_tests)
