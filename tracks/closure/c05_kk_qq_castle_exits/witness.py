"""Supply a legal source FEN4 from either census. This extracts witnesses
to the post-castle target, without testing source vampire membership."""
import sys, subprocess, tempfile
from pathlib import Path
from roots import c,rows,key,mirror,play
def witness(fen):
 p=c.Board(fen);assert key(p)==fen and p.is_valid()
 flip=not p.turn
 m,=p.generate_castling_moves()
 p.push(m);y=key(p)
 if p.castling_xfen() in ('Q','q'):
  a,b=next((a,b) for f,v,a,b in rows('qgames') if f==fen and v==y)
 else:
  assert p.castling_xfen() in ('K','k')
  j=next(((base,tail) for name in ['joins','joins2','joins3','joins4','joins5'] for _,f,base,tail in rows(name) if f==fen),None)
  if j:
   base,tail=j
   seed,stem=next((s,path) for z,s,path in rows('stems') if z==base)
  else:
   base=key(p.mirror() if flip else p);tail=''
   with tempfile.TemporaryDirectory(dir='out') as d:
    path=Path(d)/'one.tsv'
    subprocess.run(['./trace',str(path)],input=base+'\n',text=True,stdout=subprocess.DEVNULL,check=True)
    z,seed,stem=path.read_text().rstrip('\n').split('\t');assert z==base
  games={}
  for bit,z,line in rows('kgames'):
   if z!=seed:continue
   path=' '.join((line+' '+stem+' '+tail).split())
   games[(bit=='1')^flip]=mirror(path) if flip else path
  a,b=games[True],games[False]
 for t,path in [(True,a),(False,b)]:
  q=c.Board();q.turn=t;play(q,path)
  assert key(q)==y and q.ep_square is None and q.castling_rights==p.castling_rights
 return fen,m.uci(),y,a,b
if __name__=='__main__':
 for fen in sys.argv[1:]:print(*witness(fen),sep='\t',flush=True)
