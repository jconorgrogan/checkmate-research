"""Check the nine C12 ledgers with shared-prefix replay."""
from audit_common import *

class Stream:
    def __init__(self,white):
        self.old=[]
        self.b=start(white)
        self.plies=self.checked=0
    def play(self,line):
        w=line.split()
        self.plies+=len(w)
        i=0
        for a,b in zip(self.old,w):
            if a!=b:break
            i+=1
        for _ in range(len(self.old)-i):self.b.pop()
        for s in w[i:]:
            push(self.b,s)
            self.checked+=1
        self.old=w
        return self.b

w,b,mr=Stream(True),Stream(False),Stream(True)
allkeys=set()
sums=Counter()
landings={}
for i,(_,_,fen) in enumerate(rows(S2/'castle_open.tsv',3),1):
    pos=board(fen)
    push(pos,'e1g1')
    landings[i]=key(pos)
for file in 'extra corners traps sealpairs S2pairs A4pairs harsh bonus wallpairs'.split():
    p=folder(12)/(file+'.tsv')
    local=set()
    mates=0
    for j,(name,fen,x,y) in enumerate(rows(p,4),1):
        a=w.play(x)
        z=b.play(y)
        t=mr.play(y.translate(str.maketrans("12345678","87654321")))
        require(key(t)==key(z.mirror()) and t.is_checkmate()==z.is_checkmate(),name)
        require(a.is_valid() and z.is_valid() and key(a,'legal')==key(z,'legal')==fen,(file,j,name))
        if name.startswith('S2base_'):require(landings.pop(int(name.split('_')[1]))==fen,name)
        mate=not name.startswith(('S2base_','base_'))
        require(a.is_checkmate()==z.is_checkmate()==mate,(file,name))
        if mate:
            require(fen.split()[2:]==['-','-'],name)
            local.add(fen)
            mates+=1
        require(a.ep_square==z.ep_square and key(a)==key(z)==fen,name)
    print(file,j,mates,len(local),len(local&allkeys),digest(p))
    allkeys.update(local)
    sums.update(rows=j,mates=mates)
print(sums,'distinct',len(allkeys),'plies',w.plies+b.plies,'fresh transitions',w.checked+b.checked)
require((sums['rows'],sums['mates'],len(allkeys),w.plies+b.plies)==(53986,50533,45025,7331154) and not landings and w.plies+b.plies+mr.plies==11032234,'census')
f=unique((fen,(int(n),len(x.split()))) for d in ('','wall','bonus') for l,fen,n,x in rows(folder(12)/d/'frontier.tsv',4))
require(allkeys==f.keys() and sum(n for n,x in f.values())==10020284,'arc ledger')
print('reflected',sum(key(chess.Board(x).mirror()) in allkeys for x in allkeys),'unique arc',sum(n==1 for n,x in f.values()))
