"""Join C3 exit tables with available C4 histories. No status transition."""
from audit_common import *
import c04_replay
p=out(3)
q=folder(4)
require(Counter(map(tuple,rows(p/'castle_open.tsv',3)))==Counter(map(tuple,rows(S2/'castle_open.tsv',3))),'S2 vs C3')
c04_replay.verify(q/'certificates.jsonl')
class Line:
    def __init__(self,side):
        self.a=start(side)
        self.b=start(not side)
        self.path=[]
        self.plies=0
        self.fresh=0
    def check(self,line,dest):
        tokens=line.split()
        self.plies+=len(tokens)
        j=0
        for x,y in zip(tokens,self.path):
            if x!=y:break
            j+=1
        for _ in range(len(self.path)-j):
            self.a.pop()
            self.b.pop()
        for u in tokens[j:]:
            push(self.a,u)
            push(self.b,flip(move(u)).uci())
            symmetric(self.a,self.b)
            self.fresh+=1
        self.path=tokens
        require(key(self.a,'raw')==dest and self.a.is_valid() and not self.a.is_checkmate(),dest)
w,z=Line(True),Line(False)
src=q/'exterior_certificates.jsonl'
h=digest(src)
print('C4 exterior SHA256',h)
cnt=Counter()
for i,((idx,cr,u,s,d),v) in enumerate(zip(rows(p/'exterior_castles.tsv',5),records(src),strict=True),1):
    require((i,int(idx),int(cr),u,s,d,int(cr=='4'))==tuple(v[k] for k in ('row','id','cr','move','parent','target','starter')),i)
    if cr=='4':s,d,u=key(board(s).mirror()),key(board(d).mirror()),'e1g1'
    w.check(v['white'],d)
    z.check(v['black'],d)
    # The normalized singleton starter must supply the literal U parent before castling.
    a=(w if cr=="1" else z).a.copy(stack=1)
    require(a.pop().uci()==u and key(a)==s and a.is_castling(move(u)),i)
    cnt[cr,v['strategy']]+=1
    if i%10000==0:print(i,w.plies+z.plies,w.fresh+z.fresh)
require(i==79804 and h==digest(src),'incomplete or changed')
print('all',i,cnt,'plies',w.plies+z.plies,'new transitions',w.fresh+z.fresh,'plus reflections')
