#!/usr/bin/env python3
"""
Generate 100% FIDE-verified trapped-corner-bishop prefixes (`prefixes_P2_cornerB.txt`)
for the remaining w=3 (`BBBp`, `NBBp`, `NNBp`) and w=2 (`BBpp`, `BBpb`, `NBpp`, `NBpb`) residuals:
  - White promoted `Pa2->a8=B` (leaving `Ba8` permanently trapped behind unmoved Black `pb7`!)
  - White promoted `Ph2->h8=B` (leaving `Bh8` permanently trapped behind unmoved Black `pg7`!)
  - Also BOTH `Ba8` behind `pb7` AND `Bh8` behind `pg7`? (Impossible for 1 pawn, for 2 pawns `pb7, pg7` yes!)
  - Also `ba8` (original/promoted Black `bL`) trapped behind `pb6` + `Pb7`? Wait: for `NBpb`/`BBpb` `bB6/k1K5/1p6`:
    that's Black `ba8` behind `pb6` and `Bb8` (`b7-b8=B#`!) — just needs `ba8` behind `pb6` + `Pb7` (or `ba8` free on `a8` before `pb7-b6` + `Pb2`!).
"""
import chess
import time
from collections import Counter
from pathlib import Path
from multiprocessing import Pool

from gen_prefixes import verify_fide_game
from build_p1_prefixes import format_prefix_line
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base
from build_p2_bishop_prefixes import W_BL_FILES, W_BD_FILES, B_BL_FILES, B_BD_FILES, ALL_FILES, pick_file

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def build_trapped_white_B(task):
    """
    Build a verified prefix where White has a Bishop PERMANENTLY TRAPPED on `corner_sq`
    (`a8` behind unmoved `pb7`, or `h8` behind unmoved `pg7`) by promoting `Pa2->a8=B`
    or `Ph2->h8=B` while `pb7` or `pg7` stays UNMOVED!
    Wait: extend_clean pulls bishops off rank 0/7 ONLY if they have a legal move —
    when `Ba8` is trapped behind `pb7` (and `b7` is occupied by `pb7`), `Ba8` has ZERO legal
    moves so it STAYS on `a8`!!
    Let's verify! Promoting `Pa2->a8=B` while `pb7` is on `b7`:
      - `a8` is LIGHT (`BL`)! Only diagonal from `a8` is `b7` — OCCUPIED BY `pb7`!
      - So `Ba8` is 100% locked on `a8`!
    Promoting `Ph2->h8=B` while `pg7` is on `g7`:
      - `h8` is DARK (`BD`)! Only diagonal from `h8` is `g7` — OCCUPIED BY `pg7`!
      - So `Bh8` is 100% locked on `h8`!
    """
    label, corner_side, other_w, b_nonp, extra_bp = task
    if corner_side == 'a8':
        wp_f, bp_f = 0, 1   # Pa2->a8=B behind pb7!
    else:
        wp_f, bp_f = 7, 6   # Ph2->h8=B behind pg7!

    w_keep = {chess.square(wp_f, 1)}
    b_keep = {chess.square(bp_f, 6)}
    used_files = {wp_f, bp_f}
    promo = [(chess.WHITE, wp_f, 'b', False)]
    ops = []

    for ef in extra_bp:
        if ef != bp_f:
            b_keep.add(chess.square(ef, 6))
            used_files.add(ef)

    # White other pieces (may include 'P:<file>' for a second promoting pawn!)
    w_free_N, w_free_BL, w_free_BD = True, True, True
    w_need_promo = []
    for item in other_w:
        if item.startswith('P'):
            pf = int(item[1:])
            if pf in used_files: return None
            w_keep.add(chess.square(pf, 1))
            used_files.add(pf)
        elif item == 'N':
            if w_free_N: w_keep.add(chess.B1); w_free_N = False
            else: w_need_promo.append('n')
        elif item == 'BL':
            if w_free_BL: w_keep.add(chess.F1); w_free_BL = False
            else: w_need_promo.append('BL')
        elif item == 'BD':
            if w_free_BD: w_keep.add(chess.C1); w_free_BD = False
            else: w_need_promo.append('BD')

    # Black non-pawns
    b_free_n, b_free_bL, b_free_bD, b_free_q = True, True, True, True
    b_free_r = [chess.A8 if corner_side == 'h8' else chess.H8,
                chess.H8 if corner_side == 'h8' else chess.A8]
    # Note: don't keep ra8 if corner_side == 'a8' (blocks a8 promo!), don't keep rh8 if corner_side == 'h8'!
    b_free_r = [chess.H8] if corner_side == 'a8' else [chess.A8]
    b_need_promo = []
    for item in b_nonp:
        if item == 'n':
            if b_free_n: b_keep.add(chess.G8); b_free_n = False
            else: b_need_promo.append('n')
        elif item == 'bL':
            if b_free_bL: b_keep.add(chess.C8); b_free_bL = False
            else: b_need_promo.append('bL')
        elif item == 'bD':
            if b_free_bD: b_keep.add(chess.F8); b_free_bD = False
            else: b_need_promo.append('bD')
        elif item == 'r':
            if b_free_r: b_keep.add(b_free_r.pop(0))
            else: b_need_promo.append('r')
        elif item == 'q':
            if b_free_q: b_keep.add(chess.D8); b_free_q = False
            else: b_need_promo.append('q')

    for kind in [x for x in w_need_promo if x in ('BL', 'BD')]:
        f = pick_file(W_BL_FILES if kind == 'BL' else W_BD_FILES, used_files)
        if f is None: return None
        w_keep.add(chess.square(f, 1))
        promo.append((chess.WHITE, f, 'b', False))
    for kind in [x for x in b_need_promo if x in ('bL', 'bD')]:
        f = pick_file(B_BL_FILES if kind == 'bL' else B_BD_FILES, used_files)
        if f is None: return None
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, 'b', False))
    for kind in [x for x in w_need_promo if x not in ('BL', 'BD')]:
        f = pick_file(ALL_FILES, used_files)
        if f is None: return None
        w_keep.add(chess.square(f, 1))
        promo.append((chess.WHITE, f, 'n', False))
    for kind in [x for x in b_need_promo if x not in ('bL', 'bD')]:
        f = pick_file(ALL_FILES, used_files)
        if f is None: return None
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, kind, False))

    try:
        base_mvs, b0 = build_keep_orig_bishop_base(w_keep, b_keep)
        if b0.castling_rights != 0:
            for _ in range(6):
                if b0.castling_rights == 0: break
                ch = next((m for m in b0.legal_moves
                           if m.from_square not in w_keep and m.from_square not in b_keep
                           and not b0.is_capture(m) and not b0.gives_check(m)), None)
                if ch is None:
                    ch = next((m for m in b0.legal_moves
                               if b0.piece_at(m.from_square).piece_type == chess.KING
                               and not b0.is_capture(m) and not b0.gives_check(m)), None)
                if ch is None: return None
                b0.push(ch); base_mvs.append(ch.uci())
        mvs, b = extend_clean(base_mvs, promo, ops, 0)
        if mvs is None: return None
        # Confirm trapped White bishop actually sits on a8 or h8!
        csq = chess.A8 if corner_side == 'a8' else chess.H8
        if b.piece_at(csq) != chess.Piece(chess.BISHOP, chess.WHITE):
            return None
        vb = verify_fide_game(mvs)
        if vb.halfmove_clock > 48 or vb.castling_rights != 0 or vb.ep_square is not None:
            return None
        return format_prefix_line(label, mvs)
    except Exception:
        return None


