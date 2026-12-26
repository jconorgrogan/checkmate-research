from common import *
from chess import *
def incoming(t):
 c=not t.turn;d=8 if c else -8;en=not c
 k=t.king(en);check=t.checkers_mask()
 assert check and t.ep_square is None
 def accept(p,m,isep=False):
  p.turn=c;p.castling_rights=BB_CORNERS
  if p.was_into_check() or len(p.pieces(PAWN,c))>8 or p.pawns&BB_BACKRANKS:return
  p.castling_rights=p.clean_castling_rights()
  if isep:p.ep_square=m.to_square
  if not p.is_legal(m):return
  g=p.copy(stack=False);g.push(m)
  assert (g.occupied_co,g.pawns,g.knights,g.bishops,g.rooks,g.queens,g.kings,g.turn)==(t.occupied_co,t.pawns,t.knights,t.bishops,t.rooks,t.queens,t.kings,t.turn)
  if g.has_legal_en_passant():return
  # All subsets of eligible rights work except a castle must keep its bit.
  n=1<<(p.castling_rights.bit_count()-int(p.is_castling(m)))
  if not isep:yield m.uci(),n
  for v in scan_forward(p.pieces_mask(PAWN,en)&(BB_RANK_5 if c else BB_RANK_4)):
   ep=v+d
   if isep and ep!=m.to_square:continue
   if p.piece_at(ep) or p.piece_at(ep+d):continue
   p.ep_square=ep
   if not p.has_legal_en_passant():continue
   q=p.copy(stack=False);q.turn=en;q.ep_square=None
   q.set_piece_at(ep+d,q.remove_piece_at(v))
   if not q.was_into_check() and q.is_legal(Move(ep+d,v)):
    assert p.is_legal(m)
    yield m.uci()+('ep' if isep else ''),n
 victims=[Piece(i,en) for i in range(1,6) if (i!=1 or len(t.pieces(PAWN,en))<8)] if t.occupied_co[en].bit_count()<16 else []
 for dest in scan_forward(t.occupied_co[c]):
  pt=t.piece_type_at(dest)
  # Each stationary checker must have been screened before the move.
  # EP can restore a second screen and is handled separately below.
  origins=~t.occupied
  for checker in scan_forward(check&~(1<<dest)):origins&=between(checker,k)
  for pawn in [False,True]:
   if pawn:
    if pt!=PAWN and (pt==KING or square_rank(dest)!=(7 if c else 0)):continue
    choices=BB_PAWN_ATTACKS[en][dest]|1<<(dest-d)
    if square_rank(dest)==(3 if c else 4):choices|=1<<(dest-2*d)
   else:
    if pt==PAWN:continue
    choices=t.attacks_mask(dest)
   for a in scan_forward(choices&origins):
    p=t.copy(stack=False);p.remove_piece_at(dest);p.set_piece_at(a,Piece(PAWN if pawn else pt,c))
    m=Move(a,dest,pt if pawn and pt!=PAWN else None)
    if not pawn or a%8==dest%8:yield from accept(p,m)
    if not pawn or a%8!=dest%8:
     for v in victims:
      p.set_piece_at(dest,v);yield from accept(p,m)
  if pt==PAWN and square_rank(dest)==(5 if c else 2) and not t.piece_at(dest-d) and Piece(PAWN,en) in victims:
   for a in scan_forward(BB_PAWN_ATTACKS[en][dest]&~t.occupied):
    p=t.copy(stack=False);p.set_piece_at(a,p.remove_piece_at(dest));p.set_piece_at(dest-d,Piece(PAWN,en))
    yield from accept(p,Move(a,dest),True)
 for side in [-1,1]:
  a=E1 if c else E8;b=a+side*2;h=a+(3 if side==1 else -4)
  if t.king(c)==b and t.piece_at(a+side)==Piece(ROOK,c) and not t.piece_at(a) and not t.piece_at(h):
   p=t.copy(stack=False);p.set_piece_at(a,p.remove_piece_at(b));p.set_piece_at(h,p.remove_piece_at(a+side))
   yield from accept(p,Move(a,b))
def audit(file):
 total=0
 for i,(tag,f,n,us) in enumerate(rows(file),1):
  a=list(incoming(Board(f)))
  assert sum(z for u,z in a)==int(n) and set(us.split())==set(u for u,z in a),(tag,f,n,us,a)
  total+=int(n)
  if i%5000==0:print(i,total,flush=True)
 print('done',i,total)
if __name__=='__main__':audit(sys.argv[1])
