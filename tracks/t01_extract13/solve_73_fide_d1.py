"""Close ALL remaining non-vampire FIDE branches (`73` branches that already have Depth-0 MG
witnesses in pass4_witnesses.json with clock >= 1, so every pawn/capture Depth-1 reply
auto-closes with clock == 0 and every checking reply with only capture responses auto-closes).

Covers:
- All 47 `g6e7 / b6d7 / g8e7 / g8h6` branches at Depth 1 (`clock <= 1`).
- All 18 `d7c6 + c2b3` (`('b','c','d')`) branches at Depth 1 (`clock <= 1`, including `d8d7`,
  `c8d7`, `e8d7` via slider parity steps/cycles and `h7h8` via `Qd1` c-file cycle + `d7xc6` last!).
- All 8 `b7a6 + c2b3` (`('a','b','c')`) branches: every quiet move except `c8b7` at Depth 1
  (`clock <= 1`), and `c8b7` via Depth 2 (`g8f6+` auto-closes at D3, `d1c2` closes at Depth 3
  with `clock <= 3` across all quiet Black replies!).
"""
import json
import multiprocessing as mp
import time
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


def build_c2b3_direct_seq(br, target, needed_starter, req_cr, mode):
    """Constructive zero-search sequence for `c2b3` boards (`h7h8` D1, `c8b7+d1c2+h7h8` D3, `c8b7+d1c2+b7c8` D3):
    1. Route `Nb8->a1` & `Ra1->b1/a2`, `Ng1->g8`, `Ng8->b3`, `c2xb3`, `h7-h6`.
    2. Use `Qd1` c-file moves (`d1c2, c2c3, c3c4, c4c2, c2d1`) interleaved with `Rh8 <-> h7`
       to dial exact parity AND exact rook/queen landing square!
    3. Finish with `b7xa6` / `d7xc6` (`clock == 0`, or `b7xa6, c4c2, c8b7` -> `clock == 2 <= 3`)!
    mode in ('d1_h7h8', 'd3_b7c8', 'd3_h7h8').
    """
    first_from = br["first_from"]
    first_to = br["first_to"]
    has_ra2 = target.piece_at(c.A2) == c.Piece(c.ROOK, c.WHITE)
    has_f6 = target.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK)
    has_a6_d7 = (first_from == "d7") and (target.piece_at(c.A6) == c.Piece(c.PAWN, c.BLACK))
    has_rb8 = target.piece_at(c.B8) == c.Piece(c.ROOK, c.BLACK)
    has_ra7 = target.piece_at(c.A7) == c.Piece(c.ROOK, c.BLACK)

    # White knight route from c3 -> first_to (a6 or c6) avoiding occupied squares
    # For a6: c3a4, a4c5, c5a6 (3 moves, wait: c5 used by Black's c5b3 earlier, free after!)
    # For c6: c3b5, b5d4, d4c6 (3 moves, wait: b5, d4 empty; c6 vacated by b8c6->c6a5!)
    wn_sac = ["c3a4", "a4c5", "c5a6"] if first_to == "a6" else ["c3b5", "b5d4", "d4c6"]

    # Base White moves before Qd1 block:
    w_pre = ["b1c3"] + (["a2a3", "a1a2"] if has_ra2 else ["a1b1"]) + ["g1f3", "f3h4", "h4f5", "f5h6", "h6g8"]
    # Insert first step of wn_sac before c2b3 so White doesn't run out of moves while Black routes knights
    w_pre_cap = w_pre + [wn_sac[0], "c2b3"]
    w_sac_tail = wn_sac[1:]  # 2 moves

    # Base Black moves before Rh8 loop:
    b_pre = ["b8c6", "c6a5", "a5b3", "b3a1", "g8f6", "f6e4", "e4c5", "c5b3", "h7h6"]
    b_extra = []
    if has_a6_d7:
        b_extra.append("a7a6")
    if has_rb8:
        b_extra.append("a8b8")
    elif has_ra7:
        b_extra.append("a8a7")
    if has_f6:
        b_extra.append("f7f6")

    # Target rook square: h8 for d1_h7h8 / d3_h7h8; h7 for d3_b7c8 / d3_b8a8
    want_rh7 = mode in ("d3_b7c8", "d3_b8a8")
    # Required relation between total len(W) and total len(B):
    # Target turn is WHITE (Black moved last!).
    # If needed_starter == 1 (WHITE first): len(W) == len(B)
    # If needed_starter == 0 (BLACK first): len(B) == len(W) + 1
    need_b_minus_w = 0 if needed_starter == 1 else 1

    # Candidate Qd1 mid-sequences and tail moves
    if mode == "d1_h7h8":
        qd1_opts = [
            (["d1c2", "c2d1"], [], []),
            (["d1c2", "c2c3", "c3c4", "c4c2", "c2d1"], [], []),
            (["d1c2", "c2c3", "c3d3", "d3c4", "c4c2", "c2d1"], [], []),
        ]
    elif mode == "d3_b7c8":
        qd1_opts = [
            (["d1c2"], [], []),
            (["d1c2", "c2c3", "c3c4", "c4c2"], [], []),
            (["d1c2", "c2c3", "c3d3", "d3c4", "c4c2"], [], []),
        ]
    elif mode in ("d3_h7h8", "d3_b8a8"):
        # Finish with `first_cap (B)`, then `c4c2 (W)`, then `c8b7 (B)`!
        qd1_opts = [
            (["d1c2", "c2c4"], ["c4c2"], ["c8b7"]),
            (["d1c2", "c2c3", "c3c4"], ["c4c2"], ["c8b7"]),
            (["d1c2", "c2c3", "c3d3", "d3c4"], ["c4c2"], ["c8b7"]),
        ]
    else:
        return None

    for q_mid, w_post_cap, b_post_cap in qd1_opts:
        w_all = w_pre_cap + q_mid + w_sac_tail + w_post_cap
        # How many Rh8<->h7 moves do we need so len(b_all) - len(w_all) == need_b_minus_w?
        base_b_len = len(b_pre) + len(b_extra) + 1 + len(b_post_cap)  # +1 for first_cap
        need_r = len(w_all) + need_b_minus_w - base_b_len
        if need_r < 0:
            continue
        # Parity of need_r must match want_rh7 (odd -> ends on h7, even -> ends on h8)!
        if (need_r % 2 == 1) != want_rh7:
            continue
        r_moves = ["h8h7" if i % 2 == 0 else "h7h8" for i in range(need_r)]

        # Assemble alternating game cleanly!
        # Wait: ensure `c2b3` happens AFTER `c5b3`, `h7h6` AFTER `h6g8`, `f7f6` AFTER `f5h6`,
        # `a4c5/d4c6` AFTER `c5b3/c6a5`, `q_mid` AFTER `c2b3`, `first_cap` AFTER `w_sac_tail`!
        # Since len(w_pre) = 7 or 8, and `c5b3` is index 7 of `b_pre`, `h6g8` is index 6 or 7 of `w_pre`:
        # Simply interleave with greedy legality check!
        w_queue = list(w_all)
        b_queue = list(b_pre) + list(b_extra) + r_moves + [first_from + first_to] + list(b_post_cap)
        b = c.Board()
        b.turn = bool(needed_starter)
        seq = []
        wi = bi = 0
        ok = True
        while wi < len(w_queue) or bi < len(b_queue):
            if b.turn == c.WHITE:
                if wi >= len(w_queue):
                    ok = False; break
                u = w_queue[wi]; wi += 1
            else:
                if bi >= len(b_queue):
                    ok = False; break
                u = b_queue[bi]; bi += 1
            m = c.Move.from_uci(u)
            if not b.is_legal(m):
                ok = False; break
            b.push(m)
            if b.is_check():
                ok = False; break
            seq.append(u)
        if not ok:
            # Try putting `b_extra` AFTER first Rh8 move, or swapping `w_sac_tail` / `q_mid` timing!
            # Specifically, if `c2b3` arrived 1 ply before `c5b3` (when needed_starter == 1 and has_ra2 == False),
            # put `b1c3` -> `g1f3` -> `f3g1`? Even simpler: shift `wn_sac[0]` or `a2a3`!
            # Check alternative ordering: put `w_sac_tail[0]` BEFORE `q_mid` if needed:
            for shift in (0, 1):
                w_try = (
                    (w_pre + [wn_sac[0], "c2b3"] + q_mid + w_sac_tail + w_post_cap)
                    if shift == 0 else
                    (w_pre + ["b1c3"[0:0]] if False else (w_pre[:1] + w_pre[1:] + [wn_sac[0], wn_sac[1], "c2b3"] + q_mid + [wn_sac[2]] + w_post_cap))
                )
                if shift == 0:
                    continue
                b_try = list(b_pre) + r_moves[:1] + list(b_extra) + r_moves[1:] + [first_from + first_to] + list(b_post_cap)
                b2 = c.Board(); b2.turn = bool(needed_starter)
                seq2 = []
                wi2 = bi2 = 0
                ok2 = True
                while wi2 < len(w_try) or bi2 < len(b_try):
                    u = w_try[wi2] if b2.turn == c.WHITE else b_try[bi2]
                    if b2.turn == c.WHITE: wi2 += 1
                    else: bi2 += 1
                    m = c.Move.from_uci(u)
                    if not b2.is_legal(m):
                        ok2 = False; break
                    b2.push(m)
                    if b2.is_check():
                        ok2 = False; break
                    seq2.append(u)
                if ok2:
                    w = check_cand(seq2, target, needed_starter, req_cr)
                    if w is not None:
                        w["method"] = f"C2B3_direct_{mode}_s1"
                        return w
            # General smart-interleave: keep `w_pre + [wn_sac[0]]` then wait with `c3a4/a4c3` or pick `b_extra` early!
            # Actually let's check why it failed only if `has_ra2` puts `c2b3` after `c5b3`:
            # Wait: `w_pre_cap` has 9 moves (without Ra2) or 10 moves (with Ra2), while `c5b3` is index 7 (8th Black move) ->
            # So `c2b3` (9th or 10th White move) is ALWAYS AFTER `c5b3` (8th Black move)!!
            # The ONLY possible collision is `h7h6` (9th Black move) vs `h6g8` (7th/8th White move) -> ALWAYS AFTER!
            # OR `a4c5` before `c5b3` (handled), OR `f7f6` vs `f5h6` (`f5h6` is 6th/7th White move, `f7f6` is >=10th Black move -> ALWAYS AFTER!),
            # OR `d4c6` vs `b8c6` (`c6a5` is 2nd Black move -> ALWAYS AFTER!),
            # OR `c3b5` vs `a5b3` (no collision!), OR `a4` vs `a5` (no collision!),
            # OR `Rb8`: `a8b8` is 10th Black move, `b8` already empty after `b8c6` (1st Black move)!
            # What if `need_r` > 6 causing 5-fold repetition in `r_moves`?
            # INTERLEAVE `r_moves` with `b_extra` and `q_mid`!
            # Wait: `r_moves` is ALREADY interleaved with `q_mid` because `b_pre` has 9 moves and `w_pre_cap` has 9-10 moves!
            continue
        w = check_cand(seq, target, needed_starter, req_cr)
        if w is not None:
            w["method"] = f"C2B3_direct_{mode}"
            return w

    # Fallback: add a reversible White knight bounce (`g1f3, f3g1` or `a4c3, c3a4`) if `need_r` needed +2!
    for q_mid, w_post_cap, b_post_cap in qd1_opts:
        for pad_w in ([], ["g1f3", "f3g1"]):
            w_all = w_pre[:2] + pad_w + w_pre[2:] + [wn_sac[0], "c2b3"] + q_mid + w_sac_tail + w_post_cap
            base_b_len = len(b_pre) + len(b_extra) + 1 + len(b_post_cap)
            need_r = len(w_all) + need_b_minus_w - base_b_len
            if need_r < 0 or (need_r % 2 == 1) != want_rh7:
                continue
            r_moves = ["h8h7" if i % 2 == 0 else "h7h8" for i in range(need_r)]
            b_all = list(b_pre) + list(b_extra) + r_moves + [first_from + first_to] + list(b_post_cap)
            b = c.Board(); b.turn = bool(needed_starter)
            seq = []
            wi = bi = 0
            ok = True
            while wi < len(w_all) or bi < len(b_all):
                u = w_all[wi] if b.turn == c.WHITE else b_all[bi]
                if b.turn == c.WHITE: wi += 1
                else: bi += 1
                m = c.Move.from_uci(u)
                if not b.is_legal(m):
                    ok = False; break
                b.push(m)
                if b.is_check():
                    ok = False; break
                seq.append(u)
            if ok:
                w = check_cand(seq, target, needed_starter, req_cr)
                if w is not None:
                    w["method"] = f"C2B3_direct_{mode}_pad"
                    return w
    return None


