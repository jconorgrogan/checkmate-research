"""Independent frame and witness audit. Run in C7 directory with python-chess."""
from collections import Counter, defaultdict
from itertools import product
from functools import lru_cache
from math import comb
from pathlib import Path
import chess
import json

assert __debug__
D = Path('out')
def rows(path):
    with open(path) as f:
        for s in f:
            yield s.rstrip('\n').split('\t')
def table(path):
    return [tuple(map(int,r)) for r in list(rows(path))[1:]]
def key(b):
    return ' '.join(b.fen(en_passant='legal').split()[:4])
def sig(b):
    return (b.pawns,b.bishops,b.rooks,b.queens,b.kings,b.occupied_co[True]&~b.knights)
def mask(*sq):
    return sum(1<<i for i in sq)
def parity(knights):
    return (knights&chess.BB_LIGHT_SQUARES).bit_count()%2

# Independently build ordered skeletons. Map from non-knight bitboards and
# corner knight ownership to ordinal. Empty rook squares are not implicit.
wings=((0,1,8,16,17),(7,6,15,23,22),(56,57,48,40,41),(63,62,55,47,46))
frames=[]
index={}
corners={}
for p in product(range(4),repeat=4):
    seals=[int(v>=2) for v in p]
    fw=2-sum(seals[2:])-p.count(2)
    fb=2-sum(seals[:2])-p.count(3)
    if min(fw,fb)<0: continue
    for qw,qb in product(range(2),repeat=2):
        for r in product(*(range((2,3,1,1)[v]) for v in p)):
            for kw,kb in product(range(1+qw),range(1+qb)):
                b=chess.Board(None)
                phi=kw^kb^seals[0]^seals[3]
                for c,shift,dead,k in [(True,0,qw,kw),(False,56,qb,kb)]:
                    for x in range(1,7):
                        b.set_piece_at(x+(8 if c else 48),chess.Piece(chess.PAWN,c))
                    for x in [2,5]:
                        b.set_piece_at(x+shift,chess.Piece(chess.BISHOP,c))
                    b.set_piece_at(shift+4-k,chess.Piece(chess.KING,c))
                    if not dead:b.set_piece_at(shift+3,chess.Piece(chess.QUEEN,c))
                for j,(a,d,h,t,s) in enumerate(wings):
                    b.set_piece_at((h,t,s,s)[p[j]],chess.Piece(chess.PAWN,j<2))
                    rs=d if seals[j] else (a,d,h)[r[j]]
                    phi^=int((p[j]==0 and rs==d) or (p[j]==1 and rs==a))
                    b.set_piece_at(rs,chess.Piece(chess.ROOK,j<2))
                    if seals[j]:b.set_piece_at(a,chess.Piece(chess.KNIGHT,p[j]==2))
                phi^=parity(b.knights)
                sk=sig(b)
                assert corners.setdefault(sk,b.knights)==b.knights
                index[sk,b.knights&b.occupied_co[True]]=len(frames)
                frames.append((b,p,fw,fb,phi))
assert len(index)==len(frames)==16875

def identify(b):
    sk=sig(b)
    pinned=corners[sk]
    assert b.knights&pinned==pinned
    i=index[sk,pinned&b.occupied_co[True]]
    _,p,fw,fb,base=frames[i]
    free=b.knights&~pinned
    assert (free&b.occupied_co[True]).bit_count()==fw and (free&b.occupied_co[False]).bit_count()==fb
    return i,base^parity(free)^int(not b.turn)
mirror=[identify(b.mirror())[0] if fw==fb==0 else index[sig(b.mirror()),b.mirror().knights&b.mirror().occupied_co[True]] for b,p,fw,fb,base in frames]
assert all(mirror[j]==i for i,j in enumerate(mirror))
eden=set()
missing=defaultdict(list)
for fen in Path('eden.txt').read_text().splitlines():
    b=chess.Board(fen)
    for a,st in [(b,0),(b.mirror(),1)]:
        i,t=identify(a)
        assert t==st
        eden.add(key(a))
        if a.turn:missing[i].append((t,a))
assert len(eden)==1860 and sum(map(len,missing.values()))==930

# Classify each free square by color, permission to host a white knight,
# and whether a black knight there gives check. Count legal assignments
# by coefficient extraction, without relying on C++ placement iteration.
@lru_cache(None)
def coeff(groups,fw,fb,allow_check):
    d={(0,0,0,0):1}
    for g,n in enumerate(groups):
        if not n:continue
        nxt=Counter()
        for (w,b,t,c),mult in d.items():
            for x in range(1+min(n,0 if g&2 else fw-w)):
                for y in range(1+min(n-x,fb-b,allow_check-c if g&4 else 2)):
                    nxt[w+x,b+y,t^((x+y)&g&1),c+(y if g&4 else 0)]+=mult*comb(n,x)*comb(n-x,y)
        d=nxt
    return tuple(sum(d.get((fw,fb,t,c),0) for c in range(allow_check+1)) for t in range(2))

