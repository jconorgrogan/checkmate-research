import chess as C
import csv
from collections import Counter
from pathlib import Path
from verify_branches import key,play
def run():
    with open('trial/last138.tsv') as f:
        data=list(csv.DictReader(f,delimiter='\t'))
    bases=set()
    for t in data:
        if t['mask']!='0' or t['uci'] not in ['h3g2','g2h3']:continue
        if t['uci']=='g2h3':source=t['source'];extra=''
        else:
            rr,=[r for r in data if r['child']==t['source'] and r['depth']=='2']
            source=rr['source'];extra=' c8h3 '+rr['uci']+' h3g2'
        base=C.Board(source)
        for i in [C.H7,C.H6,C.G8,C.B3,C.H3,C.C6]:base.remove_piece_at(i)
        for sq,pt in [(C.H8,'r'),(C.H7,'p'),(C.C8,'b'),(C.H2,'P'),(C.D7,'p'),(C.C6,'N'),(C.D4,'n'),(C.F5 if extra else C.H6,'N')]:
            base.set_piece_at(sq,C.Piece.from_symbol(pt))
        if extra:base.set_piece_at(C.D8,C.Piece.from_symbol('q'))
        for start in [False,True]:
            base.turn=start
            assert base.is_valid(),(base.fen(),base.status())
            s=('g2g3 ' if start else '')+'d7c6 '+('f5h6 d8d7 ' if extra else '')+('g3g4 ' if start else 'g2g4 ')+('d7f5' if extra else 'c8f5')+' h6g8 h7h6 g4g5 f5h7 g5g6 d4b3 g6h7 h8h7 h2h3'+extra
            p=base
            for u in s.split():
                if C.Move.from_uci(u) not in p.legal_moves:raise RuntimeError((s,u,p.fen(),t))
                p=play(p,u)
            assert key(p)==t['child'],(key(p),t)
            bases.add((key(base),s,t['child']))
    print(len(bases),'routes')
    Path('out/routes.tsv').write_text(''.join('\t'.join(r)+'\n' for r in sorted(bases)))
if __name__=='__main__':run()
