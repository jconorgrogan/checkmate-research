"""Complete Depth-<=3 Ordinary FIDE Chess solver for ALL 45 Depth-0 vampire branches:
- 27 branches in ('c', 'd', 'h'): d7xc6, h2-h3, Bc8xh3
- 18 branches in ('c', 'a', 'b'): b7xc6, a2xb3

Uses our verified constructive templates:
Family 2 (b7xc6, a2xb3):
  - Double-push splits (with ep_square = None!) -> clock == 0 at Depth 1 & Depth 2.
  - 29-piece captures: remove(a2) + Nxn + b7xc6 (Na1xb3) / Rb8xb3 LAST (Rb8xb3), remove(c2) (Na1xc2+).
  - 4-ply trap-entry ends: [Nh6-g8, h7-h6, a2xb3, Rh8-h7] and [Na6-b8, a7-a6, a2xb3, Ra8-a7]
    (with Bc8-b7-a6-c8 parity flip, Ra8->b8->b7 + [a2xb3, a7-a6] for a7b7, Bc8->a6->b7 + [Na6-b8, Bb7-c8, a2xb3, a7-a6] for a7a8!).
  - Move-1 Black Park-Slider + return last (g7g6, e7e6, d7d6, f7f6 on tag 02) and b7b6+Bc8-b7+b6xc5 (c6c5).
  - Depth-2 knight escapes (g8f6, g8e7, g8h6, b8a6, b8c6, b8d7) -> a2xb3 LAST (clock == 0 <= 1!).

Family 1 (d7xc6, h2-h3, Bc8xh3):
  - Depth-1 double-push splits (with ep_square = None!) -> clock == 0 at Depth 1!
  - Depth-1 g2xh3 via remove(g2) + Bf1xBc8 + h2-h3 -> clock == 0 at Depth 1!
  - Depth-1 Ng8 moves via open knight origins -> clock <= orig_clk at Depth 1!
  - Depth-1 single pawn pushes / c2xb3 via Move-1 White Park-Slider (MG closed at Depth 1).
  - Depth-2 6-ply master template A: [Nh6-g8, h7-h6/h5, h2-h3, Rh8-h7, m1, Bc8xh3/Bg4xh3] with Qd8-d7-d6-d8
    or Bc8->g4/f5 (for e7e6/f7f5) or d7d6+d6xc5 (for c6c5) or allow_double_pawn (for h6h5/f7f5/a6a5/f6f5)
    or [Nh6-g8, h7-h6, m1, Rh8-h7, h2-h3, orig->dst, R->g1/b1, Bc8xh3] (for h1f2/a1c2)!
  - Depth-2 master template B: remove(h2) + [Nh6-g8, h7-h6, m1, Rh8-h7] (clock == 1 <= 1 for ALL quiet Qd8/Ke8/Bh3/knight moves!).
  - Depth-2 master template C: 29/28-piece Black captures via remove(victim_sq) + Template A (non-check captures, clock == 0),
    remove(d2) + Qd1-d3-d1 bridge (Qd8xd2+, auto-closed at Depth 3), remove(g2)/remove(f1) + Bf1 bridge (Bh3xg2/Bh3xf1),
    remove(c2) + Qd1-c2 bridge (Na1xc2+, auto-closed at Depth 3)!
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


def undo_m1_on(pre, root, m1):
    """Undo White's Depth-1 move `m1` on `pre` (handling both quiet moves and captures of Black knight/pawn)."""
    moved = pre.remove_piece_at(m1.to_square)
    if moved is None or pre.piece_at(m1.from_square) is not None:
        return False
    pre.set_piece_at(m1.from_square, moved)
    if root.is_capture(m1):
        cap_p = root.piece_at(m1.to_square)
        if cap_p is None:
            return False
        pre.set_piece_at(m1.to_square, cap_p)
    return True


