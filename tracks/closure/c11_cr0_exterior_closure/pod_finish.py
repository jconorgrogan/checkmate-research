"""Finish the synchronized C11 ledger. Run after the rescan, BFS and all seed checks."""
from pod_ledger import *
from pod_replay import edge
from c11_verify import verify,start,play,key
def final():
    a=json.loads((D/'verified_ledger.json').read_text())
    replay=json.loads((D/'replay.json').read_text())
    assert replay['literal']==9 and replay['returns']==70500
    c=D/'census'
    data=load(c/'frames.tsv')
    seen=set();per=Counter()
    for i,t,h,m,x in rows(c/'mateExamples.tsv'):
        z=edge(t,h,m,x)
        pair=int(i),int(t)
        assert z.is_checkmate() and m[2:] in ('c7','f7')
        assert frame(C.Board(h))==int(i) and pair not in seen
        seen.add(pair);per[m[2:]]+=1
    checks=Counter();mates=Counter();expected=set()
    for row in list(rows(c/'physical.tsv'))[1:]:
        i,t,_,_,_,check,mat,*_=map(int,row)
        if mat:expected.add((i,t))
        assert mat<=check
        phys=mirror[i] if t else i
        checks[phys]+=check;mates[phys]+=mat
    assert seen==expected and sum(mates.values())==a['mate_edges']
    assert sum(checks.values())==a['checking_exits']
    for k in (9,10):
        assert verify(P[0]/'open_full.tsv',D/f'probe{k}.tsv')['records']==8
    games=list(rows(D/'games.tsv'))
    for row,proof in zip(games,rows('proofs_full.tsv')):
        assert row[:8]==proof
    assert len(games)==9
    for idx,(i,t,h,m,x,b,q,r,g1,g2) in enumerate(games):
        p=play(start(t),g1);o=play(start(1-int(t)),g2)
        assert key(p)==h and key(o)==b
        assert key(play(p,m))==key(play(o,q))==x
        assert p.is_checkmate()==(idx==8)
    s=a['rescan']['seeds']
    for startrow in (0,60000,120000):
        v=json.loads((D/f'seeds_{startrow}.json').read_text())
        assert v['first']==startrow and v['n']==60000 and v['end']==startrow+60000
    for j in range(2):
        v=json.loads((D/f'stream{j}.json').read_text())
        assert v['worker']==j and v['workers']==2 and v['end']==s
        assert v['n']==sum((k-180000)//10000%2==j for k in range(180000,s))
    repairs=Counter()
    for i,t,h,m,x,base,q,rule in rows('proofs_full.tsv'):
        repairs[mirror[int(i)] if int(t) else int(i)]+=1
    assert sum(repairs.values())==8
    with open(D/'closed_frames.tsv','w') as f:
        print('id seals boards wtm btm exitW exitB dpW dpB merge ret split prepay propagated local_seeds C11_repairs remaining checking_exits mate_edges'.replace(' ','\t'),file=f)
        for i,row in data.items():
            assert row[-1]==repairs[i]
            assert sum(row[11:15])+repairs[i]==sum(row[5:7])
            print(*row[:15],repairs[i],0,checks[i],mates[i],sep='\t',file=f)
    u=a['rescan']['reached']
    assert u==2079173445
    log=(D/'interior.log').read_text()
    assert 'Tot=2079173445' in log and 'Depth>=2 GoE: W=0  B=0  Tot=0' in log
    ans=dict(frames=len(data),U=u,R_mod2=u%2,U_mates=0,one_starter_exterior=0,
             closed_exits=a['rescan']['exits'],both=a['rescan']['exits']*2,checking_exits=sum(checks.values()),
             paired_mate_edges=sum(mates.values()),mate_samples=len(seen),mate_sample_targets=per,verified_local_seeds=s,
             repairs=8,remaining=0)
    print(json.dumps(ans,indent=2))
if __name__=='__main__':final()
