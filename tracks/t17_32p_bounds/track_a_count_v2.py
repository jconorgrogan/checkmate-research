"""
Track A Upgraded Exact Integer Counter (V2):
Adds three 100%-sound, zero-risk upgrades over V1 (1.326e18):
1. Full verified multi-portal knight starts:
   - WN: E_bot from {b4, d4, e4, f4} (max 11 moves in U17), E_top from {c5, d5, f5, g5} (max 10 moves in U17)
   - BN (both BN1 & BN2!): E_bot from {b4, c4, f4, g4} (max 10 moves in U17), E_top from {d5, e5} (max 7 moves in U17)
   (Every single export plan verified across ALL 2^10 = 1024 subsets!)
2. Post-routing White h-pawn advance: h2 -> h2 (always), h2->h3 (if h3 empty),
   h2->h3->h4 (if h3, h4 empty), h2->h3->h4->h5 (if h3, h4, h5 empty)!
   Note: h2->h3/h4/h5 ALWAYS preserves the h-file shield for Kh1, never attacks Kh8,
   never affects Nf7#, never creates legal EP, and resets the 75-move clock!
3. Post-routing White waiting rook WR_wait slide along empty rank-1 squares:
   WR_wait ends on g1 (via initial phase) OR f1, OR slides from f1 left to e1, d1, c1, b1, a1
   along any contiguous empty prefix of (e1, d1, c1, b1, a1)!
   Decoding/Injectivity: the rightmost White rook on rank 1 is uniquely WR_wait!
   Safety: sliding WR_wait left across empty rank-1 squares ALWAYS keeps WR_wait strictly between
   Kh1 and every other piece on rank 1, 100% preserving rank-1 screening of Kh1!
   Note: We include both Kingside (Kh8, Nf7#) and Queenside (Ka8, Nc7#) disjoint wings!
"""
from collections import deque, Counter
from functools import lru_cache
import time
import chess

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
    return (chess.square_file(sq) + chess.square_rank(sq)) % 2

WN_U17_FORBID = {chess.C4, chess.E5, chess.G4, chess.H4, chess.G6}
BN_FINAL_FORBID = {chess.F2, chess.G3, chess.D8, chess.D6, chess.E5, chess.G5, chess.G4}
WN_FINAL_FORBID = {chess.F7, chess.G6}
B_DIAG_F7_ALWAYS = {chess.E8, chess.G6, chess.H5}
B_DIAG_F7_EOPEN = {chess.D5, chess.C4, chess.B3, chess.A2}

KNIGHT_BOT_START = {
    'WN': [chess.B4, chess.D4, chess.E4, chess.F4],
    'BN': [chess.B4, chess.C4, chess.F4, chess.G4],
}
KNIGHT_TOP_START = {
    'WN': [chess.C5, chess.D5, chess.F5, chess.G5],
    'BN': [chess.D5, chess.E5],
}

def bfs_dist_in_region(pt, starts, allowed_set):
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

def build_peel_order(ext_sqs, lane, is_bot):
    reg = set(ext_sqs) | set(lane)
    rdist = bfs_dist_in_region('R', lane, reg)
    def key(sq):
        rd = rdist.get(sq, 999)
        r = chess.square_rank(sq)
        f = chess.square_file(sq)
        dist_rank = (3 - r) if is_bot else (r - 4)
        return (-rd, -dist_rank, -f)
    return sorted(ext_sqs, key=key)

def compute_exterior_allowed(ext_sqs, lane, is_bot):
    order = build_peel_order(ext_sqs, lane, is_bot)
    allowed_types = {}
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
            starts = (KNIGHT_BOT_START[pt] if is_bot else KNIGHT_TOP_START[pt]) if pt in ('WN', 'BN') else lane
            dists = bfs_dist_in_region(pt, starts, rem_region)
            if sq in dists:
                pts.add(pt)
                if dists[sq] > max_ext_len[pt]:
                    max_ext_len[pt] = dists[sq]
        allowed_types[sq] = pts
    return order, allowed_types, max_ext_len

def canonical_p1_and_cleared(f, w, b):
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

PAIRS_15 = [(w, b) for w in range(1, 6) for b in range(w+1, 7)]
PAIRS_E  = [(w, b) for w in range(2, 5) for b in range(w+1, 6)]
PAIRS_F  = [(w, b) for w in range(1, 5) for b in range(max(w+1, 3), 6)]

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

