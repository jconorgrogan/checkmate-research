"""Decode the restored Kk ledger as bit planes. No producer libraries."""
from collections import Counter
from pathlib import Path
import gzip
import struct
import chess

ROOT = Path(__file__).resolve().parents[3]
A = ROOT / 'tracks/phase3/a01_kk_clan/out'


def check(condition, context):
    if not condition:
        raise ValueError(context)


def scan():
    check(chess.__version__ == '2.0.0', chess.__version__)
    classes = {}
    for row in (A/'classes.tsv').read_text().splitlines()[1:]:
        code, name, depth = row.split('\t')
        classes[int(code) << 8] = name+'.d'+depth
    counts = Counter()
    castles = Counter()
    seen = set()
    b = chess.Board(None)
    rights = chess.BB_H1 | chess.BB_H8
    rec = struct.Struct('<5Q')
    with gzip.open(A/'leaks.bin.gz') as stream, (A/'leaks.tsv').open() as preview:
        next(preview)
        while block := stream.read(rec.size * 32768):
            for i, (x,y,z,w,tag) in enumerate(rec.iter_unpack(block)):
                n = len(seen)
                seen.add(block[40*i:40*i+32])
                check(len(seen) == n+1 and tag in classes and not x&y&z, n)
                b.turn = bool(w & 16)
                b.occupied = x|y|z
                b.occupied_co[1] = w|16
                b.occupied_co[0] = b.occupied ^ (w|16)
                b.pawns = x & ~(y|z)
                b.knights = y & ~(x|z)
                b.bishops = x&y
                b.rooks = z & ~(x|y)
                b.queens = z&x
                b.kings = z&y
                b.castling_rights = rights
                check(not w & ~b.occupied and b.is_valid() and not b.is_checkmate(), n)
                counts[classes[tag], b.turn] += 1
                castles[b.turn] += sum(1 for _ in b.generate_castling_moves())
        for row in preview:
            name, depth, men, pawns, _, fen, _, _ = row.split('\t')
            b = chess.Board(fen)
            key = struct.pack('<4Q', b.pawns|b.bishops|b.queens, b.knights|b.bishops|b.kings,
                              b.rooks|b.queens|b.kings, b.occupied_co[1] ^ (0 if b.turn else 16))
            check(key in seen and b.epd()==fen and b.castling_rights==rights and
                  (int(men), int(pawns)) == (b.occupied.bit_count(), b.pawns.bit_count()), row)
    for line in (A/'close_open_leaks.tsv').read_text().splitlines()[1:]:
        name,depth,turn,mate,ep,locks,fen = line.split('\t')
        b = chess.Board(fen)
        check(b.is_valid() and b.epd()==fen and not b.is_checkmate() and
              b.castling_rights == rights and not b.ep_square and mate==ep=='0', line)
        key = struct.pack('<4Q', b.pawns|b.bishops|b.queens, b.knights|b.bishops|b.kings,
                          b.rooks|b.queens|b.kings, b.occupied_co[1] ^ (0 if b.turn else 16))
        check(key not in seen and turn == ('WTM' if b.turn else 'BTM'), line)
        seen.add(key)
        counts['new/'+name+'.d'+depth,b.turn] += 1
        castles[b.turn] += sum(1 for _ in b.generate_castling_moves())
    expected = Counter()
    for prefix,file in [('', 'summary.tsv'), ('new/', 'close_open_summary.tsv')]:
        for line in (A/file).read_text().splitlines()[1:]:
            name,w,k,total,p = line.split('\t')
            if '.d' in name:
                expected[prefix+name,True] = int(w)
                expected[prefix+name,False] = int(k)
    check(expected==counts and len(seen)==3361230, (counts-expected,expected-counts,len(seen)))
    check(castles=={True:440913,False:440746},castles)
    print('Kk verified',len(seen),'unique and valid, 0 mates, 0 EP. Castles W/B',castles[True],castles[False])


if __name__ == '__main__':
    scan()
