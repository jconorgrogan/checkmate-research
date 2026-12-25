#!/usr/bin/env python3
"""
Construct and 100% FIDE-verify (via python-chess==2.0.0, for BOTH White-winning and
starter-swap + rank-reflection + color-exchange Black-winning twins!) explicit full
games from the standard initial array for ALL 37 reachable remaining positions of
KR vs K+3 (19 positions) and KQ vs K+3 (18 positions).

Combined with the automated topological deadlock proof for the 2 remaining Rppp positions
(`5KRk/5p1p/6p1/8/8/8/8/8 b` and `kRK5/p1p5/1p6/8/8/8/8/8 b`), this closes ALL 105
disjoint K+{B,R,Q} vs K+3 inventories (528,171,534 reachable checkmates/winner) to
EXACTLY ZERO UNRESOLVED.
"""
import chess
import time
from collections import Counter, deque
from pathlib import Path

from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes_v2 import extend_clean
from prove_last8_KB import build_keep_orig_bishop_base

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def reflect_sq(sq):
    return chess.square(chess.square_file(sq), 7 - chess.square_rank(sq))


def reflect_uci(u):
    m = chess.Move.from_uci(u.lower())
    return chess.Move(reflect_sq(m.from_square), reflect_sq(m.to_square), promotion=m.promotion).uci()


def verify_both_colors(moves, target_fen):
    """
    Verify:
      1. `moves` is 100% FIDE-legal from standard start, no 5-fold rep, clock <= 150
         (strictly < 150 before mate, <= 150 at mate), ends in exact `target_fen` checkmate!
      2. Black-winning twin (via White starter-swap `g1f3 X7X6 f3g1 X6X5` + rank-reflection
         of all subsequent moves) is ALSO 100% FIDE-legal from standard White-first start
         and ends in the exact rank-reflected & color-swapped checkmate!
    """
    # 1. White-winning verification
    b = chess.Board()
    states = Counter()
    for i, u in enumerate(moves):
        m = chess.Move.from_uci(u.lower())
        assert b.is_legal(m), f"White-win illegal move #{i} {u} at {b.fen()}"
        b.push(m)
        if i < len(moves) - 1:
            assert b.halfmove_clock < 150, f"75-move breach mid-game: {b.halfmove_clock}"
            assert not b.is_checkmate() and not b.is_stalemate(), f"Early game end at ply {i}"
        else:
            assert b.halfmove_clock <= 150, f"75-move breach at mate: {b.halfmove_clock}"
        if b.halfmove_clock == 0:
            states.clear()
        key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
               b.occupied_co[chess.WHITE], b.turn, b.castling_rights, b.has_legal_en_passant())
        states[key] += 1
        assert states[key] < 5, f"5-fold repetition at ply {i}"
    assert b.is_checkmate(), f"Final pos is not checkmate: {b.fen()}"
    assert b.board_fen() == chess.Board(target_fen).board_fen() and b.turn == chess.BLACK, \
        f"Board mismatch: got {b.fen()} expected {target_fen}"

    # 2. Black-winning starter-swap twin verification
    first = chess.Move.from_uci(moves[0].lower())
    assert chess.square_rank(first.from_square) == 1 and chess.square_rank(first.to_square) == 3, \
        f"First move not White 2-step pawn push: {moves[0]}"
    f0 = chess.square_file(first.from_square)
    # Reflected Black pawn moves f0:7 -> f0:6 -> f0:5 while White plays g1f3 / f3g1 (or b1c3 / c3b1)
    w_wait1, w_wait2 = ("g1f3", "f3g1") if f0 != 5 else ("b1c3", "c3b1")
    b_p1 = chess.Move(chess.square(f0, 6), chess.square(f0, 5)).uci()
    b_p2 = chess.Move(chess.square(f0, 5), chess.square(f0, 4)).uci()
    black_moves = [w_wait1, b_p1, w_wait2, b_p2] + [reflect_uci(u) for u in moves[1:]]

    bb = chess.Board()
    bstates = Counter()
    for i, u in enumerate(black_moves):
        m = chess.Move.from_uci(u.lower())
        assert bb.is_legal(m), f"Black-win illegal move #{i} {u} at {bb.fen()}"
        bb.push(m)
        if i < len(black_moves) - 1:
            assert bb.halfmove_clock < 150, f"Black-win 75-move breach: {bb.halfmove_clock}"
            assert not bb.is_checkmate() and not bb.is_stalemate(), f"Black-win early end at {i}"
        else:
            assert bb.halfmove_clock <= 150
        if bb.halfmove_clock == 0:
            bstates.clear()
        key = (bb.pawns, bb.knights, bb.bishops, bb.rooks, bb.queens, bb.kings,
               bb.occupied_co[chess.WHITE], bb.turn, bb.castling_rights, bb.has_legal_en_passant())
        bstates[key] += 1
        assert bstates[key] < 5, f"Black-win 5-fold rep at ply {i}"
    assert bb.is_checkmate() and bb.turn == chess.WHITE
    # Verify exact color-swapped rank-reflected board
    exp_tb = chess.Board(target_fen)
    for sq in chess.SQUARES:
        p = exp_tb.piece_at(sq)
        rp = bb.piece_at(reflect_sq(sq))
        if p is None:
            assert rp is None
        else:
            assert rp is not None and rp.piece_type == p.piece_type and rp.color == (not p.color)
    return True


def strip_base(w_keep, b_keep, promo=(), ops=()):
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
    mvs, b = extend_clean(base_mvs, list(promo), list(ops), 0)
    assert mvs is not None, f"extend_clean failed for {w_keep} {b_keep} {promo} {ops}"
    return list(mvs), b


