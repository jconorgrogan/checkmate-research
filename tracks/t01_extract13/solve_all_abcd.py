"""Universal ABCD 13-pawn interruption solver (v2: fixed a6/g1/f2 scheduling + 12-core parallel).
Constructs explicit, zero-trust verified White-first FIDE chess games from chess.Board()
for BOTH starters (s=1 Lower starts, s=0 Upper starts) for all 2,159 ABCD branches
(1,690 distinct (board_fen, turn) placements).
"""
import json
import multiprocessing as mp
import time
from collections import Counter, defaultdict, deque
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

REMOVE_FILE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/remove")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")


def full_state(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)


def mirror_uci(u):
    s1 = c.parse_square(u[:2]) ^ 56
    s2 = c.parse_square(u[2:4]) ^ 56
    return c.square_name(s1) + c.square_name(s2) + u[4:]


def verify_white_first_game(moves_uci):
    b = c.Board()
    seen = Counter([full_state(b)])
    for idx, u in enumerate(moves_uci):
        assert not b.is_insufficient_material(), f"Insufficient material at ply {idx}"
        assert b.halfmove_clock < 150, f"75-move draw at ply {idx}"
        assert not b.is_game_over(claim_draw=False), f"Game over at ply {idx}: {b.outcome(claim_draw=False)}"
        m = c.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move {u} at ply {idx} on {b.fen()}"
        b.push(m)
        st = full_state(b)
        seen[st] += 1
        assert seen[st] < 5, f"5-fold repetition at ply {idx + 1}"
    assert not b.is_game_over(claim_draw=False), f"Game over at end: {b.outcome(claim_draw=False)}"
    return b, max(seen.values())


def load_remove_table():
    tbl = {}
    for line in REMOVE_FILE.read_text().splitlines():
        h_name, s_str, t_str, *moves = line.split()
        h = c.parse_square(h_name)
        if c.square_rank(h) != 1:
            continue
        first_starter = not int(s_str)
        end_turn = not int(t_str)
        tbl[(h, first_starter, end_turn)] = moves
        hm = h ^ 56
        tbl[(hm, not first_starter, not end_turn)] = [mirror_uci(u) for u in moves]
    assert len(tbl) == 64
    return tbl


def knight_shortest_path(start_sq, end_sq, occupied_mask, enemy_king_sq, forbidden_mask=0):
    if start_sq == end_sq:
        return []
    bad = (occupied_mask & ~(1 << start_sq)) | c.BB_KNIGHT_ATTACKS[enemy_king_sq] | forbidden_mask
    if bad & (1 << end_sq):
        return None
    q = deque([(start_sq, [])])
    vis = {start_sq}
    while q:
        sq, path = q.popleft()
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~bad):
            if nxt == end_sq:
                return path + [(sq, nxt)]
            if nxt not in vis:
                vis.add(nxt)
                q.append((nxt, path + [(sq, nxt)]))
    return None


