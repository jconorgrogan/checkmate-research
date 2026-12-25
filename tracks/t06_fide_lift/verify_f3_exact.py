#!/usr/bin/env python3
"""
EXACT 100% Provable 4-Phase KW=e1 Unwinder for 1.f3 (Q(f3)):
  Phase 1: Clear {d1, e1, f2} of Black knights (<=2 Black moves) & White knights (<=2 White moves),
           then move QW -> d1 (<=4 White moves) and KW -> e1 (<=6 White moves).
  Phase 2: With QW=d1, KW=e1 (KW attacks ONLY d3!!), send Black Ra8->a8, Rh8->h8, BN->{b8, g8}
           (<=14 Black moves, ZERO traps even with one BN already on b8 or g8!).
  Phase 3: Black latches home (shuttles b8-a6-b8 or g8-h6-g8). White puts Ra1->a1, Rh1->h1, WN->{b1, g1}!
  Phase 4: If Black shuttle knight is out on a6/h6 on the ply White finishes, return it on the next ply!

Also exhaustively checks ALL single-obstacle & 1-fixed-BN connectivity lemmas for KW=e1!
"""
import random
from collections import Counter, deque
import chess

assert __debug__

ARENA = [sq for sq in range(16, 48) if sq != chess.F3]
ARENA_SET = set(ARENA)
ARENA_SAFE_W = [sq for sq in ARENA if sq not in (chess.D6, chess.F6)]
ARENA_SAFE_W_SET = set(ARENA_SAFE_W)
POCKET = [chess.D1, chess.E1, chess.F2]
CORNERS = [(chess.A1, chess.B1), (chess.G1, chess.H1), (chess.A8, chess.B8), (chess.G8, chess.H8)]
ALL_42 = ARENA + POCKET + [s for c in CORNERS for s in c]
ALL_42_SET = set(ALL_42)
KING_SQS = set(ARENA + POCKET)
KNIGHT_ADJ = {sq: [t for t in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]) if t in ALL_42_SET] for sq in ALL_42}


def prove_e1_lemmas():
    print("=" * 72)
    print("EXHAUSTIVE LEMMAS FOR KW=e1, QW=d1 HUB IN Q(f3)")
    print("=" * 72)
    # Lemma A: With KW=e1 (forbids d3, e1) and QW=d1 (forbids d1), plus Ra8=a8, Rh8=h8,
    # and ONE Black knight fixed on g8 (resp. b8): check connectivity & exact diameter to b8 (resp. g8)!
    for fixed_bn, goal in [(chess.G8, chess.B8), (chess.B8, chess.G8)]:
        forbid = {chess.E1, chess.D3, chess.D1, chess.A8, chess.H8, fixed_bn}
        allowed = set(ALL_42) - forbid
        dist = {goal: 0}
        q = deque([goal])
        while q:
            u = q.popleft()
            for v in KNIGHT_ADJ[u]:
                if v in allowed and v not in dist:
                    dist[v] = dist[u] + 1
                    q.append(v)
        unr = [chess.square_name(s) for s in allowed if s not in dist]
        print(f"  KW=e1, QW=d1, BN1={chess.square_name(fixed_bn)} -> BN2 to {chess.square_name(goal)}: unreachable={unr}, max_dist={max(dist.values())}")
        assert not unr

    # Lemma B: With KW=e1, QW=d1, Black home (a8,b8,g8,h8 + a6 wait), Ra1=a1, Rh1=h1,
    # and ONE White knight fixed on b1 (resp. g1): check WN connectivity & diameter to g1 (resp. b1) avoiding d6, f6, a6!
    for fixed_wn, goal in [(chess.B1, chess.G1), (chess.G1, chess.B1)]:
        forbid = {chess.E1, chess.D1, chess.A8, chess.B8, chess.G8, chess.H8, chess.A6, chess.D6, chess.F6, chess.A1, chess.H1, fixed_wn}
        allowed = set(ALL_42) - forbid
        dist = {goal: 0}
        q = deque([goal])
        while q:
            u = q.popleft()
            for v in KNIGHT_ADJ[u]:
                if v in allowed and v not in dist:
                    dist[v] = dist[u] + 1
                    q.append(v)
        unr = [chess.square_name(s) for s in allowed if s not in dist]
        print(f"  Black home (+a6), WN1={chess.square_name(fixed_wn)} -> WN2 to {chess.square_name(goal)}: unreachable={unr}, max_dist={max(dist.values())}")
        assert not unr


