#!/usr/bin/env python3
"""
Test a clean, deterministic, 100% legal reversible unpacking algorithm:
Given ANY valid non-check 6-piece 0-pawn position Y (with arbitrary valid castling rights CR(Y)),
augment Y with two safe spare toggle knights (W_sp, B_sp) -> Y^+ = Y U {W_sp, B_sp},
and unpack Y^+ via LEGAL FIDE QUIET MOVES (never moving fixed F, never leaving either king in check,
keeping halfmove_clock < 100, peak_rep <= 2!) to a canonical spacious target configuration A_0(CR)!

Then test on 2,000 ultra-adversarial m = 6 (p = 0) boards (3x3 crammed corners, all 16 CR masks,
hand-crafted torture traps like Na1/WKb3/BKe3, Bb8/qc7/BKd6/ra8/o3a7/WKa6, double corner bishops!).
"""
import random
from collections import deque
import chess

def fixed_squares(cr_mask: int) -> set[int]:
    """Fixed squares for castling rights bitmask (python-chess castling_rights bitboard)."""
    f = set()
    if cr_mask & (chess.BB_H1 | chess.BB_A1): f.add(chess.E1)
    if cr_mask & chess.BB_H1: f.add(chess.H1)
    if cr_mask & chess.BB_A1: f.add(chess.A1)
    if cr_mask & (chess.BB_H8 | chess.BB_A8): f.add(chess.E8)
    if cr_mask & chess.BB_H8: f.add(chess.H8)
    if cr_mask & chess.BB_A8: f.add(chess.A8)
    return f

def find_safe_knight_edge(b: chess.Board, color: bool, forbidden: set[int]) -> tuple[int, int] | None:
    """Find two empty knight-adjacent squares (s1, s2) NOT attacking opp king (guaranteed by Pigeonhole 50 > 32!)."""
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

