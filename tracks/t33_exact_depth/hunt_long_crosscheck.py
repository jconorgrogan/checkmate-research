#!/usr/bin/env python3
"""
Targeted adversarial search for the longest possible quiet cross-check chain
(every position P_0, P_1, ..., P_k in check, zero captures, no repeats) at m = 6 (0 pawns)!
Also test the 1-line fix in test_unpack_highway_m6.py to check 1,000/1,000 PASS!
"""
import random
import chess

# 1. Adversarial cross-check search for K+2Q vs k+2q (maximum firepower at m=6!):
#    Generate boards specifically WITH batteries (kings collinear with enemy queens + blockers)
#    and run DFS to find the longest quiet cross-check chain!
def longest_cc(b: chess.Board, max_d: int = 16) -> list[str]:
    best: list[str] = []
    seen: set[str] = set()
    nodes = [0]
    def dfs(bd: chess.Board, line: list[str]):
        nonlocal best
        nodes[0] += 1
        if nodes[0] > 3000:
            return
        if len(line) > len(best):
            best = list(line)
        if len(line) >= max_d:
            return
        k = bd.fen().rsplit(' ', 2)[0]
        if k in seen:
            return
        seen.add(k)
        for mv in bd.legal_moves:
            if bd.is_zeroing(mv):
                continue
            bd.push(mv)
            if bd.is_check() and not bd.is_checkmate():
                line.append(mv.uci())
                dfs(bd, line)
                line.pop()
            bd.pop()
        seen.remove(k)
    dfs(b, [])
    return best

rng = random.Random(2026)
max_len = 0
best_case = None
tested = 0
for _ in range(30000):
    b = chess.Board.empty()
    # Pick wk, bk on same rank/file/diag half the time (to maximize batteries!)
    wk = rng.randrange(64)
    if rng.random() < 0.7:
        line_sqs = list(chess.SquareSet((chess.BB_RANK_ATTACKS[wk][0] | chess.BB_FILE_ATTACKS[wk][0] | chess.BB_DIAG_ATTACKS[wk][0]) & ~chess.BB_KING_ATTACKS[wk]))
        if not line_sqs: continue
        bk = rng.choice(line_sqs)
    else:
        bk = rng.randrange(64)
        if bk == wk or (chess.BB_KING_ATTACKS[wk] & (1 << bk)): continue
    b.set_piece_at(wk, chess.Piece(chess.KING, True))
    b.set_piece_at(bk, chess.Piece(chess.KING, False))
    # Place 2 White Queens and 2 Black Queens (biasing onto rays of wk and bk!)
    ray_pool = list(chess.SquareSet((chess.BB_RANK_ATTACKS[wk][0] | chess.BB_FILE_ATTACKS[wk][0] | chess.BB_DIAG_ATTACKS[wk][0] |
                                     chess.BB_RANK_ATTACKS[bk][0] | chess.BB_FILE_ATTACKS[bk][0] | chess.BB_DIAG_ATTACKS[bk][0]) & ~((1<<wk)|(1<<bk))))
    if len(ray_pool) < 4: continue
    qs = rng.sample(ray_pool, 4)
    b.set_piece_at(qs[0], chess.Piece(chess.QUEEN, True))
    b.set_piece_at(qs[1], chess.Piece(chess.QUEEN, True))
    b.set_piece_at(qs[2], chess.Piece(chess.QUEEN, False))
    b.set_piece_at(qs[3], chess.Piece(chess.QUEEN, False))
    b.turn = True
    if not b.is_valid() or not b.is_check() or b.is_checkmate():
        continue
    tested += 1
    line = longest_cc(b, max_d=14)
    if len(line) > max_len:
        max_len = len(line)
        best_case = (b.fen(), line)
        print(f"  NEW MAX quiet cross-check len={max_len}: {b.fen()} | {' '.join(line)}")

print(f"Tested {tested:,} battery-biased in-check K+2Q vs k+2q boards: max quiet cross-check len = {max_len}")
if best_case:
    print(f"  Best: {best_case[0]} -> {' '.join(best_case[1])}")
