from verify import *
from itertools import product
roots=list(rows(S/'out/open.tsv'))
def line(k,x,z,detour):
    p=board(k); f6=bool(p.piece_at(c.F6))
    p.turn=c.BLACK
    def setp(s,a):p.set_piece_at(s,c.Piece.from_symbol(a))
    p.remove_piece_at(c.G8)
    if f6:
        p.remove_piece_at(c.F6);setp(c.F7,'p')
    if f6 or x=='g8h6':p.remove_piece_at(c.H7);setp(c.H8,'r')
    setp(c.C6,'N');setp(c.D7,'p');setp(c.C8,'b')
    a='d7c6 '
    if x=='g8h6':
        p.remove_piece_at(c.H3);setp(c.H2,'P')
        if detour:
            setp(c.C4,'N');a+='c4e3 c8d7 h2h3 d7h3 '
        else:setp(c.E3,'N');a+='h2h3 c8h3 '
        a+='e3f5 e8c8 f5h6 h8h7'
        if f6:
            # f6 may remain occupied in this variation
            p.remove_piece_at(c.F7);setp(c.F6,'p')
    else:
        setp(c.H3,'P')
        # use h5 as staging square so every X remains available
        if detour:
            setp(c.D5,'N')
            a='d7c6 d5f4 c8d7 f4h5 d7h3 '
        else:setp(c.F4,'N');a+='f4h5 c8h3 '
        a+=x+' e8c8 h5f6 '+('h8h7 f6g8 f7f6' if f6 else 'h7h8 f6g8 h8h7')
    b=play(p.copy(),a)
    assert key(b)==z,(k,x,key(b),z)
    return key(p),a
with open('out/long.candidates','w') as o:
    for i,x,k,m,z in rows(O/'children.tsv'):
        src=roots[int(i)-1][3]
        for detour in [0,1]:
            base,path=line(src,x,z,detour)
            print(i,x,k,m,z,base,path,sep='\t',file=o)
