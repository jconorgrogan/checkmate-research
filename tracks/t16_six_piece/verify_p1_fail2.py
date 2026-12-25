#!/usr/bin/env python3
"""
Independently verify all 18 depth-2 exclusions in Priority 1 (KB/KR/KQ vs K+3) using python-chess 2.0.0!
For each FEN, exhaustively test EVERY locally legal 1-ply White retraction (ordinary, capture restoring
any of P/N/B/R/Q, promotion, castling, EP) and EVERY locally legal 2-ply Black retraction from each 1-ply
predecessor, verifying that ZERO valid 2-ply backward sequences exist!
"""
import chess

def pos_local_valid(b):
    # Pure static board legality (kings present, non-adjacent, opponent not in check, pawns off rank 1/8)
    wk, bk = b.king(chess.WHITE), b.king(chess.BLACK)
    if wk is None or bk is None or chess.square_distance(wk, bk) <= 1:
        return False
    if b.pawns & (chess.BB_RANK_1 | chess.BB_RANK_8):
        return False
    return not b.was_into_check()

def all_1ply_retractions(board):
    """Exhaustive permissive 1-ply retractions (by mover = not board.turn) using python-chess forward legality!"""
    mover = not board.turn
    opp = board.turn
    results = []
    # 1. Ordinary, capture, promotion moves by any piece of `mover`
    for end_sq, pc in list(board.piece_map().items()):
        if pc.color != mover:
            continue
        # Possible pre-move piece types: pc itself, or PAWN if on promotion rank
        promo_rank = 7 if mover == chess.WHITE else 0
        cand_types = [pc.piece_type]
        if pc.piece_type in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN) and (end_sq >> 3) == promo_rank:
            cand_types.append(chess.PAWN)
        for pt in cand_types:
            is_promo = (pt != pc.piece_type)
            for start_sq in range(64):
                if start_sq == end_sq or board.piece_at(start_sq) is not None:
                    continue
                if pt == chess.PAWN and (start_sq >> 3) in (0, 7):
                    continue
                # Try quiet (victim=None) and all possible captured opponent pieces (victim in N,B,R,Q,P)
                victims = [None, chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN, chess.PAWN]
                for vpt in victims:
                    if vpt == chess.PAWN and (end_sq >> 3) in (0, 7):
                        continue
                    # Quick geometric pre-filter
                    sf, sr = start_sq & 7, start_sq >> 3
                    ef, er = end_sq & 7, end_sq >> 3
                    df, dr = ef - sf, er - sr
                    if pt == chess.PAWN:
                        step = 1 if mover == chess.WHITE else -1
                        if vpt is None:
                            if df != 0: continue
                            if dr != step and not (dr == 2 * step and sr == (1 if mover == chess.WHITE else 6)):
                                continue
                        else:
                            if abs(df) != 1 or dr != step: continue
                    elif pt == chess.KNIGHT:
                        if abs(df * dr) != 2: continue
                    elif pt == chess.KING:
                        if max(abs(df), abs(dr)) != 1: continue
                    elif pt == chess.BISHOP:
                        if abs(df) != abs(dr): continue
                    elif pt == chess.ROOK:
                        if df != 0 and dr != 0: continue
                    elif pt == chess.QUEEN:
                        if df != 0 and dr != 0 and abs(df) != abs(dr): continue

                    pred = board.copy(stack=False)
                    pred.turn = mover
                    pred.castling_rights = 0
                    pred.ep_square = None
                    pred.remove_piece_at(end_sq)
                    pred.set_piece_at(start_sq, chess.Piece(pt, mover))
                    if vpt is not None:
                        pred.set_piece_at(end_sq, chess.Piece(vpt, opp))
                    if pos_local_valid(pred):
                        mv = chess.Move(start_sq, end_sq, promotion=(pc.piece_type if is_promo else None))
                        if mv in pred.legal_moves:
                            b2 = pred.copy(stack=False)
                            b2.push(mv)
                            if b2.piece_map() == board.piece_map():
                                results.append((mv.uci(), pred))
    # 2. En passant uncapture (if mover has pawn on rank 6 for White / rank 3 for Black)
    ep_rank = 5 if mover == chess.WHITE else 2
    for end_sq, pc in list(board.piece_map().items()):
        if pc.color == mover and pc.piece_type == chess.PAWN and (end_sq >> 3) == ep_rank:
            back = -8 if mover == chess.WHITE else 8
            cap_sq = end_sq + back
            dbl_from = end_sq - back
            if board.piece_at(cap_sq) is not None or board.piece_at(dbl_from) is not None:
                continue
            for df in (-1, 1):
                sf = (end_sq & 7) + df
                if 0 <= sf < 8:
                    start_sq = (cap_sq & ~7) + sf
                    if board.piece_at(start_sq) is not None:
                        continue
                    pred = board.copy(stack=False)
                    pred.turn = mover
                    pred.castling_rights = 0
                    pred.remove_piece_at(end_sq)
                    pred.set_piece_at(start_sq, chess.Piece(chess.PAWN, mover))
                    pred.set_piece_at(cap_sq, chess.Piece(chess.PAWN, opp))
                    pred.ep_square = end_sq
                    if pos_local_valid(pred):
                        mv = chess.Move(start_sq, end_sq)
                        if mv in pred.legal_moves:
                            results.append((mv.uci() + "ep", pred))
    # 3. Castling unmove
    base = 0 if mover == chess.WHITE else 56
    k_sq = board.king(mover)
    if k_sq in (base + 2, base + 6):
        ks = (k_sq == base + 6)
        r_mid = base + (5 if ks else 3)
        r_home = base + (7 if ks else 0)
        if board.piece_at(r_mid) == chess.Piece(chess.ROOK, mover):
            pred = board.copy(stack=False)
            pred.turn = mover
            pred.ep_square = None
            pred.remove_piece_at(k_sq); pred.remove_piece_at(r_mid)
            if pred.piece_at(base + 4) is None and pred.piece_at(r_home) is None:
                pred.set_piece_at(base + 4, chess.Piece(chess.KING, mover))
                pred.set_piece_at(r_home, chess.Piece(chess.ROOK, mover))
                pred.castling_rights = (1 << r_home)
                if pred.is_valid():
                    mv = chess.Move(base + 4, k_sq)
                    if mv in pred.legal_moves:
                        results.append((mv.uci() + "castle", pred))
    return results

if __name__ == "__main__":
    lines = open("/Users/computer/checkmate-work/tracks/t16_six_piece/p1_fail2_fens.tsv").read().splitlines()
    assert len(lines) == 18
    for ln in lines:
        inv, fen = ln.split("\t")
        b = chess.Board(fen)
        assert b.is_checkmate(), f"Not checkmate: {fen}"
        r1 = all_1ply_retractions(b)
        assert len(r1) > 0, f"Expected >=1 1-ply retraction for fail2: {fen}"
        r2_tot = 0
        for mv1, p1 in r1:
            r2 = all_1ply_retractions(p1)
            r2_tot += len(r2)
        assert r2_tot == 0, f"Found unexpected 2-ply retraction for {fen}!"
        print(f"VERIFIED fail2 [{inv}] {fen} (1-ply preds={len(r1)}, 2-ply preds=0)")
    print("ALL 18 PRIORITY-1 DEPTH-2 EXCLUSIONS INDEPENDENTLY VERIFIED IN PYTHON-CHESS 2.0.0!")
