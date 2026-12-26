"""Use the literal first band of C07 full, keeping all other bands intact."""
from verify_closure_master import (ROOT,HERE,FRAME,N,Counter,reference,unique,frame_rows,
                                   digest,rows,require,partition,edge,play,board,key)


def run():
    ref=reference()
    parts={}
    anchors={}
    identities=set()
    files={}
    owners=[]
    for i in range(7,11):
        directory,=(ROOT/'tracks/closure').glob(f'c{i:02}_*/out')
        suffix='_full' if i==7 else ''
        f=directory/('frames'+suffix+'.tsv')
        s=directory/('seeds'+suffix+'.tsv')
        files[f]=digest(f)
        files[s]=digest(s)
        data=unique(frame_rows(f,ref,closed=i!=7))
        lo=(i-7)*4219
        hi=min(lo+4219,N)
        if i==7:
            require(set(data)==set(ref),'partial C7 full')
            m=directory/'frames_shard1.tsv'
            files[m]=digest(m)
            inverse=unique((v[15],k) for k,v in frame_rows(m,ref))
            require(set(inverse.values())==set(range(4219)),'bad mirror domain')
            o=directory/'open_full.tsv'
            files[o]=digest(o)
            for r in rows(o,5):
                require((int(r[0])>=4219 if r[1]=='0' else int(r[0]) not in inverse),'open in first band')
                edge(*r[2:])
                anchors[tuple(r)]=False
            require(len(anchors)==sum(v[14] for v in data.values())==8 and all(v[14]==0 for k,v in data.items() if k<4219),'C7 full frontier')
        else:
            require(set(data)==set(range(lo,hi)),i)
        parts[i]=[(k,data[k]) for k in range(lo,hi)]
        owners.extend((i,k,data[k]) for k in range(lo,hi))
        counts=Counter()
        for k,flag,src,m,dst,base,path in rows(s,7):
            frame=inverse.get(int(k),-1) if i==7 and flag=='1' else int(k)

            if not lo<=frame<hi:
                continue
            counts[frame]+=1
            ident=(flag,src,m,dst)
            require(ident not in identities,'duplicate selected seed')
            identities.add(ident)
            if any(a[1:]==ident for a in anchors):
                print('direct match in',i,'physical',k,'normalized',next(a[0] for a in anchors if a[1:]==ident))
                require(key(play(board(base),path))==dst,'bad C9 seed suffix')
                anchors[next(a for a in anchors if a[1:]==ident)]=True
        require(counts==Counter({k:v[13] for k,v in parts[i]}),'seed counts')
        print('band',i,lo,hi-1,'exits',sum(v[4]+v[5] for k,v in parts[i]),'seeds',sum(v[13] for k,v in parts[i]))
    print(partition(parts,ref),'distinct selected seeds',len(identities))
    print('C7 full residuals with direct selected segment',sorted(int(r[0]) for r,v in anchors.items() if v))
    print('C7 full residuals lacking direct selected segment',sorted(int(r[0]) for r,v in anchors.items() if not v))
    for p,h in files.items():
        require(digest(p)==h,'concurrent change')
        print(h,p.relative_to(ROOT))
    with (HERE/'literal_partition.tsv').open('w') as f:
        print('owner',*FRAME.split(),sep='\t',file=f)
        for i,k,v in owners:
            print(i,k,*v,sep='\t',file=f)


if __name__=='__main__':
    run()
