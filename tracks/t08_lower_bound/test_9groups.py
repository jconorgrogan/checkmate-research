"""
Design and verify the exact 9-group partition of A56 (8 x 6-square groups + 1 x 8-square BR un-shielding group).
Also verify Phase-1 highway H, 6 bonus interior deliveries B, and a8 -> targets[X] strictly avoiding B!
"""
import chess
from collections import deque

EXCL_A56 = {chess.H8, chess.G8, chess.F8, chess.G7, chess.H7, chess.F7, chess.H6, chess.H1}
A56_SET = {sq for sq in range(64) if sq not in EXCL_A56}
A_LANE = {chess.A2, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8}
W_GUARDS = {chess.F1, chess.G1, chess.G2, chess.H2}
P1_SET = A56_SET - A_LANE - W_GUARDS  # 45 squares

ATK = {}
BTW = [[chess.between(u, v) for v in range(64)] for u in range(64)]
for pt in [chess.ROOK, chess.BISHOP, chess.QUEEN, chess.KNIGHT]:
    b = chess.Board.empty()
    arr = [0] * 64
    for u in range(64):
        b.set_piece_at(u, chess.Piece(pt, chess.WHITE))
        arr[u] = b.attacks_mask(u)
        b.remove_piece_at(u)
    ATK[pt] = arr

FORBID = {
    'N': {chess.G6},
    'n': {chess.F2, chess.G3},
    'R': set(),
    'Q': set(),
    'L': {s for s in range(64) if chess.BB_DARK_SQUARES & (1 << s)},
    'D': {s for s in range(64) if chess.BB_LIGHT_SQUARES & (1 << s)},
}
PT_MAP = {'N': chess.KNIGHT, 'n': chess.KNIGHT, 'R': chess.ROOK, 'Q': chess.QUEEN, 'L': chess.BISHOP, 'D': chess.BISHOP}

def bfs_strict(k, start, free_set, target_set):
    pt = PT_MAP[k]; forb = FORBID[k]
    if start in forb: return {}
    free_mask = sum(1 << s for s in free_set)
    dist = {start: 0}
    q = deque([start])
    while q:
        u = q.popleft()
        d = dist[u]
        m = ATK[pt][u]
        for v in (free_set | target_set):
            if v in dist or v in forb or not (m & (1 << v)): continue
            if pt != chess.KNIGHT and (BTW[u][v] & ~free_mask): continue
            dist[v] = d + 1
            if v in free_set:
                q.append(v)
    return {v: d for v, d in dist.items() if v in target_set}

# Highway H (18 squares): Sup+b7-c7+c4
H_NAMES = "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7"
H = {chess.parse_square(n) for n in H_NAMES.split()}
E = P1_SET - H
assert len(H) == 18 and len(E) == 27 and H <= P1_SET

# Compute exact targets[k] subset E (connected through H)
H_mask = sum(1 << s for s in H)
targets = {}
for k in ['N', 'n', 'L', 'D', 'R', 'Q']:
    vH = sorted(H - FORBID[k])
    seen = set(); comps = []
    for u in vH:
        if u in seen: continue
        r = bfs_strict(k, u, H, set(vH))
        c = set(r.keys()); seen |= c; comps.append(c)
    comps.sort(key=len, reverse=True)
    main_H = comps[0]
    pt = PT_MAP[k]
    t_k = set()
    for u in E - FORBID[k]:
        m = ATK[pt][u]
        for v in main_H:
            if (m & (1 << v)) and (pt == chess.KNIGHT or (BTW[u][v] & ~H_mask) == 0):
                t_k.add(u); break
    targets[k] = t_k

print("H (18):", ' '.join(chess.square_name(s) for s in sorted(H)))
print("E (27):", ' '.join(chess.square_name(s) for s in sorted(E)))
for k in ['N', 'n', 'L', 'D', 'R', 'Q']:
    print(f"  targets[{k}] ({len(targets[k]):2d}): {' '.join(chess.square_name(s) for s in sorted(targets[k]))}")

# Print board showing H, E, A (a-lane), W (White guards), X (shelter)
print("\nPhase-1 Board Layout:")
for r in range(7, -1, -1):
    row = f"{r+1}: "
    for f in range(8):
        sq = chess.square(f, r)
        if sq in EXCL_A56: row += " X "
        elif sq in W_GUARDS: row += " W "
        elif sq in A_LANE: row += " A "
        elif sq in H: row += " H "
        else: row += " E "
    print(row)
print("    a  b  c  d  e  f  g  h")

