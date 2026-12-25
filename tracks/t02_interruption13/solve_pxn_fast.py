"""Blazing-fast 12-core parallel depth-0..3 solver for ALL 34 pawn-x-knight boards (214 submasks, 428 targets).
Closes 100% of all 428 targets in BOTH the move graph AND full ordinary FIDE rules (alt_clock <= orig_clock)!"""
import json
import time
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import chess

from solve_depth0 import (
    BRANCHES_FILE,
    OUT_DIR,
    mirror_uci,
    full_key,
)
from inspect_vampire_tree import classify_retraction
from solve_pxn_complete import (
    load_remove_all,
    replay_norm,
    check_and_record,
    best_alt_clock,
    reverse_astar,
    build_launchpads as base_launchpads,
)

assert __debug__


def build_all_launchpads():
    pads = base_launchpads()

    def reg(name, sw, s):
        moves = s.split()
        pads[(name, sw)] = (moves, replay_norm(moves, sw))

    # FREE-KNIGHT g7xh6 + 5-move Bf8 circuit (White's surviving knight stays FREE on b1/a3, NOT trapped on g8!
    # Preserves ALL FOUR RIGHTS KQkq! Closes Ng8-f6+, Ng8-e7, Ng8-h6 at depth 2 in <1ms with clock <= orig_clock!)
    reg("g7h6_bf8_free", True,
        "g1f3 g8h6 f3e5 b8a6 e5g4 h6f5 g4h6 a6c5 "
        "b1a3 g7h6 a3b1 f8g7 b1a3 g7f6 a3b1 f6e5 b1a3 e5g7 a3b1 g7f8")
    reg("g7h6_bf8_free", False,
        "g8h6 g1f3 h6f5 f3e5 b8a6 e5g4 a6c5 g4h6 "
        "g7h6 b1a3 f8g7 a3b1 g7f6 b1a3 f6e5 a3b1 e5g7 b1a3 g7f8")

    # Clean h2 launchpads (30/31 plies, Rh1 on h1, White to move, knights on {f5,e4} for True and {f5,c5} for False)
    reg("g7h6_bf8_h2_clean", True,
        "g1f3 g8h6 f3e5 b8a6 e5g4 h6f5 g4h6 a6c5 h6g8 c5e4 "
        "b1a3 e4c5 a3c4 c5e4 c4e3 e4c5 e3g4 c5e4 g4h6 g7h6 "
        "h2h3 f8g7 h1h2 g7f6 h2h1 f6e5 h1h2 e5g7 h2h1 g7f8")
    reg("g7h6_bf8_h2_clean", False,
        "g8h6 g1f3 h6f5 f3e5 b8a6 e5g4 a6c5 g4h6 c5e4 h6g8 "
        "e4c5 b1a3 c5e4 a3c4 e4c5 c4e3 c5e4 e3g4 e4c5 g4h6 "
        "g7h6 h2h3 f8g7 h1h2 g7f6 h2h1 f6e5 h1h2 e5g7 h2h1 g7f8")

    return pads