@lru_cache(None)
def counts(i):
    b,p,fw,fb,base=frames[i]
    occ=b.occupied
    nw=chess.BB_KNIGHT_ATTACKS[b.king(False)]
    nb=chess.BB_KNIGHT_ATTACKS[b.king(True)]
    codes=[parity(1<<x)+2*bool(nw>>x&1)+4*bool(nb>>x&1) for x in range(64)]
    groups=[0]*8
    for x in chess.scan_forward(~occ & chess.BB_ALL):groups[codes[x]]+=1
    empty=sum(groups)
    candidates=comb(empty,fw)*comb(empty-fw,fb)
    def count(gaps=(),white=None,black=None,check=0,evade=False):
        if fw<int(white!=None) or fb<int(black!=None):return (0,0)
        if white!=None and codes[white]&2:return (0,0)
        if black!=None and codes[black]&4 and not evade:return (0,0)
        g=groups.copy()
        bit=base
        for x in (*gaps,white,black):
            if x is None:continue
            if occ>>x&1:return (0,0)
            g[codes[x]]-=1
            if x in (white,black):bit^=codes[x]&1
        d=coeff(tuple(g),fw-(white!=None),fb-(black!=None),check)
        ans=[d[bit],d[1-bit]]
        for t,a in missing[i]:
            if not check and a.is_check() and not (evade and a.checkers_mask()==1<<black):continue
            if any(a.occupied>>x&1 for x in gaps):continue
            if white!=None and not a.occupied_co[True]>>white&1:continue
            if black!=None and not a.occupied_co[False]>>black&1:continue
            ans[t]-=1
        return tuple(ans)
    def add(pairs):
        ans=[0,0]
        for a,z in pairs:ans[0]+=a;ans[1]+=z
        return tuple(ans)
    reach=count(check=1)
    dp=add(count((x+8,x+16)) for x in chess.scan_forward(b.pawns&chess.BB_RANK_2))
    merge=add(count((x,x+16)) for x,wing in [(8,0),(15,1)] if p[wing]==1)
    ret=add(count((x,x+8),black=x+16) for x,wing in [(8,0),(15,1)] if p[wing]>=2)
    pre=add(count(white=x) if not b.knights>>x&1 else
            (count() if b.occupied_co[True]>>x&1 else (0,0))
            for y in chess.scan_forward(b.pawns&chess.BB_RANK_7)
            for x in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y]))
    # Count directed moves by conditioning on each possible origin/target
    # rather than walking the Cartesian set of armies. An enemy knight on
    # the capture square may be the unique checker. No other checker can
    # survive a nonking move.
    def capture(dst,src=None,gaps=()):
        if src!=None and (occ>>src)&1:
            if not (b.knights&b.occupied_co[True])>>src&1:return (0,0)
            src=None
        if occ>>dst&1:
            if not (b.occupied_co[False]&~(b.kings|b.queens))>>dst&1:return (0,0)
            return count(gaps,white=src)
        return count(gaps,white=src,black=dst,evade=True)
    moves=[dp]
    for x in chess.scan_forward(b.pawns&b.occupied_co[True]):
        if x not in (8,15):moves.append(count((x+8,)))
        for y in chess.scan_forward(chess.BB_PAWN_ATTACKS[True][x]):
            gaps=()
            if x in (8,15):
                a,d,*_=wings[int(x==15)]
                if b.rooks>>d&1:gaps=(a,)
            moves.append(capture(y,gaps=gaps))
    for j,(a,d,h,*_) in enumerate(wings[:2]):
        if b.rooks>>a&1:
            moves.append(capture(d))
            if p[j]==1:moves.append(capture(h))
        else:moves.append(capture(a))
    for x in chess.scan_forward((~occ|b.knights&b.occupied_co[True])&~nw&chess.BB_ALL):
        for y in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[x]):
            moves.append(capture(y,src=x))
    if not b.queens&b.occupied_co[True]:
        # One free knight is captured on the other king square. With at
        # most one remaining free black knight, subtract its attacks on
        # the new king from all legal placements including evasions.
        y=7-b.king(True)
        moves.append(count(black=y,check=1))
        if fb==2:
            for x in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y]&~occ):
                g=groups.copy()
                g[codes[x]]-=1
                g[codes[y]]-=1
                bit=base^parity(mask(x,y))
                d=coeff(tuple(g),fw,0,0)
                forbidden=[d[bit],d[1-bit]]
                for t,a in missing[i]:
                    if a.knights&a.occupied_co[False]==mask(x,y):forbidden[t]-=1
                moves.append(tuple(-v for v in forbidden))
    return candidates,reach,dp,merge,ret,pre,add(moves)

ref=table('reference.tsv')
assert len(ref)==16875 and sorted(v[0] for v in ref)==list(range(16875))
ref={v[0]:v for v in ref}
def inside(fen):
    b=chess.Board(fen)
    assert fen.endswith(' - -') and fen not in eden and b.is_valid() and len(b.checkers())<2
    i,t=identify(b)
    assert identify(b.mirror())==(mirror[i],1-t)
    return b,i,t
