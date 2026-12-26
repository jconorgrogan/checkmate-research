#!/usr/bin/env python3
"""
Standalone Clean-Room Master Verifier for Stage-4 Castling Domino Closure (`verify_stage4.py`).
Proves ALL FIVE new full castling-allowed chess move-graph layers beyond Stage 3:
  - W(29, 11) = B(29, 11)  [0/56 empty-3 sets — PROVED AT PURE DEPTH 0, ZERO 4th-capture pruning!]
  - W(28, 6)  = B(28, 6)   [0/56 intact-3 sets]
  - W(28, 7)  = B(28, 7)   [0/28 — ALL 28p/0..7p!]
  - W(27, 2)  = B(27, 2)   [0/8 intact-1 files]
  - W(27, 3)  = B(27, 3)   [0/28 — ALL 27p/0..3p!]

Verification Gates:
  [1/7] Runtime hygiene (`assert __debug__`, `chess==2.0.0`, `/Users/computer/checkmate-research/check.py` exit 0,
        and byte-for-byte SHA-256 verification that ALL 18 Stage-3 files are strictly untouched).
  [2/7] Strict `-DNDEBUG` rejection (`#ifdef NDEBUG #error`) on ALL 9 Stage-4 C++20 sources + fresh `-UNDEBUG` builds.
  [3/7] Fresh build & dual verification of all 180 dual-starter hubs (`360` FIDE draw-free `startpos` games).
  [4/7] Fresh execution (`OMP_NUM_THREADS=4`) of BOTH pre-D `nb=5` provers (`prove_pred_15p` + `prove_pred_16p`).
  [5/7] Fresh execution (`OMP_NUM_THREADS=4`) of `solve_postd_nb5`, `solve_oxp35_d1`, and independent C++20
        `verify_certs_postd` (25,802 raw exits -> 19,227 unique targets, 76,836 Depth-0 + 1,892 Depth-1 4x games,
        63/63 OXP35 C4 captures, plus exact integer match vs Stage-3 `sigs_*.txt`).
  [6/7] 100% independent `python-chess==2.0.0` full-game replay (`ProcessPoolExecutor(max_workers=4)`) of ALL
        38,418 Depth-0 direct games (`certs_postd_nb5.txt`) + ALL 946 Depth-1 direct games (`certs_postd_oxp35_d1.txt`)
        = 39,364 full `chess.Board()` replays (ZERO 4th captures, ZERO FIDE 75-move/5-fold draws, exact board/turn/CR/0-EP!).
  [7/7] Fresh Stage-4 Domino Cascade recomputation (`stage4_domino_cascade.py`) asserting Stage 4A & Stage 4B theorems
        + writing deterministic `SHA256SUMS` manifest.
"""
import hashlib
import json
import os
import re
import subprocess
import sys
import time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O!"
assert c.__version__ == '2.0.0', f"Expected chess==2.0.0, got {c.__version__}"

STAGE4 = Path('/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4')
STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
REPO = Path('/Users/computer/checkmate-research')
PY = '/Users/computer/checkmate-work/.venv/bin/python'

CPP_ALL_GUARDED = [
    'hub_loader.hpp',
    'dump_t48_b2.cpp',
    'dump_t48_3c.cpp',
    'dump_t48_3e.cpp',
    'prove_pred_15p.cpp',
    'prove_pred_16p.cpp',
    'solve_postd_nb5.cpp',
    'solve_oxp35_d1.cpp',
    'verify_certs_postd.cpp',
]

CPP_BUILD_OMP = [
    'prove_pred_15p.cpp',
    'prove_pred_16p.cpp',
    'solve_postd_nb5.cpp',
    'verify_certs_postd.cpp',
]
CPP_BUILD_SINGLE = [
    'solve_oxp35_d1.cpp',
]

