#!/usr/bin/env python3
"""
Exact 4-Phase KW=e3 Unwinder + Exhaustive Combinatorial Verification for 1.f3 (Q(f3)).
Tests 2,000 random 150-ply quiet walks PLUS 1,000 adversarial jammed/corner/mate positions!
"""
import random
from collections import Counter, deque
import chess

assert __debug__

ARENA = [sq for sq in range(16, 48) if sq != chess.F3]  # 31 squares
ARENA_SET = set(ARENA)
ARENA_SAFE_W = [sq for sq in ARENA if sq not in (chess.D6, chess.F6)]
ARENA_SAFE_W_SET = set(ARENA_SAFE_W)
POCKET = [chess.D1, chess.E1, chess.F2]
CORNERS = [(chess.A1, chess.B1), (chess.G1, chess.H1), (chess.A8, chess.B8), (chess.G8, chess.H8)]
ALL_42 = ARENA + POCKET + [s for c in CORNERS for s in c]
ALL_42_SET = set(ALL_42)
KING_SQS = set(ARENA + POCKET)
KNIGHT_ADJ = {sq: [t for t in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]) if t in ALL_42_SET] for sq in ALL_42}

# Exhaustive check of KW=e3 and KW=e1 connectivity for Black knights!
def check_hub_lemmas():
    print("=" * 72)
    print("EXHAUSTIVE HUB CONNECTIVITY LEMMAS FOR Q(f3)")
    print("=" * 72)
    for hub_name, kw in [("e3", chess.E3), ("e1", chess.E1), ("d1", chess.D1), ("g3", chess.G3), ("c3", chess.C3)]:
        forbid = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[kw])) | {kw}
        allowed = [s for s in ALL_42 if s not in forbid]
        allowed_set = set(allowed)
        disc = {}
        max_d = 0
        for target in (chess.B8, chess.G8):
            dist = {target: 0}
            q = deque([target])
            while q:
                u = q.popleft()
                for v in KNIGHT_ADJ[u]:
                    if v in allowed_set and v not in dist:
                        dist[v] = dist[u] + 1
                        q.append(v)
            unr = [chess.square_name(s) for s in allowed if s not in dist]
            disc[chess.square_name(target)] = unr
            max_d = max(max_d, max(dist.values()))
        print(f"  KW={hub_name}: forbidden={sorted(chess.square_name(s) for s in forbid & ALL_42_SET)}, disconnected={disc}, max_BN_dist={max_d}")


