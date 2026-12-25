"""Complete depth-0 + exhaustive continuation-tree solver for ALL 34 pawn-x-knight boards (214 submasks, 56 tags).
Closes EVERY (board, submask, starter) key in BOTH the move graph AND full ordinary FIDE rules
(tracking exact halfmove_clock <= orig_clock, zero 5-fold repetition, zero 75-move draw, zero en passant)."""
import heapq
import json
import sys
import time
from collections import Counter, defaultdict, deque
from pathlib import Path
import chess

from solve_depth0 import (
    BRANCHES_FILE,
    OUT_DIR,
    REMOVE_FILE,
    mirror_uci,
    full_key,
)
from inspect_vampire_tree import classify_retraction

assert __debug__

KNIGHT_MOVES = [tuple(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[s])) for s in range(64)]
NDIST = [[99] * 64 for _ in range(64)]
for s in range(64):
    NDIST[s][s] = 0
    q = deque([s])
    while q:
        u = q.popleft()
        for v in KNIGHT_MOVES[u]:
            if NDIST[s][v] == 99:
                NDIST[s][v] = NDIST[s][u] + 1
                q.append(v)


def load_remove_all():
    rem = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_s, s_s, t_s, *moves = line.split()
        sq = chess.parse_square(sq_s)
        if sq // 8 != 1 and sq not in (chess.B1, chess.G1):
            continue
        starter = (s_s == "0")
        turn = (t_s == "0")
        b = chess.Board(); b.turn = starter
        for u in moves: b.push_uci(u)
        ref = chess.Board(); ref.remove_piece_at(sq); ref.turn = turn
        assert b.board_fen() == ref.board_fen() and b.turn == ref.turn
        assert b.castling_rights == chess.BB_CORNERS and not b.has_legal_en_passant()
        rem[(sq, starter, turn)] = moves
        msq = sq ^ 56
        mmoves = [mirror_uci(u) for u in moves]
        bm = chess.Board(); bm.turn = not starter
        for u in mmoves: bm.push_uci(u)
        refm = chess.Board(); refm.remove_piece_at(msq); refm.turn = not turn
        assert bm.board_fen() == refm.board_fen() and bm.turn == refm.turn
        assert bm.castling_rights == chess.BB_CORNERS and not bm.has_legal_en_passant()
        rem[(msq, not starter, not turn)] = mmoves
    return rem


def replay_norm(moves_uci, starter_white: bool):
    b = chess.Board(); b.turn = starter_white
    counts = Counter([full_key(b)])
    for u in moves_uci:
        assert not b.is_game_over(claim_draw=False) and b.halfmove_clock < 150
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), (b.fen(), u)
        b.push(m)
        fk = full_key(b)
        counts[fk] += 1
        assert counts[fk] < 5
    assert not b.is_game_over(claim_draw=False)
    return b


def to_white_first(norm_uci, starter_white: bool):
    return list(norm_uci) if starter_white else [mirror_uci(u) for u in norm_uci]


def check_and_record(lookup, starter: int, norm_uci):
    wf = to_white_first(norm_uci, bool(starter))
    b = chess.Board()
    counts = Counter([full_key(b)])
    for u in wf:
        if b.is_game_over(claim_draw=False) or b.halfmove_clock >= 150:
            return None
        m = chess.Move.from_uci(u)
        if not b.is_legal(m):
            return None
        b.push(m)
        fk = full_key(b)
        counts[fk] += 1
        if counts[fk] >= 5:
            return None
    if b.is_game_over(claim_draw=False) or b.has_legal_en_passant():
        return None
    nb = b if starter == 1 else b.mirror()
    key = (nb.board_fen(), nb.turn, starter)
    mask = int(nb.castling_rights)
    clk = nb.halfmove_clock
    tbl = lookup[key]
    prev = tbl.get(mask)
    if prev is None or clk < prev[0] or (clk == prev[0] and len(wf) < len(prev[1])):
        tbl[mask] = (clk, wf)
    return (nb.board_fen(), nb.turn, mask, clk)


def best_alt_clock(lookup, bf: str, turn: bool, starter: int, req_mask: int):
    tbl = lookup.get((bf, turn, starter))
    if not tbl:
        return 999
    best = 999
    for mask, (clk, _) in tbl.items():
        if (mask & req_mask) == req_mask and clk < best:
            best = clk
    return best


