from opening import *
import pickle,itertools
with open('N.pickle','rb') as fp:L=pickle.load(fp)
with open('G0.pickle','rb') as fp:S=pickle.load(fp)
def rights(b):
    return tuple(0 if b.castling_rights>>x&1 else 2 if b.rooks>>x&1 else 1 for x in corners)
def exists(src,b):
    return bit(src[b.turn][rights(b)][ix[tuple(b.pieces(2,True))]],next(iter(b.pieces(2,False))))
def src0(starter,b):
    if starter:b=b.mirror()
    f,i,j=encode(b)
    return bit(S[b.turn][f][i],j)
def copy(b,path):
    b=b.copy(stack=False)
    for m in path:
        if not b.is_legal(m):return None
        b.push(m)
    return b
def equal(b,g):return b and b._transposition_key()==g._transposition_key()
def changed(b,x,y):
    a=b.copy(stack=False);p=a.remove_piece_at(x)
    assert p and not a.piece_at(y)
    a.set_piece_at(y,p)
    return a
def knight(start,b,path,g):
    m=path[-1]
    for y in squares:
        if bit(b.occupied,y) or not bit(c.BB_KNIGHT_ATTACKS[m.to_square],y):continue
        a=changed(b,m.from_square,y)
        if not a.is_valid() or not exists(L[1-start],a):continue
        q=path[:-1]+[c.Move(y,m.to_square)]
        if equal(copy(a,q),g):return a,q
    if len(path)==4 and b.piece_type_at(path[2].from_square)==2:
        n=path[2]
        for y in squares:
            if bit(b.occupied,y) or not bit(c.BB_KNIGHT_ATTACKS[n.to_square],y):continue
            a=changed(b,n.from_square,y)
            if a.is_valid() and exists(L[1-start],a):
                q=path[:2]+[c.Move(y,n.to_square),m]
                if equal(copy(a,q),g):return a,q
def stage(start,b,cap,g,bmove=None):
    # Take final White rook setup from the desired W3 position.
    a=b.copy(stack=False)
    if bmove:
        for x in (0,1,6,7):a.remove_piece_at(x)
        for x in g.pieces(4,True):a.set_piece_at(x,c.Piece(4,True))
        a.castling_rights=g.castling_rights&c.BB_RANK_1|b.castling_rights&c.BB_RANK_8
    v=next(x for x in a.pieces(2,True) if x!=cap.to_square)
    for orig in a.pieces(4,True):
        if bit(a.castling_rights,orig):continue
        z=changed(a,orig,orig^1)
        for x in squares:
            if bit(z.occupied,x) or not bit(c.BB_KNIGHT_ATTACKS[v],x):continue
            p=changed(z,v,x);p.set_piece_at(v,c.Piece(2,False))
            if not p.is_valid() or not src0(1-start,p):continue
            first=[cap,c.Move(x,v)]
            mid=copy(p,first)
            if not mid:continue
            for m in ([bmove] if bmove else quiet(mid)):
                q=first+[m,c.Move(orig^1,orig)]
                if not bmove:q.append(c.Move(m.to_square,m.from_square))
                if equal(copy(p,q),g):return p,q
    for t in squares:
        if bit(a.occupied,t) or not bit(c.BB_KNIGHT_ATTACKS[v],t):continue
        for x in squares:
            if bit(a.occupied,x) or not bit(c.BB_KNIGHT_ATTACKS[t],x):continue
            p=changed(a,v,x);p.set_piece_at(t,c.Piece(2,False))
            if not p.is_valid() or not src0(1-start,p):continue
            first=[cap,c.Move(x,t)]
            mid=copy(p,first)
            if not mid:continue
            for m in ([bmove] if bmove else list(mid.legal_moves)):
                if mid.is_zeroing(m):continue
                q=first+[m,c.Move(t,v)]
                if not bmove:q.append(c.Move(m.to_square,m.from_square))
                if equal(copy(p,q),g):return p,q
def quiet(b):
    return [m for m in b.legal_moves if not b.is_zeroing(m)]
def obligation(m):
    return all(sum(bit(m,t) for t in z)<=1 for z in [(0,7),(56,63)])
count=Counter()
def save(tag,cert,goal):
    if not cert:
        print('FAILED',tag,start,b.fen(),goal.fen());raise AssertionError
    p,q=cert
    a=copy(p,q)
    assert equal(a,goal) and a.halfmove_clock<=(10 if tag=="short" else 3) and a.is_valid()
    print(tag,'WB'[start],p.fen(),' '.join(m.uci() for m in q),'->',goal.fen(),file=log)
    count[tag]+=1
with open('forced.tsv','w') as log:
    for row in open('captures.log'):
        if not row.startswith('DIFF'):continue
        x=row.split()
        start=int(x[1]=='B');b=c.Board(' '.join(x[2:8]))
        assert b.is_check() and b.turn==False and exists(L[start],b) and not exists(L[1-start],b)
        count['checked']+=1
        if not obligation(b.castling_rights):continue
        count['reduced']+=1
        assert b.castling_rights&c.BB_RANK_8
        for cap in list(b.legal_moves):
            assert b.is_capture(cap) and b.piece_type_at(cap.from_square)==1
            a=copy(b,[cap])
            save('short',stage(start,b,cap,a),a)
            for m in quiet(a):
                t=copy(a,[m]);path=[cap,m]
                if a.piece_type_at(m.from_square)==2:
                    save('N1',knight(start,b,path,t),t);continue
                assert a.piece_type_at(m.from_square)==4
                for n in quiet(t):
                    y=copy(t,[n])
                    if not (y.castling_rights&c.BB_RANK_8):
                        count['discard']+=1;continue
                    assert not t.is_castling(n)
                    for o in quiet(y):
                        g=copy(y,[o]);p=path+[n,o]
                        if y.piece_type_at(o.from_square)==2:
                            save('N3',knight(start,b,p,g),g)
                        else:
                            assert y.piece_type_at(o.from_square)==4
                            save('R3',stage(start,b,cap,g,n),g)
print(count)
