"""Exercise shard reader on an actual small subset of the local scan."""
from c11_aggregate import *
import tempfile,os
data=slice_data('out/slice.tsv')
with tempfile.TemporaryDirectory(dir='.') as d:
    ids={9543,9544}
    part=[v for v in data if v[0] in ids]
    path=Path(d)
    for i,v in enumerate(part):
        name='_shard'+str(i+1)
        with open(path/f'frames{name}.tsv','w') as o:
            print('id seals boards wtm mirror_btm exitW exitB dpW dpB merge ret split prepay flood seeds open mirror_id'.replace(' ','\t'),file=o)
            print(*v,sep='\t',file=o)
        (path/f'stats{name}.json').write_text(json.dumps(totals([v])))
        for src,stem in [('out/open.tsv','open'),('proofs.tsv','proofs')]:
            with open(path/f'{stem}{name}.tsv','w') as o:
                for line in open(src):
                    if line.startswith(str(v[0])+'\t'):o.write(line)
    cwd=Path.cwd()
    try:
        os.chdir(d)
        paths=list(Path('.').glob('frames*.tsv'))
        ans=collect(paths);print(ans)
        assert ans['replayed_pairs']>0 and not ans['unresolved'] and ans['frames']==2 and ans['U_if_premises_verified'] is None
        for bad in (paths+paths,):
            try:collect(bad)
            except AssertionError:pass
            else:raise AssertionError('duplicate frames accepted')
        Path('proofs_shard1.tsv').write_text('')
        try:collect(paths)
        except (AssertionError,TypeError):pass
        else:raise AssertionError('truncated replay accepted')
    finally:os.chdir(cwd)
