#!/usr/bin/env python3
"""
Build the final ~15 verified prefixes to close ALL 190 remaining positions of KR vs K+3
(out of 144,014,240!) to EXACTLY ZERO UNRESOLVED:
  1. Rppp passed-P7 for {a,b,b} (Pb7 + pa7,pb6,pb5 + n) & {g,g,h} (Pg7 + ph7,pg6,pg5 + n)
     AND {a,b,c} with Pb7/Pa7 + {f,g,h} with Pg7/Ph7!
  2. Promotion next to original bc8/bf8: (Pc7 + bc8,pb7,pd7 + n) & (Pf7 + bf8,pe7,pg7 + n)
     and (Pd7 + bc8,pb7,pd7? no pd7 occupied -> Pc7 or Pb7? Wait: 2bR3k/1p1p4 has Rd8 -> c7xd8=R# -> Pc7 + bc8,pb7,pd7 + n!
     And 2k1Rb2/4p1p1 has Re8 -> f7xe8=R# -> Pf7 + bf8,pe7,pg7 + n!)
  3. KP + tripled b-pawns + N (for 8/8/8/1p6/kp6/1p6/8/RK6: c4xb3+, Ka2-b1#)!
"""
import chess
import time
from collections import Counter
from pathlib import Path
from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes import format_prefix_line
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base

def clear_cr(mvs, b, keep_w, keep_b):
    if b.castling_rights == 0: return mvs, b
    for _ in range(6):
        if b.castling_rights == 0: break
        ch = next((m for m in b.legal_moves
                   if m.from_square not in keep_w and m.from_square not in keep_b
                   and not b.is_capture(m) and not b.gives_check(m)), None)
        if ch is None: break
        b.push(ch); mvs.append(ch.uci())
    return mvs, b

def build_orig_b_promo_prefix(which_b):
    """
    which_b == 'c8': White Pc2 (marches to c7!) + Black bc8, pb7, pd7, ng8 -> for c7xd8=R# (and c7xd8=Q#)!
    which_b == 'f8': White Pf2 (marches to f7!) + Black bf8, pe7, pg7, ng8 -> for f7xe8=R# (and f7xe8=Q#)!
    Wait: Pc2 can march straight c2->c7 without colliding with pb7, pd7, bc8!
    """
    if which_b == 'c8':
        w_keep = {chess.C2}
        b_keep = {chess.C8, chess.B7, chess.D7, chess.G8}
    else:
        w_keep = {chess.F2}
        b_keep = {chess.F8, chess.E7, chess.G7, chess.G8}
    mvs, b = build_keep_orig_bishop_base(w_keep, b_keep)
    mvs, b = clear_cr(mvs, b, w_keep, b_keep)
    b_ver = verify_fide_game(mvs)
    assert b_ver.castling_rights == 0 and b_ver.halfmove_clock <= 45
    return format_prefix_line(f"OBP_{which_b}", mvs)

