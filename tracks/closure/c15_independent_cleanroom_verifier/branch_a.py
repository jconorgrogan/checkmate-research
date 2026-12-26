"""Turn 2 physical frame checks and Turn 3 C7/C11 reconciliation."""
from audit_common import *
r=out(7)
p=folder(11)/'turn2'
q=p/'census'
ref=reference()
a=unique(frame_rows(r/'frames_full.tsv',ref,False))
b=unique(frame_rows(q/'frames.tsv',ref,False))
old=unique(frame_rows(r/'frames_shard1.tsv',ref))
owner=unique((int(i),list(map(int,v))) for i,*v in rows(p/'ownership.tsv','id shard mirror black_id_used black_multiplicity wtm btm_used btm_true delta_reached delta_exits delta_dp delta_merge delta_ret full_open'))
m={i:v[1] for i,v in owner.items()}
require(m.keys()==ref.keys() and all(m[j]==i for i,j in m.items()),'mirror')
closed=unique((int(i),list(map(int,v))) for i,*v in rows(p/'closed_frames.tsv','id seals boards wtm btm exitW exitB dpW dpB merge ret split prepay propagated local_seeds C11_repairs remaining checking_exits mate_edges'))
cells=unique(((int(i),int(t)),list(map(int,v))) for i,t,*v in rows(q/'physical.tsv','id st reached checked exits checking_exits paired_mate_edges dp merge ret split prepay flood seeds open'))
require(len(cells)==2*N and a.keys()==b.keys()==closed.keys()==ref.keys(),'coverage')
deltas=Counter()
for i,v in a.items():
    u=b[i];c=closed[i]
    x,y=cells[i,0],cells[m[i],1]
    require(v[:12]==u[:12] and v[14]==u[14] and u==c[:15] and c[15]==0,(i,v,u,c))
    require([x[0],y[0],x[2],y[2],x[5],y[5]]==u[2:8] and [sum(pair) for pair in zip(x[6:],y[6:])]==u[8:] and c[-2:]==[x[3]+y[3],x[4]+y[4]],(i,x,y,u))
    deltas[u[13]-v[13]]+=1
print('attribution deltas',deltas)
stats=read(r/'stats_full.json')
verified=read(r/'verified_full.json')
require(all(verified[k]==v for k,v in stats.items()) and verified['closed']==False,'verified')
def sums(d):
    s,b,w,k,a,c,x,y,g,h,t,u,f,z,o=[sum(v[j] for v in d.values()) for j in range(15)]
    return dict(frames=len(d),boards=b,reached=w+k,exits=a+c,both=2*(a+c),dp=x+y,merge=g,returns=h,seeds=z,open=o,cover_hits=f,split=t,prepay=u)
parts={};covered=set();returns=Counter()
for j in range(7,11):
    loc=folder(j)/('physical' if j==7 else 'out')
    suff='_shard1' if j==7 else ''
    table=unique(frame_rows(loc/('frames'+suff+'.tsv'),ref))
    require(set(table)==set(range((j-7)*4219,min(N,(j-6)*4219))),j)
    parts[j]=list(table.items())
    print(j,sums(table))
    for file in (('stats_shard1','verified_shard1') if j==7 else ('status','verified')):
        obj=read(loc/(file+'.json'))
        if j==10 and file=='verified':obj=obj['shard']
        require(all(obj[k]==v for k,v in sums(table).items() if k in 'frames reached exits both dp returns seeds open'.split()),j)
    require((loc/f'open_shard{j-6}.tsv').stat().st_size==0,j)
    counts=Counter()
    for i,t,s,u,d,f,line in rows(loc/('seeds'+suff+'.tsv'),7):
        ident=t,s,u,d
        require(ident not in covered,'repeated seed')
        covered.add(ident)
        counts[int(i)]+=1
    require(counts==Counter({i:v[13] for i,v in table.items()}),j)
    if j!=10:returns.update(map(tuple,rows(loc/('returns'+suff+'.tsv'),4)))
    else:returns.update(tuple(v[1:5]) for v in rows(loc/'returns.tsv',10) if int(v[0])>=12657)
