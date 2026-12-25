"""Solve Groups 1-4 (135 of the 153 remaining FIDE branches!) at Depth 1 in Ordinary FIDE Chess,
and enumerate the exact Depth-1 children of Group 5 (the 18 b7xc6 a2xb3 vampires).

Produces explicit, zero-trust verified White-first games for every single Depth-1 leaf!
"""
import json
import multiprocessing as mp
import time
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

from solve_pass3 import (
    OUT_DIR,
    full_state,
    mirror_uci,
    verify_white_first_game,
    load_remove_table,
    knight_shortest_path,
)


def allowed_children(board, req_cr):
    """All legal moves from `board` preserving `req_cr` (never losing a required castling right)."""
    assert not board.is_checkmate() and not board.is_stalemate()
    res = []
    for m in board.legal_moves:
        assert not board.is_castling(m), f"Unexpected castling move {m} on {board.fen()}"
        q = board.copy(stack=False)
        q.push(m)
        if (q.castling_rights & req_cr) == req_cr:
            res.append((m, q))
    return res


def generic_plan_to_pre(
    base,
    pre,
    last_move,
    preserved_rooks,
    t0,
    early_cap=None,       # (from_sq, to_sq, victim_color, cap_color)
    parity_cycle=None,    # (col, [(s1,s2), ...])
    extra_black_moves=None,  # [(pt, from_sq, to_sq), ...] e.g. Bc8->b7, Bc8->h3, Rh7->h8
    extra_white_moves=None,  # [(pt, from_sq, to_sq), ...] e.g. pawn push, Bc1->...
    delay_early_cap=False,
    max_steps=90,
    park_mode=0,
):
    """Flexible planner for Depth-1 child boards (which may have 1 extra moved bishop/queen/rook/knight/pawn!)."""
    cur = base.copy(stack=False)
    cur.turn = t0
    moves = []
    seen = Counter([full_state(cur)])

    # Extract standard differences between base and pre!
    ec_from = early_cap[0] if early_cap else None
    ec_to = early_cap[1] if early_cap else None
    ec_vcol = early_cap[2] if early_cap else None
    ec_ccol = early_cap[3] if early_cap else None

    # Identify pawn moves (including single & double pushes! Avoid ep when not needed by using 2 singles!)
    w_pawns = []
    for sq in range(8, 16):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.WHITE):
            continue
        if early_cap and ec_ccol == c.WHITE and sq == ec_from:
            continue
        if pre.piece_at(sq) == c.Piece(c.PAWN, c.WHITE):
            continue
        # Find where this file's White pawn went on ranks 3..5
        f = c.square_file(sq)
        found = None
        for r in range(2, 5):
            if pre.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.WHITE):
                found = r * 8 + f
                break
        if found is None:
            return None
        # Split double push into 2 single pushes (or single) so no ep!
        cur_s = sq
        while cur_s < found:
            w_pawns.append((cur_s, cur_s + 8))
            cur_s += 8

    b_pawns = []
    for sq in range(48, 56):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.BLACK):
            continue
        if early_cap and ec_ccol == c.BLACK and sq == c.A7 and ec_from == c.A6:
            b_pawns.append((c.A7, c.A6))
            continue
        if early_cap and ec_ccol == c.BLACK and sq == ec_from:
            continue
        if pre.piece_at(sq) == c.Piece(c.PAWN, c.BLACK):
            continue
        f = c.square_file(sq)
        found = None
        for r in range(5, 2, -1):
            if pre.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.BLACK):
                found = r * 8 + f
                break
        if found is None:
            return None
        cur_s = sq
        while cur_s > found:
            b_pawns.append((cur_s, cur_s - 8))
            cur_s -= 8

    # Rooks: allow rooks anywhere on their own wing (a1/b1/a2/a3, h1/g1/h2/h3, a8/b8/a7/a6, h8/g8/h7/h6)!
    def match_rooks(col, corners):
        src = list(corners)
        dst = sorted(pre.pieces(c.ROOK, col))
        if len(dst) != 2:
            return None
        # Assign closest corner to each dst
        if abs(c.square_file(dst[0]) - c.square_file(src[0])) + abs(c.square_file(dst[1]) - c.square_file(src[1])) <= abs(c.square_file(dst[1]) - c.square_file(src[0])) + abs(c.square_file(dst[0]) - c.square_file(src[1])):
            pairs = [(src[0], dst[0]), (src[1], dst[1])]
        else:
            pairs = [(src[0], dst[1]), (src[1], dst[0])]
        res = []
        for s, d in pairs:
            if s != d:
                res.append((s, d))
        return res

    w_rooks = match_rooks(c.WHITE, (c.A1, c.H1))
    b_rooks = match_rooks(c.BLACK, (c.A8, c.H8))
    if w_rooks is None or b_rooks is None:
        return None

    # Bishops & Queens & Kings that differ from base:
    w_sliders = list(extra_white_moves or [])
    b_sliders = list(extra_black_moves or [])
    for pt in (c.BISHOP, c.QUEEN, c.KING):
        for col, slist in [(c.WHITE, w_sliders), (c.BLACK, b_sliders)]:
            b_sqs = set(base.pieces(pt, col))
            p_sqs = set(pre.pieces(pt, col))
            if b_sqs != p_sqs:
                if len(b_sqs - p_sqs) == 1 and len(p_sqs - b_sqs) == 1:
                    s_from = next(iter(b_sqs - p_sqs))
                    s_to = next(iter(p_sqs - b_sqs))
                    if (s_from, s_to) not in slist:
                        slist.append((s_from, s_to))
                else:
                    return None

    wk_dst_list = sorted(pre.pieces(c.KNIGHT, c.WHITE))
    bk_dst_list = sorted(pre.pieces(c.KNIGHT, c.BLACK))

    w_assigns = [(wk_dst_list[0], wk_dst_list[1]), (wk_dst_list[1], wk_dst_list[0])] if len(wk_dst_list) == 2 else [tuple(wk_dst_list)]
    b_assigns = [(bk_dst_list[0], bk_dst_list[1]), (bk_dst_list[1], bk_dst_list[0])] if len(bk_dst_list) == 2 else [tuple(bk_dst_list)]
    wk_starts = [(c.B1, c.G1), (c.G1, c.B1)] if (early_cap and ec_vcol == c.WHITE) else [(c.B1, c.G1)]
    bk_starts = [(c.B8, c.G8), (c.G8, c.B8)] if (early_cap and ec_vcol == c.BLACK) else [(c.B8, c.G8)]

    for wa in w_assigns:
        for ba in b_assigns:
            for wks in wk_starts:
                for bks in bk_starts:
                    seq = _exec_generic(
                        base, pre, last_move, preserved_rooks, t0,
                        list(w_pawns), list(b_pawns), list(w_rooks), list(b_rooks),
                        list(w_sliders), list(b_sliders),
                        wks, wa, bks, ba,
                        early_cap=early_cap, delay_early_cap=delay_early_cap,
                        parity_cycle=parity_cycle, max_steps=max_steps, park_mode=park_mode,
                    )
                    if seq is not None:
                        return seq
    return None


