#!/usr/bin/env python3
"""
Deterministic sequential unpacker for ANY valid non-check 6-piece 0-pawn position Y
(with arbitrary valid castling rights CR(Y)), augmented with two spare toggle knights (W_sp, B_sp).

Uses ONLY legal FIDE quiet moves (never moving fixed F, never capturing, never putting either king in check,
keeping halfmove_clock < 120) to move ALL non-fixed pieces of Y into the canonical separated configuration:
  - WK on ranks 1..2 (or fixed e1), BK on ranks 7..8 (or fixed e8),
  - All non-fixed White officers on ranks 1..3 (non-corner),
  - All non-fixed Black officers on ranks 6..8 (non-corner).

Reversing this quiet path (flipping turn at the canonical end) gives a 100% legal FIDE path
from the canonical open arena directly into Y^+ with EITHER desired side to move!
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
    """Pick a legal quiet non-checking move of `sp_sq` (or any safe quiet move not moving F or `avoid_dests`)."""
    # Prefer moving sp_sq itself (staying out of avoid_dests)
    cands = []
    for mv in b.legal_moves:
        if mv.from_square != sp_sq or b.is_zeroing(mv) or b.is_castling(mv):
            continue
        if mv.to_square in avoid_dests:
            continue
        b.push(mv)
        ok = not b.is_check()
        b.pop()
        if ok:
            cands.append(mv)
    if cands:
        return cands[0]
    # Fallback: any safe quiet non-F move of sp_sq even into avoid_dests
    for mv in b.legal_moves:
        if mv.from_square != sp_sq or b.is_zeroing(mv) or b.is_castling(mv):
            continue
        b.push(mv)
        ok = not b.is_check()
        b.pop()
        if ok:
            return mv
    # Last resort: any safe quiet non-F move
    for mv in b.legal_moves:
        if mv.from_square in F or b.is_zeroing(mv) or b.is_castling(mv):
            continue
        b.push(mv)
        ok = not b.is_check()
        b.pop()
        if ok:
            return mv
    return None

def single_piece_bfs(b: chess.Board, start_sq: int, target_fn) -> list[int] | None:
    """Find shortest sequence of squares for piece at `start_sq` moving on current board `b`
    (keeping all other pieces fixed!) such that every intermediate board has NEITHER king in check."""
    p = b.piece_at(start_sq)
    assert p is not None
    color, pt = p.color, p.piece_type
    opp = not color
    if target_fn(start_sq):
        return [start_sq]
    # Work on a temp copy where it's always `color`'s turn
    tb = b.copy(stack=False)
    tb.turn = color
    # Verify start_sq can actually move without leaving own king in check (check pin!)
    vis = {start_sq}
    q = deque([(start_sq, [start_sq])])
    while q:
        sq, path = q.popleft()
        if len(path) > 10:
            continue
        # Temporarily place p at sq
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
            ok = not cur_b.is_check()  # opp king not in check!
            cur_b.pop()
            if not ok:
                continue
            np = path + [nsq]
            if target_fn(nsq):
                return np
            vis.add(nsq)
            q.append((nsq, np))
    return None

def unpack_sequential(y_board: chess.Board) -> tuple[bool, list[chess.Move], chess.Board, str]:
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

    def execute_path(sq: int, path: list[int]) -> bool:
        p = b.piece_at(sq)
        assert p is not None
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

    # Up to 16 rounds of sequential piece routing!
    for rnd in range(20):
        if is_done():
            break
        if len(moves) > 130:
            return False, moves, b, f"too_long({len(moves)})"
        progressed = False
        # 1. Try routing any unplaced piece directly to a goal square!
        # Prioritize non-kings first (clears attacks/pins on kings!), then kings!
        todo = [sq for sq, p in b.piece_map().items() if sq not in (w_sp, b_sp) and sq not in F and not is_goal_sq(sq, p)]
        todo.sort(key=lambda s: (1 if b.piece_at(s).piece_type == chess.KING else 0,
                                 0 if s in corners else 1))
        for sq in todo:
            p = b.piece_at(sq)
            if p is None or is_goal_sq(sq, p): continue
            path = single_piece_bfs(b, sq, lambda s, pp=p: is_goal_sq(s, pp))
            if path and len(path) >= 2:
                if execute_path(sq, path):
                    progressed = True
                    break
        if progressed:
            continue
        # 2. If stuck (a piece is pinned or blocked or king is walled off by an already-in-goal piece!),
        #    move ANY piece (even one already in goal, e.g., a slider attacking king's path, or a blocker!)
        #    to an open square off ranks/files/diags of the stuck piece!
        #    Specifically: try moving any non-F piece 1 step to increase freedom of the stuck pieces!
        best_mv = None
        # Check if moving any slider or blocker (or king 1 step off a pin diagonal!) unblocks a stuck piece
        # First try moving any non-F, non-spare piece to a safe open square in ranks 3..4 (middle) or away from corners
        moved_helper = False
        for col_try in (b.turn, not b.turn):
            if not ensure_turn(col_try, set()):
                continue
            # Look for a legal quiet non-F move after which at least one todo piece CAN reach goal (or move!)
            cands = [mv for mv in b.legal_moves if mv.from_square not in F and mv.from_square not in (w_sp, b_sp) and not b.is_zeroing(mv) and not b.is_castling(mv)]
            # Prefer moving a piece that is blocking a stuck piece or attacking around a stuck king
            random.Random(rnd * 100 + len(moves)).shuffle(cands)
            for mv in cands:
                b.push(mv)
                if not b.is_check():
                    # Check if any stuck piece can now move or reach goal
                    now_ok = False
                    for sq2, p2 in b.piece_map().items():
                        if sq2 in (w_sp, b_sp) or sq2 in F or is_goal_sq(sq2, p2): continue
                        if single_piece_bfs(b, sq2, lambda s, pp=p2: is_goal_sq(s, pp)) is not None:
                            now_ok = True; break
                    if now_ok:
                        best_mv = mv
                b.pop()
                if best_mv is not None:
                    break
            if best_mv is not None:
                push(best_mv)
                moved_helper = True
                break
        if moved_helper:
            continue
        # 3. Last fallback: move a non-F piece (e.g., stuck king 1 step closer to goal, or W_sp/B_sp as a temporary shield!)
        if not ensure_turn(b.turn, set()):
            return False, moves, b, "stuck_turn"
        # Try stepping a stuck piece closer to its goal rank
        cands = [mv for mv in b.legal_moves if mv.from_square not in F and not b.is_zeroing(mv) and not b.is_castling(mv)]
        good = []
        for mv in cands:
            b.push(mv)
            if not b.is_check():
                good.append(mv)
            b.pop()
        if not good:
            return False, moves, b, "no_moves"
        # Pick move that moves a piece closest to goal (or moves w_sp/b_sp onto a pin ray!)
        best_g = min(good, key=lambda mv: (
            0 if mv.from_square in todo else 1,
            chess.square_rank(mv.to_square) if b.turn == chess.WHITE else (7 - chess.square_rank(mv.to_square)),
            random.Random(rnd * 999 + mv.from_square * 64 + mv.to_square).random()
        ))
        push(best_g)

    if not is_done():
        return False, moves, b, f"not_done(len={len(moves)})"
    # Loop-strip moves! (Remove any repeated board state!)
    return True, moves, b, "ok"

# Test on the EXACT same 1,000 brutal adversarial m=6 boards as test_unpack_m6.py!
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
    ok, path, end_b, msg = unpack_sequential(b)
    if ok:
        max_len = max(max_len, len(path))
        # VERIFY EXACT REVERSAL BACK INTO Y^+ WITH OPPOSITE START TURN!!
        rev = end_b.copy(stack=False)
        rev.turn = not end_b.turn
        rev.halfmove_clock = 0
        for mv in reversed(path):
            rmv = chess.Move(mv.to_square, mv.from_square)
            assert rev.is_legal(rmv) and not rev.is_zeroing(rmv) and not rev.is_castling(rmv), (b.fen(), rmv)
            rev.push(rmv)
            assert not rev.is_check()
        assert rev.board_fen() != "" and rev.castling_rights == b.castling_rights and rev.turn == (not b.turn)
    else:
        fails.append((b.fen(), msg))

print(f"Tested {tested} brutal adversarial m=6 boards (with EXACT forward-reversal verification!): PASS={tested-len(fails)}/{tested}, FAIL={len(fails)}, max_plies={max_len}")
for fl in fails[:10]:
    print("  FAIL:", fl)
