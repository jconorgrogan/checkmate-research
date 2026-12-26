#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=$HOME/.cache/uv/wheels-v6/pypi/chess/2.0.0-py3-none-any
python3 compare_runs.py | tee comparison.log
python3 compare_s1.py release/results | tee s1_comparison.log
python3 replay_promotion.py promotion_controls.tsv | tee promotion.log
bash smoke.sh release/results | tee release/compatibility.log