def main():
    t0 = time.time()
    tasks = []
    # 1. w=3 trapped corner B: BBBp, NBBp, NNBp (+ victims None, n, bL, bD, r, q + promo precursors!)
    w3_others = [
        ('N', 'N'),
        ('N', 'BL'), ('N', 'BD'),
        ('BL', 'BL'), ('BL', 'BD'), ('BD', 'BD'),
    ]
    for side in ('a8', 'h8'):
        for ow in w3_others:
            for vic in [(), ('n',), ('bL',), ('bD',), ('r',), ('q',)]:
                tasks.append((f"CB3_{side}_{''.join(ow)}_{''.join(vic)}", side, ow, vic, ()))
        # Also promo precursors with trapped corner B (e.g. Ba8 + B + P7 -> BBBp, Ba8 + N + P7 -> NBBp!)
        for ow1 in [('N',), ('BL',), ('BD',)]:
            for pf in range(8):
                if (side == 'a8' and pf in (0, 1)) or (side == 'h8' and pf in (6, 7)):
                    continue
                for vic in [(), ('n',), ('bL',), ('bD',), ('r',)]:
                    tasks.append((f"CB3P_{side}_{ow1[0]}_P{pf}_{''.join(vic)}", side, ow1 + (f'P{pf}',), vic, ()))

    # 2. w=2 trapped corner B: BBpp, BBpb, NBpp, NBpb
    w2_others = [('N',), ('BL',), ('BD',)]
    for side in ('a8', 'h8'):
        bp_f = 1 if side == 'a8' else 6
        for ow in w2_others:
            # BBpb / NBpb (+ victims)
            for bx in ('bL', 'bD'):
                for vic in [(), ('n',), ('bL',), ('bD',), ('r',)]:
                    tasks.append((f"CB2b_{side}_{ow[0]}_{bx}_{''.join(vic)}", side, ow, (bx,) + vic, ()))
            # BBpp / NBpp (extra pawn on file ef != bp_f, ef != wp_f)
            for ef in range(8):
                if ef == bp_f or (side == 'a8' and ef == 0) or (side == 'h8' and ef == 7):
                    continue
                for vic in [(), ('n',), ('bL',), ('bD',), ('r',)]:
                    tasks.append((f"CB2p_{side}_{ow[0]}_p{ef}_{''.join(vic)}", side, ow, vic, (ef,)))

    with Pool(14) as pool:
        res = pool.map(build_trapped_white_B, tasks)
    ok = [x for x in res if x is not None]
    out_path = ROOT / "prefixes_P2_cornerB.txt"
    out_path.write_text("\n".join(ok) + "\n")
    print(f"Built {len(ok)}/{len(tasks)} trapped-corner-B prefixes -> {out_path} in {time.time() - t0:.2f}s", flush=True)


if __name__ == "__main__":
    main()
