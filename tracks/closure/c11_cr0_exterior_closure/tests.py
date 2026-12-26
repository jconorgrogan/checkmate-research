"""Adversarial replay and exhaustive-mode unit tests on local fixtures."""
from c11_exact import *
from c11_aggregate import mirror,ref,frame,check_frame
import subprocess
from pathlib import Path
from c11_verify import S
D=Path(__file__).parent
def step(b,m):
    z=play(b.copy(stack=False),m)
    assert any(key(p)==key(b) and v.uci()==m for p,v in parents(z)),(b,m)
    return z
for line in ('e2e4 a7a6 e4e5 d7d5 e5d6','e2e4 a7a6 e4e5 d7d5 g1f3','f2f3 e7e5 g2g4 d8h4'):
    b=start(0)
    for m in line.split():b=step(b,m)
assert b.is_checkmate()
mate=key(b)
for promotion in 'qrbn':
    step(C.Board('1r5k/P7/8/8/8/8/8/4K3 w - -'),'a7b8'+promotion)
    step(C.Board('7k/P7/8/8/8/8/8/4K3 w - -'),'a7a8'+promotion)
# Force a synthetic negative to check terminal handling only.
for fen,n in [(mate,1),('7k/5K2/6Q1/8/8/8/8/8 b - -',0)]:
    graph=forward(fen,0,set(),lambda *args:(None,1))
    assert graph['mates']==n and graph['states'][fen]['terminal']
b=play(start(0),'f2f3 e7e5 g2g4')
known={key(play(b.copy(),m.uci())) for m in b.legal_moves}
g=forward(key(b),0,known,lambda *args:(None,1))
assert len(g['states'])==1 and set(g['cuts'])==known and g['cuts'][mate]['mate']
z=key(play(start(0),'e2e4'))
ans,n=opposite(z,0)
assert ans and key(play(C.Board(ans[0]),ans[1]))==z
for r in ref:
    check_frame(r[:11]+[0,0,r[5]+r[6],0,0])
    j=mirror[r[0]]
    v=r[:11]+[0,0,r[5]+ref[j][6],0,0,j]
    v[4:9:2]=ref[j][4:9:2]
    check_frame(v)
i,t,h,m,x=next(rows('out/open.tsv'))
assert frame(C.Board(h))==int(i)
with open('generic.tsv','w') as o:
    print('move','starter','parent_fen','target',sep='\t',file=o)
    print(m,'black' if int(t) else 'white',C.Board(h).fen(),x,sep='\t',file=o)
    print(''.join(C.square_name(C.square_mirror(v)) for v in [C.Move.from_uci(m).from_square,C.Move.from_uci(m).to_square]),1-int(t),key(C.Board(h).mirror()),key(C.Board(x).mirror()),sep='\t',file=o)
with open('examples_in.tsv','w') as o:
    for row in rows(S/'out/examples.tsv'):
        if len(row)==9:print(*row[2:7],sep='\t',file=o)
for f in ['generic','examples_in','flips']:
    subprocess.run(['./c11_solver',f+'.tsv',f+'.proofs'],check=True)
    print(f,verify(f+'.tsv',f+'.proofs'))
print('tests passed')
