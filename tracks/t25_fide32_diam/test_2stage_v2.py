#!/usr/bin/env python3
"""
CLEAN 2-STAGE UNIVERSAL UNWINDER v2 ("Total Corridor Flush + Inside-Out Refill"):
  Stage 1: Park LOWER (White) 100% HOME (Ra1, Rh1, WN1, WN2 -> a1, h1, b1, g1):
           - Allows already-home White pieces to make a reversible 1-move wait if the other WN is temporarily check-blocked!
           - Black assists: unpins h4-e1, evacuates Lower corners, lifts Ku to ranks 4-8, clears WN's path & check-ring.
  Stage 2A: LOWER IS HOME (reversible wait shuttle on ranks 1-3)!
            FLUSH the entire Upper back-rank corridor (ranks 7-8, except confined corner rooks & already-locked prefix!)
            into the open arena (ranks 4-6), evacuating pieces closest to the doorway first + recursive unblocking!
  Stage 2B: MONOTONE INSIDE-OUT REFILL into the 100% EMPTY back-rank corridor:
            - Park sliders/king in exact deepest-first order
            - Park confined corner rooks
            - Park BN1, BN2 -> b8, g8 LAST (jumping over all home sliders/king!)
  Stage 3: If Lower's wait shuttle is out on the ply Upper finishes, return it in 1 ply!
"""
import random
from collections import Counter, deque
import chess
from explore_32_boundaries import DESTS, make_base_board
from audit_4720_graphs import get_fixed_squares

assert __debug__


def get_hub_info(u_tag: int, l_tag: int, z: int, e_mask: int, start_b: chess.Board):
    base = make_base_board(u_tag, l_tag, z, e_mask)
    assert base is not None
    fixed, mob = get_fixed_squares(u_tag, l_tag, z, e_mask, base)
    open_sqs = set(range(64)) - fixed
    wn_allowed = set(open_sqs) - ({chess.D6, chess.F6, chess.E8} if not mob["ke8"] else set())
    bn_allowed = set(open_sqs) - {chess.D3, chess.F3, chess.E1}

    def singletons(allowed):
        vis = set()
        comps = []
        for sq in allowed:
            if sq not in vis:
                c = set()
                q = deque([sq])
                vis.add(sq)
                while q:
                    u = q.popleft()
                    c.add(u)
                    for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                        if v in allowed and v not in vis:
                            vis.add(v)
                            q.append(v)
                comps.append(c)
        comps.sort(key=len, reverse=True)
        return set().union(*comps[1:]) if len(comps) > 1 else set()

    wn_trap_sqs = singletons(wn_allowed)
    bn_trap_sqs = singletons(bn_allowed)
    trapped_wn = {sq for sq in start_b.pieces(chess.KNIGHT, chess.WHITE) if sq in wn_trap_sqs}
    trapped_bn = {sq for sq in start_b.pieces(chess.KNIGHT, chess.BLACK) if sq in bn_trap_sqs}
    return base, fixed, mob, trapped_wn, trapped_bn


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


def single_piece_bfs(b: chess.Board, from_sq: int, goal_sqs: set[int], color: bool, avoid: set[int] = frozenset(), ignore_pieces: set[int] = frozenset()):
    if from_sq in goal_sqs:
        return []
    pc = b.piece_at(from_sq)
    assert pc is not None and pc.color == color
    work = b.copy(stack=False)
    for sq in ignore_pieces:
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


