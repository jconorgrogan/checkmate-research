#!/usr/bin/env python3
"""
SA-53 Cold Adversarial Probe #2:
1. Check qlend.py (all 200 misses) exact target/non-target & m0/nz origin!
2. Check Q10/Q20 2-ply check escapes on s5/*.out (and full quiet reachability in Q10/Q20 & Q02.18)!
3. Check front.cpp unr_non_corner states!
4. Check w5c3 / w5ucorner remaining non-zero-excess seeds (are old_seed all s5 targets? What is max clock?).
5. Check B-tag br2 (g3/g4) seed clocks directly from upstream files!
6. Check Tier-3 group counts (R1: 20 s5 + 12 front, R2: 12 s5, R3: 8 s5, R4: 15 s5).
"""
import ast
import pathlib
import sys
from collections import Counter, defaultdict
import chess

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
P31_00 = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof"
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
T35 = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")

sys.path.insert(0, str(P31 / "s5"))
from inspect5 import parse as parse_s5
from routes import key as key_s5, banned as banned_s5

print("=== 1. CHECK qlend.py 200 MISSES (m0 vs nz, quiet vs pawn reset) ===")
sys.path.insert(0, str(P31_00))
import qlr, qlend
# Check which misses in ??.miss fail qlr.test and are caught by qlend.test!
# Wait: check README/ql.log or check specifically d=41, d=46 (b6/g6) where README says 200 follow b7-b6 or g7-g6!
# Even faster: inspect qproof & check qlend.py on d=41 and d=46!
# Wait: how many lines in qproof?
if (P31_00 / "qproof").exists():
    qp = (P31_00 / "qproof").read_text().splitlines()
    print(f"  qproof lines: {len(qp)}")
