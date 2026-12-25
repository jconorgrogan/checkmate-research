#!/usr/bin/env python3
"""
Test two key theoretical questions for Lemma 3 & Lemma 4:
1. Boundary-peeling check: Can a set of <= 11 pieces (including <= 4 non-home pawns and fixed F)
   EVER be completely self-locking (zero free pieces can escape to the open board using their own piece type)?
2. Cross-check chain check: Can a 6-piece 0-pawn quiet sequence stay in check for 150 plies?
"""
import random
from collections import deque
import chess

# ==============================================================================
# TEST 1: Self-locking cluster hunt (m <= 11, p <= 4, h == 0, valid CR)
# ==============================================================================
# Try to peel pieces one by one: a piece p on sq is peelable to a target open square
# (or simply: can walk to the giant open component of empty squares using its own piece type,
#  ignoring checks because the Dummy-Shield Capture Trick handles ALL checks!).
# Wait: for a pawn (h == 0), peeling means stepping 1 rank backward (straight or diagonal) to an empty square
# repeatedly until it reaches its home rank (rank 2 for W, rank 7 for B) on an unused home file!
# For an officer (N, B, R, Q) or non-fixed King: can it reach an "edge/open" square (or wait:
# even simpler, can ALL non-fixed pieces be moved to a canonical open corral, or peeled out 1-by-1
# by removing any piece whose square has a path of empty squares of its piece type to the giant component)?
# Wait: removing a piece in reverse = placing that piece LAST in forward order!
# In forward order: if piece p can walk from the giant open component onto sq(p) through currently empty squares
# (all remaining unplaced pieces parked elsewhere in the giant component), then p can be placed LAST!
# Let's check if ANY random or corner-crammed m <= 11 board (with <= 4 non-home pawns) EVER fails to peel 100%!

def piece_empty_neighbors(pt: int, sq: int, occ: int) -> int:
    if pt == chess.KNIGHT:
        return chess.BB_KNIGHT_ATTACKS[sq] & ~occ
    if pt == chess.KING:
        return chess.BB_KING_ATTACKS[sq] & ~occ
    if pt == chess.BISHOP:
        return chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ] & ~occ
    if pt == chess.ROOK:
        return (chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] |
                chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ]) & ~occ
    if pt == chess.QUEEN:
        return (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ] |
                chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] |
                chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ]) & ~occ
    return 0

def giant_open_component(occ: int) -> set[int]:
    """Largest King-connected component of empty squares (with <= 11 occupied, always >= 50 squares? Check!)."""
    empty = [s for s in range(64) if not (occ & (1 << s))]
    vis = set()
    best = set()
    for s in empty:
        if s in vis: continue
        comp = {s}
        q = deque([s])
        vis.add(s)
        while q:
            u = q.popleft()
            for v in chess.SquareSet(chess.BB_KING_ATTACKS[u] & ~occ):
                if v not in vis:
                    vis.add(v); comp.add(v); q.append(v)
        if len(comp) > len(best):
            best = comp
    return best

def can_reach_giant(pt: int, sq: int, occ_without_sq: int, giant_king: set[int]) -> bool:
    """Check if piece of type pt on sq can reach ANY square in giant_king (or for Bishop: giant light/dark component!)
    using empty squares."""
    if pt == chess.PAWN:
        return False  # pawns handled separately
    # BFS on empty squares using pt moves
    vis = {sq}
    q = deque([sq])
    # Reachable threshold: can reach at least 15 empty squares (means it escaped any local pocket!)
    while q:
        u = q.popleft()
        if len(vis) >= 16:
            return True
        for v in chess.SquareSet(piece_empty_neighbors(pt, u, occ_without_sq)):
            if v not in vis:
                vis.add(v)
                q.append(v)
    return len(vis) >= 16

def test_peel_officers_and_kings(pieces: dict[int, chess.Piece], fixed: set[int]) -> bool:
    """Try to peel ALL non-fixed non-pawn pieces (leaving only fixed + pawns; pawns are placed BEFORE or interleaved!).
    Actually: test peeling ALL non-fixed pieces (officers + kings + non-home pawns!) completely down to `fixed`!"""
    cur = dict(pieces)
    while True:
        non_fixed = [sq for sq in cur if sq not in fixed]
        if not non_fixed:
            return True
        occ = 0
        for sq in cur: occ |= (1 << sq)
        peeled = False
        # First try peeling any officer/king that can reach >= 16 empty squares!
        for sq in non_fixed:
            p = cur[sq]
            if p.piece_type == chess.PAWN: continue
            if can_reach_giant(p.piece_type, sq, occ & ~(1 << sq), set()):
                del cur[sq]
                peeled = True
                break
        if peeled:
            continue
        # Next try pulling any non-home pawn 1 step back toward home (into an empty square)
        for sq in non_fixed:
            p = cur[sq]
            if p.piece_type != chess.PAWN: continue
            r, f = chess.square_rank(sq), chess.square_file(sq)
            if p.color == chess.WHITE:
                if r == 1:
                    del cur[sq]; peeled = True; break
                for df in (0, -1, 1):
                    nf = f + df
                    if 0 <= nf < 8:
                        ns = chess.square(nf, r - 1)
                        if not (occ & (1 << ns)):
                            del cur[sq]
                            cur[ns] = p
                            peeled = True; break
            else:
                if r == 6:
                    del cur[sq]; peeled = True; break
                for df in (0, -1, 1):
                    nf = f + df
                    if 0 <= nf < 8:
                        ns = chess.square(nf, r + 1)
                        if not (occ & (1 << ns)):
                            del cur[sq]
                            cur[ns] = p
                            peeled = True; break
            if peeled: break
        if not peeled:
            return False

