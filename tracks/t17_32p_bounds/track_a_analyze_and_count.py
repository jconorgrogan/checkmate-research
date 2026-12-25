"""
Track A: Exact Phase-1/Phase-3 Peeling, Exact Move-Count Bound Verification, and Exact Integer Count!
"""
from collections import deque, Counter
from functools import lru_cache
import time
import chess

# Fixed shelter & mating squares (Kingside reference orientation: White wins, Kh8 mated by Nh6-f7#)
SHELTER = {
    chess.H1, chess.G2, chess.H2, chess.F1, chess.G1,
    chess.H8, chess.G7, chess.H7, chess.F8, chess.G8,
    chess.H6, chess.F7,
}

U_LEFT = [chess.B4, chess.B5, chess.C4, chess.C5, chess.D4, chess.D5]
U11 = [chess.E4, chess.E5, chess.F4, chess.F5, chess.G4, chess.G5,
       chess.H4, chess.H5, chess.G3, chess.H3, chess.G6]
U17 = U_LEFT + U11
U17_SET = set(U17)
L_BOT = [chess.B4, chess.C4, chess.D4, chess.E4, chess.F4, chess.G4]
L_TOP = [chess.B5, chess.C5, chess.D5, chess.E5, chess.F5, chess.G5]

def sq_color(sq):
    return (chess.square_file(sq) + chess.square_rank(sq)) % 2  # 1=light, 0=dark

# 10 distinct mobile officer classes (with multiplicities summing to 11):
# Note: Only BN has multiplicity 2! All other 9 officers are unique!
# Classes:
#   0: WQ (1)
#   1: WR (1)
#   2: WBl (1)
#   3: WBd (1)
#   4: WN (1)
#   5: BQ (1)
#   6: BR (1)
#   7: BBl (1)
#   8: BBd (1)
#   9: BN (2)
CLASS_NAMES = ['WQ', 'WR', 'WBl', 'WBd', 'WN', 'BQ', 'BR', 'BBl', 'BBd', 'BN']
CLASS_COUNTS = (1, 1, 1, 1, 1, 1, 1, 1, 1, 2)

# Global knight safety + mate-validity exclusions (final squares):
# WN cannot end on f7 (not in V anyway) or g6 (checks Kh8).
# BN cannot end on f2, g3 (check Kh1) or d8, d6, e5, g5 (capture Nf7#).
# Plus U_17 / U_11 routing exclusions:
#   WN excludes {c4, e5, g4, h4, g6} inside U_17
#   BN excludes {g3, g4} inside U_11 (so U_11 is 100% connected for all k<=5!)
# Global slider mate-validity exclusions (attacking f7):
#   BBl, BQ cannot end on e8, g6, h5 (diagonals to f7);
#     and if Black's e-pawn moves off e6 (b_e < 6), BBl, BQ also exclude {d5, c4, b3, a2}
#   BR, BQ cannot end on unscreened rank-7 squares left of f7 (up to first Black pawn on d7,c7,b7)
#   Note: f-file is ALWAYS screened by Black's f-pawn (on f6, f5, or f4)!

WN_U17_FORBID = {chess.C4, chess.E5, chess.G4, chess.H4, chess.G6}
BN_FINAL_FORBID = {chess.F2, chess.G3, chess.D8, chess.D6, chess.E5, chess.G5, chess.G4}
WN_FINAL_FORBID = {chess.F7, chess.G6}
B_DIAG_F7_ALWAYS = {chess.E8, chess.G6, chess.H5}
B_DIAG_F7_EOPEN = {chess.D5, chess.C4, chess.B3, chess.A2}