# Check Phase-1 worst-case cost for 18 mobile officers (assuming ALL 18 can start on any compatible squares of E)!
# Temp squares: e6 (Light, in N,n,L,R,Q) and f6 (Dark, in N,n,D,R,Q)
temp_L = chess.E6
temp_D = chess.F6
for k in ['N', 'n', 'L', 'R', 'Q']: assert temp_L in targets[k], f"e6 not in {k}"
for k in ['N', 'n', 'D', 'R', 'Q']: assert temp_D in targets[k], f"f6 not in {k}"

# Compute max pairwise distance in targets[k] through H, plus worst temp detour:
print("\nPhase-1 worst single-piece distances & temp detours:")
for k in ['N', 'n', 'L', 'D', 'R', 'Q']:
    t_k = targets[k]
    z = temp_D if k == 'D' else temp_L
    max_uv = max(max(bfs_strict(k, u, H, t_k).values()) for u in t_k)
    max_zv = max(bfs_strict(k, z, H, t_k).values())
    print(f"  {k}: max_dist={max_uv}, from_temp({chess.square_name(z)})={max_zv}")

# Now test candidate bonus interior squares B (pre-filled BEFORE a7-a8=X!)
# For each bonus square b_j in order [b_0, b_1, ..., b_{r-1}]:
#   - Allowed piece types k (say N, n, Q, and R where possible, or even L/D!)
#   - Starting from E, route strictly through H \ {b_0, ..., b_{j-1}} to b_j!
#   - Require >= 18 starting squares in targets[k] to reach b_j (so since at most 17 other pieces occupy E, a distinct free start ALWAYS exists!! Wait: 18 total pieces in Phase 1 -> at most 17 others!)
#   - ALSO require that AFTER all bonus squares B are occupied, a8 can STILL reach EVERY square in targets[k] (for k in N, L, R, Q) strictly through (H \ B) | {a2..a7}!!
#   Wait: check what happens if we pick B = [g5, g4, f5, d7, e2, b2] (6 squares, just like Supply-Checks!)
bonus_cand = [chess.parse_square(n) for n in "g5 g4 f5 d7 e2 b2".split()]
print("\nTesting bonus sequence:", [chess.square_name(s) for s in bonus_cand])
rem_H = set(H)
for sq in bonus_cand:
    allowed_k = []
    for k in ['N', 'n', 'L', 'D', 'R', 'Q']:
        if sq in FORBID[k]: continue
        # Find all u in targets[k] that can reach sq through rem_H \ {sq} (and landing on sq)
        # By reversibility, BFS from sq through rem_H to targets[k]!
        dmap = bfs_strict(k, sq, rem_H - {sq}, targets[k])
        # Count how many u in targets[k] reach sq
        cnt = len(dmap)
        # Need >= 18 for N/n/R/Q (since up to 17 other pieces!), or >= 11 for L/D (since up to 10 bishops + other pieces -> wait, other pieces could occupy L/D squares too, so need >= 18? Only 11 L-squares exist in E, so L/D CANNOT be guaranteed by simple counting of >=18 unless we reserve L/D! That's why Supply-Checks only allowed N, n, Q, R on bonus squares!!)
        if cnt >= 18:
            ds = sorted(dmap.values())
            allowed_k.append(f"{k}(cnt={cnt},d18={ds[17]})")
    print(f"  {chess.square_name(sq)}: {', '.join(allowed_k)}")
    rem_H.remove(sq)

# Check a8 -> targets[k] strictly through rem_H | {a2..a7}!
a_free_after = rem_H | (A_LANE - {chess.A8})
print("\nChecking a8 -> targets[k] AFTER bonus squares filled (via remaining H | a2..a7):")
for k in ['N', 'L', 'R', 'Q']:
    dmap = bfs_strict(k, chess.A8, a_free_after, targets[k])
    print(f"  {k}: reaches {len(dmap)}/{len(targets[k])}, max_dist={max(dmap.values(), default=-1)}")

# WAIT A SECOND!! What if a8=X ONLY needs to reach a SUBSET of targets[k] — NO, we want a8=X to be ANY White piece in {N,L,R,Q} so it can start in ANY group!
# Let's check which squares of targets[k] were missed if any!
for k in ['N', 'L', 'R', 'Q']:
    dmap = bfs_strict(k, chess.A8, a_free_after, targets[k])
    miss = [chess.square_name(s) for s in sorted(targets[k]) if s not in dmap]
    if miss: print(f"    {k} missed: {miss}")