def _exec_generic(
    base, pre, last_move, preserved_rooks, t0,
    wp_todo, bp_todo, wr_todo, br_todo, ws_todo, bs_todo,
    wk_start, wk_dst, bk_start, bk_dst,
    early_cap=None, delay_early_cap=False, parity_cycle=None, max_steps=90, park_mode=0,
):
    cur = base.copy(stack=False)
    cur.turn = t0
    moves = []
    seen = Counter([full_state(cur)])

    wk = list(wk_start)
    bk = list(bk_start)
    wk_d = list(wk_dst)
    bk_d = list(bk_dst)

    early_cap_done = early_cap is None
    if early_cap is not None:
        ec_from, ec_to, ec_vcol, ec_ccol = early_cap
        if ec_vcol == c.WHITE:
            wk_d = [wk_d[0], ec_to]
            sac_idx = 1
        else:
            bk_d = [bk_d[0], ec_to]
            sac_idx = 1
    else:
        ec_from = ec_to = ec_vcol = ec_ccol = sac_idx = None

    cycle_todo = list(parity_cycle[1]) if parity_cycle is not None else []
    cycle_col = parity_cycle[0] if parity_cycle is not None else None

    TRAPPED_W = {c.G8, c.A8, c.H8, c.B8}
    TRAPPED_B = {c.A1, c.H1, c.G1, c.B1, c.A8, c.H8}

    def get_wait_idx(col):
        dsts = wk_d if col == c.WHITE else bk_d
        trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        arr = wk if col == c.WHITE else bk
        alive = [i for i in range(len(dsts)) if arr[i] is not None]
        if len(alive) == 1:
            return alive[0]
        if delay_early_cap and not early_cap_done and col == ec_vcol:
            return sac_idx
        cands = [i for i in alive if dsts[i] not in trapped and not (not early_cap_done and col == ec_vcol and i == sac_idx)]
        if not cands:
            cands = alive
        return cands[park_mode % len(cands)]

    def do_move(m, expect_cap=False):
        if not cur.is_legal(m) or cur.is_castling(m) or cur.is_capture(m) != expect_cap:
            return False
        cur.push(m)
        if cur.is_check():
            return False
        if (cur.castling_rights & preserved_rooks) != preserved_rooks:
            return False
        moves.append(m.uci())
        st = full_state(cur)
        seen[st] += 1
        return seen[st] < 5

    def non_sac_done():
        if wp_todo or bp_todo or wr_todo or br_todo or ws_todo or bs_todo:
            return False
        for i in range(len(wk)):
            if wk[i] is not None and not (not early_cap_done and ec_vcol == c.WHITE and i == sac_idx):
                if wk[i] != wk_d[i]:
                    return False
        for i in range(len(bk)):
            if bk[i] is not None and not (not early_cap_done and ec_vcol == c.BLACK and i == sac_idx):
                if bk[i] != bk_d[i]:
                    return False
        return True

    def pawn_ready(col, pf, pt):
        if cur.piece_at(pf) != c.Piece(c.PAWN, col) or cur.piece_at(pt) is not None:
            return False
        if col == c.BLACK and pf in (c.F7, c.H7) and any(bk[i] == c.G8 and bk_d[i] != c.G8 for i in range(len(bk))):
            return False
        if col == c.BLACK and pf == c.A7 and any(bk[i] == c.B8 and bk_d[i] != c.B8 for i in range(len(bk))):
            return False
        if col == c.WHITE and pf in (c.F2, c.H2) and any(wk[i] == c.G1 and wk_d[i] != c.G1 for i in range(len(wk))):
            return False
        if col == c.WHITE and pf == c.A2 and any(wk[i] == c.B1 and wk_d[i] != c.B1 for i in range(len(wk))):
            return False
        if col == c.BLACK and pf == c.H7:
            if any(wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8 for i in range(len(wk))):
                return False
            if not any(rt == c.H7 for _, rt in br_todo):
                if any(bk[i] is not None and bk_d[i] == c.H8 and bk[i] != c.H8 for i in range(len(bk))):
                    return False
        if col == c.BLACK and pf == c.A7:
            if not any(rt == c.A7 for _, rt in br_todo):
                if any(wk[i] is not None and wk_d[i] in (c.A8, c.B8) and wk[i] != wk_d[i] for i in range(len(wk))):
                    return False
                if any(bk[i] is not None and bk_d[i] == c.A8 and bk[i] != c.A8 for i in range(len(bk))):
                    return False
        if col == c.WHITE and pf == c.H2:
            if any(bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1 for i in range(len(bk))):
                return False
            if not any(rt == c.H2 for _, rt in wr_todo):
                if any(bk[i] is not None and bk_d[i] == c.H1 and bk[i] != c.H1 for i in range(len(bk))):
                    return False
        if col == c.WHITE and pf == c.A2:
            if not any(rt == c.A2 for _, rt in wr_todo):
                if any(bk[i] is not None and bk_d[i] in (c.A1, c.B1) and bk[i] != bk_d[i] for i in range(len(bk))):
                    return False
        return True

    def safe_step_for_knight(col, sq, prefer_not=None, forbid=0):
        ek = cur.king(not col)
        cands = []
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~cur.occupied & ~c.BB_KNIGHT_ATTACKS[ek] & ~forbid):
            m = c.Move(sq, nxt)
            if not cur.is_legal(m):
                continue
            b2 = cur.copy(stack=False); b2.push(m)
            if b2.is_check():
                continue
            rep = seen[full_state(b2)]
            if rep >= 4:
                continue
            cands.append(((rep, 1 if nxt == prefer_not else 0, abs(c.square_rank(nxt) - 3.5) + abs(c.square_file(nxt) - 3.5)), nxt))
        if not cands:
            return None
        cands.sort()
        return cands[0][1]

    def try_rook_shuttle(col):
        my_r = wr_todo if col == c.WHITE else br_todo
        wings = ([(c.A1, [c.B1, c.A2]), (c.H1, [c.G1, c.H2])] if col == c.WHITE else [(c.A8, [c.B8, c.A7]), (c.H8, [c.G8, c.H7])])
        cands = []
        for corner, adjs in wings:
            if preserved_rooks & (1 << corner):
                continue
            for adj in adjs:
                for s1, s2 in [(corner, adj), (adj, corner)]:
                    if cur.piece_at(s1) == c.Piece(c.ROOK, col) and cur.piece_at(s2) is None:
                        if any(rf == s1 or rt == s1 for rf, rt in my_r):
                            continue
                        opp_d = bk_d if col == c.WHITE else wk_d
                        opp_k = bk if col == c.WHITE else wk
                        if any(opp_k[j] is not None and opp_d[j] == s2 and opp_k[j] != s2 for j in range(len(opp_k))):
                            continue
                        m = c.Move(s1, s2)
                        if cur.is_legal(m):
                            b2 = cur.copy(stack=False); b2.push(m)
                            if not b2.is_check():
                                rep = seen[full_state(b2)]
                                if rep < 4:
                                    cands.append((rep, m, s2, s1))
        if not cands:
            return None
        cands.sort(key=lambda x: x[0])
        _, m, s2, s1 = cands[0]
        my_r.append((s2, s1))
        return m

    def cycle_squares_mask():
        m = 0
        for s1, s2 in cycle_todo:
            m |= (1 << s1) | (1 << s2)
        for s1, s2 in ws_todo + bs_todo:
            m |= (1 << s1) | (1 << s2)
        return m

    def entrance_protect_mask(col):
        m = 0
        if col == c.BLACK:
            for i in range(len(bk)):
                if bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1: m |= (1 << c.H3) | (1 << c.F3)
                if bk[i] is not None and bk_d[i] == c.H1 and bk[i] != c.H1: m |= (1 << c.G3)
                if bk[i] is not None and bk_d[i] == c.A1 and bk[i] != c.A1: m |= (1 << c.B3)
                if bk[i] is not None and bk_d[i] == c.A8 and bk[i] != c.A8: m |= (1 << c.B6)
                if bk[i] is not None and bk_d[i] == c.H8 and bk[i] != c.H8: m |= (1 << c.G6)
        else:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8: m |= (1 << c.H6)
                if wk[i] is not None and wk_d[i] == c.A8 and wk[i] != c.A8: m |= (1 << c.B6)
                if wk[i] is not None and wk_d[i] == c.B8 and wk[i] != c.B8: m |= (1 << c.C6) | (1 << c.A6)
        return m

    def choose_move(col):
        nonlocal early_cap_done
        my_k = wk if col == c.WHITE else bk
        my_k_d = wk_d if col == c.WHITE else bk_d
        my_p = wp_todo if col == c.WHITE else bp_todo
        my_r = wr_todo if col == c.WHITE else br_todo
        my_s = ws_todo if col == c.WHITE else bs_todo
        my_trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        wait_idx = get_wait_idx(col)
        ek = cur.king(not col)
        c_mask = cycle_squares_mask()
        e_mask = entrance_protect_mask(col)

        # Early capture
        if not early_cap_done and col == ec_ccol:
            if cur.piece_at(ec_from) == c.Piece(c.PAWN, ec_ccol) and cur.piece_at(ec_to) == c.Piece(c.KNIGHT, ec_vcol):
                can_fire = (not delay_early_cap) or non_sac_done()
                if ec_to == c.B3 and any(bk[j] is not None and bk_d[j] == c.A1 and bk[j] != c.A1 for j in range(len(bk))):
                    can_fire = False
                if can_fire:
                    m = c.Move(ec_from, ec_to)
                    if cur.is_legal(m):
                        b2 = cur.copy(stack=False); b2.push(m)
                        if not b2.is_check():
                            early_cap_done = True
                            if ec_vcol == c.WHITE: wk[sac_idx] = None
                            else: bk[sac_idx] = None
                            return m, True

        # Parity cycle after early_cap
        if early_cap_done and cycle_todo and col == cycle_col:
            s1, s2 = cycle_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                    cycle_todo.pop(0)
                    return m, False

        # Slider moves (e.g. Bc8->h3, Bc8->b7, Bc8->d7, Ke8->...)
        if early_cap_done and not cycle_todo:
            for idx, (s1, s2) in enumerate(my_s):
                m = c.Move(s1, s2)
                if cur.is_legal(m) and not cur.is_capture(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                        my_s.pop(idx)
                        return m, False

        # Evacuate blocking knights
        opp_d = {s for j, s in enumerate(bk_d if col == c.WHITE else wk_d) if (bk[j] if col == c.WHITE else wk[j]) is not None}
        block_targets = {rt for _, rt in my_r} | opp_d | {sq for sq in c.scan_forward(c_mask)}
        if col == c.BLACK and any(pf in (c.F7, c.H7) for pf, _ in my_p): block_targets.add(c.G8)
        if col == c.BLACK and any(pf == c.A7 for pf, _ in my_p): block_targets.add(c.B8)
        if col == c.WHITE and any(pf in (c.F2, c.H2) for pf, _ in my_p): block_targets.add(c.G1)
        if col == c.WHITE and any(pf == c.A2 for pf, _ in my_p): block_targets.add(c.B1)
        if not early_cap_done and ec_from == c.A6: block_targets.add(c.A6)
        for i in range(len(my_k)):
            if my_k[i] is None: continue
            if my_k[i] in block_targets and my_k[i] != my_k_d[i]:
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[i]))
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m): my_k[i] = nxt; return m, False
                nxt = safe_step_for_knight(col, my_k[i], forbid=c_mask)
                if nxt is not None: my_k[i] = nxt; return c.Move(my_k[i] if False else cur.piece_at(my_k[i]) and 0, 0) if False else (c.Move(my_k[i], nxt), False)

        # Stage early_cap
        if not early_cap_done:
            if col == ec_vcol and my_k[sac_idx] != ec_to:
                ready = (not delay_early_cap) or non_sac_done()
                blk = (ec_to == c.B3 and any(bk[j] is not None and bk_d[j] == c.A1 and bk[j] != c.A1 for j in range(len(bk))))
                if ready and not blk:
                    p = knight_shortest_path(my_k[sac_idx], ec_to, cur.occupied, ek)
                    if p:
                        nxt = p[0][1]; m = c.Move(my_k[sac_idx], nxt)
                        if cur.is_legal(m): my_k[sac_idx] = nxt; return m, False
            if col == ec_ccol and ec_from == c.A6:
                for idx, (pf, pt) in enumerate(my_p):
                    if pf == c.A7 and pt == c.A6 and pawn_ready(col, pf, pt):
                        m = c.Move(pf, pt)
                        if cur.is_legal(m): my_p.pop(idx); return m, False

        # Pawns needed for rooks
        rook_dsts = {rt for _, rt in my_r}
        for idx, (pf, pt) in enumerate(my_p):
            if pf in rook_dsts and pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m): my_p.pop(idx); return m, False

        # Rooks (note: if rook needs 2 steps e.g. a8->a7->a6, step along its file/rank!)
        for idx, (rf, rt) in enumerate(my_r):
            if cur.piece_at(rf) == c.Piece(c.ROOK, col):
                m = c.Move(rf, rt)
                if cur.is_legal(m) and not cur.is_capture(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_r.pop(idx); return m, False

        # Trapped knights (prioritize G1 for Black)
        trap_order = list(range(len(my_k)))
        if col == c.BLACK: trap_order.sort(key=lambda i: 0 if my_k_d[i] == c.G1 else 1)
        for i in trap_order:
            if my_k[i] is None or (not early_cap_done and col == ec_vcol and i == sac_idx): continue
            if my_k_d[i] in my_trapped and my_k[i] != my_k_d[i]:
                free_k = [j for j in range(len(my_k)) if my_k[j] is not None and my_k[j] not in my_trapped]
                if len(free_k) == 1 and i == free_k[0]:
                    if cycle_todo and col != cycle_col: continue
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=c_mask)
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m): my_k[i] = nxt; return m, False

        # Ready pawns
        for idx, (pf, pt) in enumerate(my_p):
            if pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check(): my_p.pop(idx); return m, False

        # Non-waiter knights
        for i in range(len(my_k)):
            if my_k[i] is None or i == wait_idx or (not early_cap_done and col == ec_vcol and i == sac_idx): continue
            if my_k[i] != my_k_d[i] and not (e_mask & (1 << my_k_d[i])):
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[i]))
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m): my_k[i] = nxt; return m, False

        # Waiter knight
        if my_k[wait_idx] is not None and my_k[wait_idx] != my_k_d[wait_idx]:
            if not (not early_cap_done and col == ec_vcol and wait_idx == sac_idx):
                if not (cycle_todo and col != cycle_col and my_k_d[wait_idx] in my_trapped) and not (e_mask & (1 << my_k_d[wait_idx])):
                    p = knight_shortest_path(my_k[wait_idx], my_k_d[wait_idx], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[wait_idx]))
                    if p:
                        nxt = p[0][1]; m = c.Move(my_k[wait_idx], nxt)
                        if cur.is_legal(m): my_k[wait_idx] = nxt; return m, False

        # Wait with knight
        for i in [wait_idx] + [j for j in range(len(my_k)) if j != wait_idx]:
            if my_k[i] is None: continue
            nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_d[i], forbid=c_mask | e_mask)
            if nxt is None: nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_d[i], forbid=c_mask)
            if nxt is not None:
                orig_sq = my_k[i]; my_k[i] = nxt
                return c.Move(orig_sq, nxt), False

        # Rook shuttle
        rm = try_rook_shuttle(col)
        if rm is not None:
            return rm, False

        return None, False

    for _ in range(max_steps):
        if cur.board_fen() == pre.board_fen() and cur.turn == pre.turn:
            if last_move is None:
                return moves
            if cur.is_legal(last_move) and not cur.is_castling(last_move):
                cur.push(last_move)
                if (cur.castling_rights & preserved_rooks) != preserved_rooks:
                    return None
                if cur.has_legal_en_passant():
                    return None
                st = full_state(cur)
                if seen[st] + 1 >= 5:
                    return None
                moves.append(last_move.uci())
                return moves
            return None
        m, is_cap = choose_move(cur.turn)
        if m is None:
            return None
        if not do_move(m, expect_cap=is_cap):
            return None
    return None


