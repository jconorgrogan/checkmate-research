#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p out
P=${PYTHON:-/Users/computer/checkmate-work/.venv/bin/python3}
for x in run repair repair5 trace certify; do
    "${CXX:-c++}" -std=c++20 -O3 -pthread -UNDEBUG "$x.cpp" -o "$x"
done
./run > out/log
./repair '' 2 120 >out/log2
./repair 2 3 3000 >out/log3
./repair 3 4 30000 >out/log4
./repair5 4 5 4000 >out/log5
test ! -s out/miss5.tsv
"$P" roots.py >out/roots.log
"$P" gates.py >out/gates.log
./certify >out/certify.log
./trace >out/trace.log
"$P" -u verify.py >out/verify.log
"$P" -u replay.py >out/replay.log
"$P" witness.py 'rnbqkbnr/pppppppp/8/8/3N4/8/PPPPPPPP/RNBQK2R w Kk -' "$(head -1 out/joins.tsv|cut -f2)" "$(grep -m 1 ' b Kk ' out/joins5.tsv|cut -f2)" "$(head -1 out/qq.tsv|cut -f1)" >out/examples.tsv
"$P" finish.py
