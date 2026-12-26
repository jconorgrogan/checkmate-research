from audit import *
import random
rng=random.Random(14)
def record(name,w,line,expect=None):
    if isinstance(line,str):line=line.split()
    b,r,e,cs,t=play(line,w,True)
    print(name,'W' if w else 'B',len(line),b.fen(),'mate',b.is_checkmate(),'epochs',e,'rep',r,'stop',t)
    print(' '.join(line))
    assert (t[1] if t else None)==expect
    if expect=='CHECKMATE':assert t[0]==len(line)
    return b,r
def route(b,n,mate=False):
    for _ in range(5000):
        a=b.copy();seen={key(a)};line=[]
        for i in range(n):
            moves=[m for m in a.legal_moves if a.piece_type_at(m.from_square)==c.KNIGHT and not a.is_capture(m) and not a.gives_check(m)]
            rng.shuffle(moves)
            for u in moves:
                a.push(u)
                if key(a) not in seen:
                    seen.add(key(a));line.append(u.uci());break
                a.pop()
            else:break
        if len(line)!=n:continue
        if mate:
            if not a.is_legal(c.Move.from_uci('d8h4')):continue
            a.push_uci('d8h4')
            if not a.is_checkmate():continue
            return line+['d8h4']
        if any(a.is_zeroing(m) for m in a.legal_moves):return line
    raise RuntimeError
M='CHECKMATE';D='SEVENTYFIVE_MOVES';R='FIVEFOLD_REPETITION'
fool='f2f3 e7e5 g2g4 d8h4'
b,r=record('fixed four',True,fool,M)
assert b.occupied.bit_count()==32 and b.pawns.bit_count()==16
alt,_=record('fixed five',False,'e7e6 f2f3 e6e5 g2g4 d8h4',M)
assert key(b)==key(alt)
# exact earliest mate census via python-chess
def tree(b,d):
    if d==0:return 1,int(b.is_checkmate())
    nodes=mates=0
    for u in list(b.legal_moves):
        b.push(u)
        a,m=tree(b,d-1)
        nodes+=a;mates+=m
        b.pop()
    return nodes,mates
for d in range(1,5):print('depth',d,tree(c.Board(),d))
base='f2f3 a7a6 g2g4 e7e5'.split()
p='a7a6 f2f3 e7e5 g2g4 f8e7 b1c3 e7d6 c3b1 d6f8'.split()
q='e7e6 f2f3 a7a6 g2g4 e6e5'.split()
assert key(play(base)[0])==key(play(p,False)[0])==key(play(q,False)[0])
tail=route(play(base)[0],149,True)
x,_=record('boundary',True,base+tail,M)
assert not x.is_seventyfive_moves() and x.halfmove_clock==150
y,r=record('five extra',False,p+tail,D)
assert r==1 and y.is_checkmate() and y.halfmove_clock==155
z,_=record('split fix',False,q+tail,M)
assert key(x)==key(y)==key(z)
base='e2e4 e7e5 f1c4 b8c6 g1e2 c6b8 f2f3 d7d6'.split()
p=base+['e1g1']
q=base+'e1f2 b8c6 h1f1 c6b8 f2g1'.split()
assert key(play(p)[0])==key(play(q)[0])
tail=route(play(p)[0],148)
for n in [144,145,146,147,148]:
    a1=play(p+tail[:n])[0]
    u=next(m.uci() for m in a1.legal_moves if a1.is_zeroing(m))
    x,_=record('castle',True,p+tail[:n]+[u])
    y,r=record('simulation',True,q+tail[:n]+[u],D if n>=145 else None)
    assert key(x)==key(y) and r==1
# rights loss within a later epoch that disappears on stripping
L='b1c3 b8c6 c3b1 c6b8 '.split()
base=['h2h3'] # Black to play
loop=[a.flip(c.Move.from_uci(u)).uci() for u in L]
strip=stripseq(False,'q')
line=base+loop*3+strip+loop*2
x,r=record('merger before',True,line)
assert r==4
s=stripseq(True,'q')+line
y,r=record('merger after',True,s,R)
assert r>=5 and key(x)==key(y)
z,r=record('merger erased',True,erase(s,True))
assert key(z)==key(x) and r==1
# E0 path, strict hm 149 and then reset
tail=route(c.Board(),149)
b=play(tail)[0]
reset=next(m.uci() for m in b.legal_moves if b.is_zeroing(m))
record('E0',True,tail+[reset])
for k in range(1,5):
    y,r=record('strip'+str(k),True,stripseq(True,'KQkq'[:k])+tail+[reset],D)
    assert r<5
# The same placement and turn with exact right preservation, at offsets +1 and +2.
wa='f2f3 a7a6 g2g4 e7e5 '
ba='a7a6 f2f3 e7e5 g2g4 '
for delta,w,lo,hi in [(1,True,wa+'b1c3 f8c5',ba+' f8e7 b1c3 e7c5'),(2,False,ba+'f8c5 f1h3',ba+'f8e7 f1g2 e7c5 g2h3')]:
    lo=lo.split();hi=hi.split();v=w if delta==2 else not w
    b=play(lo,w)[0]
    assert key(b)==key(play(hi,v)[0])
    t=route(b,149-b.halfmove_clock)
    for hm in (147,148,149):
        sub=t[:hm-b.halfmove_clock]
        f=play(lo+sub,w)[0]
        u=next(m.uci() for m in f.legal_moves if f.is_zeroing(m))
        y,r=record('baseline',w,lo+sub+[u])
        z,r=record('split+'+str(delta),v,hi+sub+[u],D if hm+delta>=150 else None)
        assert r==1 and key(y)==key(z)
