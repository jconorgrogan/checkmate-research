"""Read-only occurrence check for the corrected Shard 1 and adjacent ledgers."""
from pathlib import Path
from collections import Counter
import json,hashlib
assert __debug__
ref={int(s.split()[0]):s.split()[:11] for s in Path('reference.tsv').read_text().splitlines()[1:]}
owners=set()
edges=set()
data=[]
for i,path in enumerate([Path('physical'),Path('../c08_cr0_shard2/out'),Path('../c09_cr0_shard3/out'),Path('../c10_cr0_shard4_and_returns/out')],1):
    suffix='_shard1' if i==1 else ''
    fr=path/f'frames{suffix}.tsv'
    sd=path/f'seeds{suffix}.tsv'
    op=path/f'open_shard{i}.tsv'
    assert op.read_bytes()==b''
    expected={}
    for line in fr.read_text().splitlines()[1:]:
        row=line.split()
        idx=int(row[0])
        assert len(row)==16 and idx not in owners and ref[idx]==row[:11]
        assert row[-1]=='0' and sum(map(int,row[5:7]))==sum(map(int,row[11:]))
        expected[idx]=int(row[14])
        owners.add(idx)
        data.append(tuple(map(int,row)))
    assert set(expected)==set(range((i-1)*4219,min(4219*i,16875)))
    observed=Counter()
    with sd.open('rb') as f:
        for line in f:
            idx,st,src,m,dst,base,seq=line.rstrip(b'\n').split(b'\t')
            key=(st,src,m,dst)
            assert st in (b'0',b'1') and key not in edges and src.endswith(b' w - -')
            edges.add(key)
            observed[int(idx)]+=1
    assert observed==Counter(expected)
    print(i,len(expected),sum(expected.values()),'frame and seed sha256',*[hashlib.sha256(p.read_bytes()).hexdigest() for p in (fr,sd)])
assert owners==set(range(16875))
s=list(map(sum,zip(*data)))
print('PASS literal IDs both turns exactly once, unique seed edges',len(edges),'shared 0')
print(dict(boards=s[2],reached=sum(s[3:5]),exits=sum(s[5:7]),both=2*sum(s[5:7]),dp=sum(s[7:9]),merge=s[9],returns=s[10],split=s[11],prepay=s[12],cover_hits=s[13],seeds=s[14],open=s[15]))
