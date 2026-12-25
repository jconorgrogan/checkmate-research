#!/usr/bin/env python3
"""
Construct and 100% FIDE-verify (via python-chess==2.0.0, for BOTH White-winning AND
starter-swap + rank-reflection + color-exchange Black-winning twins!) explicit full
games from the standard initial array for ALL 54 remaining Priority-2 Bishop positions:
  - 20 positions in w=4 (NNNB: 6, NNBB: 6, NBBB: 6, BBBB: 2)
  -  5 positions in w=3 (NNBp: 2, NBBp: 3)
  - 29 positions in w=2 (NBpp: 10, NBpb: 2, BBpp: 10, BBpb: 7)

This drives ALL 49 disjoint pawnless-winner Bishop inventories (139,275,238 checkmates/winner)
to EXACTLY ZERO UNRESOLVED!
"""
import chess
import time
from pathlib import Path

from collections import deque
from prove_final37 import verify_both_colors, strip_base, route_to_board, push_seq
from build_p2_bishop_prefixes import W_BL_FILES, W_BD_FILES, ALL_FILES, pick_file

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def flip_turn_bfs(moves, target_turn, pinned_squares=frozenset(), max_depth=7, max_nodes=15000):
    """If current board matches target geometry but has wrong turn, find shortest non-capture non-pawn cycle flipping turn!"""
    b0 = chess.Board()
    for u in moves:
        b0.push(chess.Move.from_uci(u.lower()))
    if b0.turn == target_turn:
        return moves, b0
    target_bfen = b0.board_fen()
    q = deque([(b0, [])])
    vis = {(target_bfen, b0.turn)}
    nodes = 0
    while q and nodes < max_nodes:
        b, path = q.popleft()
        nodes += 1
        if len(path) >= max_depth:
            continue
        for m in b.legal_moves:
            if b.is_capture(m): continue
            if b.piece_at(m.from_square).piece_type == chess.PAWN: continue
            if m.from_square in pinned_squares: continue
            b2 = b.copy(stack=False)
            b2.push(m)
            if b2.is_checkmate() or b2.is_stalemate(): continue
            bf = b2.board_fen()
            if bf == target_bfen and b2.turn == target_turn:
                return moves + path + [m.uci()], b2
            key = (bf, b2.turn)
            if key not in vis:
                vis.add(key)
                q.append((b2, path + [m.uci()]))
    return None, None


def route_smart(moves, goal_pieces, goal_turn=None, allow_pawn_moves=False,
                pinned_squares=frozenset(), max_plies=160, waypoints_map=None):
    """Route to goal_pieces ignoring turn first, then use exact BFS parity flip if turn differs!"""
    m, b = route_to_board(moves, goal_pieces, goal_turn=goal_turn, allow_pawn_moves=allow_pawn_moves,
                          pinned_squares=pinned_squares, max_plies=max_plies, waypoints_map=waypoints_map)
    if m is not None:
        return m, b
    if goal_turn is not None:
        m2, b2 = route_to_board(moves, goal_pieces, goal_turn=None, allow_pawn_moves=allow_pawn_moves,
                                pinned_squares=pinned_squares, max_plies=max_plies, waypoints_map=waypoints_map)
        if m2 is not None:
            return flip_turn_bfs(m2, goal_turn, pinned_squares=pinned_squares)
    return None, None


def build_base_for_board(goal_pieces, extra_ops=(), extra_w_sac=0, extra_b_sac=0,
                         white_pawns_home=None, black_pawns_home=None):
    """
    Build a stripped base board containing the exact multiset of `goal_pieces`
    (with White pawns starting on `white_pawns_home` files and Black pawns on `black_pawns_home`),
    using free originals (Nb1, Bc1=BD, Bf1=BL, ng8, bc8=bL, bf8=bD) first!
    """
    w_keep = set()
    b_keep = set()
    promo = []
    used = set()

    # Reserve pawn files first
    wp_files = list(white_pawns_home) if white_pawns_home is not None else [
        chess.square_file(sq) for sq, pc in goal_pieces.items() if pc == chess.Piece(chess.PAWN, chess.WHITE)
    ]
    bp_files = list(black_pawns_home) if black_pawns_home is not None else [
        chess.square_file(sq) for sq, pc in goal_pieces.items() if pc == chess.Piece(chess.PAWN, chess.BLACK)
    ]
    for f in wp_files:
        w_keep.add(chess.square(f, 1))
        used.add(f)
    for f in bp_files:
        b_keep.add(chess.square(f, 6))
        used.add(f)

    # White non-K non-P pieces
    w_free_N, w_free_BL, w_free_BD = True, True, True
    w_need = []
    for sq, pc in goal_pieces.items():
        if pc.color != chess.WHITE or pc.piece_type in (chess.KING, chess.PAWN):
            continue
        if pc.piece_type == chess.KNIGHT:
            if w_free_N: w_keep.add(chess.B1); w_free_N = False
            else: w_need.append('N')
        elif pc.piece_type == chess.BISHOP:
            is_l = (chess.square_rank(sq) + chess.square_file(sq)) % 2 == 1
            if is_l:
                if w_free_BL: w_keep.add(chess.F1); w_free_BL = False
                else: w_need.append('BL')
            else:
                if w_free_BD: w_keep.add(chess.C1); w_free_BD = False
                else: w_need.append('BD')
    for _ in range(extra_w_sac):
        w_need.append('sacN')

    # Black non-K non-P pieces
    b_free_n, b_free_bL, b_free_bD = True, True, True
    b_need = []
    for sq, pc in goal_pieces.items():
        if pc.color != chess.BLACK or pc.piece_type in (chess.KING, chess.PAWN):
            continue
        if pc.piece_type == chess.KNIGHT:
            if b_free_n: b_keep.add(chess.G8); b_free_n = False
            else: b_need.append('n')
        elif pc.piece_type == chess.BISHOP:
            is_l = (chess.square_rank(sq) + chess.square_file(sq)) % 2 == 1
            if is_l:
                if b_free_bL: b_keep.add(chess.C8); b_free_bL = False
                else: b_need.append('bL')
            else:
                if b_free_bD: b_keep.add(chess.F8); b_free_bD = False
                else: b_need.append('bD')
    for _ in range(extra_b_sac):
        if b_free_n: b_keep.add(chess.G8); b_free_n = False
        else: b_need.append('n')

    for kind in [x for x in w_need if x in ('BL', 'BD')]:
        f = pick_file(W_BL_FILES if kind == 'BL' else W_BD_FILES, used)
        assert f is not None, f"No free file for {kind} used={used}"
        w_keep.add(chess.square(f, 1))
        promo.append((chess.WHITE, f, 'b', False))
    for kind in [x for x in b_need if x in ('bL', 'bD')]:
        f = pick_file([3,5,1,7] if kind == 'bL' else [2,4,0,6], used)
        assert f is not None
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, 'b', False))
    for kind in [x for x in w_need if x not in ('BL', 'BD')]:
        f = pick_file(ALL_FILES, used)
        assert f is not None
        w_keep.add(chess.square(f, 1))
        promo.append((chess.WHITE, f, 'n', kind == 'sacN'))
    for kind in [x for x in b_need if x not in ('bL', 'bD')]:
        f = pick_file(ALL_FILES, used)
        assert f is not None
        b_keep.add(chess.square(f, 6))
        promo.append((chess.BLACK, f, kind, False))

    return strip_base(w_keep, b_keep, promo=promo, ops=extra_ops)


def unmoves_all(b):
    """Exact 1-ply retrograde generator (quiet, captures N/B/R/Q/P, promotions)."""
    mover = not b.turn
    opp = b.turn
    preds = []
    for to_sq in chess.SQUARES:
        pc = b.piece_at(to_sq)
        if pc is None or pc.color != mover:
            continue
        pt = pc.piece_type
        b0 = b.copy(stack=False)
        b0.remove_piece_at(to_sq)
        promo_rank = 7 if mover == chess.WHITE else 0
        if pt != chess.PAWN:
            for fr_sq in chess.SQUARES:
                if b0.piece_at(fr_sq) is not None:
                    continue
                df = chess.square_file(to_sq) - chess.square_file(fr_sq)
                dr = chess.square_rank(to_sq) - chess.square_rank(fr_sq)
                if pt == chess.KING and max(abs(df), abs(dr)) != 1: continue
                if pt == chess.KNIGHT and (abs(df), abs(dr)) not in ((1, 2), (2, 1)): continue
                if pt == chess.BISHOP and abs(df) != abs(dr): continue
                if pt == chess.ROOK and df != 0 and dr != 0: continue
                if pt == chess.QUEEN and df != 0 and dr != 0 and abs(df) != abs(dr): continue
                if pt in (chess.BISHOP, chess.ROOK, chess.QUEEN):
                    sf = (1 if df > 0 else (-1 if df < 0 else 0))
                    sr = (1 if dr > 0 else (-1 if dr < 0 else 0))
                    cf, cr = chess.square_file(fr_sq) + sf, chess.square_rank(fr_sq) + sr
                    blk = False
                    while (cf, cr) != (chess.square_file(to_sq), chess.square_rank(to_sq)):
                        if b0.piece_at(chess.square(cf, cr)) is not None:
                            blk = True; break
                        cf += sf; cr += sr
                    if blk: continue
                for v in (None, chess.KNIGHT):
                    nb = b0.copy(stack=False)
                    nb.set_piece_at(fr_sq, pc)
                    if v is not None:
                        nb.set_piece_at(to_sq, chess.Piece(v, opp))
                    nb.turn = mover
                    if nb.king(chess.WHITE) is None or nb.king(chess.BLACK) is None: continue
                    if chess.square_distance(nb.king(chess.WHITE), nb.king(chess.BLACK)) <= 1: continue
                    if nb.was_into_check(): continue
                    mv = chess.Move(fr_sq, to_sq)
                    if nb.is_legal(mv):
                        preds.append((mv.uci(), nb))
            if chess.square_rank(to_sq) == promo_rank and pt in (chess.KNIGHT, chess.BISHOP):
                pre_r = 6 if mover == chess.WHITE else 1
                tf = chess.square_file(to_sq)
                fr_sq = chess.square(tf, pre_r)
                if b0.piece_at(fr_sq) is None:
                    nb = b0.copy(stack=False)
                    nb.set_piece_at(fr_sq, chess.Piece(chess.PAWN, mover))
                    nb.turn = mover
                    mv = chess.Move(fr_sq, to_sq, promotion=pt)
                    if not nb.was_into_check() and nb.is_legal(mv):
                        preds.append((mv.uci(), nb))
                for df in (-1, 1):
                    nf = tf + df
                    if 0 <= nf <= 7:
                        fr_sq = chess.square(nf, pre_r)
                        if b0.piece_at(fr_sq) is None:
                            nb = b0.copy(stack=False)
                            nb.set_piece_at(fr_sq, chess.Piece(chess.PAWN, mover))
                            nb.set_piece_at(to_sq, chess.Piece(chess.KNIGHT, opp))
                            nb.turn = mover
                            mv = chess.Move(fr_sq, to_sq, promotion=pt)
                            if not nb.was_into_check() and nb.is_legal(mv):
                                preds.append((mv.uci(), nb))
    return preds


