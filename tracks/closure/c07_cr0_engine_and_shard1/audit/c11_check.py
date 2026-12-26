"""Exercise C11's parser on literal frames. Only local adapter files are written."""
from pathlib import Path
import json,sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path('../c11_cr0_exterior_closure').resolve()))
from c11_aggregate import collect
paths=[Path('physical/frames_shard1.tsv')]
for i,name in enumerate(('c08_cr0_shard2','c09_cr0_shard3','c10_cr0_shard4_and_returns'),2):
    src=Path('..')/name/'out'
    dest=Path('audit/ingest')
    dest.mkdir(exist_ok=True)
    data=(src/'frames.tsv').read_text().splitlines(keepends=True)
    p=dest/f'frames_shard{i}.tsv'
    p.write_text(data[0]+''.join(sorted(data[1:],key=lambda x:int(x.split()[0]))))
    for a,b in [(src/'status.json',dest/f'stats_shard{i}.json'),(src/f'open_shard{i}.tsv',dest/f'open_shard{i}.tsv')]:
        if not b.is_symlink():b.symlink_to(a.resolve())
        assert b.resolve()==a.resolve()
    paths.append(p)
s=collect(paths)
assert s['complete_ledger'] and not s['open'] and s['exits']==28061184465
print(json.dumps(s,indent=2))
