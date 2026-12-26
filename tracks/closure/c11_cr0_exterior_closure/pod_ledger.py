"""Rebuild Pod B frame ownership. All inputs read-only."""
import difflib,itertools,json,sys
from c11_aggregate import Path,ref,mirror,rows,check_frame,totals,collect,Counter,frame,C
D=Path('turn2')
P=[Path('pod_b_shards')/f'c{j:02}'/'out' for j in range(7,11)]
def sources():
    files=[{p.name:p.read_text().splitlines(True) for p in (x.parent/'src').iterdir() if p.suffix in ('.hpp','.cpp')} for x in P]
    with open(D/'diffs.patch','w') as o, open(D/'diffs.tsv','w') as tab:
        print('left right file additions deletions'.replace(' ','\t'),file=tab)
        for i,j in itertools.combinations(range(4),2):
            for f in sorted(files[i].keys()|files[j].keys()):
                a,b=files[i].get(f,[]),files[j].get(f,[])
                diff=list(difflib.unified_diff(a,b,f'c{i+7}/{f}',f'c{j+7}/{f}'))
                o.writelines(diff)
                print(i+7,j+7,f,sum(s.startswith('+') for s in diff[2:]),sum(s.startswith('-') for s in diff[2:]),sep='\t',file=tab)
def load(p,lo=0,hi=16874):
    f=rows(p);header=next(f);r={}
    for row in f:
        assert len(row)==len(header)
        x=list(map(int,row))
        assert x[0] not in r and min(x)>=0
        r[x[0]]=x
    assert set(r)==set(range(lo,hi+1))
    return r
def stats(p,rr):
    t=json.loads(p.read_text());a=totals(list(rr.values()))
    for k in ('reached','frames','seeds','exits','returns','dp','open'):assert a[k]==t[k],(p,k)
    assert a['exits']*2==t['both']
    assert min(rr)==t.get('lo',t.get('frame_start')) and max(rr)==t.get('hi',t.get('frame_end'))
    for k in t.keys() & a.keys():assert a[k]==t[k]
    if 'propagated' in t:assert t['propagated']==a['cover_hits']
    return a
