"""Validate and prepend only the final C15 report. Preserve the original byte stream.

Historical workspace assembly script: references the standalone Turn 3-5 fragment
markdowns (`turn4_section.md`, `turn5_section.md`, `turn5_prior_report.md`) that
were already assembled into `reports/closure/c15_independent_cleanroom_verifier.md`
and omitted from the GitHub checkout as redundant fragments.
"""
from audit_common import *
from turn5_score import score
from turn5_freeze import inventory
r=ROOT/'reports/closure/c15_independent_cleanroom_verifier.md'
section=(HERE/'turn5_section.md').read_bytes()
text=section.decode()
paths=re.findall(r'\]\(([^)]+)\)',text)
for ref in paths:require((r.parent/ref).is_file(),ref)
require(set(re.findall(r'\b[0-9a-f]{64}\b',text))=={digest(p) for p in [r.parent/'c04_k_pair_castle_exits.md',*(folder(4)/f for f in ['reconcile.log','SHA256SUMS','exterior_replay.log'])]},'C4 SHA')
v=score()
require(v==read(HERE/'turn5_score.json'),'score drift')
for k,(n,p,e) in v['clan'].items():
    label=k if k!='-' else '–'
    mask=sum(1<<'KQkq'.index(c) for c in k if c!='-')
    line=f'| {label} | {mask} | {n:,} | {p} | 0 | {e:,} | 0 |'
    require(text.count(line)==1,line)
require(inventory()==read(HERE/'turn5_freeze.json'),'C1-C14 drift')
for file,h in read(HERE/'turn5_prior_lean.json')['inputs'].items():require(digest(LEAN/file)==h,file)
old=r.read_bytes()
if old.startswith(section):old=old[len(section):]
require(old.startswith((HERE/'turn4_section.md').read_bytes()),'Turn 4 altered')
require(all(s in old for s in (b'# C15 independent clean-room verifier',b'Turn 3',b'# Historical Turn 2 findings',b'# Historical Turn 1 foundation audit')),'missing history')
backup=HERE/'turn5_prior_report.md'
if backup.exists():require(backup.read_bytes()==old,'history changed')
else:backup.write_bytes(old)
if r.read_bytes()==old:r.write_bytes(section+old)
require(r.read_bytes()==section+backup.read_bytes(),'publication')
print('verified',len(paths),'links, 9 clan rows, 4 C4 hashes and unchanged release')
print('historical bytes',len(old),digest(backup),'published bytes',r.stat().st_size,digest(r))
