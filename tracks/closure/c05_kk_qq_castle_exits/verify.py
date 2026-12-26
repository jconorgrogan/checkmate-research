import csv,gzip,struct,json,sys
from collections import Counter,defaultdict
from pathlib import Path
from roots import rows,c,key,play,mirror,prefix
assert __debug__ and c.__version__=='2.0.0'
A=Path('../../phase3/a01_kk_clan/out')
B=Path('../../phase3/a02_qq_clan/results_final')
S=Path('../../phase5/s03_kq_qk_and_castling_closure/out')
def read(p):
 with p.open() as f:yield from csv.reader(f,delimiter='\t')
def test():
 for w in [True,False]:
  for short in [True,False]:
   b=c.Board();b.turn=w;play(b,prefix(w,short))
   assert b.turn==w and b.board_fen()==c.STARTING_BOARD_FEN and b.ep_square is None and b.castling_xfen()==('Kk' if short else 'Qq')
 b=c.Board('k3r3/8/8/3pP3/8/8/8/4K3 w - d6')
 assert b.has_pseudo_legal_en_passant() and not b.has_legal_en_passant() and key(b).endswith(' -')
 b.remove_piece_at(c.E8);assert b.has_legal_en_passant() and key(b).endswith(' d6')
 for sq in [c.D3,c.E3,c.F3]:
  b=c.Board('4k2r/8/8/8/8/8/8/4K2R w Kk -')
  assert b.is_legal(c.Move.from_uci('e1g1'))
  b.set_piece_at(sq,c.Piece(c.KNIGHT,False))
  assert not list(b.generate_castling_moves()) and not list(b.mirror().generate_castling_moves())
 b=c.Board('r3k3/8/8/8/8/2n5/8/R3K3 w Qq -')
 # c3 attacks e2 and b1. Use a3 instead to isolate b1.
 b.remove_piece_at(c.C3);b.set_piece_at(c.A3,c.Piece(2,False))
 assert b.is_attacked_by(False,c.B1) and b.is_legal(c.Move.from_uci('e1c1'))
 b.push_uci('e1c1');assert b.castling_xfen()=='q'
 t=b.copy(stack=False);t.castling_rights=0;assert key(t)!=key(b)
 assert key(b.mirror().mirror())==key(b) and b.mirror().turn!=b.turn and b.mirror().castling_xfen()=='Q'
def groups():
 census={r[0]:list(map(int,r[5:7])) for r in list(read(B/'census.txt'))[1:]}
 gs=defaultdict(lambda:[0,0,0])
 for i,(idx,g,w,b,seal,kn,fen) in enumerate(list(read(B/'core_groups.txt'))[1:]):
  assert int(idx)==i
  p=c.Board(fen)
  assert p.piece_at(c.C1)==c.Piece(3,True) and p.piece_at(c.C8)==c.Piece(3,False)
  assert p.pawns.bit_count()==(15 if g in ['B1','B2','W1','W2'] else 16)
  for t in [True,False]:
   p.turn=t;assert p.castling_xfen()=='Qq' and not list(p.generate_castling_moves())
  a=gs[g];a[0]+=1;a[1]+=int(w);a[2]+=int(b)
 assert i+1==6596==json.loads((B/'audit.json').read_text())['groups']
 out={}
 for g,(n,w,b) in gs.items():
  assert census['core/'+g]==[w,b]
  x,y=census['paired/'+g];out[g]=[n,w,b,x,y,w-x,b-y]
 assert sum(sum(r[-2:]) for r in out.values())==698406900
 print('Q core',out,flush=True)
 return out
def games():
 qs={};ks=defaultdict(set)
 for p,y,w,b in rows('qgames'):
  assert p not in qs
  for t,path in [(True,w),(False,b)]:
   a=c.Board();a.turn=t
   assert key(play(a,path))==y and a.ep_square is None
   if t:
    a.pop();assert key(a)==p
  qs[p]=y
 assert len(qs)==20
 assert {(p,y) for p,m,y in rows('qq')}==set(qs.items())=={(r[2],r[4]) for r in read(S/'castle_open.tsv')}
 for bit,p,path,y in rows('seeds'):
  assert key(play(c.Board(p),path))==y
  ks[y].add(bit)
 assert len(ks)==16 and all(v=={'1','2'} for v in ks.values())
 count=0
 for bit,y,path in rows('kgames'):
  for flip in [False,True]:
   t=(bit=='1')^flip;a=c.Board();a.turn=t
   play(a,mirror(path) if flip else path)
   assert key(a)==(key(c.Board(y).mirror()) if flip else y) and a.ep_square is None
  ks[y].remove(bit);count+=1
 assert count==32 and not any(ks.values())
 print('games Qq 40 Kk seed 32 + 32 reflected',flush=True)
 return qs