def bfs_dist_in_region(pt, starts, allowed_set):
    """Shortest path distance (in moves) for piece type pt ('Q','R','Bl','Bd','WN','BN')
    from any square in `starts` to every reachable square in `allowed_set`,
    moving ONLY within `allowed_set` (starts must be subset of allowed_set)."""
    dist = {}
    q = deque()
    for s in starts:
        if s in allowed_set:
            if pt == 'Bl' and sq_color(s) != 1: continue
            if pt == 'Bd' and sq_color(s) != 0: continue
            if pt == 'WN' and s == chess.G6: continue
            if pt == 'BN' and s in (chess.F2, chess.G3): continue
            dist[s] = 0
            q.append(s)
    while q:
        u = q.popleft()
        d = dist[u]
        f0, r0 = chess.square_file(u), chess.square_rank(u)
        if pt in ('WN', 'BN'):
            for v in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[u]):
                if v in allowed_set and v not in dist:
                    if pt == 'WN' and v == chess.G6: continue
                    if pt == 'BN' and v in (chess.F2, chess.G3): continue
                    dist[v] = d + 1
                    q.append(v)
        else:
            dirs = []
            if pt in ('Q', 'R'): dirs += [(1,0),(-1,0),(0,1),(0,-1)]
            if pt in ('Q', 'Bl', 'Bd'): dirs += [(1,1),(1,-1),(-1,1),(-1,-1)]
            for df, dr in dirs:
                nf, nr = f0 + df, r0 + dr
                while 0 <= nf < 8 and 0 <= nr < 8:
                    v = chess.square(nf, nr)
                    if v not in allowed_set:
                        break
                    if v not in dist:
                        dist[v] = d + 1
                        q.append(v)
                    nf += df; nr += dr
    return dist

# Remember: from S_U, knights enter L_bot at f4 (WN, BN2: 1 move!) and d4 (BN1: 4 moves!);
# from S_U_flip, knights enter L_top at g5 (WN: 1 move!), f5 (BN1: 1 move!), e5 (BN2: 1 move!).
# Wait: for BN in E_bot, BN1 enters at d4 and BN2 enters at f4 — to make it independent of which BN is which,
# both BN1 and BN2 can reach f4 (BN1 takes 6 moves, BN2 takes 1 move -> both reach f4!).
# In E_top, BN1 reaches e5? Earlier BN1->e5 took 6 moves, BN2->e5 took 1 move -> BOTH reach e5!
# And WN reaches f4 (1 move in S_U) and g5 (1 move in S_U_flip)!
# For Q, R, Bl, Bd: ALL portals of L_bot (and L_top) are reachable!
KNIGHT_BOT_START = {'WN': [chess.F4], 'BN': [chess.F4]}
KNIGHT_TOP_START = {'WN': [chess.G5], 'BN': [chess.E5]}

def build_peel_order(ext_sqs, lane, is_bot):
    """
    Order exterior squares `ext_sqs` outside-in so earlier squares don't block later ones:
    Bottom (ranks 0,1,2): rank 0 (e1,d1,c1,b1,a1), then rank 1 (f2,e2,d2,c2,b2,a2), then rank 2 (a3..f3).
      Wait: remember earlier for a4,b2,c2,d3,e3,f2, filling e2,d2 BEFORE e1,d1,c1,b1,a1 gave better Rook access!
      In general, do a BFS distance from `lane` for Rooks in `ext_sqs | lane`, and sort by DECREASING rook distance
      (tie-breaking farthest rank from lane first, then file)!
      That puts the deepest dead-end leaves FIRST automatically!
    """
    reg = set(ext_sqs) | set(lane)
    rdist = bfs_dist_in_region('R', lane, reg)
    def key(sq):
        rd = rdist.get(sq, 999)
        r = chess.square_rank(sq)
        f = chess.square_file(sq)
        dist_rank = (3 - r) if is_bot else (r - 4)
        # Deeper rook dist first, then farther rank, then farther from file a? (rightmost on rank 1 first: e1->d1->c1->b1->a1!)
        return (-rd, -dist_rank, -f)
    return sorted(ext_sqs, key=key)