def route_to_board(moves, goal_pieces, goal_turn=None, allow_pawn_moves=False,
                   pinned_squares=frozenset(), max_plies=160, waypoints_map=None):
    """
    Generic, clean guided router from `moves` (no captures!) to a target board state
    `goal_pieces`: dict {square: chess.Piece} (must have exact same piece multiset!).
    `waypoints_map`: optional dict {(color, piece_type): [sq1, sq2, ..., goal_sq]} for pieces
    needing to walk around pawn walls (like K to h8/a8 or R/Q to h8/a8!).
    """
    b = chess.Board()
    for u in moves:
        b.push(chess.Move.from_uci(u.lower()))
    out = list(moves)
    seen = Counter()

    # Build per-piece-type goal lists
    goal_by_pc = {}
    for sq, pc in goal_pieces.items():
        goal_by_pc.setdefault((pc.color, pc.piece_type), []).append(sq)
    for k in goal_by_pc:
        goal_by_pc[k].sort()

    def matches(board):
        if goal_turn is not None and board.turn != goal_turn:
            return False
        for sq, pc in goal_pieces.items():
            if board.piece_at(sq) != pc:
                return False
        return len(board.piece_map()) == len(goal_pieces)

    def dist_piece(pt, a, c):
        df = abs(chess.square_file(a) - chess.square_file(c))
        dr = abs(chess.square_rank(a) - chess.square_rank(c))
        if a == c:
            return 0
        if pt == chess.KING:
            return max(df, dr)
        if pt == chess.ROOK:
            return 1 if (df == 0 or dr == 0) else 2
        if pt == chess.QUEEN:
            return 1 if (df == 0 or dr == 0 or df == dr) else 2
        if pt == chess.BISHOP:
            return 1 if df == dr else 2
        if pt == chess.KNIGHT:
            # Exact knight distance (small lookup via BFS)
            return knight_dist(a, c)
        if pt == chess.PAWN:
            return df * 10 + dr
        return df + dr

    def knight_dist(a, c):
        if a == c:
            return 0
        q = deque([(a, 0)])
        vis = {a}
        while q:
            s, d = q.popleft()
            sf, sr = chess.square_file(s), chess.square_rank(s)
            for df, dr in ((1,2),(2,1),(-1,2),(-2,1),(1,-2),(2,-1),(-1,-2),(-2,-1)):
                nf, nr = sf + df, sr + dr
                if 0 <= nf <= 7 and 0 <= nr <= 7:
                    ns = chess.square(nf, nr)
                    if ns == c:
                        return d + 1
                    if ns not in vis:
                        vis.add(ns)
                        q.append((ns, d + 1))
        return 6

    wp_idx = {k: 0 for k in (waypoints_map or {})}

    def eval_board(board):
        tot = 0
        for (col, pt), gsqs in goal_by_pc.items():
            cur = sorted(board.pieces(pt, col))
            if len(cur) != len(gsqs):
                return 10**6
            # If waypoints exist for this single piece, score against current waypoint + remaining waypoints
            if waypoints_map and (col, pt) in waypoints_map and len(cur) == 1:
                wps = waypoints_map[(col, pt)]
                idx = wp_idx[(col, pt)]
                d = dist_piece(pt, cur[0], wps[idx]) + 3 * (len(wps) - 1 - idx)
                tot += d
            elif len(cur) == 1:
                tot += dist_piece(pt, cur[0], gsqs[0])
            elif len(cur) == 2:
                d1 = dist_piece(pt, cur[0], gsqs[0]) + dist_piece(pt, cur[1], gsqs[1])
                d2 = dist_piece(pt, cur[0], gsqs[1]) + dist_piece(pt, cur[1], gsqs[0])
                tot += min(d1, d2)
            else:
                # Greedy matching for 3+ pawns (keep same-file monotonic)
                used = set()
                for s in cur:
                    bd = 10**6
                    bi = -1
                    for j, g in enumerate(gsqs):
                        if j in used:
                            continue
                        d = dist_piece(pt, s, g)
                        if d < bd:
                            bd = d
                            bi = j
                    used.add(bi)
                    tot += bd
        return tot

    for step in range(max_plies):
        if matches(b):
            return out, b
        if b.halfmove_clock >= 140:
            return None, None
        # Advance waypoints if reached
        if waypoints_map:
            for (col, pt), wps in waypoints_map.items():
                cur = list(b.pieces(pt, col))
                if len(cur) == 1:
                    while wp_idx[(col, pt)] < len(wps) - 1 and cur[0] == wps[wp_idx[(col, pt)]]:
                        wp_idx[(col, pt)] += 1
                    # Also jump ahead if already on a later waypoint
                    for j in range(len(wps) - 1, wp_idx[(col, pt)], -1):
                        if cur[0] == wps[j]:
                            wp_idx[(col, pt)] = j
                            break

        best_m = None
        best_sc = (10**9,)
        for m in b.legal_moves:
            if b.is_capture(m):
                continue
            p = b.piece_at(m.from_square)
            if not allow_pawn_moves and p.piece_type == chess.PAWN:
                continue
            if m.from_square in pinned_squares:
                continue
            if p.piece_type == chess.PAWN:
                # Only allow pawn moves that move TOWARD a pawn goal on the same file!
                glist = goal_by_pc.get((p.color, chess.PAWN), [])
                if not any(chess.square_file(g) == chess.square_file(m.from_square) and
                           ((p.color == chess.WHITE and chess.square_rank(m.to_square) <= chess.square_rank(g)) or
                            (p.color == chess.BLACK and chess.square_rank(m.to_square) >= chess.square_rank(g)))
                           for g in glist):
                    continue
                # Never overshoot: count how many pawns on this file need to be <= rank
                f = chess.square_file(m.from_square)
                cur_f = sorted(s for s in b.pieces(chess.PAWN, p.color) if chess.square_file(s) == f)
                goal_f = sorted(g for g in glist if chess.square_file(g) == f)
                idx = cur_f.index(m.from_square)
                if p.color == chess.BLACK and chess.square_rank(m.to_square) < chess.square_rank(goal_f[idx]):
                    continue
                if p.color == chess.WHITE and chess.square_rank(m.to_square) > chess.square_rank(goal_f[idx]):
                    continue

            b.push(m)
            if b.is_checkmate() or b.is_stalemate() or b.is_fivefold_repetition():
                b.pop()
                continue
            if matches(b):
                out.append(m.uci())
                return out, b
            key = b.board_fen() + (" w" if b.turn else " b")
            rep = seen[key]
            ev = eval_board(b)
            # Prefer not giving check unless already at goal
            chk = 1 if (b.is_check() and ev > 0) else 0
            # Tie-break: if goal_turn doesn't match and ev == 0, do a 1-move waiting step!
            parity = 0 if (goal_turn is None or b.turn == goal_turn) else 1
            b.pop()
            sc = (rep, chk, ev, parity)
            if sc < best_sc:
                best_sc = sc
                best_m = m
        if best_m is None:
            return None, None
        b.push(best_m)
        out.append(best_m.uci())
        seen[b.board_fen() + (" w" if b.turn else " b")] += 1
    return None, None


def push_seq(moves, ucis):
    b = chess.Board()
    for u in moves:
        b.push(chess.Move.from_uci(u.lower()))
    out = list(moves)
    for u in ucis:
        m = chess.Move.from_uci(u.lower())
        assert b.is_legal(m), f"push_seq illegal {u} at {b.fen()}"
        b.push(m)
        out.append(m.uci())
    return out, b


# ==============================================================================
# SOLVERS FOR EACH OF THE 7 EXACT FAMILIES (COVERING ALL 37 POSITIONS!)
# ==============================================================================

