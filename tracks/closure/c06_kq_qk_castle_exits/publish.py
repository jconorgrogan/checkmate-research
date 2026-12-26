"""Combine disjoint source contributions only after reconciliation and replay."""
from reconcile_final import *
tab=inputs()
dense=Counter();rest=Counter()
for a,g,w,b,m,n,paired,remaining in list(rows(O/'core.tsv'))[1:]:
    a=int(a)
    assert (int(w),int(b))==tab[a,g.lower()]
    assert int(n)==int(paired)+int(remaining) and (a,m) in targets
    dense[a,m,g]+=int(n)
    rest[a]+=int(remaining)
for g,s,k,m,y,rule,base,line in rows(O/'dense.final.tsv'):
    a,u=(6,'e8g8') if s=='1' else (9,'e1g1')
    assert rule!='open' and m=='e1g1' and line
    b=play(board(base),line)
    assert b.ep_square is None and key(b)==y
    if g=='V5':dense[a,u,g]+=1
    else:
        assert g=='rest'
        rest[a]-=1
assert rest==Counter()
assert 'forward and inverse agree 31144 residuals' in (O/'core.log').read_text()
assert (O/'final.check').read_text().splitlines()[-3:]==[
    f'out/{name}.final.tsv rows {count} open 0' for name,count in [('dense',31784),('ext',75155),('delta',120)]]
sparse={(int(a),m):(int(t),int(n),int(ep)) for a,m,t,n,ep in rows(O/'sparse_counts.tsv')}
assert sparse.keys()==targets.keys()
rd=[list(map(int,r)) for r in rows(O/'raw_dense.tsv')]
rs=[list(map(int,r)) for r in rows(O/'raw_sparse.tsv')]
legal=[];raw=[]
for s,a in enumerate((9,6)):
    d,e=rd[s],rs[s]
    for i in range(2):
        # Double counts use arrival turn. Raw dash additions use the current turn.
        assert d[i]+e[i]==tab[a,'D'][1^s^i]
        assert e[4+i]==tab[a,'A+'][s^i] and tab[a,'A-'][i]==0
    for j,m in enumerate(('e8g8','e1c1') if s else ('e1g1','e8c8')):
        t,n,ep=sparse[a,m]
        assert t==targets[a,m]
        v,p,h=[dense[a,m,g] for g in ('V4','patch','V5')]
        assert v+p==(0 if j else d[3]) and h==(0 if j else 320)
        core=v+p+h+ep
        total=core+n-ep
        legal.append([a,m,t,v,p,h,ep,core,n-ep,total,total,0])
        doubles=(0 if j else d[2])+e[2+j]
        plus=e[6+j]
        r=total+doubles-ep+plus
        raw.append([a,m,t,total,doubles,ep,plus,0,r,r,0])
assert [r[-2] for r in legal]==[242176682,52,242177209,52]
assert [r[-2] for r in raw]==[1439656822,140,1439654356,140]
assert sum(r[-2] for r in legal)==484353995 and sum(r[-2] for r in raw)==2879311458
for name,header,records in [
    ('totals','cr uci target V4 patch V5 EP core exterior_ex_EP legal paired open',legal),
    ('raw_totals','cr uci target LEGAL D active A+ A- RAW paired open',raw)]:
    path=O/(name+'.tsv')
    tmp=path.with_suffix('.tmp')
    with tmp.open('w') as f:
        print(*header.split(),sep='\t',file=f)
        for r in records:print(*r,sep='\t',file=f)
    tmp.replace(path)
    print(path,'paired',sum(r[-2] for r in records),'open 0 mates 0')
