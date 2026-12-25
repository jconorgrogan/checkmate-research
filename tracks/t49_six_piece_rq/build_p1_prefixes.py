#!/usr/bin/env python3
"""
SA-49 Phase-1 FIDE-Verified Prefix Generator for ALL 20 Bare-King Rook Inventories:
  - Phase 1A (10 pawnless invs, ~1.61B mates): NNNR, NNBR, NBBR, BBBR, NNRR, NBRR, BBRR, NRRR, BRRR, RRRR
  - Phase 1B (10 White-pawn invs, ~819M mates): PPPR, PPNR, PPBR, PNNR, PNBR, PBBR, PPRR, PNRR, PBRR, PRRR
    (includes ALL distinct, doubled, AND tripled White pawn file multisets, plus 1-ply promotion
     precursors and +n/+r capture victim precursors!)

Run strictly WITHOUT -O using /Users/computer/checkmate-work/.venv/bin/python.
"""
import chess
import sys
import time
from itertools import combinations, combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path

from prefix_lib import (
    ALL_FILES, B_BD_FILES, B_BL_FILES, W_BD_FILES, W_BL_FILES,
    extend_promotions_and_ops, format_prefix_line, scatter_variants,
    strip_board_keep, verify_fide_game,
)

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")


def pick_file(cands, used):
    for f in cands:
        if f not in used:
            used.add(f)
            return f
    return None


def plan_white_pawns(wp_files_sorted):
    """
    Given a sorted tuple of White pawn target files (length 0..3, may have duplicates for doubled/tripled!),
    returns (w_keep_pawns_sqs, ops, used_files, n_black_sac_knights) so the resulting pawns occupy
    lowest ranks (2; 2,3; 2,3,4) on those exact files — dominating 100% of higher rank placements!
    """
    from collections import Counter
    cnt = Counter(wp_files_sorted)
    w_keep = set()
    ops = []
    used = set()
    n_bsac = 0

    # Handle tripled file first (len == 3, all equal)
    for f, k in list(cnt.items()):
        if k == 3:
            if 1 <= f <= 6:
                # Keep f-1, f, f+1 on rank 2 -> (f-1)2 x f3, f3-f4, (f+1)2 x f3 => f2, f3, f4!
                for ff in (f - 1, f, f + 1):
                    w_keep.add(chess.square(ff, 1))
                    used.add(ff)
                ops.append(('cap', chess.WHITE, chess.square(f - 1, 1), chess.square(f, 2)))
                ops.append(('push', chess.WHITE, chess.square(f, 2), chess.square(f, 3)))
                ops.append(('cap', chess.WHITE, chess.square(f + 1, 1), chess.square(f, 2)))
                n_bsac += 2
            elif f == 0:
                # a2, b2, c2 -> c2xb3, b3xa4, b2xa3 => a2, a3, a4!
                for ff in (0, 1, 2):
                    w_keep.add(chess.square(ff, 1))
                    used.add(ff)
                ops.append(('cap', chess.WHITE, chess.square(2, 1), chess.square(1, 2)))
                ops.append(('cap', chess.WHITE, chess.square(1, 2), chess.square(0, 3)))
                ops.append(('cap', chess.WHITE, chess.square(1, 1), chess.square(0, 2)))
                n_bsac += 3
            else:  # f == 7
                # h2, g2, f2 -> f2xg3, g3xh4, g2xh3 => h2, h3, h4!
                for ff in (5, 6, 7):
                    w_keep.add(chess.square(ff, 1))
                    used.add(ff)
                ops.append(('cap', chess.WHITE, chess.square(5, 1), chess.square(6, 2)))
                ops.append(('cap', chess.WHITE, chess.square(6, 2), chess.square(7, 3)))
                ops.append(('cap', chess.WHITE, chess.square(6, 1), chess.square(7, 2)))
                n_bsac += 3
            return w_keep, ops, used, n_bsac

    # Reserve singletons first so doubled source avoids colliding with a singleton!
    singles = [f for f, k in cnt.items() if k == 1]
    doubled = [f for f, k in cnt.items() if k == 2]
    for f in singles:
        w_keep.add(chess.square(f, 1))
        used.add(f)
    for f in doubled:
        w_keep.add(chess.square(f, 1))
        used.add(f)
        # Pick an adjacent unused source file if possible; if both adjacent are singletons (impossible for <=3 pawns
        # since 2+1=3 means at most 1 singleton!), at least one adjacent file is free unless f is edge & adj is singleton!
        adj = [af for af in (f - 1, f + 1) if 0 <= af <= 7 and af not in used]
        if adj:
            sf = adj[0]
            w_keep.add(chess.square(sf, 1))
            used.add(sf)
            ops.append(('cap', chess.WHITE, chess.square(sf, 1), chess.square(f, 2)))
            n_bsac += 1
        else:
            # Edge f=0 with singleton on f=1 (or f=7 with singleton on f=6)!
            # Keep f=0, f=1, f=2: c2xb3 -> b3xa4? Wait: that puts a2, a4 (misses a3!).
            # Even better: push b2->b3, wait: we need b2 STILL on b2 (singleton dominates b2..b7!).
            # Instead: keep a2, b2, c2: b2xa3 (now a2, a3), then c2xb3 (now b3! Wait: b3 misses b2!).
            # Solution: we only need a2, a3, b2! Wait: can a2, a3, b2 exist legally?
            # YES! c2xb3 (pawn on b3), b3xa4 (pawn on a4) gives {a2, a4, b2}! Wait: can a2, a3, b2 exist?
            # NO!! Think! If a2 AND b2 are BOTH on rank 2 (unmoved!), NOTHING can EVER reach a3 because
            # a3's ONLY pawn origins are a2 (unmoved) and b2 (unmoved)!!
            # WHOA!! Check static_ok: a2, a3, b2 has L[a2]=[0,0], L[b2]=[1,1], L[a3]=[0,1] -> 3 pawns need 3 files in {0,1} -> IMPOSSIBLE!!
            # What IS legally reachable is {a2, a4, b2} (from c2xb3xa4)!
            if f == 0:
                w_keep.add(chess.square(2, 1))
                used.add(2)
                ops.append(('cap', chess.WHITE, chess.square(2, 1), chess.square(1, 2)))
                ops.append(('cap', chess.WHITE, chess.square(1, 2), chess.square(0, 3)))
                n_bsac += 2
            else:
                w_keep.add(chess.square(5, 1))
                used.add(5)
                ops.append(('cap', chess.WHITE, chess.square(5, 1), chess.square(6, 2)))
                ops.append(('cap', chess.WHITE, chess.square(6, 2), chess.square(7, 3)))
                n_bsac += 2
    return w_keep, ops, used, n_bsac


