# sigmax

[![ci](https://github.com/kristoftunner/sigmax/actions/workflows/ci.yml/badge.svg)](https://github.com/kristoftunner/sigmax/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/kristoftunner/sigmax/branch/master/graph/badge.svg)](https://codecov.io/gh/kristoftunner/sigmax)
[![CodeQL](https://github.com/kristoftunner/sigmax/actions/workflows/codeql-analysis.yml/badge.svg)](https://github.com/kristoftunner/sigmax/actions/workflows/codeql-analysis.yml)

## About sigmax



## Building

Requirements: CMake >= 3.21, gcc-13 (C++23), and system OpenSSL (`sudo apt install build-essential g++-13 libssl-dev`).
Every other dependency (Boost, fmt, spdlog, Tracy, GoogleTest, ...) is fetched by CPM at configure time and cached in `~/.cache/CPM`.

```sh
./build.sh debug                 # or: release, asan; builds with gcc-13 unless CC/CXX are set
ctest --preset debug
```

Binaries land in `build/<preset>/`: `unit_tests`, `benchmarks/benchmark_test` and `src/sigmax/sigmax_app`.
The `asan` preset builds with AddressSanitizer + UBSan; for anything else (e.g. `-Werror`) pass `-DCMAKE_CXX_FLAGS=...`.

Format sources with `scripts/format.sh`.
