#!/usr/bin/env python3
"""
Test the exact quantitative bounds needed for Link 4 (Double-Liquidation Entry):
1. At m = 6 (p = 0) and m = 11 (p <= 4, h = 0):
   Can a quiet move sequence of length 4 (or 10) EVER fail to have at least ONE ply j
   where Z_j is non-check AND the 3-ply gadget (w_1 != u) works?
2. Specifically check the EXACT mathematical reason why a 6-piece (or 11-piece) board
   can ONLY block (w_1 != u) for at most 1 or 2 consecutive plies!
"""
import random
import chess

def check_3ply_gadget(b_prev: chess.Board, mv: chess.Move, spare_w_types=(2,3,4,5), spare_b_types=(2,3,4,5)) -> bool:
    """Check if Z_j = (b_prev \ {victim}) U {W_sp on w1, B_sp on u} works:
       - Neither king in check in Z_j (assuming b_prev without victim has neither king in check!)
       - Ply 1 (turn): W_sp moves w1 -> t_sq (legal, path clear in occ U {u}, doesn't leave turn's king in check)
       - Ply 2 (opp):  B_sp moves u x W_sp on t_sq (legal, path clear in occ, doesn't leave opp's king in check)
       - Ply 3 (turn): mv becomes X: s x B_sp on t_sq (legal, lands on b_prev.push(mv) with halfmove_clock=0!)
    """
    turn, opp = b_prev.turn, not b_prev.turn
    t_sq = mv.to_square
    occ = b_prev.occupied & ~(1 << t_sq)
    wk, bk = b_prev.king(turn), b_prev.king(opp)
    # Must verify neither king is in check in b_prev \ {victim}!
    # Note: in b_prev, opp king (bk) is NOT in check. Removing victim (an opp piece, if capture) cannot check bk.
    # For wk: if b_prev is NOT in check (or only checked by victim on t_sq), then b_prev \ {victim} has wk safe!
    if b_prev.is_check():
        chks = b_prev.checkers_mask()
        if chks != (1 << t_sq):
            return False
    # Also mv cannot be castling or a quiet pawn push!
    if b_prev.is_castling(mv):
        return False
    p = b_prev.piece_at(mv.from_square)
    if p is not None and p.piece_type == chess.PAWN and chess.square_file(mv.from_square) == chess.square_file(t_sq):
        return False  # straight pawn push can't capture B_sp!

    def att_mask(pt, sq, o):
        if pt == chess.KNIGHT: return chess.BB_KNIGHT_ATTACKS[sq]
        if pt == chess.BISHOP: return chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & o]
        if pt == chess.ROOK: return chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & o] | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & o]
        return (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & o] |
                chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & o] |
                chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & o])

    w_cands = []
    for pt in spare_w_types:
        for w1 in chess.SquareSet(att_mask(pt, t_sq, occ) & ~(occ | (1 << t_sq))):
            if not (att_mask(pt, w1, occ) & (1 << bk)):
                w_cands.append((pt, w1))
    b_cands = []
    for pt in spare_b_types:
        for u in chess.SquareSet(att_mask(pt, t_sq, occ) & ~(occ | (1 << t_sq))):
            if not (att_mask(pt, u, occ) & (1 << wk)):
                b_cands.append((pt, u))

    for wpt, w1 in w_cands:
        w_bet = chess.between(w1, t_sq) if wpt != chess.KNIGHT else 0
        for bpt, u in b_cands:
            if u == w1 or (w_bet & (1 << u)):
                continue
            # Also check that placing W_sp on w1 and B_sp on u doesn't mess anything up:
            # Ply 1: W_sp moves w1 -> t_sq. Does W_sp on t_sq leave turn's king safe? Yes, W_sp is turn's color!
            # Ply 2: B_sp moves u x W_sp on t_sq. Is B_sp on u blocking a check on bk? No, bk wasn't in check in occ!
            #        Does B_sp on t_sq leave bk safe? Yes, B_sp is opp's color!
            #        Does W_sp on t_sq check bk? Even if it DOES, B_sp captures W_sp on t_sq, resolving check!
            # Ply 3: X moves s x B_sp on t_sq. Even if B_sp on t_sq checks wk, X captures B_sp on t_sq, resolving check!
            #        WAIT: what if X == WK and B_sp on t_sq is PROTECTED by another opp piece?!
            #        Impossible! If t_sq was attacked by another opp piece in occ, then WK: s -> t_sq wasn't legal in b_prev!
            #        Wait: what if B_sp on t_sq was checking wk AND mv wasn't capturing it? No, mv ALWAYS captures on t_sq!
            return True
    return False

# Test on 20,000 ultra-crammed 3x3 / 4x4 corner boards at m = 6 AND m = 11!
rng = random.Random(2026)
for m, pool_size in [(6, 3), (6, 4), (11, 4)]:
    pool = [chess.square(f, r) for r in range(pool_size) for f in range(pool_size)]
    # Worst-case spare types: at m=6 all 4 available; at m=11 worst case is {N, R, B} (when 9 Queens!) or {N, R, B, Q}
    sp_types = (2, 3, 4, 5) if m == 6 else (2, 3, 4)  # ONLY N, B, R at m=11!
    tot_seq2 = fail_seq2 = tot_seq3 = fail_seq3 = 0
    for trial in range(15000):
        b = chess.Board.empty()
        sqs = rng.sample(pool, m)
        if chess.BB_KING_ATTACKS[sqs[0]] & (1 << sqs[1]): continue
        b.set_piece_at(sqs[0], chess.Piece(chess.KING, True))
        b.set_piece_at(sqs[1], chess.Piece(chess.KING, False))
        for s in sqs[2:]:
            b.set_piece_at(s, chess.Piece(rng.choice([2,3,4,5]), rng.choice([True,False])))
        if not b.is_valid(): continue
        # Check random 3-ply quiet walks!
        mvs1 = [mv for mv in b.legal_moves if not b.is_zeroing(mv)]
        if not mvs1: continue
        mv1 = rng.choice(mvs1)
        ok1 = check_3ply_gadget(b, mv1, sp_types, sp_types)
        b.push(mv1)
        mvs2 = [mv for mv in b.legal_moves if not b.is_zeroing(mv)]
        if not mvs2: continue
        mv2 = rng.choice(mvs2)
        ok2 = check_3ply_gadget(b, mv2, sp_types, sp_types)
        tot_seq2 += 1
        if not ok1 and not ok2:
            fail_seq2 += 1
            b.push(mv2)
            mvs3 = [mv for mv in b.legal_moves if not b.is_zeroing(mv)]
            if mvs3:
                mv3 = rng.choice(mvs3)
                ok3 = check_3ply_gadget(b, mv3, sp_types, sp_types)
                tot_seq3 += 1
                if not ok3:
                    fail_seq3 += 1
            b.pop()
        b.pop()
    print(f"m={m:2d} ({pool_size}x{pool_size} corner, spares={sp_types}): 2-ply walks={tot_seq2:,} | both-fail={fail_seq2} | 3rd-also-fails={fail_seq3}")