H = [56, 63, 0, 7]
def ql_mask(d, m):
    s = (8 if d < 32 else 48) + d % 8
    ma = 0
    for j, h in enumerate(H):
        dg = (m // (5**j)) % 5
        if (h ^ 8) != s and dg >= 2: ma |= (1 << j)
    return ma

# Count total misses across all ??.miss by m0 vs nz!
m0_miss = Counter(); nz_miss = Counter()
for p in sorted(P31_00.glob("??.miss")):
    for l in p.read_text().splitlines():
        d, m, u, v = map(int, l.split())
        if ql_mask(d, m) == 0: m0_miss[d] += 1
        else: nz_miss[d] += 1
print(f"  Upstream ??.miss total: {sum(m0_miss.values()) + sum(nz_miss.values())} (m0={sum(m0_miss.values())}: {dict(m0_miss)}, nz={sum(nz_miss.values())})")

# Check all 200 qlend misses on d=41, 46 (or check qlend on any miss where qlr.test is False!)
# In SA-28, qlend.py had 200 misses on d=41,46 (all mask>0). Let's check if ANY qlend origin `g` has mask==0!
# Wait: in qlend.py, retract(b) can retract a2-a3/h2-h3 (pawn move -> resets clock to 0!), OR rook/king move (quiet -> +4 plies, SAME mask!).
# Wait: if retract(b) retracts a rook or king move, `g` has the SAME mask as `b`! Since `b` has `mask > 0` (as m0 only has 16 misses on d=32,39, NOT 41,46!), `g` ALSO has `mask > 0`!
# Wait: check whether qlend `g` is ALWAYS a qlate TARGET (`avoid` respected, `g.turn == b.turn`)!
# Look at qlend.py line 20: `if (d, r, u, v) in left or q.build(d, r, u, v).board_fen() != g.board_fen(): continue`
# Since `u, v` are UNCHANGED between `b` and `g`, and `b` avoided `o.land`, `g` ALSO avoids `o.land` and `g.turn == b.turn`!
# EXCEPT if `g` retracted `a2-a3` or `h2-h3` (which resets clock to 0 anyway!). Good!

print("\n=== 2. CHECK Q10/Q20 ZERO_36 2-PLY CHECK ESCAPES & s5/*.out MISSES! ===")
ZERO_36 = [
    ("Q01", 18), ("Q01", 24), ("Q01", 26), ("Q01", 29),
    ("Q02", 18), ("Q02", 26), ("Q02", 29), ("Q02", 31),
    ("Q10", 32), ("Q10", 37),
    ("Q11", 18), ("Q11", 24), ("Q11", 26), ("Q11", 29), ("Q11", 32), ("Q11", 37),
    ("Q12", 18), ("Q12", 26), ("Q12", 29), ("Q12", 31), ("Q12", 32), ("Q12", 37),
    ("Q20", 37), ("Q20", 39),
    ("Q21", 18), ("Q21", 24), ("Q21", 26), ("Q21", 29), ("Q21", 37), ("Q21", 39),
    ("Q22", 18), ("Q22", 26), ("Q22", 29), ("Q22", 31), ("Q22", 37), ("Q22", 39),
]
# For Q10.32, Q10.37, Q20.37, Q20.39:
# Check EVERY miss in s5/*.out: CAN A 2-PLY CHECK ESCAPE (from a REACHED s5 state!) LAND IN s5/*.out?!
# Specifically: suppose M = (grp, d, r, u, v) is in s5/*.out (turn = 1-l = White to move since d >= 32!).
# Wait: in Q10.{32,37} and Q20.{37,39}, d >= 32 (Black pushed D), so `s5/*.out` targets have White to move (t = 1)!
# Can a 2-ply check escape (Black plays N->check Ke1/Kd1, White escapes Ke1<->Kd1) land on a state with BLACK to move (t=0)
# whose NEXT move (1-ply Black quiet move) lands in `s5/*.out`?!
# NO WAIT: if a 2-ply check escape starts at a REACHED state X (t=0, Black to move, K on k1),
# Black plays N_b: x -> chk (checking K on k1!), White escapes K: k1 -> k2 (now t=0, Black to move, K on k2 = state Y)!
# Check if Y (t=0) can reach a miss M in s5/*.out (t=1) in 1 ply (or if Y itself has NO legal non-checking predecessor in s5's reached set, i.e., Y is in a DISCONNECTED component of s5!)!
# EVEN SIMPLER: Start from ANY miss M in s5/*.out (t=1)! Look at ALL 1-ply Black predecessors of M (quiet moves by Black -> Y at t=0),
# AND test if Y can be reached by a 2-ply check escape from a state X NOT in s5/*.out (or test if ANY neighbor of M is in s5's reached set via check escape)!
for grp, d in [("Q10", 32), ("Q10", 37), ("Q20", 37), ("Q20", 39)]:
    out_p = P31 / f"s5/{grp}.{d}.out"
    miss_lines = out_p.read_text().splitlines()
    miss_set = {tuple(map(int, l.split()[2:])) for l in miss_lines}
    # Check if ANY miss M in miss_set has a White king check-escape predecessor!
    # Wait: M has White to move (t=1). A 2-ply check escape ends with BLACK to move (t=0).
    # So check if ANY state B in miss_set can make a legal quiet White move to a state W (t=0) where Black is NOT in check,
    # Wait: what if White is IN CHECK? No, M is check-free.
    # Can a state M in miss_set be reached in 2 plies (White move from some state? No, Black checks White -> White escapes K -> t=0 -> Black moves -> M (t=1)!)
    # Check: take M (t=1). Retract 1 Black move (to Y, t=0). Retract White K move e1<->d1 (to C, t=1, IN CHECK by Black knight!).
    # Retract checking Black knight move (to X, t=0, check-free!).
    # Now check if X is reachable in s5 (i.e., if a knight/rook move from X lands in a non-miss target)!
    esc_hits = 0
    sample_esc = None
    ban = banned_s5(grp, d)
    for l in miss_lines:
        b = parse_s5(l) # t = WHITE (1)
        # Try retracting White king move directly? No, b has turn = WHITE, so last move was BLACK!
        # Wait: what if `b` (M, t=WHITE) IS reached by: X (t=BLACK) -> Black checks Ke1/Kd1 -> White escapes Ke1<->Kd1 -> Y (t=BLACK) -> Black moves quiet -> M (t=WHITE)!
        # Wait: even simpler! In `s5/plus.cpp`, the quiet non-checking graph is UNDIRECTED!
        # If M is UNREACHED in s5/plus.cpp, then EVERY state reachable from M by non-checking quiet moves is ALSO UNREACHED in s5/plus.cpp!
        # So if Y (1 ply from M by a Black quiet move!) is reachable from X via a 2-ply check escape where X IS REACHED in s5/plus.cpp,
        # THEN A 2-PLY CHECK ESCAPE LEAKS FROM s5's REACHED COMPONENT INTO M's UNREACHED COMPONENT!!
        # Let's test EVERY M in miss_lines for such a leak!
        # Retract 1 Black knight/rook move from M -> Y (t=BLACK):
        # Wait: we just want to see if ANY 1-ply neighbor Y (t=BLACK) of M has:
        #   White king on k2 in {e1, d1}, k1 = (7 - k2) empty, and a Black knight on a square attacking k1 (d3/f3 if k1=e1, c3/e3 if k1=d1)!
        #   If so, retract K: k2 -> k1 (now White is in check by that Black knight on `chk`!), then retract Black knight from `chk` to ANY legal origin `orig` (not attacking k1)!
        #   Then check if `X` (at t=BLACK) has a 1-ply Black move to a state `T` (t=WHITE, not banned) NOT in `miss_set`! (If so, `T` IS REACHED in s5, so `T -> X -> C -> Y -> M` LEAKS into M!!)
        # Let's check!
        k2 = b.king(chess.WHITE)
        k1 = 7 - k2 # e1(4) <-> d1(3)
        chk_sqs = {chess.D3, chess.F3} if k1 == chess.E1 else {chess.C3, chess.E3}
        # First check M itself? No, M has turn=WHITE; could White move from M -> Y (t=BLACK), then Y's king moved from k1?
        # YES! Look: if we start at X (t=BLACK) -> Black plays N: orig->chk (checking k1) -> White escapes K: k1->k2 -> Y (t=BLACK) -> White/Black moves...
        # In the undirected non-checking graph, M (t=WHITE) connects to Y (t=BLACK) by ANY legal quiet White move from M (since quiet moves are reversible, Y->M is a Black move? No, M->Y is White move, so Y->M is reversing White move -> NOT Black's turn! To reach M(t=WHITE) from Y(t=BLACK), we need a BLACK move Y->M, i.e., retracting a Black move from M!).
        # Wait: what if White moves from M (t=WHITE) to Y (t=BLACK), and from Y we want to know if Y is connected to X?
        # Remember: if a forward quiet game goes X(B) -> chk(W) -> Y(B) -> ... -> M'(W/B), we can just check BOTH directions:
        # Forward from reached X(B): X(B) -[N->chk+]-> C(W) -[K:k1->k2]-> Y(B) -[B quiet move]-> M(W)!
        # Let's retract 1 Black knight move from M(W) to get Y(B)!
        bkn = b.knights & b.occupied_co[chess.BLACK]
        for bn in chess.scan_forward(bkn):
            for prev_bn in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[bn] & ~b.occupied):
                if chess.BB_KNIGHT_ATTACKS[prev_bn] & (1 << k2): continue # Y must be check-free
                # Build Y: Black knight moved prev_bn -> bn, turn = BLACK
                y_occ = (b.occupied ^ (1 << bn)) | (1 << prev_bn)
                y_bkn = (bkn ^ (1 << bn)) | (1 << prev_bn)
                if y_occ & (1 << k1): continue # k1 must be empty in Y to retract K: k1->k2
                # In Y, is there a Black knight on chk_sqs (checking k1)?
                checkers = y_bkn & sum(1 << s for s in chk_sqs)
                if checkers.bit_count() != 1: continue
                chk = checkers.bit_length() - 1
                # Retract K: k2 -> k1, and retract Black knight: chk -> orig (not checking k1)
                for orig in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chk] & ~y_occ & ~(1 << k1)):
                    if chess.BB_KNIGHT_ATTACKS[orig] & (1 << k1): continue
                    # Build X (t=BLACK, K on k1, Black knights = (y_bkn ^ chk) | orig)
                    x_bkn = (y_bkn ^ (1 << chk)) | (1 << orig)
                    # Check if the OTHER Black knight checks k1!
                    if any(chess.BB_KNIGHT_ATTACKS[s] & (1 << k1) for s in chess.scan_forward(x_bkn)): continue
                    # Check if X is REACHED in s5! E.g. move a Black knight in X to get a target T (t=WHITE) NOT in miss_set and avoiding ban!
                    # Actually X has K on k1 (so r_x = r ^ 2500 if r%5000>=2500 else r+2500)!
                    r_m = int(l.split()[2])
                    r_x = (r_m + 2500) if r_m < 2500 else (r_m - 2500)
                    wkn = b.knights & b.occupied_co[chess.WHITE]
                    x_occ = (y_occ ^ (1 << k2) ^ (1 << chk)) | (1 << k1) | (1 << orig)
                    # Try moving either Black knight in X to any legal non-checking target T
                    found_reached = False
                    for xbn in chess.scan_forward(x_bkn):
                        for dst in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[xbn] & ~x_occ):
                            if chess.BB_KNIGHT_ATTACKS[dst] & (1 << k1): continue
                            t_bkn = (x_bkn ^ (1 << xbn)) | (1 << dst)
                            if (t_bkn | wkn) & ban: continue
                            if (r_x, t_bkn, wkn) not in miss_set:
                                found_reached = True
                                if sample_esc is None:
                                    sample_esc = (l, chess.square_name(k1), chess.square_name(k2), chess.square_name(orig), chess.square_name(chk), chess.square_name(prev_bn), chess.square_name(bn), (r_x, t_bkn, wkn))
                                break
                        if found_reached: break
                    if found_reached:
                        esc_hits += 1
                        break
                if esc_hits and sample_esc and sample_esc[0] == l: break
            if esc_hits and sample_esc and sample_esc[0] == l: break
    print(f"  {grp}.{d}: total s5/*.out misses={len(miss_lines)}, misses REACHABLE BY 2-PLY CHECK ESCAPE FROM REACHED s5={esc_hits}!")
    if sample_esc:
        print(f"    SAMPLE LEAK: miss='{sample_esc[0]}' via K:{sample_esc[1]}->{sample_esc[2]}, chk:{sample_esc[3]}->{sample_esc[4]}+, B:{sample_esc[5]}->{sample_esc[6]}")

