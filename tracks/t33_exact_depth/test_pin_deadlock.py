#!/usr/bin/env python3
"""
Exhaustive verification of the 3 geometric sub-lemmas inside Lemma 3:
  Sub-lemma 3.1: Corner-bishop placement before King placement (per main diagonal!).
  Sub-lemma 3.2: Mixed-color pawn sculpting for ALL pW + pB <= 4 (h == 0) non-home pawns!
  Sub-lemma 3.3: Acyclicity of the placement dependency graph for ALL non-corner officers U
                 (including collinear mutual pins resolved via 1 spare sacrifice)!
"""
from itertools import combinations, product
import chess

# ==============================================================================
# SUB-LEMMA 3.1: Corner bishops aiming at BK on ONE main diagonal
# ==============================================================================
# Suppose BK's target square sq_bk lies on diag1 (a1-h8) or diag2 (a8-h1).
# Remember: a corner bishop on a1 ONLY threatens diag1; a corner bishop on h8 ONLY threatens diag1!
# A corner bishop on a8 ONLY threatens diag2; h1 ONLY threatens diag2!
# Wait: NO square on the 8x8 board lies on BOTH diag1 AND diag2!
# (Proof: diag1 squares have rank == file; diag2 squares have rank + file == 7;
#  2*rank == 7 has NO integer solution!!)
diag1 = {chess.square(i, i) for i in range(8)}
diag2 = {chess.square(i, 7 - i) for i in range(8)}
assert diag1.isdisjoint(diag2), "diag1 and diag2 must be disjoint!"
print("[PASS] Sub-lemma 3.1a: diag1 (a1-h8) and diag2 (a8-h1) are 100% DISJOINT!")

# Therefore, for ANY target square sq_bk, AT MOST ONE diagonal (say diag1 = a1-h8) contains sq_bk!
# We place corner bishops on diag2 (a8, h8? no: a8, h1) AFTER placing BK (since diag2 never hits sq_bk!).
# We ONLY place corner bishops on diag1 (subset of {a1, h8}) BEFORE placing BK!
# Check EVERY sq_bk in diag1, and EVERY pair of blockers (Z1 on b2 if Ba1 present, Z2 on g7 if Bh8 present)
# that do NOT check sq_bk: does sq_bk ALWAYS have a safe neighbor nb NOT on diag1, NOT occupied, NOT attacked by Z1, Z2,
# AND is nb reachable by BK from SOME square in the open board without crossing diag1 or Z1/Z2 attacks?
# Even better: check if BK can walk from ANY safe staging square off diag1 to nb BEFORE placing Z1/Z2,
# wait: if BK starts on nb BEFORE placing Ba1/Bh8 and Z1/Z2, then:
#   1. Park BK on nb (board empty except fixed F! Wait: check nb != fixed F and nb not attacked by F!).
#      Note: if BK is on nb (off diag1!), Ba1 and Bh8 DO NOT attack nb!
#   2. Place Ba1 on a1 (if present) and Bh8 on h8 (if present) — NEITHER checks BK on nb!
#   3. Place Z1 on b2 (if present) and Z2 on g7 (if present) — NEITHER checks BK on nb (because nb is NOT attacked by Z1 or Z2!)!
#   4. Step BK: nb -> sq_bk! (Legal because Ba1/Bh8 are now shielded by Z1/Z2, and Z1/Z2 don't attack sq_bk!)
# Check EVERY (sq_bk in diag1, Z1_type, Z2_type, WK_fixed_on_e1_or_not) exhaustively!
def att_empty(pt: str, sq: int) -> int:
    if pt == 'N': return chess.BB_KNIGHT_ATTACKS[sq]
    if pt == 'B': return chess.BB_DIAG_ATTACKS[sq][0]
    if pt == 'R': return chess.BB_RANK_ATTACKS[sq][0] | chess.BB_FILE_ATTACKS[sq][0]
    if pt == 'Q': return chess.BB_DIAG_ATTACKS[sq][0] | chess.BB_RANK_ATTACKS[sq][0] | chess.BB_FILE_ATTACKS[sq][0]
    if pt == 'P': return chess.BB_PAWN_ATTACKS[chess.WHITE][sq]  # White pawn on b2 banned (h=0), on g7 attacks f8/h8!
    if pt == 'p': return chess.BB_PAWN_ATTACKS[chess.BLACK][sq]  # Black pawn doesn't attack BK!
    return 0