print(partition(parts,ref))
require(returns==Counter(map(tuple,rows(r/'returns_full.tsv',4))),'return set')
physical=dict(pair for vals in parts.values() for pair in vals)
naive={**physical,**old}
vlog=read(p/'verified_ledger.json')
join=read(folder(7)/'audit/c11_join.json')
recon=read(folder(7)/'unified/reconciled.json')
for actual,summary in [(a,vlog['full']),(b,vlog['rescan']),(naive,vlog['shard_sum']),(physical,join),(a,recon),(a,stats)]:
    vals=sums(actual)
    require(all(summary[k]==vals[k] for k in vals.keys()&summary.keys()),(summary,vals))
require(join['complete_ledger'] and join['open']==join['unresolved']==recon['remaining']==0 and recon['witnesses']==8,'reconciliation')
print('physical',sums(physical),'unified',sums(a))
mult=Counter(v[15] if len(v)==16 else i for i,v in naive.items())
for i,v in naive.items():
    j=v[15] if i in old else i
    require(owner[i]==[1+i//4219,m[i],j,mult[i],v[2],v[3],a[i][3],*[v[k]-a[i][k] for k in (3,5,7,8,9)],a[i][14]],(i,owner[i],v))
cross=unique((int(i),list(map(int,x))) for i,*x in rows(p/'crossings.tsv','omitted_B duplicated_B omitted_reach duplicated_reach delta_reach delta_exits delta_dp'))
lost={i for i in a if mult[i]==0}
dup={i for i in a if mult[i]==2}
require(lost==cross.keys() and dup=={m[i] for i in lost} and len(lost)==len(dup)==3161,'crossings')
for name,ids in [('missing_B',lost),('duplicated_B',dup)]:
    require(vlog[name]==[len(ids),{field:sum(a[i][k] for i in ids) for field,k in [('reached',3),('exits',5),('dp',7)]}],name)
for i,x in cross.items():
    j=m[i]
    require(x==[j,a[i][3],a[j][3],*[a[j][k]-a[i][k] for k in (3,5,7)]],i)
print('omitted & duplicated',len(lost),Counter(1+i//4219 for i in dup),[sum(a[i][k] for i in g) for g in [lost,dup] for k in (3,5)])
counts=Counter();naive_count=Counter();edges=set()
for i,t,s,u,d,f,line in rows(r/'seeds_full.tsv',7):
    i=int(i)
    counts[i if bit(t) else m[i]]+=1
    naive_count[i]+=1
    edges.add((t,s,u,d))
require(counts==Counter({i:v[13] for i,v in a.items()}) and len(edges)==468453,'seed assignment')
print('shared seeds',len(covered&edges),'literal mismatches',sum(naive_count[i]!=counts[i] for i in a))
for f,n in [('open',5),('returns',4)]:
    require(Counter(map(tuple,rows(q/(f+'.tsv'),n)))==Counter(map(tuple,rows(r/(f+'_full.tsv'),n))),f)
require(set((p/'eden.txt').read_text().splitlines())==set((A3/'logs/eden.txt').read_text().splitlines()),'eden')
counts=Counter((int(i),int(t)) for i,t,*rest in rows(q/'seeds.tsv',7))
require(counts==Counter({k:v[-2] for k,v in cells.items()}),'seeds')
expected={k for k,v in cells.items() if v[4]}
tally=Counter();seen=set()
for i,t,s,u,d in rows(q/'mateExamples.tsv',5):
    expected.remove((int(i),int(t)));seen.add(i)
    z=replay(board(s),u)
    require(z.is_checkmate() and key(z)==key(z,'legal')==d,d)
    tally[u[-2:]]+=1
require(not expected and len(seen)==8250,expected)
result=read(p/'result.json')
agg=[sum(t) for t in zip(*closed.values())]
checked=sum(v[1] for v in cells.values())
require(checked==vlog['single_check']==215664500 and agg[-2:]==[790590275,26467750],agg)
summary=dict(frames=len(closed),U=sum(agg[2:4]),closed_exits=sum(agg[4:6]),both=2*sum(agg[4:6]),checking_exits=agg[-2],paired_mate_edges=agg[-1],mate_samples=tally.total(),mate_sample_targets=tally,verified_local_seeds=agg[13],repairs=agg[14],remaining=agg[15])
require(all(result[k]==v for k,v in summary.items()),summary)
print(checked,summary)

