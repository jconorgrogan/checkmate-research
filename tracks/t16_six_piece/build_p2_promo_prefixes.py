#!/usr/bin/env python3
"""
Generate 100% FIDE-verified White-pawn promotion precursor prefixes for ALL 49
Priority-2 pawnless-winner Bishop inventories (`w=4`, `w=3`, `w=2`):
  - prefixes_P2_w4_promo.txt: {NNN, NNB, NBB, BBB} + P (files 0..7) + {None, n, r}
  - prefixes_P2_w3_promo.txt: {NN, NB, BB} + P (files 0..7) + K+1 + {None, n}
  - prefixes_P2_w2_promo.txt: {N, B} + P (files 0..7) + K+2 + {None, n}
Note: Leaving White's pawn on rank 2 (home square) automatically dominates ALL White pawn
ranks 2..7 on that file (sweep6/finish6 unmoves P7->P6->...->P2 in 5 quiet moves!).
When Black ALSO has a pawn on the SAME file f as White's promoting pawn P7, we additionally
build the passed-P7 prefix (adjacent White pawn captures a Black sac knight onto (f, 7) after
Black pushes (f, 7)->(f, 6))!
"""
import chess
import time
from collections import Counter
from itertools import combinations_with_replacement, combinations
from pathlib import Path
from multiprocessing import Pool