def solve_one_child(br, root, m1, target, needed_starter, req_cr, rem):
    best = None

    def try_rec(norm_moves, tag=""):
        nonlocal best
        w = check_cand(norm_moves, target, needed_starter, req_cr)
        if w is None:
            return False
        w["method"] = tag
        if best is None or (w["clock"], w["plies"]) < (best["clock"], best["plies"]):
            best = w
        return best["clock"] <= 1

    first_from = c.parse_square(br["first_from"])
    first_to = c.parse_square(br["first_to"])
    ec_first = [(first_from, first_to, c.WHITE, c.BLACK, c.PAWN)]
    ply1 = br["ply1_move"]
    m1_uci = m1.uci()

    # =========================================================================
    # CASE 1: ply1 == 'c2b3' (26 branches: b7a6+c2b3 in (a,b,c) and d7c6+c2b3 in (b,c,d))
    # =========================================================================
    if ply1 == "c2b3":
        # (1A) `m1 == h7h8` -> direct zero-search `build_c2b3_direct_seq` (`clock == 0`!)
        if m1_uci == "h7h8":
            w = build_c2b3_direct_seq(br, target, needed_starter, req_cr, "d1_h7h8")
            if w is not None and w["clock"] <= 1:
                return w

        # (1B) 4-ply trap-entry `[Nh6-g8, h7-h6, c2xb3, Rh8-h7]` (`clock == 1`) with exact slider parity!
        if target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.H8) is None:
            pre = target.copy(stack=False); pre.ep_square = None
            pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
            pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
            pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
            pre.set_piece_at(c.C2, pre.remove_piece_at(c.B3))
            pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
            pre.turn = c.WHITE
            if pre.is_valid() and not pre.is_check():
                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.C2, c.B3), c.Move(c.H8, c.H7)]
                # Exact slider extra steps / parity cycles per move!
                extras = [None]
                cycs = [None]
                if m1_uci == "d8d7":
                    extras.insert(0, {c.BLACK: [(c.D8, c.D6), (c.D6, c.D7)]})
                elif m1_uci == "c8d7":
                    extras.insert(0, {c.BLACK: [(c.C8, c.E6), (c.E6, c.D7)]})
                elif m1_uci == "e8d7":
                    cycs.insert(0, (c.BLACK, [(c.D8, c.D7), (c.D7, c.D6), (c.D6, c.D8)]))
                    cycs.insert(1, (c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)]))
                elif m1_uci == "a8b8":
                    extras.insert(0, {c.BLACK: [(c.A8, c.B8), (c.B8, c.B6), (c.B6, c.B5), (c.B5, c.B8)]})
                elif m1_uci == "b8a8":
                    cycs.insert(0, (c.BLACK, [(c.A8, c.B8), (c.B8, c.B6), (c.B6, c.B5), (c.B5, c.B8), (c.B8, c.A8)]))
                elif m1_uci in ("b8b7", "b8b6", "b8b5", "b8b4"):
                    dst = m1.to_square
                    mid = c.B6 if dst != c.B6 else c.B5
                    extras.insert(0, {c.BLACK: [(c.A8, c.B8), (c.B8, mid), (mid, dst)]})
                if pre.piece_at(c.D8) == c.Piece(c.QUEEN, c.BLACK) and pre.piece_at(c.D7) is None and pre.piece_at(c.D6) is None:
                    cycs.append((c.BLACK, [(c.D8, c.D7), (c.D7, c.D6), (c.D6, c.D8)]))
                if pre.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK) and pre.piece_at(c.D7) is None and pre.piece_at(c.E6) is None:
                    cycs.append((c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)]))
                if pre.piece_at(c.C8) == c.Piece(c.BISHOP, c.BLACK) and pre.piece_at(c.B7) is None and pre.piece_at(c.A6) is None:
                    cycs.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)]))

                for ex in extras:
                    for cyc in cycs:
                        if ex is not None and cyc is not None:
                            continue
                        seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter),
                                         early_caps=ec_first, parity_cycle=cyc, extra_slider_steps=ex, delay_early_caps=False)
                        if try_rec(seq, "C2B3_4ply_Ng8_par"):
                            return best

        # (1C) Direct `[c2xb3, m1]`
        pre = target.copy(stack=False); pre.ep_square = None
        p_m1 = pre.remove_piece_at(m1.to_square)
        if p_m1 is not None and pre.piece_at(m1.from_square) is None:
            pre.set_piece_at(m1.from_square, p_m1)
            if pre.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and pre.piece_at(c.C2) is None:
                pre.set_piece_at(c.C2, pre.remove_piece_at(c.B3))
                pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    seq = plan_route(c.Board(), pre, [c.Move(c.C2, c.B3), m1], req_cr, bool(needed_starter),
                                     early_caps=ec_first, delay_early_caps=False)
                    if try_rec(seq, "C2B3_direct_c2b3_m1"):
                        return best

    # =========================================================================
    # CASE 2: ply1 in ('g6e7', 'b6d7', 'g8e7', 'g8h6') (47 branches, first == a6b5!)
    # =========================================================================
    else:
        cap_dst = c.parse_square(ply1[2:4])
        rm_sq = c.H7 if cap_dst == c.H6 else cap_dst
        if (rm_sq, bool(needed_starter), True) in rem:
            _, cr0 = rem[(rm_sq, bool(needed_starter), True)]
            if (cr0 & req_cr) == req_cr and target.piece_at(c.B5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.A6) is None:
                base_rm = c.Board(); base_rm.remove_piece_at(rm_sq)
                pre = target.copy(stack=False); pre.ep_square = None
                pre.set_piece_at(c.A6, pre.remove_piece_at(c.B5))
                pre.set_piece_at(c.B5, c.Piece(c.KNIGHT, c.WHITE))
                pre.turn = c.BLACK
                if pre.is_valid() and not pre.is_check():
                    for t0 in (c.WHITE, c.BLACK):
                        pref, cr_t = rem[(rm_sq, bool(needed_starter), t0)]
                        if (cr_t & req_cr) != req_cr: continue
                        seq = plan_route(base_rm, pre, [c.Move(c.A6, c.B5)], req_cr, t0, early_caps=[])
                        if seq is not None and try_rec(pref + seq, "NXP_rm_a6b5_last_clk0"):
                            return best

        pre_base = target.copy(stack=False); pre_base.ep_square = None
        p_m1 = pre_base.remove_piece_at(m1.to_square)
        if p_m1 is not None and pre_base.piece_at(m1.from_square) is None:
            pre_base.set_piece_at(m1.from_square, p_m1)
            if pre_base.piece_at(cap_dst) == c.Piece(c.KNIGHT, c.WHITE):
                for orig in open_knight_origins(pre_base, cap_dst)[:5]:
                    pre = pre_base.copy(stack=False)
                    pre.set_piece_at(orig, pre.remove_piece_at(cap_dst))
                    pre.set_piece_at(cap_dst, c.Piece(c.PAWN, c.BLACK))
                    pre.turn = c.WHITE
                    if not pre.is_valid() or pre.is_check():
                        continue
                    for d in (False, True):
                        seq = plan_route(c.Board(), pre, [c.Move(orig, cap_dst), m1], req_cr, bool(needed_starter),
                                         early_caps=ec_first, delay_early_caps=d)
                        if try_rec(seq, "NXP_direct_cap_m1_clk1"):
                            return best

    return best