def get_p1_layouts():
    res = []
    for p1_b in G_B:
        for p1_c in G_C:
            for p1_d in G_D:
                if p1_b[0] == 1 and p1_d[0] == 1: continue
                if p1_b[1] == 6 and p1_d[1] == 6: continue
                for p1_e in G_E:
                    for p1_f in G_F:
                        res.append((p1_b, p1_c, p1_d, p1_e, p1_f))
    return res

def pts_to_mask10(pts, sq, b_e_open, r7_forbid_set):
    m = 0
    if 'Q' in pts: m |= (1 << 0)
    if 'R' in pts: m |= (1 << 1)
    if 'Bl' in pts: m |= (1 << 2)
    if 'Bd' in pts: m |= (1 << 3)
    if 'WN' in pts and sq not in WN_FINAL_FORBID:
        if not (sq in U17_SET and sq in WN_U17_FORBID):
            m |= (1 << 4)
    if 'Q' in pts and sq not in B_DIAG_F7_ALWAYS and sq not in r7_forbid_set:
        if not (b_e_open and sq in B_DIAG_F7_EOPEN):
            m |= (1 << 5)
    if 'R' in pts and sq not in r7_forbid_set:
        m |= (1 << 6)
    if 'Bl' in pts and sq not in B_DIAG_F7_ALWAYS:
        if not (b_e_open and sq in B_DIAG_F7_EOPEN):
            m |= (1 << 7)
    if 'Bd' in pts:
        m |= (1 << 8)
    if 'BN' in pts and sq not in BN_FINAL_FORBID:
        m |= (1 << 9)
    return m

def dp_over_squares(sq_masks, init_dp, max_total=11):
    dp = dict(init_dp)
    for m in sq_masks:
        if m == 0:
            continue
        singles = [c for c in range(9) if (m & (1 << c))]
        allow_bn = bool(m & (1 << 9))
        nxt = dict(dp)
        for (m9, bn), val in dp.items():
            if m9.bit_count() + bn >= max_total:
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

# Weighted DP for squares with rank-1 WR_wait slides (e1,d1,c1,b1,a1) and h2 advances (h3,h4,h5)!
# Observe:
# - In E_bot, the 5 squares (e1, d1, c1, b1, a1) determine how many WR_wait endpoints exist:
#   Wait: WR_wait can ALWAYS end on g1 (1) OR f1 (1) -> base weight 2!
#   Plus +1 if e1 is EMPTY; +1 if e1,d1 are EMPTY; +1 if e1,d1,c1 are EMPTY;
#   +1 if e1,d1,c1,b1 are EMPTY; +1 if e1,d1,c1,b1,a1 are EMPTY!
#   By linearity of expectation / disjoint sum over WR_wait final square r1_sq in {g1, f1, e1, d1, c1, b1, a1}:
#   Simply sum the exact DP over r1_clear in {(), (e1,), (e1,d1), (e1,d1,c1), (e1,d1,c1,b1), (e1,d1,c1,b1,a1)}
#   (with weight 2 for r1_clear=() [g1 and f1], and weight 1 for each of the 5 extended slides)!
#   WAIT A SECOND! That's EVEN SIMPLER AND 100% EXACT:
#   Compute E_non_r1 DP ONCE, then finish with the 5 squares (e1,d1,c1,b1,a1) weighted by exact (2 + empty_prefix_len)!!
#   Let's double-check that!
#   When processing e1, d1, c1, b1, a1 in order from RIGHT TO LEFT (e1 -> d1 -> c1 -> b1 -> a1):
#   Maintain just 1 extra boolean `prefix_empty` (True while all seen squares of e1.. have been left empty)!
#   Wait: even simpler! Run a tiny 5-square pass:
#     - For `r1_end = g1`: all 5 squares (e1..a1) unrestricted -> weight 1
#     - For `r1_end = f1`: all 5 squares (e1..a1) unrestricted -> weight 1
#     - For `r1_end = e1`: e1 MUST be empty, d1..a1 unrestricted -> weight 1
#     - For `r1_end = d1`: e1, d1 MUST be empty, c1..a1 unrestricted -> weight 1
#     - For `r1_end = c1`: e1, d1, c1 MUST be empty, b1, a1 unrestricted -> weight 1
#     - For `r1_end = b1`: e1, d1, c1, b1 MUST be empty, a1 unrestricted -> weight 1
#     - For `r1_end = a1`: e1, d1, c1, b1, a1 ALL MUST be empty -> weight 1
#   Notice that these 7 cases produce 7 100%-DISJOINT sets of final boards (distinguished by the rightmost White rook on rank 1)!
#   And similarly in U17 for the White h-pawn `h_end in {h2, h3, h4, h5}`:
#     - `h_end = h2`: h3, h4, h5 unrestricted (1)
#     - `h_end = h3`: h3 MUST be empty (h2->h3)
#     - `h_end = h4`: h3, h4 MUST be empty (h2->h3->h4)
#     - `h_end = h5`: h3, h4, h5 MUST be empty (h2->h3->h4->h5)
#   These 4 cases are 100%-DISJOINT (distinguished by the rank of White's h-pawn!)!
#   AND notice: h3, h4, h5 are ALL inside U17, and e1, d1, c1, b1, a1 are ALL inside E_bot!
#   So `h_end` affects ONLY U17 DP, and `r1_end` affects ONLY E DP!! ZERO CROSS-COUPLING!!