def _run_staged_quiet(
    base,
    pre,
    last_move,
    preserved_rooks,
    t0,
    w_pawns,
    b_pawns,
    w_rooks,
    b_rooks,
    wk_start,
    wk_dst,
    bk_start,
    bk_dst,
    early_cap=None,       # None or (cap_from, cap_to, victim_color, cap_color)
    parity_cycle=None,    # None or (cycle_color, [(s1,s2), ...]) executed AFTER early_cap
    bishop_steps=None,    # None or (col, [(s1,s2), ...])
    max_steps=68,
    park_mode=0,
    allow_last_check=True,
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
    bishop_todo = list(bishop_steps[1]) if bishop_steps is not None else []
    bishop_col = bishop_steps[0] if bishop_steps is not None else None

    wp_todo = list(w_pawns)
    bp_todo = list(b_pawns)
    wr_todo = list(w_rooks)
    br_todo = list(b_rooks)

    TRAPPED_W = {c.G8, c.A8, c.H8, c.B8}
    TRAPPED_B = {c.A1, c.H1, c.G1, c.B1}

    def get_wait_idx(col):
        dsts = wk_d if col == c.WHITE else bk_d
        trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        arr = wk if col == c.WHITE else bk
        alive = [i for i in range(len(dsts)) if arr[i] is not None]
        if len(alive) == 1:
            return alive[0]
        cands = [i for i in alive if dsts[i] not in trapped and not (not early_cap_done and col == ec_vcol and i == sac_idx)]
        if not cands:
            cands = alive
        return cands[park_mode % len(cands)]

    def do_move(m, expect_cap=False):
        if not cur.is_legal(m) or cur.is_castling(m):
            return False
        if cur.is_capture(m) != expect_cap:
            return False
        cur.push(m)
        if cur.is_check():
            return False
        if (cur.castling_rights & preserved_rooks) != preserved_rooks:
            return False
        moves.append(m.uci())
        st = full_state(cur)
        seen[st] += 1
        if seen[st] >= 5:
            return False
        return True

    def pawn_ready(col, pf, pt):
        if cur.piece_at(pt) is not None:
            return False
        # For b7xc6 + Bc8-b7-a6-c8, wait until cycle finishes before pushing a7->a6.
        # (Do NOT block a7->a6 when a6 is the source of early_cap = a6xb5!)
        if col == c.BLACK and pt == c.A6 and cycle_todo and not (not early_cap_done and ec_from == c.A6):
            if any(s == c.A6 for pair in cycle_todo for s in pair):
                return False
        # Wait for trapped knights before closing their pawn entrances!
        if col == c.BLACK and pf == c.H7:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8:
                    return False
        if col == c.BLACK and pf == c.A7:
            ra8_needs_a7 = any(rt == c.A7 for _, rt in br_todo)
            if not ra8_needs_a7:
                for i in range(len(wk)):
                    if wk[i] is not None and wk_d[i] in (c.A8, c.B8) and wk[i] != wk_d[i]:
                        return False
        if col == c.BLACK and pf == c.F7:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8:
                    return False
        if col == c.WHITE and pf == c.F2:
            # Don't push f2-f3 until any Black knight targeting g1 has arrived!
            for i in range(len(bk)):
                if bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1:
                    return False
        if col == c.WHITE and pf == c.H2:
            rh1_needs_h2 = any(rt == c.H2 for _, rt in wr_todo)
            if not rh1_needs_h2:
                for i in range(len(bk)):
                    if bk[i] is not None and bk_d[i] in (c.G1, c.H1) and bk[i] != bk_d[i]:
                        return False
        if col == c.WHITE and pf == c.A2:
            ra1_needs_a2 = any(rt == c.A2 for _, rt in wr_todo)
            if not ra1_needs_a2:
                for i in range(len(bk)):
                    if bk[i] is not None and bk_d[i] in (c.A1, c.B1) and bk[i] != bk_d[i]:
                        return False
        return True

    def safe_step_for_knight(col, sq, prefer_not=None, forbid=0):
        ek = cur.king(not col)
        occ = cur.occupied
        cands = []
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~occ & ~c.BB_KNIGHT_ATTACKS[ek] & ~forbid):
            m = c.Move(sq, nxt)
            if not cur.is_legal(m):
                continue
            b2 = cur.copy(stack=False)
            b2.push(m)
            if b2.is_check():
                continue
            rep = seen[full_state(b2)]
            if rep >= 4:
                continue
            score = (rep, 1 if nxt == prefer_not else 0, abs(c.square_rank(nxt) - 3.5) + abs(c.square_file(nxt) - 3.5))
            cands.append((score, nxt))
        if not cands:
            return None
        cands.sort()
        return cands[0][1]

    def cycle_squares_mask():
        m = 0
        # Only protect cycle squares AFTER early_cap is done (or if not a6/a7 for a6xb5)
        for s1, s2 in cycle_todo:
            if not early_cap_done and ec_from == c.A6 and s1 in (c.A7, c.A6) or (not early_cap_done and ec_from == c.A6 and s2 in (c.A7, c.A6)):
                continue
            m |= (1 << s1) | (1 << s2)
        for s1, s2 in bishop_todo:
            m |= (1 << s1) | (1 << s2)
        return m

    def entrance_protect_mask(col):
        """Don't park a non-trapped knight on h3/f3 while a teammate still needs to enter g1/h1,
        or on h6/a6 while a teammate still needs to enter g8/a8."""
        m = 0
        if col == c.BLACK:
            for i in range(len(bk)):
                if bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1:
                    m |= (1 << c.H3) | (1 << c.F3)
                if bk[i] is not None and bk_d[i] == c.H1 and bk[i] != c.H1:
                    m |= (1 << c.G3)
                if bk[i] is not None and bk_d[i] == c.A1 and bk[i] != c.A1:
                    m |= (1 << c.B3)
        else:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8:
                    m |= (1 << c.H6)
                if wk[i] is not None and wk_d[i] == c.A8 and wk[i] != c.A8:
                    m |= (1 << c.B6)
                if wk[i] is not None and wk_d[i] == c.B8 and wk[i] != c.B8:
                    m |= (1 << c.C6) | (1 << c.A6)
        return m

    def side_all_done(col):
        if col == c.WHITE:
            if wp_todo or wr_todo:
                return False
            if cycle_col == c.WHITE and cycle_todo:
                return False
            if bishop_col == c.WHITE and bishop_todo:
                return False
            if not early_cap_done and ec_ccol == c.WHITE:
                return False
            return all(wk[i] is None or wk[i] == wk_d[i] for i in range(len(wk)))
        else:
            if bp_todo or br_todo:
                return False
            if cycle_col == c.BLACK and cycle_todo:
                return False
            if bishop_col == c.BLACK and bishop_todo:
                return False
            if not early_cap_done and ec_ccol == c.BLACK:
                return False
            return all(bk[i] is None or bk[i] == bk_d[i] for i in range(len(bk)))

    def choose_move(col):
        nonlocal early_cap_done
        my_k = wk if col == c.WHITE else bk
        my_k_d = wk_d if col == c.WHITE else bk_d
        my_p = wp_todo if col == c.WHITE else bp_todo
        my_r = wr_todo if col == c.WHITE else br_todo
        my_trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        wait_idx = get_wait_idx(col)
        ek = cur.king(not col)
        c_mask = cycle_squares_mask()
        e_mask = entrance_protect_mask(col)

        # Priority -1: Execute early_cap as soon as ready!
        if not early_cap_done and col == ec_ccol:
            if cur.piece_at(ec_from) == c.Piece(c.PAWN, ec_ccol) and cur.piece_at(ec_to) == c.Piece(c.KNIGHT, ec_vcol):
                # If a White knight needs to reach g8/a8/b8 BEFORE early_cap blocks its entry?
                # Wait: b7xa6/b7xc6/c7xb6/a6xb5: only a8 needs b6! If wk targets a8 and ec_to==b6, wait until wk reaches a8!
                wait_for_entry = False
                if ec_to == c.B6:
                    for j in range(len(wk)):
                        if wk[j] is not None and wk_d[j] == c.A8 and wk[j] != c.A8:
                            wait_for_entry = True
                if ec_to == c.C6:
                    for j in range(len(wk)):
                        if wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8:
                            wait_for_entry = True
                if ec_to == c.A6:
                    for j in range(len(wk)):
                        if wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8:
                            wait_for_entry = True
                if not wait_for_entry:
                    m = c.Move(ec_from, ec_to)
                    if cur.is_legal(m):
                        b2 = cur.copy(stack=False); b2.push(m)
                        if not b2.is_check():
                            early_cap_done = True
                            if ec_vcol == c.WHITE:
                                wk[sac_idx] = None
                            else:
                                bk[sac_idx] = None
                            return m, True

        # Priority -0.5: Execute parity_cycle after early_cap is done!
        if early_cap_done and cycle_todo and col == cycle_col:
            # Make sure all pawns needed for cycle (e.g. f2-f3 for Ke1 walk) moved first; if s1->s2 is legal, take it!
            s1, s2 = cycle_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                    cycle_todo.pop(0)
                    return m, False

        # Priority -0.4: Execute bishop_todo after early_cap & cycle_todo!
        if early_cap_done and not cycle_todo and bishop_todo and col == bishop_col:
            s1, s2 = bishop_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check():
                    bishop_todo.pop(0)
                    return m, False

        # Priority 0: Evacuate any knight sitting on a needed square!
        opp_d = {s for j, s in enumerate(bk_d if col == c.WHITE else wk_d) if (bk[j] if col == c.WHITE else wk[j]) is not None}
        block_targets = {rt for _, rt in my_r} | opp_d | {sq for sq in c.scan_forward(c_mask)}
        if not early_cap_done and ec_from == c.A6:
            block_targets.add(c.A6)
        for i in range(len(my_k)):
            if my_k[i] is None:
                continue
            if my_k[i] in block_targets and my_k[i] != my_k_d[i]:
                fmask = (c_mask | e_mask) & ~(1 << my_k_d[i])
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=fmask)
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m, False
                nxt = safe_step_for_knight(col, my_k[i], forbid=c_mask | e_mask)
                if nxt is None:
                    nxt = safe_step_for_knight(col, my_k[i], forbid=c_mask)
                if nxt is not None:
                    m = c.Move(my_k[i], nxt)
                    my_k[i] = nxt
                    return m, False

        # Priority 0.5: Stage early_cap!
        if not early_cap_done:
            if col == ec_vcol and my_k[sac_idx] != ec_to:
                block_trapped = (
                    (ec_to == c.B6 and any(wk[j] is not None and wk_d[j] == c.A8 and wk[j] != c.A8 for j in range(len(wk))))
                    or (ec_to in (c.C6, c.A6) and any(wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8 for j in range(len(wk))))
                )
                if not block_trapped:
                    p = knight_shortest_path(my_k[sac_idx], ec_to, cur.occupied, ek)
                    if p:
                        nxt = p[0][1]
                        m = c.Move(my_k[sac_idx], nxt)
                        if cur.is_legal(m):
                            my_k[sac_idx] = nxt
                            return m, False
            if col == ec_ccol and ec_from == c.A6:
                for idx, (pf, pt) in enumerate(my_p):
                    if pf == c.A7 and pt == c.A6 and pawn_ready(col, pf, pt):
                        m = c.Move(pf, pt)
                        if cur.is_legal(m):
                            my_p.pop(idx)
                            return m, False

        # Priority 1: Pawns needed to free a rook move
        rook_dsts = {rt for _, rt in my_r}
        for idx, (pf, pt) in enumerate(my_p):
            if pf in rook_dsts and pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    my_p.pop(idx)
                    return m, False

        # Priority 2: Rooks that can move right now! (Don't move a rook needed by cycle_todo yet!)
        for idx, (rf, rt) in enumerate(my_r):
            if cycle_todo and col == cycle_col and any(s == rf for pair in cycle_todo for s in pair):
                continue
            if cur.piece_at(rt) is None:
                m = c.Move(rf, rt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_r.pop(idx)
                        return m, False

        # Priority 3: Knights heading to TRAPPED destinations!
        for i in range(len(my_k)):
            if my_k[i] is None:
                continue
            if my_k_d[i] in my_trapped and my_k[i] != my_k_d[i]:
                alive_cnt = sum(1 for x in my_k if x is not None)
                if alive_cnt == 1 and cycle_todo and col != cycle_col:
                    continue
                if alive_cnt == 1 and not early_cap_done and col != ec_vcol:
                    continue
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=c_mask)
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m, False

        # Priority 4: Any ready pawn moves!
        for idx, (pf, pt) in enumerate(my_p):
            if pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_p.pop(idx)
                        return m, False

        # Priority 5: Non-waiter knight to its destination! (Protect entrances if teammate still needs trapped square!)
        for i in range(len(my_k)):
            if my_k[i] is None or i == wait_idx:
                continue
            if my_k[i] != my_k_d[i]:
                if e_mask & (1 << my_k_d[i]):
                    continue  # Wait until teammate enters trapped square!
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[i]))
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m, False

        # Priority 6: Waiter knight!
        opp_done = side_all_done(not col)
        if my_k[wait_idx] is not None and my_k[wait_idx] != my_k_d[wait_idx]:
            if not (cycle_todo and col != cycle_col and my_k_d[wait_idx] in my_trapped) and not (e_mask & (1 << my_k_d[wait_idx])):
                p = knight_shortest_path(my_k[wait_idx], my_k_d[wait_idx], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[wait_idx]))
                if p:
                    if len(p) == 1 and not opp_done and my_k_d[wait_idx] in my_trapped:
                        pass
                    else:
                        nxt = p[0][1]
                        m = c.Move(my_k[wait_idx], nxt)
                        if cur.is_legal(m):
                            my_k[wait_idx] = nxt
                            return m, False

        # Priority 7: Safe waiting knight move!
        order = [wait_idx] + [i for i in range(len(my_k)) if i != wait_idx]
        for i in order:
            if my_k[i] is None:
                continue
            nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_d[i], forbid=c_mask | e_mask)
            if nxt is None:
                nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_d[i], forbid=c_mask)
            if nxt is not None:
                m = c.Move(my_k[i], nxt)
                my_k[i] = nxt
                return m, False
        return None, False

    for _ in range(max_steps):
        if cur.board_fen() == pre.board_fen() and cur.turn == pre.turn:
            if last_move is None:
                return moves
            if cur.is_legal(last_move) and not cur.is_castling(last_move):
                cur.push(last_move)
                if not allow_last_check and cur.is_check():
                    return None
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