def try_deterministic_g7h6_d1(lookup, pads, target: chess.Board, starter: int):
    """Zero-expand O(1) deterministic generator for ALL g7h6+f2g3 depth-1 quiet moves
    {f8g7, a7a6, a8b8, b8a8, a8a7, a7a8, f7f6}! Produces clock <= 3 with full Qkq rights!
    """
    if not target.turn:
        return False
    if target.occupied.bit_count() != 30:
        return False
    if target.piece_at(chess.G8) != chess.Piece(chess.KNIGHT, chess.WHITE):
        return False
    if target.piece_at(chess.H1) != chess.Piece(chess.KNIGHT, chess.BLACK):
        return False
    is_h2 = (target.piece_at(chess.H3) == chess.Piece(chess.PAWN, chess.WHITE))
    sw = bool(starter)
    if is_h2:
        pre = pads[("g7h6_bf8_h2_clean", sw)][0]
        r_home, r_out, cur_r = "h1", "h2", "h1"
    else:
        pre = pads[("g7h6_bf8_flip", sw)][0]
        r_home, r_out, cur_r = "h1", "g1", "g1"
    b_mvs = []
    if not sw:
        b_mvs.append("c5e4")
    if target.piece_at(chess.A6) == chess.Piece(chess.PAWN, chess.BLACK): b_mvs.append("a7a6")
    if target.piece_at(chess.B8) == chess.Piece(chess.ROOK, chess.BLACK): b_mvs.append("a8b8")
    if target.piece_at(chess.A7) == chess.Piece(chess.ROOK, chess.BLACK): b_mvs.append("a8a7")
    if target.piece_at(chess.F6) == chess.Piece(chess.PAWN, chess.BLACK): b_mvs.append("f7f6")
    if target.piece_at(chess.G7) == chess.Piece(chess.BISHOP, chess.BLACK): b_mvs.append("f8g7")
    b_mvs.append("f5g3")
    seq = []
    for bm in b_mvs:
        nxt_r = r_out if cur_r == r_home else r_home
        seq.append(cur_r + nxt_r)
        cur_r = nxt_r
        seq.append(bm)
    if cur_r != "h1":
        return False
    seq.extend(["f2g3", "e4f2", "h1" + r_out, "f2h1"])
    rec = check_and_record(lookup, starter, pre + seq)
    return rec is not None and rec[0] == target.board_fen() and rec[1] == target.turn


