from new import *
def both(g):return weave(g,list(map(mirror,g)),True),weave(g,list(map(mirror,g)),False)
def save(tag,w,b,rights='KQkq'):
 p=replay(w)
 assert p.is_checkmate(),(tag,p.fen(),list(p.legal_moves))
 q=chess.Board();q.turn=False
 for u in b:q.push_uci(u)
 assert key(p)==key(q)
 write(out,tag,key(p),w,b,rights)
# stably swap starter at the first splittable black push
def split(g):
 return [g[1][:3]+'6',g[0],g[1][:1]+'6'+g[1][2:]]+g[2:]
def loop(path,start):
 a=path.split();a=a+[u[2:]+u[:2] for u in reversed(a)]
 return weave(['g1f3','f3g1']*(len(a)//2),a,start)
def four():
 left='b1c3 a1b1 c3a4 a4b6 b6a8'.split()
 right='h2h4 h1h3 h3a3 g1f3 f3e5 e5g6 g6h8'.split()
 for mask in range(16):
  g=[]
  for start in [True,False]:
   a=[]
   for i,s in enumerate(['b8a6 a6c5 c5b3 b3c1','b8a6 a6c5 c5e4 e4c3 c3a2']):
    if mask>>i&1:a+=loop(s,start)
   for i,s in enumerate(['b8a6 a6c5 c5b3 b3c1','g8f6 f6e4 e4g3 g3f1']):
    if mask>>(i+2)&1:a+=list(map(mirror,loop(s,not start)))
   a+=weave(left+right,list(map(mirror,left+right)),start)
   g.append(a)
  for u in ['f2f3']:
   for v in ['e7e5','e7e6']:
    s=[u,v,'g2g4','d8h4']
    # Black can start with e6. If e6 is final, White can subdivide g4 instead by starting it early.
    if v=='e7e6':continue
    save('Four_'+str(mask)+'_'+u,g[0]+s,g[1]+split(s),'')
def rare():
 for name,s in [('ep',ep),('prom',prom)]:
  g=s.split();save(name,g,split(g))
 # Two enemy corner knights. A further variant puts a pawn on b3.
 x,y=both('b1c3 a1b1 c3a4 a4b6 b6a8'.split())
 g=prom.split()
 save('two_prom',x+g,y+split(g))
 # Hold b3 with a pawn and use f4 to guard e3 and g3
 x,y=both('b1c3 a1b1 c3a4 a4b6 b6a8 g1f3 f3e5 e5c4 c4b6'.split())
 # keep Ng1 instead by retracing the white b-knight before sealing
 w='b1c3 a1b1 c3a4 a4b6 b6a8 a8b6 b6a4 a4c3 c3d5'.split()
 b='b8c6 a8b8 c6a5 a5b3 b3a1 g8f6 f6e4 e4c5 c5b3'.split()
 x=weave(w,b,True);y=weave(w,b,False)
 g='c2b3 f7f5 h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 f5f4 d1e1 h2h1n'.split()
 save('seal_prom',x+g,y+split(g))
 g='d2d4 e7e5 e2e4 e5d4 e4e5 a7a6 d5b6 e8e7 d1e2 a6a5 g1h3 a5a4 h3f4 a4a3 f4h5 h8g8 h5f6 g8h8 c2c4 h8g8 c4c5 g8h8 g2g4 h8g8 g4g5 d7d5 e5d6'.split()
 # use the a pawn capture to keep c available
 save('seal_ep',x+['a2b3','h7h6']+g,y+['h7h6','a2b3']+split(g))
def post():
 D={t[5:]:(w.split(),b.split()) for t,f,w,b in rows('traps.tsv') if t.startswith('base_')}
 for file in ['post','deep']:
  for j,(tag,d,m,end) in enumerate(rows(file+'.tsv'),1):
   write(out,file+'_'+tag+'_'+str(j),end,*[g+m.split() for g in D[tag]])
with open('extra.tsv','w') as out:
 four();rare();post()
with open('corners.tsv','w') as out:
 x,y=both('b1c3 a1b1 c3a4 a4b6 b6a8 g1f3 h1g1 f3e5 e5g6 g6h8'.split())
 assert replay(x).board_fen()=='NrbqkbrN/pppppppp/8/8/8/8/PPPPPPPP/nRBQKBRn'
 for j,(_,d,m,end) in enumerate(rows('four.tsv'),1):
  s=m.split()
  if s[0][0]=='c':r='d1c2 c2b3 b3a4 a4c2 c2d1'
  elif s[0][0]=='e':r='f1e2 e2d3 d3c4 c4e2 e2f1'
  else:r='c1d2 d2e3 e3f4 f4d2 d2c1'
  b=y+weave([s[0]]+r.split(),['h1g3','g3h1']*3,False)+s[1:]
  write(out,'Tight_'+str(j),end,x+s,b)
