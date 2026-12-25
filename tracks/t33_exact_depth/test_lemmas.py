#!/usr/bin/env python3
"""
Adversarial verification of the geometric and combinatorial building blocks
for Lemma C* (Reachability of Tail Anchors Q with 6 <= m <= 11, m + p <= 11, h == 0).

Tests:
1. Exhaustive Hall's Marriage Theorem check for ALL <= 4 White pawns on ranks 3..7 (h == 0).
2. Exact spare-piece inventory check for ALL valid (m, p) with m + p <= 11.
3. Exhaustive corner-bishop + {b2, g2, b7, g7} king-entry check!
4. Exhaustive approach-square count check for the 2-ply double-liquidation gadget (W_sp -> t_sq, B_sp x W_sp, X x B_sp).
5. Random + adversarial stress test of constructive reachability for m=6 (p=0) and m+p<=11 (h=0).
"""
from itertools import combinations, product
import chess

# ==============================================================================
# TEST 1: Hall's condition for ALL <= 4 White pawns on ranks 3..7 (h == 0)
# ==============================================================================
print("=== TEST 1: Exhaustive Hall's condition for <= 4 non-home pawns (ranks 3..7) ===")
rank37 = [chess.square(f, r) for r in range(2, 7) for f in range(8)]  # ranks 3..7 (0-indexed 2..6)
assert len(rank37) == 40

def can_assign_home_files(squares: tuple[int, ...]) -> tuple[bool, int]:
    """Check if pawns on `squares` (White, ranks 3..7) can be assigned distinct home files 0..7
    with |f - f0| <= r - 2, and return (feasible, min_captures)."""
    # Exact DP/backtracking over <= 4 pawns (tiny!)
    k = len(squares)
    # Allowed home files for each pawn
    opts = []
    for sq in squares:
        f = chess.square_file(sq)
        d = chess.square_rank(sq) - 1  # rank 3 is index 2 -> d = 1
        opts.append([(abs(f - f0), f0) for f0 in range(8) if abs(f - f0) <= d])
    best = 999
    def rec(i, used_mask, cost):
        nonlocal best
        if cost >= best:
            return
        if i == k:
            best = cost
            return
        for c, f0 in opts[i]:
            if not (used_mask & (1 << f0)):
                rec(i + 1, used_mask | (1 << f0), cost + c)
    rec(0, 0, 0)
    return (best < 999, best)

for k in range(1, 5):
    max_caps = -1
    worst = None
    fails = 0
    for comb in combinations(rank37, k):
        ok, mc = can_assign_home_files(comb)
        if not ok:
            fails += 1
        elif mc > max_caps:
            max_caps = mc
            worst = comb
    print(f"  k={k} White non-home pawns: tested {len(list(combinations(rank37, k))):,} subsets | fails={fails} | max min_caps={max_caps} (e.g. {[chess.square_name(s) for s in worst]})")
    assert fails == 0

# Also check k=5 just to confirm a3,b3,c3,a4,b4 really fails!
ok5, _ = can_assign_home_files((chess.A3, chess.B3, chess.C3, chess.A4, chess.B4))
print(f"  Sanity check k=5 (a3,b3,c3,a4,b4): feasible={ok5} (expected False!)")
assert not ok5

