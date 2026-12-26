"""Check local C7 anchors in independent row intervals. No Pod seed files used."""
from pod_replay import *
import itertools,sys,time
def audit(a,b):
    n=0; mates=0; classes=Counter();now=time.monotonic()
    for i,t,h,m,x,base,path in itertools.islice(rows(D/'census/seeds.tsv'),a,b):
        p=C.Board(h);reached(p,t)
        assert frame(p)==int(i) and p.turn
        assert key(play(p,m))==x and p.is_valid() and not p.has_legal_en_passant()
        mates+=int(p.is_checkmate())
        o=C.Board(base);reached(o,1-int(t))
        assert key(play(o,path))==x and o.is_valid() and o.castling_rights==0
        n+=1;classes[m]+=1
        if n%10000==0:print(a,n,round(time.monotonic()-now,2),flush=True)
    assert n==b-a
    data=dict(first=a,end=b,n=n,mates=mates,seconds=time.monotonic()-now)
    print(data)
    (D/f'seeds_{a}.json').write_text(json.dumps(data)+'\n')
if __name__=='__main__':audit(*map(int,sys.argv[1:]))
