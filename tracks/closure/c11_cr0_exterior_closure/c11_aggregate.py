"""Fail-closed accounting. Pass one or more paths to frames_shardN.tsv.
Look for C11 evidence in cwd as proofs_shardN.tsv and residual_shardN.json."""
from itertools import product
from collections import Counter
from pathlib import Path
import sys,json
from c11_verify import rows,S,C,verify,key,reached,play
from c11_exact import forward,opposite

def inventory():
    for p in product(range(4),repeat=4):
        if p.count(2)+sum(x>=2 for x in p[2:])>2:continue
        if p.count(3)+sum(x>=2 for x in p[:2])>2:continue
        for q in product(range(2),repeat=2):
            for r in product(*(range((2,3,1,1)[x]) for x in p)):
                for k in product(*(range(x+1) for x in q)):
                    yield p,r,q,k
def mirrored(f):
    p,r,q,k=f
    return tuple((0,1,3,2)[x] for x in p[2:]+p[:2]),r[2:]+r[:2],q[::-1],k[::-1]
ordinal={x:i for i,x in enumerate(inventory())}
mirror=[ordinal[mirrored(f)] for f in ordinal]
ref=sorted([list(map(int,r)) for r in list(rows(S/'reference.tsv'))[1:]])
assert len(ordinal)==len(ref)==16875
for i,j in enumerate(mirror):
    assert mirror[j]==i and ref[i][0]==i and not ref[i][-1]
    assert ref[i][2]==ref[j][2],(i,j,ref[i],ref[j],list(ordinal)[i],list(ordinal)[j])

def frame(b):
    p=[];r=[];q=[];k=[]
    for c,h,u in [(True,0,8),(False,56,-8)]:
        k.append(int(b.king(c)==h+3));q.append(int(not b.pieces(C.QUEEN,c)))
        for f,d in ((0,1),(7,-1)):
            a=h+f
            pw=b.pieces(C.PAWN,c)
            s=0 if a+u in pw else 1 if a+2*u in pw else 2 if b.color_at(a) else 3
            p.append(s)
            rr=b.pieces(C.ROOK,c)
            r.append(0 if s>=2 or a in rr else 1 if a+d in rr else 2)
    return ordinal[tuple(p),tuple(r),tuple(q),tuple(k)]

def totals(data):
    s=list(map(sum,zip(*data)))
    return dict(frames=len(data),boards=s[2],reached=sum(s[3:5]),exits=sum(s[5:7]),
                dp=sum(s[7:9]),merge=s[9],returns=s[10],split=s[11],prepay=s[12],
                cover_hits=s[13],seeds=s[14],open=s[15])

def slice_data(path):
    parts={}
    for row in list(rows(path))[1:]:
        job,i,j,t,*v=map(int,row)
        assert j==mirror[i] and t in (0,1) and (i,t) not in parts
        assert v[2]==sum(v[6:]) and len(v)==11
        parts[i,t]=v
    data=[]
    for i,t in sorted(parts):
        if t:continue
        a,b=parts[i,0],parts[i,1]
        assert a[0]==b[0]
        data.append([i,ref[i][1],a[0],a[1],b[1],a[2],b[2],a[3],b[3]]+
                    [x+y for x,y in zip(a[4:],b[4:])]+[mirror[i]])
    assert len(parts)==2*len(data)
    return data

def check_frame(v):
    i=v[0]
    assert 0<=i<len(ref) and min(v)>=0 and len(v) in (16,17)
    a=ref[i];b=ref[mirror[i]]
    if len(v)==16:assert v[:11]==a[:11]
    else:
        assert v[-1]==mirror[i]
        assert v[:4]==a[:4] and v[5:9:2]==a[5:9:2] and v[4:9:2]==b[4:9:2]
    assert sum(v[5:7])==sum(v[11:16]) and v[11]<=sum(v[7:9])