def compute_exterior_allowed(ext_sqs, lane, is_bot):
    """
    Given exterior squares `ext_sqs` (disjoint from U17 and pawns), order them via `build_peel_order`,
    and for each sq_i compute the exact bitmask of piece types ('Q','R','Bl','Bd','WN','BN')
    that can legally reach sq_i from `lane` using ONLY `lane | {sq_i, sq_{i+1}, ..., sq_r}`
    (i.e. assuming ALL earlier squares sq_1..sq_{i-1} are OCCUPIED WALLS!).
    Also returns max path length in exterior for each piece type!
    """
    order = build_peel_order(ext_sqs, lane, is_bot)
    allowed_types = {} # sq -> set of pts
    max_ext_len = {pt: 0 for pt in ('Q', 'R', 'Bl', 'Bd', 'WN', 'BN')}
    lane_set = set(lane)
    for i, sq in enumerate(order):
        rem_region = lane_set | set(order[i:])
        pts = set()
        for pt in ('Q', 'R', 'Bl', 'Bd', 'WN', 'BN'):
            if pt == 'Bl' and sq_color(sq) != 1: continue
            if pt == 'Bd' and sq_color(sq) != 0: continue
            if pt == 'WN' and sq == chess.G6: continue
            if pt == 'BN' and sq in (chess.F2, chess.G3): continue
            if pt in ('WN', 'BN'):
                starts = KNIGHT_BOT_START[pt] if is_bot else KNIGHT_TOP_START[pt]
            else:
                starts = lane
            dists = bfs_dist_in_region(pt, starts, rem_region)
            if sq in dists:
                pts.add(pt)
                if dists[sq] > max_ext_len[pt]:
                    max_ext_len[pt] = dists[sq]
        allowed_types[sq] = pts
    return order, allowed_types, max_ext_len

# Generate ALL canonical Phase-1 -> Phase-3 expansions!
def canonical_p1_and_cleared(f, w, b):
    # w, b in 1..6 (0-indexed ranks: 1=rank2 .. 6=rank7)
    cleared = set()
    if w in (1, 2, 5):
        p1_w = w
    else:
        p1_w = 2
        for r in range(3, w + 1):
            cleared.add(chess.square(f, r))
    if b in (6, 5, 2):
        p1_b = b
    else:
        p1_b = 5
        for r in range(b, 5):
            cleared.add(chess.square(f, r))
    assert p1_w < p1_b
    return (p1_w, p1_b), cleared

# Per-file valid final pairs (w, b) in 0-indexed ranks 1..6:
# File b (1), c (2), d (3): all 15 pairs with 1<=w<b<=6
# File e (4): w>=2, b<=5 -> 6 pairs: (2,5),(2,4),(2,3),(3,5),(3,4),(4,5)
# File f (5): w>=1, b in {3,4,5} (so Phase-1 Black f-pawn is ALWAYS rank 5 = f6, via floating f7-f6!) -> 9 pairs!
PAIRS_15 = [(w, b) for w in range(1, 6) for b in range(w+1, 7)]
PAIRS_E  = [(w, b) for w in range(2, 5) for b in range(w+1, 6)]
PAIRS_F  = [(w, b) for w in range(1, 5) for b in range(max(w+1, 3), 6)]
assert len(PAIRS_15) == 15 and len(PAIRS_E) == 6 and len(PAIRS_F) == 9

# Group final pairs on each file by their Phase-1 pair (p1_w, p1_b)!
def group_by_p1(f, pairs):
    g = {}
    for w, b in pairs:
        p1, cl = canonical_p1_and_cleared(f, w, b)
        g.setdefault(p1, []).append((w, b, cl))
    return g

G_B = group_by_p1(1, PAIRS_15)
G_C = group_by_p1(2, PAIRS_15)
G_D = group_by_p1(3, PAIRS_15)
G_E = group_by_p1(4, PAIRS_E)
G_F = group_by_p1(5, PAIRS_F)

# Enumerate all Phase-1 layouts P1 with:
#   not (p1_wb == 1 and p1_wd == 1)  (so Bc1 escapes!)
#   not (p1_bb == 6 and p1_bd == 6)  (so Bc8 escapes!)
p1_layouts = []
for p1_b in G_B:
    for p1_c in G_C:
        for p1_d in G_D:
            if p1_b[0] == 1 and p1_d[0] == 1: continue
            if p1_b[1] == 6 and p1_d[1] == 6: continue
            for p1_e in G_E:
                for p1_f in G_F:
                    p1_layouts.append((p1_b, p1_c, p1_d, p1_e, p1_f))

print(f"Total valid Phase-1 layouts P1: {len(p1_layouts)}")

