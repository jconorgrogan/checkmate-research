#!/usr/bin/env python3
"""
SA-49 Black-Bishop Capture-Victim (`_bL`, `_bD`) + Wide-Open Capture Prefix Builder (`w=3, w=4`):
Fixes two exact boundary classes discovered in A1 (NNNR/NNBR/NBBR/RRRR) and C1 (BBRb/NBRb/NRRb):
  1. Mandatory Black Bishop victim (`...bf3-h1`, `Rg1xh1#`) where Knight/Rook origins are blocked or check WK!
  2. Wide-open (`openS`/`openN`) capture-victim prefixes (`_n, _r, _bL, _bD`) eliminating rank-5 Rook/Queen walls!
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess
import time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task
from build_p0_open_goals import extend_open

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")
W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']
B_ALPH = ['n', 'bL', 'bD', 'r', 'q']


def build_bvictims(w, b_cnt, out_f):
    t0 = time.time()
    tasks = []
    seen = set()
    b_list = [()] if b_cnt == 0 else list(combinations_with_replacement(B_ALPH, b_cnt))
    for wc in combinations_with_replacement(W_ALPH, w):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_list:
            blbl = "".join(bc)
            for bv in ('bL', 'bD'):
                bn = tuple(sorted(bc + (bv,)))
                key = (wc, bn)
                if key in seen: continue
                seen.add(key)
                tasks.append((f"W{w}bv_{wlbl}_{blbl}_{bv}", wc, (), bn, 0))
    with Pool(4) as pool:
        chunks = pool.map(build_task, tasks)
    base_lines = [ln for ch in chunks for ln in ch]

    # Also generate wide-open S/N variants for ALL w-level capture victims (_n, _r, _bL, _bD)!
    open_tasks = []
    for ln in base_lines:
        toks = ln.split()
        open_tasks.append((toks[0], toks[1:], 'S'))
        open_tasks.append((toks[0], toks[1:], 'N'))
    # Plus open S/N for existing _n and _r capture prefixes from prefixes_p0_w{w}.txt!
    for ln in (ROOT / f"prefixes_p0_w{w}.txt").read_text().splitlines():
        toks = ln.split()
        if not toks: continue
        lbl = toks[0]
        if (lbl.endswith("_n") or lbl.endswith("_r")) and "P" not in lbl:
            open_tasks.append((lbl, toks[1:], 'S'))
            open_tasks.append((lbl, toks[1:], 'N'))
    with Pool(4) as pool:
        open_lines = [x for x in pool.map(extend_open, open_tasks) if x]
    all_lines = open_lines + base_lines
    (ROOT / out_f).write_text("\n".join(all_lines) + "\n")
    print(f"[w={w} bv+opencap] {len(base_lines)} base + {len(open_lines)} open = {len(all_lines)} verified lines ({time.time()-t0:.2f}s) -> {out_f}", flush=True)


if __name__ == "__main__":
    build_bvictims(4, 0, "prefixes_p0_w4_bv.txt")
    build_bvictims(3, 1, "prefixes_p0_w3_bv.txt")
