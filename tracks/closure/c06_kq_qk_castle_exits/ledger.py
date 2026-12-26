"""Compile literal White-only baseline counts. Frontier probes stay separate."""
from verify import *
proofs=Counter()
depth={}
bydepth=Counter()
for g,s,k,m,y,r,*_ in rows(O/'ext.final.tsv'):
    if g=='frontier':continue
    assert r!='open'
    p=board(k);s=int(s)
    assert p._transposition_key() not in depth
    depth[p._transposition_key()]=(g,s)
    proofs[s,g,r]+=1
for p,s,d in binary(O/'baseline.bin'):
    hit=depth.pop(p._transposition_key(),None)
    if hit:
        assert hit[1]==s
        bydepth[s,d,hit[0]]+=1
assert not depth
print('ledger',sorted(bydepth.items()))
with (O/'baseline_totals.tsv').open('w') as f:
 print('cr','uci','target','V4','patch','V5','EP','core','exterior_ex_EP','legal','paired','open',sep='\t',file=f)
 for s in (0,1):
    c=6 if s else 9
    a,b=[int(r[5]) for r in list(rows(O/'core.tsv'))[1:] if int(r[0])==c]
    v5=sum(g=='V5' and int(x)==s for g,x,*_ in rows(O/'dense.final.tsv'))
    ep,ext=[sum(n for (x,label,_),n in proofs.items() if x==s and label==g) for g in ('EP','exterior')]
    core=a+b+v5+ep;t=core+ext
    print(c,'e8g8' if s else 'e1g1',2 if s else 8,a,b,v5,ep,core,ext,t,t,0,sep='\t',file=f)
    print(c,'e1c1' if s else 'e8c8',4 if s else 1,*([0]*9),sep='\t',file=f)