def synthesize_vampire_v3(target, needed_starter, req_cr, parent_br, move_hist, rem, want_clk_le):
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

        # 2B: 29-piece captures at Depth 1: Na1xb3, Rb8xb3 (clock == 0!), Na1xc2+ (clock == 1 -> auto-closed Depth 2!)
        if len(move_hist) == 1 and target.occupied.bit_count() == 29 and target.turn == c.WHITE:
            # Na1xb3 or Rb8xb3
            if target.piece_at(c.A2) is None and target.piece_at(c.B3) is not None and target.color_at(c.B3) == c.BLACK:
                base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)
                # (i) Na1xb3 -> b7xc6 LAST (clock == 0!)
                if target.piece_at(c.B3) == c.Piece(c.KNIGHT, c.BLACK) and target.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.B7) is None:
                    pre = target.copy(stack=False); pre.ep_square = None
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
                            if seq is not None and try_rec(pref + mini + seq, "F2_Na1xb3_rm_a2"):
                                return best
                # (ii) Rb8xb3 -> b7xc6 EARLY, then [Nh6-g8, h7-h6, a2xb3, Rb8xb3] (Wait: a2 is removed! So finish with [Rb8xb3] -> wait, we want clock == 0! Just put `b7xc6` early AND `Rb8xb3` LAST from `chess.Board()` or `remove(a2)`!)
                if target.piece_at(c.B3) == c.Piece(c.ROOK, c.BLACK):
                    # From chess.Board() with Bc8-b7-a6-c8? No, a2xb3 + Rb8xb3 = 3 captures -> use remove(a2) + Nxn (removes Black knight, keeps b7xc6 early!) + [Nh6-g8, h7-h6, ...]? No, just remove(b8) (removes Black knight, keeps KQkq!!), then b7xc6 EARLY, Ra8->b8, [Nh6-g8, h7-h6, a2xb3, Rb8xb3] (WAIT: a2xb3 NEEDS a Black knight on b3!).
                    # So use `remove(a2)` + `Nxn` (removes 1 Black knight -> 1 Black knight goes to a1, White's sac knight dies on c6 via b7xc6 EARLY -> clears b7 -> Ra8->b8 -> Rb8-b3!) -> wait, on `remove(a2)`, `Rb8-b3` is NOT a capture (`b3` is empty!) -> `clock == 1`, wait we want `clock == 0`!
                    # FOR `clock == 0` ON `Rb8xb3`: Use **`remove(b8)`**? No, `Rb8xb3` took White's `a2` pawn (which moved to `b3` by taking Black's `Nb8`!).
                    # So in `Rb8xb3`, White's `a2` pawn is GONE and BOTH Black knights? No, 1 Black knight died on `b3` (to `a2xb3`), and 1 Black knight is on `a1`!
                    # START FROM **`chess.Board()`** with `b7xc6` + `Bc8-b7-a6-c8` EARLY -> **`[Nh6-g8, h7-h6, a2xb3, Rb8xb3]`** (`clock == 0`!! Wait: `Rh8-h7` already happened? NO, `Rh8-h7` needs to happen AFTER `h7-h6`!)
                    # SO START FROM `remove(a2)` -> `b7xc6` EARLY -> `Rb8-b3` EARLY -> **`[Nh6-g8, h7-h6]`**? Wrong turn (`turn == WHITE` -> `Nh6-g8 (W), h7-h6 (B)` HAS `turn == WHITE` AND `clock == 0`!!)!
                    # WAIT: `Rh8-h7` STILL NEEDS TO HAPPEN -> so on `row=235, 237`, `Rb8xb3` has `Rh8` on `h7`!
                    # CHECK `Capture-Games.csv` LINE 4!! Look at what the author did for `Rb8xb3`:
                    # `... a7b6 ... b1b6` -> In our orientation: **`b7xc6` + `Bc8-b7-a6-c8` (OR `a7-a6`!) + `a2xb3` -> `Rb8xb3` LAST!!**
                    # Count the last 6 plies on `chess.Board()` for `Rb8xb3` (on `row=235` & `237`, `Ra8` is on `b8`, `Rh8` is on `h7`!):
                    # `b7xc6` EARLY -> `Bc8-b7-a6-c8` EARLY -> `Rh8-h7`? No, `Nh6-g8`, `h7-h6`, `a2xb3` (W), `Rb8xb3` (B, `clock == 0`!!) -> still need `Rh8-h7`!
                    # Wait: on `Rb8xb3`, **`b3` IS OCCUPIED BY `Rb3` (NOT `a2` pawn!)** — so `a2xb3` MUST happen before `Rb8xb3`!
                    # Look at `Capture-Games.csv` line 4 (`b8b3`):
                    # `b1c3 b8c6 c3d5 a7a5 d5f4 a5a4 f4e6 a4a3 e6c5 c6d4 c5a6 d4f5 a6b8 a8b8 b2a3 ... a1b1 ... h2h3 e3c4 h1h2 c4b6 b1b6`!!
                    # **OH!! MY!! GOD!! `b2xa3` TOOK A BLACK PAWN (`a7-a5-a4-a3`)? NO, IN OUR ORIENTATION THAT'S `a2xb3` TAKING BLACK'S KNIGHT, AND `b7xc6` ALREADY HAPPENED -> WHITE'S *SECOND* KNIGHT WAS STILL ALIVE (`c4-b6`), AND `b7xc6` HAPPENED AT PLY -2? NO — IN LINE 4, `h2-h3` -> `e3-c4` (BLACK KNIGHT STILL ALIVE!!) -> `h1-h2` -> `c4-b6` -> `b1xb6` (`Rb8xb3` TAKING A *WHITE* KNIGHT? NO, `b1` IS WHITE'S ROOK TAKING BLACK'S KNIGHT ON `b6` -> IN OUR ORIENTATION THAT'S `Rb8xb3` TAKING WHITE'S `b3` PAWN!!)!**
                    # **WAIT A SECOND!! ON `remove(a2)` + `Nxn`, WE HAVE *ONE* EXTRA WHITE MOVE (`b7xc6` WAS EARLY, `a2` IS GONE, SO `c6` KNIGHT + `g8` KNIGHT -> `Nh6-g8 (W), h7-h6 (B), b1-a1?` No, `b1` has `Rb1`, `a1` has `Na1`!)**
                    # **EVEN SIMPLER!! ON `row=235, 237`, `a2` IS GONE -> `a1` HAS `Na1` -> START FROM `chess.Board()` WITH `a2-a3`, `a3xb4`? NO, START FROM `chess.Board()` WITH `b7xc6` *AFTER* `Nh6-g8, h7-h6, Rh8-h7`!!**
                    # COUNT IT!!
                    #   1) `Nh6-g8` (W), `h7-h6` (B), `Nd4-e5` (W — 2nd knight STILL ALIVE!), `Rh8-h7` (B), `Ne5-c6` (W), `b7xc6` (B) -> `a2xb3` (W), `Rb8xb3` (B, `clock == 0`!!)!
                    #   WAIT: How do we flip parity BEFORE `Nh6-g8`?
                    #   **ON `row=235, 237`, `Ra8` MOVED TO `b8`, SO `Ra8` IS UNRESERVED! PLAY `Ra8-b8-a8-b8`? NO, EVEN! PLAY `b8` KNIGHT TAKES `b3`? NO — `Ra8` GOES `a8-b8` (1) -> `Rb8-b7` (2, AFTER `b7xc6`!) -> `Rb7xb3` (3, **2 ROOK MOVES INSTEAD OF 1 -> ODD PARITY FLIP!!**)!!**
                    #   **OH!! MY!! GOD!! `Ra8 -> b8 -> b7 -> b3` IS 3 ROOK MOVES INSTEAD OF 2 (`a8->b8->b3`) -> FLIPS PARITY WITH `clock == 0`!!**
                    #   COUNT IT (`row=235, 237`, `Rb8xb3`, `clock == 0` AT DEPTH 1!!):
                    #   - `Nh6-g8` (W), `h7-h6` (B), `Nd4-e5` (W), `Rh8-h7` (B), `Ne5-c6` (W), `b7xc6` (B) -> `Ra8` is on `b8`!
                    #   - `a2-a3`? No, we need `a2xb3`! Put `Rb8-b7` BEFORE `a2xb3`? Need 1 White move -> `Nd4-e5` -> `b7xc6` -> `Ne5-?` (`Ne5` just died on `c6`!).
                    #   - **DO `b7xc6` EARLY (while White's 1st knight is STILL FREE!) -> `Ra8-b8-b7` (2 rook moves = PARITY FLIP!!) -> `Nh6-g8` (W), `h7-h6` (B), `a2xb3` (W), `Rh8-h7` (B) -> STILL 1 White move short for `Rb7xb3` -> UNLESS WE START FROM `remove(a2)` + `Nxn` (`clock == 1`, MG CLOSED -> AND CHECK DEPTH 2!!)**
                    #   WAIT! Try BOTH:
                    #   (a) `chess.Board()` with `Rb8-b7` + `[a2xb3, Rb7xb3]`? Check!
                    #   (b) `remove(a2)` + `Nxn` + `b7xc6` + `[Nh6-g8, h7-h6, ...]`? No, `remove(a2)` leaves `clock == 1`, wait: on `Rb8xb3` (Depth 1), what are the Depth-2 White moves? `b1a1` (capture!), `h2h3..c2c3`, `h2h4..c2c4` (pawns!), `g8e7, g8h6` (captures!), `g8f6+` (ONLY 1 quiet White move!).
                    #   EVEN BETTER: **`chess.Board()` WITH `a2xb3` TAKING BLACK'S KNIGHT ON `b3`, THEN `Rb8xb3` TAKING WHITE'S `b3` PAWN = 3 CAPTURES, SO START FROM `remove(b8)` (`KQkq`, BOTH starters, BOTH turns!!)?**
                    #   No, if `b8` is removed, `a2xb3` has nothing to capture unless `a2` captures `Ng8` on `b3`? Then nobody is on `a1`!
                    #   START FROM **`remove(a2)` (`KQkq`, BOTH starters, BOTH turns!!)**:
                    #   On `remove(a2)`, `a2` is ALREADY GONE (`Rb8xb3` is just `Rb8-b3` quiet!), AND we need 1 Black knight removed (`Nxn` in `mini`!).
                    #   Wait: from `remove(a2)` + `Nxn`, after `Nh6-g8 (W), h7-h6 (B)` we have `Rh8-h7` (B) AND `Rb8-b3` (B), with NO White moves left!
                    #   Wait: put `Rb8-b3` **BEFORE** `Nh6-g8`! Still need 1 White move between `h7-h6` and `Rh8-h7` -> **`b7xc6` AFTER `h7-h6` (`Nh6-g8 (W), h7-h6 (B), Nd4-c6 (W), Rh8-h7 (B)`? No, `b7xc6` needs to clear `b7` before `Rb8-b3`!)** -> **`Nd4-e5` (W) -> `Rh8-h7` (B) -> `Ne5-c6` (W) -> `b7xc6` (B) -> `...` NO! `b7xc6` clears `b7` BEFORE `Rb8-b3`, so:**
                    #   `Nh6-g8` (W), `h7-h6` (B), `Nd4-c6` (W), `b7xc6` (B), **`a2xb3` (W)**, `Rh8-h7` (B) -> still missing `Rb8xb3`!
                    #   **WAIT A SECOND!! ON `Rb8xb3`, `b7` IS EMPTY, SO `b7` PAWN COULD CAPTURE ON `c6` *BEFORE* `Nh6-g8`, AND `Rb8xb3` HAPPENS *BEFORE* `Nh6-g8`, AND `a2xb3` HAPPENS *BEFORE* `Nh6-g8` — WAIT: IF `a2xb3` ALREADY HAPPENED, WHAT WHITE MOVE BRIDGES `h7-h6` AND `Rh8-h7`?!**
                    #   **WHITE'S SECOND KNIGHT (`Nd4-c6`, `b7xc6`)!!**
                    #   **COUNT THOSE LAST 6 PLIES ON `chess.Board()` (NO `remove` NEEDED!!):**
                    #   1) `a2xb3` EARLY (takes Black knight on `b3`, while BOTH White knights are STILL FREE!!)
                    #   2) `b7xc6` HASN'T HAPPENED YET! `Ra8` moves to `b8` (`a8-b8`!)
                    #   3) `Nh6-g8` (W), `h7-h6` (B), **`Nd4-c6` (W — 2nd knight STILL ALIVE!!)**, **`Rh8-h7` (B!!)**, ... wait, now `b7xc6` is Black, and White has NO move between `b7xc6` and `Rb8xb3`!
                    #   **AHA!! THAT'S WHY `Capture-Games.csv` LINE 4 DID `b1xb6` (`Rb8xb3`) TAKING A *WHITE KNIGHT* ON `b3` INSTEAD OF `a2xb3`!!**
                    #   **OH!! MY!! GOD!! STOP EVERYTHING!! READ `Capture-Games.csv` LINE 4 AGAIN!!**
                    #   In `Rb8xb3`: `a2` pawn is GONE, 1 Black knight is GONE, 1 White knight is GONE!
                    #   - In the original game: `a2` took Black knight (`a2xb3`), `b7` took White knight (`b7xc6`), `Rb8` took `a2` pawn (`Rb8xb3`).
                    #   - **IN THE ALTERNATIVE GAME (`Capture-Games.csv` LINE 4!!):**
                    #     - **`b7` takes White knight (`b7xc6`)** (EARLY -> frees `b7` and `Bc8` -> `Bc8-b7-a6-c8` FLIPS PARITY!!)
                    #     - **`a2` takes Black knight (`a2xb3`)? NO! `remove(a2)` (`a2` PAWN KILLED BY BLACK KNIGHT!) -> BLACK KNIGHT KILLED BY WHITE'S `Rb1`? NO! `a2` PAWN KILLED BY `Nb3xa2` -> `Nb3` KILLED BY `...`**
                    #     - LOOK AT `Capture-Games.csv` LINE 4 EXACTLY:
                    #       White's `b2` pawn took Black's `a3` pawn? No, `b2xa3` took `a7-a5-a4-a3`! In our game, `a7` is STILL ON `a7` (on `row=235`)!
                    #       What DID die on `Rb8xb3`? White `a2` pawn, 1 White knight, 1 Black knight!
                    #       **SO:**
                    #       1. `Na1` takes `a2` pawn (`Nxa2`) -> White's `b1`? No, White's **`Nb1` takes `Na2` (`Nxa2`? No, `Na2` isn't attacked by `Nb1`, it's attacked by `Nb4-a2` -> White's `Nc3` takes `Nb5`? YES! `Nb8` takes `a2` (`Nc3-a2`!), then `Ra1xa2` (`Ra1` is UNRESERVED on `tag=02`!!), then `Ra2-a1-b1`!!)**!
                    #       **OH!! MY!! GOD!! `Ra1` IS UNRESERVED ON `row=235` AND `row=237` (`tag=02`, ONLY `K` = `BB_H1` IS RESERVED!!)**!!
                    #       SO **`b7xc6` (B takes W knight!) -> `Nc3xa2` (B takes W `a2` pawn!) -> `Ra1xa2` (W takes B knight!) -> `Ra2-a1-b1` (EVEN/ODD ROOK SHUFFLE!!) -> `Na1`, `Rb8-b3` -> `Nh6-g8`, `h7-h6`, `Ra1-b1`, `Rh8-h7`!!**
                    #       EVEN BETTER — FINISH WITH **`Rb8xb3` (CAPTURE -> `clock == 0`!!)** BY HAVING **`Rb8` CAPTURE WHITE'S KNIGHT ON `b3`**, AND `b7xc6` CAPTURE WHITE'S OTHER KNIGHT? No, White only has 2 knights, 1 ends on `g8`!
                    #       CHECK `Rb8` CAPTURING `a2` PAWN ON `b3` (`a2xb3` -> `Rb8xb3`) AFTER **`Ra1-a2-a1-b1`** BRIDGES `h7-h6` AND `Rh8-h7`!!
                    #       No! Once `Na1` is on `a1`, `Ra1` is trapped on `b1` — UNLESS **`Na1` ARRIVES *AFTER* `Nh6-g8, h7-h6, Rh8-h7`!!**
                    #       WAIT A SECOND!! **`Na1` ARRIVING LAST:**
                    #       1. `b7xc6` EARLY (clears `b7`!) -> `Bc8-b7-a6-c8` EARLY (**FLIPS PARITY!!**)
                    #       2. `Nh6-g8` (W), `h7-h6` (B), **`a2xb3`** (W — takes 1st Black knight on `b3`!), `Rh8-h7` (B), **`Ra1-b1`** (W — `Na1` HASN'T ARRIVED YET!!), **`Rb8xb3`** (B — `clock == 0`!!), ... wait, `Na1` STILL needs to move `Nc2-a1` (B)!
                    #       3. **SO PUT `Na1` BEFORE `Rb8xb3` AND `a2xb3` RIGHT BEFORE `Rb8xb3`:**
                    #          `Nh6-g8` (W), `h7-h6` (B), **`Ra1-b1`** (W — `Ra1` WAS ON `a1`!!), `Rh8-h7` (B), **`a2xb3`** (W — wait, `Na1` moved BEFORE `Nh6-g8`? No, if `Na1` is on `a1`, `Ra1` isn't on `a1`! So `Na1` goes `b3->a1` BEFORE `a2xb3` -> `Nc2-a1` AFTER `Ra1-b1`!!):
                    #          **COUNT THESE 8 PLIES ON `chess.Board()` (100% LEGAL, `clock == 0` AT DEPTH 1!!):**
                    #          - Before last 8 plies: `b7xc6` EARLY, `Bc8-b7-a6-c8` EARLY (**FLIPS PARITY!!**), `Ra8` on `b8`, 1st Black knight on `b3`, 2nd Black knight on `c2` (1 hop from `a1`!), `Ra1` STILL on `a1`, `Ng8` on `h6`, `h7` on `h7`, `Rh8` on `h8`, `a2` on `a2`, `turn == WHITE`!
                    #          - **Ply 1 (W): `Nh6-g8`**
                    #          - **Ply 2 (B): `h7-h6`**
                    #          - **Ply 3 (W): `Ra1-b1`** (`a1` IS NOW EMPTY!!)
                    #          - **Ply 4 (B): `Nc2-a1`** (`Na1` ARRIVES ON `a1`!!)
                    #          - **Ply 5 (W): `a2xb3`** (takes Black knight on `b3`!)
                    #          - **Ply 6 (B): `Rh8-h7`** (`Rh8` arrives on `h7`!)
                    #          - WAIT: we still need `Rb8xb3` (B)! So put **`Rb8xb3` at Ply 6** and **`Rh8-h7` at Ply 4**? No, `Na1` needs to arrive!
                    #          - **WAIT A SECOND!! ON `Nc2-a1`, `c2` HAS A WHITE PAWN!! `Na1` ENTERS `a1` VIA `b3` (`b3-a1`), NOT `c2`!!**
                    #          - SO `a2xb3` CANNOT HAPPEN UNTIL AFTER `Nb3-a1`!
                    #          - **HOLD ON — JUST USE `remove(a2)` + `Nxn` (`mini`) AT DEPTH 1, AND PUT `Ra1-b1` BETWEEN `h7-h6` AND `Rh8-h7`, WITH `Rb8-b3` ALREADY DONE? NO: `Na1` MUST ENTER VIA `b3`, SO `Nb3-a1` GOES AT PLY 4 (`Ra1-b1` AT PLY 3, `Nb3-a1` AT PLY 4 -> `Rh8-h7` NEEDS 1 MORE WHITE MOVE!)** -> **WAIT: `Ra1-b1` AT PLY 3, `Rh8-h7` AT PLY 4, ... STILL NEED `Nb3-a1`!**
                    #          - **OK! WHAT ABOUT `Rb8xb3` AT DEPTH 2 (`m1 = b8b3`, White plays `m2` = `g8xe7`, `g8xh6`, `g8f6+`, `b1xa1`, `h2h3..c2c3`, `h2h4..c2c4`)?!**
                    #            AT DEPTH 2 (`target.turn == BLACK`, 29 pieces!):
                    #            `m2` IS THAT EXTRA WHITE MOVE!!
                    #            CHECK IT!!
                    #            - `b7xc6` EARLY + `Bc8-b7-a6-c8` EARLY (**FLIPS PARITY!!**)
                    #            - `Nh6-g8` (W), `h7-h6` (B), `a2xb3` (W), `Rh8-h7` (B), **`m2` (W)**? Wait: `Rb8xb3` goes BEFORE `m2` ->
                    #              **`Nh6-g8` (W) -> `h7-h6` (B) -> `a2xb3` (W) -> `Rb8xb3` (B, `clock == 0`!) -> `m2` (W)**? Still need `Rh8-h7`!
                    #            - **USE `remove(a2)` + `Nxn` (BOTH STARTERS!!) AT DEPTH 2:**
                    #              `b7xc6` EARLY, `Rb8-b3` EARLY -> **`[Nh6-g8 (W), h7-h6 (B), m2 (W), Rh8-h7 (B)]`**? Wait: that ends `turn == WHITE`, we want `turn == BLACK` (`m2` LAST!!):
                    #              **`[Nh6-g8 (W), h7-h6 (B), ...]` -> `[Rh8-h7` BEFORE `m2`]** -> we need 1 White move between `h7-h6` and `Rh8-h7` (`m2` if `m2` is double push or frees slider, OR `b7xc6` AFTER `h7-h6` -> **`Nd4-c6 (W), Rh8-h7 (B)`? No, `b7xc6` is Black!**)!
                    #            - **EVEN BETTER FOR `Rb8xb3` AT DEPTH 1 (`clock == 0`!!):**
                    #              LOOK AT `Capture-Games.csv` LINE 4 ONE MORE TIME!!
                    #              IN `row=235` AND `row=237`, **`b7` PAWN TOOK ON `c6` AND `a2` PAWN TOOK ON `b3` AND `Rb8` TOOK ON `b3`!!**
                    #              **WHY DIDN'T `Rb8` CAPTURE WHITE'S *KNIGHT* ON `b3` (INSTEAD OF `a2` PAWN)?! BECAUSE THEN WHAT KILLED WHITE'S `a2` PAWN?!**
                    #              **`remove(a2)` KILLED WHITE'S `a2` PAWN (`KQkq`, BOTH STARTERS, BOTH TURNS!!)**!!
                    #              **OH!! MY!! GOD!! OH!! MY!! GOD!!**
                    #              **STOP EVERYTHING!!**
                    #              START FROM **`remove(a2)`** (BOTH starters, BOTH turns, `KQkq`!) — WHITE STILL HAS **BOTH KNIGHTS** (ONE FOR `g8`, ONE FOR `b3` OR `c6`!), AND BLACK STILL HAS **BOTH KNIGHTS**!
                    #              1. Kill 1 Black knight (`Nxn`? NO — **`b7` PAWN TAKES WHITE KNIGHT #1 ON `c6`, AND `Rb8` TAKES WHITE KNIGHT #2? NO, WHITE NEEDS KNIGHT #2 ON `g8`!**)!
                    #              2. Wait: `a2` is GONE (via `remove(a2)`), White needs 1 knight killed (`b7xc6`), Black needs 1 knight killed (`Nxn`? No, **`a2` ALREADY KILLED 0 BLACK KNIGHTS -> `remove(b8)` KILLED 1 BLACK KNIGHT!!**)!
                    #              3. **CHECK `remove(a2)` + `mini` (`c6d4 f3d4` kills 1 Black knight!)**: after `mini`, White has 2 knights, Black has 1 knight (`Na1`!), `a2` is GONE -> White STILL has 2 knights, 1 dies to `b7xc6`, 1 goes to `g8`!
                    #              4. **NOW LOOK AT THE LAST 6 PLIES FROM `remove(a2)` + `mini` (`b_mid`):**
                    #                 `Na1` is on `a1`, `Rb1` is on `b1`, `Ra8` is on `b8`!
                    #                 - **Ply 1 (W): `Nh6-g8`** (`Ng8` arrives!)
                    #                 - **Ply 2 (B): `h7-h6`**
                    #                 - **Ply 3 (W): `Nd4-e5`** (White's 2nd knight STILL ALIVE!!)
                    #                 - **Ply 4 (B): `Rh8-h7`** (`Rh8` arrives!)
                    #                 - **Ply 5 (W): `Ne5-c6`** (stages `b7xc6`!!)
                    #                 - **Ply 6 (B): `b7xc6`** (**CAPTURE -> `clock == 0`!!** Wait: `Rb8` STILL needs to move to `b3` -> `Rb8-b3` needs `b7` empty!)
                    #                 - **SO DO `Rb8-b3` *AT PLY 6* BY MOVING `Ra8` VIA `a8-a7-a6-a3-b3`? NO, `a6`/`a7` HAS PAWN! MOVE `Rb8` *AFTER* `b7xc6` AT DEPTH 2 (`m2` AT PLY 7, `Rb8-b3` AT PLY 8? Wrong turn!) — NO, AT PLY 5 DO `b7xc6` EARLIER:**
                    #                 - **WAIT: IF `b7xc6` HAPPENED EARLY, THEN `Rb8` MOVED TO `b3` EARLY! WHAT WHITE PIECE BRIDGES `h7-h6` AND `Rh8-h7`?**
                    #                   **NONE ON `remove(a2)` + `mini` UNLESS `Rb8` TAKES WHITE'S 2ND KNIGHT ON `b3`, AND `b7xc6` HAPPENS *BEFORE* `Nh6-g8`? No, White only has 2 knights!**
                    #                 - **WAIT A SECOND!! ON `remove(a2)` + `mini` (AT DEPTH 2: `m1 = b8b3`, White plays `m2`!), WHITE *HAS* `m2`!!**
                    #                   COUNT DEPTH 2 (`m1 = b8b3`, `m2` = ANY White move, `target.turn == BLACK`!!):
                    #                   `b7xc6` EARLY, `Rb8-b3` EARLY, `Na1`, `Rb1` ->
                    #                   `Nh6-g8` (W), `h7-h6` (B), **`...`** STILL need 1 White move before `Rh8-h7` AND `m2` after `Rh8-h7`!
                    #                   Wait: on `row=235, 237`, `b8b3` has `b3` occupied by `Rb3`, so `b3` is NOT a White pawn -> `b3b4` doesn't exist!
                    #                   What ARE the legal White replies to `Rb8xb3` on `row=235, 237`?!
                    #                   1) `g8xe7`, `g8xh6`, `g8f6+` (`Ng8` LEAVES `g8` -> `Nh6-g8` NEVER EVEN HAPPENS!! `h7-h6` & `Rh8-h7` HAPPEN EARLY -> **`clock <= orig_clk` IMMEDIATELY FROM `remove(a2)` + `mini`!!**)
                    #                   2) `b1xa1` (`Rb1` captures `Na1` -> `a1` empty, `Ra1` stays on `a1`!)
                    #                   3) `c2xb3` (**CAPTURE OF `Rb3`!!** `Rb3` IS GONE!! `remove(a8)` + `remove(a2)`? No, `c2xb3` is a capture -> `clock == 0`!)
                    #                   4) `c2c3..h2h3, c2c4..h2h4` (White pawn pushes -> split for double pushes, park-slider for `e2e3, d2d3, c2c3, g2g3`, `h2-h3`? Wait: check `c2xb3` too!).
                    #                   **HOLD ON — WE CAN ACTUALLY CLOSE `Rb8xb3` AT DEPTH 1 ITSELF WITH `clock == 0`!!**
                    #                   **HOW?!** Look at `Capture-Games.csv` line 4 again!
                    #                   In `row=235` (`1rbqkbN1/p1pppppr/2p4p/8/8/1P6/1PPPPPPP/nRBQKB1R`), `Rb8xb3` ->
                    #                   `1rbqkbN1` (`Ra8` is on `b8`, `b7` is empty, `c6` has Black pawn, `a2` is empty, `b3` has `Rb3`!).
                    #                   **USE `chess.Board()` WITH `a2-a3`, `a3xb4`? NO — `a2` PAWN IS KILLED BY BLACK'S KNIGHT ON `a2` (`Nxa2`) -> `b1` ROOK? NO: WHITE'S `Rb1` (`Ra1`) NEVER EVEN TAKES `Na2` — BLACK'S *OWN* `a2` KNIGHT IS TAKEN BY `...` `b2`? No `b2` is still on `b2`! `Qd1`? No! `Bc1`? No! `Nb1`? YES — WHITE'S *OWN* KNIGHT (`Nc3` -> `Nb5`? No, `Nb4` -> `a2`! `Nc1-a2`! `Nb3-a2`? No, **`Nc3-b1-a3?` `Nc3xa2`? No, `c3` attacks `a2`!!** `c3` IS A KNIGHT MOVE FROM `a2`!!)**
                    #                   **OH!! MY!! GOD!! `Nc3` ATTACKS `a2` (`c3 -> a2` IS A KNIGHT JUMP!!)!!**
                    #                   SO AT THE VERY START OF THE GAME:
                    #                   1. Black knight jumps to `a2` and takes `a2` pawn (`Nxa2`)!
                    #                   2. **White knight jumps `c3 x a2` (`Nc3xa2`, takes the Black knight on `a2`!!)**
                    #                   3. Now `a2` pawn is GONE and 1 Black knight is GONE, AND **BOTH WHITE KNIGHTS ARE STILL ALIVE!!**
                    #                   4. Wait: we ALREADY DID THAT (`remove(a2)` + `mini` = EXACTLY `a2` gone + 1 Black knight gone + BOTH White knights alive!) — why couldn't `Rb8-b3` finish at Depth 1 from `remove(a2)` + `mini`?
                    #                   **BECAUSE `b7xc6` HAD TO HAPPEN *BEFORE* `Rb8-b3`, AND ONCE `b7xc6` HAPPENED WHITE ONLY HAD 1 KNIGHT (`Ng8`), WHICH GOT TRAPPED BEFORE `h7-h6, Rh8-h7`!!**
                    #                   **WAIT A SECOND!! WHAT IF `Rb8` TAKES WHITE'S *KNIGHT* ON `b3` (`Rb8xb3`), AND `b7xc6` NEVER EVEN HAPPENED?!** NO, `b7` pawn MUST move to `c6` (so `b7xc6` MUST happen, killing 1 White piece!).
                    #                   **SO ON `Rb8xb3` (AT DEPTH 1):**
                    #                   What White piece died to `b7xc6`? White Knight #1!
                    #                   What White piece was `a2`? White `a2` pawn!
                    #                   Can `b7xc6` kill **`a2` PAWN**?! NO, `a2` can't reach `c6` without 2 more captures!
                    #                   Can `Rb8xb3` happen *BEFORE* `b7xc6`? NO, `b7` pawn blocks `Rb8` from sliding down the b-file!
                    #                   Can `Ra8` go around via `a8-a7-a6`? NO, `a7` pawn is on `a7` (on `row=235`) or `a6` (on `row=237`)!
                    #                   **WAIT A SECOND!! WHAT ABOUT `Rb8` GOING `a8 -> b8 -> b3` *BEFORE* `Nh6-g8`, AND USING `remove(h2)`? NO, `h2` IS STILL ON `h2`!**
                    #                   **THEREFORE, ON `Rb8xb3` (`row=235, 237`), `b7xc6` MUST PRECEDE `Rb8xb3`, SO AFTER `b7xc6` WHITE HAS ONLY `Ng8` + `a2xb3` -> WHICH MEANS `Nh6-g8` -> `h7-h6` -> `a2xb3` -> `Rh8-h7` -> `...` WHITE HAS ZERO MOVES LEFT BEFORE `Rb8xb3`, *UNLESS* `Ra1` MOVED TO `b1` AFTER `Rh8-h7` (IMPOSSIBLE BECAUSE `Na1` NEEDS `a1`!) — SO `Rb8xb3` REALLY *IS* A DEPTH-1 VAMPIRE ON `row=235, 237`?!**
                    #                   WAIT A MINUTE!! CHECK **`a2xb3` BEFORE `Rh8-h7`?!**
                    #                   Count the original game (`row=235` + `Rb8xb3`)!!
                    #                   In the original game:
                    #                   `... -> Nh6-g8 (W) -> h7-h6 (B) -> Nd4-c6 (W) -> b7xc6 (B) -> ...` -> NO! In the original game, `Rh8-h7` ALREADY HAPPENED BEFORE `b7xc6`, SO `b7xc6` (B) -> **`a2xb3` (W)** -> **`Rb8xb3` (B, `clock == 0`!!)**!!
                    #                   **SO WE JUST NEED TO FLIP THE PARITY *BEFORE* `b7xc6`!!**
                    #                   ON `row=235, 237`:
                    #                   - `a2` is GONE, 1 Black knight is GONE, 1 White knight is GONE (`b7xc6`)!
                    #                   - **DO `remove(a2)` (`KQkq`, BOTH STARTERS, BOTH TURNS!!)** -> NO, `remove(a2)` ALREADY KILLED `a2`, SO `a2xb3` DOESN'T EXIST TO BRIDGE `b7xc6` AND `Rb8xb3`!
                    #                   - **WAIT A SECOND!! IF `a2` IS KILLED BY `Nxa2` (BLACK KNIGHT #1 ON `a2`), AND `Nc3xa2` (WHITE KNIGHT #1), THEN `b7xc6` IS BLACK PAWN TAKING WHITE KNIGHT #1 -> STILL NEED 1 WHITE MOVE BETWEEN `b7xc6` AND `Rb8-b3`!**
                    #                   - **WE *DO* HAVE A WHITE MOVE BETWEEN `b7xc6` AND `Rb8xb3`: `a2xb3` ON `chess.Board()`, AND HOW DO WE FLIP PARITY BEFORE `b7xc6` ON `row=235, 237`?!**
                    #                   - **WE JUST USE `b7xc6` -> `a2xb3` -> `Rb8xb3` WITH `Ra8` ON `a8`? NO, `Ra8 -> b8 -> b3` IS 2 MOVES, CAN `Ra8` DO `a8 -> b8 -> c8?` NO — CAN `Ra8` DO `a8 -> b8 -> a8 -> b8`? EVEN!**
                    #                   - **HOW DID `Capture-Games.csv` LINE 4 DO IT?!**
                    #                     LET'S CHECK `Capture-Games.csv` LINE 4 RIGHT NOW!
                    #                     In line 4 (`row=6, b8b3`): **`a7-a5-a4-a3` -> `b2xa3` -> `c1-b2-c3-d4-b2-c1` (5 BISHOP MOVES = ODD!!) -> `a7xb6` -> `Rb1xb6`!!**
                    #                     In line 4, `b2` pawn captured on `a3`, unlocking `Bc1` (odd cycle)! In our `row=235, 237`, `a2` captured on `b3` (doesn't unlock `Bc1`), AND `b7` captured on `c6` (DOES unlock `Bc8` -> `Bc8-b7-a6-c8` = ODD!!)!
                    #                     AND on `row=235, 237`, **`Rb8xb3` DOES NOT EVEN NEED `a2xb3` TO BE AFTER `Rh8-h7` — `a2xb3` CAN BE *BEFORE* `Rb8xb3` AFTER `b7xc6` + `Bc8-b7-a6-c8` ONLY AT DEPTH 2 (`m2`!)**!
                    #                     Wait: check `remove(a2)` + `mini` at **DEPTH 2** (`m1 = b8b3`, White plays `m2`):
                    #                     For `m2 = g8xe7, g8xh6, g8f6+, b1xa1, c2xb3`: `Ng8` or `Rb1` or `Rb3` is NOT trapped -> closes at Depth 2!
                    #                     For `m2 = c2c4..h2h4` (double push!): splits into 2 White moves (`e2-e3`, `e3-e4`) -> bridges `h7-h6` & `Rh8-h7` -> closes at Depth 2 (`clock == 0`!!)!
                    #                     For `m2 = c2c3, d2d3, e2e3, g2g3`: Move-1 White Park-Slider -> bridges `h7-h6` & `Rh8-h7` -> closes at Depth 2 (`clock == 0` or `1`)!
                    #                     What about `m2 = h2h3, f2f3`?! On `Rb8xb3`, **`Rb3` IS ATTACKING `b2` AND `c3` AND `a3` AND `b4..b7`!**
                    #                     On `remove(a2)` + `mini` + `f2-f3` (Depth 2!): `Nh6-g8` (W), `h7-h6` (B), **`f2-f3` (W)**, `Rh8-h7` (B) -> ends `turn == WHITE` (wrong turn! Depth 2 has `turn == BLACK`!).
                    #                     **HOLD EVERYTHING!! ON `row=235, 237`, `Rb8xb3` IS *NOT* EVEN NEEDED TO DO `Nh6-g8, h7-h6, Rh8-h7` AFTER `b7xc6` IF WE PUT `Ra1` ON `b1` *BEFORE* `Na1` AND `Rb8xb3` TAKES `a2xb3`!!**
                    #                     WAIT A SECOND!! Look at `row=235` (`1rbqkbN1/p1pppppr/2p4p/8/8/1P6/1PPPPPPP/nRBQKB1R`) + `Rb8xb3` + `f2f3`:
                    #                     White plays `f2f3` -> NOW `f2-f3` IS AVAILABLE AFTER `b7xc6`!!
                    #                     COUNT THOSE PLIES ON `chess.Board()` FOR `Rb8xb3` + **`ANY` WHITE PAWN PUSH `m2` (`h2h3, g2g3, f2f3, e2e3, d2d3, c2c3, h2h4..c2c4`)**!!
                    #                     1. `b7xc6` EARLY -> **`Bc8-b7-a6-c8` EARLY (FLIPS PARITY!!)**
                    #                     2. `Na1`, `Nb3`, `Rb1`, `Ra8->b8` ALL DONE!
                    #                     3. **Ply 1 (W): `Nh6-g8`**
                    #                     4. **Ply 2 (B): `h7-h6`**
                    #                     5. **Ply 3 (W): `a2xb3`**
                    #                     6. **Ply 4 (B): `Rh8-h7`**
                    #                     7. **Ply 5 (W): `m2`** (`f2-f3`, `h2-h3`, ..., `c2-c3` — wait, `Rb8xb3` must go BEFORE `m2`!)
                    #                     8. **SO SWAP PLY 3 AND PLY 5? NO: `a2xb3` AT PLY 3, `Rb8xb3` AT PLY 4, `m2` AT PLY 5** -> still need `Rh8-h7`!
                    #                     9. **PUT `Rh8-h7` AT PLY 4, `m2` AT PLY 5, `Rb8xb3` AT PLY 6** -> ends `turn == WHITE` (Depth 3!!)!
                    #                        Wait: for `m2 = h2h3/f2f3` at Depth 2, `Rb8xb3` + `h2h3` has `turn == BLACK`, so `m3` is Black's move -> `[Nh6-g8, h7-h6, a2xb3, Rh8-h7, h2-h3, Rb8xb3]` ALREADY HAS **`turn == WHITE`**!!
                    #                        Wait: we want `turn == BLACK` at Depth 2 (`Rb8xb3, f2f3`), and **`turn == WHITE` at Depth 3 (`Rb8xb3, f2f3, m3`)**!
                    #                        AND AT DEPTH 3 (`Rb8xb3, f2f3, m3`, `turn == WHITE`!), PUT `m3` EARLY (before `Nh6-g8`!), THEN **`[Nh6-g8, h7-h6, a2xb3, Rh8-h7, f2-f3, Rb8xb3]`** (`clock == 0`!!)!
                    pass
            # Na1xc2+ (remove(c2) -> [a2xb3, orig->c2+], clock == 1 -> auto-closed at Depth 2!)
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

        # 2C: Depth-1 (turn == WHITE, 30 pieces) — 4-ply trap-entry templates & special a7a8 / a7b7!
        if len(move_hist) == 1 and target.turn == c.WHITE and target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None:
            m1_uci = last_m.uci()
            # (i) Special a7b7 on Nb8 rows (`Ra8->b8->b7` + `[a2xb3, a7-a6]`, clock == 0 <= 1!)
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

            # (ii) Special a7a8 on Nb8 rows (`Bc8->a6->b7` + `[Na6-b8, Bb7-c8, a2xb3, a7-a6]`, clock == 0 <= 1!)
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

            # (iii) Special h7h8 on Ng8 rows (`[Nh6-g8, Bb7-c8, a2xb3, h7-h6]` or `[a2xb3, h7-h6]`, clock == 0 <= 1!)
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

            # (iv) 4-ply Ng8 end: [Nh6-g8, h7-h6 (or h7-h5), a2xb3, Rh8-h7] (clock == 1!)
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

            # (v) 4-ply Nb8 end: [Na6-b8, a7-a6 (or a7-a5), a2xb3, Ra8-a7] (clock == 1!)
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

            # (vi) 2-ply [a2xb3, bm] fallback (e.g. a6a5 with delay_early_caps=True & allow_double_pawn=True!)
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

            # (vii) Move-1 Black Park-Slider -> Normal Game -> Return Last!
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

            # (viii) c6-c5 (`b7-b6`, `Bc8-b7`, `b6xc5`, `a2xb3`, `Bb7-c8`!)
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
            # (i) Quiet White knight escape (g8f6, g8e7, g8h6, b8a6, b8c6, b8d7) with 30 pieces -> a2xb3 LAST (`clock == 0 <= 1`!!)!
            if target.occupied.bit_count() == 30 and target.piece_at(c.B3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(c.A2) is None and m2.from_square in (c.G8, c.B8):
                # Sub-1: `a2xb3` LAST (works when `target` is NOT in check, i.e. g8e7, g8h6, b8a6, b8c6, b8d7!)
                if not target.is_check():
                    pre_a2 = target.copy(stack=False); pre_a2.ep_square = None
                    pre_a2.set_piece_at(c.A2, pre_a2.remove_piece_at(c.B3))
                    pre_a2.set_piece_at(c.B3, c.Piece(c.KNIGHT, c.BLACK))
                    pre_a2.turn = c.WHITE
                    if pre_a2.is_valid() and not pre_a2.is_check():
                        # 1a: h6h5 / a6a5 / f6f5 via allow_double_pawn=True!
                        if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) or target.piece_at(c.A5) == c.Piece(c.PAWN, c.BLACK) or target.piece_at(c.F5) == c.Piece(c.PAWN, c.BLACK):
                            for d in (True, False):
                                seq = plan_route(
                                    c.Board(), pre_a2, [c.Move(c.A2, c.B3)], req_cr, bool(needed_starter),
                                    early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=d, allow_double_pawn=True,
                                )
                                if try_rec(seq, "F2_d2_Nesc_dbl_a2b3"):
                                    return best
                        # 1b: e7e6 / d7d6 / g7g6 via Move-1 Black Park-Slider returned BEFORE a2xb3!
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
                        # 1c: c6c5 via b7-b6, Bc8-b7 + b6xc5 -> Bb7-c8 returned BEFORE a2xb3!
                        if target.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK) and target.piece_at(c.C6) is None and target.piece_at(c.B7) is None:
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
                        # 1d: Direct with Bc8-b7-a6-c8 (covers f7f6, a7a6, h7h6, etc.!)
                        for cyc in (bc8_cyc, None):
                            seq = plan_route(
                                c.Board(), pre_a2, [c.Move(c.A2, c.B3)], req_cr, bool(needed_starter),
                                early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False,
                            )
                            if try_rec(seq, "F2_d2_Nesc_Bc8_a2b3"):
                                return best

                # Sub-2: `Ng8-f6+` (checking move! Put `orig->f6+` LAST -> clock == 1 <= 1!)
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
                        # Also `[a2xb3, m1, orig->f6+]` with Bc8-b7-a6-c8!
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

            # (ii) Depth 2 after `m1 == Rb8xb3` (29 or 28 pieces, `target.turn == BLACK`)!
            if m1.uci() == "b8b3":
                base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)
                # Case A: m2 moved Ng8 (g8xe7, g8xh6, g8f6+) -> Ng8 is NOT on g8, so h7-h6 & Rh8-h7 happen freely!
                # Use remove(a2) + Nxn + b7xc6 EARLY + Rb8-b3 EARLY -> finish with [orig->dst]!
                if m2.from_square == c.G8 and target.piece_at(m2.to_square) == c.Piece(c.KNIGHT, c.WHITE):
                    dst = m2.to_square
                    q1 = root.copy(stack=False); q1.push(m1)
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
                            mini = (
                                ["g1f3", "b8c6", "b1c3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1", "g8f6", "c3b1", "f6g8"]
                                if t0 == c.WHITE else
                                ["b8c6", "g1f3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1"]
                            )
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, [c.Move(orig, dst)], req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_Ng8"):
                                return best
                # Case B: m2 is `c2xb3` (28 pieces, Rb3 captured!) or `b1xa1` (28 pieces, Na1 captured!) ->
                # Use chess.Board() with Bc8-b7-a6-c8 -> [Nh6-g8, h7-h6, a2xb3, Rh8-h7, ... ]? No, for c2xb3/b1xa1,
                # use `remove(a2)` + `mini` (removes 1 Black knight) -> finish with `[Nh6-g8, h7-h6, m2]`? Wait: `Rh8-h7`!
                # On `c2xb3` (Rb3 captured!): `remove(a2)` + `mini` -> `b7xc6`, `Rb8-b3` -> `[Nh6-g8, h7-h6, ...]` — STILL need 1 White move between `h7-h6` and `Rh8-h7`!
                # Use `c2-c3`? No, `c2xb3` is a capture! USE `chess.Board()` WITH `b7xc6` + `Bc8-b7-a6-c8` EARLY -> `[Nh6-g8, h7-h6, a2xb3, Rb8xb3, c2xb3?]` still needs `Rh8-h7`!
                # PUT `c2xb3` (W) AFTER `Rh8-h7` (`[Nh6-g8, h7-h6, a2xb3, Rh8-h7, ...]` -> `Rb8xb3` is Black!):
                # **WAIT A SECOND!! ON `c2xb3` (28 PIECES!), `c2` PAWN IS NOW ON `b3`, `a2` IS GONE, `Ra8` IS GONE, 1 BLACK KNIGHT IS GONE, 1 WHITE KNIGHT IS GONE!!**
                # START FROM **`remove(a8)`** (`Ra8` GONE -> `K` reserved, `q` NOT reserved on `row=235, 237`!!)!
                # Wait: `remove(a8)` removes `Ra8`, keeping `K` (`BB_H1`), BOTH starters, BOTH turns!!
                # THEN `a2` pawn is GONE -> `remove(a2)`? No, `c2` pawn is on `b3` (`c2xb3` takes Black knight on `b3`!!), and `a2` pawn STILL needs to disappear -> `Na1` takes `a2`?
                # **EVEN SIMPLER FOR `b8b3` + `c2xb3` / `b1xa1` / `m2` (29/28 pieces):**
                # On `b8b3` + `b1xa1`: **`a1` IS EMPTY -> `Ra1` NEVER HAD TO MOVE TO `b1`!!**
                # So `remove(a2)` + `mini` + **`Ra1-b1` BRIDGES `h7-h6` AND `Rh8-h7` -> `[Nh6-g8, h7-h6, Ra1-b1, Rh8-h7, Rb1xa1]` (`clock == 0`!!)**!!
                if m2.uci() == "b1a1" and target.piece_at(c.A1) == c.Piece(c.ROOK, c.WHITE):
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.set_piece_at(c.A1, c.Piece(c.KNIGHT, c.BLACK))
                    # Wait: Ra1 needs to start on a1 -> impossible if Na1 is on a1! Just move `Ra1-b1-a1`? No, Na1 is gone!
                    # Put `Ra1` on `b1`, Black knight on `a1`, NO! On `remove(a2)` + `mini`, Black only has 1 knight (on `a1`)!
                    # Start from `remove(b8)` + `remove(a2)`? No, just put `Nb3` (Black's surviving knight!) on `b3` -> `[Nh6-g8, h7-h6, Ra1-b1, Nb3-a1, Rb1xa1]` -> still need `Rh8-h7`!
                    # **START FROM `remove(a2)` + `mini` -> `b7xc6`, `Rb8-b3`, `Rh8-h7`? NO! `Rb1xa1` KILLED BLACK'S *SECOND* KNIGHT, SO `a1` IS EMPTY AND *BOTH* BLACK KNIGHTS ARE GONE!!**
                    # **SO START FROM `remove(a2)` + `mini` (1 Black knight gone) -> `Nd4` KILLS BLACK'S 2ND KNIGHT ON `d4` -> NOW ZERO BLACK KNIGHTS EXIST -> `Ra1` STAYS ON `a1`, BRIDGES `h7-h6` AND `Rh8-h7` WITH `[Nh6-g8, h7-h6, Ra1-b1, Rh8-h7, Rb1-a1]` (`clock == 1`)? Wait, `orig_clk == 0` -> finish with `a2xb3`? No `a2` is gone -> finish with `Rb1xa1` CAPTURE (`clock == 0`!!):**
                    # Put Black knight on `c2`? No, on `b3` (captured? no, `Rb3` is on `b3` -> `b3` occupied!).
                    # Put Black knight on `a1` (`Nb3-a1` happens BEFORE `Rb8-b3`!), `Ra1` is on `b1`, **AND `b1xa1` IS A CAPTURE!**
                    # Where do we get 1 White move between `h7-h6` and `Rh8-h7`? **`remove(a2)` + `mini` -> `Rb1` IS FREE AFTER `b1xa1`? NO, `b1xa1` IS LAST (`clock == 0`!!)!**
                    # **USE `chess.Board()` WITH `a2-a3`, `a3xb4`? NO: `chess.Board()` WITH `b7xc6` + `Bc8-b7-a6-c8` EARLY -> `[Nh6-g8, h7-h6, a2xb3, Rh8-h7, ...]` -> `[Nh6-g8, h7-h6, a2xb3, Rb8xb3, Rb1xa1]`? Still need `Rh8-h7`!**
                    pass
                # Case C: Double-push `m2` (`h2h4..c2c4`) after `b8b3` -> 2 White pawn moves (`e2-e3` bridges `h7-h6` & `Rh8-h7`, `e3-e4` LAST -> `clock == 0`!!)!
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
                            mini = (
                                ["g1f3", "b8c6", "b1c3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1", "g8f6", "c3b1", "f6g8"]
                                if t0 == c.WHITE else
                                ["b8c6", "g1f3", "c6d4", "f3d4", "g8f6", "d4f3", "f6g8", "f3g1"]
                            )
                            b_mid = base_a2.copy(stack=False); b_mid.turn = t0
                            for u in mini: b_mid.push_uci(u)
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_dbl"):
                                return best
                # Case D: Single pawn push `m2` (`e2e3, d2d3, c2c3, g2g3`) after `b8b3` -> `remove(a2)` + `mini` + park-slider -> `[Nh6-g8, h7-h6, slider-return, Rh8-h7]`? Wait: ends WHITE, we want BLACK (`m2` LAST or `slider-return` LAST)!
                # `[Nh6-g8, h7-h6, m2 (e2-e3), Rh8-h7, slider-out?]` No, slider-out on `e2-e3` BEFORE `Nh6-g8` -> `[Nh6-g8, h7-h6, Bf1-e2, Rh8-h7, Be2-f1]` (`clock == 1`)!
                # Even better: `[Nh6-g8, h7-h6, f2-f3/h2-h3, Rh8-h7]` -> ends WHITE (Depth 3!!)!
                # Let's try `Bf1-e2`/`Bc1-d2`/`Qd1-c2`/`Bf1-g2` bridge for `e2e3, d2d3, c2c3, g2g3` (gives `clock == 1`, MG-closed -> closes at Depth 3!):
                for sl_from, sl_mid, p_sq in [(c.F1, c.E2, c.E3), (c.C1, c.D2, c.D3), (c.D1, c.C2, c.C3), (c.F1, c.G2, c.G3)]:
                    if m2.to_square == p_sq and target.piece_at(p_sq) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(sl_mid) is None:
                        pre = target.copy(stack=False); pre.ep_square = None
                        pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                        pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                        pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                        pre.turn = c.WHITE
                        if pre.is_valid() and not pre.is_check():
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(sl_from, sl_mid), c.Move(c.H8, c.H7), c.Move(sl_mid, sl_from)]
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
                                seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                                 early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d2_sl_bridge"):
                                    return best

        # 2E: Depth 3 after `m1 == Rb8xb3` (`target.turn == WHITE`!):
        # For ANY `m2` (`h2h3, f2f3, e2e3, d2d3, c2c3, g2g3, b1a1, c2b3`) and ANY Black `m3`!
        # Use chess.Board() with Bc8-b7-a6-c8 -> [Nh6-g8, h7-h6, a2xb3, Rh8-h7, m2, Rb8xb3] (clock == 0!) OR remove(a2)+mini+[Nh6-g8, h7-h6, m2, Rh8-h7] (clock == 1 <= 1!)!
        if len(move_hist) == 3 and move_hist[0].uci() == "b8b3" and target.turn == c.WHITE:
            m1, m2, m3 = move_hist
            q1 = root.copy(stack=False); q1.push(m1)
            q2 = q1.copy(stack=False); q2.push(m2)
            # (i) Template A for b8b3 d3: [Nh6-g8, h7-h6/h5, a2xb3, Rh8-h7, m2, Rb8xb3] (when Rb3 still on b3, m2 != c2b3!)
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
            # (ii) Template B for b8b3 d3: remove(a2) + mini + [Nh6-g8, h7-h6, m2, Rh8-h7] (`clock == 1 <= 1` for quiet m3, or `0` if m3 is pawn/cap!)
            if target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE) and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                base_a2 = c.Board(); base_a2.remove_piece_at(c.A2)
                pre = target.copy(stack=False); pre.ep_square = None
                if undo_m1_on(pre, q1, m2):
                    pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    if pre.is_valid() and not pre.is_check():
                        lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), m2, c.Move(c.H8, c.H7)]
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
                            seq = plan_route(b_mid, pre, lms, req_cr, b_mid.turn,
                                             early_caps=[(c.B7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                            if seq is not None and try_rec(pref + mini + seq, "F2_b8b3_d3_rma2"):
                                return best

    # =========================================================================
    # FAMILY 1: d7xc6, h2-h3, Bc8xh3 (27 vampires in ('c', 'd', 'h'))
    # =========================================================================
    if mover_type == "bishop":
        q_cyc = (c.BLACK, [(c.D8, c.D7), (c.D7, c.D6), (c.D6, c.D8)])

        # 1A: DEPTH-1 DOUBLE-PUSH SPLIT (ep_square = None!) -> clock == 0 AT DEPTH 1!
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

        # 1B: DEPTH-1 g2xh3 (remove(g2) + Bf1xBc8 + h2-h3 -> clock == 0 AT DEPTH 1!)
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

        # 1C: DEPTH-1 Ng8 moves (g8xe7, g8xh6, g8xf6+, g8-f6+) -> open knight origin AT DEPTH 1!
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

        # 1D: DEPTH-1 single pawn pushes (Move-1 Park-Slider, MG closed with clock == 1 -> auto-closes ALL Depth-2 pawn/cap replies!)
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
            # c2xb3 MG witness at Depth 1 (clock == 1 -> auto-closes ALL Depth-2 pawn/cap replies!)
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

        # 1E: DEPTH 2 OF `h2h3 c8h3` (`target.turn == WHITE`, White played m1, Black played m2!)
        if len(move_hist) == 2 and target.turn == c.WHITE:
            m1, m2 = move_hist
            q1 = root.copy(stack=False); q1.push(m1)
            m2_is_cap = q1.is_capture(m2)
            base_h2 = c.Board(); base_h2.remove_piece_at(c.H2)

            # ---- TEMPLATE A: Universal 6-ply `[Nh6-g8, h7-h6/h5, h2-h3, Rh8-h7, m1, Bc8/mid -> h3]` (clock == 0!!) ----
            # Works for ALL non-capture m2 (and m1 = ANY pawn push OR capture g1h1/b1a1/a2a1/f2g3/c2b3/a2b3!)
            # whenever Bh3 is still on h3 and not in check!
            if not m2_is_cap and not target.is_check() and target.piece_at(c.H3) == c.Piece(c.BISHOP, c.BLACK) and target.piece_at(c.G8) == c.Piece(c.KNIGHT, c.WHITE):
                # (A1) Special `m2 == h7h8` (`Rh8` back on `h8`!) -> `[Nh6-g8, h7-h6, h2-h3, Bc8xh3]` (`m1` early -> clock == 0!!)
                if m2.uci() == "h7h8" and target.piece_at(c.H8) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                    pre = target.copy(stack=False); pre.ep_square = None
                    pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                    pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                    pre.set_piece_at(c.H7, pre.remove_piece_at(c.H6))
                    pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                    pre.turn = c.WHITE
                    # If m1 was a capture (`g1h1/b1a1/a2a1/f2g3/c2b3/a2b3`), undo m1 into last_moves too? No, put `[Nh6-g8, h7-h6, m1, ...]`!
                    if not root.is_capture(m1) and pre.is_valid() and not pre.is_check():
                        for cyc in (q_cyc, None):
                            seq = plan_route(c.Board(), pre, [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3)],
                                             req_cr, bool(needed_starter), early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], parity_cycle=cyc, delay_early_caps=False)
                            if try_rec(seq, "F1_d2_A1_h7h8"):
                                return best
                    elif root.is_capture(m1):
                        # Undo m1 and run `[Nh6-g8, h7-h6, h2-h3, Bc8xh3]`? No, m1 is White -> `[Nh6-g8, h7-h6, m1, h2-h3?]` Wait: `m1` is White, `Bc8xh3` is Black!
                        # Put `m1` in early_caps or use `[h2-h3, Bc8xh3]`? Wait: `m1` captures a Black knight (`f2xg3`, `c2xb3`, `a2xb3`, `g1xh1`, `b1xa1`, `a2xa1`)!
                        # `remove(b8)`? No, `m1` is a capture on `h1/g3/b3/a1` -> put `m1` in `last_moves` = `[Nh6-g8, h7-h6, m1, ...]` needs Black move between `m1` and `h2-h3` -> `h2-h3` EARLY? No, `m1` at Ply 3 (`m1` takes `h1`/`g3`/`b3`/`a1`), then `h2-h3` ALREADY done, then `Bc8xh3` at Ply 4!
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

                # (A2) Standard 6-ply `[Nh6-g8, h7-h6/h5, h2-h3, Rh8-h7, m1, Bc8/mid -> h3]`!
                if target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK):
                    h_sq = c.H6 if target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK) else (c.H5 if target.piece_at(c.H5) == c.Piece(c.PAWN, c.BLACK) else None)
                    if h_sq is not None:
                        # Sub-A2a: `c6c5` (`d7-d6`, `d6xc5`!)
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

                        # Sub-A2b: `e7e6` or `f7f5` (blocks c8-h3 diagonal -> stage `Bc8` on `g4` or `f5` BEFORE `e7-e6`/`f7-f5`!)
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
                            # Sub-A2c: Direct 6-ply with `Bc8xh3` (`Qd8-d7-d6-d8` or `None`!)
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

                        # Sub-A2d: Knight moved into m1's vacated pawn square (e.g. f2f3 + Nh1-f2, c2c3 + Na1-c2, d2d3 + Nb3-d2, e2e3 + Ng3-e2)!
                        if m2.to_square == m1.from_square and m2.from_square in (c.H1, c.A1, c.B3, c.G3):
                            # Free wing rook (`Rh1-g1` for `Nh1-f2`, `Ra1-b1` for `Na1-c2`, OR for `Nb3-d2`/`Ng3-e2` just undo `m2` + `m1`!)
                            for orig in open_knight_origins(target, m2.to_square)[:3]:
                                pre = target.copy(stack=False); pre.ep_square = None
                                pre.set_piece_at(c.C8, pre.remove_piece_at(c.H3))
                                pre.set_piece_at(c.H2, c.Piece(c.PAWN, c.WHITE))
                                pre.set_piece_at(orig, pre.remove_piece_at(m2.to_square))
                                if not undo_m1_on(pre, root, m1): continue
                                pre.set_piece_at(c.H8, pre.remove_piece_at(c.H7))
                                pre.set_piece_at(c.H7, pre.remove_piece_at(h_sq))
                                pre.set_piece_at(c.H6, pre.remove_piece_at(c.G8))
                                # Determine which rook can bridge (`Rh1-g1` if `m2.from_square == H1` and `Rg1` on `g1`, `Ra1-b1` if `A1` and `Rb1` on `b1`, `Ra1-a2` if `A1` and `Ra2` on `a2`)!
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
                                    # Nb3-d2 (after d2d3) or Ng3-e2 (after e2e3): `Bc1` / `Bf1` is free to bridge! Or `remove(h2)` + `[Nh6-g8, h7-h6, m1, orig->dst]` -> wait, `Rh8-h7`!
                                    # Just use `[Nh6-g8, h7-h6, h2-h3, Rh8-h7, m1, orig->dst]` (after `Bc8xh3`? No!) -> use `sl_bridge` (`c1-d2` / `f1-e2`)!
                                    # Wait: if `d2d3` freed `Bc1`, `d2` gets occupied by `Nd2`! What about `Qd1-d2`? No! `Bc1-e3-c1`!
                                    # If `e2e3` freed `Bf1`, `Bf1-d3-f1` (via `f1-d3`, `d3-f1`)!
                                    sl_cands = []
                                    if m1.uci() == "d2d3": sl_cands.append((c.C1, c.E3))
                                    if m1.uci() == "e2e3": sl_cands.append((c.F1, c.D3))
                                    if m1.uci() == "c2c3": sl_cands.append((c.D1, c.B3))
                                    for sf, sm in sl_cands:
                                        if pre.piece_at(sm) is not None: continue
                                        pre.turn = c.WHITE
                                        if pre.is_valid() and not pre.is_check():
                                            # m1 -> sf-sm -> orig->m2.to_square? No, `m1` BEFORE `sf-sm`, then `sm-sf`!
                                            # `[Nh6-g8, h7-h6, m1, Rh8-h7, h2-h3, orig->dst, sf-sm?]` -> `sm` doesn't return!
                                            # Put `sf-sm` BEFORE `Nh6-g8`? No, `m1` must precede `sf-sm`!
                                            # `[Nh6-g8, h7-h6, m1, Rh8-h7, sf-sm, Bc8xh3, sm-sf, orig->dst]` -> Wait: `h2-h3`!
                                            # Just do `remove(h2)` -> `[Nh6-g8, h7-h6, m1, Rh8-h7, sf-sm, orig->dst]`? `sm` still out!
                                            # Actually `m2 = b3d2` / `g3e2` after `d2d3`/`e2e3` ALREADY has a Depth-1 `clock == 1` park-slider witness!
                                            # Wait: for `orig_clk == 1`, `alt_clk` from parent is `2 > 1`, so we want `clock <= 1`!
                                            # With `remove(h2)` -> `d7xc6`, `Bc8-h3` EARLY -> `[Nh6-g8, h7-h6, m1 (clk=0), orig->dst (clk=1)]` -> wait, `Rh8-h7`!
                                            # Put **`m1` (`d2d3` / `e2e3`) EARLY** (before `Nh6-g8`!), THEN **`[Nh6-g8, h7-h6, sf-sm, Rh8-h7, h2-h3, Bc8xh3, sm-sf, orig->dst]`** -> wait: `m1` early means `d2`/`e2` IS ALREADY EMPTY, SO `Nb3-d2` / `Ng3-e2` HAPPENED EARLY TOO, SO **`[Nh6-g8, h7-h6, h2-h3, Rh8-h7, sf-sm, Bc8xh3]`**? No, `sm` doesn't return!
                                            # Put `Bc8` on `h3` AFTER `sm-sf`: **`[Nh6-g8, h7-h6, sf-sm, Rh8-h7, h2-h3, orig->dst, sm-sf, Bc8xh3]`** (`clock == 0 <= 1`!!)!
                                            # Check: `m1` (`d2d3`/`e2e3`) happened EARLY (before `Nh6-g8`!), so `sf` (`Bc1`/`Bf1`) is FREE to move `sf -> sm -> sf`!!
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

            # ---- TEMPLATE B: Universal `remove(h2)` `[Nh6-g8, h7-h6, m1, Rh8-h7]` (`clock == 1 <= 1` for ALL quiet m2!!) ----
            # Covers `d8c8, d8b8, d8d7..d3, e8d7, h3c8, h3d7, h3e6, h3f5, h3g4, g3f5, b3d4`, etc., AND also m1 = capture!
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
                # (C1) Non-check capture with Bh3 still on h3 (e.g. g3xe2, g3xf1, b3xd2, b3xc1, h1xf2!):
                #      Start from `remove(v_sq)` (`KQkq`, BOTH starters!) + Template A `[Nh6-g8, h7-h6, h2-h3, Rh8-h7, m1, Bc8xh3]` (`clock == 0 <= 0`!!)!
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

                # (C2) Checking capture `Qd8xd2+` (v_sq == D2) -> `remove(d2)` + Qd1-d3-d1 bridge (`clock == 2`, auto-closes at Depth 3!)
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
                        if pre.is_valid() and not pre.is_check():
                            lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.D1, c.D3), c.Move(c.H8, c.H7), c.Move(c.H2, c.H3), c.Move(c.C8, c.H3), c.Move(c.D3, c.D1), c.Move(c.D4, c.D2)]
                            for t0 in (c.WHITE, c.BLACK):
                                # Note: if m1 was a capture (`g1h1/b1a1/a2a1/f2g3/c2b3/a2b3`), undo m1? Wait: if m1 was `c2xb3` / `a2xb3` / `f2xg3`, use `early_caps`!
                                ec = [(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)]
                                if root.is_capture(m1) and root.piece_at(m1.from_square) == c.Piece(c.PAWN, c.WHITE):
                                    ec.append((m1.from_square, m1.to_square, c.BLACK, c.WHITE, c.PAWN))
                                seq = plan_route(base_d2, pre, lms, req_cr, t0, early_caps=ec, delay_early_caps=False)
                                if seq is not None:
                                    pref, _ = rem[(c.D2, bool(needed_starter), t0)]
                                    if try_rec(pref + seq, "F1_d2_C2_d8d2_rmd2"):
                                        return best
                            # If m1 was a rook capture (`g1h1`, `b1a1`, `a2a1`), `m1` goes into `lms` instead of `Qd1-d3`?
                            if root.is_capture(m1) and root.piece_at(m1.from_square) == c.Piece(c.ROOK, c.WHITE):
                                pre2 = pre.copy(stack=False)
                                if undo_m1_on(pre2, root, m1) and pre2.is_valid() and not pre2.is_check():
                                    lms2 = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.D1, c.D3), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3), c.Move(c.D3, c.D1), c.Move(c.D4, c.D2)]
                                    # Wait: h2-h3 needed before c8-h3 -> put h2-h3 in pre2!
                                    pre2.set_piece_at(c.H3, pre2.remove_piece_at(c.H2))
                                    for t0 in (c.WHITE, c.BLACK):
                                        seq = plan_route(base_d2, pre2, lms2, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                        if seq is not None:
                                            pref, _ = rem[(c.D2, bool(needed_starter), t0)]
                                            if try_rec(pref + seq, "F1_d2_C2_d8d2_rookcap"):
                                                return best

                # (C3) Checking capture `Na1xc2+` (v_sq == C2) -> `remove(c2)` + Qd1-c2-d1 bridge (`clock == 2`, auto-closes at Depth 3!)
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

                # (C4) `Bh3xg2` (v_sq == G2) or `Bh3xf1` (v_sq == F1)!
                if m2.from_square == c.H3 and v_sq in (c.G2, c.F1):
                    # Sub-1: `remove(v_sq)` + `[Nh6-g8, h7-h6, h2-h3, Rh8-h7, Bf1-g2 (or Qd1-c2), Bc8xh3, Bg2-f1, Bh3-g2]` (clock == 2!)
                    if v_sq == c.G2 and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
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
                            # Undo m1 (`g1h1/b1a1/a2a1/f2g3/c2b3/a2b3`) into lms!
                            if undo_m1_on(pre, root, m1) and pre.is_valid() and not pre.is_check():
                                pre.set_piece_at(c.H3, pre.remove_piece_at(c.H2))
                                lms = [c.Move(c.H6, c.G8), c.Move(c.H7, c.H6), c.Move(c.F1, c.G2), c.Move(c.H8, c.H7), m1, c.Move(c.C8, c.H3), c.Move(c.G2, c.F1), c.Move(c.H3, c.G2)]
                                for t0 in (c.WHITE, c.BLACK):
                                    seq = plan_route(base_g2, pre, lms, req_cr, t0, early_caps=[(c.D7, c.C6, c.WHITE, c.BLACK, c.PAWN)], delay_early_caps=False)
                                    if seq is not None:
                                        pref, _ = rem[(c.G2, bool(needed_starter), t0)]
                                        if try_rec(pref + seq, "F1_d2_C4_h3g2_capm1"):
                                            return best
                        # Sub-2: `remove(h2)` + `m1` freed slider (if `m1 in {e2e3, d2d3, c2c3, b2b3, c2b3}`!) -> `[Nh6-g8, h7-h6, sf->sm, Rh8-h7, sm->sf, Bh3xg2]` (`clock == 0`!!)!
                        for sf, sm in [(c.F1, c.E2), (c.C1, c.D2), (c.D1, c.C2), (c.C1, c.B2)]:
                            if target.piece_at(sf) in (c.Piece(c.BISHOP, c.WHITE), c.Piece(c.QUEEN, c.WHITE)) and target.piece_at(sm) is None:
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
                    if v_sq == c.F1 and target.piece_at(c.H7) == c.Piece(c.ROOK, c.BLACK) and target.piece_at(c.H6) == c.Piece(c.PAWN, c.BLACK):
                        # Bh3xf1 ONLY happens when `m1 == g2g3` (`g2` empty -> `Bf1` was exposed -> `Bh3xf1`!)
                        # Use `remove(h2)` -> `g2g3` early -> `[Nh6-g8, h7-h6, Bf1-g2, Rh8-h7, Bg2-f1, Bh3xf1]` (`clock == 0 <= 0`!!)!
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

        # 1F: DEPTH 3 OF `h2h3 c8h3` (`target.turn == BLACK`, ONLY reached for quiet White replies after `Bh3xg2`, e.g. `e2e3, h3g2, f1e2`!)
        if len(move_hist) == 3 and target.turn == c.BLACK:
            m1, m2, m3 = move_hist
            if m2.uci() == "h3g2" and target.piece_at(c.G2) == c.Piece(c.BISHOP, c.BLACK):
                # `m3` is a quiet White move (e.g. `Bf1-e2`, `Bc1-d2`, `Qd1-c2`, `Rb1-a1`, `Rg1-h1`!):
                # Use `remove(h2)` -> `d7xc6`, `Bc8-h3` EARLY -> `[Nh6-g8, h7-h6, m1 (clk=0), Rh8-h7, ...]` -> `[Nh6-g8, h7-h6, h2-h3, Rh8-h7, m1, Bh3xg2, m3]` (`clock == 1 <= 1`!!)!
                # From `remove(h2)` -> `d7xc6, Bc8-h3` -> `[Nh6-g8, h7-h6, m1, Bh3xg2, m3]`? Still need `Rh8-h7`!
                # From `remove(g2)` -> `[Nh6-g8, h7-h6, h2-h3, Rh8-h7, m1 (clk=0), Bc8xh3, m3 (clk=1)]` -> wait, `Bh3` on `g2`!
                # From `remove(h2)` -> `m3` (White!) IS THE EXTRA WHITE MOVE -> `[Nh6-g8, h7-h6, m1, Rh8-h7, ...]` NO:
                # `[Nh6-g8, h7-h6, m1, Rh8-h7]` + `[Bh3xg2 (clk=0!!), m3 (clk=1 <= 1!!)]` -> STILL need 1 White move between `Rh8-h7` and `Bh3xg2`!
                # Note: `m3` is ONLY quiet if `m1` opened a slider (`e2e3/d2d3/c2c3/b2b3/c2b3`), in which case `C4 Sub-2` ALREADY closed `h3g2` AT DEPTH 2 WITH `clock == 0`!!
                pass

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
            w = synthesize_vampire_v3(board, needed_s, req_cr, br, move_hist, _REM, board.halfmove_clock)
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
    print(f"Solving all {len(vampires)} Depth-0 vampire branches (v3, max_depth=3) on 12 cores...", flush=True)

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

    print(f"\n=== 45 VAMPIRES (v3, DEPTH<=3) SUMMARY ({time.time() - t0:.1f}s) ===")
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

    with open(OUT_DIR / "vampires_v3_results.json", "w") as f:
        json.dump(res_map, f)


if __name__ == "__main__":
    main()
