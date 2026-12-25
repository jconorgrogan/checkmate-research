#!/usr/bin/env python3
"""
SA-53 Cold Adversarial Probe #1:
Checks:
  1. wave4/late/excludes bitboard orientation & tag matching vs queen_slashed.cpp!
  2. s5_all_290_depths.tsv mpnz + rt & b_seed br2 clock check!
  3. qlend.py 200 misses exact clock + target vs non-target check!
  4. Checkmate-31-Proof/remove & Checkmate-32-Proof/capture exact clocks!
  5. s5 ZERO_36: check w5c3 moves (quiet vs pawn?), s5/*.out misses, and Q10/Q20 2-ply check escapes!
  6. expandf/last.cpp allowed masks & post-O-O constraints!
"""
import ast
import pathlib
import sys
from collections import Counter
import chess

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
P31_00 = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof"
P32 = P31_00 / "Checkmate-32-Proof"
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
T35 = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")

def sqs(bb):
    return [chess.square_name(s) for s in chess.scan_forward(bb)]

print("=== 1. CHECK wave4/late/excludes BITBOARD ORDER VS queen_slashed.cpp ===")
excl_path = P31 / "Checkmate-Four-Diagonals/wave4/late/excludes"
excl_lines = excl_path.read_text().splitlines()
print(f"Total lines: {len(excl_lines)}, unique lines: {len(set(excl_lines))}")
for l in excl_lines[:6]:
    aa, dd, hi, lo = map(int, l.split())
    print(f"  tag={aa:02d} d={dd}({chess.square_name(dd)}) hi={sqs(hi)} lo={sqs(lo)}")

# Check how s5/plus.cpp or wave4/late uses excludes!
for p in sorted(P31.rglob("*.cpp")):
    txt = p.read_text(errors="ignore")
    if "excludes" in txt:
        print(f"  Found 'excludes' in {p.relative_to(P31)}:")
        for idx, ln in enumerate(txt.splitlines(), 1):
            if "excludes" in ln or "ex" in ln and "hi" in ln:
                print(f"    L{idx}: {ln}")

# Check forced.csv in Checkmate-32-Proof!
for p in sorted(P31.rglob("forced.csv")):
    flines = p.read_text().splitlines()
    print(f"  forced.csv ({p.relative_to(P31)}): {len(flines)} lines, sample: {flines[:3]}")

print("\n=== 2. CHECK s5_all_290_depths.tsv mpnz + rt & B-tag seeds ===")
route_max_tail = {}
for f in sorted((P31 / "s5").glob("*.route")):
    for l in f.read_text().splitlines():
        fname, n, cm = l.split(maxsplit=2)
        grp, d_s, _ = fname.split(".")
        cnt = ast.literal_eval(cm.strip()[8:-1] or "{}")
        mx = max([k for k in (1, 3, 5) if cnt.get(k, 0)], default=0)
        route_max_tail[(grp, int(d_s))] = mx

max_mpnz = 0; max_mtnz = 0; max_comb_nz = 0; worst_nz_rows = []
for l in (T06 / "s5_depth/s5_all_290_depths.tsv").read_text().splitlines()[1:]:
    grp, d_s, fr, tg, lf, mp0, mt0, mpnz, mtnz = l.split("\t")
    d, lf, mp0, mt0, mpnz, mtnz = map(int, (d_s, lf, mp0, mt0, mpnz, mtnz))
    rt = route_max_tail.get((grp, d), 0) if lf > 0 else 0
    cnz = mtnz if lf == 0 else max(mtnz, mpnz + rt)
    max_mpnz = max(max_mpnz, mpnz)
    max_mtnz = max(max_mtnz, mtnz)
    max_comb_nz = max(max_comb_nz, cnz)
    worst_nz_rows.append((cnz, mpnz, mtnz, rt, lf, grp, d))
print(f"  max_mpnz={max_mpnz}, max_mtnz={max_mtnz}, max_comb_nz={max_comb_nz}")
for r in sorted(worst_nz_rows, reverse=True)[:8]:
    print(f"    {r}")

