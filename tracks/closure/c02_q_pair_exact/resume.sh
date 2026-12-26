#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export TMPDIR="$PWD"
mkdir -p bin results
LIBOMP=${LIBOMP:-/opt/homebrew/opt/libomp}
clang++ -std=c++20 -mcpu=native -O3 -UNDEBUG -Xpreprocessor -fopenmp \
  -I"$LIBOMP/include" -L"$LIBOMP/lib" -lomp -Wall -Wextra resume.cpp -o bin/resume
