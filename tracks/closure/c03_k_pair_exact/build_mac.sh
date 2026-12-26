#!/bin/bash
set -euo pipefail
omp=/opt/homebrew/opt/libomp
clang++ -O3 -std=c++20 -Xpreprocessor -fopenmp -I"$omp/include" -L"$omp/lib" -lomp -Wl,-rpath,"$omp/lib" -Wall -Wextra -Werror -UNDEBUG "$@"