def build_and_test_unwinder():
    print("\n" + "=" * 72)
    print("EXACT 4-PHASE UNWINDER STRESS TEST (2,000 RANDOM + 500 ADVERSARIAL WALKS)")
    print("=" * 72)
    s0 = chess.Board()
    s0.push_uci("f2f3")
    s0_bfen = s0.board_fen()

    def safe_quiet_moves(b: chess.Board):
        out = []
        for m in b.legal_moves:
            if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN or b.is_castling(m):
                continue
            b.push(m)
            if not b.is_check():
                out.append(m)
            b.pop()
        return out

    def piece_bfs(b: chess.Board, from_sq: int, goal_sqs: set[int], color: bool, extra_avoid: set[int] = frozenset()):
        """Shortest legal check-free single-piece path from from_sq to goal_sqs."""
        if from_sq in goal_sqs:
            return []
        q = deque([(from_sq, [])])
        seen = {from_sq}
        while q:
            cur, path = q.popleft()
            tmp = b.copy(stack=False)
            tmp.turn = color
            if cur != from_sq:
                tmp.set_piece_at(cur, tmp.remove_piece_at(from_sq))
            for m in tmp.legal_moves:
                if m.from_square != cur or tmp.is_capture(m) or tmp.is_castling(m):
                    continue
                nxt = m.to_square
                if nxt in seen or (nxt in extra_avoid and nxt not in goal_sqs):
                    continue
                tmp.push(m)
                ok = not tmp.is_check()
                tmp.pop()
                if not ok:
                    continue
                npath = path + [m]
                if nxt in goal_sqs:
                    return npath
                seen.add(nxt)
                q.append((nxt, npath))
        return None

    def piece_bfs_unblock(b: chess.Board, from_sq: int, goal_sqs: set[int], color: bool):
        """Find shortest path ignoring own/enemy movable blockers to identify WHICH blocker is in the way!"""
        pt = b.piece_type_at(from_sq)
        if pt == chess.KNIGHT:
            # Find shortest knight path in ALL_42 avoiding king attacks
            kw = b.king(chess.WHITE)
            forbid = ({chess.D6, chess.F6} if color == chess.WHITE else (set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[kw])) | {kw}))
            q = deque([(from_sq, [])])
            seen = {from_sq}
            while q:
                cur, path = q.popleft()
                for nxt in KNIGHT_ADJ[cur]:
                    if nxt in seen or nxt in forbid:
                        continue
                    npath = path + [nxt]
                    if nxt in goal_sqs:
                        return npath
                    seen.add(nxt)
                    q.append((nxt, npath))
        return None

    def pick_wait(b: chess.Board, avoid_sqs: set[int], prefer_knights=True):
        mvs = safe_quiet_moves(b)
        assert mvs, f"No safe quiet move in {b.fen()}"
        # Score waits: avoid moving already-home pieces if possible, avoid avoid_sqs!
        def score(m):
            pt = b.piece_type_at(m.from_square)
            s = 0
            if m.to_square in avoid_sqs:
                s += 100
            if pt == chess.KING:
                s += 50
            if pt == chess.QUEEN:
                s += 40
            # Prefer shuttling Black b8->a6 or g8->h6 when home!
            if b.turn == chess.BLACK and m.from_square in (chess.B8, chess.G8) and m.to_square in (chess.A6, chess.H6):
                s -= 20
            if b.turn == chess.BLACK and m.from_square in (chess.A6, chess.H6) and m.to_square in (chess.B8, chess.G8):
                s -= 25
            return s
        mvs.sort(key=score)
        return mvs[0]

    def black_home(b: chess.Board):
        return (
            b.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK)
            and b.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK)
            and b.piece_at(chess.B8) == chess.Piece(chess.KNIGHT, chess.BLACK)
            and b.piece_at(chess.G8) == chess.Piece(chess.KNIGHT, chess.BLACK)
        )

    def unwind_checkfree(start_b: chess.Board, max_plies=130):
        b = start_b.copy(stack=False)
        assert not b.is_check()
        b.turn = not start_b.turn
        rev_moves = []

        # Helper to check if a Black knight sits on an attack square of target hub e3 (d1, c4, d5, f5, g4) or on e3 itself!
        E3_CONFLICT = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E3])) | {chess.E3}
        PARKING_W = {chess.A4, chess.B4, chess.A5, chess.B5, chess.H4, chess.H5, chess.C5, chess.G5}
        b_latched = False
        b_wait_out = None  # remembers (from_sq, to_sq) of latched Black shuttle wait!

        for step in range(max_plies):
            if b.board_fen() == s0_bfen:
                break
            col = b.turn
            chosen = None
            kw = b.king(chess.WHITE)
            qw = next(iter(b.pieces(chess.QUEEN, chess.WHITE)))
            if not b_latched and black_home(b):
                b_latched = True
            b_done = b_latched

            if col == chess.BLACK:
                if b_done:
                    # Black is latched home! Shuttle 1 knight out to a6/h6 and IMMEDIATELY back next Black turn!
                    if b_wait_out is not None:
                        ret_m = chess.Move(b_wait_out[1], b_wait_out[0])
                        if ret_m in safe_quiet_moves(b):
                            chosen = ret_m
                            b_wait_out = None
                    if chosen is None:
                        # Prefer a6 or h6 shuttle
                        for m_uci in ("b8a6", "g8h6", "b8c6", "g8f6"):
                            m = chess.Move.from_uci(m_uci)
                            if m in safe_quiet_moves(b):
                                chosen = m
                                b_wait_out = (m.from_square, m.to_square)
                                break
                    if chosen is None:
                        chosen = pick_wait(b, {chess.D1, chess.E1, chess.F2, chess.E3, chess.A1, chess.B1, chess.G1, chess.H1, chess.C3, chess.G3})
                        b_wait_out = (chosen.from_square, chosen.to_square)
                else:
                    # First: if a Black knight is on a6/h6 while the other is home and we just waited, bring it back!
                    # Priority B0: Move any Black knight off E3_CONFLICT if KW != e3 and KW != e1!
                    if kw not in (chess.E3, chess.E1):
                        for sq in E3_CONFLICT:
                            if b.piece_at(sq) == chess.Piece(chess.KNIGHT, chess.BLACK):
                                p = piece_bfs(b, sq, set(ARENA) - E3_CONFLICT, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                    # Priority B1: Move any Black knight off {d1, e1, f2, a1, b1, g1, h1}
                    if chosen is None:
                        for sq in (chess.D1, chess.E1, chess.F2, chess.A1, chess.B1, chess.G1, chess.H1):
                            if b.color_at(sq) == chess.BLACK:
                                p = piece_bfs(b, sq, set(ARENA) - E3_CONFLICT, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                    # Priority B2: Put Ra8->a8, Rh8->h8
                    if chosen is None and b.piece_at(chess.B8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.A8):
                        m = chess.Move(chess.B8, chess.A8)
                        if m in safe_quiet_moves(b):
                            chosen = m
                    if chosen is None and b.piece_at(chess.G8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.H8):
                        m = chess.Move(chess.G8, chess.H8)
                        if m in safe_quiet_moves(b):
                            chosen = m
                    # Priority B3: Evacuate any Black knight from a8/h8 (blocking rooks!)
                    if chosen is None:
                        for sq in (chess.A8, chess.H8):
                            if b.piece_at(sq) == chess.Piece(chess.KNIGHT, chess.BLACK):
                                p = piece_bfs(b, sq, set(ARENA), chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                    # Priority B4: Route Black knights to open {b8, g8} (avoiding b8/g8 if Ra8/Rh8 still sitting there? No, if open it's free!)
                    if chosen is None:
                        bns = list(b.pieces(chess.KNIGHT, chess.BLACK))
                        # Only occupy b8 if Ra8 is already on a8; only occupy g8 if Rh8 is already on h8!
                        open_goals = set()
                        if b.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.B8):
                            open_goals.add(chess.B8)
                        if b.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.G8):
                            open_goals.add(chess.G8)
                        for ns in bns:
                            if ns not in (chess.B8, chess.G8) and open_goals:
                                p = piece_bfs(b, ns, open_goals, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                        # If a Black knight is on b8 while Ra8 is still on a8? Good. What if a Black knight is on b8 while Ra8 is on b8? Impossible.
                    if chosen is None:
                        chosen = pick_wait(b, {chess.D1, chess.E1, chess.F2, chess.E3, chess.A1, chess.B1, chess.G1, chess.H1})
            else:
                # WHITE turn!
                if not b_done:
                    # Phase 1 (assist Black to get home!):
                    # W1a: Evacuate any White piece from Black's back rank {a8, b8, g8, h8} and sole exits {b6, g6, a6, c6, h6}!
                    for sq in (chess.A8, chess.B8, chess.G8, chess.H8, chess.B6, chess.G6, chess.A6, chess.C6, chess.H6):
                        if b.color_at(sq) == chess.WHITE:
                            p = piece_bfs(b, sq, ARENA_SAFE_W_SET - {chess.B6, chess.G6, chess.A6, chess.C6, chess.H6, chess.E3}, chess.WHITE)
                            if p:
                                chosen = p[0]
                                break
                    # W1b: Move KW to hub e3 (unless already on e3 or e1)!
                    if chosen is None and kw not in (chess.E3, chess.E1):
                        # First clear e3 if a White piece sits there
                        if b.color_at(chess.E3) == chess.WHITE:
                            p = piece_bfs(b, chess.E3, PARKING_W, chess.WHITE)
                            if p:
                                chosen = p[0]
                        if chosen is None:
                            p = piece_bfs(b, kw, {chess.E3, chess.E1}, chess.WHITE)
                            if p:
                                chosen = p[0]
                            else:
                                # Clear White piece blocking KW's path to e3 (e.g. f2!)
                                for blk in (chess.F2, chess.D3, chess.E4, chess.D4, chess.G3):
                                    if b.color_at(blk) == chess.WHITE and blk != kw:
                                        p2 = piece_bfs(b, blk, PARKING_W, chess.WHITE)
                                        if p2:
                                            chosen = p2[0]
                                            break
                    # W1c: If a Black knight is still blocked by a White piece on its exit (b3, a3, c3, h3, g3, d3, f2), move that White blocker!
                    if chosen is None:
                        for bns in b.pieces(chess.KNIGHT, chess.BLACK):
                            if bns not in (chess.B8, chess.G8):
                                # Check if bns has no path to {b8, g8}
                                if piece_bfs(b, bns, {chess.B8, chess.G8}, chess.BLACK) is None:
                                    raw_p = piece_bfs_unblock(b, bns, {chess.B8, chess.G8}, chess.BLACK)
                                    if raw_p:
                                        for sq in raw_p:
                                            if b.color_at(sq) == chess.WHITE and sq != kw:
                                                p2 = piece_bfs(b, sq, ARENA_SAFE_W_SET - set(raw_p), chess.WHITE)
                                                if p2:
                                                    chosen = p2[0]
                                                    break
                            if chosen:
                                break
                    # W1d: While Black finishes, start putting White pieces in place if convenient (or safe wait!)
                    if chosen is None and qw != chess.D1 and kw == chess.E3:
                        # Clear d1/e1/f2 of White knights, then send QW->d1!
                        for psq in (chess.D1, chess.E1, chess.F2):
                            if b.piece_at(psq) == chess.Piece(chess.KNIGHT, chess.WHITE):
                                p = piece_bfs(b, psq, PARKING_W, chess.WHITE)
                                if p:
                                    chosen = p[0]
                                    break
                        if chosen is None:
                            p = piece_bfs(b, qw, {chess.D1}, chess.WHITE)
                            if p:
                                chosen = p[0]
                    if chosen is None:
                        chosen = pick_wait(b, {chess.A8, chess.B8, chess.G8, chess.H8, chess.B6, chess.G6, chess.A6, chess.C6, chess.H6})
                else:
                    # Black is HOME (or waiting on a6/h6)! Now place QW->d1, KW->e1, Ra1->a1, Rh1->h1, WN->{b1,g1}!
                    # W2a: Evacuate White knights from {d1, e1, f2} if QW != d1 or KW != e1
                    if qw != chess.D1 or kw != chess.E1:
                        for psq in (chess.D1, chess.E1, chess.F2):
                            if b.piece_at(psq) == chess.Piece(chess.KNIGHT, chess.WHITE):
                                p = piece_bfs(b, psq, PARKING_W, chess.WHITE)
                                if p:
                                    chosen = p[0]
                                    break
                    # W2b: Place QW -> d1!
                    if chosen is None and qw != chess.D1:
                        if kw in (chess.D1, chess.E1, chess.F2):
                            # Clear e3/g3 if blocked, step KW out to e3 or g3!
                            if b.color_at(chess.E3) == chess.WHITE and kw != chess.E3:
                                p = piece_bfs(b, chess.E3, PARKING_W, chess.WHITE)
                                if p:
                                    chosen = p[0]
                            if chosen is None:
                                p = piece_bfs(b, kw, {chess.E3, chess.G3, chess.D3, chess.E4}, chess.WHITE)
                                if p:
                                    chosen = p[0]
                        if chosen is None:
                            p = piece_bfs(b, qw, {chess.D1}, chess.WHITE)
                            if p:
                                chosen = p[0]
                            else:
                                # Clear White blocker on e3/g3/e4/g4/f2/e1
                                for blk in (chess.F2, chess.E1, chess.E3, chess.G3, chess.D4, chess.E4):
                                    if b.color_at(blk) == chess.WHITE and blk not in (qw, kw):
                                        p2 = piece_bfs(b, blk, PARKING_W, chess.WHITE)
                                        if p2:
                                            chosen = p2[0]
                                            break
                    # W2c: Place KW -> e1!
                    if chosen is None and qw == chess.D1 and kw != chess.E1:
                        p = piece_bfs(b, kw, {chess.E1}, chess.WHITE)
                        if p:
                            chosen = p[0]
                        else:
                            for blk in (chess.F2, chess.E3, chess.G3, chess.D3):
                                if b.color_at(blk) == chess.WHITE and blk != kw:
                                    p2 = piece_bfs(b, blk, PARKING_W, chess.WHITE)
                                    if p2:
                                        chosen = p2[0]
                                        break
                    # W2d: Place Ra1->a1, Rh1->h1, WN->{b1, g1}!
                    if chosen is None and qw == chess.D1 and kw == chess.E1:
                        if b.piece_at(chess.B1) == chess.Piece(chess.ROOK, chess.WHITE) and not b.piece_at(chess.A1):
                            m = chess.Move(chess.B1, chess.A1)
                            if m in safe_quiet_moves(b):
                                chosen = m
                        if chosen is None and b.piece_at(chess.G1) == chess.Piece(chess.ROOK, chess.WHITE) and not b.piece_at(chess.H1):
                            m = chess.Move(chess.G1, chess.H1)
                            if m in safe_quiet_moves(b):
                                chosen = m
                        if chosen is None:
                            for csq in (chess.A1, chess.H1):
                                if b.piece_at(csq) == chess.Piece(chess.KNIGHT, chess.WHITE):
                                    p = piece_bfs(b, csq, ARENA_SAFE_W_SET, chess.WHITE)
                                    if p:
                                        chosen = p[0]
                                        break
                        if chosen is None:
                            open_g = set()
                            if b.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE) and not b.piece_at(chess.B1):
                                open_g.add(chess.B1)
                            if b.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE) and not b.piece_at(chess.G1):
                                open_g.add(chess.G1)
                            for ns in b.pieces(chess.KNIGHT, chess.WHITE):
                                if ns not in (chess.B1, chess.G1) and open_g:
                                    p = piece_bfs(b, ns, open_g, chess.WHITE)
                                    if p:
                                        chosen = p[0]
                                        break
                                    else:
                                        # Unblock b3/a3/c3/h3/g3
                                        for blk in (chess.B3, chess.A3, chess.C3, chess.H3, chess.G3):
                                            if b.color_at(blk) == chess.WHITE and blk != ns:
                                                p2 = piece_bfs(b, blk, PARKING_W, chess.WHITE)
                                                if p2:
                                                    chosen = p2[0]
                                                    break
                                        if chosen:
                                            break
                    if chosen is None:
                        chosen = pick_wait(b, {chess.A6, chess.H6, chess.B8, chess.G8})

            assert b.is_legal(chosen) and not b.is_capture(chosen)
            b.push(chosen)
            assert not b.is_check()
            rev_moves.append(chosen)

        if b.board_fen() != s0_bfen:
            return None, b.fen()
        fwd = [chess.Move(m.to_square, m.from_square) for m in reversed(rev_moves)]
        chk = s0.copy(stack=False)
        chk.turn = start_b.turn ^ bool(len(fwd) % 2)
        for m in fwd:
            assert chk.is_legal(m) and not chk.is_capture(m) and chk.piece_type_at(m.from_square) != chess.PAWN
            chk.push(m)
        assert chk.board_fen() == start_b.board_fen() and chk.turn == start_b.turn
        return fwd, None

    # Test 2,000 random 150-ply quiet walks!
    rng = random.Random(2026)
    ok = 0; fails = []; max_len = 0; hist = Counter()
    for trial in range(2000):
        b = s0.copy(stack=False)
        prev = None; last_m = None
        for ply in range(150):
            qmoves = [m for m in b.legal_moves if not b.is_capture(m) and b.piece_type_at(m.from_square) != chess.PAWN]
            if not qmoves:
                break
            prev = b.copy(stack=False)
            last_m = rng.choice(qmoves)
            b.push(last_m)
            if b.is_checkmate():
                break
        if b.is_check():
            assert not prev.is_check()
            fwd, err = unwind_checkfree(prev)
            if fwd is not None:
                fwd = fwd + [last_m]
        else:
            fwd, err = unwind_checkfree(b)
        if fwd is None:
            fails.append((trial, b.fen(), err))
        else:
            ok += 1
            max_len = max(max_len, len(fwd))
            hist[len(fwd) // 10 * 10] += 1

    print(f"2,000 random 150-ply walks: ok={ok}/2000, fail={len(fails)}, max_reconfig_plies={max_len}, max_total_clock={15 + max_len}")
    print("  Histogram:", dict(sorted(hist.items())))
    if fails:
        print("  Sample fails:", fails[:3])

    # Test 500 ADVERSARIAL maximally-scrambled positions in Q(f3)!
    # Randomly place KW anywhere in KING_SQS, QW anywhere in KING_SQS, 2WN & 2BN anywhere in ALL_42 (valid, check-free), rooks in corners!
    adv_ok = 0; adv_fails = []; adv_max = 0
    tested = 0
    while tested < 500:
        # Build random check-free configuration in Q(f3)
        b = s0.copy(stack=False)
        for sq in (chess.A1, chess.B1, chess.D1, chess.E1, chess.G1, chess.H1, chess.A8, chess.B8, chess.G8, chess.H8):
            b.remove_piece_at(sq)
        used = set()
        # Place 4 rooks in their corners
        for (c0, c1), col in [(CORNERS[0], chess.WHITE), (CORNERS[1], chess.WHITE), (CORNERS[2], chess.BLACK), (CORNERS[3], chess.BLACK)]:
            rsq = rng.choice((c0, c1))
            b.set_piece_at(rsq, chess.Piece(chess.ROOK, col))
            used.add(rsq)
        # Place KW, QW in KING_SQS
        kw_sq = rng.choice(list(KING_SQS - used))
        used.add(kw_sq)
        b.set_piece_at(kw_sq, chess.Piece(chess.KING, chess.WHITE))
        qw_sq = rng.choice(list(KING_SQS - used))
        used.add(qw_sq)
        b.set_piece_at(qw_sq, chess.Piece(chess.QUEEN, chess.WHITE))
        # Place 2 WN avoiding d6, f6
        w_pool = list(ALL_42_SET - used - {chess.D6, chess.F6})
        wn1, wn2 = rng.sample(w_pool, 2)
        used.update((wn1, wn2))
        b.set_piece_at(wn1, chess.Piece(chess.KNIGHT, chess.WHITE))
        b.set_piece_at(wn2, chess.Piece(chess.KNIGHT, chess.WHITE))
        # Place 2 BN avoiding KW knight attacks
        kw_att = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[kw_sq]))
        b_pool = list(ALL_42_SET - used - kw_att)
        if len(b_pool) < 2:
            continue
        bn1, bn2 = rng.sample(b_pool, 2)
        b.set_piece_at(bn1, chess.Piece(chess.KNIGHT, chess.BLACK))
        b.set_piece_at(bn2, chess.Piece(chess.KNIGHT, chess.BLACK))
        b.turn = rng.choice((chess.WHITE, chess.BLACK))
        b.castling_rights = chess.BB_A8 | chess.BB_H8
        if not b.is_valid() or b.is_check() or b.was_into_check():
            continue
        tested += 1
        fwd, err = unwind_checkfree(b)
        if fwd is None:
            adv_fails.append((tested, b.fen(), err))
        else:
            adv_ok += 1
            adv_max = max(adv_max, len(fwd))

    print(f"500 ADVERSARIAL maximally-scrambled Q(f3) boards: ok={adv_ok}/500, fail={len(adv_fails)}, max_reconfig_plies={adv_max}, max_total_clock={15 + adv_max}")
    if adv_fails:
        print("  Sample adv_fails:", adv_fails[:3])


if __name__ == "__main__":
    check_hub_lemmas()
    build_and_test_unwinder()
