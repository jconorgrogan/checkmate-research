"""Adversarial controls separate from the two input scans."""
from roots import c,rows,key,play,mirror
from verify import test
assert __debug__
test()
for short in [True,False]:
 src='4k2r/8/8/8/8/8/8/4K2R w Kk -' if short else 'r3k3/8/8/8/8/8/8/R3K3 w Qq -'
 castle=c.Move.from_uci('e1g1' if short else 'e1c1')
 for flip in [True,False]:
  def legal(b):
   m=c.Move.from_uci(mirror(castle.uci())) if flip else castle
   return (b.mirror() if flip else b).is_legal(m)
  for i in ([5,6] if short else [1,2,3]):
   b=c.Board(src);b.set_piece_at(i,c.Piece(2,True));assert not legal(b)
  for i in ([4,5,6] if short else [4,3,2]):
   b=c.Board(src);b.set_piece_at(i+32,c.Piece(4,False));assert not legal(b)
  b=c.Board(src);b.set_piece_at(c.C2,c.Piece(2,False));b.set_piece_at(c.D3,c.Piece(2,False))
  assert len(b.checkers())==2 and not legal(b)
  b=c.Board(src);b.remove_piece_at(c.H1 if short else c.A1)
  assert not legal(b) and b.clean_castling_rights()!=b.castling_rights
  b=c.Board(src);b.castling_rights&=c.BB_RANK_8;assert not legal(b)
  b=c.Board(src);assert legal(b)
  b.push(castle);q=b.copy(stack=False);q.turn=not q.turn
  assert key(q)!=key(b)
  q=b.copy(stack=False);q.castling_rights=0
  assert key(q)!=key(b)
# A genuine legal promotion, then both histories related by reflection.
line='a2a4 h7h5 a4a5 h5h4 a5a6 h4h3 a6b7 h3g2 b7a8n'
p=c.Board();q=c.Board();q.turn=False
play(p,line);play(q,mirror(line));assert key(p.mirror())==key(q)
assert p.castling_xfen()=='KQk' and p.piece_at(c.A8)==c.Piece(2,True)
print('PASS rights, occupancy, attacks, check, double check, EP, ghost rights, turn, promotion, reflection')