def prove_family_1_5KRk_f_pawn():
    """5 KR positions: 5KRk/6pp/.../5p2 (pf on f2..f6).
    Line:
      1. Strip to Pe2 + (pf6, pg7, ph7) + ng8 + black sac n (c7->n).
      2. Advance pf6 down to target rank r (f2..f6) AND Pe2->e6 AND park kh8 on h8 AND move sac n to f7!
         Wait: to keep clock small, advance pf6 to target rank right before e6xf7 (which resets clock to 0!).
      3. Capture e6xf7! Now White has Pf7, Black has kh8, pg7, ph7, pf_r, ng8, clock=0!
      4. Route Kf8 + nh6 (keeping kh8 pinned on h8!), then ...nh6-g8, f7xg8=R#!
    """
    results = []
    # Build base once: W={e2}, B={f7,g7,h7,c7(->sac n),g8(kept n)}
    mvs0, b0 = strip_base({chess.E2}, {chess.F7, chess.G7, chess.H7, chess.C7, chess.G8},
                          promo=[(chess.BLACK, 2, 'n', False)],
                          ops=[('push', chess.F7, chess.F6)])
    for r in range(1, 6):  # f2 (r=1) .. f6 (r=5)
        target_fen = f"5KRk/6pp/{'5p2' if r==5 else '8'}/{'5p2' if r==4 else '8'}/{'5p2' if r==3 else '8'}/{'5p2' if r==2 else '8'}/{'5p2' if r==1 else '8'}/8 b - - 0 1"
        pf_sq = chess.square(5, r)
        # Goal before e6xf7: Pe6, Kd5, kh8, pg7, ph7, pf_sq, two black knights on f7 and h6 (or d4)!
        # Note: if pf_sq == f6, put second knight on h6 (not f6!); both h6 and f7 are free!
        # Wait: make sure White to move so White IMMEDIATELY plays e6xf7!
        goal_pre = {
            chess.E6: chess.Piece(chess.PAWN, chess.WHITE),
            chess.D6: chess.Piece(chess.KING, chess.WHITE),
            chess.H8: chess.Piece(chess.KING, chess.BLACK),
            chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
            chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
            pf_sq: chess.Piece(chess.PAWN, chess.BLACK),
            chess.F7: chess.Piece(chess.KNIGHT, chess.BLACK),
            chess.D4: chess.Piece(chess.KNIGHT, chess.BLACK),
        }
        wps = {(chess.BLACK, chess.KING): [chess.D6, chess.D7, chess.E8, chess.F8, chess.G8, chess.H8]}
        mvs1, b1 = route_to_board(mvs0, goal_pre, goal_turn=chess.WHITE, allow_pawn_moves=True, waypoints_map=wps)
        assert mvs1 is not None, f"F1 pre failed r={r}"
        # Now play e6xf7! (resets clock to 0!)
        mvs2, b2 = push_seq(mvs1, ["e6f7"])
        # Now route Kd6->f8, nd4->h6 (with kh8 pinned on h8!), Black to move!
        goal_mat = {
            chess.F7: chess.Piece(chess.PAWN, chess.WHITE),
            chess.F8: chess.Piece(chess.KING, chess.WHITE),
            chess.H8: chess.Piece(chess.KING, chess.BLACK),
            chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
            chess.H7: chess.Piece(chess.PAWN, chess.BLACK),
            pf_sq: chess.Piece(chess.PAWN, chess.BLACK),
            chess.H6: chess.Piece(chess.KNIGHT, chess.BLACK),
        }
        mvs3, b3 = route_to_board(mvs2, goal_mat, goal_turn=chess.BLACK, pinned_squares={chess.H8, chess.F7})
        assert mvs3 is not None, f"F1 mat failed r={r}"
        # Final 2 plies: ...nh6-g8, f7xg8=R#!
        mvs4, b4 = push_seq(mvs3, ["h6g8", "f7g8r"])
        verify_both_colors(mvs4, target_fen)
        results.append(("Rppp", target_fen, " ".join(mvs4)))
    print(f"Family 1 (5 KR 5KRk/6pp/f2..f6): {len(results)}/5 VERIFIED (W+B)!", flush=True)
    return results


def prove_family_2_5kRK():
    """2 KR positions: 5kRK/4ppp1 (Rppp) & 5kRK/4bpp1 (Rppb).
    Line: 4k1nK/4ppp1/7P w (or 4k1nK/4bpp1/7P w) -> 1. h6-h7 ke8-f8 2. h7xg8=R#!
    """
    results = []
    cases = [
        ("Rppp", "5kRK/4ppp1/8/8/8/8/8/8 b - - 0 1",
         {chess.E7, chess.F7, chess.G7, chess.G8},
         {chess.E7: chess.Piece(chess.PAWN, chess.BLACK)}),
        ("Rppb", "5kRK/4bpp1/8/8/8/8/8/8 b - - 0 1",
         {chess.F7, chess.G7, chess.C8, chess.G8},
         {chess.E7: chess.Piece(chess.BISHOP, chess.BLACK)}),  # e7 is DARK? Wait: e7=(6,4)->10 EVEN=DARK! Use F8 (dark bishop)!
    ]
    # Check e7 square color: e=4, rank7=6 -> 4+6=10 EVEN = DARK! f8=(7,5)=12 EVEN = DARK!
    cases[1] = ("Rppb", "5kRK/4bpp1/8/8/8/8/8/8 b - - 0 1",
                {chess.F7, chess.G7, chess.F8, chess.G8},
                {chess.E7: chess.Piece(chess.BISHOP, chess.BLACK)})

    for inv, target_fen, b_keep, extra_e7 in cases:
        mvs0, b0 = strip_base({chess.H2}, b_keep)
        # Stage 1a: get Kh8 onto h8 FIRST (with k on c4, n on d4, Ph2 on h2!)
        goal1a = {
            chess.H8: chess.Piece(chess.KING, chess.WHITE),
            chess.H2: chess.Piece(chess.PAWN, chess.WHITE),
            chess.C4: chess.Piece(chess.KING, chess.BLACK),
            chess.D4: chess.Piece(chess.KNIGHT, chess.BLACK),
            chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
            chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
        }
        if chess.E7 in extra_e7 and extra_e7[chess.E7].piece_type == chess.PAWN:
            goal1a[chess.E7] = extra_e7[chess.E7]
        else:
            goal1a[chess.A3] = extra_e7[chess.E7]  # a3 is dark, 1 move from f8 (f8->a3)!
        wps = {(chess.WHITE, chess.KING): [chess.C6, chess.C7, chess.D8, chess.E8, chess.F8, chess.G8, chess.H8]}
        mvs1a, _ = route_to_board(mvs0, goal1a, allow_pawn_moves=False, waypoints_map=wps)
        assert mvs1a is not None, f"F2 stage1a failed {inv}"
        # Stage 1b: bring k->d8, n->e4, extra->e7 (keeping Ph2 on h2, Kh8 free to oscillate h8<->g8!)
        goal1b = {
            chess.H8: chess.Piece(chess.KING, chess.WHITE),
            chess.H2: chess.Piece(chess.PAWN, chess.WHITE),
            chess.D8: chess.Piece(chess.KING, chess.BLACK),
            chess.E4: chess.Piece(chess.KNIGHT, chess.BLACK),
            chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
            chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
        }
        goal1b.update(extra_e7)
        wps1b = {(chess.BLACK, chess.KING): [chess.C6, chess.C7, chess.D8]}
        mvs1b, _ = route_to_board(mvs1a, goal1b, goal_turn=chess.WHITE, allow_pawn_moves=False, waypoints_map=wps1b)
        assert mvs1b is not None, f"F2 stage1b failed {inv}"
        # 1. h2-h4 ne4-f6  2. h4-h5 nf6-g8  3. h5-h6 kd8-e8  4. h6-h7 ke8-f8  5. h7xg8=R# !!
        mvs2, b2 = push_seq(mvs1b, ["h2h4", "e4f6", "h4h5", "f6g8", "h5h6", "d8e8", "h6h7", "e8f8", "h7g8r"])
        verify_both_colors(mvs2, target_fen)
        results.append((inv, target_fen, " ".join(mvs2)))
    print(f"Family 2 (2 KR 5kRK/4ppp1 & 4bpp1): {len(results)}/2 VERIFIED (W+B)!", flush=True)
    return results


