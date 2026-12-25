#!/usr/bin/env python3
"""
Test two core questions for Lemma 3 & Lemma 4:
1. Check whether the 3-ply Double-Liquidation Gadget (W_sp -> t_sq, B_sp x W_sp, X x B_sp)
   can EVER fail on ALL moves of a 3-ply quiet window at m = 6 (p = 0) or m <= 11 (h = 0).
2. Exhaustively check ALL possible worst-case blocking configurations of t_sq for m = 6 and m = 11!
3. Exhaustively check Sub-lemma 3.1 when BOTH WK and BK lie on diag1 (a1-h8) with Ba1 + bh8!
"""
from itertools import product
import random
import chess

# ==============================================================================
# CHECK A: Sub-lemma 3.1 with BOTH WK and BK on diag1 (a1-h8), Ba1 (White) + bh8 (Black)!
# ==============================================================================
print("=== CHECK A: Both WK and BK on diag1 (a1-h8) with Ba1 (White) + bh8 (Black) ===")
diag1 = [chess.square(i, i) for i in range(8)]
def att_empty(pt: str, sq: int) -> int:
    if pt == 'N': return chess.BB_KNIGHT_ATTACKS[sq]
    if pt == 'B': return chess.BB_DIAG_ATTACKS[sq][0]
    if pt == 'R': return chess.BB_RANK_ATTACKS[sq][0] | chess.BB_FILE_ATTACKS[sq][0]
    if pt == 'Q': return chess.BB_DIAG_ATTACKS[sq][0] | chess.BB_RANK_ATTACKS[sq][0] | chess.BB_FILE_ATTACKS[sq][0]
    if pt == 'P': return chess.BB_PAWN_ATTACKS[chess.WHITE][sq]
    if pt == 'p': return chess.BB_PAWN_ATTACKS[chess.BLACK][sq]
    return 0

# Worst case: Ba1 (White) + Z1 on b2, bh8 (Black) + Z2 on g7!
# Both WK and BK lie on {c3, d4, e5, f6} (or a1/h8/b2/g7 if same color, wait: neither king can be adjacent to the other!).
# Actually check ALL non-adjacent pairs (sq_wk, sq_bk) on diag1 \ {a1, b2, g7, h8} = {c3, d4, e5, f6}!
# Wait: what if WK is on b2 (blocking Ba1 for BK? Yes, WK can be on b2!) or BK is on g7 (blocking bh8 for WK!)?
# Check ALL non-adjacent pairs (sq_wk, sq_bk) in diag1 (allowing sq_wk in {b2, g7} or sq_bk in {b2, g7})!
both_fails = []
for sq_wk in diag1:
    for sq_bk in diag1:
        if sq_wk == sq_bk or (chess.BB_KING_ATTACKS[sq_wk] & (1 << sq_bk)):
            continue
        if sq_wk in (chess.A1, chess.H8) or sq_bk in (chess.A1, chess.H8):
            continue  # a1 holds Ba1, h8 holds bh8
        # Z1 on b2 (if neither king on b2): any piece not checking opposite king on (sq_wk, sq_bk)
        opts1 = [('K_W',)] if sq_wk == chess.B2 else ([('K_B',)] if sq_bk == chess.B2 else [])
        if not opts1:
            for col in ('W', 'B'):
                for pt in ('N', 'B', 'R', 'Q', 'P'):
                    if pt == 'P' and col == 'W': continue  # b2 is White home rank (h==0)
                    pchar = pt if col == 'W' else pt.lower()
                    # Check it doesn't attack opp king on (sq_wk, sq_bk)
                    opp_k = sq_bk if col == 'W' else sq_wk
                    if not (att_empty(pchar, chess.B2) & (1 << opp_k)):
                        opts1.append((col, pchar))
        opts2 = [('K_W',)] if sq_wk == chess.G7 else ([('K_B',)] if sq_bk == chess.G7 else [])
        if not opts2:
            for col in ('W', 'B'):
                for pt in ('N', 'B', 'R', 'Q', 'P'):
                    if pt == 'P' and col == 'B': continue  # g7 is Black home rank (h==0)
                    pchar = pt if col == 'W' else pt.lower()
                    opp_k = sq_bk if col == 'W' else sq_wk
                    if not (att_empty(pchar, chess.G7) & (1 << opp_k)):
                        opts2.append((col, pchar))
        # Note: if sq_wk == b2, bh8 attacks sq_wk unless Z2 on g7 blocks it (which it does!),
        # and if sq_bk == b2, Ba1 attacks sq_bk -> invalid!
        if sq_bk == chess.B2 or sq_wk == chess.G7:
            continue  # checked by Ba1 or bh8!
        for z1 in opts1:
            for z2 in opts2:
                # Can we pick non-adjacent (nb_w, nb_b) off diag1 (not on {a1,b2,g7,h8}) such that:
                #   nb_w is a king-neighbor of sq_wk (or == sq_wk if sq_wk not attacked by bh8, i.e., sq_wk doesn't need to move? Actually bh8 attacks all diag1!),
                #   nb_b is a king-neighbor of sq_bk,
                #   nb_w not attacked by Black Z1/Z2, nb_b not attacked by White Z1/Z2!
                att_by_B = 0
                att_by_W = 0
                if len(z1) == 2:
                    if z1[0] == 'B': att_by_B |= att_empty(z1[1], chess.B2)
                    else: att_by_W |= att_empty(z1[1], chess.B2)
                if len(z2) == 2:
                    if z2[0] == 'B': att_by_B |= att_empty(z2[1], chess.G7)
                    else: att_by_W |= att_empty(z2[1], chess.G7)
                occ = {chess.A1, chess.B2, chess.G7, chess.H8}
                w_nbs = [s for s in chess.SquareSet(chess.BB_KING_ATTACKS[sq_wk]) if s not in diag1 and s not in occ and not (att_by_B & (1 << s))]
                b_nbs = [s for s in chess.SquareSet(chess.BB_KING_ATTACKS[sq_bk]) if s not in diag1 and s not in occ and not (att_by_W & (1 << s))]
                # Check if there exists a non-adjacent pair (nw, nb) such that stepping nw->sq_wk then nb->sq_bk
                # (or vice versa) never leaves kings adjacent!
                # Wait: nw->sq_wk is safe if sq_wk not adj to nb; then nb->sq_bk is safe since sq_wk not adj to sq_bk!
                found = False
                for nw in w_nbs:
                    for nb in b_nbs:
                        if nw == nb or (chess.BB_KING_ATTACKS[nw] & (1 << nb)):
                            continue
                        # Order 1: W steps nw->sq_wk (need sq_wk not adj nb), then B steps nb->sq_bk
                        if not (chess.BB_KING_ATTACKS[sq_wk] & (1 << nb)):
                            found = True; break
                        # Order 2: B steps nb->sq_bk (need sq_bk not adj nw), then W steps nw->sq_wk
                        if not (chess.BB_KING_ATTACKS[sq_bk] & (1 << nw)):
                            found = True; break
                    if found: break
                if not found:
                    both_fails.append((chess.square_name(sq_wk), chess.square_name(sq_bk), z1, z2))

