"""Verify C4 proof hashes, the C3 binary index and the combined exit census."""
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path
import struct
import sys

import chess

HERE = Path(__file__).resolve().parent
C3 = HERE.parent / 'c03_k_pair_exact/out'
S2 = HERE.parents[1] / 'phase5/s02_k_pair/out'
REFERENCE = {
    'certificates.jsonl': 'f0c9a4f8139fd0be94b9c4359f1d06eb0a464210257046063f55d8ed7543cff7',
    'replay.log': '2d54b9df3a2ab238ffe886e843a93728dfbe06fda73e4c4a7c0bd9a2b546ecdc',
    'exterior_certificates.jsonl': '990a7858a7f781cec35fa7a69f5a8c82f2a8a8b16735e5f719ea9599c2586197',
    'exterior_replay.log': '6de41c1b75f32422bfa06250596bba3836de4ebd0a565ffbf2250bd0c507ec64',
}


def verify(path, digest):
    assert path.is_file() and path.stat().st_size > 0
    assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, path.name
    print(digest, path.name, 'OK')


def table(path):
    with path.open() as f:
        return {r['cr']: {k: int(v) for k, v in r.items()}
                for r in csv.DictReader(f, delimiter='\t')}


def mirror(fen):
    return ' '.join(chess.Board(fen).mirror().fen(en_passant='legal').split()[:4])


def check_exterior(expected_count):
    block = struct.Struct('<5Q')
    binary = (C3/'exterior.bin').read_bytes()
    assert len(binary) == expected_count * block.size
    flagged = [(i, record) for i, record in enumerate(block.iter_unpack(binary)) if record[4] & 512]
    assert len(flagged) == 79804
    seen = [set() for _ in range(5)]
    counts = Counter()
    with (C3/'exterior_castles.tsv').open() as src, (HERE/'exterior_certificates.jsonl').open() as out:
        for row, ((i, (a, b, c, w, flags)), line, proof) in enumerate(zip(flagged, src, out, strict=True), 1):
            ident, cr, move, p, z = line.rstrip('\n').split('\t')
            s = (flags >> 8) & 1
            assert (cr, move) == (('4', 'e8g8') if s else ('1', 'e1g1'))
            assert int(ident) == i and (flags & 255) == 0 and not flags & 1024
            d = json.loads(proof)
            assert (row, i, int(cr), move, p, z, s) == tuple(d[k] for k in
                ('row', 'id', 'cr', 'move', 'parent', 'target', 'starter'))
            np, nz = (mirror(p), mirror(z)) if s else (p, z)
            for keys, value in zip(seen, (i, p, z, np, nz), strict=True):
                assert value not in keys
                keys.add(value)
            pos = chess.Board(None)
            pos.pawns, pos.knights, pos.bishops = a & ~(b|c), b & ~(a|c), a & b
            pos.rooks, pos.queens, pos.kings = c & ~(a|b), a & c, b & c
            pos.occupied = a|b|c
            pos.occupied_co[chess.WHITE] = w | chess.BB_E1
            pos.occupied_co[chess.BLACK] = pos.occupied ^ pos.occupied_co[chess.WHITE]
            pos.turn = bool(w & chess.BB_E1)
            pos.castling_rights = chess.BB_H1
            assert pos.is_valid() and ' '.join(pos.fen().split()[:4]) == np
            counts[cr] += 1
    assert counts == {'1': 39902, '4': 39902}
    print('distinct IDs, parents, targets, normalized parents, normalized targets', *map(len, seen))
    print('C3 binary records', expected_count, 'flagged O-O records matched', len(flagged))
    return counts, seen[-1]


def main():
    if not __debug__:
        sys.exit('Assertions required')
    for line in (C3/'SHA256SUMS').read_text().splitlines():
        digest, name = line.split()
        verify(C3/name, digest)
    for name, digest in REFERENCE.items():
        verify(HERE/name, digest)
    verify(S2/'castle_open.tsv', '9532a0d2399a84e013a7f946c97898393011444102f7c194f7d1a3e2b8165af7')
    assert (C3/'core.tsv').read_bytes() == (S2/'core.tsv').read_bytes()
    result = json.loads((C3/'result.json').read_text())
    assert result['fixed_mask_closed']
    summary = table(C3/'summary.tsv')
    assert summary == result['no_prior_castle']
    exterior, targets = check_exterior(result['status']['expanded'])
    pending = (S2/'castle_open.tsv').read_text().splitlines()
    assert Counter(pending) == Counter((C3/'castle_open.tsv').read_text().splitlines())
    core = [json.loads(l) for l in (HERE/'certificates.jsonl').read_text().splitlines()]
    assert pending == [str(d['starter'])+'\tcore\t'+d['parent'] for d in core]
    assert len(pending) == len(set(pending)) == 3438
    assert targets.isdisjoint(d['target'] for d in core)
    for file, status, total in [('replay.log', 'PASS all 3438', 3438),
                                ('exterior_replay.log', 'PASS exterior paired=79804', 79804)]:
        lines = (HERE/file).read_text().splitlines()
        assert lines[-1].startswith(status) and sum(' PASS ' in l for l in lines) == total
        assert not any(' FAIL ' in l for l in lines)
    counts = Counter('4' if d['starter'] else '1' for d in core)
    old = table(S2/'core.tsv')
    grand = 0
    print('cr core_previously_paired core_C4 core_total exterior_C4 combined')
    for cr in ('1', '4'):
        d = summary[cr]
        assert d['core_castle_open'] == counts[cr] and d['ext_castles'] == exterior[cr]
        assert d['mates'] == d['open'] == d['hard'] == old[cr]['mates'] == 0
        assert d['core_paired'] + counts[cr] == d['core_castles'] == old[cr]['castles']
        total = d['core_castles'] + exterior[cr]
        grand += total
        print(cr, d['core_paired'], counts[cr], d['core_castles'], exterior[cr], total)
    assert grand == 821441947
    print('PASS Core + exterior', grand, '/', grand, 'paired')


if __name__ == '__main__':
    main()
