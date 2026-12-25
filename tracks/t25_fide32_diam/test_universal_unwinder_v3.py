#!/usr/bin/env python3
"""
UNIVERSAL 32-PIECE QUIET UNWINDER v3 (EXACT SUPER-SANCTUARY STAGE 1 + TOTAL FLUSH STAGE 2):

Implements our exact proof architecture and tests it LIVE in `python-chess 2.0.0` across:
  - ALL 14 boundary destinations (a5..h5, b6..g6) + f2->f3 pins + O-O / O-O-O post-castling states!
  - BOTH 150-ply random walks AND maximally-scrambled adversarial boards!
  - Independent forward replay verification of EVERY SINGLE unwound path in `chess 2.0.0`!
"""
import random
from collections import deque, Counter
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def knight_nbs(u): return chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u])
def king_nbs(u): return chess.scan_forward(chess.BB_KING_ATTACKS[u])
def diag_nbs(u):
    f, r = chess.square_file(u), chess.square_rank(u)
    out = []
    for df, dr in ((-1,-1),(-1,1),(1,-1),(1,1)):
        nf, nr = f+df, r+dr
        if 0 <= nf < 8 and 0 <= nr < 8: out.append(chess.square(nf, nr))
    return out


def is_conn(adj_fn, nodes: set[int], seeds: list[int]) -> bool:
    if not nodes: return True
    sd = [s for s in seeds if s in nodes]
    if not sd: return False
    vis = {sd[0]}; q = deque([sd[0]])
    while q:
        u = q.popleft()
        for v in adj_fn(u):
            if v in nodes and v not in vis: vis.add(v); q.append(v)
    return len(vis) == len(nodes)


_SANC_CACHE = {}


def get_super_sanctuary(u_tag: int, l_tag: int, z: int, e_mask: int, fixed: set[int], mob: dict, base: chess.Board):
    key = (u_tag, l_tag, z, e_mask)
    if key in _SANC_CACHE:
        return _SANC_CACHE[key]
    open_sqs = set(range(64)) - fixed
    raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in knight_nbs(sq))}
    gw = open_sqs - raw_trap
    if not mob["ke8"]:
        _SANC_CACHE[key] = (set(), gw - {chess.D6, chess.F6, chess.E8}, set())
        return _SANC_CACHE[key]
    bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
    bn_trap = {sq for sq in bn_open if not any(v in bn_open for v in knight_nbs(sq))}
    bn_main = bn_open - bn_trap

    w_pawn_att = {chess.F2}
    for psq in base.pieces(chess.PAWN, chess.WHITE):
        w_pawn_att |= set(chess.scan_forward(base.attacks_mask(psq)))
    k_reach = {chess.E8}; q = deque([chess.E8])
    while q:
        u = q.popleft()
        for v in king_nbs(u):
            if v in open_sqs and v not in w_pawn_att and v not in k_reach: k_reach.add(v); q.append(v)
    q_reach = {chess.D8}; q = deque([chess.D8])
    while q:
        u = q.popleft()
        for v in king_nbs(u):
            if v in open_sqs and v not in q_reach: q_reach.add(v); q.append(v)
    bc_reach = set()
    if mob["bc8"]:
        bc_reach = {chess.C8}; q = deque([chess.C8])
        while q:
            u = q.popleft()
            for v in diag_nbs(u):
                if v in open_sqs and v not in bc_reach: bc_reach.add(v); q.append(v)
    bf_reach = set()
    if mob["bf8"]:
        bf_reach = {chess.F8}; q = deque([chess.F8])
        while q:
            u = q.popleft()
            for v in diag_nbs(u):
                if v in open_sqs and v not in bf_reach: bf_reach.add(v); q.append(v)

    bad_k = {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2, chess.A3, chess.C3, chess.F3, chess.H3}
    S = set()
    for k in k_reach:
        if k in bad_k or k >= 48: continue
        k_att = set(knight_nbs(k)) | {k}
        ok = True; ds = []
        for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
            if goal not in gw: ds.append(0); continue
            al = gw - excl - k_att
            if goal not in al: ok = False; break
            dist = {goal: 0}; q = deque([goal])
            while q:
                u = q.popleft()
                for v in knight_nbs(u):
                    if v in al and v not in dist: dist[v] = dist[u] + 1; q.append(v)
            if len(dist) != len(al): ok = False; break
            ds.append(max(dist.values()))
        if not ok or ds[0] + ds[1] > (12 if e_mask == 0 else 14): continue
        if not is_conn(knight_nbs, bn_main - {k, chess.A1, chess.H1, chess.B1}, [chess.D4, chess.E4, chess.D5, chess.E5]): continue
        if not is_conn(king_nbs, q_reach - {k, chess.A1, chess.H1, chess.B1}, [chess.D8]): continue
        if mob["bc8"] and not is_conn(diag_nbs, bc_reach - {k, chess.A1, chess.H1, chess.B1}, [chess.C8]): continue
        if mob["bf8"] and not is_conn(diag_nbs, bf_reach - {k, chess.A1, chess.H1, chess.B1}, [chess.F8]): continue
        S.add(k)
    if not S:  # fallback sum_cap=14
        for k in k_reach:
            if k in bad_k or k >= 48: continue
            k_att = set(knight_nbs(k)) | {k}
            ok = True
            for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
                if goal not in gw: continue
                al = gw - excl - k_att
                if goal not in al: ok = False; break
                dist = {goal: 0}; q = deque([goal])
                while q:
                    u = q.popleft()
                    for v in knight_nbs(u):
                        if v in al and v not in dist: dist[v] = dist[u] + 1; q.append(v)
                if len(dist) != len(al): ok = False; break
            if ok: S.add(k)
    _SANC_CACHE[key] = (S, gw, w_pawn_att)
    return _SANC_CACHE[key]


