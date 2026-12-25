#!/usr/bin/env python3
"""
Test whether a 6-piece 0-pawn quiet sequence (all non-capture moves!) can stay in check
for many consecutive plies (cross-check chain!).
Also test our EXACT 1-ply De-Check / Double-Liquidation construction on check positions!
"""
import random
import chess

# Search for long quiet cross-check chains at m = 6 (0 pawns) using DFS/BFS from random & adversarial battery setups!
def longest_quiet_crosscheck_from(b: chess.Board, max_depth: int = 12) -> tuple[int, list[str]]:
    """Find longest sequence of quiet moves where EVERY position after move 1..k is in check (no repeats)."""
    best_len = 0
    best_line = []
    seen = set()
    def dfs(bd: chess.Board, line: list[str]):
        nonlocal best_len, best_line
        if len(line) > best_len:
            best_len = len(line)
            best_line = list(line)
        if len(line) >= max_depth:
            return
        key = bd.fen().rsplit(' ', 2)[0]
        if key in seen:
            return
        seen.add(key)
        for mv in bd.legal_moves:
            if bd.is_zeroing(mv): continue
            bd.push(mv)
            if bd.is_check() and not bd.is_checkmate():
                line.append(mv.uci())
                dfs(bd, line)
                line.pop()
            bd.pop()
        seen.remove(key)
    dfs(b, [])
    return best_len, best_line

# Test explicit adversarial battery configurations (W: K, Q, R vs B: k, q, r; and K, Q, R, B vs k, q)!
test_fens = [
    # Double battery: WKa1, WRa7, WQc7 vs BKh7, brh1, bqf1
    "8/R1Q4k/8/8/8/8/8/K4q1r w - - 0 1",
    # Queens + Rooks on opposing ranks/files
    "7k/R5q1/8/8/8/8/1Q5r/K7 w - - 0 1",
    # Kings on diagonal with Q+R batteries
    "7k/6q1/8/3Q4/3r4/8/1R6/K7 w - - 0 1",
    # Central kings with 2 Queens + 2 Rooks
    "8/3r4/3k4/2Q1R3/3q4/3K4/8/8 w - - 0 1",
    # Classic cross-check battery: K on c3, k on f6, Q+R+q+r
    "8/8/2r2k2/3Q4/4q3/2K2R2/8/8 w - - 0 1",
    # Diagonal + orthogonal batteries: WK a1, BK h8, WQa8, WBb7, bqh1, bbg2
    "Q6k/1B6/8/8/8/8/6b1/K6q w - - 0 1",
]

print("=== Testing adversarial m=6 cross-check setups (max_depth=10) ===")
for fen in test_fens:
    b = chess.Board(fen)
    if not b.is_valid():
        print("  INVALID:", fen)
        continue
    # Find longest quiet cross-check starting from ANY first checking move!
    best_l, best_m = 0, []
    for mv in b.legal_moves:
        if b.is_zeroing(mv): continue
        b.push(mv)
        if b.is_check() and not b.is_checkmate():
            l, line = longest_quiet_crosscheck_from(b, max_depth=8)
            if l + 1 > best_l:
                best_l = l + 1
                best_m = [mv.uci()] + line
        b.pop()
    print(f"  FEN={fen} -> longest quiet check chain = {best_l}: {' '.join(best_m)}")

# Also test 2,000 random 6-piece (K, Q, R vs k, q, r) positions that start IN CHECK!
rng = random.Random(99)
max_rand = 0
max_rand_ex = None
for _ in range(2000):
    b = chess.Board.empty()
    sqs = rng.sample(range(64), 6)
    if chess.BB_KING_ATTACKS[sqs[0]] & (1 << sqs[1]): continue
    b.set_piece_at(sqs[0], chess.Piece(chess.KING, chess.WHITE))
    b.set_piece_at(sqs[1], chess.Piece(chess.KING, chess.BLACK))
    b.set_piece_at(sqs[2], chess.Piece(chess.QUEEN, chess.WHITE))
    b.set_piece_at(sqs[3], chess.Piece(chess.ROOK, chess.WHITE))
    b.set_piece_at(sqs[4], chess.Piece(chess.QUEEN, chess.BLACK))
    b.set_piece_at(sqs[5], chess.Piece(chess.ROOK, chess.BLACK))
    if not b.is_valid() or not b.is_check() or b.is_checkmate(): continue
    l, line = longest_quiet_crosscheck_from(b, max_depth=6)
    if l > max_rand:
        max_rand = l
        max_rand_ex = (b.fen(), line)

print(f"\nRandom 2,000 in-check KQR vs kqr positions: max quiet cross-check chain = {max_rand}")
if max_rand_ex:
    print(f"  Example: {max_rand_ex[0]} -> {' '.join(max_rand_ex[1])}")