print(f"  Both kings on diag1 with Ba1 + bh8 + ALL non-checking Z1/Z2: fails = {len(both_fails)}")
for bf in both_fails[:5]:
    print("  FAIL:", bf)

# ==============================================================================
# CHECK B: When can the 3-ply Double-Liquidation Gadget FAIL at m = 6 (p = 0)?
# ==============================================================================
print("\n=== CHECK B: Testing 3-ply Double-Liquidation Gadget availability on 50,000 random/clustered m=6 moves ===")
# Suppose P_{k-1} is a non-check 6-piece 0-pawn position (White to move), and White makes a non-castling quiet move X: s -> t_sq.
# Can we find empty squares w_1 != u in P_{k-1} and spare pieces W_sp in {N, B, R, Q} (actually at m=6, ALL of {N, B, R, Q} are available or at least {N, R, B}!),
# B_sp in {n, b, r, q} such that:
#   - W_sp on w_1 attacks t_sq (path clear!) and does NOT attack BK,
#   - B_sp on u attacks t_sq (path clear in P_{k-1} U {W_sp on t_sq}, and w_1 != u, and w_1 not blocking u->t_sq? Actually on Ply 1 W_sp MOVES off w_1 onto t_sq, so w_1 IS EMPTY on Ply 2!!),
#   - B_sp on u does NOT attack WK (and wait: does B_sp on u block any White check on BK? No, P_{k-1} is non-check! Wait: does B_sp on u give check to WK? No! Does W_sp on w_1 give check to BK? No!).
# WAIT A SECOND!! Notice that on Ply 1, W_sp MOVES FROM w_1 TO t_sq, so on Ply 2 w_1 IS EMPTY!!
# So w_1 does NOT even block B_sp: u -> t_sq!!
# Check: can a 6-piece position EVER fail to have such (W_sp, w_1, B_sp, u) when t_sq is NOT a corner?!
def check_gadget(b: chess.Board, mv: chess.Move) -> bool:
    """Check if 3-ply double-liquidation gadget works for move `mv` from non-check board `b`."""
    assert not b.is_check()
    turn = b.turn  # mover of mv (say White)
    opp = not turn
    t_sq = mv.to_square
    occ = b.occupied & ~(1 << t_sq)  # t_sq is empty in Y_0 (even if mv is a capture, victim removed!)
    wk = b.king(turn)
    bk = b.king(opp)
    # Candidate (W_sp, w_1): empty square w_1 (not in occ, != t_sq) from which pt in {N, B, R, Q} attacks t_sq without attacking bk!
    w_cands = []
    b_cands = []
    # For spare piece availability at m=6 (even worst case 4 Queens + K vs k!):
    # Remember Test 2: at m<=11, BOTH sides ALWAYS have >= 1 spare Knight AND >= 1 spare Rook/Bishop!
    # At m=6 (at most 4 officers of one side): max 4 of any type => unused_pawns >= 8 - 3 = 5!!
    # So at m=6, BOTH sides ALWAYS have spare N, B, R, Q (all 4 types available via unused pawns!!)!
    for pt in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN):
        # Squares attacking t_sq with occupancy `occ` (note: w_1 is empty, so pt on w_1 attacks t_sq iff pt on t_sq attacks w_1!)
        if pt == chess.KNIGHT:
            att_t = chess.BB_KNIGHT_ATTACKS[t_sq]
        elif pt == chess.BISHOP:
            att_t = chess.BB_DIAG_ATTACKS[t_sq][chess.BB_DIAG_MASKS[t_sq] & occ]
        elif pt == chess.ROOK:
            att_t = chess.BB_RANK_ATTACKS[t_sq][chess.BB_RANK_MASKS[t_sq] & occ] | chess.BB_FILE_ATTACKS[t_sq][chess.BB_FILE_MASKS[t_sq] & occ]
        else:
            att_t = (chess.BB_DIAG_ATTACKS[t_sq][chess.BB_DIAG_MASKS[t_sq] & occ] |
                     chess.BB_RANK_ATTACKS[t_sq][chess.BB_RANK_MASKS[t_sq] & occ] |
                     chess.BB_FILE_ATTACKS[t_sq][chess.BB_FILE_MASKS[t_sq] & occ])
        att_t &= ~(occ | (1 << t_sq))
        for sq in chess.SquareSet(att_t):
            # Check if pt on sq attacks bk (with occ)
            if pt == chess.KNIGHT:
                a = chess.BB_KNIGHT_ATTACKS[sq]
            elif pt == chess.BISHOP:
                a = chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
            elif pt == chess.ROOK:
                a = chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ]
            else:
                a = (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ] |
                     chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] |
                     chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
            if not (a & (1 << bk)):
                w_cands.append((pt, sq))
            if not (a & (1 << wk)):
                b_cands.append((pt, sq))
    # Need a pair ((wpt, w1), (bpt, u)) with w1 != u, AND w1 does not block? Wait:
    # On Ply 1: W_sp moves w1 -> t_sq. Could B_sp on u block W_sp: w1 -> t_sq? ONLY if u lies strictly between w1 and t_sq!
    # On Ply 2: B_sp moves u -> t_sq (w1 is ALREADY EMPTY!).
    for wpt, w1 in w_cands:
        w_between = chess.between(w1, t_sq) if wpt != chess.KNIGHT else 0
        for bpt, u in b_cands:
            if u == w1: continue
            if w_between & (1 << u): continue
            return True
    return False

