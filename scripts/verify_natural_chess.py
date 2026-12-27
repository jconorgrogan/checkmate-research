#!/usr/bin/env python3
"""Replay four king captures and enumerate static endpoint constraints."""
from itertools import combinations, product

import chess

GAMES = (
    "b1a3 b8a6 a3c4 a6b4 c4d6 b4d3 d6e8",
    "b1a3 b8a6 g1f3 a6b4 a3b1 b4d3 b1c3 d3e1",
    "g1f3 g8f6 f3d4 b8a6 d4c6 f6e4 c6d8 a6c5 b1a3 c5b3 a3c4 e4c3 c4d6 c3b1 d6e8",
    "g1f3 g8f6 f3g1 b8a6 g1f3 f6e4 f3d4 a6b4 d4c6 e4c3 c6b8 b4d3 b1a3 c3d1 a3c4 d1c3 e1d1 d3e1 c4b6 c3d1",
)


def check(condition, detail):
    if not condition:
        raise ValueError(detail)


def parity(b):
    light = (b.knights | b.rooks) & chess.BB_LIGHT_SQUARES
    return (chess.popcount(light) + chess.popcount(b.kings & chess.BB_FILE_D)) % 2


def replay(game, length, target):
    b = chess.Board()
    moves = game.split()
    check(len(moves) == length and parity(b) == 0, game)
    for ply, uci in enumerate(moves, 1):
        m = chess.Move.from_uci(uci)
        check(m in b.pseudo_legal_moves, uci)
        victim = b.piece_type_at(m.to_square)
        if ply == length:
            check(victim == chess.KING and m.to_square == target, uci)
            check(b.piece_type_at(m.from_square) == chess.KNIGHT, uci)
        else:
            check(victim is None or (length > 8 and victim == chess.QUEEN), uci)
        b.push(m)
        extra = int(ply == length and chess.square_file(target) == 3)
        check(parity(b) == (ply + extra) % 2 == parity(b.mirror()), uci)
    print(f"PASS {length} plies, capture on {chess.square_name(target)}", b.board_fen())
    return b


def enumerate_frames():
    # For each winner, put one of its knights on e. The other three
    # knights use an unordered triple, with three choices of spare attacker.
    light = [int(bool(chess.BB_LIGHT_SQUARES & (1 << s))) for s in range(64)]
    totals = []
    for white in (True, False):
        first = boxed = reached = 0
        overlap = [0, 0, 0]
        home, away = (0, 56) if white else (56, 0)
        d, e = away + 3, away + 4
        # Modes 0, 1, 2 are Qd+Ke, Ke alone, Kd alone.
        for mode, lost, mask in product(range(3), range(2), range(16)):
            rooks = [choices[(mask >> i) & 1] for i, choices in enumerate(
                [(0, 1), (7, 6), (56, 57), (63, 62)])]
            free = set(range(16, 48)) | {0, 1, 6, 7, 56, 57, 62, 63}
            free.difference_update(rooks)
            if mode:
                free.add(home + (3 if mode == 1 else 4))
            if lost:
                free.add(d)
            launches = [set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[s])) & free
                        for s in (e, d)]
            check(all(len(x) == 2 for x in launches), launches)
            base = sum(light[r] for r in rooks) + light[e] + (mode == 2)
            for a, b, c in combinations(free, 3):
                if (base + light[a] + light[b] + light[c]) % 2 != white:
                    continue
                triple = (a, b, c)
                if launches[0].issubset(triple):
                    continue
                reached += 3
                if not lost:
                    boxed += 3
                    if mode == 0:
                        first += 3
                # Only the assignment with the spare attacker on d
                # can end via d in the mirror. Test its last hop too.
                elif d in triple and not launches[1].issubset(triple):
                    overlap[mode] += 1
        check(overlap == [5024, 5312, 5312], overlap)
        row = first, boxed, reached, sum(overlap), reached - sum(overlap)
        check(row == (170544, 541824, 1130664, 15648, 1115016), row)
        totals.append(row)
    print("PASS first / losing queen home / e / overlap / mirrorless")
    print("per color", totals[0])
    print("combined", tuple(map(sum, zip(*totals))))


if __name__ == "__main__":
    boards = [replay(*args) for args in zip(GAMES, (7, 8, 15, 20),
                                            (chess.E8, chess.E1, chess.E8, chess.D1))]
    check(boards[2].mirror().board_fen() == boards[3].board_fen(), "mirror")
    print("PASS exact e/d mirror and replay parity")
    enumerate_frames()