OMP_FLAGS = [
    '-std=c++20', '-O3', '-UNDEBUG',
    '-I/Users/computer/checkmate-work/include',
    '-Xpreprocessor', '-fopenmp',
    '-I/opt/homebrew/opt/libomp/include',
    '-L/opt/homebrew/opt/libomp/lib', '-lomp',
]
SINGLE_FLAGS = [
    '-std=c++20', '-O3', '-UNDEBUG',
    '-I/Users/computer/checkmate-work/include',
]

MANIFEST_FILES = [
    'build_hubs.py',
    'hubs_stage4.txt',
    'hub_loader.hpp',
    'gen_extractors.py',
    'dump_t48_b2.cpp',
    'dump_t48_3c.cpp',
    'dump_t48_3e.cpp',
    'extract_py_nb5.py',
    'dump_postd_targets.py',
    'exits_py.txt',
    'exits_t48_b2.txt',
    'exits_t48_3c.txt',
    'exits_t48_3e.txt',
    'postd_targets_19227.txt',
    'prove_pred_15p.cpp',
    'prove_pred_16p.cpp',
    'p4l_c4_sigs.txt',
    'solve_postd_nb5.cpp',
    'certs_postd_nb5.txt',
    'solve_oxp35_d1.cpp',
    'certs_postd_oxp35_d1.txt',
    'oxp35_d1_c4_sigs.txt',
    'verify_certs_postd.cpp',
    'stage4_domino_cascade.py',
    'stage4_domino_summary.json',
    'verify_stage4.py',
]


