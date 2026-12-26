from verify import *
# C5 Qq certificates account for exactly S3's old castle_open rows.
c5=Path('../c05_kk_qq_castle_exits/out')
old={(r[2],r[4]) for r in rows(S/'out/castle_open.tsv')}
assert len(old)==20
for k,z,w,b in rows(c5/'qgames.tsv'):
    old.remove((k,z))
    for starter,path in ((True,w),(False,b)):
        p=c.Board();p.turn=starter
        assert key(play(p,path))==z and p.ep_square is None and not p.is_checkmate()
assert not old
print('20 Qq castle_open pairs closed by C5 full histories')
# Repeat and reflect a three-right shortcut and full-right double castle.
for m in (7,11,15):
    b=prefix(m,0)
    play(b,'e2e4 e7e5 g1f3 b8c6 f1e2 g8f6')
    assert cr(b)==m
    b.push_uci('e1g1');assert cr(b)==m&12
    if m==15:
        play(b,'f8e7 d2d3 e8g8');assert cr(b)==0
    print('shortcut',m,key(b),key(b.mirror()))
b=prefix(7,0);play(b,'e2e3 e7e6 e1e2');assert cr(b)==4
print('noncastle 7 to 4',key(b))
# Every saved reverse trace involving an old root.
front=list(rows(S/'out/open.tsv'))
ids=set()
for label,s,k,m,i,z in rows(O/'ext.touch'):
    assert label=='parent' and key(play(board(k),m))==z
    assert not list(board(k).generate_castling_moves())
    d,v,_,y=front[int(i)-1];assert int(s)+1==int(v) and y==z
    ids.add(int(i))
assert ids==set(range(1,34))
print('33 sparse parents, no parent castles')
# Recover the paired depth-6 keys that timed out under the parallel S3 rerun.
c1=list(rows(Path('../c01_kq_qk_exact/out/recheck.tsv')))[-1]
with (O/'six.tsv').open('w') as out:
 for d,v,_,z in rows(Path('regen/out/open.tsv')):
    if d!='6':continue
    b=board(c1[6]);p=board(z)
    for sq in (c.D1,c.D8):
        b.set_piece_at(sq,p.piece_at(sq))
    b.remove_piece_at(c.B1)
    b.set_piece_at(c.B1 if p.rooks&c.BB_B1 else c.A1,c.Piece.from_symbol('R'))
    start=key(b)
    assert key(play(b,c1[7]))==z and not list(p.generate_castling_moves())
    print(v,start,c1[7],z,sep='\t',file=out)
print('depth 6 replayed')