def recursive_unblock(b: chess.Board, sq_to_vacate: int, color: bool, avoid_sqs: set[int], locked: set[int], depth=0):
    """
    1-player recursive unblocker for color:
    Try to move the piece on sq_to_vacate off avoid_sqs (or anywhere legal).
    If it has ZERO safe quiet moves because all its geometric neighbors are occupied by same-color unlocked pieces,
    recursively vacate one of its neighbors first!
    """
    if depth > 4 or b.color_at(sq_to_vacate) != color or sq_to_vacate in locked:
        return None
    mvs = [m for m in safe_quiet_moves(b, locked) if m.from_square == sq_to_vacate]
    if mvs:
        good = [m for m in mvs if m.to_square not in avoid_sqs]
        if good:
            good.sort(key=lambda m: (abs(chess.square_rank(m.to_square) - 3.5), abs(chess.square_file(m.to_square) - 3.5)))
            return good[0]
        # Prefer moving closer to open central arena (ranks 4-5)
        mvs.sort(key=lambda m: (abs(chess.square_rank(m.to_square) - 3.5), abs(chess.square_file(m.to_square) - 3.5)))
        return mvs[0]
    # Piece on sq_to_vacate is boxed in! Find same-color unlocked pieces adjacent to it in its move graph!
    pc = b.piece_at(sq_to_vacate)
    pt = pc.piece_type
    if pt == chess.KNIGHT:
        nbs = list(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq_to_vacate]))
    elif pt == chess.KING:
        nbs = list(chess.scan_forward(chess.BB_KING_ATTACKS[sq_to_vacate]))
    else:
        # Adjacent squares in slider rays
        nbs = list(chess.scan_forward(chess.BB_KING_ATTACKS[sq_to_vacate]))
    for nb in nbs:
        if b.color_at(nb) == color and nb not in locked and nb not in avoid_sqs:
            m = recursive_unblock(b, nb, color, avoid_sqs | {sq_to_vacate, nb}, locked, depth + 1)
            if m:
                return m
    for nb in nbs:
        if b.color_at(nb) == color and nb not in locked:
            m = recursive_unblock(b, nb, color, avoid_sqs | {sq_to_vacate}, locked, depth + 1)
            if m:
                return m
    return None


