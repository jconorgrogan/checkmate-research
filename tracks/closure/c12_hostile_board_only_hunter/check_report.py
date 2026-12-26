from common import *
import re
report=R/'reports/closure/c12_hostile_board_only_hunter.md'
text=report.read_text()
links=re.findall(r'\]\(([^)]+)\)',text)
for path in links:assert (report.parent/path).exists(),path
ex=re.findall(r'#### `([^`]+)`\n\n```text\n(.*)\nW (.*)\nB (.*)\n',text)
assert len(ex)==29
with open('selected.tsv','w') as f:
 for a in ex:print(*a,sep='\t',file=f)
verify('selected.tsv')
g=set(ex)
for file in 'extra corners traps sealpairs S2pairs A4pairs harsh bonus wallpairs'.split():
 for z in rows(file+'.tsv'):g.discard(tuple(z))
assert not g
print('local links',len(links),'all verified')
for tag,f,w,b in ex:
 if tag=='SinglesEP':
  for c,moves in [(True,w),(False,b)]:
   p=chess.Board();p.turn=c
   doubles=[]
   for m in moves.split():
    a=chess.Move.from_uci(m)
    if p.piece_type_at(a.from_square)==1 and abs(a.from_square-a.to_square)==16:doubles.append(m)
    p.push(a)
   assert doubles==['d7d5']
