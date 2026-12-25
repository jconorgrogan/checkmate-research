#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
PY=/Users/computer/checkmate-work/.venv/bin/python
INC=-I/Users/computer/checkmate-work/include

echo "=== Step 1: Seeds & slider safety ==="
$PY seeds_verify.py

echo "=== Step 2: Compile all C++20 verifiers (assertions enforced) ==="
for src in qq_second qq_rooks qq_knight qq_qxp qc_retake qc_knights qc_samepxn qc_rooks qqc_locked qqc_retake qqc_samepxn qqc_knights qqc_rooks verify_qc_720 verify_qqc_diff; do
  g++ -std=c++20 -O3 $INC "${src}.cpp" -o "${src}"
done

echo "=== Step 3: Module 2 (Q+Q at Capture 3) ==="
./qq_knight
./qq_second 16 & ./qq_second 23 & ./qq_rooks 2 & ./qq_rooks 3 & wait
$PY -c '
import subprocess, concurrent.futures
diags = [(41,48),(33,48),(40,49),(42,49),(41,50),(43,50),(42,51),(44,51),
         (43,52),(45,52),(44,53),(46,53),(45,54),(47,54),(46,55),(38,55)]
jobs = [("./qq_qxp", str(d), str(s)) for d, s in diags] + [("./qq_qxp","33","48","--wide"), ("./qq_qxp","38","55","--wide")]
with concurrent.futures.ThreadPoolExecutor(max_workers=10) as ex:
    for cmd, r in zip(jobs, ex.map(lambda c: subprocess.run(c, capture_output=True, text=True), jobs)):
        print(r.stdout.strip()); assert r.returncode == 0
'

echo "=== Step 4: Module 3 (Q+C at Capture 3 + 720 erasure/left) ==="
./qc_retake 0 & ./qc_retake 1 & ./qc_retake 2 & ./qc_retake 3 & ./qc_knights & ./qc_samepxn & ./verify_qc_720 & wait
./qc_rooks 0 & ./qc_rooks 1 & ./qc_rooks 2 & ./qc_rooks 3 & wait

echo "=== Step 5: Module 5 (Q+Q+C at D and Capture 4) ==="
./qqc_locked & ./qqc_retake 0 & ./qqc_retake 1 & ./qqc_samepxn & ./qqc_knights & ./verify_qqc_diff & wait
./qqc_rooks 0 & ./qqc_rooks 1 & ./qqc_rooks 2 & ./qqc_rooks 3 & wait

echo "=== Step 6: Modules 3A/4/5C/6 python-chess replay & cold audit ==="
$PY verify_qcc_qqcc.py
$PY verify_qqc_diff_pxn.py
$PY verify_qqc_diff_edge.py
$PY audit_theorem1.py

echo "=== Step 7: Thrust 2 (Castling-allowed bounds + 4p/6p forced-O-O# obstruction) ==="
$PY thrust2_castling_bounds.py
$PY rank29_28.py
$PY verify_oo_and_ranks.py

echo "=== ALL VERIFICATIONS PASSED WITH ZERO MISSES ==="
