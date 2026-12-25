#!/usr/bin/env python3
"""
Clean 2-Stage Universal Unwinder Prototype (Testing ALL 14 boundary destinations
+ adversarial packed traps + castled states + f2->f3 pins!):

Architecture (Upper = Black made boundary move z; Lower = White has ONLY 2N + 2 corner R):
  Stage 1: Park LOWER (White) 100% HOME:
           - Unpin any WN on f2/g3 (Black moves Q/Bf8 off h4-e1 diagonal)
           - Evacuate Lower corners {a1, b1, a2, g1, h1, h2} of non-trapped Black pieces
           - Move mobile Ku off ranks 1..3 up to ranks 4..8 (so Nb1/Ng1 never check Ku!)
           - Slide Ra1->a1, Rh1->h1, and route WN1, WN2 -> {b1, g1} (closest first!)
             while Black steps any blocker/check-blocker off WN's path!
  Stage 2: LOWER IS 100% HOME! Lower ONLY executes a non-interfering wait shuttle
           (Ra1<->a2, Rh1<->h2, Nb1<->a3, Nb1<->c3, Ng1<->h3, Ng1<->f3) avoiding Ku!
           Upper executes a PURE 1-PLAYER inside-out parking sequence:
           - Park sliders/king from deepest dead-end outward (e.g. e6: Q->d8, Rh->h8, Bf->f8, K->e8, Ra->a8)
           - Park BN1, BN2 -> {b8, g8} LAST (jumping over all home sliders/king!)
  Stage 3: If Lower's wait shuttle is out on the ply Upper finishes, return it in 1 ply!

We verify EVERY single generated path forward from s_hub to start_b in python-chess 2.0.0!
"""
import random
from collections import Counter, deque
import chess
from explore_32_boundaries import DESTS, make_base_board
from audit_4720_graphs import get_fixed_squares

assert __debug__


def get_hub_targets(u_tag: int, l_tag: int, z: int, e_mask: int, start_b: chess.Board):
    """
    Determine trapped knights (which stay fixed!) and exact canonical hub targets
    for all non-trapped pieces.
    Note: for this stress test we first test the C_trap = empty (standard home) case
    AND also handle trapped corners!
    """
    base = make_base_board(u_tag, l_tag, z, e_mask)
    assert base is not None
    fixed, mob = get_fixed_squares(u_tag, l_tag, z, e_mask, base)

    # Identify trapped squares for WN and BN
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
    """Shortest path for piece at from_sq to any square in goal_sqs, treating squares in ignore_pieces as empty."""
    if from_sq in goal_sqs:
        return []
    pc = b.piece_at(from_sq)
    assert pc is not None and pc.color == color
    # Build working board with ignore_pieces removed (except kings!)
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


