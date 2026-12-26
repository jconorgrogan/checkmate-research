from verify import *
stem=sys.argv[1]
longs={(k,y,int(b)):(base,seq) for b,i,x,k,m,y,base,seq in rows(O/'long.tsv')}
def knight(y):
    p=board(y)
    if not (p.knights&p.occupied_co[True]&c.BB_F7 and p.knights&c.BB_C2 and p.pawns&c.BB_B3):return None
    p.turn=c.WHITE
    for a in (c.F7,c.C2,c.B3):p.remove_piece_at(a)
    for a,t in [(c.F7,'p'),(c.C2,'P'),(c.H8,'r'),(c.G6,'N'),(c.E1,'N'),(c.D4,'n')]:
        p.set_piece_at(a,c.Piece.from_symbol(t))
    p.remove_piece_at(c.F6)
    dst=next(a for a in (c.A6,c.C6,c.H6,c.F5) if p.piece_at(a))
    p.remove_piece_at(dst)
    if dst!=c.F5:p.set_piece_at(dst+8,c.Piece.from_symbol('p'))
    seq='g6h8 d4b3 c2b3 f7f6 e1c2 '+c.square_name(dst+8)+c.square_name(dst)+' h8f7'
    assert key(play(p.copy(),seq))==y
    return key(p),seq
beyond={r[4]:r[6:] for r in rows(O/'beyond.tsv')} if (O/'beyond.tsv').exists() else {}
def extra(y):
    if y in beyond:return beyond[y]
    # Insert X and the bishop return before the final rook move.
    for _,_,_,_,_,_,b,line in rows(O/'roots2.tsv'):
        for x in ('c2c3','e2e3','f2f3','a2a3','g2g3','d2d3'):
            for sq in ('g4','f5','e6','d7','c8'):
                moves=line.split()
                seq=' '.join(moves[:-1]+[x,'h3'+sq,moves[-1]])
                try:t=play(board(b),seq)
                except ValueError:continue
                if key(t)==y:return b,seq
    return None
n=Counter()
with (O/(stem+'.final.tsv')).open('w') as f:
 for g,s,k,m,y,r,base,seq in rows(O/(stem+'.improved.tsv')):
    if r=='open' and (k,y,2>>int(s)) in longs:
        base,seq=longs[k,y,2>>int(s)];r='detour'
    if r=='open' and m=='e1g1' and (alt:=knight(y)):
        base,seq=alt;r='knight'
    if r=='open' and m=='e1g1' and (alt:=extra(y)):
        base,seq=alt;r='lift'
    print(g,s,k,m,y,r,base,seq,sep='\t',file=f)
    n[s,g,m,r]+=1
print(sorted(n.items()))
