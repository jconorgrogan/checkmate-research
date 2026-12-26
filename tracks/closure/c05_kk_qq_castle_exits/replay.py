"""Literal dual game replay. The shared normalized seed or path is reflected
only when the source castle is Black's. Never change turn in midgame."""
from roots import rows,key,c,mirror
from collections import Counter,defaultdict
import multiprocessing as mp, json, time, os
from functools import lru_cache
from pathlib import Path
assert __debug__ and c.__version__=='2.0.0'
@lru_cache(None)
def move(m,flip):
 a=c.Move.from_uci(m)
 assert a and not a.drop
 return c.Move(a.from_square^56,a.to_square^56,a.promotion) if flip else a
def play(b,path,flip):
 for m in path.split():
  a=move(m,flip)
  assert b.is_legal(a),(b.fen(),a)
  b.push(a)
def exact(b,r):
 assert b.castling_rights==r and b.clean_castling_rights()==r and not b.has_legal_en_passant()
 return b._transposition_key()
seeds=defaultdict(dict)
for bit,fen,path in rows('kgames'):
 assert (bit=='1') not in seeds[fen]
 seeds[fen][bit=='1']=path
assert len(seeds)==16 and all(len(v)==2 for v in seeds.values())
def run(i):
 d={};tot=Counter();cases=Counter()
 with open('out/parts/stem'+str(i)) as f:
  for line in f:
   base,seed,path=line.rstrip('\n').split('\t')
   assert base not in d and seed in seeds
   d[base]=(seed,path)
 used=set()
 with open('out/parts/event'+str(i)) as f:
  for line in f:
   g,fen,base,tail=line.rstrip('\n').split('\t')
   p=c.Board(fen);flip=not p.turn
   assert p.is_valid() and p.castling_rights==c.BB_H1|c.BB_H8
   p.push_uci('e8g8' if flip else 'e1g1')
   r=c.BB_H1 if flip else c.BB_H8
   expected=exact(p,r)
   assert p.ep_square is None
   seed,stem=d[base];used.add(base)
   q=c.Board(base)
   boundary=exact(q.mirror() if flip else q,r)
   for w in [True,False]:
    b=c.Board();b.turn=w
    play(b,seeds[seed][w^flip],flip)
    play(b,stem,flip)
    assert exact(b,r)==boundary
    play(b,tail,flip)
    assert exact(b,r)==expected and b.ep_square is None
    tot['games']+=1;tot['plies']+=len(b.move_stack)
   cases[g+'.'+('black' if flip else 'white')]+=1
 assert len(used)==len(d)
 tot['bases']=len(d)
 return tot,cases
def partition():
 from zlib import crc32
 Path('out/parts').mkdir(exist_ok=True)
 for what,names,col in [('stem',['stems'],0),('event',['joins','joins2','joins3','joins4','joins5'],2)]:
  files=[open('out/parts/'+what+str(i),'wb') for i in range(14)]
  for name in names:
   with open('out/'+name+'.tsv','rb') as f:
    for l in f:files[crc32(l.split(b'\t')[col])%14].write(l)
  for f in files:f.close()
if __name__=='__main__':
 start=time.time()
 partition();print('partitioned',time.time()-start,flush=True)
 total=Counter();cases=Counter()
 with mp.get_context('spawn').Pool(14) as pool:
  for a,b in pool.imap_unordered(run,range(14)):
   total.update(a);cases.update(b);print(total,time.time()-start,flush=True)
 assert total['games']==943167*2 and total['bases']==608029
 out=dict(total,by_group=cases,failures=0,seconds=time.time()-start,chess=c.__version__)
 Path('out/replay.json').write_text(json.dumps(out,indent=2,sort_keys=True)+'\n')
