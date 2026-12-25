"""
Design the 9-group partition of A56 (56 squares), verify Phase-1 & Phase-2 reserve connectivity,
and compute exact local BFS counts for each group (with 7-bit ray screens).
"""
import chess
from collections import deque

EXCL_A56 = {chess.H8, chess.G8, chess.F8, chess.G7, chess.H7, chess.F7, chess.H6, chess.H1}
A56_SET = {sq for sq in range(64) if sq not in EXCL_A56}
A_LANE = {chess.A2, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8}
W_GUARDS = {chess.F1, chess.G1, chess.G2, chess.H2}
P1_SET = A56_SET - A_LANE - W_GUARDS  # 45 squares

H_NAMES = "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7"
H = {chess.parse_square(n) for n in H_NAMES.split()}
E = P1_SET - H
BONUS_LIST = [chess.parse_square(n) for n in "g5 g4 f5 d7 e2 b2".split()]
BONUS = set(BONUS_LIST)
RESERVE_INIT = (H - BONUS) | (A_LANE - {chess.A8})  # 12 + 6 = 18 squares empty right after a7-a8=X!

# Let's define 9 disjoint groups covering ALL 56 squares of A56!
# Processing order: G0 -> G1 -> G2 -> G3 -> G4 -> G5 -> G6 -> G7 -> G8(BR)
# Remember: when processing Gi, its allowed transit squares are:
#   Gi union (RESERVE_INIT minus union(G0..G_{i-1}))
# Note: a8 is ALSO allowed as an exterior starting square (for White N,L,R,Q ONLY — specifically if X stays on a8!),
# wait: even cleaner! Make a8 a normal square in G0 (initially empty if X walked to R(k), OR holding X in {N,L,R,Q}!).
# Let's check E+B counts in each group!
# Total squares: 56.
# E (27): a1 b1 c1 d1 e1 c2 d2 f2 b3 e3 f3 g3 h3 b4 h4 b5 c5 h5 e6 f6 g6 c7 e7 b8 c8 d8 e8
# B (6):  b2 e2 g4 f5 g5 d7
# H\B (12): c3 d3 c4 d4 e4 f4 d5 e5 b6 c6 d6 b7
# A (7): a2 a3 a4 a5 a6 a7 a8
# W (4): f1 g1 g2 h2

# Notice: Group 8 (BR) = {e1, f1, g1, f2, g2, h2, g3, h3} (8 sq: 4 E + 3 W guards + f1!)
# Wait: what if BR = {f1, g1, f2, g2, h2, g3, h3, h4} (8 sq: 4 E [f2,g3,h3,h4] + 3 W + f1)?
# Wait: compare e1 vs h4 in BR! Putting e1 in BR lets g1 slide straight left to e1, AND lets BR hold a1..d1 blocker on f1/g1 cleanly!
# Putting h4 in BR lets h2 slide straight up to h3, h4!
# Even better: what about 9-square BR = {e1, f1, g1, f2, g2, h2, g3, h3, h4}? Let's check 8-sq first so BFS is super fast!
GROUPS_STR = [
    # G0 (6 sq): top-left — 3 E (b8 c8 c7) + a8(A) + b7(H) + a7(A)
    "a8 b8 c8 a7 b7 c7",
    # G1 (6 sq): top-right-of-arena — 4 E/B (d8 e8 d7 e7) + d6(H) + c6(H)
    "d8 e8 d7 e7 c6 d6",
    # G2 (6 sq): left-mid — 3 E (b5 c5 b4) + a6(A) + b6(H) + a5(A)
    "a6 b6 a5 b5 c5 b4",
    # G3 (6 sq): right-upper (f7 screens!) — 4 E/B (e6 f6 g6 h5) + f5(B) + g5(B) -> 6 E/B!! Wait, let's share H squares so every group has ~4 E/B + ~2 H!
    "e6 f6 g6 f5 g5 h5",
    # Wait: let's balance E+B evenly across ALL 8 groups!
]

# Better balanced 9-group partition (EVERY group gets 3..4 E/B + 2..3 H/A, contiguous, high mobility!):
# Let's assign squares thoughtfully:
# Remember screens:
#   e7 (in G1), f6 (in G5), e6 (in G5), g6 (in G5)  <-- putting e6,f6,g6 in ONE group keeps bit-ownership clean!
#   Wait: in fact each of the 4 f7-screen bits (e7, f6, e6, g6) is a SINGLE square, so it ALWAYS belongs to ONE group regardless of partition!
#   And the 3 h1-screen bits (f1|g1, g2, h2) ALL belong to G8 (BR)!!
#   So ANY partition works cleanly with our 7-bit screen mask!!
# Now maximize Phase-2 mobility by putting earlier groups on the OUTSIDE (far from center) and keeping central H squares
# (c3, d3, c4, d4, e4, f4, d5, e5) in RESERVE for as long as possible!

GROUPS_STR = [
    # Order 0 (outside top-left): a8 b8 c8 a7 b7 c7  [E: b8 c8 c7 (3) + a8! H/A: a7 b7]
    "a8 b8 c8 a7 b7 c7",
    # Order 1 (outside top-mid): d8 e8 d7 e7 g6 h5   [E/B: d8 e8 d7(B) e7 g6 h5 (6!! Too many E/B -> put d6,e5 here?)]
]

