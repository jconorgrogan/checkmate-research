"""Hash the release, compare all saved snapshots and check native checksum files."""
from audit_common import *
R=ROOT/'reports/closure'
def rel(p):return str(p.relative_to(ROOT))
def inventory():
    sources=set()
    for i in range(1,15):
        root=folder(i)
        reports=list(R.glob(f'c{i:02}_*.md'))
        require(reports,root)
        sources.update(reports)
        sources.update(p for p in root.rglob('*') if p.is_file())
    sources.update(p for p in LEAN.rglob('*') if p.is_file() and '.lake' not in p.parts and '.git' not in p.parts)
    result={}
    for p in sorted(sources):
        require(p.resolve().is_relative_to(ROOT),p)
        st=p.stat()
        result[rel(p)]=digest(p)
        require(st.st_mtime_ns==p.stat().st_mtime_ns,p)
    return result
def compare(tag,items):
    bad={}
    for k,v in items.items():
        p=ROOT/k
        h=digest(p) if p.is_file() else None
        if isinstance(v,dict):v=v['sha256']
        if h!=v:
            bad[k]=(v,h)
            print('difference',tag,k,v,h)
    print(tag,len(items)-len(bad),'of',len(items))
    return bad
def run():
    failures=[]
    for name in ('evidence','turn3_snapshot','turn4_inputs'):
        delta=compare(name,read(HERE/(name+'.json')))
        if name=='turn3_snapshot':
            require(delta=={'reports/closure/c04_k_pair_castle_exits.md':('c90b8a8c3cea1ca13ce7687738937a5ab084a00e14a643af5a8f2d2d95c6b725','51ade9570c79a53f69558b969c8746d28e57256466c3ef72b55a045cde881066')},'unexpected drift')
            print('C4 report superseded at Turn 4, exact old and new hashes verified')
        else:failures.extend(delta)
    old=read(HERE/'turn5_prior_lean.json')
    require(old==read(HERE/'turn4_lean.json'),'Lean dependencies or hashes changed')
    failures.extend(compare('Lean',{'lean-checkmate/'+p:h for p,h in old['inputs'].items()}))
    for name in ['SHA256SUMS','reconcile.log','exterior_replay.log']:
        print(name,digest(folder(4)/name))
    print('report',digest(R/'c04_k_pair_castle_exits.md'))
    require(digest(folder(4)/'exterior_replay.log')=='6de41c1b75f32422bfa06250596bba3836de4ebd0a565ffbf2250bd0c507ec64','C4')
    require((folder(4)/'reconcile.log').read_text().splitlines()[-3:]==['1 410678767 1718 410680485 39902 410720387','4 410679938 1720 410681658 39902 410721560','PASS Core + exterior 821441947 / 821441947 paired'],'reconcile')
    n=0
    checks={}
    for i,name,count in [(1,'out/SHA256SUMS',22),(2,'results/local_data.sha256',21),(2,'results/sources.sha256',14),(3,'out/SHA256SUMS',7),(4,'SHA256SUMS',21),(5,'out/manifest.sha256',68),(6,'out/SHA256SUMS',167),(7,'unified/manifest.sha256',16),(7,'audit/physical_sha256.txt',10),(7,'audit/sha256.txt',22),(12,'SHA256SUMS',12)]:
        path=folder(i)/name
        base=path.parent if i in [1,3] else folder(i)
        fields={}
        for line in path.read_text().splitlines():
            h,f=line.split(maxsplit=1)
            file=(base/f).resolve()
            require(re.fullmatch('[0-9a-f]{64}',h) and file.is_relative_to(ROOT) and rel(file) not in fields,line)
            fields[rel(file)]=h
        require(len(fields)==count,path)
        n+=count
        failures.extend(compare(rel(path),fields))
        checks[rel(path)]=fields
    print('manifest rows',n)
    (HERE/'turn5_checks.json').write_text(json.dumps(checks,indent=2)+'\n')
    now=inventory()
    file=HERE/'turn5_freeze.json'
    if file.exists():require(now==read(file),'release drift')
    else:file.write_text(json.dumps(now,indent=2)+'\n')
    print('release files',len(now),digest(file))
    hashes=set(now.values())|{digest(S2/'castle_open.tsv')}
    references=0
    for i in range(1,15):
        report_hashes={h.lower() for r in R.glob(f'c{i:02}_*.md') for h in re.findall(r'(?i)\b[0-9a-f]{64}\b',r.read_text())}
        require(report_hashes<=hashes,(i,report_hashes-hashes))
        references+=len(report_hashes)
    print('SHA-256 values in reports located, distinct per track',references)
    for new,prior in [('turn5_duals','turn4_duals'),('turn5_frames','branch_a'),('turn5_prior','turn4_prior'),('turn5_clocks','turn2_clocks'),('turn5_mates','turn2_mates')]:
        require(digest(HERE/(new+'.log'))==digest(HERE/(prior+'.log')),new)
        print('reproduced',new)
    print('unexpected differences',len(failures))
    require(not failures,failures)
if __name__=='__main__':run()