def extract_goals(base, pre, early_cap=None):
    ec_from = early_cap[0] if early_cap else None

    w_pawns = []
    for sq in range(8, 16):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.WHITE):
            continue
        if pre.piece_at(sq) == c.Piece(c.PAWN, c.WHITE):
            continue
        if pre.piece_at(sq + 8) == c.Piece(c.PAWN, c.WHITE):
            w_pawns.append((sq, sq + 8))
        else:
            return None

    b_pawns = []
    for sq in range(48, 56):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.BLACK):
            continue
        if early_cap and sq == c.A7 and ec_from == c.A6:
            b_pawns.append((c.A7, c.A6))
            continue
        if early_cap and sq == ec_from:
            continue
        if pre.piece_at(sq) == c.Piece(c.PAWN, c.BLACK):
            continue
        if pre.piece_at(sq - 8) == c.Piece(c.PAWN, c.BLACK):
            b_pawns.append((sq, sq - 8))
        else:
            return None

    w_rooks = []
    for corner, cand in [(c.A1, [c.A1, c.B1, c.A2]), (c.H1, [c.H1, c.G1, c.H2])]:
        dsts = [s for s in cand if pre.piece_at(s) == c.Piece(c.ROOK, c.WHITE)]
        if len(dsts) != 1:
            return None
        if dsts[0] != corner:
            w_rooks.append((corner, dsts[0]))

    b_rooks = []
    for corner, cand in [(c.A8, [c.A8, c.B8, c.A7]), (c.H8, [c.H8, c.G8, c.H7])]:
        dsts = [s for s in cand if pre.piece_at(s) == c.Piece(c.ROOK, c.BLACK)]
        if len(dsts) != 1:
            return None
        if dsts[0] != corner:
            b_rooks.append((corner, dsts[0]))

    wk_dst = sorted(pre.pieces(c.KNIGHT, c.WHITE))
    bk_dst = sorted(pre.pieces(c.KNIGHT, c.BLACK))
    return w_pawns, b_pawns, w_rooks, b_rooks, wk_dst, bk_dst


