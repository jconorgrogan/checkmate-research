"""Replay shared prefixes once and check exact Kk/Qq event compositions."""
from audit_common import *
import struct,gzip
from kk_ledger import A
import c05_replay

p=out(5)
c05_replay.run()
lengths={}
for side,d,line in rows(p/'kgames.tsv',3):
    b=start(side=='1')
    cast=[]
    for j,s in enumerate(line.split(),1):
        if b.is_castling(move(s)):cast.append(j)
        push(b,s)
    require(len(cast)==1 and key(b)==d and (d,side) not in lengths,d)
    lengths[d,side]=(j,j-cast[0])
require(len(lengths)==32,'seeds')
stems={}
for mid,d,line in rows(p/'stems.tsv',3):
    b=replay(board(d),line)
    require(key(b)==mid and mid not in stems,mid)
    stems[mid]=(d,len(line.split()))
require(len(stems)==608029,'stems')
print('stems',len(stems))
labels={name+'.d'+depth:int(code)<<8 for code,name,depth in rows(A/'classes.tsv','id class depth')}
fmt=struct.Struct('<5Q')
ext=set()
seen=set()
used=set()
counts=Counter()
plies=early=0
for i,(want,left) in enumerate([(838178,104989),(88867,16122),(13048,3074),(2806,268),(268,0)],1):
    suffix='' if i==1 else str(i)
    for n,(group,src,mid,line) in enumerate(rows(p/('joins'+suffix+'.tsv'),4),1):
        if i>1: residual.remove((group,src))
        require(src not in seen,src)
        seen.add(src)
        used.add(mid)
        d,length=stems[mid]
        a=board(src)
        require(a.castling_xfen()=='Kk' and a.ep_square is None,src)
        turn=a.turn
        if group not in ('coreV','coreH'):
            ext.add(fmt.pack(a.pawns|a.bishops|a.queens,a.knights|a.bishops|a.kings,a.rooks|a.queens|a.kings,a.occupied_co[1]^(0 if turn else 16),labels[group]))
        push(a,'e1g1' if turn else 'e8g8')
        b=replay(chess.Board(mid),line)
        if not turn:b=b.mirror()
        require(key(b,'raw')==key(a,'raw'),src)
        counts[group,turn]+=1
        for side in ('1','2'):
            size,after=lengths[d,side]
            plies+=size+length+len(line.split())
            early+=bool(after+length+len(line.split()))
    bad=list(map(tuple,rows(p/('miss'+suffix+'.tsv'),2,empty=True)))
    require(n==want and len(bad)==len(set(bad))==left and (i==1 or set(bad)==residual),i)
    residual=set(bad)
    print(i,n,left,plies)
require(used==stems.keys() and len(seen)==943167 and plies==111709911 and early==1886334,early)
for group,u,v,x,y in rows(p/'counts.tsv',5):
    if not group.startswith('Qq.'):require((counts[group,True],counts[group,False])==(int(x),int(y)),group)
require(len(ext)==881659,'ledger')
b=chess.Board(None)
b.castling_rights=chess.BB_H1|chess.BB_H8
cnt=Counter()
with gzip.open(A/'leaks.bin.gz') as f:
    while data:=f.read(40*8192):
        for i,(x,y,z,w,tag) in enumerate(fmt.iter_unpack(data)):
            b.turn=bool(w&16)
            b.occupied=x|y|z
            b.occupied_co[1]=w|16
            b.occupied_co[0]=b.occupied^(w|16)
            b.pawns=x&~(y|z);b.knights=y&~(x|z);b.bishops=x&y
            b.rooks=z&~(x|y);b.queens=z&x;b.kings=z&y
            if any(b.generate_castling_moves()):
                ext.remove(data[i*40:i*40+40])
                cnt[b.turn]+=1
require(not ext,'missing')
print('exact exterior',cnt)
headers=set()
total=0
with (p/'post.bin').open('rb') as f:
    while h:=f.read(32):
        tag,n=struct.unpack('<24sQ',h)
        require(tag not in headers and n<10000000,n)
        headers.add(tag)
        keys=struct.unpack(f'<{n}I',f.read(4*n))
        require(all(x<y for x,y in zip(keys,keys[1:])),tag)
        total+=n
require((len(headers),total)==(15488,5644692),'post structure')
plies+=sum(len(w.split())+len(b.split()) for s,d,w,b in rows(p/'qgames.tsv',4))
z=read(p/'closure.json')
require(z['Kk']['legal']==1029367184+61508+881659==1030310351 and z['Qq']['legal']==20 and z['event_plies']==plies==111711699 and z['full_event_games']==1886374,z)
require(all(z[clan]['open']==z[clan]['survivors']==0 for clan in ['Kk','Qq']),'open')
print('explicit Kk early',early,'combined plies',plies,'direct table gaps',total)