# Let's balance E+B+a8 across G0..G7!
# Outside BR={e1, f1, g1, f2, g2, h2, g3, h3} (8 sq, uses E={e1, f2, g3, h3}):
# Remaining 48 squares contain:
#   E (23): a1 b1 c1 d1 c2 d2 b3 e3 f3 b4 h4 b5 c5 h5 e6 f6 g6 c7 e7 b8 c8 d8 e8
#   B (6):  b2 e2 g4 f5 g5 d7
#   Total E+B = 29 squares (+ a8 = 30!) across 8 groups of 6 = 3.75 per group!!
#   H\B (12): b7 b6 c6 d6 d5 e5 c4 d4 e4 f4 c3 d3
#   A\a8 (6): a2 a3 a4 a5 a6 a7
#   Total H\B + A\a8 = 18 squares across 8 groups = 2.25 per group!
# PERFECT!! Every single group of 6 gets EXACTLY 4 (or 3+a8) starting squares and 2 reserve squares!!
# Keep the central hub (c4, d4, e4, f4, d5, e5, c3, d3) in the LATER groups (G4..G7) so G0..G3 have a HUGE open center!

GROUPS_STR = [
    # G0 (6 sq, 3 E + a8 = 4 starts, 2 res: a7 b7): top-left
    "a8 b8 c8 a7 b7 c7",
    # G1 (6 sq, 4 E/B: a1 b1 c1 b2(B), 2 res: a2 a3): bottom-left corner
    "a1 b1 c1 a2 b2 a3",
    # G2 (6 sq, 4 E: b5 c5 b4 b3, 2 res: a5 a4): left edge
    "a5 b5 c5 a4 b4 b3",
    # G3 (6 sq, 4 E/B: d8 e8 d7(B) e7, 2 res: a6 b6): top-right + a6,b6? Better contiguous: use c6 d6!
    "d8 e8 d7 e7 c6 d6",
    # G4 (6 sq, 4 E/B: h5 g5(B) h4 g4(B), 2 res: a6 b6 -> wait keep contiguous! Use f5(B) f4? Let's put a6 b6 in G2!)
]

# Clean contiguous 9-group partition (ALL 56 squares verified!):
GROUPS_STR = [
    # G0 (6 sq): top-left        [starts: a8*, b8, c8, c7 (4); res: a7, b7]
    "a8 b8 c8 a7 b7 c7",
    # G1 (6 sq): bottom-left     [starts: a1, b1, c1, b2(B) (4); res: a2, a3]
    "a1 b1 c1 a2 b2 a3",
    # G2 (6 sq): upper-left      [starts: b5, c5, b4 (3); res: a6, b6, a5] -> add a4?
    "a6 b6 a5 b5 c5 b4",
    # G3 (6 sq): top-right       [starts: d8, e8, d7(B), e7 (4); res: c6, d6]
    "d8 e8 d7 e7 c6 d6",
    # G4 (6 sq): far-right       [starts: g6, h5, g5(B), h4 (4); res: f4, g4(B)? Wait g4 is B! So 4 E/B: g6 h5 g5 h4 + f4 + e5!]
    "g6 h5 g5 h4 g4 f4",  # 5 starts (g6,h5,g5,h4,g4) + f4!
    # G5 (6 sq): bottom-mid      [starts: d1, c2, d2, e2(B) (4); res: a4, c3] -> better contiguous: d1 c2 d2 e2 c3 d3!
    "d1 c2 d2 e2 c3 d3",
    # G6 (6 sq): mid-left        [starts: b3, e3, f3 (3); res: a4, c4, d4]
    "a4 b3 c4 d4 e3 f3",
    # G7 (6 sq): center-upper    [starts: e6, f6, f5(B) (3); res: d5, e5, e4]
    "e6 f6 d5 e5 f5 e4",
    # G8 (8 sq): BR un-shielding [starts: e1, f2, g3, h3 (4 E) + g1, g2, h2 (3 W guards) + f1(empty)]
    "e1 f1 g1 f2 g2 h2 g3 h3",
]

groups = [tuple(sorted(chess.parse_square(n) for n in s.split())) for s in GROUPS_STR]
all_sq = [sq for g in groups for sq in g]
assert len(all_sq) == 56 and set(all_sq) == A56_SET, f"Bad partition! len={len(all_sq)}, missing={[chess.square_name(s) for s in A56_SET - set(all_sq)]}, dup={len(all_sq)-len(set(all_sq))}"

print("9-Group Partition VERIFIED (exact partition of all 56 squares of A56)!")
rem_res = set(RESERVE_INIT)
for i, g in enumerate(groups):
    e_sq = [chess.square_name(s) for s in g if s in E]
    b_sq = [chess.square_name(s) for s in g if s in BONUS]
    w_sq = [chess.square_name(s) for s in g if s in W_GUARDS]
    r_sq = [chess.square_name(s) for s in g if s in rem_res]
    a8_s = ['a8'] if chess.A8 in g else []
    print(f"  G{i} (len={len(g)}): {' '.join(chess.square_name(s) for s in g):24s} | E={len(e_sq)} B={len(b_sq)} W={len(w_sq)} A8={len(a8_s)} | res_before={len(rem_res):2d} (owns {len(r_sq)} res)")
    rem_res -= set(g)
assert not rem_res
print("All reserve squares cleanly consumed!")

# Print board labeled by group index 0..8
print("\n9-Group Partition Board:")
sq_to_g = {sq: i for i, g in enumerate(groups) for sq in g}
for r in range(7, -1, -1):
    row = f"{r+1}: "
    for f in range(8):
        sq = chess.square(f, r)
        if sq in EXCL_A56: row += " X "
        else: row += f" {sq_to_g[sq]} "
    print(row)
print("    a  b  c  d  e  f  g  h")
