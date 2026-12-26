"""Recheck C10 raw records, sealed returns and sample fields."""
from turn2_seeds import *
p=out(10)
other=folder(10)/'out_pod_b'
def clean(d):
    return {k:clean(v) for k,v in d.items() if k not in ('seconds','chess')} if isinstance(d,dict) else d
for f in ('returns','boundary','status','verified'):
    a,b=[read(loc/(f+'.json')) for loc in (p,other)]
    require(clean(a)==clean(b),f)
    print('matched',f,a.get('chess'),b.get('chess'))
for loc in (p,other):
    require(all((loc/f).stat().st_size==0 for f in ('open_shard4.tsv','compiler.log')),loc)
ref=reference()
for f in ('boundary_frames','return_frames'):
    rec=unique((int(i),tuple(map(int,x))) for i,*x in rows(p/(f+'.tsv'),'frame dpW dpB merge returns fast cycles delay listed leaks'))
    require(rec.keys()==ref.keys(),f)
    for i,v in rec.items():
        require(v[2]+v[3]==sum(v[4:8]) and v[-1]==0,(i,v))
        require(v[:4]==(ref[i][6:10] if f.startswith('b') else (0,0,0,ref[i][9])),(i,v))
    print(f,[sum(c) for c in zip(*rec.values())])
for j,(i,t,s,m,raw,d) in enumerate(rows(p/'dp.tsv',6),1):
    b=replay(board(s),m)
    require(b.ep_square is not None and key(b,'raw')==raw and key(b)==key(b,'legal')==d and not b.has_pseudo_legal_en_passant(),j)
require(j==31500,j)
prior=A3/'logs2/a_plus_r3_cleanroom.tsv'
require(digest(prior)==digest(p.parent/'a_plus_r3_cleanroom.tsv'),'reference')
old={tuple(x.split('\t')[:5]) for x in prior.read_text().splitlines()[1:]}
raw=Counter()
new=set()
uncap=Counter()
replies=0
for tag,i,t,s,m,d,base,path in rows(p/'raw.tsv',8):
    b=replay(cage(s,int(t)),m)
    require(key(b,'raw')==d,d)
    if tag=='cycle':
        a=board(base,'raw')
        require(key(a)==d and a.ep_square is not None,base)
        ep=a.ep_square
        a.remove_piece_at(ep+8)
        a.set_piece_at(ep-8,chess.Piece(1,True))
        a.turn=True
        a.ep_square=None
        a=cage(key(a),1-int(t))
        push(a,chess.Move(ep-8,ep+8).uci())
        require(key(a,'raw')==base,base)
    else:a=cage(base,1-int(t))
    replay(a,path)
    require(key(a)==key(a,'legal')==d and a.is_valid() and (a.ep_square is not None)==(tag=='A+'),d)
    raw[tag]+=1
    if tag!='A+':continue
    data=(d,s,base,m,path)
    if t=='1':
        data=tuple(key(board(x).mirror()) for x in data[:3])+tuple(flip(move(x)).uci() for x in data[3:])
    new.add(data)
    h=move(m).to_square
    replies+=b.legal_moves.count()
    require(b.pawns.bit_count()==16 and b.occupied_co[0].bit_count()>=15,d)
    src=h-8+(1 if h%8==0 else -1)
    if b.piece_at(src):continue
    for victim in [2,3,4,5]:
        if b.pieces_mask(victim,False).bit_count()>=(1 if victim==5 else 2):continue
        a=b.copy(stack=False)
        a.set_piece_at(src,chess.Piece(1,True))
        a.set_piece_at(h,chess.Piece(victim,False))
        a.turn=True
        u=chess.Move(src,h)
        if a.is_valid() and a.is_legal(u):
            require(a.occupied_co[0].bit_count()==16,'possible uncap')
            a.push(u)
            require(key(a)==d,d)
            uncap[u.uci(),victim]+=1
require(old==new and len(new)==780 and replies==20278 and uncap.total()==200,'A+')
print('raw',raw,'replies',replies,uncap)
orig=Counter(map(tuple,rows(out(7)/'returns_full.tsv',4)))
seen=set()
byframe=Counter()
counts=Counter()
types=Counter()
for n,(i,t,src,m,dst,p1,u,p2,v,cycle) in enumerate(rows(p/'returns.tsv',10),1):
    ident=t,src,m,dst
    require(ident not in seen and orig[ident]==1,ident)
    seen.add(ident)
    byframe[int(i)]+=1
    counts[flip(move(m)).uci() if not bit(t) else m]+=1
    b=cage(p1,int(t))
    require(b.is_capture(move(u.split()[0])) and u.split()[0] in ('a2b3','h2g3') and u.split()[-1]==m,n)
    replay(b,' '.join(u.split()[:-1]))
    cage(src,int(t))
    require(key(b)==src and b.is_capture(move(m)) and b.piece_type_at(move(m).to_square)==chess.KNIGHT,n)
    push(b,m)
    require(key(b,'raw')==dst and b.is_valid() and not b.is_checkmate(),n)
    a=cage(p2,1-int(t))
    require(a.is_capture(move(v.split()[0])) and v.split()[0]==u.split()[0] and m in v.split(),n)
    for x in v.split():
        if x==m:require(a.is_capture(move(x)),n)
        push(a,x)
    require(key(a,'raw')==dst and a.is_valid(),n)
    replay(b,cycle)
    require(key(b,'raw')==dst and b.is_valid(),n)
    types[len(u.split()),len(v.split()),len(cycle.split())]+=1
require(len(seen)==orig.total()==70500 and byframe==Counter({i:v[9] for i,v in ref.items()}),'total or frame')
print('all returns',counts,types)