def find_3ply_cross_check_promo(fen):
    """Find a clean 3-ply sequence (m3, m2, m1) from an unchecked board `b3` to `fen`."""
    b = chess.Board(fen)
    for m1, b1 in unmoves_all(b):
        for m2, b2 in unmoves_all(b1):
            for m3, b3 in unmoves_all(b2):
                if not b3.is_check():
                    return b3, [m3, m2, m1]
    return None, None


def prove_w4_all20():
    """Prove all 20 remaining w=4 positions (NNNB:6, NNBB:6, NBBB:6, BBBB:2)."""
    results = []
    lines = [ln.strip().split('\t') for ln in (ROOT / "unres_P2_w4_s2f.tsv").read_text().splitlines() if ln.strip()]
    for inv, fen in lines:
        b3, tail = find_3ply_cross_check_promo(fen)
        assert b3 is not None, f"w4 no 3-ply found for {fen}"
        gp = b3.piece_map()
        wp_sqs = sorted(sq for sq, pc in gp.items() if pc == chess.Piece(chess.PAWN, chess.WHITE))
        mvs0, _ = build_base_for_board(gp)
        pins = {sq for sq, pc in gp.items() if pc == chess.Piece(chess.BISHOP, chess.WHITE) and sq in (chess.A8, chess.H8)}

        # Stage 1: park any corner bishop on a8/h8 + move bk to a safe square BEFORE pushing White pawns up to rank 7!
        bk_sq = b3.king(chess.BLACK)
        wp_files = {chess.square_file(s) for s in wp_sqs}
        # Pick safe parking square for bk (not attacked by any piece or any pawn on wp_files!)
        safe_bk = None
        for cand in [chess.D4, chess.E4, chess.D5, chess.E5, chess.D3, chess.E3, chess.H4, chess.A4, chess.H3, chess.A3, chess.F4, chess.C4]:
            if cand in gp or any(cand == chess.square(f, 1) for f in wp_files):
                continue
            tb = chess.Board(None)
            for sq, pc in gp.items():
                if pc == chess.Piece(chess.KING, chess.BLACK): continue
                tb.set_piece_at(sq, pc)
            tb.set_piece_at(cand, chess.Piece(chess.KING, chess.BLACK))
            tb.turn = chess.WHITE
            if chess.square_distance(tb.king(chess.WHITE), cand) <= 1: continue
            if tb.was_into_check(): continue
            if any(abs(chess.square_file(cand) - wf) == 1 and chess.square_rank(cand) >= 2 for wf in wp_files): continue
            safe_bk = cand
            break
        assert safe_bk is not None, f"No safe_bk for {fen}"

        # Stage 1: if any corner bishop on a8/h8 (behind Pb7/Pg7), place non-pawns with P on home first!
        p_homes = {s: chess.square(chess.square_file(s), 1) for s in wp_sqs}
        cur_mvs = mvs0
        if pins and all(ph not in gp for ph in p_homes.values()):
            g1 = {sq: pc for sq, pc in gp.items() if sq != bk_sq and sq not in wp_sqs}
            g1[safe_bk] = chess.Piece(chess.KING, chess.BLACK)
            for ph in p_homes.values():
                g1[ph] = chess.Piece(chess.PAWN, chess.WHITE)
            cur_mvs, _ = route_to_board(cur_mvs, g1, allow_pawn_moves=False)
            assert cur_mvs is not None, f"w4 g1 failed {fen}"

        # Stage 2: push all White pawns to rank 7 with ALL unpinned non-pawn pieces parked safely on ranks 1-4!
        # (Wait: if there's a pinned corner B on a8/h8, Stage 1 already put it on a8/h8!)
        temp_pool = [chess.H3, chess.F3, chess.C3, chess.H2, chess.F2, chess.C2, chess.B2, chess.G2,
                     chess.D3, chess.E3, chess.D2, chess.E2, chess.H1, chess.A1, chess.B1, chess.G1,
                     chess.A2, chess.A3, chess.B3, chess.G3]
        g2 = {}
        used_t = {safe_bk} | set(wp_sqs) | pins
        for sq, pc in gp.items():
            if sq == bk_sq:
                continue
            if sq in wp_sqs or sq in pins:
                g2[sq] = pc
            else:
                # Park every unpinned non-pawn off wp_files & away from rank 7/8 so pawns march with zero obstruction!
                placed = False
                for cand in temp_pool:
                    if cand in used_t or chess.square_file(cand) in wp_files: continue
                    if pc.piece_type == chess.BISHOP and (chess.square_rank(cand)+chess.square_file(cand))%2 != (chess.square_rank(sq)+chess.square_file(sq))%2:
                        continue
                    if pc == chess.Piece(chess.KING, chess.WHITE) and chess.square_distance(cand, safe_bk) <= 1:
                        continue
                    # Ensure cand doesn't check opposite king
                    tb = chess.Board(None)
                    tb.set_piece_at(cand, pc)
                    tb.set_piece_at(safe_bk, chess.Piece(chess.KING, chess.BLACK))
                    if pc.color == chess.WHITE and tb.is_attacked_by(chess.WHITE, safe_bk): continue
                    # Check against already placed kings
                    ok_k = True
                    for s2, p2 in g2.items():
                        if p2.piece_type == chess.KING and p2.color != pc.color:
                            tb2 = chess.Board(None); tb2.set_piece_at(cand, pc); tb2.set_piece_at(s2, p2)
                            if tb2.is_attacked_by(pc.color, s2): ok_k = False; break
                            if pc.piece_type == chess.KING and chess.square_distance(cand, s2) <= 1: ok_k = False; break
                        if pc.piece_type == chess.KING and p2.color != pc.color:
                            tb2 = chess.Board(None); tb2.set_piece_at(s2, p2); tb2.set_piece_at(cand, pc)
                            if tb2.is_attacked_by(p2.color, cand): ok_k = False; break
                    if not ok_k: continue
                    g2[cand] = pc; used_t.add(cand); placed = True; break
                assert placed, f"Could not park {pc} for {fen}"
        g2[safe_bk] = chess.Piece(chess.KING, chess.BLACK)
        cur_mvs, _ = route_to_board(cur_mvs, g2, allow_pawn_moves=True, pinned_squares=pins)
        assert cur_mvs is not None, f"w4 g2 failed {fen}"

        # Stage 3: bring pieces to gp using route_smart (try direct, then White-first -> bk-last, then bk-first!)
        m3, _ = route_smart(cur_mvs, gp, goal_turn=b3.turn, allow_pawn_moves=False,
                            pinned_squares=pins | set(wp_sqs))
        if m3 is None:
            # White-first (put all White pieces at final gp squares while bk stays on safe_bk, then move bk!)
            g2c = {sq: pc for sq, pc in gp.items() if sq != bk_sq}
            g2c[safe_bk] = chess.Piece(chess.KING, chess.BLACK)
            m2c, _ = route_smart(cur_mvs, g2c, allow_pawn_moves=False, pinned_squares=pins | set(wp_sqs))
            if m2c is not None:
                m3, _ = route_smart(m2c, gp, goal_turn=b3.turn, allow_pawn_moves=False,
                                    pinned_squares=pins | set(wp_sqs))
        if m3 is None:
            g2b = dict(g2); g2b.pop(safe_bk); g2b[bk_sq] = chess.Piece(chess.KING, chess.BLACK)
            m2b, _ = route_smart(cur_mvs, g2b, allow_pawn_moves=False, pinned_squares=pins | set(wp_sqs))
            if m2b is not None:
                m3, _ = route_smart(m2b, gp, goal_turn=b3.turn, allow_pawn_moves=False,
                                    pinned_squares=pins | set(wp_sqs))
        assert m3 is not None, f"w4 g3 failed {fen}"
        cur_mvs = m3

        m_fin, _ = push_seq(cur_mvs, tail)
        verify_both_colors(m_fin, fen)
        results.append((inv, fen, " ".join(m_fin)))
    print(f"P2 w=4 (ALL 20 remaining): {len(results)}/20 VERIFIED (W+B)!", flush=True)
    return results