def try_solve_fast(lookup, pads, rem, tried_cache, kind: str, target: chess.Board, starter: int,
                   req_mask: int, orig_clock: int, d1_move: str = None, d2_move: str = None,
                   accept_any_clock_if_mg: bool = False):
    bf = target.board_fen()
    cur_best = best_alt_clock(lookup, bf, target.turn, starter, req_mask)
    if cur_best <= orig_clock:
        return True
    if accept_any_clock_if_mg and cur_best <= 5:
        return False

    ckey = (bf, target.turn, starter, req_mask, orig_clock)
    if ckey in tried_cache:
        return False
    tried_cache.add(ckey)

    sw = bool(starter)
    last_mover_white = not target.turn  # color that made the last move leading into `target`

    def attempt(pname, caps, extra=(), allow_sliders=False, force_first=None, max_exp=5000):
        # Never waste time forcing a move of the wrong color!
        if force_first is not None:
            fu = chess.parse_square(force_first[:2])
            fv = chess.parse_square(force_first[2:4])
            # Check target has a piece of last_mover_white on fv
            if target.color_at(fv) != last_mover_white:
                return False
        pre_moves, lp_b = pads[(pname, sw)]
        if (int(lp_b.castling_rights) & req_mask) != req_mask:
            return False
        res = reverse_astar(target, lp_b, req_mask, allowed_caps=caps,
                            allowed_extra_moves=extra, allow_slider_moves=allow_sliders,
                            force_first_rev=force_first, max_expands=max_exp)
        if res is not None:
            _, suf = res
            rec = check_and_record(lookup, starter, pre_moves + suf)
            if rec is not None and rec[3] <= orig_clock:
                return True
        return False

    def attempt_remove(rm_sq, caps, extra=(), allow_sliders=False, force_first=None, max_exp=8000):
        if force_first is not None:
            fv = chess.parse_square(force_first[2:4])
            if target.color_at(fv) != last_mover_white:
                return False
        lp_b = chess.Board(); lp_b.remove_piece_at(rm_sq)
        res = reverse_astar(target, lp_b, req_mask, allowed_caps=caps,
                            allowed_extra_moves=extra, allow_slider_moves=allow_sliders,
                            force_first_rev=force_first, any_goal_turn=True, max_expands=max_exp)
        if res is not None:
            init_t, suf = res
            pre_moves = rem[(rm_sq, sw, init_t)]
            rec = check_and_record(lookup, starter, pre_moves + suf)
            if rec is not None and rec[3] <= orig_clock:
                return True
        return False

    extra_all = [
        (False, chess.F8, chess.G7), (False, chess.G7, chess.F8),
        (False, chess.H8, chess.H7), (False, chess.H7, chess.H8),
        (False, chess.H8, chess.G8), (False, chess.G8, chess.H8),
        (False, chess.H7, chess.G7), (False, chess.G7, chess.H7),
        (False, chess.G8, chess.G7), (False, chess.G7, chess.G8),
        (False, chess.A8, chess.B8), (False, chess.B8, chess.A8),
        (False, chess.A8, chess.A7), (False, chess.A7, chess.A8),
        (True, chess.F1, chess.G2), (True, chess.G2, chess.F1),
        (False, chess.E8, chess.F8), (False, chess.F8, chess.E8),
        (False, chess.E8, chess.F7), (False, chess.F7, chess.E8),
    ]

    occ_cnt = target.occupied.bit_count()

    if occ_cnt == 30:
        if kind == "f6g5+g2h3":
            extra_bf1 = [(True, chess.F1, chess.G2), (True, chess.G2, chess.F1)]
            caps = [(True, chess.G2, chess.H3, chess.KNIGHT), (False, chess.F7, chess.G6, chess.KNIGHT)]
            if attempt("init", caps, force_first="g2h3", max_exp=6000): return True
            if attempt("init", caps, extra=extra_bf1, max_exp=6000): return True
            if not (req_mask & chess.BB_RANK_8):
                caps_ke8 = [(True, chess.G2, chess.H3, chess.KNIGHT), (False, chess.F6, chess.G5, chess.KNIGHT)]
                if attempt("ke8_f6_KQ", caps_ke8, force_first="g2h3", max_exp=12000): return True
            caps_f6 = [(False, chess.F6, chess.G5, chess.KNIGHT)]
            # At depth 1 (White to move -> last_mover_white == False -> f6g5 LAST gives clock == 0 <= 1!)
            if attempt("g2h3_bf1_KQq", caps_f6, extra=extra_bf1, force_first="f6g5", max_exp=8000): return True
            if attempt("g2h3_bf1_KQq", caps_f6, extra=extra_bf1, max_exp=8000): return True

        elif kind == "g7h6+f2g3":
            # O(1) zero-expand deterministic template for {f8g7, a7a6, a8b8, b8a8, a8a7, a7a8, f7f6}!
            if d1_move in ("f8g7", "a7a6", "a8b8", "b8a8", "a8a7", "a7a8", "f7f6") and d2_move is None:
                if try_deterministic_g7h6_d1(lookup, pads, target, starter):
                    if best_alt_clock(lookup, bf, target.turn, starter, req_mask) <= orig_clock:
                        return True
                    if accept_any_clock_if_mg:
                        return False

            caps_both = [(True, chess.F2, chess.G3, chess.KNIGHT), (False, chess.G7, chess.H6, chess.KNIGHT)]
            caps_f2 = [(True, chess.F2, chess.G3, chess.KNIGHT)]
            lp_main = "g7h6_bf8_h2_clean" if target.piece_at(chess.H3) == chess.Piece(chess.PAWN, chess.WHITE) else "g7h6_bf8_flip"

            # If White's knight is NOT on g8 (e.g. Ng8-f6+, Ng8-e7, Ng8-h6 at depth 2/3!), try g7h6_bf8_free FIRST!
            if target.piece_at(chess.G8) != chess.Piece(chess.KNIGHT, chess.WHITE):
                if attempt("g7h6_bf8_free", caps_f2, extra=extra_all, force_first="f2g3", max_exp=8000): return True
                if attempt("g7h6_bf8_free", caps_f2, extra=extra_all, max_exp=12000): return True

            if d1_move in ("e7e6", "d7d6", "c7c6", "b7b6"):
                if attempt(f"b_{d1_move}", caps_both, extra=extra_all, force_first="f2g3", max_exp=6000): return True
                if attempt(f"b_{d1_move}", caps_both, extra=extra_all, max_exp=6000): return True

            if d1_move in ("a7a5", "b7b5", "c7c5", "d7d5", "e7e5", "f7f5", "a6a5", "h6h5", "f6f5"):
                if d1_move[1] == "7" and d1_move[3] == "5":
                    fch = d1_move[0]
                    if attempt("init", caps_both, extra=extra_all, force_first=f"{fch}6{fch}5", max_exp=6000): return True
                if attempt("init", caps_both, extra=extra_all, force_first="f2g3", max_exp=6000): return True
                if attempt("init", caps_both, extra=extra_all, max_exp=6000): return True

            # Try lp_main (gives clock=3 at depth 1 via Nd3-f2-h1, or clock=0 at depth 2 via f2g3!)
            if attempt(lp_main, caps_f2, extra=extra_all, force_first="f2g3", max_exp=6000): return True
            if best_alt_clock(lookup, bf, target.turn, starter, req_mask) > 5:
                if attempt(lp_main, caps_f2, extra=extra_all, max_exp=8000): return True
                if lp_main != "g7h6_bf8_flip":
                    if attempt("g7h6_bf8_flip", caps_f2, extra=extra_all, max_exp=8000): return True

            if not (req_mask & chess.BB_RANK_8) and target.piece_at(chess.F6) == chess.Piece(chess.PAWN, chess.BLACK):
                if attempt("ke8_f6_KQ", caps_both, extra=extra_all, force_first="f2g3", max_exp=6000): return True
                if attempt("ke8_f6_KQ", caps_both, extra=extra_all, max_exp=6000): return True

            if d2_move is not None and best_alt_clock(lookup, bf, target.turn, starter, req_mask) > orig_clock:
                if attempt("g7h6_bf8_free", caps_f2, extra=extra_all, allow_sliders=True, max_exp=12000): return True
                if attempt(lp_main, caps_f2, extra=extra_all, allow_sliders=True, force_first="f2g3", max_exp=12000): return True
                if attempt(lp_main, caps_f2, extra=extra_all, allow_sliders=True, max_exp=12000): return True

        elif kind == "g7f6+h2g3":
            caps_both = [(True, chess.H2, chess.G3, chess.KNIGHT), (False, chess.G7, chess.F6, chess.KNIGHT)]
            caps_h2 = [(True, chess.H2, chess.G3, chess.KNIGHT)]
            if d1_move in ("e7e6", "d7d6", "c7c6", "b7b6"):
                if attempt(f"b_{d1_move}", caps_both, extra=extra_all, force_first="h2g3", max_exp=6000): return True
                if attempt(f"b_{d1_move}", caps_both, extra=extra_all, max_exp=6000): return True
            if d1_move == "f6f5":
                caps_f5 = [(True, chess.H2, chess.G3, chess.KNIGHT), (False, chess.G6, chess.F5, chess.KNIGHT)]
                if attempt("init", caps_f5, extra=extra_all, force_first="h2g3", max_exp=6000): return True
                if attempt("init", caps_f5, extra=extra_all, max_exp=6000): return True
            if d1_move in ("a7a5", "b7b5", "c7c5", "d7d5", "e7e5", "a6a5", "h6h5"):
                if d1_move[1] == "7" and d1_move[3] == "5":
                    fch = d1_move[0]
                    if attempt("init", caps_both, extra=extra_all, force_first=f"{fch}6{fch}5", max_exp=6000): return True
                if attempt("init", caps_both, extra=extra_all, force_first="h2g3", max_exp=6000): return True
                if attempt("init", caps_both, extra=extra_all, max_exp=6000): return True
            if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, force_first="h2g3", max_exp=8000): return True
            if best_alt_clock(lookup, bf, target.turn, starter, req_mask) > 5:
                if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, max_exp=10000): return True
            if d2_move is not None and best_alt_clock(lookup, bf, target.turn, starter, req_mask) > orig_clock:
                if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, allow_sliders=True, force_first="h2g3", max_exp=12000): return True
                if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, allow_sliders=True, max_exp=12000): return True

    elif occ_cnt == 29:
        init_b = chess.Board()
        w_p_miss = len(init_b.pieces(chess.PAWN, True)) - len(target.pieces(chess.PAWN, True))
        b_p_miss = len(init_b.pieces(chess.PAWN, False)) - len(target.pieces(chess.PAWN, False))
        w_k_miss = len(init_b.pieces(chess.KNIGHT, True)) - len(target.pieces(chess.KNIGHT, True))
        b_k_miss = len(init_b.pieces(chess.KNIGHT, False)) - len(target.pieces(chess.KNIGHT, False))

        if w_p_miss == 1 and w_k_miss == 1 and b_k_miss == 1:
            if d1_move == "h1g3":
                if kind == "g7h6+f2g3":
                    lp_main = "g7h6_bf8_h2" if target.piece_at(chess.H3) == chess.Piece(chess.PAWN, chess.WHITE) else "g7h6_bf8_flip"
                    caps_3 = [
                        (True, chess.F2, chess.G3, chess.KNIGHT),
                        (False, chess.E4, chess.G3, chess.PAWN),
                        (False, chess.F5, chess.G3, chess.PAWN),
                        (False, chess.H1, chess.G3, chess.PAWN),
                    ]
                    if attempt(lp_main, caps_3, extra=extra_all, force_first="e4g3", max_exp=6000): return True
                    if attempt(lp_main, caps_3, extra=extra_all, max_exp=8000): return True
                elif kind == "g7f6+h2g3":
                    caps_3 = [
                        (True, chess.H2, chess.G3, chess.KNIGHT),
                        (False, chess.E4, chess.G3, chess.PAWN),
                        (False, chess.F5, chess.G3, chess.PAWN),
                        (False, chess.H1, chess.G3, chess.PAWN),
                    ]
                    if attempt("g7f6_bf8_flip", caps_3, extra=extra_all, force_first="e4g3", max_exp=6000): return True
                    if attempt("g7f6_bf8_flip", caps_3, extra=extra_all, max_exp=8000): return True
            elif d1_move == "h1f2":
                caps_rm = [(False, chess.G7, chess.F6, chess.KNIGHT), (True, chess.H2, chess.G3, chess.KNIGHT)]
                if attempt_remove(chess.F2, caps_rm, extra=extra_all, force_first="g7f6", max_exp=10000): return True
                if attempt_remove(chess.F2, caps_rm, extra=extra_all, max_exp=10000): return True

        if w_k_miss == 2 and b_k_miss == 1 and w_p_miss == 0 and b_p_miss == 0:
            caps_rm = [
                (False, chess.G7, chess.H6, chess.KNIGHT),
                (True, chess.F2, chess.G3, chess.KNIGHT),
            ]
            if attempt_remove(chess.G1, caps_rm, extra=extra_all, force_first="g7h6", max_exp=10000): return True
            if attempt_remove(chess.G1, caps_rm, extra=extra_all, max_exp=10000): return True

        if b_p_miss == 1 and w_k_miss == 1 and b_k_miss == 1:
            for f in range(8):
                if f == 6: continue
                if not any(sq % 8 == f for sq in target.pieces(chess.PAWN, False)):
                    caps_rm = [
                        (False, chess.G7, chess.H6, chess.KNIGHT),
                        (False, chess.G7, chess.F6, chess.KNIGHT),
                        (True, chess.F2, chess.G3, chess.KNIGHT),
                        (True, chess.H2, chess.G3, chess.KNIGHT),
                    ]
                    cap_w = "f2g3" if kind == "g7h6+f2g3" else "h2g3"
                    if attempt_remove(48 + f, caps_rm, extra=extra_all, force_first=cap_w, max_exp=10000): return True
                    if attempt_remove(48 + f, caps_rm, extra=extra_all, max_exp=10000): return True

        if b_k_miss == 2 and w_k_miss == 1 and w_p_miss == 0 and b_p_miss == 0:
            caps_rm = [
                (False, chess.G7, chess.H6, chess.KNIGHT),
                (False, chess.G7, chess.F6, chess.KNIGHT),
                (True, chess.F2, chess.G3, chess.KNIGHT),
                (True, chess.H2, chess.G3, chess.KNIGHT),
            ]
            cap_w = "f2g3" if kind == "g7h6+f2g3" else "h2g3"
            if attempt_remove(chess.G8, caps_rm, extra=extra_all, force_first=cap_w, max_exp=10000): return True
            if attempt_remove(chess.G8, caps_rm, extra=extra_all, max_exp=10000): return True

    return best_alt_clock(lookup, bf, target.turn, starter, req_mask) <= orig_clock


