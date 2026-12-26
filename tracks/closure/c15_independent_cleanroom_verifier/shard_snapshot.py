"""Read-only diagnostic, including partial runs. Fails closed on partition defects."""
from verify_closure_master import (Counter, ROOT, N, WHITE, reference, frame_rows,
                                   rows, require, digest, edge, partition, json)
import sys


def snapshot():
    ref=reference()
    shards={}
    seeds={}
    owners=[{},{}]
    paths={}
    for i in range(7,11):
        directory,=(ROOT/'tracks/closure').glob(f'c{i:02}_*/out')
        suffix='_shard1' if i==7 else ''
        f=directory/('frames'+suffix+'.tsv')
        s=directory/('seeds'+suffix+'.tsv')
        for path in (f,s):
            paths[path]=digest(path)
        data=shards[i]=list(frame_rows(f,ref,False))
        expected=Counter()
        for k,v in data:
            j=v[15] if len(v)==16 else k
            for owner,t in zip(owners,(k,j)):
                owner.setdefault(t,[]).append(i)
            expected[k]+=v[13]
        seen=seeds[i]={}
        count=Counter()
        for frame,flag,src,uci,dst,base,path in rows(s,7,empty=True):
            k=int(frame)
            count[k]+=1
            ident=(flag,src,uci,dst)
            require(ident not in seen and flag in ('0','1') and src.split()[1]=='w',ident)
            seen[ident]=k
        require(count==expected,'seed counts')
        print('C',i,'rows',len(data),'range',min(expected),max(expected),'open',sum(v[14] for k,v in data),
              'exits',sum(v[4]+v[5] for k,v in data),'seeds',len(seen))
    mirror={k:v[15] if len(v)==16 else k for k,v in shards[7]}
    outside=[j for j in mirror.values() if j>=4219]
    print('C7 B outside',len(outside),'bands 8/9/10',Counter(8 if j<=8437 else 9 if j<=12656 else 10 for j in outside))
    missing=sorted(set(range(4219))-set(mirror.values()))
    print('C7 B missing',len(missing),'missing exits',sum(ref[j][5] for j in missing),
          'outside exits',sum(ref[j][5] for j in outside))
    for i in range(7,11):
        for j in range(i+1,11):
            common=seeds[i].keys()&seeds[j].keys()
            print('shared seeds',i,j,len(common),Counter(x[0] for x in common))
            if common:
                sample=min(common)
                print('example',seeds[i][sample],seeds[j][sample],sample)
                edge(*sample[1:])
                if i==7:
                    require(all(mirror[seeds[i][x]]==seeds[j][x] and x[0]=='1' for x in common),'unexpected overlap')
    for col,owner in enumerate(owners):
        print('WB'[col], 'missing',N-len(owner),'duplicate',sum(len(x)-1 for x in owner.values()),
              'missing exits',sum(ref[k][4+col] for k in range(N) if k not in owner),
              'excess exits',sum(ref[k][4+col]*(len(x)-1) for k,x in owner.items()))
    n=sum(v[4]+v[5] for data in shards.values() for k,v in data)
    print('observed',n,'twice',2*n,'shortfall',WHITE-n)
    require(all(digest(p)==h for p,h in paths.items()),'live files changed, retry')
    print(json.dumps({str(p.relative_to(ROOT)):h for p,h in paths.items()},indent=2))
    print('id\tWhite-turn owners\tBlack-turn owners\texitW\texitB')
    for k in range(N):
        print(k,*(','.join(map(str,o.get(k,[]))) or '-' for o in owners),*ref[k][4:6],sep='\t')
    print(partition(shards,ref))


if __name__=='__main__':
    try:
        snapshot()
    except Exception as exc:
        print('BLOCKED',exc)
        sys.exit(2)