from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes import format_prefix_line
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base
from build_p2_bishop_prefixes import W_BL_FILES, W_BD_FILES, B_BL_FILES, B_BD_FILES, ALL_FILES, pick_file

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def build_promo_task(task):
    """
    task = (label, w_pieces_tuple, wp_file, b_nonp_tuple, b_pawns_tuple, b_doub_or_None)
    Builds a verified prefix with White pieces `w_pieces_tuple`, White pawn on `wp_file`
    (rank 2 if wp_file not in black pawn files, OR passed onto rank 7 via adjacent capture if
    wp_file IS in black pawn files!).
    """
    label, w_pieces, wp_file, b_nonp, b_pawns, b_doub = task
    b_pawn_files = set(b_pawns) if b_doub is None else {b_doub[1]}
    same_file_collision = (wp_file in b_pawn_files)
    # If same_file_collision, White pawn starts on adjacent file adj_f and captures onto (wp_file, 6) [rank 7]!
    if same_file_collision:
        adj_cands = [f for f in (wp_file - 1, wp_file + 1) if 0 <= f <= 7]
        # Prefer adj_f not in b_pawn_files (though even if it is, Pa2->a6xb7 works below pa7!)
        adj_cands.sort(key=lambda f: (1 if f in b_pawn_files else 0, abs(2*f - 7)))
        wp_src_file = adj_cands[0]
    else:
        wp_src_file = wp_file

    w_keep = {chess.square(wp_src_file, 1)}
    b_keep = set()
    promo = []
    ops = []
    used_files = {wp_src_file}

    # 1. Black pawns
    if b_doub is not None:
        src_f, dst_f = b_doub
        b_keep.add(chess.square(src_f, 6))
        b_keep.add(chess.square(dst_f, 6))
        used_files.add(src_f)
        used_files.add(dst_f)
        ops.append(('cap', chess.square(src_f, 6), chess.square(dst_f, 5)))
        need_w_sac = True
        if same_file_collision:
            # Wait: dst_f has pawns on rank 7 and rank 6; to pass P7 above them, need push dst_f:7->6? Can't!
            # Wait: for doubled pawns on dst_f, top pawn can be on rank 6 (e.g. a6, a5), so push (dst_f,6)->(dst_f,5) then (dst_f,7)->(dst_f,6)!
            ops.append(('push', chess.square(dst_f, 5), chess.square(dst_f, 4)))
            ops.append(('push', chess.square(dst_f, 6), chess.square(dst_f, 5)))
    else:
        for f in b_pawns:
            b_keep.add(chess.square(f, 6))
            used_files.add(f)
            if f == wp_file:
                ops.append(('push', chess.square(f, 6), chess.square(f, 5)))
        need_w_sac = False

    # 2. White pieces
    w_free_N, w_free_BL, w_free_BD = True, True, True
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
    if need_w_sac:
        w_need_promo.append('sacN')

    # 3. Black pieces (+ 1 Black sac knight if same_file_collision!)
    b_free_n, b_free_bL, b_free_bD, b_free_q = True, True, True, True
    b_free_r = [chess.A8, chess.H8]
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
    if same_file_collision:
        # Need 1 extra Black knight to sacrifice on (wp_file, 6)
        if b_free_n:
            b_keep.add(chess.G8); b_free_n = False
        else:
            b_need_promo.append('n')

    # 4. Promotion files (disjoint from used_files)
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
        promo.append((chess.WHITE, f, 'n', kind == 'sacN'))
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

        if same_file_collision:
            # March White pawn from (wp_src_file, 1) to (wp_src_file, 5) and capture Black sac knight on (wp_file, 6)!
            moves = list(mvs)
            b = chess.Board()
            for u in moves: b.push(chess.Move.from_uci(u))
            wp_sq = chess.square(wp_src_file, 1)
            wp_pre = chess.square(wp_src_file, 5)
            wp_target = chess.square(wp_file, 6)
            b_knights = [sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.KNIGHT, chess.BLACK)]
            if not b_knights: return None
            sac_bn = b_knights[-1]
            bp_sqs = {sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.PAWN, chess.BLACK)}
            st = Counter()
            done = False
            for _ in range(180):
                color = b.turn
                if color == chess.WHITE and wp_sq == wp_pre and sac_bn == wp_target:
                    m = chess.Move(wp_sq, wp_target)
                    if b.is_legal(m):
                        b.push(m)
                        if not b.is_checkmate() and not b.is_stalemate():
                            moves.append(m.uci()); done = True; break
                        b.pop()
                chosen = None
                if color == chess.WHITE and wp_sq != wp_pre:
                    m = chess.Move(wp_sq, wp_sq + 8)
                    if b.is_legal(m):
                        b.push(m); ok = not b.is_checkmate() and not b.is_stalemate(); b.pop()
                        if ok: chosen = m; wp_sq += 8
                elif color == chess.BLACK and sac_bn != wp_target:
                    forb = set(b.piece_map().keys()) - {sac_bn}
                    path = knight_path(sac_bn, wp_target, forb)
                    if path and len(path) >= 2:
                        m = chess.Move(sac_bn, path[1])
                        if b.is_legal(m):
                            if path[1] == wp_target and wp_sq == wp_pre:
                                b.push(m); ok = chess.Move(wp_sq, wp_target) in b.legal_moves; b.pop()
                                if ok: chosen = m; sac_bn = m.to_square
                            elif not b.gives_check(m):
                                b.push(m); ok = not b.is_checkmate() and not b.is_stalemate(); b.pop()
                                if ok: chosen = m; sac_bn = m.to_square
                if chosen is None:
                    blk = {wp_target} | {chess.square(wp_src_file, r) for r in range(chess.square_rank(wp_sq)+1, 6)}
                    best = None; best_sc = (10**9,)
                    for m in b.legal_moves:
                        if b.is_capture(m) or m.from_square in bp_sqs or m.from_square == wp_sq: continue
                        if m.from_square == sac_bn and wp_sq == wp_pre: continue
                        b.push(m)
                        ok = not b.is_checkmate() and not b.is_stalemate() and not b.is_fivefold_repetition()
                        rep = st[b.board_fen() + (" w" if b.turn else " b")]
                        chk = 1 if b.is_check() else 0
                        b.pop()
                        if not ok: continue
                        sc = (rep, chk, 1 if m.to_square in blk else 0, 0 if m.from_square in blk else 1)
                        if sc < best_sc: best_sc = sc; best = m
                    if best is None: return None
                    if best.from_square == sac_bn: sac_bn = best.to_square
                    chosen = best
                b.push(chosen); moves.append(chosen.uci())
                st[b.board_fen() + (" w" if b.turn else " b")] += 1
            if not done: return None
            mvs = moves

        vb = verify_fide_game(mvs)
        if vb.halfmove_clock > 48 or vb.castling_rights != 0 or vb.ep_square is not None:
            return None
        return format_prefix_line(label, mvs)
    except Exception:
        return None


