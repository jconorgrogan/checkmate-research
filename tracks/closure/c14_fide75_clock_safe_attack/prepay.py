from audit import *
from itertools import product
def make(s,w):
    for initial,wait in product([c.B1,c.G1],['b8a6','b8c6','g8f6','g8h6']):
        b=initial_board=globals()['initial'](w)
        for step in [8,16]:
            target=s-step
            def paths(p,n):
                if p[-1]==target:yield p;return
                if n:
                    for t in c.scan_forward(c.BB_KNIGHT_ATTACKS[p[-1]]):
                        if t not in p and 16<=t<48 and not c.BB_KNIGHT_ATTACKS[c.E8]>>t&1:
                            yield from paths(p+[t],n-1)
            for p in paths([initial],4):
                walk=p+p[-2::-1]
                white=[c.Move(i,j).uci() for i,j in zip(walk,walk[1:])]
                black=[c.Move(s,target).uci()]+[wait,wait[2:]+wait[:2]]*((len(white)-1)//2+int(not w))
                path=[]
                while white or black:path.append((white if w^(len(path)%2) else black).pop(0))
                a=b.copy()
                for t in path:
                    if not a.is_legal(c.Move.from_uci(t)):break
                    a.push_uci(t)
                else:
                    z=globals()['initial'](not w);z.remove_piece_at(s)
                    if key(a)==key(z):
                        r=play(path,w)
                        assert r[0].is_valid() and r[-1] is None
                        print(c.square_name(s),'W' if w else 'B',len(path),r[1],r[2],a.fen(),' '.join(path))
                        return a.halfmove_clock
    raise AssertionError
print('final max',max(make(s,w) for w,s in product([True,False],range(48,56))))
def bishop(w,wing):
    if wing=='k':
        path='g1f3 f3e5 e5g6 g6f8 f8g6 g6e5 e5f3 f3g1'.split()
        trip='h8g8 g8f8 f8h8'.split()
        wait='g8f6 f6g8'.split()
        home=c.F8
    else:
        path='b1a3 a3c4 c4b6 b6c8 c8b6 b6c4 c4a3 a3b1'.split()
        trip='a8b8 b8c8 c8a8'.split()
        wait='b8c6 c6b8'.split()
        home=c.C8
    # Black waits until c8/f8 has cleared, with the relevant knight out.
    for n in range(1,5):
        white=path+['b1a3','a3b1']*n
        bn=len(white)+(1 if not w else -1)
        for t in range(5,bn-3,2):
            black=(wait*bn)[:t]+trip+(wait*bn)[1:bn-t-2]
            assert len(black)==bn
            a=initial(w);line=[];y=white.copy()
            while y or black:
                u=(y if a.turn else black).pop(0)
                if not a.is_legal(c.Move.from_uci(u)):break
                a.push_uci(u);line.append(u)
            else:
                z=initial(not w);z.remove_piece_at(home)
                z.castling_rights &= ~(c.BB_H8 if wing=='k' else c.BB_A8)
                if key(a)==key(z):
                    _,r,e,_,_=play(line,w)
                    print(wing,w,r,e,a.fen(),' '.join(line))
                    return e[-1]
    raise AssertionError
mx=max(bishop(w,wing) for w,wing in product([False,True],['k','q']))
print('bishop',mx,29+1+mx,149-30-mx,150-30-mx)