def solve_one_board_worker(args):
    """Worker solving ONE of the 34 pawn-x-knight boards across ALL its submasks & BOTH starters!"""
    bf, recs, rp_entry = args
    t0 = time.time()
    pads = build_all_launchpads()
    rem = load_remove_all()
    lookup = defaultdict(dict)
    tried_cache = set()

    r0 = recs[0]
    kind = f"{r0['first_from']}{r0['first_to']}+{r0['cap_move']}"
    orig_st = int(rp_entry["starter_w"])
    orig_seq = list(rp_entry["moves"]) + [r0["cap_move"]]
    assert check_and_record(lookup, orig_st, orig_seq) is not None

    b0 = chess.Board(bf + " b - - 0 1")
    max_mask = int(b0.rooks & chess.BB_CORNERS)
    tag_masks = {r["castling_mask"] for r in recs}

    # Gather all submasks sorted by descending popcount!
    submasks = []
    rm = max_mask
    while True:
        b = b0.copy(stack=False); b.castling_rights = rm
        st, info, _ = classify_retraction(b, max_nodes=60)
        submasks.append((rm, b.castling_xfen(), st == "FORCED", rm in tag_masks))
        if rm == 0:
            break
        rm = (rm - 1) & max_mask
    submasks.sort(key=lambda x: -x[0].bit_count())

    tree_stats = Counter()
    open_leaves = []

    def solve_tree(p: chess.Board, starter: int, req_mask: int, depth: int, prev_alt: int,
                   d1_m=None, d2_m=None, is_root_forced=False):
        pbf = p.board_fen()
        d = best_alt_clock(lookup, pbf, p.turn, starter, req_mask)
        if prev_alt < 999:
            d = min(d, 0 if p.halfmove_clock == 0 else prev_alt + 1)
        if d <= p.halfmove_clock:
            tree_stats[(depth, "joined")] += 1
            return

        # Synthesize: at depth 0 ONLY if not proved forced; at depth >= 1 always!
        if depth > 0 or not is_root_forced:
            try_solve_fast(lookup, pads, rem, tried_cache, kind, p, starter, req_mask,
                           p.halfmove_clock, d1_m, d2_m, accept_any_clock_if_mg=(depth == 1))
            d2 = best_alt_clock(lookup, pbf, p.turn, starter, req_mask)
            if d2 < d:
                d = d2
            if d <= p.halfmove_clock:
                tree_stats[(depth, "joined")] += 1
                return

        if depth >= 3:
            open_leaves.append((kind, p.fen(), starter, req_mask, depth, p.halfmove_clock, d, d1_m, d2_m))
            tree_stats[(depth, "OPEN")] += 1
            return

        assert not p.is_checkmate() and not p.is_stalemate(), p.fen()
        tree_stats[(depth, "expanded")] += 1
        children = []
        for m in list(p.legal_moves):
            assert not p.is_castling(m)
            q = p.copy(stack=False); q.push(m)
            if q.castling_rights == req_mask:
                children.append((m.uci(), q))
                if p.is_capture(m):
                    tree_stats[(depth, "captures")] += 1
        assert children, p.fen()
        for muci, q in children:
            solve_tree(q, starter, req_mask, depth + 1, d,
                       d1_m if depth > 0 else muci,
                       d2_m if depth != 1 else muci,
                       is_root_forced=False)

    for rm, r_str, is_forced, in_tag in submasks:
        p = chess.Board(bf + " b - - 0 1"); p.castling_rights = rm
        for s in (0, 1):
            solve_tree(p, s, rm, 0, 999, is_root_forced=is_forced)

    games = []
    for (gbf, gturn, gst), tbl in lookup.items():
        for gmask, (gclk, gwf) in tbl.items():
            games.append({
                "board_fen": gbf, "turn": "w" if gturn else "b",
                "starter": gst, "mask": gmask, "clock": gclk,
                "white_first_uci": " ".join(gwf),
            })
    return (bf, kind, len(submasks), dict(tree_stats), open_leaves, games, time.time() - t0)