def all_w_sub(k):
    """All sorted multisets of length k from {'N', 'BL', 'BD'} (INCLUDING all-N, since NNN+P promotes to NNNB!)."""
    return list(combinations_with_replacement(['N', 'BL', 'BD'], k))


def gen_w4_promo():
    tasks = []
    for wc in all_w_sub(3):
        wlbl = "".join(wc)
        for wf in range(8):
            tasks.append((f"P4_{wlbl}_P{wf}", wc, wf, (), (), None))
            tasks.append((f"P4_{wlbl}_P{wf}_n", wc, wf, ('n',), (), None))
            tasks.append((f"P4_{wlbl}_P{wf}_r", wc, wf, ('r',), (), None))
    return tasks


def gen_w3_promo():
    tasks = []
    b_singles = [((), (f,)) for f in range(8)] + [((p,), ()) for p in ('n', 'bL', 'bD', 'r', 'q')]
    for wc in all_w_sub(2):
        wlbl = "".join(wc)
        for wf in range(8):
            for bn, bp in b_singles:
                blbl = "".join(bn) + (f"p{bp[0]}" if bp else "")
                tasks.append((f"P3_{wlbl}_P{wf}_{blbl}", wc, wf, bn, bp, None))
                tasks.append((f"P3_{wlbl}_P{wf}_{blbl}_n", wc, wf, bn + ('n',), bp, None))
    return tasks


def gen_w2_promo():
    tasks = []
    b_pairs = []
    for f1, f2 in combinations(range(8), 2):
        b_pairs.append(((), (f1, f2), None))
    for dst in range(8):
        src = dst + 1 if dst < 7 else dst - 1
        b_pairs.append(((), (), (src, dst)))
    for f in range(8):
        for p in ('n', 'bL', 'bD', 'r', 'q'):
            b_pairs.append(((p,), (f,), None))
    for p1, p2 in combinations_with_replacement(['n', 'bL', 'bD', 'r', 'q'], 2):
        b_pairs.append(((p1, p2), (), None))

    for wc in all_w_sub(1):  # N, BL, BD (N+P promotes to NB; B+P promotes to BB or NB!)
        wlbl = "".join(wc)
        for wf in range(8):
            for bn, bp, bd in b_pairs:
                blbl = "".join(bn) + ("".join(f"p{f}" for f in bp)) + (f"d{bd[1]}" if bd else "")
                tasks.append((f"P2_{wlbl}_P{wf}_{blbl}", wc, wf, bn, bp, bd))
                tasks.append((f"P2_{wlbl}_P{wf}_{blbl}_n", wc, wf, bn + ('n',), bp, bd))
    return tasks


def run_batch(name, tasks, out_name):
    t0 = time.time()
    with Pool(14) as pool:
        res = pool.map(build_promo_task, tasks)
    ok = [x for x in res if x is not None]
    fail = len(tasks) - len(ok)
    out_path = ROOT / out_name
    out_path.write_text("\n".join(ok) + "\n")
    print(f"{name}: {len(ok)}/{len(tasks)} built ({fail} failed) -> {out_name} in {time.time() - t0:.2f}s", flush=True)


def main():
    run_batch("P2 w=4 promo", gen_w4_promo(), "prefixes_P2_w4_promo.txt")
    run_batch("P2 w=3 promo", gen_w3_promo(), "prefixes_P2_w3_promo.txt")
    run_batch("P2 w=2 promo", gen_w2_promo(), "prefixes_P2_w2_promo.txt")


if __name__ == "__main__":
    main()