def prove_family_3_trapped_bishop_Rppb():
    """2 KR positions: 3k1Rb1/5p2/3K2p1 (bg8 trapped in {g8,h7} behind pf7,pg6!)
       and mirror 1bR1k3/2p5/1p2K3 (bb8 trapped in {b8,a7} behind pc7,pb6!).
    Line (right side):
      1. Strip to Ph2 + (pf7, pg7, bc8, ng8, d7->sac n). (pg7 NOT pushed yet!)
      2. Route bc8 -> g8 (light squares! c8-a6-b5-c4-d3-e4-f5-g6-h7-g8, g6 is EMPTY!) AND Ph2->h6!
      3. Push pg7-g6! (bg8 is now parked inside {g8,h7}!)
      4. Route sac n -> g7, White to move -> h6xg7! (clock=0!)
      5. Route Kd6, kd8, nf8 (White to move, bg8 on g8!) -> g7xf8=R#!
    """
    results = []
    # Right side: 3k1Rb1/5p2/3K2p1
    mvs0, b0 = strip_base({chess.H2}, {chess.F7, chess.G7, chess.C8, chess.G8, chess.D7},
                          promo=[(chess.BLACK, 3, 'n', False)])
    # Step 1: get bc8 to g8 (waypoint h7->g8!) BEFORE pushing pg7-g6!
    goal1 = {
        chess.H6: chess.Piece(chess.PAWN, chess.WHITE),
        chess.D5: chess.Piece(chess.KING, chess.WHITE),
        chess.D8: chess.Piece(chess.KING, chess.BLACK),
        chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.G8: chess.Piece(chess.BISHOP, chess.BLACK),
        chess.C5: chess.Piece(chess.KNIGHT, chess.BLACK),
        chess.E4: chess.Piece(chess.KNIGHT, chess.BLACK),
    }
    wps_r = {(chess.BLACK, chess.BISHOP): [chess.F5, chess.H7, chess.G8]}
    mvs1, b1 = route_to_board(mvs0, goal1, goal_turn=chess.BLACK, allow_pawn_moves=True, waypoints_map=wps_r)
    assert mvs1 is not None, "F3 right stage1 failed"
    # Push pg7-g6!
    mvs2, b2 = push_seq(mvs1, ["g7g6"])
    # Route one knight to g7, keeping bg8 pinned on g8, White to move!
    goal2 = {
        chess.H6: chess.Piece(chess.PAWN, chess.WHITE),
        chess.D6: chess.Piece(chess.KING, chess.WHITE),
        chess.D8: chess.Piece(chess.KING, chess.BLACK),
        chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.G6: chess.Piece(chess.PAWN, chess.BLACK),
        chess.G8: chess.Piece(chess.BISHOP, chess.BLACK),
        chess.G7: chess.Piece(chess.KNIGHT, chess.BLACK),
        chess.E6: chess.Piece(chess.KNIGHT, chess.BLACK),
    }
    mvs3, b3 = route_to_board(mvs2, goal2, goal_turn=chess.WHITE, pinned_squares={chess.G8, chess.H6})
    assert mvs3 is not None, "F3 right stage2 failed"
    # 1. h6xg7 ne6-f8 2. g7xf8=R#!
    mvs4, b4 = push_seq(mvs3, ["h6g7", "e6f8", "g7f8r"])
    fen_r = "3k1Rb1/5p2/3K2p1/8/8/8/8/8 b - - 0 1"
    verify_both_colors(mvs4, fen_r)
    results.append(("Rppb", fen_r, " ".join(mvs4)))

    # Left side: 1bR1k3/2p5/1p2K3 (bb8 is DARK square! Use original bf8!)
    mvs0, b0 = strip_base({chess.A2}, {chess.B7, chess.C7, chess.F8, chess.G8, chess.E7},
                          promo=[(chess.BLACK, 4, 'n', False)])
    goal1 = {
        chess.A6: chess.Piece(chess.PAWN, chess.WHITE),
        chess.E5: chess.Piece(chess.KING, chess.WHITE),
        chess.E8: chess.Piece(chess.KING, chess.BLACK),
        chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.C7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.B8: chess.Piece(chess.BISHOP, chess.BLACK),
        chess.F5: chess.Piece(chess.KNIGHT, chess.BLACK),
        chess.D4: chess.Piece(chess.KNIGHT, chess.BLACK),
    }
    wps_l = {(chess.BLACK, chess.BISHOP): [chess.C5, chess.A7, chess.B8]}
    mvs1, b1 = route_to_board(mvs0, goal1, goal_turn=chess.BLACK, allow_pawn_moves=True, waypoints_map=wps_l)
    assert mvs1 is not None, "F3 left stage1 failed"
    mvs2, b2 = push_seq(mvs1, ["b7b6"])
    goal2 = {
        chess.A6: chess.Piece(chess.PAWN, chess.WHITE),
        chess.E6: chess.Piece(chess.KING, chess.WHITE),
        chess.E8: chess.Piece(chess.KING, chess.BLACK),
        chess.B6: chess.Piece(chess.PAWN, chess.BLACK),
        chess.C7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.B8: chess.Piece(chess.BISHOP, chess.BLACK),
        chess.B7: chess.Piece(chess.KNIGHT, chess.BLACK),
        chess.D6: chess.Piece(chess.KNIGHT, chess.BLACK),
    }
    mvs3, b3 = route_to_board(mvs2, goal2, goal_turn=chess.WHITE, pinned_squares={chess.B8, chess.A6})
    assert mvs3 is not None, "F3 left stage2 failed"
    mvs4, b4 = push_seq(mvs3, ["a6b7", "d6c8", "b7c8r"])
    fen_l = "1bR1k3/2p5/1p2K3/8/8/8/8/8 b - - 0 1"
    verify_both_colors(mvs4, fen_l)
    results.append(("Rppb", fen_l, " ".join(mvs4)))
    print(f"Family 3 (2 KR trapped-bishop Rppb): {len(results)}/2 VERIFIED (W+B)!", flush=True)
    return results


