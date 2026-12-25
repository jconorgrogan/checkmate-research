"""Complete Ordinary FIDE Chess solver (v4) for ALL 45 Depth-0 vampire branches:
- 27 branches in ('c', 'd', 'h'): d7xc6, h2-h3, Bc8xh3 (targeting 27/27 = 100% FIDE!)
- 18 branches in ('c', 'a', 'b'): b7xc6, a2xb3 (targeting 18/18 = 100% FIDE!)
"""
import json
import multiprocessing as mp
import time
from collections import Counter
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

from witness_engine import (
    mirror_uci,
    verify_white_first_game,
    load_full_remove_table,
    plan_route,
)

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")


def allowed_children(board, req_cr):
    assert not board.is_checkmate() and not board.is_stalemate()
    res = []
    for m in board.legal_moves:
        assert not board.is_castling(m), f"Castling at {board.fen()}: {m}"
        q = board.copy(stack=False)
        q.push(m)
        if (q.castling_rights & req_cr) == req_cr:
            res.append((m, q))
    return res


def check_cand(norm_moves, target, needed_starter, req_cr):
    if norm_moves is None:
        return None
    wf = norm_moves if needed_starter == 1 else [mirror_uci(u) for u in norm_moves]
    try:
        end_b, max_rep = verify_white_first_game(wf)
    except AssertionError:
        return None
    exp = target if needed_starter == 1 else target.mirror()
    if end_b.board_fen() != exp.board_fen() or end_b.turn != exp.turn:
        return None
    if end_b.has_legal_en_passant() != target.has_legal_en_passant():
        return None
    if target.has_legal_en_passant() and end_b.ep_square != exp.ep_square:
        return None
    end_norm = end_b if needed_starter == 1 else end_b.mirror()
    if (end_norm.castling_rights & req_cr) != req_cr:
        return None
    return {
        "white_first_uci": " ".join(wf),
        "plies": len(wf),
        "clock": end_b.halfmove_clock,
        "max_rep": max_rep,
        "norm_cr": end_norm.castling_rights,
    }


def open_knight_origins(board, dst_sq):
    TRAPPED = {c.A1, c.B1, c.G1, c.H1, c.A8, c.B8, c.G8, c.H8}
    o = [sq for sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[dst_sq] & ~board.occupied)]
    o.sort(key=lambda sq: (1 if sq in TRAPPED else 0, abs(c.square_rank(sq) - 3.5) + abs(c.square_file(sq) - 3.5), sq))
    return o


def play_mini_prefix(starter_bool, w_seq, b_seq):
    b = c.Board()
    b.turn = starter_bool
    moves = []
    wi = bi = 0
    w_wait = [("b1c3", "c3b1"), ("g1f3", "f3g1")]
    b_wait = [("b8c6", "c6b8"), ("g8f6", "f6g8")]
    w_ret = None
    b_ret = None
    for _ in range(30):
        if wi == len(w_seq) and bi == len(b_seq) and w_ret is None and b_ret is None:
            return b, moves
        if b.turn == c.WHITE:
            if w_ret is not None:
                u = w_ret; w_ret = None
            elif wi < len(w_seq):
                u = w_seq[wi]; wi += 1
            else:
                u = None
                for out_u, back_u in w_wait:
                    if b.is_legal(c.Move.from_uci(out_u)):
                        u = out_u; w_ret = back_u; break
                if u is None:
                    return None
        else:
            if b_ret is not None:
                u = b_ret; b_ret = None
            elif bi < len(b_seq):
                u = b_seq[bi]; bi += 1
            else:
                u = None
                for out_u, back_u in b_wait:
                    if b.is_legal(c.Move.from_uci(out_u)):
                        u = out_u; b_ret = back_u; break
                if u is None:
                    return None
        m = c.Move.from_uci(u)
        if not b.is_legal(m):
            return None
        b.push(m)
        if b.is_check():
            return None
        moves.append(u)
    return None


def park_slider_prefixes(target, color, req_cr):
    cands = []
    if color == c.BLACK:
        if target.piece_at(c.E7) is None and target.piece_at(c.E6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
            cands.append(([], ["e7e6", "f8e7", "e7d6"], "d6f8", c.D6, c.F8))
        if target.piece_at(c.D7) is None and target.piece_at(c.D6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
            cands.append(([], ["d7d6", "c8d7", "d7e6"], "e6c8", c.E6, c.C8))
            cands.append(([], ["d7d6", "c8d7", "d7b5", "b5a4", "a4d7"], "d7c8", c.D7, c.C8))
        if target.piece_at(c.G7) is None and target.piece_at(c.G6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
            cands.append(([], ["g7g6", "f8g7", "g7f6", "f6e5", "e5g7"], "g7f8", c.G7, c.F8))
            cands.append(([], ["g7g6", "f8g7", "g7h6"], "h6f8", c.H6, c.F8))
        if not (req_cr & (c.BB_A8 | c.BB_H8)) and target.piece_at(c.F7) is None and target.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.E8) == c.Piece(c.KING, c.BLACK):
            cands.append(([], ["f7f6", "e8f7", "f7e6", "e6d5", "d5e5", "e5e6", "e6f7"], "f7e8", c.F7, c.E8))
    else:
        if target.piece_at(c.E2) is None and target.piece_at(c.E3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["e2e3", "f1e2", "e2d3"], [], "d3f1", c.D3, c.F1))
        if target.piece_at(c.D2) is None and target.piece_at(c.D3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["d2d3", "c1d2", "d2e3"], [], "e3c1", c.E3, c.C1))
        if target.piece_at(c.C2) is None and target.piece_at(c.C3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.D1) == c.Piece(c.QUEEN, c.WHITE):
            cands.append((["c2c3", "d1c2", "c2b3"], [], "b3d1", c.B3, c.D1))
            cands.append((["c2c3", "d1c2", "c2a4", "a4c4", "c4c2"], [], "c2d1", c.C2, c.D1))
        if target.piece_at(c.B2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["b2b3", "c1b2", "b2c3", "c3d4", "d4b2"], [], "b2c1", c.B2, c.C1))
        if target.piece_at(c.G2) is None and target.piece_at(c.G3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["g2g3", "f1g2", "g2f3", "f3e4", "e4g2"], [], "g2f1", c.G2, c.F1))
    return cands


def undo_m1_on(pre, prev_board, m1):
    moved = pre.remove_piece_at(m1.to_square)
    if moved is None or pre.piece_at(m1.from_square) is not None:
        return False
    pre.set_piece_at(m1.from_square, moved)
    if prev_board.is_capture(m1):
        cap_p = prev_board.piece_at(m1.to_square)
        if cap_p is None:
            return False
        pre.set_piece_at(m1.to_square, cap_p)
    return True


def mini_kill_b8(t0):
    return (
        ["b1c3", "b8c6", "g1f3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1", "g8f6", "c3b1", "f6g8"]
        if t0 == c.WHITE else
        ["b8c6", "g1f3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1"]
    )


