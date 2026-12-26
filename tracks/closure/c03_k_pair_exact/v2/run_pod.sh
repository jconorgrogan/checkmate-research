#!/usr/bin/env bash
set -euo pipefail
src="$(cd -- "$(dirname -- "$0")" && pwd)"
mode="${1:-full}"
case "$mode" in
    full) dest="$src" ;;
    plan|smoke|core) dest="$src/runs/$mode-$(date +%Y%m%d-%H%M%S)" ;;
    *) echo "Usage: $0 [plan|smoke|core|full]" >&2; exit 2 ;;
esac
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-$(nproc)}" OMP_DYNAMIC=FALSE PYTHONDONTWRITEBYTECODE=1
export MALLOC_ARENA_MAX="${MALLOC_ARENA_MAX:-8}"
python="${PYTHON:-python3}"
mkdir -p "${C3_RUN_DIR:-$dest}"
cd "${C3_RUN_DIR:-$dest}"
if ! mkdir out; then
    echo 'Use a fresh C3_RUN_DIR to preserve the existing run.' >&2
    exit 2
fi
echo "Run directory $PWD, mode $mode, OMP_NUM_THREADS=$OMP_NUM_THREADS"
if [[ "$mode" != plan ]]; then
    "$python" -c 'import chess,sys; assert sys.version_info >= (3,10); print("Python",sys.version,"chess",chess.__version__)'
fi
"${CXX:-g++}" -O3 -std=c++20 -fopenmp -Wall -Wextra -Werror -UNDEBUG -march=native \
    -I"$src" "$src/solve.cpp" -o out/solve 2>&1 | tee out/build.log
out/solve "$mode" 2>&1 | tee out/solve.log
if [[ "$mode" != plan ]]; then
    cat out/status.tsv
    "$python" -u "$src/verify.py" "$mode" 2>&1 | tee out/verify.log
fi
if [[ "$mode" == full ]]; then
    cat out/summary.tsv
    (cd out && sha256sum exterior.bin exterior_castles.tsv castle_open.tsv core.tsv status.tsv summary.tsv result.json > SHA256SUMS)
fi