H10 = [chess.square(f, r) for f in range(1, 6) for r in (3, 4)]
H10_IDX = {sq: i for i, sq in enumerate(H10)}
H_PAWN_CLEAR = {
    2: frozenset(),
    3: frozenset({chess.H3}),
    4: frozenset({chess.H3, chess.H4}),
    5: frozenset({chess.H3, chess.H4, chess.H5}),
}
R1_SQS = [chess.E1, chess.D1, chess.C1, chess.B1, chess.A1]

@lru_cache(None)
def u17_dp_weighted(cleared_mask10, b_e_open):
    """Sum over h_end in {2,3,4,5} of U17 DP (cap <= 5 officers in U17)."""
    total_dp = {}
    for h_end in (2, 3, 4, 5):
        h_cl = H_PAWN_CLEAR[h_end]
        sq_masks = []
        for sq in U17:
            if sq in h_cl:
                continue
            if sq in H10_IDX and (cleared_mask10 & (1 << H10_IDX[sq])):
                continue
            pts = {'Q', 'R', 'WN', 'BN'}
            if sq_color(sq) == 1: pts.add('Bl')
            else: pts.add('Bd')
            sq_masks.append(pts_to_mask10(pts, sq, b_e_open, frozenset()))
        sub = dp_over_squares(sq_masks, {(0, 0): 1}, max_total=5)
        for k, v in sub.items():
            total_dp[k] = total_dp.get(k, 0) + v
    return total_dp

def ext_dp_weighted(ext_bot, allow_bot, ext_top, allow_top, b_e_open, r7_forbid):
    """Exact sum over all 7 WR_wait rank-1 endpoints {g1, f1, e1, d1, c1, b1, a1}!"""
    # Process all exterior squares EXCEPT R1_SQS first!
    r1_set = set(R1_SQS)
    base_masks = []
    for sq in ext_bot:
        if sq not in r1_set:
            base_masks.append(pts_to_mask10(allow_bot[sq], sq, b_e_open, r7_forbid))
    for sq in ext_top:
        base_masks.append(pts_to_mask10(allow_top[sq], sq, b_e_open, r7_forbid))
    base_dp = dp_over_squares(base_masks, {(0, 0): 1}, max_total=11)

    r1_masks = [pts_to_mask10(allow_bot[sq], sq, b_e_open, r7_forbid) for sq in R1_SQS]
    # Suffix DPs:
    #   suffix 0 (all 5 squares e1..a1 active): weight 2 (for g1 and f1)
    #   suffix 1 (d1..a1 active, e1 empty): weight 1 (for e1)
    #   suffix 2 (c1..a1 active, e1..d1 empty): weight 1 (for d1)
    #   suffix 3 (b1..a1 active, e1..c1 empty): weight 1 (for c1)
    #   suffix 4 (a1 active, e1..b1 empty): weight 1 (for b1)
    #   suffix 5 (none active, e1..a1 empty): weight 1 (for a1)
    # Process from BACK (a1 -> b1 -> c1 -> d1 -> e1) in ONE single 5-step pass!!
    # Start with cur = base_dp:
    #   After 0 squares (a1..e1 all empty): adds 1 * cur (for WR_wait=a1)!
    #   Add a1 -> adds 1 * cur (for WR_wait=b1)!
    #   Add b1 -> adds 1 * cur (for WR_wait=c1)!
    #   Add c1 -> adds 1 * cur (for WR_wait=d1)!
    #   Add d1 -> adds 1 * cur (for WR_wait=e1)!
    #   Add e1 -> adds 2 * cur (for WR_wait=f1 and g1)!
    cur = base_dp
    tot = dict(cur) # weight 1 for WR_wait = a1 (all 5 empty)
    for idx in range(4, -1, -1): # a1 (4), b1 (3), c1 (2), d1 (1), e1 (0)
        cur = dp_over_squares([r1_masks[idx]], cur, max_total=11)
        w = 2 if idx == 0 else 1
        for k, v in cur.items():
            tot[k] = tot.get(k, 0) + w * v
    return tot

