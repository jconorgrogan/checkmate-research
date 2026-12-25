"""Dedicated solver for the final 45 Depth-0 vampire branches:
- 27 branches in ('c', 'd', 'h'): d7xc6, h2-h3, Bc8xh3 (18 distinct placements)
- 18 branches in ('c', 'a', 'b'): b7xc6, a2xb3 (14 distinct placements)

Uses exact continuation tree search (Depth 1..3) with full FIDE clock & repetition tracking,
plus all slider-return, double-push split, pre_a2, remove(h2)/remove(g2)/remove(a2), and
29-piece capture primitives.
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


def find_return_cycles(board, req_cr, mover_color):
    """Return list of (pre_cycle_moves, final_return_move) for odd-length cycles of `mover_color`
    where `pre_cycle_moves` puts a slider/rook on a square 1 step from home (after an EVEN number of moves),
    and `final_return_move` returns it home (making TOTAL moves ODD and leaving clock==1 after a capture)!
    """
    res = []
    if mover_color == c.BLACK:
        # d7 empty -> Bc8: c8->d7->b5->a4->d7 (4) + d7->c8 (5)! Or c8->d7->e6 (2) + e6->c8 (3)!
        if board.piece_at(c.D7) is None and board.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
            if board.piece_at(c.E6) is None:
                res.append(([(c.C8, c.D7), (c.D7, c.E6)], c.Move(c.E6, c.C8)))
            if board.piece_at(c.B5) is None and board.piece_at(c.A4) is None:
                res.append(([(c.C8, c.D7), (c.D7, c.B5), (c.B5, c.A4), (c.A4, c.D7)], c.Move(c.D7, c.C8)))
        # e7 empty -> Bf8: f8->e7->d6 (2) + d6->f8 (3)!
        if board.piece_at(c.E7) is None and board.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
            if board.piece_at(c.D6) is None:
                res.append(([(c.F8, c.E7), (c.E7, c.D6)], c.Move(c.D6, c.F8)))
            if board.piece_at(c.G5) is None and board.piece_at(c.H4) is None:
                res.append(([(c.F8, c.E7), (c.E7, c.G5), (c.G5, c.H4), (c.H4, c.E7)], c.Move(c.E7, c.F8)))
        # g7 empty -> Bf8: f8->g7->h6 (2) + h6->f8 (3), or f8->g7->f6->e5->g7 (4) + g7->f8 (5)!
        if board.piece_at(c.G7) is None and board.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
            if board.piece_at(c.H6) is None:
                res.append(([(c.F8, c.G7), (c.G7, c.H6)], c.Move(c.H6, c.F8)))
            if board.piece_at(c.F6) is None and board.piece_at(c.E5) is None:
                res.append(([(c.F8, c.G7), (c.G7, c.F6), (c.F6, c.E5), (c.E5, c.G7)], c.Move(c.G7, c.F8)))
        # b7 empty -> Bc8: c8->b7->a6 (2) + a6->c8 (3), or c8->b7->c6->d5->b7 (4) + b7->c8 (5)!
        if board.piece_at(c.B7) is None and board.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
            if board.piece_at(c.A6) is None:
                res.append(([(c.C8, c.B7), (c.B7, c.A6)], c.Move(c.A6, c.C8)))
            if board.piece_at(c.C6) is None and board.piece_at(c.D5) is None:
                res.append(([(c.C8, c.B7), (c.B7, c.C6), (c.C6, c.D5), (c.D5, c.B7)], c.Move(c.B7, c.C8)))
        # h6 empty + Rh7 on h7 -> Rh8->h6 (1, replaces Rh8->h7!) + h6->h7 (2 = EVEN vs 1 = ODD!)
        # Handled separately as rook-split!
        # a6 empty + Ra8 on a8 (unreserved!) -> a8->a7->a6 (2) + a6->a8 (3)!
        if not (req_cr & c.BB_A8) and board.piece_at(c.A8) == c.Piece(c.ROOK, c.BLACK) and board.piece_at(c.A7) is None and board.piece_at(c.A6) is None:
            res.append(([(c.A8, c.A7), (c.A7, c.A6)], c.Move(c.A6, c.A8)))
        if not (req_cr & c.BB_H8) and board.piece_at(c.H8) == c.Piece(c.ROOK, c.BLACK) and board.piece_at(c.H7) is None and board.piece_at(c.H6) is None:
            res.append(([(c.H8, c.H7), (c.H7, c.H6)], c.Move(c.H6, c.H8)))
    else:  # WHITE
        if board.piece_at(c.C2) is None and board.piece_at(c.D1) == c.Piece(c.QUEEN, c.WHITE):
            if board.piece_at(c.C3) is None and board.piece_at(c.C4) is None:
                res.append(([(c.D1, c.C2), (c.C2, c.C3), (c.C3, c.C4), (c.C4, c.C2)], c.Move(c.C2, c.D1)))
            if board.piece_at(c.B3) is None and board.piece_at(c.A4) is None:
                res.append(([(c.D1, c.C2), (c.C2, c.B3)], c.Move(c.B3, c.D1)))
        if board.piece_at(c.B2) is None and board.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
            if board.piece_at(c.A3) is None:
                res.append(([(c.C1, c.B2), (c.B2, c.A3)], c.Move(c.A3, c.C1)))
            if board.piece_at(c.C3) is None and board.piece_at(c.D4) is None:
                res.append(([(c.C1, c.B2), (c.B2, c.C3), (c.C3, c.D4), (c.D4, c.B2)], c.Move(c.B2, c.C1)))
        if board.piece_at(c.D2) is None and board.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
            if board.piece_at(c.E3) is None:
                res.append(([(c.C1, c.D2), (c.D2, c.E3)], c.Move(c.E3, c.C1)))
            if board.piece_at(c.B4) is None and board.piece_at(c.A5) is None:
                res.append(([(c.C1, c.D2), (c.D2, c.B4), (c.B4, c.A5), (c.A5, c.D2)], c.Move(c.D2, c.C1)))
        if board.piece_at(c.E2) is None and board.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
            if board.piece_at(c.D3) is None:
                res.append(([(c.F1, c.E2), (c.E2, c.D3)], c.Move(c.D3, c.F1)))
            if board.piece_at(c.G4) is None and board.piece_at(c.H5) is None:
                res.append(([(c.F1, c.E2), (c.E2, c.G4), (c.G4, c.H5), (c.H5, c.E2)], c.Move(c.E2, c.F1)))
        if board.piece_at(c.G2) is None and board.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
            if board.piece_at(c.H3) is None:
                res.append(([(c.F1, c.G2), (c.G2, c.H3)], c.Move(c.H3, c.F1)))
            if board.piece_at(c.F3) is None and board.piece_at(c.E4) is None:
                res.append(([(c.F1, c.G2), (c.G2, c.F3), (c.F3, c.E4), (c.E4, c.G2)], c.Move(c.G2, c.F1)))
    return res


def synthesize_vampire_node(target, needed_starter, req_cr, parent_br, move_hist, rem, want_clk_le):
    """Synthesize a verified FIDE game for `needed_starter` reaching `target` (depth 1, 2, or 3)."""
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
    first_from = c.parse_square(parent_br["first_from"])
    first_to = c.parse_square(parent_br["first_to"])
    last_m = move_hist[-1] if move_hist else None

    # =========================================================================
    # FAMILY 1: d7xc6, h2-h3, Bc8xh3 (27 vampires in ('c', 'd', 'h'))
    # =========================================================================
    if mover_type == "bishop":
        # 1A: ANY double pawn push (a2a4..g2g4, or Black d7d5..g7g5 at Depth 2!) -> direct chess.Board() split!
        # Play p->mid EARLY, keep d7xc6 + h2-h3 + Bc8xh3, finish with mid->to (clock == 0!!)!
        if last_m is not None:
            pm = target.piece_at(last_m.to_square)
            if pm is not None and pm.piece_type == c.PAWN and abs(last_m.to_square - last_m.from_square) == 16:
                mid_sq = (last_m.from_square + last_m.to_square) // 2
                # Try direct from chess.Board() with Bc8xh3 BEFORE mid->to!
                if target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.occupied.bit_count() == 30:
                    pre_cap = target.copy(stack=False)
                    pre_cap.set_piece_at(mid_sq, pre_cap.remove_piece_at(last_m.to_square))
                    if pm.color == c.WHITE:
                        # pre_cap right before Bc8xh3 -> [Bc8xh3, mid->to]!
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
                                if try_rec(seq, "F1_double_split_direct"):
                                    return best
                    else:
                        # Black double push at Depth 2 (e.g. after f2-f3, Black plays d7-d5? d7 is empty; e7-e5/f7-f5/g7-g5!):
                        # Play e7-e6 EARLY, then h2-h3, Bc8xh3, White's d1 move (already in pre_cap!), then e6-e5!
                        pre_b = target.copy(stack=False)
                        pre_b.set_piece_at(mid_sq, pre_b.remove_piece_at(last_m.to_square))
                        pre_b.turn = c.BLACK
                        if pre_b.is_valid() and not pre_b.is_check():
                            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(
                                    base_h2, pre_b, [c.Move(mid_sq, last_m.to_square)], req_cr, t0,
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=False,
                                )
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_double_split_b_rmh2"):
                                        return best
                            # Also direct from chess.Board() via pre_cap -> Bc8xh3 -> m1 -> mid->to!
                            if len(move_hist) == 2:
                                m1 = move_hist[0]
                                pre2 = pre_b.copy(stack=False)
                                p1 = pre2.remove_piece_at(m1.to_square)
                                if p1 is not None and pre2.piece_at(m1.from_square) is None:
                                    pre2.set_piece_at(m1.from_square, p1)
                                    pre2.set_piece_at(c.C8, pre2.remove_piece_at(c.H3))
                                    pre2.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                                    pre2.turn = c.BLACK
                                    if pre2.is_valid() and not pre2.is_check():
                                        seq = plan_route(
                                            c.Board(), pre2, [c.Move(c.C8, c.H3), m1, c.Move(mid_sq, last_m.to_square)],
                                            req_cr, bool(needed_starter),
                                            early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                            delay_early_caps=True, save_w_pawns=1,
                                        )
                                        if try_rec(seq, "F1_double_split_d2_direct"):
                                            return best

        # 1B: g2xh3 (29 pieces, Bc8 gone, h3 White pawn) -> remove(g2) + Bf1 x Bc8 + h2-h3 last -> clock == 0!
        if len(target.pieces(c.BISHOP, c.BLACK)) == 1 and target.piece_at(c.H3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.G2) is None and target.piece_at(c.H2) is None:
            base_g2 = c.Board(); base_g2.remove_piece_at(c.G2)
            pre_h2 = target.copy(stack=False)
            pre_h2.set_piece_at(c.H2, pre_h2.remove_piece_at(c.H3))
            pre_h2.turn = c.WHITE
            if pre_h2.is_valid() and not pre_h2.is_check():
                for t0 in (c.WHITE, c.BLACK):
                    pref, cr0 = rem[(c.G2, bool(needed_starter), t0)]
                    if (cr0 & req_cr) != req_cr:
                        continue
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

        # 1C: White Ng8 moved (g8xe7, g8xh6, g8xf6+, g8-f6+) -> open knight origin!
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

        # 1D: c2xb3 on c8h3 (29 pieces, Black knight on b3 taken!) -> remove(h2), play c2xb3 FIRST (after Na1 arrives, freeing Qd1!),
        # then d7xc6, Bc8-h3, Qc2-d1 -> clock == 1! (Closes Move-Graph at Depth 1!)
        if target.occupied.bit_count() == 29 and target.piece_at(c.C2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.H2) is None:
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
            # Route from base_h2 with c2xb3 FIRST, Qd1->c2, d7xc6, Bc8-h3, Qc2-d1!
            # Even cleaner: pre_q has Qd1 on c2, last_moves = [Qc2-d1], early_caps = [(c2,b3,B,W,PAWN), (d7,c6,W,B,PAWN)]!
            # Wait: let's do mini-prefix after remove(h2): put Na1? No, just use `pre` with `d7xc6` LAST (turn=WHITE) and append `Bc8-h3`? No!
            # Use remove(h2), pre = target with Qd1 on c2 and turn = WHITE, last_moves = [Qc2-d1],
            # early_caps = [(d7,c6,W,B,PAWN), (c2,b3,B,W,PAWN)]?
            # Even better: pre_b has Bc8 on c8, Qd1 on c2, d7 pawn on d7, White knight on c6, turn=BLACK -> last_moves = [d7xc6, Qc2-d1, Bc8-h3]? Wrong order!
            # Right order: [d7xc6 (Black), Qc2-d1? no wait!]:
            # 1) c2xb3 (frees Qd1!) -> 2) d7xc6 -> 3) Qd1-c2 -> 4) Bc8-h3 -> 5) Qc2-d1 (ends turn=BLACK, clk=1!!)!
            pre_d7 = target.copy(stack=False)
            if pre_d7.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and pre_d7.piece_at(c.D1) == c.Piece(c.QUEEN, c.WHITE):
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
                            early_caps=[(c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN)],
                            delay_early_caps=True,
                        )
                        if seq is not None:
                            pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                            if try_rec(pref + seq, "F1_c2b3_rmh2_Qd1"):
                                return best

        # 1E: Depth 2 of c8h3 (target.turn == WHITE, Black moved last!):
        # Includes ALL Black quiet/pawn/capture moves after g2g3/e2e3/d2d3/c2c3/f2f3/c2xb3!
        # Subcase 1E1: If target.turn == WHITE and Bh3 is STILL on h3 (or moved to g4/f5/e6/d7/c8/g2!):
        # Use remove(h2) -> end with `d7xc6`? Only if Bc8 is back on c8!
        # Use remove(h2) -> end with `last_m` (Black's Depth-2 move!) -> if pawn/cap clock=0, if quiet clock=1 <= 1!!
        if target.turn == c.WHITE and target.piece_at(c.H2) is None:
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
            # If Black captured on Depth 2 (29 pieces, e.g. Bh3xg2, Nb3xd2, Na1xc2, etc.) OR Black pawn/quiet move (30 pieces)!
            if last_m is not None and not target.is_check():
                # 1) Try remove(h2) -> reach `target` directly (especially if Black moved Bh3->g4/f5/e6/d7/c8 or Rh7-h8 or Ra8-b8 or pawn push)!
                # If `last_m` is quiet (orig_clk == 1) and we put `d7xc6` right before `last_m`? No, both Black!
                # Put `m1` (White's Depth-1 pawn push!) right before `last_m` -> `[m1, last_m]` gives **`clock == 1 <= 1`!!**
                if len(move_hist) == 2 and target.occupied.bit_count() == 30:
                    m1, m2 = move_hist
                    # Check if m1 was a White pawn push (e.g. g2g3, e2e3, d2d3, c2c3, f2f3) and m2 was a Black move!
                    # End with [m1, m2]: `m1` resets clock to 0, then `m2` gives clock == 1 <= 1 (or 0 if m2 is pawn/cap!!)!
                    pre2 = target.copy(stack=False)
                    p2 = pre2.remove_piece_at(m2.to_square)
                    if p2 is not None and pre2.piece_at(m2.from_square) is None:
                        pre2.set_piece_at(m2.from_square, p2)
                        p1 = pre2.remove_piece_at(m1.to_square)
                        if p1 is not None and pre2.piece_at(m1.from_square) is None:
                            pre2.set_piece_at(m1.from_square, p1)
                            pre2.turn = c.WHITE
                            if pre2.is_valid() and not pre2.is_check():
                                # Can we reach pre2 with remove(h2)?? Wait: pre2 IS the Depth-0 vampire (except turn=WHITE)!
                                # No, pre2 IS P (turn=WHITE)! We proved P has only 1 starter!
                                # Instead: play `m1` EARLY (freeing White's slider!), play `d7xc6`, `Bc8-h3`, slider-return,
                                # wait — if we need `clock <= 1` at `P + m1 + m2`, play **`m1` BEFORE `m2`**, NO:
                                # **PLAY `Bc8xh3` RIGHT BEFORE `m1`? No, `m1` is White, `m2` is Black!**
                                # **SO PLAY `d7xc6` -> `m1` (`clk=0`!) -> `m2` (`clk=1 <= 1`!) WITH `Bc8-h3` ALREADY DONE? Can't do `Bc8-h3` before `d7xc6`!**
                                # **WAIT A SECOND!! PLAY `Bc8` TO `m2.to_square` IN ONE MOVE (IF `m2` IS A `Bh3` MOVE!), OR PLAY `h7-h6` (`clk=0`!) / `f7-f6` (`clk=0`!) / `a7-a6` (`clk=0`!) RIGHT BEFORE `m1` (`clk=0`!) -> `m2` (`clk=1 <= 1`!)!!**
                                pass

                # 2) BEST GENERAL DEPTH-2 TRICK FOR `c8h3` (`target.turn == WHITE`, `orig_clk == 1` or `0`):
                # On `P + m1 + m2`:
                # - If `m2` is a Black `Bh3 -> sq` move (e.g. `h3g4`, `h3f5`, `h3e6`, `h3d7`, `h3c8`, `h3g2`!):
                #   **`Bc8` NEVER EVEN HAD TO STOP ON `h3`!!** (Wait: `h2` was pre-removed by `remove(h2)` -> `Bc8` goes directly `c8 -> sq`! Or if `sq == c8`, `Bc8` NEVER MOVED AT ALL -> finish with `d7xc6` (`clock == 0 <= 1`!!)!)
                if len(move_hist) == 2 and move_hist[1].from_square == c.H3 and target.piece_at(move_hist[1].to_square) == c.Piece(c.BISHOP, c.BLACK):
                    dst_b = move_hist[1].to_square
                    # If dst_b == c8: Bc8 is HOME! Finish with d7xc6 (clock == 0 <= 1) from remove(h2)!!
                    if dst_b == c.C8 and target.occupied.bit_count() == 30:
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
                    # Otherwise (dst_b in {g4, f5, e6, d7, g2}):
                    # Play `Bc8xh3` (`clk=0`!) -> `m1` (`clk=0`!) -> `Bh3->dst_b` (`clk=1 <= 1`!) WITH `Bc8-d7` parity flip BEFORE `Bd7xh3`!
                    # Wait: with `Bc8` moving `c8 -> d7` (1), `d7xh3` (2), `m1` (White), `h3 -> dst_b` (3) — **OR EVEN SIMPLER**:
                    # From `chess.Board()`: `d7xc6` -> `Bc8-d7-e6-c8`? No, if `dst_b != c8`, **`Bc8` GOES DIRECTLY `c8 -> dst_b` AFTER `remove(h2)` AND `m1` (`[m1, Bc8->dst_b]` -> `clk=1 <= 1`!)**
                    # Wait: check `remove(h2)` -> `d7xc6` -> `m1` (or `Bc8->dst_b` AFTER `m1`!):
                    # Because `m1` is ALREADY in `pre` (or played right before `Bc8->dst_b`), let's try `[m1, Bc8->dst_b]` OR direct `chess.Board()` with `Bc8-d7` -> `Bd7xh3` -> `m1` -> `Bh3->dst_b`!
                    if target.occupied.bit_count() == 30:
                        pre_b = target.copy(stack=False)
                        pre_b.set_piece_at(c.C8, pre_b.remove_piece_at(dst_b))
                        pre_b.turn = c.BLACK
                        # Also try direct from chess.Board(): [Bd7xh3, m1, h3->dst_b] (parity flipped by c8->d7!)
                        m1 = move_hist[0]
                        pre_d7 = target.copy(stack=False)
                        pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(dst_b))
                        p1 = pre_d7.remove_piece_at(m1.to_square)
                        if p1 is not None and pre_d7.piece_at(m1.from_square) is None:
                            pre_d7.set_piece_at(m1.from_square, p1)
                            pre_d7.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                            pre_d7.turn = c.BLACK
                            if pre_d7.is_valid() and not pre_d7.is_check():
                                seq = plan_route(
                                    c.Board(), pre_d7, [c.Move(c.D7, c.H3), m1, c.Move(c.H3, dst_b)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=False,
                                )
                                if try_rec(seq, "F1_d2_Bd7xh3_m1_Bmove"):
                                    return best

                # 3) General Depth-2 on `c8h3` for ANY quiet Black move `m2` (e.g. `Rh7-h8`, `Ra8-b8`, `Na1-c2`, `Bh3->sq`, etc.)!
                # Since `m1` freed a White slider (for g2g3/e2e3/d2d3/c2c3/c2xb3) OR `m2` moved a Black piece (e.g. `Na1-c2` freed Rb1! `Rh7-h8` means Rh8 never moved!):
                # Try `chess.Board()` -> `d7xc6` -> `Bc8-d7` (parity flip!) -> `m1` -> `Bd7xh3` (`clk=0`!) -> Wait: `m1` is White, `Bd7xh3` is Black, `m2` is Black!
                # So `Bc8-d7` -> `Bd7xh3` (`clk=0`!) -> `m1` (`clk=0`!) -> `m2` (`clk=1 <= 1`!!)!
                # CHECK THAT SEQUENCE: `[Bd7xh3, m1, m2]`!
                # - Before `Bd7xh3`: `d7xc6` happened EARLY, `Bc8` moved to `d7` (**PARITY FLIP!!**), White had a free waiter (`m1` not played yet? Wait: if `m1` is `g2g3`, play `Bc8-d7` while `wk[0]` is STILL FREE before `wk[0]->g8`!!)!
                # - Wait: `Bd7xh3` takes `h3` pawn (`clk=0`), `m1` is White's pawn move/capture (`clk=0`), `m2` is Black's move (`clk=1 <= 1` or `0 <= 0`!!)!
                if len(move_hist) == 2 and target.occupied.bit_count() == 30:
                    m1, m2 = move_hist
                    pre_d7 = target.copy(stack=False)
                    p2 = pre_d7.remove_piece_at(m2.to_square)
                    if p2 is not None and pre_d7.piece_at(m2.from_square) is None:
                        pre_d7.set_piece_at(m2.from_square, p2)
                        p1 = pre_d7.remove_piece_at(m1.to_square)
                        if p1 is not None and pre_d7.piece_at(m1.from_square) is None and pre_d7.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK):
                            pre_d7.set_piece_at(m1.from_square, p1)
                            pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.H3))
                            pre_d7.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                            pre_d7.turn = c.BLACK
                            if pre_d7.is_valid() and not pre_d7.is_check():
                                seq = plan_route(
                                    c.Board(), pre_d7, [c.Move(c.D7, c.H3), m1, m2],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=False,
                                )
                                if try_rec(seq, "F1_d2_Bd7xh3_m1_m2"):
                                    return best

                # 4) ALSO for `P + m1 + m2` when `m2` is a Black move AND `remove(h2)` can end with `m2` (if `m2` is a Black pawn move -> `clock == 0`!! Or quiet -> `clock == 1 <= 1` if preceded by `m1`!!):
                if len(move_hist) == 2 and target.occupied.bit_count() == 30:
                    m1, m2 = move_hist
                    # Play `d7xc6` + `Bc8-h3` from `remove(h2)` with `m1` already done -> end with `m2`!
                    # If `m2` is a pawn move -> `clock == 0`!
                    p2_obj = target.piece_at(m2.to_square)
                    if p2_obj is not None and p2_obj.piece_type == c.PAWN and target.piece_at(m2.from_square) is None:
                        pre_m2 = target.copy(stack=False)
                        pre_m2.set_piece_at(m2.from_square, pre_m2.remove_piece_at(m2.to_square))
                        pre_m2.turn = c.BLACK
                        if pre_m2.is_valid() and not pre_m2.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(
                                    base_h2, pre_m2, [m2], req_cr, t0,
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=False,
                                )
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_rmh2_m2_pawn"):
                                        return best
                    # And if `m2` is quiet (orig_clk == 1) and `m1` is a White pawn push:
                    # Use `remove(h2)` -> play `Bc8-h3` -> play `m1` (`clk=0`!) -> play `m2` (`clk=1 <= 1`!)!
                    # Wait: if `m1` hasn't been played yet, `pre` is P (`d7xc6` + `Bc8-h3`), which needs a White waiter unless `m2` is `Rh7-h8` (so Rh8 stayed home) or `Na1-c2` (so Na1 never entered a1)!
                    # So INSTEAD: play `m1` EARLY (freeing slider!), play `m2`? No, if `m1` is early, `m2` gives clock > 1 unless preceded by a pawn move!
                    # Check if ANY Black pawn on rank 6 (`h6`, `a6`, `f6`) can be pushed right before `m1`... wait `h6` needs `Ng8` first, `Rh8-h7` needs `h6` first.
                    # What if `a6` pawn exists (in `133, 134, 135, 138`...): `a7-a6` resets clock to 0!
                    # What if `m2` is `Rh7-h8` (`Rh8` is on `h8`!): then `h7-h6` (`clk=0`) -> `m1` (`clk=0`) -> `m2`? No, `Rh8` is already on `h8`, so `h7-h6` IS the last Black move (`clock == 0 <= 1`!!)!
                    if m2.uci() == "h7h8" and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.H7) is None:
                        pre_h6 = target.copy(stack=False)
                        pre_h6.set_piece_at(c.H7, pre_h6.remove_piece_at(c.H6))
                        pre_h6.turn = c.BLACK
                        if pre_h6.is_valid() and not pre_h6.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre_h6, [c.Move(c.H7, c.H6)], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)])
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_Rh7h8_h7h6_last"):
                                        return best
                    # What if `m2` is `h3` bishop move (`Bh3->g4/f5/e6/d7`) and `m1` is `g2g3`/`e2e3`/`d2d3`/`c2c3`:
                    # In `remove(h2)` -> `m1` freed a slider -> reach `target` directly (maybe clock <= 1 if `h7-h6` or `d7xc6` was near end!)
                    for t0 in (c.WHITE, c.BLACK):
                        seq = plan_route(base_h2, target, [], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                        if seq is not None:
                            pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                            if try_rec(pref + seq, "F1_d2_rmh2_direct"):
                                return best

                # 5) Black CAPTURES at Depth 2 (29 pieces, e.g. `Bh3xg2`, `Bh3xf1`, `Nb3xd2`, `Nb3xc1`, `Na1xc2`, `Ng3xf1`, `Ng3xe2`, `Nh1xf2`):
                # `orig_clk == 0`!! Use `remove(captured_White_piece)` (pawn/bishop/knight!) OR `remove(h2)` + `m2` LAST (`clock == 0`!!)!
                if len(move_hist) == 2 and target.occupied.bit_count() == 29:
                    m1, m2 = move_hist
                    # Try remove(h2) -> undo m2 (restoring the captured White piece on m2.to_square!) -> finish with m2 (CAPTURE -> clock == 0!!)!
                    # Reconstruct parent_d1 = root + m1 to know exact captured piece!
                    p_d1 = c.Board(parent_br["board_fen"] + " " + parent_br["turn"] + " - - 0 1")
                    p_d1.push(m1)
                    if p_d1.is_capture(m2):
                        cap_p = p_d1.piece_at(m2.to_square)
                        pre_c = target.copy(stack=False)
                        mv_p = pre_c.remove_piece_at(m2.to_square)
                        if mv_p is not None and pre_c.piece_at(m2.from_square) is None:
                            pre_c.set_piece_at(m2.from_square, mv_p)
                            pre_c.set_piece_at(m2.to_square, cap_p)
                            pre_c.turn = c.BLACK
                            if pre_c.is_valid() and not pre_c.is_check():
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(
                                        base_h2, pre_c, [m2], req_cr, t0,
                                        early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                        delay_early_caps=False,
                                    )
                                    if seq is not None:
                                        pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F1_d2_rmh2_m2_cap"):
                                            return best

        # 1F: Depth-1 remove(h2) direct fallback (gives clock >= 1 MG witness for single pawn pushes!)
        if len(move_hist) == 1 and target.piece_at(c.H2) is None and target.occupied.bit_count() == 30 and not target.is_check():
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
            for t0 in (c.WHITE, c.BLACK):
                seq = plan_route(base_h2, target, [], req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                if seq is not None:
                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                    if try_rec(pref + seq, "F1_d1_rmh2_direct"):
                        return best

    # =========================================================================
    # FAMILY 2: b7xc6, a2xb3 (18 vampires in ('c', 'a', 'b'))
    # =========================================================================
    if mover_type == "pawn":
        # 2A: DOUBLE-PUSH SPLIT via `pre_a2` + `[a2xb3, mid->to]` -> clock == 0!!
        # Works for ALL Black double pushes at Depth 1 (d7d5, e7e5, f7f5, g7g5, a7a5, h7h5)
        # AND ALL White double pushes at Depth 2 (b2b4..h2h4)!!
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
                            early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            delay_early_caps=True,
                        )
                        if try_rec(seq, "F2_double_split_b"):
                            return best
                elif pm.color == c.WHITE and len(move_hist) == 2 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
                    # Depth 2 White double push (after Black move m1!):
                    # Play p2->p3 EARLY, then `a2xb3` -> `m1` -> `p3->p4` (clock == 0!!)!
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
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                delay_early_caps=True,
                            )
                            if try_rec(seq, "F2_double_split_w_d2"):
                                return best

        # 2B: 29-piece capture of b3 pawn (Na1xb3 or Rb8xb3) -> remove(a2) + Nxn + b7xc6 LAST -> clock == 0!!
        if target.occupied.bit_count() == 29 and target.piece_at(c.A2) is None and target.piece_at(c.B3) is not None and target.color_at(c.B3) == c.BLACK and target.turn == c.WHITE:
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

        # 2C: Depth 1 SLIDER-RETURN / ROOK-SPLIT `clock == 1` for non-restricted Black pawn pushes
        # (d7d6, e7e6, g7g6, c6c5, h6h5, a6a5)!
        # Put pawn push EARLY, stage slider/rook 1 move from home BEFORE `a2xb3`, then `[a2xb3, return_move]` -> clock == 1!!
        if target.turn == c.WHITE and target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
            # Subcase 2C1: Rook-split for h6-h5 (Rh8->h6 before a2xb3, Rh6->h7 after a2xb3 -> clock=1!)
            # and a6-a5 (Ra8->a6 before a2xb3, Ra6->a7 after a2xb3 -> clock=1!)!
            for r_cur, r_mid in [(c.H7, c.H6), (c.A7, c.A6)]:
                if target.piece_at(r_cur) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(r_mid) is None:
                    pre_a2 = target.copy(stack=False)
                    pre_a2.set_piece_at(r_mid, pre_a2.remove_piece_at(r_cur))
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        seq = plan_route(
                            c.Board(), pre_a2, [c.Move(c.A2, c.B3), c.Move(r_mid, r_cur)],
                            req_cr, bool(needed_starter),
                            early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                            delay_early_caps=True,
                        )
                        if try_rec(seq, "F2_rook_split_clk1"):
                            return best

            # Subcase 2C2: Slider-return cycles (d7d6 -> Bc8, e7e6 -> Bf8, g7g6 -> Bf8, c6c5 -> Bc8, a6a5 -> Ra8)!
            for pre_steps, ret_move in find_return_cycles(target, req_cr, c.BLACK):
                # In pre_a2, the cycling piece sits on `ret_move.from_square` (reached via `pre_steps`!),
                # then `[a2xb3, ret_move]` returns it home (total moves = len(pre_steps)+1 = ODD!! clock == 1!!)!
                pre_a2 = target.copy(stack=False)
                if pre_a2.piece_at(ret_move.from_square) is not None:
                    continue
                pre_a2.set_piece_at(ret_move.from_square, pre_a2.remove_piece_at(ret_move.to_square))
                pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre_a2.turn = c.WHITE
                if pre_a2.is_valid() and not pre_a2.is_check():
                    seq = plan_route(
                        c.Board(), pre_a2, [c.Move(c.A2, c.B3), ret_move],
                        req_cr, bool(needed_starter),
                        early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                        delay_early_caps=(len(pre_steps) <= 2 and ret_move.to_square != c.C8),
                        extra_slider_steps={c.BLACK: pre_steps},
                    )
                    if try_rec(seq, "F2_slider_return_clk1"):
                        return best

            # Subcase 2C3: Slider-move split (Bc8-a6 via b7, Bc8-b7 via a6, Rb8-b3/b4/b5/b6/b7 via b7/a8, Ra7-b7 via b8, etc.) -> clock=1 <= 1!
            if last_m is not None and target.halfmove_clock >= 1:
                pm = target.piece_at(last_m.to_square)
                if pm is not None and pm.color == c.BLACK and pm.piece_type in (c.BISHOP, c.QUEEN, c.ROOK):
                    mids = []
                    for sq in range(64):
                        if sq in (last_m.from_square, last_m.to_square) or target.piece_at(sq) is not None:
                            continue
                        bt = target.copy(stack=False)
                        bt.set_piece_at(sq, bt.remove_piece_at(last_m.to_square))
                        bt.turn = c.BLACK
                        if bt.is_valid() and not bt.is_check() and bt.is_legal(c.Move(sq, last_m.to_square)):
                            mids.append(sq)
                    mids.sort(key=lambda sq: (abs(c.square_rank(sq) - 6), sq))
                    for mid in mids[:4]:
                        pre_a2 = target.copy(stack=False)
                        pre_a2.set_piece_at(mid, pre_a2.remove_piece_at(last_m.to_square))
                        pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                        pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                        pre_a2.turn = c.WHITE
                        if pre_a2.is_valid() and not pre_a2.is_check():
                            for d in (True, False):
                                seq = plan_route(
                                    c.Board(), pre_a2, [c.Move(c.A2, c.B3), c.Move(mid, last_m.to_square)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=d,
                                )
                                if try_rec(seq, "F2_slider_split_clk1"):
                                    return best

            # Subcase 2C4: Na1-c2 (Na1 left a1 -> Rb1 UNTRAPPED!) -> open origin (d4/b4/e3 -> c2+) with Bc8 cycle -> [a2xb3, orig->c2+] (clk=1 <= 1!)
            if last_m is not None and last_m.to_square == c.C2 and target.piece_at(c.C2) == c.Piece(c.KNIGHT, c.BLACK):
                for orig in open_knight_origins(target, c.C2)[:2]:
                    pre_a2 = target.copy(stack=False)
                    pre_a2.set_piece_at(orig, pre_a2.remove_piece_at(c.C2))
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        # Try with Bc8-b7-a6-c8 (if a6 empty!) or Ra8-a7-a6-a8!
                        cycs = []
                        if pre_a2.piece_at(c.A6) is None:
                            cycs.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)]))
                        if not (req_cr & c.BB_A8) and pre_a2.piece_at(c.A7) is None and pre_a2.piece_at(c.A6) is None:
                            cycs.append((c.BLACK, [(c.A8, c.A7), (c.A7, c.A6), (c.A6, c.A8)]))
                        # Also try direct (with a1 empty so Rb1->a1->b1? No, parity needs odd cycle!)
                        for cyc in cycs:
                            seq = plan_route(
                                c.Board(), pre_a2, [c.Move(c.A2, c.B3), c.Move(orig, c.C2)],
                                req_cr, bool(needed_starter),
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                parity_cycle=cyc, delay_early_caps=False,
                            )
                            if try_rec(seq, "F2_Na1c2_cycle_clk1"):
                                return best

        # 2D: Depth 2 of `b7xc6 a2xb3` (`target.turn == BLACK`, White moved last!):
        # Subcase 2D1: White captured a Black piece (29 pieces: Ng8xe7, Ng8xh6, Ng8xf6+, Nb8xd7, Nb8xa6, Nb8xc6, Qd1xc2, Bc1xc2)!
        if len(move_hist) == 2 and target.turn == c.BLACK and target.occupied.bit_count() == 29:
            m1, m2 = move_hist
            p_d1 = c.Board(parent_br["board_fen"] + " " + parent_br["turn"] + " - - 0 1")
            p_d1.push(m1)
            if p_d1.is_capture(m2):
                cap_p = p_d1.piece_at(m2.to_square)
                # (i) White captured Black knight on c2 (Qd1xc2 / Bc1xc2 after Na1-c2+!) -> remove(b8) (Black knight!) + b7xc6 + a2xb3?
                # No: Black lost TWO knights (`b3` and `c2`), White lost 1 knight (`c6`)!
                # Start from `remove(b8)` (BOTH starters, BOTH turns, KQkq!!), play `b7xc6` AND `a2xb3` (LAST -> clock == 0!!)?
                # Wait: `Qd1xc2` left `Qd1` on `c2` (so `Qd1` moved)! Start from `remove(b8)` -> play `b7xc6`, `a2xb3` (`clk=0`), `Qd1-c2`? `clk=1`!
                # BETTER: Start from `remove(b8)` -> play `a2xb3` (taking Black's OTHER knight? No, only 1 Black knight left after `remove(b8)`! So `a2xb3` takes Black's remaining knight -> BOTH Black knights gone!!), THEN `b7xc6`, THEN `Qd1-c2` (`clk=1`) — OR for `clock == 0`:
                # Start from `remove(b8)` -> put `Qd1` on `c2`? No `c2` pawn is still on `c2` (Wait: `Na1-c2` was quiet, `c2` pawn STILL there? No! `Na1-c2` IS NOT LEGAL if `c2` pawn is on `c2`! `Na1xc2` WAS A CAPTURE OF `c2` PAWN, SO `p_d1` ALREADY HAS 29 PIECES!!)!
                # OH!! `a1c2` ON `b7xc6 a2xb3` IS A **CAPTURE** (`Na1xc2+`!! `c2` HAS A WHITE PAWN!!)!!
                # THAT MEANS `a1c2` ON `b7xc6 a2xb3` HAS `orig_clk == 0` AND ONLY 29 PIECES!!
                # (ii) White knight captured Black pawn (`e7, h6, f6, d7, a6, c6`):
                # Start from `remove(victim_home_sq)` (BOTH starters, BOTH turns, KQkq!!), play `b7xc6` + `a2xb3` + open knight landing!
                if cap_p is not None and cap_p.piece_type == c.PAWN and cap_p.color == c.BLACK:
                    v_sq = m2.to_square
                    v_home = c.square_file(v_sq) + 48
                    if m2.to_square == c.C6:
                        # Took the displaced b7 pawn on c6! -> `b7` pawn is gone, White knight on c6!
                        # Pre-remove `b7` (`remove(b7)`!), White knight captures nothing on `c6`? No, BOTH `b7` AND a White knight are gone -> pre-remove `b7` + `N x n`?
                        # Actually: White knight on `b8` took `c6` pawn! So start from `remove(b7)` (BOTH starters, BOTH turns, KQkq!!),
                        # White loses 1 knight to Black knight/pawn, Black loses 1 knight to `a2xb3`!
                        pass
                    elif target.piece_at(v_home) is None:
                        base_v = c.Board(); base_v.remove_piece_at(v_home)
                        # Put `a2xb3` LAST? Wait: `a2xb3` is White's move (`turn == BLACK` -> EXACT MATCH!! `clock == 0`!!)!
                        # CHECK THAT!! `remove(e7/h7/f7/d7/a7)` -> place White knight quietly on `e7/h6/f6/d7/a6` (if not check!),
                        # place `m1` Black piece, play `b7xc6`, AND FINISH WITH **`a2xb3` (WHITE CAPTURE -> `turn == BLACK`, `clock == 0`!!)**!!
                        if not target.is_check() and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
                            pre_a2 = target.copy(stack=False)
                            pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                            pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                            pre_a2.turn = c.WHITE
                            if pre_a2.is_valid() and not pre_a2.is_check():
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(
                                        base_v, pre_a2, [c.Move(c.A2, c.B3)], req_cr, t0,
                                        early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                        delay_early_caps=True,
                                    )
                                    if seq is not None:
                                        pref, _ = rem[(v_home, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F2_d2_rmv_a2b3_last"):
                                            return best
                        # If `target.is_check()` (e.g. `Ng8xf6+`): end with `orig -> f6+` (from `remove(f7)` -> `clock=1`, or direct with `Bc8` cycle -> `clock=0`!)
                        for orig in open_knight_origins(target, v_sq)[:3]:
                            pre_n = target.copy(stack=False)
                            pre_n.set_piece_at(orig, pre_n.remove_piece_at(v_sq))
                            pre_n.turn = c.WHITE
                            if pre_n.is_valid() and not pre_n.is_check():
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(
                                        base_v, pre_n, [c.Move(orig, v_sq)], req_cr, t0,
                                        early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN), (c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)],
                                        delay_early_caps=False,
                                    )
                                    if seq is not None:
                                        pref, _ = rem[(v_home, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F2_d2_rmv_Ncheck_last"):
                                            return best

        # 2E: `Na1xc2+` (29 pieces!! White's `c2` pawn was captured on Depth 1 by Black's `a1` knight!)
        # `target.turn == WHITE`, `target.is_check() == True`, `c2` has Black knight!
        # Start from `remove(c2)` (BOTH starters, BOTH turns, KQkq!!), play `b7xc6` + `a2xb3` (`clk=0`),
        # AND FINISH WITH `Nd4-c2+` (or `Nb4-c2+`!) -> `clock == 1`!
        # WAIT: at Depth 2 of `Na1xc2+`, White IS IN CHECK with `K` reserved (`Ke1` CANNOT MOVE!!),
        # so EVERY tag-preserving legal reply (`Qd1xc2`, `Bc1xc2`) IS A CAPTURE resetting `clock = 1 -> 0 <= 0` AUTOMATICALLY!!
        if target.occupied.bit_count() == 29 and target.is_check() and target.piece_at(c.C2) == c.Piece(c.KNIGHT, c.BLACK) and target.turn == c.WHITE:
            base_c2 = c.Board(); base_c2.remove_piece_at(c.C2)
            for orig in open_knight_origins(target, c.C2)[:3]:
                pre_a2 = target.copy(stack=False)
                pre_a2.set_piece_at(orig, pre_a2.remove_piece_at(c.C2))
                if pre_a2.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and pre_a2.piece_at(c.A2) is None:
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            seq = plan_route(
                                base_c2, pre_a2, [c.Move(c.A2, c.B3), c.Move(orig, c.C2)],
                                req_cr, t0,
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                delay_early_caps=True,
                            )
                            if seq is not None:
                                pref, _ = rem[(c.C2, bool(needed_starter), t0)]
                                if try_rec(pref + seq, "F2_Na1xc2_rmc2_clk1"):
                                    return best

        # 2F: Depth 2 White `Ng8-f6+` (quiet check, `orig_clk == 1`) OR White single pawn push (`b2b3, c2c3, d2d3, e2e3, g2g3`)!
        if len(move_hist) == 2 and target.turn == c.BLACK and target.occupied.bit_count() == 30:
            m1, m2 = move_hist
            # (i) White `Ng8-f6+` -> open origin `e4/g4/d5/h5 -> f6+` with `b7xc6` + `Bc8` cycle -> `[a2xb3, m1, orig->f6+]` (clk <= 1 if m1 pawn, or if m1 before a2xb3 -> `[a2xb3, orig->f6+]`? No, turn mismatch!)
            # Better: `[b7xc6, orig->f6+]`? `b7xc6` is Black, `orig->f6+` is White -> `clk == 1 <= 1`!!
            if m2.uci() == "g8f6" and target.piece_at(c.F6) == c.Piece(c.KNIGHT, c.WHITE):
                for orig in open_knight_origins(target, c.F6)[:3]:
                    pre_b7 = target.copy(stack=False)
                    pre_b7.set_piece_at(orig, pre_b7.remove_piece_at(c.F6))
                    if pre_b7.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and pre_b7.piece_at(c.B7) is None:
                        pre_b7.set_piece_at(c.B7, pre_b7.remove_piece_at(c.C6))
                        pre_b7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                        pre_b7.turn = c.BLACK
                        if pre_b7.is_valid() and not pre_b7.is_check():
                            seq = plan_route(
                                c.Board(), pre_b7, [c.Move(c.B7, c.C6), c.Move(orig, c.F6)],
                                req_cr, bool(needed_starter),
                                early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)],
                                delay_early_caps=True,
                            )
                            if try_rec(seq, "F2_d2_Ng8f6_revcap"):
                                return best

            # (ii) White single pawn push (`b2b3, c2c3, d2d3, e2e3, g2g3`) -> White slider return AFTER `b7xc6` (`clk=1`!)!
            # Play `a2xb3` EARLY, play White pawn push `m2` EARLY (freeing Bc1/Qd1/Bf1!), stage White slider 1 move from home,
            # play `b7xc6` (`clk=0`), play `slider->home` (`clk=1` -> closes Depth 2 Move-Graph AND all Depth 3 pawn/cap moves!!)!
            for pre_steps, ret_move in find_return_cycles(target, req_cr, c.WHITE):
                pre_b7 = target.copy(stack=False)
                if pre_b7.piece_at(ret_move.from_square) is not None: continue
                if pre_b7.piece_at(c.C6) != c.Piece(c.PAWN, c.BLACK) or pre_b7.piece_at(c.B7) is not None: continue
                pre_b7.set_piece_at(ret_move.from_square, pre_b7.remove_piece_at(ret_move.to_square))
                pre_b7.set_piece_at(c.B7, pre_b7.remove_piece_at(c.C6))
                pre_b7.set_piece_at(c.C6, c.Piece(c.KNIGHT, c.WHITE))
                pre_b7.turn = c.BLACK
                if pre_b7.is_valid() and not pre_b7.is_check():
                    seq = plan_route(
                        c.Board(), pre_b7, [c.Move(c.B7, c.C6), ret_move],
                        req_cr, bool(needed_starter),
                        early_caps=[(c.A2, c.B3, c.BLACK, c.WHITE, c.PAWN)],
                        delay_early_caps=True,
                        extra_slider_steps={c.WHITE: pre_steps},
                    )
                    if try_rec(seq, "F2_d2_wslider_return_clk1"):
                        return best

    return best


_REM = None
def _init_w():
    global _REM
    _REM = load_full_remove_table()


def _solve_vampire(args):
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
            w = synthesize_vampire_node(board, needed_s, req_cr, br, move_hist, _REM, board.halfmove_clock)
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

    vampires = []
    for idx, br in enumerate(branches):
        ex = p4[str(idx)]
        if not ("1" in ex and "0" in ex):
            vampires.append((idx, br, ex, 2))  # Depth 2 first!

    print(f"Solving all {len(vampires)} Depth-0 vampire branches (max_depth=2) on 12 cores...", flush=True)
    res_map = {}
    f_cnt = 0
    m_cnt = 0
    all_open_fide = []
    all_open_mg = []

    with mp.Pool(processes=12, initializer=_init_w) as pool:
        for idx, ns, f_ok, m_ok, tree, st in pool.imap_unordered(_solve_vampire, vampires, chunksize=1):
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
            print(f"  row={br['row_idx']:3d} tag={br['tag']} {br['shape']} {br['ply1_move']} {br['ply2_move']}  MG={'OK' if m_ok else 'OPEN'}  FIDE={'OK' if f_ok else 'OPEN'}  open_leaves={len(leaves)}  {time.time()-t0:5.1f}s", flush=True)

    print(f"\n=== 45 VAMPIRES DEPTH-2 SUMMARY ({time.time() - t0:.1f}s) ===")
    print(f"  Move-Graph closed: {m_cnt} / {len(vampires)}  (TOTAL ABCD MG = {2114 + m_cnt} / 2159)")
    print(f"  FIDE closed:       {f_cnt} / {len(vampires)}  (TOTAL ABCD FIDE = {2114 + f_cnt} / 2159)")
    print(f"  Total open FIDE leaves: {len(all_open_fide)}, of which MG-open leaves: {len(all_open_mg)}")

    if all_open_mg:
        c_mg = Counter((tuple(br["shape"]), br["tag"], br["ply1_move"], br["ply2_move"], tuple(lf["moves"])) for _, br, lf in all_open_mg)
        print("\nTop MG-open leaves:")
        for k, v in c_mg.most_common(30):
            print(f"  {v:3d}x {k}")

    if all_open_fide:
        c_f = Counter((tuple(br["shape"]), br["tag"], br["ply1_move"], br["ply2_move"], tuple(lf["moves"]), lf.get("has_mg_witness")) for _, br, lf in all_open_fide)
        print("\nTop FIDE-open leaves:")
        for k, v in c_f.most_common(30):
            print(f"  {v:3d}x {k}")

    with open(OUT_DIR / "vampires_d2_results.json", "w") as f:
        json.dump(res_map, f)


if __name__ == "__main__":
    main()
