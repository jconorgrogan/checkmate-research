#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
PY=/Users/computer/checkmate-work/.venv/bin/python
P=/Users/computer/checkmate-work/tracks/phase2/p2_10
"$PY" -B -c 'import chess,sys; assert __debug__ and chess.__version__=="2.0.0" and sys.version_info[:3]==(3,12,7)'
"$PY" -B opening.py > opening.log
"$PY" -B extend.py > follow.log
"$PY" -B captures.py > captures.log
"$PY" -B forced.py > forced.log
"$PY" -B full.py > full.log
"$PY" -B prepay.py > prepay.log
"$PY" -B audit.py > audit.log
"$PY" -B stress.py > stress.log
"$PY" -B castles.py > castles.log
"$PY" -B "$P/audit_f4_mechanisms.py" > p2.log
"$PY" -B "$P/crosscheck_pychess_1000.py" --jsonl "$P/sample_1000_fide_games.jsonl" --report samples.log > samples.stdout
"$PY" -B totals.py > totals.log
