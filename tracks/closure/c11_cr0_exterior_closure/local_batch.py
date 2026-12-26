"""Verify a snapshot of each newly appended complete S4 row."""
from c11_run import *

def batch(n):
    Path('batches').mkdir(exist_ok=True)
    old=sum(sum(1 for _ in open(f'batches/batch{i}.tsv')) for i in range(1,n))
    a=Path(f'batches/batch{n}.tsv')
    with open('out/open.tsv') as src,a.open('w') as out:
        for i,line in enumerate(src):
            if i>=old and line.endswith('\n'):out.write(line)
    proof=Path(f'batches/batch{n}.proofs')
    with open(f'batches/batch{n}.log','w') as log:
        subprocess.run(['./c11_solver',a,proof],check=True,stdout=log)
    t=time.monotonic()
    result=verify(a,proof)
    result['seconds']=time.monotonic()-t
    Path(f'batches/batch{n}_replay.log').write_text(json.dumps(result)+'\n')
    print(result)
if __name__=='__main__':batch(int(sys.argv[1]))
