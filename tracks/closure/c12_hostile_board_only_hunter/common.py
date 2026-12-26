from pathlib import Path
from verify import *
R=Path('/Users/computer/checkmate-work')
T=R/'tracks'
A=T/'phase3/a05_audit_board_only_wb'
S=T/'phase5/s02_k_pair/out/castle_open.tsv'
def rows(f):
 for s in open(f):yield s.rstrip().split('\t')
def weave(w,b,white):
 assert len(w)==len(b)
 return [z for pair in (zip(w,b) if white else zip(b,w)) for z in pair]
def strip(w,rights):
 g=[]
 for uci,r,s in [('b1c3 a1b1 b1a1 c3b1','Q','q'),('g1f3 h1g1 g1h1 f3g1','K','k')]:
  if r in rights or s in rights:
   a=uci.split();wait=[a[0],a[-1]]*2
   g+=weave(a if r in rights else wait,list(map(mirror,a if s in rights else wait)),w)
 return g
def write(out,tag,fen,w,b,rights=''):
 a=fen.split();a[2]='-'
 print(tag,' '.join(a),*[' '.join(strip(i,rights)+g) for i,g in [(True,w),(False,b)]],sep='\t',file=out)
def deletions(white,absent):
 g=[]
 for sq,path,wait in [('d1','b8a6 a6c5 c5e4 e4c3 c3d1','g1f3'),('f1','g8f6 f6e4 e4g3 g3f1','b1a3')]:
  for flip in [False,True]:
   if (mirror(sq+sq)[:2] if flip else sq) not in absent:continue
   moves=path.split()
   a=[wait,wait[2:]+wait[:2]]*len(moves)
   b=moves+[m[2:]+m[:2] for m in reversed(moves)]
   if flip:a,b=list(map(mirror,b)),list(map(mirror,a))
   g+=weave(a,b,white)
 return g
