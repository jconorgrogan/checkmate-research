#!/usr/bin/env python3
"""
SA-49 8-Piece Double-Capture / Sac-Capture / Sac-Promo Closure Prefix Builder (`w=3, w=4`):
Generates three rare 8-piece precursor families discovered in w=3/w=4 Rook & Queen boundary closure:
  1. `W3Nn` / `W4Nn`: Extra White sac Knight (`+N`) + Extra Black victim Knight (`+n`)
     (e.g. BBRq: ...nh5xNg7 Ba1xng7# — needed when a pinned defender + corner king leave Black
     with no quiet retraction unless an extra Black piece captures a blocking White piece!).
  2. `W3Np` / `W4Np`: Extra White sac Knight (`+N`) + 1-ply White Pawn promo (`P` on file 0..7)
     (e.g. NNQr: ...kb6xNa6 Pb7-b8=N#!).
  3. `W3Nbp`: Extra White sac Knight (`+N`) + Black Pawn on b/g/c/f file for rank-1 capture-underpromo
     (e.g. NNQb: ...pb2xNa1=n Qc3xna1#!).
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess
import time
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path
from build_p1_prefixes import build_task
from prefix_lib import (
    ALL_FILES, B_BD_FILES, B_BL_FILES, W_BD_FILES, W_BL_FILES,
    extend_promotions_and_ops, format_prefix_line, strip_board_keep, verify_fide_game,
)

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")
W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']
B_ALPH = ['n', 'bL', 'bD', 'r', 'q']


def build_bp_task(args):
    """Build 8-piece prefix with extra White N and a Black pawn kept on file bf (rank 7 -> pushed to rank 5)."""
    lbl, w_pieces, b_nonp, bf = args
    w_keep, b_keep, promo = set(), set(), []
    used = {bf}
    b_keep.add(chess.square(bf, 6))  # Black pawn on rank 7!

    # Assign White pieces
    w_free_N, w_free_BL, w_free_BD, w_free_Q = True, True, True, True
    w_free_R = [chess.H1, chess.A1]
    w_need = []
    for item in w_pieces:
        if item == 'N':
            if w_free_N: w_keep.add(chess.B1); w_free_N = False
            else: w_need.append('n')
        elif item == 'BL':
            if w_free_BL: w_keep.add(chess.F1); w_free_BL = False
            else: w_need.append('BL')
        elif item == 'BD':
            if w_free_BD: w_keep.add(chess.C1); w_free_BD = False
            else: w_need.append('BD')
        elif item == 'R':
            if w_free_R: w_keep.add(w_free_R.pop(0))
            else: w_need.append('r')
        elif item == 'Q':
            if w_free_Q: w_keep.add(chess.D1); w_free_Q = False
            else: w_need.append('q')

    b_free_n, b_free_bL, b_free_bD, b_free_q = True, True, True, True
    b_free_r = [chess.H8, chess.A8]
    b_need = []
    for item in b_nonp:
        if item == 'n':
            if b_free_n: b_keep.add(chess.G8); b_free_n = False
            else: b_need.append('n')
        elif item == 'bL':
            if b_free_bL: b_keep.add(chess.C8); b_free_bL = False
            else: b_need.append('bL')
        elif item == 'bD':
            if b_free_bD: b_keep.add(chess.F8); b_free_bD = False
            else: b_need.append('bD')
        elif item == 'r':
            if b_free_r: b_keep.add(b_free_r.pop(0))
            else: b_need.append('r')
        elif item == 'q':
            if b_free_q: b_keep.add(chess.D8); b_free_q = False
            else: b_need.append('q')

    def pick(cands):
        for f in cands:
            if f not in used:
                used.add(f); return f
        return None

    for k in [x for x in w_need if x in ('BL', 'BD')]:
        f = pick(W_BL_FILES if k == 'BL' else W_BD_FILES)
        if f is None: return None
        w_keep.add(chess.square(f, 1)); promo.append((chess.WHITE, f, 'b'))
    for k in [x for x in b_need if x in ('bL', 'bD')]:
        f = pick(B_BL_FILES if k == 'bL' else B_BD_FILES)
        if f is None: return None
        b_keep.add(chess.square(f, 6)); promo.append((chess.BLACK, f, 'b'))
    for k in [x for x in w_need if x not in ('BL', 'BD')]:
        f = pick(ALL_FILES)
        if f is None: return None
        w_keep.add(chess.square(f, 1)); promo.append((chess.WHITE, f, k))
    for k in [x for x in b_need if x not in ('bL', 'bD')]:
        f = pick(ALL_FILES)
        if f is None: return None
        b_keep.add(chess.square(f, 6)); promo.append((chess.BLACK, f, k))

    try:
        base_mvs, _ = strip_board_keep(w_keep, b_keep)
        if base_mvs is None: return None
        mvs, _ = extend_promotions_and_ops(base_mvs, promo, None)
        if mvs is None: return None
        vb = verify_fide_game(mvs)
        if vb.castling_rights != 0 or vb.ep_square is not None or vb.halfmove_clock > 48:
            return None
        return format_prefix_line(lbl, mvs)
    except Exception:
        return None


def main():
    t0 = time.time()
    # 1. w=3 8-piece closure: (+N +n), (+N +P_f for f in 0..7), (+N +p_f for f in {1,6})
    t_w3 = []
    seen3 = set()
    def add3(lbl, wp, wpf, bn):
        k = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if k in seen3: return
        seen3.add(k)
        t_w3.append((lbl, wp, wpf, bn, 0))

    b_singles = [(x,) for x in B_ALPH]
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            add3(f"W3Nn_{wlbl}N_{blbl}n", wc + ('N',), (), bc + ('n',))
    # +N +P_f (f in 0..7) for all 2-piece White combos + 1 Black piece
    for wc2 in combinations_with_replacement(W_ALPH, 2):
        wlbl = "".join(wc2)
        for bc in b_singles:
            blbl = "".join(bc)
            for f in range(8):
                add3(f"W3Np_{wlbl}NP{f}_{blbl}", wc2 + ('N',), (f,), bc)

    with Pool(4) as pool:
        ch3 = pool.map(build_task, t_w3)
    lines3 = [ln for ch in ch3 for ln in ch]

    # +N +p_f (Black pawn on b/g files for rank-1 capture-underpromo like NNQb!)
    t_bp3 = []
    for wc in combinations_with_replacement(W_ALPH, 3):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bc in b_singles:
            blbl = "".join(bc)
            for bf in (1, 6):
                t_bp3.append((f"W3Nbp_{wlbl}N_{blbl}p{bf}", wc + ('N',), bc, bf))
    with Pool(4) as pool:
        res_bp3 = [x for x in pool.map(build_bp_task, t_bp3) if x]
    lines3.extend(res_bp3)
    (ROOT / "prefixes_p0_w3_8p.txt").write_text("\n".join(lines3) + "\n")
    print(f"[w3 8p] {len(lines3)} verified lines ({len(res_bp3)} bp) in {time.time()-t0:.2f}s -> prefixes_p0_w3_8p.txt", flush=True)

    # 2. w=4 8-piece closure: (+N +n), (+N +P_f for f in 0,1,6,7), (+N +p_f for f in 1,6)
    t1 = time.time()
    t_w4 = []
    seen4 = set()
    def add4(lbl, wp, wpf, bn):
        k = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if k in seen4: return
        seen4.add(k)
        t_w4.append((lbl, wp, wpf, bn, 0))
    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        add4(f"W4Nn_{wlbl}N_n", wc + ('N',), (), ('n',))
    for wc3 in combinations_with_replacement(W_ALPH, 3):
        wlbl = "".join(wc3)
        for f in range(8):
            add4(f"W4Np_{wlbl}NP{f}", wc3 + ('N',), (f,), ())
    with Pool(4) as pool:
        ch4 = pool.map(build_task, t_w4)
    lines4 = [ln for ch in ch4 for ln in ch]

    t_bp4 = []
    for wc in combinations_with_replacement(W_ALPH, 4):
        if 'R' not in wc and 'Q' not in wc: continue
        wlbl = "".join(wc)
        for bf in (1, 6):
            t_bp4.append((f"W4Nbp_{wlbl}N_p{bf}", wc + ('N',), (), bf))
    with Pool(4) as pool:
        res_bp4 = [x for x in pool.map(build_bp_task, t_bp4) if x]
    lines4.extend(res_bp4)
    (ROOT / "prefixes_p0_w4_8p.txt").write_text("\n".join(lines4) + "\n")
    print(f"[w4 8p] {len(lines4)} verified lines ({len(res_bp4)} bp) in {time.time()-t1:.2f}s -> prefixes_p0_w4_8p.txt", flush=True)


if __name__ == "__main__":
    main()
