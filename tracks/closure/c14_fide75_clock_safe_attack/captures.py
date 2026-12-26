"""White first capture, either starter. Material after that capture is fixed."""
from opening import *
import pickle
with open('G0.pickle','rb') as fp:S=pickle.load(fp)
perm=[ix[tuple(sorted((x^56,y^56)))] for x,y in P]
def reflect(r):
    a=flip(r)
    b=flip([a[i] for i in perm])
    return [b[i] for i in perm]
T={f[2:]+f[:2]:reflect(r) for f,r in S[False].items()}
def occupied(s):return ((1<<N)-1)^free[s]
def rook_step(f,t):return f[:t]+(1 if f[t]!=1 else 2,)+f[t+1:]
def seed(src,lost):
    # Rows always White pairs, bits Black pairs (rook loss) or single squares (knight loss).
    out={}
    for f,r in src.items():
        if lost is not None:
            s=rooks[f][lost]
            g=f[:lost]+(3,)+f[lost+1:]
            z=out.setdefault(g,rows())
            for i,x in enumerate(r):
                if not x:continue
                for k in hits[s][i]:z[k]|=x&clear[True]
        else:
            z=out.setdefault(f,rows())
            for i,x in enumerate(r):
                if not x:continue
                for k in nbr[i]:
                    s=added[i,k]
                    z[k]|=reducepair(x,s)
            for t in (0,1):
                g=rook_step(f,t);s=rooks[g][t];z=out.setdefault(g,rows())
                for i,x in enumerate(r):
                    if x:z[i]|=reducepair(x,s)
    return out
added={(i,k):next(iter(set(P[k])-set(P[i]))) for i in range(N) for k in nbr[i]}
hits={s:[[k for k in nbr[i] if added[i,k]==s] for i in range(N)] for s in sum([list(v) for v in tracks[2:]],[])}
def reducepair(x,s):
    # The surviving lone knight must not check e1. Capturing a checker is allowed.
    m=0
    for j in enum(x&occupied(s)):
        a,b=P[j];m|=1<<(a^b^s)
    return m&~c.BB_KNIGHT_ATTACKS[c.E1]
def solve(src,lost):
    multi=lost is not None
    front=seed(src,lost);seen=[{},{}]
    adj={s:sum(1<<t for t in squares if c.BB_KNIGHT_ATTACKS[s]>>t&1) for s in squares}
    def legal(f):
        o=(1<<N)-1
        for t,v in enumerate(f):
            if v!=3:o&=free[tracks[t][v%2]]
        return o
    allowed={f:legal(f) for f in front}
    fmask={f:sum(1<<tracks[t][v%2] for t,v in enumerate(f) if v!=3) for f in front}
    d=0;total=0
    while front:
        w=bool(d%2);out={};n=0
        for f,r in front.items():
            dest=out.setdefault(f,rows())
            prev=seen[w].setdefault(f,rows())
            rm=[]
            for t in ([0,1] if w else [2,3]):
                if t==lost:continue
                g=rook_step(f,t);s=tracks[t][g[t]%2]
                rm.append((s,out.setdefault(g,rows())))
            live=rows()
            for i,x in enumerate(r):
                x &= ~prev[i]
                if not x:continue
                if not bit(allowed[f],i):continue
                x &= allowed[f]&disjoint[i] if multi else ~(fmask[f]|(1<<P[i][0])|(1<<P[i][1]))
                if not x:continue
                n+=x.bit_count();prev[i]|=x
                if w:x&=clear[True] if multi else ~c.BB_KNIGHT_ATTACKS[c.E1]
                elif not bit(clear[False],i):continue
                if not x:continue
                for s,z in rm:z[i]|=x # collision tested at next layer
                if w:
                    for k in nbr[i]:dest[k]|=x
                elif multi:live[i]=x
                else:
                    for k in enum(x):dest[i]|=adj[k]
            if not w and multi:
                moved=rows()
                for j,x in enumerate(flip(live)):
                    if x:
                        for k in nbr[j]:moved[k]|=x
                for i,x in enumerate(flip(moved)):dest[i]|=x
        print('layer',d,n);total+=n
        if not n:break
        front=out;d+=1
    print('total',total,'max after first capture',d-1)
    assert d<=150
    return seen
def diff(a,b):
    z=Counter()
    for w in [0,1]:
        for f,r in a[w].items():
            for i,(x,y) in enumerate(zip(r,b[w][f])):
                if x&~y:z[sum(cr(f))]+= (x&~y).bit_count()
    return z
def show(a,b,starter):
    for w in [0,1]:
        for f,r in a[w].items():
            for i,(x,y) in enumerate(zip(r,b[w][f])):
                for j in enum(x&~y):
                    z=c.Board()
                    for q in c.scan_forward(z.knights|z.rooks):z.remove_piece_at(q)
                    for q in rooks[f]:z.set_piece_at(q,c.Piece(4,q<8))
                    for q in P[i]:z.set_piece_at(q,c.Piece(2,True))
                    z.set_piece_at(j,c.Piece(2,False));z.turn=bool(w)
                    z.castling_rights=sum(1<<s for s,r in zip(corners,f) if not r)
                    assert z.is_valid() and not z.is_checkmate()
                    masks=[]
                    for g in F:
                        if rooks[g]==rooks[f] and bit(b[w][g][i],j):masks.append(''.join(k for k,t in zip('QKqk',g) if not t) or '-')
                    print('DIFF',starter,z.fen(),masks)
for lost in (None,2,3):
    print('loss',lost)
    a=solve(S[True],lost);b=solve(T,lost)
    print('differences',diff(a,b),diff(b,a))
    if lost is None:
        with open('N.pickle','wb') as fp:pickle.dump((a,b),fp)
    if lost is None:show(a,b,"W");show(b,a,"B")
