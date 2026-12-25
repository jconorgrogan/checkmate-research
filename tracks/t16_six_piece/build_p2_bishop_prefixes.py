#!/usr/bin/env python3
"""
Generate 100% FIDE-verified prefix books for ALL 49 disjoint 6-piece pawnless-winner
Bishop inventories (`K+{N,B}^w vs K+(4-w)` with >= 1 White Bishop, w in {2, 3, 4}):
  - prefixes_P2_w4.txt: NNNB, NNBB, NBBB, BBBB (4 invs, 37,676,752 checkmates)
  - prefixes_P2_w3.txt: NNB*, NBB*, BBB* vs K+1 (15 invs, 67,444,886 checkmates)
  - prefixes_P2_w2.txt: NB**, BB** vs K+2 (30 invs, 34,153,600 checkmates)
Total covered: 49 disjoint inventories = 139,275,238 checkmates/winner!

Every single emitted prefix is verified by verify_fide_game() (FIDE-legal from standard
initial array, valid White 2-step starter swap for Black-winning twin, castling_rights == 0,
ep_square is None, halfmove_clock <= 48, no 5-fold repetition).
"""
import chess
import time
from collections import Counter
from itertools import combinations_with_replacement, combinations
from pathlib import Path
from multiprocessing import Pool

from gen_prefixes import verify_fide_game
from build_p1_prefixes import format_prefix_line
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")

# File lists for bishop promotions:
# White promo on rank 8 (r=7): light = {0,2,4,6} (a8,c8,e8,g8), dark = {1,3,5,7} (b8,d8,f8,h8)
W_BL_FILES = [2, 4, 0, 6]
W_BD_FILES = [3, 5, 1, 7]
# Black promo on rank 1 (r=0): dark = {0,2,4,6} (a1,c1,e1,g1), light = {1,3,5,7} (b1,d1,f1,h1)
B_BL_FILES = [3, 5, 1, 7]
B_BD_FILES = [2, 4, 0, 6]
ALL_FILES = [3, 4, 2, 5, 1, 6, 0, 7]


def pick_file(cands, used):
    for f in cands:
        if f not in used:
            used.add(f)
            return f
    return None


def build_one_task(task):
    """
    task = (label, w_pieces_tuple, b_nonp_tuple, b_pawns_tuple, b_doubled_pair_or_None)
    where:
      w_pieces_tuple: tuple of items in {'N', 'BL', 'BD'} (plus optionally 'P7:<file>' for promo precursor!)
      b_nonp_tuple: tuple of items in {'n', 'bL', 'bD', 'r', 'q'}
      b_pawns_tuple: tuple of distinct files 0..7 (if b_doubled_pair_or_None is None)
      b_doubled_pair_or_None: None, or (src_file, dst_file) meaning 2 Black pawns on dst_file via src_file->dst_file!
    """
    label, w_pieces, b_nonp, b_pawns, b_doub = task
    w_keep = set()
    b_keep = set()
    promo = []
    ops = []
    used_files = set()

    # 1. Allocate Black pawns first!
    if b_doub is not None:
        src_f, dst_f = b_doub
        b_keep.add(chess.square(src_f, 6))
        b_keep.add(chess.square(dst_f, 6))
        used_files.add(src_f)
        used_files.add(dst_f)
        ops.append(('cap', chess.square(src_f, 6), chess.square(dst_f, 5)))
        # Need 1 White sac knight! Use Nb1 if free, else promote a White pawn -> N!
        need_w_sac = 1
    else:
        for f in b_pawns:
            b_keep.add(chess.square(f, 6))
            used_files.add(f)
        need_w_sac = 0

    # 2. Allocate White kept pieces (using free originals Nb1, Bc1=BD, Bf1=BL first!)
    w_free_N = True
    w_free_BL = True
    w_free_BD = True
    w_need_promo = []
    for item in w_pieces:
        if item == 'N':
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

    # Allocate White sac knight for doubled Black pawn if needed
    if need_w_sac:
        if w_free_N:
            # Wait: extend_clean expects sac knights to be promoted (is_sac=True), so promote a White pawn to N!
            w_need_promo.append('sacN')
        else:
            w_need_promo.append('sacN')

    # 3. Allocate Black non-pawn pieces (using free originals ng8, bc8=bL, bf8=bD, ra8/rh8, qd8 first!)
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

    # 4. Assign promotion files (all disjoint from used_files!)
    # Assign color-constrained bishops FIRST!
    for kind in [x for x in w_need_promo if x in ('BL', 'BD')]:
        f = pick_file(W_BL_FILES if kind == 'BL' else W_BD_FILES, used_files)
        if f is None:
            return None
        w_keep.add(chess.square(f, 1))
        promo.append((chess.WHITE, f, 'b', False))
    for kind in [x for x in b_need_promo if x in ('bL', 'bD')]:
        f = pick_file(B_BL_FILES if kind == 'bL' else B_BD_FILES, used_files)
        if f is None:
            return None
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, 'b', False))
    for kind in [x for x in w_need_promo if x not in ('BL', 'BD')]:
        f = pick_file(ALL_FILES, used_files)
        if f is None:
            return None
        w_keep.add(chess.square(f, 1))
        promo.append((chess.WHITE, f, 'n', kind == 'sacN'))
    for kind in [x for x in b_need_promo if x not in ('bL', 'bD')]:
        f = pick_file(ALL_FILES, used_files)
        if f is None:
            return None
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, kind, False))

    try:
        base_mvs, b0 = build_keep_orig_bishop_base(w_keep, b_keep)
        if b0.castling_rights != 0:
            for _ in range(6):
                if b0.castling_rights == 0:
                    break
                ch = next((m for m in b0.legal_moves
                           if m.from_square not in w_keep and m.from_square not in b_keep
                           and not b0.is_capture(m) and not b0.gives_check(m)), None)
                if ch is None:
                    # Try moving king slightly if castle rights still set
                    ch = next((m for m in b0.legal_moves
                               if b0.piece_at(m.from_square).piece_type == chess.KING
                               and not b0.is_capture(m) and not b0.gives_check(m)), None)
                if ch is None:
                    return None
                b0.push(ch)
                base_mvs.append(ch.uci())
        mvs, b = extend_clean(base_mvs, promo, ops, 0)
        if mvs is None:
            return None
        # Pull any original bishops still on c1/f1/c8/f8 out into the board if possible (not behind home pawns!)
        # extend_clean already clears bishops off rank 0/7 when safe!
        vb = verify_fide_game(mvs)
        if vb.halfmove_clock > 48 or vb.castling_rights != 0 or vb.ep_square is not None:
            return None
        return format_prefix_line(label, mvs)
    except Exception:
        return None


