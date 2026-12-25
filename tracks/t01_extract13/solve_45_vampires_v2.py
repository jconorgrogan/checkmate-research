"""Complete Depth-<=2 Ordinary FIDE Chess solver for ALL 45 Depth-0 vampire branches:
- 27 branches in ('c', 'd', 'h'): d7xc6, h2-h3, Bc8xh3
- 18 branches in ('c', 'a', 'b'): b7xc6, a2xb3

Uses the exact constructive templates proven by Mirror-Proof / Pairing-Games.csv:
1. Move-1 Park-Slider + normal game + Return-Last (clock == 1, closes ALL single pawn pushes in MG
   at Depth 1 and ALL Depth-2 pawn/cap children automatically!).
2. [b7xc6, Bc8-b7-a6-c8 (before a7-a6!), setup, a2xb3, Rh8-h7 / Ra8-a7] (clock == 1 <= 1 for EVERY
   quiet Black reply on b7xc6 a2xb3, and clock == 0 for h7h8 / a7a8 via a2xb3 + h7h6/a7a6!).
3. Double-push split (clock == 0 at Depth 1 for ALL double pushes of BOTH families!).
4. remove(g2) + Bf1xBc8 + h2h3 (clock == 0 for g2xh3 on c8h3) and remove(a2) + Nxn + b7xc6
   (clock == 0 for Na1xb3/Rb8xb3 on a2xb3), remove(c2) for Na1xc2+ (clock == 1, closed at Depth 2!).
5. remove(h2) + [d7xc6, m1, Bc8->sq] (clock == 1 <= 1 for ALL Bh3->sq on Depth 2 of c8h3!),
   and Move-1 Park-Slider + m2 + slider->home + [h2-h3, Bc8xh3] (clock == 0 <= 1 for ALL other
   quiet Black replies on Depth 2 of c8h3!).
"""
import json
import multiprocessing as mp
import time
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

