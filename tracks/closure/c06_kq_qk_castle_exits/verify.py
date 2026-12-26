"""Independent legal-EP replay and census. Input and output paths relative to C6."""
import chess as c, csv, struct, sys
from pathlib import Path
from collections import Counter,defaultdict
if not __debug__: raise RuntimeError("assertions required")
S=Path("input").resolve().parent
O=Path('out')
def rows(path):
    with path.open() as f: yield from csv.reader(f,delimiter='\t')
def key(b): return ' '.join(b.fen(en_passant='legal').split()[:4])
def board(k):
    b=c.Board(k)
    assert b.is_valid() and key(b)==k,k
    return b
def play(b,line,check=None):
    for m in line.split():
        b.push_uci(m)
        if check: check(b)
    return b
def cr(b):return sum(1<<i for i,d in enumerate('KQkq') if d in b.castling_xfen())
def prefix(mask,s):
    p=c.Board();p.turn=not s
    for i in range(4):
        if mask>>i&1:continue
        a='g1f3 h1g1 g1h1 f3g1' if not i%2 else 'b1c3 a1b1 b1a1 c3b1'
        x,y=(a,'b1c3 c3b1 b1c3 c3b1') if i<2 else ('b1c3 c3b1 b1c3 c3b1',a)
        for w,b in zip(x.split(),y.translate(str.maketrans('13','86')).split()):
            play(p,w+' '+b if p.turn else b+' '+w)
    assert p.turn==bool(1-s) and cr(p)==mask and p.ep_square is None and p.board_fen()==c.STARTING_BOARD_FEN
    return p
