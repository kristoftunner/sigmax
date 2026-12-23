cmake_minimum_required(VERSION 3.21)
project(sigmax LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Dependencies: OpenSSL from the system, everything else fetched by CPM ----

include(cmake/CPM.cmake)

find_package(OpenSSL 3 REQUIRED)
CPMAddPackage("gh:fmtlib/fmt#11.1.4")
CPMAddPackage(NAME spdlog VERSION 1.15.2 GITHUB_REPOSITORY gabime/spdlog OPTIONS "SPDLOG_FMT_EXTERNAL ON")
CPMAddPackage("gh:wolfpld/tracy@0.13.1")
CPMAddPackage("gh:google/googletest@1.14.0")
CPMAddPackage("gh:p-ranav/argparse@3.2")
CPMAddPackage("gh:nlohmann/json@3.12.0")
CPMAddPackage(
    NAME cpuinfo
    GITHUB_REPOSITORY pytorch/cpuinfo
    GIT_TAG 0d9e8c783663a96e299a6d9ee5ae5bb5ed96e07a
    OPTIONS "CPUINFO_BUILD_TOOLS OFF" "CPUINFO_BUILD_UNIT_TESTS OFF" "CPUINFO_BUILD_MOCK_TESTS OFF"
            "CPUINFO_BUILD_BENCHMARKS OFF")
CPMAddPackage(
    NAME Boost
    VERSION 1.91.0
    URL https://github.com/boostorg/boost/releases/download/boost-1.91.0-1/boost-1.91.0-1-cmake.tar.xz
    URL_HASH SHA256=cc5dc5006ecbdf0051f90979be31b4eee5987d9ae14ae9fb9c03cfa43fa3cdad
    OPTIONS "BOOST_INCLUDE_LIBRARIES json\\\;beast\\\;asio"
    EXCLUDE_FROM_ALL YES)

# Treat third-party headers as system headers so our warnings don't fire inside them.
# (On CMake >= 3.25 this whole function can go: pass SYSTEM YES to each CPMAddPackage instead.)
function(mark_system)
    foreach(target IN LISTS ARGN)
        if(NOT TARGET ${target})
            continue()
        endif()
        get_target_property(aliased ${target} ALIASED_TARGET)
        if(aliased)
            set(target ${aliased})
        endif()
        get_target_property(dirs ${target} INTERFACE_INCLUDE_DIRECTORIES)
        if(dirs)
            set_property(TARGET ${target} PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES ${dirs})
        endif()
        get_target_property(deps ${target} INTERFACE_LINK_LIBRARIES)
        if(deps)
            mark_system(${deps})
        endif()
    endforeach()
endfunction()
mark_system(fmt::fmt spdlog::spdlog Tracy::TracyClient Boost::asio Boost::beast Boost::json GTest::gtest_main
            cpuinfo::cpuinfo argparse::argparse nlohmann_json::nlohmann_json)

# ---- sigmax (warnings apply only to targets defined below) ----

add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wcast-align
    -Woverloaded-virtual
    -Wconversion
    -Wsign-conversion
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
    -Wimplicit-fallthrough)

add_subdirectory(src/sigmax)

add_executable(unit_tests test/mpsc_test.cpp test/binance_api_test.cpp)
target_link_libraries(unit_tests PRIVATE sigmax GTest::gtest_main)

enable_testing()
include(GoogleTest)
gtest_discover_tests(unit_tests)

add_subdirectory(benchmarks)