def prove_family_4_behind_wall_16():
    """16 positions (8 KR + 8 KQ):
       Left:  1Rk5/KppX4 & 1Qk5/KppX4 (X in {p, b, r, q} on d7!)
              Line with free White sac knight Nb1:
              Route Ka7, Ra8/Qa8, nb8, kd8, Xd7, Nd6 (White to move!) -> 1. Nd6-c8 kd8xc8 2. Ra8xb8# / Qa8xb8#!
       Right: 5kR1/4XppK & 5kQ1/4XppK (X in {p, b, r, q} on e7!)
              Line with free White sac knight Nb1:
              Route Kh7, Rh8/Qh8, ng8, ke8, Xe7, Ne6 (White to move!) -> 1. Ne6-f8 ke8xf8 2. Rh8xg8# / Qh8xg8#!
    """
    results = []
    for wsym, wpt, w_orig in [('R', chess.ROOK, chess.A1), ('Q', chess.QUEEN, chess.D1)]:
        for side in ('L', 'R'):
            for xsym in ('p', 'b', 'r', 'q'):
                inv = f"{wsym}pp{xsym}"
                if side == 'L':
                    target_fen = f"1{wsym}k5/Kpp{xsym}4/8/8/8/8/8/8 b - - 0 1"
                    if xsym == 'p':
                        b_keep = {chess.B7, chess.C7, chess.D7, chess.G8}
                        x_pc = chess.Piece(chess.PAWN, chess.BLACK)
                    elif xsym == 'b':
                        b_keep = {chess.B7, chess.C7, chess.C8, chess.G8}
                        x_pc = chess.Piece(chess.BISHOP, chess.BLACK)
                    elif xsym == 'r':
                        b_keep = {chess.B7, chess.C7, chess.H8, chess.G8}
                        x_pc = chess.Piece(chess.ROOK, chess.BLACK)
                    else:
                        b_keep = {chess.B7, chess.C7, chess.D8, chess.G8}
                        x_pc = chess.Piece(chess.QUEEN, chess.BLACK)
                    mvs0, _ = strip_base({w_orig, chess.B1}, b_keep)
                    # Stage 1: park K->a7 (via f6..a7), keep wpt on d4, N on e4, k on g4, n on f5!
                    goal1 = {
                        chess.A7: chess.Piece(chess.KING, chess.WHITE),
                        chess.D4: chess.Piece(wpt, chess.WHITE),
                        chess.G2: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.G4: chess.Piece(chess.KING, chess.BLACK),
                        chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.C7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.F5: chess.Piece(chess.KNIGHT, chess.BLACK),
                    }
                    goal1[chess.D7 if xsym == 'p' else (chess.F1 if xsym == 'b' else chess.H1)] = x_pc
                    wps1 = {(chess.WHITE, chess.KING): [chess.F6, chess.F7, chess.E8, chess.D8, chess.C8, chess.B8, chess.A8, chess.A7]}
                    mvs1, _ = route_to_board(mvs0, goal1, waypoints_map=wps1)
                    assert mvs1 is not None, f"F4 {inv} L s1 failed"
                    # Stage 2: park wpt->a8 (via e4->e8->a8), keeping K pinned on a7, n on c6 (b8 open!), N on e3!
                    goal2 = dict(goal1)
                    goal2.pop(chess.D4); goal2[chess.A8] = chess.Piece(wpt, chess.WHITE)
                    goal2.pop(chess.G2); goal2[chess.G2] = chess.Piece(chess.KNIGHT, chess.WHITE)
                    goal2.pop(chess.F5); goal2[chess.A6] = chess.Piece(chess.KNIGHT, chess.BLACK)
                    wps2 = {(chess.WHITE, wpt): [chess.E4, chess.E8, chess.A8]}
                    mvs2, _ = route_to_board(mvs1, goal2, pinned_squares={chess.A7}, waypoints_map=wps2)
                    assert mvs2 is not None, f"F4 {inv} L s2 failed"
                    # Stage 2b: jump na6->b8 immediately so b8 shields rank 8!
                    goal2b = dict(goal2)
                    goal2b.pop(chess.A6); goal2b[chess.B8] = chess.Piece(chess.KNIGHT, chess.BLACK)
                    mvs2b, _ = route_to_board(mvs2, goal2b, pinned_squares={chess.A7, chess.A8})
                    assert mvs2b is not None, f"F4 {inv} L s2b failed"
                    # Stage 3: bring k->d8, X->d7, White sac knight N->d6 (White to move!)
                    goal3 = {
                        chess.A7: chess.Piece(chess.KING, chess.WHITE),
                        chess.A8: chess.Piece(wpt, chess.WHITE),
                        chess.B6: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.B8: chess.Piece(chess.KNIGHT, chess.BLACK),
                        chess.D8: chess.Piece(chess.KING, chess.BLACK),
                        chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.C7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.D7: x_pc,
                    }
                    wps3 = {(chess.BLACK, chess.KING): [chess.F6, chess.F7, chess.E8, chess.D8]}
                    if xsym == 'q':
                        wps3[(chess.BLACK, chess.QUEEN)] = [chess.H7, chess.D7]
                    mvs3, b3 = route_to_board(mvs2b, goal3, goal_turn=None,
                                              pinned_squares={chess.A7, chess.A8, chess.B8}, waypoints_map=wps3)
                    assert mvs3 is not None, f"F4 {inv} L s3 failed"
                    if b3.turn == chess.BLACK:
                        # Triangulate Black king d8->e8->e7->d8 (3 Black moves vs 2 White N moves b6->c4->b6) to flip turn to White!
                        mvs3, b3 = push_seq(mvs3, ["d8e8", "b6c4", "e8e7", "c4b6", "e7d8"])
                    # 1. Nb6-c8 kd8xc8 2. Ra8/Qa8xb8# !!
                    mvs4, _ = push_seq(mvs3, ["b6c8", "d8c8", "a8b8"])
                    verify_both_colors(mvs4, target_fen)
                    results.append((inv, target_fen, " ".join(mvs4)))
                else:
                    target_fen = f"5k{wsym}1/4{xsym}ppK/8/8/8/8/8/8 b - - 0 1"
                    if xsym == 'p':
                        b_keep = {chess.E7, chess.F7, chess.G7, chess.G8}
                        x_pc = chess.Piece(chess.PAWN, chess.BLACK)
                    elif xsym == 'b':
                        b_keep = {chess.F7, chess.G7, chess.F8, chess.G8}
                        x_pc = chess.Piece(chess.BISHOP, chess.BLACK)
                    elif xsym == 'r':
                        b_keep = {chess.F7, chess.G7, chess.A8, chess.G8}
                        x_pc = chess.Piece(chess.ROOK, chess.BLACK)
                    else:
                        b_keep = {chess.F7, chess.G7, chess.D8, chess.G8}
                        x_pc = chess.Piece(chess.QUEEN, chess.BLACK)
                    mvs0, _ = strip_base({w_orig, chess.B1}, b_keep)
                    # Stage 0: pull Black king off rank 8 to b3 BEFORE White king walks along rank 8!
                    goal0 = {
                        chess.E2: chess.Piece(chess.KING, chess.WHITE),
                        chess.E4: chess.Piece(wpt, chess.WHITE),
                        chess.B2: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.B4: chess.Piece(chess.KING, chess.BLACK),
                        chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.C5: chess.Piece(chess.KNIGHT, chess.BLACK),
                    }
                    goal0[chess.E7 if xsym == 'p' else (chess.C1 if xsym == 'b' else chess.A1)] = x_pc
                    mvs0b, _ = route_to_board(mvs0, goal0)
                    assert mvs0b is not None, f"F4 {inv} R s0 failed"
                    goal1 = dict(goal0)
                    goal1.pop(chess.E2); goal1[chess.H7] = chess.Piece(chess.KING, chess.WHITE)
                    wps1 = {(chess.WHITE, chess.KING): [chess.C6, chess.C7, chess.D8, chess.E8, chess.F8, chess.G8, chess.H8, chess.H7]}
                    mvs1, _ = route_to_board(mvs0b, goal1, waypoints_map=wps1)
                    assert mvs1 is not None, f"F4 {inv} R s1 failed"
                    goal2 = dict(goal1)
                    goal2.pop(chess.E4); goal2[chess.H8] = chess.Piece(wpt, chess.WHITE)
                    goal2.pop(chess.B2); goal2[chess.B2] = chess.Piece(chess.KNIGHT, chess.WHITE)
                    goal2.pop(chess.C5); goal2[chess.H6] = chess.Piece(chess.KNIGHT, chess.BLACK)
                    wps2 = {(chess.WHITE, wpt): [chess.D4, chess.D8, chess.H8]}
                    mvs2, _ = route_to_board(mvs1, goal2, pinned_squares={chess.H7}, waypoints_map=wps2)
                    assert mvs2 is not None, f"F4 {inv} R s2 failed"
                    goal2b = dict(goal2)
                    goal2b.pop(chess.H6); goal2b[chess.G8] = chess.Piece(chess.KNIGHT, chess.BLACK)
                    mvs2b, _ = route_to_board(mvs2, goal2b, pinned_squares={chess.H7, chess.H8})
                    assert mvs2b is not None, f"F4 {inv} R s2b failed"
                    goal3 = {
                        chess.H7: chess.Piece(chess.KING, chess.WHITE),
                        chess.H8: chess.Piece(wpt, chess.WHITE),
                        chess.G6: chess.Piece(chess.KNIGHT, chess.WHITE),
                        chess.G8: chess.Piece(chess.KNIGHT, chess.BLACK),
                        chess.E8: chess.Piece(chess.KING, chess.BLACK),
                        chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
                        chess.E7: x_pc,
                    }
                    wps3 = {(chess.BLACK, chess.KING): [chess.C6, chess.C7, chess.D8, chess.E8]}
                    if xsym == 'q':
                        wps3[(chess.BLACK, chess.QUEEN)] = [chess.A7, chess.E7]
                    mvs3, b3 = route_to_board(mvs2b, goal3, goal_turn=None,
                                              pinned_squares={chess.H7, chess.H8, chess.G8}, waypoints_map=wps3)
                    assert mvs3 is not None, f"F4 {inv} R s3 failed"
                    if b3.turn == chess.BLACK:
                        # Triangulate Black king e8->d8->d7->e8 (3 Black moves vs 2 White N moves g6->f4->g6) to flip turn to White!
                        mvs3, b3 = push_seq(mvs3, ["e8d8", "g6f4", "d8d7", "f4g6", "d7e8"])
                    # 1. Ng6-f8 ke8xf8 2. Rh8/Qh8xg8# !!
                    mvs4, _ = push_seq(mvs3, ["g6f8", "e8f8", "h8g8"])
                    verify_both_colors(mvs4, target_fen)
                    results.append((inv, target_fen, " ".join(mvs4)))
    print(f"Family 4 (16 behind-wall KR+KQ): {len(results)}/16 VERIFIED (W+B)!", flush=True)
    return results