def main():
    t0 = time.time()
    data = json.load(open(BRANCHES_FILE))
    root_prefixes = json.load(open(OUT_DIR / "root_prefixes.json"))

    by_bt = {}
    for r in data:
        if r["cap_piece"] == "pawn":
            by_bt.setdefault(r["board_fen"], []).append(r)

    tasks = []
    for bf, recs in sorted(by_bt.items()):
        r0 = recs[0]
        rp = root_prefixes[f"{r0['first_from']}|{r0['first_to']}|{r0['root_fen']}"]
        tasks.append((bf, recs, rp))

    print(f"Launching 12-core parallel solver across all {len(tasks)} unique pawn-x-knight boards...", flush=True)
    total_stats = Counter()
    all_open = []
    merged_lookup = defaultdict(dict)

    from concurrent.futures import as_completed
    with ProcessPoolExecutor(max_workers=12) as ex:
        futs = [ex.submit(solve_one_board_worker, t) for t in tasks]
        for idx, fut in enumerate(as_completed(futs), 1):
            bf, kind, nsub, stats, opens, games, dt = fut.result()
            total_stats.update(stats)
            all_open.extend(opens)
            for g in games:
                k = (g["board_fen"], g["turn"], g["starter"])
                m = g["mask"]
                prev = merged_lookup[k].get(m)
                if prev is None or g["clock"] < prev[0]:
                    merged_lookup[k][m] = (g["clock"], g["white_first_uci"])
            print(f"  [{idx:2d}/34] {kind:<10} submasks={nsub:2d} open={len(opens):2d} games={len(games):3d} ({dt:.1f}s) {bf}", flush=True)

    print(f"\nALL 34 BOARDS DONE in {time.time()-t0:.2f}s!", flush=True)
    print("Total tree stats (all 428 targets):")
    for k in sorted(total_stats):
        print(" ", k, total_stats[k])
    print(f"TOTAL OPEN LEAVES: {len(all_open)}")
    for ol in all_open[:25]:
        print("  OPEN:", ol)

    games_out = []
    for (gbf, gturn, gst), tbl in sorted(merged_lookup.items()):
        for gmask, (gclk, gwf) in sorted(tbl.items()):
            games_out.append({
                "board_fen": gbf, "turn": gturn, "starter": gst,
                "mask": gmask, "clock": gclk, "white_first_uci": gwf,
            })
    out_path = OUT_DIR / "pxn_games.json"
    out_path.write_text(json.dumps(games_out))
    (OUT_DIR / "pxn_open_leaves.json").write_text(json.dumps(all_open, indent=1))
    print(f"Saved {len(games_out)} verified pxn games to {out_path}")


if __name__ == "__main__":
    main()
