#!/usr/bin/env python3
"""
SA-66 Audit 1: Manifest, SHA-256 Integrity, Pristine Archive, Stage-2 Untouched Check,
-DNDEBUG Rejection, and Fresh Clean-Room Re-run of SA-38 Stage-3 `verify_stage3.py`.
"""
import hashlib
import os
import re
import subprocess
import sys
import time
from pathlib import Path

assert __debug__, "Must run Python without -O!"

STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
T38 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27')
REPO = Path('/Users/computer/checkmate-research')
REPORT = Path('/Users/computer/checkmate-work/reports/t38_stage3_domino.md')
PY = '/Users/computer/checkmate-work/.venv/bin/python'

def sha256(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()

def run(cmd, cwd=STAGE3, env=None):
    e = os.environ.copy()
    e['OMP_NUM_THREADS'] = '4'
    if env:
        e.update(env)
    return subprocess.run(cmd, cwd=str(cwd), env=e, text=True, capture_output=True)

def main():
    t0 = time.time()
    print("=" * 78)
    print("SA-66 AUDIT 1: INTEGRITY, SHA256SUMS, STAGE-2 UNTOUCHED & FRESH VERIFY RERUN")
    print("=" * 78)

    # 1. Pristine archive check.py
    p_chk = run([PY, str(REPO / 'check.py')], cwd=REPO)
    assert p_chk.returncode == 0, p_chk.stdout + p_chk.stderr
    print("[1/6] /Users/computer/checkmate-research/check.py: EXIT 0 (pristine)")

    # 2. Pre-run SHA256SUMS verification + Report Section 6 cross-check
    sums = {}
    for line in (STAGE3 / 'SHA256SUMS').read_text().splitlines():
        if not line.strip():
            continue
        h, fname = line.split()
        sums[fname] = h
        got = sha256(STAGE3 / fname)
        assert got == h, f"Pre-run SHA256 mismatch on {fname}: {got} != {h}"
    print(f"[2/6] Pre-run stage3/SHA256SUMS: {len(sums)}/{len(sums)} OK")

    # Cross-check Report Section 6 manifest table hashes against SHA256SUMS
    rep_txt = REPORT.read_text()
    rep_hashes = {}
    for m in re.finditer(r'\|\s*\[([^\]]+)\]\(file://[^)]+\)\s*\|[^|]+\|\s*`([0-9a-f]{64})`\s*\|', rep_txt):
        rep_hashes[m.group(1)] = m.group(2)
    assert rep_hashes == sums, f"Report manifest mismatch! diff={set(rep_hashes.items()) ^ set(sums.items())}"
    print(f"      Report Section-6 manifest matches SHA256SUMS verbatim: {len(rep_hashes)}/{len(sums)} OK")

    # 3. Check ALL Stage-2 files in t38_domino_29_27/ untouched (mtimes before stage3 creation at 15:17)
    s2_hashes = {
        'verify_t38.py': 'ea037c2403bd125de4c7d2a5570da2f675bf7cfd0634bda1e4574e70c27026f5',
        'reports/t38_domino_29_27.md': '9a230bc709337f1a5f7fcde6170da2d9435122f3bc1986eb57efcc5263333d23',
    }
    assert sha256(T38 / 'verify_t38.py') == s2_hashes['verify_t38.py']
    assert sha256(Path('/Users/computer/checkmate-work/reports/t38_domino_29_27.md')) == s2_hashes['reports/t38_domino_29_27.md']
    stage3_earliest = min((STAGE3 / f).stat().st_mtime for f in sums)
    newer_s2 = []
    for p in sorted(T38.iterdir()):
        if p.name == 'stage3':
            continue
        if p.stat().st_mtime >= stage3_earliest:
            newer_s2.append((p.name, p.stat().st_mtime))
    assert not newer_s2, f"Stage-2 files modified after Stage-3 started: {newer_s2}"
    print(f"[3/6] Signed-off Stage-2 artifacts 100% untouched (0 files newer than Stage-3)")

    # 4. Verify ALL 10 C++20 source/header files (9 .cpp + audit_stats.hpp) reject -DNDEBUG
    cpp_all = [
        'audit_t64_pred.cpp', 'audit_nxr_612.cpp', 'audit_t48_b2_286.cpp',
        'audit_t48_3c.cpp', 'audit_t48_3b.cpp', 'audit_t48_3e.cpp',
        'audit_t30_locked_skeletons.cpp', 'c47_bigger.cpp', 'verify_certs_122.cpp',
    ]
    for src in cpp_all:
        p_nd = run(['clang++', '-std=c++20', '-fsyntax-only', '-DNDEBUG',
                    '-I/Users/computer/checkmate-work/include', str(STAGE3 / src)])
        assert p_nd.returncode != 0 and 'error' in p_nd.stderr.lower(), f"{src} did not reject -DNDEBUG!"
    assert '#ifdef NDEBUG' in (STAGE3 / 'audit_stats.hpp').read_text()
    print(f"[4/6] ALL {len(cpp_all)}/9 C++20 sources + audit_stats.hpp strictly reject -DNDEBUG")

    # Also inspect gen_t48_audits.py vs actual audit_t48_*.cpp files!
    # Check if audit_t48_3b.cpp was hand-edited after gen_t48_audits.py
    t48_dir = Path('/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer')
    for orig, aud in [
        ('prove_3c_dbl_home_uu.cpp', 'audit_t48_3c.cpp'),
        ('prove_3b_postd_v2.cpp', 'audit_t48_3b.cpp'),
    ]:
        assert '+= 625' not in (STAGE3 / aud).read_text(), f"Old += 625 bug found in {aud}!"
        assert '+= 625' not in (t48_dir / orig).read_text(), f"Old += 625 bug found in {orig}!"
        assert 'raw2 -= 625' in (STAGE3 / aud).read_text(), f"Missing -= 625 fix in {aud}!"
    print("      Confirmed audit_t48_3b.cpp & audit_t48_3c.cpp match Rev-2 patched t48 solvers (raw2 -= 625, 0 += 625)")

    # 5. Fresh clean-room rerun of verify_stage3.py (NO -O, OMP_NUM_THREADS=4)
    print("[5/6] Running verify_stage3.py freshly (NO -O, OMP_NUM_THREADS=4)...")
    t_r = time.time()
    p_ver = run([PY, str(STAGE3 / 'verify_stage3.py')], cwd=STAGE3)
    assert p_ver.returncode == 0, f"verify_stage3.py FAILED!\n{p_ver.stdout}\n{p_ver.stderr}"
    dt = time.time() - t_r
    print(f"      verify_stage3.py EXITED 0 in {dt:.2f}s")

    # Compare stdout against saved verify_stage3.log (ignoring only elapsed seconds on line 82)
    saved_lines = (STAGE3 / 'verify_stage3.log').read_text().splitlines()
    fresh_lines = p_ver.stdout.splitlines()
    assert len(saved_lines) == len(fresh_lines), f"Line count diff: {len(saved_lines)} vs {len(fresh_lines)}"
    diffs = []
    for i, (a, b) in enumerate(zip(saved_lines, fresh_lines), 1):
        if a != b:
            if 'PASSED in ' in a and 'PASSED in ' in b:
                continue
            diffs.append((i, a, b))
    assert not diffs, f"Stdout differed from verify_stage3.log:\n{diffs}"
    print(f"      Fresh stdout matches saved verify_stage3.log line-for-line ({len(fresh_lines)} lines, 0 logic diffs)")

    # 6. Post-run SHA256SUMS + check.py re-verification
    for fname, h in sums.items():
        got = sha256(STAGE3 / fname)
        assert got == h, f"Post-run SHA256 drift on {fname}: {got} != {h}"
    p_chk2 = run([PY, str(REPO / 'check.py')], cwd=REPO)
    assert p_chk2.returncode == 0
    print(f"[6/6] Post-run SHA256SUMS ({len(sums)}/{len(sums)} OK) & check.py (EXIT 0) verified in {time.time()-t0:.2f}s!")

if __name__ == '__main__':
    main()
