"""Verify independent ledgers for the same eight repairs and the mate control."""
from audit_common import *
q=folder(11)/'turn2'
p=out(7)
mirror={int(r[0]):int(r[2]) for r in list(rows(q/'ownership.tsv',14))[1:]}
rem=set(map(tuple,rows(p/'open_full.tsv',5)))
proof=unique((tuple(r[:5]),tuple(r[5:])) for r in rows(q.parent/'proofs_full.tsv',8))
require(len(rem)==8 and rem==proof.keys(),'proof edges')
c7={}
strip='b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8'
prefix={True:strip,False:' '.join(flip(move(x)).uci() for x in strip.split())}
for side in prefix:game(side,prefix[side],key(start(side,pure=True)))
unprefixed=Counter()
for i,t,s,m,d,j,base,path,w,b in rows(p/'open_full_witnesses.tsv','scan_id starter source move landing physical_id opposite_base repair_suffix white_start_uci black_start_uci'):
    ident=i,t,s,m,d
    rem.remove(ident)
    require(int(j)==(int(i) if bit(t) else mirror[int(i)]),j)
    direct,alt=(w,b) if bit(t) else (b,w)
    require(direct.split()[-1]==m and alt.endswith(path),j)
    game(bit(t),direct.rsplit(' ',1)[0],s,pure=True)
    game(not bit(t),alt[:-len(path)],base,pure=True)
    edge(s,m,d)
    for pure in (True,False):
        for white,line in [(True,w),(False,b)]:
            if not pure:
                unprefixed[replay(start(white),line).castling_xfen()]+=1
                line=prefix[white]+' '+line
            require(not game(white,line,d,pure=pure).is_checkmate(),j)
    c7[ident]=int(j),base,path,w,b
require(not rem and sorted(j for j,*_ in c7.values())==read(q/'verified_ledger.json')['physical_opens'],rem)
print('literal C7 lines from full rights before prefix',unprefixed)
mate,=rows(q/'mate.tsv',5)
pending=set(proof)|{tuple(mate)}
for r in rows(q/'games.tsv',10):
    i,t,s,m,d,base,path,kind,x,y=r
    ident=tuple(r[:5])
    pending.remove(ident)
    edge(s,m,d)
    segment(base,path,d)
    direct=x+' '+m
    alt=y+' '+path
    if ident!=tuple(mate):
        require(proof[ident]==(base,path,kind),i)
        j,f,u,w,b=c7[ident]
        print(i,'physical',j,'same base/suffix',f==base,u==path,'same histories',(w,b)==((direct,alt) if bit(t) else (alt,direct)))
    for pure in (True,False):
        game(bit(t),x,s,pure=pure)
        a=game(bit(t),direct,d,pure=pure)
        game(not bit(t),y,base,pure=pure)
        z=game(not bit(t),alt,d,pure=pure)
        require(a.is_checkmate()==z.is_checkmate()==(i=='9910'),i)
require(not pending,pending)
print('C7 and C11 repaired all eight, one shared mate control')
from foundations import c8_schema
c8_schema()
for j,(t,m,s,d,x,y) in enumerate(rows(out(9)/'rules.tsv',6),1):
    edge(s,m,d)
    for pure in (True,False):
        game(bit(t),x,d,pure=pure)
        game(not bit(t),y,d,pure=pure)
require(j==74,j)
print('C9 dual rules',j)
