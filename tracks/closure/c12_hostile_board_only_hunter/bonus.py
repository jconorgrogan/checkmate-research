from traps import *
from harsh import split
def alt(g):
 for i in range(1,min(len(g)-3,30),2):
  m=g[i]
  if m[1]=='7' and m[3]=='5' and m[0]==m[2]:
   for j in range(0,i+1,2):
    h=g[1:j:2]
    b=[x for pair in zip(h,g[:j:2]) for x in pair]+[m[:1]+'7'+m[:1]+'6']+g[j:i]+[m[:1]+'6'+m[2:]]+g[i+1:]
    try:
     t=chess.Board();t.turn=False
     for u in b:t.push_uci(u)
     if t.board_fen()==replay(g).board_fen() and t.is_checkmate():return b
    except ValueError:pass
 # stationary first pair may allow an odd initial tempo via an extra 
 # single knight move before splitting a White push and returning.
 if g[0][1]=='2' and g[0][3]=='4':
  for u in ['b8c6','g8f6','b8a6','g8h6']:
   m=g[0];b=[u,m[:3]+'3',u[2:]+u[:2],m[:1]+'3'+m[2:]]+g[1:]
   t=chess.Board();t.turn=False
   for v in b:t.push_uci(v)
   if t.is_checkmate():return b
with open('bonus.tsv','w') as out:
 for tag,s in [('post1','e2e4 e7e6 f1e2 f8d6 g1f3 d8h4 f3d4 a7a5 e1g1 h4h2'),('post2','e2e4 f7f6 f1c4 a7a6 g1h3 b7b5 e1g1 g7g5 d1h5')]:
  g=s.split();p=replay(g);assert p.is_checkmate();write(out,tag,key(p),g,alt(g),p.castling_xfen())
 for j,(_,f,s) in enumerate(rows(T/'t37_six_piece_kb2/witnesses_all_verified.tsv'),1):
  g=s.split();m=chess.Move.from_uci(g[-1])
  if not m.promotion and not replay(g[:-1]).is_en_passant(m):continue
  p=replay(g);assert p.is_checkmate() and key(p)==' '.join(f.split()[:4])
  b=alt(g)
  if b is None:print(j,s[:100]);continue
  write(out,'T37_'+str(j),key(p),g,b,p.castling_xfen())
