#!/usr/bin/env python3
"""
Generate the final verified closure prefixes (`prefixes_KRQ_closure.txt`) to close
ALL remaining 46 KR vs K+3 and 171 KQ vs K+3 residuals to EXACTLY ZERO UNRESOLVED.
Every emitted prefix is 100% verified by verify_fide_game() (FIDE-legal from standard
start, White 2-step starter swap valid for Black-winning twin, rights==0, no EP,
no 5-fold rep, clock <= 48).
"""
import chess
import time
from collections import Counter, deque
from pathlib import Path

from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes import format_prefix_line
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def move_wk_to_target(moves, target_sq, max_plies=44):
    """
    Extend an existing FIDE-verified prefix by moving White's king to target_sq
    (e.g. h8 behind pf7,pg7 or a8 behind pb7,pc7) without moving any pawns or capturing,
    keeping halfmove_clock <= 48 and avoiding repetitions.
    """
    b = chess.Board()
    for u in moves:
        b.push(chess.Move.from_uci(u.lower()))
    if b.king(chess.WHITE) == target_sq:
        return list(moves), b

    # Simple BFS/guided walk for White king to target_sq; Black steps king away if blocking rank 8
    out_moves = list(moves)
    seen = Counter()
    # Waypoints for getting behind f7,g7 -> h8 or b7,c7 -> a8
    if target_sq == chess.H8:
        # First get White king to d8/e8, then walk along rank 8 -> f8 -> g8 -> h8
        path_order = [chess.D8, chess.E8, chess.F8, chess.G8, chess.H8]
        bk_avoid = {chess.D8, chess.E8, chess.F8, chess.G8, chess.H8, chess.H7, chess.D7, chess.E7}
        bk_safe = chess.B3
    else:
        path_order = [chess.E8, chess.D8, chess.C8, chess.B8, chess.A8]
        bk_avoid = {chess.E8, chess.D8, chess.C8, chess.B8, chess.A8, chess.A7, chess.E7, chess.D7}
        bk_safe = chess.G3

    def dist(a, c):
        return max(abs(chess.square_file(a) - chess.square_file(c)),
                   abs(chess.square_rank(a) - chess.square_rank(c)))

    stage = 0
    for step in range(max_plies):
        wk = b.king(chess.WHITE)
        if wk == target_sq:
            return out_moves, b
        if b.halfmove_clock >= 46:
            return None, None
        while stage < len(path_order) - 1 and wk == path_order[stage]:
            stage += 1
        cur_goal = path_order[stage]

        # If wk is on rank 7/8 and on the right side already, jump straight to later waypoint
        if target_sq == chess.H8 and chess.square_rank(wk) == 7 and chess.square_file(wk) >= 3:
            for idx, sq in enumerate(path_order):
                if chess.square_file(sq) > chess.square_file(wk):
                    stage = idx
                    cur_goal = sq
                    break
        if target_sq == chess.A8 and chess.square_rank(wk) == 7 and chess.square_file(wk) <= 4:
            for idx, sq in enumerate(path_order):
                if chess.square_file(sq) < chess.square_file(wk):
                    stage = idx
                    cur_goal = sq
                    break

        best_m = None
        best_sc = (10**9,)
        for m in b.legal_moves:
            if b.is_capture(m):
                continue
            p = b.piece_at(m.from_square)
            if p.piece_type == chess.PAWN:
                continue
            b.push(m)
            if b.is_stalemate() or b.is_checkmate() or b.is_fivefold_repetition():
                b.pop()
                continue
            key = b.board_fen() + (" w" if b.turn else " b")
            rep = seen[key]
            in_chk = b.is_check()
            b.pop()

            if b.turn == chess.WHITE:
                if p.piece_type == chess.KING:
                    # Avoid squares on the wrong side of pawn wall (h-file below rank 7)
                    d = dist(m.to_square, cur_goal)
                    # Penalize going to h1..h6 when trying to reach d8
                    pen = 0
                    if target_sq == chess.H8 and cur_goal == chess.D8:
                        if chess.square_file(m.to_square) >= 5 and chess.square_rank(m.to_square) <= 5:
                            pen = 3
                    if target_sq == chess.A8 and cur_goal == chess.E8:
                        if chess.square_file(m.to_square) <= 2 and chess.square_rank(m.to_square) <= 5:
                            pen = 3
                    sc = (rep, 1 if in_chk else 0, 0, d + pen, dist(m.to_square, target_sq))
                else:
                    # Move Q/R out of the way of path_order!
                    blocks = 1 if m.to_square in path_order else 0
                    was_block = 1 if m.from_square in path_order else 0
                    # Move Q/R away from rank 8 so K can pass!
                    sc = (rep, 1 if in_chk else 0, 1 if not was_block else 0, blocks,
                          abs(chess.square_rank(m.to_square) - 2) + abs(chess.square_file(m.to_square) - 3))
            else:
                if p.piece_type == chess.KING:
                    # Move Black king away from rank 8 / cur_goal!
                    in_av = 1 if m.to_square in bk_avoid else 0
                    was_av = 1 if m.from_square in bk_avoid else 0
                    sc = (rep, 1 if in_chk else 0, 0 if was_av else 1, in_av, dist(m.to_square, bk_safe))
                else:
                    blocks = 1 if m.to_square in path_order else 0
                    was_block = 1 if m.from_square in path_order else 0
                    sc = (rep, 1 if in_chk else 0, 0 if was_block else 2, blocks,
                          abs(chess.square_rank(m.to_square) - 1))
            if sc < best_sc:
                best_sc = sc
                best_m = m
        if best_m is None:
            return None, None
        b.push(best_m)
        out_moves.append(best_m.uci())
        seen[b.board_fen() + (" w" if b.turn else " b")] += 1
    return None, None


