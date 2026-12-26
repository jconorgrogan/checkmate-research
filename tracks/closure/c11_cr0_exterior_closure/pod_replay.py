"""Independent python-chess replay of Pod B records. C11 is cwd."""
from c11_aggregate import frame,mirror,ref
from c11_verify import C,key,reached,rows,play,start,archives
from pathlib import Path
from collections import Counter
import json,subprocess
D=Path('turn2')
P=[Path(f'pod_b_shards/c{i:02}/out') for i in range(7,11)]
def physical(b,t):
    i=frame(b)
    return mirror[i] if int(t) else i
def edge(t,h,m,x):
    b=C.Board(h)
    reached(b,t)
    assert b.turn==C.WHITE
    assert key(play(b,m))==x and b.is_valid() and not b.has_legal_en_passant()
    return b
def games():
    result=[]
    for row in list(rows('proofs_full.tsv'))+list(rows(D/'mate.proofs')):
        i,t,h,m,x,a,q,r=row
        (D/'one.tsv').write_text('\t'.join(row)+'\n')
        subprocess.run(['./witnesses',D/'one.tsv',D/'game.tmp'],check=True,stdout=subprocess.PIPE)
        g=list(rows(D/'game.tmp'))
        if not g:print('assembly miss',i);continue
        assert len(g)==1 and g[0][:8]==row
        p=play(start(t),g[0][8]);o=play(start(1-int(t)),g[0][9])
        assert key(p)==h and key(o)==a
        assert key(play(p,m))==key(play(o,q))==x
        assert p.is_checkmate()==(m=='e5f7')
        result.append('\t'.join(g[0]))
    (D/'games.tsv').write_text('\n'.join(result)+'\n')
    return len(result)
def run():
    archives()
    ans=dict(engine=C.__version__,literal=games())
    print(ans,flush=True)
    examples={}
    for j,d in enumerate(P):
        for name in ['regression.tsv','prefixes.tsv']:
            assert (d/name).read_bytes()==Path('out',name).read_bytes()
        for f in sorted(d.glob('examples*.tsv')):
            tags=Counter()
            for tag,path,i,t,h,m,x,a,q in rows(f):
                b=play(start(t),path)
                assert key(b)==h
                assert (physical(b,t) if j else frame(b))==int(i)
                z=edge(t,h,m,x)
                if tag=='0':assert z.ep_square is not None
                if tag=='5':assert z.is_check()
                y=C.Board(a);reached(y,1-int(t))
                assert key(play(y,q))==x and y.is_valid()
                tags[tag]+=1
            examples[str(f)]=sum(tags.values())
    ans['examples']=examples
    print(examples,flush=True)
    rules=Counter()
    for rule,i,t,h,m,x,a,q in rows(P[1]/'rules.tsv'):
        assert physical(C.Board(h),t)==int(i)
        edge(t,h,m,x)
        b=C.Board(a);reached(b,1-int(t));assert key(play(b,q))==x
        rules[rule]+=1
    ans['rules']=rules
    print(rules,flush=True)
    returns=set(map(tuple,rows(P[0]/'returns_full.tsv')))
    assert len(returns)==70500
    counts=Counter();seen=set();sublists=[set() for _ in range(3)]
    for i,t,h,m,x,a,q,b,r,clear in rows(P[3]/'returns.tsv'):
        i=int(i);row=(t,h,m,x)
        assert row in returns and row not in seen and m in ('g3h4','b3a4')
        u=C.Board(h);fid=frame(u)
        assert (mirror[fid] if int(t) else fid)==i
        if fid<=4218:sublists[0].add(row)
        if 4219<=i<=8437:sublists[1].add(row)
        if 8438<=i<=12656:sublists[2].add(row)
        z=edge(t,h,m,x);assert not z.is_checkmate() and z.ep_square is None
        for side,base,line in [(int(t),a,q),(1-int(t),b,r)]:
            p=C.Board(base);reached(p,side)
            first,wait,cap,*tail=line.split()
            assert first==('h2g3' if m=='g3h4' else 'a2b3') and cap==m
            play(p,first+' '+wait)
            if side==int(t):assert key(p)==h
            assert key(play(p,' '.join([cap]+tail)))==x and p.ep_square is None
        z.ep_square=C.Move.from_uci(m).to_square-8
        assert z.is_valid() and not z.has_legal_en_passant()
        assert key(play(z,clear))==x and z.ep_square is None
        seen.add(row);counts[i]+=1
    assert seen==returns and all(counts[i]==v[10] for i,v in enumerate(ref))
    for j,s in enumerate(sublists):
        f=P[j]/('returns_shard1.tsv' if not j else 'returns.tsv')
        assert Counter(map(tuple,rows(f)))==Counter(s)
    ans.update(returns=len(seen),return_mates=0,shard_returns=list(map(len,sublists)))
    print('returns',len(seen),flush=True)
    dp=set()
    for i,t,h,m,raw,x in rows(P[3]/'dp.tsv'):
        assert physical(C.Board(h),t)==int(i)
        z=edge(t,h,m,x)
        assert raw==' '.join(z.fen(en_passant='fen').split()[:4]) and x!=raw
        assert (int(i),int(t)) not in dp
        dp.add((int(i),int(t)))
    assert dp=={(i,t) for i,v in enumerate(ref) for t in [0,1] if v[7+t]}
    ans['dp_samples']=len(dp)
    raw=Counter()
    for kind,i,t,h,m,x,a,q in rows(P[3]/'raw.tsv'):
        assert physical(C.Board(h),t)==int(i)
        z=edge(t,h,m,x)
        p=C.Board(a)
        if kind=='cycle':assert key(p)==x and p.ep_square is not None
        else:reached(p,1-int(t))
        assert key(play(p,q))==x and (p.ep_square is not None)==(kind=='A+')
        raw[kind]+=1
    ans['raw']=raw
    (D/'replay.json').write_text(json.dumps(ans,indent=2)+'\n')
    print(ans)
if __name__=='__main__':run()
