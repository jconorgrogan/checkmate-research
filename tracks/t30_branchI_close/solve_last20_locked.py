#!/usr/bin/env python3
"""
Construct explicit 2-starter (WHITE and BLACK starter) full chess.Board() games
for ALL 20 remaining (b, m) targets across the last 10 open states of locked_residuals_open.err!

Every single one of the 40 full games (20 targets x 2 starters) is verified from chess.Board()
(at turn=WHITE and turn=BLACK) with assert __debug__:
  - 100% legal moves,
  - exact 2 captures total (Nxd1/Nxf1 + PxN),
  - FIDE draw-free (is_seventyfive_moves() == False and is_fivefold_repetition() == False),
  - exact board_fen(), exact turn, exact required castling rights ((b.castling_rights & req) == req),
  - zero legal en passant (has_legal_en_passant() == False)!
Saves `locked_last20_games.txt` for independent replay in verify_t30.py!
"""
assert __debug__, "Must run without -O!"
import chess
from collections import deque
from pathlib import Path

from close_final_locked_open import (
    build_locked_board, load_s5_bad, check_s5_board, is_opening_step,
    d_push_move_and_undo, try_close_d2_via_s5_dp_3ply, try_close_d2_via_s5_m,
    try_close_oo_b2, run_seq_exact, req_rights, OUT
)

def shortest_knight_path(board_occ: int, opp_king: int, start: int, goal: int, parity: int = None, extra_ban: int = 0):
    """Find shortest safe knight path from `start` to `goal` avoiding `board_occ | extra_ban` and checks on `opp_king`.
    If `parity` (0 or 1) is specified, path length % 2 == parity (uses simple BFS over (sq, par))."""
    ban = (board_occ | extra_ban | chess.BB_KNIGHT_ATTACKS[opp_king]) & ~(1 << start)
    if (ban >> goal) & 1:
        return None
    q = deque([(start, 0, [start])])
    seen = {(start, 0)}
    while q:
        sq, par, path = q.popleft()
        if sq == goal and (parity is None or par == parity) and len(path) >= 1:
            return path
        if len(path) > 10:
            continue
        nxt = chess.BB_KNIGHT_ATTACKS[sq] & ~ban
        while nxt:
            lsb = nxt & -nxt
            nsq = lsb.bit_length() - 1
            nxt ^= lsb
            npar = 1 - par
            if (nsq, npar) not in seen:
                seen.add((nsq, npar))
                q.append((nsq, npar, path + [nsq]))
    return None