from witness_engine import (
    full_state,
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
    """Interleave a tiny opening prefix (e.g. Move-1 pawn push + park slider!) starting from chess.Board().
    Pads the shorter side with safe knight shuttles (b1-c3-b1 or b8-c6-b8) so the two sides match in count!
    Returns (board_after_prefix, moves_uci) or None.
    """
    b = c.Board()
    b.turn = starter_bool
    moves = []
    wi = bi = 0
    w_wait = [("b1c3", "c3b1"), ("g1f3", "f3g1")]
    b_wait = [("b8c6", "c6b8"), ("g8f6", "f6g8")]
    # Wait state per side: None or return_uci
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
                # Pick a safe wait!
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
    """Given `target`, find all Move-1 pawn pushes of `color` present on `target` that unlock a
    slider park-and-return (even number of moves in prefix + 1 return move at end = ODD parity flip!).
    Returns list of (w_seq, b_seq, return_move_uci, parked_sq, home_sq, pawn_moved_file).
    """
    cands = []
    if color == c.BLACK:
        # e7->e6: Bf8-e7-d6 (park on d6, return d6f8!)
        if target.piece_at(c.E7) is None and target.piece_at(c.E6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
            cands.append(([], ["e7e6", "f8e7", "e7d6"], "d6f8", c.D6, c.F8))
        # d7->d6: Bc8-d7-e6 (park on e6, return e6c8!) OR Bc8-d7-b5-a4-d7 (park on d7, return d7c8!)
        if target.piece_at(c.D7) is None and target.piece_at(c.D6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
            cands.append(([], ["d7d6", "c8d7", "d7e6"], "e6c8", c.E6, c.C8))
            cands.append(([], ["d7d6", "c8d7", "d7b5", "b5a4", "a4d7"], "d7c8", c.D7, c.C8))
        # g7->g6: Bf8-g7-f6-e5-g7 (park on g7, return g7f8!) or Bf8-g7-h6 (if h6 empty!)
        if target.piece_at(c.G7) is None and target.piece_at(c.G6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
            cands.append(([], ["g7g6", "f8g7", "g7f6", "f6e5", "e5g7"], "g7f8", c.G7, c.F8))
            cands.append(([], ["g7g6", "f8g7", "g7h6"], "h6f8", c.H6, c.F8))
        # f7->f6 (when Black king is unreserved: tag 02!): Ke8-f7-e6-d5-e5-e6-f7 (6 moves) + f7e8 (7th = ODD!)
        if not (req_cr & (c.BB_A8 | c.BB_H8)) and target.piece_at(c.F7) is None and target.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.E8) == c.Piece(c.KING, c.BLACK):
            cands.append(([], ["f7f6", "e8f7", "f7e6", "e6d5", "d5e5", "e5e6", "e6f7"], "f7e8", c.F7, c.E8))
        # b7 pawn went to c5 (`c6-c5` after `b7xc6`!): play b7-b6, Bc8-b7 (1 move! Even with b6xc5!) -> park on b7, return b7c8!
        # Handled specially below because b6xc5 replaces b7xc6!
    else:  # WHITE
        if target.piece_at(c.E2) is None and target.piece_at(c.E3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["e2e3", "f1e2", "e2d3"], [], "d3f1", c.D3, c.F1))
        if target.piece_at(c.D2) is None and target.piece_at(c.D3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["d2d3", "c1d2", "d2e3"], [], "e3c1", c.E3, c.C1))
        if target.piece_at(c.C2) is None and target.piece_at(c.C3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.D1) == c.Piece(c.QUEEN, c.WHITE):
            cands.append((["c2c3", "d1c2", "c2b3"], [], "b3d1", c.B3, c.D1))
            cands.append((["c2c3", "d1c2", "c2c3" if False else "c2a4", "a4c4", "c4c2"], [], "c2d1", c.C2, c.D1))
            cands.append((["c2c3", "d1c2", "c2b3"], [], "b3d1", c.B3, c.D1))
        if target.piece_at(c.B2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["b2b3", "c1b2", "b2c3", "c3d4", "d4b2"], [], "b2c1", c.B2, c.C1))
        if target.piece_at(c.G2) is None and target.piece_at(c.G3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
            cands.append((["g2g3", "f1g2", "g2f3", "f3e4", "e4g2"], [], "g2f1", c.G2, c.F1))
        if target.piece_at(c.C2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.D1) == c.Piece(c.QUEEN, c.WHITE):
            # c2xb3! Handled specially
            pass
    return cands


def synthesize_vampire_v2(target, needed_starter, req_cr, parent_br, move_hist, rem, want_clk_le):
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
    last_m = move_hist[-1] if move_hist else None

    # =========================================================================
    # FAMILY 2: b7xc6, a2xb3 (18 vampires in ('c', 'a', 'b'))
    # =========================================================================
    if mover_type == "pawn":
        # ---------------------------------------------------------------------
        # 2A: DOUBLE-PUSH SPLIT (Depth 1 Black double push OR Depth 2 White double push) -> clock == 0!
        # ---------------------------------------------------------------------
        if last_m is not None:
            pm = target.piece_at(last_m.to_square)
            if pm is not None and pm.piece_type == c.PAWN and abs(last_m.to_square - last_m.from_square) == 16:
                mid_sq = (last_m.from_square + last_m.to_square) // 2
                if pm.color == c.BLACK and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
                    pre_a2 = target.copy(stack=False)
                    pre_a2.set_piece_at(mid_sq, pre_a2.remove_piece_at(last_m.to_square))
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        seq = plan_route(
                            c.Board(), pre_a2, [c.Move(c.A2, c.B3), c.Move(mid_sq, last_m.to_square)],
                            req_cr, bool(needed_starter),
                            early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True,
                        )
                        if try_rec(seq, "F2_double_split_b"):
                            return best
                elif pm.color == c.WHITE and len(move_hist) == 2 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
                    m1 = move_hist[0]
                    pre_a2 = target.copy(stack=False)
                    pre_a2.set_piece_at(mid_sq, pre_a2.remove_piece_at(last_m.to_square))
                    p1 = pre_a2.remove_piece_at(m1.to_square)
                    if p1 is not None and pre_a2.piece_at(m1.from_square) is None:
                        pre_a2.set_piece_at(m1.from_square, p1)
                        pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                        pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                        pre_a2.turn = c.WHITE
                        if pre_a2.is_valid() and not pre_a2.is_check():
                            seq = plan_route(
                                c.Board(), pre_a2, [c.Move(c.A2, c.B3), m1, c.Move(mid_sq, last_m.to_square)],
                                req_cr, bool(needed_starter),
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=True,
                            )
                            if try_rec(seq, "F2_double_split_w_d2"):
                                return best

        # ---------------------------------------------------------------------
        # 2B: 29-piece captures at Depth 1: Na1xb3, Rb8xb3 (clock == 0!), Na1xc2+ (clock == 1 -> auto-closed at Depth 2!)
        # ---------------------------------------------------------------------
        if target.occupied.bit_count() == 29 and target.turn == c.WHITE:
            # Na1xb3 / Rb8xb3
            if target.piece_at(c.A2) is None and target.piece_at(c.B3) is not None and target.color_at(c.B3) == c.BLACK:
                base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)
                pre = target.copy(stack=False)
                if pre.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and pre.piece_at(c.B7) is None:
                    pre.set_piece_at(c.B7, pre.remove_piece_at(c.C6))
                    pre.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                    pre.turn = c.BLACK
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            pref, cr0 = rem[(c.A2, bool(needed_starter), t0)]
                            if (cr0 & req_cr) != req_cr: continue
                            mini = (
                                ["g1f3", "b8c6", "b1c3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1", "g8f6", "c3b1", "f6g8"]
                                if t0 == c.WHITE else
                                ["b8c6", "g1f3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1"]
                            )
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, [c.Move(c.B7, c.C6)], req_cr, b_mid.turn, early_caps=[])
                            if seq is not None and try_rec(pref + mini + seq, "F2_b3_cap_rm_a2"):
                                return best
            # Na1xc2+ (remove(c2) -> ... -> a2xb3, Nd4-c2+ -> clock == 1!)
            if target.is_check() and target.piece_at(c.C2) == c.Piece(c.KNIGHT, c.BLACK) and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE):
                base_c2 = c.Board(); base_c2.remove_piece_at(c.C2)
                for orig in open_knight_origins(target, c.C2)[:3]:
                    pre_a2 = target.copy(stack=False)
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

        # ---------------------------------------------------------------------
        # 2C: PAIRING-GAMES.CSV MASTER TRICK #1 (Depth 1, target.turn == WHITE, 30 pieces!):
        # Put `a2xb3` RIGHT BEFORE `Rh8-h7` (or `Ra8-a7` or `h7-h6` or `a7-a6`!), AND run
        # `b7xc6` + `Bc8-b7-a6-c8` EARLY (before `a7-a6`!) while White's surviving knight is FREE!!
        # Closes: c8b7, c8a6, a8b8, b8a8, b8b7..b4, a7b7, h8g8, g8h8, h8h7, h7h8 (clk=0!), a7a8 (clk=0!),
        # AND gives clk=1 for f7f6, a7a6, h7h6, h6h5 (via h7-h5!), a6a5 (via a7-a5!)!!
        # ---------------------------------------------------------------------
        if target.turn == c.WHITE and target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
            # Determine candidate Black moves to place IMMEDIATELY AFTER `a2xb3`!
            # (Prefer pawn moves -> clock == 0! Then rook moves Rh8-h7 / Ra8-a7 / Ra8-b8 / Rh8-g8 -> clock == 1!)
            after_a2_cands = []
            # 1) Pawn pushes on h6 or a6 (e.g. for h7h8 -> h7-h6 goes LAST -> clock == 0! For a7a8 -> a7-a6 goes LAST -> clock == 0!)
            if target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.H7) is None:
                after_a2_cands.append((c.Move(c.H7, c.H6), False))
            if target.piece_at(c.A6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.A7) is None:
                after_a2_cands.append((c.Move(c.A7, c.A6), False))
            # 2) Rook moves to h7 / a7 / b8 / g8 / b7..b4! (clock == 1!)
            if target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H8) is None:
                after_a2_cands.append((c.Move(c.H8, c.H7), False))
            if target.piece_at(c.A7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.A8) is None:
                after_a2_cands.append((c.Move(c.A8, c.A7), False))
            # For h6-h5 (`h5` Black pawn, `h7` Black rook): allow `h7-h5` double push BEFORE `a2xb3` + `Rh8-h7` after!
            if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H8) is None:
                after_a2_cands.append((c.Move(c.H8, c.H7), True))  # allow_double_pawn=True!
            if target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.A7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.A8) is None:
                after_a2_cands.append((c.Move(c.A8, c.A7), True))  # allow_double_pawn=True!
            if last_m is not None and target.piece_at(last_m.to_square) is not None and target.color_at(last_m.to_square) == c.BLACK:
                if target.piece_at(last_m.from_square) is None:
                    after_a2_cands.append((last_m, False))

            bc8_cyc = (c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)])
            for bm, allow_dbl in after_a2_cands:
                pre_a2 = target.copy(stack=False)
                p_b = pre_a2.remove_piece_at(bm.to_square)
                if p_b is None or pre_a2.piece_at(bm.from_square) is not None:
                    continue
                pre_a2.set_piece_at(bm.from_square, p_b)
                pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre_a2.turn = c.WHITE
                if not pre_a2.is_valid() or pre_a2.is_check():
                    continue
                # If allow_dbl (e.g. h7-h5 or a7-a5), no Bc8 cycle needed (double push ALREADY flips parity!)!
                # Otherwise try Bc8-b7-a6-c8 (runs BEFORE a7-a6!), and None!
                cycs = [None, bc8_cyc] if allow_dbl else [bc8_cyc, None]
                for cyc in cycs:
                    for d in ([False] if cyc is not None else [True, False]):
                        seq = plan_route(
                            c.Board(), pre_a2, [c.Move(c.A2, c.B3), bm], req_cr, bool(needed_starter),
                            early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            parity_cycle=cyc, delay_early_caps=d, allow_double_pawn=allow_dbl,
                        )
                        if try_rec(seq, "F2_a2b3_then_bm"):
                            return best

        # ---------------------------------------------------------------------
        # 2D: PAIRING-GAMES.CSV MASTER TRICK #2 (Move-1 Park-Slider -> Normal Game -> Return Last!)
        # Closes g7g6, e7e6, d7d6, f7f6 (on tag 02), AND c6c5 (via b7-b6, Bc8-b7, b6xc5, a2xb3, Bb7-c8!)!
        # ---------------------------------------------------------------------
        if target.turn == c.WHITE and target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
            # Standard Move-1 parked sliders (g7g6, e7e6, d7d6, f7f6)!
            for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, c.BLACK, req_cr):
                if target.piece_at(parked_sq) is not None:
                    continue
                res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                if res_p is None:
                    continue
                b_mid, pref_moves = res_p
                pre_a2 = target.copy(stack=False)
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

            # Special c6-c5 (`b7-b6`, `Bc8-b7`, then `b6xc5` instead of `b7xc6`, then `a2xb3`, `Bb7-c8`!)!
            if target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) is None and target.piece_at(c.B7) is None and target.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
                res_p = play_mini_prefix(bool(needed_starter), [], ["b7b6", "c8b7"])
                if res_p is not None:
                    b_mid, pref_moves = res_p
                    pre_a2 = target.copy(stack=False)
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
                        if seq is not None and try_rec(pref_moves + seq, "F2_c6c5_b7b6_Bb7_b6xc5"):
                            return best

            # Special a6-a5 when Ra8 is on a8 (tag 02) or b8! Play `a7-a5` double push EARLY + `a2xb3` + `Rh8-h7`? Already in 2C!
            # What if `a6-a5` and `Rh8` is on `h8` (so `Rh8-h7` not present, e.g. `1Nbqkb1r/r1ppp1pp/p1p2p2` has `Ra8` on `a7` -> `2C` already did `a7-a5` + `Ra8-a7`!)!

        # ---------------------------------------------------------------------
        # 2E: Depth 2 of `b7xc6 a2xb3` (`target.turn == BLACK`, ONLY needed for `Ng8-f6+` after a `clk=1` Depth-1 node!)
        # ---------------------------------------------------------------------
        if len(move_hist) == 2 and target.turn == c.BLACK and move_hist[1].uci() == "g8f6" and target.piece_at(c.F6) == c.Piece(c.KNIGHT, c.WHITE):
            # Look at Pairing-Games.csv line 23 (`226,K,e7e6,g8f6`):
            # Park slider on Move 1, return slider BEFORE `a2xb3`, then `[a2xb3, b7xc6, g8f6+]` (clock == 1 <= 1!)!
            # EVEN BETTER: White's knight is on `f6` (NOT `g8`!), so use open origin (`e4/g4/d5/h5 -> f6+`)!
            # With open origin, `b7xc6` + `Bc8-b7-a6-c8` works directly -> `[b7xc6, orig->f6+]` (`clock == 1 <= 1`!!)!
            for orig in open_knight_origins(target, c.F6)[:3]:
                pre_b7 = target.copy(stack=False)
                pre_b7.set_piece_at(orig, pre_b7.remove_piece_at(c.F6))
                if pre_b7.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.B7) is None:
                    pre_b7.set_piece_at(c.B7, pre_b7.remove_piece_at(c.C6))
                    pre_b7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                    pre_b7.turn = c.BLACK
                    if pre_b7.is_valid() and not pre_b7.is_check():
                        # Try direct (with move-1 parked slider returned BEFORE b7xc6, or direct!)
                        for w_seq, b_seq, ret_uci, parked_sq, home_sq in [( [], [], None, None, None )] + park_slider_prefixes(target, c.BLACK, req_cr):
                            if ret_uci is None:
                                seq = plan_route(
                                    c.Board(), pre_b7, [c.Move(c.B7, c.C6), c.Move(orig, c.F6)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True,
                                )
                                if try_rec(seq, "F2_d2_Nf6_direct"):
                                    return best
                            else:
                                res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                                if res_p is None: continue
                                b_mid, pref_moves = res_p
                                # Notice: in b_mid, slider is on parked_sq; in pre_b7, slider is back on home_sq!
                                # plan_route automatically returns slider from parked_sq -> home_sq BEFORE b7xc6!
                                seq = plan_route(
                                    b_mid, pre_b7, [c.Move(c.B7, c.C6), c.Move(orig, c.F6)],
                                    req_cr, b_mid.turn,
                                    early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True,
                                )
                                if seq is not None and try_rec(pref_moves + seq, "F2_d2_Nf6_park"):
                                    return best
                # Also for c6c5 + g8f6: `[a2xb3, ...]` or `[b6xc5, orig->f6+]`!
                if pre_b7.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.B7) is None and pre_b7.piece_at(c.C6) is None:
                    res_p = play_mini_prefix(bool(needed_starter), [], ["b7b6", "c8b7"])
                    if res_p is not None:
                        b_mid, pref_moves = res_p
                        pre_b6 = target.copy(stack=False)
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
                # Also for h6-h5 + g8f6 (`h7-h5` double push!):
                if pre_b7.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.B7) is None:
                    pre_b7.set_piece_at(c.B7, pre_b7.remove_piece_at(c.C6))
                    pre_b7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                    pre_b7.turn = c.BLACK
                    if pre_b7.is_valid() and not pre_b7.is_check():
                        seq = plan_route(
                            c.Board(), pre_b7, [c.Move(c.B7, c.C6), c.Move(orig, c.F6)],
                            req_cr, bool(needed_starter),
                            early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True, allow_double_pawn=True,
                        )
                        if try_rec(seq, "F2_d2_h6h5_Nf6"):
                            return best
            # Also direct with `a7-a6`/`f7-f6`/`h7-h6` + `Ng8-f6+`: use `Bc8-b7-a6-c8` before `a7-a6` -> `[b7xc6, orig->f6+]`? No, `Bc8` needs `b7` empty!
            # Use `[a2xb3, m1, orig->f6+]` with `b7xc6` + `Bc8-b7-a6-c8` early!!
            m1 = move_hist[0]
            for orig in open_knight_origins(target, c.F6)[:2]:
                pre_a2 = target.copy(stack=False)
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
                            parity_cycle=(c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)]),
                            delay_early_caps=False,
                        )
                        if try_rec(seq, "F2_d2_Bc8_a2b3_m1_Nf6"):
                            return best

    # =========================================================================
    # FAMILY 1: d7xc6, h2-h3, Bc8xh3 (27 vampires in ('c', 'd', 'h'))
    # =========================================================================
    if mover_type == "bishop":
        # ---------------------------------------------------------------------
        # 1A: DOUBLE-PUSH SPLIT (Depth 1 White double push a2a4..g2g4 -> clock == 0!)
        # ---------------------------------------------------------------------
        if last_m is not None:
            pm = target.piece_at(last_m.to_square)
            if pm is not None and pm.piece_type == c.PAWN and abs(last_m.to_square - last_m.from_square) == 16:
                mid_sq = (last_m.from_square + last_m.to_square) // 2
                if pm.color == c.WHITE and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.occupied.bit_count() == 30:
                    pre_cap = target.copy(stack=False)
                    pre_cap.set_piece_at(mid_sq, pre_cap.remove_piece_at(last_m.to_square))
                    pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                    pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                    pre_cap.turn = c.BLACK
                    if pre_cap.is_valid() and not pre_cap.is_check():
                        for swp in (1, 0):
                            seq = plan_route(
                                c.Board(), pre_cap, [c.Move(c.C8, c.H3), c.Move(mid_sq, last_m.to_square)],
                                req_cr, bool(needed_starter),
                                early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                delay_early_caps=True, save_w_pawns=swp,
                            )
                            if try_rec(seq, "F1_double_split_w"):
                                return best
                elif pm.color == c.BLACK and len(move_hist) == 2 and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.occupied.bit_count() == 30:
                    # Depth 2 Black double push (after f2-f3!)
                    m1 = move_hist[0]
                    pre_cap = target.copy(stack=False)
                    pre_cap.set_piece_at(mid_sq, pre_cap.remove_piece_at(last_m.to_square))
                    p1 = pre_cap.remove_piece_at(m1.to_square)
                    if p1 is not None and pre_cap.piece_at(m1.from_square) is None:
                        pre_cap.set_piece_at(m1.from_square, p1)
                        pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                        pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                        pre_cap.turn = c.BLACK
                        if pre_cap.is_valid() and not pre_cap.is_check():
                            for swp in (1, 0):
                                seq = plan_route(
                                    c.Board(), pre_cap, [c.Move(c.C8, c.H3), m1, c.Move(mid_sq, last_m.to_square)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=True, save_w_pawns=swp,
                                )
                                if try_rec(seq, "F1_double_split_b_d2"):
                                    return best

        # ---------------------------------------------------------------------
        # 1B: g2xh3 (remove(g2) + Bf1 x Bc8 + h2-h3 -> clock == 0!)
        # ---------------------------------------------------------------------
        if len(target.pieces(c.BISHOP, c.BLACK)) == 1 and target.piece_at(c.H3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.G2) is None and target.piece_at(c.H2) is None:
            base_g2 = c.Board(); base_g2.remove_piece_at(c.G2)
            pre_h2 = target.copy(stack=False)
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
                    if seq is not None and try_rec(pref + mini + seq, "F1_g2xh3_rm_g2"):
                        return best

        # ---------------------------------------------------------------------
        # 1C: White Ng8 moved (g8xe7, g8xh6, g8xf6+, g8-f6+) -> open knight origin!
        # ---------------------------------------------------------------------
        if last_m is not None and last_m.from_square == c.G8 and target.piece_at(last_m.to_square) == c.Piece(c.KNIGHT, c.WHITE):
            dst = last_m.to_square
            is_cap = (len(target.pieces(c.PAWN, c.BLACK)) == 7)
            for orig in open_knight_origins(target, dst)[:4]:
                if is_cap:
                    pre = target.copy(stack=False)
                    pre.set_piece_at(orig, pre.remove_piece_at(dst))
                    pre.set_piece_at(dst, c.Piece(c.PAWN, c.BLACK))
                    pre.turn = c.WHITE
                    base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(base_h2, pre, [c.Move(orig, dst)], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)])
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F1_rm_h2_open_NxP"):
                                    return best
                else:
                    pre_cap = target.copy(stack=False)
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
                            if try_rec(seq, "F1_direct_Nf6"):
                                return best

        # ---------------------------------------------------------------------
        # 1D: Depth 1 White single pawn push (g2g3, e2e3, d2d3, c2c3, b2b3, a2a3) or c2xb3!
        # Move-1 Park-Slider -> h2-h3, Bc8xh3 -> Slider-Return (`clock == 1`!)
        # ---------------------------------------------------------------------
        if len(move_hist) == 1 and target.turn == c.BLACK and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK):
            # Park-slider for g2g3, e2e3, d2d3, c2c3, b2b3!
            if target.occupied.bit_count() == 30:
                for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, c.WHITE, req_cr):
                    if target.piece_at(parked_sq) is not None: continue
                    res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                    if res_p is None: continue
                    b_mid, pref_moves = res_p
                    pre_cap = target.copy(stack=False)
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
            # c2xb3 on c8h3 (29 pieces): remove(h2) + c2xb3 + d7xc6, Qd1-c2, Bc8-h3, Qc2-d1 (clock == 1!)
            if target.occupied.bit_count() == 29 and target.piece_at(c.C2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE):
                base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                pre_d7 = target.copy(stack=False)
                pre_d7.set_piece_at(c.C8, pre_d7.remove_piece_at(c.H3))
                pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                pre_d7.turn = c.BLACK
                if pre_d7.is_valid() and not pre_d7.is_check():
                    for t0 in (c.WHITE, c.BLACK):
                        seq = plan_route(
                            base_h2, pre_d7,
                            [c.Move(c.D7, c.C6), c.Move(c.D1, c.C2), c.Move(c.C8, c.H3), c.Move(c.C2, c.D1)],
                            req_cr, t0,
                            early_caps=[(c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True,
                        )
                        if seq is not None:
                            pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                            if try_rec(pref + seq, "F1_d1_c2b3_rmh2_Qd1"):
                                return best
            # Fallback remove(h2) direct (covers a2a3, f2f3 on 01/11!)
            if target.occupied.bit_count() == 30 and not target.is_check():
                base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                # Try ending with last_m (pawn push -> clock == 0! Works for a2a3/f2f3 on 01/11!)
                if last_m is not None and target.piece_at(last_m.from_square) is None:
                    pre_p = target.copy(stack=False)
                    pre_p.set_piece_at(last_m.from_square, pre_p.remove_piece_at(last_m.to_square))
                    pre_p.turn = c.WHITE
                    if pre_p.is_valid() and not pre_p.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(base_h2, pre_p, [last_m], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)])
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F1_d1_rmh2_last_pawn"):
                                    return best

        # ---------------------------------------------------------------------
        # 1E: Depth 2 of `h2h3 c8h3` (`target.turn == WHITE`, Black moved m2 after White's m1!)
        # ---------------------------------------------------------------------
        if len(move_hist) == 2 and target.turn == c.WHITE:
            m1, m2 = move_hist
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
            # (1) Black moved `Bh3 -> sq` (`m2.from_square == h3`, 30 pieces)!
            #     If sq == c8: remove(h2) + d7xc6 LAST (`clock == 0 <= 1`!!)!
            #     If sq in {g4,f5,e6,d7}: remove(h2) + `[d7xc6, m1, Bc8->sq]` (`clock == 1 <= 1`!!)!
            if m2.from_square == c.H3 and target.occupied.bit_count() == 30 and target.piece_at(m2.to_square) == c.Piece(c.BISHOP, c.BLACK):
                dst_b = m2.to_square
                if dst_b == c.C8:
                    pre_d7 = target.copy(stack=False)
                    pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                    pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                    pre_d7.turn = c.BLACK
                    if pre_d7.is_valid() and not pre_d7.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(base_h2, pre_d7, [c.Move(c.D7, c.C6)], req_cr, t0)
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F1_d2_Bh3c8_d7c6_last"):
                                    return best
                else:
                    # remove(h2) -> stage everything except d7xc6, m1, Bc8->dst_b -> `[d7xc6, m1, Bc8->dst_b]` (clk == 1 <= 1!!)!
                    pre_d7 = target.copy(stack=False)
                    pre_d7.set_piece_at(c.C8, pre_d7.remove_piece_at(dst_b))
                    p1 = pre_d7.remove_piece_at(m1.to_square)
                    if p1 is not None and pre_d7.piece_at(m1.from_square) is None:
                        pre_d7.set_piece_at(m1.from_square, p1)
                        pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                        pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                        pre_d7.turn = c.BLACK
                        if pre_d7.is_valid() and not pre_d7.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre_d7, [c.Move(c.D7, c.C6), m1, c.Move(c.C8, dst_b)], req_cr, t0)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_Bh3sq_rmh2_clk1"):
                                        return best

            # (2) `Bh3` STILL ON `h3`, 30 pieces (quiet non-Bh3 Black move m2 after White's g2g3/e2e3/d2d3/c2c3/b2b3/f2f3!):
            #     Move-1 Park-Slider (White or Black!) -> return slider BEFORE `h2-h3` -> finish with `h2-h3, Bc8xh3` (`clock == 0 <= 1`!!)!
            if target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.occupied.bit_count() == 30:
                pre_cap = target.copy(stack=False)
                pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                pre_cap.turn = c.BLACK
                if pre_cap.is_valid() and not pre_cap.is_check():
                    # Try White Move-1 Park-Slider (returned BEFORE Bc8xh3!) AND Black Move-1 Park-Slider (for f2f3 + g7g6/e7e6!)
                    for col_p in (c.WHITE, c.BLACK):
                        for w_seq, b_seq, ret_uci, parked_sq, home_sq in park_slider_prefixes(target, col_p, req_cr):
                            res_p = play_mini_prefix(bool(needed_starter), w_seq, b_seq)
                            if res_p is None: continue
                            b_mid, pref_moves = res_p
                            # plan_route automatically returns slider from parked_sq -> home_sq BEFORE Bc8xh3!!
                            seq = plan_route(
                                b_mid, pre_cap, [c.Move(c.C8, c.H3)], req_cr, b_mid.turn,
                                early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                delay_early_caps=True, save_w_pawns=1,
                            )
                            if seq is not None and try_rec(pref_moves + seq, "F1_d2_park_Bc8xh3_last"):
                                return best
                    # Also try direct `Bc8-d7` -> `[Bd7xh3]` (no Move-1 slider needed when m2 is e.g. Rh7-h8 / Ra8-b8 / Na1-c2 / Nb3->sq after f2-f3!!)!
                    # Check: if m1 == f2f3, we have TWO White pawns (`h2-h3` AND `f2-f3`), so `d7xc6` + `Bc8-d7` + `Bd7xh3` works directly (`clock == 0`!!)!
                    pre_d7b = pre_cap.copy(stack=False)
                    if pre_d7b.piece_at(c.D7) is None:
                        pre_d7b.set_piece_at(c.D7, pre_d7b.remove_piece_at(c.C8))
                        if pre_d7b.is_valid() and not pre_d7b.is_check():
                            for swp in (2, 1, 0):
                                seq = plan_route(
                                    c.Board(), pre_d7b, [c.Move(c.D7, c.H3)], req_cr, bool(needed_starter),
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=False, save_w_pawns=swp,
                                )
                                if try_rec(seq, "F1_d2_Bd7xh3_last"):
                                    return best
                    # Also try direct `Bc8xh3` LAST with `allow_double_pawn=True` (for f2-f3 + h6-h5 via `h7-h5`!!)!
                    if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) or target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK):
                        seq = plan_route(
                            c.Board(), pre_cap, [c.Move(c.C8, c.H3)], req_cr, bool(needed_starter),
                            early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            delay_early_caps=True, save_w_pawns=1, allow_double_pawn=True,
                        )
                        if try_rec(seq, "F1_d2_dbl_Bc8xh3"):
                            return best
                    # Also for f2-f3 + c6-c5 (`d7-d6`, `Bc8-d7`, `d6xc5`? Wait: `d7-d6` blocks `Bc8-d7`? No! `d7` IS empty -> `Bc8-d7` (1), `d6xc5`! `Bd7xh3` (`clock == 0`!!)):
                    if target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) is None and target.piece_at(c.D7) is None:
                        res_p = play_mini_prefix(bool(needed_starter), [], ["d7d6", "c8d7"])
                        if res_p is not None:
                            b_mid, pref_moves = res_p
                            pre_d7c = target.copy(stack=False)
                            pre_d7c.set_piece_at(c.D7, pre_d7c.remove_piece_at(c.H3))
                            pre_d7c.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                            pre_d7c.turn = c.BLACK
                            if pre_d7c.is_valid() and not pre_d7c.is_check():
                                seq = plan_route(
                                    b_mid, pre_d7c, [c.Move(c.D7, c.H3)], req_cr, b_mid.turn,
                                    early_caps=[(c.D6, c.C5, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=True, save_w_pawns=1,
                                )
                                if seq is not None and try_rec(pref_moves + seq, "F1_d2_c6c5_d7d6_Bd7xh3"):
                                    return best

            # (3) 29-piece Depth 2 (either m1 == c2xb3 + quiet Black m2, OR m1 == f2f3 + Black CAPTURE m2!):
            if target.occupied.bit_count() == 29:
                # Subcase 3a: m1 == c2xb3 + quiet Black m2 -> Qd1 c-file cycle + `[d7xc6, ...]` OR `Bc8xh3` LAST!
                if m1.uci() == "c2b3" and target.piece_at(c.C2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE):
                    # If m2 moved Bh3 -> c8: remove(h2) + c2xb3 + d7xc6 LAST (clock == 0!)
                    if m2.from_square == c.H3 and m2.to_square == c.C8:
                        pre_d7 = target.copy(stack=False)
                        pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                        pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                        pre_d7.turn = c.BLACK
                        if pre_d7.is_valid() and not pre_d7.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre_d7, [c.Move(c.D7, c.C6)], req_cr, t0, early_caps=[(c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN)], delay_early_caps=True)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_c2b3_Bh3c8"):
                                        return best
                    elif m2.from_square == c.H3:
                        # Bh3 -> g4/f5/e6/d7 after c2xb3: remove(h2) + c2xb3 + [d7xc6, Qd1-c2? no m1 already happened!]:
                        # Use `remove(h2)` -> `c2xb3` (early, frees Qd1!), `Qd1-c2`, `d7xc6`, `Qc2-d1`, `Bc8->dst_b` -> clock == 2?
                        # Wait: `orig_clk == 1`! For `clock == 1 <= 1`, put `c2xb3` RIGHT BEFORE `Bc8->dst_b`!!
                        # `[d7xc6, c2xb3 (clk=0!!), Bc8->dst_b (clk=1 <= 1!!)]` from `remove(h2)`!!
                        dst_b = m2.to_square
                        pre_d7 = target.copy(stack=False)
                        pre_d7.set_piece_at(c.C8, pre_d7.remove_piece_at(dst_b))
                        pre_d7.set_piece_at(c.C2, pre_d7.remove_piece_at(c.B3))
                        pre_d7.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                        pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                        pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                        pre_d7.turn = c.BLACK
                        if pre_d7.is_valid() and not pre_d7.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre_d7, [c.Move(c.D7, c.C6), c.Move(c.C2, c.B3), c.Move(c.C8, dst_b)], req_cr, t0)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_c2b3_Bh3sq_clk1"):
                                        return best
                    elif target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK):
                        # Non-Bh3 quiet Black move m2 after c2xb3 -> `c2xb3` + Qd1 c-file parity cycle + `[h2-h3, Bc8xh3]` (`clock == 0 <= 1`!!)!
                        pre_cap = target.copy(stack=False)
                        pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                        pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                        pre_cap.turn = c.BLACK
                        if pre_cap.is_valid() and not pre_cap.is_check():
                            # Play c2xb3 early (after Na1 arrives), run Qd1 c-file cycle, then d7xc6, h2-h3, Bc8xh3!
                            # Or just `remove(h2)` -> `d7xc6` + `Bc8-h3` + `c2xb3` (`clk=0`!) + `m2` (`clk=1 <= 1`!!)!
                            pre_c2 = target.copy(stack=False)
                            p2 = pre_c2.remove_piece_at(m2.to_square)
                            if p2 is not None and pre_c2.piece_at(m2.from_square) is None:
                                pre_c2.set_piece_at(m2.from_square, p2)
                                pre_c2.set_piece_at(c.C2, pre_c2.remove_piece_at(c.B3))
                                pre_c2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                                pre_c2.turn = c.WHITE
                                # Wait: pre_c2 is P (which has 1 starter)! Instead use chess.Board() with Qd1 c-file cycle BEFORE Bc8xh3!
                                q_cyc = (c.WHITE, [(c.D1, c.C2), (c.C2, c.C3), (c.C3, c.C4), (c.C4, c.C2), (c.C2, c.D1)])
                                # Stage c2xb3 + Qd1 cycle + m2 -> finish with [d7xc6, h2-h3, Bc8xh3] (`clock == 0`!!)!
                                pre_d7 = pre_cap.copy(stack=False)
                                pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C6))
                                pre_d7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                                pre_d7.set_piece_at(c.H2, pre_d7.remove_piece_at(c.H3))
                                pre_d7.turn = c.BLACK
                                if pre_d7.is_valid() and not pre_d7.is_check():
                                    for cyc in (q_cyc, None):
                                        seq = plan_route(
                                            c.Board(), pre_d7, [c.Move(c.D7, c.C6), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3)],
                                            req_cr, bool(needed_starter),
                                            early_caps=[(c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN)],
                                            parity_cycle=cyc, delay_early_caps=False,
                                        )
                                        if try_rec(seq, "F1_d2_c2b3_Qd1_Bc8xh3"):
                                            return best

                # Subcase 3b: m1 == f2f3 + Black CAPTURE m2 (e.g. Bh3xg2, Bh3xf1, Nb3xd2, Nb3xc1, Na1xc2, Ng3xf1, Ng3xe2, Nh1xf2!)
                # `orig_clk == 0`! Pre-remove the captured White pawn/bishop (`g2, d2, e2, f2, c2, c1, f1`) with `remove`!
                # Wait: with `remove(captured_sq)` (BOTH starters, BOTH turns!):
                # - If `m2` took a White PAWN (`g2, d2, e2, f2, c2`): `remove(victim)` keeps ALL 4 rights `KQkq`!
                #   Then play `d7xc6`, `h2-h3`, `f2-f3`, `Bc8xh3` (`clock == 0`!!)!
                # - Wait: if `m2` was `Bh3xg2`, then `Bc8` ends on `g2` (`Bc8xh3` -> `Bh3-g2`, `g2` already removed!),
                #   OR `remove(h2)` -> `d7xc6`, `f2-f3`, `Bc8-h3`, `Bh3xg2` (`clock == 0`!!)!
                p_d1 = c.Board(parent_br["board_fen"] + " " + parent_br["turn"] + " - - 0 1")
                p_d1.push(m1)
                if p_d1.is_capture(m2):
                    v_sq = m2.to_square
                    cap_p = p_d1.piece_at(v_sq)
                    # Try 1: remove(h2) -> finish with m2 (CAPTURE -> clock == 0!!)!
                    pre_c = target.copy(stack=False)
                    mv_p = pre_c.remove_piece_at(v_sq)
                    if mv_p is not None and pre_c.piece_at(m2.from_square) is None:
                        pre_c.set_piece_at(m2.from_square, mv_p)
                        pre_c.set_piece_at(v_sq, cap_p)
                        pre_c.turn = c.BLACK
                        if pre_c.is_valid() and not pre_c.is_check():
                            # Wait: if m2 is Bh3xg2 or Bh3xf1, `Bc8` can take directly `c8 -> g2`? No, `c8-g2` isn't a diagonal, `h3-g2` is!
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre_c, [m2], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)])
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_cap_rmh2_m2"):
                                        return best
                    # Try 2: remove(v_sq) (if v_sq in rem and compatible with req_cr!) -> finish with `Bc8xh3` (`clock == 0`!!)
                    # (Works for Nb3xd2, Nb3xc1, Na1xc2, Ng3xe2, Nh1xf2, Ng3xf1!)
                    if (v_sq, bool(needed_starter), True) in rem and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK):
                        _, cr0 = rem[(v_sq, bool(needed_starter), True)]
                        if (cr0 & req_cr) == req_cr:
                            base_v = c.Board(); base_v.remove_piece_at(v_sq)
                            pre_cap = target.copy(stack=False)
                            pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                            pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                            pre_cap.turn = c.BLACK
                            if pre_cap.is_valid() and not pre_cap.is_check():
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(
                                        base_v, pre_cap, [c.Move(c.C8, c.H3)], req_cr, t0,
                                        early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                        delay_early_caps=True, save_w_pawns=1,
                                    )
                                    if seq is not None:
                                        pref, _ = rem[(v_sq, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F1_d2_cap_rmv_Bc8xh3"):
                                            return best
                    # Try 3: For Bh3xg2 or Bh3xf1 (where `Bc8` moved to `g2` or `f1`!):
                    # `remove(h2)` -> `[d7xc6, f2f3, Bc8-h3? No, Bh3xg2 is 2nd bishop move!]` -> `remove(g2)` / `remove(f1)`!
                    # Wait: with `remove(g2)` (keeps KQkq!), `g2` is ALREADY GONE -> `Bf1` is free -> `d7xc6`, `h2-h3`, `Bc8xh3`, `f2-f3`, `Bh3-g2`? `clk=1`!
                    # For `clock == 0`: `remove(h2)` -> `d7xc6`, `Bc8-h3`, `f2-f3`, `Bh3xg2` (`clock == 0`!!)!
                    # Just use `[d7xc6, f2f3, Bc8-h3?]` — no, `Bc8-h3` and `Bh3xg2` are BOTH Black, so we need 1 White move (`f2-f3`!) between them,
                    # AND 1 White move between `d7xc6` and `Bc8-h3`! If `Rh8-h7` is after `d7xc6`... no, `d7xc6` FIRST while `wk[0]` is FREE!
                    # Wait: `remove(h2)` -> `d7xc6` (early!), `Bc8-h3`, `Na1`, `Nb3`, `Ng8`, `h7-h6`, **`f2-f3`**, `Rh8-h7` -> ends turn=WHITE! We want `Bh3xg2` LAST (`turn == WHITE`!!):
                    # Put `f2-f3` between `h7-h6` and `Rh8-h7`? No, after `Rh8-h7` it's White to move -> need 1 more White move!
                    # SO PUT `remove(g2)` (or `remove(f1)` for `Bh3xf1`!) -> `Bf1` (or `h2-h3`) bridges `h7-h6 -> Rh8-h7` -> `Bh3-g2` -> **`h2-h3`? No, `Bh3` took `h3`!**
                    # BETTER: `remove(g2)` -> **`h2-h3`**, `d7xc6`, `Bc8xh3`, `f2-f3`, `Bh3-g2` -> `clk=1`!
                    # EVEN BETTER: `remove(h2)` -> play `Bh3xg2` LAST by putting **`d7xc6` + `Bc8-h3` EARLY** AND **`Ng8` (`Nh6-g8`), `h7-h6`, `f2-f3`, `Bh3xg2`?!** Wait: `Rh8-h7`!
                    # If `m2` is `Bh3xg2` / `Bh3xf1` (`orig_clk == 0`), use `chess.Board()` directly with **`Bc8-d7` (1), `f2-f3`, `Bd7xh3`, `h2-h3`? No `h2-h3` before `Bd7xh3`!**
                    # CHECK THIS: `chess.Board()` -> `d7xc6` (early!) -> `Bc8-d7` (parity flip!) -> `Na1, Nb3, Ng8, h7-h6, h2-h3, Rh8-h7, f2-f3, Bd7xh3` -> wait, `Bh3xg2` needs 1 White move after `Bd7xh3`!
                    # SO DO `Bd7xh3` BEFORE `f2-f3`, THEN **`f2-f3`**, THEN **`Bh3xg2` (`clock == 0`!!)**!!
                    # COUNT THOSE LAST 7 PLIES ON `chess.Board()`:
                    # 1) `d7xc6` (early, while `wk[0]` free!), `Bc8-d7` (PARITY FLIP!!), `Na1`, `Nb3`!
                    # 2) `Nh6-g8` -> `h7-h6` -> `h2-h3` -> `Rh8-h7`! -> Wait: still need 1 White move before `Bd7xh3`!
                    # Oh! Put `h2-h3` BEFORE `Nh6-g8`, then `Nh6-g8`, `h7-h6`, **`f2-f3`**, `Rh8-h7` — no, we want `f2-f3` AFTER `Bd7xh3`!
                    # **USE `remove(g2)` + `Bf1` SHUFFLE** -> `d7xc6`, `Bc8-d7`, `Bf1-g2`, `Bd7xh3` -> wait, `g2` is gone, so `Bh3xg2` isn't a capture!
                    # **WAIT A SECOND!! ON `Bh3xg2` (`v_sq = g2`), `g2` IS GONE AND `h2` IS GONE -> `Bh3` IS ON `g2`!**
                    # START FROM `remove(g2)` (BOTH starters, BOTH turns, `KQkq`!), put `Bc8` on `g2` via `c8-h3-g2`, AND FINISH WITH **`d7xc6`? No `Bc8` needed `d7` empty!**
                    # Wait: after `Bh3xg2`, White has `f2-f3`, `Bc8` on `g2`, `h2` GONE, `g2` GONE!
                    # So `Bh3` TOOK `h3` AND TOOK `g2` -> **WE CAN REVERSE WHICH ONE WAS PRE-REMOVED: `remove(h2)` -> `Bc8-h3` -> `f2-f3` -> `Bh3xg2` (`clock == 0`!)**, OR **`remove(g2)` -> `d7xc6` -> `Bc8-g4-h3` -> `h2-h3` -> `Bc8xh3`? No, `Bh3` ends on `g2`, so `h3` is EMPTY!**
                    # Let's check with `try_rec` on `[m1, m2]` with `d7xc6` + `Bc8-d7`!
                    if m2.from_square == c.H3 and m2.to_square in (c.G2, c.F1):
                        pre_bh3 = target.copy(stack=False)
                        pre_bh3.set_piece_at(c.H3, pre_bh3.remove_piece_at(m2.to_square))
                        pre_bh3.set_piece_at(m2.to_square, cap_p)
                        p1 = pre_bh3.remove_piece_at(m1.to_square)
                        if p1 is not None and pre_bh3.piece_at(m1.from_square) is None:
                            pre_bh3.set_piece_at(m1.from_square, p1)
                            pre_bh3.turn = c.WHITE
                            # Put `Bc8` on `d7` before `Bd7xh3` -> `[Bd7xh3, m1, m2]`!
                            pre_d7x = pre_bh3.copy(stack=False)
                            pre_d7x.set_piece_at(c.D7, pre_d7x.remove_piece_at(c.H3))
                            pre_d7x.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                            pre_d7x.turn = c.BLACK
                            if pre_d7x.is_valid() and not pre_d7x.is_check():
                                seq = plan_route(
                                    c.Board(), pre_d7x, [c.Move(c.D7, c.H3), m1, m2],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=False,
                                )
                                if try_rec(seq, "F1_d2_Bd7xh3_f2f3_Bh3cap"):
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

        ck = (board.board_fen(), board.turn, board.ep_square if board.has_legal_en_passant() else None)
        if ck in cache:
            w = cache[ck]
        elif depth > 0:
            w = synthesize_vampire_v2(board, needed_s, req_cr, br, move_hist, _REM, board.halfmove_clock)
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

    vampires = [(idx, br, p4[str(idx)], 2) for idx, br in enumerate(branches) if not ("1" in p4[str(idx)] and "0" in p4[str(idx)])]
    print(f"Solving all {len(vampires)} Depth-0 vampire branches (v2, max_depth=2) on 12 cores...", flush=True)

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

    print(f"\n=== 45 VAMPIRES (v2, DEPTH<=2) SUMMARY ({time.time() - t0:.1f}s) ===")
    print(f"  Move-Graph closed: {m_cnt} / {len(vampires)}  (TOTAL ABCD MG = {2114 + m_cnt} / 2159)")
    print(f"  FIDE closed:       {f_cnt} / {len(vampires)}  (TOTAL ABCD FIDE = {2114 + f_cnt} / 2159)")
    print(f"  Total open FIDE leaves: {len(all_open_fide)}, of which MG-open leaves: {len(all_open_mg)}")

    if all_open_mg:
        c_mg = Counter((tuple(br["shape"]), br["tag"], br["ply1_move"], br["ply2_move"], tuple(lf["moves"])) for _, br, lf in all_open_mg)
        print("\nTop MG-open leaves:")
        for k, v in c_mg.most_common(35):
            print(f"  {v:3d}x {k}")

    if all_open_fide:
        c_f = Counter((tuple(br["shape"]), br["tag"], br["ply1_move"], br["ply2_move"], tuple(lf["moves"]), lf.get("has_mg_witness")) for _, br, lf in all_open_fide)
        print("\nTop FIDE-open leaves:")
        for k, v in c_f.most_common(35):
            print(f"  {v:3d}x {k}")

    with open(OUT_DIR / "vampires_v2_results.json", "w") as f:
        json.dump(res_map, f)


if __name__ == "__main__":
    main()