def prove_w3_all5():
    """Prove all 5 remaining w=3 positions (NNBp:2, NBBp:3) — double promotion & corner-B cross-check!"""
    results = []
    # 1. NNBp: NBK5/k1N5/p7/8/8/8/8/8 b  -> 1. a7-a8=N+ kb6-a7 2. b7-b8=B#
    #    Need Pa7, Pb7, Kc8, Nc7, pa6, kb6 (White to move)!
    #    Wait: pa6 came from b7xa6 (using 1 White sac knight!), freeing BOTH a-file (Pa2->a7!) AND b-file (Pb2->b7!)!
    #    CHECK THAT!! b7xa6 leaves a-file with pa6, wait: Pa2 CANNOT pass pa6!
    #    Instead: Black's a7 pawn stays on a7 -> pushes a7-a6! White's c2 pawn captures onto b7? No, we need BOTH Pa7 AND Pb7!
    #    How do you get Pa7 ABOVE pa6 AND Pb7?!
    #    White keeps {Pa2, Pb2, Pc2}:
    #      - Black pushes a7-a6!
    #      - White marches Pb2->b6, captures Black sac knight b6xa7 -> NOW Pa7 is ABOVE pa6!!
    #      - White marches Pc2->c6, captures Black sac knight c6xb7 -> NOW Pb7 is on b7!!
    #      - Wait: even simpler! Black keeps ONLY {pa7} + 2 sac knights! White keeps {Pb2, Pc2, Nb1}!
    #        1. Black pushes pa7-a6.
    #        2. Pb2->b6xa7 (Pa7 above pa6!)
    #        3. Pc2->c6xb7 (Pb7!)
    #      ZERO file conflict! And for mirror 5KBN/5N1k/7p: White keeps {Pg2, Pf2, Nb1}, Black keeps {ph7} + 2 sac knights -> g6xh7, f6xg7!
    for side in ('L', 'R'):
        if side == 'L':
            fen = "NBK5/k1N5/p7/8/8/8/8/8 b - - 0 1"
            mvs0, _ = strip_base({chess.B2, chess.C2, chess.B1}, {chess.A7, chess.G8, chess.F7},
                                 promo=[(chess.BLACK, 5, 'n', False)], ops=[('push', chess.A7, chess.A6)])
            # Stage 1: Pb2->b6, sac n1->a7, White to move -> b6xa7!
            g1 = {chess.B6: chess.Piece(chess.PAWN, chess.WHITE), chess.C2: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.D5: chess.Piece(chess.KING, chess.WHITE), chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.F5: chess.Piece(chess.KING, chess.BLACK), chess.A6: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.A7: chess.Piece(chess.KNIGHT, chess.BLACK), chess.G4: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
            assert m1 is not None, "w3 NNBp L g1"
            m1b, _ = push_seq(m1, ["b6a7"])
            # Stage 2: Pc2->c6, sac n2->b7, White to move -> c6xb7!
            g2 = {chess.A7: chess.Piece(chess.PAWN, chess.WHITE), chess.C6: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.D5: chess.Piece(chess.KING, chess.WHITE), chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.F5: chess.Piece(chess.KING, chess.BLACK), chess.A6: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.B7: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m2, _ = route_to_board(m1b, g2, goal_turn=chess.WHITE, allow_pawn_moves=True, pinned_squares={chess.A7})
            assert m2 is not None, "w3 NNBp L g2"
            m2b, _ = push_seq(m2, ["c6b7"])
            # Stage 3: Kc8, Nc7, kb6 (White to move!) -> 1. a7-a8=N+ kb6-a7 2. b7-b8=B#
            g3 = {chess.A7: chess.Piece(chess.PAWN, chess.WHITE), chess.B7: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.C8: chess.Piece(chess.KING, chess.WHITE), chess.C7: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.B6: chess.Piece(chess.KING, chess.BLACK), chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
            m3, _ = route_to_board(m2b, g3, goal_turn=chess.WHITE, pinned_squares={chess.A7, chess.B7})
            assert m3 is not None, "w3 NNBp L g3"
            m4, _ = push_seq(m3, ["a7a8n", "b6a7", "b7b8b"])
            verify_both_colors(m4, fen)
            results.append(("NNBp", fen, " ".join(m4)))
        else:
            fen = "5KBN/5N1k/7p/8/8/8/8/8 b - - 0 1"
            mvs0, _ = strip_base({chess.G2, chess.F2, chess.B1}, {chess.H7, chess.G8, chess.C7},
                                 promo=[(chess.BLACK, 2, 'n', False)], ops=[('push', chess.H7, chess.H6)])
            g1 = {chess.G6: chess.Piece(chess.PAWN, chess.WHITE), chess.F2: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.E5: chess.Piece(chess.KING, chess.WHITE), chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.C5: chess.Piece(chess.KING, chess.BLACK), chess.H6: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.H7: chess.Piece(chess.KNIGHT, chess.BLACK), chess.B4: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
            assert m1 is not None, "w3 NNBp R g1"
            m1b, _ = push_seq(m1, ["g6h7"])
            g2 = {chess.H7: chess.Piece(chess.PAWN, chess.WHITE), chess.F6: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.E5: chess.Piece(chess.KING, chess.WHITE), chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.C5: chess.Piece(chess.KING, chess.BLACK), chess.H6: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.G7: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m2, _ = route_to_board(m1b, g2, goal_turn=chess.WHITE, allow_pawn_moves=True, pinned_squares={chess.H7})
            assert m2 is not None, "w3 NNBp R g2"
            m2b, _ = push_seq(m2, ["f6g7"])
            g3 = {chess.H7: chess.Piece(chess.PAWN, chess.WHITE), chess.G7: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.F8: chess.Piece(chess.KING, chess.WHITE), chess.F7: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.G6: chess.Piece(chess.KING, chess.BLACK), chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
            m3, _ = route_to_board(m2b, g3, goal_turn=chess.WHITE, pinned_squares={chess.H7, chess.G7})
            assert m3 is not None, "w3 NNBp R g3"
            m4, _ = push_seq(m3, ["h7h8n", "g6h7", "g7g8b"])
            verify_both_colors(m4, fen)
            results.append(("NNBp", fen, " ".join(m4)))

    # 2. NBBp: BBK5/k1N5/1p6 (pb6, Ba8 trapped behind Pb7+pb6!) & mirror 5KBB/5N1k/6p1!
    #    Line (L): Pa2->a8=B (promotes FIRST!), pb7-b6, Pc2->c6xb7 (Pb7 above pb6!), Kc8, Nc7, ka6 (Black to move!) -> ... ka6-a7, b7-b8=B#!
    for side in ('L', 'R'):
        if side == 'L':
            fen = "BBK5/k1N5/1p6/8/8/8/8/8 b - - 0 1"
            mvs0, _ = strip_base({chess.A2, chess.C2, chess.B1}, {chess.B7, chess.G8},
                                 ops=[('push', chess.B7, chess.B6)])
            # Stage 1: Pa2->a7, Pc2->c6, ng8->b7, White to move -> a7-a8=B, k waiting, c6xb7!
            g1 = {chess.A7: chess.Piece(chess.PAWN, chess.WHITE), chess.C6: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.D5: chess.Piece(chess.KING, chess.WHITE), chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.F5: chess.Piece(chess.KING, chess.BLACK), chess.B6: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.B7: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
            assert m1 is not None, "w3 NBBp L g1"
            m1b, _ = push_seq(m1, ["a7a8b", "f5g6", "c6b7"])
            # Stage 2: route Kc8, Nd5, ka6 (White to move, Ba8 & Pb7 pinned!) -> 1. Nd5-c7+ ka6-a7 2. b7-b8=B#!
            g2 = {chess.A8: chess.Piece(chess.BISHOP, chess.WHITE), chess.B7: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.C8: chess.Piece(chess.KING, chess.WHITE), chess.D5: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.A6: chess.Piece(chess.KING, chess.BLACK), chess.B6: chess.Piece(chess.PAWN, chess.BLACK)}
            m2, _ = route_to_board(m1b, g2, goal_turn=chess.WHITE, pinned_squares={chess.A8, chess.B7})
            assert m2 is not None, "w3 NBBp L g2"
            m3, _ = push_seq(m2, ["d5c7", "a6a7", "b7b8b"])
            verify_both_colors(m3, fen)
            results.append(("NBBp", fen, " ".join(m3)))
        else:
            fen = "5KBB/5N1k/6p1/8/8/8/8/8 b - - 0 1"
            mvs0, _ = strip_base({chess.H2, chess.F2, chess.B1}, {chess.G7, chess.G8},
                                 ops=[('push', chess.G7, chess.G6)])
            g1 = {chess.H7: chess.Piece(chess.PAWN, chess.WHITE), chess.F6: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.E5: chess.Piece(chess.KING, chess.WHITE), chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.C5: chess.Piece(chess.KING, chess.BLACK), chess.G6: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.G7: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
            assert m1 is not None, "w3 NBBp R g1"
            m1b, _ = push_seq(m1, ["h7h8b", "c5b6", "f6g7"])
            g2 = {chess.H8: chess.Piece(chess.BISHOP, chess.WHITE), chess.G7: chess.Piece(chess.PAWN, chess.WHITE),
                  chess.F8: chess.Piece(chess.KING, chess.WHITE), chess.E5: chess.Piece(chess.KNIGHT, chess.WHITE),
                  chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.G6: chess.Piece(chess.PAWN, chess.BLACK)}
            m2, _ = route_to_board(m1b, g2, goal_turn=chess.WHITE, pinned_squares={chess.H8, chess.G7})
            assert m2 is not None, "w3 NBBp R g2"
            m3, _ = push_seq(m2, ["e5f7", "h6h7", "g7g8b"])
            verify_both_colors(m3, fen)
            results.append(("NBBp", fen, " ".join(m3)))

    # 3. NBBp: BN6/8/1pk5/4B3/2K5/8/8/8 b -> 1. Bf6-e5+ kd6-c6 2. b7-b8=N# (with Ba8 promoted FIRST & c6xb7!)
    fen = "BN6/8/1pk5/4B3/2K5/8/8/8 b - - 0 1"
    # Note: Be5 is LIGHT (4+4=8 EVEN = DARK!! Wait: e=4, rank5=4 -> 8 EVEN = DARK -> Bc1! Ba8 is LIGHT -> Pa2->a8=B!)
    mvs0, _ = strip_base({chess.A2, chess.C2, chess.C1}, {chess.B7, chess.G8},
                         ops=[('push', chess.B7, chess.B6)])
    g1 = {chess.A7: chess.Piece(chess.PAWN, chess.WHITE), chess.C6: chess.Piece(chess.PAWN, chess.WHITE),
          chess.E3: chess.Piece(chess.KING, chess.WHITE), chess.G3: chess.Piece(chess.BISHOP, chess.WHITE),
          chess.G5: chess.Piece(chess.KING, chess.BLACK), chess.B6: chess.Piece(chess.PAWN, chess.BLACK),
          chess.B7: chess.Piece(chess.KNIGHT, chess.BLACK)}
    m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
    assert m1 is not None, "w3 NBBp #3 g1"
    m1b, _ = push_seq(m1, ["a7a8b", "g5g6", "c6b7"])
    # Route Kc4, kd6, Bf6 (Wait: Bf6 is DARK 5+5=10 EVEN = DARK, Bf6->e5 checks kd6? No, f6->e5 is 1 diag; e5 checks d6? YES! (4,4)->(3,5) is 1 diag!)
    # Wait: make sure Bf6 doesn't check kd6! f6=(5,5), d6=(3,5) -> NOT diagonal! Wait: Bf6->e5 checks kd6!
    g2 = {chess.A8: chess.Piece(chess.BISHOP, chess.WHITE), chess.B7: chess.Piece(chess.PAWN, chess.WHITE),
          chess.C4: chess.Piece(chess.KING, chess.WHITE), chess.F6: chess.Piece(chess.BISHOP, chess.WHITE),
          chess.D6: chess.Piece(chess.KING, chess.BLACK), chess.B6: chess.Piece(chess.PAWN, chess.BLACK)}
    m2, _ = route_to_board(m1b, g2, goal_turn=chess.WHITE, pinned_squares={chess.A8, chess.B7})
    assert m2 is not None, "w3 NBBp #3 g2"
    m3, _ = push_seq(m2, ["f6e5", "d6c6", "b7b8n"])
    verify_both_colors(m3, fen)
    results.append(("NBBp", fen, " ".join(m3)))

    print(f"P2 w=3 (ALL 5 remaining): {len(results)}/5 VERIFIED (W+B)!", flush=True)
    return results


def prove_w2_all29():
    """Prove all 29 remaining w=2 positions (NBpp:10, NBpb:2, BBpp:10, BBpb:7)."""
    results = []

    # ------------------------------------------------------------------
    # Group 1 (6 NBpp): double-check b7-b8=N# / g7-g8=N# after Black pawn capture!
    #   a) 1NB5/p7/k1K5/p7 -> 1... pb6xa5 2. b7-b8=N#   (and mirror 5BN1/7p/5K1k/7p)
    #   b) 1NB5/p7/kp6/8/{K7,1K6} -> 1... pc7xb6 2. b7-b8=N#  (and mirrors 5BN1/7p/6pk/8/{6K1,7K})
    # ------------------------------------------------------------------
    # 1a: Left 1NB5/p7/k1K5/p7: Bc8 (LIGHT -> Bf1!), Pb2->b7 (unobstructed? b-file has pb7 -> push pb7->b6, White a2? No pa7!
    #     White c2->c6xb7 using Black sac knight ng8! Plus White sac knight Nb1 captured on a5!)
    for side in ('L', 'R'):
        if side == 'L':
            fen = "1NB5/p7/k1K5/p7/8/8/8/8 b - - 0 1"
            mvs0, _ = strip_base({chess.C2, chess.F1, chess.B1}, {chess.A7, chess.B7, chess.G8},
                                 ops=[('push', chess.B7, chess.B6)])
            # Stage 1: Pc2->c6, ng8->b7, White to move -> c6xb7!
            g1 = {chess.C6: chess.Piece(chess.PAWN, chess.WHITE), chess.E4: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.F4: chess.Piece(chess.KING, chess.WHITE),
                  chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.A7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.B6: chess.Piece(chess.PAWN, chess.BLACK), chess.B7: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
            assert m1 is not None, "w2 G1a L s1"
            m1b, _ = push_seq(m1, ["c6b7"])
            # Stage 2a: park Bc8 and ka6 FIRST (keep K on h2, N on g2 so entire middle board is open for k->a6!)
            g2a = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.C8: chess.Piece(chess.BISHOP, chess.WHITE),
                   chess.G2: chess.Piece(chess.KNIGHT, chess.WHITE), chess.H2: chess.Piece(chess.KING, chess.WHITE),
                   chess.A6: chess.Piece(chess.KING, chess.BLACK), chess.A7: chess.Piece(chess.PAWN, chess.BLACK),
                   chess.B6: chess.Piece(chess.PAWN, chess.BLACK)}
            wps = {(chess.WHITE, chess.BISHOP): [chess.F5, chess.D7, chess.C8]}
            m2a, _ = route_smart(m1b, g2a, pinned_squares={chess.B7}, waypoints_map=wps)
            assert m2a is not None, "w2 G1a L s2a"
            g2 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.C8: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.A5: chess.Piece(chess.KNIGHT, chess.WHITE), chess.C6: chess.Piece(chess.KING, chess.WHITE),
                  chess.A6: chess.Piece(chess.KING, chess.BLACK), chess.A7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.B6: chess.Piece(chess.PAWN, chess.BLACK)}
            m2, _ = route_smart(m2a, g2, goal_turn=chess.BLACK, pinned_squares={chess.B7, chess.C8})
            assert m2 is not None, "w2 G1a L s2"
            m3, _ = push_seq(m2, ["b6a5", "b7b8n"])
            verify_both_colors(m3, fen)
            results.append(("NBpp", fen, " ".join(m3)))
        else:
            fen = "5BN1/7p/5K1k/7p/8/8/8/8 b - - 0 1"
            # Bf8 is DARK (5+7=12 EVEN -> Bc1!)
            mvs0, _ = strip_base({chess.F2, chess.C1, chess.B1}, {chess.H7, chess.G7, chess.G8},
                                 ops=[('push', chess.G7, chess.G6)])
            g1 = {chess.F6: chess.Piece(chess.PAWN, chess.WHITE), chess.D4: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.C4: chess.Piece(chess.KING, chess.WHITE),
                  chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.G6: chess.Piece(chess.PAWN, chess.BLACK), chess.G7: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m1, _ = route_to_board(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
            assert m1 is not None, "w2 G1a R s1"
            m1b, _ = push_seq(m1, ["f6g7"])
            g2a = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F8: chess.Piece(chess.BISHOP, chess.WHITE),
                   chess.C2: chess.Piece(chess.KNIGHT, chess.WHITE), chess.B2: chess.Piece(chess.KING, chess.WHITE),
                   chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                   chess.G6: chess.Piece(chess.PAWN, chess.BLACK)}
            m2a, _ = route_smart(m1b, g2a, pinned_squares={chess.G7})
            assert m2a is not None, "w2 G1a R s2a"
            g2 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F8: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.H5: chess.Piece(chess.KNIGHT, chess.WHITE), chess.F6: chess.Piece(chess.KING, chess.WHITE),
                  chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.G6: chess.Piece(chess.PAWN, chess.BLACK)}
            m2, _ = route_smart(m2a, g2, goal_turn=chess.BLACK, pinned_squares={chess.G7, chess.F8})
            assert m2 is not None, "w2 G1a R s2"
            m3, _ = push_seq(m2, ["g6h5", "g7g8n"])
            verify_both_colors(m3, fen)
            results.append(("NBpp", fen, " ".join(m3)))

    # 1b: 4 positions 1NB5/p7/kp6/8/{K7,1K6} & mirrors 5BN1/7p/6pk/8/{6K1,7K}
    #     Super easy! Black keeps {pa7, pc7}, White keeps {Pb2, Bf1 (or Bc1), Nb1 (sac)}!
    #     Pb2 walks STRAIGHT to b7 (b-file is empty!), Bc8 walks to c8, Nb6 sits on b6, 1... pc7xb6 2. b7-b8=N#!
    for side, k_sq, fen in [
        ('L', chess.A4, "1NB5/p7/kp6/8/K7/8/8/8 b - - 0 1"),
        ('L', chess.B4, "1NB5/p7/kp6/8/1K6/8/8/8 b - - 0 1"),
        ('R', chess.G4, "5BN1/7p/6pk/8/6K1/8/8/8 b - - 0 1"),
        ('R', chess.H4, "5BN1/7p/6pk/8/7K/8/8/8 b - - 0 1"),
    ]:
        if side == 'L':
            mvs0, _ = strip_base({chess.B2, chess.F1, chess.B1}, {chess.A7, chess.C7})
            # Stage 1: park Bc8 FIRST (while pc7 is on c7, c8 is reached via b7 BEFORE Pb2 reaches b7!!)
            g1 = {chess.B2: chess.Piece(chess.PAWN, chess.WHITE), chess.C8: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.E2: chess.Piece(chess.KING, chess.WHITE),
                  chess.G5: chess.Piece(chess.KING, chess.BLACK), chess.A7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.C7: chess.Piece(chess.PAWN, chess.BLACK)}
            wps = {(chess.WHITE, chess.BISHOP): [chess.A6, chess.C8]}
            m1, _ = route_to_board(mvs0, g1, waypoints_map=wps)
            assert m1 is not None, f"w2 G1b L s1 {fen}"
            # Stage 2a: push Pb2->b7 and bring k->a6 while K waits on e2 and N waits on e4!
            g2a = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.C8: chess.Piece(chess.BISHOP, chess.WHITE),
                   chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.E2: chess.Piece(chess.KING, chess.WHITE),
                   chess.A6: chess.Piece(chess.KING, chess.BLACK), chess.A7: chess.Piece(chess.PAWN, chess.BLACK),
                   chess.C7: chess.Piece(chess.PAWN, chess.BLACK)}
            m2a, _ = route_smart(m1, g2a, allow_pawn_moves=True, pinned_squares={chess.C8})
            assert m2a is not None, f"w2 G1b L s2a {fen}"
            # Stage 2b: bring K -> b3 (leaves a5 open for ka6 so White-to-move parity is trivial!), N -> b6, then 1. Kb3-k_sq pc7xb6 2. b7-b8=N#!
            g2 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.C8: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.B6: chess.Piece(chess.KNIGHT, chess.WHITE), chess.B3: chess.Piece(chess.KING, chess.WHITE),
                  chess.A6: chess.Piece(chess.KING, chess.BLACK), chess.A7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.C7: chess.Piece(chess.PAWN, chess.BLACK)}
            m2, _ = route_smart(m2a, g2, goal_turn=chess.WHITE, pinned_squares={chess.C8, chess.B7})
            assert m2 is not None, f"w2 G1b L s2 {fen}"
            m3, _ = push_seq(m2, [chess.Move(chess.B3, k_sq).uci(), "c7b6", "b7b8n"])
            verify_both_colors(m3, fen)
            results.append(("NBpp", fen, " ".join(m3)))
        else:
            mvs0, _ = strip_base({chess.G2, chess.C1, chess.B1}, {chess.H7, chess.F7})
            g1 = {chess.G2: chess.Piece(chess.PAWN, chess.WHITE), chess.F8: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.D2: chess.Piece(chess.KING, chess.WHITE),
                  chess.B5: chess.Piece(chess.KING, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.F7: chess.Piece(chess.PAWN, chess.BLACK)}
            wps = {(chess.WHITE, chess.BISHOP): [chess.H6, chess.F8]}
            m1, _ = route_to_board(mvs0, g1, waypoints_map=wps)
            assert m1 is not None, f"w2 G1b R s1 {fen}"
            g2a = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F8: chess.Piece(chess.BISHOP, chess.WHITE),
                   chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.D2: chess.Piece(chess.KING, chess.WHITE),
                   chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                   chess.F7: chess.Piece(chess.PAWN, chess.BLACK)}
            m2a, _ = route_smart(m1, g2a, allow_pawn_moves=True, pinned_squares={chess.F8})
            assert m2a is not None, f"w2 G1b R s2a {fen}"
            g2 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F8: chess.Piece(chess.BISHOP, chess.WHITE),
                  chess.G6: chess.Piece(chess.KNIGHT, chess.WHITE), chess.G3: chess.Piece(chess.KING, chess.WHITE),
                  chess.H6: chess.Piece(chess.KING, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.F7: chess.Piece(chess.PAWN, chess.BLACK)}
            m2, _ = route_smart(m2a, g2, goal_turn=chess.WHITE, pinned_squares={chess.F8, chess.G7})
            assert m2 is not None, f"w2 G1b R s2 {fen}"
            m3, _ = push_seq(m2, [chess.Move(chess.G3, k_sq).uci(), "f7g6", "g7g8n"])
            verify_both_colors(m3, fen)
            results.append(("NBpp", fen, " ".join(m3)))

    # ------------------------------------------------------------------
    # Group 2 (8 positions: 4 NBpp + 4 BBpp):
    #   6B1/5K1k/{6Np,5pNp,5B1p}/{6p1,8,5p2,7p}  -> 1... kh8-h7 2. g7-g8=B#
    #   1B6/k1K5/{pN6,pNp5,p1B5}/{1p6,8,p7,2p5}  -> 1... ka8-a7 2. b7-b8=B#
    #   Wait: in ALL 8, either Pg7 is ABOVE pg5 (via f6xg7) or Pg7 walks straight up g-file (when Black pawns on f,h)!
    #   AND kh8 is ALREADY on h8 BEFORE Pg7 reaches g7 (wait: Pg7 does NOT block h8-h7, kh8 can just walk in or be parked on h8)!
    # ------------------------------------------------------------------
    g2_cases = [
        ("NBpp", "6B1/5K1k/6Np/6p1/8/8/8/8 b - - 0 1", 'R', chess.Piece(chess.KNIGHT, chess.WHITE), chess.G6, [chess.H6, chess.G5]),
        ("NBpp", "6B1/5K1k/5pNp/8/8/8/8/8 b - - 0 1", 'R', chess.Piece(chess.KNIGHT, chess.WHITE), chess.G6, [chess.H6, chess.F6]),
        ("NBpp", "1B6/k1K5/pN6/1p6/8/8/8/8 b - - 0 1", 'L', chess.Piece(chess.KNIGHT, chess.WHITE), chess.B6, [chess.A6, chess.B5]),
        ("NBpp", "1B6/k1K5/pNp5/8/8/8/8/8 b - - 0 1", 'L', chess.Piece(chess.KNIGHT, chess.WHITE), chess.B6, [chess.A6, chess.C6]),
        ("BBpp", "6B1/5K1k/5B1p/5p2/8/8/8/8 b - - 0 1", 'R', chess.Piece(chess.BISHOP, chess.WHITE), chess.F6, [chess.H6, chess.F5]),
        ("BBpp", "6B1/5K1k/5B1p/7p/8/8/8/8 b - - 0 1", 'R', chess.Piece(chess.BISHOP, chess.WHITE), chess.F6, [chess.H6, chess.H5]),
        ("BBpp", "1B6/k1K5/p1B5/p7/8/8/8/8 b - - 0 1", 'L', chess.Piece(chess.BISHOP, chess.WHITE), chess.C6, [chess.A6, chess.A5]),
        ("BBpp", "1B6/k1K5/p1B5/2p5/8/8/8/8 b - - 0 1", 'L', chess.Piece(chess.BISHOP, chess.WHITE), chess.C6, [chess.A6, chess.C5]),
    ]
    for inv, fen, side, w_pc, w_sq, bp_sqs in g2_cases:
        w_orig = chess.B1 if w_pc.piece_type == chess.KNIGHT else (chess.F1 if (chess.square_rank(w_sq)+chess.square_file(w_sq))%2 else chess.C1)
        bp_files = [chess.square_file(s) for s in bp_sqs]
        wp_target = chess.G7 if side == 'R' else chess.B7
        wp_tf = chess.square_file(wp_target)

        # Subcase 2A (NBpp with Ng6/Nb6): use FREE White bishop (Bc1=DARK on R, Bf1=LIGHT on L) as sacrifice
        # (never checks kh7/ka7!) and step Ke7-f7 / Kd7-c7 on last White move so k oscillates h7<->g8 / a7<->b8!
        if w_pc.piece_type == chess.KNIGHT:
            if side == 'R' and chess.G5 in bp_sqs:
                # 6B1/5K1k/6Np/6p1: 1. Ke7-f7 pf6xg5 2. g7-g8=B# (with Bg5 from Bc1!)
                mvs0, _ = strip_base({chess.G2, chess.B1, chess.C1}, {chess.F7, chess.H7},
                                     ops=[('push', chess.F7, chess.F6), ('push', chess.H7, chess.H6)])
                g_e1 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.D2: chess.Piece(chess.BISHOP, chess.WHITE), chess.E4: chess.Piece(chess.KING, chess.WHITE),
                        chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.F6: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                g_e = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.G6: chess.Piece(chess.KNIGHT, chess.WHITE),
                       chess.G5: chess.Piece(chess.BISHOP, chess.WHITE), chess.E7: chess.Piece(chess.KING, chess.WHITE),
                       chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.F6: chess.Piece(chess.PAWN, chess.BLACK),
                       chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                m1, _ = route_smart(mvs0, g_e1, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2A1 R s1 {fen}"
                m2, _ = route_smart(m1, g_e, goal_turn=chess.WHITE, pinned_squares={chess.G7})
                assert m2 is not None, f"w2 G2A1 R s2 {fen}"
                m3, _ = push_seq(m2, ["e7f7", "f6g5", "g7g8b"])
            elif side == 'L' and chess.B5 in bp_sqs:
                # 1B6/k1K5/pN6/1p6: 1. Kd7-c7 pc6xb5 2. b7-b8=B# (with Bb5 from Bf1!)
                mvs0, _ = strip_base({chess.B2, chess.B1, chess.F1}, {chess.C7, chess.A7},
                                     ops=[('push', chess.C7, chess.C6), ('push', chess.A7, chess.A6)])
                g_e1 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.E2: chess.Piece(chess.BISHOP, chess.WHITE), chess.D4: chess.Piece(chess.KING, chess.WHITE),
                        chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.C6: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                g_e = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.B6: chess.Piece(chess.KNIGHT, chess.WHITE),
                       chess.B5: chess.Piece(chess.BISHOP, chess.WHITE), chess.D6: chess.Piece(chess.KING, chess.WHITE),
                       chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.C6: chess.Piece(chess.PAWN, chess.BLACK),
                       chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                m1, b1 = route_smart(mvs0, g_e1, goal_turn=chess.BLACK, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2A1 L s1 {fen}"
                m3, _ = push_seq(m1, ["a7b8", "e4c3", "b8a7", "c3a4", "a7b8", "a4b6", "b8a7",
                                      "e2b5", "a7b8", "d4e4", "b8a7", "e4e5", "a7b8", "e5d6", "b8a7",
                                      "d6c7", "c6b5", "b7b8b"])
            elif side == 'R':
                # 6B1/5K1k/5pNp/8: 1. Ke6-f7 pe7xf6 2. g7-g8=B# (with Bf6 from Bc1!)
                mvs0, _ = strip_base({chess.G2, chess.B1, chess.C1}, {chess.E7, chess.H7},
                                     ops=[('push', chess.H7, chess.H6)])
                g_e1 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.D2: chess.Piece(chess.BISHOP, chess.WHITE), chess.E4: chess.Piece(chess.KING, chess.WHITE),
                        chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.E7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                g_e = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.G6: chess.Piece(chess.KNIGHT, chess.WHITE),
                       chess.F6: chess.Piece(chess.BISHOP, chess.WHITE), chess.E6: chess.Piece(chess.KING, chess.WHITE),
                       chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.E7: chess.Piece(chess.PAWN, chess.BLACK),
                       chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                m1, _ = route_smart(mvs0, g_e1, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2A2 R s1 {fen}"
                m2, _ = route_smart(m1, g_e, goal_turn=chess.WHITE, pinned_squares={chess.G7})
                assert m2 is not None, f"w2 G2A2 R s2 {fen}"
                m3, _ = push_seq(m2, ["e6f7", "e7f6", "g7g8b"])
            else:
                # 1B6/k1K5/pNp5/8: 1. Kd6-c7 pd7xc6 2. b7-b8=B# (with Bc6 from Bf1!)
                mvs0, _ = strip_base({chess.B2, chess.B1, chess.F1}, {chess.D7, chess.A7},
                                     ops=[('push', chess.A7, chess.A6)])
                g_e1 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.E2: chess.Piece(chess.BISHOP, chess.WHITE), chess.D4: chess.Piece(chess.KING, chess.WHITE),
                        chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.D7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                g_e = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.B6: chess.Piece(chess.KNIGHT, chess.WHITE),
                       chess.C6: chess.Piece(chess.BISHOP, chess.WHITE), chess.D6: chess.Piece(chess.KING, chess.WHITE),
                       chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.D7: chess.Piece(chess.PAWN, chess.BLACK),
                       chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                m1, _ = route_smart(mvs0, g_e1, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2A2 L s1 {fen}"
                m2, _ = route_smart(m1, g_e, goal_turn=chess.WHITE, pinned_squares={chess.B7})
                assert m2 is not None, f"w2 G2A2 L s2 {fen}"
                m3, _ = push_seq(m2, ["d6c7", "d7c6", "b7b8b"])
            verify_both_colors(m3, fen)
            results.append((inv, fen, " ".join(m3)))
            continue

        # Subcase 2B (BBpp with Bf6 / Bc6):
        #   6B1/5K1k/5B1p/5p2 -> 1. Ke7-f7 pe6xf5 2. g7-g8=B# (White sac Nf5!)
        #   1B6/k1K5/p1B5/2p5 -> 1. Kd7-c7 pd6xc5 2. b7-b8=B# (White sac Nc5!)
        #   6B1/5K1k/5B1p/7p  -> 1. Ke7-f7 pg6xh5 2. g7-g8=B# (Pg7 via f6xg7, White sac Nh5!)
        #   1B6/k1K5/p1B5/p7  -> 1. Kd7-c7 pb6xa5 2. b7-b8=B# (Pb7 via c6xb7, White sac Na5!)
        if len(set(bp_files)) == 1:
            if side == 'R':
                mvs0, _ = strip_base({chess.F2, chess.C1, chess.B1}, {chess.G7, chess.H7, chess.G8},
                                     ops=[('push', chess.G7, chess.G6), ('push', chess.H7, chess.H6)])
                # Stage 1: f6xg7 (Pg7 above pg6!)
                g1 = {chess.F6: chess.Piece(chess.PAWN, chess.WHITE), chess.D2: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.E4: chess.Piece(chess.KING, chess.WHITE),
                      chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.G6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.H6: chess.Piece(chess.PAWN, chess.BLACK), chess.G7: chess.Piece(chess.KNIGHT, chess.BLACK)}
                m1, _ = route_smart(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2B doub R s1 {fen}"
                m1b, _ = push_seq(m1, ["f6g7"])
                g2 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F6: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.H5: chess.Piece(chess.KNIGHT, chess.WHITE), chess.E7: chess.Piece(chess.KING, chess.WHITE),
                      chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.G6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                m2, _ = route_smart(m1b, g2, goal_turn=chess.WHITE, pinned_squares={chess.G7})
                assert m2 is not None, f"w2 G2B doub R s2 {fen}"
                m3, _ = push_seq(m2, ["e7f7", "g6h5", "g7g8b"])
            else:
                mvs0, _ = strip_base({chess.C2, chess.F1, chess.B1}, {chess.B7, chess.A7, chess.G8},
                                     ops=[('push', chess.B7, chess.B6), ('push', chess.A7, chess.A6)])
                g1 = {chess.C6: chess.Piece(chess.PAWN, chess.WHITE), chess.E2: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.D4: chess.Piece(chess.KING, chess.WHITE),
                      chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.B6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.A6: chess.Piece(chess.PAWN, chess.BLACK), chess.B7: chess.Piece(chess.KNIGHT, chess.BLACK)}
                m1, _ = route_smart(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2B doub L s1 {fen}"
                m1b, _ = push_seq(m1, ["c6b7"])
                g2 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.C6: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.A5: chess.Piece(chess.KNIGHT, chess.WHITE), chess.D7: chess.Piece(chess.KING, chess.WHITE),
                      chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.B6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                m2, _ = route_smart(m1b, g2, goal_turn=chess.WHITE, pinned_squares={chess.B7})
                assert m2 is not None, f"w2 G2B doub L s2 {fen}"
                m3, _ = push_seq(m2, ["d7c7", "b6a5", "b7b8b"])
        else:
            if side == 'R':
                mvs0, _ = strip_base({chess.G2, chess.C1, chess.B1}, {chess.E7, chess.H7},
                                     ops=[('push', chess.E7, chess.E6), ('push', chess.H7, chess.H6)])
                g1 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.D2: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.D4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.E4: chess.Piece(chess.KING, chess.WHITE),
                      chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.E6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                g2 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F6: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.F5: chess.Piece(chess.KNIGHT, chess.WHITE), chess.E7: chess.Piece(chess.KING, chess.WHITE),
                      chess.H7: chess.Piece(chess.KING, chess.BLACK), chess.E6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.H6: chess.Piece(chess.PAWN, chess.BLACK)}
                m1, _ = route_smart(mvs0, g1, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2B R s1 {fen}"
                m2, _ = route_smart(m1, g2, goal_turn=chess.WHITE, pinned_squares={chess.G7})
                assert m2 is not None, f"w2 G2B R s2 {fen}"
                m3, _ = push_seq(m2, ["e7f7", "e6f5", "g7g8b"])
            else:
                mvs0, _ = strip_base({chess.B2, chess.F1, chess.B1}, {chess.D7, chess.A7},
                                     ops=[('push', chess.D7, chess.D6), ('push', chess.A7, chess.A6)])
                g1 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.E2: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.E4: chess.Piece(chess.KNIGHT, chess.WHITE), chess.D4: chess.Piece(chess.KING, chess.WHITE),
                      chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.D6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                g2 = {chess.B7: chess.Piece(chess.PAWN, chess.WHITE), chess.C6: chess.Piece(chess.BISHOP, chess.WHITE),
                      chess.C5: chess.Piece(chess.KNIGHT, chess.WHITE), chess.D7: chess.Piece(chess.KING, chess.WHITE),
                      chess.A7: chess.Piece(chess.KING, chess.BLACK), chess.D6: chess.Piece(chess.PAWN, chess.BLACK),
                      chess.A6: chess.Piece(chess.PAWN, chess.BLACK)}
                m1, _ = route_smart(mvs0, g1, allow_pawn_moves=True)
                assert m1 is not None, f"w2 G2B L s1 {fen}"
                m2, _ = route_smart(m1, g2, goal_turn=chess.WHITE, pinned_squares={chess.B7})
                assert m2 is not None, f"w2 G2B L s2 {fen}"
                m3, _ = push_seq(m2, ["d7c7", "d6c5", "b7b8b"])
        verify_both_colors(m3, fen)
        results.append((inv, fen, " ".join(m3)))

    # ------------------------------------------------------------------
    # Group 3 (6 positions: 2 NBpb + 4 BBpb `bB6/k1K5/1p6/...`):
    #   ba8 parked on a8 BEFORE pb7-b6, then a6xb7 (Pb7 above pb6!), then 1. <check>+ ka6-a7 2. b7-b8=B#!
    # ------------------------------------------------------------------
    g3_cases = [
        ("NBpb", "bB6/k1K5/1p6/8/1N6/8/8/8 b - - 0 1", chess.Piece(chess.KNIGHT, chess.WHITE), chess.C2, "c2b4"),
        ("NBpb", "bB6/k1K5/1p6/2N5/8/8/8/8 b - - 0 1", chess.Piece(chess.KNIGHT, chess.WHITE), chess.D3, "d3c5"),
        ("BBpb", "bB6/k1K5/1p6/8/8/8/4B3/8 b - - 0 1", chess.Piece(chess.BISHOP, chess.WHITE), chess.D1, "d1e2"),
        ("BBpb", "bB6/k1K5/1p6/8/8/3B4/8/8 b - - 0 1", chess.Piece(chess.BISHOP, chess.WHITE), chess.C2, "c2d3"),
        ("BBpb", "bB6/k1K5/1p6/8/2B5/8/8/8 b - - 0 1", chess.Piece(chess.BISHOP, chess.WHITE), chess.B3, "b3c4"),
        ("BBpb", "bB6/k1K5/1p6/1B6/8/8/8/8 b - - 0 1", chess.Piece(chess.BISHOP, chess.WHITE), chess.A4, "a4b5"),
    ]
    # Note: e2/d3/c4/b5 are ALL LIGHT squares (4+1=5, 3+2=5, 2+3=5, 1+4=5 ODD = LIGHT -> Bf1!)
    # And ba8 is LIGHT (0+7=7 ODD -> bc8!).
    for inv, fen, w_pc, w_pre, chk_uci in g3_cases:
        w_orig = chess.B1 if w_pc.piece_type == chess.KNIGHT else chess.F1
        # Keep Pa2 (captures a6xb7!), w_orig, Black {pb7, bc8, ng8}!
        mvs0, _ = strip_base({chess.A2, w_orig}, {chess.B7, chess.C8, chess.G8})
        # Stage 1: walk bc8 -> a8 (via c8-a6-b7? pb7 blocks b7! Walk bc8->a6->b5->... wait a8 only connects to b7!!
        #          AHA!! a8 ONLY connects to b7! So bc8 CANNOT enter a8 while pb7 is on b7!
        #          Wait: push pb7-b6 FIRST, THEN walk bc8 -> b7 -> a8, THEN a6xb7!!
        #          YES!! b7 is EMPTY after pb7-b6, so bc8 walks straight c8->d7->b5->a6->b7->a8!!
        mvs0, _ = strip_base({chess.A2, w_orig}, {chess.B7, chess.C8, chess.G8},
                             ops=[('push', chess.B7, chess.B6)])
        g1 = {chess.A6: chess.Piece(chess.PAWN, chess.WHITE), chess.F4: w_pc,
              chess.E5: chess.Piece(chess.KING, chess.WHITE), chess.G5: chess.Piece(chess.KING, chess.BLACK),
              chess.B6: chess.Piece(chess.PAWN, chess.BLACK), chess.A8: chess.Piece(chess.BISHOP, chess.BLACK),
              chess.D6: chess.Piece(chess.KNIGHT, chess.BLACK)}
        if w_pc.piece_type == chess.BISHOP:
            g1.pop(chess.F4); g1[chess.F3] = w_pc  # f3=(2,5)=7 LIGHT
        wps = {(chess.BLACK, chess.BISHOP): [chess.D7, chess.C6, chess.B7, chess.A8]}
        m1, _ = route_smart(mvs0, g1, allow_pawn_moves=True, waypoints_map=wps)
        assert m1 is not None, f"w2 G3 s1 {fen}"
        # Stage 2: jump nd6 -> b7 (keeping ba8 pinned on a8!), White to move -> a6xb7!
        g2 = dict(g1); g2.pop(chess.D6); g2[chess.B7] = chess.Piece(chess.KNIGHT, chess.BLACK)
        m2, _ = route_smart(m1, g2, goal_turn=chess.WHITE, pinned_squares={chess.A8, chess.A6})
        assert m2 is not None, f"w2 G3 s2 {fen}"
        m2b, _ = push_seq(m2, ["a6b7"])
        # Stage 3: route Kc7, ka6, w_pc on w_pre (White to move, ba8 & Pb7 pinned!) -> 1. chk_uci ka6-a7 2. b7-b8=B#!
        g3 = {chess.A8: chess.Piece(chess.BISHOP, chess.BLACK), chess.B7: chess.Piece(chess.PAWN, chess.WHITE),
              chess.B6: chess.Piece(chess.PAWN, chess.BLACK), chess.C7: chess.Piece(chess.KING, chess.WHITE),
              chess.A6: chess.Piece(chess.KING, chess.BLACK), w_pre: w_pc}
        m3, _ = route_smart(m2b, g3, goal_turn=chess.WHITE, pinned_squares={chess.A8, chess.B7})
        assert m3 is not None, f"w2 G3 s3 {fen}"
        m4, _ = push_seq(m3, [chk_uci, "a6a7", "b7b8b"])
        verify_both_colors(m4, fen)
        results.append((inv, fen, " ".join(m4)))

    # ------------------------------------------------------------------
    # Group 4 (4 BBpp: kBK5/{p1p5/2B5, pBp5/8} & 5KBk/{5p1p/5B2, 5pBp/8}):
    #   Must capture a Black knight on the mating square (since Kc8 attacks b7 so ka8 cannot be Black's last move)!
    #   Line (L): Pb2->b8=B behind (pa7, pc7), keep Black ng8; park ka8 on a8 FIRST (while K on e5, B on f3),
    #             then route Kc8, Be4, n -> d4/d6 (Black to move) -> 1... n->{c6,b7} 2. Be4x{c6,b7}#!
    # ------------------------------------------------------------------
    g4_cases = [
        ("BBpp", "kBK5/p1p5/2B5/8/8/8/8/8 b - - 0 1", 'L', chess.E4, chess.D4, ["d4c6", "e4c6"]),
        ("BBpp", "kBK5/pBp5/8/8/8/8/8/8 b - - 0 1", 'L', chess.E4, chess.C5, ["c5b7", "e4b7"]),
        ("BBpp", "5KBk/5p1p/5B2/8/8/8/8/8 b - - 0 1", 'R', chess.G5, chess.E4, ["e4f6", "g5f6"]),
        ("BBpp", "5KBk/5pBp/8/8/8/8/8/8 b - - 0 1", 'R', chess.H6, chess.F5, ["f5g7", "h6g7"]),
    ]
    for inv, fen, side, b_pre, n_pre, tail in g4_cases:
        if side == 'L':
            mvs0, _ = strip_base({chess.B2, chess.F1}, {chess.A7, chess.C7, chess.G8},
                                 promo=[(chess.WHITE, 1, 'b', False)])  # Pb2->b8=B trapped behind pa7,pc7!
            # Stage 1: walk k -> a8 (via b7!) while K waits on e4, B waits on f3 (doesn't attack b7!), n on f5!
            g1 = {chess.B8: chess.Piece(chess.BISHOP, chess.WHITE), chess.E4: chess.Piece(chess.KING, chess.WHITE),
                  chess.F3: chess.Piece(chess.BISHOP, chess.WHITE), chess.A8: chess.Piece(chess.KING, chess.BLACK),
                  chess.A7: chess.Piece(chess.PAWN, chess.BLACK), chess.C7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.F5: chess.Piece(chess.KNIGHT, chess.BLACK)}
            wps = {(chess.BLACK, chess.KING): [chess.C6, chess.B7, chess.A8]}
            m1, _ = route_smart(mvs0, g1, pinned_squares={chess.B8}, waypoints_map=wps)
            assert m1 is not None, f"w2 G4 L s1 {fen}"
            # Stage 2: route Kc8, Be4, n->n_pre (Black to move, Bb8 & ka8 pinned; Black n moves freely!)
            g2 = {chess.B8: chess.Piece(chess.BISHOP, chess.WHITE), chess.C8: chess.Piece(chess.KING, chess.WHITE),
                  b_pre: chess.Piece(chess.BISHOP, chess.WHITE), chess.A8: chess.Piece(chess.KING, chess.BLACK),
                  chess.A7: chess.Piece(chess.PAWN, chess.BLACK), chess.C7: chess.Piece(chess.PAWN, chess.BLACK),
                  n_pre: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m2, _ = route_smart(m1, g2, goal_turn=chess.BLACK, pinned_squares={chess.B8, chess.A8})
            assert m2 is not None, f"w2 G4 L s2 {fen}"
            m3, _ = push_seq(m2, tail)
        else:
            mvs0, _ = strip_base({chess.G2, chess.C1}, {chess.F7, chess.H7, chess.G8},
                                 promo=[(chess.WHITE, 6, 'b', False)])  # Pg2->g8=B trapped behind pf7,ph7!
            g1 = {chess.G8: chess.Piece(chess.BISHOP, chess.WHITE), chess.D4: chess.Piece(chess.KING, chess.WHITE),
                  chess.B4: chess.Piece(chess.BISHOP, chess.WHITE), chess.H8: chess.Piece(chess.KING, chess.BLACK),
                  chess.F7: chess.Piece(chess.PAWN, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                  chess.C5: chess.Piece(chess.KNIGHT, chess.BLACK)}
            wps = {(chess.BLACK, chess.KING): [chess.F6, chess.G7, chess.H8]}
            m1, _ = route_smart(mvs0, g1, pinned_squares={chess.G8}, waypoints_map=wps)
            assert m1 is not None, f"w2 G4 R s1 {fen}"
            g2 = {chess.G8: chess.Piece(chess.BISHOP, chess.WHITE), chess.F8: chess.Piece(chess.KING, chess.WHITE),
                  b_pre: chess.Piece(chess.BISHOP, chess.WHITE), chess.H8: chess.Piece(chess.KING, chess.BLACK),
                  chess.F7: chess.Piece(chess.PAWN, chess.BLACK), chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
                  n_pre: chess.Piece(chess.KNIGHT, chess.BLACK)}
            m2, _ = route_smart(m1, g2, goal_turn=chess.BLACK, pinned_squares={chess.G8, chess.H8})
            assert m2 is not None, f"w2 G4 R s2 {fen}"
            m3, _ = push_seq(m2, tail)
        verify_both_colors(m3, fen)
        results.append((inv, fen, " ".join(m3)))

    # ------------------------------------------------------------------
    # Group 5 (4 positions: 2 BBpp + 2 BBpb with BOTH Ba8 & Bh8 trapped/promoted):
    #   BBpp: B6B/1p6/8/8/8/8/p7/k1K5  (Pa2->a8=B behind pb7, then h7-h8=B#!)
    #   BBpp: B6B/6p1/8/8/8/8/7p/5K1k  (Ph2->h8=B behind pg7, then a7-a8=B#!)
    #   BBpb: B6B/1p6/8/8/8/K7/8/kb6   (Pa2->a8=B behind pb7, then h7-h8=B#!)
    #   BBpb: B6B/1p6/8/8/8/8/b7/k1K5  (Pa2->a8=B behind pb7, then h7-h8=B#!)
    # ------------------------------------------------------------------
    # 5a: B6B/1p6/.../p7/k1K5 -> Pa2->a8=B! Wait: pa2 is ALSO on a-file!
    #     Black keeps {pb7, pc7}: pc7 captures White sac knight onto b6, then onto a5? No, we just need pa2 + pb7 AND Ba8!
    #     Even simpler: White keeps {Pa2, Ph2}, Black keeps {pa7, pb7} -> Black pushes a7->a2 FIRST, White captures b6xa7? No, pb7!
    #     WAIT: How did Ba8 get behind pb7 AND pa2?!
    #     White promoted Pa2->a8=B FIRST (with Black pawns {pb7, pc7}), AND Black's c7 pawn captured TWO White sac knights c7xb6xa5 and walked to a2!
    #     Wait: OR Black's a7 pawn started on a7, walked to a2, and White's Ba8 promoted via b7xa8=B? No, pb7 is on b7!
    #     YES!! c7xb6xa5->a2 leaves a-file FREE for Pa2->a8=B!!
    # 5a: B6B/1p6/.../p7/k1K5 -> extend_clean promotes Pa2->a8=B FIRST (a-file open!), THEN c7xb6xa5!
    # Stop pa on a3 (ka1 oscillates a1<->a2 freely!), Black to move -> 1... pa3-a2 2. h7-h8=B#!
    mvs0, _ = strip_base({chess.A2, chess.H2, chess.D2, chess.E2}, {chess.B7, chess.C7},
                         promo=[(chess.WHITE, 0, 'b', False), (chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True)],
                         ops=[('cap', chess.C7, chess.B6), ('cap', chess.B6, chess.A5)])
    g1b = {chess.A8: chess.Piece(chess.BISHOP, chess.WHITE), chess.H7: chess.Piece(chess.PAWN, chess.WHITE),
           chess.C1: chess.Piece(chess.KING, chess.WHITE), chess.A1: chess.Piece(chess.KING, chess.BLACK),
           chess.B7: chess.Piece(chess.PAWN, chess.BLACK), chess.A3: chess.Piece(chess.PAWN, chess.BLACK)}
    m2, _ = route_smart(mvs0, g1b, goal_turn=chess.BLACK, allow_pawn_moves=True, pinned_squares={chess.A8})
    assert m2 is not None, "w2 G5a s2"
    m3, _ = push_seq(m2, ["a3a2", "h7h8b"])
    fen = "B6B/1p6/8/8/8/8/p7/k1K5 b - - 0 1"
    verify_both_colors(m3, fen)
    results.append(("BBpp", fen, " ".join(m3)))

    # 5b: Mirror B6B/6p1/8/8/8/8/7p/5K1k -> stop ph on h3, Black to move -> 1... ph3-h2 2. a7-a8=B#!
    mvs0, _ = strip_base({chess.H2, chess.A2, chess.D2, chess.E2}, {chess.G7, chess.F7},
                         promo=[(chess.WHITE, 7, 'b', False), (chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True)],
                         ops=[('cap', chess.F7, chess.G6), ('cap', chess.G6, chess.H5)])
    g1b = {chess.H8: chess.Piece(chess.BISHOP, chess.WHITE), chess.A7: chess.Piece(chess.PAWN, chess.WHITE),
           chess.F1: chess.Piece(chess.KING, chess.WHITE), chess.H1: chess.Piece(chess.KING, chess.BLACK),
           chess.G7: chess.Piece(chess.PAWN, chess.BLACK), chess.H3: chess.Piece(chess.PAWN, chess.BLACK)}
    m2, _ = route_smart(mvs0, g1b, goal_turn=chess.BLACK, allow_pawn_moves=True, pinned_squares={chess.H8})
    assert m2 is not None, "w2 G5b s2"
    m3, _ = push_seq(m2, ["h3h2", "a7a8b"])
    fen = "B6B/6p1/8/8/8/8/7p/5K1k b - - 0 1"
    verify_both_colors(m3, fen)
    results.append(("BBpp", fen, " ".join(m3)))

    # 5c & 5d: BBpb B6B/1p6/8/8/8/K7/8/kb6 & B6B/1p6/8/8/8/8/b7/k1K5 (b1 and a2 are BOTH LIGHT -> bc8!)
    for wk_sq, bb_sq, fen in [
        (chess.A3, chess.B1, "B6B/1p6/8/8/8/K7/8/kb6 b - - 0 1"),
        (chess.C1, chess.A2, "B6B/1p6/8/8/8/8/b7/k1K5 b - - 0 1"),
    ]:
        mvs0, _ = strip_base({chess.A2, chess.H2}, {chess.B7, chess.C8},
                             promo=[(chess.WHITE, 0, 'b', False)])  # Pa2->a8=B trapped behind pb7!
        g = {chess.A8: chess.Piece(chess.BISHOP, chess.WHITE), chess.H7: chess.Piece(chess.PAWN, chess.WHITE),
             wk_sq: chess.Piece(chess.KING, chess.WHITE), chess.A1: chess.Piece(chess.KING, chess.BLACK),
             chess.B7: chess.Piece(chess.PAWN, chess.BLACK), bb_sq: chess.Piece(chess.BISHOP, chess.BLACK)}
        m1, _ = route_smart(mvs0, g, goal_turn=chess.WHITE, allow_pawn_moves=True, pinned_squares={chess.A8})
        assert m1 is not None, f"w2 G5cd {fen}"
        m2, _ = push_seq(m1, ["h7h8b"])
        verify_both_colors(m2, fen)
        results.append(("BBpb", fen, " ".join(m2)))

    # ------------------------------------------------------------------
    # Group 6 (1 BBpb: 6B1/5K1k/5B1b/6p1/8/8/8/8 b):
    #   bh6 is DARK (bf8!), Bf6 is DARK (Bc1!), Bg8 is LIGHT!
    #   Line: pg7-g6, f6xg7 (Pg7 above pg6!), route Kf7, kh7, Bf6, bh6 (Black to move!) -> 1... pg6-g5 2. g7-g8=B#!
    # ------------------------------------------------------------------
    fen = "6B1/5K1k/5B1b/6p1/8/8/8/8 b - - 0 1"
    mvs0, _ = strip_base({chess.F2, chess.C1}, {chess.G7, chess.F8, chess.G8},
                         ops=[('push', chess.G7, chess.G6)])
    g1 = {chess.F6: chess.Piece(chess.PAWN, chess.WHITE), chess.D4: chess.Piece(chess.BISHOP, chess.WHITE),
          chess.D5: chess.Piece(chess.KING, chess.WHITE), chess.H7: chess.Piece(chess.KING, chess.BLACK),
          chess.G6: chess.Piece(chess.PAWN, chess.BLACK), chess.F4: chess.Piece(chess.BISHOP, chess.BLACK),
          chess.G7: chess.Piece(chess.KNIGHT, chess.BLACK)}
    m1, _ = route_smart(mvs0, g1, goal_turn=chess.WHITE, allow_pawn_moves=True)
    assert m1 is not None, "w2 G6 s1"
    m1b, _ = push_seq(m1, ["f6g7"])
    g2 = {chess.G7: chess.Piece(chess.PAWN, chess.WHITE), chess.F6: chess.Piece(chess.BISHOP, chess.WHITE),
          chess.F7: chess.Piece(chess.KING, chess.WHITE), chess.H7: chess.Piece(chess.KING, chess.BLACK),
          chess.G6: chess.Piece(chess.PAWN, chess.BLACK), chess.H6: chess.Piece(chess.BISHOP, chess.BLACK)}
    m2, _ = route_smart(m1b, g2, goal_turn=chess.BLACK, pinned_squares={chess.G7})
    assert m2 is not None, "w2 G6 s2"
    m3, _ = push_seq(m2, ["g6g5", "g7g8b"])
    verify_both_colors(m3, fen)
    results.append(("BBpb", fen, " ".join(m3)))

    print(f"P2 w=2 (ALL 29 remaining): {len(results)}/29 VERIFIED (W+B)!", flush=True)
    return results


def main():
    t0 = time.time()
    w4 = prove_w4_all20()
    w3 = prove_w3_all5()
    w2 = prove_w2_all29()

    # Cross-check exact set equality against residual files!
    for label, rows, rpath, wpath in [
        ("w=4", w4, ROOT / "unres_P2_w4_s2f.tsv", ROOT / "wit_P2_w4_final20.tsv"),
        ("w=3", w3, ROOT / "unres_P2_w3_s2f.tsv", ROOT / "wit_P2_w3_final5.tsv"),
        ("w=2", w2, ROOT / "unres_P2_w2_s2f.tsv", ROOT / "wit_P2_w2_final29.tsv"),
    ]:
        exp = {ln.strip().split('\t')[1] for ln in rpath.read_text().splitlines() if ln.strip()}
        got = {r[1] for r in rows}
        assert got == exp, f"{label} mismatch! missing={exp - got} extra={got - exp}"
        wpath.write_text("\n".join(f"{a}\t{b}\t{c}" for a, b, c in rows) + "\n")

    print(f"\n=== ALL 54/54 FINAL PRIORITY-2 WITNESSES CONSTRUCTED & FIDE-VERIFIED (BOTH W & B) in {time.time() - t0:.2f}s! ===", flush=True)
    print("  ALL 49 DISJOINT PAWNLESS-WINNER BISHOP INVENTORIES (139,275,238 checkmates/winner) -> 0 UNRESOLVED!", flush=True)


if __name__ == "__main__":
    main()
