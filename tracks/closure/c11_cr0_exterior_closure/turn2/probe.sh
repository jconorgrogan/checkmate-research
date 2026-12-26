#!/bin/bash
set -eu
cd "$(dirname "$0")"
export TMPDIR="$PWD" CLANG_MODULE_CACHE_PATH="$PWD/modules" PYTHONDONTWRITEBYTECODE=1
for j in 7 9 10; do
  d=$(printf 'c%02d' "$j")
  clang++ -std=c++20 -O2 -pthread -Wno-unqualified-std-cast-call -Wno-return-type -UNDEBUG -I/opt/homebrew/opt/libomp/include -I../pod_b_shards/$d/src -DSHARD=$j probe.cpp -o probe -L/opt/homebrew/opt/libomp/lib -lomp
  ./probe
done
