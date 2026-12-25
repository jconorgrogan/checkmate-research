#!/usr/bin/env python3
"""
SA-49 Boundary-Closure Prefix Builder for Pawnless 6-Piece Inventories:
Adds the two rare 7-piece precursor classes discovered by B1a boundary analysis:
  1. Capture-promotion with a Black ROOK victim (`_r` on 1-ply White promotion precursors) —
     needed when all 3 knight origins of the promotion square are occupied (e.g. a7xb8=N#, b7xa8=R#)!
  2. Extra White sacrificial KNIGHT (`+N`) — needed when Black must capture a White piece that was
     blocking a pin while simultaneously checking White's King (e.g. BRnn: ...ng5xh7+ Kf6-f7#)!
"""
import sys
import time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")
W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']
B_ALPH = ['n', 'bL', 'bD', 'r', 'q']


def gen_w2_closure():
    tasks = []
    seen = set()
    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen: return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    b_pairs = list(combinations_with_replacement(B_ALPH, 2))
    # 1. Capture-promotion with Black Rook victim (+r) for all 1-ply w=2 promos!
    for wc1 in W_ALPH:
        for bc in b_pairs:
            blbl = "".join(bc)
            for f in range(8):
                add(f"W2pr_{wc1}P{f}_{blbl}_r", (wc1,), (f,), bc + ('r',), 0)
    # 2. Extra White sacrificial Knight (+N) for all w=2 Rook/Queen signatures!
    for wc in combinations_with_replacement(W_ALPH, 2):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_pairs:
            blbl = "".join(bc)
            add(f"W2wN_{wlbl}N_{blbl}", wc + ('N',), (), bc, 0)
    return tasks


def gen_w3_closure():
    tasks = []
    seen = set()
    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen: return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    b_singles = [(x,) for x in B_ALPH]
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for bc in b_singles:
            blbl = "".join(bc)
            for f in range(8):
                add(f"W3pr_{wlbl}P{f}_{blbl}_r", wc2, (f,), bc + ('r',), 0)
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            add(f"W3wN_{wlbl}N_{blbl}", wc + ('N',), (), bc, 0)
    return tasks


def gen_w4_closure():
    tasks = []
    seen = set()
    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen: return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    for wc3 in combinations_with_replacement(W_ALPH, 3):
        lbl3 = "".join(wc3)
        for f in range(8):
            add(f"W4pr_{lbl3}_P{f}_r", wc3, (f,), ('r',), 0)
    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        add(f"W4wN_{wlbl}N", wc + ('N',), (), (), 0)
    return tasks


def run_build(name, tasks, out_file):
    t0 = time.time()
    with Pool(4) as pool:
        chunks = pool.map(build_task, tasks)
    lines = [ln for ch in chunks for ln in ch]
    ok = sum(1 for ch in chunks if ch)
    (ROOT / out_file).write_text("\n".join(lines) + "\n")
    print(f"[{name}] {ok}/{len(tasks)} -> {len(lines)} verified lines in {time.time() - t0:.2f}s -> {out_file}", flush=True)


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "all"
    if which in ("w2", "all"): run_build("w2 closure", gen_w2_closure(), "prefixes_p0_w2_extra.txt")
    if which in ("w3", "all"): run_build("w3 closure", gen_w3_closure(), "prefixes_p0_w3_extra.txt")
    if which in ("w4", "all"): run_build("w4 closure", gen_w4_closure(), "prefixes_p0_w4_extra.txt")
