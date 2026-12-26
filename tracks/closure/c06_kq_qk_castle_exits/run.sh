#!/bin/bash
set -eu
cd "$(dirname "$0")"
W=$HOME/checkmate-work
S=$W/tracks/phase5/s03_kq_qk_and_castling_closure
py=$W/.venv/bin/python
mkdir -p out regen/out
for path in input regen/input; do test -d "$path" || ln -s "$S/input" "$path"; done
case "${1:-all}" in
build|all)
    for src in baseline sparse improve check; do bash build.sh "$src.cpp" -o "$src"; done
    bash build.sh core.cpp -o core_check
    bash build.sh "$S/solve.cpp" -o regen/solve
    ;;
esac
case "${1:-all}" in
regen|all)
    (cd regen; code=0; ./solve 500000 >out/solve.log 2>&1 || code=$?; test "$code" = 2 || test "$code" = 0)
    ;;
esac
case "${1:-all}" in
dense|all)
    ./core_check >out/core.log
    ./sparse dense >out/dense.log
    ./improve out/dense.tsv out/dense.final.tsv >out/improve.log
    "$py" -Bu verify.py base dense >out/verify.dense
    ;;
esac
case "${1:-all}" in
ext|all)
    "$py" -B roots.py
    "$py" -B long.py
    ./check >out/long.log
    ./improve out/roots.tsv out/roots2.tsv >out/root.log
    "$py" -Bu verify_touch.py >out/verify.touch
    "$py" -Bu beyond.py >out/beyond.log
    ./check out/beyond.tsv >>out/beyond.log
    ./baseline regen/out/mixed.bin >out/baseline.log
    ./sparse ext out/baseline.bin >out/ext.log
    ./improve out/ext.tsv out/ext.improved.tsv 1 >out/ext.improve
    "$py" -B finish.py ext >out/ext.final.log
    "$py" -Bu extras.py >out/extras.log
    ./check out/dense.final.tsv out/ext.final.tsv >out/ext.check
    "$py" -Bu verify.py ext >out/verify.ext
    "$py" -B ledger.py >out/ledger.log
    ;;
ingest) shift; "$py" -Bu ingest.py "$@";;
esac
