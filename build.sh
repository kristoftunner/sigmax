#!/usr/bin/env bash
# Configure and build with a CMake preset.
# Usage: ./build.sh [debug|release|asan] [extra args for cmake --build, e.g. --target unit_tests]
# The compiler defaults to gcc-13; override with e.g. CC=clang CXX=clang++ ./build.sh
# (CMake only reads CC/CXX when a build directory is first configured; delete build/<preset> to switch.)
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"

preset="${1:-debug}"
shift $(($# > 0 ? 1 : 0))

export CC="${CC:-gcc-13}"
export CXX="${CXX:-g++-13}"

cmake --preset "${preset}"
cmake --build --preset "${preset}" -j "$@"