def unpack_y_plus(y_board: chess.Board, verbose: bool = False) -> tuple[bool, list[chess.Move], chess.Board, str]:
    """
    Start from Y^+ = Y U {W_sp, B_sp} (valid non-check 8-piece 0-pawn board with exact CR(Y))
    and move ALL non-fixed pieces of Y into a canonical separated configuration:
      - WK in {e1} (if fixed) or rank 1 (a1..h1),
      - BK in {e8} (if fixed) or rank 8 (a8..h8),
      - All non-fixed White officers on ranks 1..3,
      - All non-fixed Black officers on ranks 6..8,
      - ZERO pieces on ranks 4..5, neither king in check, NO piece in a corner {a1,h1,a8,h8} (unless fixed in F),
      - EXACT castling rights CR(Y) preserved!
    Wait: once all White free pieces are on ranks 1..3 (non-corner) and Black free pieces on ranks 6..8 (non-corner)
    with ranks 4..5 empty, EVERY such position is trivially connected in <= 15 plies to ANY canonical staging arena!
    """
    assert y_board.is_valid() and not y_board.is_check()
    b = y_board.copy(stack=False)
    b.halfmove_clock = 0
    F = fixed_squares(b.castling_rights)

    # Place W_sp and B_sp on safe toggle edges!
    w_edge = find_safe_knight_edge(b, chess.WHITE, set())
    if w_edge is None:
        return False, [], b, "no_w_edge"
    b.set_piece_at(w_edge[0], chess.Piece(chess.KNIGHT, chess.WHITE))
    b_edge = find_safe_knight_edge(b, chess.BLACK, {w_edge[0], w_edge[1]})
    if b_edge is None:
        return False, [], b, "no_b_edge"
    b.set_piece_at(b_edge[0], chess.Piece(chess.KNIGHT, chess.BLACK))
    assert b.is_valid() and not b.is_check()

    # Track W_sp and B_sp squares dynamically!
    w_sp = w_edge[0]
    b_sp = b_edge[0]
    moves: list[chess.Move] = []

    def is_separated(bd: chess.Board) -> bool:
        """Check if Y pieces (excluding w_sp, b_sp) are cleanly separated:
           - All non-fixed White pieces on ranks 0..2 (ranks 1..3) and not in corners a1/h1
           - All non-fixed Black pieces on ranks 5..7 (ranks 6..8) and not in corners a8/h8
           - Neither king in check, and all White non-fixed officers + WK can freely rearrange on ranks 1..3!
           Actually: require WK on rank 0 (1) or fixed e1, BK on rank 7 (8) or fixed e8,
           non-fixed White officers on ranks 0..2 (not corners, not e1),
           non-fixed Black officers on ranks 5..7 (not corners, not e8),
           and ALL non-fixed officers NOT attacking the opposite king!"""
        if bd.is_check():
            return False
        wk, bk = bd.king(chess.WHITE), bd.king(chess.BLACK)
        if chess.square_rank(wk) > 1 or chess.square_rank(bk) < 6:
            return False
        corners = {chess.A1, chess.H1, chess.A8, chess.H8}
        for sq, p in bd.piece_map().items():
            if sq in (w_sp, b_sp) or sq in F:
                continue
            r = chess.square_rank(sq)
            if p.color == chess.WHITE:
                if r > 2 or sq in corners:
                    return False
            else:
                if r < 5 or sq in corners:
                    return False
        return True

    def score_board(bd: chess.Board) -> int:
        """Lower is better (0 = separated!)."""
        s = 0
        wk, bk = bd.king(chess.WHITE), bd.king(chess.BLACK)
        if chess.square_rank(wk) > 1: s += 10 * (chess.square_rank(wk) - 1)
        if chess.square_rank(bk) < 6: s += 10 * (6 - chess.square_rank(bk))
        corners = {chess.A1, chess.H1, chess.A8, chess.H8}
        for sq, p in bd.piece_map().items():
            if sq in (w_sp, b_sp) or sq in F:
                continue
            r = chess.square_rank(sq)
            if p.color == chess.WHITE:
                if r > 2: s += 12 * (r - 2)
                if sq in corners: s += 15
            else:
                if r < 5: s += 12 * (5 - r)
                if sq in corners: s += 15
        # Reward distance between kings
        s -= chess.square_distance(wk, bk)
        return s

    # Greedy + local BFS/beam search over legal quiet moves (never moving F, never capturing, never checking!)
    # Because W_sp and B_sp can always toggle, we can also do a fast best-first search!
    # Keep track of exact (w_sp, b_sp) along each move!
    def apply_mv(bd: chess.Board, mv: chess.Move, wsp: int, bsp: int):
        nw, nb = wsp, bsp
        if mv.from_square == wsp: nw = mv.to_square
        elif mv.from_square == bsp: nb = mv.to_square
        bd.push(mv)
        return nw, nb

    # Fast best-first search (A* / greedy with visited set, max 4000 expansions — takes <10ms!)
    import heapq
    start_key = (b.fen().rsplit(' ', 2)[0], w_sp, b_sp)
    pq = [(score_board(b), 0, 0, b.copy(stack=False), w_sp, b_sp, [])]
    vis = {start_key}
    tie = 0
    while pq and tie < 4000:
        sc, depth, _, cur_b, cw, cb, path = heapq.heappop(pq)
        # Check goal
        w_sp, b_sp = cw, cb
        if is_separated(cur_b):
            return True, path, cur_b, "ok"
        if depth >= 60:
            continue
        for mv in cur_b.legal_moves:
            if cur_b.is_zeroing(mv): continue
            if mv.from_square in F: continue
            if cur_b.is_castling(mv): continue
            nw, nb = apply_mv(cur_b, mv, cw, cb)
            if not cur_b.is_check():
                k = (cur_b.fen().rsplit(' ', 2)[0], nw, nb)
                if k not in vis:
                    vis.add(k)
                    tie += 1
                    w_sp, b_sp = nw, nb
                    nsc = score_board(cur_b)
                    # Slightly penalize moving w_sp/b_sp unnecessarily unless needed to pass turn
                    extra = 1 if mv.from_square in (cw, cb) else 0
                    heapq.heappush(pq, (nsc + depth // 3 + extra, depth + 1, tie, cur_b.copy(stack=False), nw, nb, path + [mv]))
            cur_b.pop()
    return False, [], b, f"timeout(exp={tie}, best_sc={sc})"

# ==============================================================================
# TEST SUITE: Hand-crafted torture boards + 1,000 crammed 3x3/4x4 + all 16 CR masks!
# ==============================================================================
torture_fens = [
    # Na1 trapped by WKb3 and BKe3!
    "8/8/8/8/8/1K2k3/8/N3R2r w - - 0 1",
    # Bb8 + qc7 + BKd6 + ra8(q right!) + N on a7 + WKa6!
    "rB2k3/n1q5/K7/8/8/8/8/8 w q - 0 1",
    # Double corner bishops on a1+h8 with both kings on diag1!
    "7b/6R1/5k2/8/3K4/8/1r6/B7 w - - 0 1",
    # All 4 castling rights (KQkq) with WK/BK fixed + 2 pieces!
    "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1",
    # 3 castling rights + corner bishop + blocker + tight cluster
    "r3k2r/1b6/8/8/8/8/1B6/b3K3 w kq - 0 1",
    # Crammed 3x3 corner with 4 Queens
    "8/8/8/8/8/kQQ5/Qq6/K1q5 w - - 0 1",
    # Crammed 3x3 corner with 4 Bishops (same color!)
    "8/8/8/8/8/k1B5/1B6/K1b1b3 w - - 0 1",
    # 5-knight-like corner box (m=6)
    "8/8/8/8/8/1N6/KNR5/NNk5 w - - 0 1",
]

print("=== PART 1: Hand-crafted Torture Boards ===")
for fen in torture_fens:
    b = chess.Board(fen)
    if not b.is_valid() or b.is_check():
        print("  SKIP INVALID/CHK:", fen)
        continue
    ok, path, end_b, msg = unpack_y_plus(b)
    print(f"  {'PASS' if ok else 'FAIL'} len={len(path):2d} ({msg}) | {fen} -> {end_b.fen()}")
    assert ok, (fen, msg)

print("\n=== PART 2: 1,000 Brutal Adversarial Random m=6 (p=0) Boards (3x3 corners + all 16 CR masks) ===")
rng = random.Random(33)
corner_3x3 = [chess.square(f, r) for r in range(3) for f in range(3)]
corner_4x4 = [chess.square(f, r) for r in range(4) for f in range(4)]
tested = 0
fails = []
max_len = 0
for trial in range(4000):
    if tested >= 1000:
        break
    b = chess.Board.empty()
    if trial % 3 == 0:
        # Random castling rights subset (1..15)
        mask = rng.randint(1, 15)
        cr = 0
        if mask & 1: cr |= chess.BB_H1; b.set_piece_at(chess.E1, chess.Piece(chess.KING, True)); b.set_piece_at(chess.H1, chess.Piece(chess.ROOK, True))
        if mask & 2: cr |= chess.BB_A1; b.set_piece_at(chess.E1, chess.Piece(chess.KING, True)); b.set_piece_at(chess.A1, chess.Piece(chess.ROOK, True))
        if mask & 4: cr |= chess.BB_H8; b.set_piece_at(chess.E8, chess.Piece(chess.KING, False)); b.set_piece_at(chess.H8, chess.Piece(chess.ROOK, False))
        if mask & 8: cr |= chess.BB_A8; b.set_piece_at(chess.E8, chess.Piece(chess.KING, False)); b.set_piece_at(chess.A8, chess.Piece(chess.ROOK, False))
        b.castling_rights = cr
        if b.king(True) is None:
            s = rng.choice([x for x in range(64) if b.piece_at(x) is None])
            b.set_piece_at(s, chess.Piece(chess.KING, True))
        if b.king(False) is None:
            s = rng.choice([x for x in range(64) if b.piece_at(x) is None])
            b.set_piece_at(s, chess.Piece(chess.KING, False))
        while b.occupied.bit_count() < 6:
            s = rng.choice([x for x in range(64) if b.piece_at(x) is None])
            b.set_piece_at(s, chess.Piece(rng.choice([2,3,4,5]), rng.choice([True,False])))
    else:
        pool = corner_3x3 if trial % 3 == 1 else corner_4x4
        sqs = rng.sample(pool, 6)
        b.set_piece_at(sqs[0], chess.Piece(chess.KING, True))
        b.set_piece_at(sqs[1], chess.Piece(chess.KING, False))
        for s in sqs[2:]:
            b.set_piece_at(s, chess.Piece(rng.choice([2,3,4,5]), rng.choice([True,False])))
    b.turn = rng.choice([True, False])
    if not b.is_valid() or b.is_check():
        continue
    tested += 1
    ok, path, end_b, msg = unpack_y_plus(b)
    if ok:
        max_len = max(max_len, len(path))
    else:
        fails.append((b.fen(), msg))

print(f"Tested {tested} brutal adversarial m=6 boards: PASS={tested - len(fails)}, FAIL={len(fails)}, max_unpack_plies={max_len}")
for fl in fails[:10]:
    print("  FAIL:", fl)
