"""Exact G0 BFS. Rows hold bitsets of waiting-side knight pairs."""
import chess as c, numpy as np, itertools as it, sys, random
from collections import Counter
assert __debug__ and c.__version__=='2.0.0'
sq=c.parse_square
corners=list(map(sq,['a1','h1','a8','h8']))
tracks=[(x,x+1 if x%8==0 else x-1) for x in corners]
squares=sorted(list(range(16,48))+sum([list(t) for t in tracks],[]))
P=list(it.combinations(squares,2))
ix={p:i for i,p in enumerate(P)}
N=len(P)
assert N%4==0
def mask(pred):
    return sum(1<<i for i,p in enumerate(P) if pred(*p))
free={s:mask(lambda x,y:s not in (x,y)) for s in squares}
disjoint=[free[x]&free[y] for x,y in P]
clear={w:mask(lambda x,y:not (c.BB_KNIGHT_ATTACKS[x]|c.BB_KNIGHT_ATTACKS[y]) & c.BB_SQUARES[c.E1 if w else c.E8]) for w in [0,1]}
# clear[w] are enemy pairs not checking w
nbr=[[ix[tuple(sorted((z,y)))] for x,y in [(a,b),(b,a)] for z in squares if z!=y and c.BB_KNIGHT_ATTACKS[x]>>z&1] for a,b in P]
F=list(it.product(range(3),repeat=4)) # 0 keeps, 1 displaced, 2 returned
def cr(f):return tuple(x==0 for x in f)
rooks={f:[t[r%2] for t,r in zip(tracks,f)] for f in F}
ok={}
for f in F:
    m=(1<<N)-1
    for s in rooks[f]:m&=free[s]
    ok[f]=m
def bit(m,i):return (m>>i)&1
def enum(m):
    while m:
        b=m&-m; yield b.bit_length()-1;m^=b
def flip(row):
    n=(N+7)//8
    x=np.frombuffer(b''.join(v.to_bytes(n,'little') for v in row),np.uint8).reshape(N,n)
    return [int.from_bytes(a,'little') for a in np.packbits(np.unpackbits(x,axis=1,bitorder='little')[:,:N],axis=0,bitorder='little').T.copy()]
def board(f,i,j,w):
    b=c.Board()
    for s in list(b.pieces(c.KNIGHT,0)|b.pieces(c.KNIGHT,1)|b.pieces(c.ROOK,0)|b.pieces(c.ROOK,1)):b.remove_piece_at(s)
    for s in rooks[f]:b.set_piece_at(s,c.Piece(c.ROOK,s<8))
    for color,p in [(w,P[i]),(not w,P[j])]:
        for s in p:b.set_piece_at(s,c.Piece(c.KNIGHT,color))
    b.turn=bool(w)
    b.castling_rights=sum(1<<s for s,r in zip(corners,f) if not r)
    assert b.is_valid()
    return b
def encode(b):
    f=tuple(0 if bit(b.castling_rights,s) else 2 if bit(b.rooks,s) else 1 for s in corners)
    return (f,ix[tuple(b.pieces(c.KNIGHT,b.turn))],ix[tuple(b.pieces(c.KNIGHT,not b.turn))])
def rows():return [0]*N
def walk(front,w,locked):
    out={}
    for f,r in front.items():
        moves=[]
        for t in ([0,1] if w else [2,3]):
            a=f[t]
            if locked and a==0:continue
            g=f[:t]+(1 if a!=1 else 2,)+f[t+1:]
            moves.append((free[rooks[g][t]],out.setdefault(g,rows())))
        dest=out.setdefault(f,rows())
        for i,x in enumerate(r):
            y=x & clear[w]
            if not y:continue
            for k in nbr[i]:dest[k]|=y
            for h,d in moves:d[i]|=y
    for f,r in out.items():
        m=ok[f]
        for i,x in enumerate(r):
            if x:r[i]=x&m&disjoint[i] if bit(m,i) else 0
    return out