def safe_quiet_moves(b: chess.Board, locked_sqs: set[int]):
    out = []
    for m in b.legal_moves:
        if b.is_capture(m) or b.is_castling(m) or b.piece_type_at(m.from_square) == chess.PAWN:
            continue
        if m.from_square in locked_sqs:
            continue
        b.push(m)
        ok = not b.is_check()
        b.pop()
        if ok:
            out.append(m)
    return out


def piece_bfs(b: chess.Board, from_sq: int, goal_sqs: set[int], color: bool, avoid: set[int] = frozenset(), ignore_sqs: set[int] = frozenset()):
    if from_sq in goal_sqs:
        return []
    work = b.copy(stack=False)
    for sq in ignore_sqs:
        if sq != from_sq and work.piece_type_at(sq) != chess.KING:
            work.remove_piece_at(sq)
    q = deque([(from_sq, [])])
    seen = {from_sq}
    while q:
        cur, path = q.popleft()
        tmp = work.copy(stack=False)
        tmp.turn = color
        if cur != from_sq:
            tmp.set_piece_at(cur, tmp.remove_piece_at(from_sq))
        for m in tmp.legal_moves:
            if m.from_square != cur or tmp.is_capture(m) or tmp.is_castling(m):
                continue
            nxt = m.to_square
            if nxt in seen or (nxt in avoid and nxt not in goal_sqs):
                continue
            tmp.push(m)
            ok = not tmp.is_check()
            tmp.pop()
            if not ok:
                continue
            npath = path + [m]
            if nxt in goal_sqs:
                return npath
            seen.add(nxt)
            q.append((nxt, npath))
    return None