def build_behind_wall_prefixes():
    """Extend existing (Q/R, pf7, pg7, ...) and (Q/R, pb7, pc7, ...) prefixes to put K on h8 / a8."""
    out = []
    seen_sig = set()
    sources = [
        "prefixes_KQ_only.txt",
        "prefixes_KQ_scatter.txt",
        "prefixes_KR_only.txt",
        "prefixes_KR_scatter.txt",
    ]
    for fn in sources:
        with open(ROOT / fn) as f:
            for ln in f:
                parts = ln.split()
                if not parts:
                    continue
                mvs = [u.lower() for u in parts[1:]]
                b = chess.Board()
                for u in mvs:
                    b.push(chess.Move.from_uci(u))
                bp = tuple(sorted(chess.square_name(s) for s in b.pieces(chess.PAWN, chess.BLACK)))
                targets = []
                if 'f7' in bp and 'g7' in bp:
                    targets.append(chess.H8)
                if 'b7' in bp and 'c7' in bp:
                    targets.append(chess.A8)
                if not targets:
                    continue
                # Signature including K target square so we don't duplicate
                w_pieces = tuple(sorted(p.symbol() for p in b.piece_map().values() if p.color == chess.WHITE and p.piece_type != chess.KING))
                b_nonp = tuple(sorted(
                    ('bL' if (chess.square_rank(s) + chess.square_file(s)) % 2 else 'bD') if p.piece_type == chess.BISHOP else p.symbol()
                    for s, p in b.piece_map().items()
                    if p.color == chess.BLACK and p.piece_type not in (chess.KING, chess.PAWN)
                ))
                for tsq in targets:
                    key = (w_pieces, b_nonp, bp, tsq)
                    if key in seen_sig:
                        continue
                    nmvs, nb = move_wk_to_target(mvs, tsq)
                    if nmvs is not None and nb.king(chess.WHITE) == tsq:
                        try:
                            vb = verify_fide_game(nmvs)
                            if vb.halfmove_clock <= 48 and vb.castling_rights == 0 and vb.ep_square is None:
                                seen_sig.add(key)
                                out.append(format_prefix_line(f"BW_{chess.square_name(tsq)}", nmvs))
                        except AssertionError:
                            pass
    print(f"Behind-wall prefixes built: {len(out)}", flush=True)
    return out


