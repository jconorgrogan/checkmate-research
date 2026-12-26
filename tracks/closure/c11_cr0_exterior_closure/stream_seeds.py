"""Consume disjoint groups of complete lines as the local rescan writes them."""
from audit_seeds import *
import time
def run(j,workers):
    path=D/'census/seeds.tsv'
    n=mates=0;interval=10000
    now=time.monotonic()
    with open(path,'rb') as f:
        for _ in range(180000):assert f.readline().endswith(b'\n')
        index=180000
        while True:
            pos=f.tell()
            line=f.readline()
            if not line.endswith(b'\n'):
                f.seek(pos)
                if (D/'census/stats.json').exists():
                    if f.peek(1):continue
                    break
                time.sleep(1)
                continue
            index+=1
            if (index-180001)//interval%workers!=j:continue
            i,t,h,m,x,base,seq=line.decode().rstrip().split('\t')
            p=C.Board(h);reached(p,t)
            assert frame(p)==int(i) and p.turn
            assert key(play(p,m))==x and p.is_valid() and not p.has_legal_en_passant()
            mates+=int(p.is_checkmate())
            o=C.Board(base);reached(o,1-int(t))
            assert key(play(o,seq))==x and o.is_valid() and not o.castling_rights
            n+=1
            if n%interval==0:print(index,n,flush=True)
    result=dict(worker=j,workers=workers,end=index,n=n,mates=mates,seconds=time.monotonic()-now)
    print(result)
    (D/f'stream{j}.json').write_text(json.dumps(result)+'\n')
if __name__=='__main__':run(*map(int,sys.argv[1:]))