def unwind_2stage_v2(start_b: chess.Board, u_tag: int, l_tag: int, z: int, e_mask: int, max_plies=130):
    base, fixed, mob, trapped_wn, trapped_bn = get_hub_info(u_tag, l_tag, z, e_mask, start_b)
    if trapped_wn or trapped_bn:
        return None, f"has_trapped({trapped_wn},{trapped_bn})"

    b = start_b.copy(stack=False)
    assert not b.is_check()
    b.turn = not start_b.turn
    rev_moves = []

    perm_locked = set()
    if l_tag == 1:
        perm_locked.add(chess.A1)
    elif l_tag == 2:
        perm_locked.add(chess.H1)
    if u_tag == 1 and (start_b.castling_rights & chess.BB_A8):
        perm_locked.add(chess.A8)
        perm_locked.add(chess.E8)
    elif u_tag == 2 and (start_b.castling_rights & chess.BB_H8):
        perm_locked.add(chess.H8)
        perm_locked.add(chess.E8)

    # Exact inside-out Stage 2B Upper parking order by z:
    if z in (chess.F6, chess.F5):
        upper_order = [(chess.QUEEN, chess.D8), (chess.KING, chess.E8), (chess.ROOK, chess.A8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.F7}
    elif z in (chess.E6, chess.E5):
        upper_order = [(chess.QUEEN, chess.D8), (chess.ROOK, chess.H8), (chess.BISHOP, chess.F8), (chess.KING, chess.E8), (chess.ROOK, chess.A8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.F8, chess.G8, chess.H8, chess.E7, chess.H7}
    elif z in (chess.D6, chess.D5):
        upper_order = [(chess.KING, chess.E8), (chess.ROOK, chess.A8), (chess.BISHOP, chess.C8), (chess.QUEEN, chess.D8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.A8, chess.B8, chess.C8, chess.D8, chess.E8, chess.D7, chess.A7}
    elif z in (chess.G6, chess.G5):
        upper_order = [(chess.QUEEN, chess.D8), (chess.KING, chess.E8), (chess.ROOK, chess.H8), (chess.BISHOP, chess.F8), (chess.ROOK, chess.A8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.E8, chess.F8, chess.G8, chess.H8, chess.G7, chess.F7, chess.H7}
    elif z in (chess.B6, chess.B5):
        upper_order = [(chess.ROOK, chess.A8), (chess.BISHOP, chess.C8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.A8, chess.B8, chess.C8, chess.B7, chess.A7}
    elif z in (chess.C6, chess.C5):
        upper_order = [(chess.QUEEN, chess.D8), (chess.ROOK, chess.A8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.D8, chess.C7}
    elif z == chess.A5:
        upper_order = [(chess.ROOK, chess.A8), (chess.ROOK, chess.H8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.A8, chess.B8, chess.A7, chess.A6}
    else:  # h5
        upper_order = [(chess.ROOK, chess.H8), (chess.ROOK, chess.A8), (chess.KNIGHT, chess.B8), (chess.KNIGHT, chess.G8)]
        corridor_sqs = {chess.H8, chess.G8, chess.H7, chess.H6}

    # Remove fixed squares from corridor_sqs
    corridor_sqs = corridor_sqs - fixed - perm_locked
    # Wait: if Ra8 is confined to {a8,b8,a7} (e.g. f6, c6, h5), don't try to flush Ra8 into ranks 4-6!
    # Only flush pieces that CAN reach ranks 4-6 (or are blocking the corridor of a slider/king!).
    slider_goals = [(pt, sq) for pt, sq in upper_order if pt != chess.KNIGHT and sq not in fixed and sq not in perm_locked]

    def is_lower_home(bd: chess.Board):
        return (
            bd.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE)
            and bd.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE)
            and bd.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE)
            and bd.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE)
        )

    def is_upper_home(bd: chess.Board):
        return all(bd.piece_at(sq) == chess.Piece(pt, chess.BLACK) for pt, sq in upper_order)

    def find_piece_for_goal(bd: chess.Board, pt: int, goal_sq: int, color: bool, locked: set[int]):
        if bd.piece_at(goal_sq) == chess.Piece(pt, color):
            return None, []
        cands = [sq for sq in bd.pieces(pt, color) if sq not in locked]
        best = None
        for sq in cands:
            p = single_piece_bfs(bd, sq, {goal_sq}, color, avoid=locked)
            if p is not None and (best is None or len(p) < len(best[1])):
                best = (sq, p)
        if best is not None:
            return best
        unlocked_all = {s for s in range(64) if bd.piece_at(s) and s not in locked and bd.piece_type_at(s) != chess.PAWN and s not in fixed}
        for sq in cands:
            p = single_piece_bfs(bd, sq, {goal_sq}, color, avoid=locked, ignore_pieces=unlocked_all)
            if p is not None and (best is None or len(p) < len(best[1])):
                best = (sq, p)
        return best if best is not None else (cands[0], None)

    def pick_safe_wait(bd: chess.Board, locked: set[int], avoid_to: set[int] = frozenset()):
        mvs = safe_quiet_moves(bd, locked)
        if not mvs:
            # Fallback: relax non-permanent locks (e.g. let already-home Nb1 step out 1 ply if other WN is check-blocked!)
            mvs = safe_quiet_moves(bd, perm_locked)
        assert mvs, f"No safe quiet move in {bd.fen()} perm_locked={perm_locked}"
        def sc(m):
            s = 0
            if m.from_square in locked:
                s += 500
            if m.to_square in avoid_to:
                s += 100
            if bd.piece_type_at(m.from_square) == chess.KING:
                s += 30
            return s
        mvs.sort(key=sc)
        return mvs[0]

    lower_latched = False
    lower_wait_out = None
    corridor_flushed = False
    stage1_w_need_clear = set()

    for step in range(max_plies):
        if b.board_fen() == base.board_fen():
            break
        if not lower_latched and is_lower_home(b):
            lower_latched = True
            lower_wait_out = None
        if lower_latched and is_upper_home(b) and lower_wait_out is None:
            assert b.board_fen() == base.board_fen(), f"Mismatch: {b.board_fen()} vs {base.board_fen()}"
            break

        col = b.turn
        chosen = None

        if not lower_latched:
            # ================= STAGE 1: PARK LOWER (WHITE) 100% HOME =================
            w_locked = set(perm_locked)
            if b.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE):
                w_locked.add(chess.A1)
            if b.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE):
                w_locked.add(chess.H1)
            if chess.A1 in w_locked and b.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE):
                w_locked.add(chess.B1)
            if chess.H1 in w_locked and b.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE):
                w_locked.add(chess.G1)

            w_goal = None; w_pt = None
            if chess.A1 not in w_locked:
                w_pt, w_goal = chess.ROOK, chess.A1
            elif chess.H1 not in w_locked:
                w_pt, w_goal = chess.ROOK, chess.H1
            elif chess.B1 not in w_locked:
                w_pt, w_goal = chess.KNIGHT, chess.B1
            elif chess.G1 not in w_locked:
                w_pt, w_goal = chess.KNIGHT, chess.G1

            if col == chess.WHITE:
                # 1. If Black knight is boxed in Lower corner {a1,b1,g1,h1} by White, clear its exit
                for csq, exits in [(chess.A1, (chess.B3,)), (chess.H1, (chess.G3,)), (chess.G1, (chess.H3, chess.F3)), (chess.B1, (chess.A3, chess.C3))]:
                    if b.piece_at(csq) == chess.Piece(chess.KNIGHT, chess.BLACK):
                        if all(b.color_at(ex) == chess.WHITE or ex in fixed for ex in exits):
                            for ex in exits:
                                if b.color_at(ex) == chess.WHITE and ex not in perm_locked:
                                    chosen = recursive_unblock(b, ex, chess.WHITE, set(exits) | {chess.A1, chess.B1, chess.G1, chess.H1}, perm_locked)
                                    if chosen:
                                        break
                        if chosen:
                            break
                # 2. If White piece blocks a1 or h1, vacate it!
                if chosen is None and w_pt == chess.ROOK and b.color_at(w_goal) == chess.WHITE:
                    chosen = recursive_unblock(b, w_goal, chess.WHITE, {chess.A1, chess.B1, chess.G1, chess.H1}, w_locked)
                # 3. Route (w_pt, w_goal)!
                if chosen is None and w_goal is not None:
                    src, path = find_piece_for_goal(b, w_pt, w_goal, chess.WHITE, w_locked)
                    if path and path[0] in safe_quiet_moves(b, w_locked):
                        chosen = path[0]
                        stage1_w_need_clear = set(m.to_square for m in path[1:])
                    elif path:
                        nxt_sq = path[0].to_square
                        stage1_w_need_clear = {m.to_square for m in path}
                        if b.color_at(nxt_sq) == chess.WHITE and nxt_sq not in w_locked:
                            chosen = recursive_unblock(b, nxt_sq, chess.WHITE, stage1_w_need_clear, w_locked)
                if chosen is None:
                    chosen = pick_safe_wait(b, w_locked, avoid_to=stage1_w_need_clear | {chess.A1, chess.H1})
            else:
                # BLACK assists White in Stage 1!
                ku = b.king(chess.BLACK)
                # 0. Unpin h4-e1 if f2->f3
                if e_mask & 32:
                    for psq in (chess.F2, chess.G3, chess.H4):
                        pc = b.piece_at(psq)
                        if pc and pc.color == chess.BLACK and pc.piece_type in (chess.QUEEN, chess.BISHOP):
                            chosen = recursive_unblock(b, psq, chess.BLACK, {chess.F2, chess.G3, chess.H4, chess.A1, chess.B1, chess.G1, chess.H1}, perm_locked)
                            if chosen:
                                break
                # 1. Evacuate Black pieces from Lower home zone {a1,b1,a2,g1,h1,h2}
                if chosen is None:
                    for hsq in (chess.A1, chess.H1, chess.B1, chess.G1, chess.A2, chess.H2):
                        if b.color_at(hsq) == chess.BLACK:
                            chosen = recursive_unblock(b, hsq, chess.BLACK, {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2}, perm_locked)
                            if chosen:
                                break
                # 2. Lift Ku off ranks 1..3 up toward ranks 4..6!
                if chosen is None and ku not in perm_locked and chess.square_rank(ku) <= 2:
                    kmvs = [m for m in safe_quiet_moves(b, perm_locked) if m.from_square == ku]
                    kmvs.sort(key=lambda m: -chess.square_rank(m.to_square))
                    if kmvs and chess.square_rank(kmvs[0].to_square) > chess.square_rank(ku):
                        chosen = kmvs[0]
                # 3. Clear Black blockers and Ku check-ring from White's target path!
                if chosen is None and w_goal is not None:
                    w_cands = [sq for sq in b.pieces(w_pt, chess.WHITE) if sq not in w_locked]
                    best_path = None
                    for sq in w_cands:
                        if w_pt == chess.ROOK:
                            tmp = b.copy(stack=False)
                            for s2 in range(64):
                                if s2 != sq and s2 not in w_locked and s2 not in fixed and tmp.piece_type_at(s2) != chess.KING:
                                    tmp.remove_piece_at(s2)
                            p = single_piece_bfs(tmp, sq, {w_goal}, chess.WHITE, avoid=w_locked)
                        else:
                            forb = set(fixed) | w_locked
                            if ku in perm_locked or not mob["ke8"]:
                                forb |= {chess.D6, chess.F6, chess.E8}
                            q = deque([(sq, [])]); sn = {sq}; p = None
                            while q:
                                u, pt_l = q.popleft()
                                if u == w_goal:
                                    p = pt_l; break
                                for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                                    if v not in forb and v not in sn:
                                        sn.add(v); q.append((v, pt_l + [chess.Move(u, v)]))
                        if p is not None and (best_path is None or len(p) < len(best_path)):
                            best_path = p
                    if best_path:
                        path_sqs = [m.to_square for m in best_path]
                        # First check if Ku check-blocks path_sqs[0] (or path_sqs[1])!
                        if w_pt == chess.KNIGHT and ku not in perm_locked:
                            d0 = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[path_sqs[0]]))
                            if ku in d0:
                                kmvs = [m for m in safe_quiet_moves(b, perm_locked) if m.from_square == ku and m.to_square not in d0]
                                if kmvs:
                                    kmvs.sort(key=lambda m: -chess.square_rank(m.to_square))
                                    chosen = kmvs[0]
                                else:
                                    for nb in chess.scan_forward(chess.BB_KING_ATTACKS[ku]):
                                        if b.color_at(nb) == chess.BLACK and nb not in perm_locked:
                                            chosen = recursive_unblock(b, nb, chess.BLACK, {nb} | set(path_sqs), perm_locked)
                                            if chosen:
                                                break
                        if chosen is None:
                            for psq in path_sqs:
                                if b.color_at(psq) == chess.BLACK and psq not in perm_locked:
                                    chosen = recursive_unblock(b, psq, chess.BLACK, set(path_sqs) | {chess.A1, chess.B1, chess.G1, chess.H1}, perm_locked)
                                    if chosen:
                                        break
                        if chosen is None and w_pt == chess.KNIGHT and ku not in perm_locked:
                            danger = set()
                            for psq in path_sqs[:2]:
                                danger |= set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[psq]))
                            if ku in danger:
                                kmvs = [m for m in safe_quiet_moves(b, perm_locked) if m.from_square == ku and m.to_square not in danger]
                                if kmvs:
                                    kmvs.sort(key=lambda m: -chess.square_rank(m.to_square))
                                    chosen = kmvs[0]
                if chosen is None:
                    chosen = pick_safe_wait(b, perm_locked, avoid_to=stage1_w_need_clear | {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2})
        else:
            # ================= STAGE 2: LOWER IS HOME! PURE 1-PLAYER UPPER PARKING =================
            if col == chess.WHITE:
                if lower_wait_out is not None:
                    ret = chess.Move(lower_wait_out[1], lower_wait_out[0])
                    if ret in safe_quiet_moves(b, set()):
                        chosen = ret
                        lower_wait_out = None
                if chosen is None:
                    cands = []
                    if l_tag != 1 and (e_mask & 8):
                        cands.append(chess.Move(chess.A1, chess.A2))
                    if l_tag != 2 and (e_mask & 16):
                        cands.append(chess.Move(chess.H1, chess.H2))
                    cands.extend([
                        chess.Move(chess.B1, chess.A3),
                        chess.Move(chess.G1, chess.H3),
                        chess.Move(chess.B1, chess.C3),
                        chess.Move(chess.G1, chess.F3),
                    ])
                    legal_sq = set(safe_quiet_moves(b, perm_locked))
                    for m in cands:
                        if m in legal_sq:
                            chosen = m
                            lower_wait_out = (m.from_square, m.to_square)
                            break
                if chosen is None:
                    chosen = pick_safe_wait(b, perm_locked)
                    lower_wait_out = (chosen.from_square, chosen.to_square)
            else:
                # BLACK's turn in Stage 2:
                # First compute maximal locked prefix of upper_order!
                b_locked = set(perm_locked)
                next_goal = None
                for pt, gsq in upper_order:
                    if b.piece_at(gsq) == chess.Piece(pt, chess.BLACK):
                        b_locked.add(gsq)
                    else:
                        next_goal = (pt, gsq)
                        break

                if next_goal is not None:
                    pt, gsq = next_goal
                    # STAGE 2A: If next_goal is a NON-KNIGHT slider/king, FIRST check if ANY unlocked Black piece
                    # sits inside corridor_sqs (and is NOT locked, and CAN reach ranks 3..6 — i.e., skip confined corner rooks!).
                    # Flush them out into ranks 4..5 so the back-rank corridor is 100% EMPTY!
                    if pt != chess.KNIGHT:
                        # Which pieces in corridor_sqs must be flushed?
                        # Note: if `gsq` is a confined corner rook (Ra8 on f6/c6/h5 or Rh8 on f6/c6/b6/a5), it stays in corner!
                        # Only flush corridor_sqs when parking a piece whose target is IN corridor_sqs!
                        if gsq in corridor_sqs:
                            # Find unlocked Black pieces currently in corridor_sqs (other than `pt` if `pt` already has clear path home!)
                            in_corr = []
                            for sq in corridor_sqs:
                                if b.color_at(sq) == chess.BLACK and sq not in b_locked:
                                    # Don't flush a rook confined to corner if it can't exit corridor (e.g. Ra8 on d6 when d6 doesn't open rank 6)
                                    # Actually check if this piece CAN reach ranks 4-6 (or if it's our target piece!)
                                    in_corr.append(sq)
                            # Check if target piece (pt) ALREADY has an unobstructed path to gsq AND no other piece sits in corridor_sqs behind it?
                            # Simpler & 100% provable: if ANY unlocked piece OTHER than our target piece (or even our target piece if it's blocking another piece? No, other than target piece if target has direct path!) sits in corridor_sqs:
                            src_direct, p_direct = find_piece_for_goal(b, pt, gsq, chess.BLACK, b_locked)
                            direct_ok = (p_direct is not None and len(p_direct) > 0 and p_direct[0] in safe_quiet_moves(b, b_locked))
                            # Check if direct path is COMPLETELY clear of OTHER Black pieces all the way to gsq!
                            if direct_ok:
                                full_clear = True
                                tmp_b = b.copy(stack=False)
                                for m in p_direct:
                                    if not (tmp_b.is_legal(m) and not tmp_b.is_capture(m)):
                                        full_clear = False; break
                                    tmp_b.push(m)
                                    if tmp_b.is_check():
                                        full_clear = False; break
                                    tmp_b.turn = chess.BLACK
                                if full_clear:
                                    chosen = p_direct[0]

                            if chosen is None:
                                # Flush unlocked Black pieces out of corridor_sqs into ranks 4..6!
                                # Sort by rank ascending (evacuate doorway rank 7 FIRST, then rank 8!)
                                # Wait: if a piece on rank 7 (like `Bf` on `e7`) is blocking `Kf8`, evacuating rank 7 FIRST immediately opens the doorway!
                                evac_cands = sorted(in_corr, key=lambda s: (chess.square_rank(s), abs(chess.square_file(s) - chess.square_file(z))))
                                arena_goals = {sq for sq in range(24, 48) if not b.piece_at(sq) and sq not in corridor_sqs}
                                for sq in evac_cands:
                                    # Skip if this is our target piece AND no other piece is in corridor_sqs
                                    if len(evac_cands) == 1 and sq == src_direct:
                                        continue
                                    ep = single_piece_bfs(b, sq, arena_goals, chess.BLACK, avoid=b_locked)
                                    if ep:
                                        chosen = ep[0]
                                        break
                                # If every piece in corridor_sqs was blocked by a piece just outside the doorway (on rank 6, e.g. e6/g6/d6!),
                                # clear the rank-6 blocker!
                                if chosen is None and evac_cands:
                                    # Find piece outside corridor blocking evac_cands[0]'s ideal path to arena!
                                    unlocked_all = {s for s in range(64) if b.color_at(s) == chess.BLACK and s not in b_locked}
                                    for sq in evac_cands:
                                        ep_ig = single_piece_bfs(b, sq, arena_goals, chess.BLACK, avoid=b_locked, ignore_pieces=unlocked_all)
                                        if ep_ig:
                                            for m in ep_ig:
                                                blk = m.to_square
                                                if b.color_at(blk) == chess.BLACK and blk != sq and blk not in b_locked:
                                                    chosen = recursive_unblock(b, blk, chess.BLACK, {m2.to_square for m2 in ep_ig} | corridor_sqs | b_locked, b_locked)
                                                    if chosen:
                                                        break
                                            if chosen:
                                                break
                        # If corridor is clear (or gsq is a corner rook outside corridor_sqs), route (pt, gsq) directly!
                        if chosen is None:
                            src, path = find_piece_for_goal(b, pt, gsq, chess.BLACK, b_locked)
                            if path and path[0] in safe_quiet_moves(b, b_locked):
                                chosen = path[0]
                            elif path:
                                path_sqs = set()
                                for m in path:
                                    path_sqs.add(m.to_square)
                                    if pt in (chess.QUEEN, chess.ROOK, chess.BISHOP):
                                        path_sqs |= set(chess.scan_forward(chess.between(m.from_square, m.to_square)))
                                for blk in path_sqs:
                                    if b.color_at(blk) == chess.BLACK and blk != src and blk not in b_locked:
                                        chosen = recursive_unblock(b, blk, chess.BLACK, path_sqs | b_locked, b_locked)
                                        if chosen:
                                            break
                    else:
                        # KNIGHT target in Stage 2B (ALL sliders/king/rooks are ALREADY HOME and LOCKED!)
                        src, path = find_piece_for_goal(b, pt, gsq, chess.BLACK, b_locked)
                        if path and path[0] in safe_quiet_moves(b, b_locked):
                            chosen = path[0]
                        elif path:
                            for m in path:
                                blk = m.to_square
                                if b.color_at(blk) == chess.BLACK and blk != src and blk not in b_locked:
                                    chosen = recursive_unblock(b, blk, chess.BLACK, {m2.to_square for m2 in path} | b_locked, b_locked)
                                    if chosen:
                                        break
                if chosen is None:
                    chosen = pick_safe_wait(b, b_locked)

        assert chosen in safe_quiet_moves(b, set()), f"Illegal chosen {chosen} in {b.fen()}"
        b.push(chosen)
        rev_moves.append(chosen)

    if b.board_fen() != base.board_fen():
        return None, f"timeout(lower_home={is_lower_home(b)}, upper_home={is_upper_home(b)}, end={b.board_fen()})"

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


