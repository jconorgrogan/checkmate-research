"""Check the physical-ID complement and detect mixed shard conventions."""
from audit_shard1 import *
from verify import play
import sys

D=Path('physical')
if len(sys.argv)>1:
    worker,nworkers=map(int,sys.argv[1:3])
    multiplicity=Counter()
    for k,row in enumerate(rows(D/'seeds_shard1.tsv')):
        if k%nworkers!=worker:continue
        i,b,q=witness(row,physical=True)
        assert key(play(b,row[3]))==row[4]==key(play(q,row[6])) and b.is_valid()
        multiplicity[i]+=1
    (D/f'counts_{worker}.json').write_text(json.dumps(multiplicity))
    print('PASS physical seeds',worker,sum(multiplicity.values()))
    sys.exit(0)
v=table(D/'frames_shard1.tsv')
assert [a[0] for a in v]==list(range(4219))
assert (D/'open_shard1.tsv').read_bytes()==b''
s=json.loads((D/'stats_shard1.json').read_text())
assert s==json.loads((D/'run.log').read_text().splitlines()[-1])
for a in v:
    i=a[0]
    assert a[:11]==ref[i][:11] and len(a)==16 and not a[15] and sum(a[5:7])==sum(a[11:])
    x,y=counts(i),counts(mirror[i])
    assert (x[0],x[1][0],y[1][1],x[6][0],y[6][1],x[2][0],y[2][1])==a[2:9]
    for col,d in [(9,3),(10,4),(12,5)]:assert a[col]==x[d][0]+y[d][1]
totals=list(map(sum,zip(*v)))
print('PASS physical ledger, mirror and coefficient counts',totals,flush=True)
assert [sum(totals[3:5]),sum(totals[5:7]),sum(totals[7:9]),*totals[10:16]]==[s[k] for k in ('reached','exits','dp','returns','split','prepay','cover_hits','seeds','open')]
assert s['both']==s['exits']*2
unique=set()
ret=Counter()
for t,h,m,z in rows(D/'returns_shard1.tsv'):
    b,j,st=inside(h)
    assert b.turn and st==int(t) and (mirror[j] if st else j)<4219
    assert (h,m) not in unique and m in ('g3h4','b3a4')
    assert b.piece_at(chess.parse_square(m[2:]))==chess.Piece(chess.KNIGHT,False)
    assert key(play(b,m))==z and not b.ep_square
    assert all(not b.piece_at(chess.parse_square(m[2:])-d) for d in (8,16))
    unique.add((h,m))
    ret[j,st]+=1
for i in range(4219):
    for t in range(2):
        j=mirror[i] if t else i
        assert ret[j,t]==counts(j)[4][t]
print('PASS physical distinct sealed returns',len(unique),flush=True)
examples=0
for tag,seq,*row in rows(D/'examples_shard1.tsv'):
    i,b,q=witness(row,physical=True)
    start=chess.Board()
    start.castling_rights=0
    start.turn=not int(row[1])
    assert key(play(start,seq))==row[2]
    assert key(play(b,row[3]))==row[4]==key(play(q,row[6]))
    examples+=1
print('PASS physical examples',examples,flush=True)
allrows=v.copy()
for folder in ('c08_cr0_shard2','c09_cr0_shard3','c10_cr0_shard4_and_returns'):
    r=table(Path('..')/folder/'out/frames.tsv')
    assert all(len(a)==16 and a[:11]==ref[a[0]][:11] and not a[15] and sum(a[5:7])==sum(a[11:]) for a in r)
    allrows+=r
assert sorted(a[0] for a in allrows)==list(range(16875))
print('Physical ledger join, column totals only',list(map(sum,zip(*allrows))),flush=True)
n=Counter()
for worker in range(6):
    n.update(json.loads((D/f'counts_{worker}.json').read_text()))
assert sum(n.values())==s['seeds'] and all(n[str(a[0])]==a[14] for a in v)
print('PASS all physical seed replays and frame multiplicities',sum(n.values()),'chess',chess.__version__)
