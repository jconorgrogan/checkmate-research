"""Stream a K/k ledger into the local solver and verify its full game witnesses."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import chess

HERE = Path(__file__).resolve().parent
DEFAULT = HERE.parent/'c03_k_pair_exact/out/exterior.bin'
FEN = re.compile(r'(?<!\S)((?:[1-8prnbqkPRNBQK]+/){7}[1-8prnbqkPRNBQK]+\s+[wb]\s+(?:[KQkq]+|-)\s+(?:-|[a-h][36]))(?=\s|$)')
OO = chess.Move.from_uci("e1g1")
REC = struct.Struct('<5Q')


def key(b):
    return ' '.join(b.fen(en_passant='legal').split()[:4])


def binary(path):
    # Turn and geometry are necessary independently of the stored castle bit.
    n = 0
    with path.open('rb') as f:
        while raw := f.read(REC.size*16384):
            for a,b,c,w,flags in REC.iter_unpack(raw):
                n += 1
                occ = a|b|c
                bit = bool(flags & 512)
                if not (w & chess.BB_E1) or occ & (chess.BB_F1|chess.BB_G1):
                    assert not bit, n
                    yield n, None, None, False
                    continue
                white = w | chess.BB_E1
                assert not (a & b & c or white & ~occ), n
                p = chess.Board(None)
                p.pawns, p.knights, p.bishops = a&~(b|c), b&~(a|c), a&b
                p.rooks, p.queens, p.kings = c&~(a|b), a&c, b&c
                p.occupied = occ
                p.occupied_co[chess.WHITE] = white
                p.occupied_co[chess.BLACK] = occ ^ white
                p.castling_rights = chess.BB_H1
                ep = (flags & 255)-1
                p.ep_square = ep if ep >= 0 else None
                assert ep < 0 or p.has_legal_en_passant(), n
                yield n, p, (flags>>8)&1, bit


def ledgers(path, column):
    if path.suffix == '.bin':
        yield from binary(path)
        return
    with path.open() as f:
        for n, raw in enumerate(f, 1):
            if not raw.strip() or raw.startswith('#'):
                continue
            hit = FEN.search(raw)
            cols = raw.strip().split('\t')
            if not hit:
                if any(c.lower() in ('fen','fen4','parent','parent_fen') for c in cols):
                    continue
                raise ValueError(f"line {n} has no FEN")
            board = chess.Board(hit[1])
            s = None
            if column is not None and column > 0:
                s = int(cols[column-1])
                assert s in (0,1), n
            elif column is None and len(cols)>=3 and cols[1].lower() in ('core','exterior','ext'):
                s = int(cols[0])
                assert s in (0,1), n
            yield n,board,s,None


def verify(seq, starter, parent, target, direct):
    b = chess.Board()
    b.turn = starter == 0
    moves = seq.split()
    assert moves
    for i, token in enumerate(moves):
        if direct and i == len(moves)-1:
            assert token == 'e1g1' and key(b) == parent
        b.push_uci(token)  # parse_uci checks legality, except null moves
        assert b.peek() and b.is_valid()
    assert not b.castling_rights and key(b) == target


def process(args, engine, out):
    stats = Counter()
    for n,p,starter,flag in ledgers(args.input,args.starter_col):
        stats['rows'] += 1
        if p is None:
            continue
        assert p.is_valid() and p.castling_rights in (chess.BB_H1,chess.BB_H8), n
        native_k = p.castling_rights == chess.BB_H8
        if native_k:
            p = p.mirror()
            if starter is not None:
                starter ^= 1
        legal = p.is_legal(OO)
        if flag is not None:
            assert legal == flag, (n,key(p))
        if not legal:
            continue
        stats['exits'] += 1
        parent = key(p)
        p.push(OO)
        assert p.is_valid() and not p.castling_rights and p.ep_square is None
        target = key(p)
        print(2 if starter is None else starter, parent, sep='\t', file=engine.stdin, flush=True)
        reply = engine.stdout.readline()
        if not reply:
            raise RuntimeError(f"solver terminated at row {n}")
        strategy,tail,s,w,b = reply.rstrip('\n').split('\t')
        s = int(s)
        record = dict(row=n,starter=None if s==2 else s,parent=parent,target=target,
                      strategy=strategy,suffix_plies=int(tail),white=w,black=b)
        if native_k:
            record['input_mirrored'] = True
        try:
            if starter is not None:
                assert starter == s, f"starter mismatch, expected {starter}, found {s}"
            if not w or not b:
                stats['open'] += 1
                record['status'] = 'unresolved'
            else:
                verify(w,0,parent,target,s==0)
                verify(b,1,parent,target,s==1)
                assert s in (0,1)
                stats['paired'] += 1
                stats[strategy] += 1
        except Exception as exc:
            record.update(status='failed',error=repr(exc))
            stats['failed'] += 1
        print(json.dumps(record), file=out)
        if 'status' in record:
            print(n,record['status'],strategy,parent,file=sys.stderr)
    print("chess="+chess.__version__, *(f"{k}={stats[k]}" for k in
          ('rows','exits','paired','open','failed','early','wait','exterior-loop','paired-parent')))
    assert stats['exits'] == stats['paired']+stats['open']+stats['failed']
    return int(bool(stats['open'] or stats['failed'] or not stats['rows']))


def main():
    if not __debug__:
        sys.exit("Assertions required. Remove -O.")
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('input',type=Path,nargs='?',default=DEFAULT)
    cli.add_argument('-o','--output',type=Path,default=Path('exits.jsonl'))
    cli.add_argument('--budget',type=int,default=3000,help='search expansion budget per stage')
    cli.add_argument('--starter-col',type=int,help='1-based TSV column with 0=White,1=Black in input orientation; 0 disables auto-detection')
    a = cli.parse_args()
    if a.budget<1 or (a.starter_col is not None and a.starter_col<0):
        cli.error("invalid budget or column")
    if not a.input.is_file() or not a.input.stat().st_size:
        cli.error(f"missing or empty input {a.input}")
    if not (HERE/'solver').exists():
        subprocess.run(['sh',str(HERE/'build.sh')],check=True)
    with a.output.open('x') as out, subprocess.Popen(
            [str(HERE/'solver'),str(a.budget)],text=True,stdin=subprocess.PIPE,
            stdout=subprocess.PIPE) as engine:
        code = process(a,engine,out)
        engine.stdin.close()
        if engine.wait():
            sys.exit("solver failed")
    return code


if __name__ == '__main__':
    sys.exit(main())