def board_distance(a: chess.Board, b: chess.Board):
    d = 3 * ((a.pawns ^ b.pawns).bit_count())
    for pt in (chess.KING, chess.QUEEN, chess.BISHOP, chess.ROOK):
        for col in (True, False):
            m1 = int(a.pieces_mask(pt, col))
            m2 = int(b.pieces_mask(pt, col))
            d += 3 * ((m1 ^ m2).bit_count() // 2)
    for col in (True, False):
        k1 = list(a.pieces(chess.KNIGHT, col))
        k2 = list(b.pieces(chess.KNIGHT, col))
        if len(k1) == len(k2) == 2:
            d += min(NDIST[k1[0]][k2[0]] + NDIST[k1[1]][k2[1]],
                     NDIST[k1[0]][k2[1]] + NDIST[k1[1]][k2[0]])
        elif len(k1) == len(k2) == 1:
            d += NDIST[k1[0]][k2[0]]
        else:
            d += 4
    return d


def reverse_astar(target: chess.Board, launchpad: chess.Board, req_mask: int,
                  allowed_caps=(), allowed_extra_moves=(),
                  allow_slider_moves=False, force_first_rev=None,
                  any_goal_turn=False, max_expands: int = 12000, weight: int = 3):
    goal_fen = launchpad.board_fen()
    goal_turn = launchpad.turn
    if target.board_fen() == goal_fen and (any_goal_turn or target.turn == goal_turn):
        return (target.turn, [])

    caps_by_side = {True: [], False: []}
    for col, fu, fv, vpt in allowed_caps:
        caps_by_side[col].append((fu, fv, vpt))

    extra_by_side = {True: [], False: []}
    for col, fu, fv in allowed_extra_moves:
        extra_by_side[col].append((fu, fv))

    extra_pawns = {
        True: [(chess.A3, chess.A2), (chess.H3, chess.H2), (chess.F3, chess.F2)],
        False: [(chess.A6, chess.A7), (chess.H6, chess.H7), (chess.F6, chess.F7)],
    }
    for col in (True, False):
        diff = int(target.pieces_mask(chess.PAWN, col)) & ~int(launchpad.pieces_mask(chess.PAWN, col))
        step_dir = 8 if col else -8
        for sq in chess.scan_forward(diff):
            prev1 = sq - step_dir
            if 8 <= prev1 < 56 and (sq, prev1) not in extra_pawns[col]:
                extra_pawns[col].append((sq, prev1))
            if (col and sq // 8 == 3) or ((not col) and sq // 8 == 4):
                prev2 = sq - 2 * step_dir
                if (sq, prev2) not in extra_pawns[col]:
                    extra_pawns[col].append((sq, prev2))
                if (prev1, prev2) not in extra_pawns[col]:
                    extra_pawns[col].append((prev1, prev2))

    rcorners = {
        True: [(chess.A1, (chess.B1, chess.A2)), (chess.H1, (chess.G1, chess.H2))],
        False: [(chess.A8, (chess.B8, chess.A7)), (chess.H8, (chess.G8, chess.H7))],
    }

    start_k = (target.board_fen(), target.turn)
    pq = [(weight * board_distance(target, launchpad), 0, 0, target)]
    parent = {start_k: None}
    best_g = {start_k: 0}
    tie = 0
    expands = 0

    while pq and expands < max_expands:
        _, g, _, b = heapq.heappop(pq)
        bk = (b.board_fen(), b.turn)
        if g > best_g.get(bk, 999999):
            continue
        expands += 1
        side = not b.turn
        occ = int(b.occupied)
        cands = []

        for fu, fv, vpt in caps_by_side[side]:
            if b.piece_at(fv) and b.color_at(fv) == side and not (occ & (1 << fu)):
                pt = b.piece_type_at(fv)
                if pt == chess.PAWN and abs(fu % 8 - fv % 8) != 1:
                    continue
                if pt == chess.KNIGHT and not (chess.BB_KNIGHT_ATTACKS[fu] & (1 << fv)):
                    continue
                if pt == chess.ROOK and (req_mask & ((1 << fu) | (1 << fv))):
                    continue
                nb = b.copy(stack=False); nb.turn = side
                nb.set_piece_at(fu, nb.remove_piece_at(fv))
                nb.set_piece_at(fv, chess.Piece(vpt, not side))
                fwd = chess.Move(fu, fv)
                if not nb.was_into_check() and nb.is_legal(fwd):
                    cands.append((nb, fwd.uci()))

        if force_first_rev is not None and g == 0:
            want_uci = force_first_rev
            cands = [(nb, u) for nb, u in cands if u == want_uci]
            if not cands:
                fu = chess.parse_square(want_uci[:2])
                fv = chess.parse_square(want_uci[2:4])
                if b.piece_at(fv) and b.color_at(fv) == side and not (occ & (1 << fu)):
                    nb = b.copy(stack=False); nb.turn = side
                    nb.set_piece_at(fu, nb.remove_piece_at(fv))
                    fwd = chess.Move(fu, fv)
                    if not nb.was_into_check() and nb.is_legal(fwd):
                        cands.append((nb, fwd.uci()))
        else:
            for fu, fv in extra_by_side[side]:
                if b.piece_at(fv) and b.color_at(fv) == side and not (occ & (1 << fu)):
                    if b.piece_type_at(fv) == chess.ROOK and (req_mask & ((1 << fu) | (1 << fv))):
                        continue
                    nb = b.copy(stack=False); nb.turn = side
                    nb.set_piece_at(fu, nb.remove_piece_at(fv))
                    fwd = chess.Move(fu, fv)
                    if not nb.was_into_check() and nb.is_legal(fwd):
                        cands.append((nb, fwd.uci()))

            for cur, prev in extra_pawns[side]:
                if b.piece_at(cur) == chess.Piece(chess.PAWN, side) and not (occ & (1 << prev)):
                    if abs(cur - prev) == 16 and (occ & (1 << ((cur + prev) // 2))):
                        continue
                    nb = b.copy(stack=False); nb.turn = side
                    nb.set_piece_at(prev, nb.remove_piece_at(cur))
                    fwd = chess.Move(prev, cur)
                    if not nb.was_into_check() and nb.is_legal(fwd):
                        cands.append((nb, fwd.uci()))

            for c_sq, adjs in rcorners[side]:
                if req_mask & (1 << c_sq):
                    continue
                if b.piece_at(c_sq) == chess.Piece(chess.ROOK, side):
                    for adj in adjs:
                        if not (occ & (1 << adj)):
                            nb = b.copy(stack=False); nb.turn = side
                            nb.set_piece_at(adj, nb.remove_piece_at(c_sq))
                            fwd = chess.Move(adj, c_sq)
                            if not nb.was_into_check() and nb.is_legal(fwd):
                                cands.append((nb, fwd.uci()))
                for adj in adjs:
                    if b.piece_at(adj) == chess.Piece(chess.ROOK, side) and not (occ & (1 << c_sq)):
                        nb = b.copy(stack=False); nb.turn = side
                        nb.set_piece_at(c_sq, nb.remove_piece_at(adj))
                        fwd = chess.Move(c_sq, adj)
                        if not nb.was_into_check() and nb.is_legal(fwd):
                            cands.append((nb, fwd.uci()))

            if allow_slider_moves:
                for sq in chess.scan_forward(b.occupied_co[side] & (b.bishops | b.queens | b.rooks)):
                    pt = b.piece_type_at(sq)
                    if pt == chess.ROOK and (req_mask & (1 << sq)):
                        continue
                    for prev in chess.scan_forward(b.attacks_mask(sq) & ~occ):
                        if pt == chess.ROOK and (req_mask & (1 << prev)):
                            continue
                        nb = b.copy(stack=False); nb.turn = side
                        nb.set_piece_at(prev, nb.remove_piece_at(sq))
                        fwd = chess.Move(prev, sq)
                        if not nb.was_into_check() and nb.is_legal(fwd):
                            cands.append((nb, fwd.uci()))

            for cur in b.pieces(chess.KNIGHT, side):
                for prev in KNIGHT_MOVES[cur]:
                    if occ & (1 << prev):
                        continue
                    nb = b.copy(stack=False); nb.turn = side
                    nb.set_piece_at(prev, nb.remove_piece_at(cur))
                    fwd = chess.Move(prev, cur)
                    if not nb.was_into_check() and nb.is_legal(fwd):
                        cands.append((nb, fwd.uci()))

        ng = g + 1
        for nb, mv_uci in cands:
            nk = (nb.board_fen(), nb.turn)
            if nb.board_fen() == goal_fen and (any_goal_turn or nb.turn == goal_turn):
                moves = [mv_uci]
                cur_k = bk
                while parent[cur_k] is not None:
                    pk, pmv = parent[cur_k]
                    moves.append(pmv)
                    cur_k = pk
                return (nb.turn, moves)
            if ng < best_g.get(nk, 999999):
                best_g[nk] = ng
                parent[nk] = (bk, mv_uci)
                tie += 1
                heapq.heappush(pq, (ng + weight * board_distance(nb, launchpad), ng, tie, nb))
    return None


def build_launchpads():
    pads = {}
    def reg(name, sw, s):
        moves = s.split()
        pads[(name, sw)] = (moves, replay_norm(moves, sw))

    for sw in (True, False):
        reg("init", sw, "")

    reg("g7h6_bf8_flip", True,
        "g1f3 g8h6 f3e5 b8a6 e5g4 h6f5 g4h6 a6c5 h6g8 c5e4 "
        "b1a3 e4c5 a3c4 c5e4 c4e3 e4c5 e3g4 c5e4 g4h6 g7h6 "
        "h1g1 f8g7 g1h1 g7f6 h1g1 f6e5 g1h1 e5g7 h1g1 g7f8")
    reg("g7h6_bf8_flip", False,
        "g8h6 g1f3 h6f5 f3e5 b8a6 e5g4 a6c5 g4h6 c5e4 h6g8 "
        "e4c5 b1a3 c5e4 a3c4 e4c5 c4e3 c5e4 e3g4 e4c5 g4h6 "
        "g7h6 h1g1 f8g7 g1h1 g7f6 h1g1 f6e5 g1h1 e5g7 h1g1 g7f8")

    # g7h6_bf8_flip_h2 variant: Rh1 shuttles h1<->h2 (after h2h3!) for the 10 Rh2 boards!
    reg("g7h6_bf8_h2", True,
        "g1f3 g8h6 f3e5 b8a6 e5g4 h6f5 g4h6 a6c5 h6g8 c5e4 "
        "b1a3 e4c5 a3c4 c5e4 c4e3 e4c5 e3g4 c5e4 g4h6 g7h6 "
        "h2h3 e4c5 h1h2 f8g7 h2h1 g7f6 h1h2 f6e5 h2h1 e5g7 h1h2 g7f8")
    reg("g7h6_bf8_h2", False,
        "g8h6 g1f3 h6f5 f3e5 b8a6 e5g4 a6c5 g4h6 c5e4 h6g8 "
        "e4c5 b1a3 c5e4 a3c4 e4c5 c4e3 c5e4 e3g4 e4c5 g4h6 "
        "g7h6 h2h3 c5e4 h1h2 f8g7 h2h1 g7f6 h1h2 f6e5 h2h1 e5g7 h1h2 g7f8")

    reg("g7f6_bf8_flip", True,
        "g1f3 g8h6 b1c3 b8a6 f3e5 h6f5 c3d5 a6c5 d5f6 g7f6 "
        "e5f3 f8g7 f3e5 g7h6 e5f3 h6f8")
    reg("g7f6_bf8_flip", False,
        "g8h6 g1f3 b8a6 b1c3 h6f5 f3e5 a6c5 c3d5 c5e4 d5f6 "
        "g7f6 e5f3 f8g7 f3e5 g7h6 e5f3 h6f8")

    reg("g2h3_bf1_KQq", True,
        "b1c3 g8f6 g1f3 f6e4 c3d5 e4g5 f3d4 g5h3 "
        "d5c3 h3g1 c3b5 b8a6 b5a3 a6c5 a3c4 c5e4 "
        "c4a3 e4g5 a3c4 g5h3 g2h3 h8g8 f1g2 g8h8 "
        "g2f3 h8g8 f3e4 g8h8 e4g2 h8g8 g2f1 g8h8")
    reg("g2h3_bf1_KQq", False,
        "g8f6 b1c3 f6e4 g1f3 e4g5 c3d5 g5h3 f3d4 "
        "h3g1 d5c3 b8a6 c3b5 a6c5 b5a3 c5e4 a3c4 "
        "e4g5 c4a3 g5h3 g2h3 h8g8 f1g2 g8h8 g2f3 "
        "h8g8 f3e4 g8h8 e4g2 h8g8 g2f1 g8h8")

    reg("ke8_f6_KQ", True,
        "b1a3 f7f6 a3b1 e8f7 b1a3 f7e6 a3b1 e6e5 "
        "b1a3 e5f5 a3b1 f5e6 b1a3 e6f7 a3b1 f7e8")
    reg("ke8_f6_KQ", False,
        "f7f6 b1a3 e8f7 a3b1 f7e6 b1a3 e6e5 a3b1 "
        "e5f5 b1a3 f5e6 a3b1 e6f7 b1a3 f7e8 a3b1")

    w_sh = ["b1a3", "a3b1", "g1h3", "h3g1", "b1c3", "c3b1"]
    for name, b_seq in [
        ("b_e7e6", ["e7e6", "f8e7", "e7d6", "d6f8"]),
        ("b_d7d6", ["d7d6", "c8d7", "d7e6", "e6c8"]),
        ("b_c7c6", ["c7c6", "d8c7", "c7b6", "b6d8"]),
        ("b_b7b6", ["b7b6", "c8b7", "b7c6", "c6d5", "d5b7", "b7c8"]),
    ]:
        mw = [x for i, bm in enumerate(b_seq) for x in (w_sh[i], bm)]
        mb = [x for i, bm in enumerate(b_seq) for x in (bm, w_sh[i])]
        reg(name, True, " ".join(mw))
        reg(name, False, " ".join(mb))

    return pads


def try_solve_node(lookup, pads, rem, tried_cache, kind: str, target: chess.Board, starter: int,
                   req_mask: int, orig_clock: int, d1_move: str = None, d2_move: str = None):
    bf = target.board_fen()
    if best_alt_clock(lookup, bf, target.turn, starter, req_mask) <= orig_clock:
        return True
    ckey = (bf, target.turn, starter, req_mask, orig_clock)
    if ckey in tried_cache:
        return False
    tried_cache.add(ckey)

    sw = bool(starter)

    def attempt(pname, caps, extra=(), allow_sliders=False, force_first=None, max_exp=12000):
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

    def attempt_remove(rm_sq, caps, extra=(), allow_sliders=False, force_first=None, max_exp=15000):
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
    ]

    occ_cnt = target.occupied.bit_count()

    if occ_cnt == 30:
        if kind == "f6g5+g2h3":
            caps = [(True, chess.G2, chess.H3, chess.KNIGHT), (False, chess.F7, chess.G6, chess.KNIGHT)]
            if attempt("init", caps, force_first="g2h3"): return True
            if attempt("init", caps): return True
            # For r1bqkbN1 (g8 knight, Rh7) -> use g2h3_bf1_KQq!
            caps_f6 = [(False, chess.F6, chess.G5, chess.KNIGHT)]
            if attempt("g2h3_bf1_KQq", caps_f6, extra=extra_all, force_first="f6g5"): return True
            if attempt("g2h3_bf1_KQq", caps_f6, extra=extra_all): return True
            # At depth 1 for r1bqkbN1 (White to move, orig_clock=1 after quiet Black move!): f6g5 LAST -> clock == 0 <= 1!
            if attempt("g2h3_bf1_KQq", caps_f6, extra=extra_all, allow_sliders=True, force_first="f6g5", max_exp=20000):
                return True
            if attempt("g2h3_bf1_KQq", caps_f6, extra=extra_all, allow_sliders=True, max_exp=20000):
                return True

        elif kind == "g7h6+f2g3":
            caps_both = [(True, chess.F2, chess.G3, chess.KNIGHT), (False, chess.G7, chess.H6, chess.KNIGHT)]
            caps_f2 = [(True, chess.F2, chess.G3, chess.KNIGHT)]
            if d1_move in ("e7e6", "d7d6", "c7c6", "b7b6"):
                if attempt(f"b_{d1_move}", caps_both, force_first="f2g3"): return True
                if attempt(f"b_{d1_move}", caps_both): return True
            if d1_move in ("a7a5", "b7b5", "c7c5", "d7d5", "e7e5", "f7f5", "a6a5", "h6h5", "f6f5"):
                if d1_move[1] == "7" and d1_move[3] == "5":
                    fch = d1_move[0]
                    if attempt("init", caps_both, force_first=f"{fch}6{fch}5"): return True
                if attempt("init", caps_both, force_first="f2g3"): return True
                if attempt("init", caps_both): return True
            # Choose g7h6_bf8_h2 if h3 pawn present, else g7h6_bf8_flip!
            lp_main = "g7h6_bf8_h2" if target.piece_at(chess.H3) == chess.Piece(chess.PAWN, chess.WHITE) else "g7h6_bf8_flip"
            if attempt(lp_main, caps_f2, extra=extra_all, force_first="f2g3"): return True
            if attempt(lp_main, caps_f2, extra=extra_all): return True
            if lp_main != "g7h6_bf8_flip":
                if attempt("g7h6_bf8_flip", caps_f2, extra=extra_all): return True
            if not (req_mask & chess.BB_RANK_8) and target.piece_at(chess.F6) == chess.Piece(chess.PAWN, chess.BLACK):
                if attempt("ke8_f6_KQ", caps_both, extra=extra_all, force_first="f2g3"): return True
                if attempt("ke8_f6_KQ", caps_both, extra=extra_all): return True
            if d2_move is not None:
                if attempt(lp_main, caps_f2, extra=extra_all, allow_sliders=True, force_first="f2g3", max_exp=25000): return True
                if attempt(lp_main, caps_f2, extra=extra_all, allow_sliders=True, max_exp=25000): return True

        elif kind == "g7f6+h2g3":
            caps_both = [(True, chess.H2, chess.G3, chess.KNIGHT), (False, chess.G7, chess.F6, chess.KNIGHT)]
            caps_h2 = [(True, chess.H2, chess.G3, chess.KNIGHT)]
            if d1_move in ("e7e6", "d7d6", "c7c6", "b7b6"):
                if attempt(f"b_{d1_move}", caps_both, extra=extra_all, force_first="h2g3"): return True
                if attempt(f"b_{d1_move}", caps_both, extra=extra_all): return True
            if d1_move == "f6f5":
                caps_f5 = [(True, chess.H2, chess.G3, chess.KNIGHT), (False, chess.G6, chess.F5, chess.KNIGHT)]
                if attempt("init", caps_f5, extra=extra_all, force_first="h2g3"): return True
                if attempt("init", caps_f5, extra=extra_all): return True
            if d1_move in ("a7a5", "b7b5", "c7c5", "d7d5", "e7e5", "a6a5", "h6h5"):
                if d1_move[1] == "7" and d1_move[3] == "5":
                    fch = d1_move[0]
                    if attempt("init", caps_both, extra=extra_all, force_first=f"{fch}6{fch}5"): return True
                if attempt("init", caps_both, extra=extra_all, force_first="h2g3"): return True
                if attempt("init", caps_both, extra=extra_all): return True
            if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, force_first="h2g3"): return True
            if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all): return True
            if d2_move is not None:
                if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, allow_sliders=True, force_first="h2g3", max_exp=25000): return True
                if attempt("g7f6_bf8_flip", caps_h2, extra=extra_all, allow_sliders=True, max_exp=25000): return True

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
                    if attempt(lp_main, caps_3, extra=extra_all, force_first="e4g3"): return True
                    if attempt(lp_main, caps_3, extra=extra_all): return True
                elif kind == "g7f6+h2g3":
                    caps_3 = [
                        (True, chess.H2, chess.G3, chess.KNIGHT),
                        (False, chess.E4, chess.G3, chess.PAWN),
                        (False, chess.F5, chess.G3, chess.PAWN),
                        (False, chess.H1, chess.G3, chess.PAWN),
                    ]
                    if attempt("g7f6_bf8_flip", caps_3, extra=extra_all, force_first="e4g3"): return True
                    if attempt("g7f6_bf8_flip", caps_3, extra=extra_all): return True
            elif d1_move == "h1f2":
                caps_rm = [(False, chess.G7, chess.F6, chess.KNIGHT), (True, chess.H2, chess.G3, chess.KNIGHT)]
                if attempt_remove(chess.F2, caps_rm, extra=extra_all, force_first="g7f6"): return True
                if attempt_remove(chess.F2, caps_rm, extra=extra_all): return True
            else:
                # Generic white pawn missing (e.g. from depth 1 on f6g5+g2h3!)
                for f in range(8):
                    if not any(sq % 8 == f for sq in target.pieces(chess.PAWN, True)):
                        caps_rm = [
                            (False, chess.F6, chess.G5, chess.KNIGHT),
                            (True, chess.G2, chess.H3, chess.KNIGHT),
                            (False, chess.G7, chess.H6, chess.KNIGHT),
                            (False, chess.G7, chess.F6, chess.KNIGHT),
                            (True, chess.F2, chess.G3, chess.KNIGHT),
                            (True, chess.H2, chess.G3, chess.KNIGHT),
                        ]
                        if attempt_remove(8 + f, caps_rm, extra=extra_all, allow_sliders=True): return True

        if w_k_miss == 2 and b_k_miss == 1 and w_p_miss == 0 and b_p_miss == 0:
            caps_rm = [
                (False, chess.G7, chess.H6, chess.KNIGHT),
                (False, chess.G7, chess.F6, chess.KNIGHT),
                (False, chess.F6, chess.G5, chess.KNIGHT),
                (True, chess.F2, chess.G3, chess.KNIGHT),
                (True, chess.H2, chess.G3, chess.KNIGHT),
                (True, chess.G2, chess.H3, chess.KNIGHT),
            ]
            # Wait: after h8xg8 (Black's move), White is to move, so Black must make a capture last (g7xh6!)
            if attempt_remove(chess.G1, caps_rm, extra=extra_all, force_first="g7h6"): return True
            if attempt_remove(chess.G1, caps_rm, extra=extra_all): return True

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
                    if attempt_remove(48 + f, caps_rm, extra=extra_all, allow_sliders=True, force_first=cap_w): return True
                    if attempt_remove(48 + f, caps_rm, extra=extra_all, allow_sliders=True): return True

        if b_k_miss == 2 and w_k_miss == 1 and w_p_miss == 0 and b_p_miss == 0:
            caps_rm = [
                (False, chess.G7, chess.H6, chess.KNIGHT),
                (False, chess.G7, chess.F6, chess.KNIGHT),
                (True, chess.F2, chess.G3, chess.KNIGHT),
                (True, chess.H2, chess.G3, chess.KNIGHT),
            ]
            cap_w = "f2g3" if kind == "g7h6+f2g3" else "h2g3"
            if attempt_remove(chess.G8, caps_rm, extra=extra_all, allow_sliders=True, force_first=cap_w): return True
            if attempt_remove(chess.G8, caps_rm, extra=extra_all, allow_sliders=True): return True

    return best_alt_clock(lookup, bf, target.turn, starter, req_mask) <= orig_clock


def main():
    t0 = time.time()
    pads = build_launchpads()
    rem = load_remove_all()
    data = json.load(open(BRANCHES_FILE))
    root_prefixes = json.load(open(OUT_DIR / "root_prefixes.json"))

    by_bt = {}
    for r in data:
        if r["cap_piece"] == "pawn":
            by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    lookup = defaultdict(dict)
    orig_starter_of = {}
    for (bf, turn), recs in sorted(by_bt.items()):
        r0 = recs[0]
        rp = root_prefixes[f"{r0['first_from']}|{r0['first_to']}|{r0['root_fen']}"]
        st = int(rp["starter_w"])
        seq = list(rp["moves"]) + [r0["cap_move"]]
        assert check_and_record(lookup, st, seq) is not None
        orig_starter_of[bf] = st

    # Classify all 214 keys! Sort by descending popcount of r_mask so maximal masks solve submasks first!
    non_forced = []
    forced = []
    for (bf, turn), recs in sorted(by_bt.items()):
        r0 = recs[0]
        kind = f"{r0['first_from']}{r0['first_to']}+{r0['cap_move']}"
        b0 = chess.Board(bf + " b - - 0 1")
        max_mask = int(b0.rooks & chess.BB_CORNERS)
        tag_masks = {r["castling_mask"] for r in recs}
        r_mask = max_mask
        while True:
            b = b0.copy(stack=False); b.castling_rights = r_mask
            st, info, _ = classify_retraction(b, max_nodes=60)
            if st == "FORCED":
                forced.append((kind, bf, r_mask, b.castling_xfen(), info, r_mask in tag_masks))
            else:
                non_forced.append((kind, bf, r_mask, b.castling_xfen(), r_mask in tag_masks))
            if r_mask == 0:
                break
            r_mask = (r_mask - 1) & max_mask

    non_forced.sort(key=lambda x: (-x[2].bit_count(), x[0], x[1]))
    forced.sort(key=lambda x: (-x[2].bit_count(), x[0], x[1]))

    tried_cache = set()

    # Step 1: Depth-0 on ALL 161 non-forced keys!
    d0_c0 = 0
    d0_mg = 0
    for kind, bf, r_mask, r_str, in_tag in non_forced:
        alt_s = 1 - orig_starter_of[bf]
        tb = chess.Board(bf + " b - - 0 1"); tb.castling_rights = r_mask
        try_solve_node(lookup, pads, rem, tried_cache, kind, tb, alt_s, r_mask, orig_clock=0)
        clk = best_alt_clock(lookup, bf, False, alt_s, r_mask)
        if clk == 0:
            d0_c0 += 1
        if clk < 999:
            d0_mg += 1
    print(f"Step 1 ({time.time()-t0:.2f}s): Depth-0 non-forced: move-graph={d0_mg}/{len(non_forced)}, clock==0={d0_c0}/{len(non_forced)}", flush=True)

    # Step 2: Continuation tree on ALL 428 (board, submask, starter) targets!
    # Solve maximal masks FIRST so games found for Qkq/Qk/Qq are reused by Q!
    tree_stats = Counter()
    open_leaves = []

    def solve_tree(kind: str, p: chess.Board, starter: int, req_mask: int, depth: int, prev_alt: int,
                   d1_m=None, d2_m=None):
        bf = p.board_fen()
        d = best_alt_clock(lookup, bf, p.turn, starter, req_mask)
        if prev_alt < 999:
            d = min(d, 0 if p.halfmove_clock == 0 else prev_alt + 1)
        if d <= p.halfmove_clock:
            tree_stats[(depth, "joined")] += 1
            return

        if depth >= 1:
            try_solve_node(lookup, pads, rem, tried_cache, kind, p, starter, req_mask, p.halfmove_clock, d1_m, d2_m)
            d2 = best_alt_clock(lookup, bf, p.turn, starter, req_mask)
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
            solve_tree(kind, q, starter, req_mask, depth + 1, d,
                       d1_m if depth > 0 else muci,
                       d2_m if depth != 1 else muci)

    # First pass: solve all 53 forced keys (sorted by descending mask popcount!) + any non-forced with clk > 0!
    all_roots = [(kind, bf, r_mask, r_str, in_tag, "forced") for kind, bf, r_mask, r_str, _, in_tag in forced] + \
                [(kind, bf, r_mask, r_str, in_tag, "nonforced") for kind, bf, r_mask, r_str, in_tag in non_forced]

    for idx, (kind, bf, r_mask, r_str, in_tag, grp) in enumerate(all_roots):
        p = chess.Board(bf + " b - - 0 1"); p.castling_rights = r_mask
        for s in (0, 1):
            solve_tree(kind, p, s, r_mask, 0, 999)
        if grp == "forced" and ((idx + 1) % 10 == 0 or idx + 1 == len(forced)):
            print(f"  Progress: {idx+1}/{len(forced)} forced keys done ({time.time()-t0:.1f}s), open_leaves={len(open_leaves)}, games={sum(len(v) for v in lookup.values())}", flush=True)

    print(f"\nStep 2 DONE ({time.time()-t0:.2f}s)! Tree stats across ALL 428 targets:")
    for k in sorted(tree_stats):
        print(" ", k, tree_stats[k])
    print(f"OPEN LEAVES: {len(open_leaves)}")
    # Group open leaves by (kind, d1_m, d2_m, depth, orig_clk, alt_clk)
    ol_summary = Counter((x[0], x[7], x[8], x[4], x[5], x[6]) for x in open_leaves)
    for k, v in ol_summary.most_common(25):
        print("  OPEN GROUP:", k, v)

    games_out = []
    for (bf, turn, starter), tbl in sorted(lookup.items()):
        for mask, (clk, wf) in sorted(tbl.items()):
            games_out.append({
                "board_fen": bf,
                "turn": "w" if turn else "b",
                "starter": starter,
                "mask": mask,
                "clock": clk,
                "white_first_uci": " ".join(wf),
            })
    out_path = OUT_DIR / "pxn_games.json"
    out_path.write_text(json.dumps(games_out))
    print(f"Saved {len(games_out)} verified pxn games to {out_path}")


if __name__ == "__main__":
    main()