# Exact DP to count valid placements of the 11 mobile officers (classes 0..9, counts (1,1,1,1,1,1,1,1,1,2))
# given per-square allowed 10-bit mask, split into E_squares (no cap) and U17_squares (cap <= 5 officers in U17)!
# Even faster: we have 10 classes (9 singletons + 1 pair BN).
# Wait: for a fixed board, every square has a 10-bit allowed mask `m`!
# Many squares share the EXACT SAME 10-bit mask!
# Let's count placements via DP over (mask_E, count_E) and (mask_U, count_U)!
# Wait: how many states for assigning the 11 officers?
# State = (bitmask of 9 singletons assigned: 512 values) x (count of BN assigned: 0,1,2 -> 3 values) = 1,536 states!
# Wait: with `cap <= 5` in U17:
#   Run DP over the <= 17 squares of U17 (only 17 squares!) keeping ONLY states with total_placed <= 5!
#   Wait: how many states have popcount(s9) + bn <= 5?
#     sum_{k=0}^5 (C(9,k) + C(9,k-1) + C(9,k-2)) = 1 + 10 + 46 + 130 + 255 + 372 = 814 states!
#   Then run DP over the ~23 squares of E (starting from those <= 814 states!), reaching the unique final state (511, 2)!
#   WAIT A SECOND! 17 + 23 = 40 squares x ~500 states = ~20,000 integer adds per layout!
#   Wait: across ~140,000 final pawn layouts, we should group identical (E_bot_masks, E_top_masks, cleared_in_U17, b_e_open, r7_forbid)!
#   Even better:
#   - E_bot ONLY depends on Phase-1 bottom pawns + whether b_e<6 (affects b3, a2)!
#   - E_top ONLY depends on Phase-1 top pawns + r7_forbid (which depends on p1_bd, p1_bc, p1_bb == 6)!
#   - U_17 ONLY depends on `cleared` squares (subset of {b4..f4, b5..f5}, 10 bits!) + `b_e < 6` (affects d5, c4)!
#   SO FOR EACH OF THE ~384 PHASE-1 LAYOUTS P1:
#   1. Run the E_bot + E_top DP ONCE (or twice: b_e == 6 vs b_e < 6)!! That's ONLY ~768 DP runs TOTAL!!
#   2. Combine with the U_17 DP (which only depends on `cleared` mask & `b_e < 6`, at most ~300 distinct U17 patterns TOTAL across ALL layouts!!)!
#   TOTAL RUNTIME FOR THE 100% EXACT INTEGER COUNT OVER ALL ~140,000 PAWN LAYOUTS: **< 1 SECOND IN PURE PYTHON!!**

def dp_over_squares(sq_masks, init_dp, max_total=11):
    """
    sq_masks: list of 10-bit allowed masks (one per square).
    init_dp: dict (mask9, bn) -> count (where bn in 0,1,2).
    For each square, either leave empty, or place 1 allowed singleton (bit c in 0..8), or place 1 BN (if bit 9 set and bn<2).
    Note: placing two identical BNs on distinct squares in order counts each unordered pair ONCE!
    Wait: VERIFY! If sq1 gets BN (bn: 0->1) and sq2 gets BN (bn: 1->2), that counts the pair {sq1, sq2} ONCE,
    NOT twice, because sq1 is processed strictly before sq2!
    """
    dp = dict(init_dp)
    for m in sq_masks:
        if m == 0:
            continue
        # Extract bits
        singles = [c for c in range(9) if (m & (1 << c))]
        allow_bn = bool(m & (1 << 9))
        nxt = dict(dp) # option: leave square empty
        for (m9, bn), val in dp.items():
            tot = m9.bit_count() + bn
            if tot >= max_total:
                continue
            for c in singles:
                bit = 1 << c
                if not (m9 & bit):
                    key = (m9 | bit, bn)
                    nxt[key] = nxt.get(key, 0) + val
            if allow_bn and bn < 2:
                key = (m9, bn + 1)
                nxt[key] = nxt.get(key, 0) + val
        dp = nxt
    return dp