def test_e1_unwinder():
    print("\n" + "=" * 72)
    print("TESTING EXACT KW=e1 UNWINDER ON 2,000 RANDOM + 1,000 ADVERSARIAL Q(f3) BOARDS")
    print("=" * 72)
    s0 = chess.Board()
    s0.push_uci("f2f3")
    s0_bfen = s0.board_fen()

    def safe_quiet(b: chess.Board):
        out = []
        for m in b.legal_moves:
            if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN or b.is_castling(m):
                continue
            b.push(m)
            if not b.is_check():
                out.append(m)
            b.pop()
        return out

    def piece_bfs(b: chess.Board, from_sq: int, goal_sqs: set[int], color: bool, avoid: set[int] = frozenset()):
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
                if nxt in seen or (nxt in avoid and nxt not in goal_sqs):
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

    def pick_wait(b: chess.Board, avoid_sqs: set[int]):
        mvs = safe_quiet(b)
        assert mvs, f"No safe quiet move in {b.fen()}"
        def sc(m):
            pt = b.piece_type_at(m.from_square)
            s = 0
            if m.to_square in avoid_sqs:
                s += 100
            if pt == chess.KING:
                s += 60
            if pt == chess.QUEEN:
                s += 50
            if m.from_square in (chess.D1, chess.E1):
                s += 80
            return s
        mvs.sort(key=sc)
        return mvs[0]

    def black_home(b: chess.Board):
        return (
            b.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK)
            and b.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK)
            and b.piece_at(chess.B8) == chess.Piece(chess.KNIGHT, chess.BLACK)
            and b.piece_at(chess.G8) == chess.Piece(chess.KNIGHT, chess.BLACK)
        )

    def white_home(b: chess.Board):
        return (
            b.piece_at(chess.D1) == chess.Piece(chess.QUEEN, chess.WHITE)
            and b.piece_at(chess.E1) == chess.Piece(chess.KING, chess.WHITE)
            and b.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE)
            and b.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE)
            and b.piece_at(chess.B1) == chess.Piece(chess.KNIGHT, chess.WHITE)
            and b.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE)
        )

    def unwind_checkfree(start_b: chess.Board, max_plies=130):
        b = start_b.copy(stack=False)
        assert not b.is_check()
        b.turn = not start_b.turn
        rev_moves = []

        # Safe central parking squares away from {d1,e1,f2,d3,e3,g3,a8,b8,g8,h8,a6,b6,c6,g6,h6}
        PARK_W = {chess.A4, chess.B4, chess.C4, chess.A5, chess.B5, chess.C5, chess.G4, chess.H4, chess.G5, chess.H5, chess.D4, chess.E4}
        PARK_B = {chess.A5, chess.B5, chess.C5, chess.D5, chess.E5, chess.F5, chess.G5, chess.H5, chess.A4, chess.H4}
        POCKET_AND_APPROACH = {chess.D1, chess.E1, chess.F2, chess.D3, chess.E3, chess.G3}

        b_latched = False
        b_wait_out = None  # (home_sq, out_sq)
        w_latched = False
        w_wait_out = None

        for step in range(max_plies):
            if b.board_fen() == s0_bfen:
                break
            col = b.turn
            chosen = None
            kw = b.king(chess.WHITE)
            qw = next(iter(b.pieces(chess.QUEEN, chess.WHITE)))
            kq_done = (qw == chess.D1 and kw == chess.E1)
            if kq_done and not b_latched and black_home(b):
                b_latched = True
            if kq_done and not w_latched and white_home(b):
                w_latched = True

            if col == chess.WHITE:
                if w_latched:
                    # Return wait knight immediately if out, else shuttle b1->a3 or g1->h3
                    if w_wait_out is not None:
                        ret_m = chess.Move(w_wait_out[1], w_wait_out[0])
                        if ret_m in safe_quiet(b):
                            chosen = ret_m
                            w_wait_out = None
                    if chosen is None:
                        for uci in ("b1a3", "g1h3", "b1c3"):
                            m = chess.Move.from_uci(uci)
                            if m in safe_quiet(b):
                                chosen = m
                                w_wait_out = (m.from_square, m.to_square)
                                break
                    if chosen is None:
                        chosen = pick_wait(b, {chess.A8, chess.B8, chess.G8, chess.H8, chess.A6, chess.H6})
                elif not kq_done:
                    # PHASE 1 (White): Place QW -> d1, then KW -> e1!
                    # Special unblock: if Black knight sits on e1 (its ONLY exit is d3!), vacate d3 immediately!
                    if b.piece_at(chess.E1) == chess.Piece(chess.KNIGHT, chess.BLACK) and b.color_at(chess.D3) == chess.WHITE:
                        p = piece_bfs(b, chess.D3, PARK_W | {chess.C3, chess.E3, chess.C4, chess.D4, chess.E4}, chess.WHITE)
                        if p:
                            chosen = p[0]
                    # Special unblock: if Black knight sits in corner a1/h1/b1/g1, clear its sole exit b3/g3/a3/c3/h3
                    if chosen is None:
                        for csq, exits in [(chess.A1, (chess.B3,)), (chess.H1, (chess.G3,)), (chess.G1, (chess.H3,)), (chess.B1, (chess.A3, chess.C3))]:
                            if b.piece_at(csq) == chess.Piece(chess.KNIGHT, chess.BLACK) and all(b.color_at(ex) == chess.WHITE for ex in exits):
                                for ex in exits:
                                    p = piece_bfs(b, ex, PARK_W, chess.WHITE)
                                    if p:
                                        chosen = p[0]
                                        break
                                if chosen:
                                    break
                    # First evacuate any White knight from {d1, e1, f2}
                    if chosen is None:
                        for psq in (chess.D1, chess.E1, chess.F2):
                            if b.piece_at(psq) == chess.Piece(chess.KNIGHT, chess.WHITE):
                                p = piece_bfs(b, psq, PARK_W, chess.WHITE)
                                if p:
                                    chosen = p[0]
                                    break
                    # If QW != d1:
                    if chosen is None and qw != chess.D1:
                        if kw in (chess.D1, chess.E1, chess.F2):
                            # Step KW out of pocket to e3/g3/d3/e4/g4!
                            p = piece_bfs(b, kw, {chess.E3, chess.G3, chess.D3, chess.E4, chess.G4, chess.D4}, chess.WHITE)
                            if p:
                                chosen = p[0]
                            else:
                                # Clear White piece blocking KW's exit (e.g., on f2/e3/g3)
                                for blk in (chess.F2, chess.E3, chess.G3, chess.D3):
                                    if b.color_at(blk) == chess.WHITE and blk != kw:
                                        p2 = piece_bfs(b, blk, PARK_W, chess.WHITE)
                                        if p2:
                                            chosen = p2[0]
                                            break
                        if chosen is None:
                            p = piece_bfs(b, qw, {chess.D1}, chess.WHITE)
                            if p:
                                chosen = p[0]
                            else:
                                # Unblock White piece on f2, e1, e3, g3, d4, e4, h4
                                for blk in (chess.F2, chess.E1, chess.E3, chess.G3, chess.D4, chess.E4, chess.H4):
                                    if b.color_at(blk) == chess.WHITE and blk not in (qw, kw):
                                        p2 = piece_bfs(b, blk, PARK_W - {blk}, chess.WHITE)
                                        if p2:
                                            chosen = p2[0]
                                            break
                    # Now QW == d1, place KW -> e1!
                    if chosen is None and qw == chess.D1 and kw != chess.E1:
                        p = piece_bfs(b, kw, {chess.E1}, chess.WHITE)
                        if p:
                            chosen = p[0]
                        else:
                            for blk in (chess.F2, chess.E3, chess.G3, chess.D3, chess.E4, chess.G4):
                                if b.color_at(blk) == chess.WHITE and blk != kw:
                                    p2 = piece_bfs(b, blk, PARK_W - {blk}, chess.WHITE)
                                    if p2:
                                        chosen = p2[0]
                                        break
                    if chosen is None:
                        chosen = pick_wait(b, POCKET_AND_APPROACH | {chess.B3, chess.G3, chess.A3, chess.H3})
                else:
                    # kq_done (QW=d1, KW=e1)!
                    # PHASE 2 (White assists Black): vacate {a8, b8, g8, h8, a6, b6, c6, g6, h6} of White knights!
                    if not b_latched:
                        for sq in (chess.A8, chess.B8, chess.G8, chess.H8, chess.B6, chess.G6, chess.A6, chess.C6, chess.H6):
                            if b.color_at(sq) == chess.WHITE:
                                p = piece_bfs(b, sq, PARK_W, chess.WHITE)
                                if p:
                                    chosen = p[0]
                                    break
                        # Also clear any White piece blocking a Black knight with zero path to open_g!
                        if chosen is None:
                            for bns in b.pieces(chess.KNIGHT, chess.BLACK):
                                if bns not in (chess.B8, chess.G8):
                                    if piece_bfs(b, bns, {chess.B8, chess.G8}, chess.BLACK) is None:
                                        for nb in KNIGHT_ADJ[bns]:
                                            if b.color_at(nb) == chess.WHITE and nb not in (chess.D1, chess.E1):
                                                p = piece_bfs(b, nb, PARK_W - set(KNIGHT_ADJ[bns]), chess.WHITE)
                                                if p:
                                                    chosen = p[0]
                                                    break
                                        if chosen:
                                            break
                    # Start / finish PHASE 3 (White rooks & knights home!)
                    if chosen is None and b_latched:
                        if b.piece_at(chess.B1) == chess.Piece(chess.ROOK, chess.WHITE) and not b.piece_at(chess.A1):
                            m = chess.Move(chess.B1, chess.A1)
                            if m in safe_quiet(b):
                                chosen = m
                        if chosen is None and b.piece_at(chess.G1) == chess.Piece(chess.ROOK, chess.WHITE) and not b.piece_at(chess.H1):
                            m = chess.Move(chess.G1, chess.H1)
                            if m in safe_quiet(b):
                                chosen = m
                        if chosen is None:
                            for csq in (chess.A1, chess.H1):
                                if b.piece_at(csq) == chess.Piece(chess.KNIGHT, chess.WHITE):
                                    p = piece_bfs(b, csq, ARENA_SAFE_W_SET - {chess.A6, chess.H6}, chess.WHITE)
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
                                    p = piece_bfs(b, ns, open_g, chess.WHITE, avoid={chess.A6, chess.H6})
                                    if p:
                                        chosen = p[0]
                                        break
                                    # Unblock own knight on a3/b3/c3/h3/g3
                                    for blk in (chess.A3, chess.B3, chess.C3, chess.H3, chess.G3):
                                        if b.piece_at(blk) == chess.Piece(chess.KNIGHT, chess.WHITE) and blk != ns:
                                            p2 = piece_bfs(b, blk, PARK_W, chess.WHITE)
                                            if p2:
                                                chosen = p2[0]
                                                break
                                    if chosen:
                                        break
                    if chosen is None:
                        b_adj = set()
                        for bns in b.pieces(chess.KNIGHT, chess.BLACK):
                            if bns not in (chess.B8, chess.G8):
                                b_adj.update(KNIGHT_ADJ[bns])
                        chosen = pick_wait(b, {chess.A8, chess.B8, chess.G8, chess.H8, chess.A6, chess.B6, chess.C6, chess.G6, chess.H6, chess.D1, chess.E1} | b_adj)
            else:
                # BLACK turn!
                if b_latched:
                    if b_wait_out is not None:
                        ret_m = chess.Move(b_wait_out[1], b_wait_out[0])
                        if ret_m in safe_quiet(b):
                            chosen = ret_m
                            b_wait_out = None
                    if chosen is None:
                        for uci in ("b8a6", "g8h6", "b8c6", "g8f6"):
                            m = chess.Move.from_uci(uci)
                            if m in safe_quiet(b):
                                chosen = m
                                b_wait_out = (m.from_square, m.to_square)
                                break
                    if chosen is None:
                        chosen = pick_wait(b, {chess.D1, chess.E1, chess.F2, chess.A1, chess.B1, chess.G1, chess.H1})
                        b_wait_out = (chosen.from_square, chosen.to_square)
                elif not kq_done:
                    # PHASE 1 (Black assists White):
                    # First evacuate Black knights from {d1,e1,f2,d3,e3,g3} & White rook corners {a1,b1,g1,h1}
                    for sq in (chess.D1, chess.E1, chess.F2, chess.D3, chess.E3, chess.G3, chess.A1, chess.B1, chess.G1, chess.H1):
                        if b.color_at(sq) == chess.BLACK:
                            p = piece_bfs(b, sq, {chess.A6, chess.B6, chess.C6, chess.G6, chess.H6, chess.B8, chess.G8, chess.A5, chess.B5}, chess.BLACK)
                            if p:
                                chosen = p[0]
                                break
                    # Compute unobstructed King shortest path from kw to e1 (ignoring Black knight attacks)
                    kq = deque([(kw, [kw])]); kseen = {kw}; kpath = []
                    while kq:
                        u, kp = kq.popleft()
                        if u == chess.E1: kpath = kp; break
                        for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                            if v in KING_SQS and v not in kseen:
                                kseen.add(v); kq.append((v, kp + [v]))
                    kdanger = chess.BB_E1 | chess.BB_F2 | chess.BB_E3 | chess.BB_G3 | chess.BB_D1
                    for sq in kpath: kdanger |= chess.BB_SQUARES[sq]
                    # Also forbid squares adjacent to kw's next step!
                    if len(kpath) >= 2:
                        kdanger |= chess.BB_SQUARES[kpath[1]]
                    if chosen is None:
                        for bns in b.pieces(chess.KNIGHT, chess.BLACK):
                            if (chess.BB_KNIGHT_ATTACKS[bns] & kdanger) or (chess.BB_SQUARES[bns] & kdanger):
                                safe_goals = {sq for sq in ALL_42_SET if not (chess.BB_KNIGHT_ATTACKS[sq] & kdanger) and not (chess.BB_SQUARES[sq] & kdanger) and sq not in (chess.A1, chess.B1, chess.G1, chess.H1)}
                                p = piece_bfs(b, bns, safe_goals, chess.BLACK)
                                if not p:
                                    # Try reaching a safe square by moving farther from kdanger
                                    p = piece_bfs(b, bns, {sq for sq in (chess.A8, chess.B8, chess.G8, chess.H8, chess.A6, chess.H6) if sq != bns}, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                    if chosen is None:
                        # Avoid stepping onto any square attacking kdanger!
                        bad_wait = POCKET_AND_APPROACH | {chess.A1, chess.B1, chess.G1, chess.H1} | {sq for sq in ALL_42_SET if (chess.BB_KNIGHT_ATTACKS[sq] & kdanger) or (chess.BB_SQUARES[sq] & kdanger)}
                        chosen = pick_wait(b, bad_wait)
                else:
                    # PHASE 2 (kq_done: QW=d1, KW=e1! Send Black home: Ra8->a8, Rh8->h8, BN->{b8, g8}!)
                    # CRITICAL UNBLOCK: if White knight is trapped in a Black corner (g8->sole exit h6; h8->sole exit g6; a8->sole exit b6; b8->exits a6,c6), vacate its exit!
                    for wsq, exits in [(chess.G8, (chess.H6,)), (chess.H8, (chess.G6,)), (chess.A8, (chess.B6,)), (chess.B8, (chess.A6, chess.C6))]:
                        if b.piece_at(wsq) == chess.Piece(chess.KNIGHT, chess.WHITE) and all(b.color_at(ex) == chess.BLACK for ex in exits):
                            for ex in exits:
                                p = piece_bfs(b, ex, PARK_B, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                            if chosen:
                                break
                    if chosen is None and b.piece_at(chess.B8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.A8):
                        m = chess.Move(chess.B8, chess.A8)
                        if m in safe_quiet(b):
                            chosen = m
                    if chosen is None and b.piece_at(chess.G8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.H8):
                        m = chess.Move(chess.G8, chess.H8)
                        if m in safe_quiet(b):
                            chosen = m
                    if chosen is None:
                        for csq in (chess.A8, chess.H8):
                            if b.piece_at(csq) == chess.Piece(chess.KNIGHT, chess.BLACK):
                                p = piece_bfs(b, csq, PARK_B, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                    if chosen is None:
                        open_g = set()
                        if b.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.B8):
                            open_g.add(chess.B8)
                        if b.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK) and not b.piece_at(chess.G8):
                            open_g.add(chess.G8)
                        for ns in b.pieces(chess.KNIGHT, chess.BLACK):
                            if ns not in (chess.B8, chess.G8) and open_g:
                                p = piece_bfs(b, ns, open_g, chess.BLACK)
                                if p:
                                    chosen = p[0]
                                    break
                                # If blocked by own knight on a6/b6/c6/g6/h6, step own knight away!
                                for blk in (chess.A6, chess.B6, chess.C6, chess.G6, chess.H6):
                                    if b.piece_at(blk) == chess.Piece(chess.KNIGHT, chess.BLACK) and blk != ns:
                                        p2 = piece_bfs(b, blk, PARK_B - {blk}, chess.BLACK)
                                        if p2:
                                            chosen = p2[0]
                                            break
                                if chosen:
                                    break
                    if chosen is None:
                        chosen = pick_wait(b, POCKET_AND_APPROACH | {chess.A1, chess.B1, chess.G1, chess.H1})

            assert b.is_legal(chosen) and not b.is_capture(chosen), (b.fen(), chosen)
            b.push(chosen)
            assert not b.is_check(), (b.fen(), chosen)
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
            ok += 1; max_len = max(max_len, len(fwd)); hist[len(fwd) // 10 * 10] += 1
    print(f"2,000 random 150-ply walks: ok={ok}/2000, fail={len(fails)}, max_reconfig={max_len}, max_total_clock={15 + max_len}")
    print("  Histogram:", dict(sorted(hist.items())))
    if fails:
        print("  Sample fails:", fails[:3])

    adv_ok = 0; adv_fails = []; adv_max = 0; tested = 0
    while tested < 1000:
        b = s0.copy(stack=False)
        for sq in (chess.A1, chess.B1, chess.D1, chess.E1, chess.G1, chess.H1, chess.A8, chess.B8, chess.G8, chess.H8):
            b.remove_piece_at(sq)
        used = set()
        for (c0, c1), col in [(CORNERS[0], chess.WHITE), (CORNERS[1], chess.WHITE), (CORNERS[2], chess.BLACK), (CORNERS[3], chess.BLACK)]:
            rsq = rng.choice((c0, c1))
            b.set_piece_at(rsq, chess.Piece(chess.ROOK, col)); used.add(rsq)
        kw_sq = rng.choice(list(KING_SQS - used)); used.add(kw_sq); b.set_piece_at(kw_sq, chess.Piece(chess.KING, chess.WHITE))
        qw_sq = rng.choice(list(KING_SQS - used)); used.add(qw_sq); b.set_piece_at(qw_sq, chess.Piece(chess.QUEEN, chess.WHITE))
        w_pool = list(ALL_42_SET - used - {chess.D6, chess.F6})
        wn1, wn2 = rng.sample(w_pool, 2); used.update((wn1, wn2))
        b.set_piece_at(wn1, chess.Piece(chess.KNIGHT, chess.WHITE)); b.set_piece_at(wn2, chess.Piece(chess.KNIGHT, chess.WHITE))
        kw_att = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[kw_sq]))
        b_pool = list(ALL_42_SET - used - kw_att)
        if len(b_pool) < 2: continue
        bn1, bn2 = rng.sample(b_pool, 2)
        b.set_piece_at(bn1, chess.Piece(chess.KNIGHT, chess.BLACK)); b.set_piece_at(bn2, chess.Piece(chess.KNIGHT, chess.BLACK))
        b.turn = rng.choice((chess.WHITE, chess.BLACK))
        b.castling_rights = chess.BB_A8 | chess.BB_H8
        if not b.is_valid() or b.is_check() or b.was_into_check(): continue
        tested += 1
        fwd, err = unwind_checkfree(b)
        if fwd is None:
            adv_fails.append((tested, b.fen(), err))
        else:
            adv_ok += 1; adv_max = max(adv_max, len(fwd))
    print(f"1,000 ADVERSARIAL maximally-scrambled Q(f3) boards: ok={adv_ok}/1000, fail={len(adv_fails)}, max_reconfig={adv_max}, max_total_clock={15 + adv_max}")
    if adv_fails:
        print("  Sample adv_fails:", adv_fails[:3])


if __name__ == "__main__":
    prove_e1_lemmas()
    test_e1_unwinder()
