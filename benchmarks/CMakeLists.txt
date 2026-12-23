add_executable(benchmark_test mpsc_queue_benchmark.cpp benchmark_utils.cpp)
target_link_libraries(benchmark_test PRIVATE sigmax cpuinfo::cpuinfo argparse::argparse nlohmann_json::nlohmann_json)