def sha256_of(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def run_cmd(cmd, cwd=STAGE4, env=None, allow_fail=False):
    e = os.environ.copy()
    e['OMP_NUM_THREADS'] = '4'
    if env:
        e.update(env)
    proc = subprocess.run(cmd, cwd=str(cwd), env=e, text=True, capture_output=True)
    if not allow_fail and proc.returncode != 0:
        print(f"COMMAND FAILED ({proc.returncode}): {' '.join(cmd)}")
        print("STDOUT:\n", proc.stdout[-2500:])
        print("STDERR:\n", proc.stderr[-2500:])
        sys.exit(1)
    return proc


def req_cr_mask(req: int) -> int:
    m = 0
    if req & 1: m |= c.BB_H1
    if req & 2: m |= c.BB_A1
    if req & 4: m |= c.BB_H8
    if req & 8: m |= c.BB_A8
    return m


def _verify_py_chunk(records):
    """Independent python-chess==2.0.0 replay of (req, bfen, tstr, wf_str, bf_str) tuples."""
    max_hm = 0
    games = 0
    for req, bfen, tstr, wf_str, bf_str in records:
        want_turn = c.WHITE if tstr == 'w' else c.BLACK
        want_cr = req_cr_mask(req)
        for starter, mv_str in ((c.WHITE, wf_str), (c.BLACK, bf_str)):
            b = c.Board()
            b.turn = starter
            ucis = mv_str.split()
            assert len(ucis) >= 2
            for u in ucis:
                m = c.Move.from_uci(u)
                assert b.is_legal(m), f"Illegal move {u} in {bfen}"
                b.push(m)
                assert b.occupied.bit_count() >= 29, f"4th capture detected in {bfen}!"
                assert not b.is_seventyfive_moves(), f"75-move draw hit in {bfen}!"
                assert not b.is_fivefold_repetition(), f"5-fold repetition hit in {bfen}!"
                if b.halfmove_clock > max_hm:
                    max_hm = b.halfmove_clock
            assert b.occupied.bit_count() == 29
            assert b.board_fen() == bfen, f"Board mismatch: {b.board_fen()} != {bfen}"
            assert b.turn == want_turn
            assert (b.castling_rights & want_cr) == want_cr
            assert b.ep_square is None
            games += 1
    return games, max_hm


def main():
    t0 = time.time()
    print("=" * 78)
    print("STAGE-4 CASTLING DOMINO CLOSURE — STANDALONE CLEAN-ROOM MASTER VERIFIER")
    print("=" * 78)

    # [1/7] Pristine checkmate-research & strictly untouched Stage-3 SHA256SUMS
    print("\n[1/7] Checking pristine archive & strictly untouched Stage-3 SHA256SUMS...")
    p_chk = run_cmd([PY, str(REPO / 'check.py')], cwd=REPO)
    assert p_chk.returncode == 0
    print("  /Users/computer/checkmate-research/check.py : EXIT 0 (pristine)")
    s3_lines = [l.strip() for l in (STAGE3 / 'SHA256SUMS').read_text().splitlines() if l.strip()]
    assert len(s3_lines) == 18
    for l in s3_lines:
        want_h, fname = l.split()
        got_h = sha256_of(STAGE3 / fname)
        assert got_h == want_h, f"Stage-3 file modified! {fname}: {got_h} != {want_h}"
    print(f"  Stage-3 SHA256SUMS untouched OK ({len(s3_lines)}/{len(s3_lines)} files match!)")

    # [2/7] Strict -DNDEBUG rejection & fresh -UNDEBUG compilation
    print("\n[2/7] Checking -DNDEBUG rejection (9 C++20 files) & fresh -UNDEBUG builds...")
    for src in CPP_ALL_GUARDED:
        lang = ['-x', 'c++-header'] if src.endswith('.hpp') else []
        p_nd = run_cmd(
            ['clang++', '-std=c++20', *lang, '-fsyntax-only', '-DNDEBUG',
             '-I/Users/computer/checkmate-work/include', str(STAGE4 / src)],
            allow_fail=True,
        )
        assert p_nd.returncode != 0, f"{src} FAILED to reject -DNDEBUG!"
    for src in CPP_BUILD_OMP:
        run_cmd(['clang++', *OMP_FLAGS, str(STAGE4 / src), '-o', str(STAGE4 / src[:-4])])
    for src in CPP_BUILD_SINGLE:
        run_cmd(['clang++', *SINGLE_FLAGS, str(STAGE4 / src), '-o', str(STAGE4 / src[:-4])])
    print(f"  ALL {len(CPP_ALL_GUARDED)}/{len(CPP_ALL_GUARDED)} C++20 sources rejected -DNDEBUG; 5 provers/verifiers freshly built with -UNDEBUG!")

    # [3/7] Fresh build & verification of all 180 dual-starter hubs (360 games)
    print("\n[3/7] Re-running build_hubs.py (180 dual-starter hubs = 360 FIDE draw-free games)...")
    p_hub = run_cmd([PY, str(STAGE4 / 'build_hubs.py')])
    assert '180' in p_hub.stdout and '360' in p_hub.stdout
    for l in p_hub.stdout.strip().splitlines()[-3:]:
        print(" ", l)

    # [4/7] Fresh execution of BOTH pre-D nb=5 provers (prove_pred_15p + prove_pred_16p)
    print("\n[4/7] Running pre-D nb=5 clean-room provers freshly (OMP_NUM_THREADS=4, -UNDEBUG)...")
    p_15 = run_cmd([str(STAGE4 / 'prove_pred_15p')])
    for l in p_15.stdout.strip().splitlines()[-10:]:
        print(" ", l)
    assert re.search(r'Total jobs proved\s*:\s*760\b', p_15.stdout)
    assert re.search(r'Quiet 2-knight states proved Depth-0\s*:\s*49694104\b', p_15.stdout)
    assert re.search(r'In-check N x P states proved Depth-0\s*:\s*2711844\b', p_15.stdout)
    assert re.search(r'Retrograde-impossible \(0 pred, W=B=0\):\s*3282\b', p_15.stdout)
    assert re.search(r'MISS\s*:\s*0\b', p_15.stdout)

    p_16 = run_cmd([str(STAGE4 / 'prove_pred_16p')])
    for l in p_16.stdout.strip().splitlines()[-13:]:
        print(" ", l)
    assert 'MISS_D0 = 0' in p_16.stdout and 'MISS_P4L = 0' in p_16.stdout
    assert 'pxp=0 ep=0 lose_castles=0 | min_nb=4 min_lp=10' in p_16.stdout

    # [5/7] Fresh execution of post-D provers + independent C++20 verifier + Stage-3 sigs cross-check
    print("\n[5/7] Running post-D provers & independent C++20 verify_certs_postd (OMP_NUM_THREADS=4)...")
    p_pd = run_cmd([str(STAGE4 / 'solve_postd_nb5')])
    for l in p_pd.stdout.strip().splitlines()[-9:]:
        print(" ", l)
    assert 'TOTAL SOLVED : 19209 / 19227 (fails=18)' in p_pd.stdout
    assert '(5,11)     : 4545 / 4545' in p_pd.stdout
    assert '(5,13)     : 2528 / 2528' in p_pd.stdout

    p_ox = run_cmd([str(STAGE4 / 'solve_oxp35_d1')])
    for l in p_ox.stdout.strip().splitlines()[-6:]:
        print(" ", l)
    assert 'Quiet exits proved 4x at Depth 0  : 473 / 473' in p_ox.stdout
    assert 'C4 captures audited (0 PxP, 0 EP) : 63 | min_nb=4 min_lp=9' in p_ox.stdout

    p_vc = run_cmd([str(STAGE4 / 'verify_certs_postd')])
    for l in p_vc.stdout.strip().splitlines():
        print(" ", l)
    assert 'INDEPENDENT CLEAN-ROOM POST-D CERTIFICATE VERIFIER: PASS' in p_vc.stdout

    # Exact integer-for-integer match of post-D exits_*.txt vs Stage-3 sigs_*.txt!
    s3_postd = Counter()
    for sf in sorted(STAGE3.glob('sigs_*.txt')):
        if sf.name == 'sigs_pred.txt':
            continue
        for line in sf.read_text().splitlines():
            if not line.strip():
                continue
            p = line.split()
            lbl, nb, lp, cnt = p[0], int(p[1]), int(p[2]), int(p[8])
            if nb == 5 and lp >= 11:
                s3_postd[(lbl, lp)] += cnt
    s4_postd = Counter()
    for fn in ('exits_py.txt', 'exits_t48_b2.txt', 'exits_t48_3c.txt', 'exits_t48_3e.txt'):
        for line in (STAGE4 / fn).read_text().splitlines():
            if not line.strip():
                continue
            p = line.split('|')
            s4_postd[(p[0], int(p[2]))] += 1
    assert s3_postd == s4_postd, f"Mismatch vs Stage-3 sigs! {s3_postd} != {s4_postd}"
    assert sum(s4_postd.values()) == 25802
    print("  Exact integer match vs Stage-3 sigs_*.txt: 25,802 / 25,802 post-D nb=5 exits (0 discrepancy!)")

    # [6/7] 100% Independent python-chess==2.0.0 full-game replay of ALL 39,364 direct post-D games!
    print("\n[6/7] Running 100% independent python-chess==2.0.0 replay of ALL 39,364 direct games (4 workers)...")
    t_py = time.time()
    d0_recs = []
    for line in (STAGE4 / 'certs_postd_nb5.txt').read_text().splitlines():
        if not line.strip():
            continue
        p = line.split('|')
        d0_recs.append((int(p[3]), p[4], p[5], p[7], p[8]))
    assert len(d0_recs) == 19209

    d1_recs = []
    for line in (STAGE4 / 'certs_postd_oxp35_d1.txt').read_text().splitlines():
        if not line.strip():
            continue
        p = line.split('|')
        d1_recs.append((int(p[2]), p[3], p[4], p[5], p[6]))
    assert len(d1_recs) == 473

    all_recs = d0_recs + d1_recs
    n_workers = 4
    chunk_sz = (len(all_recs) + n_workers * 8 - 1) // (n_workers * 8)
    chunks = [all_recs[i:i + chunk_sz] for i in range(0, len(all_recs), chunk_sz)]
    tot_games = 0
    max_hm_py = 0
    with ProcessPoolExecutor(max_workers=n_workers) as ex:
        for g, hm in ex.map(_verify_py_chunk, chunks):
            tot_games += g
            if hm > max_hm_py:
                max_hm_py = hm
    assert tot_games == (19209 + 473) * 2 == 39364
    print(f"  PYTHON-CHESS INDEPENDENT REPLAY: PASS ({tot_games:,} full chess.Board() games in {time.time()-t_py:.2f}s, "
          f"max_hm={max_hm_py}, 0 4th-captures, 0 FIDE 75-move/5-fold draws!)")

    # [7/7] Exact Stage-4 Domino Cascade recomputation & SHA256SUMS manifest
    print("\n[7/7] Running stage4_domino_cascade.py & writing SHA256SUMS manifest...")
    p_cas = run_cmd([PY, str(STAGE4 / 'stage4_domino_cascade.py')])
    summary = json.loads((STAGE4 / 'stage4_domino_summary.json').read_text())
    r4a = summary['stage4a_pure_depth0']
    r4b = summary['stage4b_grand_slam']

    # Hard headline assertions!
    assert r4a['29p11p_e3'] == 0
    assert r4b['29p11p_e3'] == 0
    assert r4b['28p6p_blk3'] == 0 and r4b['28p7p_hits'] == 0
    assert r4b['27p2p_blk1'] == 0 and r4b['27p3p_hits'] == 0
    assert r4b['29p12p_e2'] == 10 and r4b['29p12p_nb6_ceil'] == 113_906_250 and r4b['29p12p_nb5_sigs'] == 0
    assert r4b['28p8p_blk4'] == 46 and r4b['28p8p_blk4_from_c4'] == 0 and r4b['28p8p_ceil'] == 2_328_750
    assert r4b['27p4p_blk2'] == 28 and r4b['27p4p_ceil'] == 6_300
    assert r4b['26p0p_nb5_sigs'] == 0 and r4b['26p0p_nb6_sigs'] == 166 and r4b['26p0p_c4_sigs'] == 4

    manifest_lines = []
    for fname in MANIFEST_FILES:
        fpath = STAGE4 / fname
        assert fpath.exists(), f"Missing manifest file: {fname}"
        manifest_lines.append(f"{sha256_of(fpath)}  {fname}")
    (STAGE4 / 'SHA256SUMS').write_text('\n'.join(manifest_lines) + '\n')
    print(f"  Wrote SHA256SUMS ({len(manifest_lines)} verified artifacts)!")

    print("\n" + "=" * 78)
    print(f"ALL STAGE-4 CLEAN-ROOM VERIFICATION GATES PASSED in {time.time() - t0:.2f}s! (EXIT 0)")
    print("  PURE DEPTH-0 CLOSURE (Stage 4A, ZERO 4th-capture pruning anywhere):")
    print("    W(29, 11) = B(29, 11)  [0/56 empty-3 sets — ALL 29p/0..11p CLOSED!]")
    print("  GRAND SLAM CLOSURE (Stage 4B, Depth 0 + Depth-1 P4-locked + Depth-1 OXP35-18):")
    print("    W(29, 11) = B(29, 11)  [0/56 empty-3 sets — ALL 29p/0..11p!]")
    print("    W(28, 6)  = B(28, 6)   [0/56 intact-3 sets]")
    print("    W(28, 7)  = B(28, 7)   [0/28 — ALL 28p/0..7p!]")
    print("    W(27, 2)  = B(27, 2)   [0/8  intact-1 files]")
    print("    W(27, 3)  = B(27, 3)   [0/28 — ALL 27p/0..3p!]")
    print("  UPDATED CASTLING-ALLOWED CEILINGS (Stage 4B):")
    print("    29p / 12p : 10/28 empty-2 sets (18/28 CLOSED!) | 113,906,250 layouts")
    print("    28p / 8p  : 46/70 intact-4 sets (24/70 CLOSED!) | 2,328,750 layouts")
    print("    27p / 4p  : 28/28 intact-2 sets | 6,300 layouts")
    print("    26p / 0p  : 0 nb=5 sigs (was 252!) + 166 nb=6 sigs (10/28 e2) + 4 28p-C4 sigs (bcde, bcef)")
    print("=" * 78)


if __name__ == '__main__':
    main()
