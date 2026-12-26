"""Independent S2 Core audit. No generator, solver or derived position table imports."""
import argparse
from collections import Counter
import hashlib
from itertools import zip_longest
import json
from pathlib import Path
import sys
import chess

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parents[1] / "phase5/s02_k_pair/out/castle_open.tsv"
CASTLE = chess.Move.from_uci("e1g1")
CIRCUIT = "e1g1 g1h1 f1e1 e1g1 g1f1 h1g1".split()


def key(p):
    return " ".join(p.fen(en_passant="legal").split()[:4])


def play(seq, starter, parent, target, direct, tail, mirrored=False):
    b = chess.Board()
    b.turn = (starter == 0) ^ mirrored
    tokens = seq.split()
    assert tokens and len(tokens) < 150  # even a wholly quiet game is below 75 moves
    if not direct:
        loop = tokens[-12-tail:len(tokens)-tail]
        assert loop[1::2] == CIRCUIT
        a = loop[0]
        assert loop[::2] == [a, a[2:]+a[:2]]*3
    else:
        assert tokens[-1] == "e1g1"
    repeats = Counter()
    k = 0
    shuttle = None
    for i, u in enumerate(tokens):
        # Exact effective-EP equality for the repetition bound.
        rep = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
               b.occupied_co[chess.WHITE], b.turn, b.castling_rights,
               b.ep_square if b.has_legal_en_passant() else None)
        repeats[rep] += 1
        assert repeats[rep] < 5 and not b.is_insufficient_material()
        if direct and i == len(tokens)-1:
            assert key(b) == parent
        m = chess.Move.from_uci(u)
        if mirrored:
            m = chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion)
        assert b.is_legal(m), (i, u, key(b))
        if not direct and i == len(tokens)-12-tail:
            assert b.turn == mirrored and not b.is_capture(m)
            shuttle = chess.piece_name(b.piece_type_at(m.from_square))
            assert shuttle in ('knight','rook')
        if b.is_castling(m):
            assert b.is_kingside_castling(m) and u == 'e1g1'
            k += 1
        b.push(m)
        assert b.is_valid(), (i, u, key(b))
    assert k == 1 and not b.castling_rights and b.ep_square is None and key(b) == target
    return len(tokens), shuttle


def check(n, line, obj):
    s, group, parent = line.rstrip('\n').split('\t')
    assert group == 'core' and s in ('0','1')
    s = int(s)
    assert (obj['row'], obj['starter'], obj['parent']) == (n, s, parent)
    p = chess.Board(parent)
    assert p.is_valid() and p.turn and p.castling_rights == chess.BB_H1
    assert key(p) == parent and p.is_legal(CASTLE) and p.is_kingside_castling(CASTLE)
    q = p.mirror()
    mirrored_parent = key(q)
    m = chess.Move.from_uci("e8g8")
    assert q.is_valid() and not q.turn and q.castling_rights == chess.BB_H8
    assert q.is_legal(m) and q.is_kingside_castling(m)
    q.push(m)
    p.push(CASTLE)
    target = key(p)
    assert p.is_valid() and not p.turn and not p.castling_rights and p.ep_square is None
    assert q.is_valid() and key(q) == key(p.mirror()) and obj['target'] == target
    tail = obj['suffix_plies']
    assert obj['strategy'] == 'early' and tail in (2,4)
    lens = []
    for j, seq in enumerate([obj['white'], obj['black']]):
        length, piece = play(seq, j, parent, target, j == s, tail)
        lens.append(length)
        if j != s:
            shuttle = piece
        if s:
            # Both complete games are also tested in the actual k orientation.
            play(seq, j, mirrored_parent, key(q), j == s, tail, True)
    return s, parent, target, tail, lens, shuttle


def main():
    if not __debug__:
        sys.exit("Assertions required. Remove -O.")
    cli = argparse.ArgumentParser()
    cli.add_argument('--input', type=Path, default=SOURCE)
    cli.add_argument('--certs', type=Path, default=HERE/'certificates.jsonl')
    cli.add_argument('--summary', action='store_true')
    args = cli.parse_args()
    print(f"python={sys.version.split()[0]} chess={chess.__version__} assertions=on")
    for path in [args.input, args.certs]:
        print(path.name, "sha256", hashlib.sha256(path.read_bytes()).hexdigest())
    parents, targets, tally = set(), set(), Counter()
    games = plies = mirrored = failures = rows = 0
    with args.input.open() as src, args.certs.open() as cert:
        for n, (line, data) in enumerate(zip_longest(src, cert), 1):
            rows += 1
            try:
                s, pre, post, tail, lengths, piece = check(n, line, json.loads(data))
                assert pre not in parents and post not in targets
                parents.add(pre)
                targets.add(post)
                tally[s, tail] += 1
                tally[piece, tail] += 1
                games += 2
                plies += sum(lengths)
                mirrored += 2*s
                if not args.summary:
                    print(f"{n:04d} PASS starter={s} suffix={tail} wait={piece} W={lengths[0]} B={lengths[1]} target={post}")
            except Exception as e:
                failures += 1
                print(f"{n:04d} FAIL {e!r}")
    for s, clan in enumerate(['K','k']):
        print(clan, f"suffix2={tally[s,2]} suffix4={tally[s,4]} paired={tally[s,2]+tally[s,4]}")
    for piece in ('knight','rook'):
        print(piece, f"suffix2={tally[piece,2]} suffix4={tally[piece,4]}")
    print(f"unique_parents={len(parents)} unique_targets={len(targets)}")
    print(f"normalized_games={games} normalized_plies={plies} additional_mirrored_k_games={mirrored}")
    print(f"rows={rows} paired={len(targets)} open={max(rows,3438)-len(targets)} failures={failures}")
    assert failures == 0 and rows == len(targets) == 3438
    assert [tally[s,2]+tally[s,4] for s in (0,1)] == [1718,1720]
    print("PASS all 3438 post-O-O targets paired; genuine vampires=0")


if __name__ == '__main__':
    main()
