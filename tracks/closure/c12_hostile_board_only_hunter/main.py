from common import *
with open('A4pairs.tsv','w') as out:
 for tag,fen,w,b in rows('a4.tsv'):write(out,tag,fen,w.split(),b.split(),'KQkq')
def anchor(white,fen):
 t=chess.Board(fen)
 g=deletions(white,[n for n in ('d1','d8','f1') if n=='f1' or not t.piece_at(chess.parse_square(n))])
 g+=('g1f3 b8c6 e1g1 c6b8' if white else 'g8f6 g1f3 f6g8 e1g1').split()
 if white!=t.turn:
  g+=('g1h1 b8c6 f1e1 c6b8 e1g1 b8c6 g1f1 c6b8 h1g1' if white else 'b8c6 g1h1 c6b8 f1e1 b8c6 e1g1 c6b8 g1f1 b8c6 h1g1 c6b8').split()
 return g
D={}
with open('S2pairs.tsv','w') as out:
 source=list(rows(S))
 for tag,fen,tail,end in rows('bridge.tsv'):
  p=chess.Board(source[int(tag)-1][2]);p.push_uci('e1g1');assert key(p)==end
  D[tag]=[strip(i,'Qkq')+anchor(i,fen)+tail.split() for i in (True,False)]
  write(out,'S2base_'+tag,end,*D[tag])
 assert len(D)==len(source)==3438
 for j,(tag,d,m,end) in enumerate(rows('s24.tsv'),1):
  write(out,f'S2_{tag}_{j}',end,*[g+m.split() for g in D[tag]])
