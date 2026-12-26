#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
export OMP_NUM_THREADS=4 OMP_THREAD_LIMIT=4 OMP_DYNAMIC=FALSE PYTHONDONTWRITEBYTECODE=1
mkdir -p out
stage=${1:-all}
case "$stage" in all|solve|castles|verify|prior|resume|joined|roots|clean|export|branches|raw|certify) ;; *) exit 64;; esac
cc=(clang++ -std=c++20 -O3 -mcpu=native -Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp -UNDEBUG -Wall -Wextra -I../../t20_cleanroom_qc)
if [[ $stage == solve || $stage == all ]]; then
    test -s input/r2_full.tsv
    "${cc[@]}" solve.cpp -o out/solve 2>&1 | tee out/build.log
    out/solve "${S03_LIMIT:-3000000}" 2>&1 | tee out/solve.log
    cat out/summary.tsv
fi
if [[ $stage == castles || $stage == all || $stage == prior || $stage == joined ]]; then
    "${cc[@]}" castles.cpp -o out/castles 2>&1 | tee out/build_castles.log
    out/castles "$stage" 2>&1 | tee out/"$stage"_castles.log
fi
if [[ $stage == verify || $stage == all || $stage == joined ]]; then
    ../../../.venv/bin/python -Bu verify.py "$stage" 2>&1 | tee out/verify.log
fi
if [[ $stage == resume ]]; then
    "${cc[@]}" resume.cpp -o out/resume
    out/resume 2>&1 | tee out/resume.log
fi
if [[ $stage == roots ]]; then
    "${cc[@]}" roots.cpp -o out/recheck
    out/recheck "${S03_LIMIT:-3000000}" 2>&1 | tee out/recheck.log
fi
if [[ $stage == clean ]]; then
    mkdir -p clean/out
    test -e clean/input || ln -s ../input clean/input
    "${cc[@]}" -DC1_CLEAN solve.cpp -o clean/out/solve 2>&1 | tee clean/out/build.log
    cd clean
    out/solve "${S03_LIMIT:-3000000}" 2>&1 | tee out/solve.log
fi
if [[ $stage == export ]]; then
    "${cc[@]}" export.cpp -o out/export
    out/export 2>&1 | tee out/export.log
fi
if [[ $stage == branches ]]; then
    "${cc[@]}" branches.cpp -o out/branches
    out/branches "${S03_LIMIT:-3000000}" "${C1_BASE:-out/mixed.bin}" ${REFINE:+"$REFINE"} 2>&1 | tee out/branches.log
fi
if [[ $stage == raw ]]; then
    "${cc[@]}" raw.cpp -o out/raw
    out/raw "${C1_BASE:-out/mixed.bin}" "${RAW_LIST:-out/raw-all.txt}" "${S03_LIMIT:-3000000}" "${RAW_RESULT:-out/raw-results.tsv}" 2>&1 | tee out/raw.log
fi
if [[ $stage == certify ]]; then
    "${cc[@]}" certify.cpp -o out/certify
    out/certify 2>&1 | tee out/certify.log
fi
