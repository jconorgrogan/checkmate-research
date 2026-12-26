#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export LC_ALL=C OMP_NUM_THREADS=4 OMP_DYNAMIC=FALSE
py=../../../.venv/bin/python
mkdir -p out smoke
bash build_mac.sh >out/compiler.log 2>&1
test ! -s out/compiler.log
out/solve --regressions-only | tee out/regressions.log
"$py" -B verify.py --regressions-only | tee -a out/regressions.log
bash build_mac.sh test_rules.cpp out/test_rules >out/rules_compiler.log 2>&1
test ! -s out/rules_compiler.log
out/test_rules <rule_cases.tsv >out/rules.log
tail -2 out/rules.log
"$py" -B verify.py --regressions-only --rules | tee -a out/rules.log
smoke_range(){
  local args=(--frame-start "$1" --frame-end "$2" --open-file "out/$3")
  local dest="smoke/$1-$2"
  mkdir -p "$dest"
  out/solve "${args[@]}" | tee out/run.log
  "$py" -B verify.py "${args[@]}" | tee out/python.log
  cp out/{compiler.log,regression.tsv,prefixes.tsv,examples.tsv,frames.tsv,seeds.tsv,returns.tsv,run.log,python.log,status.json,verified.json} "out/$3" "$dest/"
}
smoke_range 0 29 open.tsv
smoke_range 8694 8703 open.tsv
smoke_range 8438 8447 open_shard3.tsv
