#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-$(nproc)}" OMP_DYNAMIC=FALSE
mkdir -p out
g++ -O3 -std=c++20 -fopenmp -Wall -Wextra -UNDEBUG -mpopcnt solve.cpp -o out/solve 2>&1 | tee out/compiler.log
if [[ -s out/compiler.log ]]; then
    echo "Compiler emitted diagnostics. Check out/compiler.log." >&2
    exit 1
fi
if [[ "${1:-}" == --build-only ]]; then exit 0; fi
python3 -c 'import chess; print("chess",chess.__version__)'
args=(--frame-start 8438 --frame-end 12656 --open-file out/open_shard3.tsv)
: >out/verified.json
: >out/status.json
out/solve "${args[@]}" 2>&1 | tee out/run.log
python3 -u verify.py "${args[@]}" 2>&1 | tee out/python.log
