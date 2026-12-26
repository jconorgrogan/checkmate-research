import chess as c, csv, heapq, itertools
from functools import lru_cache
def rows(p):
 with open('out/'+p+'.tsv') as f:yield from csv.reader(f,delimiter='\t')
def key(b):return ' '.join(b.fen().split()[:4])
def play(b,path):
 for m in path.split():b.push_uci(m)
 return b
def mirror(line):
 return ' '.join(c.square_name(m.from_square^56)+c.square_name(m.to_square^56)+m.uci()[4:] for m in map(c.Move.from_uci,line.split()))
def prefix(w,short):
 line='b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8' if short else 'g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8'
 return line if w else mirror(line)
def dist(s):
 d=[99]*64;d[s]=0;q=[s]
 for i in q:
  for j in c.scan_forward(c.BB_KNIGHT_ATTACKS[i]):
   if d[j]==99:d[j]=d[i]+1;q.append(j)
 return d
D=list(map(dist,range(64)))
home=c.Board()
def cost(p):
 score=0
 for col in (True,False):
  x=0 if col else 56
  a,b=p.pieces(2,col)
  need=[i^x^56 for i in (3,5) if not home.pieces_mask(home.piece_type_at(i),not col)&p.occupied_co[not col]&(1<<(i^x^56))]
  if need:score+=20*len(need)+min(min(D[a][z],D[b][z]) for z in need)
  else:score+=min(D[a][1^x]+D[b][6^x],D[b][1^x]+D[a][6^x])
 return score+6*(p.pawns&~home.pawns).bit_count()+6*(p.rooks&~home.rooks).bit_count()
def undo(p):
 col=not p.turn;x=0 if col else 56
 for b in c.scan_forward(p.occupied_co[col]&(p.knights|p.pawns|p.rooks)):
  typ=p.piece_type_at(b)
  if typ==2:s=c.BB_KNIGHT_ATTACKS[b]
  elif typ==1 and (b^x)//8==2:s=1<<((b^x)-8^x)
  elif typ==4 and (b^x) in (6,15):s=1<<(7^x)
  elif typ==4 and (b^x)==7 and p.pawns&(1<<(15^x))==0:s=1<<(15^x)
  else:continue
  for a in c.scan_forward(s&~p.occupied):
   q=p.copy(stack=False);q.turn=col;q.remove_piece_at(b);q.set_piece_at(a,c.Piece(typ,col))
   m=c.Move(a,b)
   if typ==2 and b^x in (59,61):
    r=q.copy(stack=False);r.set_piece_at(b,home.piece_at(b))
    if not r.was_into_check() and r.is_legal(m):yield r,m
   if not q.was_into_check() and q.is_legal(m):yield q,m
@lru_cache(None)
def solve(fen):
 p=c.Board(fen);heap=[(0,0,p,[])];seen=set()
 while heap:
  _,_,p,path=heapq.heappop(heap)
  if cost(p)==0:
   w=p.turn;line=prefix(w,'Kk' in fen)+' '+' '.join(reversed(path))
   t=c.Board();t.turn=w
   assert key(play(t,line))==fen
   print(len(seen),w,fen,flush=True)
   return w,line
  assert len(seen)<150000,fen
  for q,m in undo(p):
   k=q._transposition_key()
   if k not in seen:
    seen.add(k);heapq.heappush(heap,(cost(q)*6+len(path),len(seen),q,path+[m.uci()]))
 raise ValueError(fen)
def main():
 with open('out/qgames.tsv','w') as out:
  for src,m,y in rows('qq'):
   b=c.Board(src);flip=not b.turn
   if flip:b=b.mirror()
   push=next(c.square_name(i+8)+c.square_name(i) for i in b.pieces(c.PAWN,False) if i//8==5)
   b.remove_piece_at(c.parse_square(push[2:]));b.set_piece_at(c.parse_square(push[:2]),c.Piece(1,False))
   for a,z in [('h6','c1'),('c3','d2')]:b.set_piece_at(c.parse_square(z),b.remove_piece_at(c.parse_square(a)))
   b.set_piece_at(c.H7,c.Piece(1,False));b.set_piece_at(c.C3,c.Piece(2,False))
   games={}
   for alt in [False,True]:
    if alt:
     for a,z in [('h2','h1'),('h3','h2'),('g1','h3')]:b.set_piece_at(c.parse_square(z),b.remove_piece_at(c.parse_square(a)))
    w,line=solve(key(b))
    line+=' d2c3 h7h6 '+('c1d2 h3g1 d2h6 g1h3 e1c1 h3g1 h2h3 '+push+' h1h2' if alt else 'c1h6 '+push+' e1c1')
    games[w^flip]=mirror(line) if flip else line
   for t in [True,False]:
    p=c.Board();p.turn=t;assert key(play(p,games[t]))==y
   print(src,y,games[True],games[False],sep='\t',file=out)
 with open('out/kgames.tsv','w') as out:
  for bit,p,path,y in rows('seeds'):
   w,line=solve(p);assert w==(bit=='1')
   print(bit,y,line+' '+path.strip(),sep='\t',file=out)
if __name__=='__main__':main()
