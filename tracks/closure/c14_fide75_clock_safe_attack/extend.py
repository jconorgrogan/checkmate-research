from opening import *
from pathlib import Path
import pickle
cache=Path('G0.pickle')
S=run(False)
with cache.open('wb') as fp:pickle.dump(S,fp)

perm=[ix[tuple(sorted((x^56,y^56)))] for x,y in P]
def reflected(r):
    a=flip(r)
    return [fliprow for fliprow in flip([a[i] for i in perm])]
T=[{},{}]
for w in [0,1]:
    for f,r in S[w].items():
        a=reflected(r)
        T[1-w][f[2:]+f[:2]]=[a[i] for i in perm]
def states(d):
    for f,r in d.items():
        for i,x in enumerate(r):
            for j in enum(x):yield f,i,j
def minus(d,z):
    return {f:[x&~y for x,y in zip(r,z[f])] for f,r in d.items()}
def size(d):
    return sum(x.bit_count() for r in d.values() for x in r)
def safe(d,w,m=-1):
    return {f:[(x&clear[w]&m if bit(m,i) else 0) for i,x in enumerate(r)] for f,r in d.items()}
for w in [0,1]:
    D=minus(safe(S[w],w),{f:flip(r) for f,r in T[1-w].items()})
    print('no direct return',w,size(D))
    bad=Counter()
    for f,i,j in states(D):
        b=board(f,i,j,w)
        out=[u for u in b.legal_moves if not b.is_zeroing(u)]
        bad[len(out),sum(not b.gives_check(u) for u in out)]+=1
    print(bad)
    unc=Counter()
    for f,i,j in states(D):
        b=board(f,i,j,w)
        for u in list(b.legal_moves):
            if b.is_zeroing(u):continue
            b.push(u)
            g,k,l=encode(b)
            if not b.is_check() and not bit(T[w][g][l],k):
                unc[b.fen()]+=1
            b.pop()
    print('still no return',unc)
    assert not unc
def back(f,i,j,w,avoid):
    # unplay the previous move (by not w) without changing the mask, or restore a right
    for k in nbr[j]:
        if bit(ok[f]&disjoint[i]&clear[w]&free[avoid],k):yield f,k,i
    for t in ([0,1] if not w else [2,3]):
        if not f[t]:continue
        for val in ([0,2] if f[t]==1 else [1]):
            g=f[:t]+(val,)+f[t+1:]
            if bit(ok[g],i) and bit(ok[g],j):yield g,j,i
def valid(g):return bit(free[s],g[1]) and bit(free[s]&covered[g[0]][g[1]],g[2])
def solve(p,depth=4):
    seen={p};q=[[p]]
    for n in range(depth):
        z=[]
        for path in q:
            for a in back(path[-1][0],path[-1][2],path[-1][1],False,s+8):
                for g,l,i in back(*a,True,s+8):
                    k=(g,i,l)
                    if k in seen:continue
                    y=path+[a,k]
                    if valid(k):return y
                    seen.add(k);z.append(y)
        q=z
    return None
def single(q):
    for a in back(*q,True,s):
        f,i,j=a
        if bit(opp[1][f][j],i):return f,j,i
def verify(path):
    def pushdiff(b,goal):
        u=c.Move((b.occupied&~goal.occupied).bit_length()-1,(goal.occupied&~b.occupied).bit_length()-1)
        assert b.is_legal(u)
        b.push(u)
        assert encode(b)==encode(goal)
    def dbl(p):
        b=board(*p,True)
        b.push(c.Move(s-8,s+8))
        return b
    k=path[-1];a=single(k)
    b=board(*a,True)
    b.push_uci(c.Move(s-8,s).uci())
    goal=board(*k,True);goal.push_uci(c.Move(s-8,s).uci());goal.turn=True
    pushdiff(b,goal)
    b.push_uci(c.Move(s,s+8).uci())
    assert b._transposition_key()==dbl(k)._transposition_key()
    for i,q in enumerate(path[-2::-1]):
        g=board(q[0],q[2],q[1],False) if i%2 else board(*q,True)
        g.remove_piece_at(s-8);g.set_piece_at(s+8,c.Piece(c.PAWN,True))
        pushdiff(b,g)
    assert b._transposition_key()==dbl(path[0])._transposition_key() and b.halfmove_clock==len(path)-1
    return ' '.join(m.uci() for m in b.move_stack)

for active,opp in [(S,T),(T,S)]:
    for file in range(8):
        s=16+file
        target=safe(active[1],1,free[s]&free[s+8])
        # wtm opp -> single -> black quiet -> WTM -> single.
        start=safe(opp[1],1,free[s])
        moved=walk({f:flip(r) for f,r in start.items()},0,False)
        covered={f:flip(r) for f,r in moved.items()}
        miss=minus(target,covered)
        print('double',active is S,file,size(target),size(miss))
        if size(miss):
            print('example',board(*next(states(miss)),True).fen())

        results=Counter()
        for p in states(miss):
            path=solve(p)
            if path:
                line=verify(path)
                if not results[len(path)-1]:print('repair',len(path)-1,board(*single(path[-1]),True).fen(),line)
                results[len(path)-1]+=1
            else:
                if not results[-1]:print('open',board(*p,True).fen())
                results[-1]+=1
        print(results)
        hist=Counter();cnt=0
        residual=[]
        for f,i,j in states(miss):
            b=board(f,i,j,True);b.push_uci(c.Move(s-8,s+8).uci())
            for u in list(b.legal_moves):
                if b.is_zeroing(u):continue
                cnt+=1
                b.push(u)
                if u.to_square==s-8:
                    def preds():
                        for t in squares:
                            if not bit(c.BB_KNIGHT_ATTACKS[s-8],t):continue
                            k=ix[tuple(sorted((t,next(iter(b.pieces(2,False)-c.SquareSet([s-8]))))))] if not bit(b.occupied,t) else None
                            if k is not None and bit(clear[1],k) and t!=s+8:yield f,i,k
                else:
                    def preds():
                        for g,x,y in back(*encode(b),True,s+8):yield g,y,x
                for z in preds():
                    if not valid(z):continue
                    v=single(z)
                    a=board(*v,True)
                    a.push_uci(c.Move(s-8,s).uci())
                    goal=board(*z,True);goal.push_uci(c.Move(s-8,s).uci())
                    def delta(a,g):return c.Move((a.occupied&~g.occupied).bit_length()-1,(g.occupied&~a.occupied).bit_length()-1)
                    a.push_uci(delta(a,goal).uci())
                    a.push_uci(c.Move(s,s+8).uci())
                    a.push_uci(delta(a,b).uci())
                    assert a._transposition_key()==b._transposition_key() and a.halfmove_clock==1
                    break
                else:
                    hist[(u.uci(),b.is_check())]+=1
                    residual.append(b.copy())
                b.pop()
        print('quiet',cnt,'residual',len(residual),len({b._transposition_key() for b in residual}),hist.most_common(10))
        assert not residual and results[2]==size(miss)
