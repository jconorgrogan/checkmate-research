#!/usr/bin/env python3
"""
SA-53 Cold Adversarial Probe #3:
1. Inspect Q02.18.out's 1,602 no_corner_knight misses & test if ANY quiet component
   of w5c3 / s5/*.out is DISCONNECTED from s5's main component and admits long quiet walks / mates!
2. Inspect exact Checkmate-32-Proof/capture seed clocks (fixing line parser).
3. Inspect B-tag br2 (g3/g4) seed clocks directly.
4. Inspect Tier-3 R1/R2/R3/R4 group counts and verify EVERY modeling assumption in prove_t3_*.cpp!
   - Specifically check R2 (Qd8): can Qd8 check Ke1 when Ke1=d1 (d8-d1? blocked by d7/d2) or when f2-f3 (g3/h4? Line 238 masks g3(22), h4(31)!) — WAIT: WHAT ABOUT c5/c6 WITH Ke1=e1 OR d1 AND a2-a3 / h2-h3 / f2-f3 / f7-f6?!
   - Specifically check R3 (Ke1): can Black pawns attack Ke1? Line 222 checks bp_att; what about Black knights checking Ke1 and White escaping check (2-ply check escapes)? What about Black bishop/queen?
   - Specifically check R4 (15 single-push bishop groups): check prove_t3_r4_single15.cpp lines 83-97 & 230-255!!
     WAIT A SECOND! Look at prove_t3_r4_single15.cpp line 48-49:
     `if (!(jump[sqs[i]] & bit(4))) ok_raw[0] |= bit(i);`
     `if (!(jump[sqs[i]] & bit(60))) ok_raw[1] |= bit(i);`
     HOLD ON!! WHAT ABOUT Q10.46 (g6, Bf8) WHERE l_tag == 0 SO Ke1 CAN MOVE TO d1?!
"""
import ast
import pathlib
import sys
from collections import Counter, deque
import chess

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
P31_00 = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof"
P32 = P31_00 / "Checkmate-32-Proof"
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
T35 = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")

sys.path.insert(0, str(P31 / "s5"))
sys.path.insert(0, str(T35))
from inspect5 import parse as parse_s5
from routes import key as key_s5
import classify_31p_mobility as cm

print("=== 1. INSPECT Q02.18.out NO-CORNER-KNIGHT MISSES & DISCONNECTED QUIET COMPONENT SIZE! ===")
q02_lines = (P31 / "s5/Q02.18.out").read_text().splitlines()
q02_miss = {tuple(map(int, l.split()[2:])) for l in q02_lines}
print(f"  Q02.18.out total: {len(q02_lines)}")
# Sample 5 no_corner_knight misses
nc = [l for l in q02_lines if not ((int(l.split()[3]) | int(l.split()[4])) & ((1<<0)|(1<<7)|(1<<56)|(1<<63)))]
print(f"  no_corner_knight count: {len(nc)}")
for l in nc[:5]:
    b = parse_s5(l)
    print(f"    {l} | {b.fen()}")

# Pick a Q02.18 w5c3 quiet entry (e.g., Q02 18 51 17213423616 258, where Nb1 is trapped!)
# Wait: in Q02 18 51 17213423616 258, Nb1 has 0 quiet moves, Na2 can move to b4 ONLY if Nb4 moves!
# What about a Q02.18.out miss where White knight is trapped on b1 and a1 (or a2) and Black knights are free?!
# Let's check for ALL nc misses in Q02.18.out: how many have a knight trapped on b1 (or a2)?
wkn_on_b1 = sum(1 for l in nc if int(l.split()[4]) & (1 << chess.B1))
bkn_on_b1 = sum(1 for l in nc if int(l.split()[3]) & (1 << chess.B1))
kn_on_a2  = sum(1 for l in nc if (int(l.split()[3]) | int(l.split()[4])) & (1 << chess.A2))
kn_on_b1_and_a2 = sum(1 for l in nc if ((int(l.split()[3]) | int(l.split()[4])) & (1 << chess.B1)) and ((int(l.split()[3]) | int(l.split()[4])) & (1 << chess.A2)))
print(f"  In Q02.18 nc misses: W-N@b1={wkn_on_b1}, B-N@b1={bkn_on_b1}, any-N@a2={kn_on_a2}, both b1&a2={kn_on_b1_and_a2}")

