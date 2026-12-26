from traps import *
def build(start,n=0):
 w='b1c3 a1b1 c3a4 a4b6 b6a8 g1f3 h1g1 f3e5 e5g6 g6h8 b2b3 g2g3'.split()
 g=[]
 for route in ['b8a6 a6c5 c5b3 b3c1','b8a6 a6c5 c5e4 e4c3 c3d1','b8a6 a6c5 c5e4 e4c3 c3a2','g8f6 f6g4 g4h2'][:n]:
  a=route.split()
  g+=weave(['b1a3','a3b1']*len(a),a+[u[2:]+u[:2] for u in reversed(a)],start)
 g+=weave(w,list(map(mirror,w)),start)
 if not start:g+='f8g7 b1b2 g7h6 b2b1 h6f8'.split()
 return g
def closed(f):
 t=chess.Board(f)
 return all(t.piece_type_at(i)==2 for i in (0,7,56,63)) and all(t.piece_at(j) for i in (0,7,56,63) for j in t.attacks(i))
with open('wallpairs.tsv','w') as out:
 x,y=build(True),build(False)
 assert key(replay(x))==next(rows('walls.root'))[1]
 for j,(_,d,m,end) in enumerate(rows('walls.tsv'),1):
  write(out,'Walls_'+str(j),end,x+m.split(),y+m.split())
 for i in range(5):
  a,b=build(True,i),build(False,i)
  s='e2e3 f7f6 f1c4 f6f5 c4f7'.split()
  p=replay(a+s)
  assert p.is_checkmate() and closed(key(p)) and len(p.piece_map())==32-i
  write(out,'Locked_'+str(32-i),key(p),a+s,b+s)
