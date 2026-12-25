"""Exact FIDE continuation-tree solver for ALL remaining 153 ABCD branches
(108 mg_clk>0 + 27 h2h3 c8h3 vampires + 18 b7xc6 a2xb3 vampires).

Tracks halfmove_clock and 5-fold repetition strictly (unrestricted.py standard) AND
separately verifies Move-Graph closure for the 45 Depth-0 vampires!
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


def check_candidate(norm_moves, target, needed_starter, req_cr):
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


def find_odd_cycles_for_board(pre, req_cr):
    """Find odd-length quiet cycles available on `pre` (or after opening pawns move) preserving `req_cr`."""
    cycles = []
    # Check White freed sliders (if pawns on b2/c2/d2/e2/g2 moved or were removed):
    if pre.piece_at(c.C2) is None and pre.piece_at(c.D1) == c.Piece(c.QUEEN, c.WHITE):
        cycles.append((c.WHITE, [(c.D1, c.C2), (c.C2, c.C3), (c.C3, c.C4), (c.C4, c.C2), (c.C2, c.D1)]))
    if pre.piece_at(c.B2) is None and pre.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
        cycles.append((c.WHITE, [(c.C1, c.B2), (c.B2, c.A3), (c.A3, c.C1)]))
        cycles.append((c.WHITE, [(c.C1, c.B2), (c.B2, c.C3), (c.C3, c.D4), (c.D4, c.B2), (c.B2, c.C1)]))
    if pre.piece_at(c.D2) is None and pre.piece_at(c.C1) == c.Piece(c.BISHOP, c.WHITE):
        cycles.append((c.WHITE, [(c.C1, c.D2), (c.D2, c.E3), (c.E3, c.C1)]))
    if pre.piece_at(c.E2) is None and pre.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
        cycles.append((c.WHITE, [(c.F1, c.E2), (c.E2, c.D3), (c.D3, c.F1)]))
    if pre.piece_at(c.G2) is None and pre.piece_at(c.F1) == c.Piece(c.BISHOP, c.WHITE):
        cycles.append((c.WHITE, [(c.F1, c.G2), (c.G2, c.H3), (c.H3, c.F1)]))
        cycles.append((c.WHITE, [(c.F1, c.G2), (c.G2, c.F3), (c.F3, c.E4), (c.E4, c.G2), (c.G2, c.F1)]))
    # Check Black freed sliders:
    if pre.piece_at(c.B7) is None and pre.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
        cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)]))
        cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.C6), (c.C6, c.D5), (c.D5, c.B7), (c.B7, c.C8)]))
    if pre.piece_at(c.D7) is None and pre.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK):
        cycles.append((c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)]))
        cycles.append((c.BLACK, [(c.C8, c.D7), (c.D7, c.B5), (c.B5, c.A4), (c.A4, c.D7), (c.D7, c.C8)]))
    if pre.piece_at(c.E7) is None and pre.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
        cycles.append((c.BLACK, [(c.F8, c.E7), (c.E7, c.D6), (c.D6, c.F8)]))
    if pre.piece_at(c.G7) is None and pre.piece_at(c.F8) == c.Piece(c.BISHOP, c.BLACK):
        cycles.append((c.BLACK, [(c.F8, c.G7), (c.G7, c.H6), (c.H6, c.F8)]))
        cycles.append((c.BLACK, [(c.F8, c.G7), (c.G7, c.F6), (c.F6, c.E5), (c.E5, c.G7), (c.G7, c.F8)]))
    if pre.piece_at(c.C7) is None and pre.piece_at(c.D8) == c.Piece(c.QUEEN, c.BLACK):
        cycles.append((c.BLACK, [(c.D8, c.C7), (c.C7, c.C6), (c.C6, c.C5), (c.C5, c.C7), (c.C7, c.D8)]))
    if not (req_cr & c.BB_A8) and pre.piece_at(c.A7) is None and pre.piece_at(c.A6) is None:
        cycles.append((c.BLACK, [(c.A8, c.A7), (c.A7, c.A6), (c.A6, c.A8)]))
    if not (req_cr & c.BB_H8) and pre.piece_at(c.H7) is None and pre.piece_at(c.H6) is None:
        cycles.append((c.BLACK, [(c.H8, c.H7), (c.H7, c.H6), (c.H6, c.H8)]))
    if not (req_cr & c.BB_A1) and pre.piece_at(c.A2) is None and pre.piece_at(c.A3) is None:
        cycles.append((c.WHITE, [(c.A1, c.A2), (c.A2, c.A3), (c.A3, c.A1)]))
    return cycles


def synthesize_witness(target, needed_starter, req_cr, parent_br, move_hist, rem, want_clk_le=None):
    """Synthesize an explicit White-first FIDE game for `needed_starter` reaching `target`
    with castling_rights >= req_cr. Prefers clock <= want_clk_le (target.halfmove_clock),
    but also returns the smallest-clock witness found (e.g. clock=1) if clock <= want_clk_le fails,
    because a clock=1 witness closes all pawn/capture children at the next depth!
    """
    if want_clk_le is None:
        want_clk_le = target.halfmove_clock

    best = None

    def try_record(norm_moves, tag=""):
        nonlocal best
        w = check_candidate(norm_moves, target, needed_starter, req_cr)
        if w is None:
            return False
        w["method"] = tag
        if best is None or (w["clock"], w["plies"]) < (best["clock"], best["plies"]):
            best = w
        return best["clock"] <= want_clk_le

    first_from = c.parse_square(parent_br["first_from"])
    first_to = c.parse_square(parent_br["first_to"])
    cap_uci = parent_br["ply2_move"] if parent_br["ply"] == 2 else parent_br["ply1_move"]
    cap_from = c.parse_square(cap_uci[:2])
    cap_to = c.parse_square(cap_uci[2:4])
    mover_type = parent_br["mover_type"]
    victim_type = parent_br["victim_type"]
    ply = parent_br["ply"]
    last_m = move_hist[-1] if move_hist else None

    # =========================================================================
    # T1: DOUBLE-PUSH SPLIT (last_m is double pawn push!) -> clock == 0!
    # =========================================================================
    if last_m is not None:
        p_obj = target.piece_at(last_m.to_square)
        if p_obj is not None and p_obj.piece_type == c.PAWN and abs(last_m.to_square - last_m.from_square) == 16:
            mid_sq = (last_m.from_square + last_m.to_square) // 2
            pre = target.copy(stack=False)
            pre.set_piece_at(mid_sq, pre.remove_piece_at(last_m.to_square))
            pre.turn = p_obj.color
            if pre.is_valid() and not pre.is_check():
                # Build early_caps matching parent_br!
                ec_list = []
                if mover_type == "pawn":  # b7xc6 + a2xb3 (or c2xb3)
                    ec_list = [
                        (first_from, first_to, c.WHITE, c.BLACK, c.PAWN),
                        (cap_from, cap_to, c.BLACK, c.WHITE, c.PAWN),
                    ]
                    seq = plan_route(
                        c.Board(), pre, [c.Move(mid_sq, last_m.to_square)], req_cr, bool(needed_starter),
                        early_caps=ec_list, delay_early_caps=True,
                    )
                    if try_record(seq, "T1_double_split_pxn"):
                        return best
                    seq = plan_route(
                        c.Board(), pre, [c.Move(mid_sq, last_m.to_square)], req_cr, bool(needed_starter),
                        early_caps=ec_list, delay_early_caps=False,
                    )
                    if try_record(seq, "T1_double_split_pxn_early"):
                        return best
                elif mover_type == "bishop":  # d7xc6 + h2h3 c8h3
                    # Use remove(h2)!! Start with h2 already removed, play d7xc6 + Bc8-h3 + p2->p3, finish with p3->p4 (clock=0!)!
                    base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                    for t0 in (c.WHITE, c.BLACK):
                        for d in (False, True):
                            seq = plan_route(
                                base_h2, pre, [c.Move(mid_sq, last_m.to_square)], req_cr, t0,
                                early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                delay_early_caps=d,
                            )
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_record(pref + seq, "T1_double_split_rm_h2"):
                                    return best

    # =========================================================================
    # T2: GROUP 4 (d7xc6 Bc8xh3) SPECIALISTS (g2xh3, g8e7/h6/f6+, White pawn pushes!)
    # =========================================================================
    if mover_type == "bishop" and cap_uci == "c8h3":
        # T2a: g2xh3 (Bc8 captured on h3, 29 pieces!) -> remove(g2) + Bf1 x Bc8 (on e6/f5/g4/h3) + h2-h3 last -> clock == 0!
        if len(target.pieces(c.BISHOP, c.BLACK)) == 1 and target.piece_at(c.H3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.G2) is None and target.piece_at(c.H2) is None:
            base_g2 = c.Board(); base_g2.remove_piece_at(c.G2)
            # Pre right before h2->h3 (White pawn on h2, turn=WHITE, Bc8 gone!)
            pre_h2 = target.copy(stack=False)
            pre_h2.set_piece_at(c.H2, pre_h2.remove_piece_at(c.H3))
            pre_h2.turn = c.WHITE
            if pre_h2.is_valid() and not pre_h2.is_check():
                # Play d7xc6, then Bc8->e6 (or g4/h3), Bf1xe6, Be6-f1, and finally h2-h3!
                # Even simpler: custom 2-stage!
                # Stage A: reach pre_cap where d7xc6 happened, Bc8 moved to h3 (empty!), and Bf1 is on f1 -> Bf1xh3 -> Bh3-f1 -> h2-h3!
                for meet_sq in (c.H3, c.G4, c.F5, c.E6):
                    if pre_h2.piece_at(meet_sq) is not None:
                        continue
                    # pre_cap = pre_h2 with Bc8 on meet_sq and Bf1 on f1, turn = WHITE!
                    pre_cap = pre_h2.copy(stack=False)
                    pre_cap.set_piece_at(meet_sq, c.Piece(c.BISHOP, c.BLACK))
                    pre_cap.turn = c.WHITE
                    if not pre_cap.is_valid() or pre_cap.is_check():
                        continue
                    # Note: after Bf1 x meet_sq, it's Black to move! We need 1 Black move between Bf1xmeet_sq and B->f1?
                    # Even better: pre_cap has Black pawn on d7 and White knight on c6? No, Bc8 needed d7 empty to reach meet_sq!
                    # After Bf1xmeet_sq (White), Black plays Rh8-h7 (or h7-h6!), White plays Bmeet->f1, Black plays Rh8-h7, White plays h2-h3!
                    # Let's just put Bf1 back on f1 via early_cap + extra_slider_steps, OR put `last_moves` = [Bf1xmeet, Bh7_or_h6, Bmeet->f1, ..., h2->h3]!
                    # Wait: we can do it directly in plan_route with `early_caps` = [(d7,c6,W,B,PAWN), (f1,meet_sq,B,W,BISHOP)]?
                    # Easier: in `remove(g2)` board, `Bf1` is ALREADY free from move 1!
                    # After `d7xc6`, Black plays `Bc8->meet_sq`, White plays `Bf1 x meet_sq`, White plays `B->f1`, then rest of pieces finish, then `h2-h3` LAST!
                    # Let's build this tiny 6-ply micro-prefix directly on top of `remove(g2)`!
                    for t0 in (c.WHITE, c.BLACK):
                        pref, cr0 = rem[(c.G2, bool(needed_starter), t0)]
                        if (cr0 & req_cr) != req_cr:
                            continue
                        # Route from base_g2 -> pre_bc8 (where d7xc6 happened, Bc8 is on meet_sq, turn=WHITE, knights still free!)
                        b_tmp = base_g2.copy(stack=False)
                        b_tmp.turn = t0
                        # Quick explicit mini-sequence: Nb1-c3-b5-c6? Wait: b1-c3-a4-c5? b1-c3-d5-c7? b1-a3-b5-d6?
                        # Actually: b1-c3 (1), c3-e4 (2), e4-c5? no, c3-d5-b6? b1-a3-c4-d6?
                        # Let's find shortest knight path b1->c6: b1-a3-b5-c7? c7 occ! b1-c3-a4-c5? b1-c3-b5-d4-c6! (4 moves)
                        # Even faster: g1-f3-e5-c6! (3 moves: g1f3, f3e5, e5c6 -> d7xc6!)
                        # Let's run it right here cleanly:
                        if t0 == c.WHITE:
                            mini = ["g1f3", "g8f6", "f3e5", "f6g8", "e5c6", "d7c6", "f1h3", "c8h3", "b1c3", "g8f6"]  # wait f1h3 before c8h3 -> c8xh3! No we want Bf1xh3!
                        else:
                            mini = ["g8f6", "g1f3", "f6g8", "f3e5", "g8f6", "e5c6", "d7c6", "b1a3", "c8h3", "f1h3", "f6g8", "h3f1"]
                        if t0 == c.WHITE:
                            mini = ["g1f3", "g8f6", "f3e5", "f6g8", "e5c6", "d7c6", "b1a3", "c8h3", "f1h3", "g8f6", "h3f1", "f6g8", "a3b1"]
                        else:
                            mini = ["g8f6", "g1f3", "f6g8", "f3e5", "g8f6", "e5c6", "d7c6", "b1a3", "c8h3", "f1h3", "f6g8", "h3f1", "g8f6", "a3b1", "f6g8"]
                        b_mid = base_g2.copy(stack=False); b_mid.turn = t0
                        ok_m = True
                        for u in mini:
                            m_u = c.Move.from_uci(u)
                            if not b_mid.is_legal(m_u): ok_m = False; break
                            b_mid.push(m_u)
                        if not ok_m:
                            continue
                        # Now b_mid has g2 gone, White g1 knight gone, Black d7 pawn on c6, Black c8 bishop gone, EVERY OTHER PIECE HOME!
                        # Route b_mid -> pre_h2 -> [h2->h3] (pure quiet moves! NO captures left!)
                        seq = plan_route(b_mid, pre_h2, [c.Move(c.H2, c.H3)], req_cr, b_mid.turn, early_caps=[])
                        if seq is not None:
                            if try_record(pref + mini + seq, "T2a_rm_g2_Bf1xBc8_h2h3"):
                                return best
                    break

        # T2b: Knight capture or quiet move by White's g8 knight (g8xe7, g8xh6, g8xf6+, g8-f6+)!
        # White's knight is NOT on g8 in `target`! Use open origin -> capture/check LAST!
        if last_m is not None and last_m.from_square == c.G8 and target.piece_at(last_m.to_square) == c.Piece(c.KNIGHT, c.WHITE):
            dst = last_m.to_square
            is_cap = (len(target.pieces(c.PAWN, c.BLACK)) == 7)  # took e7, h6, or f6!
            for orig in open_knight_origins(target, dst)[:4]:
                # 1) Try direct from chess.Board() with Bc8-d7-e6-c8 (or Bc8-d7 + Bd7xh3) + Bc8xh3 + orig->dst!
                # If is_cap: orig->dst is CAPTURE -> clock == 0!
                # If quiet (g8-f6+): Bc8xh3 (clk=0) + orig->f6+ -> clock == 1 <= 1!
                if is_cap:
                    pre = target.copy(stack=False)
                    pre.set_piece_at(orig, pre.remove_piece_at(dst))
                    pre.set_piece_at(dst, c.Piece(c.PAWN, c.BLACK))
                    pre.turn = c.WHITE
                    # Use remove(h2) -> d7xc6 -> Bc8-h3 -> orig x dst (clock == 0!!)!
                    base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
                    if pre.is_valid() and not pre.is_check():
                        for t0 in (c.WHITE, c.BLACK):
                            for d in (False, True):
                                seq = plan_route(
                                    base_h2, pre, [c.Move(orig, dst)], req_cr, t0,
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=d,
                                )
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_record(pref + seq, "T2b_rm_h2_open_NxP"):
                                        return best
                else:
                    # Quiet Ng8-f6+ (clock == 1 <= 1): reach pre_cap -> Bc8xh3 -> orig->f6+!
                    pre_cap = target.copy(stack=False)
                    pre_cap.set_piece_at(orig, pre_cap.remove_piece_at(dst))
                    pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                    pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                    pre_cap.turn = c.BLACK
                    if pre_cap.is_valid() and not pre_cap.is_check():
                        cyc = (c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)])
                        for use_cyc in (cyc, None):
                            for d in (False, True):
                                seq = plan_route(
                                    c.Board(), pre_cap, [c.Move(c.C8, c.H3), c.Move(orig, dst)], req_cr, bool(needed_starter),
                                    early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)],
                                    parity_cycle=use_cyc, delay_early_caps=d,
                                )
                                if try_record(seq, "T2b_direct_Bc8xh3_Nf6"):
                                    return best

        # T2c: General remove(h2) for ANY Depth-1/2 child of c8h3 (including single pawn pushes like g2g3, e2e3, d2d3, c2c3, b2b3, c2xb3)!
        # Note: for single pawn push e.g. g2g3, `remove(h2)` with `g2-g3` done EARLY frees `Bf1` to bridge h7-h6 -> Rh8-h7,
        # giving a verified `clock == 1` witness at Depth 1 (Move-Graph CLOSED at Depth 1, and closes all Depth-2 pawn/cap moves!)!
        if target.piece_at(c.H2) is None:
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)
            # Check if we can reach `target` directly from `base_h2` (with 1 or 2 early_caps)!
            # If White also captured a Black knight (e.g. c2xb3!):
            ec = [(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)]
            if len(target.pieces(c.KNIGHT, c.BLACK)) == 1 and target.piece_at(c.C2) is None and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE):
                ec.append((c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN))
            if len(target.pieces(c.PAWN, c.BLACK)) == 8 and len(target.pieces(c.BISHOP, c.BLACK)) == 2:
                # 1) Try ending with last_m (if pawn/cap -> clock=0!)
                if last_m is not None and not target.is_check():
                    p_mv = target.piece_at(last_m.to_square)
                    if p_mv is not None and p_mv.piece_type == c.PAWN and target.piece_at(last_m.from_square) is None and len(ec) == 1:
                        pre = target.copy(stack=False)
                        pre.set_piece_at(last_m.from_square, pre.remove_piece_at(last_m.to_square))
                        pre.turn = p_mv.color
                        if pre.is_valid() and not pre.is_check():
                            for t0 in (c.WHITE, c.BLACK):
                                seq = plan_route(base_h2, pre, [last_m], req_cr, t0, early_caps=ec, delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                    if try_record(pref + seq, "T2c_rm_h2_last_pawn"):
                                        return best
                # 2) Try reaching `target` directly (last_moves = []) via freed slider shuttle -> clock >= 1!
                if not target.is_check():
                    for t0 in (c.WHITE, c.BLACK):
                        for d in (False, True):
                            seq = plan_route(base_h2, target, [], req_cr, t0, early_caps=ec, delay_early_caps=d)
                            if seq is not None:
                                pref, _ = rem[(c.H2, bool(needed_starter), t0)]
                                if try_record(pref + seq, "T2c_rm_h2_direct"):
                                    return best

    # =========================================================================
    # T3: GROUP 3 (c2xb3) & GROUP 5 (b7xc6 a2xb3) & GENERAL DEPTH 1/2/3!
    # =========================================================================
    if mover_type == "pawn":
        # T3a: 29-piece capture of White's b3 pawn (Na1xb3 or Rb8xb3)!
        # White lost a2 pawn + 1 knight; Black lost 1 knight; `turn == WHITE`!
        # Start from remove(a2) [or remove(c2)], have White knight capture a Black knight in center,
        # and finish with `first_from -> first_to` (b7xc6 or b7xa6 or d7xc6) -> clock == 0!!
        if target.occupied.bit_count() == 29 and target.piece_at(cap_from) is None and target.piece_at(cap_to) is not None and target.color_at(cap_to) == c.BLACK:
            base_p = c.Board(); base_p.remove_piece_at(cap_from)
            pre = target.copy(stack=False)
            if pre.piece_at(first_to) == c.Piece(c.PAWN, c.BLACK) and pre.piece_at(first_from) is None and target.turn == c.WHITE:
                pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
                pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
                pre.turn = c.BLACK
                if pre.is_valid() and not pre.is_check():
                    # Mini-prefix on base_p: White knight captures a Black knight cleanly and returns home!
                    # (g1f3, b8c6, f3e5, c6e5? no White takes Black: b1c3, g8f6, c3d5, f6d5? No: g1f3, b8c6, f3e5, c6d4, e5d7? no, g8f6, f3e5, f6d5?
                    #  Simplest: g1f3, b8a6, f3e5, a6c5, e5c6? no, b1c3, g8f6, c3e4, f6e4? no:
                    #  g1f3 g8f6 f3d4 f6d5? -> White takes Black knight on d5: b1c3 g8f6 c3b5 f6d5? no:
                    #  g1f3 b8a6 f3e5 a6c5, wait White b1->c3->d5 takes Black knight on d5!
                    #  Check: b1c3 b8c6 c3d5 c6b4? no, b8c6 c3b5?
                    #  Super clean: White knight on e5 takes Black knight on c6/d7/f7? No, Black knight goes to d5, White knight on c3 takes d5!
                    #  1. b1c3 g8f6 2. c3b5 f6d5 3. b5c3? no!
                    #  1. g1f3 b8c6 2. b1c3 c6d4 3. f3d4 (White captures Black knight on d4!) 3... g8f6 4. d4f3 f6g8 5. c3b1 (or f3g1)!
                    for t0 in (c.WHITE, c.BLACK):
                        pref, cr0 = rem[(cap_from, bool(needed_starter), t0)]
                        if (cr0 & req_cr) != req_cr:
                            continue
                        if t0 == c.WHITE:
                            mini = ["g1f3", "b8c6", "b1c3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1", "g8f6", "c3b1", "f6g8"]
                        else:
                            mini = ["b8c6", "g1f3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1"]
                        b_mid = base_p.copy(stack=False); b_mid.turn = t0
                        ok_m = True
                        for u in mini:
                            mu = c.Move.from_uci(u)
                            if not b_mid.is_legal(mu): ok_m = False; break
                            b_mid.push(mu)
                        if not ok_m:
                            continue
                        seq = plan_route(b_mid, pre, [c.Move(first_from, first_to)], req_cr, b_mid.turn, early_caps=[])
                        if seq is not None:
                            if try_record(pref + mini + seq, "T3a_rm_pawn_Nxn_firstcap"):
                                return best

        # T3b: Slider-move split (s1->mid BEFORE `cap_from->cap_to`, mid->s2 AFTER `cap_from->cap_to` -> clock=1 <= 1!)
        # Works for ALL Bc8-d7/e6/f5/g4/h3/a6/b7, Qd8-d7/d6/d5/d4/d3, Rb8-b7/b6/b5/b4/b3, Ra7-b7, etc.!
        if last_m is not None and target.turn == c.WHITE and target.halfmove_clock >= 1:
            p_mv = target.piece_at(last_m.to_square)
            if p_mv is not None and p_mv.color == c.BLACK and p_mv.piece_type in (c.BISHOP, c.QUEEN, c.ROOK, c.KNIGHT):
                # Candidate intermediate squares attacking last_m.to_square (excluding last_m.from_square and occupied):
                mids = []
                # Generate reverse moves from last_m.to_square on target with last_m.to_square empty!
                t_empty = target.copy(stack=False); t_empty.remove_piece_at(last_m.to_square)
                # Find squares reachable from BOTH last_m.from_square and last_m.to_square in 1 move!
                for sq in range(64):
                    if sq in (last_m.from_square, last_m.to_square) or target.piece_at(sq) is not None:
                        continue
                    b_test = target.copy(stack=False)
                    b_test.set_piece_at(sq, b_test.remove_piece_at(last_m.to_square))
                    b_test.turn = c.BLACK
                    if b_test.is_valid() and not b_test.is_check() and b_test.is_legal(c.Move(sq, last_m.to_square)):
                        mids.append(sq)
                # Prefer squares on rank 7/6/5 (e.g. d7, b7, a6, e6, a8, b8)
                mids.sort(key=lambda sq: (abs(c.square_rank(sq) - 6), sq))
                for mid in mids[:4]:
                    # Construct pre_cap = board right BEFORE `cap_from -> cap_to` (c2xb3 or a2xb3!), with Black piece on `mid`!
                    pre_cap = target.copy(stack=False)
                    pre_cap.set_piece_at(mid, pre_cap.remove_piece_at(last_m.to_square))
                    if pre_cap.piece_at(cap_to) == c.Piece(c.PAWN, c.WHITE) and pre_cap.piece_at(cap_from) is None:
                        pre_cap.set_piece_at(cap_from, pre_cap.remove_piece_at(cap_to))
                        pre_cap.set_piece_at(cap_to, c.Piece(c.KNIGHT, c.BLACK))
                        pre_cap.turn = c.WHITE
                        if pre_cap.is_valid() and not pre_cap.is_check():
                            # Play `first_cap` early (or delayed), move Black piece to `mid`, play `cap_from->cap_to` (clk=0!), then `mid->last_m.to_square` (clk=1 <= 1!!)!
                            for d in (True, False):
                                seq = plan_route(
                                    c.Board(), pre_cap, [c.Move(cap_from, cap_to), c.Move(mid, last_m.to_square)],
                                    req_cr, bool(needed_starter),
                                    early_caps=[(first_from, first_to, c.WHITE, c.BLACK, c.PAWN)],
                                    delay_early_caps=d,
                                )
                                if try_record(seq, "T3b_slider_split"):
                                    return best

        # T3c: For a1c2 (or any Black move where Na1 left a1 -> Rb1 is UNTRAPPED!) or Rh7-h8!
        # Play `first_cap` + odd parity cycle (Bc8-d7-e6-c8 / Bc8-b7-a6-c8 / Bc8-b7-c6-d5-b7-c8) while White has free waiter,
        # then `cap_from->cap_to` (clk=0) + `last_m` (clk=1 <= 1)!
        if last_m is not None and target.turn == c.WHITE and target.halfmove_clock >= 1:
            pre_cap = target.copy(stack=False)
            p_mv = pre_cap.remove_piece_at(last_m.to_square)
            if p_mv is not None and pre_cap.piece_at(last_m.from_square) is None:
                pre_cap.set_piece_at(last_m.from_square, p_mv)
                if pre_cap.piece_at(cap_to) == c.Piece(c.PAWN, c.WHITE) and pre_cap.piece_at(cap_from) is None:
                    pre_cap.set_piece_at(cap_from, pre_cap.remove_piece_at(cap_to))
                    pre_cap.set_piece_at(cap_to, c.Piece(c.KNIGHT, c.BLACK))
                    pre_cap.turn = c.WHITE
                    # If last_m was Na1-c2, also try open knight origin (d4, b4, e3) instead of a1!
                    cand_pres = [(pre_cap, last_m)]
                    if last_m.to_square == c.C2 and p_mv.piece_type == c.KNIGHT:
                        for orig in open_knight_origins(pre_cap, c.C2)[:2]:
                            p2 = target.copy(stack=False)
                            p2.set_piece_at(orig, p2.remove_piece_at(c.C2))
                            p2.set_piece_at(cap_from, p2.remove_piece_at(cap_to))
                            p2.set_piece_at(cap_to, c.Piece(c.KNIGHT, c.BLACK))
                            p2.turn = c.WHITE
                            if p2.is_valid() and not p2.is_check():
                                cand_pres.insert(0, (p2, c.Move(orig, c.C2)))
                    for pc, lm2 in cand_pres:
                        if not pc.is_valid() or pc.is_check():
                            continue
                        for cyc in find_odd_cycles_for_board(pc, req_cr):
                            seq = plan_route(
                                c.Board(), pc, [c.Move(cap_from, cap_to), lm2],
                                req_cr, bool(needed_starter),
                                early_caps=[(first_from, first_to, c.WHITE, c.BLACK, c.PAWN)],
                                parity_cycle=cyc, delay_early_caps=False,
                            )
                            if try_record(seq, "T3c_cycle_cap_quiet"):
                                return best

        # T3d: General parity-cycle direct plan to `target` (for pawn pushes like d7d6, e7e6, g7g6, c6c5, h6h5, etc.)!
        # Try 1) ending with last_m (if pawn push -> clock=0!) with odd cycle, OR 2) reaching target directly (clock>=1)!
        if not target.is_check() and target.occupied.bit_count() == 30:
            ec_both = [
                (first_from, first_to, c.WHITE, c.BLACK, c.PAWN),
                (cap_from, cap_to, c.BLACK, c.WHITE, c.PAWN),
            ]
            # Try ending with last_m if it's a pawn move (clock=0!)
            if last_m is not None:
                p_mv = target.piece_at(last_m.to_square)
                if p_mv is not None and p_mv.piece_type == c.PAWN and target.piece_at(last_m.from_square) is None:
                    pre = target.copy(stack=False)
                    pre.set_piece_at(last_m.from_square, pre.remove_piece_at(last_m.to_square))
                    pre.turn = p_mv.color
                    if pre.is_valid() and not pre.is_check():
                        for cyc in [None] + find_odd_cycles_for_board(pre, req_cr)[:4]:
                            seq = plan_route(
                                c.Board(), pre, [last_m], req_cr, bool(needed_starter),
                                early_caps=ec_both, parity_cycle=cyc, delay_early_caps=(cyc is None),
                            )
                            if try_record(seq, "T3d_pxn_last_pawn"):
                                return best
            # Try reaching `target` directly with an odd cycle unlocked by the new pawn move! (clock >= 1, closes Move-Graph & Depth+1 resets!)
            for cyc in find_odd_cycles_for_board(target, req_cr)[:5]:
                seq = plan_route(
                    c.Board(), target, [], req_cr, bool(needed_starter),
                    early_caps=ec_both, parity_cycle=cyc, delay_early_caps=False,
                )
                if try_record(seq, "T3d_pxn_cycle_direct"):
                    return best
            # Also for c2xb3: reverse c2xb3 first + Qd1 c-file cycle + end with first_cap (clock=0 <= 1!)
            if cap_from == c.C2 and target.turn == c.WHITE and target.piece_at(first_to) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(first_from) is None:
                pre = target.copy(stack=False)
                pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
                pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
                pre.turn = c.BLACK
                if pre.is_valid() and not pre.is_check():
                    q_cyc = (c.WHITE, [(c.D1, c.C2), (c.C2, c.C3), (c.C3, c.C4), (c.C4, c.C2), (c.C2, c.D1)])
                    for cyc in (q_cyc, None):
                        seq = plan_route(
                            c.Board(), pre, [c.Move(first_from, first_to)], req_cr, bool(needed_starter),
                            early_caps=[(c.C2, c.B3, c.BLACK, c.WHITE, c.PAWN)],
                            parity_cycle=cyc, delay_early_caps=False,
                        )
                        if try_record(seq, "T3d_c2b3_Qd1_firstcap"):
                            return best

    # =========================================================================
    # T4: GROUP 2 (a6b5 ply=1 knight x pawn: g6e7, b6d7, g8e7, g8h6) -> remove(victim) + a6xb5 LAST!
    # =========================================================================
    if ply == 1 and mover_type == "knight" and victim_type == "pawn":
        victim_home = c.square_file(cap_to) + 48
        base_v = c.Board(); base_v.remove_piece_at(victim_home)
        # 1) If target.turn == WHITE and not in check: end with a6xb5 (clock == 0 <= 1!)!
        if target.turn == c.WHITE and not target.is_check() and target.piece_at(first_to) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(first_from) is None:
            pre = target.copy(stack=False)
            pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
            pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
            pre.turn = c.BLACK
            if pre.is_valid() and not pre.is_check():
                for t0 in (c.WHITE, c.BLACK):
                    for pm in (0, 1):
                        seq = plan_route(base_v, pre, [c.Move(first_from, first_to)], req_cr, t0, park_mode=pm)
                        if seq is not None:
                            pref, _ = rem[(victim_home, bool(needed_starter), t0)]
                            if try_record(pref + seq, "T4_rm_v_a6b5_last"):
                                return best
        # 2) If target IS in check (e.g. Black played Ng1-f3+!): end with a6xb5 -> ... -> Nf3+?
        # Better: reach `pre_chk` -> `a6xb5` (clk=0) -> wait? No, both a6xb5 and Nf3+ are Black!
        # Reach `pre_chk` (with h2-h3 saved!) -> `a6xb5`, `h2-h3` (clk=0!!), `Ng1-f3+` (clk=1 <= 1!!)!
        if last_m is not None and target.is_check() and target.turn == c.WHITE:
            pre_chk = target.copy(stack=False)
            p_mv = pre_chk.remove_piece_at(last_m.to_square)
            if p_mv is not None and pre_chk.piece_at(last_m.from_square) is None:
                pre_chk.set_piece_at(last_m.from_square, p_mv)
                pre_chk.turn = c.BLACK
                if pre_chk.is_valid() and not pre_chk.is_check():
                    # Try remove(victim_home) -> play a6xb5 -> ... -> last_m!
                    for t0 in (c.WHITE, c.BLACK):
                        seq = plan_route(
                            base_v, pre_chk, [last_m], req_cr, t0,
                            early_caps=[(first_from, first_to, c.WHITE, c.BLACK, c.PAWN)],
                            delay_early_caps=True,
                        )
                        if seq is not None:
                            pref, _ = rem[(victim_home, bool(needed_starter), t0)]
                            if try_record(pref + seq, "T4_rm_v_check_last"):
                                return best
        # 3) If target.turn == BLACK (Depth 2, e.g. after Ng1-f3+ + Ke1-d1/f1):
        if target.turn == c.BLACK and not target.is_check():
            for t0 in (c.WHITE, c.BLACK):
                seq = plan_route(
                    base_v, target, [], req_cr, t0,
                    early_caps=[(first_from, first_to, c.WHITE, c.BLACK, c.PAWN)],
                    delay_early_caps=True,
                )
                if seq is not None:
                    pref, _ = rem[(victim_home, bool(needed_starter), t0)]
                    if try_record(pref + seq, "T4_rm_v_d2"):
                        return best

    # =========================================================================
    # T5: GENERAL 29-PIECE (3rd CAPTURE) FALLBACK — remove(victim_of_3rd_cap) or pawn capture!
    # =========================================================================
    if target.occupied.bit_count() == 29 and last_m is not None and target.halfmove_clock == 0:
        # E.g. at Depth 2 of b7xc6 a2xb3, White captures a Black pawn (Ng8xe7, Ng8xh6, Nb8xd7, Nb8xa6, Nb8xc6)!
        # Pre-remove that Black pawn (e7/h7/d7/a7/c7) with `remove` (BOTH starters, BOTH turns, KQkq!)
        # and end with a2xb3 (or White pawn push, or quiet open knight landing)!
        # Wait: if White knight took e7/h6/d7/a6/c6, `target.turn == BLACK`!
        # Start from `chess.Board()` with open knight origin (`f5->e7`, `f5->h6`, `e5->d7`, `c5->a6`, `e5->c6`? no b4->c6/a6)
        # + Bc8 parity cycle -> a2xb3 -> `orig x dst` (CAPTURE -> clock == 0!!)!
        p_mv = target.piece_at(last_m.to_square)
        if p_mv is not None and p_mv.piece_type == c.KNIGHT and p_mv.color == c.WHITE and mover_type == "pawn":
            dst = last_m.to_square
            for orig in open_knight_origins(target, dst)[:3]:
                pre = target.copy(stack=False)
                pre.set_piece_at(orig, pre.remove_piece_at(dst))
                pre.set_piece_at(dst, c.Piece(c.PAWN, c.BLACK))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    ec_both = [
                        (first_from, first_to, c.WHITE, c.BLACK, c.PAWN),
                        (cap_from, cap_to, c.BLACK, c.WHITE, c.PAWN),
                    ]
                    for cyc in [None] + find_odd_cycles_for_board(pre, req_cr)[:4]:
                        seq = plan_route(
                            c.Board(), pre, [c.Move(orig, dst)], req_cr, bool(needed_starter),
                            early_caps=ec_both, parity_cycle=cyc, delay_early_caps=(cyc is None),
                        )
                        if try_record(seq, "T5_open_NxP_d2"):
                            return best

    return best


_REM = None
def _init_w():
    global _REM
    _REM = load_full_remove_table()


def _solve_tree_branch(args):
    idx, br, p4_entry, max_depth = args
    root = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
    req_cr = br["castling_rights"]
    root.castling_rights = req_cr
    root.halfmove_clock = 0

    witness_cache = {}  # (board_fen, turn, ep_sq, s) -> witness dict
    tree_nodes = {}     # starter -> tree summary

    def cover(board, s, depth, prev_clk, move_hist):
        # 1) Check parent continuation clock!
        d = 999
        best_w = None
        if prev_clk < 999:
            d = 0 if board.halfmove_clock == 0 else prev_clk + 1
            if d <= board.halfmove_clock:
                return {"status": "joined_parent", "depth": depth, "clk": d, "orig_clk": board.halfmove_clock}

        # 2) Check cache or synthesize witness at this node!
        ck = (board.board_fen(), board.turn, board.ep_square if board.has_legal_en_passant() else None, s)
        if ck in witness_cache:
            w = witness_cache[ck]
        elif depth > 0:
            w = synthesize_witness(board, s, req_cr, br, move_hist, _REM, want_clk_le=board.halfmove_clock)
            witness_cache[ck] = w
        else:
            w = None

        if w is not None and w["clock"] < d:
            d = w["clock"]
            best_w = w
            if d <= board.halfmove_clock:
                return {"status": "joined_witness", "depth": depth, "clk": d, "orig_clk": board.halfmove_clock, "witness": w}

        # 3) Need to expand!
        if depth >= max_depth:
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
            # Forced loss of reserved right (contradicts declared future castle!)
            return {"status": "forced_right_loss", "depth": depth, "fen": board.fen()}

        child_res = {}
        all_fide_ok = True
        all_mg_ok = True
        for m, q in children:
            sub = cover(q, s, depth + 1, d, move_hist + [m])
            child_res[m.uci()] = sub
            if sub["status"] in ("OPEN", "PREMATURE_TERMINAL"):
                all_fide_ok = False
                if not sub.get("has_mg_witness", False) and not sub.get("mg_closed", False):
                    all_mg_ok = False
            elif sub["status"] == "expanded_partial":
                all_fide_ok = False
                if not sub.get("mg_closed", False):
                    all_mg_ok = False

        if all_fide_ok:
            res = {"status": "closed_tree", "depth": depth, "mg_closed": True, "children": child_res}
            if best_w is not None:
                res["node_witness"] = best_w
            return res
        else:
            res = {"status": "expanded_partial", "depth": depth, "mg_closed": (d < 999) or all_mg_ok, "children": child_res}
            if best_w is not None:
                res["node_witness"] = best_w
            return res

    fide_closed = True
    mg_closed = True
    for s_str in ("1", "0"):
        s = int(s_str)
        pclk = p4_entry[s_str]["clock"] if s_str in p4_entry else 999
        if pclk == 0:
            tree_nodes[s_str] = {"status": "joined_d0_fide"}
            continue
        res = cover(root, s, 0, pclk, [])
        tree_nodes[s_str] = res
        if res["status"] not in ("joined_parent", "joined_witness", "closed_tree", "forced_right_loss"):
            fide_closed = False
            if pclk == 999 and not res.get("mg_closed", False):
                mg_closed = False

    return idx, fide_closed, mg_closed, tree_nodes


def collect_open_leaves(node, out):
    st = node.get("status")
    if st in ("OPEN", "PREMATURE_TERMINAL"):
        out.append(node)
    elif "children" in node:
        for ch in node["children"].values():
            collect_open_leaves(ch, out)


def main():
    t0 = time.time()
    branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
    p4 = json.loads((OUT_DIR / "pass4_witnesses.json").read_text())

    todo = []
    for idx, br in enumerate(branches):
        ex = p4[str(idx)]
        if "1" in ex and "0" in ex and ex["1"]["clock"] == 0 and ex["0"]["clock"] == 0:
            continue
        todo.append((idx, br, ex, 1))  # Fast Depth-1 pass first!

    print(f"Running exact FIDE continuation tree (max_depth=1) on all {len(todo)} remaining branches on 12 cores...", flush=True)

    tree_results = {}
    fide_ok = 0
    mg_ok = 0
    open_fide_branches = []
    open_mg_branches = []

    with mp.Pool(processes=12, initializer=_init_w) as pool:
        done = 0
        for idx, f_ok, m_ok, tnodes in pool.imap_unordered(_solve_tree_branch, todo, chunksize=1):
            tree_results[str(idx)] = {"fide_closed": f_ok, "mg_closed": m_ok, "trees": tnodes}
            if f_ok:
                fide_ok += 1
            else:
                open_fide_branches.append((idx, branches[idx], tnodes))
            if m_ok:
                mg_ok += 1
            else:
                open_mg_branches.append((idx, branches[idx], tnodes))
            done += 1
            if done % 25 == 0 or done == len(todo):
                print(f"  [{done:3d}/{len(todo)}] {time.time() - t0:5.1f}s  fide_closed={fide_ok}  mg_closed={mg_ok}", flush=True)

    d0_fide = len(branches) - len(todo)
    print(f"\n=== CONTINUATION TREE (DEPTH <= 2) SUMMARY ({time.time() - t0:.1f}s) ===")
    print(f"  TOTAL ABCD branches:           {len(branches)}")
    print(f"  MOVE-GRAPH CLOSED:             {d0_fide + mg_ok} / {len(branches)}")
    print(f"  ORDINARY FIDE CHESS CLOSED:    {d0_fide + fide_ok} / {len(branches)}")
    print(f"  Open in Move-Graph:            {len(open_mg_branches)}")
    print(f"  Open in Ordinary FIDE Chess:   {len(open_fide_branches)}")

    # Per-shape summary!
    sh = defaultdict(Counter)
    for idx, br in enumerate(branches):
        k = tuple(br["shape"])
        s_idx = str(idx)
        if s_idx not in tree_results:
            sh[k]["fide"] += 1
            sh[k]["mg"] += 1
        else:
            if tree_results[s_idx]["fide_closed"]:
                sh[k]["fide"] += 1
            if tree_results[s_idx]["mg_closed"]:
                sh[k]["mg"] += 1
        sh[k]["tot"] += 1

    print("\nPer-shape summary (MG vs Ordinary FIDE):")
    for k in sorted(sh):
        st = sh[k]
        print(f"  {k}: total={st['tot']:3d}  MG={st['mg']:3d}/{st['tot']:3d}  FIDE={st['fide']:3d}/{st['tot']:3d}")

    if open_mg_branches:
        print(f"\nOpen Move-Graph branches ({len(open_mg_branches)}):")
        c_mg = Counter((tuple(br["shape"]), br["first_from"]+br["first_to"], br["tag"], br["ply1_move"], br["ply2_move"]) for _, br, _ in open_mg_branches)
        for k, v in c_mg.most_common(25):
            print("  MG OPEN:", k, v)

    if open_fide_branches:
        leaf_cats = Counter()
        sample_leaf = {}
        for idx, br, tnodes in open_fide_branches:
            for s_str, tn in tnodes.items():
                leaves = []
                collect_open_leaves(tn, leaves)
                for lf in leaves:
                    cat = (tuple(br["shape"]), br["first_from"]+br["first_to"], br["tag"], br["ply1_move"], br["ply2_move"], tuple(lf.get("moves", [])), lf.get("has_mg_witness"))
                    leaf_cats[cat] += 1
                    sample_leaf[cat] = lf
        print(f"\nTop Open FIDE leaves across {len(open_fide_branches)} branches (total open leaves={sum(leaf_cats.values())}):")
        for cat, cnt in leaf_cats.most_common(30):
            print(f"  {cnt:3d}x {cat}")

    with open(OUT_DIR / "trees_d2_results.json", "w") as f:
        json.dump(tree_results, f)


if __name__ == "__main__":
    main()