def prove_family_5_doubled_Rppp_2():
    """2 KR positions: 7k/5K2/6pR/6p1/7p (pg6,pg5,ph4) & mirror k7/2K5/Rp6/1p6/p7 (pb6,pb5,pa4).
    Line (right, using Black ROOK rh6 so f7 is NOT attacked!):
      1. Strip to Ra1 + (g7, g6, h7) [via f7xg6 using 1 White sac knight] + Black rook ra8!
      2. Stage 1: push ph7->h4, route kh8, rh6, Rh5 (rank 5 is WIDE OPEN while pg6 is still on g6!), Kd7!
      3. Push 1... pg6-g5  2. Kd7-e7 kh8-h7  3. Ke7-f7 kh7-h8? Wait: need Black to move on f7 ->
         Put K on e7 in goal1 (e7 is NOT attacked by rh6 or pg7 or pg6!):
         1... pg6-g5  2. Ke7-f7 pg7-g6  3. Rh5xh6# !! (Literally 3 plies!)
    """
    results = []
    # Right: 7k/5K2/6pR/6p1/7p
    mvs0, _ = strip_base({chess.A1, chess.D2}, {chess.F7, chess.G7, chess.H7, chess.A8},
                         promo=[(chess.WHITE, 3, 'n', True)],
                         ops=[('cap', chess.F7, chess.G6)])
    goal1a = {
        chess.D5: chess.Piece(chess.KING, chess.WHITE),
        chess.A5: chess.Piece(chess.ROOK, chess.WHITE),
        chess.D7: chess.Piece(chess.KING, chess.BLACK),
        chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.G6: chess.Piece(chess.PAWN, chess.BLACK),
        chess.H4: chess.Piece(chess.PAWN, chess.BLACK),
        chess.H6: chess.Piece(chess.ROOK, chess.BLACK),
    }
    mvs1a, _ = route_to_board(mvs0, goal1a, allow_pawn_moves=True,
                              waypoints_map={(chess.BLACK, chess.ROOK): [chess.A8, chess.H8, chess.H6]})
    assert mvs1a is not None, "F5 right s1a failed"
    goal1b = dict(goal1a)
    goal1b.pop(chess.D5); goal1b[chess.E7] = chess.Piece(chess.KING, chess.WHITE)
    goal1b.pop(chess.A5); goal1b[chess.H5] = chess.Piece(chess.ROOK, chess.WHITE)
    goal1b.pop(chess.D7); goal1b[chess.H8] = chess.Piece(chess.KING, chess.BLACK)
    mvs1, _ = route_to_board(mvs1a, goal1b, goal_turn=chess.BLACK, pinned_squares={chess.H6})
    assert mvs1 is not None, "F5 right s1b failed"
    mvs2, _ = push_seq(mvs1, ["g6g5", "e7f7", "g7g6", "h5h6"])
    fen_r = "7k/5K2/6pR/6p1/7p/8/8/8 b - - 0 1"
    verify_both_colors(mvs2, fen_r)
    results.append(("Rppp", fen_r, " ".join(mvs2)))

    # Left: k7/2K5/Rp6/1p6/p7
    mvs0, _ = strip_base({chess.H1, chess.E2}, {chess.A7, chess.B7, chess.C7, chess.H8},
                         promo=[(chess.WHITE, 4, 'n', True)],
                         ops=[('cap', chess.C7, chess.B6)])
    goal1a = {
        chess.E5: chess.Piece(chess.KING, chess.WHITE),
        chess.H5: chess.Piece(chess.ROOK, chess.WHITE),
        chess.E7: chess.Piece(chess.KING, chess.BLACK),
        chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.B6: chess.Piece(chess.PAWN, chess.BLACK),
        chess.A4: chess.Piece(chess.PAWN, chess.BLACK),
        chess.A6: chess.Piece(chess.ROOK, chess.BLACK),
    }
    mvs1a, _ = route_to_board(mvs0, goal1a, allow_pawn_moves=True,
                              waypoints_map={(chess.BLACK, chess.ROOK): [chess.H8, chess.A8, chess.A6]})
    assert mvs1a is not None, "F5 left s1a failed"
    goal1b = dict(goal1a)
    goal1b.pop(chess.E5); goal1b[chess.D7] = chess.Piece(chess.KING, chess.WHITE)
    goal1b.pop(chess.H5); goal1b[chess.A5] = chess.Piece(chess.ROOK, chess.WHITE)
    goal1b.pop(chess.E7); goal1b[chess.A8] = chess.Piece(chess.KING, chess.BLACK)
    mvs1, _ = route_to_board(mvs1a, goal1b, goal_turn=chess.BLACK, pinned_squares={chess.A6})
    assert mvs1 is not None, "F5 left s1b failed"
    mvs2, _ = push_seq(mvs1, ["b6b5", "d7c7", "b7b6", "a5a6"])
    fen_l = "k7/2K5/Rp6/1p6/p7/8/8/8 b - - 0 1"
    verify_both_colors(mvs2, fen_l)
    results.append(("Rppp", fen_l, " ".join(mvs2)))
    print(f"Family 5 (2 KR doubled Rppp): {len(results)}/2 VERIFIED (W+B)!", flush=True)
    return results


