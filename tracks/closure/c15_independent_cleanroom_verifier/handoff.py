"""Check C1/S3 frontier identity, final C6 touches and C2 platform differences."""
from mixed_sources import packed, chunks
from audit_common import *
import csv
p=out(1)
q=out(6)
v=p.parent/'input'
for f in ['master_exact.tsv','r2_full.tsv']:
    require(digest(v/f)==digest(q.parent/'input'/f),f)
tab={(mask,k):[int(w),int(b),int(total)] for mask,k,w,b,total,par in rows(p/'summary.tsv','cr group W B T parity')}
with (v/'master_exact.tsv').open() as f:
    for r in csv.DictReader(f,delimiter='\t'):
        if r['cr'] not in ['6','9']:continue
        for name in ('v4','v5','patch','historical_s0','core'):
            require([int(r[name+'_'+x]) for x in 'WBT']==tab[r['cr'],name],name)
print('A7 30 core cells')
roots=list(rows(v/'checkpoint_open.tsv',4))
require(len(roots)==33 and digest(v/'checkpoint_open.tsv')==digest(S3/'out/open.tsv'),'roots')
delta=set(chunks(q/'delta.bin'))
links=set()
for kind,t,s,u,num,d in rows(q/'ext.touch',6):
    depth,flag,cap,fen=roots[int(num)-1]
    require((kind,d,int(t)+1)==('parent',fen,int(flag)) and not any(board(s).generate_castling_moves()),s)
    segment(s,u,d)
    links.add(int(num))
require(links==set(range(1,34)),'links')
branch=set()
for depth,t,s,u,d,mask,core,visits,f,line in rows(p/'branches.tsv','depth bit source uci child mask core visits base line'):
    branch.add(packed(board(s),int(depth),int(t)-1))
require(delta==branch and len(delta)==136,'delta vs C1')
kinds=Counter()
for line in (q/'delta.touch').read_text().splitlines():
    kind,t,s,*rest=line.split('\t')
    if kind=='same':
        require(not rest and packed(board(s),2,int(t)) in delta,s)
    else:
        u,n,d=rest
        require(kind=='child' and packed(board(s),2,int(t)) in delta and packed(board(d),3,int(t)) in delta,d)
        segment(s,u,d)
    kinds[kind]+=1
print('linked',len(links),kinds)
require(kinds=={'same':32,'child':104},kinds)
for filename in ('core.tsv','rest.tsv','seeds.tsv'):
    require(Counter((q/filename).read_text().splitlines())==Counter((q.parent/'repeat/out'/filename).read_text().splitlines()),filename)
print('C6 repeat agrees')
mac=folder(2)/'release/results'
pod=folder(2)/'pod_b_results'
for name in ['counts','boundary_counts','pre_counts','exterior','boundary','plus','pre_roots','pre_plus','pre_minus','minus']:
    require(Counter((mac/(name+'.tsv')).read_text().splitlines())==Counter((pod/(name+'.tsv')).read_text().splitlines()),name)
def profile(p):
    return Counter((size,states,fen) for i,size,states,*_,fen in rows(p/'profile.tsv','i size states Q q gaps total capt solve fill floods filled calls expanded fen'))
require(profile(mac)==profile(pod) and profile(mac).total()==1264,'profile')
for loc in (mac,pod):
    for j,(t,d,line) in enumerate(rows(loc/'games.tsv',3),1):
        b=start(bit(t))
        b.castling_rights=chess.BB_A1
        require(key(play(b,line))==d,d)
    for n,r in enumerate(rows(loc/'first_review.tsv',7),1):
        segment(r[4],r[5],r[6])
    print(loc,'games',j,'first review',n)
print('C2 profile multiset and ledgers agree')
