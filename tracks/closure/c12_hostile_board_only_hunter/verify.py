import chess,sys,collections
assert __debug__ and chess.__version__=='2.0.0'
def mirror(u):return u[0]+str(9-int(u[1]))+u[2]+str(9-int(u[3]))+u[4:]
def key(b):return ' '.join(b.fen().split()[:4])
def verify(file):
 stats=collections.Counter();sizes=collections.Counter();keys=set();examples={};count=0
 for line in open(file):
  ident,fen,w,b=line.strip().split('\t')
  target=chess.Board(fen);mate=target.is_checkmate()
  assert target.is_valid() and not target.castling_rights
  if not mate:assert ident.startswith(('S2base','base_')),ident
  stats['rows']+=1
  if mate:
   sizes[len(target.piece_map()),len(target.pieces(1,0))+len(target.pieces(1,1))]+=1
   keys.add(fen)
   stats['double']+=len(target.checkers())>1
  for i,(start,game,end) in enumerate([(True,w,target),(False,b,target),(True,' '.join(map(mirror,b.split())),target.mirror())]):
   p=chess.Board();p.turn=start;lastcast=None
   for j,u in enumerate(game.split()):
    m=chess.Move.from_uci(u)
    assert p.is_legal(m),(ident,p.fen(),u,j,i)
    if p.is_castling(m):lastcast=j
    ep=p.is_en_passant(m)
    p.push(m);count+=1
   assert p.is_valid() and key(p)==key(end) and p.is_checkmate()==mate,(ident,i,p.fen(),end.fen())
   if i==0 and mate:
    if ep:stats['ep']+=1
    if m.promotion:stats['promo_'+u[-1]]+=1
    if lastcast is not None:stats['lastcast_'+str(j-lastcast)]+=1
    if p.checkers() & ~chess.BB_SQUARES[m.to_square]:stats['off_target']+=1
 print(file,stats['rows'],len(keys),count,stats,sizes,flush=True)
if __name__=='__main__':
 for file in sys.argv[1:]:verify(file)
