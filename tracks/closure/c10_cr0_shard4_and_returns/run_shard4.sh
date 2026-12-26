#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
threads=${THREADS:-4}
export OMP_NUM_THREADS="$threads" OMP_DYNAMIC=FALSE
mkdir -p out
exec > >(tee out/run.log) 2>&1
: >out/verified.json
g++ -O3 -std=c++20 -pthread -fopenmp -Wall -Wextra -UNDEBUG -mpopcnt solve.cpp -o out/solve 2>&1 | tee out/compiler.log
out/solve --mode regress
out/solve --mode returns --threads "$threads"
out/solve --mode boundary --threads "$threads"
out/solve --mode shard --frame-lo 12657 --frame-hi 16874 --threads "$threads" --open-out out/open_shard4.tsv
python3 -u verify.py --mode all --workers "$threads" 2>&1 | tee out/python.log