def check(f,i,j,w,locked):
    b=board(f,i,j,w)
    assert encode(b)==(f,i,j)
    assert b.is_check()==(not bit(clear[w],j))
    assert not b.is_checkmate() and any(b.is_zeroing(u) for u in b.legal_moves)
    edges=set()
    for u in b.legal_moves:
        assert not b.is_castling(u)
        if b.is_zeroing(u):continue
        b.push(u)
        g,k,l=encode(b)
        if not locked or cr(f)==cr(g):edges.add((g,l,k))
        b.pop()
    r=rows();r[i]=1<<j
    assert edges=={(g,k,l) for g,z in walk({f:r},w,locked).items() for k,v in enumerate(z) for l in enum(v)}
def witness(layers,f,i,j):
    line=[]
    for d in range(len(layers)-1,0,-1):
        b=board(f,i,j,not d%2)
        for g,r in layers[d-1].items():
            if sum(x!=y for x,y in zip(g,f))>1:continue
            for k in ([j] if g!=f else nbr[j]):
                if bit(r[k],i):
                    a=board(g,k,i,d%2)
                    if a.is_check():continue
                    u=c.Move((a.occupied&~b.occupied).bit_length()-1,(b.occupied&~a.occupied).bit_length()-1)
                    if a.is_legal(u):
                        a.push(u)
                        if encode(a)==(f,i,j):break
            else:continue
            break
        else:raise AssertionError()
        line.append(u.uci()); f,i,j=g,k,i
    b=board(f,i,j,True)
    print('start',b.fen(),'path',' '.join(line[::-1]))
    for u in reversed(line):
        assert not b.is_game_over()
        b.push_uci(u)
    assert b.halfmove_clock==len(line) and not b.is_repetition(2)
    print('end',b.fen(),'reset',next(u for u in b.legal_moves if b.is_zeroing(u)))
def run(locked,save=None):
    print('fixed rights' if locked else 'ordinary')
    front={}
    for f in F:
        if (locked and 1 not in f) or not any(f):
            r=rows();r[ix[(1,6)]]=1<<ix[(57,62)];front[f]=r
    layers=[];seen=[{},{}];count=Counter();depths={}
    rng=random.Random(252)
    while front:
        d=len(layers);w=not d%2
        tot=chk=samples=0
        for f,r in front.items():
            a=sum(x.bit_count() for x in r);t=sum((x&~clear[w]).bit_count() for x in r)
            assert a
            tot+=a;chk+=t;count[f,w]+=a
            depths[cr(f),'all']=d
            if a>t:depths[cr(f),'free']=d
            for filt in [clear[w],~clear[w]]:
                which=[i for i,x in enumerate(r) if x&filt]
                if which:
                    i=rng.choice(which); j=rng.choice(list(enum(r[i]&filt)))
                    check(f,i,j,w,locked);samples+=1
            s=seen[w].setdefault(f,rows())
            for i,x in enumerate(r):s[i]|=x
        print(d,tot,chk,samples)
        layers.append(front)
        if save is not None:save.append(front)
        nxt={}
        for f,r in walk(front,w,locked).items():
            r=flip(r)
            if f in seen[not w]:r=[a&~b for a,b in zip(r,seen[not w][f])]
            if any(r):nxt[f]=r
        front=nxt
    print('total',sum(count.values()),'max depth',len(layers)-1)
    for rights in sorted(set(map(cr,F))):
        print('rights',''.join(ch for ch,v in zip('QKqk',rights) if v) or '-',depths[rights,'all'],depths[rights,'free'])
    f,r=next(iter(layers[-1].items()));i=next(i for i,x in enumerate(r) if x)
    witness(layers,f,i,next(enum(r[i])))
    # union across rights, restricted to same physical rook placement
    union={}
    for w in range(2):
        for f,r in seen[w].items():
            z=union.setdefault((tuple(rooks[f]),w),rows())
            for i,x in enumerate(r):z[i]|=x
    print('without rights',sum(x.bit_count() for z in union.values() for x in z))
    return seen
if __name__=='__main__':
    print(sys.version,c.__version__,np.__version__)
    assert run(False)==run(True)
    print('all distances complete, fixed-right reach sets equal')