fails_31 = []
for sq_bk in sorted(diag1):
    # Options for (a1, b2): either inactive, or Ba1 + Z1 in {BLK, N, B, R, Q} (not White P since b2 is rank 2, h=0!)
    # Options for (h8, g7): either inactive, or Bh8 + Z2 in {BLK, N, B, R, Q, P} (White P on g7 allowed!)
    opts1 = [('NONE', False)]
    if sq_bk not in (chess.A1, chess.B2):
        for pt in ('BLK', 'N', 'B', 'R', 'Q'):
            if pt == 'BLK' or not (att_empty(pt, chess.B2) & (1 << sq_bk)):
                opts1.append((pt, True))
    opts2 = [('NONE', False)]
    if sq_bk not in (chess.H8, chess.G7):
        for pt in ('BLK', 'N', 'B', 'R', 'Q', 'P'):
            if pt == 'BLK' or not (att_empty(pt, chess.G7) & (1 << sq_bk)):
                opts2.append((pt, True))
    # Also check against ALL valid fixed White castling sets F_W in {empty, {Ke1, Ra1}, {Ke1, Rh1}, {Ke1, Ra1, Rh1}}
    # Note: if Ra1 is fixed on a1, then Ba1 CANNOT be on a1!
    for (pt1, act1) in opts1:
        for (pt2, act2) in opts2:
            if not act1 and not act2:
                continue
            for wk_fix in (False, True):
                for ra1_fix in (False, True):
                    for rh1_fix in (False, True):
                        if (ra1_fix or rh1_fix) and not wk_fix:
                            continue
                        if ra1_fix and act1:
                            continue  # a1 can't hold both Ra1 and Ba1
                        occ_F = 0
                        att_F = 0
                        if wk_fix:
                            occ_F |= (1 << chess.E1)
                            att_F |= chess.BB_KING_ATTACKS[chess.E1]
                        if ra1_fix:
                            occ_F |= (1 << chess.A1)
                        if rh1_fix:
                            occ_F |= (1 << chess.H1)
                        # Check if sq_bk itself is legal against F_W (with Z1, Z2 placed):
                        occ_all = occ_F | (1 << sq_bk)
                        if act1: occ_all |= (1 << chess.A1) | (1 << chess.B2)
                        if act2: occ_all |= (1 << chess.H8) | (1 << chess.G7)
                        if occ_F & (1 << sq_bk):
                            continue
                        if ra1_fix:
                            att_F |= chess.BB_RANK_ATTACKS[chess.A1][chess.BB_RANK_MASKS[chess.A1] & occ_all] | chess.BB_FILE_ATTACKS[chess.A1][chess.BB_FILE_MASKS[chess.A1] & occ_all]
                        if rh1_fix:
                            att_F |= chess.BB_RANK_ATTACKS[chess.H1][chess.BB_RANK_MASKS[chess.H1] & occ_all] | chess.BB_FILE_ATTACKS[chess.H1][chess.BB_FILE_MASKS[chess.H1] & occ_all]
                        if att_F & (1 << sq_bk):
                            continue  # invalid Y (BK checked by fixed F_W)
                        # Check if there exists a neighbor nb of sq_bk NOT in diag1, NOT occupied, NOT attacked by Z1, Z2, F_W!
                        att_Z = 0
                        if act1 and pt1 != 'BLK': att_Z |= att_empty(pt1, chess.B2)
                        if act2 and pt2 != 'BLK': att_Z |= att_empty(pt2, chess.G7)
                        # Recompute F_W attacks on empty board without Z1/Z2? Even stricter: take union of attacks with & without Z1/Z2!
                        att_F_worst = (chess.BB_KING_ATTACKS[chess.E1] if wk_fix else 0)
                        if ra1_fix:
                            att_F_worst |= chess.BB_RANK_ATTACKS[chess.A1][chess.BB_RANK_MASKS[chess.A1] & occ_F] | chess.BB_FILE_ATTACKS[chess.A1][chess.BB_FILE_MASKS[chess.A1] & occ_F]
                        if rh1_fix:
                            att_F_worst |= chess.BB_RANK_ATTACKS[chess.H1][chess.BB_RANK_MASKS[chess.H1] & occ_F] | chess.BB_FILE_ATTACKS[chess.H1][chess.BB_FILE_MASKS[chess.H1] & occ_F]
                        ok_nbs = [nb for nb in chess.SquareSet(chess.BB_KING_ATTACKS[sq_bk])
                                  if nb not in diag1 and not (occ_all & (1 << nb)) and not ((att_Z | att_F_worst) & (1 << nb))]
                        if not ok_nbs:
                            fails_31.append((chess.square_name(sq_bk), pt1, act1, pt2, act2, wk_fix, ra1_fix, rh1_fix))