def solve_depth1_child(child_board, move, parent_br, needed_starter, req_cr, rem):
    """Find a verified White-first FIDE game for `needed_starter` reaching `child_board`
    with castling_rights >= req_cr and halfmove_clock <= child_board.halfmove_clock!"""
    orig_clk = child_board.halfmove_clock  # 0 if move was pawn/capture, 1 if quiet non-pawn
    first_from = c.parse_square(parent_br["first_from"])
    first_to = c.parse_square(parent_br["first_to"])
    cap_uci = parent_br["ply2_move"] if parent_br["ply"] == 2 else parent_br["ply1_move"]
    cap_to = c.parse_square(cap_uci[2:4])
    mover_type = parent_br["mover_type"]
    victim_type = parent_br["victim_type"]
    ply = parent_br["ply"]

    def check_cand(norm_moves):
        if norm_moves is None:
            return None
        wf = norm_moves if needed_starter == 1 else [mirror_uci(u) for u in norm_moves]
        try:
            end_b, max_rep = verify_white_first_game(wf)
        except AssertionError:
            return None
        exp = child_board if needed_starter == 1 else child_board.mirror()
        if end_b.board_fen() != exp.board_fen() or end_b.turn != exp.turn:
            return None
        if end_b.has_legal_en_passant() != child_board.has_legal_en_passant():
            return None
        if child_board.has_legal_en_passant() and end_b.ep_square != exp.ep_square:
            return None
        end_norm = end_b if needed_starter == 1 else end_b.mirror()
        if (end_norm.castling_rights & req_cr) != req_cr:
            return None
        if end_b.halfmove_clock > orig_clk:
            return None
        return {
            "white_first_uci": " ".join(wf),
            "plies": len(wf),
            "clock": end_b.halfmove_clock,
            "max_rep": max_rep,
            "norm_cr": end_norm.castling_rights,
        }

    # CASE A: Group 2 (a6b5 ply=1 knight x pawn: g6e7, b6d7, g8e7, g8h6) — child is quiet non-pawn Black move (`orig_clk == 1`, `turn == WHITE`!)
    # Use remove(victim_home) + finish with a6xb5 (clock == 0 <= 1!)!
    if ply == 1 and mover_type == "knight" and victim_type == "pawn" and child_board.turn == c.WHITE:
        victim_home = c.square_file(cap_to) + 48
        base = c.Board(); base.remove_piece_at(victim_home)
        pre = child_board.copy(stack=False)
        if pre.piece_at(first_to) == c.Piece(c.PAWN, c.BLACK) and pre.piece_at(first_from) is None:
            pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
            pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
            pre.turn = c.BLACK
            if pre.is_valid() and not pre.is_check():
                for t0 in (c.WHITE, c.BLACK):
                    for pm in (0, 1):
                        seq = generic_plan_to_pre(base, pre, c.Move(first_from, first_to), req_cr, t0, park_mode=pm)
                        if seq is not None:
                            out = check_cand(rem[(victim_home, bool(needed_starter), t0)] + seq)
                            if out is not None:
                                return out
        # Fallback if a6/b5 was touched (e.g. knight landed on a6 or Ra8 moved to a6):
        # Play a6xb5 earlier and finish with `move` (quiet, clock=1 <= 1!)
        # Wait: if a6xb5 is followed immediately by move? No, a6xb5 is Black's move, move is Black's move!
        # We can finish with: White pawn push (if any) -> move, OR remove(victim) -> ... -> move!
        pre2 = child_board.copy(stack=False)
        pre2.set_piece_at(move.from_square, pre2.remove_piece_at(move.to_square))
        pre2.turn = c.BLACK
        if pre2.is_valid() and not pre2.is_check():
            for t0 in (c.WHITE, c.BLACK):
                for d in (True, False):
                    seq = generic_plan_to_pre(base, pre2, move, req_cr, t0, early_cap=(first_from, first_to, c.WHITE, c.BLACK), delay_early_cap=d)
                    if seq is not None:
                        out = check_cand(rem[(victim_home, bool(needed_starter), t0)] + seq)
                        if out is not None:
                            return out

    # CASE B: Group 3 (c2xb3) — child is quiet non-pawn Black move (`orig_clk == 1`, `turn == WHITE`!)
    # Play c2xb3 FIRST, run Qd1 c-file parity cycle (back to d1!), put Black's piece at `move.to_square`,
    # and finish with `first_from -> first_to` (b7xa6 or d7xc6 — clock == 0 <= 1!!)!
    if mover_type == "pawn" and parent_br["ply1_move"] == "c2b3" and child_board.turn == c.WHITE:
        base = c.Board()
        pre = child_board.copy(stack=False)
        if pre.piece_at(first_to) == c.Piece(c.PAWN, c.BLACK) and pre.piece_at(first_from) is None:
            pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
            pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
            pre.turn = c.BLACK
            if pre.is_valid() and not pre.is_check():
                q_cyc = (c.WHITE, [(c.D1, c.C2), (c.C2, c.C3), (c.C3, c.C4), (c.C4, c.C2), (c.C2, c.D1)])
                for cyc in (q_cyc, None):
                    for d in (False, True):
                        for pm in (0, 1):
                            seq = generic_plan_to_pre(
                                base, pre, c.Move(first_from, first_to), req_cr, bool(needed_starter),
                                early_cap=(c.C2, c.B3, c.BLACK, c.WHITE),
                                parity_cycle=cyc, delay_early_cap=d, park_mode=pm,
                            )
                            if seq is not None:
                                out = check_cand(seq)
                                if out is not None:
                                    return out

    # CASE C: Group 4 (d7xc6 Bc8xh3 — both the 18 f2f3/a2a3 and the 27 h2h3 vampires!)
    # Child is a WHITE move from `parent` (so `child_board.turn == BLACK`!).
    if mover_type == "bishop" and cap_uci == "c8h3":
        # Subcase C1: `move` is ANY White pawn move or White capture (orig_clk == 0)!
        # Use remove(h2) -> put Bc8 on h3 after d7xc6 -> play `move` LAST (clock == 0 <= 0!!)!
        if orig_clk == 0:
            base = c.Board(); base.remove_piece_at(c.H2)
            pre = child_board.copy(stack=False)
            # Undo `move` on pre!
            mover_p = pre.remove_piece_at(move.to_square)
            pre.set_piece_at(move.from_square, mover_p)
            # If `move` was a capture, restore the captured Black piece!
            parent_b = c.Board(parent_br["board_fen"] + " w - - 0 1")
            if parent_b.is_capture(move):
                cap_piece = parent_b.piece_at(move.to_square)
                pre.set_piece_at(move.to_square, cap_piece)
            pre.turn = c.WHITE
            if pre.is_valid() and not pre.is_check():
                for t0 in (c.WHITE, c.BLACK):
                    for d in (False, True):
                        for pm in (0, 1):
                            seq = generic_plan_to_pre(
                                base, pre, move, req_cr, t0,
                                early_cap=(c.D7, c.C6, c.WHITE, c.BLACK),
                                delay_early_cap=d, park_mode=pm,
                            )
                            if seq is not None:
                                out = check_cand(rem[(c.H2, bool(needed_starter), t0)] + seq)
                                if out is not None:
                                    return out
            # Also for double pawn push (e.g. a2a4, b2b4, ..., f2f4), we just played `move` (double push!) as `last_move` above!
            # Wait: check if a2a4/etc. creates legal ep? No Black pawn on rank 4! So has_legal_en_passant() is False!

        # Subcase C2: `move` is `Ng8-f6+` (quiet non-pawn White move, orig_clk == 1)!
        # White's knight is on f6 (NOT g8!!)! Play d7xc6, Bc8-d7-e6-c8 (or Bc8-d7 + Bd7xh3!), h2-h3, Bc8xh3 (clk=0!), Ne4-f6+ (clk=1 <= 1!!)!
        if move.uci() == "g8f6":
            base = c.Board()
            # Choose an open knight origin attacking f6: e4, g4, d5, h5!
            for orig in (c.E4, c.G4, c.D5, c.H5):
                if child_board.piece_at(orig) is not None:
                    continue
                # Construct board right BEFORE `Bc8xh3` (actually: reach `pre_cap` -> `Bc8xh3` -> `orig->f6+`!)
                pre_cap = child_board.copy(stack=False)
                pre_cap.set_piece_at(orig, pre_cap.remove_piece_at(c.F6))
                pre_cap.set_piece_at(c.C8, pre_cap.remove_piece_at(c.H3))
                pre_cap.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
                pre_cap.turn = c.BLACK
                if not pre_cap.is_valid() or pre_cap.is_check():
                    continue
                cyc = (c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)])
                for use_cyc in (cyc, None):
                    for d in (False, True):
                        seq = generic_plan_to_pre(
                            base, pre_cap, c.Move(c.C8, c.H3), req_cr, bool(needed_starter),
                            early_cap=(c.D7, c.C6, c.WHITE, c.BLACK),
                            parity_cycle=use_cyc, delay_early_cap=d,
                        )
                        if seq is not None:
                            out = check_cand(seq + [c.Move(orig, c.F6).uci()])
                            if out is not None:
                                return out
                # Also try Bd7xh3 (2 bishop moves instead of 1, flips parity without a 3-move cycle!)
                pre_d7 = pre_cap.copy(stack=False)
                pre_d7.set_piece_at(c.D7, pre_d7.remove_piece_at(c.C8))
                if pre_d7.is_valid() and not pre_d7.is_check():
                    for d in (False, True):
                        seq = generic_plan_to_pre(
                            base, pre_d7, c.Move(c.D7, c.H3), req_cr, bool(needed_starter),
                            early_cap=(c.D7, c.C6, c.WHITE, c.BLACK),
                            delay_early_cap=d,
                        )
                        if seq is not None:
                            out = check_cand(seq + [c.Move(orig, c.F6).uci()])
                            if out is not None:
                                return out

    return None