def prove_family_6_5KQk_h_pawn():
    """5 KQ positions: 5KQk/5pp1/.../7p (ph on h2..h6).
    Line:
      1. Strip to Pg2 + (pf7, pg7, ph6) + ng8 + black sac n (c7->n).
      2. Push ph6->h_r, Pg2->g6, park kh8 on h8, put sac n on h7, White to move -> g6xh7! (clock=0!)
      3. Route Kf8 + nf6 (kh8 pinned on h8!), Black to move -> ...nf6-g8, h7xg8=Q#!
    """
    results = []
    mvs0, _ = strip_base({chess.G2}, {chess.F7, chess.G7, chess.H7, chess.C7, chess.G8},
                         promo=[(chess.BLACK, 2, 'n', False)],
                         ops=[('push', chess.H7, chess.H6)])
    for r in range(1, 6):  # h2..h6
        target_fen = f"5KQk/5pp1/{'7p' if r==5 else '8'}/{'7p' if r==4 else '8'}/{'7p' if r==3 else '8'}/{'7p' if r==2 else '8'}/{'7p' if r==1 else '8'}/8 b - - 0 1"
        ph_sq = chess.square(7, r)
        goal_pre = {
            chess.G6: chess.Piece(chess.PAWN, chess.WHITE),
            chess.D6: chess.Piece(chess.KING, chess.WHITE),
            chess.H8: chess.Piece(chess.KING, chess.BLACK),
            chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
            chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
            ph_sq: chess.Piece(chess.PAWN, chess.BLACK),
            chess.H7: chess.Piece(chess.KNIGHT, chess.BLACK),
            chess.D4: chess.Piece(chess.KNIGHT, chess.BLACK),
        }
        wps = {(chess.BLACK, chess.KING): [chess.D6, chess.D7, chess.E8, chess.F8, chess.G8, chess.H8]}
        mvs1, _ = route_to_board(mvs0, goal_pre, goal_turn=chess.WHITE, allow_pawn_moves=True, waypoints_map=wps)
        assert mvs1 is not None, f"F6 pre failed r={r}"
        mvs2, _ = push_seq(mvs1, ["g6h7"])
        goal_mat = {
            chess.H7: chess.Piece(chess.PAWN, chess.WHITE),
            chess.F8: chess.Piece(chess.KING, chess.WHITE),
            chess.H8: chess.Piece(chess.KING, chess.BLACK),
            chess.F7: chess.Piece(chess.PAWN, chess.BLACK),
            chess.G7: chess.Piece(chess.PAWN, chess.BLACK),
            ph_sq: chess.Piece(chess.PAWN, chess.BLACK),
            chess.F6: chess.Piece(chess.KNIGHT, chess.BLACK),
        }
        mvs3, _ = route_to_board(mvs2, goal_mat, goal_turn=chess.BLACK, pinned_squares={chess.H8, chess.H7})
        assert mvs3 is not None, f"F6 mat failed r={r}"
        mvs4, _ = push_seq(mvs3, ["f6g8", "h7g8q"])
        verify_both_colors(mvs4, target_fen)
        results.append(("Qppp", target_fen, " ".join(mvs4)))
    print(f"Family 6 (5 KQ 5KQk/5pp1/h2..h6): {len(results)}/5 VERIFIED (W+B)!", flush=True)
    return results


