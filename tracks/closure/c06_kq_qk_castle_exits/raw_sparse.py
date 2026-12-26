"""Recount doubles outside the dense frames and castles on C1 raw dash additions."""
from verify import *
C=Path('../c01_kq_qk_exact/out')
D=Counter();ex=Counter();amb=Counter();variants=Counter();unique=set()
def visit(p,s):
    # Any effective EP ambiguity requires adjacent pawns on the capture rank.
    rank=c.BB_RANK_4 if not p.turn else c.BB_RANK_5
    f=p.pawns&p.occupied_co[not p.turn]&rank
    a=bool(((f<<1)|(f>>1))&p.pawns&p.occupied_co[p.turn]&rank)
    if a:
        hom=p._transposition_key()[:-1]
        if hom in unique:return
        unique.add(hom)
        amb[s,p.turn,p.ep_square!=None]+=1
    rank=c.BB_RANK_2 if p.turn else c.BB_RANK_7
    dst=c.BB_RANK_4 if p.turn else c.BB_RANK_5
    for m in list(p.generate_legal_moves(p.pawns&rank,dst)):
        D[s,p.turn]+=1
        if a:variants[s,p.turn,p.ep_square!=None]+=1
        p.push(m)
        for z in list(p.generate_castling_moves()):
            ex[s,z.uci(),a]+=1
            p.push(z)
            assert p.ep_square==None and not p.is_checkmate() and cr(p)==(1 if p.turn else 8)
            p.pop()
        p.pop()
with open('input/r2_full.tsv') as f:
    for r in csv.DictReader(f,delimiter='\t'):
        if r['cr']=='9' and int(r['mask'])!=3:visit(c.Board(r['fen']),int(r['mask'])-1)
for p,s,d in binary(C/'mixed.bin'):visit(p,s)
print('V5+sparse D',D,sum(D.values()),'castles',ex,'ambiguous',amb,variants)
A=Counter();ax=Counter();seen=set()
for bit,k in rows(C/'raw-edits.tsv'):
    s=int(bit)-1;p=c.Board(k)
    assert k not in seen and p.is_valid() and p.ep_square is None and not p.is_checkmate()
    seen.add(k)
    A[s,p.turn]+=1
    for z in list(p.generate_castling_moves()):
        ax[s,z.uci()]+=1
        p.push(z);assert not p.is_checkmate() and cr(p)==(1 if p.turn else 8) and p.ep_square==None;p.pop()
assert not (C/'raw-minus.tsv').read_bytes()
print('A+',A,'A+ castles',ax)
assert sum(D.values())==3168712 and sum(variants.values())==8320
assert sum(amb.values())==1280 and all(a for s,t,a in amb)
with (O/'raw_sparse.tsv').open('w') as f:
    for s in (0,1):
        vals=[D[s,t]-variants[s,t,True] for t in (True,False)]
        vals+=[ex[s,m,False] for m in ('e1g1','e8c8')]
        vals+=[A[s,t] for t in (True,False)]
        vals+=[ax[s,m] for m in ('e1g1','e8c8')]
        print(*vals,sep='\t',file=f)