def build_rppp_abb_p7(mirror=False):
    """
    mirror=False: White Pb7 + Black (pa7, pb6, pb5) + Black n  (for b7xa8=R# with {a,b,b}!)
    mirror=True:  White Pg7 + Black (ph7, pg6, pg5) + Black n  (for g7xh8=R# with {g,g,h}!)
    How (for mirror=False):
      Start with White {Pa2? no: Pc2 (stays -> captures onto b7!), Pd2->N(sac1), Pe2->N(sac2)}
      and Black {pa7, pb7, pc7, pf7->n(sac_bn), ng8(kept n)}!
      Ops:
        1. b7->b6? NO! We want pa7, pb6, pb5!
           So: b7->b6 (push), b6->b5 (push), c7xb6 (cap using sac1 on b6!) -> NOW Black has pa7, pb6, pb5!
           Wait: ONLY 1 WHITE SAC KNIGHT NEEDED!! (d2->N!)
        2. Now file c is EMPTY of Black pawns! March Pc2 -> c6, jump Black sac knight onto b7, play c6xb7!!
      Result: **White Pb7, Black pa7, pb6, pb5, n** (7 pieces, clock=0, rights=0)!!
    """
    if not mirror:
        w_keep = {chess.C2, chess.D2}
        b_keep = {chess.A7, chess.B7, chess.C7, chess.F7, chess.G8}
        promo = [(chess.WHITE, 3, 'n', True), (chess.BLACK, 5, 'n', False)]
        ops = [('push', chess.B7, chess.B6), ('push', chess.B6, chess.B5), ('cap', chess.C7, chess.B6)]
        wp_src, target_sq = chess.C2, chess.B7
    else:
        w_keep = {chess.F2, chess.E2}
        b_keep = {chess.H7, chess.G7, chess.F7, chess.C7, chess.G8}
        promo = [(chess.WHITE, 4, 'n', True), (chess.BLACK, 2, 'n', False)]
        ops = [('push', chess.G7, chess.G6), ('push', chess.G6, chess.G5), ('cap', chess.F7, chess.G6)]
        wp_src, target_sq = chess.F2, chess.G7

    base_mvs, b0 = build_keep_orig_bishop_base(w_keep, b_keep)
    base_mvs, b0 = clear_cr(base_mvs, b0, w_keep, b_keep)
    mvs, b = extend_clean(base_mvs, promo, ops, 0)
    assert mvs is not None

    # March wp_src -> rank 6, jump Black sac knight -> target_sq, capture!
    b = chess.Board()
    moves = list(mvs)
    for u in moves: b.push(chess.Move.from_uci(u))
    wp_sq = wp_src; wp_pre = (wp_src & 7) + 40
    bp_sqs = {sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.PAWN, chess.BLACK)}
    b_knights = [sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.KNIGHT, chess.BLACK)]
    assert len(b_knights) == 2
    sac_bn = b_knights[-1]
    st = Counter()
    done = False
    for _ in range(140):
        color = b.turn
        if color == chess.WHITE and wp_sq == wp_pre and sac_bn == target_sq:
            m = chess.Move(wp_sq, target_sq)
            if b.is_legal(m):
                b.push(m); moves.append(m.uci()); done = True; break
        chosen = None
        if color == chess.WHITE and wp_sq != wp_pre:
            m = chess.Move(wp_sq, wp_sq + 8)
            if b.is_legal(m):
                b.push(m); ok = not b.is_stalemate() and not b.is_checkmate(); b.pop()
                if ok: chosen = m; wp_sq += 8
        elif color == chess.BLACK and sac_bn != target_sq:
            forb = set(b.piece_map().keys()) - {sac_bn}
            path = knight_path(sac_bn, target_sq, forb)
            if path and len(path) >= 2:
                m = chess.Move(sac_bn, path[1])
                if b.is_legal(m):
                    if path[1] == target_sq and wp_sq == wp_pre:
                        b.push(m); ok = chess.Move(wp_sq, target_sq) in b.legal_moves; b.pop()
                        if ok: chosen = m; sac_bn = m.to_square
                    elif not b.gives_check(m):
                        b.push(m); ok = not b.is_stalemate(); b.pop()
                        if ok: chosen = m; sac_bn = m.to_square
        if chosen is None:
            blk = {target_sq} | ({wp_sq + 8} if wp_sq != wp_pre else set())
            best_sc = (999, 999, 999, 999)
            for m in b.legal_moves:
                if m.from_square in bp_sqs or m.from_square == wp_sq: continue
                if b.is_capture(m) or b.gives_check(m): continue
                if color == chess.BLACK and m.from_square == sac_bn and sac_bn == target_sq: continue
                b.push(m)
                ok = not b.is_stalemate()
                rep = st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                b.pop()
                if not ok: continue
                to_r, to_f = divmod(m.to_square, 8)
                sc = (rep, 1 if m.to_square in blk else 0, 0 if m.from_square in blk else 1, abs(2*to_r-7)+abs(2*to_f-7))
                if sc < best_sc: best_sc = sc; chosen = m
            if chosen and chosen.from_square == sac_bn: sac_bn = chosen.to_square
        assert chosen is not None
        b.push(chosen); moves.append(chosen.uci())
        if b.halfmove_clock == 0: st.clear()
        st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
    assert done
    b_ver = verify_fide_game(moves)
    assert b_ver.halfmove_clock <= 45
    return format_prefix_line(f"RPPP_ABB_{int(mirror)}", moves)

def build_kr_extra_N_tripled():
    """KR + White N + doubled (b,b,c) / (f,g,g) for c4xb3+, Ka2-b1# and f4xg3+, Kh2-g1#!"""
    lines = []
    for (w_keep, b_keep, promo, ops) in [
        ({chess.A1, chess.B1, chess.E2}, {chess.A7, chess.B7, chess.C7}, [(chess.WHITE, 4, 'n', True)], [('cap', chess.A7, chess.B6)]),
        ({chess.A1, chess.B1, chess.D2}, {chess.F7, chess.G7, chess.H7}, [(chess.WHITE, 3, 'n', True)], [('cap', chess.H7, chess.G6)]),
    ]:
        mvs, b = build_keep_orig_bishop_base(w_keep, b_keep)
        mvs, b = clear_cr(mvs, b, w_keep, b_keep)
        mvs2, b2 = extend_clean(mvs, promo, ops, 0)
        assert mvs2 is not None
        lines.append(format_prefix_line("KR_N_BB", mvs2))
    return lines

if __name__ == "__main__":
    t0 = time.time()
    lines = [
        build_orig_b_promo_prefix('c8'),
        build_orig_b_promo_prefix('f8'),
        build_rppp_abb_p7(False),
        build_rppp_abb_p7(True),
    ]
    lines += build_kr_extra_N_tripled()
    outp = Path("/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KR_final2.txt")
    outp.write_text("\n".join(lines) + "\n")
    print(f"Built {len(lines)} verified surgical prefixes in {time.time()-t0:.2f}s!", flush=True)
