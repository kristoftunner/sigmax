#!/bin/bash
# Format all tracked C++ sources (clang-format) and CMake files (cmake-format, if installed).
set -euo pipefail
cd "$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"

git ls-files '*.cpp' '*.cc' '*.cxx' '*.h' '*.hpp' '*.hh' | xargs clang-format -i
if command -v cmake-format >/dev/null; then
    git ls-files 'CMakeLists.txt' '*.cmake' | xargs cmake-format -i
fi
