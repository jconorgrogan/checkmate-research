from audit import *
import re
f=Path('follow.log').read_text()
rows=re.findall(r'double (True|False) (\d+) (\d+) (\d+)',f)
q=re.findall(r'quiet (\d+) residual (\d+) ',f)
assert len(q)==len(rows)==16 and all(int(x)==0 for _,x in q)
assert 'open ' not in f and f.count('still no return Counter()')==2
print('double direct domain, exceptions, quiet',sum(int(x[2]) for x in rows),sum(int(x[3]) for x in rows),sum(int(x[0]) for x in q))
print('summary by file, W/B starter',[(i[:],j[0]) for i,j in zip(rows,q)])
print('both push colors',2*sum(int(x[2]) for x in rows))
r=list(csv.DictReader(open('ledger.tsv'),delimiter='\t'))
print('A05',len(r),Counter((x['mate'],x['castles']) for x in r if 'FIVE' in x['first_stop']))
print('A05 stop epochs',Counter(next(j for j,h in enumerate(map(int,x['epochs'].split(','))) if sum(int(k)+1 for k in x['epochs'].split(',')[:j])+h>=int(x['first_stop'][1:].split(',')[0])) for x in r if 'FIVE' in x['first_stop']))
print('G0 sums',29+32,26+32,1+26+29,9+29+1,149-39,150-39,2*25452174)
print('thresholds',[(k,150-8*k) for k in range(1,5)],[(d,149-d,150-d) for d in [1,2,4,5,9,11,13]])
print('captures',Counter(x.split()[1] for x in open('captures.log') if x.startswith('DIFF')))
print('C04',len(open('c04.tsv').readlines()))
print('R5 arithmetic',8+18+120+13+8)
print('prefix tests')
for s in ['e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1','e2e4 e7e5 d2d4 d7d5 b1c3 b8c6 c1f4 c8f5 d1d2 d8d7 e1c1 e8c8']:
    b,r,e,cs,t=play(s);print(s,b.fen(),r,e,cs)
    p=stripseq(True,set('KQkq')-set(cs))+s.split()
    z,r,e,d,_=play(p);assert d==cs and z.board_fen()==b.board_fen() and not z.castling_rights
    print('reduced',z.fen(),r,e,d)
    p=stripseq(True,cs[:1])+s.split()
    z=initial(True)
    for u in p:
        if not z.is_legal(c.Move.from_uci(u)):break
        z.push_uci(u)
    assert u in ('e1g1','e1c1') and not z.is_legal(c.Move.from_uci(u))
    print('illegal premature spend',u,z.fen())
b,r,e,cs,_=play('d2d3 b7b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1')
print('A3',b.fen(),r,e,cs)
assert b.is_attacked_by(False,c.B1) and b.piece_at(c.A2)==c.Piece(c.PAWN,False)
for d in [0,1]:
    x='b1a3 b8a6 a1b1 a8b8 a3c4 a6c5 c4b6 c5b3 b6a8 b3a1 g1f3 g8f6 f3d4 f6d5 '+d*'d4e6 d5f6 e6f8 f6d5 f8e6 d5f6 e6d4 f6d5 '+'d4c6 d5c3 c6a5 c3a4 a5c4 a4c5 c4b6 c5b3 c2b3 a7b6 a2a3'
    b,r,e,cs,_=play(x)
    print('seal',b.fen(),r,e,x)
    assert b.is_legal(c.Move.from_uci('e8g8'))==bool(d)
b,r,e,cs,_=play(x+' e8g8 g2g3 h7h6 f1g2 h6h5 e1g1')
print('both',b.fen(),r,e,cs)
assert cs==['k','K']
print('slack arithmetic',60+89,60+90,149-14,150-14)
assert len(r:=list(csv.reader(open('proofs.tsv'),delimiter='\t')))==3072
assert len(list(open('ra2.games')))==704
print('R3, N3',sum(x[0] in ('R3','N3') for x in r))
