"""Reconcile C1's final bundle, certificates and literal castling ledger."""
from ingest import load,split
from verify import *
import hashlib
C=Path('../c01_kq_qk_exact/out')
targets={(9,'e1g1'):8,(9,'e8c8'):1,(6,'e8g8'):2,(6,'e1c1'):4}
def inputs():
    files={}
    for row in (C/'SHA256SUMS').read_text().splitlines():
        sha,name=row.split()
        assert name not in files and Path(name).name==name
        with (C/name).open('rb') as f:assert hashlib.file_digest(f,'sha256').hexdigest()==sha,name
        files[name]=sha
    assert len(files)==22 and files['mixed.bin']=='1eaab507ce5fd0568a5800f9062f6f7d9182fad0ec5a0a6f101bb423fc186d86'
    assert not (C/'open.tsv').read_bytes()
    print('C1 hashes OK',len(files),'open 0')
    tab={}
    for a,g,w,b,t,p in list(rows(C/'summary.tsv'))[1:]:
        a,w,b,t,p=map(int,(a,w,b,t,p))
        assert w+b==t and t%2==p and (a,g) not in tab
        tab[a,g]=(w,b)
    for a,n in ((9,1477078276),(6,1477078098)):
        assert sum(tab[a,'LEGAL'])==n and tab[a,'mates']==(0,0)
        for i in range(2):
            val=lambda g:tab[a,g][i]
            assert val('RAW')==val('LEGAL')+val('D')-val('active')+val('A+')-val('A-')
            assert val('core')==sum(val(g) for g in ('v4','patch','v5','historical_s0'))
            assert val('LEGAL')==val('core')-val('historical_s0')+sum(val('depth'+str(d)) for d in range(8))
    return tab
def difference():
    new=load([C/'mixed.bin']);old=load([O/'baseline.bin']);added=split(old,new)
    assert all(new[k]==v for k,v in old.items())
    assert len(added)==136 and b''.join(added)==(O/'delta.bin').read_bytes()==(O/'branch.bin').read_bytes()
    return {r[:33] for r in added}
def branches():
    sources={key(b):(s,d) for b,s,d in binary(O/'delta.bin')}
    assert Counter(sources.values())=={(0,2):16,(1,2):16,(0,3):52,(1,3):52}
    original={r[3] for r in rows(S/'out/open.tsv')}
    for d,v,k,mask,_,_,b,line in list(rows(C/'recheck.tsv'))[1:]:
        original.remove(k)
        if d=='2':assert mask==v and sources[k]==(int(v)-1,2)
        else:assert d=='6' and mask=='3' and key(play(board(b),line))==k and k not in sources
    assert not original
    edges=set();counts=Counter()
    for k in sources:
        p=board(k)
        for mv in list(p.legal_moves):
            p.push(mv)
            if cr(p)==9:edges.add((k,mv.uci(),key(p)))
            p.pop()
    for d,v,k,u,y,mask,core,n,b,line in list(rows(C/'branches.tsv'))[1:]:
        edges.remove((k,u,y))
        assert sources[k]==(int(v)-1,int(d))
        if mask=='3':assert key(play(board(b),line))==y and y not in sources
        else:assert mask==v and sources[y]==(int(v)-1,int(d)+1)
        counts[d,mask=='3']+=1
    assert not edges and counts=={('2',True):472,('2',False):104,('3',True):2368}
    routes=Counter()
    for b,line,y in rows(C/'routes.tsv'):
        assert key(play(board(b),line))==y
        routes[y]+=1
    assert len(routes)==136 and set(routes.values())=={2}
    assert routes.keys()<={r[4] for r in rows(C/"branches.tsv") if r[5]=="3"}
    print('33 rechecks, preserving edges',counts,'routes',sum(routes.values()))
def packed(b,d,s=0):
    return struct.pack('<5Q',b.pawns|b.bishops|b.queens,b.knights|b.bishops|b.kings,b.rooks|b.queens|b.kings,
        b.occupied_co[True]^int(not b.turn)*16,d*512+s*256+((b.ep_square+1) if b.ep_square is not None else 0))
def sparse(tab,added):
    cert={};proof=Counter()
    for name in ('ext','delta'):
        for group,s,k,m,y,r,base,line in rows(O/(name+'.final.tsv')):
            if group=='frontier':continue
            assert r!='open' and k not in cert and line
            end=play(board(base),line)
            assert end.ep_square is None and key(end)==y
            cert[k]=int(s),m,y
            proof[r]+=1
    print('sparse opposite suffixes',proof)
    sources=iter(rows(C/'castle_sources.tsv'));next(sources)
    files=[(C/(g+'.bin')).open('rb') for g in ('Kq','Qk')]
    ts=[iter(rows(C/(g+'.tsv'))) for g in ('Kq','Qk')]
    for t in ts:next(t)
    counts=Counter();ep=Counter();ex=Counter();active=Counter();depth=Counter();inc=Counter()
    for b,s,d in binary(C/'mixed.bin'):
        a=6 if s else 9
        z=b.mirror() if s else b
        assert files[s].read(40)==packed(z,d)
        dep,k,pk,u=next(ts[s])
        assert dep==str(d) and k==key(z)
        counts[a,d,int(not z.turn)]+=1
        if z.ep_square is not None:ep[a,int(not z.turn)]+=1
        tag=packed(b,d)[:33]
        fresh=tag in added
        if fresh:
            added.remove(tag)
            assert key(play(board(pk),u))==k and not z.is_checkmate() and z.is_valid()
        for m in b.generate_castling_moves():
            es,em,ey=cert.pop(key(b))
            assert es==s and em==m.uci()
            ml=c.Move(m.from_square^56,m.to_square^56) if s else m
            assert z.is_legal(ml) and z.is_castling(ml) and not z.is_capture(ml)
            target=z.copy(stack=False);target.push(ml)
            assert target.ep_square is None and not target.is_checkmate() and target.is_valid()
            assert key(target)==key(board(ey).mirror() if s else board(ey))
            move=ml.uci()
            assert cr(target)==targets[a,move] and target.turn!=z.turn
            assert next(sources)==[str(a),str(d),k,move,key(target)]
            ex[a,move]+=1
            depth[a,move,d]+=1
            if fresh:inc[a,move]+=1
            if z.ep_square is not None:active[a,move]+=1
    assert not added and not cert and next(sources,None) is None
    for t,f in zip(ts,files):
        assert next(t,None) is None and not f.read(1)
        f.close()
    for a in (9,6):
        for d in range(8):assert tuple(counts[a,d,t] for t in range(2))==tab[a,'depth'+str(d)]
        assert tuple(ep[a,t] for t in range(2))==tab[a,'active']==tab[a,'historical_s0']
    assert [ex[k] for k in targets]==[37582,52,37573,52] and [inc[k] for k in targets]==[8,52,8,52]
    print('sparse',sum(counts.values()),'by turn and depth',sorted(counts.items()))
    print('castle_sources.tsv',sum(ex.values()),ex,'added',inc,'active',active,'mates 0 failures 0')
    print('by depth',sorted(depth.items()))
    return ex,active
if __name__=='__main__':
    tab=inputs()
    added=difference()
    branches()
    ex,active=sparse(tab,added)
    with (O/'sparse_counts.tsv').open('w') as f:
        for k,t in targets.items():print(*k,t,ex[k],active[k],sep='\t',file=f)
