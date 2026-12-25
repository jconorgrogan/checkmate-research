#!/usr/bin/env python3
"""
SA-49 Final Castling+Sac (`CR1/CR2 + N`) & Double-Pawn-Promo (`PP`) Closure Prefix Builder (`w=4, w=3`):
Closes the last 0.00008% of A1/C1 stragglers:
  1. `CR1/CR2 + N`: mandatory `...k x N -> O-O# / O-O-O#` (e.g. NRRR: 8/8/8/8/8/8/3R1R2/2KR2kN b, RRRR: ...k4RK1 b)!
  2. `W4PP` / `W3PP`: mandatory double-pawn promotion / capture-check-then-promote (e.g. NNBR: d7xc8=R+ kb8-a7 b7-b8=B#; BBRR: c6xb7+ kc8-b8 b7xna8=R#)!
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess, time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p0_castle_prefixes import build_castle_task, W_ALPH, B_ALPH
from build_p1_prefixes import build_task

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")


def main():
    t0 = time.time()
    # 1. w=4 CR1/CR2 + N (and CR1/CR2 + n!) for all Rook-containing w=4 signatures!
    t_c4 = []
    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc: continue
        wlbl = "".join(wc)
        for cr in (1, 2):
            t_c4.append((f"CR{cr}_W4N_{wlbl}N_", wc + ('N',), (), cr))
            t_c4.append((f"CR{cr}_W4n_{wlbl}_n", wc, ('n',), cr))
            t_c4.append((f"CR{cr}_W4r_{wlbl}_r", wc, ('r',), cr))
            t_c4.append((f"CR{cr}_W4Nn_{wlbl}N_n", wc + ('N',), ('n',), cr))
    with Pool(4) as pool:
        c4 = [x for x in pool.map(build_castle_task, t_c4) if x]
    (ROOT / "prefixes_p0_w4_castle_sac.txt").write_text("\n".join(c4) + "\n")
    print(f"[w4 castle_sac] {len(c4)}/{len(t_c4)} verified lines ({time.time()-t0:.2f}s)", flush=True)

    # 2. w=3 CR1/CR2 + N (and +n) for all Rook-containing w=3 signatures!
    t1 = time.time()
    b_singles = [(x,) for x in B_ALPH]
    t_c3 = []
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            for cr in (1, 2):
                t_c3.append((f"CR{cr}_W3N_{wlbl}N_{blbl}", wc + ('N',), bc, cr))
                t_c3.append((f"CR{cr}_W3n_{wlbl}_{blbl}n", wc, tuple(sorted(bc + ('n',))), cr))
    with Pool(4) as pool:
        c3 = [x for x in pool.map(build_castle_task, t_c3) if x]
    (ROOT / "prefixes_p0_w3_castle_sac.txt").write_text("\n".join(c3) + "\n")
    print(f"[w3 castle_sac] {len(c3)}/{len(t_c3)} verified lines ({time.time()-t1:.2f}s)", flush=True)

    # 3. w=4 Double-Pawn promo (2 White pawns on adjacent/close files + 2 White pieces + optional n/r/b victim)!
    t2 = time.time()
    t_pp4 = []
    seen = set()
    def add_pp(lbl, wp, wpf, bn):
        k = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if k in seen: return
        seen.add(k)
        t_pp4.append((lbl, wp, wpf, bn, 0))
    # Needed for NNBR (P on b & d -> d7xc8=R+, b7-b8=B#), BBRR (c6xb7+, b7xna8=R# -> P on c + bL/n), NNRR, NBRR, NRRR, BRRR, RRRR
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for f1 in range(8):
            for f2 in range(f1 + 1, min(8, f1 + 3)):
                add_pp(f"W4PP_{wlbl}_{f1}{f2}", wc2, (f1, f2), ())
                add_pp(f"W4PPn_{wlbl}_{f1}{f2}_n", wc2, (f1, f2), ('n',))
    # Also single-pawn capture-check + capture-promo: 3 White pieces + P on c/f/a/h + 2 Black victims (n, n)!
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc3 and 'Q' not in wc3: continue
        wlbl = "".join(wc3)
        for f in range(8):
            add_pp(f"W4Pnn_{wlbl}P{f}_nn", wc3, (f,), ('n', 'n'))
            add_pp(f"W4Pnr_{wlbl}P{f}_nr", wc3, (f,), ('n', 'r'))
    with Pool(4) as pool:
        ch_pp = pool.map(build_task, t_pp4)
    pp4 = [ln for ch in ch_pp for ln in ch]
    (ROOT / "prefixes_p0_w4_pp.txt").write_text("\n".join(pp4) + "\n")
    print(f"[w4 pp+pnn] {len(pp4)} verified lines ({time.time()-t2:.2f}s)", flush=True)


if __name__ == "__main__":
    main()
