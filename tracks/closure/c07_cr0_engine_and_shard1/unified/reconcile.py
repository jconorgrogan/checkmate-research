"""Compare the archived Pod B unified census with A3 and the independent shard join."""
import ast,json,sys,hashlib
from collections import Counter
from pathlib import Path
import chess
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from audit_shard1 import rows,counts,mirror,frames,inside,key
assert __debug__
out=Path('out')
a3=Path('../../phase3/a03_audit_cr0_odd/logs')
stats=json.loads((out/'stats_full.json').read_text())
remote=json.loads((out/'verified_full.json').read_text())
log=(out/'verify_full.log').read_text().splitlines()
assert json.loads((out/'full_stdout.log').read_text().splitlines()[-1])==stats
assert ast.literal_eval(next(l for l in log if l.startswith("{'frames'")))==remote
assert stats.items()<=remote.items() and remote['chess']=='2.1.0'
assert remote['checked_seeds']==468453 and not remote['closed']
assert log[-1]=='AssertionError: unresolved edges'
assert remote['classes']==list(range(15)) and remote['regressions']==dict(G=10,E=84)
assert Path('reference.tsv').read_bytes()==(a3/'frames.tsv').read_bytes()
ref=list(rows('reference.tsv'))[1:]
assert sorted(int(v[0]) for v in ref)==list(range(16875))
index={int(v[0]):v for v in ref}
ledger=list(rows(out/'frames_full.tsv'))[1:]
assert [int(v[0]) for v in ledger]==list(range(16875))
for i,v in enumerate(ledger):
    assert len(v)==16 and v[:11]==index[i][:11] and index[i][-1]=='0'
    a=list(map(int,v))
    assert min(a)>=0 and sum(a[5:7])==sum(a[11:16]) and a[11]<=sum(a[7:9])
s=list(map(sum,zip(*(map(int,v) for v in ledger))))
metrics=dict(frames=len(ledger),frame_start=0,frame_end=16874,reached=sum(s[3:5]),exits=sum(s[5:7]),both=2*sum(s[5:7]),dp=sum(s[7:9]),returns=s[10],split=s[11],prepay=s[12],cover_hits=s[13],seeds=s[14],open=s[15])
assert metrics.items()<=stats.items()
assert [metrics[k] for k in ('frames','reached','exits','both','dp','returns','seeds','open')]==[16875,2079173445,28061184465,56122368930,10120119148,70500,468453,8]
print('A3 frames.tsv byte-identical to reference.tsv. All 16875 rows match fields 0..10 by ID.')
print('column totals',s)
print('matched stdout, stats, Pod B verifier JSON and log, final open assertion:',metrics)
for line in (a3/'census.log').read_text().splitlines():
    if line.startswith('CENSUS '):
        r=dict(x.split('=') for x in line.split()[1:])
        assert [int(r[k]) for k in ('candidates','reached','exits_white_start','exits_both_starters','dp')]==[s[2],stats['reached'],stats['exits'],stats['both'],stats['dp']]
    if not line.startswith('seals='):continue
    r=dict(x.split('=') for x in line.split())
    part=[list(map(int,v)) for v in ledger if v[1]==r['seals']]
    a=list(map(sum,zip(*part)))
    assert a[2:11]==[int(r[k]) for k in ('boards','WTM','BTM','exitW','exitB','dpW','dpB','merge','seal_return')]
    assert int(r['legal'])-int(r['double_check'])-int(r['goe'])==sum(a[3:5])
    print('A3 seals',r['seals'],'frames',len(part),'reached',sum(a[3:5]),'exits',sum(a[5:7]),'open',a[15])
physical=[]
for path in ['physical/frames_shard1.tsv','../c08_cr0_shard2/out/frames.tsv','../c09_cr0_shard3/out/frames.tsv','../c10_cr0_shard4_and_returns/out/frames.tsv']:
    physical.extend(list(rows(path))[1:])
assert len(physical)==len(ledger)
assert [v[:11] for v in sorted(physical,key=lambda v:int(v[0]))]==[v[:11] for v in ledger]
joined=list(map(sum,zip(*(map(int,v) for v in physical))))
assert s[2:13]==joined[2:13] and joined[15]==0
print('unified minus physical, cover_hits/seeds/open:',[i-j for i,j in zip(s[13:],joined[13:])])
for i,v in enumerate(ledger):
    j=mirror[i]
    x,y=counts(i),counts(j)
    expected=[x[0],x[1][0],y[1][1],x[6][0],y[6][1],x[2][0],y[2][1],x[3][0]+y[3][1],x[4][0]+y[4][1],x[5][0]+y[5][1]]
    assert expected==list(map(int,v[2:11]+[v[12]])),(i,v,expected)
print('PASS independent combinatorial census for every frame, including prepay')
ret=Counter();seen=set();moves=Counter();turns=Counter()
for t,src,m,dst in rows(out/'returns_full.tsv'):
    h,i,st=inside(src)
    assert int(t)==st and h.turn and (src,m) not in seen and m in ('b3a4','g3h4')
    seen.add((src,m))
    mv=chess.Move.from_uci(m)
    assert h.is_legal(mv) and h.piece_at(mv.from_square)==chess.Piece(chess.PAWN,True)
    assert h.piece_at(mv.to_square)==chess.Piece(chess.KNIGHT,False)
    h.push(mv)
    assert key(h)==dst and h.is_valid() and h.ep_square is None
    assert all(not h.piece_at(mv.to_square-d) for d in (8,16))
    ret[i,st]+=1;moves[m]+=1;turns[st]+=1
assert len(seen)==70500 and turns=={0:35252,1:35248}
for i,v in enumerate(ledger):
    assert ret[i,0]+ret[mirror[i],1]==int(v[10])
    assert all(ret[i,t]==counts(i)[4][t] for t in (0,1))
print('python-chess',chess.__version__,'unique sealed returns',len(seen),moves,turns)
raw=list(rows(out/'open_full.tsv'))
certs=list(rows(out/'open_full_witnesses.tsv'))[1:]
assert [v[:5] for v in certs]==raw and len(raw)==8
assert Counter(int(v[5]) for v in certs)==Counter({i:int(v[15]) for i,v in enumerate(ledger) if int(v[15])})
assert 'remaining 0' in Path('unified/witness_replay.log').read_text()
assert 'PASS legal replay' in Path('unified/replay.log').read_text()
status={**metrics,'sweep_closed':metrics['exits']-metrics['open'],'witnesses':len(certs),'remaining':metrics['open']-len(certs),'closed_with_witnesses':metrics['exits']-metrics['open']+len(certs),'A3_mismatches':0}
print('PASS',status)
Path('unified/reconciled.json').write_text(json.dumps(status,indent=2)+'\n')
