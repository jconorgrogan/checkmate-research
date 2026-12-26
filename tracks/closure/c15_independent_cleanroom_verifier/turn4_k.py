"""Decode and rescan every C3 exterior key. Normalization always puts K on White."""
from audit_common import *
import struct
P=out(3)
fmt=struct.Struct('<5Q')
INDEX=P.parent/'incoming_review.tsv'
def decode(data):
    lo,mid,high,w,tag=fmt.unpack(data)
    b=chess.Board(None)
    b.occupied=lo|mid|high
    white=w|16
    require(not (white&~b.occupied or lo&mid&high),'planes')
    b.occupied_co[1]=white
    b.occupied_co[0]=b.occupied^white
    b.turn=bool(w&16)
    b.pawns=lo&~(mid|high)
    b.knights=mid&~(lo|high)
    b.bishops=lo&mid
    b.rooks=high&~(lo|mid)
    b.queens=lo&high
    b.kings=mid&high
    b.castling_rights=chess.BB_H1
    b.ep_square=(tag&255)-1 if tag&255 else None
    return b,(tag>>8)&1,tag>>11,bool(tag&512),bool(tag&1024)

def wings(b):
    """Which enemy bishop cages are not intact? 0 for short, 1 for long."""
    black=b.occupied_co[0]
    require((b.pawns&black).bit_count()==8,'opponent pawn losses')
    bishops=b.bishops&black
    pawns=b.pawns&black
    return [j for j,(sq,wall) in enumerate(((chess.BB_F8,chess.BB_E7|chess.BB_G7),(chess.BB_C8,chess.BB_B7|chess.BB_D7)))
            if not (bishops&sq and pawns&wall==wall)]

def exact(b):
    return [j for j,(k,r) in enumerate(((62,61),(58,59))) if b.king(False)==k and b.rooks&b.occupied_co[0]&(1<<r)]

def scan():
    require(digest(P/'SHA256SUMS')=='960bbeccb21733bd6bcb41ed68f6525ae64232761c0e82f8ce6a755f544c4be7','manifest')
    for n,line in enumerate((P/'SHA256SUMS').read_text().splitlines(),1):
        h,name=line.split()
        require(digest(P/name)==h,name)
    require(n==7 and digest(INDEX)=='8bef618e9ae139729217159a07ce19b06ebd5a9755cf0d457643abb2f3b47616','hash')
    print('seven hashes and review index verified')
    review=unique((int(i),(int(c),int(d),m)) for i,c,d,m in rows(INDEX,'index cr incoming_cr castle_uci'))
    require(len(review)==2950,'review length')
    seen=set()
    depths=Counter()
    counts=Counter()
    castle=Counter()
    barriers=Counter()
    kings=Counter()
    geometry=Counter()
    edges=0
    events=iter(rows(P/'exterior_castles.tsv',5))
    parents=set()
    children=set()
    with (P/'exterior.bin').open('rb') as f:
        for i,data in enumerate(iter(lambda:f.read(40),b'')):
            ident=data[:33]
            require(ident not in seen,i)
            seen.add(ident)
            b,t,d,c,mate=decode(data)
            require(b.is_valid() and d<=4 and b.ep_square is None and not mate,i)
            wp=b.pawns&b.occupied_co[1]
            bp=b.pawns&b.occupied_co[0]
            adjacent=chess.shift_left(wp)|chess.shift_right(wp)
            require(not (adjacent&bp&(chess.BB_RANK_5 if b.turn else chess.BB_RANK_4)),('EP twin',i))
            depths[t,d]+=1
            counts[t,int(not b.turn)^t]+=1
            loose=wings(b)
            barriers[tuple(loose)]+=1
            if loose:
                j,=loose
                cr=1 if not t else 4
                right=((4,8),(1,2))[t][j]
                u=(('e8g8','e8c8'),('e1g1','e1c1'))[t][j]
                require(review.pop(i)==(cr,cr|right,u),i)
                kings[t,j,chess.square_name(b.king(False))]+=1
            for side in exact(b):geometry[t,side]+=1
            found=False
            legal=0
            for move_ in b.legal_moves:
                legal+=1
                if move_.from_square not in (4,7) and move_.to_square!=7:edges+=1
                elif b.is_castling(move_):
                    require(move_.uci()=='e1g1' and not found,i)
                    found=True
            require(found==c and (legal or not b.is_check()),i)
            if found:
                idx,mask,uci,fen,child=next(events)
                actual=b.mirror() if t else b
                require(idx==str(i) and mask==('4' if t else '1') and uci==('e8g8' if t else 'e1g1') and key(actual,'raw')==fen,i)
                edge(fen,uci,child,castle=True)
                require(child.endswith(' - -') and fen not in parents and child not in children,i)
                parents.add(fen)
                children.add(child)
                castle[t]+=1
            if i%200000==0:print(i,len(seen),edges,castle)
    print('depths',depths,'turns',counts,'exits',castle,'preserving',edges)
    print('barriers missing',barriers,'opposing kings',kings,'exact arrangements',geometry)
    require(not geometry and barriers=={():1179905,(0,):1150,(1,):1800},'historical review')
    require(depths=={(t,i):n for t,v in enumerate(((274997,254822,45534,15258,888),(274899,254790,45530,15249,888))) for i,n in enumerate(v)},'depth census')
    require(not review and next(events,None) is None and len(seen)==1182855 and edges==23659569,'ledger')
    require([counts[t,j] for t in range(2) for j in range(2)]==[268746,322753,322626,268730],counts)
    require(castle=={0:39902,1:39902},castle)
    for t,kind,s in rows(P/'castle_open.tsv',3):
        a=board(s)
        d=edge(s,'e1g1',castle=True)
        if not bit(t):
            s=key(a.mirror())
            d=key(board(d).mirror())
        require(s not in parents and d not in children,s)
        parents.add(s)
        children.add(d)
    require(len(parents)==len(children)==83242,'all obligations')
    print('83242 distinct parents and children, checks complete')
if __name__=='__main__':scan()