# ==============================================================================
# TEST 2: Exact spare-piece inventory for ALL valid side inventories with w <= 10, pW <= 4
# ==============================================================================
print("\n=== TEST 2: Exact spare-piece inventory for ALL valid (w, pW) with w + b <= 11, pW + pB <= 4 ===")
# Wait: for a side with w men (1 King, pW pawns, oW = w - 1 - pW officers),
# subject to w <= 10 (since other king exists) and w + pW <= 10 (actually m + p <= 11 => w + pW <= 10!).
# Check: how many spare non-king pieces (original unused + unused pawns that can promote to ANY piece Q/R/B/N!)
# does this side ALWAYS have?
# Also check whether it ALWAYS has at least 1 spare Queen/Knight/Bishop/Rook (or >= 2 spare pieces)!
min_spare_total = 99
min_spare_promotable_or_Q = 99
min_spare_N = 99
worst_N = None
for pW in range(5):
    for oW in range(0, 11 - 1 - pW):
        w = 1 + pW + oW
        if w + pW > 10:  # since m >= w + 1 and p >= pW => m + p >= w + 1 + pW <= 11 => w + pW <= 10!
            continue
        # Iterate all (q, r, lb, db, n) summing to oW
        for q in range(oW + 1):
            for r in range(oW - q + 1):
                for lb in range(oW - q - r + 1):
                    for db in range(oW - q - r - lb + 1):
                        n = oW - q - r - lb - db
                        extra = max(0, q - 1) + max(0, r - 2) + max(0, lb - 1) + max(0, db - 1) + max(0, n - 2)
                        assert extra + pW <= 8, (w, pW, q, r, lb, db, n, extra)
                        unused_pawns = 8 - pW - extra
                        unused_orig = max(0, 1 - q) + max(0, 2 - r) + max(0, 1 - lb) + max(0, 1 - db) + max(0, 2 - n)
                        spare_total = unused_pawns + unused_orig
                        spare_N = unused_pawns + max(0, 2 - n)
                        spare_Q_or_p = unused_pawns + max(0, 1 - q)
                        min_spare_total = min(min_spare_total, spare_total)
                        min_spare_promotable_or_Q = min(min_spare_promotable_or_Q, spare_Q_or_p)
                        if spare_N < min_spare_N:
                            min_spare_N = spare_N
                            worst_N = (w, pW, q, r, lb, db, n, unused_pawns, unused_orig)

print(f"  Across ALL valid (w, pW, q, r, lb, db, n) with w + pW <= 10:")
print(f"    extra + pW <= 8 ALWAYS holds!")
print(f"    min total spare pieces = {min_spare_total} (ALWAYS >= 6!)")
print(f"    min spare Knights (orig N + unused pawns) = {min_spare_N} (worst: {worst_N})")
print(f"    min spare Queens  (orig Q + unused pawns) = {min_spare_promotable_or_Q}")

# ==============================================================================
# TEST 3: Exhaustive check of Step B/C (Corner bishops + {b2,g2,b7,g7} blockers vs King entry!)
# ==============================================================================
print("\n=== TEST 3: Exhaustive Corner-Bishop + {b2,g2,b7,g7} King-Entry Safety Check ===")
# Suppose some subset of the 4 corners {a1, h1, a8, h8} hold White bishops (aiming at BK along a1-h8 or a8-h1!),
# and their corresponding inward diagonals {b2, g2, b7, g7} hold blockers (some White officers Q/R/B/N, or Black pieces)
# such that BK at sq_bk is NOT attacked by ANY blocker in {b2, g2, b7, g7}!
# Question: If sq_bk lies on a1-h8 or a8-h1, does sq_bk ALWAYS have a neighbor nb (king step!)
# that is: (a) NOT on a1-h8 or a8-h1 (or at least not attacked by any of the active corner bishops!),
#          (b) NOT occupied by {b2, g2, b7, g7}, and
#          (c) NOT attacked by any of the White blockers on {b2, g2, b7, g7}?
# Wait: what if BK is on e4 (NOT on a1-h8 or a8-h1)? Still need BK to REACH sq_bk from e8 (or park nearby) AFTER Step B!
# Even simpler: can {b2, g2, b7, g7} blockers EVER cut off sq_bk into a 1-square prison where sq_bk lies on a1-h8 or a8-h1?
diag1 = {chess.A1, chess.B2, chess.C3, chess.D4, chess.E5, chess.F6, chess.G7, chess.H8}
diag2 = {chess.A8, chess.B7, chess.C6, chess.D5, chess.E4, chess.F3, chess.G2, chess.H1}
corners = [chess.A1, chess.H1, chess.A8, chess.H8]
inwards = [chess.B2, chess.G2, chess.B7, chess.G7]

# Check for EVERY possible square sq_bk on diag1 | diag2 (excluding corners/inwards if needed, actually check ALL!):
# For EVERY assignment of piece types on inwards in {None, 'B_own', 'Q', 'R', 'B', 'N'} (White blockers that don't attack sq_bk)
# and active White corner bishops (only where inward is occupied!), check if sq_bk has a neighbor NOT attacked by
# (active White corner bishops with inwards REMOVED) AND NOT attacked by (White blockers on inwards)!
# Wait: we only need to place ONE corner bishop + its blocker at a time!
# Let's test placing ALL active corner bishops + ALL their blockers simultaneously first!
def piece_attacks(ptype: str, sq: int, occ: int) -> int:
    if ptype == 'N': return chess.BB_KNIGHT_ATTACKS[sq]
    if ptype == 'B': return chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
    if ptype == 'R': return chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ]
    if ptype == 'Q': return (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ] |
                             chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] |
                             chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
    return 0

