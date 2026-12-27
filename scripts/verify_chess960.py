"""Recount mirrorless first captures using the fixed-pawn knight connectivity lemma."""
import collections
import csv
import functools
import itertools
from pathlib import Path
import chess as C


def rank(b):
    return ''.join((b.piece_at(x).symbol() if b.piece_at(x) else '-' for x in range(8)))


def search(i, cast):
    """Search one rank with rights retained, then project to visible frames."""
    b = C.Board.from_chess960_pos(i)
    for s in list(b.piece_map()):
        if s >= 56 or b.piece_type_at(s) == C.KNIGHT:
            b.remove_piece_at(s)
    b.castling_rights = b.clean_castling_rights() if cast else 0
    root = rank(b)
    incoming = collections.defaultdict(set)
    q = [(b, 0)]
    seen = set()
    out = collections.defaultdict(set)
    for b, p in q:
        t = rank(b)
        key = (t, b.castling_rights, p)
        if key in seen:
            continue
        seen.add(key)
        out[t].add(p)
        for m in b.generate_pseudo_legal_moves(C.BB_RANK_1, C.BB_RANK_1):
            z = b.copy(stack=False)
            z.push(m)
            z.turn = True
            q.append((z, 1 - p))
            if b.is_castling(m):
                incoming[rank(z)].add(holes(t) - set(range(min(m.from_square, m.to_square, z.king(True)), max(m.from_square, m.to_square, z.king(True)) + 1)))
    odd = len(out[root]) == 2
    assert all((len(v) == 1 + odd for v in out.values()))
    return (incoming, root.replace('-', 'N'), odd, {t: min(v) for t, v in out.items()})


def bit(x):
    return int(bool(C.BB_LIGHT_SQUARES & 1 << x))


def holes(a):
    return frozenset((j for j, v in enumerate(a) if v == '-'))


def places(b):
    return frozenset((56 + j for j in holes(b)))


def jump(s):
    return set(C.scan_forward(C.BB_KNIGHT_ATTACKS[s])) & set(range(16, 48))


def choose2(n):
    return n * (n - 1) // 2


@functools.cache
def single(h, b, castle_sources):
    """Count by parity for a fixed victim. Exclude blocked knight predecessors."""
    k = b.index('K') + 56
    L = jump(k)
    H = h | places(b)
    S = H | set(range(16, 48))
    n = [0, 0]
    for x in S:
        rest = S - {x}
        l = sum(map(bit, rest))
        r = len(rest) - l
        a = bit(x) ^ bit(next(iter(L)))
        n[a] += choose2(l) + choose2(r)
        n[1 - a] += l * r
        needed = L - {x}
        if not needed:
            n[a] -= choose2(l) + choose2(r)
            n[1 - a] -= l * r
        elif len(needed) == 1:
            y = next(iter(needed))
            for z in rest - {y}:
                n[a ^ bit(y) ^ bit(z)] -= 1
        else:
            n[a ^ bit(min(needed)) ^ bit(max(needed))] -= 1
    # Both defending knights in holes may have no previous hop.
    # Then a defending rank move or castle must supply the last ply.
    for u, v in itertools.combinations(H, 2):
        blockers = jump(u) | jump(v)
        if len(blockers) != 2:
            continue
        board = C.Board(None)
        for j, p in enumerate(b):
            if p != '-':
                board.set_piece_at(j, C.Piece.from_symbol(p))
        for s in [u, v]:
            if s >= 56:
                board.set_piece_at(s - 56, C.Piece.from_symbol('N'))
        if any(board.generate_pseudo_legal_moves(C.BB_RANK_1, C.BB_RANK_1)):
            continue
        if any((all((s < 56 or s - 56 in prev for s in (u, v))) for prev in castle_sources)):
            continue
        for x in blockers:
            if L - {x} and L - {x} <= blockers:
                n[bit(x) ^ bit(u) ^ bit(v) ^ bit(next(iter(L)))] -= 1
    return n


@functools.cache
def overlap(h, b, d):
    """Count duplicate endpoints with an attacking knight on each possible target."""
    S = h | places(b) & places(d) | set(range(16, 48))
    l = sum(map(bit, S))
    r = len(S) - l
    n = [choose2(l) + choose2(r), l * r]
    A, B = [jump(56 + j.index('K')) for j in [b, d]]
    for E in [A, B]:
        if len(E) == 1:
            y = next(iter(E))
            for z in S - E:
                n[bit(y) ^ bit(z)] -= 1
        else:
            n[0] -= 1
    U = A | B
    if len(U) == 2:
        n[bit(min(U)) ^ bit(max(U))] += 1
    return n


def check(row, m):
    """Merge the two possible last captures before recording mirrorless wins."""
    i = int(row['id'])
    incoming, a, o, F = search(i, m)
    assert (a, o, len(F)) == (row['array'], row['graph'] == 'odd', int(row['frames']))
    n = [0, 0, 0]
    if not o:
        for w, p in F.items():
            h = holes(w)
            for b, q in F.items():
                for s, v in enumerate(single(h, b, frozenset(incoming[b]))):
                    n[s ^ p ^ q] += v
            for (b, q), (d, t) in itertools.combinations(F.items(), 2):
                if b.replace('K', '-') != d.replace('K', '-'):
                    continue
                for s, v in enumerate(overlap(h, b, d)):
                    j = s ^ p ^ q ^ bit(d.index('K') + 56) ^ bit(next(iter(jump(b.index('K') + 56))))
                    k = s ^ p ^ t ^ bit(b.index('K') + 56) ^ bit(next(iter(jump(d.index('K') + 56))))
                    n[j] -= v
                    if j != k:
                        n[k] -= v
                        n[2] += v
    assert n == [int(row[x] or 0) for x in ['W', 'B', 'paired_per_color']], (row, n)


def main():
    if not __debug__:
        raise SystemExit("Run without -O to enable all checks.")
    with (Path(__file__).resolve().parents[1] / "data/chess960.csv").open() as f:
        rows = list(csv.DictReader(f))
    assert [int(r["id"]) for r in rows] == list(range(960))
    results = collections.Counter()
    white = black = 0
    for row in rows:
        assert row["graph"] in ("bipartite", "odd")
        check(row, True)
        w, b = int(row["W"]), int(row["B"])
        results[row["graph"], (w > b) - (w < b)] += 1
        white += w
        black += b
    assert results == {("odd", 0): 476, ("bipartite", 0): 225, ("bipartite", 1): 259}
    assert (white, black) == (492699128, 492644260)
    assert rows[518]["W"] == rows[518]["B"] == "170544"
    print(f"960 starts verified. White leads 259, tied 701, Black leads 0. W={white} B={black}")


if __name__ == "__main__":
    main()
