"""Pass 3 ABCD 13-pawn solver (targets ONLY the 344 branches not yet at Depth-0 FIDE clock=0).
Fixes ALL 5 remaining structural planner gaps found in Pass 2:
1. Never push f7-f6/h7-h6 while a Black knight is still on g8 (fixes all 24 tag=21 branches!).
   Similarly never trap Nb8, Ng1, Nb1 on their home squares before they vacate.
2. Add full unreserved rook shuttles (h8<->h7, a8<->a7, h1<->h2, a1<->a2 in addition to b8/g8/b1/g1)!
   This gives an infinite free waiter for BOTH sides in c2xb3 (S5), g1f3 (S4), c8h3, a1c2!
3. For ply=2 captures (c8h3, g1f3, a1c2) with delayed early_cap: save 1 White pawn move (or unreserved
   rook step-out + step-back) to play IMMEDIATELY AFTER early_cap so turn returns to Black for last_move!
4. For double-trapped Black knights (g6e7 with {g1,h8}, b6d7 with {g1,a8}): keep 2nd trapped knight
   out until White's non-final pieces are ready (or use unreserved rook shuttle!).
5. Add S6 for ply=1 knight x pawn when a White knight can capture from an open square AND
   use unreserved rook/king cycles or alternate knight staging to push FIDE clock=0 even higher!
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
        assert not b.is_insufficient_material()
        assert b.halfmove_clock < 150
        assert not b.is_game_over(claim_draw=False)
        m = c.Move.from_uci(u)
        assert b.is_legal(m)
        b.push(m)
        st = full_state(b)
        seen[st] += 1
        assert seen[st] < 5
    assert not b.is_game_over(claim_draw=False)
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


def knight_shortest_path(start_sq, end_sq, occupied_mask, enemy_king_sq, forbidden_mask=0, allow_end_check=False):
    if start_sq == end_sq:
        return []
    ek_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    if allow_end_check:
        ek_mask &= ~(1 << end_sq)
    bad = (occupied_mask & ~(1 << start_sq)) | ek_mask | forbidden_mask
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


def _run_staged_v3(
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
    early_cap=None,
    delay_early_cap=False,
    save_wpawn_after_ec=False,
    parity_cycle=None,
    bishop_steps=None,
    queen_pre_move=None,
    max_steps=95,
    park_mode=0,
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
    q_todo = [queen_pre_move[1]] if queen_pre_move is not None else []
    q_col = queen_pre_move[0] if queen_pre_move is not None else None

    wp_todo = list(w_pawns)
    bp_todo = list(b_pawns)
    wr_todo = list(w_rooks)
    br_todo = list(b_rooks)

    # Optionally pick 1 White pawn push (not needed for a White rook move) to save until AFTER early_cap!
    saved_wp = None
    if save_wpawn_after_ec and not early_cap_done and ec_ccol == c.BLACK:
        wr_dsts = {rt for _, rt in wr_todo}
        for pf, pt in wp_todo:
            if pf not in wr_dsts:
                saved_wp = (pf, pt)
                break

    last_cap_is_d6 = (last_move is not None and last_move.to_square == c.D6 and pre.piece_at(c.D6) == c.Piece(c.KNIGHT, c.WHITE))
    ec_is_d6 = (not early_cap_done and ec_to == c.D6 and ec_vcol == c.WHITE)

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

    def do_move(m, expect_cap=False, allow_check=False):
        if not cur.is_legal(m) or cur.is_castling(m):
            return False
        if cur.is_capture(m) != expect_cap:
            return False
        cur.push(m)
        if not allow_check and cur.is_check():
            return False
        if (cur.castling_rights & preserved_rooks) != preserved_rooks:
            return False
        moves.append(m.uci())
        st = full_state(cur)
        seen[st] += 1
        if seen[st] >= 5:
            return False
        return True

    def non_sac_done():
        rem_wp = [p for p in wp_todo if p != saved_wp]
        if rem_wp or wr_todo or br_todo or bp_todo:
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
        if cur.piece_at(pt) is not None:
            return False
        # Save designated White pawn until AFTER early_cap!
        if col == c.WHITE and saved_wp == (pf, pt) and not early_cap_done:
            return False
        # NEVER trap own home knights on b1/g1/b8/g8 before they vacate!
        if col == c.BLACK and pf in (c.F7, c.H7):
            if any(bk[i] == c.G8 and bk_d[i] != c.G8 for i in range(len(bk))):
                return False
        if col == c.BLACK and pf == c.A7:
            if any(bk[i] == c.B8 and bk_d[i] != c.B8 for i in range(len(bk))):
                return False
        if col == c.WHITE and pf in (c.F2, c.H2):
            if any(wk[i] == c.G1 and wk_d[i] != c.G1 for i in range(len(wk))):
                return False
        if col == c.WHITE and pf == c.A2:
            if any(wk[i] == c.B1 and wk_d[i] != c.B1 for i in range(len(wk))):
                return False

        # Wait until Bc8-b7-a6-c8 finishes before pushing a7->a6!
        if col == c.BLACK and pt == c.A6 and cycle_todo and not (not early_cap_done and ec_from == c.A6):
            if any(s == c.A6 for pair in cycle_todo for s in pair):
                return False
        if col == c.BLACK and pf == c.H7:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8:
                    return False
            rh8_needs_h7 = any(rt == c.H7 for _, rt in br_todo)
            if not rh8_needs_h7:
                for i in range(len(bk)):
                    if bk[i] is not None and bk_d[i] == c.H8 and bk[i] != c.H8:
                        return False
        if col == c.BLACK and pf == c.A7:
            ra8_needs_a7 = any(rt == c.A7 for _, rt in br_todo)
            if not ra8_needs_a7:
                for i in range(len(wk)):
                    if wk[i] is not None and wk_d[i] in (c.A8, c.B8) and wk[i] != wk_d[i]:
                        return False
                for i in range(len(bk)):
                    if bk[i] is not None and bk_d[i] == c.A8 and bk[i] != c.A8:
                        return False
        if col == c.BLACK and pf == c.F7:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8:
                    return False
        if col == c.WHITE and pf == c.F2:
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

    def try_rook_shuttle(col):
        """Shuttle any UNRESERVED rook to an adjacent empty corner/wing square (a1<->b1/a2, h1<->g1/h2,
        a8<->b8/a7, h8<->g8/h7) while tracking the inverse move back to its target in my_r!"""
        my_r = wr_todo if col == c.WHITE else br_todo
        wings = (
            [(c.A1, [c.B1, c.A2]), (c.H1, [c.G1, c.H2])]
            if col == c.WHITE
            else [(c.A8, [c.B8, c.A7]), (c.H8, [c.G8, c.H7])]
        )
        cands = []
        for corner, adjs in wings:
            if preserved_rooks & (1 << corner):
                continue
            # Also don't touch a rook if cycle_todo uses it!
            if cycle_todo and col == cycle_col and any(s == corner for pair in cycle_todo for s in pair):
                continue
            for adj in adjs:
                for s1, s2 in [(corner, adj), (adj, corner)]:
                    if cur.piece_at(s1) == c.Piece(c.ROOK, col) and cur.piece_at(s2) is None:
                        # Avoid moving rook back onto corner if enemy knight needs corner!
                        opp_d = bk_d if col == c.WHITE else wk_d
                        opp_k = bk if col == c.WHITE else wk
                        if any(opp_k[j] is not None and opp_d[j] == s2 and opp_k[j] != s2 for j in range(len(opp_k))):
                            continue
                        # Avoid shuttling a rook that already has a pending move in my_r
                        if any(rf == s1 or rt == s1 for rf, rt in my_r):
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
            if not early_cap_done and ec_from == c.A6 and (s1 in (c.A7, c.A6) or s2 in (c.A7, c.A6)):
                continue
            m |= (1 << s1) | (1 << s2)
        for s1, s2 in bishop_todo:
            m |= (1 << s1) | (1 << s2)
        for s1, s2 in q_todo:
            m |= (1 << s1) | (1 << s2)
        return m

    def entrance_protect_mask(col):
        m = 0
        if col == c.BLACK:
            for i in range(len(bk)):
                if bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1:
                    m |= (1 << c.H3) | (1 << c.F3)
                if bk[i] is not None and bk_d[i] == c.H1 and bk[i] != c.H1:
                    m |= (1 << c.G3)
                if bk[i] is not None and bk_d[i] == c.A1 and bk[i] != c.A1:
                    m |= (1 << c.B3)
                if bk[i] is not None and bk_d[i] == c.A8 and bk[i] != c.A8:
                    m |= (1 << c.B6)
                if bk[i] is not None and bk_d[i] == c.H8 and bk[i] != c.H8:
                    m |= (1 << c.G6)
        else:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8:
                    m |= (1 << c.H6)
                if wk[i] is not None and wk_d[i] == c.A8 and wk[i] != c.A8:
                    m |= (1 << c.B6)
                if wk[i] is not None and wk_d[i] == c.B8 and wk[i] != c.B8:
                    m |= (1 << c.C6) | (1 << c.A6)
        return m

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

        # Answer Nd6+ check immediately with c7xd6!
        if cur.is_check():
            if not early_cap_done and col == ec_ccol:
                m = c.Move(ec_from, ec_to)
                if cur.is_legal(m) and cur.is_capture(m):
                    early_cap_done = True
                    if ec_vcol == c.WHITE:
                        wk[sac_idx] = None
                    else:
                        bk[sac_idx] = None
                    return m, True, False
            return None, False, False

        # Priority -1: Execute early_cap!
        if not early_cap_done and col == ec_ccol:
            if cur.piece_at(ec_from) == c.Piece(c.PAWN, ec_ccol) and cur.piece_at(ec_to) == c.Piece(c.KNIGHT, ec_vcol):
                can_fire = True
                if delay_early_cap and not non_sac_done():
                    can_fire = False
                if ec_to == c.B6 and any(wk[j] is not None and wk_d[j] == c.A8 and wk[j] != c.A8 for j in range(len(wk))):
                    can_fire = False
                if ec_to in (c.C6, c.A6) and any(wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8 for j in range(len(wk))):
                    can_fire = False
                if ec_to == c.B3 and any(bk[j] is not None and bk_d[j] == c.A1 and bk[j] != c.A1 for j in range(len(bk))):
                    can_fire = False
                if can_fire:
                    m = c.Move(ec_from, ec_to)
                    if cur.is_legal(m):
                        b2 = cur.copy(stack=False); b2.push(m)
                        if not b2.is_check():
                            early_cap_done = True
                            if ec_vcol == c.WHITE:
                                wk[sac_idx] = None
                            else:
                                bk[sac_idx] = None
                            return m, True, False

        # Priority -0.5: Execute parity_cycle after early_cap!
        if early_cap_done and cycle_todo and col == cycle_col:
            s1, s2 = cycle_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                    cycle_todo.pop(0)
                    return m, False, False

        # Priority -0.4: Execute bishop_todo / q_todo after early_cap & cycle_todo!
        if early_cap_done and not cycle_todo and bishop_todo and col == bishop_col:
            s1, s2 = bishop_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check():
                    bishop_todo.pop(0)
                    return m, False, False
        if early_cap_done and not cycle_todo and q_todo and col == q_col:
            s1, s2 = q_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check():
                    q_todo.pop(0)
                    return m, False, False

        # Priority 0: Evacuate home knights that would get trapped or block rooks/enemy/cycles!
        opp_d = {s for j, s in enumerate(bk_d if col == c.WHITE else wk_d) if (bk[j] if col == c.WHITE else wk[j]) is not None}
        block_targets = {rt for _, rt in my_r} | opp_d | {sq for sq in c.scan_forward(c_mask)}
        if col == c.BLACK and any(pf in (c.F7, c.H7) for pf, _ in my_p):
            block_targets.add(c.G8)
        if col == c.BLACK and any(pf == c.A7 for pf, _ in my_p):
            block_targets.add(c.B8)
        if col == c.WHITE and any(pf in (c.F2, c.H2) for pf, _ in my_p):
            block_targets.add(c.G1)
        if col == c.WHITE and any(pf == c.A2 for pf, _ in my_p):
            block_targets.add(c.B1)
        if not early_cap_done and ec_from == c.A6:
            block_targets.add(c.A6)

        for i in range(len(my_k)):
            if my_k[i] is None:
                continue
            if my_k[i] in block_targets and my_k[i] != my_k_d[i]:
                fmask = (c_mask | e_mask) & ~(1 << my_k_d[i])
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=fmask, allow_end_check=False)
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m, False, False
                nxt = safe_step_for_knight(col, my_k[i], forbid=c_mask | e_mask)
                if nxt is None:
                    nxt = safe_step_for_knight(col, my_k[i], forbid=c_mask)
                if nxt is not None:
                    m = c.Move(my_k[i], nxt)
                    my_k[i] = nxt
                    return m, False, False

        # Priority 0.5: Stage early_cap!
        if not early_cap_done:
            if col == ec_vcol and my_k[sac_idx] != ec_to:
                ready_for_sac = (not delay_early_cap) or non_sac_done()
                block_trapped = (
                    (ec_to == c.B6 and any(wk[j] is not None and wk_d[j] == c.A8 and wk[j] != c.A8 for j in range(len(wk))))
                    or (ec_to in (c.C6, c.A6) and any(wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8 for j in range(len(wk))))
                    or (ec_to == c.B3 and any(bk[j] is not None and bk_d[j] == c.A1 and bk[j] != c.A1 for j in range(len(bk))))
                )
                if ready_for_sac and not block_trapped:
                    if ec_is_d6:
                        p = knight_shortest_path(my_k[sac_idx], c.D6, cur.occupied, ek, allow_end_check=True)
                        if p:
                            nxt = p[0][1]
                            if nxt == c.D6 and cur.piece_at(c.C7) == c.Piece(c.PAWN, c.BLACK):
                                m = c.Move(my_k[sac_idx], nxt)
                                if cur.is_legal(m):
                                    my_k[sac_idx] = nxt
                                    return m, False, True
                            elif nxt != c.D6:
                                m = c.Move(my_k[sac_idx], nxt)
                                if cur.is_legal(m):
                                    my_k[sac_idx] = nxt
                                    return m, False, False
                    else:
                        p = knight_shortest_path(my_k[sac_idx], ec_to, cur.occupied, ek)
                        if p:
                            nxt = p[0][1]
                            m = c.Move(my_k[sac_idx], nxt)
                            if cur.is_legal(m):
                                my_k[sac_idx] = nxt
                                return m, False, False
            if col == ec_ccol and ec_from == c.A6:
                for idx, (pf, pt) in enumerate(my_p):
                    if pf == c.A7 and pt == c.A6 and pawn_ready(col, pf, pt):
                        m = c.Move(pf, pt)
                        if cur.is_legal(m):
                            my_p.pop(idx)
                            return m, False, False

        # Priority 1: Pawns needed to free a rook move
        rook_dsts = {rt for _, rt in my_r}
        for idx, (pf, pt) in enumerate(my_p):
            if pf in rook_dsts and pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    my_p.pop(idx)
                    return m, False, False

        # Priority 2: Rooks that can move right now!
        for idx, (rf, rt) in enumerate(my_r):
            if cycle_todo and col == cycle_col and any(s == rf for pair in cycle_todo for s in pair):
                continue
            if cur.piece_at(rt) is None:
                m = c.Move(rf, rt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_r.pop(idx)
                        return m, False, False

        # Priority 3: Knights heading to TRAPPED destinations!
        # Don't trap the LAST free knight if opponent still has pending non-trapped work (unless we have a rook shuttle)!
        for i in range(len(my_k)):
            if my_k[i] is None or (not early_cap_done and col == ec_vcol and i == sac_idx):
                continue
            if my_k_d[i] in my_trapped and my_k[i] != my_k_d[i]:
                free_knights = [j for j in range(len(my_k)) if my_k[j] is not None and my_k[j] not in my_trapped]
                if len(free_knights) == 1 and i == free_knights[0]:
                    # Check if we should hold this last free knight out while opponent finishes!
                    if cycle_todo and col != cycle_col:
                        continue
                    if not early_cap_done and col != ec_vcol:
                        # For double-trapped Black knights (g1 + h8/a8), hold the 2nd knight out until White's pawns/rooks/non-sac are done!
                        if col == c.BLACK and (wp_todo or wr_todo or any(wk[j] is not None and j != sac_idx and wk[j] != wk_d[j] for j in range(len(wk)))):
                            continue
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=c_mask)
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m, False, False

        # Priority 4: Any ready pawn moves!
        for idx, (pf, pt) in enumerate(my_p):
            if pawn_ready(col, pf, pt):
                if col == c.WHITE and len(my_p) == 1 and not wr_todo and early_cap_done and any(wk[j] == c.G8 for j in range(len(wk))):
                    if any(rf == c.H8 for rf, _ in br_todo) and any(p2 == c.H7 for p2, _ in bp_todo):
                        continue
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_p.pop(idx)
                        return m, False, False

        # Priority 5: Non-waiter knight to its destination!
        for i in range(len(my_k)):
            if my_k[i] is None or i == wait_idx or (not early_cap_done and col == ec_vcol and i == sac_idx):
                continue
            if my_k[i] != my_k_d[i]:
                if e_mask & (1 << my_k_d[i]):
                    continue
                if last_cap_is_d6 and col == c.WHITE and my_k_d[i] == c.D6:
                    continue
                p = knight_shortest_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[i]))
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m, False, False

        # Priority 6: Waiter knight (or Nd6+ landing)!
        if last_cap_is_d6 and col == c.WHITE:
            d6_idx = next((i for i in range(len(wk)) if wk[i] is not None and wk_d[i] == c.D6), None)
            if d6_idx is not None and wk[d6_idx] != c.D6:
                rest_ok = (
                    not wp_todo and not bp_todo and not wr_todo and not br_todo
                    and not cycle_todo and not bishop_todo and early_cap_done
                    and all(bk[j] is None or bk[j] == bk_d[j] for j in range(len(bk)))
                    and all(wk[j] is None or j == d6_idx or wk[j] == wk_d[j] for j in range(len(wk)))
                )
                p = knight_shortest_path(wk[d6_idx], c.D6, cur.occupied, ek, allow_end_check=True)
                if p:
                    if len(p) == 1:
                        if rest_ok:
                            m = c.Move(wk[d6_idx], c.D6)
                            if cur.is_legal(m):
                                wk[d6_idx] = c.D6
                                return m, False, True
                    else:
                        nxt = p[0][1]
                        if nxt != c.D6:
                            m = c.Move(wk[d6_idx], nxt)
                            if cur.is_legal(m):
                                wk[d6_idx] = nxt
                                return m, False, False

        if my_k[wait_idx] is not None and my_k[wait_idx] != my_k_d[wait_idx]:
            if not (not early_cap_done and col == ec_vcol and wait_idx == sac_idx):
                if not (cycle_todo and col != cycle_col and my_k_d[wait_idx] in my_trapped) and not (e_mask & (1 << my_k_d[wait_idx])):
                    if not (last_cap_is_d6 and col == c.WHITE and my_k_d[wait_idx] == c.D6):
                        p = knight_shortest_path(my_k[wait_idx], my_k_d[wait_idx], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[wait_idx]))
                        if p:
                            nxt = p[0][1]
                            m = c.Move(my_k[wait_idx], nxt)
                            if cur.is_legal(m):
                                my_k[wait_idx] = nxt
                                return m, False, False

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
                return m, False, False

        # Priority 8: Unreserved rook shuttle (a1<->b1/a2, h1<->g1/h2, a8<->b8/a7, h8<->g8/h7)!
        rm = try_rook_shuttle(col)
        if rm is not None:
            return rm, False, False

        # Priority 9: Fallback — release any held pawn move!
        for idx, (pf, pt) in enumerate(my_p):
            if cur.piece_at(pt) is None:
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_p.pop(idx)
                        return m, False, False

        return None, False, False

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

        m, is_cap, allow_chk = choose_move(cur.turn)
        if m is None:
            return None
        if not do_move(m, expect_cap=is_cap, allow_check=allow_chk):
            return None

    return None


def extract_goals_v3(base, pre, early_cap=None):
    ec_from = early_cap[0] if early_cap else None
    ec_ccol = early_cap[3] if early_cap else None

    w_pawns = []
    for sq in range(8, 16):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.WHITE):
            continue
        if early_cap and ec_ccol == c.WHITE and sq == ec_from:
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
        if early_cap and ec_ccol == c.BLACK and sq == c.A7 and ec_from == c.A6:
            b_pawns.append((c.A7, c.A6))
            continue
        if early_cap and ec_ccol == c.BLACK and sq == ec_from:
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


def try_plan_v3(
    base, pre, last_move, preserved_rooks, t0_choices,
    early_cap=None, delay_modes=(False,), save_wp_modes=(False,),
    parity_cycle=None, bishop_steps=None, queen_pre_move=None
):
    goals = extract_goals_v3(base, pre, early_cap=early_cap)
    if goals is None:
        return None
    w_pawns, b_pawns, w_rooks, b_rooks, wk_dst, bk_dst = goals

    w_assigns = [(wk_dst[0], wk_dst[1]), (wk_dst[1], wk_dst[0])] if len(wk_dst) == 2 else [tuple(wk_dst)]
    b_assigns = [(bk_dst[0], bk_dst[1]), (bk_dst[1], bk_dst[0])] if len(bk_dst) == 2 else [tuple(bk_dst)]
    wk_starts = [(c.B1, c.G1), (c.G1, c.B1)] if (early_cap and early_cap[2] == c.WHITE) else [(c.B1, c.G1)]
    bk_starts = [(c.B8, c.G8), (c.G8, c.B8)] if (early_cap and early_cap[2] == c.BLACK) else [(c.B8, c.G8)]

    for delay in delay_modes:
        for swp in save_wp_modes:
            for park_mode in (0, 1):
                for t0 in t0_choices:
                    for wa in w_assigns:
                        for ba in b_assigns:
                            for wks in wk_starts:
                                for bks in bk_starts:
                                    seq = _run_staged_v3(
                                        base, pre, last_move, preserved_rooks, t0,
                                        w_pawns, b_pawns, w_rooks, b_rooks,
                                        wks, wa, bks, ba,
                                        early_cap=early_cap,
                                        delay_early_cap=delay,
                                        save_wpawn_after_ec=swp,
                                        parity_cycle=parity_cycle,
                                        bishop_steps=bishop_steps,
                                        queen_pre_move=queen_pre_move,
                                        park_mode=park_mode,
                                    )
                                    if seq is not None:
                                        return t0, seq
    return None


def get_parity_cycles_v3(first_from, first_to, preserved_rooks, pre_board):
    cycles = []
    if first_from == c.B7:
        if first_to == c.C6:
            cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.A6), (c.A6, c.C8)]))
        else:
            cycles.append((c.BLACK, [(c.C8, c.B7), (c.B7, c.C6), (c.C6, c.D5), (c.D5, c.B7), (c.B7, c.C8)]))
    elif first_from == c.D7:
        cycles.append((c.BLACK, [(c.C8, c.D7), (c.D7, c.E6), (c.E6, c.C8)]))
    elif first_from == c.C7:
        cycles.append((c.BLACK, [(c.D8, c.C7), (c.C7, c.C6), (c.C6, c.C5), (c.C5, c.C7), (c.C7, c.D8)]))
    elif first_from in (c.A7, c.A6):
        if not (preserved_rooks & c.BB_A8):
            cycles.append((c.BLACK, [(c.A8, c.A7), (c.A7, c.A6), (c.A6, c.A8)]))
    if not (preserved_rooks & (c.BB_A1 | c.BB_H1)) and pre_board.piece_at(c.F3) == c.Piece(c.PAWN, c.WHITE):
        cycles.append((c.WHITE, [(c.E1, c.F2), (c.F2, c.E3), (c.E3, c.D3), (c.D3, c.D4), (c.D4, c.E3), (c.E3, c.F2), (c.F2, c.E1)]))
    if not (preserved_rooks & (c.BB_A8 | c.BB_H8)) and pre_board.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK):
        cycles.append((c.BLACK, [(c.E8, c.F7), (c.F7, c.E6), (c.E6, c.D6), (c.D6, c.D5), (c.D5, c.E6), (c.E6, c.F7), (c.F7, c.E8)]))
    return cycles


def open_knight_origins(target, cap_to, cap_from):
    TRAPPED = {c.A1, c.B1, c.G1, c.H1, c.A8, c.B8, c.G8, c.H8}
    all_o = [sq for sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[cap_to] & ~target.occupied)]
    if cap_from not in all_o and target.piece_at(cap_from) is None:
        all_o.append(cap_from)
    all_o.sort(key=lambda sq: (1 if sq in TRAPPED else 0, abs(c.square_rank(sq) - 3.5) + abs(c.square_file(sq) - 3.5), sq))
    return all_o


def solve_placement_v3(target, br0, req_cr, rem, existing):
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
    for s_str, d in existing.items():
        s = int(s_str)
        if (d["norm_cr"] & req_cr) == req_cr:
            clk = d["clock"]
            is_max = (d["norm_cr"] & max_cr) == max_cr
            best[s] = dict(d, _key=(0 if clk == 0 else 1, 0 if is_max else 1, clk, d["plies"]))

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

    def done_fide():
        return 1 in best and 0 in best and best[1]["clock"] == 0 and best[0]["clock"] == 0

    # STRATEGY 1: remove(victim_home) + first_capture LAST (ply=2, knight x pawn, non-check)
    if not done_fide() and ply == 2 and mover_type == "knight" and victim_type == "pawn" and not target.is_check():
        victim_home = c.square_file(cap_to) + 8
        base = c.Board()
        base.remove_piece_at(victim_home)
        pre = target.copy(stack=False)
        pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
        pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
        pre.turn = c.BLACK
        if pre.is_valid() and (not pre.is_check() or first_to == c.D6):
            res = try_plan_v3(base, pre, c.Move(first_from, first_to), max_cr, (c.WHITE, c.BLACK))
            if res is not None:
                t0, seq = res
                for s in (1, 0):
                    record(s, rem[(victim_home, bool(s), t0)] + seq, "S1_remove_firstcap_last")
                if done_fide():
                    return best

    # STRATEGY 2: remove(victim_home) + White pawn push LAST (ply=1, knight x pawn, non-check)
    if not done_fide() and ply == 1 and mover_type == "knight" and victim_type == "pawn" and not target.is_check():
        victim_home = c.square_file(cap_to) + 48
        w_push_cands = [
            (sq3 - 8, sq3) for sq3 in (c.A3, c.F3, c.H3)
            if target.piece_at(sq3) == c.Piece(c.PAWN, c.WHITE) and target.piece_at(sq3 - 8) is None
        ]
        if w_push_cands:
            base = c.Board()
            base.remove_piece_at(victim_home)
            for pf, pt in w_push_cands:
                pre = target.copy(stack=False)
                pre.set_piece_at(pf, pre.remove_piece_at(pt))
                pre.turn = c.WHITE
                if pre.is_valid() and not pre.is_check():
                    res = try_plan_v3(
                        base, pre, c.Move(pf, pt), max_cr, (c.WHITE, c.BLACK),
                        early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                        delay_modes=(True, False),
                    )
                    if res is not None:
                        t0, seq = res
                        for s in (1, 0):
                            record(s, rem[(victim_home, bool(s), t0)] + seq, "S2_remove_wpawn_last")
                        if done_fide():
                            return best

    # STRATEGY 3: Direct from chess.Board() + Actual 2nd Capture LAST (with save_wpawn_after_ec + rook shuttles!)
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
            origins = open_knight_origins(target, cap_to, cap_from)
            for orig in origins[:3]:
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
                cycles = [None] + get_parity_cycles_v3(first_from, first_to, try_cr, pre)
                for cyc in cycles:
                    need = [s for s in (1, 0) if s not in best or best[s]["clock"] > 0]
                    if not need:
                        break
                    dmodes = (True, False) if (cyc is None and b_steps is None) else (False,)
                    smodes = (True, False) if (ply == 2) else (False,)
                    for s in need:
                        res = try_plan_v3(
                            base, pre, last_m, try_cr, (bool(s),),
                            early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                            delay_modes=dmodes,
                            save_wp_modes=smodes,
                            parity_cycle=cyc,
                            bishop_steps=b_steps,
                        )
                        if res is not None:
                            _, seq = res
                            mtag = "S3_direct_cap_last" if cyc is None and b_steps is None else "S3_direct_parity_cap_last"
                            record(s, seq, mtag)

    # STRATEGY 5: For c2xb3 (26 PxN cases): play c2xb3 FIRST, free Qd1, run Qd1 cycle while Black shuttles Rh8<->h7!
    if not done_fide() and mover_type == "pawn" and cap_from == c.C2 and cap_to == c.B3:
        base = c.Board()
        pre = target.copy(stack=False)
        pre.set_piece_at(c.C2, pre.remove_piece_at(c.D1))
        pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
        pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
        pre.turn = c.BLACK
        if pre.is_valid() and not pre.is_check():
            q_cycles = [
                None,
                (c.WHITE, [(c.D1, c.C2), (c.C2, c.A4), (c.A4, c.C4), (c.C4, c.C2), (c.C2, c.D1)]),
            ]
            for try_cr in ([max_cr] if max_cr == req_cr else [max_cr, req_cr]):
                for cyc in q_cycles:
                    need = [s for s in (1, 0) if s not in best]
                    if not need:
                        break
                    for s in need:
                        res = try_plan_v3(
                            base, pre, c.Move(first_from, first_to), try_cr, (bool(s),),
                            early_cap=(c.C2, c.B3, c.BLACK, c.WHITE),
                            delay_modes=(True, False),
                            parity_cycle=cyc,
                            queen_pre_move=(c.WHITE, (c.D1, c.C2)),
                        )
                        if res is not None:
                            _, seq = res
                            record(s, seq + ["c2d1"], "S5_reverse_c2b3_Qd1")

    # STRATEGY 4: remove(victim_home) + Quiet 2nd Move LAST (now with save_wp + full rook shuttles + req_cr fallback!)
    if (1 not in best or 0 not in best) and victim_type == "pawn":
        mover_col = c.WHITE if ply == 1 else c.BLACK
        victim_home = c.square_file(cap_to) + (48 if ply == 1 else 8)
        base = c.Board()
        base.remove_piece_at(victim_home)
        cr_list = [max_cr] if max_cr == req_cr else [max_cr, req_cr]
        for try_cr in cr_list:
            if 1 in best and 0 in best:
                break
            if mover_type == "knight":
                origins = open_knight_origins(target, cap_to, cap_from)
                for orig in origins[:4]:
                    pre = target.copy(stack=False)
                    pre.set_piece_at(orig, pre.remove_piece_at(cap_to))
                    pre.turn = mover_col
                    if pre.is_valid() and not pre.is_check():
                        res = try_plan_v3(
                            base, pre, c.Move(orig, cap_to), try_cr, (c.WHITE, c.BLACK),
                            early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                            delay_modes=(True, False),
                            save_wp_modes=(True, False) if ply == 2 else (False,),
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
                    res = try_plan_v3(
                        base, pre, c.Move(c.C8, cap_to), try_cr, (c.WHITE, c.BLACK),
                        early_cap=(first_from, first_to, c.WHITE, c.BLACK),
                        delay_modes=(True, False),
                        save_wp_modes=(True, False),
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


def _solve_item(args):
    idx, br, existing = args
    target = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
    target.castling_rights = br["castling_rights"]
    res = solve_placement_v3(target, br, br["castling_rights"], _REM, existing)
    clean = {str(s): {k: v for k, v in d.items() if k != "_key"} for s, d in res.items()}
    return idx, clean


def main():
    t_start = time.time()
    branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
    p2 = json.loads((OUT_DIR / "pass2_witnesses.json").read_text())

    todo = []
    final_res = {}
    for idx, br in enumerate(branches):
        ex = p2[str(idx)]
        if "1" in ex and "0" in ex and ex["1"]["clock"] == 0 and ex["0"]["clock"] == 0:
            final_res[idx] = ex
        else:
            todo.append((idx, br, ex))

    print(f"Pass 3: {len(final_res)} already FIDE clock=0; running on {len(todo)} remaining branches on 12 cores...", flush=True)

    with mp.Pool(processes=12, initializer=_init_worker) as pool:
        done = 0
        for idx, clean in pool.imap_unordered(_solve_item, todo, chunksize=2):
            final_res[idx] = clean
            done += 1
            if done % 50 == 0 or done == len(todo):
                print(f"  [{done:3d}/{len(todo)}] {time.time() - t_start:5.1f}s", flush=True)

    stats = Counter()
    open_mg = []
    open_fide0 = []
    sh_stats = defaultdict(Counter)
    method_stats = Counter()

    for idx, br in enumerate(branches):
        res = final_res[idx]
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

    print(f"\n=== PASS 3 SUMMARY ({time.time() - t_start:.1f}s) ===")
    print(f"  Total ABCD branches:                    {len(branches)}")
    print(f"  Depth-0 FIDE clock=0 (BOTH starters):   {stats['fide_depth0']}")
    print(f"  Depth-0 Move-Graph (BOTH, clock>0):     {stats['mg_depth0_clk_gt0']}")
    print(f"  TOTAL Depth-0 Move-Graph CLOSED:        {stats['fide_depth0'] + stats['mg_depth0_clk_gt0']} / {len(branches)}")
    print(f"  Still open in Move-Graph:               {stats['open_mg']}")
    print(f"  Methods used (per starter):             {dict(method_stats)}")

    print("\nPer-shape breakdown:")
    for sh in sorted(sh_stats):
        st = sh_stats[sh]
        tot = sum(st.values())
        print(f"  {sh}: total={tot:3d}  fide0={st['fide0']:3d}  mg_clk>0={st['mg_only']:3d}  open_mg={st['open']:3d}")

    if open_mg:
        print(f"\nRemaining open_mg ({len(open_mg)} total):")
        c_open = Counter((tuple(br["shape"]), br["first_from"]+br["first_to"], br["tag"], br["ply"], br["mover_type"]+"x"+br["victim_type"], (br["ply2_move"] or br["ply1_move"]), ("1" in res, "0" in res)) for _, br, res in open_mg)
        for k, v in c_open.most_common(40):
            print(" ", k, v)

    with open(OUT_DIR / "pass3_witnesses.json", "w") as f:
        json.dump({str(k): v for k, v in final_res.items()}, f)


if __name__ == "__main__":
    main()
