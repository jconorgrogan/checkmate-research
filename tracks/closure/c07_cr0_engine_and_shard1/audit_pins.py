"""Synthetic pins outside C0, EP quotient and an in-cage corner danger."""
import chess
from pathlib import Path
from verify import key, rows, play
assert __debug__
cases=[
("5r1k/8/8/8/8/6n1/5P2/5K2 w - -","f2g3"),
("2r4k/8/8/8/8/1n6/2P5/2K5 w - -","c2b3"),
("1rr4k/8/2N5/8/8/8/8/2K5 w - -","c6b8"),
("k4rr1/8/5N2/8/8/8/8/5K2 w - -","f6g8")]
with open('audit/pins.tsv','w') as out:
    for fen,u in cases:
        a=chess.Board(fen)
        for b,v in [(a,u),(a.mirror(),u[0]+str(9-int(u[1]))+u[2]+str(9-int(u[3])))]:
            m=chess.Move.from_uci(v)
            assert b.is_valid() and b.is_pseudo_legal(m) and b.is_pinned(b.turn,m.from_square)
            assert not b.is_legal(m)
            print(key(b),v,sep='\t',file=out)
print('8 pinned pseudo-legal captures rejected')
for tag,seq,i,t,src,u,dst,base,line in rows('out/examples_shard1.tsv'):
    if tag=='0':
        b=play(chess.Board(src),u)
        assert b.ep_square is not None and not b.has_legal_en_passant()
        assert key(b)==dst and ' '.join(b.fen(en_passant='fen').split()[:4])!=dst
        print('phantom',u,chess.square_name(b.ep_square),'effective -')
for m,hop,king in [('f2g3','h1f2','d1'),('c2b3','a1c2','e1')]:
    for i,t,src,u,dst,base,line in rows('out/seeds_shard1.tsv'):
        if u!=m or hop not in line or chess.Board(src).king(True)!=chess.parse_square(king):continue
        p=chess.Board(dst)
        assert p.is_legal(chess.Move.from_uci(hop))
        p.push_uci(hop)
        assert p.is_check()
        print(m,'premature',hop,'checks',king,'frame',i)
        break
    else:raise AssertionError(m)
