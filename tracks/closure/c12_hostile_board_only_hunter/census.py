from common import *
import re
def z(f):return ' '.join(f.split()[:2])+' - -'
def refl(f):return z(chess.Board(f).mirror().fen())
def checkpath(f,g,end):
 p=chess.Board(f)
 for u in g.split():p.push_uci(u)
 assert key(p)==end and p.is_checkmate()
files='extra corners traps sealpairs S2pairs A4pairs harsh bonus wallpairs'.split()
D={};M=set();n=0
for file in files:
 sub=set();j=0
 for tag,f,w,b in rows(file+'.tsv'):
  assert tag not in D
  D[tag]=[f,w,b]
  if tag.startswith(('base_','S2base_')):continue
  sub.add(f);j+=1
 print(file,j,len(sub),len(M&sub));M|=sub;n+=j
front=[r for file in ['frontier.tsv','bonus/frontier.tsv','wall/frontier.tsv'] for r in rows(file)]
assert set(f for tag,f,k,u in front)==M
print('total',len(D),n,len(M),len(M&{refl(f) for f in M}),sum(int(r[2]) for r in front))
print('forced',sum(len(r[3].split())==1 for r in front),sum(int(r[2])==1 for r in front))
for file in ['wallpairs','corners']:
 count=collections.Counter();unique=set()
 for tag,f,*_ in rows(file+'.tsv'):
  t=chess.Board(f);corners=[0,7,56,63]
  if all(t.piece_type_at(i)==2 for i in corners):
   closed=all(t.piece_at(j) for i in corners for j in t.attacks(i))
   count[len(t.piece_map()),closed]+=1
   if closed:unique.add(f)
 print(file,count,len(unique))
orig=list(rows(S));print('S2',len(set(t[2] for t in orig)),collections.Counter(t[0] for t in orig))
for j,(tag,d,m,end) in enumerate(rows('s24.tsv'),1):
 checkpath(orig[int(tag)-1][2],'e1g1 '+m,end)
 assert D[f'S2_{tag}_{j}'][0]==end
print('mating roots',len(set(r[0] for r in rows('s24.tsv'))))
key32=[]
for i,(kind,f,s,end,flag) in enumerate(rows(A/'a05_ra2.tsv'),1):
 if 'mate' not in kind:continue
 checkpath(f,s,end)
 tag=kind+'_'+str(i)
 assert D[tag][0]==z(end)
 if flag=='0' and s.split()[1] in ('b3b4','b6b5'):key32.append(tag)
assert len(key32)==32 and len(set(D[a][0] for a in key32))==32
print('32',len(set(D[a][0] for a in key32)),key32[:1])
for i,(kind,f,s,end,flag) in enumerate(rows(A/'a05_seal.tsv'),1):
 if kind=='mate':
  checkpath(f,s,end);assert D['mate_'+str(i)][0]==z(end)
for mode,i,mask,start,f,g in rows(A/'a05_a04_open.tsv'):
 assert D[f'A4_{mode}_{i}'][0]==(z(f) if start=='W' else refl(f))
idx={f:t for t,(f,*_) in D.items() if t.startswith('A4_')}
A4=[]
for tag,s,f,g in rows(T/'phase3/a04_break_psi_vleg_wb/proofs.tsv'):
 if tag in ('Ra2:0','Bh3:1','flag:Qg6_Nd6:W','flag:Qh5_Nd6:W'):
  t=idx[z(f) if s=='W' else refl(f)]
  A4.append(t);print(tag,t,D[t][0])
print('A4 Bh3',sum(t.startswith('A4_9_') and chess.Board(f).piece_type_at(23)==3 for f,t in idx.items()))
def first(prefix):return next(t for t in D if t.startswith(prefix))
pick=['SinglesEP','ForcedEP','TwoForcedN','ForcedN','seal_ep','seal_prom','Locked_32','Locked_28','C2','post_93_fixture_A03_03_04_pawn_81',first('deep_G19'),first('deep_21_'),first('post_C3'),'post1','post2',first('S2_203_'),first('S2_201_'),first('S2base_1126'),key32[0]]+A4
pick+= [t for t in D if '_fixture_W_CAS_' in t]
with open('exhibits.md','w') as f:
 for t in pick:
  fen,w,b=D[t]
  print(f'#### `{t}`\n\n```text\n{fen}\nW {w}\nB {b}\n```\n',file=f)
with open('A5_32.tsv','w') as f:
 for t in key32:print(t,*D[t],sep='\t',file=f)