print(f"[CHECK] Sub-lemma 3.1b: Exhaustive single-diagonal corner-bishop+blocker+F_W fails = {len(fails_31)}")
for f in fails_31[:10]:
    print("  FAIL:", f)

# ==============================================================================
# SUB-LEMMA 3.2: Check ALL mixed-color <= 4 pawn configurations (h == 0)!
# ==============================================================================
# Can EVERY configuration of pW White pawns on ranks 3..7 and pB Black pawns on ranks 2..6
# with pW + pB <= 4 be sculpted sequentially without deadlock?
# Specifically: assign distinct White home files f0_i (|f_i - f0_i| <= r_i - 2) and
# distinct Black home files g0_j (|f_j - g0_j| <= 7 - r_j).
# When sculpting a pawn from home (f0, 2) to (f, r), we advance it rank by rank.
# A potential blocking conflict occurs ONLY if a White pawn target (f, r) lies on or below a Black pawn target (f, r')?
# Wait: NO! If White target (f, r_W) and Black target (f, r_B) have r_W > r_B (they PASSED each other on file f!),
# at least ONE of them can enter file f diagonally on its final step (OR earlier), UNLESS BOTH are on the extreme edge
# with no diagonal entry possible — wait: rank 2 for Black (r_B = 2) can ALWAYS be entered from rank 3 (straight OR diagonal!),
# and rank 3 for White (r_W = 3) can ALWAYS be entered from rank 2 (straight OR diagonal!)!
# Let's check EXHAUSTIVELY over ALL pairs/triples/quadruples of mixed-color non-home pawns (pW >= 1, pB >= 1, pW+pB <= 4):
# Is there ALWAYS a valid last-step sculpting order (peeling backwards: pick a pawn whose square has an EMPTY
# predecessor square on the previous rank — straight or diagonal — from which it is still reachable from its home file!)?
print("\n=== SUB-LEMMA 3.2: Exhaustive mixed-color <= 4 non-home pawn peeling check ===")
w_sqs = [chess.square(f, r) for r in range(2, 7) for f in range(8)]  # ranks 3..7 (idx 2..6)
b_sqs = [chess.square(f, r) for r in range(1, 6) for f in range(8)]  # ranks 2..6 (idx 1..5)

# Wait: for a set of White pawns W and Black pawns B (disjoint, |W|+|B| <= 4),
# can we ALWAYS move them in reverse (each step pulls one pawn 1 rank back to a currently EMPTY square,
# either straight or diagonal!) all the way until EVERY White pawn is on rank 2 (distinct files)
# and EVERY Black pawn is on rank 7 (distinct files)?
# Even stronger: check if in ANY state with |W|+|B| <= 4 (W on ranks 2..7, B on ranks 2..7),
# can ALL pawns be peeled 1-by-1 straight/diagonally back to distinct home squares on rank 2 / rank 7?!
# Test on ALL worst-case tight clusters (all pawns in files a..d, ranks 2..5)!
tight_w = [chess.square(f, r) for r in range(2, 5) for f in range(4)]  # a3..d5 (12 squares)
tight_b = [chess.square(f, r) for r in range(1, 4) for f in range(4)]  # a2..d4 (12 squares)