def unwind_2stage(start_b: chess.Board, u_tag: int, l_tag: int, z: int, e_mask: int, max_plies=130):
    """
    Attempt 2-stage unwind from check-free start_b back to base (all home, C_trap=empty for now).
    Returns (fwd_moves, error_reason).
    """
    base, fixed, mob, trapped_wn, trapped_bn = get_hub_targets(u_tag, l_tag, z, e_mask, start_b)
    if trapped_wn or trapped_bn:
        return None, f"has_trapped({trapped_wn},{trapped_bn})"

    b = start_b.copy(stack=False)
    assert not b.is_check()
    # We unwind backward in reversed-turn mode:
    b.turn = not start_b.turn
    rev_moves = []

    # Permanently locked squares (reserved rooks/king never move if u_tag/l_tag requires them!)
    # Wait: if Upper already castled during Q, u_tag in start_b may have lost its right!
    # Check which castling rights start_b ACTUALLY still has:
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

    # Inside-out Stage 2 Upper parking order by z!
    # Each entry: (piece_type, target_sq)
    # Note: Knights ALWAYS go last!
    if z in (chess.F6, chess.F5):
        upper_order = [
            (chess.QUEEN, chess.D8),
            (chess.KING, chess.E8),
            (chess.ROOK, chess.A8),
            (chess.ROOK, chess.H8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]
    elif z in (chess.E6, chess.E5):
        upper_order = [
            (chess.QUEEN, chess.D8),
            (chess.ROOK, chess.H8),
            (chess.BISHOP, chess.F8),
            (chess.KING, chess.E8),
            (chess.ROOK, chess.A8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]
    elif z in (chess.D6, chess.D5):
        upper_order = [
            (chess.KING, chess.E8),
            (chess.ROOK, chess.A8),
            (chess.BISHOP, chess.C8),
            (chess.QUEEN, chess.D8),
            (chess.ROOK, chess.H8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]
    elif z in (chess.G6, chess.G5):
        upper_order = [
            (chess.QUEEN, chess.D8),
            (chess.KING, chess.E8),
            (chess.ROOK, chess.H8),
            (chess.BISHOP, chess.F8),
            (chess.ROOK, chess.A8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]
    elif z in (chess.B6, chess.B5):
        upper_order = [
            (chess.ROOK, chess.A8),
            (chess.BISHOP, chess.C8),
            (chess.ROOK, chess.H8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]
    elif z in (chess.C6, chess.C5):
        upper_order = [
            (chess.QUEEN, chess.D8),
            (chess.ROOK, chess.A8),
            (chess.ROOK, chess.H8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]
    else:  # a5, h5
        upper_order = [
            (chess.ROOK, chess.A8),
            (chess.ROOK, chess.H8),
            (chess.KNIGHT, chess.B8),
            (chess.KNIGHT, chess.G8),
        ]

    # Filter upper_order to only pieces that are NOT fixed
    # (actually checking piece_at(target) == Piece(pt, BLACK) naturally skips already-home fixed pieces!)

    def is_lower_home(bd: chess.Board):
        return (
            bd.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE)
            and bd.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE)
            and bd.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE)
            and bd.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE)
        )

    def is_upper_home(bd: chess.Board):
        for pt, sq in upper_order:
            if bd.piece_at(sq) != chess.Piece(pt, chess.BLACK):
                return False
        return True

    def find_piece_for_goal(bd: chess.Board, pt: int, goal_sq: int, color: bool, locked: set[int]):
        """Pick closest unlocked piece of type pt and color to goal_sq."""
        if bd.piece_at(goal_sq) == chess.Piece(pt, color):
            return None, []
        cands = [sq for sq in bd.pieces(pt, color) if sq not in locked]
        # For rooks when both are unlocked (only if one escaped!), pick one closest (or specific wing rook if in corner)
        best = None
        for sq in cands:
            p = single_piece_bfs(bd, sq, {goal_sq}, color, avoid=locked)
            if p is not None and (best is None or len(p) < len(best[1])):
                best = (sq, p)
        if best is not None:
            return best
        # If blocked by other pieces, find shortest path ignoring all non-locked pieces!
        unlocked_all = {s for s in range(64) if bd.piece_at(s) and s not in locked and bd.piece_type_at(s) != chess.PAWN and s not in fixed}
        for sq in cands:
            p = single_piece_bfs(bd, sq, {goal_sq}, color, avoid=locked, ignore_pieces=unlocked_all)
            if p is not None and (best is None or len(p) < len(best[1])):
                best = (sq, p)
        return best if best is not None else (cands[0], None)

    def clear_square_move(bd: chess.Board, blk_sq: int, avoid_sqs: set[int], locked: set[int]):
        """Find a 1-step legal move for the piece on blk_sq off avoid_sqs (or any legal move off blk_sq)."""
        mvs = [m for m in safe_quiet_moves(bd, locked) if m.from_square == blk_sq]
        if not mvs:
            return None
        good = [m for m in mvs if m.to_square not in avoid_sqs]
        if good:
            # Prefer moving toward center / away from back rank
            good.sort(key=lambda m: (abs(chess.square_rank(m.to_square) - 4), abs(chess.square_file(m.to_square) - 3.5)))
            return good[0]
        return mvs[0]

    def pick_safe_wait(bd: chess.Board, locked: set[int], avoid_to: set[int] = frozenset(), avoid_from: set[int] = frozenset()):
        mvs = safe_quiet_moves(bd, locked)
        assert mvs, f"No safe quiet move in {bd.fen()} locked={locked}"
        def sc(m):
            s = 0
            if m.from_square in avoid_from:
                s += 200
            if m.to_square in avoid_to:
                s += 100
            if bd.piece_type_at(m.from_square) == chess.KING:
                s += 30
            return s
        mvs.sort(key=sc)
        return mvs[0]

    lower_latched = False
    lower_wait_out = None  # (from_sq, to_sq)
    # Track target path for White knight during Stage 1 so Black knows what to clear!
    stage1_w_need_clear = set()
    # Remember recently visited states to break any 2-cycle
    recent = Counter()

    PARK_ARENA = {sq for sq in range(24, 48) if sq not in fixed}  # ranks 4-6!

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
            # Determine locked Lower pieces already in place!
            w_locked = set(perm_locked)
            if b.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE):
                w_locked.add(chess.A1)
            if b.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE):
                w_locked.add(chess.H1)
            if chess.A1 in w_locked and b.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE):
                w_locked.add(chess.B1)
            if chess.H1 in w_locked and b.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE):
                w_locked.add(chess.G1)

            # Determine White's next goal!
            w_goal = None
            w_pt = None
            if chess.A1 not in w_locked:
                w_pt, w_goal = chess.ROOK, chess.A1
            elif chess.H1 not in w_locked:
                w_pt, w_goal = chess.ROOK, chess.H1
            elif chess.B1 not in w_locked:
                w_pt, w_goal = chess.KNIGHT, chess.B1
            elif chess.G1 not in w_locked:
                w_pt, w_goal = chess.KNIGHT, chess.G1

            if col == chess.WHITE:
                # 1. If a Black knight is trapped in Lower corner {a1,b1,g1,h1} whose sole exit is occupied by White, step White off it!
                for csq, exits in [(chess.A1, (chess.B3,)), (chess.H1, (chess.G3,)), (chess.G1, (chess.H3, chess.F3)), (chess.B1, (chess.A3, chess.C3))]:
                    if b.piece_at(csq) == chess.Piece(chess.KNIGHT, chess.BLACK):
                        if all(b.color_at(ex) == chess.WHITE or ex in fixed for ex in exits):
                            for ex in exits:
                                if b.color_at(ex) == chess.WHITE and ex not in w_locked:
                                    chosen = clear_square_move(b, ex, set(exits) | {chess.A1, chess.B1, chess.G1, chess.H1}, w_locked)
                                    if chosen:
                                        break
                        if chosen:
                            break
                # 2. If White piece blocks a1 or h1 (e.g. WN on a1 while Ra1 on b1/a2!), evacuate it!
                if chosen is None and w_pt == chess.ROOK and b.color_at(w_goal) == chess.WHITE:
                    chosen = clear_square_move(b, w_goal, {chess.A1, chess.B1, chess.G1, chess.H1}, w_locked)
                # 3. Try direct path for (w_pt, w_goal)!
                if chosen is None and w_goal is not None:
                    src, path = find_piece_for_goal(b, w_pt, w_goal, chess.WHITE, w_locked)
                    if path and b.is_legal(path[0]) and not b.is_capture(path[0]):
                        # Check path[0] is actually directly playable (not through ignored pieces!)
                        if path[0] in safe_quiet_moves(b, w_locked):
                            chosen = path[0]
                            stage1_w_need_clear = set(m.to_square for m in path[1:])
                        else:
                            # Record squares Black needs to clear (and if a White piece blocks path[0], move it!)
                            nxt_sq = path[0].to_square
                            stage1_w_need_clear = {m.to_square for m in path}
                            if b.color_at(nxt_sq) == chess.WHITE and nxt_sq not in w_locked:
                                chosen = clear_square_move(b, nxt_sq, stage1_w_need_clear, w_locked)
                # 4. If White's knight has NO unobstructed move because a White piece blocks its exits, move the other White piece!
                if chosen is None:
                    chosen = pick_safe_wait(b, w_locked, avoid_to=stage1_w_need_clear | {chess.A1, chess.H1})
            else:
                # BLACK's turn during Stage 1: ASSIST WHITE!!
                ku = b.king(chess.BLACK)
                # Priority 0: If f2->f3 and Black Q or Bf8 sits on {f2, g3, h4} (pinning White on h4-e1!), move it OFF!
                if e_mask & 32:
                    for psq in (chess.F2, chess.G3, chess.H4):
                        pc = b.piece_at(psq)
                        if pc and pc.color == chess.BLACK and pc.piece_type in (chess.QUEEN, chess.BISHOP):
                            chosen = clear_square_move(b, psq, {chess.F2, chess.G3, chess.H4, chess.A1, chess.B1, chess.G1, chess.H1}, perm_locked)
                            if chosen:
                                break
                # Priority 1: Evacuate any Black piece from Lower's home zone {a1, b1, a2, g1, h1, h2}!
                if chosen is None:
                    for hsq in (chess.A1, chess.H1, chess.B1, chess.G1, chess.A2, chess.H2):
                        if b.color_at(hsq) == chess.BLACK:
                            chosen = clear_square_move(b, hsq, {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2}, perm_locked)
                            if chosen:
                                break
                # Priority 2: If Ku is on ranks 1..4 (could be checked by b1/g1 or rank-3 approach!), step Ku UP toward rank 5/6!
                if chosen is None and ku not in perm_locked and chess.square_rank(ku) <= 3:
                    kmvs = [m for m in safe_quiet_moves(b, perm_locked) if m.from_square == ku]
                    kmvs.sort(key=lambda m: -chess.square_rank(m.to_square))
                    if kmvs and chess.square_rank(kmvs[0].to_square) > chess.square_rank(ku):
                        chosen = kmvs[0]
                # Priority 3: Compute White's ideal shortest path to w_goal (ignoring Black pieces & Ku checks),
                # and clear the FIRST Black blocker OR move Ku off its knight-attack ring!
                if chosen is None and w_goal is not None:
                    # Find White piece for w_goal ignoring all unlocked pieces
                    w_cands = [sq for sq in b.pieces(w_pt, chess.WHITE) if sq not in w_locked]
                    best_path = None
                    for sq in w_cands:
                        # Compute pure geometric knight/rook path on open_sqs - w_locked
                        if w_pt == chess.ROOK:
                            p = [chess.Move(sq, w_goal)] if w_goal in chess.scan_forward(chess.BB_RANK_ATTACKS[sq][0] | chess.BB_FILE_ATTACKS[sq][0]) else None
                            # Simpler: BFS on rook adjacency within open squares
                            tmp = b.copy(stack=False)
                            for s2 in range(64):
                                if s2 != sq and s2 not in w_locked and s2 not in fixed and tmp.piece_type_at(s2) != chess.KING:
                                    tmp.remove_piece_at(s2)
                            p = single_piece_bfs(tmp, sq, {w_goal}, chess.WHITE, avoid=w_locked)
                        else:
                            # Knight geometric BFS avoiding fixed, w_locked, and (d6,f6 if ku locked on e8!)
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
                        # Check if any Black piece sits on path_sqs!
                        for psq in path_sqs:
                            if b.color_at(psq) == chess.BLACK and psq not in perm_locked:
                                chosen = clear_square_move(b, psq, set(path_sqs) | {chess.A1, chess.B1, chess.G1, chess.H1}, perm_locked)
                                if chosen:
                                    break
                        # Check if Ku is a knight-jump from path_sqs[0] (or any path_sq) when w_pt == KNIGHT!
                        if chosen is None and w_pt == chess.KNIGHT and ku not in perm_locked:
                            danger = set()
                            for psq in path_sqs[:2]:
                                danger |= set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[psq]))
                            if ku in danger:
                                kmvs = [m for m in safe_quiet_moves(b, perm_locked) if m.from_square == ku and m.to_square not in danger]
                                if kmvs:
                                    kmvs.sort(key=lambda m: -chess.square_rank(m.to_square))
                                    chosen = kmvs[0]
                                else:
                                    # Clear a Black piece adjacent to Ku so Ku can step out of danger!
                                    for nb in chess.scan_forward(chess.BB_KING_ATTACKS[ku]):
                                        if b.color_at(nb) == chess.BLACK and nb not in perm_locked:
                                            chosen = clear_square_move(b, nb, {nb} | set(path_sqs), perm_locked)
                                            if chosen:
                                                break
                if chosen is None:
                    chosen = pick_safe_wait(b, perm_locked, avoid_to=stage1_w_need_clear | {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2})
        else:
            # ================= STAGE 2: LOWER IS HOME! PURE 1-PLAYER UPPER PARKING =================
            if col == chess.WHITE:
                # Return wait piece immediately if out!
                if lower_wait_out is not None:
                    ret = chess.Move(lower_wait_out[1], lower_wait_out[0])
                    if ret in safe_quiet_moves(b, set()):
                        chosen = ret
                        lower_wait_out = None
                if chosen is None:
                    # Pick a completely non-interfering Lower wait shuttle!
                    # Prefer Ra1->a2 / Rh1->h2 (zero rank 3-8 attacks!), then Nb1->a3/c3, Ng1->h3/f3!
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
                    # Fallback: any safe White move (tracks wait_out so it returns!)
                    chosen = pick_safe_wait(b, perm_locked)
                    lower_wait_out = (chosen.from_square, chosen.to_square)
            else:
                # BLACK's turn in Stage 2: Execute monotone inside-out Upper parking order!
                # Lock every prefix of upper_order that is ALREADY in place!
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
                    # CORRIDOR EVACUATION RULE:
                    # Before routing a back-rank slider/king (Q, K, B, R) into a rank-8 home square,
                    # evacuate ANY unlocked Black piece sitting inside the rank-7/8 corridor needed to reach gsq!
                    if pt != chess.KNIGHT:
                        # Compute the doorway/corridor squares on ranks 7-8 needed for gsq:
                        # Any unlocked Black piece on rank 7-8 (other than our target piece if it's already in corridor moving home!)
                        # that blocks the direct path from src to gsq must evacuate to ranks 4-6!
                        src, ideal_path = find_piece_for_goal(b, pt, gsq, chess.BLACK, b_locked)
                        if ideal_path and ideal_path[0] in safe_quiet_moves(b, b_locked):
                            # Check if ideal_path is actually unobstructed all the way? No, taking ideal_path[0] works
                            # unless gsq is occupied or we'd trap a corridor blocker!
                            # Better: check if ANY unlocked Black piece sits on ideal_path's squares (including rank 7-8 corridor)!
                            path_sqs = set()
                            for m in ideal_path:
                                path_sqs.add(m.to_square)
                                if pt in (chess.QUEEN, chess.ROOK, chess.BISHOP):
                                    path_sqs |= set(chess.scan_forward(chess.between(m.from_square, m.to_square)))
                            # Wait: if another Black piece is on path_sqs, evacuate THAT piece to ranks 4-6 FIRST!
                            corridor_blks = [sq for sq in path_sqs if b.color_at(sq) == chess.BLACK and sq != src and sq not in b_locked]
                            # Prefer evacuating blockers closest to the doorway (lowest rank first, i.e., rank 7 before rank 8!)
                            corridor_blks.sort(key=lambda sq: chess.square_rank(sq))
                            if corridor_blks:
                                blk = corridor_blks[0]
                                # BFS blk to ANY open arena square on ranks 4..6 NOT in path_sqs!
                                goal_evac = {sq for sq in range(24, 48) if not b.piece_at(sq) and sq not in path_sqs}
                                ep = single_piece_bfs(b, blk, goal_evac, chess.BLACK, avoid=b_locked)
                                if ep:
                                    chosen = ep[0]
                                else:
                                    chosen = clear_square_move(b, blk, path_sqs | b_locked, b_locked)
                            else:
                                chosen = ideal_path[0]
                        elif ideal_path:
                            path_sqs = set()
                            for m in ideal_path:
                                path_sqs.add(m.to_square)
                                if pt in (chess.QUEEN, chess.ROOK, chess.BISHOP):
                                    path_sqs |= set(chess.scan_forward(chess.between(m.from_square, m.to_square)))
                            corridor_blks = [sq for sq in path_sqs if b.color_at(sq) == chess.BLACK and sq != src and sq not in b_locked]
                            corridor_blks.sort(key=lambda sq: chess.square_rank(sq))
                            if corridor_blks:
                                blk = corridor_blks[0]
                                goal_evac = {sq for sq in range(24, 48) if not b.piece_at(sq) and sq not in path_sqs}
                                ep = single_piece_bfs(b, blk, goal_evac, chess.BLACK, avoid=b_locked)
                                if ep:
                                    chosen = ep[0]
                                else:
                                    chosen = clear_square_move(b, blk, path_sqs | b_locked, b_locked)
                            else:
                                # Maybe another piece outside path_sqs blocks blk or src; check rank 7-8 unlocked pieces
                                for sq in sorted(range(48, 64)):
                                    if b.color_at(sq) == chess.BLACK and sq != src and sq not in b_locked:
                                        goal_evac = {s2 for s2 in range(24, 48) if not b.piece_at(s2) and s2 not in path_sqs}
                                        ep = single_piece_bfs(b, sq, goal_evac, chess.BLACK, avoid=b_locked)
                                        if ep:
                                            chosen = ep[0]
                                            break
                    else:
                        # KNIGHT target in Stage 2 (all sliders/king ALREADY home and locked!)
                        src, path = find_piece_for_goal(b, pt, gsq, chess.BLACK, b_locked)
                        if path and path[0] in safe_quiet_moves(b, b_locked):
                            chosen = path[0]
                        elif path:
                            for m in path:
                                blk = m.to_square
                                if b.color_at(blk) == chess.BLACK and blk != src and blk not in b_locked:
                                    chosen = clear_square_move(b, blk, {m2.to_square for m2 in path} | b_locked, b_locked)
                                    if chosen:
                                        break
                if chosen is None:
                    chosen = pick_safe_wait(b, b_locked)

        assert chosen in safe_quiet_moves(b, set()), f"Illegal chosen {chosen} in {b.fen()}"
        b.push(chosen)
        rev_moves.append(chosen)

    if b.board_fen() != base.board_fen():
        return None, f"timeout(lower_home={is_lower_home(b)}, upper_home={is_upper_home(b)}, end={b.board_fen()})"

    # Independent forward verification in python-chess 2.0.0!
    fwd = [chess.Move(m.to_square, m.from_square) for m in reversed(rev_moves)]
    chk = base.copy(stack=False)
    chk.turn = start_b.turn ^ bool(len(fwd) % 2)
    # Set full castling rights at hub so we verify needed rights survive!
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
    print("STRESS TEST OF CLEAN 2-STAGE UNWINDER ACROSS ALL 14 DESTINATIONS")
    print("=" * 78)
    # Test all 14 destinations with tough (u_tag, l_tag, e_mask) combos!
    # Including f6 (0,0,0), e6 (0,0,0), e6+f3 (0,2,32), d6 (0,0,0), d6+f3 (0,1,32),
    # e6+O-O (2,0,0), d6+O-O-O (1,0,0), g6+f6+O-O (2,0,4), b6, c6, a5, h5, f5, d5, e5!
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

    total_ok = 0
    total_tested = 0
    for u_tag, l_tag, z, e_mask, label in test_cases:
        base = make_base_board(u_tag, l_tag, z, e_mask)
        base.turn = chess.WHITE  # Lower to move right after boundary push z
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
                # Bias toward castling when available to test post-castle unwinding!
                castles = [m for m in qmoves if b.is_castling(m)]
                mv = castles[0] if (castles and rng.random() < 0.5) else rng.choice(qmoves)
                b.push(mv)
                hist.append(b.copy(stack=False))
                if b.is_checkmate():
                    break
            # Find latest check-free board in hist (proved within <= 3 plies!)
            idx = len(hist) - 1
            while idx >= 0 and hist[idx].is_check():
                idx -= 1
            assert len(hist) - 1 - idx <= 3, f"More than 3 consecutive checks!"
            target = hist[idx]
            if u_tag != 0 and not (target.castling_rights & (chess.BB_A8 if u_tag == 1 else chess.BB_H8)):
                castled_cnt += 1
            fwd, err = unwind_2stage(target, u_tag, l_tag, z, e_mask, max_plies=130)
            if err and err.startswith("has_trapped"):
                skipped_trapped += 1
                continue
            total_tested += 1
            if fwd is None:
                fails.append((trial, target.fen(), err))
            else:
                ok += 1
                total_ok += 1
                max_len = max(max_len, len(fwd) + (len(hist) - 1 - idx))
        print(f"  {label:28s}: ok={ok:3d}/{ok+len(fails):3d} (trapped_skip={skipped_trapped}, castled={castled_cnt:3d}), max_plies={max_len:3d}")
        if fails:
            print(f"    SAMPLE FAIL: {fails[0]}")
    print(f"\nOVERALL: {total_ok} / {total_tested} ({100.0*total_ok/max(1,total_tested):.2f}%)")


if __name__ == "__main__":
    run_stress_test()