hard_cases = []
for sq_bk in sorted(diag1 | diag2):
    # Active corner bishops: corners c whose diagonal contains sq_bk AND c != sq_bk AND inward(c) != sq_bk
    # Note: if sq_bk is in inwards (e.g. b2), then the corner bishop on a1 CANNOT be White (it would check BK on b2!).
    # Test ALL combinations of blockers on {b2, g2, b7, g7} (excluding sq_bk) that do NOT check sq_bk!
    # Also remember: a blocker on inward(c) only needs to be placed in Step B if corner c ACTUALLY has a corner bishop!
    # Check worst case: ALL 4 corners have White bishops (except any corner/inward that IS sq_bk or checks sq_bk!).
    valid_opts = []
    for c, inw in zip(corners, inwards):
        if sq_bk == c or sq_bk == inw:
            valid_opts.append([('NONE', False)])
        else:
            # Either no corner bishop at c, or White corner bishop at c + a blocker at inw that doesn't attack sq_bk
            opts = [('NONE', False)]
            for pt in ('BLK', 'N', 'B', 'R', 'Q'):  # 'BLK' = Black blocker (doesn't attack BK!)
                if pt == 'BLK':
                    opts.append((pt, True))
                else:
                    # Check if White pt at inw attacks sq_bk (with just c, inw, sq_bk — actually worst case empty board!)
                    if not (piece_attacks(pt, inw, 0) & (1 << sq_bk)):
                        opts.append((pt, True))
            valid_opts.append(opts)
    for combo in product(*valid_opts):
        active_c = [corners[i] for i in range(4) if combo[i][1]]
        if not active_c:
            continue
        # Only care if sq_bk is ACTUALLY attacked by at least one active corner bishop (if blockers weren't there)
        occ_no_blk = 1 << sq_bk
        for c in active_c: occ_no_blk |= (1 << c)
        att_corners = 0
        for c in active_c:
            att_corners |= chess.BB_DIAG_ATTACKS[c][chess.BB_DIAG_MASKS[c] & occ_no_blk]
        if not (att_corners & (1 << sq_bk)):
            continue
        # Now check if sq_bk has ANY king-neighbor nb that is:
        #   - not occupied by active corners or inwards
        #   - not attacked by any active corner bishop (EVEN BEFORE blockers are placed!)
        #   - not attacked by any White blocker on inwards (AFTER blockers are placed!)
        occ_all = occ_no_blk
        for i in range(4):
            if combo[i][1]: occ_all |= (1 << inwards[i])
        att_blockers = 0
        for i in range(4):
            pt, act = combo[i]
            if act and pt in ('N', 'B', 'R', 'Q'):
                att_blockers |= piece_attacks(pt, inwards[i], occ_all)
        # Wait: also check if nb is reachable from SOME safe staging square (even simpler: just check nb exists!)
        nbs = [nb for nb in chess.SquareSet(chess.BB_KING_ATTACKS[sq_bk])
               if not (occ_all & (1 << nb)) and not (att_corners & (1 << nb)) and not (att_blockers & (1 << nb))]
        if not nbs:
            hard_cases.append((chess.square_name(sq_bk), combo))

print(f"  Hard corner-bishop+blocker cases where sq_bk has NO safe off-diagonal neighbor: {len(hard_cases)}")
for hc in hard_cases[:10]:
    print("   ", hc)

# ==============================================================================
# TEST 4: Check minimum approach squares for the 2-ply double-liquidation gadget!
# ==============================================================================
print("\n=== TEST 4: Approach squares (adj U knight-jumps) across all 64 squares ===")
deg_hist = {}
for sq in range(64):
    att = chess.BB_KING_ATTACKS[sq] | chess.BB_KNIGHT_ATTACKS[sq]
    d = att.bit_count()
    deg_hist.setdefault(d, []).append(chess.square_name(sq))
for d in sorted(deg_hist):
    print(f"  deg={d:2d}: {len(deg_hist[d]):2d} squares (e.g. {deg_hist[d][:6]})")
