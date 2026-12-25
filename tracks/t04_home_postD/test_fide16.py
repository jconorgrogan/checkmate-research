"""Finish the last 16 reachable d==g3 direct targets at Depth-0 FIDE clock==0!"""
import subprocess
from pathlib import Path
from collections import Counter
import chess as c
import solve_direct13_v3 as v3

assert __debug__
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

# Increase expansion budget + add weight=1 fallback on astar_nxp_fide4.cpp
src = (WORK / 'astar_nxp_fide4.cpp').read_text()
old_call = '''            auto [ok, seq] = solve_one(probs[i], wt, 3, 40000);
            if (!ok) tie(ok, seq) = solve_one(probs[i], wt, 2, 250000);'''
new_call = '''            auto [ok, seq] = solve_one(probs[i], wt, 3, 60000);
            if (!ok) tie(ok, seq) = solve_one(probs[i], wt, 2, 500000);
            if (!ok) tie(ok, seq) = solve_one(probs[i], wt, 1, 1500000);'''
assert old_call in src
(WORK / 'astar_nxp_fide4.cpp').write_text(src.replace(old_call, new_call))
subprocess.run([
    'g++', '-std=c++20', '-O3', '-I/Users/computer/checkmate-work/include',
    '-Xpreprocessor', '-fopenmp', '-I/opt/homebrew/opt/libomp/include',
    '-L/opt/homebrew/opt/libomp/lib', '-lomp',
    str(WORK / 'astar_nxp_fide4.cpp'), '-o', str(WORK / 'astar_nxp_fide4')
], check=True)

# Only feed the 16 reachable misses from direct_fide70.cert!
in70 = (WORK / 'direct_fide70.in').read_text().splitlines()
ct70 = (WORK / 'direct_fide70.cert').read_text().splitlines()
per_id = {}
for line in ct70:
    p = line.split(); per_id.setdefault(int(p[0]), {})[int(p[1])] = (p[2] == 'OK')

# Filter to only those with sl_act == 2 (all 55 d==g3, where 16 missed!)
in16 = []
nid_map = []
for nid, d in sorted(per_id.items()):
    if d.get(0) and d.get(1): continue
    ip = in70[nid].split()
    if int(ip[16]) != 2: continue # skip the 15 unreachable d==f3
    new_id = len(in16)
    nid_map.append(nid)
    ip[0] = str(new_id)
    in16.append(' '.join(ip))

print(f"Running boosted astar_nxp_fide4 on {len(in16)} remaining reachable d==g3 targets...")
(WORK / 'direct_fide16.in').write_text('\n'.join(in16) + '\n')
with open(WORK / 'direct_fide16.in') as fin, open(WORK / 'direct_fide16.cert', 'w') as fout:
    proc = subprocess.run([str(WORK / 'astar_nxp_fide4')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
print(proc.stderr.strip())