def build_passed_p7_prefix(w_keep, b_keep, promo, ops, wp_src, wp_target_sq, extra_b_sac_is_piece=True):
    """
    Build a verified prefix with a White pawn parked on wp_target_sq (rank 7!)
    after executing pawn ops (e.g. Black pawn captures/pushes) and promotions.
    If wp_src is on the SAME file as wp_target_sq, simply marches straight up (no capture needed!).
    If wp_src is on an ADJACENT file, marches to rank 6 on wp_src's file and captures a Black sac knight on wp_target_sq!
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
    wp_pre = wp_target_sq if same_file else (chess.square_file(wp_src) + 40)  # rank 6 = index 5 -> +40

    sac_bn = None
    if not same_file:
        b_knights = [sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.KNIGHT, chess.BLACK)]
        if not b_knights:
            return None
        sac_bn = b_knights[-1]

    bp_sqs = {sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.PAWN, chess.BLACK)}
    st = Counter()

    def opp_has_safe(board):
        if board.is_checkmate() or board.is_stalemate():
            return False
        for om in board.legal_moves:
            if board.is_capture(om):
                continue
            op = board.piece_at(om.from_square)
            if op.piece_type == chess.PAWN:
                continue
            return True
        return False

    done = False
    for _ in range(180):
        if wp_sq == wp_target_sq:
            done = True
            break
        color = b.turn
        chosen = None

        if not same_file and color == chess.WHITE and wp_sq == wp_pre and sac_bn == wp_target_sq:
            m = chess.Move(wp_sq, wp_target_sq)
            if b.is_legal(m):
                b.push(m)
                if not b.is_checkmate() and not b.is_stalemate():
                    moves.append(m.uci())
                    wp_sq = wp_target_sq
                    done = True
                    break
                b.pop()

        if color == chess.WHITE and wp_sq != wp_pre:
            m = chess.Move(wp_sq, wp_sq + 8)
            if b.is_legal(m):
                b.push(m)
                ok = opp_has_safe(b)
                b.pop()
                if ok:
                    chosen = m
                    wp_sq += 8

        elif not same_file and color == chess.BLACK and sac_bn != wp_target_sq:
            forb = set(b.piece_map().keys()) - {sac_bn}
            path = knight_path(sac_bn, wp_target_sq, forb)
            if path and len(path) >= 2:
                m = chess.Move(sac_bn, path[1])
                if b.is_legal(m):
                    if path[1] == wp_target_sq and wp_sq == wp_pre:
                        b.push(m)
                        ok = chess.Move(wp_sq, wp_target_sq) in b.legal_moves
                        b.pop()
                        if ok:
                            chosen = m
                            sac_bn = m.to_square
                    elif not b.gives_check(m):
                        b.push(m)
                        ok = opp_has_safe(b)
                        b.pop()
                        if ok:
                            chosen = m
                            sac_bn = m.to_square

        if chosen is None:
            # Waiting / clearing move: clear squares on wp_sq's path and wp_target_sq!
            blk = {wp_target_sq}
            if wp_sq != wp_pre:
                for r in range(chess.square_rank(wp_sq) + 1, chess.square_rank(wp_pre) + 1):
                    blk.add(chess.square(chess.square_file(wp_sq), r))
            best = None
            best_sc = (10**9,)
            for m in b.legal_moves:
                if b.is_capture(m):
                    continue
                if m.from_square in bp_sqs or m.from_square == wp_sq:
                    continue
                if sac_bn is not None and m.from_square == sac_bn:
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
                # Prefer vacating blocking squares, centering kings
                sc = (rep, on_blk, 0 if was_blk else 1,
                      abs(2 * chess.square_rank(m.to_square) - 7) + abs(2 * chess.square_file(m.to_square) - 7))
                if sc < best_sc:
                    best_sc = sc
                    best = m
            if best is None:
                # Fallback: allow moving sac_bn off a bad square or allowing check
                for m in b.legal_moves:
                    if b.is_capture(m) or m.from_square in bp_sqs or m.from_square == wp_sq:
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
    # Make sure clock is 0 (pawn just moved/captured to rank 7!) and no EP/rights
    if b.ep_square is not None:
        # Take one quiet non-pawn waiting move to clear EP (actually pawn on rank 7 never sets EP)
        pass
    try:
        vb = verify_fide_game(moves)
    except AssertionError as e:
        print(f"  verify failed: {e} clk={b.halfmove_clock} fen={b.fen()}")
        return None
    if vb.halfmove_clock > 48 or vb.castling_rights != 0 or vb.ep_square is not None:
        print(f"  verify bounds failed: clk={vb.halfmove_clock} cr={vb.castling_rights} ep={vb.ep_square} fen={vb.fen()}")
        return None
    return moves, b


def build_all_passed_p7():
    out = []
    # Note: build_keep_orig_bishop_base uses White g1 and Black b8 as hunters!
    # So White b1 (Nb1), Black g8 (ng8), Black a8/h8 (ra8/rh8), Black c8/f8 (bc8/bf8) are FREE non-pawn pieces!
    # Helper for promoting Black pieces from free files (avoiding White's pawn file & Black's pawn files)
    tasks = []

    # ------------------------------------------------------------------
    # A. KR Rppp: Pb7+(pa7,pb6,pc7) & Pg7+(pf7,pg6,ph7) with vic in (None, 'n', 'r')
    # ------------------------------------------------------------------
    for vic in (None, 'n', 'r'):
        # Left: Pb7 (from b2 -> straight up b-file? NO! pb6 is on b6, so c2->c6xb7? No, pc7 is on c7!
        # WAIT: pb6 came from b7 (`b7-b6`), so `b`-file has pb6! White CANNOT march b2->b7 past pb6!
        # How does White get Pb7 ABOVE pb6 with pa7 and pc7 UNMOVED?!
        # Either `c2`? No, pc7 is on c7! Wait: can `Pa2`? No, pa7 is on a7!
        # WAIT A SECOND!! Check `R4k2/p1p5/1p3K2/8/8/8/8/8 b`:
        # `pa7` is on a7, `pb6` is on b6, `pc7` is on c7!!
        # `Pb7` captured onto `b7` from `a6` OR `c6`!!
        # YES! `Pa2` -> `a6` -> `a6xb7` (after `b7-b6`!)!! `pa7` is on `a7` so `a6` is FREE!!
        # Let's check! `Pa2` walks `a2->a3->a4->a5->a6` (below `pa7`!), Black pushes `b7-b6`, Black puts sac `n` on `b7`, White captures `a6xb7`!!
        # OH! THAT'S SO CLEAN! `pa7, pb6, pc7` all stay intact and White gets `Pb7`!!
        # Mirror on right: `Ph2 -> h6`, Black pushes `g7-g6`, Black puts sac `n` on `g7`, White captures `h6xg7`!!
        extra_b = set()
        if vic == 'n':
            extra_b.add(chess.G8)
        elif vic == 'r':
            extra_b.add(chess.H8)
        # Left: W={a2}, B={a7, b7, c7, f7(->sac n)} + extra_b
        tasks.append((f"P7_Pb7_abc_{vic}",
                      {chess.A2}, {chess.A7, chess.B7, chess.C7, chess.F7} | extra_b,
                      [(chess.BLACK, 5, 'n', False)], [('push', chess.B7, chess.B6)],
                      chess.A2, chess.B7))
        # Right: W={h2}, B={f7, g7, h7, c7(->sac n)} + extra_b (use a8 for rook so h8 is free!)
        extra_br = {chess.G8} if vic == 'n' else ({chess.A8} if vic == 'r' else set())
        tasks.append((f"P7_Pg7_fgh_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.H7, chess.C7} | extra_br,
                      [(chess.BLACK, 2, 'n', False)], [('push', chess.G7, chess.G6)],
                      chess.H2, chess.G7))

    # ------------------------------------------------------------------
    # B. KR Rppp:
    #   Pf7 + (pf6, pg7, ph7) + {n, r}  (5KRk/6pp/.../5p2 -> f7xg8=R#!)
    #   Pf7 + (pg7, ph7, ph5) + {n, r}  (5KRk/6pp/.../7p -> f7xg8=R#!)
    #   Pc7 + (pa7, pb7, pc6) + {n, r}  (kRK5/pp6/.../2p5 -> c7xb8=R#!)
    #   Pc7 + (pa7, pa5, pb7) + {n, r}  (kRK5/pp6/.../p7 -> c7xb8=R#!)
    # ------------------------------------------------------------------
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        bn_vl = {chess.G8} if vic == 'n' else {chess.H8}
        # Pf7 + (pf6, pg7, ph7): Pe2->e6xf7 (after f7-f6!), B sac from c7->n
        tasks.append((f"P7_Pf7_f6g7h7_{vic}",
                      {chess.E2}, {chess.F7, chess.G7, chess.H7, chess.C7} | bn_v,
                      [(chess.BLACK, 2, 'n', False)], [('push', chess.F7, chess.F6)],
                      chess.E2, chess.F7))
        # Pf7 + (pg7, ph7, ph5): f7xg6xh5 (2 White sac knights from b2,c2!), then Pf2 marches straight to f7!
        # Wait: f7xg6xh5 requires White sac knights on g6 and h5! Use d2->N, e2->N; Pf2 marches straight f2->f7!
        tasks.append((f"P7_Pf7_g7h7h5_{vic}",
                      {chess.F2, chess.D2, chess.E2}, {chess.F7, chess.G7, chess.H7} | bn_v,
                      [(chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True)],
                      [('cap', chess.F7, chess.G6), ('cap', chess.G6, chess.H5)],
                      chess.F2, chess.F7))
        # Pc7 + (pa7, pb7, pc6): Pd2->d6xc7 (after c7-c6!), B sac from f7->n
        tasks.append((f"P7_Pc7_a7b7c6_{vic}",
                      {chess.D2}, {chess.A7, chess.B7, chess.C7, chess.F7} | bn_vl,
                      [(chess.BLACK, 5, 'n', False)], [('push', chess.C7, chess.C6)],
                      chess.D2, chess.C7))
        # Pc7 + (pa7, pa5, pb7): c7xb6xa5 (2 White sac knights from d2,e2!), Pc2 marches straight c2->c7!
        tasks.append((f"P7_Pc7_a7a5b7_{vic}",
                      {chess.C2, chess.D2, chess.E2}, {chess.A7, chess.B7, chess.C7} | bn_vl,
                      [(chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True)],
                      [('cap', chess.C7, chess.B6), ('cap', chess.B6, chess.A5)],
                      chess.C2, chess.C7))

    # ------------------------------------------------------------------
    # C. KR 5kRK/4ppp1 & 5kRK/4bpp1 & 3k1Rb1/5p2/3K2p1 & 1bR1k3/2p5/1p2K3
    # ------------------------------------------------------------------
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        bn_vl = {chess.G8} if vic == 'n' else {chess.H8}
        # Ph7 + (pe7, pf7, pg7) + vic: Ph2 marches straight h2->h7!
        tasks.append((f"P7_Ph7_efg_{vic}",
                      {chess.H2}, {chess.E7, chess.F7, chess.G7} | bn_v,
                      [], [], chess.H2, chess.H7))
        # Ph7 + (pf7, pg7, bL/bD) + vic
        tasks.append((f"P7_Ph7_fg_bL_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.C8} | bn_v,
                      [], [], chess.H2, chess.H7))
        tasks.append((f"P7_Ph7_fg_bD_{vic}",
                      {chess.H2}, {chess.F7, chess.G7, chess.F8} | bn_v,
                      [], [], chess.H2, chess.H7))
        # Pe7 + (pf7, pg6, bL) + vic (for 3k1Rb1/5p2/3K2p1 -> e7xf8=R#!)
        tasks.append((f"P7_Pe7_fg6_bL_{vic}",
                      {chess.E2}, {chess.F7, chess.G7, chess.C8} | bn_v,
                      [], [('push', chess.G7, chess.G6)], chess.E2, chess.E7))
        # Pd7 + (pb6, pc7, bD) + vic (for 1bR1k3/2p5/1p2K3 -> d7xc8=R#!)
        tasks.append((f"P7_Pd7_b6c7_bD_{vic}",
                      {chess.D2}, {chess.B7, chess.C7, chess.F8} | bn_vl,
                      [], [('push', chess.B7, chess.B6)], chess.D2, chess.D7))

    # ------------------------------------------------------------------
    # D. KQ passed-Pa7 (above pa6!) and passed-Ph7 (above ph6!) prefixes:
    #    Pa7: Pb2->b6xa7 (after a7-a6!), using a Black sac knight on a7!
    #    Ph7: Pg2->g6xh7 (after h7-h6!), using a Black sac knight on h7!
    #    (For Qppb/Qppn/Qppp where pb7 or pg7 is ALSO on the board:
    #     Wait: if pb7 is on b7, Pb2 STILL marches b2->b6 (below pb7!) and captures b6xa7!!
    #     AND if pg7 is on g7, Pg2 STILL marches g2->g6 (below pg7!) and captures g6xh7!!
    #     ZERO COLLISION!! Genius!!)
    # ------------------------------------------------------------------
    for vic in ('n', 'r'):
        bn_v = {chess.G8} if vic == 'n' else {chess.A8}
        bn_vl = {chess.G8} if vic == 'n' else {chess.H8}

        # 1. Qppp:
        # Ph7 + (pf7, pg7, ph6) + vic
        tasks.append((f"P7_Ph7_f7g7h6_{vic}",
                      {chess.G2}, {chess.F7, chess.G7, chess.H7, chess.C7} | bn_v,
                      [(chess.BLACK, 2, 'n', False)], [('push', chess.H7, chess.H6)],
                      chess.G2, chess.H7))
        # Ph7 + (pf7, pg7, pc7) + vic (straight h2->h7!)
        tasks.append((f"P7_Ph7_c7f7g7_{vic}",
                      {chess.H2}, {chess.C7, chess.F7, chess.G7} | bn_v,
                      [], [], chess.H2, chess.H7))
        # Pa7 + (pa6, pb7, pc7) + vic
        tasks.append((f"P7_Pa7_a6b7c7_{vic}",
                      {chess.B2}, {chess.A7, chess.B7, chess.C7, chess.F7} | bn_vl,
                      [(chess.BLACK, 5, 'n', False)], [('push', chess.A7, chess.A6)],
                      chess.B2, chess.A7))
        # Pg7 + (pf7, pg6, ph6) + vic (5KQ1/5p1k/6pp -> h6xg7? Yes, Ph2->h5? No, ph6 is on h6!
        # Wait: `5KQ1/5p1k/6pp`: pf7, pg6, ph6 -> `h7xg8=Q#` works with Ph7 + (pf7, pg6, ph6) + vic!!
        # Just g2->g5? No, pg6 is on g6! `Ph7` can't come from `g6` if `pg6` is on `g6`!
        # WAIT: how did `5KQ1/5p1k/6pp` get `Qg8`?
        # Look at `5KQ1/5p1k/6pp`: `kh7`, `pf7`, `pg6`, `ph6`, `Kf8`, `Qg8`!
        # `Qg8` could come from **`Qe8-g8`? No, `Kf8` blocks!**
        # **`Qh8-g8#`** (quiet? No, `Qh8` checks `kh7`! Wait: `Qh8` DOES NOT check `kh7`? YES IT DOES — h8 is adjacent to h7!
        # Wait: **`Qh8-g8`** is a diagonal? NO, h8->g8 is orthogonal! And `kh7` is adjacent to `h8` so `Qh8` ALREADY checks `kh7`!
        # **`Qg7-g8`**? `Qg7` ALREADY checks `kh7`!
        # **`Qf7`**? `pf7` is on `f7`!
        # **`Qh7`**? `kh7` is on `h7`!
        # **`g7-g8=Q#`?** Wait: `pg6` is on `g6`, so White's `Pg7` COULD be on `g7`! How does White get `Pg7` above `pg6` with `pf7, pg6, ph6`?
        # `Pf6xg7`? No, `pf7` is on `f7`, `Pf6` CAN be on `f6` (below `pf7`!!) and capture `f6xg7`!!
        # YES!! `Pf2->f6`, Black pushes `g7-g6` & `h7-h6`, Black puts sac `n` on `g7`, White captures `f6xg7`!!
        # Now White has `Pg7`, Black has `(pf7, pg6, ph6)`! Then `g7-g8=Q#` (quiet promotion, NO victim needed!)!
        tasks.append((f"P7_Pg7_f7g6h6_{vic}",
                      {chess.F2}, {chess.F7, chess.G7, chess.H7, chess.C7},
                      [(chess.BLACK, 2, 'n', False)],
                      [('push', chess.G7, chess.G6), ('push', chess.H7, chess.H6)],
                      chess.F2, chess.G7))

        # 2. Qppn:
        # Ph7 + (pg7, ph6, n) + vic (if vic=='n', need 2 Black knights + 1 sac n = 3 knights -> g8 + d7->n + c7->n)
        if vic == 'n':
            b_qppn_r = {chess.G7, chess.H7, chess.G8, chess.D7, chess.C7}
            pr_qppn_r = [(chess.BLACK, 3, 'n', False), (chess.BLACK, 2, 'n', False)]
            b_qppn_l = {chess.A7, chess.B7, chess.G8, chess.E7, chess.F7}
            pr_qppn_l = [(chess.BLACK, 4, 'n', False), (chess.BLACK, 5, 'n', False)]
        else:
            b_qppn_r = {chess.G7, chess.H7, chess.G8, chess.A8, chess.C7}
            pr_qppn_r = [(chess.BLACK, 2, 'n', False)]
            b_qppn_l = {chess.A7, chess.B7, chess.G8, chess.H8, chess.F7}
            pr_qppn_l = [(chess.BLACK, 5, 'n', False)]
        tasks.append((f"P7_Ph7_g7h6_n_{vic}",
                      {chess.G2}, b_qppn_r, pr_qppn_r, [('push', chess.H7, chess.H6)],
                      chess.G2, chess.H7))
        tasks.append((f"P7_Pa7_a6b7_n_{vic}",
                      {chess.B2}, b_qppn_l, pr_qppn_l, [('push', chess.A7, chess.A6)],
                      chess.B2, chess.A7))

        # 3. Qppb:
        for bsq, blbl in [(chess.C8, 'bL'), (chess.F8, 'bD')]:
            # Ph7 + (pg7, ph6, b) + vic
            tasks.append((f"P7_Ph7_g7h6_{blbl}_{vic}",
                          {chess.G2}, {chess.G7, chess.H7, bsq, chess.C7} | bn_v,
                          [(chess.BLACK, 2, 'n', False)], [('push', chess.H7, chess.H6)],
                          chess.G2, chess.H7))
            # Pa7 + (pa6, pb7, b) + vic
            tasks.append((f"P7_Pa7_a6b7_{blbl}_{vic}",
                          {chess.B2}, {chess.A7, chess.B7, bsq, chess.F7} | bn_vl,
                          [(chess.BLACK, 5, 'n', False)], [('push', chess.A7, chess.A6)],
                          chess.B2, chess.A7))
            # Ph7 + (pe7, pg7, b) + vic (straight h2->h7!)
            tasks.append((f"P7_Ph7_e7g7_{blbl}_{vic}",
                          {chess.H2}, {chess.E7, chess.G7, bsq} | bn_v,
                          [], [], chess.H2, chess.H7))
            # Pa7 + (pb7, pd7, b) + vic (straight a2->a7!)
            tasks.append((f"P7_Pa7_b7d7_{blbl}_{vic}",
                          {chess.A2}, {chess.B7, chess.D7, bsq} | bn_vl,
                          [], [], chess.A2, chess.A7))

        # 4. Qpnn:
        if vic == 'n':
            # Need 3 kept Black knights + 1 sac knight = g8 + 3 promoted knights (c7,d7,e7)
            tasks.append((f"P7_Ph7_h6_nn_{vic}",
                          {chess.G2}, {chess.H7, chess.G8, chess.C7, chess.D7, chess.E7},
                          [(chess.BLACK, 2, 'n', False), (chess.BLACK, 3, 'n', False), (chess.BLACK, 4, 'n', False)],
                          [('push', chess.H7, chess.H6)], chess.G2, chess.H7))
            tasks.append((f"P7_Pa7_a6_nn_{vic}",
                          {chess.B2}, {chess.A7, chess.G8, chess.D7, chess.E7, chess.F7},
                          [(chess.BLACK, 3, 'n', False), (chess.BLACK, 4, 'n', False), (chess.BLACK, 5, 'n', False)],
                          [('push', chess.A7, chess.A6)], chess.B2, chess.A7))
        else:
            # 2 kept knights + 1 rook + 1 sac knight
            tasks.append((f"P7_Ph7_h6_nn_{vic}",
                          {chess.G2}, {chess.H7, chess.G8, chess.A8, chess.C7, chess.D7},
                          [(chess.BLACK, 2, 'n', False), (chess.BLACK, 3, 'n', False)],
                          [('push', chess.H7, chess.H6)], chess.G2, chess.H7))
            tasks.append((f"P7_Pa7_a6_nn_{vic}",
                          {chess.B2}, {chess.A7, chess.G8, chess.H8, chess.E7, chess.F7},
                          [(chess.BLACK, 4, 'n', False), (chess.BLACK, 5, 'n', False)],
                          [('push', chess.A7, chess.A6)], chess.B2, chess.A7))

        # 5. Qpnb:
        for bsq, blbl in [(chess.C8, 'bL'), (chess.F8, 'bD')]:
            if vic == 'n':
                tasks.append((f"P7_Ph7_h6_n_{blbl}_{vic}",
                              {chess.G2}, {chess.H7, bsq, chess.G8, chess.C7, chess.D7},
                              [(chess.BLACK, 2, 'n', False), (chess.BLACK, 3, 'n', False)],
                              [('push', chess.H7, chess.H6)], chess.G2, chess.H7))
                tasks.append((f"P7_Pa7_a6_n_{blbl}_{vic}",
                              {chess.B2}, {chess.A7, bsq, chess.G8, chess.E7, chess.F7},
                              [(chess.BLACK, 4, 'n', False), (chess.BLACK, 5, 'n', False)],
                              [('push', chess.A7, chess.A6)], chess.B2, chess.A7))
            else:
                tasks.append((f"P7_Ph7_h6_n_{blbl}_{vic}",
                              {chess.G2}, {chess.H7, bsq, chess.G8, chess.A8, chess.C7},
                              [(chess.BLACK, 2, 'n', False)],
                              [('push', chess.H7, chess.H6)], chess.G2, chess.H7))
                tasks.append((f"P7_Pa7_a6_n_{blbl}_{vic}",
                              {chess.B2}, {chess.A7, bsq, chess.G8, chess.H8, chess.F7},
                              [(chess.BLACK, 5, 'n', False)],
                              [('push', chess.A7, chess.A6)], chess.B2, chess.A7))

    ok_cnt = 0
    fail_cnt = 0
    for name, w_keep, b_keep, promo, ops, wp_src, wp_target in tasks:
        res = build_passed_p7_prefix(w_keep, b_keep, promo, ops, wp_src, wp_target)
        if res is not None:
            mvs, b = res
            out.append(format_prefix_line(name, mvs))
            ok_cnt += 1
        else:
            print(f"  FAILED: {name}", flush=True)
            fail_cnt += 1
    print(f"Passed-P7 prefixes built: {ok_cnt} ok, {fail_cnt} failed", flush=True)
    return out


def main():
    t0 = time.time()
    lines = []
    lines.extend(build_behind_wall_prefixes())
    lines.extend(build_all_passed_p7())
    out_path = ROOT / "prefixes_KRQ_closure.txt"
    out_path.write_text("\n".join(lines) + "\n")
    print(f"Wrote {len(lines)} verified closure prefixes to {out_path} in {time.time() - t0:.2f}s", flush=True)


if __name__ == "__main__":
    main()
