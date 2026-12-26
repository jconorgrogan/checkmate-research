#!/bin/sh
set -eu
export PYTHONDONTWRITEBYTECODE=1 TMPDIR="$PWD"
PY=../../../.venv/bin/python
./audit 0 9 3 >audit.log 2>&1 &
pid=$!
"$PY" local_batch.py 6
wait "$pid"
"$PY" validate_local.py 6
