#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p out
export CLANG_MODULE_CACHE_PATH="$PWD/out/clang-cache"
clang++ -std=c++20 -O3 -Wall -Wextra -UNDEBUG -Xpreprocessor -fopenmp -isystem /opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp -I. "${1:-solve.cpp}" -o "${2:-out/solve}"
