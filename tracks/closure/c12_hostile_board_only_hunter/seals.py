from common import *
from functools import lru_cache
def lift(p,c,s):
 for u in s.split():
  m=chess.Move.from_uci(u)
  if p.turn==c:p.push_uci(u);continue
  for wait in p.legal_moves:
   if p.is_capture(wait) or p.piece_type_at(wait.from_square) not in (2,4) or p.gives_check(wait):continue
   back=chess.Move(wait.to_square,wait.from_square)
   p.push(wait)
   if p.is_legal(m):
    p.push(m)
    if p.is_legal(back):
     p.push(back);break
    p.pop()
   p.pop()
  else:raise ValueError((key(p),u))
def turn(p,c):
 if p.turn!=c:
  # Either queen may be the only one with an exit
  for side in [True,False]:
   if p.piece_at(3 if side else 59) and not p.piece_at(10 if side else 50):
    cycle='d1c2 c2d3 d3e4 e4c2 c2d1'.split()
    if not side:cycle=list(map(mirror,cycle))
    if p.turn==side:
     wait=next(m for m in p.legal_moves if p.piece_type_at(m.from_square)==4 and not p.is_capture(m))
     # Instead of inserting 3-ply lifts, interleave four waits
     for i,u in enumerate(cycle):
      p.push_uci(u)
      if i==0:wait=next(m for m in p.legal_moves if p.piece_type_at(m.from_square)==4 and not p.is_capture(m))
      if i<4:p.push_uci(wait.uci() if i%2==0 else wait.uci()[2:]+wait.uci()[:2])
    else:lift(p,side,' '.join(cycle))
    break
 assert p.turn==c
@lru_cache(None)
def root(fen,start):
 t=chess.Board(fen);p=chess.Board();p.turn=start
 missing=[n for n in ('d1','d8','f1','f8') if not t.piece_at(chess.parse_square(n))]
 for u in strip(start,'KQkq')+deletions(start,missing):p.push_uci(u)
 h=t.piece_at(63).symbol()=='N'
 lift(p,True,'b1c3 '+('a2a3 a1a2' if t.piece_at(8) and t.piece_at(8).piece_type==4 else 'a1b1'))
 lift(p,False,'b8c6 '+('g8f6 h8g8' if h else 'a7a6 a8a7' if t.piece_at(48) else 'a8b8'))
 lift(p,False,'c6a5 a5b3 b3a1')
 if h:
  lift(p,True,'g1f3 f3e5 e5g6 g6h8')
  lift(p,False,'f6e4 e4c5 c5b3')
  lift(p,True,'c2b3 c3e4 e4g3 g3f5 f5h4 h4g6')
  lift(p,False,'h7g6')
 else:
  lift(p,True,'c3a4 a4b6 b6a8')
  lift(p,False,'g8f6 f6e4 e4c5 c5b3')
  lift(p,True,'c2b3 g1f3 f3e5 e5c4 c4b6')
  lift(p,False,'c7b6' if t.piece_at(48) else 'a7b6')
 for u in 'a2a3 f2f3 h2h3 a7a6 f7f6 h7h6'.split():
  a,b=chess.parse_square(u[:2]),chess.parse_square(u[2:])
  if t.piece_type_at(b)==1 and p.piece_type_at(a)==1:lift(p,p.color_at(a),u)
 turn(p,t.turn)
 assert p.board_fen()==t.board_fen(),(key(p),fen)
 return [m.uci() for m in p.move_stack]
with open('sealpairs.tsv','w') as out:
 for file in ['a05_ra2','a05_seal']:
  for i,(kind,f,s,end,flag) in enumerate(rows(A/(file+'.tsv')),1):
   if 'mate' not in kind:continue
   write(out,kind+'_'+str(i),end,*[root(f,c)+s.split() for c in (True,False)])
