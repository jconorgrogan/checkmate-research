#!/usr/bin/env python3
"""
SA-49 Final 8-Piece Closure Prefix Builder (`prefixes_p0_w3_8p3.txt`, `prefixes_p0_w4_8p3.txt`):
Covers the exact rare topologies that appeared in A1 (25), C1 (308), and C2_NBQ (2):
  1. `W3nn` / `W4nn`: Double Black capture victims (`+n +n`, 0 White sacs) — e.g. 7k/7R/4KRRR -> Rg7xn, Rh7xn#
  2. `W3Pnn` / `W4Pnn`: White pawn on file f + TWO Black capture victims (`P_f + n + n`)
     — e.g. Qk6/b1N5/1BK5 -> 1. a6xb7+ Kc8-b8 2. b7xa8=Q# (also NBRb, NRRb, NRRq!)
  3. `W3PP` / `W3PPn`: Double White pawn promotion for w=3 (`P_a+P_b`, `P_g+P_h`, optional `+n`)
     — e.g. RRRb/RRRq/RRRn double corner rook promotion!
  4. `W4nn_r` / `W3Pnr`: `+n +r` fallback when `n` is blocked/checks WK.
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")
W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']
B_ALPH = ['n', 'bL', 'bD', 'r', 'q']


def main():
    t0 = time.time()
    # 1. w=3 extra 8-piece closure
    t_w3 = []
    seen3 = set()
    def add3(lbl, wp, wpf, bn):
        k = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if k in seen3: return
        seen3.add(k)
        t_w3.append((lbl, wp, wpf, bn, 0))

    b_singles = [(x,) for x in B_ALPH]
    # (a) W3 + nn (double Black capture victim, 8p)
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            add3(f"W3nn_{wlbl}_{blbl}nn", wc, (), bc + ('n', 'n'))
    # (b) W3P_f + nn (White pawn on file f + 2 Black knights, 8p)
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for bc in b_singles:
            blbl = "".join(bc)
            for f in range(8):
                add3(f"W3Pnn_{wlbl}P{f}_{blbl}nn", wc2, (f,), bc + ('n', 'n'))
    # (c) W3PP + optional n (double White pawn promotion on a+b, g+h, b+c, f+g)
    for wc1 in W_ALPH:
        for bc in b_singles:
            blbl = "".join(bc)
            for pf in ((0, 1), (6, 7), (1, 2), (5, 6)):
                add3(f"W3PP_{wc1}P{pf[0]}P{pf[1]}_{blbl}", (wc1,), pf, bc)
                add3(f"W3PPn_{wc1}P{pf[0]}P{pf[1]}_{blbl}n", (wc1,), pf, bc + ('n',))

    with Pool(4) as pool:
        ch3 = pool.map(build_task, t_w3)
    lines3 = [ln for ch in ch3 for ln in ch]
    (ROOT / "prefixes_p0_w3_8p3.txt").write_text("\n".join(lines3) + "\n")
    print(f"[w3 8p3] {len(lines3)} verified lines ({len(t_w3)} specs) in {time.time()-t0:.2f}s -> prefixes_p0_w3_8p3.txt", flush=True)

    # 2. w=4 extra 8-piece closure
    t1 = time.time()
    t_w4 = []
    seen4 = set()
    def add4(lbl, wp, wpf, bn):
        k = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if k in seen4: return
        seen4.add(k)
        t_w4.append((lbl, wp, wpf, bn, 0))

    # (a) W4 + nn (and +nr)
    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        add4(f"W4nn_{wlbl}_nn", wc, (), ('n', 'n'))
        add4(f"W4nr_{wlbl}_nr", wc, (), ('n', 'r'))
    # (b) W4P_f + nn (f in 0..7)
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        wlbl = "".join(wc3)
        for f in range(8):
            add4(f"W4Pnn_{wlbl}P{f}_nn", wc3, (f,), ('n', 'n'))
    # (c) W4 + N + nn (9p triple? skip — stick to 8p!)
    # Also W4PP + nn? Wait: 2W + 2P + nn + K + k = 8p!
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for pf in ((0, 1), (6, 7), (1, 2), (5, 6)):
            add4(f"W4PPnn_{wlbl}P{pf[0]}P{pf[1]}_nn", wc2, pf, ('n', 'n'))

    with Pool(4) as pool:
        ch4 = pool.map(build_task, t_w4)
    lines4 = [ln for ch in ch4 for ln in ch]
    (ROOT / "prefixes_p0_w4_8p3.txt").write_text("\n".join(lines4) + "\n")
    print(f"[w4 8p3] {len(lines4)} verified lines ({len(t_w4)} specs) in {time.time()-t1:.2f}s -> prefixes_p0_w4_8p3.txt", flush=True)


if __name__ == "__main__":
    main()
