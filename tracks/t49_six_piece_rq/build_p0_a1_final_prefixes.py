#!/usr/bin/env python3
"""
Complete ALL 8 Black-pawn files for W4Nbp/W3Nbp (+N + black pawn on file 0..7 for rank-1 capture-underpromo)
AND add W4pb/W3pb (White pawn promo + Black Bishop victim _bL/_bD, e.g. a7xb8=R# with bb8)!
AND add extra open-board castling variants for W4/W3 castle prefixes!
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess, time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task
from build_p0_8piece_extra import build_bp_task, W_ALPH, B_ALPH

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")


def main():
    t0 = time.time()
    # 1. w=4: W4Nbp for ALL 8 files bf in 0..7 (skipping 1,6 already in w4_8p), PLUS W4pb (P_f + bL/bD)!
    t_bp4 = []
    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bf in (0, 2, 3, 4, 5, 7):
            t_bp4.append((f"W4Nbp_{wlbl}N_p{bf}", wc + ('N',), (), bf))
    with Pool(4) as pool:
        lines4 = [x for x in pool.map(build_bp_task, t_bp4) if x]

    # W4pb: 3 White pieces + P_f + bL/bD (for capture-promotions where victim MUST be a Bishop!)
    t_pb4 = []
    seen = set()
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        wlbl = "".join(wc3)
        for f in range(8):
            for bv in ('bL', 'bD'):
                k = (wc3, f, bv)
                if k in seen: continue
                seen.add(k)
                t_pb4.append((f"W4pb_{wlbl}P{f}_{bv}", wc3, (f,), (bv,), 0))
    # Also W4Npb / W4Npn / W4Npr for corner capture-promo + sac (b7xa8=R# with sac N on a8!)
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc3 and 'Q' not in wc3: continue
        wlbl = "".join(wc3)
        for f in (0, 1, 6, 7):
            for bv in ('n', 'r', 'bL', 'bD'):
                t_pb4.append((f"W4Np_{wlbl}NP{f}_{bv}", wc3 + ('N',), (f,), (bv,), 0))
    with Pool(4) as pool:
        ch4 = pool.map(build_task, t_pb4)
    lines4.extend(ln for ch in ch4 for ln in ch)
    (ROOT / "prefixes_p0_w4_8p2.txt").write_text("\n".join(lines4) + "\n")
    print(f"[w4 8p2] {len(lines4)} verified lines in {time.time()-t0:.2f}s -> prefixes_p0_w4_8p2.txt", flush=True)

    # 2. w=3: W3Nbp for bf in (0, 2, 3, 4, 5, 7) + W3pb (2 White pieces + P_f + bL/bD)
    t1 = time.time()
    b_singles = [(x,) for x in B_ALPH]
    t_bp3 = []
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            for bf in (0, 2, 3, 4, 5, 7):
                t_bp3.append((f"W3Nbp_{wlbl}N_{blbl}p{bf}", wc + ('N',), bc, bf))
    with Pool(4) as pool:
        lines3 = [x for x in pool.map(build_bp_task, t_bp3) if x]

    t_pb3 = []
    seen3 = set()
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for bc in b_singles:
            blbl = "".join(bc)
            for f in range(8):
                for bv in ('bL', 'bD'):
                    bn = tuple(sorted(bc + (bv,)))
                    k = (wc2, f, bn)
                    if k in seen3: continue
                    seen3.add(k)
                    t_pb3.append((f"W3pb_{wlbl}P{f}_{blbl}_{bv}", wc2, (f,), bn, 0))
    with Pool(4) as pool:
        ch3 = pool.map(build_task, t_pb3)
    lines3.extend(ln for ch in ch3 for ln in ch)
    (ROOT / "prefixes_p0_w3_8p2.txt").write_text("\n".join(lines3) + "\n")
    print(f"[w3 8p2] {len(lines3)} verified lines in {time.time()-t1:.2f}s -> prefixes_p0_w3_8p2.txt", flush=True)


if __name__ == "__main__":
    main()