def seed(k,s):
    y=board(k);b=prefix(9,s)
    # Knight tours take the missing home officers and return before Nf3.
    black='g8h6 h6f5 f5e3 e3f1 f1e3 '+('e3d1 d1e3 ' if not y.piece_at(c.D1) else '')+'e3f5 f5h6 h6g8'
    white=('g1h3 h3f4 f4e6 e6d8 d8e6 e6f4 f4h3 h3g1 ' if not y.piece_at(c.D8) else '')
    n=len(black.split())+1-2*s
    white+='b1c3 c3b1 '*((n-1-len(white.split()))//2)+'g1f3'
    # If White needs one fewer move, wait an extra round on both sides.
    if len(white.split())>n:black+=' b8c6 c6b8'
    moves=[white.split()[::-1],black.split()[::-1]]
    while any(moves):b.push_uci(moves[int(not b.turn)].pop())
    assert key(b)==k
    return b
def castle(k,m,z,s):
    b=board(k);a=c.Move.from_uci(m)
    assert (cr(b),m) in [(9,'e1g1'),(9,'e8c8'),(6,'e8g8'),(6,'e1c1')]
    assert list(b.generate_castling_moves())==[a] and b.is_legal(a) and not b.is_capture(a)
    h=b.mirror();am=c.Move(a.from_square^56,a.to_square^56)
    assert h.is_legal(am) and h.is_castling(am)
    dest=cr(b)&(12 if b.turn else 3)
    b.push(a);h.push(am)
    assert cr(b)==dest and b.ep_square is None and key(b)==z and not b.is_checkmate()
    assert key(h)==key(b.mirror()) and key(board(z).mirror())==key(h)
    assert cr(h if s else b)=={(0,8):8,(1,8):2,(0,1):1,(1,1):4}[s,dest]
def seeds():
    for i in range(16):
        for s in (0,1):prefix(i,s)
    seen=Counter()
    for bit,k,line,y in rows(O/'seeds.tsv'):
        b=seed(k,int(bit)-1)
        assert key(play(b,line))==y and cr(b)==8 and b.ep_square is None
        seen[y]|=int(bit)
    assert len(seen)==8 and set(seen.values())=={3}
    print('32 prefixes and 16 two-starter seed lines OK')
def baseline():
    for x in ['open','summary']:
        assert (S/'out'/f'{x}.tsv').read_bytes()==(S/'input'/f'checkpoint_{x}.tsv').read_bytes()
    frontier={r[3] for r in rows(S/'out/open.tsv')}
    assert len(frontier)==33
    hits=[]
    for name,j in [('walks',1),('castle_paths',2),('castle_open',2)]:
        totals=Counter()
        for i,r in enumerate(rows(S/'out'/f'{name}.tsv'),1):
            p=board(r[j]);totals[cr(p)]+=1
            def visit(b):
                if key(b) in frontier:hits.append((name,i))
            visit(p);play(p,r[j+1],visit);assert key(p)==r[j+2]
            if name=='castle_paths':
                if len(r)<8:
                    print("truncated suffix",i,len(r));continue
                b=board(r[6]);visit(b);play(b,r[7],visit)
                assert key(b)==key(p.mirror() if int(r[5]) else p)
        print(name,totals)
    print('frontier hits',hits)
    assert not hits
    counts=Counter()
    for r in rows(S/'input/exterior.txt'):
        p=board(r[2]);counts[cr(p)]+=1
    print('exterior.txt',counts)
def events(path,expected):
    count=Counter();bases=Counter()
    for kind,ss,k,m,y,rule,base,pathline in rows(path):
        s=int(ss);expected.remove((kind,s,k,m))
        castle(k,m,y,s);count[s,kind,m,rule]+=1
        if rule=='open':continue
        b=board(base)
        if rule in ('post','direct','lift','shuttle','repair','knight'): assert cr(b)==8
        else: assert cr(b)==9
        assert key(play(b,pathline))==y
        bases[rule]+=1
    assert not expected,len(expected)
    assert all(i[-1]!="open" for i in count),count
    print(path,sorted(count.items()),'replays',bases)
def dense():
    expected={('rest',int(s),k,'e1g1') for s,k in rows(O/'rest.tsv')}
    assert len(expected)==31144
    samples=Counter()
    for s,k,y,good in rows(O/'sample.tsv'):
        castle(k,'e1g1',y,int(s));samples[s,good]+=1
    print('sample',samples)
    meetings={};counts=Counter()
    with open('input/r2_full.tsv') as f:
        for r in csv.DictReader(f,delimiter='\t'):
            if r['cr'] not in ('9','6'):continue
            b=c.Board(r['fen']);k=key(b);v=int(r['mask'])
            assert b.is_valid() and k not in meetings and cr(b)==int(r['cr'])
            meetings[k]=v
            if v==1:
                assert not b.is_checkmate() and key(play(c.Board(),r['game0']))==k
                counts[cr(b)]+=1
                s=int(cr(b)==6);b=b.mirror() if s else b
                for m in b.generate_castling_moves():expected.add(('V5',s,key(b),m.uci()))
    assert len(meetings)==12800 and counts=={6:1280,9:1280}
    for k,v in meetings.items():assert meetings[key(c.Board(k).mirror())]==(v>>1|((v&1)<<1))
    print('V5',counts)
    events(O/('dense.final.tsv' if (O/'dense.final.tsv').exists() else 'dense.tsv'),expected)
def binary(path):
    data=Path(path).read_bytes()
    for a,b,d,w,t in struct.iter_unpack('<5Q',data):
        p=c.Board(None);p.turn=bool(w&16);p.ep_square=(t&255)-1 if t&255 else None
        p.pawns=a&~(b|d);p.knights=b&~(a|d);p.bishops=a&b;p.rooks=d&~(a|b);p.queens=a&d;p.kings=b&d
        p.occupied=a|b|d;p.occupied_co[True]=w|16;p.occupied_co[False]=p.occupied^(w|16)
        p.castling_rights=c.BB_H1|c.BB_A8
        assert not a&b&d and p.is_valid() and not p.is_checkmate()
        assert p.ep_square is None or p.has_legal_en_passant()
        yield p,t>>8&1,t>>9
def scan(path,delta=False):
    counts=Counter();expected=set();seen=set()
    def add(p,s,label):
        for m in p.generate_castling_moves():expected.add((label,s,key(p),m.uci()))
    for p,s,depth in binary(path):
        code=p._transposition_key();assert code not in seen;seen.add(code)
        counts[s,depth,int(not p.turn)^s]+=1
        add(p,s,'delta' if delta else 'EP' if p.ep_square!=None else 'exterior')
    print('sparse',sum(counts.values()),sorted(counts.items()),'legal',len(expected),flush=True)
    if not delta:
        assert len(seen)==638770
        for mask,g,w,b,*_ in rows(S/'out/summary.tsv'):
            if g.startswith('depth'):
                for t,n in enumerate([w,b]):assert counts[int(mask=='6'),int(g[5:]),t]==int(n)
        for dep,bit,_,k in rows(S/'out/open.tsv'):
            p=board(k);assert p._transposition_key() not in seen and not p.is_checkmate()
            add(p,int(bit)-1,'frontier')
    stem='delta' if delta else 'ext'
    final=O/(stem+'.final.tsv')
    events(final if final.exists() else O/(stem+'.tsv'),expected)
if __name__=='__main__':
    print('chess',c.__version__)
    if 'base' in sys.argv:seeds();baseline()
    if 'dense' in sys.argv:dense()
    if 'ext' in sys.argv:scan('out/baseline.bin')
    if 'delta' in sys.argv:scan('out/delta.bin',True)