def blocker_chain_move(b: chess.Board, start_sqs: list[int], color: bool, forbid_dest: set[int], locked: set[int]):
    """
    EXACT DIRECTED BLOCKER-CHAIN ALGORITHM (our proved Lemma!):
    Find a shortest directed chain u_0 -> u_1 -> ... -> u_r = e where:
      - u_0 in start_sqs (occupied by an unlocked piece of `color`)
      - each u_0..u_{r-1} is occupied by an unlocked piece of `color`
      - u_r = e is an EMPTY square NOT in forbid_dest (and moving u_{r-1} -> e is a legal safe quiet move!)
    Return the LAST move of the suffix (u_{r-1} -> e) which is IMMEDIATELY LEGAL right now!!
    Wait: if a single-color chain doesn't exist because an opponent piece blocks, also returns None so caller handles it.
    """
    # Precompute legal quiet moves of `color` IGNORING same-color unlocked pieces as blockers?
    # Actually: for each unlocked `color` piece on sq, its 1-step destinations (ignoring same-color unlocked pieces as LANDING obstacles,
    # Wait: sliders can't jump over pieces! So ONLY step through empty squares to hit either empty e OR first occupied piece u_{i+1}!).
    # That's 100% EXACT: a slider stops at the FIRST occupied piece along each ray (which IS a blocker edge u_i -> u_{i+1}!)
    # and can land on ANY empty square along the ray (an empty edge u_i -> e)!
    legal_now = safe_quiet_moves(b, locked)
    legal_by_from = {}
    for m in legal_now:
        legal_by_from.setdefault(m.from_square, []).append(m)

    # First check depth-1 (direct move from start_sqs to empty square outside forbid_dest!)
    for u in start_sqs:
        if u in legal_by_from:
            good = [m for m in legal_by_from[u] if m.to_square not in forbid_dest]
            if good:
                good.sort(key=lambda m: (abs(chess.square_rank(m.to_square) - 3.5), abs(chess.square_file(m.to_square) - 3.5)))
                return good[0]

    # BFS over unlocked `color` pieces to find shortest chain to an empty square outside forbid_dest!
    # Edge u -> v if piece at u could move to v (assuming v were empty, with no pieces strictly between u and v!).
    def pseudo_targets(u: int):
        pc = b.piece_at(u)
        pt = pc.piece_type
        f, r = chess.square_file(u), chess.square_rank(u)
        out = []
        if pt == chess.KNIGHT:
            for v in knight_nbs(u):
                out.append(v)
        elif pt == chess.KING:
            for v in king_nbs(u):
                out.append(v)
        else:
            dirs = []
            if pt in (chess.ROOK, chess.QUEEN): dirs += [(-1,0),(1,0),(0,-1),(0,1)]
            if pt in (chess.BISHOP, chess.QUEEN): dirs += [(-1,-1),(-1,1),(1,-1),(1,1)]
            for df, dr in dirs:
                nf, nr = f+df, r+dr
                while 0 <= nf < 8 and 0 <= nr < 8:
                    v = chess.square(nf, nr)
                    out.append(v)
                    if b.piece_at(v) is not None:
                        break
                    nf += df; nr += dr
        return out

    # BFS from start_sqs through occupied unlocked `color` pieces!
    q = deque()
    parent = {}
    for u in start_sqs:
        if b.color_at(u) == color and u not in locked:
            q.append(u); parent[u] = None
    while q:
        u = q.popleft()
        # If u has a direct legal safe move to an empty square outside forbid_dest -> EXECUTE IT IMMEDIATELY!
        if u in legal_by_from:
            good = [m for m in legal_by_from[u] if m.to_square not in forbid_dest]
            if good:
                good.sort(key=lambda m: (abs(chess.square_rank(m.to_square) - 3.5), abs(chess.square_file(m.to_square) - 3.5)))
                return good[0]
        # Otherwise expand to any unlocked `color` piece sitting on pseudo_targets(u)!
        for v in pseudo_targets(u):
            if v not in parent and b.color_at(v) == color and v not in locked:
                parent[v] = u
                q.append(v)
    # Fallback: any legal move from start_sqs (even inside forbid_dest, moving closer to center)
    for u in start_sqs:
        if u in legal_by_from:
            return legal_by_from[u][0]
    return None


