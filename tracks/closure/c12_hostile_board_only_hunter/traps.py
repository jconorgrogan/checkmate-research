from common import *
import re
a3=next((R/'reports/phase3').glob('a03*')).read_text()
def a3game(id):
 chunk=a3.split('<strong>'+id+'</strong>')[1].split('~~~')[1]
 return [m.split() for m in re.split(r'(?:White|Black) start\n',chunk)[1:]]
def replay(g):
 p=chess.Board()
 for u in g:p.push_uci(u)
 return p
def generate():
 with open('traps.tsv','w') as out, open('roots.tsv','w') as roots:
  def add(tag,w,b,fen=None,base=False):
   p=replay(w)
   if fen:assert key(p)==fen
   if base:print(tag,' '.join(key(p).split()[:2])+' - -',sep='\t',file=roots)
   write(out,('base_' if base else '')+tag,key(p),w,b,p.castling_xfen())
  for tag in ['C2','C3','G19']:
   pair=a3game(tag)
   if tag!='G19':pair.append(['e7e6',pair[0][0],'e6e5']+pair[0][2:])
   add(tag,*pair,base=tag!='C2')
  for j,(name,fen,m,*r) in enumerate(rows(A/'a05_witnesses.txt'),1):
   if m=='1' or name.startswith(('one_Castle-C','one_W_ME','fixture_A03_03_04_pawn')):
    add(str(j)+'_'+name,r[-2].split(),r[-1].split(),fen,m=='0')
if __name__=='__main__':generate()