def route_knights_direct(b0: chess.Board, goal_w_kns: frozenset, goal_b_kns: frozenset,
                         goal_turn: bool, req: int, ban_sq: int = 0):
    """Route knights directly when start/goal cross-color sets are disjoint."""
    fixed_occ = b0.occupied & ~b0.knights
    wk = b0.king(chess.WHITE); bk = b0.king(chess.BLACK)
    w_start = sorted(b0.pieces(chess.KNIGHT, chess.WHITE))
    b_start = sorted(b0.pieces(chess.KNIGHT, chess.BLACK))
    w_goal = sorted(goal_w_kns)
    b_goal = sorted(goal_b_kns)
    assert len(w_start) == len(w_goal) == 2 and len(b_start) == len(b_goal) == 2

    def pad_moves(sq_list, extra_even, occ_other, opp_k):
        assert extra_even >= 0 and extra_even % 2 == 0
        if extra_even == 0:
            return []
        end_sq = sq_list[-1]
        safe = chess.BB_KNIGHT_ATTACKS[end_sq] & ~(fixed_occ | occ_other | ban_sq | chess.BB_KNIGHT_ATTACKS[opp_k])
        if not safe:
            return None
        hop = (safe & -safe).bit_length() - 1
        return [chess.Move(end_sq, hop), chess.Move(hop, end_sq)] * (extra_even // 2)

    w_avoid = fixed_occ | ban_sq | (1 << b_start[0]) | (1 << b_start[1]) | (1 << b_goal[0]) | (1 << b_goal[1])
    b_avoid = fixed_occ | ban_sq | (1 << w_start[0]) | (1 << w_start[1]) | (1 << w_goal[0]) | (1 << w_goal[1])
    for wp in [(0, 1), (1, 0)]:
        for bp in [(0, 1), (1, 0)]:
            for w_ord in [(0, 1), (1, 0)]:
                for b_ord in [(0, 1), (1, 0)]:
                    j0, j1 = b_ord
                    p_b0 = shortest_knight_path(b_avoid | (1 << b_start[j1]), wk, b_start[j0], b_goal[bp[j0]])
                    if not p_b0: continue
                    p_b1 = shortest_knight_path(b_avoid | (1 << b_goal[bp[j0]]), wk, b_start[j1], b_goal[bp[j1]])
                    if not p_b1: continue
                    b_used = 0
                    for sq in p_b0 + p_b1: b_used |= (1 << sq)
                    i0, i1 = w_ord
                    p_w0 = shortest_knight_path(w_avoid | b_used | (1 << w_start[i1]), bk, w_start[i0], w_goal[wp[i0]])
                    if not p_w0: continue
                    p_w1 = shortest_knight_path(w_avoid | b_used | (1 << w_goal[wp[i0]]), bk, w_start[i1], w_goal[wp[i1]])
                    if not p_w1: continue
                    wm = [chess.Move(p_w0[k], p_w0[k+1]) for k in range(len(p_w0)-1)] + \
                         [chess.Move(p_w1[k], p_w1[k+1]) for k in range(len(p_w1)-1)]
                    bm = [chess.Move(p_b0[k], p_b0[k+1]) for k in range(len(p_b0)-1)] + \
                         [chess.Move(p_b1[k], p_b1[k+1]) for k in range(len(p_b1)-1)]
                    diff_needed = (1 if (b0.turn == chess.WHITE and goal_turn == chess.BLACK) else
                                   -1 if (b0.turn == chess.BLACK and goal_turn == chess.WHITE) else 0)
                    if (len(wm) - len(bm) - diff_needed) % 2 != 0:
                        fixed_par = False
                        for which in (0, 1):
                            p_w0t, p_w1t = p_w0, p_w1
                            if which == 0:
                                p_w0t = shortest_knight_path(w_avoid | b_used | (1 << w_start[i1]), bk, w_start[i0], w_goal[wp[i0]], parity=1 - (len(p_w0)-1)%2)
                            else:
                                p_w1t = shortest_knight_path(w_avoid | b_used | (1 << w_goal[wp[i0]]), bk, w_start[i1], w_goal[wp[i1]], parity=1 - (len(p_w1)-1)%2)
                            if p_w0t and p_w1t:
                                p_w0, p_w1 = p_w0t, p_w1t
                                wm = [chess.Move(p_w0[k], p_w0[k+1]) for k in range(len(p_w0)-1)] + \
                                     [chess.Move(p_w1[k], p_w1[k+1]) for k in range(len(p_w1)-1)]
                                fixed_par = True
                                break
                        if not fixed_par:
                            continue
                    w_used = 0
                    for sq in p_w0 + p_w1: w_used |= (1 << sq)
                    delta = (len(wm) - len(bm)) - diff_needed
                    assert delta % 2 == 0
                    if delta < 0:
                        pad = pad_moves(p_w1, -delta, b_used | (1 << w_goal[wp[i0]]), bk)
                        if pad is None:
                            pad = pad_moves(p_w0, -delta, b_used | (1 << w_goal[wp[i1]]), bk)
                        if pad is None: continue
                        wm = wm + pad
                    elif delta > 0:
                        pad = pad_moves(p_b1, delta, w_used | (1 << b_goal[bp[j0]]), wk)
                        if pad is None:
                            pad = pad_moves(p_b0, delta, w_used | (1 << b_goal[bp[j1]]), wk)
                        if pad is None: continue
                        bm = bm + pad
                    seq = []
                    wi = bi = 0
                    cur_t = b0.turn
                    while wi < len(wm) or bi < len(bm):
                        if cur_t == chess.WHITE:
                            seq.append(wm[wi]); wi += 1
                        else:
                            seq.append(bm[bi]); bi += 1
                        cur_t = not cur_t
                    q = b0.copy(stack=False)
                    ok_sim = True
                    for mv in seq:
                        if not q.is_legal(mv) or q.is_capture(mv):
                            ok_sim = False; break
                        q.push(mv)
                        if q.is_check():
                            ok_sim = False; break
                    if ok_sim and q.turn == goal_turn and frozenset(q.pieces(chess.KNIGHT, chess.WHITE)) == goal_w_kns \
                       and frozenset(q.pieces(chess.KNIGHT, chess.BLACK)) == goal_b_kns and (q.castling_rights & req) == req:
                        return seq, q
    return None

def route_knights_bfs(b0: chess.Board, goal_w_kns: frozenset, goal_b_kns: frozenset,
                      goal_turn: bool, req: int, ban_sq: int = 0):
    """Two-stage central relay router with multiple central relays to match exact knight-color parity."""
    res = route_knights_direct(b0, goal_w_kns, goal_b_kns, goal_turn, req, ban_sq)
    if res is not None:
        return res
    # Try multiple disjoint central staging pairs covering both parities!
    relays = [
        (frozenset([chess.A3, chess.D4]), frozenset([chess.A6, chess.D5]), b0.turn),
        (frozenset([chess.A3, chess.D4]), frozenset([chess.A6, chess.D5]), not b0.turn),
        (frozenset([chess.B3, chess.C4]), frozenset([chess.F6, chess.E5]), b0.turn),
        (frozenset([chess.B3, chess.C4]), frozenset([chess.F6, chess.E5]), not b0.turn),
        (frozenset([chess.C3, chess.D4]), frozenset([chess.B6, chess.E5]), b0.turn),
        (frozenset([chess.C3, chess.D4]), frozenset([chess.B6, chess.E5]), not b0.turn),
    ]
    for mid_w, mid_b, mid_t in relays:
        if (mid_w & goal_b_kns) or (mid_b & goal_w_kns):
            continue
        r1 = route_knights_direct(b0, mid_w, mid_b, mid_t, req, ban_sq)
        if r1 is None:
            continue
        seq1, b1 = r1
        r2 = route_knights_direct(b1, goal_w_kns, goal_b_kns, goal_turn, req, ban_sq)
        if r2 is not None:
            seq2, b2 = r2
            return seq1 + seq2, b2
    return None

def single_officer_prefixes(rm_sq: int, starter: bool):
    """Return BOTH parity prefixes from chess.Board() (at `starter`) capturing White's Qd1 or Bf1:
    1) Nb8 (even square) captures rm_sq in 5 Black moves,
    2) Ng8 (odd square) captures rm_sq in 4 Black moves!
    Because Nb8 and Ng8 start on opposite square colors, the two prefixes cover BOTH knight-color parities!"""
    assert rm_sq in (chess.D1, chess.F1)
    cap = "e3d1" if rm_sq == chess.D1 else "e3f1"
    prefs = []
    # (1) Nb8 captures in 5 Black moves:
    b1 = ["b8c6", "c6a5", "a5c4", "c4e3", cap]
    w1 = ["g1h3", "b1a3", "h3g5", "a3b1", "g5h3"] if starter else ["g1h3", "b1a3", "h3g5", "a3b1"]
    # (2) Ng8 captures in 4 Black moves:
    b2 = ["g8h6", "h6f5", "f5e3", cap]
    w2 = ["b1a3", "g1h3", "a3c4", "h3g5"] if starter else ["b1a3", "g1h3", "a3c4"]
    for wm, bm in ((w1, b1), (w2, b2)):
        seq = []
        wi = bi = 0
        t = starter
        while wi < len(wm) or bi < len(bm):
            if t: seq.append(wm[wi]); wi += 1
            else: seq.append(bm[bi]); bi += 1
            t = not t
        prefs.append(seq)
    return prefs

def solve_one_target(p_target: chess.Board, tag: str, X: int, Y: int, dp: int, C: int, A: int, T: int, m_uci: str):
    """
    Construct 2 verified full games (starter=False, starter=True) from chess.Board() to EXACT `p_target`!
    Structure of ALL 20 targets (`A != T`, `C` corner knight of side `A` trapped by `X->Y`,
    and side `T`'s h-wing has `h7-h6, Rh8-h7` [or `h2-h3, Rh1-h2`] + `A` knight on `g8` [or `g1`] + `T` knight on `h8` [or `h1`] + `g7-g5/g6` [or `g2-g3/g4`]):
      Stage 0: `single[(D1/F1, starter, init_t)]` removes Qd1 or Bf1.
      Stage 1: Route knights on open 31p board to:
         - `A`'s corner knight -> `c_pre` (1 jump from `C` = `Y`!! Wait: `C=h1 -> Y=g3`, `C=a1 -> Y=b3`, `C=h8 -> Y=g6`, `C=a8 -> Y=b6` — `Y` IS 1 JUMP FROM `C`!!),
         - `A`'s h-trapped knight -> `h_trap_a` (`g8` if `T==0` else `g1` — BEFORE `h7-h6`/`h2-h3`!!),
         - `T`'s h-corner knight -> `h_pre_t` (`g6` if `T==0` else `g3` — 1 jump from `h8`/`h1`!!),
         - `T`'s victim knight -> `v_pre` (1 jump from `Y`, avoiding `h_pre_t` and `m`!).
      Stage 2 (deterministic locking sequence while `A`'s `c_pre` knight AND `T`'s `v_pre` knight are FREE!):
         - Side `T` plays:
             1. `h_step` (`h7-h6` if `T==0` else `h2-h3`),
             2. `r_h_move` (`Rh8-h7` if `T==0` else `Rh1-h2`),
             3. `N(h_pre_t -> h_corner)` (`Ng6-h8` if `T==0` else `Ng3-h1`),
             4. `D1` (`g7-g5/g6` if `T==0` else `g2-g3/g4`),
             5. `N(v_pre -> Y)` (victim jumps onto `Y` right AFTER `A`'s `c_pre -> C`!).
         - Side `A` plays:
             1. `R(C -> C^1)` (unreserved rook vacates `C`! E.g. `Rh1-g1`, `Ra1-b1`, `Rh8-g8`, `Ra8-b8`!),
             2. `m` (`c2-c3`, `a2-a4`, `h2-h4`, `f2-f4`, `g2-g3`, `a7-a5`, `h7-h5`, `f7-f5`!),
             3. 2 reversible wait hops of `A`'s free `c_pre` knight (`c_pre -> w -> c_pre`!),
             4. `N(c_pre -> C)` (right BEFORE `T`'s `v_pre -> Y`!),
             5. `PxN` (`X -> Y`, FINAL MOVE -> lands at EXACT `p_target` at turn `T`!!).
      Count Stage 2 moves:
         - Side `T` makes `5` moves (`h_step`, `r_h_move`, `h_pre_t->h_corner`, `D1`, `v_pre->Y`).
         - Side `A` makes `6` moves (`R(C->C^1)`, `m`, `c_pre->w`, `w->c_pre`, `c_pre->C`, `PxN`),
           so Stage 2 starts at turn `A` (`11` plies: `A, T, A, T, A, T, A, T, A, T, A` -> ends at turn `T`!!)!
    """
    req = req_rights(int(tag[1]), int(tag[2]))
    rm_sq = chess.D1 if tag[0] == 'Q' else chess.F1
    m_mv = chess.Move.from_uci(m_uci)

    # Identify T's h-wing moves:
    if T == 0:
        h_step = chess.Move(chess.H7, chess.H6)
        r_h_mv = chess.Move(chess.H8, chess.H7)
        h_trap_a = chess.G8
        h_corner = chess.H8
        h_pre_t = chess.G6
        d1_mv = chess.Move(chess.G7, dp)
    else:
        h_step = chess.Move(chess.H2, chess.H3)
        r_h_mv = chess.Move(chess.H1, chess.H2)
        h_trap_a = chess.G1
        h_corner = chess.H1
        h_pre_t = chess.G3
        d1_mv = chess.Move(chess.G2, dp)

    r_c_mv = chess.Move(C, C ^ 1)
    pxn_mv = chess.Move(X, Y)

    # Note: in `[468, 469, 470, 471]`, `Y == h_pre_t` (`Y = g3` and `T == 0` -> `h_pre_t = g6 != g3`;
    # `Y = g6` and `T == 1` -> `h_pre_t = g3 != g6`)! So `Y` and `h_pre_t` are ALWAYS distinct!
    assert Y != h_pre_t
    c_pre = Y # `Y` is ALWAYS 1 knight jump from `C` (b3-a1, g3-h1, b6-a8, g6-h8)!
    assert (chess.BB_KNIGHT_ATTACKS[C] >> c_pre) & 1

    # Choose safe wait square `w_hop` for `c_pre` (1 jump from `c_pre`, avoiding pawns, m, d1, h_pre_t, checks!)
    # and safe `v_pre` for victim knight (1 jump from `Y`, distinct from `c_pre`, `w_hop`, `h_pre_t`, etc.)!
    opp_k_for_a = chess.E8 if A == 1 else chess.E1
    opp_k_for_t = chess.E1 if T == 0 else chess.E8
    # Note: for `m_mv`, if `m_mv` is `h2h4` / `h7h5`, `m` uses `h2/h3/h4` or `h7/h6/h5`, etc.
    m_sqs = {m_mv.from_square, m_mv.to_square}
    if abs(m_mv.to_square - m_mv.from_square) == 16:
        m_sqs.add((m_mv.from_square + m_mv.to_square) // 2)
    d1_sqs = {d1_mv.from_square, d1_mv.to_square}
    if abs(d1_mv.to_square - d1_mv.from_square) == 16:
        d1_sqs.add((d1_mv.from_square + d1_mv.to_square) // 2)
    used_stage2 = m_sqs | d1_sqs | {C, C ^ 1, X, Y, h_step.from_square, h_step.to_square, h_trap_a, h_corner, h_pre_t}

    if T == 0:
        b_cyc = [chess.Move.from_uci(u) for u in ("f8g7", "g7f6", "f6e5", "e5g7", "g7f8")]
        b_cyc_sqs = {chess.G7, chess.F6, chess.E5}
    else:
        b_cyc = [chess.Move.from_uci(u) for u in ("f1g2", "g2f3", "f3e4", "e4g2", "g2f1")]
        b_cyc_sqs = {chess.G2, chess.F3, chess.E4}

    games = {}
    for starter in (False, True):
        found_game = None
        for flip_parity in (False, True):
            for pref in single_officer_prefixes(rm_sq, starter):
                b0 = chess.Board(); b0.turn = starter
                for u in pref:
                    b0.push_uci(u)
                base_occ = (b0.occupied & ~b0.knights)
                ban_s2 = used_stage2 | (b_cyc_sqs if flip_parity else set())
                w_cands = [sq for sq in range(16, 48)
                           if sq not in ban_s2 and not ((base_occ >> sq) & 1)
                           and ((chess.BB_KNIGHT_ATTACKS[c_pre] >> sq) & 1)
                           and not ((chess.BB_KNIGHT_ATTACKS[opp_k_for_a] >> sq) & 1)]
                for wi, w_hop in enumerate(w_cands):
                    w_hop2 = w_cands[(wi + 1) % len(w_cands)]
                    for v_pre in range(16, 48):
                        if v_pre in ban_s2 or v_pre in (w_hop, w_hop2) or (base_occ >> v_pre) & 1: continue
                        if not ((chess.BB_KNIGHT_ATTACKS[Y] >> v_pre) & 1): continue
                        if (chess.BB_KNIGHT_ATTACKS[opp_k_for_t] >> v_pre) & 1: continue
                        gw = frozenset([h_trap_a, c_pre]) if A == 1 else frozenset([h_pre_t, v_pre])
                        gb = frozenset([h_pre_t, v_pre]) if A == 1 else frozenset([h_trap_a, c_pre])
                        # Without flip_parity: Stage 2 has 6 A-moves, 5 T-moves -> starts at turn A!
                        # With flip_parity: Stage 2 has 6+4=10 A-moves, 5+5=10 T-moves -> starts at turn T (and ends at turn T)!
                        s2_start_turn = bool(T) if flip_parity else bool(A)
                        res = route_knights_bfs(b0, gw, gb, s2_start_turn, req)
                        if res is None:
                            continue
                        s1_seq, b1 = res
                        if not flip_parity:
                            s2_seq = [
                                r_c_mv, h_step,
                                m_mv, r_h_mv,
                                chess.Move(c_pre, w_hop), chess.Move(h_pre_t, h_corner),
                                chess.Move(w_hop, c_pre), d1_mv,
                                chess.Move(c_pre, C), chess.Move(v_pre, Y),
                                pxn_mv,
                            ]
                        else:
                            # Starts at turn T (10 T-moves, 10 A-moves -> ends at turn T!):
                            s2_seq = [
                                h_step, r_c_mv,
                                r_h_mv, m_mv,
                                chess.Move(h_pre_t, h_corner), chess.Move(c_pre, w_hop),
                                d1_mv, chess.Move(w_hop, c_pre),
                                b_cyc[0], chess.Move(c_pre, w_hop2),
                                b_cyc[1], chess.Move(w_hop2, c_pre),
                                b_cyc[2], chess.Move(c_pre, w_hop),
                                b_cyc[3], chess.Move(w_hop, c_pre),
                                b_cyc[4], chess.Move(c_pre, C),
                                chess.Move(v_pre, Y), pxn_mv,
                            ]
                        full = pref + [mv.uci() for mv in s1_seq] + [mv.uci() for mv in s2_seq]
                        bchk = chess.Board(); bchk.turn = starter
                        ok = True
                        for u in full:
                            mv = chess.Move.from_uci(u)
                            if not bchk.is_legal(mv):
                                ok = False; break
                            bchk.push(mv)
                            if bchk.is_seventyfive_moves() or bchk.is_fivefold_repetition():
                                ok = False; break
                        if ok and bchk.board_fen() == p_target.board_fen() and bchk.turn == p_target.turn \
                           and (bchk.castling_rights & req) == req and not bchk.has_legal_en_passant():
                            found_game = (full, bchk.halfmove_clock)
                            break
                    if found_game: break
                if found_game: break
            if found_game: break
        assert found_game is not None, f"Failed to build game for starter={starter}, {tag} {m_uci} {p_target.fen()}"
        games[starter] = found_game
    return games

def main():
    s5_bad = load_s5_bad()
    lines = (OUT / 'locked_residuals_open.err').read_text().splitlines()
    ten_idx = [468, 469, 470, 471, 540, 541, 682, 683, 964, 965]

    out_lines = []
    max_hm = 0
    max_plies = 0
    for idx in ten_idx:
        ln = lines[idx]
        b, mode, tag, tu, tl, X, Y, dp, S_push, A, T, C, z, r, why = build_locked_board(ln.split())
        req = req_rights(tu, tl)
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p = b.copy(stack=False); p.push(m)
            if b.is_castling(m):
                # Explicitly verify O-O on idx=964, 965 via close_b2_oo_pxn_v2 (never skip!).
                assert try_close_oo_b2(b, m, p, mode, tag, tu, tl, X, Y, dp, S_push, C, z) is not None
                continue
            if (p.castling_rights & req) != req or p.is_check(): continue
            if b.piece_type_at(m.from_square) != chess.PAWN: continue
            if A == (1 - T) and m.from_square == Y: continue
            if m.from_square in (8, 13, 15, 48, 53, 55) and is_opening_step(tu, tl, m.to_square): continue
            ok = False
            if A != T and b.piece_at(X) is None:
                d1_orig, d1_mv = d_push_move_and_undo(p, dp, S_push, T, tu, tl)
                if p.piece_at(d1_orig) is None:
                    s5b = p.copy(stack=False); s5b.ep_square = None
                    s5b.set_piece_at(d1_orig, s5b.remove_piece_at(dp))
                    s5b.set_piece_at(X, s5b.remove_piece_at(Y))
                    s5b.set_piece_at(Y, chess.Piece(chess.KNIGHT, bool(1 - A)))
                    s5b.turn = bool(T)
                    if check_s5_board(s5b, tag, m.to_square, s5_bad) and run_seq_exact(s5b, [d1_mv, chess.Move(X, Y)], p):
                        ok = True
            if not ok and try_close_d2_via_s5_dp_3ply(b, m, p, tag, X, Y, dp, A, T, s5_bad): ok = True
            if not ok and try_close_d2_via_s5_m(b, m, p, tag, tu, tl, X, Y, dp, S_push, A, T, s5_bad): ok = True
            if ok: continue
            # Solve with explicit 2-starter games!
            games = solve_one_target(p, tag, X, Y, dp, C, A, T, m.uci())
            for starter in (False, True):
                full, hm = games[starter]
                max_hm = max(max_hm, hm)
                max_plies = max(max_plies, len(full))
                out_lines.append(f"{idx} | {ln} | {m.uci()} | {int(starter)} | {' '.join(full)}")

    assert len(out_lines) == 40, len(out_lines)
    (OUT / 'locked_last20_games.txt').write_text('\n'.join(out_lines) + '\n')
    print(f"BOOM!! ALL 20 / 20 FINAL LOCKED TARGETS (40 / 40 FULL FIDE GAMES FROM chess.Board()) VERIFIED!")
    print(f"  max_plies={max_plies}, max_FIDE_halfmove={max_hm}, 0 draws! Saved to locked_last20_games.txt!")

if __name__ == "__main__":
    main()
