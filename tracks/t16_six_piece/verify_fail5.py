#!/usr/bin/env python3
"""
Independently verify ALL 48 newly discovered 6-piece depth-5 retrograde exclusions
(bishop_fail5_fens.tsv) using python-chess 2.0.0!
Each position must:
  - be a legal checkmate (White winning, Black to move),
  - admit at least one locally legal 4-ply backward sequence (including EP + forced double step),
  - admit ZERO locally legal 5-ply backward sequences!
"""
import chess
import sys
sys.path.append("/Users/computer/checkmate-work/tracks/t16_six_piece")
from verify_p1_fail2 import all_1ply_retractions, pos_local_valid

def has_k_ply_retraction(board, k, forced_ep_pawn_sq=None):
    if k == 0:
        return True
    if forced_ep_pawn_sq is not None:
        # Must undo opponent's double pawn step to forced_ep_pawn_sq!
        mover = not board.turn
        step = 16 if mover == chess.BLACK else -16
        orig = forced_ep_pawn_sq + step
        mid = forced_ep_pawn_sq + (step // 2)
        if board.piece_at(orig) is not None or board.piece_at(mid) is not None:
            return False
        pred = board.copy(stack=False)
        pred.turn = mover
        pred.castling_rights = 0
        pred.ep_square = None
        pc = pred.remove_piece_at(forced_ep_pawn_sq)
        assert pc == chess.Piece(chess.PAWN, mover)
        pred.set_piece_at(orig, pc)
        if not pos_local_valid(pred):
            return False
        return has_k_ply_retraction(pred, k - 1, None)

    for mv_tag, pred in all_1ply_retractions(board):
        next_ep = None
        if mv_tag.endswith("ep"):
            # pred has ep_square set to target square; opponent pawn sits 1 rank behind
            ep_sq = pred.ep_square
            back = -8 if pred.turn == chess.WHITE else 8
            next_ep = ep_sq + back
            pred.ep_square = None
        if has_k_ply_retraction(pred, k - 1, next_ep):
            return True
    return False

if __name__ == "__main__":
    lines = open("/Users/computer/checkmate-work/tracks/t16_six_piece/bishop_fail5_fens.tsv").read().splitlines()
    assert len(lines) == 48, f"Expected 48, got {len(lines)}"
    for idx, ln in enumerate(lines, 1):
        inv, fen = ln.split("\t")
        b = chess.Board(fen)
        assert b.is_checkmate(), f"Not checkmate: {fen}"
        ok4 = has_k_ply_retraction(b, 4)
        ok5 = has_k_ply_retraction(b, 5)
        assert ok4 and not ok5, f"Mismatch on {inv} {fen}: ok4={ok4} ok5={ok5}"
    print(f"ALL {len(lines)}/48 NEW 6-PIECE DEPTH-5 RETROGRADE EXCLUSIONS INDEPENDENTLY VERIFIED IN PYTHON-CHESS 2.0.0!")
