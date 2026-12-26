from opening import *
from audit import play,key,a
import pickle
from collections import deque
layers=[]
S=run(False,layers)
with open('G0.pickle','wb') as out:pickle.dump(S,out)
def has(r,b):
    f,i,j=encode(b)
    return f in r and bit(r[f][i],j)
def unmove(b,capture):
    w=not b.turn
    for t in c.scan_forward(b.occupied_co[w]&(b.knights|b.rooks)):
        for s in c.scan_forward(b.attacks_mask(t)&~b.occupied):
            piece=b.piece_type_at(t)
            if s not in squares or (piece==4 and s!=t^1):continue
            src=b.copy(stack=False);src.turn=w
            src.remove_piece_at(t)
            src.set_piece_at(s,c.Piece(piece,w))
            if capture:src.set_piece_at(t,c.Piece(2,False))
            m=c.Move(s,t)
            for r in ([0,1<<s] if piece==4 and s in corners else [0]):
                src.castling_rights=b.castling_rights|r
                if not src.is_valid() or not src.is_legal(m):continue
                src.push(m);ok=key(src)==key(b);src.pop()
                if ok:yield src.copy(stack=False),m
def reach(b,w):
    if not w:b=b.mirror()
    assert has(S[b.turn],b)
    d=next(k for k in range(int(not b.turn),len(layers),2) if has(layers[k],b))
    out=[]
    for n in reversed(range(d)):
        b,m=next((p,m) for p,m in unmove(b,False) if has(layers[n],p))
        out.append((m if w else a.flip(m)).uci())
    return out[::-1]
def prefix(b,w):
    if b.knights.bit_count()==4:return reach(b,w)
    assert b.knights.bit_count()==3
    q=deque([(b,[])]);seen={key(b)}
    while q:
        x,h=q.popleft()
        if x.turn==False:
            for v,m in unmove(x,True):
                z=v if w else v.mirror()
                if has(S[z.turn],z):return reach(v,w)+[m.uci()]+h
        if len(h)<4:
            for v,m in unmove(x,False):
                if key(v) not in seen:q.append((v,[m.uci()]+h));seen.add(key(v))
    raise AssertionError
cache={};cnt=Counter();maxima=[0]*3
with open('proofs.tsv','w') as log:
    for line in open('forced.tsv'):
        left,right=line.split(' -> ')
        tag,orig,fen,stm,cr,ep,hm,fn,*moves=left.split()
        w=orig=='B'
        b=c.Board(' '.join([fen,stm,cr,ep,hm,fn]))
        k=w,key(b)
        if k not in cache:cache[k]=prefix(b,w)
        path=cache[k]+moves
        r,j,e,_,stop=play(path,w)
        assert key(r)==key(c.Board(right.strip())) and not stop
        maxima=list(map(max,maxima,[max(e),j,r.halfmove_clock]))
        cnt[tag]+=1
        print(tag,'W' if w else 'B',' '.join(path),r.fen(),sep='\t',file=log)
print('complete',cnt,'unique bases',len(cache),'max hm/rep/join',maxima)
def testgap():
    g=c.Board('r1bqkb1r/pppppppp/8/8/8/2N4N/PPPPPPPP/RnBQKBnR w KQkq - 0 1')
    h=c.Board('r1bqkb1r/pppppppp/8/8/4N3/7N/PPPPPPPP/RnBQKBnR w KQkq - 0 1')
    print('gap')
    t=reach(g,True)+['a2a4']
    v=reach(h,False)+'a2a3 b1c3 a3a4 c3b1 e4c3'.split()
    x,r,e,_,_=play(t,True);y,k,d,_,_=play(v,False)
    print(x.fen(),r,e,' '.join(t))
    print(y.fen(),k,d,' '.join(v))
    assert key(x)==key(y) and e[-1]==0 and d[-1]==2
    p=g.copy();p.push_uci('a2a3');p.turn=True
    assert not list(unmove(p,False))
testgap()
