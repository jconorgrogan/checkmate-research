#!/usr/bin/env python3
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task
assert __debug__

def main():
    W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']
    tasks, seen = [], set()
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc3 and 'Q' not in wc3: continue
        wlbl = "".join(wc3)
        for f in (2, 5, 0, 1, 6, 7):
            for bv in ('bL', 'bD'):
                k = (tuple(sorted(wc3 + ('N',))), (f,), (bv,))
                if k in seen: continue
                seen.add(k)
                tasks.append((f"W4NPb_{wlbl}NP{f}_{bv}", wc3 + ('N',), (f,), (bv,), 0))
    with Pool(2) as pool:
        ch = pool.map(build_task, tasks)
    lines = [ln for c in ch for ln in c]
    Path("prefixes_p0_w4_8p5.txt").write_text("\n".join(lines) + "\n")
    print(f"[w4 8p5] {len(lines)} verified lines ({len(tasks)} specs)")

if __name__ == "__main__":
    main()
