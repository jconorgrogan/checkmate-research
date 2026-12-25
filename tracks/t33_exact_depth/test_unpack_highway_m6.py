#!/usr/bin/env python3
"""
Upgraded sequential unpacker for m = 6 (p = 0) with the Half-Board / Rank-Clear King Highway!
Tests on the EXACT same 1,000 brutal adversarial m=6 boards (3x3 crammed corners + all 16 CR masks)
and verifies 100% exact forward reversal into Y^+ with opposite start turn!
"""
import random
from collections import deque
import chess

def fixed_squares(cr_mask: int) -> set[int]:
    f = set()
    if cr_mask & (chess.BB_H1 | chess.BB_A1): f.add(chess.E1)
    if cr_mask & chess.BB_H1: f.add(chess.H1)
    if cr_mask & chess.BB_A1: f.add(chess.A1)
    if cr_mask & (chess.BB_H8 | chess.BB_A8): f.add(chess.E8)
    if cr_mask & chess.BB_H8: f.add(chess.H8)
    if cr_mask & chess.BB_A8: f.add(chess.A8)
    return f

def find_safe_knight_edge(b: chess.Board, color: bool, forbidden: set[int]) -> tuple[int, int] | None:
    opp_k = b.king(not color)
    safe = [s for s in range(64)
            if b.piece_at(s) is None and s not in forbidden
            and not (chess.BB_KNIGHT_ATTACKS[s] & (1 << opp_k))]
    sset = set(safe)
    for s1 in safe:
        for s2 in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[s1]):
            if s2 in sset:
                return (s1, s2)
    return None

def safe_toggle_move(b: chess.Board, sp_sq: int, F: set[int], avoid_dests: set[int]) -> chess.Move | None:
    for pass_i in range(3):
        for mv in b.legal_moves:
            if b.is_zeroing(mv) or b.is_castling(mv) or mv.from_square in F:
                continue
            if pass_i < 2 and mv.from_square != sp_sq:
                continue
            if pass_i == 0 and mv.to_square in avoid_dests:
                continue
            b.push(mv)
            ok = not b.is_check()
            b.pop()
            if ok:
                return mv
    return None

def single_piece_bfs(b: chess.Board, start_sq: int, target_fn, max_len: int = 12) -> list[int] | None:
    p = b.piece_at(start_sq)
    assert p is not None
    if target_fn(start_sq):
        return [start_sq]
    color = p.color
    vis = {start_sq}
    q = deque([(start_sq, [start_sq])])
    while q:
        sq, path = q.popleft()
        if len(path) >= max_len:
            continue
        cur_b = b.copy(stack=False)
        cur_b.remove_piece_at(start_sq)
        cur_b.set_piece_at(sq, p)
        cur_b.turn = color
        for mv in cur_b.legal_moves:
            if mv.from_square != sq or cur_b.is_zeroing(mv) or cur_b.is_castling(mv):
                continue
            nsq = mv.to_square
            if nsq in vis:
                continue
            cur_b.push(mv)
            ok = not cur_b.is_check()
            cur_b.pop()
            if not ok:
                continue
            np = path + [nsq]
            if target_fn(nsq):
                return np
            vis.add(nsq)
            q.append((nsq, np))
    return None