# CRITICAL TEST: Take Q02 18 60 ... (or any Q02.18.out miss with W-N@b1, Ra1@a1, a3 pawn, c3 pawn)!
# In Q02.18 with a2-a3, c2-c3, Ra1@a1, and a knight on b1:
#   - White knight on b1: can move to a3 (White pawn!), c3 (White pawn!), d2 (White pawn!) -> 0 LEGAL MOVES!!
#   - Wait: can White knight on b1 EVER leave b1 quietly?! NEVER! Because a3, c3, d2 are ALL OCCUPIED BY WHITE PAWNS!
#   - So the knight on b1 is PERMANENTLY TRAPPED ON b1 FOR THE ENTIRE QUIET EPOCH!!
#   - Wait: CAN the other 3 knights and 2 Black rooks (and Ra1 -> a2) move around freely for 149 plies while Nb1 stays trapped on b1?!
#   - LET'S CHECK IF ANY POSITION WITH W-N@b1, Ra1@a1, a3+c3 PAWNS IS IN Q02.18's REACHED SET (NOT in Q02.18.out)!!
#   - Let's build a position in Q02.18 with r=50 (a2-a3, Ra1@a1, all Black pawns home), W-N@b1, W-N@f3, B-N@c6, B-N@f6!
#     Is (50, B@{c6,f6}, W@{b1,f3}) in Q02.18.out?!
u_test = (1 << chess.C6) | (1 << chess.F6)
v_test = (1 << chess.B1) | (1 << chess.F3)
print(f"  Is (r=50, B@{{c6,f6}}, W@{{b1,f3}}) in Q02.18.out? {(50, u_test, v_test) in q02_miss}")
# Wait: why is (50, {c6,f6}, {b1,f3}) NOT in Q02.18.out? Because `b1` WAS reachable BEFORE `a2-a3` and `c2-c3`!!
# THEN WHY WERE THOSE 1,602 STATES IN Q02.18.out?!
# Check what makes `p = Q02 18 51 17213423616 258` a miss!
for l in nc[:10]:
    grp, d, r, u, v = l.split(); r, u, v = int(r), int(u), int(v)
    us = [chess.square_name(s) for s in chess.scan_forward(u)]
    vs = [chess.square_name(s) for s in chess.scan_forward(v)]
    digs = [(r // (5**j)) % 5 for j in range(4)]
    print(f"    r={r:4d} digs={digs} f={r//625} B={us} W={vs}")

print("\n=== 2. CHECK Checkmate-32-Proof/capture CLOCKS ===")
cap_lines = [l for l in (P32 / "capture").read_text().splitlines() if l.strip()]
max_cap_clk = 0; max_post_slash_clk = 0
for l in cap_lines:
    parts = l.split()
    # format: tag - move starter uci ... / last_cap
    st = int(parts[3])
    mvs = [x for x in parts[4:] if x != "/"]
    b = chess.Board(); b.turn = bool(st)
    for u in mvs:
        mv = chess.Move.from_uci(u)
        assert mv in b.legal_moves, f"Illegal {u} in {l}"
        b.push(mv)
    max_cap_clk = max(max_cap_clk, b.halfmove_clock)
print(f"  Checked all {len(cap_lines)} capture lines: max end halfmove_clock = {max_cap_clk}")

print("\n=== 3. CHECK B-TAG br2 (g3/g4) SEED CLOCKS ===")
br2_dir = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/br2"
for p in sorted(br2_dir.iterdir()):
    print(f"  br2/{p.name} ({p.stat().st_size} bytes)")
# Also check how SA-6 derived br2 <= 11 in t06_fide_lift!
for p in sorted(T06.rglob("*")):
    if p.is_file() and p.suffix in (".py", ".cpp", ".txt", ".md"):
        txt = p.read_text(errors="ignore")
        if "br2" in txt:
            print(f"  'br2' in t06/{p.relative_to(T06)}:")
            for ln in txt.splitlines():
                if "br2" in ln:
                    print(f"    {ln[:120]}")

print("\n=== 4. CHECK TIER-3 GROUP COUNTS & Q10.46 (g6, Bf8) IN R4! ===")
# Check ALL 290 s5 groups classification from classify_31p_mobility!
targets = [l.split()[:2] for l in (P31 / "s5/targets.log").read_text().splitlines()]
by_class = Counter()
groups_by_class = {}
for grp, d_s in targets:
    d = int(d_s); Q = (grp[0] == "Q"); u_tag, l_tag = int(grp[1]), int(grp[2])
    t = 1 if d < 32 else 0; s = (8 if t else 48) + d % 8
    all_ex = set(); any_c = [False, False]
    for ma in range(64):
        if (ma & 16) and (u_tag == 0 or s == chess.F7): continue
        if (ma & 32) and (l_tag == 0 or s == chess.F2): continue
        if (ma & 1) and s == chess.A7: continue
        if (ma & 2) and s == chess.H7: continue
        if (ma & 4) and s == chess.A2: continue
        if (ma & 8) and s == chess.H2: continue
        b = chess.Board(); b.remove_piece_at(chess.D1 if Q else chess.F1); b.set_piece_at(d, b.remove_piece_at(s))
        for bi, (ps, pd) in enumerate([(chess.A7,chess.A6),(chess.H7,chess.H6),(chess.A2,chess.A3),(chess.H2,chess.H3),(chess.F7,chess.F6),(chess.F2,chess.F3)]):
            if ma & (1 << bi): b.set_piece_at(pd, b.remove_piece_at(ps))
        ex, cc = cm.analyze_board_mobility(b, u_tag, l_tag, allow_castles=True)
        all_ex.add(tuple(x.split("(")[0] for x in ex))
        if cc[chess.BLACK]: any_c[0] = True
        if cc[chess.WHITE]: any_c[1] = True
    worst = max(all_ex, key=lambda x: (sum(1 for y in x if y in ("Q", "B", "Kfree", "Rfree")), len(x)))
    k = (worst, tuple(any_c))
    by_class[k] += 1
    groups_by_class.setdefault(k, []).append((grp, d, chess.square_name(d)))
for k, v in sorted(by_class.items(), key=lambda x: -x[1]):
    print(f"  cnt={v:3d} worst={str(k[0]):35s} castle={k[1]} -> {groups_by_class[k][:5]}")

# CHECK Q10.46 specifically!
print("\n  CHECK R4_SINGLE_15 list for Q10.46 (u_tag=1, l_tag=0 -> Ke1 CAN MOVE TO d1!):")
R4_SINGLE_15 = [
    ("Q01",20),("Q01",22),("Q02",17),("Q02",19),("Q10",46),
    ("Q11",20),("Q11",22),("Q11",46),("Q12",17),("Q12",19),("Q12",46),
    ("Q21",20),("Q21",22),("Q22",17),("Q22",19),
]
for grp, d in R4_SINGLE_15:
    u, l = int(grp[1]), int(grp[2])
    print(f"    {grp}.{d}({chess.square_name(d)}): u_tag={u}, l_tag={l}, Ke1_free_d1={(l == 0)}")