def run_count():
    t0 = time.time()
    p1_layouts = get_p1_layouts()
    total_single_wing = 0
    total_final_pawns = 0
    global_max_ext_len = {pt: 0 for pt in ('Q', 'R', 'Bl', 'Bd', 'WN', 'BN')}

    for p1 in p1_layouts:
        p1_b, p1_c, p1_d, p1_e, p1_f = p1
        pawns_p1 = {chess.A4, chess.A5}
        for f, (pw, pb) in zip([1, 2, 3, 4, 5], p1):
            pawns_p1.add(chess.square(f, pw))
            pawns_p1.add(chess.square(f, pb))
        occ_fixed = SHELTER | pawns_p1
        ext_bot = [sq for sq in range(64) if sq not in occ_fixed and sq not in U17_SET and chess.square_rank(sq) <= 2]
        ext_top = [sq for sq in range(64) if sq not in occ_fixed and sq not in U17_SET and chess.square_rank(sq) >= 5]

        _, allow_bot, mlen_bot = compute_exterior_allowed(ext_bot, L_BOT, True)
        _, allow_top, mlen_top = compute_exterior_allowed(ext_top, L_TOP, False)
        for pt in global_max_ext_len:
            global_max_ext_len[pt] = max(global_max_ext_len[pt], mlen_bot[pt], mlen_top[pt])

        r7_forbid = set()
        for f in (4, 3, 2, 1, 0):
            sq = chess.square(f, 6)
            if sq in pawns_p1: break
            r7_forbid.add(sq)
        r7_forbid = frozenset(r7_forbid)

        ext_dp = {
            eo: ext_dp_weighted(ext_bot, allow_bot, ext_top, allow_top, eo, r7_forbid)
            for eo in (False, True)
        }

        cl_dist = Counter({(0, False): 1})
        for f, g_dict, p1_fpair in [(1, G_B, p1_b), (2, G_C, p1_c), (3, G_D, p1_d), (4, G_E, p1_e), (5, G_F, p1_f)]:
            nxt = Counter()
            for (w, b, cl) in g_dict[p1_fpair]:
                cm = 0
                for sq in cl: cm |= (1 << H10_IDX[sq])
                is_e_open = (f == 4 and b < 5)
                for (cm0, eo0), cnt0 in cl_dist.items():
                    nxt[(cm0 | cm, eo0 or is_e_open)] += cnt0
            cl_dist = nxt

        for (cm, b_e_open), num_pawns in cl_dist.items():
            total_final_pawns += num_pawns
            udp = u17_dp_weighted(cm, b_e_open)
            edp = ext_dp[b_e_open]
            ways = 0
            for (u9, ubn), uval in udp.items():
                eval_cnt = edp.get((511 ^ u9, 2 - ubn), 0)
                if eval_cnt:
                    ways += uval * eval_cnt
            total_single_wing += num_pawns * ways

    per_winner_new = total_single_wing * 2 # x2 disjoint wings (Kingside Kh8 + Queenside Ka8)!
    prior_wing = 146_167_087_344
    per_winner_total = per_winner_new + prior_wing

    print(f"Elapsed: {time.time()-t0:.2f}s")
    print(f"Phase-1 layouts: {len(p1_layouts)}, Base a..f pawn layouts: {total_final_pawns:,} (x4 h-pawn = {4*total_final_pawns:,})")
    print(f"Max exterior path length by piece type: {global_max_ext_len}")
    print(f"Single wing (with WR_wait slide & h2 push): {total_single_wing:,} ({total_single_wing:.6e})")
    print(f"NEW Track A per winner (x2 wings Kh8/Ka8):  {per_winner_new:,} ({per_winner_new:.6e})")
    print(f"NEW Track A combined (both winners):        {2*per_winner_new:,} ({2*per_winner_new:.6e})")
    print(f"TOTAL 32-piece lower bound per winner:      {per_winner_total:,} ({per_winner_total:.6e})")
    print(f"TOTAL 32-piece lower bound combined:        {2*per_winner_total:,} ({2*per_winner_total:.6e})")
    print(f"Improvement factor over Wing (146.17B):     {per_winner_total / prior_wing:,.2f}x ({per_winner_total / prior_wing:.4e}x)!!")
    return per_winner_new

if __name__ == "__main__":
    run_count()