def collect(paths):
    ledger={};extra={};pending=0;paired=0;observed_mates=0
    raw=set()
    for path in map(Path,paths):
        local=path.name=='slice.tsv'
        assert local or path.stem.startswith('frames')
        suffix='' if local else path.stem[6:]
        def file(stem,ext='.tsv'):return path.with_name(stem+suffix+ext)
        data=slice_data(path) if local else [list(map(int,r)) for r in list(rows(path))[1:]]
        assert data and all(len(v)==len(data[0]) for v in data)
        metrics=totals(data)
        if local:
            assert Counter(open(file('open')))==Counter(open(file('audit_open')))
            assert metrics['seeds']==sum(1 for _ in rows(file('seeds')))
        if not local:
            status=file('stats','.json')
            if not status.exists():status=file('status','.json')
            stats=json.loads(status.read_text())
            for name,n in metrics.items():
                if name in ('frames','reached','exits','dp','returns','open','seeds') or name in stats:
                    assert stats[name]==n,(name,n,stats.get(name))
            if 'both' in stats:assert stats['both']==2*metrics['exits']
            if 'frame_start' in stats:assert [r[0] for r in data]==list(range(stats['frame_start'],stats['frame_end']+1))
        for v in data:
            check_frame(v);i=v[0];assert i not in ledger
            ledger[i]=v
        counts=Counter()
        for i,t,h,m,x in rows(file('open')):
            b=C.Board(h);assert b.turn==C.WHITE and frame(b)==int(i)
            edge=(h,m)
            assert edge not in raw
            raw.add(edge)
            j=mirror[int(i)] if len(data[0])==16 and int(t) else int(i)
            counts[j]+=1
        assert counts==Counter({r[0]:r[15] for r in data})
        proof=Path('proofs'+suffix+'.tsv')
        if metrics['open'] and not proof.exists():
            pending+=metrics['open'];continue
        if metrics['open']:
            r=verify(file('open'),proof,True)
            observed_mates+=r['landing_mates']
            paired+=r['records']-r['rules']['OPEN']
            graphs=Path('residual'+suffix+'.json')
            if r['rules']['OPEN'] and not graphs.exists():
                pending+=r['rules']['OPEN'];continue
            if r['rules']['OPEN']:
                # Recompute every negative certificate. Never accept a list of
                # claimed vampires, or add overlapping descendant counts.
                known=set();roots=[]
                for i,t,h,m,x,a,q,rule in rows(proof):
                    if rule=='OPEN':roots.append((x,int(t)))
                    elif rule!='exact':known.update((x,key(C.Board(x).mirror())))
                g=json.loads(graphs.read_text());assert len(roots)==len(g)
                for (x,t),graph in zip(roots,g):
                    assert x in graph['states'] and graph==forward(x,t,known,opposite)
                    for z,v in graph['states'].items():
                        k=key(C.Board(z).mirror()) if t else z
                        extra[k]=v['mate']
    for i,a in ledger.items():
        if len(a)==16:continue
        j=mirror[i]
        if j in ledger:
            assert len(ledger[j])==17
            for k in (9,10):assert a[k]+ledger[j][k]==ref[i][k]+ref[j][k]
    ans=totals(list(ledger.values()))
    full=len(ledger)==16875
    if full:
        assert [ans[k] for k in ('boards','reached','exits','dp','returns')]==[2327464500,2079173445,28061184465,10120119148,70500]
    closed=full and not pending
    u=ans['reached']+len(extra) if closed else None
    return ans|dict(replayed_pairs=paired,unresolved=pending,observed_landing_mates=observed_mates,
                    exterior_unique=len(extra),complete_ledger=closed,
                    U_if_premises_verified=u,R_mod2_if_premises_verified=u%2 if closed else None,
                    U_mates_if_premises_verified=sum(extra.values()) if closed else None)
if __name__=='__main__':
    if len(sys.argv)<2:raise SystemExit('supply frames_shard*.tsv or out/slice.tsv')
    print(json.dumps(collect(sys.argv[1:]),indent=2))