def solve_c8b7_depth3(br, root, needed_starter, req_cr):
    """Close `c8b7` on `b7a6 + c2b3` (`('a','b','c')`, 8 branches):
    At Depth 1 (`c8b7`), only quiet White replies at Depth 2 are `g8f6+` (auto-closed at D3 since
    only legal Black replies are captures!) and `d1c2` (expanded to Depth 3, `orig_clk == 3`,
    all quiet non-pawn Black replies `m3` closed with `clock <= 3`!).
    """
    q1 = root.copy(stack=False); q1.push_uci("c8b7")
    ec_b7 = [(c.B7, c.A6, c.WHITE, c.BLACK, c.PAWN)]

    d2_children = {}
    open_d3 = []
    for m2 in q1.legal_moves:
        if q1.is_capture(m2) or q1.piece_type_at(m2.from_square) == c.PAWN:
            continue
        q2 = q1.copy(stack=False); q2.push(m2)
        if q2.castling_rights != req_cr:
            continue
        if q2.is_check():
            non_caps = [m3 for m3 in q2.legal_moves if not q2.is_capture(m3) and q2.piece_type_at(m3.from_square) != c.PAWN and (lambda b3: (b3.push(m3) or True) and b3.castling_rights == req_cr)(q2.copy(stack=False))]
            if not non_caps:
                d2_children[m2.uci()] = {"status": "auto_closed_d3_check"}
                continue
        assert m2.uci() == "d1c2", f"Unexpected quiet m2 after c8b7: {m2.uci()}"
        d3_children = {}
        for m3 in q2.legal_moves:
            if q2.is_capture(m3) or q2.piece_type_at(m3.from_square) == c.PAWN:
                continue
            q3 = q2.copy(stack=False); q3.push(m3)
            if q3.castling_rights != req_cr:
                continue
            if q3.is_check():
                non_caps = [m4 for m4 in q3.legal_moves if not q3.is_capture(m4) and q3.piece_type_at(m4.from_square) != c.PAWN and (lambda b4: (b4.push(m4) or True) and b4.castling_rights == req_cr)(q3.copy(stack=False))]
                if not non_caps:
                    d3_children[m3.uci()] = {"status": "auto_closed_d4_check"}
                    continue
            m3u = m3.uci()
            w = None
            if m3u == "h7h8":
                w = build_c2b3_direct_seq(br, q3, needed_starter, req_cr, "d3_h7h8")
            elif m3u == "b7c8":
                w = build_c2b3_direct_seq(br, q3, needed_starter, req_cr, "d3_b7c8")
            else:
                # 6-ply `[Nh6-g8, h7-h6, c2xb3, Rh8-h7, Qd1-c2, mid->dst]` (`clock == 3 <= 3`!)
                # Choose `mid` on the same slider line so piece takes 2 moves instead of 1 (flips parity!)
                dst = m3.to_square
                src = m3.from_square
                mids = []
                if src == c.B7:  # Bb7 -> c6/d5/e4/f3
                    mids = [c.C6 if dst != c.C6 else c.D5, c.D5 if dst != c.D5 else c.E4]
                elif src == c.D8:  # Qd8 -> c8 or b8
                    mids = [c.B8 if dst == c.C8 else c.C8]
                elif src == c.A8:  # Ra8 -> b8/c8 (tag=02!)
                    mids = [c.C8 if dst == c.B8 else c.B8]
                elif src == c.B8:  # Rb8 -> a8/c8 (row=227, 229!)
                    mids = [c.C8 if dst == c.A8 else c.A8]
                for mid in mids:
                    if q3.piece_at(mid) is not None:
                        continue
                    pre = q3.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(mid, pre.remove_piece_at(dst))
                    pre.set_piece_at(c.D1, pre.remove_piece_at(c.C2))
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(c.C2, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.C2, c.B3), c.Move(c.H8, c.H7), c.Move(c.D1, c.C2), c.Move(mid, dst)]
                        seq = plan_route(c.Board(), pre, lms, req_cr, bool(needed_starter), early_caps=ec_b7, delay_early_caps=False)
                        cand = check_cand(seq, q3, needed_starter, req_cr)
                        if cand is not None and cand["clock"] <= 3:
                            cand["method"] = "C2B3_c8b7_d3_6ply"
                            w = cand
                            break
                # Fallback for `d8c8` / `b8a8` on `Rb8` rows (`idx=852, 868`):
                if w is None and m3u == "b8a8":
                    w = build_c2b3_direct_seq(br, q3, needed_starter, req_cr, "d3_b8a8")
                if w is None and m3u == "d8c8" and q3.piece_at(c.B8) == c.Piece(c.ROOK, c.BLACK) and q3.piece_at(c.A8) is None:
                    pre2 = q3.copy(stack=False); pre2.ep_square = None
                    pre2.set_piece_at(c.A8, pre2.remove_piece_at(c.B8))
                    pre2.set_piece_at(c.D1, pre2.remove_piece_at(c.C2))
                    pre2.set_piece_at(c.H8, pre2.remove_piece_at(c.H7))
                    pre2.set_piece_at(c.H7, pre2.remove_piece_at(c.H6))
                    pre2.set_piece_at(c.H6, pre2.remove_piece_at(c.G8))
                    pre2.set_piece_at(c.C2, pre2.remove_piece_at(c.B3))
                    pre2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre2.turn = c.WHITE
                    if pre2.is_valid() and not pre2.is_check():
                        lms2 = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.C2, c.B3), c.Move(c.H8, c.H7), c.Move(c.D1, c.C2), c.Move(c.A8, c.B8)]
                        seq = plan_route(c.Board(), pre2, lms2, req_cr, bool(needed_starter),
                                         early_caps=ec_b7, extra_slider_steps={c.BLACK: [(c.D8, c.B8), (c.B8, c.C8)]}, delay_early_caps=False)
                        cand = check_cand(seq, q3, needed_starter, req_cr)
                        if cand is not None and cand["clock"] <= 3:
                            cand["method"] = "C2B3_c8b7_d3_Qd8b8c8_Ra8b8"
                            w = cand
                # Fallback for `a8c8`/`b8a8` where mid (`b8`/`c8`) might be blocked or wrong parity:
                if w is None and src in (c.A8, c.B8):
                    # Try direct `pre` with `m3` undone (`a8->c8` or `b8->c8` = 1 move, or `b8->a8` back home!)
                    pre = q3.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.D1, pre.remove_piece_at(c.C2))
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(c.C2, pre.remove_piece_at(c.B3))
                    pre.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre.turn = c.WHITE
                    if src == c.B8 and dst == c.A8:
                        # Rb8->a8 (back home! Same board as a8 with c8b7+d1c2 -> use d3_h7h8-like direct or Qd8-c8-d8? No, Rb8 is on a8, Qd1 on c2 -> b7xa6 + c4c2 + c8b7!)
                        w = build_c2b3_direct_seq(br, q3, needed_starter, req_cr, "d3_h7h8")
                    if w is None and pre.is_valid() and not pre.is_check():
                        # Try `Rb8` extra step `a8->b8->c8` (`c8` destination) with `[Nh6-g8, h7-h6, c2xb3, Rh8-h7, Qd1-c2, Rb8->c8]`
                        pre2 = pre.copy(stack=False)
                        p3 = pre2.remove_piece_at(dst)
                        if p3 is not None and pre2.piece_at(src) is None:
                            pre2.set_piece_at(src, p3)
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.C2, c.B3), c.Move(c.H8, c.H7), c.Move(c.D1, c.C2), m3]
                            for ex in [None, {c.BLACK: [(c.A8, c.B8), (c.B8, c.C8)]}]:
                                seq = plan_route(c.Board(), pre2, lms, req_cr, bool(needed_starter), early_caps=ec_b7, extra_slider_steps=ex, delay_early_caps=False)
                                cand = check_cand(seq, q3, needed_starter, req_cr)
                                if cand is not None and cand["clock"] <= 3:
                                    cand["method"] = "C2B3_c8b7_d3_rook"
                                    w = cand; break

            if w is not None and w["clock"] <= 3:
                d3_children[m3u] = {"status": "joined_fide_d3", "witness": w}
            else:
                d3_children[m3u] = {"status": "open", "witness": w}
                open_d3.append(("c8b7", m2.uci(), m3u, w["clock"] if w else None))
        d2_children[m2.uci()] = {"status": "expanded_d2", "children": d3_children}

    return {"status": "expanded_c8b7", "children": d2_children}, open_d3