def witness(row,physical=False):
    i,t,h,m,z,p,line=row
    a,j,st=inside(h)
    q,_,opp=inside(p)
    if physical and st:j=mirror[j]
    assert a.turn and (j,st)==(int(i),int(t)) and st!=opp and z.endswith(' b - -')
    assert j<4219
    child=chess.Board(z)
    # No C0 skeleton can match the landing, even if knight counts changed.
    sk=sig(child)
    if sk in corners and (child.knights&corners[sk])==corners[sk]:
        k=index.get((sk,child.occupied_co[True]&corners[sk]))
        if k!=None:
            free=child.knights&~corners[sk]
            assert tuple((free&child.occupied_co[c]).bit_count() for c in (True,False))!=frames[k][2:4]
    return j,a,q
if __name__=='__main__':
    ledger=table(D/'frames_shard1.tsv')
    assert [v[0] for v in ledger]==list(range(4219))
    assert (D/'open_shard1.tsv').read_bytes()==b''
    stats=json.loads((D/'stats_shard1.json').read_text())
    assert stats==json.loads((D/'shard1_stdout.log').read_text().splitlines()[-1])
    remote=json.loads((D/'verified_shard1.json').read_text())
    assert stats.items()<=remote.items()
    for v in ledger:
        i,j=v[0],v[-1]
        assert len(v)==17 and j==mirror[i] and min(v)>=0
        a,c=ref[i],ref[j]
        assert v[:4]==a[:4] and v[4:9:2]==c[4:9:2] and v[5:9:2]==a[5:9:2]
        assert v[1]==sum(x>=2 for x in frames[i][1]) and not a[11] and not c[11]
        assert sum(v[5:7])==sum(v[11:16]) and not v[15]
        n,r,dp,merge,ret,pre,exits=counts(i)
        assert exits==v[5:7], (i,exits,v[5:7])
        assert (n,*r,*dp,sum(merge),sum(ret),sum(pre))==(v[2],*v[3:5],*v[7:11],v[12]),(i,counts(i),v)
        for k in [3,4]:
            assert counts(i)[k][0]+counts(j)[k][1]==a[k+6]
            assert counts(i)[k][1]+counts(j)[k][0]==c[k+6]
    totals=list(map(sum,zip(*ledger)))
    assert [sum(totals[3:5]),sum(totals[5:7]),sum(totals[7:9]),*totals[10:16]]==[stats[k] for k in ('reached','exits','dp','returns','split','prepay','cover_hits','seeds','open')]
    assert stats['both']==stats['exits']*2
    print('PASS ledger, mirror and coefficient counts',totals,flush=True)
    print('PASS independent directed exit totals by frame and starter',sum(totals[5:7]),flush=True)
    print('Outside shard mirrors',sum(v[16]>4218 for v in ledger),'seals',Counter(v[1] for v in ledger),flush=True)
    print('Local GoE exclusions',sum(len(missing[i]) for i in range(4219)),flush=True)

    samples=set()
    for tag,seq,*row in rows(D/'examples_shard1.tsv'):
        witness(row)
        samples.add((int(tag),int(row[1])))
    assert samples==set(product(range(15),range(2)))
    unique=set()
    returns=Counter()
    for t,h,m,z in rows(D/'returns_shard1.tsv'):
        b,j,st=inside(h)
        assert b.turn and st==int(t) and j<4219
        assert (h,m) not in unique
        unique.add((h,m))
        returns[j,st]+=1
    for i in range(4219):
        for t in range(2):assert returns[i,t]==counts(i)[4][t]
    print('PASS example tag/starter pairs',len(samples),'unique returns',len(unique),flush=True)
    n=Counter()
    details=Counter()
    for row in rows(D/'seeds_shard1.tsv'):
        i,b,q=witness(row)
        n[i]+=1
        m=chess.Move.from_uci(row[3])
        if q.board_fen()==chess.STARTING_BOARD_FEN:details['root_base']+=1
        if b.is_check():details['check_evasion']+=1
        if b.piece_type_at(m.from_square)==chess.PAWN and m.to_square-m.from_square==16:
            b.push(m)
            assert b.ep_square!=None and not b.has_legal_en_passant()
            details['phantom_DP']+=1
        if row[3] in ('f2g3','c2b3','f6g8','c6b8'):
            corner={'f2g3':7,'c2b3':0,'c6b8':56,'f6g8':63}[row[3]]
            details[row[3]+' corner '+(b.piece_at(corner).symbol() if b.piece_at(corner) else '-')]+=1
    for v in ledger:assert v[14]==n[v[0]]
    print('PASS source and opposite-base membership, starter parity, mirror parity and seed multiplicities',sum(n.values()),details,flush=True)
    local=json.loads(Path('audit/verified_shard1.json').read_text())
    assert local.pop('chess')=='2.0.0' and remote.pop('chess')=='2.1.0' and local==remote
    print('PASS equal verification JSON except chess version')