def run_stress_test():
    rng = random.Random(2026)
    print("=" * 78)
    print("STRESS TEST v2 (TOTAL CORRIDOR FLUSH + INSIDE-OUT REFILL) — ALL 16 FAMILIES")
    print("=" * 78)
    test_cases = [
        (0, 0, chess.F6, 0, "f6 (pure)"),
        (0, 2, chess.F6, 32, "f6 + f3 (pin possible!)"),
        (0, 0, chess.E6, 0, "e6 (K,Q,Bf,Rh)"),
        (0, 2, chess.E6, 32, "e6 + f3 (K,Q,Bf,Rh + pin!)"),
        (2, 0, chess.E6, 0, "e6 + O-O possible"),
        (0, 0, chess.D6, 0, "d6 (K,Q,Bc,Ra)"),
        (0, 1, chess.D6, 32, "d6 + f3 (pin!)"),
        (1, 0, chess.D6, 0, "d6 + O-O-O possible"),
        (0, 0, chess.E5, 0, "e5 (K,Q,Bf,Rh escapes!)"),
        (0, 0, chess.D5, 0, "d5 (K,Q,Bc,Ra escapes!)"),
        (2, 0, chess.G6, 4, "g6 + f6 + O-O (all unlock!)"),
        (0, 0, chess.B6, 0, "b6 (Bc,Ra)"),
        (0, 0, chess.C6, 0, "c6 (Q)"),
        (0, 0, chess.G6, 0, "g6 (Bf,Rh)"),
        (0, 0, chess.A5, 0, "a5 (Ra escapes)"),
        (0, 0, chess.H5, 0, "h5 (Rh escapes)"),
    ]

    total_ok = 0; total_tested = 0; global_max = 0
    for u_tag, l_tag, z, e_mask, label in test_cases:
        base = make_base_board(u_tag, l_tag, z, e_mask)
        base.turn = chess.WHITE
        ok = 0; fails = []; max_len = 0; skipped_trapped = 0; castled_cnt = 0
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
                if not qmoves:
                    break
                castles = [m for m in qmoves if b.is_castling(m)]
                mv = castles[0] if (castles and rng.random() < 0.5) else rng.choice(qmoves)
                b.push(mv)
                hist.append(b.copy(stack=False))
                if b.is_checkmate():
                    break
            idx = len(hist) - 1
            while idx >= 0 and hist[idx].is_check():
                idx -= 1
            assert len(hist) - 1 - idx <= 3
            target = hist[idx]
            if u_tag != 0 and not (target.castling_rights & (chess.BB_A8 if u_tag == 1 else chess.BB_H8)):
                castled_cnt += 1
            fwd, err = unwind_2stage_v2(target, u_tag, l_tag, z, e_mask, max_plies=130)
            if err and err.startswith("has_trapped"):
                skipped_trapped += 1
                continue
            total_tested += 1
            if fwd is None:
                fails.append((trial, target.fen(), err))
            else:
                ok += 1; total_ok += 1
                tot_l = len(fwd) + (len(hist) - 1 - idx)
                max_len = max(max_len, tot_l)
                global_max = max(global_max, tot_l)
        print(f"  {label:28s}: ok={ok:3d}/{ok+len(fails):3d} (trapped={skipped_trapped}, castled={castled_cnt:3d}), max_plies={max_len:3d}")
        if fails:
            print(f"    SAMPLE FAIL: {fails[0]}")
    print(f"\nOVERALL: {total_ok} / {total_tested} ({100.0*total_ok/max(1,total_tested):.2f}%), GLOBAL MAX PLIES = {global_max}")


if __name__ == "__main__":
    run_stress_test()
