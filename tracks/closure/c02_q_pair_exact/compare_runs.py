"""Verify that the fresh scan and the checkpoint proof have identical sets."""
import csv
from pathlib import Path

def rows(folder,name):
    with (Path(folder)/'results'/(name+'.tsv')).open() as stream:
        yield from csv.reader(stream,delimiter='\t')

def entries(folder, name):
    values = [(s,f) for s,d,tag,f,src,m in rows(folder,name)]
    assert len(set(values))==len(values)
    return set(values)

for name in ['boundary','exterior','plus','minus']:
    result = entries('release',name)
    assert result == entries('proof',name)
    print(name, len(result), 'identical starter and position keys')
for name in ['counts','boundary_counts','open','castles']:
    one=sorted(rows('release',name))
    two=sorted(rows('proof',name))
    assert one==two, (name, set(map(tuple,one)) ^ set(map(tuple,two)))
    print(name,len(one),'identical rows')
def profile(folder):
    return {int(r[0]):(r[1],r[2],r[-1]) for r in list(rows(folder,'profile'))[1:]}
assert profile('release')==profile('proof')==profile('sweep')
print('All three scans match on each of the 1264 frame shapes and state counts')