def try_plan(base, pre, last_move, preserved_rooks, t0_choices, early_cap=None, parity_cycle=None, bishop_steps=None):
    goals = extract_goals(base, pre, early_cap=early_cap)
    if goals is None:
        return None
    w_pawns, b_pawns, w_rooks, b_rooks, wk_dst, bk_dst = goals

    w_assigns = [(wk_dst[0], wk_dst[1]), (wk_dst[1], wk_dst[0])] if len(wk_dst) == 2 else [tuple(wk_dst)]
    b_assigns = [(bk_dst[0], bk_dst[1]), (bk_dst[1], bk_dst[0])] if len(bk_dst) == 2 else [tuple(bk_dst)]
    wk_starts = [(c.B1, c.G1), (c.G1, c.B1)] if (early_cap and early_cap[2] == c.WHITE) else [(c.B1, c.G1)]
    bk_starts = [(c.B8, c.G8), (c.G8, c.B8)] if (early_cap and early_cap[2] == c.BLACK) else [(c.B8, c.G8)]

    for park_mode in (0, 1):
        for t0 in t0_choices:
            for wa in w_assigns:
                for ba in b_assigns:
                    for wks in wk_starts:
                        for bks in bk_starts:
                            seq = _run_staged_quiet(
                                base, pre, last_move, preserved_rooks, t0,
                                w_pawns, b_pawns, w_rooks, b_rooks,
                                wks, wa, bks, ba,
                                early_cap=early_cap,
                                parity_cycle=parity_cycle,
                                bishop_steps=bishop_steps,
                                park_mode=park_mode,
                            )
                            if seq is not None:
                                return t0, seq
    return None