def build_task(task):
    """
    task = (label, w_pieces, wp_files, b_nonp, n_scatter)
    w_pieces: tuple of items in {'N', 'BL', 'BD', 'R', 'Q'}
    wp_files: tuple of ints 0..7 (may have repeats for doubled/tripled!)
    b_nonp:   tuple of items in {'n', 'bL', 'bD', 'r', 'q'} (victim pieces for 1-ply captures)
    """
    label, w_pieces, wp_files, b_nonp, n_scatter = task
    w_keep, ops, used_files, n_bsac = plan_white_pawns(wp_files)
    b_keep = set()
    promo = []

    # 1. Allocate White non-pawn pieces using free originals first:
    #    A1(R), H1(R), B1(N), C1(BD), F1(BL), D1(Q)  (G1 is hunter!)
    w_free_R = [chess.A1, chess.H1]
    w_free_N = True
    w_free_BL = True
    w_free_BD = True
    w_free_Q = True
    w_need_promo = []
    for item in w_pieces:
        if item == 'R':
            if w_free_R:
                w_keep.add(w_free_R.pop(0))
            else:
                w_need_promo.append('r')
        elif item == 'Q':
            if w_free_Q:
                w_keep.add(chess.D1); w_free_Q = False
            else:
                w_need_promo.append('q')
        elif item == 'N':
            if w_free_N:
                w_keep.add(chess.B1); w_free_N = False
            else:
                w_need_promo.append('n')
        elif item == 'BL':
            if w_free_BL:
                w_keep.add(chess.F1); w_free_BL = False
            else:
                w_need_promo.append('BL')
        elif item == 'BD':
            if w_free_BD:
                w_keep.add(chess.C1); w_free_BD = False
            else:
                w_need_promo.append('BD')

    # 2. Allocate Black non-pawn pieces using free originals first:
    #    G8(n), C8(bL), F8(bD), A8(r), H8(r), D8(q)  (B8 is hunter!)
    b_free_n = True
    b_free_bL = True
    b_free_bD = True
    b_free_r = [chess.A8, chess.H8]
    b_free_q = True
    b_need_promo = []
    for item in b_nonp:
        if item == 'n':
            if b_free_n:
                b_keep.add(chess.G8); b_free_n = False
            else:
                b_need_promo.append('n')
        elif item == 'bL':
            if b_free_bL:
                b_keep.add(chess.C8); b_free_bL = False
            else:
                b_need_promo.append('bL')
        elif item == 'bD':
            if b_free_bD:
                b_keep.add(chess.F8); b_free_bD = False
            else:
                b_need_promo.append('bD')
        elif item == 'r':
            if b_free_r:
                b_keep.add(b_free_r.pop(0))
            else:
                b_need_promo.append('r')
        elif item == 'q':
            if b_free_q:
                b_keep.add(chess.D8); b_free_q = False
            else:
                b_need_promo.append('q')

    for _ in range(n_bsac):
        b_need_promo.append('sacN')

    # 3. Assign promotion files (color-constrained bishops first, all disjoint from used_files)
    # Note: we must leave at least 1 White rank-2 pawn free for the opening 2-step move!
    w_used_pawns = {sq - 8 for sq in w_keep if 8 <= sq <= 15}
    for kind in [x for x in w_need_promo if x in ('BL', 'BD')]:
        f = pick_file(W_BL_FILES if kind == 'BL' else W_BD_FILES, used_files)
        if f is None:
            return []
        w_keep.add(chess.square(f, 1))
        w_used_pawns.add(f)
        promo.append((chess.WHITE, f, 'b', False))
    for kind in [x for x in b_need_promo if x in ('bL', 'bD')]:
        f = pick_file(B_BL_FILES if kind == 'bL' else B_BD_FILES, used_files)
        if f is None:
            return []
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, 'b', False))
    for kind in [x for x in w_need_promo if x not in ('BL', 'BD')]:
        f = pick_file(ALL_FILES, used_files)
        if f is None:
            return []
        w_keep.add(chess.square(f, 1))
        w_used_pawns.add(f)
        promo.append((chess.WHITE, f, kind, False))
    for kind in [x for x in b_need_promo if x not in ('bL', 'bD')]:
        f = pick_file(ALL_FILES, used_files)
        if f is None:
            return []
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, 'n' if kind == 'sacN' else kind, kind == 'sacN'))

    if len(w_used_pawns) >= 8:
        return []

    try:
        base_mvs, _ = strip_board_keep(w_keep, b_keep)
        mvs, _ = extend_promotions_and_ops(base_mvs, promo, ops)
        vb = verify_fide_game(mvs)
        if vb.halfmove_clock > 48 or vb.castling_rights != 0 or vb.ep_square is not None:
            return []
        lines = [format_prefix_line(label, mvs)]
        if n_scatter > 0:
            lines.extend(scatter_variants(mvs, label, n_scatter))
        return lines
    except Exception:
        return []