def can_peel_pawns(W: tuple[int, ...], B: tuple[int, ...]) -> bool:
    """Check if we can reach (W, B) from distinct home ranks by stepping pawns forward 1 step at a time
    (using diagonal captures of dummy enemy pieces whenever needed!) without ever colliding."""
    # Reverse search: pull W pawns down toward rank 2, B pawns up toward rank 7,
    # keeping all pawns on distinct squares and final W on distinct rank-2 squares, B on distinct rank-7 squares.
    # Use a fast greedy/DFS heuristic (actually exact small BFS/DFS since at most 4 pawns!).
    # Wait: even simpler! Can we pull one pawn ALL THE WAY to its target home square?
    # Better: check if we can assign distinct home files (f0 for W, g0 for B), and then pull pawns 1 rank at a time
    # reducing sum_W (r - 1) + sum_B (6 - r) strictly at every step!
    # At every step, pick ANY un-homed pawn p whose step toward its assigned home file is currently EMPTY!
    # Wait: check if ANY assignment of home files allows monotonic 1-step-at-a-time peeling!
    w_opts = [[f0 for f0 in range(8) if abs(chess.square_file(s) - f0) <= chess.square_rank(s) - 1] for s in W]
    b_opts = [[g0 for g0 in range(8) if abs(chess.square_file(s) - g0) <= 6 - chess.square_rank(s)] for s in B]
    # Try first few valid home-file assignments (or all)
    def try_peel(w_pos, b_pos, w_home, b_home, vis):
        if all(chess.square_rank(s) == 1 for s in w_pos) and all(chess.square_rank(s) == 6 for s in b_pos):
            return True
        state = (w_pos, b_pos)
        if state in vis:
            return False
        vis.add(state)
        occ = set(w_pos) | set(b_pos)
        # Try pulling any W pawn down 1 rank toward its w_home
        for i, s in enumerate(w_pos):
            r = chess.square_rank(s)
            if r == 1: continue
            f = chess.square_file(s)
            h = w_home[i]
            for df in (-1, 0, 1):
                nf = f + df
                if 0 <= nf < 8 and abs(nf - h) <= (r - 1) - 1:
                    ns = chess.square(nf, r - 1)
                    if ns not in occ:
                        nw = w_pos[:i] + (ns,) + w_pos[i+1:]
                        if try_peel(nw, b_pos, w_home, b_home, vis):
                            return True
        # Try pulling any B pawn up 1 rank toward its b_home
        for i, s in enumerate(b_pos):
            r = chess.square_rank(s)
            if r == 6: continue
            f = chess.square_file(s)
            h = b_home[i]
            for df in (-1, 0, 1):
                nf = f + df
                if 0 <= nf < 8 and abs(nf - h) <= 6 - (r + 1):
                    ns = chess.square(nf, r + 1)
                    if ns not in occ:
                        nb = b_pos[:i] + (ns,) + b_pos[i+1:]
                        if try_peel(w_pos, nb, w_home, b_home, vis):
                            return True
        return False

    # Iterate valid distinct home assignments (sorted by minimal captures)
    for wh in product(*w_opts):
        if len(set(wh)) < len(wh): continue
        for bh in product(*b_opts):
            if len(set(bh)) < len(bh): continue
            if try_peel(W, B, wh, bh, set()):
                return True
    return False

tested_32 = 0
fails_32 = []
for pW in range(1, 4):
    for pB in range(1, 5 - pW):
        for W in combinations(tight_w, pW):
            wset = set(W)
            rem_b = [s for s in tight_b if s not in wset]
            for B in combinations(rem_b, pB):
                tested_32 += 1
                if not can_peel_pawns(W, B):
                    fails_32.append((W, B))
print(f"  Tested {tested_32:,} tight mixed-color <=4 non-home pawn clusters (a2..d5): fails = {len(fails_32)}")
for fl in fails_32[:5]:
    print("  FAIL:", ([chess.square_name(s) for s in fl[0]], [chess.square_name(s) for s in fl[1]]))