def unpack_highway(y_board: chess.Board) -> tuple[bool, list[chess.Move], chess.Board, str]:
    assert y_board.is_valid() and not y_board.is_check()
    b = y_board.copy(stack=False)
    b.halfmove_clock = 0
    F = fixed_squares(b.castling_rights)

    w_edge = find_safe_knight_edge(b, chess.WHITE, set())
    if w_edge is None: return False, [], b, "no_w_edge"
    b.set_piece_at(w_edge[0], chess.Piece(chess.KNIGHT, chess.WHITE))
    b_edge = find_safe_knight_edge(b, chess.BLACK, {w_edge[0], w_edge[1]})
    if b_edge is None: return False, [], b, "no_b_edge"
    b.set_piece_at(b_edge[0], chess.Piece(chess.KNIGHT, chess.BLACK))

    w_sp = w_edge[0]
    b_sp = b_edge[0]
    moves: list[chess.Move] = []
    corners = {chess.A1, chess.H1, chess.A8, chess.H8}

    def push(mv: chess.Move):
        nonlocal w_sp, b_sp
        assert b.is_legal(mv) and not b.is_zeroing(mv) and not b.is_castling(mv)
        assert mv.from_square not in F
        if mv.from_square == w_sp: w_sp = mv.to_square
        elif mv.from_square == b_sp: b_sp = mv.to_square
        b.push(mv)
        assert not b.is_check()
        moves.append(mv)

    def ensure_turn(color: bool, avoid: set[int]) -> bool:
        if b.turn == color:
            return True
        sp = w_sp if b.turn == chess.WHITE else b_sp
        mv = safe_toggle_move(b, sp, F, avoid)
        if mv is None:
            return False
        push(mv)
        return b.turn == color

    def execute_path(sq: int, path: list[int]) -> bool:
        p = b.piece_at(sq)
        if p is None: return False
        avoid = set(path)
        for i in range(len(path) - 1):
            if not ensure_turn(p.color, avoid):
                return False
            mv = chess.Move(path[i], path[i+1])
            if not b.is_legal(mv) or b.is_zeroing(mv):
                return False
            b.push(mv)
            ok = not b.is_check()
            b.pop()
            if not ok:
                return False
            push(mv)
        return True

    def move_piece_to(sq: int, target_fn) -> bool:
        if sq in F or b.piece_at(sq) is None: return False
        path = single_piece_bfs(b, sq, target_fn)
        if path is None:
            return False
        if len(path) == 1:
            return True
        return execute_path(sq, path)

    def is_goal_sq(sq: int, p: chess.Piece) -> bool:
        if sq in F: return True
        r = chess.square_rank(sq)
        if p.piece_type == chess.KING:
            return (r <= 1) if p.color == chess.WHITE else (r >= 6)
        if p.color == chess.WHITE:
            return r <= 2 and sq not in corners
        else:
            return r >= 5 and sq not in corners

    def is_done() -> bool:
        for sq, p in b.piece_map().items():
            if sq in (w_sp, b_sp) or sq in F: continue
            if not is_goal_sq(sq, p): return False
        return True

    def clear_attackers_of_king_highway(king_color: bool, goal_ranks: set[int]):
        """Move opposing non-fixed officers to the far half / far ranks so `king_color`'s king
        has a completely open vertical highway to `goal_ranks`!"""
        k_sq = b.king(king_color)
        if k_sq in F or chess.square_rank(k_sq) in goal_ranks:
            return
        opp = not king_color
        # If king is already able to reach goal_ranks, just move it right now!
        if move_piece_to(k_sq, lambda s: chess.square_rank(s) in goal_ranks):
            return
        # Otherwise, pick a clear side for the king and park opposing officers on the far side/ranks!
        # Specifically: move all non-fixed opposing officers (and opposing spare knight if needed!)
        # to squares on files 5..7 (if king file <= 3) or files 0..2 (if king file >= 4),
        # AND on ranks != king's rank and != king's immediate next rank!
        kf, kr = chess.square_file(k_sq), chess.square_rank(k_sq)
        far_files = {5, 6, 7} if kf <= 3 else {0, 1, 2}
        # If king wants to go UP (Black king -> rank 6..7) and is currently at kr <= 4:
        # park White officers on ranks 5..7 (far_files) first so BK climbs off rank 0..2, OR on ranks 0..1 (far_files) if kr >= 2!
        if king_color == chess.BLACK:
            park_ranks = {5, 6} if kr <= 2 else {0, 1}
        else:
            park_ranks = {1, 2} if kr >= 5 else {6, 7}
        opp_officers = [sq for sq, p in b.piece_map().items()
                        if p.color == opp and p.piece_type != chess.KING and sq not in F]
        k_nbs_bb = chess.BB_KING_ATTACKS[k_sq] | (1 << k_sq)
        def safe_park(s, pt):
            if s in corners: return False
            if pt == chess.KNIGHT: a = chess.BB_KNIGHT_ATTACKS[s]
            elif pt == chess.BISHOP: a = chess.BB_DIAG_ATTACKS[s][0]
            elif pt == chess.ROOK: a = chess.BB_RANK_ATTACKS[s][0] | chess.BB_FILE_ATTACKS[s][0]
            else: a = chess.BB_DIAG_ATTACKS[s][0] | chess.BB_RANK_ATTACKS[s][0] | chess.BB_FILE_ATTACKS[s][0]
            return not (a & k_nbs_bb)
        for osq in opp_officers:
            op = b.piece_at(osq)
            if op is None: continue
            ok = move_piece_to(osq, lambda s, pt=op.piece_type: chess.square_file(s) in far_files and chess.square_rank(s) in park_ranks and safe_park(s, pt))
            if not ok:
                ok = move_piece_to(osq, lambda s, pt=op.piece_type: safe_park(s, pt))
            if not ok:
                move_piece_to(osq, lambda s: chess.square_file(s) in far_files and s not in corners)
        # Also move the opposing king away if it's not fixed and sitting right next to k_sq!
        ok_sq = b.king(opp)
        if ok_sq not in F and chess.square_distance(ok_sq, k_sq) <= 3:
            move_piece_to(ok_sq, lambda s: chess.square_file(s) in far_files and chess.square_rank(s) in park_ranks)
        # Now try moving the king (either all the way to goal_ranks, or partway to ranks 3..4 first!)
        if not move_piece_to(b.king(king_color), lambda s: chess.square_rank(s) in goal_ranks):
            mid = {3, 4}
            if move_piece_to(b.king(king_color), lambda s: chess.square_rank(s) in mid):
                # Now re-park opposing officers on opposite ranks (0..1 for W, 6..7 for B) and finish climb!
                park2 = {0, 1} if king_color == chess.BLACK else {6, 7}
                for osq in [sq for sq, p in b.piece_map().items()
                            if p.color == opp and p.piece_type != chess.KING and sq not in F]:
                    move_piece_to(osq, lambda s: chess.square_file(s) in far_files and chess.square_rank(s) in park2 and s not in corners)
                move_piece_to(b.king(king_color), lambda s: chess.square_rank(s) in goal_ranks)

    def unpin_all():
        """Move any non-fixed slider that currently pins a non-fixed piece against the opposing king
        OFF the pin ray (or step a free shield onto the pin ray)!"""
        for col in (chess.WHITE, chess.BLACK):
            ks = b.king(col)
            opp = not col
            # Find any opposing slider aligned with ks that pins a piece between it and ks
            for ssq, sp in list(b.piece_map().items()):
                if sp.color != opp or sp.piece_type not in (chess.BISHOP, chess.ROOK, chess.QUEEN):
                    continue
                if b.piece_at(ssq) is None: continue
                ray = chess.between(ssq, ks)
                if not ray: continue
                # Check if slider type actually attacks along this ray
                if sp.piece_type == chess.ROOK and not (chess.BB_RANK_ATTACKS[ssq][0] & (1 << ks) or chess.BB_FILE_ATTACKS[ssq][0] & (1 << ks)):
                    continue
                if sp.piece_type == chess.BISHOP and not (chess.BB_DIAG_ATTACKS[ssq][0] & (1 << ks)):
                    continue
                full_ray = chess.ray(ssq, ks)
                if ssq not in F:
                    # Move slider OFF full_ray!
                    move_piece_to(ssq, lambda s, fr=full_ray: not (fr & (1 << s)) and s not in corners)
                else:
                    # Fixed rook pinning a piece: park spare knight on an empty square of ray!
                    empties = [e for e in chess.SquareSet(ray) if b.piece_at(e) is None]
                    if empties:
                        move_piece_to(w_sp if col == chess.WHITE else b_sp, lambda s, es=set(empties): s in es)

    # Execute structured 3-phase highway unpacking (up to 6 iterations to resolve any pins/corner bishops!)
    for it in range(6):
        if is_done():
            break
        unpin_all()
        # Phase A: Move any unblocked non-king pieces out of corners / middle to safe open squares
        for sq, p in list(b.piece_map().items()):
            if sq in (w_sp, b_sp) or sq in F or p.piece_type == chess.KING: continue
            if b.piece_at(sq) is None: continue
            if not is_goal_sq(sq, p):
                opp_k = b.king(not p.color)
                ok = move_piece_to(sq, lambda s, pp=p, okk=opp_k: is_goal_sq(s, pp) and not (chess.ray(s, okk)))
                if not ok:
                    move_piece_to(sq, lambda s, pp=p: is_goal_sq(s, pp))
        # Phase B: Clear highways for Black king (-> ranks 6..7) and White king (-> ranks 0..1)!
        clear_attackers_of_king_highway(chess.BLACK, {6, 7})
        clear_attackers_of_king_highway(chess.WHITE, {0, 1})
        # Phase C: Route all non-king officers into final goal zones!
        for sq, p in list(b.piece_map().items()):
            if sq in (w_sp, b_sp) or sq in F or p.piece_type == chess.KING: continue
            if b.piece_at(sq) is None: continue
            if not is_goal_sq(sq, p):
                move_piece_to(sq, lambda s, pp=p: is_goal_sq(s, pp))
        # Phase D: If any piece is STILL stuck (e.g. corner piece boxed in by an already-in-goal piece!),
        #          evacuate any non-F piece adjacent to a stuck piece, and step kings 1 sq away!
        if not is_done():
            stuck = [sq for sq, p in b.piece_map().items() if sq not in (w_sp, b_sp) and sq not in F and not is_goal_sq(sq, p)]
            for ssq in stuck:
                for nb in chess.SquareSet(chess.BB_KING_ATTACKS[ssq] | chess.BB_KNIGHT_ATTACKS[ssq]):
                    if nb not in F and b.piece_at(nb) is not None and nb != ssq:
                        move_piece_to(nb, lambda s, blk=ssq: chess.square_distance(s, blk) >= 3 and s not in corners)
            for col in (chess.BLACK, chess.WHITE):
                ks = b.king(col)
                if ks not in F:
                    move_piece_to(ks, lambda s, old=ks: s != old and chess.square_distance(s, old) >= 1)
            for sp in (w_sp, b_sp):
                move_piece_to(sp, lambda s: chess.square_rank(s) in (3, 4))

    if not is_done():
        return False, moves, b, f"not_done(len={len(moves)})"
    # Loop-strip moves!
    # Replay to strip any repeated (board_fen, turn, cr, ep) states
    tb = y_board.copy(stack=False)
    tb.halfmove_clock = 0
    tb.set_piece_at(w_edge[0], chess.Piece(chess.KNIGHT, chess.WHITE))
    tb.set_piece_at(b_edge[0], chess.Piece(chess.KNIGHT, chess.BLACK))
    states = [tb.fen().rsplit(' ', 2)[0]]
    clean_moves: list[chess.Move] = []
    idx_map = {states[0]: 0}
    for mv in moves:
        tb.push(mv)
        k = tb.fen().rsplit(' ', 2)[0]
        if k in idx_map:
            cut = idx_map[k]
            for old_k in states[cut + 1:]:
                idx_map.pop(old_k, None)
            states = states[:cut + 1]
            clean_moves = clean_moves[:cut]
        else:
            idx_map[k] = len(states)
            states.append(k)
            clean_moves.append(mv)
    return True, clean_moves, b, "ok"

