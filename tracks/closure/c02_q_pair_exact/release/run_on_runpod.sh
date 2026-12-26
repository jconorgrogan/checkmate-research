#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export TMPDIR="$PWD" PYTHONDONTWRITEBYTECODE=1 OMP_DYNAMIC=FALSE
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-$(nproc)}"
export OMP_WAIT_POLICY="${OMP_WAIT_POLICY:-PASSIVE}"
CXX=${CXX:-g++}
PYTHON=${PYTHON:-python3}
case "$*" in
  ""|--legal-only|--core|--s1) ;;
  --limit\ *) [[ $# == 2 && $2 =~ ^[1-9][0-9]{0,3}$ && $2 -le 1264 ]] || exit 64 ;;
  *) echo "Usage: $0 [--core | --s1 | --limit N | --legal-only]" >&2; exit 64 ;;
esac
mkdir -p results bin
printf 'INCOMPLETE\n' > results/state
: > results/summary.json
: > results/status.txt
: > results/deferred.tsv
trap 'echo "INCOMPLETE $LINENO" > results/state' ERR
SECONDS=0
{
  "$CXX" --version
  "$PYTHON" -c 'import chess,sys; print(sys.version,chess.__version__)'
  echo "OMP_NUM_THREADS=$OMP_NUM_THREADS OMP_WAIT_POLICY=$OMP_WAIT_POLICY"
  sha256sum *.hpp audit.cpp verify.py run_on_runpod.sh
} | tee results/environment.txt
"$PYTHON" -u verify.py --early 2>&1 | tee results/early.txt
"$CXX" -std=c++20 -march=native -O3 -UNDEBUG -fopenmp -Wall -Wextra audit.cpp -o bin/audit 2>&1 | tee results/compiler.txt
bin/audit "$@" 2>&1 | tee results/run.txt
if [[ ${1:-} == --s1 || ${1:-} == --core || ${1:-} == --limit ]]; then
  echo "SAMPLE ONLY $* in ${SECONDS}s" | tee results/state
  exit 0
fi
"$PYTHON" -u verify.py 2>&1 | tee results/python.txt
echo "Fixed-mask checks passed ${1:---raw} in ${SECONDS}s" | tee results/state
cat results/summary.json