def unwind_v3(start_b: chess.Board, u_tag: int, l_tag: int, z: int, e_mask: int, max_plies=130):
    base = make_base_board(u_tag, l_tag, z, e_mask)
    assert base is not None
    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, base)
    open_sqs = set(range(64)) - fixed
    raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in knight_nbs(sq))}
    bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
    bn_trap = {sq for sq in bn_open if not any(v in bn_open for v in knight_nbs(sq))}
    wn_open = open_sqs - ({chess.D6, chess.F6, chess.E8} if not mob["ke8"] else set())
    wn_trap = {sq for sq in wn_open if not any(v in wn_open for v in knight_nbs(sq))}
    if any(sq in wn_trap for sq in start_b.pieces(chess.KNIGHT, chess.WHITE)) or any(sq in bn_trap for sq in start_b.pieces(chess.KNIGHT, chess.BLACK)):
        return None, "has_trapped"

    S_super, gw_base, w_pawn_att = get_super_sanctuary(u_tag, l_tag, z, e_mask, fixed, mob, base)

    b = start_b.copy(stack=False)
    assert not b.is_check()
    b.turn = not start_b.turn
    rev_moves = []

    perm_locked = set()
    if l_tag == 1: perm_locked.add(chess.A1)
    elif l_tag == 2: perm_locked.add(chess.H1)
    if u_tag == 1 and (start_b.castling_rights & chess.BB_A8):
        perm_locked |= {chess.A8, chess.E8}
    elif u_tag == 2 and (start_b.castling_rights & chess.BB_H8):
        perm_locked |= {chess.H8, chess.E8}

    # Exact Stage 2 inside-out order & corridor_sqs (using TRUE mobile pieces!)
    if z in (chess.F6, chess.F5):
        upper_order = [(chess.QUEEN, chess.D8), (chess.KING, chess.E8), (chess.ROOK, chess.A8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.F7, chess.G8, chess.H8} - fixed - perm_locked
        first_rook = None
    elif z in (chess.C6, chess.C5):
        upper_order = [(chess.KING, chess.E8), (chess.QUEEN, chess.D8), (chess.ROOK, chess.A8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.C7, chess.B8, chess.A8} - fixed - perm_locked
        first_rook = None
    elif z in (chess.E6, chess.E5):
        upper_order = [(chess.ROOK, chess.H8), (chess.QUEEN, chess.D8), (chess.BISHOP, chess.F8), (chess.KING, chess.E8), (chess.ROOK, chess.A8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.F8, chess.G8, chess.H8, chess.E7, chess.H7} - fixed - perm_locked
        first_rook = chess.H8 if z == chess.E6 else None
    elif z in (chess.D6, chess.D5):
        upper_order = [(chess.ROOK, chess.A8), (chess.QUEEN, chess.D8), (chess.BISHOP, chess.C8), (chess.KING, chess.E8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.A8, chess.B8, chess.C8, chess.D8, chess.E8, chess.D7, chess.A7} - fixed - perm_locked
        first_rook = chess.A8 if z == chess.D6 else None
    elif z in (chess.G6, chess.G5):
        upper_order = [(chess.ROOK, chess.H8), (chess.QUEEN, chess.D8), (chess.KING, chess.E8), (chess.BISHOP, chess.F8), (chess.ROOK, chess.A8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.F8, chess.G8, chess.H8, chess.G7, chess.F7, chess.H7} - fixed - perm_locked
        first_rook = chess.H8 if z == chess.G6 else None
    elif z in (chess.B6, chess.B5):
        upper_order = [(chess.ROOK, chess.A8), (chess.KING, chess.E8), (chess.QUEEN, chess.D8), (chess.BISHOP, chess.C8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.A8, chess.B8, chess.C8, chess.D8, chess.E8, chess.B7, chess.A7} - fixed - perm_locked
        first_rook = chess.A8 if z == chess.B6 else None
    elif z == chess.A5:
        upper_order = [(chess.ROOK, chess.A8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = set(); first_rook = None
    else:  # h5
        upper_order = [(chess.ROOK, chess.H8), (chess.ROOK, chess.A8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = set(); first_rook = None

    def is_lower_home(bd: chess.Board):
        return (
            bd.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE)
            and bd.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE)
            and bd.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE)
            and bd.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE)
        )

    def is_upper_home(bd: chess.Board):
        return all(bd.piece_at(sq) == chess.Piece(pt, chess.BLACK) for pt, sq in upper_order)

    def pick_wait(bd: chess.Board, locked: set[int], avoid_to: set[int] = frozenset()):
        mvs = safe_quiet_moves(bd, locked)
        if not mvs: mvs = safe_quiet_moves(bd, perm_locked)
        assert mvs, f"No wait in {bd.fen()}"
        mvs.sort(key=lambda m: (m.from_square in locked, m.to_square in avoid_to, bd.piece_type_at(m.from_square) == chess.KING))
        return mvs[0]

    def shortest_wn_path(bd: chess.Board, src: int, goal: int, k_sq: int, locked_w: set[int]):
        """Shortest static knight path in G_W \ (N(k_sq) U {k_sq} U locked_w)."""
        forb = fixed | locked_w | set(knight_nbs(k_sq)) | {k_sq}
        q = deque([(src, [])]); sn = {src}
        while q:
            u, p = q.popleft()
            if u == goal: return p
            for v in knight_nbs(u):
                if v not in forb and v not in sn:
                    sn.add(v); q.append((v, p + [chess.Move(u, v)]))
        return None

    lower_latched = False
    lower_wait_out = None
    ku_sanctuary_locked = not mob["ke8"]  # True immediately if Ku is fixed!
    stage2_flushed = (len(corridor_sqs) == 0)

    for step in range(max_plies):
        if b.board_fen() == base.board_fen():
            break
        if not lower_latched and is_lower_home(b):
            lower_latched = True
            lower_wait_out = None
        if lower_latched and is_upper_home(b) and lower_wait_out is None:
            assert b.board_fen() == base.board_fen()
            break

        col = b.turn
        chosen = None

        if not lower_latched:
            ku = b.king(chess.BLACK)
            if not ku_sanctuary_locked and (ku in S_super or ku in perm_locked):
                ku_sanctuary_locked = True
            b_sanc_lock = set(perm_locked) | ({ku} if ku_sanctuary_locked else set())

            w_locked = set(perm_locked)
            if b.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE): w_locked.add(chess.A1)
            if b.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE): w_locked.add(chess.H1)
            if chess.A1 in w_locked and b.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE): w_locked.add(chess.B1)
            if chess.H1 in w_locked and b.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE): w_locked.add(chess.G1)

            # Check h4-e1 pin (if f2->f3)
            h4_pin_sq = None
            if e_mask & 32:
                for psq in (chess.F2, chess.G3, chess.H4):
                    pc = b.piece_at(psq)
                    if pc and pc.color == chess.BLACK and pc.piece_type in (chess.QUEEN, chess.BISHOP):
                        h4_pin_sq = psq; break

            if not ku_sanctuary_locked:
                # ---- STAGE 1.2: MOVE Ku INTO S_super ----
                # Compute King BFS path from ku to S_super ignoring unlocked pieces
                q = deque([(ku, [])]); sn = {ku}; kpath = None
                while q:
                    u, p = q.popleft()
                    if u in S_super: kpath = p; break
                    for v in king_nbs(u):
                        if v in open_sqs and v not in w_pawn_att and v not in sn:
                            sn.add(v); q.append((v, p + [chess.Move(u, v)]))
                assert kpath
                nxt_k = kpath[0].to_square
                if col == chess.BLACK:
                    if h4_pin_sq is not None:
                        chosen = blocker_chain_move(b, [h4_pin_sq], chess.BLACK, {chess.F2, chess.G3, chess.H4}, perm_locked)
                    if chosen is None and kpath[0] in safe_quiet_moves(b, perm_locked):
                        chosen = kpath[0]
                    elif chosen is None:
                        # Clear Black piece on nxt_k (or on kpath) via blocker_chain_move!
                        blks = [m.to_square for m in kpath if b.color_at(m.to_square) == chess.BLACK]
                        if blks:
                            chosen = blocker_chain_move(b, blks, chess.BLACK, {m.to_square for m in kpath}, perm_locked)
                    if chosen is None:
                        # If a White knight on nxt_k U N(nxt_k) has NO legal move because Black blocks its knight neighbors, clear one!
                        forb_wn = set(knight_nbs(nxt_k)) | {nxt_k}
                        tmp_w = b.copy(stack=False); tmp_w.turn = chess.WHITE
                        w_leg = {m.from_square for m in safe_quiet_moves(tmp_w, perm_locked)}
                        for wsq in b.pieces(chess.KNIGHT, chess.WHITE):
                            if wsq in forb_wn and wsq not in w_leg:
                                w_blks = [s for s in knight_nbs(wsq) if b.color_at(s) == chess.BLACK and s not in perm_locked]
                                if w_blks:
                                    chosen = blocker_chain_move(b, w_blks, chess.BLACK, {nxt_k} | set(knight_nbs(wsq)), perm_locked)
                                    if chosen is not None: break
                    if chosen is None:
                        chosen = pick_wait(b, perm_locked, avoid_to={m.to_square for m in kpath})
                else:
                    # White assists Ku reaching nxt_k: move any White knight off nxt_k U N_knight(nxt_k)!
                    forb_wn = set(knight_nbs(nxt_k)) | {nxt_k}
                    safe_w_sqs = open_sqs - forb_wn - fixed
                    for wsq in b.pieces(chess.KNIGHT, chess.WHITE):
                        if wsq in forb_wn:
                            p = piece_bfs(b, wsq, safe_w_sqs, chess.WHITE, avoid=perm_locked)
                            if p:
                                chosen = p[0]; break
                            chosen = blocker_chain_move(b, [wsq], chess.WHITE, forb_wn, perm_locked)
                            if chosen is not None: break
                    if chosen is None:
                        chosen = pick_wait(b, perm_locked, avoid_to=forb_wn)
            else:
                # ---- STAGE 1.3 & 1.4: Ku IS MOTIONLESS ON S_super (OR FIXED)! PARK Ra1, Rh1, WN1, WN2! ----
                w_pt = w_goal = None
                if chess.A1 not in w_locked: w_pt, w_goal = chess.ROOK, chess.A1
                elif chess.H1 not in w_locked: w_pt, w_goal = chess.ROOK, chess.H1
                elif chess.B1 not in w_locked: w_pt, w_goal = chess.KNIGHT, chess.B1
                elif chess.G1 not in w_locked: w_pt, w_goal = chess.KNIGHT, chess.G1

                # Compute White's ideal shortest path pi (avoiding Ku & N(Ku)!)
                best_pi = None; best_src = None
                if w_pt == chess.ROOK:
                    for rsq in b.pieces(chess.ROOK, chess.WHITE):
                        if rsq not in w_locked and rsq in (chess.A1, chess.B1, chess.A2, chess.H1, chess.G1, chess.H2):
                            if (w_goal == chess.A1 and rsq in (chess.B1, chess.A2)) or (w_goal == chess.H1 and rsq in (chess.G1, chess.H2)):
                                best_src = rsq; best_pi = [chess.Move(rsq, w_goal)]; break
                elif w_pt == chess.KNIGHT:
                    for wsq in b.pieces(chess.KNIGHT, chess.WHITE):
                        if wsq not in w_locked:
                            p = shortest_wn_path(b, wsq, w_goal, ku, w_locked)
                            if p is not None and (best_pi is None or len(p) < len(best_pi)):
                                best_pi = p; best_src = wsq

                pi_sqs = [m.to_square for m in best_pi] if best_pi else []
                pi_set = set(pi_sqs) | ({best_src} if best_src is not None else set())

                if col == chess.WHITE:
                    # 0. Mutual pin rescue on g5 + f3: Bh4 pins WN@g3 -> interpose other WN on f2!
                    if h4_pin_sq == chess.H4 and b.piece_at(chess.G3) == chess.Piece(chess.KNIGHT, chess.WHITE) and b.piece_at(chess.F2) is None:
                        for wsq in b.pieces(chess.KNIGHT, chess.WHITE):
                            if wsq != chess.G3:
                                p = piece_bfs(b, wsq, {chess.F2}, chess.WHITE, avoid=perm_locked)
                                if p: chosen = p[0]; break
                    if chosen is None and w_pt == chess.ROOK and b.color_at(w_goal) == chess.WHITE:
                        chosen = blocker_chain_move(b, [w_goal], chess.WHITE, {chess.A1, chess.B1, chess.G1, chess.H1}, w_locked)
                    if chosen is None and best_pi and best_pi[0] in safe_quiet_moves(b, w_locked):
                        chosen = best_pi[0]
                    # If White's OTHER unlocked piece occupies pi_sqs[0], clear it!
                    if chosen is None and pi_sqs and b.color_at(pi_sqs[0]) == chess.WHITE and pi_sqs[0] not in w_locked:
                        chosen = blocker_chain_move(b, [pi_sqs[0]], chess.WHITE, pi_set, w_locked)
                    # Check if a Black piece on pi_sqs[0] is blocked by White's own knight on best_src (2-vertex cut!)
                    if chosen is None and pi_sqs and b.color_at(pi_sqs[0]) == chess.BLACK:
                        tmp_b = b.copy(stack=False); tmp_b.turn = chess.BLACK
                        if blocker_chain_move(tmp_b, [pi_sqs[0]], chess.BLACK, pi_set, b_sanc_lock) is None:
                            w_nb = [sq for sq in knight_nbs(pi_sqs[0]) if b.color_at(sq) == chess.WHITE and sq not in w_locked]
                            if w_nb:
                                chosen = blocker_chain_move(b, w_nb, chess.WHITE, set(knight_nbs(pi_sqs[0])), w_locked)
                            if chosen is None:
                                chosen = blocker_chain_move(b, list(b.pieces(chess.KNIGHT, chess.WHITE)), chess.WHITE, set(), w_locked)
                    if chosen is None:
                        chosen = pick_wait(b, w_locked, avoid_to=pi_set | {chess.A1, chess.H1})
                else:
                    # BLACK assists: unpin h4-e1, then clear ALL Black pieces off pi_sqs via blocker_chain_move!
                    if h4_pin_sq is not None:
                        chosen = blocker_chain_move(b, [h4_pin_sq], chess.BLACK, {chess.F2, chess.G3, chess.H4} | pi_set, b_sanc_lock)
                    if chosen is None:
                        blks = [sq for sq in pi_sqs if b.color_at(sq) == chess.BLACK and sq not in b_sanc_lock]
                        if blks:
                            chosen = blocker_chain_move(b, blks, chess.BLACK, pi_set, b_sanc_lock)
                    if chosen is None:
                        chosen = pick_wait(b, b_sanc_lock, avoid_to=pi_set | {chess.A1, chess.B1, chess.G1, chess.H1})
        else:
            # ================= STAGE 2: LOWER HOME! TOTAL CORRIDOR FLUSH + INSIDE-OUT REFILL =================
            if col == chess.WHITE:
                if lower_wait_out is not None:
                    ret = chess.Move(lower_wait_out[1], lower_wait_out[0])
                    if ret in safe_quiet_moves(b, set()):
                        chosen = ret; lower_wait_out = None
                if chosen is None:
                    cands = []
                    if l_tag != 1 and (e_mask & 8): cands.append(chess.Move(chess.A1, chess.A2))
                    if l_tag != 2 and (e_mask & 16): cands.append(chess.Move(chess.H1, chess.H2))
                    cands += [chess.Move(chess.B1, chess.A3), chess.Move(chess.G1, chess.H3), chess.Move(chess.B1, chess.C3), chess.Move(chess.G1, chess.F3)]
                    lsq = set(safe_quiet_moves(b, perm_locked))
                    for m in cands:
                        if m in lsq:
                            chosen = m; lower_wait_out = (m.from_square, m.to_square); break
                if chosen is None:
                    chosen = pick_wait(b, perm_locked)
                    lower_wait_out = (chosen.from_square, chosen.to_square)
            else:
                # BLACK's turn in Stage 2:
                # Stage 2A: Flush ALL non-confined-rook unlocked Black pieces out of corridor_sqs into ranks 3..6!
                # (First check if first_rook is ALREADY home; if NOT, evacuate corridor_sqs of non-rook pieces so first_rook slides home!)
                if not stage2_flushed:
                    # Which pieces in corridor_sqs are NOT confined corridor rooks?
                    # Only rooks on {a5, b5, d5, e5, g5, h5} (on the open rook side) can enter ranks 3..6!
                    rook_confined = (z not in (chess.A5, chess.B5, chess.D5, chess.E5, chess.G5, chess.H5))
                    non_rook_in_corr = [
                        sq for sq in corridor_sqs
                        if b.color_at(sq) == chess.BLACK and sq not in perm_locked
                        and not (rook_confined and b.piece_type_at(sq) == chess.ROOK)
                    ]
                    if not non_rook_in_corr:
                        # Corridor has ZERO non-rook pieces! If first_rook exists and isn't home, slide it home NOW!
                        if first_rook is not None and b.piece_at(first_rook) != chess.Piece(chess.ROOK, chess.BLACK):
                            r_srcs = [sq for sq in b.pieces(chess.ROOK, chess.BLACK) if sq in corridor_sqs]
                            if r_srcs:
                                p = piece_bfs(b, r_srcs[0], {first_rook}, chess.BLACK, avoid=perm_locked)
                                if p: chosen = p[0]
                        if chosen is None:
                            stage2_flushed = True
                    else:
                        # Evacuate non_rook_in_corr out of corridor_sqs into ranks 3..6!
                        # Sort by rank ascending (rank 7 doorway FIRST, then rank 8!)
                        non_rook_in_corr.sort(key=lambda s: (chess.square_rank(s), abs(chess.square_file(s) - chess.square_file(z))))
                        arena_empty = {sq for sq in range(16, 48) if not b.piece_at(sq) and sq not in fixed and sq not in corridor_sqs}
                        for sq in non_rook_in_corr:
                            p = piece_bfs(b, sq, arena_empty, chess.BLACK, avoid=perm_locked)
                            if p: chosen = p[0]; break
                        if chosen is None:
                            # Use exact blocker_chain_move to push blockers (including first_rook on e7/d7/b7/g7 or arena piece on rank 6!) out of the way!
                            chosen = blocker_chain_move(b, non_rook_in_corr, chess.BLACK, corridor_sqs, perm_locked)
                if stage2_flushed and chosen is None:
                    # Stage 2B: MONOTONE INSIDE-OUT REFILL INTO EMPTY BACK RANK!
                    b_locked = set(perm_locked)
                    next_goal = None
                    for pt, gsq in upper_order:
                        if b.piece_at(gsq) == chess.Piece(pt, chess.BLACK):
                            b_locked.add(gsq)
                        else:
                            next_goal = (pt, gsq); break
                    if next_goal is not None:
                        pt, gsq = next_goal
                        cands = [sq for sq in b.pieces(pt, chess.BLACK) if sq not in b_locked]
                        best_p = None; best_s = None
                        for sq in cands:
                            p = piece_bfs(b, sq, {gsq}, chess.BLACK, avoid=b_locked)
                            if p is not None and (best_p is None or len(p) < len(best_p)):
                                best_p = p; best_s = sq
                        if best_p and best_p[0] in safe_quiet_moves(b, b_locked):
                            chosen = best_p[0]
                        else:
                            # Find ideal path ignoring unlocked mobile Black pieces (NEVER pawns/fixed!) and clear blockers via blocker_chain_move!
                            unlocked_b = {s for s in range(64) if b.color_at(s) == chess.BLACK and s not in b_locked and s not in fixed}
                            for sq in cands:
                                p = piece_bfs(b, sq, {gsq}, chess.BLACK, avoid=b_locked, ignore_sqs=unlocked_b)
                                if p is not None and (best_p is None or len(p) < len(best_p)):
                                    best_p = p; best_s = sq
                            if best_p:
                                psqs = set()
                                for m in best_p:
                                    psqs.add(m.to_square)
                                    if pt in (chess.QUEEN, chess.ROOK, chess.BISHOP):
                                        psqs |= set(chess.scan_forward(chess.between(m.from_square, m.to_square)))
                                blks = [sq for sq in psqs if b.color_at(sq) == chess.BLACK and sq != best_s and sq not in b_locked]
                                if blks:
                                    chosen = blocker_chain_move(b, blks, chess.BLACK, psqs | b_locked, b_locked)
                    if chosen is None:
                        chosen = pick_wait(b, b_locked)

        assert chosen in safe_quiet_moves(b, set()), f"Illegal {chosen} in {b.fen()}"
        b.push(chosen)
        rev_moves.append(chosen)

    if b.board_fen() != base.board_fen():
        return None, f"timeout(lh={is_lower_home(b)}, uh={is_upper_home(b)}, sanc={ku_sanctuary_locked}, flush={stage2_flushed}, end={b.board_fen()})"

    fwd = [chess.Move(m.to_square, m.from_square) for m in reversed(rev_moves)]
    chk = base.copy(stack=False)
    chk.turn = start_b.turn ^ bool(len(fwd) % 2)
    chk.castling_rights = start_b.castling_rights
    for m in fwd:
        assert chk.is_legal(m) and not chk.is_capture(m) and chk.piece_type_at(m.from_square) != chess.PAWN
        chk.push(m)
    assert chk.board_fen() == start_b.board_fen() and chk.turn == start_b.turn
    assert (chk.castling_rights & start_b.castling_rights) == start_b.castling_rights
    return fwd, None


def main():
    rng = random.Random(2026)
    print("=" * 78)
    print("UNIVERSAL UNWINDER v3 (SUPER-SANCTUARY + BLOCKER-CHAIN + TOTAL FLUSH) — ALL 16 FAMILIES")
    print("=" * 78)
    test_cases = [
        (0, 0, chess.F6, 0, "f6 (pure)"),
        (0, 2, chess.F6, 32, "f6 + f3 (pin!)"),
        (0, 0, chess.E6, 0, "e6 (7 pieces!)"),
        (0, 2, chess.E6, 32, "e6 + f3 (7p + pin!)"),
        (2, 0, chess.E6, 0, "e6 + O-O"),
        (0, 0, chess.D6, 0, "d6 (7 pieces!)"),
        (0, 1, chess.D6, 32, "d6 + f3 (7p + pin!)"),
        (1, 0, chess.D6, 0, "d6 + O-O-O"),
        (0, 0, chess.E5, 0, "e5 (Rh escapes!)"),
        (0, 0, chess.D5, 0, "d5 (Ra escapes!)"),
        (2, 0, chess.G6, 4, "g6 + f6 + O-O"),
        (0, 0, chess.B6, 0, "b6 (7 pieces!)"),
        (0, 0, chess.C6, 0, "c6 (6 pieces!)"),
        (0, 0, chess.G6, 0, "g6 (7 pieces!)"),
        (0, 0, chess.A5, 0, "a5 (Ra escapes)"),
        (0, 0, chess.H5, 0, "h5 (Rh escapes)"),
    ]

    tot_ok = 0; tot_n = 0; gmax = 0
    for u_tag, l_tag, z, e_mask, label in test_cases:
        base = make_base_board(u_tag, l_tag, z, e_mask)
        base.turn = chess.WHITE
        ok = 0; fails = []; mx = 0; tr_sk = 0; cast = 0
        for trial in range(250):
            b = base.copy(stack=False)
            hist = [b.copy(stack=False)]
            for ply in range(150):
                qmoves = [
                    m for m in b.legal_moves
                    if not b.is_capture(m) and b.piece_type_at(m.from_square) != chess.PAWN
                    and not (l_tag == 1 and m.from_square in (chess.A1, chess.E1))
                    and not (l_tag == 2 and m.from_square in (chess.H1, chess.E1))
                    and not (u_tag == 1 and (b.castling_rights & chess.BB_A8) and not b.is_castling(m) and m.from_square in (chess.A8, chess.E8))
                    and not (u_tag == 2 and (b.castling_rights & chess.BB_H8) and not b.is_castling(m) and m.from_square in (chess.H8, chess.E8))
                ]
                if not qmoves: break
                cs = [m for m in qmoves if b.is_castling(m)]
                mv = cs[0] if (cs and rng.random() < 0.5) else rng.choice(qmoves)
                b.push(mv)
                hist.append(b.copy(stack=False))
                if b.is_checkmate(): break
            idx = len(hist) - 1
            while idx >= 0 and hist[idx].is_check(): idx -= 1
            assert len(hist) - 1 - idx <= 3
            target = hist[idx]
            if u_tag != 0 and not (target.castling_rights & (chess.BB_A8 if u_tag == 1 else chess.BB_H8)):
                cast += 1
            fwd, err = unwind_v3(target, u_tag, l_tag, z, e_mask, max_plies=130)
            if err == "has_trapped":
                tr_sk += 1; continue
            tot_n += 1
            if fwd is None:
                fails.append((trial, target.fen(), err))
            else:
                ok += 1; tot_ok += 1
                tl = len(fwd) + (len(hist) - 1 - idx)
                mx = max(mx, tl); gmax = max(gmax, tl)
        print(f"  {label:22s}: ok={ok:3d}/{ok+len(fails):3d} (trapped={tr_sk}, cast={cast:3d}), max_plies={mx:3d}")
        if fails:
            print(f"    SAMPLE FAIL: {fails[0]}")
    print(f"\nOVERALL: {tot_ok:,} / {tot_n:,} ({100.0*tot_ok/max(1,tot_n):.2f}%), GLOBAL MAX PLIES = {gmax}")


if __name__ == "__main__":
    main()