def get_parity_cycles(first_from, first_to, preserved_rooks, pre_board):
    """Return candidate odd-length slider/rook/king cycles available after first_capture."""
    cycles = []
    if first_from == c.B7:
        if first_to == c.C6:
            cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)]))
        else:  # b7xa6
            cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.C6), (c.C6, c.D5), (c.D5, c.B7), (c.B7, c.C8)]))
            cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.D5), (c.D5, c.C6), (c.C6, c.B7), (c.B7, c.C8)]))
    elif first_from == c.D7:
        cycles.append((c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)]))
    elif first_from == c.C7:
        cycles.append((c.BLACK, [(c.D8, c.C7), (c.C7, c.A5), (c.A5, c.C5), (c.C5, c.C7), (c.C7, c.D8)]))
        cycles.append((c.BLACK, [(c.D8, c.C7), (c.C7, c.B6), (c.B6, c.C5), (c.C5, c.C7), (c.C7, c.D8)]))
    elif first_from in (c.A7, c.A6):
        if not (preserved_rooks & c.BB_A8):
            cycles.append((c.BLACK, [(c.A8, c.A7), (c.A7, c.A6), (c.A6, c.A8)]))
    # Also unreserved White king walk if f2 pawn moved to f3 and neither White castle is preserved!
    if not (preserved_rooks & (c.BB_A1 | c.BB_H1)) and pre_board.piece_at(c.F3) == c.Piece(c.PAWN, c.WHITE):
        cycles.append((c.WHITE, [(c.E1, c.F2), (c.F2, c.E3), (c.E3, c.D3), (c.D3, c.D4), (c.D4, c.E3), (c.E3, c.F2), (c.F2, c.E1)]))
    # Unreserved Black king walk if f7 pawn moved to f6 and neither Black castle is preserved!
    if not (preserved_rooks & (c.BB_A8 | c.BB_H8)) and pre_board.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK):
        cycles.append((c.BLACK, [(c.E8, c.F7), (c.F7, c.E6), (c.E6, c.D6), (c.D6, c.D5), (c.D5, c.E6), (c.E6, c.F7), (c.F7, c.E8)]))
    return cycles


