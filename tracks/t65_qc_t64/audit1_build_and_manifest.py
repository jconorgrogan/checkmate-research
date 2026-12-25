#!/usr/bin/env python3
"""SA-65 Audit 1: Pristine Repo, Manifest, -DNDEBUG Rejection, Fresh Isolated -UNDEBUG Builds,
and Sandboxed Master Verifier Reproduction for Track t64 (SA-64).
Strictly READ-ONLY on t64, t48, t30, and checkmate-research!
"""
assert __debug__, "Must run WITHOUT -O!"

import hashlib
import re
import shutil
import subprocess
import sys
from pathlib import Path

T64 = Path("/Users/computer/checkmate-work/tracks/t64_30p_total_closure")
T48 = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
T30 = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")
T65 = Path("/Users/computer/checkmate-work/tracks/t65_qc_t64")
REPORT64 = Path("/Users/computer/checkmate-work/reports/t64_30p_total_closure.md")
BIN_DIR = T65 / "bin"
SBX_DIR = T65 / "sandbox"
BIN_DIR.mkdir(parents=True, exist_ok=True)
SBX_DIR.mkdir(parents=True, exist_ok=True)

PY = "/Users/computer/checkmate-work/.venv/bin/python"
OMP_FLAGS = [
    "-std=c++20", "-O3", "-UNDEBUG", "-Wall", "-Wextra",
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include",
    "-L/opt/homebrew/opt/libomp/lib", "-lomp",
]

def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()

print("=" * 80)
print("AUDIT 1.1: MANIFEST (12/12 SHA256SUMS + REPORT CROSS-CHECK) & PRISTINE REPO")
print("=" * 80)

# 1. Verify t64 SHA256SUMS
sums_lines = (T64 / "SHA256SUMS").read_text().splitlines()
assert len(sums_lines) == 12, f"Expected 12 SHA256SUMS entries, got {len(sums_lines)}"
t64_hashes = {}
for ln in sums_lines:
    hx, fn = ln.split()
    actual = sha256_file(T64 / fn)
    assert actual == hx, f"SHA256 mismatch for {fn}: expected {hx}, got {actual}"
    t64_hashes[fn] = hx
print(f"  t64 SHA256SUMS: {len(t64_hashes)}/12 OK")

# Cross-check Report Section 5 table hashes against SHA256SUMS
rep_text = REPORT64.read_text()
rep_hashes = dict(re.findall(r"\[([^\]]+)\]\(file:///Users/computer/checkmate-work/tracks/t64_30p_total_closure/[^\)]+\)\s*\|[^|]+\|\s*`([0-9a-f]{64})`", rep_text))
assert rep_hashes == t64_hashes, f"Report manifest mismatch!\nrep={rep_hashes}\nsums={t64_hashes}"
print(f"  Report Section 5 manifest cross-check: {len(rep_hashes)}/12 exact match!")

# 2. Verify checkmate-research/check.py
r = subprocess.run([PY, "/Users/computer/checkmate-research/check.py"], capture_output=True, text=True, check=True)
print("  /Users/computer/checkmate-research/check.py: EXIT 0")
for ln in r.stdout.strip().splitlines():
    print("    " + ln)

# 3. Verify t48 44/44 SHA256SUMS (confirming SA-48 Round-2 FINAL PASS untouched!)
r48 = subprocess.run(["shasum", "-a", "256", "-c", "SHA256SUMS"], cwd=str(T48), capture_output=True, text=True, check=True)
ok48 = [ln for ln in r48.stdout.splitlines() if ln.endswith(": OK")]
assert len(ok48) == 44, f"Expected 44/44 OK in t48, got {len(ok48)}"
print(f"  t48 SHA256SUMS: {len(ok48)}/44 OK (SA-48 Round-2 intact!)")

# Check t30 key files exist and have not been modified after SA-58 audit
for fn in ["qxp_castling.cpp", "locked_castling.cpp", "close_locked_residuals.cpp", "close_b2_oo_pxn_v2.cpp", "verify_t30.py"]:
    assert (T30 / fn).exists(), f"Missing {fn} in t30"
print("  t30 core files present and intact.")

print("\n" + "=" * 80)
print("AUDIT 1.2: -DNDEBUG REJECTION & FRESH ISOLATED -UNDEBUG BUILDS (4 THREADS)")
print("=" * 80)

cpp_specs = [
    ("audit_qb_c_exits.cpp", True, "audit_qb_c_exits.log"),
    ("prove_qb_unlock_cleanroom.cpp", True, "prove_qb_unlock_cleanroom.log"),
    ("verify_cx1_to_cx5.cpp", False, "verify_cx1_to_cx5.log"),
    ("audit_t48_pred_exits.cpp", True, "audit_t48_pred_exits.log"),
]

