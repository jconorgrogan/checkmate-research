#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
export PYTHONDONTWRITEBYTECODE=1 S03_LIMIT=3000000
python=../../../.venv/bin/python
if [[ ${1:-full} == full ]]; then
    # Reproduce the pre-continuation pass. Status 2 means there are explicit cutoffs.
    rc=0
    bash run_s03.sh clean || rc=$?
    [[ $rc == 2 ]] && grep -q '^DONE open ' clean/out/solve.log || exit 1
    bash run_s03.sh roots
    "$python" -Bu routes.py
    bash run_s03.sh certify
    "$python" -Bu verify_branches.py | tee out/verify_branches.log
fi
grep -q 'open 0$' out/certify.log
grep -q 'failures=0' out/verify_branches.log
"$python" -Bu finish.py build | tee out/build_ledger.log
bash run_s03.sh export >out/export_run.log 2>&1 &
expid=$!
bash run_s03.sh raw >out/raw_run.log 2>&1 &
rawpid=$!
wait "$expid"
wait "$rawpid"
"$python" -Bu finish.py finish | tee out/summary.log
"$python" -Bu verify.py c1 >out/verify.log 2>&1 &
v1=$!
"$python" -Bu verify_ledger.py >out/integrity.log 2>&1 &
v2=$!
wait "$v1"
wait "$v2"
cat out/verify.log out/integrity.log
"$python" -Bu check_release.py | tee out/closure.log
bash manifest.sh