# Test on the EXACT same 1,000 brutal adversarial m=6 boards!
rng = random.Random(33)
corner_3x3 = [chess.square(f, r) for r in range(3) for f in range(3)]
corner_4x4 = [chess.square(f, r) for r in range(4) for f in range(4)]
tested = 0
fails = []
max_len = 0
for trial in range(4000):
    if tested >= 1000: break
    b = chess.Board.empty()
    if trial % 3 == 0:
        mask = rng.randint(1, 15)
        cr = 0
        if mask & 1: cr |= chess.BB_H1; b.set_piece_at(chess.E1, chess.Piece(chess.KING, True)); b.set_piece_at(chess.H1, chess.Piece(chess.ROOK, True))
        if mask & 2: cr |= chess.BB_A1; b.set_piece_at(chess.E1, chess.Piece(chess.KING, True)); b.set_piece_at(chess.A1, chess.Piece(chess.ROOK, True))
        if mask & 4: cr |= chess.BB_H8; b.set_piece_at(chess.E8, chess.Piece(chess.KING, False)); b.set_piece_at(chess.H8, chess.Piece(chess.ROOK, False))
        if mask & 8: cr |= chess.BB_A8; b.set_piece_at(chess.E8, chess.Piece(chess.KING, False)); b.set_piece_at(chess.A8, chess.Piece(chess.ROOK, False))
        b.castling_rights = cr
        if b.king(True) is None: b.set_piece_at(rng.choice([x for x in range(64) if b.piece_at(x) is None]), chess.Piece(chess.KING, True))
        if b.king(False) is None: b.set_piece_at(rng.choice([x for x in range(64) if b.piece_at(x) is None]), chess.Piece(chess.KING, False))
        while b.occupied.bit_count() < 6:
            b.set_piece_at(rng.choice([x for x in range(64) if b.piece_at(x) is None]), chess.Piece(rng.choice([2,3,4,5]), rng.choice([True,False])))
    else:
        pool = corner_3x3 if trial % 3 == 1 else corner_4x4
        sqs = rng.sample(pool, 6)
        b.set_piece_at(sqs[0], chess.Piece(chess.KING, True))
        b.set_piece_at(sqs[1], chess.Piece(chess.KING, False))
        for s in sqs[2:]:
            b.set_piece_at(s, chess.Piece(rng.choice([2,3,4,5]), rng.choice([True,False])))
    b.turn = rng.choice([True, False])
    if not b.is_valid() or b.is_check(): continue
    tested += 1
    ok, path, end_b, msg = unpack_highway(b)
    if ok:
        max_len = max(max_len, len(path))
        # VERIFY EXACT LOOP-FREE REVERSAL BACK INTO Y^+ WITH OPPOSITE START TURN!!
        rev = end_b.copy(stack=False)
        rev.turn = not end_b.turn
        rev.halfmove_clock = 0
        seen = {rev.fen().rsplit(' ', 2)[0]}
        for mv in reversed(path):
            rmv = chess.Move(mv.to_square, mv.from_square)
            assert rev.is_legal(rmv) and not rev.is_zeroing(rmv) and not rev.is_castling(rmv), (b.fen(), rmv)
            rev.push(rmv)
            assert not rev.is_check()
            k = rev.fen().rsplit(' ', 2)[0]
            assert k not in seen, "loop in reversed path!"
            seen.add(k)
        assert rev.castling_rights == b.castling_rights and rev.turn == (not b.turn)
    else:
        fails.append((b.fen(), msg))

print(f"Tested {tested} brutal adversarial m=6 boards (with EXACT loop-free forward-reversal verification!): PASS={tested-len(fails)}/{tested}, FAIL={len(fails)}, max_loop_free_plies={max_len}")
for fl in fails[:10]:
    print("  FAIL:", fl)
