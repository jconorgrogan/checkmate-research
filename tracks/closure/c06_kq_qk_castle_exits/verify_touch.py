from verify import *
roots=list(rows(S/'out/open.tsv'))
lineage=Counter();bits=Counter();expected=set()
for i,(d,v,_,k) in enumerate(roots,1):
    p=board(k);s=int(v)-1
    for a in list(p.legal_moves):
        if p.is_castling(a):expected.add(('frontier',s,k,a.uci()))
        p.push(a)
        if cr(p)==9:
            for m in p.generate_castling_moves():lineage[i,a.uci(),key(p),m.uci()]+=1
        p.pop()
events(O/'roots2.tsv',expected)
for b,i,x,k,m,y,base,path in rows(O/'long.tsv'):
    i=int(i)
    assert lineage[i,x,k,m]==1
    castle(k,m,y,int(roots[i-1][1])-1)
    assert key(play(board(base),path))==y
    bits[i,x,k,m]|=int(b)
assert bits.keys()==lineage.keys() and set(bits.values())=={3}
print('immediate children',len(bits),'two bits each')
q=Path('../c01_kq_qk_exact/out/recheck.tsv')
if q.exists():
    for src,r in zip(roots,list(rows(q))[1:],strict=True):
        assert src[:2]==r[:2] and src[3]==r[2]
        if r[3]=='3':assert key(play(board(r[6]),r[7]))==src[3]
        else:assert r[3]==r[1] and r[4]==r[5]
    print('C1 recheck rows and paired suffix OK')