def main(local):
    sources()
    full=load(P[0]/'frames_full.tsv')
    for i,v in full.items():
        assert len(v)==16 and v[:11]==ref[i][:11]
        check_frame(v)
    base=stats(P[0]/'stats_full.json',full)
    assert collect([P[0]/'frames_full.tsv'])['unresolved']==0
    b=load(P[3]/'boundary_frames.tsv');r=load(P[3]/'return_frames.tsv')
    for i,v in full.items():
        assert b[i][1:5]==v[7:11] and b[i][-1]==0 and sum(b[i][3:5])==sum(b[i][5:])
        assert r[i]==[i,0,0,0,v[10],0,v[10],0,0,0]
    for name,table in [('boundary',b),('returns',r)]:
        t=json.loads((P[3]/(name+'.json')).read_text())
        s=list(map(sum,zip(*table.values())))
        for k,n in zip(('dpW','dpB','merge','returns','fast','cycles','delay','Aplus','leaks'),s[1:]):
            if k in t:assert t[k]==n
        if name=='boundary':assert s[1]+s[2]==t['dp'] and not t['effective_ep']
    opens=Counter()
    for i,t,h,m,x in rows(P[0]/'open_full.tsv'):
        assert frame(C.Board(h))==int(i)
        j=mirror[int(i)] if int(t) else int(i)
        opens[j]+=1
    assert opens==Counter({i:v[15] for i,v in full.items()})
    allrows={};result=[];seen=Counter();ownership={}
    referenceorder=[int(row[0]) for row in list(rows('turn2/reference.tsv'))[1:]]
    cuts=[0,4219,8438,12657,16875]
    for k,p in enumerate(P):
        lo,hi=cuts[k],cuts[k+1]-1
        rr=load(p/('frames.tsv' if k else 'frames_shard1.tsv'),lo,hi)
        if k in (1,2):assert list(rr)==[i for i in referenceorder if lo<=i<=hi]
        assert (p/f'open_shard{k+1}.tsv').stat().st_size==0
        a=stats(p/('status.json' if k else 'stats_shard1.json'),rr)
        phys=totals([full[i] for i in rr])
        result.append(dict(shard=k+1,first_in_file=next(iter(rr)),lo=lo,hi=hi,observed=a,physical_C7_full=phys))
        assert not (allrows.keys() & rr.keys())
        for i,v in rr.items():
            check_frame(v)
            j=mirror[i] if not k else i
            assert v[3:9:2]==full[i][3:9:2] and v[4:9:2]==full[j][4:9:2]
            if k:assert v[:11]==full[i][:11]
            assert v[15]==0
            seen[j]+=1
            ownership[i]=j
        allrows.update(rr)
    assert set(full)==set(allrows)
    missing={i for i in full if not seen[i]};extra={i for i in full if seen[i]==2}
    assert missing=={mirror[i] for i in extra}
    raw=totals(list(allrows.values()))
    def summed(s):return {k:sum(full[i][j] for i in s) for k,j in [('reached',4),('exits',6),('dp',8)]}
    for k in summed(extra):assert raw[k]-base[k]==summed(extra)[k]-summed(missing)[k]
    with open(D/'ownership.tsv','w') as o,open(D/'crossings.tsv','w') as c:
        print('id shard mirror black_id_used black_multiplicity wtm btm_used btm_true delta_reached delta_exits delta_dp delta_merge delta_ret full_open'.replace(' ','\t'),file=o)
        print('omitted_B duplicated_B omitted_reach duplicated_reach delta_reach delta_exits delta_dp'.replace(' ','\t'),file=c)
        for i,v in full.items():
            a=allrows[i];d=[a[k]-v[k] for k in [4,6,8,9,10]]
            print(i,1+sum(i>=x for x in cuts[1:]),mirror[i],ownership[i],seen[i],v[3],a[4],v[4],*d,v[15],sep='\t',file=o)
            if i in missing:print(i,mirror[i],v[4],a[4],*d[:3],sep='\t',file=c)
    out=dict(full=base,shard_sum=raw,shards=result,missing_B=[len(missing),summed(missing)],duplicated_B=[len(extra),summed(extra)],
             differences={k:raw[k]-base[k] for k in raw},physical_opens=sorted(opens),
             changed_reached_rows=sum(full[i][4]!=allrows[i][4] for i in full))
    if local:
        c=D/'census'
        measured=load(c/'frames.tsv')
        a=stats(c/'stats.json',measured)
        for i,v in measured.items():
            check_frame(v);assert v[:13]==full[i][:13]
        changes=[i for i in full if measured[i]!=full[i]]
        with open(D/'attribution.tsv','w') as o:
            print('frame pod_hits pod_seeds local_hits local_seeds'.replace(' ','\t'),file=o)
            for i in changes:
                assert measured[i][15]==full[i][15] and sum(measured[i][13:15])==sum(full[i][13:15])
                print(i,*full[i][13:15],*measured[i][13:15],sep='\t',file=o)
        out['changed_seed_attribution_frames']=len(changes)
        q={(v[0],v[1]):v for v in (list(map(int,t)) for t in list(rows(c/'physical.tsv'))[1:])}
        assert len(q)==33750
        for i in full:
            w=q[i,0];u=q[mirror[i],1];z=q[i,1] if i<4219 else u
            for source,black in [(full[i],u),(allrows[i],z)]:
                assert source[3:13]==[w[2],black[2],w[4],black[4],w[7],black[7]]+[w[j]+black[j] for j in range(8,12)],i
            assert measured[i][13:16]==[w[j]+u[j] for j in range(12,15)]
        assert Counter(rows_as_tuples(c/'open.tsv'))==Counter(rows_as_tuples(P[0]/'open_full.tsv'))
        assert Counter(rows_as_tuples(c/'returns.tsv'))==Counter(rows_as_tuples(P[0]/'returns_full.tsv'))
        assert sum(1 for _ in rows(c/'seeds.tsv'))==a['seeds']
        out['rescan']=a
        out['single_check']=sum(v[3] for v in q.values())
        out['checking_exits']=sum(v[5] for v in q.values())
        out['mate_edges']=sum(v[6] for v in q.values())
        assert out['single_check']==215664500
        assert sorted(Path('turn2/goe_cleanroom.txt').read_text().splitlines())==sorted(Path('turn2/eden.txt').read_text().splitlines())
    print(json.dumps(out,indent=2))
def rows_as_tuples(p):
    return map(tuple,rows(p))
if __name__=='__main__':main('--local' in sys.argv)