def synthesize_vampire_v4(target, needed_starter, req_cr, parent_br, move_hist, rem, want_clk_le):
    best = None

    def try_rec(norm_moves, tag=""):
        nonlocal best
        w = check_cand(norm_moves, target, needed_starter, req_cr)
        if w is None:
            return False
        w["method"] = tag
        if best is None or (w["clock"], w["plies"]) < (best["clock"], best["plies"]):
            best = w
        return best["clock"] <= want_clk_le

    mover_type = parent_br["mover_type"]
    root = c.Board(parent_br["board_fen"] + " " + parent_br["turn"] + " - - 0 1")
    root.castling_rights = req_cr
    last_m = move_hist[-1] if move_hist else None

    # =========================================================================
    # FAMILY 2: b7xc6, a2xb3 (18 vampires in ('c', 'a', 'b'))
    # =========================================================================
    if mover_type == "pawn":
        bc8_cyc = (c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)])

        # 2A: DOUBLE-PUSH SPLIT (ep_square = None!) -> clock == 0!
        if last_m is not None:
            pm = target.piece_at(last_m.to_square)
            if pm is not None and pm.piece_type == c.PAWN and abs(last_m.to_square - last_m.from_square) == 16:
                mid_sq = (last_m.from_square + last_m.to_square) // 2
                if pm.color == c.BLACK and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
                    pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                    pre_a2.set_piece_at(mid_sq, pre_a2.remove_piece_at(last_m.to_square))
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        for d in (True, False):
                            seq = plan_route(
                                c.Board(), pre_a2, [c.Move(c.A2, c.B3), c.Move(mid_sq, last_m.to_square)],
                                req_cr, bool(needed_starter),
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=d,
                            )
                            if try_rec(seq, "F2_dbl_split_b"):
                                return best
                elif pm.color == c.WHITE and len(move_hist) == 2 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
                    m1 = move_hist[0]
                    pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                    pre_a2.set_piece_at(mid_sq, pre_a2.remove_piece_at(last_m.to_square))
                    p1 = pre_a2.remove_piece_at(m1.to_square)
                    if p1 is not None and pre_a2.piece_at(m1.from_square) is None:
                        pre_a2.set_piece_at(m1.from_square, p1)
                        pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                        pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                        pre_a2.turn = c.WHITE
                        if pre_a2.is_valid() and not pre_a2.is_check():
                            for d in (True, False):
                                seq = plan_route(
                                    c.Board(), pre_a2, [c.Move(c.A2, c.B3), m1, c.Move(mid_sq, last_m.to_square)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=d,
                                )
                                if try_rec(seq, "F2_dbl_split_w_d2"):
                                    return best

        # 2B: 29-piece captures at Depth 1: Na1xb3 (clock == 0!), Na1xc2+ (clock == 1 -> auto-closed Depth 2!)
        if len(move_hist) == 1 and target.occupied.bit_count() == 29 and target.turn == c.WHITE:
            if target.piece_at(c.A2) is None and target.piece_at(c.B3) == c.Piece(c.KNIGHT, c.BLACK) and target.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.B7) is None:
                base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.B7, pre.remove_piece_at(c.C6))
                pre.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                pre.turn = c.BLACK
                if pre.is_valid() and not pre.is_check():
                    for t0 in (c.WHITE, c.BLACK):
                        pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                        if (cr0 & req_cr) != req_cr: continue
                        mini = mini_kill_b8(t0)
                        b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                        for u in mini: b_mid.push_uci(u)
                        seq = plan_route(b_mid, pre, [c.Move(c.B7, c.C6)], req_cr, b_mid.turn, early_caps=[])
                        if seq is not None and try_rec(pref + mini + seq, "F2_Na1xb3_rm_a2"):
                            return best
            if target.is_check() and target.piece_at(c.C2) == c.Piece(c.KNIGHT, c.BLACK) and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE):
                base_c2 = c.Board(); base_c2.remove_piece_at(c.C2)
                for orig in open_knight_origins(target, c.C2)[:3]:
                    pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                    pre_a2.set_piece_at(orig, pre_a2.remove_piece_at(c.C2))
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(
                                base_c2, pre_a2, [c.Move(c.A2, c.B3), c.Move(orig, c.C2)], req_cr, t0,
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True,
                            )
                            if seq is not None:
                                pref, _ = rem[(c.C2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F2_Na1xc2_rmc2"):
                                    return best

        # 2C: Depth-1 (turn == WHITE, 30 pieces) — 4-ply trap-entry templates & special a7a8 / a7b7 / h7h8!
        if len(move_hist) == 1 and target.turn == c.WHITE and target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
            m1_uci = last_m.uci()
            if m1_uci == "a7b7" and target.piece_at(c.B7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.A6) == c.Piece(c.PAWN, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.A7, pre.remove_piece_at(c.A6))
                pre.set_piece_at(c.A2, pre.remove_piece_at(c.B3))
                pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    seq = plan_route(
                        c.Board(), pre, [c.Move(c.A2, c.B3), c.Move(c.A7, c.A6)], req_cr, bool(needed_starter),
                        early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=bc8_cyc, delay_early_caps=False,
                    )
                    if try_rec(seq, "F2_a7b7_Ra8b8b7"):
                        return best

            if m1_uci == "a7a8" and target.piece_at(c.A8) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.B8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.A6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.B7, pre.remove_piece_at(c.C8))
                pre.set_piece_at(c.A7, pre.remove_piece_at(c.A6))
                pre.set_piece_at(c.A6, pre.remove_piece_at(c.B8))
                pre.set_piece_at(c.A2, pre.remove_piece_at(c.B3))
                pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    seq = plan_route(
                        c.Board(), pre, [c.Move(c.A6, c.B8), c.Move(c.B7, c.C8), c.Move(c.A2, c.B3), c.Move(c.A7, c.A6)],
                        req_cr, bool(needed_starter), early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                        extra_slider_steps={c.BLACK: [(c.C8, c.A6), (c.A6, c.B7)]}, delay_early_caps=False,
                    )
                    if try_rec(seq, "F2_a7a8_Bb7c8_a7a6"):
                        return best

            if m1_uci == "h7h8" and target.piece_at(c.H8) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                pre.set_piece_at(c.A2, pre.remove_piece_at(c.B3))
                pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    for cyc in (bc8_cyc, None):
                        seq = plan_route(
                            c.Board(), pre, [c.Move(c.A2, c.B3), c.Move(c.H7, c.H6)], req_cr, bool(needed_starter),
                            early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False,
                        )
                        if try_rec(seq, "F2_h7h8_a2b3_h7h6"):
                            return best
                if target.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK) and target.piece_at(c.B7) is None:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.B7, pre.remove_piece_at(c.C8))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(c.A2, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        seq = plan_route(
                            c.Board(), pre, [c.Move(c.H6, c.G8), c.Move(c.B7, c.C8), c.Move(c.A2, c.B3), c.Move(c.H7, c.H6)],
                            req_cr, bool(needed_starter), early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            extra_slider_steps={c.BLACK: [(c.C8, c.A6), (c.A6, c.B7)]}, delay_early_caps=False,
                        )
                        if try_rec(seq, "F2_h7h8_Nh6g8_Bb7c8"):
                            return best

            if target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H8) is None:
                h_sq = c.H6 if target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) else (c.H5 if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) else None)
                if h_sq is not None:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(c.A2, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        is_dbl = (h_sq == c.H5) or (target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK)) or (target.piece_at(c.F5) == c.Piece(c.PAWN, c.BLACK))
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), c.Move(c.A2, c.B3), c.Move(c.H8, c.H7)]
                        for dbl in ([True, False] if is_dbl else [False]):
                            for cyc in ([None, bc8_cyc] if dbl else [bc8_cyc, None]):
                                seq = plan_route(
                                    c.Board(), pre, lms, req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    parity_cycle=cyc, delay_early_caps=False, allow_double_pawn=dbl,
                                )
                                if try_rec(seq, "F2_4ply_Ng8"):
                                    return best

            if target.piece_at(c.B8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.A7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.A8) is None:
                a_sq = c.A6 if target.piece_at(c.A6) == c.Piece(c.PAWN, c.BLACK) else (c.A5 if target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK) else None)
                if a_sq is not None:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.A8, pre.remove_piece_at(c.A7))
                    pre.set_piece_at(c.A7, pre.remove_piece_at(a_sq))
                    pre.set_piece_at(c.A6, pre.remove_piece_at(c.B8))
                    pre.set_piece_at(c.A2, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        is_dbl = (a_sq == c.A5) or (target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK)) or (target.piece_at(c.F5) == c.Piece(c.PAWN, c.BLACK))
                        lms = [c.Move(c.A6, c.B8), c.Move(c.A7, a_sq), c.Move(c.A2, c.B3), c.Move(c.A8, c.A7)]
                        for dbl in ([True, False] if is_dbl else [False]):
                            for cyc in ([None, bc8_cyc] if dbl else [bc8_cyc, None]):
                                seq = plan_route(
                                    c.Board(), pre, lms, req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    parity_cycle=cyc, delay_early_caps=False, allow_double_pawn=dbl,
                                )
                                if try_rec(seq, "F2_4ply_Nb8"):
                                    return best

            after_cands = []
            if target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H8) is None:
                after_cands.append((c.Move(c.H8, c.H7), True))
            if target.piece_at(c.A7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.A8) is None:
                after_cands.append((c.Move(c.A8, c.A7), True))
            for bm, dbl in after_cands:
                pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                p_b = pre_a2.remove_piece_at(bm.to_square)
                if p_b is None or pre_a2.piece_at(bm.from_square) is not None: continue
                pre_a2.set_piece_at(bm.from_square, p_b)
                pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre_a2.turn = c.WHITE
                if pre_a2.is_valid() and not pre_a2.is_check():
                    for cyc in (None, bc8_cyc):
                        seq = plan_route(
                            c.Board(), pre_a2, [c.Move(c.A2, c.B3), bm], req_cr, bool(needed_starter),
                            early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            parity_cycle=cyc, delay_early_caps=True, allow_double_pawn=dbl,
                        )
                        if try_rec(seq, "F2_a2b3_bm_dbl"):
                            return best

            for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, c.BLACK, req_cr):
                if target.piece_at(parked_sq) is not None: continue
                res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                if res_p is None: continue
                b_mid, pref_moves = res_p
                pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                pre_a2.set_piece_at(parked_sq, pre_a2.remove_piece_at(home_sq))
                pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre_a2.turn = c.WHITE
                if pre_a2.is_valid() and not pre_a2.is_check():
                    seq = plan_route(
                        b_mid, pre_a2, [c.Move(c.A2, c.B3), c.Move.from_uci(ret_uci)],
                        req_cr, b_mid.turn,
                        early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True,
                    )
                    if seq is not None and try_rec(pref_moves + seq, "F2_park_slider_return"):
                        return best

            if target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) is None and target.piece_at(c.B7) is None and target.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
                res_p = play_mini_prefix(bool(needed_starter), [], ["b7b6", "c8b7"])
                if res_p is not None:
                    b_mid, pref_moves = res_p
                    pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                    pre_a2.set_piece_at(c.B7, pre_a2.remove_piece_at(c.C8))
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        seq = plan_route(
                            b_mid, pre_a2, [c.Move(c.A2, c.B3), c.Move(c.B7, c.C8)],
                            req_cr, b_mid.turn,
                            early_caps=[(c.B6, c.C5, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True,
                        )
                        if seq is not None and try_rec(pref_moves + seq, "F2_c6c5_b7b6_Bb7"):
                            return best

        # 2D: Depth 2 of `b7xc6 a2xb3` (`target.turn == BLACK`)
        if len(move_hist) == 2 and target.turn == c.BLACK:
            m1, m2 = move_hist
            # (i) Quiet White knight escape (g8f6, g8e7, g8h6, b8a6, b8c6, b8d7) with 30 pieces
            if target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None and m2.from_square in (c.G8, c.B8):
                if not target.is_check():
                    pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) or target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK) or target.piece_at(c.F5) == c.Piece(c.PAWN, c.BLACK):
                            for d in (True, False):
                                seq = plan_route(
                                    c.Board(), pre_a2, [c.Move(c.A2, c.B3)], req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=d, allow_double_pawn=True,
                                )
                                if try_rec(seq, "F2_d2_Nesc_dbl_a2b3"):
                                    return best
                        for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, c.BLACK, req_cr):
                            res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                            if res_p is None: continue
                            b_mid, pref_moves = res_p
                            for d in (False, True):
                                seq = plan_route(
                                    b_mid, pre_a2, [c.Move(c.A2, c.B3)], req_cr, b_mid.turn,
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=d,
                                )
                                if seq is not None and try_rec(pref_moves + seq, "F2_d2_Nesc_park_a2b3"):
                                    return best
                        # FIX: c6 may hold Nc6 (b8c6!), so check != BLACK PAWN instead of is None!!
                        if target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) != c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.B7) is None:
                            res_p = play_mini_prefix(bool(needed_starter), [], ["b7b6", "c8b7"])
                            if res_p is not None:
                                b_mid, pref_moves = res_p
                                for d in (False, True):
                                    seq = plan_route(
                                        b_mid, pre_a2, [c.Move(c.A2, c.B3)], req_cr, b_mid.turn,
                                        early_caps=[(c.B6, c.C5, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=d,
                                    )
                                    if seq is not None and try_rec(pref_moves + seq, "F2_d2_Nesc_c6c5_a2b3"):
                                        return best
                        for cyc in (bc8_cyc, None):
                            seq = plan_route(
                                c.Board(), pre_a2, [c.Move(c.A2, c.B3)], req_cr, bool(needed_starter),
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False,
                            )
                            if try_rec(seq, "F2_d2_Nesc_Bc8_a2b3"):
                                return best

                if m2.uci() == "g8f6" and target.piece_at(c.F6) == c.Piece(c.KNIGHT, c.WHITE):
                    for orig in open_knight_origins(target, c.F6)[:3]:
                        pre_b7 = target.copy(stack=False); pre_b7.ep_square = None
                        pre_b7.set_piece_at(orig, pre_b7.remove_piece_at(c.F6))
                        if pre_b7.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.B7) is None:
                            pre_b7.set_piece_at(c.B7, pre_b7.remove_piece_at(c.C6))
                            pre_b7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                            pre_b7.turn = c.BLACK
                            if pre_b7.is_valid() and not pre_b7.is_check():
                                for dbl in (False, True):
                                    seq = plan_route(
                                        c.Board(), pre_b7, [c.Move(c.B7, c.C6), c.Move(orig, c.F6)],
                                        req_cr, bool(needed_starter),
                                        early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True, allow_double_pawn=dbl,
                                    )
                                    if try_rec(seq, "F2_d2_Nf6_direct"):
                                        return best
                                for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, c.BLACK, req_cr):
                                    res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                                    if res_p is None: continue
                                    b_mid, pref_moves = res_p
                                    seq = plan_route(
                                        b_mid, pre_b7, [c.Move(c.B7, c.C6), c.Move(orig, c.F6)],
                                        req_cr, b_mid.turn,
                                        early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True,
                                    )
                                    if seq is not None and try_rec(pref_moves + seq, "F2_d2_Nf6_park"):
                                        return best
                        if pre_b7.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.B7) is None and pre_b7.piece_at(c.C6) is None:
                            res_p = play_mini_prefix(bool(needed_starter), [], ["b7b6", "c8b7"])
                            if res_p is not None:
                                b_mid, pref_moves = res_p
                                pre_b6 = target.copy(stack=False); pre_b6.ep_square = None
                                pre_b6.set_piece_at(orig, pre_b6.remove_piece_at(c.F6))
                                pre_b6.set_piece_at(c.B6, pre_b6.remove_piece_at(c.C5))
                                pre_b6.set_piece_at(c.C5, c.Piece(c.KNIGHT, c.WHITE))
                                pre_b6.turn = c.BLACK
                                if pre_b6.is_valid() and not pre_b6.is_check():
                                    seq = plan_route(
                                        b_mid, pre_b6, [c.Move(c.B6, c.C5), c.Move(orig, c.F6)],
                                        req_cr, b_mid.turn,
                                        early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True,
                                    )
                                    if seq is not None and try_rec(pref_moves + seq, "F2_d2_c6c5_Nf6"):
                                        return best
                        pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                        pre_a2.set_piece_at(orig, pre_a2.remove_piece_at(c.F6))
                        p1 = pre_a2.remove_piece_at(m1.to_square)
                        if p1 is not None and pre_a2.piece_at(m1.from_square) is None and pre_a2.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE):
                            pre_a2.set_piece_at(m1.from_square, p1)
                            pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                            pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                            pre_a2.turn = c.WHITE
                            if pre_a2.is_valid() and not pre_a2.is_check():
                                seq = plan_route(
                                    c.Board(), pre_a2, [c.Move(c.A2, c.B3), m1, c.Move(orig, c.F6)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    parity_cycle=bc8_cyc, delay_early_caps=False,
                                )
                                if try_rec(seq, "F2_d2_Bc8_a2b3_m1_Nf6"):
                                    return best

            # (ii) Depth 2 after `m1 == Rb8xb3` (row=235, 237!)
            if m1.uci() == "b8b3":
                base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)
                q1 = root.copy(stack=False); q1.push(m1)
                # Ng8 moves (`g8e7, g8h6, g8f6`)
                if m2.from_square == c.G8 and target.piece_at(m2.to_square) == c.Piece(c.KNIGHT, c.WHITE):
                    dst = m2.to_square
                    is_cap = q1.is_capture(m2)
                    for orig in open_knight_origins(target, dst)[:3]:
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(orig, pre.remove_piece_at(dst))
                        if is_cap:
                            pre.set_piece_at(dst, q1.piece_at(dst))
                        pre.turn = c.WHITE
                        if not pre.is_valid() or pre.is_check(): continue
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, [c.Move(orig, dst)], req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_Ng8"):
                                return best
                # Double-push `m2` (`h2h4..c2c4`) -> clock == 0!
                pm2 = target.piece_at(m2.to_square)
                if pm2 is not None and pm2.piece_type == c.PAWN and pm2.color == c.WHITE and abs(m2.to_square - m2.from_square) == 16:
                    mid_sq = (m2.from_square + m2.to_square) // 2
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(m2.from_square, pre.remove_piece_at(m2.to_square))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(m2.from_square, mid_sq), c.Move(c.H8, c.H7), c.Move(mid_sq, m2.to_square)]
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_dbl"):
                                return best
                # Single pawn pushes `e2e3, d2d3, c2c3, g2g3` AND `c2xb3` (Qd1-c2-d1 bridge -> clk == 1, auto-closes ALL Depth-3 pawn/cap!)
                sl_list = [(c.F1, c.E2, c.E3), (c.C1, c.D2, c.D3), (c.D1, c.C2, c.C3), (c.F1, c.G2, c.G3)]
                if m2.uci() == "c2b3":
                    sl_list = [(c.D1, c.C2, c.B3)]
                for sl_from, sl_mid, p_sq in sl_list:
                    if m2.to_square == p_sq and target.piece_at(p_sq) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(sl_mid) is None:
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                        pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                        pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                        pre.turn = c.WHITE
                        if m2.uci() == "c2b3":
                            # remove(a8) preserves K! Wait: also a2 is gone -> start from remove(a2) + mini, run b7xc6, Rb8-b3, c2xb3!
                            # Put c2xb3 right before [Nh6-g8, ...] by having `pre` undo `c2xb3` and put `[c2xb3]` before `Nh6-g8`?
                            # Even cleaner: `remove(a2) + mini` -> `b7xc6` early -> `Rb8-b3` -> `c2xb3` (`early_caps` has `c2xb3` taking Black rook? `witness_engine` only handles knight/bishop early_caps!).
                            # Put `c2xb3` AT THE START of `lms`! `lms = [c2xb3, Nh6-g8?]` -> `c2xb3` is White, `Nh6-g8` is White -> put `Rb8-b3` between `a2` and `c2xb3`?
                            # `[Rb8-b3 (B), c2xb3 (W), Nh6-g8?]` -> NO: `lms = [Nh6-g8 (W), h7-h6 (B), c2xb3 (W), Rh8-h7 (B), Qd1-c2?]` (needs Qc2-d1!) ->
                            # `lms = [Rb8-b3 (B), Nh6-g8 (W), h7-h6 (B), c2xb3 (W), Rh8-h7 (B)]`? Ends WHITE!
                            # `lms = [c2xb3 (W), Rh8-h7 (B), Qd1-c2 (W), ...]` -> NO:
                            # `lms = [Nh6-g8 (W), h7-h6 (B), Qd1-c2 (W), Rh8-h7 (B), Qc2-d1 (W)]` ONLY NEEDS `c2xb3` DONE BEFORE `Nh6-g8`:
                            # Start from `remove(a8)` (`K` preserved!! `req_cr = 128`!) -> `a2` pawn STILL ON `a2` -> `a2xb3`? No `a2` gone AND `c2` on `b3` ->
                            # Start from `remove(a2) + mini` (removes `a2` & `Nb8`), `pre` has `c2` on `c2`, `Rb3` on `b3`, `Ng8` on `g4`? No, **`pre` has `Rb3` on `b3`, `c2` on `c2`, `Nh6` on `h6`, `h7` on `h7`, `Rh8` on `h8`, `turn == WHITE` -> `lms = [c2xb3 (W), h7-h6? no Nh6-g8 first!]`: `[Nh6-g8 (W), Rb8-b3 (B), c2xb3 (W), h7-h6 (B), Qd1-c2 (W), Rh8-h7 (B), Qc2-d1 (W)]` (`clock == 3`, MG closed -> auto-closes ALL 13 Depth-3 pawn/cap replies!!)**!!
                            pre.set_piece_at(c.C2, pre.remove_piece_at(c.B3))
                            pre.set_piece_at(c.B8, c.Piece(c.ROOK, c.BLACK))
                            lms = [c.Move(c.H6, c.G8), c.Move(c.B8, c.B3), c.Move(c.C2, c.B3), c.Move(c.H7, c.H6), c.Move(c.D1, c.C2), c.Move(c.H8, c.H7), c.Move(c.C2, c.D1)]
                        else:
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(sl_from, sl_mid), c.Move(c.H8, c.H7), c.Move(sl_mid, sl_from)]
                        if pre.is_valid() and not pre.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                                if (cr0 & req_cr) != req_cr: continue
                                mini = mini_kill_b8(t0)
                                b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                                for u in mini: b_mid.push_uci(u)
                                seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                                 early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_sl_bridge"):
                                    return best
                # `b8b3 + b1a1` (Rb1 took Na1 -> BOTH Black knights gone, `Ra1` back on `a1`, `b1` empty!) -> `Ra1-b1-a1` bridge!
                if m2.uci() == "b1a1" and target.piece_at(c.A1) == c.Piece(c.ROOK, c.WHITE):
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(c.B1, pre.remove_piece_at(c.A1))
                    pre.set_piece_at(c.A1, c.Piece(c.KNIGHT, c.BLACK))
                    pre.turn = c.WHITE
                    # lms: [Rb1xa1 (W), ... ] -> [Nh6-g8 (W), h7-h6 (B), Rb1xa1 (W), Rh8-h7 (B), Ra1-b1? no we want Ra1 on a1!]
                    # Put Rb1xa1 BEFORE h7-h6: `[Rb1xa1 (W), Rb8-b3 (B), Nh6-g8 (W), h7-h6 (B), Ra1-b1 (W), Rh8-h7 (B), Rb1-a1 (W)]`!
                    pre.set_piece_at(c.B8, pre.remove_piece_at(c.B3))
                    lms = [c.Move(c.B1, c.A1), c.Move(c.B8, c.B3), c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.A1, c.B1), c.Move(c.H8, c.H7), c.Move(c.B1, c.A1)]
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_b1a1"):
                                return best

        # 2E: Depth 3 after `m1 == Rb8xb3` (`target.turn == WHITE`!)
        if len(move_hist) == 3 and move_hist[0].uci() == "b8b3" and target.turn == c.WHITE:
            m1, m2, m3 = move_hist
            q1 = root.copy(stack=False); q1.push(m1)
            q2 = q1.copy(stack=False); q2.push(m2)
            base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)

            # (i) `m3 == h7h8` (`Rh8` back on `h8`!) -> `remove(a2) + mini` + `[Nh6-g8, h7-h6]` (`clock == 0 <= 1`!!)!
            if m3.uci() == "h7h8" and target.piece_at(c.H8) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                pre.turn = c.WHITE
                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6)]
                if m2.uci() == "c2b3":
                    pre.set_piece_at(c.C2, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.B8, c.Piece(c.ROOK, c.BLACK))
                    lms = [c.Move(c.H6, c.G8), c.Move(c.B8, c.B3), c.Move(c.C2, c.B3), c.Move(c.H7, c.H6)]
                elif m2.uci() == "b1a1":
                    pre.set_piece_at(c.B1, pre.remove_piece_at(c.A1))
                    pre.set_piece_at(c.A1, c.Piece(c.KNIGHT, c.BLACK))
                    pre.set_piece_at(c.B8, pre.remove_piece_at(c.B3))
                    lms = [c.Move(c.B1, c.A1), c.Move(c.B8, c.B3), c.Move(c.H6, c.G8), c.Move(c.H7, c.H6)]
                if pre.is_valid() and not pre.is_check():
                    for t0 in (c.WHITE, c.BLACK):
                        pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                        if (cr0 & req_cr) != req_cr: continue
                        mini = mini_kill_b8(t0)
                        b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                        for u in mini: b_mid.push_uci(u)
                        seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                         early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                        if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_h7h8"):
                            return best

            # (ii) `m3 == c6c5` (`b7-b6, Bc8-b7, b6xc5` + `[Nh6-g8, h7-h6, a2xb3, Rh8-h7, m2, Rb8xb3]`, `clock == 0 <= 0`!)
            if m3.uci() == "c6c5" and target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) is None:
                if target.piece_at(c.B3) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                    res_p = play_mini_prefix(bool(needed_starter), [], ["b7b6", "c8b7"])
                    if res_p is not None:
                        b_mid, pref_m = res_p
                        pre = target.copy(stack=False); pre.ep_square = None
                        if undo_m1_on(pre, q1, m2):
                            pre.set_piece_at(c.B8, pre.remove_piece_at(c.B3))
                            pre.set_piece_at(c.A2, c.Piece(c.PAWN, c.WHITE))
                            pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                            pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                            pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                            pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                            pre.turn = c.WHITE
                            if pre.is_valid() and not pre.is_check():
                                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.A2, c.B3), c.Move(c.H8, c.H7), m2, c.Move(c.B8, c.B3)]
                                seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                                 early_caps=[(c.B6, c.C5, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None and try_rec(pref_m + seq, "F2_b8b3_d3_c6c5"):
                                    return best

            # (iii) `m3 == a1c2` (`Na1->c2+` check or capture!) -> `remove(a2)+mini` + `[Nh6-g8, h7-h6, Ra1-b1, Rh8-h7, m2, orig->c2+]`!
            if m3.uci() == "a1c2" and target.piece_at(c.C2) == c.Piece(c.KNIGHT, c.BLACK):
                for orig in open_knight_origins(target, c.C2)[:3]:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(orig, pre.remove_piece_at(c.C2))
                    if q2.is_capture(m3):
                        pre.set_piece_at(c.C2, c.Piece(c.PAWN, c.WHITE))
                    if undo_m1_on(pre, q1, m2) and pre.piece_at(c.B1) == c.Piece(c.ROOK, c.WHITE) and pre.piece_at(c.A1) is None:
                        pre.set_piece_at(c.A1, pre.remove_piece_at(c.B1))
                        pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                        pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                        pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                        pre.turn = c.WHITE
                        if pre.is_valid() and not pre.is_check():
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.A1, c.B1), c.Move(c.H8, c.H7), m2, c.Move(orig, c.C2)]
                            for t0 in (c.WHITE, c.BLACK):
                                pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                                if (cr0 & req_cr) != req_cr: continue
                                mini = mini_kill_b8(t0)
                                b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                                for u in mini: b_mid.push_uci(u)
                                seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                                 early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_a1c2"):
                                    return best

            # (iv) `m3 == b3b2` (`Rb3xb2` capture!) -> `remove(a2)+mini` + `delay_early_caps=True` -> `[m2, Rb8xb2]` (clock == 0 <= 0!)
            if m3.uci() == "b3b2" and target.piece_at(c.B2) == c.Piece(c.ROOK, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.B8, pre.remove_piece_at(c.B2))
                pre.set_piece_at(c.B2, c.Piece(c.PAWN, c.WHITE))
                if undo_m1_on(pre, q1, m2):
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [m2, c.Move(c.B8, c.B2)]
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_b3b2"):
                                return best

            # (iv-b) `m2 == f2f3` + `m3 == b3f3` or `m2 == h2h3` + `m3 == b3h3` ->
            #        `remove(a2)+mini` + `[Nh6-g8, h7-h6, Ra2-a1, Rh8-h7, Ra1-b1, Nb3-a1, f2-f3/h2-h3, Rf4xf3/Rh4xh3]` (`clock == 0`!)
            if (m2.uci(), m3.uci()) in (("f2f3", "b3f3"), ("h2h3", "b3h3")):
                p_from, p_to, r_wait = (c.F2, c.F3, c.F4) if m2.uci() == "f2f3" else (c.H2, c.H3, c.H4)
                if (
                    target.piece_at(p_to) == c.Piece(c.ROOK, c.BLACK)
                    and target.piece_at(r_wait) is None
                    and target.piece_at(p_from) is None
                    and target.piece_at(c.A1) == c.Piece(c.KNIGHT, c.BLACK)
                    and target.piece_at(c.B1) == c.Piece(c.ROOK, c.WHITE)
                    and target.piece_at(c.A2) is None
                    and target.piece_at(c.B3) is None
                    and target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE)
                    and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK)
                    and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK)
                ):
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(r_wait, pre.remove_piece_at(p_to))
                    pre.set_piece_at(p_from, c.Piece(c.PAWN, c.WHITE))
                    pre.set_piece_at(c.B3, pre.remove_piece_at(c.A1))
                    pre.set_piece_at(c.A2, pre.remove_piece_at(c.B1))
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [
                            c.Move(c.H6, c.G8), c.Move(c.H7, c.H6),
                            c.Move(c.A2, c.A1), c.Move(c.H8, c.H7),
                            c.Move(c.A1, c.B1), c.Move(c.B3, c.A1),
                            c.Move(p_from, p_to), c.Move(r_wait, p_to),
                        ]
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_Ra2_f3h3_clk0"):
                                return best

            # (v) `m2 == c2b3` + `m3 == a1b3` (`Na1xb3` captures `c2` pawn!) -> `remove(a2)+mini` + `[Nh6-g8, h7-h6, Ra1-b1, Rh8-h7, c2xb3, orig->b3]`!
            if m2.uci() == "c2b3" and m3.uci() == "a1b3" and target.piece_at(c.B3) == c.Piece(c.KNIGHT, c.BLACK):
                for orig in open_knight_origins(target, c.B3)[:3]:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(orig, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.C2, c.Piece(c.PAWN, c.WHITE))
                    pre.set_piece_at(c.B3, c.Piece(c.ROOK, c.BLACK))
                    pre.set_piece_at(c.A1, pre.remove_piece_at(c.B1))
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.A1, c.B1), c.Move(c.H8, c.H7), c.Move(c.C2, c.B3), c.Move(orig, c.B3)]
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_c2b3_a1b3"):
                                return best

            # (vi) General 6-ply Template A for b8b3 d3: `[Nh6-g8, h7-h6/h5, a2xb3, Rh8-h7, m2, Rb8xb3]`
            if target.piece_at(c.B3) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK):
                h_sq = c.H6 if target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) else (c.H5 if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) else None)
                if h_sq is not None and target.piece_at(c.B8) is None:
                    pre = target.copy(stack=False); pre.ep_square = None
                    if undo_m1_on(pre, q1, m2):
                        pre.set_piece_at(c.B8, pre.remove_piece_at(c.B3))
                        pre.set_piece_at(c.A2, c.Piece(c.PAWN, c.WHITE))
                        pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                        pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                        pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                        pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                        pre.turn = c.WHITE
                        if pre.is_valid() and not pre.is_check():
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), c.Move(c.A2, c.B3), c.Move(c.H8, c.H7), m2, c.Move(c.B8, c.B3)]
                            for dbl in ([True, False] if h_sq == c.H5 or target.piece_at(c.F5) == c.Piece(c.PAWN, c.BLACK) or target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK) else [False]):
                                for cyc in ([None, bc8_cyc] if dbl else [bc8_cyc, None]):
                                    seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter),
                                                     early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False, allow_double_pawn=dbl)
                                    if try_rec(seq, "F2_b8b3_d3_6ply"):
                                        return best

            # (vii) General Template B for b8b3 d3: `remove(a2) + mini + [Nh6-g8, h7-h6, m2, Rh8-h7]` (`clock == 1 <= 1`!)
            if target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                if undo_m1_on(pre, q1, m2):
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), m2, c.Move(c.H8, c.H7)]
                    if m2.uci() == "c2b3":
                        # Undo Rb8-b3 into lms too? No, Rb8->b3 is already on b3 in pre!
                        pass
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_rma2"):
                                return best

    # =========================================================================
    # FAMILY 1: d7xc6, h2-h3, Bc8xh3 (27 vampires in ('c', 'd', 'h'))
    # =========================================================================
    if mover_type == "bishop":
        q_cyc = (c.BLACK, [(c.D8, c.D7), (c.D7, c.D6), (c.D6, c.D8)])

        # 1A: DEPTH-1 DOUBLE-PUSH SPLIT -> clock == 0!
        if len(move_hist) == 1 and last_m is not None:
            pm = target.piece_at(last_m.to_square)
            if pm is not None and pm.piece_type == c.PAWN and pm.color == c.WHITE and abs(last_m.to_square - last_m.from_square) == 16:
                if target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.occupied.bit_count() == 30:
                    mid_sq = (last_m.from_square + last_m.to_square) // 2
                    pre_cap = target.copy(stack=False); pre_cap.ep_square = None
                    pre_cap.set_piece_at(mid_sq, pre_cap.remove_piece_at(last_m.to_square))
                    pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                    pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                    pre_cap.turn = c.BLACK
                    if pre_cap.is_valid() and not pre_cap.is_check():
                        for d, swp in [(True, 1), (False, 0), (True, 0)]:
                            seq = plan_route(
                                c.Board(), pre_cap, [c.Move(c.C8, c.H3), c.Move(mid_sq, last_m.to_square)],
                                req_cr, bool(needed_starter),
                                early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                delay_early_caps=d, save_w_pawns=swp,
                            )
                            if try_rec(seq, "F1_d1_dbl_split_w"):
                                return best

        # 1B: DEPTH-1 g2xh3 -> clock == 0!
        if len(move_hist) == 1 and len(target.pieces(c.BISHOP, c.BLACK)) == 1 and target.piece_at(c.H3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.G2) is None and target.piece_at(c.H2) is None:
            base_g2 = c.Board(); base_g2.remove_piece_at(c.G2)
            pre_h2 = target.copy(stack=False); pre_h2.ep_square = None
            pre_h2.set_piece_at(c.H2, pre_h2.remove_piece_at(c.H3))
            pre_h2.turn = c.WHITE
            if pre_h2.is_valid() and not pre_h2.is_check():
                for t0 in (c.WHITE, c.BLACK):
                    pref, cr0 = rem[(c.G2, bool(needed_starter), t0)]
                    if (cr0 & req_cr) != req_cr: continue
                    mini = (
                        ["g1f3", "g8f6", "f3e5", "f6g8", "e5c6", "d7c6", "b1a3", "c8h3", "f1h3", "g8f6", "h3f1", "f6g8", "a3b1"]
                        if t0 == c.WHITE else
                        ["g8f6", "g1f3", "f6g8", "f3e5", "g8f6", "e5c6", "d7c6", "b1a3", "c8h3", "f1h3", "f6g8", "h3f1", "g8f6", "a3b1", "f6g8"]
                    )
                    b_mid = base_g2.copy(stack=False); b_mid.turn = t0
                    for u in mini: b_mid.push_uci(u)
                    seq = plan_route(b_mid, pre_h2, [c.Move(c.H2, c.H3)], req_cr, b_mid.turn, early_caps=[])
                    if seq is not None and try_rec(pref + mini + seq, "F1_d1_g2xh3_rm_g2"):
                        return best

        # 1C: DEPTH-1 Ng8 moves
        if len(move_hist) == 1 and last_m.from_square == c.G8 and target.piece_at(last_m.to_square) == c.Piece(c.KNIGHT, c.WHITE):
            dst = last_m.to_square
            is_cap = root.is_capture(last_m)
            for orig in open_knight_origins(target, dst)[:4]:
                if is_cap:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(orig, pre.remove_piece_at(dst))
                    pre.set_piece_at(dst, root.piece_at(dst))
                    pre.turn = c.WHITE
                    base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(base_h2, pre, [c.Move(orig, dst)], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)])
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F1_d1_Ng8_cap_rmh2"):
                                    return best
                else:
                    pre_cap = target.copy(stack=False); pre_cap.ep_square = None
                    pre_cap.set_piece_at(orig, pre_cap.remove_piece_at(dst))
                    pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                    pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                    pre_cap.turn = c.BLACK
                    if pre_cap.is_valid() and not pre_cap.is_check():
                        cyc = (c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)])
                        for use_cyc in (cyc, None):
                            seq = plan_route(
                                c.Board(), pre_cap, [c.Move(c.C8, c.H3), c.Move(orig, dst)], req_cr, bool(needed_starter),
                                early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=use_cyc,
                            )
                            if try_rec(seq, "F1_d1_Ng8_quiet"):
                                return best

        # 1D: DEPTH-1 single pawn pushes / c2xb3 (MG closed with clock == 1)
        if len(move_hist) == 1 and target.turn == c.BLACK and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK):
            if target.occupied.bit_count() == 30:
                for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, c.WHITE, req_cr):
                    if target.piece_at(parked_sq) is not None: continue
                    res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                    if res_p is None: continue
                    b_mid, pref_moves = res_p
                    pre_cap = target.copy(stack=False); pre_cap.ep_square = None
                    pre_cap.set_piece_at(parked_sq, pre_cap.remove_piece_at(home_sq))
                    pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                    pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                    pre_cap.turn = c.BLACK
                    if pre_cap.is_valid() and not pre_cap.is_check():
                        seq = plan_route(
                            b_mid, pre_cap, [c.Move(c.C8, c.H3), c.Move.from_uci(ret_uci)],
                            req_cr, b_mid.turn,
                            early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            delay_early_caps=True, save_w_pawns=1,
                        )
                        if seq is not None and try_rec(pref_moves + seq, "F1_d1_park_slider_clk1"):
                            return best
            if target.occupied.bit_count() == 29 and last_m.uci() == "c2b3":
                base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                pre_d7 = target.copy(stack=False); pre_d7.ep_square = None
                pre_d7.set_piece_at(c.C8, pre_d7.remove_piece_at(c.H3))
                pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                pre_d7.turn = c.BLACK
                if pre_d7.is_valid() and not pre_d7.is_check():
                    for t0 in (c.WHITE, c.BLACK):
                        seq = plan_route(
                            base_h2, pre_d7,
                            [c.Move(c.D7, c.C6), c.Move(c.D1, c.C2), c.Move(c.C8, c.H3), c.Move(c.C2, c.D1)],
                            req_cr, t0, early_caps=[(c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True,
                        )
                        if seq is not None:
                            pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                            if try_rec(pref + seq, "F1_d1_c2b3_rmh2_Qd1"):
                                return best

        # 1E: DEPTH 2 OF `h2h3 c8h3` (`target.turn == WHITE`)
        if len(move_hist) == 2 and target.turn == c.WHITE:
            m1, m2 = move_hist
            q1 = root.copy(stack=False); q1.push(m1)
            m2_is_cap = q1.is_capture(m2)
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)

            # ---- SPECIAL: `c2c3 + a1c2+` (quiet checking knight move!) -> `[Nh6-g8, h7-h6, c2-c3, Rh8-h7, h2-h3, Bc8xh3, Ra1-b1/a2, orig->c2+]` (clk == 2, auto-closed at Depth 3!) ----
            if m1.uci() == "c2c3" and m2.uci() == "a1c2" and target.is_check():
                for orig in open_knight_origins(target, c.C2)[:3]:
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                    pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                    r_br = None
                    if pre.piece_at(c.B1) == c.Piece(c.ROOK, c.WHITE) and pre.piece_at(c.A1) is None:
                        pre.set_piece_at(c.A1, pre.remove_piece_at(c.B1)); r_br = c.Move(c.A1, c.B1)
                    elif pre.piece_at(c.A2) == c.Piece(c.ROOK, c.WHITE) and pre.piece_at(c.A1) is None:
                        pre.set_piece_at(c.A1, pre.remove_piece_at(c.A2)); r_br = c.Move(c.A1, c.A2)
                    if r_br is None: continue
                    pre.set_piece_at(orig, pre.remove_piece_at(c.C2))
                    pre.set_piece_at(c.C2, pre.remove_piece_at(c.C3))
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.C2, c.C3), c.Move(c.H8, c.H7), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3), r_br, c.Move(orig, c.C2)]
                        for cyc in (q_cyc, None):
                            seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter),
                                             early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                            if try_rec(seq, "F1_d2_c2c3_a1c2"):
                                return best

            # ---- TEMPLATE A: Universal 6-ply `[Nh6-g8, h7-h6/h5, h2-h3, Rh8-h7, m1, Bc8/mid -> h3]` (clock == 0!) ----
            if not m2_is_cap and not target.is_check() and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE):
                if m2.uci() == "h7h8" and target.piece_at(c.H8) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                    pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    if not root.is_capture(m1) and pre.is_valid() and not pre.is_check():
                        for cyc in (q_cyc, None):
                            seq = plan_route(c.Board(), pre, [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3)],
                                             req_cr, bool(needed_starter), early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                            if try_rec(seq, "F1_d2_A1_h7h8"):
                                return best
                    elif root.is_capture(m1):
                        pre_c = target.copy(stack=False); pre_c.ep_square = None
                        if undo_m1_on(pre_c, root, m1):
                            pre_c.set_piece_at(c.C8, pre_c.remove_piece_at(c.H3))
                            pre_c.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                            pre_c.set_piece_at(c.H7, pre_c.remove_piece_at(c.H6))
                            pre_c.set_piece_at(c.H6, pre_c.remove_piece_at(c.G8))
                            pre_c.turn = c.WHITE
                            if pre_c.is_valid() and not pre_c.is_check():
                                for cyc in (q_cyc, None):
                                    seq = plan_route(c.Board(), pre_c, [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), m1, c.Move(c.C8, c.H3)],
                                                     req_cr, bool(needed_starter), early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                                    if try_rec(seq, "F1_d2_A1_h7h8_capm1"):
                                        return best

                if target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK):
                    h_sq = c.H6 if target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) else (c.H5 if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) else None)
                    if h_sq is not None:
                        if target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) is None and target.piece_at(c.D7) is None:
                            b_mid = c.Board(); b_mid.turn = bool(needed_starter)
                            pref_m = ["b1c3", "d7d6"] if needed_starter == 1 else ["d7d6"]
                            for x in pref_m: b_mid.push_uci(x)
                            pre = target.copy(stack=False); pre.ep_square = None
                            if undo_m1_on(pre, root, m1):
                                pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                                pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                                pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                                pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                                pre.turn = c.WHITE
                                if pre.is_valid() and not pre.is_check():
                                    lms = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), c.Move(c.H2, c.H3), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3)]
                                    for cyc in (None, q_cyc):
                                        seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn, early_caps=[(c.D6, c.C5, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                                        if seq is not None and try_rec(pref_m + seq, "F1_d2_A2_c6c5"):
                                            return best

                        diag_blocked = (target.piece_at(c.E6) is not None) or (target.piece_at(c.F5) is not None) or (target.piece_at(c.D7) is not None)
                        if diag_blocked:
                            for mid_sq in (c.G4, c.F5):
                                if target.piece_at(mid_sq) is not None: continue
                                pre = target.copy(stack=False); pre.ep_square = None
                                if not undo_m1_on(pre, root, m1): continue
                                pre.set_piece_at(mid_sq, pre.remove_piece_at(c.H3))
                                pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                                pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                                pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                                pre.turn = c.WHITE
                                if not pre.is_valid() or pre.is_check(): continue
                                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), c.Move(c.H2, c.H3), c.Move(c.H8, c.H7), m1, c.Move(mid_sq, c.H3)]
                                is_dbl = (h_sq == c.H5) or (target.piece_at(c.F5) == c.Piece(c.PAWN, c.BLACK)) or (target.piece_at(c.E5) == c.Piece(c.PAWN, c.BLACK))
                                for dbl in ([True, False] if is_dbl else [False]):
                                    seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter),
                                                     early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False, allow_double_pawn=dbl)
                                    if try_rec(seq, "F1_d2_A2_diag_mid"):
                                        return best
                        else:
                            pre = target.copy(stack=False); pre.ep_square = None
                            if undo_m1_on(pre, root, m1):
                                pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                                pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                                pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                                pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                                pre.turn = c.WHITE
                                if pre.is_valid() and not pre.is_check():
                                    lms = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), c.Move(c.H2, c.H3), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3)]
                                    is_dbl = (h_sq == c.H5) or any(target.piece_at(sq) == c.Piece(c.PAWN, c.BLACK) for sq in (c.A5, c.B5, c.E5, c.F5, c.G5))
                                    cycs = ([q_cyc, None] if pre.piece_at(c.D8) == c.Piece(c.QUEEN, c.BLACK) else [None])
                                    for dbl in ([True, False] if is_dbl else [False]):
                                        for cyc in (cycs[::-1] if dbl else cycs):
                                            seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter),
                                                             early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                                             parity_cycle=cyc, delay_early_caps=False, allow_double_pawn=dbl)
                                            if try_rec(seq, "F1_d2_A2_6ply"):
                                                return best

                        if m2.to_square == m1.from_square and m2.from_square in (c.H1, c.A1, c.B3, c.G3):
                            for orig in open_knight_origins(target, m2.to_square)[:3]:
                                pre = target.copy(stack=False); pre.ep_square = None
                                pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                                pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                                pre.set_piece_at(orig, pre.remove_piece_at(m2.to_square))
                                if not undo_m1_on(pre, root, m1): continue
                                pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                                pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                                r_bridge = None
                                if m2.from_square == c.H1 and pre.piece_at(c.G1) == c.Piece(c.ROOK, c.WHITE) and pre.piece_at(c.H1) is None:
                                    pre.set_piece_at(c.H1, pre.remove_piece_at(c.G1)); r_bridge = c.Move(c.H1, c.G1)
                                elif m2.from_square == c.A1 and pre.piece_at(c.B1) == c.Piece(c.ROOK, c.WHITE) and pre.piece_at(c.A1) is None:
                                    pre.set_piece_at(c.A1, pre.remove_piece_at(c.B1)); r_bridge = c.Move(c.A1, c.B1)
                                elif m2.from_square == c.A1 and pre.piece_at(c.A2) == c.Piece(c.ROOK, c.WHITE) and pre.piece_at(c.A1) is None:
                                    pre.set_piece_at(c.A1, pre.remove_piece_at(c.A2)); r_bridge = c.Move(c.A1, c.A2)
                                if r_bridge is not None:
                                    pre.turn = c.WHITE
                                    if pre.is_valid() and not pre.is_check():
                                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), m1, c.Move(c.H8, c.H7), c.Move(c.H2, c.H3), c.Move(orig, m2.to_square), r_bridge, c.Move(c.C8, c.H3)]
                                        for cyc in (q_cyc, None):
                                            seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter),
                                                             early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                                            if try_rec(seq, "F1_d2_A2d_vacated_N"):
                                                return best
                                else:
                                    sl_cands = []
                                    if m1.uci() == "d2d3": sl_cands.append((c.C1, c.E3))
                                    if m1.uci() == "e2e3": sl_cands.append((c.F1, c.D3))
                                    for sf, sm in sl_cands:
                                        if target.piece_at(sm) is not None: continue
                                        pre2 = target.copy(stack=False); pre2.ep_square = None
                                        pre2.set_piece_at(c.C8, pre2.remove_piece_at(c.H3))
                                        pre2.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                                        pre2.set_piece_at(orig, pre2.remove_piece_at(m2.to_square))
                                        pre2.set_piece_at(c.H8, pre2.remove_piece_at(c.H7))
                                        pre2.set_piece_at(c.H7, pre2.remove_piece_at(h_sq))
                                        pre2.set_piece_at(c.H6, pre2.remove_piece_at(c.G8))
                                        pre2.turn = c.WHITE
                                        if pre2.is_valid() and not pre2.is_check():
                                            lms2 = [c.Move(c.H6, c.G8), c.Move(c.H7, h_sq), c.Move(sf, sm), c.Move(c.H8, c.H7), c.Move(c.H2, c.H3), c.Move(orig, m2.to_square), c.Move(sm, sf), c.Move(c.C8, c.H3)]
                                            for cyc in (q_cyc, None):
                                                seq = plan_route(c.Board(), pre2, lms2, req_cr, bool(needed_starter),
                                                                 early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                                                if try_rec(seq, "F1_d2_A2d_sl_bridge"):
                                                    return best

            # ---- TEMPLATE B: Universal `remove(h2)` `[Nh6-g8, h7-h6, m1, Rh8-h7]` (`clock == 1 <= 1`!) ----
            if not m2_is_cap and not target.is_check() and target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                pre = target.copy(stack=False); pre.ep_square = None
                if undo_m1_on(pre, root, m1):
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), m1, c.Move(c.H8, c.H7)]
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(base_h2, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F1_d2_B_rmh2"):
                                    return best

            # ---- TEMPLATE C: 29/28-piece Black CAPTURE `m2` (`orig_clk == 0`!) ----
            if m2_is_cap:
                v_sq = m2.to_square
                # (C0) 28-piece RECAPTURE of White's rook/pawn that just captured Black's knight:
                #      g1h1+g3h1 -> rm(h1), b1a1+b3a1 -> rm(a1), a2a1+b3a1 -> rm(a1), a2b3+a1b3 -> rm(a2), f2g3+h1g3 -> rm(f2)!
                recap_map = {
                    ("g1h1", "g3h1"): c.H1,
                    ("b1a1", "b3a1"): c.A1,
                    ("a2a1", "b3a1"): c.A1,
                    ("a2b3", "a1b3"): c.A2,
                    ("f2g3", "h1g3"): c.F2,
                }
                if (m1.uci(), m2.uci()) in recap_map and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK):
                    rm_sq = recap_map[(m1.uci(), m2.uci())]
                    base_r = c.Board(); base_r.remove_piece_at(rm_sq)
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                    pre.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                    pre.turn = c.BLACK
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(rm_sq, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = mini_kill_b8(t0)
                            b_mid = base_r.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            for swp in (1, 0):
                                seq = plan_route(b_mid, pre, [c.Move(c.C8, c.H3)], req_cr, b_mid.turn,
                                                 early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True, save_w_pawns=swp)
                                if seq is not None and try_rec(pref + mini + seq, "F1_d2_C0_recap28"):
                                    return best

                # (C1) Non-check capture with Bh3 still on h3: remove(v_sq) + Template A
                if not target.is_check() and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and (v_sq, bool(needed_starter), True) in rem:
                    _, cr0 = rem[(v_sq, bool(needed_starter), True)]
                    if (cr0 & req_cr) == req_cr:
                        base_v = c.Board(); base_v.remove_piece_at(v_sq)
                        pre = target.copy(stack=False); pre.ep_square = None
                        if undo_m1_on(pre, root, m1) and pre.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and pre.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                            pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                            pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                            pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                            pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                            pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                            pre.turn = c.WHITE
                            if pre.is_valid() and not pre.is_check():
                                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.H2, c.H3), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3)]
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(base_v, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                    if seq is not None:
                                        pref, _ = rem[(v_sq, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F1_d2_C1_rmv_6ply"):
                                            return best

                # (C2) Checking capture `Qd8xd2+` -> `remove(d2)` + Qd1-d3-d1 bridge (auto-closed Depth 3!)
                if m2.uci() == "d8d2" and target.is_check():
                    base_d2 = c.Board(); base_d2.remove_piece_at(c.D2)
                    pre = target.copy(stack=False); pre.ep_square = None
                    if pre.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and pre.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and pre.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                        pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                        pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                        pre.set_piece_at(c.D4, pre.remove_piece_at(c.D2))
                        pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                        pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                        pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                        pre.turn = c.WHITE
                        if not root.is_capture(m1) and pre.is_valid() and not pre.is_check():
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.D1, c.D3), c.Move(c.H8, c.H7), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3), c.Move(c.D3, c.D1), c.Move(c.D4, c.D2)]
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_d2, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.D2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_C2_d8d2_rmd2"):
                                        return best
                        elif root.is_capture(m1):
                            # Works for ALL capture m1 (`g1h1, b1a1, a2a1, c2b3, a2b3, f2g3`) by putting `m1` into `lms` and `h2-h3` in `pre`!
                            pre2 = pre.copy(stack=False)
                            if undo_m1_on(pre2, root, m1):
                                pre2.set_piece_at(c.H3, pre2.remove_piece_at(c.H2))
                                if pre2.is_valid() and not pre2.is_check():
                                    lms2 = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.D1, c.D3), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3), c.Move(c.D3, c.D1), c.Move(c.D4, c.D2)]
                                    for t0 in (c.WHITE, c.BLACK):
                                        seq = plan_route(base_d2, pre2, lms2, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                        if seq is not None:
                                            pref, _ = rem[(c.D2, bool(needed_starter), t0)]
                                            if try_rec(pref + seq, "F1_d2_C2_d8d2_capm1"):
                                                return best

                # (C3) Checking capture `Na1xc2+` -> `remove(c2)` + Qd1-c2-d1 bridge (auto-closed Depth 3!)
                if m2.to_square == c.C2 and target.is_check() and target.piece_at(c.C2) == c.Piece(c.KNIGHT, c.BLACK):
                    base_c2 = c.Board(); base_c2.remove_piece_at(c.C2)
                    for orig in open_knight_origins(target, c.C2)[:3]:
                        pre = target.copy(stack=False); pre.ep_square = None
                        if pre.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and pre.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and pre.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                            pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                            pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                            pre.set_piece_at(orig, pre.remove_piece_at(c.C2))
                            pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                            pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                            pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                            pre.turn = c.WHITE
                            if pre.is_valid() and not pre.is_check():
                                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.D1, c.C2), c.Move(c.H8, c.H7), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3), c.Move(c.C2, c.D1), c.Move(orig, c.C2)]
                                ec = [(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)]
                                if root.is_capture(m1) and root.piece_at(m1.from_square) == c.Piece(c.PAWN, c.WHITE):
                                    ec.append((m1.from_square, m1.to_square, c.BLACK, c.WHITE, c.PAWN))
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(base_c2, pre, lms, req_cr, t0, early_caps=ec, delay_early_caps=False)
                                    if seq is not None:
                                        pref, _ = rem[(c.C2, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F1_d2_C3_a1c2_rmc2"):
                                            return best

                # (C4) `Bh3xg2` or `Bh3xf1`
                if m2.from_square == c.H3 and v_sq in (c.G2, c.F1):
                    if v_sq == c.G2 and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                        for sf, sm in [(c.F1, c.E2), (c.C1, c.D2), (c.D1, c.C2), (c.C1, c.B2), (c.A2, c.A3)]:
                            if target.piece_at(sf) in (c.Piece(c.BISHOP, c.WHITE), c.Piece(c.QUEEN, c.WHITE), c.Piece(c.ROOK, c.WHITE)) and target.piece_at(sm) is None:
                                pre_h = target.copy(stack=False); pre_h.ep_square = None
                                pre_h.set_piece_at(c.H3, pre_h.remove_piece_at(c.G2))
                                pre_h.set_piece_at(c.G2, c.Piece(c.PAWN, c.WHITE))
                                pre_h.set_piece_at(c.H8, pre_h.remove_piece_at(c.H7))
                                pre_h.set_piece_at(c.H7, pre_h.remove_piece_at(c.H6))
                                pre_h.set_piece_at(c.H6, pre_h.remove_piece_at(c.G8))
                                pre_h.turn = c.WHITE
                                ec = [(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)]
                                if root.is_capture(m1) and root.piece_at(m1.from_square) == c.Piece(c.PAWN, c.WHITE):
                                    ec.append((m1.from_square, m1.to_square, c.BLACK, c.WHITE, c.PAWN))
                                if pre_h.is_valid() and not pre_h.is_check():
                                    lms_h = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(sf, sm), c.Move(c.H8, c.H7), c.Move(sm, sf), c.Move(c.H3, c.G2)]
                                    for t0 in (c.WHITE, c.BLACK):
                                        seq = plan_route(base_h2, pre_h, lms_h, req_cr, t0, early_caps=ec, delay_early_caps=False)
                                        if seq is not None:
                                            pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                            if try_rec(pref + seq, "F1_d2_C4_h3g2_rmh2_clk0"):
                                                return best
                        base_g2 = c.Board(); base_g2.remove_piece_at(c.G2)
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(c.C8, pre.remove_piece_at(c.G2))
                        pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                        pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                        pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                        pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                        pre.turn = c.WHITE
                        if not root.is_capture(m1) and pre.is_valid() and not pre.is_check():
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.H2, c.H3), c.Move(c.H8, c.H7), c.Move(c.F1, c.G2), c.Move(c.C8, c.H3), c.Move(c.G2, c.F1), c.Move(c.H3, c.G2)]
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_g2, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.G2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_C4_h3g2_rmg2"):
                                        return best
                        elif root.is_capture(m1):
                            if undo_m1_on(pre, root, m1) and pre.is_valid() and not pre.is_check():
                                pre.set_piece_at(c.H3, pre.remove_piece_at(c.H2))
                                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.F1, c.G2), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3), c.Move(c.G2, c.F1), c.Move(c.H3, c.G2)]
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(base_g2, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                    if seq is not None:
                                        pref, _ = rem[(c.G2, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F1_d2_C4_h3g2_capm1"):
                                            return best
                    if v_sq == c.F1 and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                        pre_h = target.copy(stack=False); pre_h.ep_square = None
                        pre_h.set_piece_at(c.H3, pre_h.remove_piece_at(c.F1))
                        pre_h.set_piece_at(c.F1, c.Piece(c.BISHOP, c.WHITE))
                        pre_h.set_piece_at(c.H8, pre_h.remove_piece_at(c.H7))
                        pre_h.set_piece_at(c.H7, pre_h.remove_piece_at(c.H6))
                        pre_h.set_piece_at(c.H6, pre_h.remove_piece_at(c.G8))
                        pre_h.turn = c.WHITE
                        if pre_h.is_valid() and not pre_h.is_check():
                            lms_h = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.F1, c.G2), c.Move(c.H8, c.H7), c.Move(c.G2, c.F1), c.Move(c.H3, c.F1)]
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre_h, lms_h, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_C4_h3f1_rmh2_clk0"):
                                        return best

        # 1F: DEPTH 3 OF `h2h3 c8h3` (`target.turn == BLACK`)
        if len(move_hist) == 3 and target.turn == c.BLACK:
            m1, m2, m3 = move_hist
            q1 = root.copy(stack=False); q1.push(m1)
            q2 = q1.copy(stack=False); q2.push(m2)
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)

            # (i) `m3 == g8f6` (`Ng8-f6+`, White knight escaped `g8`!) -> ALL `(m1, h3g2/b3d2/g3e2, g8f6)`!
            if m3.uci() == "g8f6" and target.piece_at(c.F6) == c.Piece(c.KNIGHT, c.WHITE):
                for orig in open_knight_origins(target, c.F6)[:3]:
                    if m2.uci() == "h3g2" and m1.uci() != "g2g3":
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(orig, pre.remove_piece_at(c.F6))
                        pre.set_piece_at(c.H3, pre.remove_piece_at(c.G2))
                        pre.set_piece_at(c.G2, c.Piece(c.PAWN, c.WHITE))
                        lms = [c.Move(c.H3, c.G2), c.Move(orig, c.F6)]
                        pre.turn = c.BLACK
                        if root.is_capture(m1):
                            if not undo_m1_on(pre, root, m1): continue
                            pre.turn = c.WHITE
                            lms = [m1, c.Move(c.H3, c.G2), c.Move(orig, c.F6)]
                        if pre.is_valid() and not pre.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d3_h3g2_g8f6"):
                                        return best
                    elif m2.uci() == "h3g2" and m1.uci() == "g2g3":
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(orig, pre.remove_piece_at(c.F6))
                        pre.set_piece_at(c.H3, pre.remove_piece_at(c.G2))
                        pre.set_piece_at(c.G2, pre.remove_piece_at(c.G3))
                        pre.turn = c.WHITE
                        if pre.is_valid() and not pre.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre, [c.Move(c.G2, c.G3), c.Move(c.H3, c.G2), c.Move(orig, c.F6)], req_cr, t0,
                                                 early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d3_g2g3_h3g2_g8f6"):
                                        return best
                    elif m2.uci() in ("b3d2", "g3e2"):
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(orig, pre.remove_piece_at(c.F6))
                        pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                        pre.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                        pre.turn = c.BLACK
                        if pre.is_valid() and not pre.is_check():
                            for cyc in (q_cyc, None):
                                seq = plan_route(c.Board(), pre, [c.Move(c.C8, c.H3), c.Move(orig, c.F6)], req_cr, bool(needed_starter),
                                                 early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                                if try_rec(seq, "F1_d3_Nd2e2_g8f6"):
                                    return best

            # (ii) `(g1h1/b1a1/a2a1, h3g2, rook_move)` -> `remove(b8)` + `[Nh6-g8, h7-h6, h2-h3, Rh8-h7, R->adj, Bc8xh3, adj->R, Bh3xg2, m3]` (`clock == 1 <= 1`!!)!
            if m2.uci() == "h3g2" and m1.uci() in ("g1h1", "b1a1", "a2a1") and m3.from_square in (c.H1, c.A1):
                base_b8 = c.Board(); base_b8.remove_piece_at(c.B8)
                corner = m3.from_square
                adj = c.G1 if corner == c.H1 else c.B1
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(corner, pre.remove_piece_at(m3.to_square))
                pre.set_piece_at(c.C8, pre.remove_piece_at(c.G2))
                pre.set_piece_at(c.G2, c.Piece(c.PAWN, c.WHITE))
                pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.H2, c.H3), c.Move(c.H8, c.H7),
                           c.Move(corner, adj), c.Move(c.C8, c.H3), c.Move(adj, corner), c.Move(c.H3, c.G2), m3]
                    for t0 in (c.WHITE, c.BLACK):
                        seq = plan_route(base_b8, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                        if seq is not None:
                            pref, _ = rem[(c.B8, bool(needed_starter), t0)]
                            if try_rec(pref + seq, "F1_d3_rookcap_h3g2_rmove"):
                                return best

    return best


_REM = None
def _init_w():
    global _REM
    _REM = load_full_remove_table()


def _solve_one(args):
    idx, br, p4_entry, max_depth = args
    root = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
    req_cr = br["castling_rights"]
    root.castling_rights = req_cr
    root.halfmove_clock = 0

    needed_s = 0 if "1" in p4_entry else 1
    assert str(needed_s) not in p4_entry

    cache = {}
    stats = Counter()

    def cover(board, depth, prev_clk, move_hist):
        d = 999
        best_w = None
        if prev_clk < 999:
            d = 0 if board.halfmove_clock == 0 else prev_clk + 1
            if d <= board.halfmove_clock:
                stats[f"d{depth}_joined_parent"] += 1
                return {"status": "joined_parent", "depth": depth, "clk": d}

        ck = (board.board_fen(), board.turn, board.ep_square if board.has_legal_en_passant() else None, tuple(m.uci() for m in move_hist))
        if ck in cache:
            w = cache[ck]
        elif depth > 0:
            w = synthesize_vampire_v4(board, needed_s, req_cr, br, move_hist, _REM, board.halfmove_clock)
            cache[ck] = w
        else:
            w = None

        if w is not None and w["clock"] < d:
            d = w["clock"]
            best_w = w
            if d <= board.halfmove_clock:
                stats[f"d{depth}_joined_witness"] += 1
                return {"status": "joined_witness", "depth": depth, "clk": d, "witness": w}

        if depth >= max_depth:
            stats[f"d{depth}_OPEN"] += 1
            return {
                "status": "OPEN",
                "depth": depth,
                "fen": board.fen(),
                "moves": [m.uci() for m in move_hist],
                "best_alt_clk": d,
                "orig_clk": board.halfmove_clock,
                "has_mg_witness": d < 999,
            }

        if board.is_checkmate() or board.is_stalemate():
            return {"status": "PREMATURE_TERMINAL", "depth": depth, "fen": board.fen(), "moves": [m.uci() for m in move_hist]}

        children = allowed_children(board, req_cr)
        if not children:
            stats[f"d{depth}_forced_right_loss"] += 1
            return {"status": "forced_right_loss", "depth": depth}

        stats[f"d{depth}_expanded"] += 1
        ch_res = {}
        fide_ok = True
        mg_ok = True
        for m, q in children:
            sub = cover(q, depth + 1, d, move_hist + [m])
            ch_res[m.uci()] = sub
            if sub["status"] in ("OPEN", "PREMATURE_TERMINAL"):
                fide_ok = False
                if not sub.get("has_mg_witness", False) and not sub.get("mg_closed", False):
                    mg_ok = False
            elif sub["status"] == "expanded_partial":
                fide_ok = False
                if not sub.get("mg_closed", False):
                    mg_ok = False

        res = {
            "status": "closed_tree" if fide_ok else "expanded_partial",
            "depth": depth,
            "mg_closed": (d < 999) or mg_ok,
            "children": ch_res,
        }
        if best_w is not None:
            res["node_witness"] = best_w
        return res

    tree = cover(root, 0, 999, [])
    fide_closed = tree["status"] in ("closed_tree", "joined_witness", "joined_parent", "forced_right_loss")
    mg_closed = tree.get("mg_closed", False) or fide_closed
    return idx, needed_s, fide_closed, mg_closed, tree, dict(stats)


def collect_open(node, out):
    if node.get("status") in ("OPEN", "PREMATURE_TERMINAL"):
        out.append(node)
    elif "children" in node:
        for ch in node["children"].values():
            collect_open(ch, out)


def main():
    t0 = time.time()
    branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
    p4 = json.loads((OUT_DIR / "pass4_witnesses.json").read_text())

    vampires = [(idx, br, p4[str(idx)], 3) for idx, br in enumerate(branches) if not ("1" in p4[str(idx)] and "0" in p4[str(idx)])]
    print(f"Solving all {len(vampires)} Depth-0 vampire branches (v4, max_depth=3) on 12 cores...", flush=True)

    res_map = {}
    f_cnt = m_cnt = 0
    all_open_fide = []
    all_open_mg = []

    with mp.Pool(processes=12, initializer=_init_w) as pool:
        for idx, ns, f_ok, m_ok, tree, st in pool.imap_unordered(_solve_one, vampires, chunksize=1):
            res_map[str(idx)] = {"needed_starter": ns, "fide_closed": f_ok, "mg_closed": m_ok, "tree": tree, "stats": st}
            if f_ok: f_cnt += 1
            if m_ok: m_cnt += 1
            leaves = []
            collect_open(tree, leaves)
            br = branches[idx]
            for lf in leaves:
                all_open_fide.append((idx, br, lf))
                if not lf.get("has_mg_witness", False):
                    all_open_mg.append((idx, br, lf))
            print(f"  row={br['row_idx']:3d} tag={br['tag']} {br['shape']} {br['ply1_move']} {str(br['ply2_move']):4s}  MG={'OK' if m_ok else 'OPEN'}  FIDE={'OK' if f_ok else 'OPEN'}  open={len(leaves):3d}  {time.time()-t0:5.1f}s", flush=True)

    print(f"\n=== 45 VAMPIRES (v4, DEPTH<=3) SUMMARY ({time.time() - t0:.1f}s) ===")
    print(f"  Move-Graph closed: {m_cnt} / {len(vampires)}  (TOTAL ABCD MG = {2114 + m_cnt} / 2159)")
    print(f"  FIDE closed:       {f_cnt} / {len(vampires)}  (TOTAL ABCD FIDE = {2114 + f_cnt} / 2159)")
    print(f"  Total open FIDE leaves: {len(all_open_fide)}, of which MG-open leaves: {len(all_open_mg)}")

    if all_open_fide:
        c_f = Counter((tuple(br["shape"]), br["tag"], br["ply1_move"], br["ply2_move"], tuple(lf["moves"]), lf.get("has_mg_witness")) for _, br, lf in all_open_fide)
        print("\nALL remaining FIDE-open leaves:")
        for k, v in c_f.most_common(50):
            print(f"  {v:3d}x {k}")

    with open(OUT_DIR / "vampires_v4_results.json", "w") as f:
        json.dump(res_map, f)


if __name__ == "__main__":
    main()
