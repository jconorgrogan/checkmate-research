#!/bin/sh
set -eu
cd "$(dirname "$0")"
export TMPDIR="$PWD" CLANG_MODULE_CACHE_PATH="$PWD/modules" PYTHONDONTWRITEBYTECODE=1
python3 prepare.py
mkdir -p out
for unit in "${@:-c11_solver}"; do
  "${CXX:-clang++}" -std=c++20 -O3 -pthread -Wall -Wextra -Wno-unqualified-std-cast-call -UNDEBUG -I../../phase5/s04_cr0_exhaustive_closure "$unit.cpp" -o "$unit"
done
