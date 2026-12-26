from traps import *
from inverse import incoming
def split(g):
 return [g[1][:3]+'6',g[0],g[1][:1]+'6'+g[1][2:]]+g[2:]
def h(name,g,b):
 p=replay(g)
 assert p.is_checkmate()
 write(out,name,key(p),g,b,p.castling_xfen())
def hard():
 g='d2d4 e7e5 e2e4 e5d4 e4e5 g8f6 d1e2 e8e7 b1c3 e7e6 c3a4 b8c6 a4b6 a7a6 c2c4 a6a5 c4c5 a5a4 g2g4 a4a3 e2e3 h7h6 f1c4 d7d5 e5d6'.split()
 h('ForcedEP',g,split(g))
 # all pawn pushes single until the last double. Black moves the same e-pawn first.
 w='d2d3 d3d4 e2e3 e3e4 e4e5 d1e2 b1c3 c3a4 a4b6 c2c3 c3c4 c4c5 g2g3 g3g4 e2e3 f1c4'.split()
 b='e7e6 e6e5 e5d4 g8f6 b8c6 e8e7 e7e6 a7a6 a6a5 a5a4 a4a3 h7h6 h6h5 h5h4 h4h3 d7d5'.split()
 p=weave(w,b,True)+['e5d6']
 # after W d3 B e6 W d4 B e5, insert an odd black queen tour on the open diagonal
 # Alternative by a preliminary black queen tour after e6, then use the same suffix
 # Verify all later moves including d7d5 and immediate EP.
 q='e7e6 b1c3 d8e7 c3b1 e7f6 b1c3 f6g5 c3b1 g5e7 d2d3 e7d8'.split()+p[2:]
 h('SinglesEP',p,q)
 g='h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 g8h6 d1e1 h6f5 a2a3 h8g8 a3a4 g8g3 a4a5 h2h1n'.split()
 h('ForcedN',g,split(g))
 w='b1c3 a1b1 c3a4 a4b6 b6a8'.split()
 h('TwoForcedN',weave(w,list(map(mirror,w)),True)+g,weave(w,list(map(mirror,w)),False)+split(g))
with open('harsh.tsv','w') as out:hard()
for name,f,*_ in rows('harsh.tsv'):print(name,list(incoming(chess.Board(f))))
