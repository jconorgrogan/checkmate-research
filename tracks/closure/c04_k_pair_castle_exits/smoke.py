"""Round-trip generated non-Core examples through all three input formats."""
from pathlib import Path
import sys
import subprocess
from tempfile import TemporaryDirectory
import chess
import struct
import json

HERE = Path(__file__).resolve().parent


def encode(p):
    a = p.pawns|p.bishops|p.queens
    b = p.knights|p.bishops|p.kings
    c = p.rooks|p.queens|p.kings
    w = p.occupied_co[chess.WHITE] ^ (0 if p.turn else chess.BB_E1)
    assert not p.has_legal_en_passant()
    return struct.pack('<5Q',a,b,c,w,512*int(p.is_legal(chess.Move.from_uci('e1g1'))))


def main():
    if not __debug__:
        sys.exit('Use assertions')
    # S2 certificates.tsv row 1, extended by legal moves beyond the Core.
    base = chess.Board('1rbqkbr1/pppppppp/8/2n2n2/2N2N2/8/PPPPPPPP/R1BQK2R w K -')
    with TemporaryDirectory() as t:
        tmp = Path(t)
        tsv, fen, binary = [tmp/('sample.'+ext) for ext in ('tsv','fen','bin')]
        with tsv.open('w') as table, fen.open('w') as text, binary.open('wb') as data:
            print('starter\tclass\tfen',file=table)
            for x,y in [('b2b3','a7a6'),('d2d4','h7h6'),('e2e3','a7a6'),('a2a3','b7b6')]:
                q=base.copy()
                for move in (x,y):
                    q.push_uci(move)
                    print(0,'exterior',q.fen(),sep='\t',file=table)
                    print(q.fen(),file=text)
                    data.write(encode(q))
                print(1,'exterior',q.mirror().fen(),sep='\t',file=table)
                print(q.mirror().fen(),file=text)
        targets=[]
        for source, count in [(tsv,8),(fen,8),(binary,4)]:
            print(source.name,flush=True)
            out = tmp/(source.name+'.jsonl')
            subprocess.run([sys.executable,str(HERE/'exits.py'),str(source),'-o',str(out)],check=True)
            rows = [json.loads(r) for r in out.read_text().splitlines()]
            assert len(rows)==count and all(r['strategy'].startswith('exterior') or r['strategy']=='paired-parent' for r in rows)
            targets.append({r['target'] for r in rows})
        assert targets[0]==targets[1]==targets[2] and len(targets[0])==4
        print('PASS four distinct exterior targets across TSV, FEN and binary')
        # A deliberately too-small budget must produce a flagged unresolved row.
        source=tmp/'limited.fen'
        source.write_text(fen.read_text().splitlines()[1]+'\n')
        out=tmp/'limited.jsonl'
        run=subprocess.run([sys.executable,str(HERE/'exits.py'),str(source),'-o',str(out),'--budget','1'])
        assert run.returncode==1 and json.loads(out.read_text())['status']=='unresolved'
        print('PASS budget miss is unresolved and returns status 1')


if __name__=='__main__':
    main()
