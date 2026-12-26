"""Independent chess replay and interior membership test. Run without -O."""
import csv, chess as C, itertools, json, sys, time
from pathlib import Path
from collections import Counter
if not __debug__: raise RuntimeError("assertions required")
S=Path(__file__).resolve().parents[2]/'phase5/s04_cr0_exhaustive_closure'

def rows(path):
    with open(path) as f: yield from csv.reader(f,delimiter='\t')

def key(b):
    return ' '.join(b.fen(en_passant='legal').split()[:4])

def start(t,full=False):
    b=C.Board()
    b.turn=not int(t)
    if not full:b.castling_rights=0
    return b

def play(b,line):
    for s in line.split():
        m=C.Move.from_uci(s)
        assert b.is_legal(m),(b,s)
        b.push(m)
    return b

eden={key(b) for x in S.joinpath('eden.txt').read_text().splitlines()
      for b in (C.Board(x),C.Board(x).mirror())}
assert len(eden)==1860

def reached(b,st):
    # Reimplement the frame / phi / Eden test without the C++ bitboard code.
    assert b.is_valid() and not b.castling_rights and not b.has_legal_en_passant()
    assert len(b.checkers())<2 and key(b) not in eden
    phi=int(not b.turn)
    for color in (C.WHITE,C.BLACK):
        home=0 if color else 56
        up=8 if color else -8
        pieces=lambda p:set(b.pieces(p,color))
        k=b.king(color)
        assert k in (home+3,home+4)
        phi^=int(k==home+3)
        assert pieces(C.BISHOP)=={home+2,home+5}
        assert not pieces(C.QUEEN) or (k==home+4 and pieces(C.QUEEN)=={home+3})
        pawns=pieces(C.PAWN)
        assert len(pawns)==8 and {home+up+i for i in range(1,7)}<=pawns
        rooks=pieces(C.ROOK)
        seals=0
        for f,delta in ((0,1),(7,-1)):
            a=home+f
            adj=a+delta
            if a+up in pawns:
                assert len(rooks & {a,adj})==1
                phi^=int(adj in rooks)
                rooks-={a,adj}
            elif a+2*up in pawns:
                assert len(rooks & {a,adj,a+up})==1
                phi^=int(a in rooks)
                rooks-={a,adj,a+up}
            else:
                assert adj in rooks and adj+2*up in pawns and b.piece_type_at(a)==C.KNIGHT
                rooks.remove(adj)
                seals+=1
                phi^=int(a in (C.A1,C.H8))
        assert not rooks and len(b.pieces(C.KNIGHT,not color))==2-seals
        for sq in pieces(C.KNIGHT):phi^=(sq%8+sq//8)&1
    assert phi==int(st),(key(b),st,phi)

def archives():
    reg=list(rows(S/'out/regression.tsv'))
    assert len(reg)==94
    for expected,(name,src,m,z,w,g) in itertools.zip_longest(reg,rows(S/'cases.tsv')):
        full=name.startswith('G')
        assert expected==[name,'full' if full else 'pure',z]
        for side,line in enumerate((w,g)):
            b=start(side,full)
            if not full and not side:
                head,last=line.rsplit(' ',1)
                assert m==last and key(play(b,head))==src
                reached(b,0)
                line=last
            assert key(play(b,line))==z and b.is_valid() and not b.castling_rights
    pre=set()
    for f,t,line in rows(S/'out/prefixes.tsv'):
        goal=start(1-int(t));goal.remove_piece_at(48+int(f))
        assert key(play(start(t),line))==key(goal)
        pre.add((int(f),int(t)))
    assert pre==set(itertools.product(range(8),range(2)))
    data=list(rows(S/'out/examples.tsv'))
    if len(data[-1])!=9:
        assert len(data[-1])==7
        data.pop()
    assert len(data)==18
    for tag,line,i,t,h,m,z,a,q in data:
        b=play(start(t),line)
        assert key(b)==h
        reached(b,t)
        assert key(play(b,m))==z and not b.has_legal_en_passant()
        if tag=='0':assert b.ep_square is not None
        if tag=='5':assert b.is_check()
        b=C.Board(a);reached(b,1-int(t))
        assert key(play(b,q))==z and b.is_valid()
    print('python-chess',C.__version__,'regression 94 prefixes 16 examples 18',flush=True)

def inputs(path):
    data=rows(path)
    a=next(data,None)
    if a is None:return
    if any('/' in v for v in a):
        data=itertools.chain([a],data)
        if len(a)==5:indices=[0,1,2,3,4]
        else:
            assert len(a)==3
            f=next(i for i,v in enumerate(a) if '/' in v)
            t=next(i for i,v in enumerate(a) if v.lower() in ('0','1','w','b','white','black'))
            indices=[None,t,f,3-t-f,None]
    else:
        names=[s.lower() for s in a]
        def col(opts):return next((names.index(s) for s in opts.split() if s in names),None)
        indices=list(map(col,['id frame frame_id','starter st start side','fen src source parent src_fen parent_fen source_fen','move uci move_uci','landing target child target_fen landing_fen child_fen']))
    for row in data:
        i,t,h,m,x=[row[j] if j is not None else None for j in indices]
        st={'w':'0','white':'0','b':'1','black':'1','0':'0','1':'1'}[t.lower()]
        yield i or '-',st,h,m,x

def verify(src,proofs,allow_open=False):
    moves,rules=Counter(),Counter()
    n=mates=0
    for req,r in itertools.zip_longest(inputs(src),rows(proofs)):
        i,t,h,m,x,a,q,rule=r
        fi,ft,fh,fm,fx=req
        assert (i,t,m)==(fi,ft,fm)
        b=C.Board(fh);reached(b,t)
        assert key(b)==h and key(play(b,m))==x and b.is_valid()
        assert fx is None or fx==x or key(C.Board(fx))==x
        assert not b.has_legal_en_passant() and not b.castling_rights
        mates+=b.is_checkmate()
        if rule=='OPEN':
            assert allow_open and a==q=='-'
        else:
            p=C.Board(a);reached(p,1-int(t))
            assert key(play(p,q))==x and p.is_valid() and not p.castling_rights
        moves[m]+=1;rules[rule]+=1;n+=1
    return dict(records=n,landing_mates=mates,moves=moves,rules=rules)

if __name__=='__main__':
    archives()
    if len(sys.argv)>1:
        now=time.monotonic()
        result=verify(*sys.argv[1:3])
        print(json.dumps(result|dict(seconds=time.monotonic()-now)))
