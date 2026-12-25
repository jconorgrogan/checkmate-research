#!/usr/bin/env python3
"""
Build the final ~40 trapped-corner-king passed-P7 prefixes (`prefixes_KRQ_closure2.txt`)
to knock out the corner-trapped king cases in the remaining 30 KR and 55 KQ residuals:
  - Black kh8 parked on h8 BEFORE White pawn moves/captures onto h7 or f7 (for 5KQk/..., 5KRk/6pp/...)
  - Black ka8 parked on a8 BEFORE White pawn moves/captures onto a7 or c7 (for kQK5/..., kRK5/pp6/...)
  - White Kh8 parked on h8 BEFORE White pawn moves onto h7 (for 5kRK/4ppp1, 5kRK/4bpp1)
  - Pg7+(pf7,pg6,bL)+n and Pb7+(pb6,pc7,bD)+n (for 3k1Rb1/5p2/3K2p1, 1bR1k3/2p5/1p2K3)
"""
import chess
import time
from collections import Counter
from pathlib import Path

from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes import format_prefix_line
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def build_p7_with_parked_king(w_keep, b_keep, promo, ops, wp_src, wp_target_sq,
                              park_color=None, park_sq=None):
    """
    1. Run build_keep_orig_bishop_base + extend_clean.
    2. First march wp_src to wp_pre (rank 6) AND park park_color's king on park_sq
       (if specified) BEFORE making the final pawn move/capture onto wp_target_sq!
    3. If same_file: push wp_pre -> wp_target_sq while park_color's king sits on park_sq!
       If adjacent file: jump sac_bn onto wp_target_sq and capture wp_pre x wp_target_sq!
    """
    base_mvs, b0 = build_keep_orig_bishop_base(set(w_keep), set(b_keep))
    if b0.castling_rights != 0:
        for _ in range(4):
            if b0.castling_rights == 0:
                break
            ch = next(m for m in b0.legal_moves
                      if m.from_square not in w_keep and m.from_square not in b_keep
                      and not b0.is_capture(m) and not b0.gives_check(m))
            b0.push(ch)
            base_mvs.append(ch.uci())

    mvs, b = extend_clean(base_mvs, promo, ops, 0)
    if mvs is None:
        return None

    b = chess.Board()
    moves = list(mvs)
    for u in moves:
        b.push(chess.Move.from_uci(u))

    wp_sq = wp_src
    same_file = (chess.square_file(wp_src) == chess.square_file(wp_target_sq))
    wp_pre = (wp_target_sq - 8) if same_file else (chess.square_file(wp_src) + 40)

    sac_bn = None
    if not same_file:
        b_knights = [sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.KNIGHT, chess.BLACK)]
        if not b_knights:
            return None
        sac_bn = b_knights[-1]

    bp_sqs = {sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.PAWN, chess.BLACK)}

    # Waypoints to route king onto park_sq (h8 or a8) around rank-7 pawns!
    def get_waypoints(sq):
        if sq == chess.H8:
            return [chess.D8, chess.E8, chess.F8, chess.G8, chess.H8]
        if sq == chess.A8:
            return [chess.E8, chess.D8, chess.C8, chess.B8, chess.A8]
        return [sq]

    waypoints = get_waypoints(park_sq) if park_sq is not None else []
    wp_stage = 0

    def dist(a, c):
        return max(abs(chess.square_file(a) - chess.square_file(c)),
                   abs(chess.square_rank(a) - chess.square_rank(c)))

    def opp_has_safe(board):
        if board.is_checkmate() or board.is_stalemate():
            return False
        for om in board.legal_moves:
            if board.is_capture(om):
                continue
            if board.piece_at(om.from_square).piece_type == chess.PAWN:
                continue
            return True
        return False

    st = Counter()
    done = False
    for step in range(240):
        if wp_sq == wp_target_sq:
            done = True
            break
        if len(moves) > 320:
            return None
        color = b.turn
        king_parked = (park_sq is None) or (b.king(park_color) == park_sq)

        # Update king waypoint
        if park_sq is not None and not king_parked:
            pk = b.king(park_color)
            if park_sq == chess.H8 and chess.square_rank(pk) == 7 and chess.square_file(pk) >= 3:
                for idx, s in enumerate(waypoints):
                    if chess.square_file(s) > chess.square_file(pk):
                        wp_stage = idx
                        break
            elif park_sq == chess.A8 and chess.square_rank(pk) == 7 and chess.square_file(pk) <= 4:
                for idx, s in enumerate(waypoints):
                    if chess.square_file(s) < chess.square_file(pk):
                        wp_stage = idx
                        break
            while wp_stage < len(waypoints) - 1 and pk == waypoints[wp_stage]:
                wp_stage += 1

        chosen = None

        # Final move onto wp_target_sq ONLY when king_parked!
        if king_parked and color == chess.WHITE and wp_sq == wp_pre:
            if same_file:
                m = chess.Move(wp_sq, wp_target_sq)
                if b.is_legal(m):
                    b.push(m)
                    if not b.is_checkmate() and not b.is_stalemate():
                        moves.append(m.uci())
                        wp_sq = wp_target_sq
                        done = True
                        break
                    b.pop()
            elif sac_bn == wp_target_sq:
                m = chess.Move(wp_sq, wp_target_sq)
                if b.is_legal(m):
                    b.push(m)
                    if not b.is_checkmate() and not b.is_stalemate():
                        moves.append(m.uci())
                        wp_sq = wp_target_sq
                        done = True
                        break
                    b.pop()

        # Priority 1: Advance White pawn up to wp_pre (still rank 6, does NOT trap king!)
        if color == chess.WHITE and wp_sq != wp_pre:
            m = chess.Move(wp_sq, wp_sq + 8)
            if b.is_legal(m):
                b.push(m)
                ok = opp_has_safe(b) and not b.is_fivefold_repetition()
                b.pop()
                if ok:
                    chosen = m
                    wp_sq += 8

        # Priority 2: Route park_color king to park_sq!
        if chosen is None and not king_parked and color == park_color:
            cur_goal = waypoints[wp_stage]
            best = None
            best_sc = (10**9,)
            for m in b.legal_moves:
                if b.is_capture(m):
                    continue
                if b.piece_at(m.from_square).piece_type != chess.KING:
                    continue
                b.push(m)
                ok = opp_has_safe(b) and not b.is_fivefold_repetition()
                key = b.board_fen() + (" w" if b.turn else " b")
                rep = st[key]
                b.pop()
                if not ok:
                    continue
                pen = 0
                if park_sq == chess.H8 and cur_goal == chess.D8 and chess.square_file(m.to_square) >= 5 and chess.square_rank(m.to_square) <= 5:
                    pen = 4
                if park_sq == chess.A8 and cur_goal == chess.E8 and chess.square_file(m.to_square) <= 2 and chess.square_rank(m.to_square) <= 5:
                    pen = 4
                sc = (rep, dist(m.to_square, cur_goal) + pen, dist(m.to_square, park_sq))
                if sc < best_sc:
                    best_sc = sc
                    best = m
            if best is not None:
                chosen = best

        # Priority 3: Once king is parked & wp_sq == wp_pre, bring sac_bn to wp_target_sq!
        if chosen is None and not same_file and king_parked and wp_sq == wp_pre and color == chess.BLACK and sac_bn != wp_target_sq:
            forb = set(b.piece_map().keys()) - {sac_bn}
            path = knight_path(sac_bn, wp_target_sq, forb)
            if path and len(path) >= 2:
                m = chess.Move(sac_bn, path[1])
                if b.is_legal(m):
                    if path[1] == wp_target_sq:
                        b.push(m)
                        ok = chess.Move(wp_sq, wp_target_sq) in b.legal_moves
                        b.pop()
                        if ok:
                            chosen = m
                            sac_bn = m.to_square
                    elif not b.gives_check(m):
                        b.push(m)
                        ok = opp_has_safe(b) and not b.is_fivefold_repetition()
                        b.pop()
                        if ok:
                            chosen = m
                            sac_bn = m.to_square

        # Priority 4: Waiting / clearing move (DO NOT move parked king off park_sq!)
        if chosen is None:
            blk = {wp_target_sq}
            if wp_sq != wp_pre:
                for r in range(chess.square_rank(wp_sq) + 1, chess.square_rank(wp_pre) + 1):
                    blk.add(chess.square(chess.square_file(wp_sq), r))
            if not king_parked:
                blk |= set(waypoints)
            # Also keep opponent king away from park_sq and waypoints!
            opp_avoid = set(waypoints) | ({chess.G8, chess.H7, chess.G7} if park_sq == chess.H8 else ({chess.B8, chess.A7, chess.B7} if park_sq == chess.A8 else set()))

            best = None
            best_sc = (10**9,)
            for m in b.legal_moves:
                if b.is_capture(m):
                    continue
                if m.from_square in bp_sqs or m.from_square == wp_sq:
                    continue
                if king_parked and park_sq is not None and color == park_color and m.from_square == park_sq:
                    continue
                if sac_bn is not None and m.from_square == sac_bn and king_parked and wp_sq == wp_pre:
                    continue
                if b.gives_check(m):
                    continue
                b.push(m)
                ok = opp_has_safe(b) and not b.is_fivefold_repetition()
                key = b.board_fen() + (" w" if b.turn else " b")
                rep = st[key]
                b.pop()
                if not ok:
                    continue
                on_blk = 1 if m.to_square in blk else 0
                was_blk = 1 if m.from_square in blk else 0
                # If this is the OTHER king, pull it away from rank 7/8!
                is_other_king = (b.piece_at(m.from_square).piece_type == chess.KING and color != park_color)
                other_pen = (1 if m.to_square in opp_avoid else 0) if is_other_king else 0
                pref_center = (abs(chess.square_rank(m.to_square) - 2) + abs(chess.square_file(m.to_square) - 3))
                sc = (rep, on_blk, other_pen, 0 if was_blk else 1, pref_center)
                if sc < best_sc:
                    best_sc = sc
                    best = m
            if best is None:
                # Fallback allowing check or moving sac_bn (still never moving parked king if avoidable)
                for allow_park_move in (False, True):
                    for m in b.legal_moves:
                        if b.is_capture(m) or m.from_square in bp_sqs or m.from_square == wp_sq:
                            continue
                        if not allow_park_move and king_parked and park_sq is not None and color == park_color and m.from_square == park_sq:
                            continue
                        b.push(m)
                        ok = not b.is_checkmate() and not b.is_stalemate() and not b.is_fivefold_repetition()
                        key = b.board_fen() + (" w" if b.turn else " b")
                        rep = st[key]
                        b.pop()
                        if not ok:
                            continue
                        sc = (rep, 1 if m.to_square in blk else 0)
                        if sc < best_sc:
                            best_sc = sc
                            best = m
                    if best is not None:
                        break
            if best is None:
                return None
            if sac_bn is not None and best.from_square == sac_bn:
                sac_bn = best.to_square
            chosen = best

        b.push(chosen)
        moves.append(chosen.uci())
        st[b.board_fen() + (" w" if b.turn else " b")] += 1

    if not done:
        return None
    if park_sq is not None and b.king(park_color) != park_sq:
        return None
    try:
        vb = verify_fide_game(moves)
    except AssertionError as e:
        print(f"  verify failed: {e} fen={b.fen()}")
        return None
    if vb.halfmove_clock > 48 or vb.castling_rights != 0 or vb.ep_square is not None:
        return None
    return moves, vb


