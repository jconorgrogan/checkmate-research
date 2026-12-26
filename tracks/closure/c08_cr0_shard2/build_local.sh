#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
omp=${LIBOMP_PREFIX:-/opt/homebrew/opt/libomp}
clang++ -O3 -std=c++20 -Xpreprocessor -fopenmp -I"$omp/include" -L"$omp/lib" -lomp \
  -Wall -Wextra -UNDEBUG solve.cpp -o out/solve