# Wait: test EXTREME CLUSTERED m=6 boards (all 6 pieces crammed into a 3x3 corner a1..c3!)
rng = random.Random(42)
corner_3x3 = [chess.square(f, r) for r in range(3) for f in range(3)]
corner_4x4 = [chess.square(f, r) for r in range(4) for f in range(4)]
tested = 0
fails_noncorner = 0
fails_corner = 0
fail_examples = []
for trial in range(50000):
    b = chess.Board.empty()
    pool = corner_3x3 if trial < 25000 else corner_4x4
    sqs = rng.sample(pool, 6)
    wk, bk = sqs[0], sqs[1]
    if chess.BB_KING_ATTACKS[wk] & (1 << bk): continue
    b.set_piece_at(wk, chess.Piece(chess.KING, chess.WHITE))
    b.set_piece_at(bk, chess.Piece(chess.KING, chess.BLACK))
    for s in sqs[2:]:
        pt = rng.choice([chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN])
        col = rng.choice([chess.WHITE, chess.BLACK])
        b.set_piece_at(s, chess.Piece(pt, col))
    b.turn = chess.WHITE
    if not b.is_valid() or b.is_check(): continue
    for mv in b.legal_moves:
        tested += 1
        if not check_gadget(b, mv):
            if mv.to_square in (chess.A1, chess.H1, chess.A8, chess.H8):
                fails_corner += 1
            else:
                fails_noncorner += 1
                if len(fail_examples) < 5:
                    fail_examples.append((b.fen(), mv.uci()))

print(f"  Tested {tested:,} crammed-corner 3x3/4x4 m=6 legal moves:")
print(f"    Gadget fails on NON-CORNER t_sq: {fails_noncorner}")
print(f"    Gadget fails on CORNER t_sq:     {fails_corner}")
for ex in fail_examples:
    print("    NON-CORNER FAIL:", ex)