def main():
    t0 = time.time()
    tasks = []

    # 1. KR 5KRk/6pp/.../5p2 (Pf7 + pf6,pg7,ph7 + kh8 on h8!) & kRK5/pp6/.../2p5 & /p7 (Pc7 + ka8 on a8!)
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        bn_vl = {chess.G8} if vic == 'n' else {chess.H8}
        tasks.append((f"PK_Pf7_f6g7h7_kh8_{vic}",
                      {chess.E2}, {chess.F7, chess.G7, chess.H7, chess.C7} | bn_v,
                      [(chess.BLACK, 2, 'n', False)], [('push', chess.F7, chess.F6)],
                      chess.E2, chess.F7, chess.BLACK, chess.H8))
        tasks.append((f"PK_Pc7_a7b7c6_ka8_{vic}",
                      {chess.D2}, {chess.A7, chess.B7, chess.C7, chess.F7} | bn_vl,
                      [(chess.BLACK, 5, 'n', False)], [('push', chess.C7, chess.C6)],
                      chess.D2, chess.C7, chess.BLACK, chess.A8))
        tasks.append((f"PK_Pc7_a7a5b7_ka8_{vic}",
                      {chess.C2, chess.D2, chess.E2}, {chess.A7, chess.B7, chess.C7} | bn_vl,
                      [(chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True)],
                      [('cap', chess.C7, chess.B6), ('cap', chess.B6, chess.A5)],
                      chess.C2, chess.C7, chess.BLACK, chess.A8))

    # 2. KR 5KRk/5p1p/6p1 (Pg7 + pf7,pg6,ph7 + kh8 on h8!) & kRK5/p1p5/1p6 (Pb7 + pa7,pb6,pc7 + ka8 on a8!)
    for vic in (None, 'n'):
        bn_v = {chess.G8} if vic == 'n' else set()
        tasks.append((f"PK_Pg7_f7g6h7_kh8_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.H7, chess.C7} | bn_v,
                      [(chess.BLACK, 2, 'n', False)], [('push', chess.G7, chess.G6)],
                      chess.H2, chess.G7, chess.BLACK, chess.H8))
        tasks.append((f"PK_Pb7_a7b6c7_ka8_{vic}",
                      {chess.A2}, {chess.A7, chess.B7, chess.C7, chess.F7} | bn_v,
                      [(chess.BLACK, 5, 'n', False)], [('push', chess.B7, chess.B6)],
                      chess.A2, chess.B7, chess.BLACK, chess.A8))

    # 3. KR 5kRK/4ppp1 & 5kRK/4bpp1 (Ph7 + Kh8 on h8!)
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        tasks.append((f"PK_Ph7_efg_Kh8_{vic}",
                      {chess.H2}, {chess.E7, chess.F7, chess.G7} | bn_v,
                      [], [], chess.H2, chess.H7, chess.WHITE, chess.H8))
        tasks.append((f"PK_Ph7_fg_bL_Kh8_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.C8} | bn_v,
                      [], [], chess.H2, chess.H7, chess.WHITE, chess.H8))
        tasks.append((f"PK_Ph7_fg_bD_Kh8_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.F8} | bn_v,
                      [], [], chess.H2, chess.H7, chess.WHITE, chess.H8))

    # 4. KR 3k1Rb1/5p2/3K2p1 (Pg7 + pf7,pg6,bL + n) & 1bR1k3/2p5/1p2K3 (Pb7 + pb6,pc7,bD + n)
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        bn_vl = {chess.G8} if vic == 'n' else {chess.H8}
        tasks.append((f"PK_Pg7_f7g6_bL_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.C8, chess.D7} | bn_v,
                      [(chess.BLACK, 3, 'n', False)], [('push', chess.G7, chess.G6)],
                      chess.H2, chess.G7, None, None))
        tasks.append((f"PK_Pb7_b6c7_bD_{vic}",
                      {chess.A2}, {chess.B7, chess.C7, chess.F8, chess.E7} | bn_vl,
                      [(chess.BLACK, 4, 'n', False)], [('push', chess.B7, chess.B6)],
                      chess.A2, chess.B7, None, None))

    # 5. KQ 5KQk/... (Ph7 + kh8 on h8!) & kQK5/... (Pa7 + ka8 on a8!)
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        bn_vl = {chess.G8} if vic == 'n' else {chess.H8}

        # Qppp:
        tasks.append((f"PK_Ph7_c7f7g7_kh8_{vic}",
                      {chess.H2}, {chess.C7, chess.F7, chess.G7} | bn_v,
                      [], [], chess.H2, chess.H7, chess.BLACK, chess.H8))
        tasks.append((f"PK_Ph7_f7g7h6_kh8_{vic}",
                      {chess.G2}, {chess.F7, chess.G7, chess.H7, chess.C7} | bn_v,
                      [(chess.BLACK, 2, 'n', False)], [('push', chess.H7, chess.H6)],
                      chess.G2, chess.H7, chess.BLACK, chess.H8))
        tasks.append((f"PK_Pa7_a6b7c7_ka8_{vic}",
                      {chess.B2}, {chess.A7, chess.B7, chess.C7, chess.F7} | bn_vl,
                      [(chess.BLACK, 5, 'n', False)], [('push', chess.A7, chess.A6)],
                      chess.B2, chess.A7, chess.BLACK, chess.A8))

        # Qppn:
        if vic == 'n':
            b_r = {chess.G7, chess.H7, chess.G8, chess.D7, chess.C7}
            pr_r = [(chess.BLACK, 3, 'n', False), (chess.BLACK, 2, 'n', False)]
            b_l = {chess.A7, chess.B7, chess.G8, chess.E7, chess.F7}
            pr_l = [(chess.BLACK, 4, 'n', False), (chess.BLACK, 5, 'n', False)]
        else:
            b_r = {chess.G7, chess.H7, chess.G8, chess.A8, chess.C7}
            pr_r = [(chess.BLACK, 2, 'n', False)]
            b_l = {chess.A7, chess.B7, chess.G8, chess.H8, chess.F7}
            pr_l = [(chess.BLACK, 5, 'n', False)]
        tasks.append((f"PK_Ph7_g7h6_n_kh8_{vic}",
                      {chess.G2}, b_r, pr_r, [('push', chess.H7, chess.H6)],
                      chess.G2, chess.H7, chess.BLACK, chess.H8))
        tasks.append((f"PK_Pa7_a6b7_n_ka8_{vic}",
                      {chess.B2}, b_l, pr_l, [('push', chess.A7, chess.A6)],
                      chess.B2, chess.A7, chess.BLACK, chess.A8))

        # Qppb:
        for bsq, blbl in [(chess.C8, 'bL'), (chess.F8, 'bD')]:
            tasks.append((f"PK_Ph7_g7h6_{blbl}_kh8_{vic}",
                          {chess.G2}, {chess.G7, chess.H7, bsq, chess.C7} | bn_v,
                          [(chess.BLACK, 2, 'n', False)], [('push', chess.H7, chess.H6)],
                          chess.G2, chess.H7, chess.BLACK, chess.H8))
            tasks.append((f"PK_Pa7_a6b7_{blbl}_ka8_{vic}",
                          {chess.B2}, {chess.A7, chess.B7, bsq, chess.F7} | bn_vl,
                          [(chess.BLACK, 5, 'n', False)], [('push', chess.A7, chess.A6)],
                          chess.B2, chess.A7, chess.BLACK, chess.A8))
            tasks.append((f"PK_Ph7_e7g7_{blbl}_kh8_{vic}",
                          {chess.H2}, {chess.E7, chess.G7, bsq} | bn_v,
                          [], [], chess.H2, chess.H7, chess.BLACK, chess.H8))
            tasks.append((f"PK_Pa7_b7d7_{blbl}_ka8_{vic}",
                          {chess.A2}, {chess.B7, chess.D7, bsq} | bn_vl,
                          [], [], chess.A2, chess.A7, chess.BLACK, chess.A8))

    out = []
    ok = fail = 0
    for name, w_keep, b_keep, promo, ops, wp_src, wp_target, pc, psq in tasks:
        res = build_p7_with_parked_king(w_keep, b_keep, promo, ops, wp_src, wp_target, pc, psq)
        if res is not None:
            mvs, vb = res
            out.append(format_prefix_line(name, mvs))
            ok += 1
        else:
            print(f"  FAILED: {name}", flush=True)
            fail += 1

    out_path = ROOT / "prefixes_KRQ_closure2.txt"
    out_path.write_text("\n".join(out) + "\n")
    print(f"Built {ok} ok, {fail} failed -> {out_path} in {time.time() - t0:.2f}s", flush=True)


if __name__ == "__main__":
    main()