rng = random.Random(123)
corner_4x4 = [chess.square(f, r) for r in range(4) for f in range(4)]
fails_peel = 0
for trial in range(20000):
    # Pack 11 pieces (all Bishops/Knights/Kings/<=4 non-home pawns!) tightly into a 4x4 corner!
    sqs = rng.sample(corner_4x4, 11)
    pieces = {}
    pieces[sqs[0]] = chess.Piece(chess.KING, chess.WHITE)
    pieces[sqs[1]] = chess.Piece(chess.KING, chess.BLACK)
    n_pawns = 0
    for s in sqs[2:]:
        r = chess.square_rank(s)
        if n_pawns < 4 and rng.random() < 0.35 and 1 <= r <= 6:
            # Make it a non-home pawn!
            if r == 1: col = chess.BLACK  # rank 2 -> Black non-home
            elif r == 6: col = chess.WHITE  # rank 7 -> White non-home
            else: col = rng.choice([chess.WHITE, chess.BLACK])
            pieces[s] = chess.Piece(chess.PAWN, col)
            n_pawns += 1
        else:
            # Bias heavily toward Bishops and Knights (hardest to peel!)
            pt = rng.choice([chess.BISHOP, chess.BISHOP, chess.KNIGHT, chess.KNIGHT, chess.ROOK, chess.QUEEN])
            pieces[s] = chess.Piece(pt, rng.choice([chess.WHITE, chess.BLACK]))
    fixed = set()
    if not test_peel_officers_and_kings(pieces, fixed):
        fails_peel += 1
        if fails_peel <= 5:
            print("  PEEL FAIL:", {chess.square_name(k): v.symbol() for k, v in pieces.items()})

print(f"TEST 1: 20,000 ultra-crammed 4x4 corner 11-piece boards (heavy Bishops/Knights + <=4 non-home pawns): peel fails = {fails_peel}")

# ==============================================================================
# TEST 2: Can we have a 100% pure-math theorem for WHY peeling NEVER fails for <= 11 pieces?
# Wait: test an adversarial 11-piece ALL-BISHOP + PAWN box!
# ==============================================================================
# Try explicitly to construct a self-locking cluster of Bishops!
# Wait: put 4 Bishops on a1, b2, c3, d4? No, d4 can move to e5!
# Put Bishops on ALL of a1..c3? c3 can move to d4!
# Put Bishops on a1, b2, a3, c1, c3, b4, d2, d4... STILL the max-(r+f) bishop has an empty NE square!
# WHAT IF WE PUT BISHOPS ON THE CORNER h8 TOO?!
# Wait: on a single 8x8 board, a Bishop on (f, r) has 4 diagonal neighbors (f+-1, r+-1).
# To trap a Bishop on (f, r) completely (0 diagonal moves!), ALL of its diagonal neighbors must be occupied!
# Can a set of <= 11 pieces have EVERY piece completely trapped (degree 0 in its own piece-type graph)?!
# Let's check MINIMUM size of a 100% trapped set of Bishops/Knights/Rooks/Kings!
#   - Corner Bishop on a1 needs b2 occupied. To trap b2 (a Bishop!), b2 needs a1, c1, a3, c3 occupied.
#     To trap c1 (a Bishop!), c1 needs b2, d2 occupied -> d2 needs c1, e1, c3, e3!
#     Wait: ANY non-empty set S of squares of the same color has a square with MAXIMUM (f + r) (unless f=7 or r=7),
#     and wait: what if ALL pieces sit along the border (r=7, f=7, r=0, f=0)?
#     Border square (f, 7) (f in 1..6) needs (f-1, 6) and (f+1, 6) occupied!
#     In fact, let S be ANY subset of [0..63] with |S| <= 11!
#     Wait: what if a Bishop on a1 is trapped by a KNIGHT on b2, and the KNIGHT on b2 is trapped by...
#     A Knight on b2 has 4 knight-jumps: a4, c4, d3, d1! You need 4 MORE pieces just to trap b2!
#     Let's check the MINIMUM number of pieces needed to trap ALL pieces in a subset S (degree 0 for every piece)!
print("\nTEST 2: Checking if ANY piece-type assignment on <= 11 squares can give degree 0 to EVERY piece!")
# Notice: for ANY square s in {0..63} and ANY piece type T in {N, B, R, Q, K}:
# Let deg_T(s) be the number of immediate neighbors of s under T (1 for corner B; 2 for corner R/N, edge B; >=3 otherwise).
# Even better: check the sum of (x_i - 3.5)^2 + (y_i - 3.5)^2? No!
# Look at the 2x2 center {d4, d5, e4, e5}: EVERY piece type on ANY square outside the 4 corners has >= 2 neighbors,
# and AT LEAST ONE neighbor strictly closer to the center (or strictly further from the boundary)!
# Wait: check that! Does EVERY non-corner square (f, r) have a neighbor under T in {K, R, Q, B, N}
# with strictly smaller Chebyshev/Manhattan distance to the center {3.5, 3.5}?!
for pt_name, pt in [('K', chess.KING), ('R', chess.ROOK), ('B', chess.BISHOP), ('N', chess.KNIGHT)]:
    no_inward = []
    for sq in range(64):
        f, r = chess.square_file(sq), chess.square_rank(sq)
        d0 = abs(f - 3.5) + abs(r - 3.5)
        nbs = chess.SquareSet(piece_empty_neighbors(pt, sq, 0))
        if not any(abs(chess.square_file(v) - 3.5) + abs(chess.square_rank(v) - 3.5) < d0 for v in nbs):
            no_inward.append(chess.square_name(sq))
    print(f"  Piece {pt_name}: squares with NO strictly-inward move toward center: {no_inward}")