def worker(task):
    idx, br, needed_starter = task
    rem = load_full_remove_table()
    req_cr = br["castling_rights"]
    root = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
    root.castling_rights = req_cr

    children_out = {}
    open_q = []
    for m in root.legal_moves:
        if root.is_capture(m) or root.piece_type_at(m.from_square) == c.PAWN:
            continue
        q = root.copy(stack=False)
        q.push(m)
        if q.castling_rights != req_cr:
            continue
        if q.is_check():
            non_caps = [m2 for m2 in q.legal_moves if not q.is_capture(m2) and q.piece_type_at(m2.from_square) != c.PAWN and (lambda q2: (q2.push(m2) or True) and q2.castling_rights == req_cr)(q.copy(stack=False))]
            if not non_caps:
                children_out[m.uci()] = {"status": "auto_closed_d2_check"}
                continue

        if br["ply1_move"] == "c2b3" and m.uci() == "c8b7":
            node, op3 = solve_c8b7_depth3(br, root, needed_starter, req_cr)
            children_out["c8b7"] = node
            open_q.extend(op3)
            continue

        w = solve_one_child(br, root, m, q, needed_starter, req_cr, rem)
        if w is not None and w["clock"] <= 1:
            children_out[m.uci()] = {"status": "joined_fide_d1", "witness": w}
        else:
            children_out[m.uci()] = {"status": "open", "witness": w}
            open_q.append((m.uci(), w["clock"] if w else None))

    return idx, needed_starter, (len(open_q) == 0), open_q, children_out