def solve_placement(target, br0, req_cr, rem):
    first_from = c.parse_square(br0["first_from"])
    first_to = c.parse_square(br0["first_to"])
    cap_uci = br0["ply2_move"] if br0["ply"] == 2 else br0["ply1_move"]
    cap_from = c.parse_square(cap_uci[:2])
    cap_to = c.parse_square(cap_uci[2:4])
    mover_type = br0["mover_type"]
    victim_type = br0["victim_type"]
    ply = br0["ply"]

    max_cr = target.rooks & c.BB_CORNERS
    best = {}

    def record(starter, norm_moves, method):
        wf = norm_moves if starter == 1 else [mirror_uci(u) for u in norm_moves]
        try:
            end_b, max_rep = verify_white_first_game(wf)
        except AssertionError:
            return False
        exp = target if starter == 1 else target.mirror()
        if end_b.board_fen() != exp.board_fen() or end_b.turn != exp.turn:
            return False
        if end_b.has_legal_en_passant():
            return False
        end_norm = end_b if starter == 1 else end_b.mirror()
        if (end_norm.castling_rights & req_cr) != req_cr:
            return False
        clk = end_b.halfmove_clock
        is_max = (end_norm.castling_rights & max_cr) == max_cr
        prev = best.get(starter)
        cand_key = (0 if clk == 0 else 1, 0 if is_max else 1, clk, len(wf))
        if prev is None or cand_key < prev["_key"]:
            best[starter] = {
                "_key": cand_key,
                "white_first_uci": " ".join(wf),
                "plies": len(wf),
                "clock": clk,
                "max_rep": max_rep,
                "norm_cr": end_norm.castling_rights,
                "norm_cr_xfen": end_norm.castling_xfen(),
                "is_max_cr": is_max,
                "method": method,
            }
        return True

    def done_fide_max():
        return (
            1 in best and 0 in best
            and best[1]["clock"] == 0 and best[0]["clock"] == 0
            and best[1]["is_max_cr"] and best[0]["is_max_cr"]
        )

    def done_fide():
        return 1 in best and 0 in best and best[1]["clock"] == 0 and best[0]["clock"] == 0

    # STRATEGY 1: remove(victim_home) + first_capture LAST (ply=2, knight x pawn, non-check)
    if ply == 2 and mover_type == "knight" and victim_type == "pawn" and not target.is_check():
        victim_home = c.square_file(cap_to) + 8
        base = c.Board()
        base.remove_piece_at(victim_home)
        pre = target.copy(stack=False)
        pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
        pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
        pre.turn = c.BLACK
        if pre.is_valid() and not pre.is_check():
            res = try_plan(base, pre, c.Move(first_from, first_to), max_cr, (c.WHITE, c.BLACK))
            if res is not None:
                t0, seq = res
                for s in (1, 0):
                    record(s, rem[(victim_home, bool(s), t0)] + seq, "S1_remove_firstcap_last")
                if done_fide_max():
                    return best

    # STRATEGY 2: remove(victim_home) + White pawn push LAST (ply=1, knight x pawn, non-check)
    if ply == 1 and mover_type == "knight" and victim_type == "pawn" and not target.is_check():
        victim_home = c.square_file(cap_to) + 48
        w_push_cands = []
        for sq3 in (c.A3, c.F3, c.H3):
            if target.piece_at(sq3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(sq3 - 8) is None:
                w_push_cands.append((sq3 - 8, sq3))
        if w_push_cands:
            base = c.Board()
            base.remove_piece_at(victim_home)
            for pf, pt in w_push_cands:
                pre = target.copy(stack=False)
                pre.set_piece_at(pf, pre.remove_piece_at(pt))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    res = try_plan(
                        base, pre, c.Move(pf, pt), max_cr, (c.WHITE, c.BLACK),
                        early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                    )
                    if res is not None:
                        t0, seq = res
                        for s in (1, 0):
                            record(s, rem[(victim_home, bool(s), t0)] + seq, "S2_remove_wpawn_last")
                        if done_fide_max():
                            return best

    # STRATEGY 3: Direct from chess.Board() + Actual 2nd Capture LAST + Parity Cycles!
    if not done_fide():
        base = c.Board()
        pre_cands = []
        if mover_type == "pawn":
            pre = target.copy(stack=False)
            pre.set_piece_at(cap_from, pre.remove_piece_at(cap_to))
            pre.set_piece_at(cap_to, c.Piece(c.KNIGHT, c.BLACK))
            pre.turn = c.WHITE
            if pre.is_valid() and not pre.is_check():
                pre_cands.append((pre, c.Move(cap_from, cap_to), None))
        elif mover_type == "bishop":
            for b_sq, b_steps in [(c.C8, None), (c.D7, (c.BLACK, [(c.C8, c.D7)])), (c.E6, (c.BLACK, [(c.C8, c.E6)]))]:
                pre = target.copy(stack=False)
                if b_sq != c.C8 and pre.piece_at(b_sq) is not None:
                    continue
                pre.set_piece_at(b_sq, pre.remove_piece_at(cap_to))
                pre.set_piece_at(cap_to, c.Piece(c.PAWN, c.WHITE))
                pre.turn = c.BLACK
                if pre.is_valid() and not pre.is_check():
                    pre_cands.append((pre, c.Move(b_sq, cap_to), b_steps))
        elif mover_type == "knight" and victim_type == "pawn":
            mover_col = c.WHITE if ply == 1 else c.BLACK
            victim_col = not mover_col
            origins = [cap_from] + [
                sq for sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[cap_to] & ~target.occupied)
                if sq != cap_from
            ]
            for orig in origins[:3]:
                if target.piece_at(orig) is not None:
                    continue
                pre = target.copy(stack=False)
                pre.set_piece_at(orig, pre.remove_piece_at(cap_to))
                pre.set_piece_at(cap_to, c.Piece(c.PAWN, victim_col))
                pre.turn = mover_col
                if pre.is_valid() and not pre.is_check():
                    pre_cands.append((pre, c.Move(orig, cap_to), None))

        cr_list = [max_cr] if max_cr == req_cr else [max_cr, req_cr]
        for try_cr in cr_list:
            if done_fide():
                break
            for pre, last_m, b_steps in pre_cands:
                if done_fide():
                    break
                cycles = [None] + get_parity_cycles(first_from, first_to, try_cr, pre)
                for cyc in cycles:
                    need_starters = [s for s in (1, 0) if s not in best or best[s]["clock"] > 0 or (try_cr == max_cr and not best[s]["is_max_cr"])]
                    if not need_starters:
                        break
                    for s in need_starters:
                        res = try_plan(
                            base, pre, last_m, try_cr, (bool(s),),
                            early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                            parity_cycle=cyc,
                            bishop_steps=b_steps,
                        )
                        if res is not None:
                            _, seq = res
                            mtag = "S3_direct_cap_last" if cyc is None and b_steps is None else "S3_direct_parity_cap_last"
                            record(s, seq, mtag)

    # STRATEGY 4: remove(victim_home) + Quiet 2nd Move LAST (Move-Graph Depth 0, clock>=1!)
    if (1 not in best or 0 not in best) and victim_type == "pawn":
        mover_col = c.WHITE if ply == 1 else c.BLACK
        victim_home = c.square_file(cap_to) + (48 if ply == 1 else 8)
        base = c.Board()
        base.remove_piece_at(victim_home)
        if mover_type == "knight":
            origins = [cap_from] + [
                sq for sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[cap_to] & ~target.occupied)
                if sq != cap_from
            ]
            for orig in origins[:4]:
                if target.piece_at(orig) is not None:
                    continue
                pre = target.copy(stack=False)
                pre.set_piece_at(orig, pre.remove_piece_at(cap_to))
                pre.turn = mover_col
                if pre.is_valid() and not pre.is_check():
                    res = try_plan(
                        base, pre, c.Move(orig, cap_to), max_cr, (c.WHITE, c.BLACK),
                        early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                    )
                    if res is not None:
                        t0, seq = res
                        for s in (1, 0):
                            record(s, rem[(victim_home, bool(s), t0)] + seq, "S4_remove_quiet_last")
                        break
        elif mover_type == "bishop":
            pre = target.copy(stack=False)
            pre.set_piece_at(c.C8, pre.remove_piece_at(cap_to))
            pre.turn = c.BLACK
            if pre.is_valid() and not pre.is_check():
                res = try_plan(
                    base, pre, c.Move(c.C8, cap_to), max_cr, (c.WHITE, c.BLACK),
                    early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                )
                if res is not None:
                    t0, seq = res
                    for s in (1, 0):
                        record(s, rem[(victim_home, bool(s), t0)] + seq, "S4_remove_bishop_quiet_last")

    return best