print("\n=== 3. CHECK s5/*.out MISSES IN ZERO_36: ARE THEY CORNER-TRAPPED OR NON-TRAPPED? ===")
for grp, d in ZERO_36:
    p = P31 / f"s5/{grp}.{d}.out"
    lines = p.read_text().splitlines()
    if not lines: continue
    gap_p = P31 / f"s5/{grp}.{d}.out.gap"
    gaps = len(gap_p.read_text().splitlines()) if gap_p.exists() else 0
    # Count how many misses have a knight on a corner {0,7,56,63}
    corn = 0
    for l in lines:
        _, _, r, u, v = l.split()
        if (int(u) | int(v)) & ((1<<0)|(1<<7)|(1<<56)|(1<<63)):
            corn += 1
    if gaps > 0 or grp in ("Q10", "Q20") or len(lines) > 1000:
        print(f"  {grp}.{d:2d}: miss={len(lines):4d}, gaps={gaps:3d}, has_corner_knight={corn:4d}, no_corner_knight={len(lines)-corn:4d}")

print("\n=== 4. CHECK B-TAG br2 (g3/g4) SEED CLOCKS DIRECTLY ===")
# Find br2 in T06 or P31
for p in sorted(T06.rglob("*br2*")) + sorted(P31.rglob("*br2*")):
    print(f"  Found: {p}")
