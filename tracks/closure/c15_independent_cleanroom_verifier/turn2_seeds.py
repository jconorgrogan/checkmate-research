"""Check source and alternate cage parity on all seed rows, sharing exact suffixes."""
from audit_common import *
B=chess.BB_SQUARES

@lru_cache(80000)
def geometry(pawns,rooks,queens,kings,white,fixed):
    score=0
    wings=[0,0]
    for color,back,step in [(1,0,8),(0,56,-8)]:
        own=white if color else ~white
        require((own&pawns).bit_count()==8 and (own&rooks).bit_count()==2 and (own&queens)&~B[back+3]==0,'counts')
        require(own&kings in (B[back+3],B[back+4]),'king')
        score+=bool(kings&B[back+3])
        wall=126<<(back+step)
        require(own&pawns&wall==wall,'wall')
        for f in (back,back+7):
            home=f+step
            dest=f+2*step
            if pawns&own&B[home]:
                require(rooks&own&(B[f]|B[f^1]),'rook home')
                score+=bool(rooks&B[f^1])
            elif pawns&own&B[dest]:
                require(rooks&own&(B[f]|B[f^1]|B[home]),'rook push')
                score+=bool(rooks&B[f])
            else:
                require(pawns&own&B[dest^1] and rooks&own&B[f^1] and fixed&B[f],'seal')
                score+=f in (0,63)
                wings[color]+=1
    return score,wings

excluded=set()
for fen in (A3/'logs/eden.txt').read_text().splitlines():
    excluded.update([fen,key(board(fen).mirror())])
require(len(excluded)==1860,'GoE')

def cage(s,t):
    b=board(s)
    w=b.occupied_co[1];n=b.knights
    require(s not in excluded and not b.castling_rights and b.ep_square is None and
        b.bishops==0x2400000000000024 and b.bishops&w==0x24 and b.checkers_mask().bit_count()<2,s)
    score,seals=geometry(b.pawns,b.rooks,b.queens,b.kings,w&~n,n&chess.BB_CORNERS)
    require((w&n).bit_count()+seals[0]==2 and (~w&n).bit_count()+seals[1]==2,s)
    require((score+(n&chess.BB_LIGHT_SQUARES).bit_count()+int(not b.turn))%2==t,(s,t))
    return b

def scan():
    paths=[out(7)/'seeds_full.tsv',folder(7)/'physical/seeds_shard1.tsv',*[out(j)/'seeds.tsv' for j in (8,9,10)],folder(11)/'turn2/census/seeds.tsv']
    seen=set()
    for j,(p,want) in enumerate(zip(paths,[468453,148371,132226,144166,46063,468453])):
        count=Counter()
        for i,row in enumerate(rows(p,7),1):
            ident=tuple(row[1:])
            if j and ident in seen:continue
            if not j:seen.add(ident)
            t,s,m,d,f,path=ident
            bit(t)
            a=cage(s,int(t))
            b=cage(f,1-int(t))
            push(a,m)
            replay(b,path)
            require(a.is_valid() and b.is_valid() and key(a)==key(b)==d and d.endswith(' b - -'),row)
            count['rawdiff']+=a.ep_square!=b.ep_square
            count['plies']+=len(b.move_stack)
            count['rows']+=1
            if i%100000==0:print(i,count)
        require(i==want,p)
        print(p,i,count)
if __name__=='__main__':scan()
