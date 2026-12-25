"""Read-only rerun of t02_interruption13/verify_t02.py (NEVER modifies t02_interruption13/)."""
import json
import sys
from pathlib import Path

assert __debug__, "Must run WITHOUT -O!"

SRC = Path("/Users/computer/checkmate-work/tracks/t02_interruption13/verify_t02.py").read_text()
OUT_PATH = Path("/Users/computer/checkmate-work/tracks/t39_qc_t02/repro_verified_summary.json")
ORIG_PATH = Path("/Users/computer/checkmate-work/tracks/t02_interruption13/verified_summary.json")

target_line = '(TRACK_DIR / "verified_summary.json").write_text(json.dumps(cert, indent=2))'
assert target_line in SRC, "Expected write line not found in verify_t02.py"
patched = SRC.replace(
    target_line,
    f'Path("{OUT_PATH}").write_text(json.dumps(cert, indent=2))'
)

ns = {"__name__": "__main__", "__file__": str(Path("/Users/computer/checkmate-work/tracks/t02_interruption13/verify_t02.py"))}
exec(compile(patched, "verify_t02_readonly_copy", "exec"), ns)

orig = json.loads(ORIG_PATH.read_text())
repro = json.loads(OUT_PATH.read_text())
orig_cmp = {k: v for k, v in orig.items() if k != "verified_seconds"}
repro_cmp = {k: v for k, v in repro.items() if k != "verified_seconds"}
assert orig_cmp == repro_cmp, f"MISMATCH between original and reproduced verified_summary.json!\nORIG={orig_cmp}\nREPRO={repro_cmp}"
print("\n[SA-39 VERIFY] EXACT BYTE-FOR-BYTE SEMANTIC MATCH WITH t02_interruption13/verified_summary.json (excluding verified_seconds)!")