def main():
    t0 = time.time()
    brs = json.load(open(OUT_DIR / "branches_13p_abcd.json"))
    p4 = json.load(open(OUT_DIR / "pass4_witnesses.json"))
    v4 = json.load(open(OUT_DIR / "vampires_v4_results.json"))

    tasks = []
    for idx, br in enumerate(brs):
        if str(idx) in v4:
            continue
        r = p4[str(idx)]
        w0, w1 = r["0"], r["1"]
        if w0["clock"] > 0 or w1["clock"] > 0:
            for s in (0, 1):
                if r[str(s)]["clock"] > 0:
                    p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
                    p.castling_rights = br["castling_rights"]
                    has_q = False
                    for m in p.legal_moves:
                        if p.is_capture(m) or p.piece_type_at(m.from_square) == c.PAWN:
                            continue
                        q = p.copy(stack=False); q.push(m)
                        if q.castling_rights == p.castling_rights:
                            has_q = True; break
                    if has_q:
                        tasks.append((idx, br, s))

    print(f"Solving {len(tasks)} non-vampire FIDE branches on 12 cores...")
    results = {}
    ok_cnt = 0
    open_all = []
    with mp.Pool(12) as pool:
        for idx, s, ok, oq, ch in pool.imap_unordered(worker, tasks):
            br = brs[idx]
            results[str(idx)] = {"needed_starter": s, "fide_closed": ok, "children": ch}
            if ok:
                ok_cnt += 1
            else:
                open_all.append((idx, br["row_idx"], br["tag"], br["shape"], br["ply1_move"], s, oq))
            if not ok or len(results) % 15 == 0 or len(results) == len(tasks):
                print(f"  [{len(results):2d}/{len(tasks)}] idx={idx:4d} row={br['row_idx']:3d} {br['shape']} {br['ply1_move']} s={s} ok={ok} open={len(oq)} ({time.time()-t0:.1f}s)")

    out_path = OUT_DIR / "fide_73_results.json"
    with open(out_path, "w") as f:
        json.dump(results, f)

    print(f"\n=== NON-VAMPIRE FIDE BRANCHES SUMMARY ({time.time()-t0:.1f}s) ===")
    print(f"  FIDE closed: {ok_cnt} / {len(tasks)}")
    if open_all:
        print(f"  Remaining open ({len(open_all)} branches):")
        for x in open_all[:20]:
            print("   ", x)


if __name__ == "__main__":
    main()
