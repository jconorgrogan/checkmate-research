#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
clang++ -O3 -std=c++20 -pthread -Wall -Wextra -Werror -UNDEBUG solve.cpp -o out/solve 2>&1 | tee out/compiler.log