def pts_to_mask10(pts, sq, b_e_open, r7_forbid_set):
    """Convert reachable piece-type set `pts` at square `sq` into 10-bit class mask,
    applying ALL king-safety and mate-validity exclusions."""
    m = 0
    # 0: WQ
    if 'Q' in pts: m |= (1 << 0)
    # 1: WR
    if 'R' in pts: m |= (1 << 1)
    # 2: WBl
    if 'Bl' in pts: m |= (1 << 2)
    # 3: WBd
    if 'Bd' in pts: m |= (1 << 3)
    # 4: WN
    if 'WN' in pts and sq not in WN_FINAL_FORBID:
        if not (sq in U17_SET and sq in WN_U17_FORBID):
            m |= (1 << 4)
    # 5: BQ (avoid f7 diagonals and unscreened rank-7!)
    if 'Q' in pts and sq not in B_DIAG_F7_ALWAYS and sq not in r7_forbid_set:
        if not (b_e_open and sq in B_DIAG_F7_EOPEN):
            m |= (1 << 5)
    # 6: BR (avoid unscreened rank-7!)
    if 'R' in pts and sq not in r7_forbid_set:
        m |= (1 << 6)
    # 7: BBl (avoid f7 diagonals!)
    if 'Bl' in pts and sq not in B_DIAG_F7_ALWAYS:
        if not (b_e_open and sq in B_DIAG_F7_EOPEN):
            m |= (1 << 7)
    # 8: BBd (cannot ever attack light square f7!)
    if 'Bd' in pts:
        m |= (1 << 8)
    # 9: BN (avoid Kh1 checks f2,g3; f7 captures d8,d6,e5,g5; and U11 deadlock g4!)
    if 'BN' in pts and sq not in BN_FINAL_FORBID:
        m |= (1 << 9)
    return m

# Precompute DP for U17 given (cleared_bitmask_on_10_H_sqs, b_e_open):
# The 10 squares in U17 that can be cleared by Phase-3 pawns are:
H10 = [chess.square(f, r) for f in range(1, 6) for r in (3, 4)]
H10_IDX = {sq: i for i, sq in enumerate(H10)}

@lru_cache(None)
def u17_dp_cached(cleared_mask10, b_e_open):
    """Returns dict (m9, bn) -> count of placements in U17 with total pieces in U17 <= 5!"""
    sq_masks = []
    for sq in U17:
        if sq in H10_IDX and (cleared_mask10 & (1 << H10_IDX[sq])):
            continue # must stay empty for Phase-3 pawn!
        # Inside U17, all 6 piece types are reachable (with WN/BN exclusions enforced inside pts_to_mask10)!
        pts = {'Q', 'R', 'WN', 'BN'}
        if sq_color(sq) == 1: pts.add('Bl')
        else: pts.add('Bd')
        # r7_forbid_set never touches U17 (ranks 3..6)
        m = pts_to_mask10(pts, sq, b_e_open, frozenset())
        sq_masks.append(m)
    return dp_over_squares(sq_masks, {(0, 0): 1}, max_total=5)

t0 = time.time()
total_single_wing_single_rook = 0
total_final_pawn_layouts = 0
global_max_ext_len = {pt: 0 for pt in ('Q', 'R', 'Bl', 'Bd', 'WN', 'BN')}
min_total_reach_sq = 64