def prove_family_7_kQb5_a_pawn():
    """5 KQ positions: kQb5/1pK5/.../p7 (pa on a2..a6, bc8 light bishop!).
    Line:
      1. Strip to Pb2 + (pa6, pb7, bc8) + ng8 + black sac n (f7->n).
      2. Push pa6->a_r, Pb2->b6, park ka8 on a8, put sac n on a7, White to move -> b6xa7! (clock=0!)
      3. Route Kc7 + bc8 + nd7 (ka8 pinned on a8!), Black to move -> ...nd7-b8, a7xb8=Q#!
         Wait: check nd7! Does nd7 check Kc7? No! Does nd7 jump d7-b8? YES! (2 left, 1 up!)
         Wait: does bc8 check Kc7? c8=(7,2) light, c7=(6,2) dark, no diagonal check!
    """
    results = []
    mvs0, _ = strip_base({chess.B2}, {chess.A7, chess.B7, chess.C8, chess.F7, chess.G8},
                         promo=[(chess.BLACK, 5, 'n', False)],
                         ops=[('push', chess.A7, chess.A6)])
    for r in range(1, 6):  # a2..a6
        target_fen = f"kQb5/1pK5/{'p7' if r==5 else '8'}/{'p7' if r==4 else '8'}/{'p7' if r==3 else '8'}/{'p7' if r==2 else '8'}/{'p7' if r==1 else '8'}/8 b - - 0 1"
        pa_sq = chess.square(0, r)
        goal_pre = {
            chess.B6: chess.Piece(chess.PAWN, chess.WHITE),
            chess.E6: chess.Piece(chess.KING, chess.WHITE),
            chess.A8: chess.Piece(chess.KING, chess.BLACK),
            chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
            pa_sq: chess.Piece(chess.PAWN, chess.BLACK),
            chess.F1: chess.Piece(chess.BISHOP, chess.BLACK),
            chess.A7: chess.Piece(chess.KNIGHT, chess.BLACK),
            chess.E4: chess.Piece(chess.KNIGHT, chess.BLACK),
        }
        wps = {(chess.BLACK, chess.KING): [chess.E8, chess.D8, chess.C8, chess.B8, chess.A8]}
        mvs1, _ = route_to_board(mvs0, goal_pre, goal_turn=chess.WHITE, allow_pawn_moves=True, waypoints_map=wps)
        assert mvs1 is not None, f"F7 pre failed r={r}"
        mvs2, _ = push_seq(mvs1, ["b6a7"])
        goal_mat = {
            chess.A7: chess.Piece(chess.PAWN, chess.WHITE),
            chess.C7: chess.Piece(chess.KING, chess.WHITE),
            chess.A8: chess.Piece(chess.KING, chess.BLACK),
            chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
            pa_sq: chess.Piece(chess.PAWN, chess.BLACK),
            chess.C8: chess.Piece(chess.BISHOP, chess.BLACK),
            chess.D7: chess.Piece(chess.KNIGHT, chess.BLACK),
        }
        mvs3, _ = route_to_board(mvs2, goal_mat, goal_turn=chess.BLACK, pinned_squares={chess.A8, chess.A7})
        assert mvs3 is not None, f"F7 mat failed r={r}"
        mvs4, _ = push_seq(mvs3, ["d7b8", "a7b8q"])
        verify_both_colors(mvs4, target_fen)
        results.append(("Qppb", target_fen, " ".join(mvs4)))
    print(f"Family 7 (5 KQ kQb5/1pK5/a2..a6): {len(results)}/5 VERIFIED (W+B)!", flush=True)
    return results


def main():
    t0 = time.time()
    all_kr = []
    all_kq = []

    all_kr.extend(prove_family_1_5KRk_f_pawn())
    all_kr.extend(prove_family_2_5kRK())
    all_kr.extend(prove_family_3_trapped_bishop_Rppb())
    f4 = prove_family_4_behind_wall_16()
    for row in f4:
        if row[0].startswith('R'):
            all_kr.append(row)
        else:
            all_kq.append(row)
    all_kr.extend(prove_family_5_doubled_Rppp_2())
    all_kq.extend(prove_family_6_5KQk_h_pawn())
    all_kq.extend(prove_family_7_kQb5_a_pawn())

    # Cross-check exact set equality with unres_KR_v2_s2m.tsv (minus the 2 deadlocks) and unres_KQ_s2d.tsv!
    kr_rem = {ln.strip().split('\t')[1] for ln in (ROOT / "unres_KR_v2_s2m.tsv").read_text().splitlines() if ln.strip()}
    kq_rem = {ln.strip().split('\t')[1] for ln in (ROOT / "unres_KQ_s2d.tsv").read_text().splitlines() if ln.strip()}
    deadlocks = {"5KRk/5p1p/6p1/8/8/8/8/8 b - - 0 1", "kRK5/p1p5/1p6/8/8/8/8/8 b - - 0 1"}

    kr_proved = {r[1] for r in all_kr}
    kq_proved = {r[1] for r in all_kq}

    assert kr_proved == (kr_rem - deadlocks), f"KR mismatch! diff={kr_rem - deadlocks - kr_proved}"
    assert kq_proved == kq_rem, f"KQ mismatch! diff={kq_rem - kq_proved}"

    (ROOT / "wit_KR_final19.tsv").write_text("\n".join(f"{a}\t{b}\t{c}" for a, b, c in all_kr) + "\n")
    (ROOT / "wit_KQ_final18.tsv").write_text("\n".join(f"{a}\t{b}\t{c}" for a, b, c in all_kq) + "\n")
    (ROOT / "kr_deadlocks_2.tsv").write_text("\n".join(f"Rppp\t{d}" for d in sorted(deadlocks)) + "\n")

    print(f"\n=== ALL 37/37 FINAL WITNESSES CONSTRUCTED & FIDE-VERIFIED (BOTH W & B) in {time.time() - t0:.2f}s! ===", flush=True)
    print(f"  KR vs K+3 final19 -> 0 unresolved reachable (2 proved infinite-depth topological deadlocks!)", flush=True)
    print(f"  KQ vs K+3 final18 -> 0 unresolved reachable (0 deadlocks!)", flush=True)


if __name__ == "__main__":
    main()