def main():
 test();core=groups();qs=games()
 counts=defaultdict(lambda:[0,0,0,0]);ep=Counter();seen=set()
 for g,depth,fen,*_ in read(B/'exterior.txt'):
  p=c.Board(fen);assert p.is_valid() and key(p)==fen and fen not in seen and p.castling_xfen()=='Qq'
  seen.add(fen);a=counts['Qq.'+g+'.d'+depth];a[int(not p.turn)]+=1
  if p.has_legal_en_passant():ep['white' if p.turn else 'black']+=1
  for m in p.generate_castling_moves():
   assert p.is_legal(m);a[2+int(not p.turn)]+=1
   p.push(m);assert qs.pop(fen)==key(p) and p.ep_square is None;p.pop()
 assert not qs and len(seen)==31742
 seen.clear()
 for r in list(read(A/'close_open_leaks.tsv'))[1:]:
  p=c.Board(r[6]);assert p.is_valid() and key(p)==r[6] and p.castling_xfen()=='Kk'
  assert r[6] not in seen;seen.add(r[6]);counts['continuation'][int(not p.turn)]+=1
  for m in p.generate_castling_moves():counts['continuation'][2+int(not p.turn)]+=1
 assert len(seen)==116
 names=[g+'.d'+d for i,g,d in list(read(A/'classes.tsv'))[1:]]
 pending={};res=set();pairs=Counter()
 for name in ['joins','joins2','joins3','joins4','joins5']:
  for g,fen,base,path in rows(name):
   pairs[g+'.'+('black' if ' b ' in fen else 'white')]+=1
   if g.startswith('core'):
    assert fen not in res;res.add(fen)
    t=int(' b ' in fen);counts[g][t]+=1;counts[g][t+2]+=1
   else:
    assert fen not in pending;pending[fen]=g
 assert len(res)==61508 and len(pending)==881659
 print('Kk candidate sets',len(res),len(pending),flush=True)
 p=c.Board(None);p.castling_rights=c.BB_H1|c.BB_H8
 total=0
 with gzip.open(A/'leaks.bin.gz') as f:
  while raw:=f.read(40*32768):
   for a,b,d,w,z in struct.iter_unpack('<5Q',raw):
    total+=1;t=not bool(w&16);w|=16;occ=a|b|d
    assert z&255==0 and not a&b&d and b&d==c.BB_E1|c.BB_E8 and not w&~occ
    g=names[z>>8];r=counts[g];r[t]+=1
    p.turn=not t;p.occupied=occ;p.occupied_co[True]=w;p.occupied_co[False]=occ^w
    p.pawns=a&~(b|d);p.knights=b&~(a|d);p.bishops=a&b;p.rooks=d&~(a|b);p.queens=a&d;p.kings=b&d
    assert p.clean_castling_rights()==p.castling_rights
    for m in p.generate_castling_moves():
     r[2+t]+=1;assert m.uci()==('e8g8' if t else 'e1g1')
     assert pending.pop(key(p))==g
   if total%524288==0:print(total,len(pending),flush=True)
 assert total==3361114 and not pending
 expected={g:list(map(int,v)) for g,*v in rows('counts')}
 assert counts==expected
 for g,w,b,n,_ in list(read(A/'summary.tsv'))[1:]:
  if g in counts:assert counts[g][:2]==[int(w),int(b)]
 final={g:list(map(int,r[:3])) for g,*r in list(read(A/'final_total.tsv'))[1:]}
 assert final['TOTAL']==[1561730679,1561725767,3123456446]
 summary={}
 for k in ['Kk','Qq']:
  v=[sum(z[j] for g,z in counts.items() if (g.startswith('Qq.')==(k=='Qq')) and not g.startswith('core')) for j in range(4)]
  summary[k]=v
 assert summary['Kk'][:2]==[1680807,1680423] and summary['Qq']==[15840,15902,10,10]
 print('independent ledger',summary,'active EP',ep,flush=True)
 Path('out/audit.json').write_text(json.dumps(dict(groups=core,ep=ep,exterior=summary,details=counts,events=pairs,qq_games=40,kk_seed_games=32,reflections=32,failures=0),indent=2,sort_keys=True)+'\n')
if __name__=='__main__':main()
