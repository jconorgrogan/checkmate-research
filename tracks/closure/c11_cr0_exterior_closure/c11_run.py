"""Local pipeline for S4-shaped or generic TSV files."""
import subprocess,sys,json,time
from pathlib import Path
from c11_verify import archives,verify,rows,start,key,play
import c11_exact

def literal(proof,target):
    subprocess.run(['./witnesses',proof,target],check=True)
    seen=set()
    for i,t,h,m,x,b,q,r,w,g in rows(target):
        a=play(start(t),w);p=play(start(1-int(t)),g)
        assert key(a)==h and key(p)==b and key(play(a,m))==key(play(p,q))==x
        seen.add((m,t))
    return sorted(seen)

def solve(src):
    suffix=src.stem.removeprefix('open')
    if suffix and not suffix.startswith('_'):suffix='_'+suffix
    proof=Path('proofs'+suffix+'.tsv')
    fast=Path('fast'+suffix+'.tsv')
    residual=Path('residual'+suffix+'.json')
    t=time.monotonic()
    p=subprocess.run(['./c11_solver',src,fast])
    if p.returncode==2:c11_exact.main(src,fast,proof,residual)
    else:
        p.check_returncode()
        fast.replace(proof)
        residual.write_text('[]\n')
    result=verify(src,proof,True)
    result['literal']=literal(proof,'games'+suffix+'.tsv')
    result['seconds']=time.monotonic()-t
    Path('verified'+suffix+'.json').write_text(json.dumps(result,indent=2)+'\n')
    print(result,flush=True)
if __name__=='__main__':
    archives()
    for src in sys.argv[1:]:solve(Path(src))