def gen_p1a_tasks():
    """ALL 10 Pawnless w=4 Rook inventories + promo precursors + (+n, +r) victims!"""
    tasks = []
    seen = set()

    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen:
            return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    # 1. Exact 6-piece pawnless Rook configs (20 signatures) + 3 scattered variants each!
    for wc in combinations_with_replacement(['N', 'BL', 'BD', 'R'], 4):
        if 'R' not in wc:
            continue
        lbl = "P1A_" + "".join(wc)
        add(lbl, wc, (), (), 3)
        add(lbl + "_n", wc, (), ('n',), 1)
        add(lbl + "_r", wc, (), ('r',), 1)

    # 2. 1-ply promotion precursors: 3 pieces from {N, BL, BD, R} + 1 White pawn on each file 0..7!
    for wc3 in combinations_with_replacement(['N', 'BL', 'BD', 'R'], 3):
        lbl3 = "".join(wc3)
        for f in range(8):
            add(f"P1Ap_{lbl3}_P{f}", wc3, (f,), (), 0)
            add(f"P1Ap_{lbl3}_P{f}_n", wc3, (f,), ('n',), 0)
    return tasks


def gen_p1b_tasks():
    """ALL 10 White-Pawn w=4 Rook inventories (PPPR..PRRR) + doubled/tripled pawns + promos + victims!"""
    tasks = []
    seen = set()

    def add(lbl, wp, wpf, bn, nsc):
        key = (tuple(sorted(wp)), tuple(sorted(wpf)), tuple(sorted(bn)))
        if key in seen:
            return
        seen.add(key)
        tasks.append((lbl, wp, wpf, bn, nsc))

    # 1 White pawn + 3 non-pawns (with >=1 R): 8 files * 10 configs = 80
    for wc3 in combinations_with_replacement(['N', 'BL', 'BD', 'R'], 3):
        if 'R' not in wc3:
            continue
        wlbl = "".join(wc3)
        for f in range(8):
            add(f"P1B1_{wlbl}_P{f}", wc3, (f,), (), 2)
            add(f"P1B1_{wlbl}_P{f}_n", wc3, (f,), ('n',), 0)
            add(f"P1B1_{wlbl}_P{f}_r", wc3, (f,), ('r',), 0)

    # 2 White pawns (28 distinct + 8 doubled = 36) + 2 non-pawns (with >=1 R): 36 * 4 = 144
    wp2_list = list(combinations(range(8), 2)) + [(f, f) for f in range(8)]
    for wc2 in combinations_with_replacement(['N', 'BL', 'BD', 'R'], 2):
        if 'R' not in wc2:
            continue
        wlbl = "".join(wc2)
        for f1, f2 in wp2_list:
            add(f"P1B2_{wlbl}_P{f1}{f2}", wc2, (f1, f2), (), 1)
            add(f"P1B2_{wlbl}_P{f1}{f2}_n", wc2, (f1, f2), ('n',), 0)
        # Also 1-ply promotion precursors for P1B1 (e.g. PNNR <- PPNN): 2 pawns + 2 pieces without R!
    for wc2 in combinations_with_replacement(['N', 'BL', 'BD'], 2):
        wlbl = "".join(wc2)
        for f1, f2 in wp2_list:
            add(f"P1Bp2_{wlbl}_P{f1}{f2}", wc2, (f1, f2), (), 0)

    # 3 White pawns (all C(8+2,3) = 120 file multisets!) + 1 R (and promo precursors: 3 pawns + N/BL/BD, 4 pawns!)
    wp3_list = list(combinations_with_replacement(range(8), 3))
    for f1, f2, f3 in wp3_list:
        add(f"P1B3_R_P{f1}{f2}{f3}", ('R',), (f1, f2, f3), (), 1)
        add(f"P1B3_R_P{f1}{f2}{f3}_n", ('R',), (f1, f2, f3), ('n',), 0)
        for pc in ('N', 'BL', 'BD'):
            add(f"P1Bp3_{pc}_P{f1}{f2}{f3}", (pc,), (f1, f2, f3), (), 0)

    # 4 White pawns (distinct files only for PPPR 1-ply promo precursor: C(8,4) = 70)
    for fs in combinations(range(8), 4):
        add("P1Bp4_P" + "".join(str(x) for x in fs), (), fs, (), 0)

    return tasks


def run_build(name, tasks, out_file):
    t0 = time.time()
    with Pool(5) as pool:
        chunks = pool.map(build_task, tasks)
    lines = [ln for ch in chunks for ln in ch]
    ok_tasks = sum(1 for ch in chunks if ch)
    (ROOT / out_file).write_text("\n".join(lines) + "\n")
    print(f"[{name}] Built {ok_tasks}/{len(tasks)} tasks -> {len(lines)} verified prefix lines in {time.time() - t0:.2f}s -> {out_file}", flush=True)


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "both"
    if mode in ("p1a", "both"):
        run_build("Phase 1A (Pawnless w=4 Rook)", gen_p1a_tasks(), "prefixes_p1a.txt")
    if mode in ("p1b", "both"):
        run_build("Phase 1B (White-Pawn w=4 Rook)", gen_p1b_tasks(), "prefixes_p1b.txt")
