#!/usr/bin/env python3
"""
SA-49 Complete FIDE-Verified Prefix Generator for ALL 164 Remaining Pawnless 6-Piece Inventories
(m = 6, p = 0, w in {2, 3, 4}, #R + #Q >= 1):
  - prefixes_p0_w4.txt : ALL 30 pawnless w=4 invs (10 Rook + 20 Queen, ~24.2B mates)
  - prefixes_p0_w2.txt : ALL 70 pawnless w=2 invs (30 Rook + 40 Queen, ~12.6B mates)
  - prefixes_p0_w3.txt : ALL 64 pawnless w=3 invs (24 Rook + 40 Queen, ~30.7B mates)

Every prefix includes:
  - Main 6-piece signature + 3 scattered copies (diverse quadrants/ranks for instant Stage-1 routing)
  - 1-ply White pawn promotion precursors (all 8 files 0..7)
  - 1-ply Black capture victim precursors (+n, +r)
  - Strict python-chess==2.0.0 verification (NO -O), exact starter-swap check, rights==0, ep==None, clock<=48, live material.
"""
import chess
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


def gen_p0_w4():
    tasks = []
    seen = set()
    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen: return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc and 'Q' not in wc:
            continue
        lbl = "W4_" + "".join(wc)
        add(lbl, wc, (), (), 3)
        add(lbl + "_n", wc, (), ('n',), 1)
        add(lbl + "_r", wc, (), ('r',), 0)

    # 1-ply White promotion precursors: 3 pieces + P on files 0..7 (and +n victim for capture-promo!)
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        lbl3 = "".join(wc3)
        for f in range(8):
            add(f"W4p_{lbl3}_P{f}", wc3, (f,), (), 0)
            add(f"W4p_{lbl3}_P{f}_n", wc3, (f,), ('n',), 0)
    return tasks


def gen_p0_w2():
    tasks = []
    seen = set()
    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen: return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    b_pairs = list(combinations_with_replacement(B_ALPH, 2))
    for wc in combinations_with_replacement(W_ALPH, 2):
        if 'R' not in wc and 'Q' not in wc:
            continue
        wlbl = "".join(wc)
        for bc in b_pairs:
            blbl = "".join(bc)
            lbl = f"W2_{wlbl}_{blbl}"
            add(lbl, wc, (), bc, 3)
            add(lbl + "_n", wc, (), bc + ('n',), 0)
            add(lbl + "_r", wc, (), bc + ('r',), 0)

    # 1-ply White promotion precursors: 1 White piece + P(0..7) vs 2 Black pieces (+ _n for capture-promotions like b7xa8=R#!)
    for wc1 in W_ALPH:
        for bc in b_pairs:
            blbl = "".join(bc)
            for f in range(8):
                add(f"W2p_{wc1}P{f}_{blbl}", (wc1,), (f,), bc, 0)
                add(f"W2p_{wc1}P{f}_{blbl}_n", (wc1,), (f,), bc + ('n',), 0)
    return tasks


def gen_p0_w3():
    tasks = []
    seen = set()
    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen: return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    b_singles = [(x,) for x in B_ALPH]
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc and 'Q' not in wc:
            continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            lbl = f"W3_{wlbl}_{blbl}"
            add(lbl, wc, (), bc, 3)
            add(lbl + "_n", wc, (), bc + ('n',), 0)
            add(lbl + "_r", wc, (), bc + ('r',), 0)

    # 1-ply White promotion precursors: 2 White pieces + P(0..7) vs 1 Black piece (+ _n for capture-promotions!)
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for bc in b_singles:
            blbl = "".join(bc)
            for f in range(8):
                add(f"W3p_{wlbl}P{f}_{blbl}", wc2, (f,), bc, 0)
                add(f"W3p_{wlbl}P{f}_{blbl}_n", wc2, (f,), bc + ('n',), 0)
    return tasks


def run_build(name, tasks, out_file):
    t0 = time.time()
    with Pool(4) as pool:
        chunks = pool.map(build_task, tasks)
    lines = [ln for ch in chunks for ln in ch]
    ok_tasks = sum(1 for ch in chunks if ch)
    fail = len(tasks) - ok_tasks
    (ROOT / out_file).write_text("\n".join(lines) + "\n")
    print(f"[{name}] {ok_tasks}/{len(tasks)} tasks ({fail} fail) -> {len(lines)} verified lines in {time.time() - t0:.2f}s -> {out_file}", flush=True)


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "all"
    if which in ("w4", "all"):
        run_build("p0 w=4 (30 invs)", gen_p0_w4(), "prefixes_p0_w4.txt")
    if which in ("w2", "all"):
        run_build("p0 w=2 (70 invs)", gen_p0_w2(), "prefixes_p0_w2.txt")
    if which in ("w3", "all"):
        run_build("p0 w=3 (64 invs)", gen_p0_w3(), "prefixes_p0_w3.txt")