# Check if ANY s5/*.out miss has mask > 0 AND what its actual route_max_tail is!
# Wait: what about s5/*.out.gap in ZERO_36?
print("\n=== 3. CHECK w5c3 IN ZERO_36 (Q02.18, Q12.18, Q22.18): ARE THE 'a' MOVES QUIET? ===")
sys.path.insert(0, str(P31 / "s5"))
from inspect5 import parse as parse_s5
c3_lines = [l for l in (P31 / "w5c3/joins.cert").read_text().splitlines() if l.strip()]
q_only_by_grp = Counter()
max_quiet_len = Counter()
for l in c3_lines:
    p, a, old_seed, old_r = ast.literal_eval(l)
    grp = p.split()[0]
    pb = parse_s5(p)
    all_quiet = True
    for u in a:
        mv = chess.Move.from_uci(u)
        if pb.is_capture(mv) or pb.piece_type_at(mv.from_square) == chess.PAWN:
            all_quiet = False
        pb.push(mv)
    if all_quiet:
        q_only_by_grp[grp] += 1
        max_quiet_len[grp] = max(max_quiet_len[grp], len(a))
print(f"  w5c3 entries whose 'a' suffix is 100% QUIET: {dict(q_only_by_grp)}, max len: {dict(max_quiet_len)}")

# Check one example of Q02.18 w5c3 where 'a' is quiet: why was `p` a miss in Q02.18.out?!
print("  Sample Q02.18 w5c3 entries with quiet 'a':")
shown = 0
for l in c3_lines:
    p, a, old_seed, old_r = ast.literal_eval(l)
    if not p.startswith("Q02"): continue
    pb = parse_s5(p)
    all_quiet = all(not pb.is_capture(chess.Move.from_uci(u)) and pb.piece_type_at(chess.Move.from_uci(u).from_square) != chess.PAWN for u in a[:1])
    # proper check
    tb = parse_s5(p)
    aq = True
    for u in a:
        mv = chess.Move.from_uci(u)
        if tb.is_capture(mv) or tb.piece_type_at(mv.from_square) == chess.PAWN: aq = False
        tb.push(mv)
    if aq and shown < 5:
        print(f"    p={p} | a={a} | old_seed={old_seed} | old_r={old_r} | fen={pb.fen()}")
        shown += 1

print("\n=== 4. CHECK Checkmate-31-Proof/remove & Checkmate-32-Proof/capture CLOCKS ===")
rem_lines = [l for l in (P31_00 / "remove").read_text().splitlines() if l.strip()]
print(f"  remove lines: {len(rem_lines)}, sample: {rem_lines[:3]}")
max_rem_clk = 0
for l in rem_lines:
    parts = l.split()
    # inspect format
    # find where UCI moves start (4-char algebraic)
    idx = next(i for i, tok in enumerate(parts) if len(tok) == 4 and tok[0] in 'abcdefgh' and tok[1] in '12345678' and tok[2] in 'abcdefgh' and tok[3] in '12345678')
    mvs = parts[idx:]
    # try both starters
    ok_starters = []
    for st in (chess.WHITE, chess.BLACK):
        b = chess.Board(); b.turn = st
        good = True
        for u in mvs:
            mv = chess.Move.from_uci(u)
            if mv not in b.legal_moves: good = False; break
            b.push(mv)
        if good: ok_starters.append((st, b.halfmove_clock))
    assert len(ok_starters) >= 1, f"Bad remove line: {l}"
    max_rem_clk = max(max_rem_clk, ok_starters[0][1])
print(f"  remove max end halfmove_clock: {max_rem_clk}")

cap_path = P32 / "capture"
if cap_path.exists():
    cap_lines = [l for l in cap_path.read_text().splitlines() if l.strip()]
    print(f"  capture lines: {len(cap_lines)}, sample: {cap_lines[:3]}")
    max_cap_clk = 0
    for l in cap_lines:
        parts = l.split()
        idx = next(i for i, tok in enumerate(parts) if len(tok) == 4 and tok[0] in 'abcdefgh' and tok[1] in '12345678' and tok[2] in 'abcdefgh' and tok[3] in '12345678')
        mvs = parts[idx:]
        for st in (chess.WHITE, chess.BLACK):
            b = chess.Board(); b.turn = st
            good = True
            for u in mvs:
                mv = chess.Move.from_uci(u)
                if mv not in b.legal_moves: good = False; break
                b.push(mv)
            if good:
                max_cap_clk = max(max_cap_clk, b.halfmove_clock)
                break
    print(f"  capture max end halfmove_clock: {max_cap_clk}")

print("\n=== 5. CHECK expandf/last.cpp POST-O-O CONDITIONS ===")
exp_last = (P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/expandf/last.cpp").read_text()
for idx, ln in enumerate(exp_last.splitlines(), 1):
    if any(k in ln for k in ("allowed", "castle", "total", "miss", "e1", "f1", "g1", "h1", "0x", "castl")):
        if idx < 150:
            print(f"  L{idx}: {ln}")