_REM = None
def _init_worker():
    global _REM
    _REM = load_remove_table()


def _solve_group(args):
    bfen, turn, items = args
    union_cr = 0
    for _, br in items:
        union_cr |= br["castling_rights"]
    target = c.Board(bfen + " " + turn + " - - 0 1")
    target.castling_rights = union_cr
    best_union = solve_placement(target, items[0][1], union_cr, _REM)

    out = []
    for idx, br in items:
        req_cr = br["castling_rights"]
        if (
            1 in best_union and 0 in best_union
            and best_union[1]["clock"] == 0 and best_union[0]["clock"] == 0
            and (best_union[1]["norm_cr"] & req_cr) == req_cr
            and (best_union[0]["norm_cr"] & req_cr) == req_cr
        ):
            res = best_union
        else:
            target_i = c.Board(bfen + " " + turn + " - - 0 1")
            target_i.castling_rights = req_cr
            res = solve_placement(target_i, br, req_cr, _REM)
            for s in (1, 0):
                if s in best_union and (best_union[s]["norm_cr"] & req_cr) == req_cr:
                    if s not in res or best_union[s]["_key"] < res[s]["_key"]:
                        res[s] = best_union[s]
        clean = {str(s): {k: v for k, v in d.items() if k != "_key"} for s, d in res.items()}
        out.append((idx, clean))
    return out


