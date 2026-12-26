"""Check exact batch union, literal examples and fresh S4 replay ledger."""
from c11_run import *
from c11_aggregate import slice_data,check_frame,totals,mirror,ref,frame
from collections import Counter
from c11_verify import C
import itertools
def main(n):
    paths=[Path(f'batches/batch{i}') for i in range(1,n+1)]
    data=slice_data('out/slice.tsv')
    ids={v[0] for v in data}
    assert ids==set(range(9504,10233)) and len(data)==729
    for v in data:
        check_frame(v)
        i=v[0];j=mirror[i]
        assert j in ids
        for k in (9,10):assert v[k]+data[j-9504][k]==ref[i][k]+ref[j][k]
    a=totals(data)
    assert a['seeds']==sum(1 for _ in rows('out/seeds.tsv'))
    assert a['returns']==sum(1 for _ in rows('out/returns.tsv'))
    actual=Counter(open('out/open.tsv'))
    fresh=Counter(open('out/audit_open.tsv'))
    assert actual==fresh and len(actual)==a['open'] and max(actual.values())==1
    fr=Counter();moves=Counter();landings=set();rules=Counter()
    solver=replay=0.
    with open('proofs.tsv','w') as out,open('out/open.tsv') as raw:
        for p in paths:
            t=json.loads(p.with_name(p.name+'_replay.log').read_text().splitlines()[-1])
            assert not t['landing_mates'] and not t['rules'].get('OPEN')
            replay+=t['seconds']
            log=p.with_suffix('.log').read_text().splitlines()[-1].split()
            assert log[:6]==['records',str(t['records']),'open','0','landing_mates','0']
            solver+=float(log[-1])
            mvs=Counter();rs=Counter()
            for e,l in itertools.zip_longest(open(p.with_suffix('.tsv')),open(p.with_suffix('.proofs'))):
                assert e==next(raw) and l.startswith(e.rstrip('\n')+'\t')
                i,s,h,m,x,b,q,r=l.rstrip().split('\t')
                assert r!='OPEN'
                fr[int(i),int(s)]+=1
                mvs[m]+=1;rs[r]+=1;landings.add(x)
                out.write(l)
            assert mvs==t['moves'] and rs==t['rules']
            moves.update(mvs);rules.update(rs)
        assert not raw.read()
    for row in list(rows('out/slice.tsv'))[1:]:
        assert fr[int(row[1]),int(row[3])]==int(row[-1])
    games=literal('proofs.tsv','games.tsv')
    assert len(games)==8 and len(landings)<=a['open']
    a.update(verified=sum(moves.values()),moves=moves,rules=rules,distinct_landings=len(landings),
             solver_seconds=solver,replay_seconds=replay,games=games,landing_mates=0,
             unresolved=0,global_U=None,global_R_mod2=None)
    Path('local.json').write_text(json.dumps(a,indent=2)+'\n')
    print(a)
if __name__=='__main__':main(int(sys.argv[1]))