_REM = None
def _init_w():
    global _REM
    _REM = load_remove_table()


def _solve_branch_d1(args):
    idx, br, p4_entry = args
    board = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
    req_cr = br["castling_rights"]
    board.castling_rights = req_cr
    board.halfmove_clock = 0

    children = allowed_children(board, req_cr)
    d1_proof = {}  # starter_str -> list of child proofs
    all_ok = True

    for s_str in ("1", "0"):
        s = int(s_str)
        parent_clk = p4_entry[s_str]["clock"] if s_str in p4_entry else 999
        if parent_clk == 0:
            continue
        child_proofs = {}
        for m, q in children:
            # Automatic reset if we have a parent game (parent_clk < 149) AND q.halfmove_clock == 0!
            if parent_clk < 149 and q.halfmove_clock == 0:
                child_proofs[m.uci()] = {"type": "parent_reset"}
                continue
            # Otherwise need an explicit Depth-1 witness with clock <= q.halfmove_clock!
            w = solve_depth1_child(q, m, br, s, req_cr, _REM)
            if w is not None:
                child_proofs[m.uci()] = {"type": "direct_d1", **w}
            else:
                child_proofs[m.uci()] = {"type": "OPEN", "fen": q.fen()}
                all_ok = False
        d1_proof[s_str] = child_proofs

    return idx, all_ok, d1_proof