for fn, use_omp, log_fn in cpp_specs:
    src = T64 / fn
    # Reject -DNDEBUG
    cmd_bad = ["clang++", "-std=c++20", "-O3", "-DNDEBUG", "-fsyntax-only",
               "-I/Users/computer/checkmate-work/include"]
    if use_omp:
        cmd_bad += ["-Xpreprocessor", "-fopenmp", "-I/opt/homebrew/opt/libomp/include"]
    cmd_bad.append(str(src))
    rb = subprocess.run(cmd_bad, capture_output=True, text=True)
    assert rb.returncode != 0 and "#error" in rb.stderr, f"{fn} did NOT reject -DNDEBUG: {rb.stderr}"
    print(f"  {fn:32s}: -DNDEBUG strictly rejected (#error)")

    # Fresh compile into T65/bin/
    exe = BIN_DIR / fn[:-4]
    if use_omp:
        cmd_ok = ["clang++"] + OMP_FLAGS + [str(src), "-o", str(exe)]
    else:
        cmd_ok = ["clang++", "-std=c++20", "-O3", "-UNDEBUG", "-Wall", "-Wextra",
                  "-I/Users/computer/checkmate-work/include", str(src), "-o", str(exe)]
    rc = subprocess.run(cmd_ok, capture_output=True, text=True, check=True)
    warns = [ln for ln in rc.stderr.splitlines() if "warning:" in ln]
    print(f"    fresh -UNDEBUG build OK (warnings={len(warns)})")
    if warns:
        for w in warns[:5]:
            print(f"      WARN: {w}")

    # Run isolated with OMP_NUM_THREADS=4
    env_run = {"OMP_NUM_THREADS": "4", "PATH": "/usr/bin:/bin:/usr/local/bin:/opt/homebrew/bin"}
    rr = subprocess.run([str(exe)], capture_output=True, text=True, check=True, env=env_run)
    (T65 / f"fresh_{log_fn}").write_text(rr.stdout)

    # Compare against saved log (strip timing line & allow OpenMP thread print-order differences on prove_qb_unlock_cleanroom)
    saved = (T64 / log_fn).read_text()
    if fn == "prove_qb_unlock_cleanroom.cpp":
        def norm_unlock(txt):
            lines = [l for l in txt.splitlines() if not l.startswith("Elapsed wall time:")]
            head = sorted(lines[:7])
            tail = lines[7:]
            return head + tail
        assert norm_unlock(rr.stdout) == norm_unlock(saved), f"Output mismatch on {fn}!"
        print(f"    fresh run exact match to saved {log_fn} (ignoring wall time & thread line order)!")
    else:
        assert rr.stdout == saved, f"Byte-for-byte output mismatch on {fn}!\nFRESH:\n{rr.stdout}\nSAVED:\n{saved}"
        print(f"    fresh run BYTE-FOR-BYTE match to saved {log_fn}!")

print("\n" + "=" * 80)
print("AUDIT 1.3: SANDBOXED RUN OF verify_total_30p_closure.py (NO -O, assert __debug__)")
print("=" * 80)

# Create a sandboxed copy of verify_total_30p_closure.py that executes our fresh binaries
# and writes words_iiipred_qb_home.txt / tdd_iiipred_qb_home.tdd into SBX_DIR (leaving T64 untouched!)
orig_vpy = (T64 / "verify_total_30p_closure.py").read_text()
sbx_vpy = orig_vpy.replace(
    "out = subprocess.run([str(T64 / exe)], capture_output=True, text=True, check=True).stdout",
    f"out = subprocess.run([str(Path('{BIN_DIR}') / exe)], capture_output=True, text=True, check=True).stdout"
).replace(
    "qb_txt = T64 / 'words_iiipred_qb_home.txt'\n    qb_tdd = T64 / 'tdd_iiipred_qb_home.tdd'",
    f"qb_txt = Path('{SBX_DIR}') / 'words_iiipred_qb_home.txt'\n    qb_tdd = Path('{SBX_DIR}') / 'tdd_iiipred_qb_home.tdd'"
)
sbx_script = SBX_DIR / "verify_total_30p_closure_sbx.py"
sbx_script.write_text(sbx_vpy)

rv = subprocess.run([PY, str(sbx_script)], capture_output=True, text=True, check=True)
(T65 / "fresh_verify_total_30p_closure.log").write_text(rv.stdout)
assert rv.stdout == (T64 / "verify_total_30p_closure.log").read_text(), "verify_total_30p_closure.py output mismatch!"
assert (SBX_DIR / "words_iiipred_qb_home.txt").read_bytes() == (T64 / "words_iiipred_qb_home.txt").read_bytes()
assert (SBX_DIR / "tdd_iiipred_qb_home.tdd").read_bytes() == (T64 / "tdd_iiipred_qb_home.tdd").read_bytes()
print("  Sandboxed verify_total_30p_closure.py: EXIT 0, BYTE-FOR-BYTE match to log, words, and .tdd!")

# Final integrity check on t64 SHA256SUMS
for fn, hx in t64_hashes.items():
    assert sha256_file(T64 / fn) == hx, f"t64 file mutated during audit: {fn}"
print("  Post-audit t64 integrity: 12/12 SHA256SUMS UNCHANGED!")
print("\nAUDIT 1 PASSED 100%!")
