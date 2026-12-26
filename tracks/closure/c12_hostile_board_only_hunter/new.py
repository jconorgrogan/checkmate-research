from traps import *
def test(s):
 p=chess.Board()
 for u in s.split():
  try:p.push_uci(u)
  except:print(u,p);raise
 print(p,p.fen(),p.is_checkmate(),list(p.legal_moves),list(p.checkers()))
ep='d2d4 e7e5 e2e4 e5d4 e4e5 g8f6 d1e2 e8e7 b1c3 f6e8 c3a4 b8c6 a4b6 a7a6 c2c4 a6a5 c4c5 a5a4 g2g4 a4a3 g4g5 d7d5 e5d6'
prom='h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 g8h6 d1e1 h6f5 a2a3 h2h1n'
if __name__=='__main__':
 test(ep);test(prom)
