"""Compare a completed C1 ledger to the frozen S3 baseline; verify only the additions."""
from verify import *
import subprocess,hashlib
def load(paths):
    db={}
    for f in paths:
        raw=f.read_bytes();assert len(raw)%40==0
        print(f,len(raw)//40,hashlib.sha256(raw).hexdigest())
        for i in range(0,len(raw),40):
            row=raw[i:i+40];k=row[:33]
            assert k not in db;db[k]=row
    return db
def split(old,new):
    assert len(old)==638770 and old.keys()<=new.keys()
    for k,r in old.items():assert (r[33]^new[k][33])&1==0
    return [new[k] for k in sorted(new.keys()-old.keys())]
def main():
    if '--probe' in sys.argv:
        print('PROVISIONAL test with the saved branch set. No closure inferred.')
        old=load([O/'baseline.bin'])
        extra=load([O/'branch.bin'])
        assert not old.keys() & extra.keys()
        return audit(split(old,old|extra))
    args=[x for x in sys.argv[1:] if not x.startswith('--')]
    folder=Path(args[0] if args else '../c01_kq_qk_exact/out')
    resumed='--resume' in sys.argv
    summary=folder/('resumed.tsv' if resumed else 'summary.tsv')
    frontier=folder/('residual.tsv' if resumed else 'open.tsv')
    assert not frontier.read_bytes(), 'nonempty C1 frontier'
    tab={(k,g):(int(w),int(b)) for k,g,w,b,*_ in list(rows(summary))[1:]}
    paths=[folder/'mixed.bin']
    if resumed:paths.append(folder/'add.bin')
    new=load(paths)
    counts=Counter()
    for r in new.values():
        tag=int.from_bytes(r[32:],'little');s=tag>>8&1
        counts[str(6 if s else 9),s^int(not (r[24]&16)),tag>>9]+=1
    for k in ('9','6'):
        for t in (0,1):
            n=sum(v for (m,b,_),v in counts.items() if (m,b)==(k,t))
            assert n+sum(tab[k,g][t] for g in ('v4','patch','v5'))==tab[k,'LEGAL'][t]
            for m,b,d in counts:
                assert counts[m,b,d]==tab[m,'depth'+str(d)][b]
    added=split(load([O/'baseline.bin']),new)
    audit(added)
def audit(added):
    (O/'delta.bin').write_bytes(b''.join(added))
    print('C1 added',len(added),flush=True)
    subprocess.run(['./sparse','delta','out/delta.bin'],check=True)
    subprocess.run(['./improve','out/delta.tsv','out/delta.improved.tsv','1'],check=True)
    subprocess.run([sys.executable,'-B','finish.py','delta'],check=True)
    subprocess.run(['./check','out/delta.final.tsv'],check=True)
    scan(O/'delta.bin',True)
    rootkeys={r[3]:int(r[1])-1 for r in rows(S/'out/open.tsv')}
    targets={key(p):s for p,s,_ in binary(O/'delta.bin')}
    print('old roots present',sum(k in targets for k in rootkeys))
    for k,s in rootkeys.items():
        if k in targets:assert targets[k]==s
    assert targets.keys() & rootkeys.keys()=={r[3] for r in rows(S/'out/open.tsv') if r[0]=='2'}
    # Baseline frontier probes are provisional. Count them only via C1.
    n=Counter()
    for name in ('ext','delta'):
        for g,s,k,m,y,r,*_ in rows(O/(name+'.final.tsv')):
            if g=='frontier':continue
            assert r!='open',(k,m)
            n[s,m]+=1
    print('combined sparse including EP',n)
    for c,m,t,v,patch,v5,ep,*_ in list(rows(O/'baseline_totals.tsv'))[1:]:
        s=int(c=='6')
        actual=m.translate(str.maketrans('18','81')) if s else m
        print('literal',c,m,'target',t,'paired',int(v)+int(patch)+int(v5)+n[str(s),actual])
if __name__=='__main__':main()