def white_configs(w):
    """All distinct sorted multisets of length w from {'N', 'BL', 'BD'} containing >= 1 Bishop."""
    out = []
    for c in combinations_with_replacement(['N', 'BL', 'BD'], w):
        if 'BL' in c or 'BD' in c:
            out.append(c)
    return out


def gen_w4_tasks():
    """All w=4 (NNNB, NNBB, NBBB, BBBB): 6-piece + (+n, +r) victims!"""
    tasks = []
    for wc in white_configs(4):
        lbl = "".join(wc)
        tasks.append((f"W4_{lbl}", wc, (), (), None))
        tasks.append((f"W4_{lbl}_n", wc, ('n',), (), None))
        tasks.append((f"W4_{lbl}_r", wc, ('r',), (), None))
    return tasks


def gen_w3_tasks():
    """All w=3 (NNB*, NBB*, BBB* vs K+1): 6-piece + (+n, +r) victims!"""
    tasks = []
    b_singles = [
        ((), (f,)) for f in range(8)
    ] + [
        ((p,), ()) for p in ('n', 'bL', 'bD', 'r', 'q')
    ]
    for wc in white_configs(3):
        wlbl = "".join(wc)
        for bn, bp in b_singles:
            blbl = "".join(bn) + (f"p{bp[0]}" if bp else "")
            tasks.append((f"W3_{wlbl}_{blbl}", wc, bn, bp, None))
            tasks.append((f"W3_{wlbl}_{blbl}_n", wc, bn + ('n',), bp, None))
            tasks.append((f"W3_{wlbl}_{blbl}_r", wc, bn + ('r',), bp, None))
    return tasks


def gen_w2_tasks():
    """All w=2 (NB**, BB** vs K+2): 6-piece + (+n) victims, including ALL doubled Black pawn pairs!"""
    tasks = []
    b_pairs = []
    # 1. Two distinct pawns (28)
    for f1, f2 in combinations(range(8), 2):
        b_pairs.append(((), (f1, f2), None))
    # 2. Doubled pawns (8 files: src adjacent -> dst)
    for dst in range(8):
        src = dst + 1 if dst < 7 else dst - 1
        b_pairs.append(((), (), (src, dst)))
    # 3. 1 pawn + 1 non-pawn (8 * 5 = 40)
    for f in range(8):
        for p in ('n', 'bL', 'bD', 'r', 'q'):
            b_pairs.append(((p,), (f,), None))
    # 4. 2 non-pawns (C(5+1,2) = 15)
    for p1, p2 in combinations_with_replacement(['n', 'bL', 'bD', 'r', 'q'], 2):
        b_pairs.append(((p1, p2), (), None))

    for wc in white_configs(2):
        wlbl = "".join(wc)
        for bn, bp, bd in b_pairs:
            blbl = "".join(bn) + ("".join(f"p{f}" for f in bp)) + (f"d{bd[1]}" if bd else "")
            tasks.append((f"W2_{wlbl}_{blbl}", wc, bn, bp, bd))
            tasks.append((f"W2_{wlbl}_{blbl}_n", wc, bn + ('n',), bp, bd))
    return tasks


def run_batch(name, tasks, out_name):
    t0 = time.time()
    with Pool(14) as pool:
        res = pool.map(build_one_task, tasks)
    ok = [x for x in res if x is not None]
    fail = len(tasks) - len(ok)
    out_path = ROOT / out_name
    out_path.write_text("\n".join(ok) + "\n")
    print(f"{name}: {len(ok)}/{len(tasks)} built ({fail} failed) -> {out_name} in {time.time() - t0:.2f}s", flush=True)


def main():
    run_batch("P2 w=4", gen_w4_tasks(), "prefixes_P2_w4.txt")
    run_batch("P2 w=3", gen_w3_tasks(), "prefixes_P2_w3.txt")
    run_batch("P2 w=2", gen_w2_tasks(), "prefixes_P2_w2.txt")


if __name__ == "__main__":
    main()
