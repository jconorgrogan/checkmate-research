import hashlib
from pathlib import Path
S=Path('input').resolve().parent
paths=[*Path('.').glob('*.py'),*Path('.').glob('*.cpp'),*Path('.').glob('*.hpp'),*Path('.').glob('*.sh'),*S.glob('*.hpp'),*S.glob('*.cpp'),S/'verify.py',S.parents[1]/'t20_cleanroom_qc/clean_chess.hpp',*Path('input').glob('*')]
paths += [S/'out'/x for x in 'summary.tsv open.tsv walks.tsv castle_paths.tsv castle_open.tsv castles.tsv castles_castles.log solve.log'.split()]
paths += [Path('regen/out')/x for x in 'summary.tsv open.tsv mixed.bin solve.log'.split()]

# Pin the exact upstream C1 bundle and the C5 evidence used at the chain boundary.
c1=Path('../c01_kq_qk_exact/out')
paths.append(c1/'SHA256SUMS')
for line in (c1/'SHA256SUMS').read_text().splitlines():
    digest,name=line.split()
    assert Path(name).name==name
    with (c1/name).open('rb') as f: assert hashlib.file_digest(f,'sha256').hexdigest()==digest
    paths.append(c1/name)
c5=Path('../c05_kk_qq_castle_exits')
paths += [c5/x for x in ('post.hpp','replay.py','out/closure.json','out/replay.json','out/certify.log','out/qgames.tsv')]
paths += [Path('../c02_q_pair_exact/release/retro.hpp'),Path('../../../reports/closure/c06_kq_qk_castle_exits.md')]
paths += [p for p in Path('out').iterdir() if p.is_file() and p.name not in ('SHA256SUMS','hashcheck.log') and p.suffix!='.tmp']
paths += [Path('repeat/out')/x for x in ('core.log','core.tsv','rest.tsv','seeds.tsv','sample.tsv')]
for p in sorted(set(paths)):
    with p.open('rb') as f:print(hashlib.file_digest(f,'sha256').hexdigest(),p,sep='  ')
