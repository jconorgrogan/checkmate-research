#!/bin/bash
# Reconcile the already ingested C1 bundle, rebuild both castling censuses.
set -eu
cd "$(dirname "$0")"
export LC_ALL=C
py=/Users/computer/checkmate-work/.venv/bin/python
"$py" -Bu extras.py >out/extras.log
./check out/dense.final.tsv out/ext.final.tsv out/delta.final.tsv >out/final.check
"$py" -Bu verify.py base dense >out/verify.dense
"$py" -Bu reconcile_final.py >out/reconcile.log
"$py" -Bu raw_dense.py >out/raw_dense.log
"$py" -Bu raw_sparse.py >out/raw_sparse.log
"$py" -Bu publish.py >out/publish.log
cat out/publish.log
