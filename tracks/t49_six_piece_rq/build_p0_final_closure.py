#!/usr/bin/env python3
"""
SA-49 Final Targeted Closure Prefixes:
1. `prefixes_p0_w4_8p4.txt`: W4 `3W + N + P_f + n` (8p sac+capture+promo, e.g. ...na6xNb8 c7xnb8=R#!)
   — closes the final 12 A1 positions (NRRR 6, RRRR 6) and any A2 analogues!
2. `prefixes_p0_w3_castle_bp.txt`: W3 White castling (CR_WQ / CR_WK) + extra White N + Black pawn p_f (f in {1,6})
   — closes the final 1/2.7B C1 position (RRRr: 1... g2xNh1=r 2. O-O-O#!) and any C2 analogues!
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess
import time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task
from build_p0_castle_prefixes import (
    strip_keep_w_castle, extend_promos_locked_wk, pick_file,
    W_BL_FILES, W_BD_FILES, ALL_FILES,
)
from prefix_lib import format_prefix_line, verify_fide_game

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")
W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']


def build_castle_bp_task(args):
    lbl, side, w_rest, bf = args
    w_keep = {chess.A1 if side == 1 else chess.H1}
    b_keep = {chess.square(bf, 6)}  # Black pawn on b7 or g7!
    used = {bf}
    promo = []
    w_free_R = [chess.H1] if side == 1 else [chess.A1]
    w_free_N, w_free_BL, w_free_BD, w_free_Q = True, True, True, True
    w_need = []
    for item in w_rest:
        if item == 'R':
            if w_free_R: w_keep.add(w_free_R.pop(0))
            else: w_need.append('r')
        elif item == 'Q':
            if w_free_Q: w_keep.add(chess.D1); w_free_Q = False
            else: w_need.append('q')
        elif item == 'N':
            if w_free_N: w_keep.add(chess.B1); w_free_N = False
            else: w_need.append('n')
        elif item == 'BL':
            if w_free_BL: w_keep.add(chess.F1); w_free_BL = False
            else: w_need.append('BL')
        elif item == 'BD':
            if w_free_BD: w_keep.add(chess.C1); w_free_BD = False
            else: w_need.append('BD')

    for k in [x for x in w_need if x in ('BL', 'BD')]:
        f = pick_file(W_BL_FILES if k == 'BL' else W_BD_FILES, used)
        if f is None: return None
        w_keep.add(chess.square(f, 1)); promo.append((chess.WHITE, f, 'b'))
    for k in [x for x in w_need if x not in ('BL', 'BD')]:
        f = pick_file(ALL_FILES, used)
        if f is None: return None
        w_keep.add(chess.square(f, 1)); promo.append((chess.WHITE, f, k))

    try:
        mvs, _ = strip_keep_w_castle(w_keep, b_keep, side)
        if mvs is None: return None
        mvs2, _ = extend_promos_locked_wk(mvs, promo, side)
        if mvs2 is None: return None
        vb = verify_fide_game(mvs2)
        want_cr = chess.BB_A1 if side == 1 else chess.BB_H1
        if vb.castling_rights != want_cr or vb.ep_square is not None or vb.is_check():
            return None
        if vb.halfmove_clock > 48:
            return None
        return format_prefix_line(lbl, mvs2)
    except Exception:
        return None


def main():
    t0 = time.time()
    t_w4 = []
    seen = set()
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        wlbl = "".join(wc3)
        for f in range(8):
            k = (tuple(sorted(wc3 + ('N',))), (f,), ('n',))
            if k in seen: continue
            seen.add(k)
            t_w4.append((f"W4NPn_{wlbl}NP{f}_n", wc3 + ('N',), (f,), ('n',), 0))
    with Pool(4) as pool:
        ch4 = pool.map(build_task, t_w4)
    lines4 = [ln for ch in ch4 for ln in ch]
    (ROOT / "prefixes_p0_w4_8p4.txt").write_text("\n".join(lines4) + "\n")
    print(f"[w4 8p4] {len(lines4)} verified lines ({len(t_w4)} specs) in {time.time()-t0:.2f}s -> prefixes_p0_w4_8p4.txt", flush=True)

    t1 = time.time()
    t_cb = []
    for side in (1, 2):
        for wc2 in combinations_with_replacement(W_ALPH, 2):
            wlbl = "".join(wc2)
            for bf in (1, 6):
                t_cb.append((f"CR{side}_W3Nbp_{wlbl}RN_p{bf}", side, wc2 + ('N',), bf))
    with Pool(4) as pool:
        res = [x for x in pool.map(build_castle_bp_task, t_cb) if x]
    (ROOT / "prefixes_p0_w3_castle_bp.txt").write_text("\n".join(res) + "\n")
    print(f"[w3 castle_bp] {len(res)}/{len(t_cb)} verified lines in {time.time()-t1:.2f}s -> prefixes_p0_w3_castle_bp.txt", flush=True)


if __name__ == "__main__":
    main()
