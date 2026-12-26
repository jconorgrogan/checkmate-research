"""Independent combinatorial recount. Frame order is immaterial."""
from audit_common import *
from itertools import product
from math import comb
from collections import defaultdict
K=chess.BB_KNIGHT_ATTACKS
B=chess.BB_SQUARES
D=chess.BB_DARK_SQUARES
L=chess.BB_LIGHT_SQUARES
@lru_cache(None)
def ways(nw,nb,w,b,both,par):
    # Inclusion-exclusion on squares assigned to both colours.
    return sum((-1)**(j+k)*comb(both[0],j)*comb(both[1],k)*comb(w[0]-j,a-j)*comb(b[0]-j,c-j)*comb(w[1]-k,nw-a-k)*comb(b[1]-k,nb-c-k)
      for a in range(nw+1) for c in range(nb+1) if (a+c)%2==par
      for j in range(min(a,c)+1) for k in range(min(nw-a,nb-c)+1))
def colors(x):
    return (int(x&L).bit_count(),int(x&D).bit_count())
def desc(b):
    locked=b.knights & sum(B[q] for q,p in [(0,17),(7,22),(56,41),(63,46)] if b.pawns&B[p])
    return (b.king(1),b.king(0),b.queens,b.pawns,b.rooks,locked,b.occupied_co[1]&locked)
cor=defaultdict(Counter)
for fen in (A3/'logs/eden.txt').read_text().splitlines():
    b=board(fen)
    t=int(not b.turn)
    for m in b.legal_moves:
        if b.piece_type_at(m.from_square)!=1:continue
        if abs(m.to_square-m.from_square)==16:cor[desc(b)][t]+=1
        if m.uci() in ('a3a4','a6a5','h3h4','h6h5') and not b.piece_at(m.from_square+(-8 if t==0 else 8)):cor[desc(b)][2]+=1
print('excluded contributions',sum(cor.values(),Counter()))
resultset=Counter()
opportunities=0
for wings in product(range(6),repeat=4):
    seals=wings.count(5)
    if seals>2:continue
    pawns=0x007e000000007e00
    rooks=0
    stuck=[]
    for i,u in enumerate(wings):
        f=[0,7,56,63][i]
        step=8 if i<2 else -8
        pawns|=B[[f+step,f+step,f+2*step,f+2*step,f+2*step,(f^1)+2*step][u]]
        rooks|=B[[f,f^1,f,f^1,f+step,f^1][u]]
        if u==5:stuck.append(f)
    for picks in product((0,1),repeat=seals):
        nw=2-wings[2:].count(5)-sum(picks)
        nb=2-wings[:2].count(5)-seals+sum(picks)
        if min(nw,nb)<0:continue
        fixed=sum(B[f] for f in stuck)
        fw=sum(B[f] for f,pick in zip(stuck,picks) if pick)
        for qw,qb in product(range(3),repeat=2):
            wk=3 if qw==2 else 4
            bk=59 if qb==2 else 60
            queens=(B[3] if qw==0 else 0)|(B[59] if qb==0 else 0)
            occ=pawns|rooks|B[wk]|B[bk]|queens|fixed|0x2400000000000024
            phi=(wings.count(1)+wings.count(2)+(wk==3)+(bk==59)+(0 in stuck)+(63 in stuck)+(fixed&L).bit_count())%2
            sig=(wk,bk,queens,pawns,rooks,fixed,fw)
            adjust=cor.get(sig,Counter())
            result=[-adjust[t] for t in range(3)]
            for t in (0,1):
                step=8 if not t else -8
                for home in range(8+40*t,16+40*t):
                    if not pawns&B[home]:continue
                    opportunities+=1
                    landing=home+2*step
                    require(not (pawns&chess.BB_PAWN_ATTACKS[not t][home+step]&(chess.BB_RANK_4|chess.BB_RANK_5)),'active ep')
                    free=chess.BB_ALL&~(occ|B[home+step]|B[landing])
                    if occ&(B[home+step]|B[landing]):continue
                    wa=free&~K[bk]
                    ba=free&~K[wk]
                    result[t]+=ways(nw,nb,colors(wa),colors(ba),colors(wa&ba),phi^t)
                for h in (8+40*t,15+40*t):
                    if not pawns&B[h+step] or occ&(B[h]|B[h+2*step]):continue
                    free=chess.BB_ALL&~(occ|B[h]|B[h+2*step])
                    wa=free&~K[bk]
                    ba=free&~K[wk]
                    result[2]+=ways(nw,nb,colors(wa),colors(ba),colors(wa&ba),phi^t)
            resultset[(seals,*result)]+=1
expected=Counter((v[0],v[6],v[7],v[8]) for v in reference().values())
require(resultset==expected and opportunities==224100,'DP recount')
print(resultset.total(),opportunities,[sum(x[i]*n for x,n in resultset.items()) for i in (1,2,3)])
