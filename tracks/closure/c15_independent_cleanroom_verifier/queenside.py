"""Fixed-mask C02 evidence. Core negatives remain solver premises."""
from audit_common import *
p=folder(2)/'pod_b_results'
mac=folder(2)/'release/results'
z=read(p/'summary.json')
for path in (p,mac):
    for name in ['open','minus','castles']:
        require((path/(name+'.tsv')).stat().st_size==0,name)
    require((path/'status.txt').read_text().split()[:4]==['1','1264','1264','0'],path)
    profile=unique((int(i),tuple(x[:5])) for i,*x in rows(path/'profile.tsv','i size states Q q gaps total capt solve fill floods filled calls expanded fen'))
    print(path.name,len(profile),[sum(int(x[i]) for x in profile.values()) for i in range(5)])
    require(set(profile)==set(range(1264)),path)
    if path==p:prior=profile
    else:print('different frame metrics',sum(v!=prior[i] for i,v in profile.items()))
def counts(root):
    return unique((k,list(map(int,v))) for k,*v in rows(root/'counts.tsv',5))
c=counts(p)
require(c==counts(mac),'counts')
for name in ('boundary','exterior','plus'):
    def dataset(root):
        return unique(((t,d),(int(depth),cat,f,line)) for t,depth,cat,d,f,line in rows(root/(name+'.tsv'),6))
    a=dataset(p)
    b=dataset(mac)
    require(a.keys()==b.keys(),(name,len(a.keys()^b.keys())))
    print(name,len(a),'different witnesses',sum(v!=b[k] for k,v in a.items()))
    stats=Counter()
    doubles=Counter()
    for (t,d),(depth,cat,f,u) in a.items():
        z1=board(f)
        push(z1,u)
        require(key(z1)==key(z1,'legal')==d and z1.castling_xfen()=='Q',(name,d))
        if a[t,d]!=b[t,d]:segment(b[t,d][2],b[t,d][3],d)
        for pos in (z1,z1.mirror()):
            require(pos.is_valid() and not pos.is_checkmate() and not any(pos.generate_castling_moves()),d)
        idx=int(t)*2+int(z1.turn!=bit(t))
        stats[idx]+=1
        if name=='exterior':
            if depth:require(a[t,f][0]==depth-1,(f,depth))
            for m in list(z1.legal_moves):
                if z1.piece_type_at(m.from_square)==1 and abs(m.from_square-m.to_square)==16:
                    z1.push(m)
                    require(not z1.has_pseudo_legal_en_passant() and not z1.is_checkmate() and not any(z1.generate_castling_moves()),d)
                    z1.pop()
                    doubles[idx^1]+=1
        if name=='plus':
            require((t,d) not in exterior and z1.ep_square is None,d)
    if name=='boundary':boundary=a
    if name=='exterior':
        exterior=a
        require(boundary.keys()=={k for k,v in a.items() if not v[0]},'boundary')
        outer=[stats[i] for i in range(4)]
        print('doubles',doubles,'depths',Counter(v[0] for v in a.values()))
        require(doubles.total()==72016 and outer==[1068,5981,5970,1082],outer)
    if name=='plus':require([stats[i] for i in range(4)]==z['plus'] and stats.total()==24522,stats)
for file in ['deferred','first_review','pre_open']:
    for j,(cause,t,depth,cat,s,u,d) in enumerate(rows(p/(file+'.tsv'),7),1):
        segment(s,u,d)
        require((t,d) not in exterior,d)
    print(file,j)
for j,(t,d,line) in enumerate(rows(p/'games.tsv',3),1):
    b=start(bit(t))
    b.castling_rights=chess.BB_A1
    play(b,line)
    require(key(b)==d and (t,d) in exterior,d)
print('games',j)
for k in range(4):
    core=c['core/I'][k]+c['core/H4'][k]
    require(core==c['blocked_by_c_bishop'][k],k)
    legal=core+outer[k]
    raw=legal+c['raw_double'][k]+z['plus'][k]
    r=z['Qq'[k//2]]
    turn=('WTM','BTM')[k%2]
    require((legal,raw)==(r['legal'][turn],r['raw'][turn]),k)
    print(k,legal,raw)
for mode,want in [('legal',2409483456),('raw',13876330385)]:
    require(sum(z[m][mode][turn] for m in 'Qq' for turn in ('WTM','BTM'))==want,mode)
    print(mode,want,want%2)
