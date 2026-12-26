"""Compare synchronized C2 outputs and audit C3 logs, counts and exported witnesses."""
from turn4_k import *
import csv
def queens():
    a=folder(2)/'release/results'
    b=folder(2)/'pod_b_results'
    z=read(b/'summary.json')
    def counter(p):return Counter(p.read_text().splitlines())
    for p in sorted(a.glob('*.tsv')):
        q=b/p.name
        l,r=counter(p),counter(q)
        print(p.name,l.total(),r.total(),'byte equal',digest(p)==digest(q),'rows equal',l==r)
        if 'counts' in p.name or p.stem in ('minus','open','castles','pre_minus'):require(digest(p)==digest(q),p)
        elif p.stem in ('boundary','exterior','plus','pre_roots','pre_plus'):require(l==r,p)
        elif p.stem=='profile':
            def profile(path):
                return Counter((x[1],x[2],x[3],x[4],x[-1]) for x in rows(path,'i size states Q q gaps total capt solve fill floods filled calls expanded fen'))
            require(profile(p)==profile(q) and profile(p).total()==1264,p)
    for root in (a,b):
        def values(label):
            return unique((k,tuple(map(number,row))) for k,*row in rows(root/(label+'.tsv'),5))
        v=values('counts')
        w=values('boundary_counts')
        require(len(v)==57 and len(w)==34 and values('pre_counts')==w,root)
        edges=[sum(y[j] for x,y in v.items() if x.startswith('exit/')) for j in range(4)]
        require(sum(edges)==31478993704 and all(v[k]==w[k] for k in w if k.startswith('exit/')),edges)
        print('exits',edges,sum(edges))
        require(tuple(x-y for x,y in zip(v['raw_double'],w['raw_double']))==(33182,2824,2884,33126),'double split')
        ext=set()
        checked=0
        for t,depth,tag,d,s,u in rows(root/'exterior.tsv',6):
            x=board(d)
            require(x.ep_square is None and x.castling_xfen()=='Q' and x.bishops&x.occupied_co[1]&4 and x.pawns&x.occupied_co[1]&0xa00==0xa00,d)
            checked+=x.is_check()
            ext.add((t,d))
        require(checked==1320 and len(ext)==14101,checked)
        for file in ('first_review','deferred','pre_open'):
            n=0
            for tag,t,depth,kind,s,u,d in rows(root/(file+'.tsv'),7,empty=True):
                segment(s,u,d)
                require((t,d) not in ext,d)
                n+=1
            require(n==((3 if root==b else 0) if file=='pre_open' else (99 if root==b else 94)),n)
        for j,(t,d,line) in enumerate(rows(root/'games.tsv',3),1):
            x=start(bit(t))
            x.castling_rights=1
            play(x,line)
            require(key(x)==d and (t,d) in ext,d)
        require(j==22,j)
        for file in ('controls','pre_controls'):
            for j,(label,d) in enumerate(rows(root/(file+'.tsv'),2),1):board(d)
            require(j==40,j)
        print(root.name,'checked',checked,'games and retry paths replayed')
    require(z['open']==z['mates']==z['exterior_live_ep']==sum(z['minus'])==0 and z['frames']==1264,'summary')
    for mask,legal,raw,outer in [('Q',1204741840,6938164341,7049),('q',1204741616,6938166044,7052)]:
        m=z[mask]
        for k,val in [('legal',legal),('raw',raw),('outer',outer),('core',legal-outer)]:
            require(m[k]['WTM']+m[k]['BTM']==m[k]['total']==val and m[k]['parity']==val%2,k)
        require(all(m[k]==0 for k in ['castling_ready','core_castles','castle_paired','castle_open']),mask)
        print(mask,legal,raw,outer)
def kings():
    z=read(P/'result.json')
    txt=(P/'verify.log').read_text()
    require(load(txt[txt.index('{\n'):])==z and z['fixed_mask_closed'] and z['fixed_mask_pair_parity']==0,'verify.log')
    def table(file):
        with file.open() as f:return list(csv.DictReader(f,delimiter='\t'))
    ref=unique((r['cr'],r) for r in table(P.parent/'reference.tsv'))
    require(digest(P/'core.tsv')==digest(S2/'core.tsv'),'core')
    def bymask(name):
        return unique((row['cr'],{k:number(v) for k,v in row.items()}) for row in table(P/(name+'.tsv')))
    v=bymask('summary')
    base=bymask('core')
    require(set(v)==set(base)=={'1','4'} and v==z['no_prior_castle'],'masks')
    for m,core,ext,total in [('1',2550596723,591499,2551188222),('4',2550597596,591356,2551188952)]:
        t=v[m]
        b=base[m]
        for k in 'WBT':
            for name in ['v4_','core_','patch_']:
                require(b[name+k]==int(ref[m][name+k]) and b[name+k]%2==int(ref[m][name+'p'+k]),(name,k))
            require(b['core_'+k]==b['v4_'+k]+b['patch_'+k],k)
        for k in 'WB':require(t[k]==t['core_'+k]+t['ext_'+k] and t['core_'+k]==b['core_'+k],k)
        require(b['core_T']==core and t['ext_W']+t['ext_B']==ext and t['T']==t['W']+t['B']==total==core+ext,m)
        require(t['core_castles']==b['castles']==t['core_paired']+t['core_castle_open'] and t['ext_castles']==39902,m)
        require(all(t[k]==0 for k in ('open','mates','hard','active_ep_both','twin_flags_both')),m)
        print(m,core,ext,total,total%2)
    require(sum(r['T'] for r in v.values())==5102377174,'union')
    st,=table(P/'status.tsv')
    require(st.pop('mode')=='full','mode')
    s=z['status']
    require({k:number(v) for k,v in st.items()}==s and all(s[k]==0 for k in ('open','hard','mates','twins')),s)
    require(s['direct']+s['edges']==s['filtered']+s['duplicates']+s['queries']==25581301 and s['queries']==s['paired']+s['expanded']==18359687 and s['expanded']==1182855,s)
    for phase,n,j,prod in [('core',44,3168,4180232281),('fringe',66,178736,190576070340)]:
        def checkpoints(path):return [r.split()[:6] for r in path.read_text().splitlines() if r.startswith(phase+' ')]
        plan=checkpoints(P.parent/'plan.log')
        require(plan==checkpoints(P/'solve.log') and len(plan)==n and list(map(int,plan[-1][3::2]))==[j,prod],phase)
        print(phase,n,j,prod)
    for name in ('open','mates'):require((P/(name+'.tsv')).stat().st_size==0,name)
    games=set()
    for t,d,line in rows(P/'games.tsv',3):
        game(bit(t),line,d)
        games.add((t,d))
    require(len(games)==70,len(games))
    for ix,cr,u,src,dst in rows(P/'controls.tsv',5):edge(src,u,dst,castle=True)
    walks=Counter()
    for tag,f,line,d in rows(P/'walks.tsv',4):
        segment(f,line,d)
        walks[tag]+=1
    cert=Counter()
    for t,kind,f,d,base,line in rows(P/'certificates.tsv',6):
        edge(f,'e1g1',d,castle=True)
        segment(base,line,d)
        cert[kind]+=1
    require(walks==z['replayed_walks'] and cert==z['replayed_castles'] and walks.total()==1299 and cert.total()==18,'samples')
    print(len(games),walks,cert)
if __name__=='__main__':
    kings()
    queens()
