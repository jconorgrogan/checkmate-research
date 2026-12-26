#!/bin/sh
set -eu
cd "$(dirname "$0")"
export TMPDIR="$PWD" CLANG_MODULE_CACHE_PATH="$PWD/modules" PYTHONDONTWRITEBYTECODE=1
python3 instrument.py
cp ../../../phase5/s04_cr0_exhaustive_closure/{eden.txt,reference.tsv,cases.tsv} .
clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Wno-unqualified-std-cast-call -UNDEBUG -I../pod_b_shards/c07/src rescan.cpp -o rescan
./rescan --threads 6 --out-dir census
