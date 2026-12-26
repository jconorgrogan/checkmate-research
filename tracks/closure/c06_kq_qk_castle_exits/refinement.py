from verify import *
before=list(rows(O/'c1_extend.tsv'))[1:]
after=list(rows(O/'c1_refine4.tsv'))[1:]
assert len(before)==2944
certified={r[2] for r in rows(O/'branch.final.tsv') if r[0]=='pending'}
changes=Counter();pending=Counter()
for old,new in zip(before,after,strict=True):
    assert old[:5]==new[:5]
    d,s,k,x,y,v=new[:6]
    if old[5]!=v:
        assert old[5]=='0' and v=='3'
        if new[8]:assert key(play(board(new[8]),new[9]))==y
        changes[x]+=1
    if v=='0':
        castle_possible=any(board(y).generate_castling_moves())
        if castle_possible:assert y in certified
        pending[d,s,castle_possible]+=1
print('refinements',changes,'pending',pending,'pending castles',sum(n for (*_,c),n in pending.items() if c))