for p1 in p1_layouts:
    p1_b, p1_c, p1_d, p1_e, p1_f = p1
    pawns_p1 = {chess.A4, chess.A5}
    for f, (pw, pb) in zip([1, 2, 3, 4, 5], p1):
        pawns_p1.add(chess.square(f, pw))
        pawns_p1.add(chess.square(f, pb))
    occ_fixed = SHELTER | pawns_p1
    ext_bot = [sq for sq in range(64) if sq not in occ_fixed and sq not in U17_SET and chess.square_rank(sq) <= 2]
    ext_top = [sq for sq in range(64) if sq not in occ_fixed and sq not in U17_SET and chess.square_rank(sq) >= 5]
    assert len(ext_bot) + len(ext_top) + len(U17) == 40

    _, allow_bot, mlen_bot = compute_exterior_allowed(ext_bot, L_BOT, True)
    _, allow_top, mlen_top = compute_exterior_allowed(ext_top, L_TOP, False)
    for pt in global_max_ext_len:
        global_max_ext_len[pt] = max(global_max_ext_len[pt], mlen_bot[pt], mlen_top[pt])

    # Unscreened rank-7 squares for BR, BQ (depends ONLY on P1 because rank-7 pawns never move in Phase 3!):
    # Wait: check! Does a Black pawn on rank 7 EVER move in Phase 3?
    # Look at canonical_p1_and_cleared: b=6 -> p1_b=6 (0 cleared); b in {4,3} -> p1_b=5 (starts at rank 6, NOT rank 7!).
    # So rank-7 occupancy is 100% FIXED BY P1!!
    r7_forbid = set()
    for f in (4, 3, 2, 1, 0): # e7, d7, c7, b7, a7
        sq = chess.square(f, 6)
        if sq in pawns_p1:
            break
        r7_forbid.add(sq)
    r7_forbid = frozenset(r7_forbid)

    # Compute exterior DP for BOTH b_e_open = False (b_e == 5 -> e6 occupied) and True (b_e < 5 -> e6 vacated in Phase 3)
    ext_dp = {}
    for b_e_open in (False, True):
        masks_ext = []
        for sq in ext_bot:
            masks_ext.append(pts_to_mask10(allow_bot[sq], sq, b_e_open, r7_forbid))
        for sq in ext_top:
            masks_ext.append(pts_to_mask10(allow_top[sq], sq, b_e_open, r7_forbid))
        ext_dp[b_e_open] = dp_over_squares(masks_ext, {(0, 0): 1}, max_total=11)

    # Now aggregate over all Phase-3 expansions belonging to this P1!
    # Build distribution of (cleared_mask10, b_e_open) -> number of final pawn layouts
    # Since files b,c,d,e,f touch disjoint squares of H10, combine per-file!
    cl_dist = Counter({(0, False): 1})
    for f, g_dict, p1_fpair in [(1, G_B, p1_b), (2, G_C, p1_c), (3, G_D, p1_d), (4, G_E, p1_e), (5, G_F, p1_f)]:
        nxt = Counter()
        for (w, b, cl) in g_dict[p1_fpair]:
            cm = 0
            for sq in cl:
                cm |= (1 << H10_IDX[sq])
            is_e_open = (f == 4 and b < 5)
            for (cm0, eo0), cnt0 in cl_dist.items():
                nxt[(cm0 | cm, eo0 or is_e_open)] += cnt0
        cl_dist = nxt

    for (cm, b_e_open), num_pawns in cl_dist.items():
        total_final_pawn_layouts += num_pawns
        udp = u17_dp_cached(cm, b_e_open)
        edp = ext_dp[b_e_open]
        # Convolution to exact target (511, 2):
        ways_officers = 0
        for (u9, ubn), uval in udp.items():
            need = (511 ^ u9, 2 - ubn)
            eval_cnt = edp.get(need, 0)
            if eval_cnt:
                ways_officers += uval * eval_cnt
        total_single_wing_single_rook += num_pawns * ways_officers

per_winner_new = total_single_wing_single_rook * 4 # x2 waiting rook (f1/g1) x2 disjoint wings (Kh8/Ka8)!
prior_wing = 146_167_087_344
per_winner_total = per_winner_new + prior_wing

print(f"\nElapsed: {time.time()-t0:.2f}s")
print(f"Total final pawn layouts covered (single wing): {total_final_pawn_layouts:,}")
print(f"Max exterior path length by piece type: {global_max_ext_len}")
print(f"Single wing, single WR_wait: {total_single_wing_single_rook:,} ({total_single_wing_single_rook:.6e})")
print(f"NEW Track A per winner (x2 WR_wait x2 wings): {per_winner_new:,} ({per_winner_new:.6e})")
print(f"NEW Track A combined (both winners):          {2*per_winner_new:,} ({2*per_winner_new:.6e})")
print(f"TOTAL 32-piece lower bound per winner (+Wing):{per_winner_total:,} ({per_winner_total:.6e})")
print(f"Improvement over Wing (146.17B):              {per_winner_total / prior_wing:,.2f}x ({per_winner_total / prior_wing:.3e}x)!!")
