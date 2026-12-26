#!/usr/bin/env bash
# Additional local testing only. Never emits the release summary or state.
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONPATH="$HOME/.cache/uv/wheels-v6/pypi/chess/2.0.0-py3-none-any" PYTHONDONTWRITEBYTECODE=1
python3 -B -u - "$@" <<'PY'
import sys
from pathlib import Path
import chess
import verify
if not __debug__ or chess.__version__ != '2.0.0':
    raise RuntimeError('This additional offline check uses the cached chess 2.0.0')
print('Offline compatibility check only', chess.__version__)
verify.smoke()
if len(sys.argv) == 2:
    verify.D=Path(sys.argv[1])
    print(verify.main())
PY