def main():
    t0 = time.time()
    branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
    p4 = json.loads((OUT_DIR / "pass4_witnesses.json").read_text())

    g14 = []
    g5 = []
    for idx, br in enumerate(branches):
        ex = p4[str(idx)]
        if "1" in ex and "0" in ex and ex["1"]["clock"] == 0 and ex["0"]["clock"] == 0:
            continue
        if br["mover_type"] == "pawn" and br["ply1_move"] == "a2b3":
            g5.append((idx, br, ex))
        else:
            g14.append((idx, br, ex))

    print(f"Groups 1-4 to close at Depth 1: {len(g14)} branches; Group 5 (a2b3 vampires): {len(g5)} branches.", flush=True)

    d1_results = {}
    closed_g14 = 0
    open_children = []
    with mp.Pool(processes=12, initializer=_init_w) as pool:
        for idx, ok, proof in pool.imap_unordered(_solve_branch_d1, g14, chunksize=2):
            d1_results[str(idx)] = {"closed": ok, "proof": proof}
            if ok:
                closed_g14 += 1
            else:
                for s_str, cp in proof.items():
                    for muci, info in cp.items():
                        if info["type"] == "OPEN":
                            open_children.append((idx, branches[idx], s_str, muci, info["fen"]))

    print(f"\n=== GROUPS 1-4 DEPTH-1 FIDE SUMMARY ({time.time() - t0:.1f}s) ===")
    print(f"  Closed at Depth 1 in Ordinary FIDE Chess: {closed_g14} / {len(g14)}")
    print(f"  Open Depth-1 children across all {len(g14)} branches: {len(open_children)}")
    if open_children:
        c_oc = Counter((tuple(br["shape"]), br["first_from"]+br["first_to"], br["tag"], br["ply1_move"], br["ply2_move"], muci) for _, br, _, muci, _ in open_children)
        for k, v in c_oc.most_common(30):
            print("  OPEN CHILD:", k, v)

    with open(OUT_DIR / "groups14_d1_proofs.json", "w") as f:
        json.dump(d1_results, f)

    # Also inspect Group 5 (18 a2b3 vampires) distinct placements & their Depth-1 legal replies!
    print(f"\n=== GROUP 5: 18 b7xc6 a2xb3 VAMPIRES ===")
    g5_bt = defaultdict(list)
    for idx, br, ex in g5:
        g5_bt[(br["board_fen"], br["turn"])].append((idx, br, ex))
    print(f"  Distinct (board_fen, turn) placements: {len(g5_bt)}")
    for (bfen, turn), items in sorted(g5_bt.items()):
        tags = [br["tag"] for _, br, _ in items]
        b = c.Board(bfen + " " + turn + " - - 0 1")
        # Union rights? Check per tag
        b.castling_rights = items[0][1]["castling_rights"]
        ch = allowed_children(b, items[0][1]["castling_rights"])
        print(f"  {bfen} {turn} tags={tags} starters={[list(ex.keys()) for _,_,ex in items]} d1_moves({len(ch)})={[m.uci() for m,_ in ch]}")


if __name__ == "__main__":
    main()