def main():
    t_start = time.time()
    branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
    by_bt = defaultdict(list)
    for idx, br in enumerate(branches):
        by_bt[(br["board_fen"], br["turn"])].append((idx, br))

    tasks = [(bfen, turn, items) for (bfen, turn), items in sorted(by_bt.items())]
    print(f"Solving {len(branches)} ABCD branches ({len(tasks)} distinct placements) on 12 cores...", flush=True)

    branch_results = {}
    with mp.Pool(processes=12, initializer=_init_worker) as pool:
        done = 0
        for group_out in pool.imap_unordered(_solve_group, tasks, chunksize=8):
            for idx, clean in group_out:
                branch_results[idx] = clean
            done += 1
            if done % 250 == 0 or done == len(tasks):
                print(f"  [{done:4d}/{len(tasks)}] {time.time() - t_start:5.1f}s", flush=True)

    stats = Counter()
    open_mg = []
    open_fide0 = []
    sh_stats = defaultdict(Counter)
    method_stats = Counter()

    for idx, br in enumerate(branches):
        res = branch_results[idx]
        sh = tuple(br["shape"])
        has_both = ("1" in res and "0" in res)
        has_fide0 = has_both and res["1"]["clock"] == 0 and res["0"]["clock"] == 0
        for s in ("1", "0"):
            if s in res:
                method_stats[res[s]["method"]] += 1
        if has_fide0:
            stats["fide_depth0"] += 1
            sh_stats[sh]["fide0"] += 1
        elif has_both:
            stats["mg_depth0_clk_gt0"] += 1
            sh_stats[sh]["mg_only"] += 1
            open_fide0.append((idx, br, res))
        else:
            stats["open_mg"] += 1
            sh_stats[sh]["open"] += 1
            open_mg.append((idx, br, res))

    print(f"\n=== PASS 1 (v2) SUMMARY ({time.time() - t_start:.1f}s) ===")
    print(f"  Total ABCD branches:                    {len(branches)}")
    print(f"  Depth-0 FIDE clock=0 (BOTH starters):   {stats['fide_depth0']}")
    print(f"  Depth-0 Move-Graph (BOTH, clock>0):     {stats['mg_depth0_clk_gt0']}")
    print(f"  Still open in Move-Graph:               {stats['open_mg']}")
    print(f"  Methods used (per starter):             {dict(method_stats)}")

    print("\nPer-shape breakdown:")
    for sh in sorted(sh_stats):
        st = sh_stats[sh]
        tot = sum(st.values())
        print(f"  {sh}: total={tot:3d}  fide0={st['fide0']:3d}  mg_clk>0={st['mg_only']:3d}  open_mg={st['open']:3d}")

    if open_mg:
        print(f"\nopen_mg breakdown ({len(open_mg)} total):")
        c_open = Counter((tuple(br["shape"]), br["first_from"]+br["first_to"], br["tag"], br["ply"], br["mover_type"], br["victim_type"], ("1" in res, "0" in res)) for _, br, res in open_mg)
        for k, v in c_open.most_common(30):
            print(" ", k, v)

    if open_fide0:
        print(f"\nmg_clk>0 breakdown ({len(open_fide0)} total):")
        c_f0 = Counter((tuple(br["shape"]), br["first_from"]+br["first_to"], br["tag"], br["ply"], br["mover_type"], br["victim_type"], (res["1"]["clock"], res["0"]["clock"])) for _, br, res in open_fide0)
        for k, v in c_f0.most_common(30):
            print(" ", k, v)

    with open(OUT_DIR / "pass1_witnesses.json", "w") as f:
        json.dump({str(k): v for k, v in branch_results.items()}, f)


if __name__ == "__main__":
    main()
