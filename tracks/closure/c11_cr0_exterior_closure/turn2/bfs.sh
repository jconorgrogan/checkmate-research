#!/bin/bash
set -eu
cd "$(dirname "$0")"
export TMPDIR="$PWD" CLANG_MODULE_CACHE_PATH="$PWD/modules" OMP_NUM_THREADS=3
sed -e 's/std::atomic_ref<u64> w(bs\[idx >> 6\]);/u64 *w = \&bs[idx >> 6];/' -e 's/w.load(std::memory_order_relaxed)/__atomic_load_n(w,__ATOMIC_RELAXED)/' -e 's/w.fetch_or(mask, std::memory_order_relaxed)/__atomic_fetch_or(w,mask,__ATOMIC_RELAXED)/' -e 's/int wq\[2\], bq\[2\], nwq\[2\], nbq\[2\];/int wq[2]{}, bq[2]{}, nwq[2]{}, nbq[2]{};/' ../../../phase2/p2_12/cr_c0w1_bfs.cpp >interior.cpp
omp=/opt/homebrew/opt/libomp
clang++ -O3 -std=c++20 -UNDEBUG -Xpreprocessor -fopenmp -I"$omp/include" -L"$omp/lib" -lomp interior.cpp -o interior
./interior
