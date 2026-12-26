#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
# With no arguments this still runs the full census on four threads.
# Pod B: bash run_on_runpod.sh --frame-start 4219 --frame-end 8437 --jobs 4
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-4}" OMP_DYNAMIC=FALSE
args=("$@")
open=out/open.tsv
while (( $# )); do
  if [[ "$1" == --open-out ]]; then open="${2:?missing open path}"; fi
  shift 2
done
mkdir -p out
exec >out/run.log 2>&1
: >out/verified.json
: >out/status.json
date -u
g++ -O3 -std=c++20 -fopenmp -Wall -Wextra -UNDEBUG -mpopcnt solve.cpp -o out/solve >out/compiler.log 2>&1
time out/solve "${args[@]}"
time python3 -u verify.py --open-out "$open" 2>&1 | tee out/python.log
date -u
