#!/usr/bin/env python3
"""
Exact exhaustive retrograde BFS verifier for full-state (V_leg) checkmate vampire seeds.
Runs on RunPod (Python 3 + python-chess 2.1.0, assertions enabled).
"""
assert __debug__, "Assertions MUST be enabled (no -O)"

import chess
from collections import deque

W_INNER = {chess.B2, chess.C2, chess.D2, chess.E2, chess.G2}
B_INNER = {chess.B7, chess.C7, chess.D7, chess.E7, chess.G7}

def sq_color(sq: int) -> int:
    return (chess.square_file(sq) + chess.square_rank(sq)) & 1

def build_w_reg1():
    A_OPT = [(chess.A2, 0), (chess.A3, 0), (chess.B3, 1), (chess.C4, 2)]
    F_OPT = [(chess.F2, 0), (chess.F3, 0), (chess.E3, 1), (chess.G3, 1), (chess.D4, 2)]
    H_OPT = [(chess.H2, 0), (chess.H3, 0), (chess.G3, 1), (chess.F4, 2)]
    m = {}
    for a, ca in A_OPT:
        for f, cf in F_OPT:
            for h, ch in H_OPT:
                if ca + cf + ch <= 2 and len({a, f, h}) == 3:
                    m[frozenset({a, f, h})] = (a, f, h, ca + cf + ch)
    assert len(m) == 44
    return m

W_REG1 = build_w_reg1()
B_REG1 = {
    frozenset(sq ^ 56 for sq in k): (a ^ 56, f ^ 56, h ^ 56, c)
    for k, (a, f, h, c) in W_REG1.items()
}

def in_C_ext_reg1(b: chess.Board) -> bool:
    if b.castling_rights == 0 or b.ep_square is not None:
        return False
    wp = set(b.pieces(chess.PAWN, chess.WHITE))
    bp = set(b.pieces(chess.PAWN, chess.BLACK))
    if not W_INNER.issubset(wp) or not B_INNER.issubset(bp):
        return False
    wo = frozenset(wp - W_INNER)
    bo = frozenset(bp - B_INNER)
    if wo not in W_REG1 or bo not in B_REG1:
        return False
    wa, wf, wh, kw = W_REG1[wo]
    ba, bf, bh, kb = B_REG1[bo]
    wn = len(b.pieces(chess.KNIGHT, chess.WHITE))
    bn = len(b.pieces(chess.KNIGHT, chess.BLACK))
    if kw != 2 - bn or kb != 2 - wn:
        return False
    wb = set(b.pieces(chess.BISHOP, chess.WHITE))
    bb = set(b.pieces(chess.BISHOP, chess.BLACK))
    if chess.C1 not in wb or not wb.issubset({chess.C1, chess.F1}):
        return False
    if chess.C8 not in bb or not bb.issubset({chess.C8, chess.F8}):
        return False
    bf1 = chess.F1 in wb
    bf8 = chess.F8 in bb
    wq = set(b.pieces(chess.QUEEN, chess.WHITE))
    bq = set(b.pieces(chess.QUEEN, chess.BLACK))
    if not wq.issubset({chess.D1}) or not bq.issubset({chess.D8}):
        return False
    qd1 = chess.D1 in wq
    qd8 = chess.D8 in bq
    wr = set(b.pieces(chess.ROOK, chess.WHITE))
    br = set(b.pieces(chess.ROOK, chess.BLACK))
    if len(wr) != 2 or len(br) != 2:
        return False
    wk = b.king(chess.WHITE)
    bk = b.king(chess.BLACK)
    cr = b.castling_rights
    WK = bool(cr & chess.BB_H1)
    WQ = bool(cr & chess.BB_A1)
    BK = bool(cr & chess.BB_H8)
    BQ = bool(cr & chess.BB_A8)
    if wf != chess.F2 and not (WK or WQ):
        return False
    if WK or WQ:
        if wk != chess.E1:
            return False
    else:
        if not bf1 or wk not in {chess.E1, chess.D1} or (wk == chess.D1 and qd1):
            return False
    if bf != chess.F7 and not (BK or BQ):
        return False
    if BK or BQ:
        if bk != chess.E8:
            return False
    else:
        if not bf8 or bk not in {chess.E8, chess.D8} or (bk == chess.D8 and qd8):
            return False
    if not bf1 and not WK:
        return False
    if not bf8 and not BK:
        return False
    knights = set(b.pieces(chess.KNIGHT, chess.WHITE)) | set(b.pieces(chess.KNIGHT, chess.BLACK))
    if not WQ and wa == chess.B3 and chess.A1 in knights:
        ra1_ok = {chess.B1}
    elif wa not in {chess.A2, chess.A3}:
        if not WQ:
            return False
        ra1_ok = {chess.A1}
    elif WQ:
        ra1_ok = {chess.A1}
    elif wa == chess.A2:
        ra1_ok = {chess.A1, chess.B1}
    else:
        ra1_ok = {chess.A1, chess.B1, chess.A2}
    if not WK and wh == chess.G3 and wf == chess.F2 and bf1 and chess.H1 in knights:
        rh1_ok = {chess.G1}
    elif wh not in {chess.H2, chess.H3}:
        if not WK:
            return False
        rh1_ok = {chess.H1}
    elif WK:
        rh1_ok = {chess.H1}
    elif wh == chess.H2:
        rh1_ok = {chess.H1, chess.G1}
    else:
        rh1_ok = {chess.H1, chess.G1, chess.H2}
    if len(wr & ra1_ok) != 1 or len(wr & rh1_ok) != 1 or not wr.issubset(ra1_ok | rh1_ok):
        return False
    if not BQ and ba == chess.B6 and chess.A8 in knights:
        ra8_ok = {chess.B8}
    elif ba not in {chess.A7, chess.A6}:
        if not BQ:
            return False
        ra8_ok = {chess.A8}
    elif BQ:
        ra8_ok = {chess.A8}
    elif ba == chess.A7:
        ra8_ok = {chess.A8, chess.B8}
    else:
        ra8_ok = {chess.A8, chess.B8, chess.A7}
    if not BK and bh == chess.G6 and bf == chess.F7 and bf8 and chess.H8 in knights:
        rh8_ok = {chess.G8}
    elif bh not in {chess.H7, chess.H6}:
        if not BK:
            return False
        rh8_ok = {chess.H8}
    elif BK:
        rh8_ok = {chess.H8}
    elif bh == chess.H7:
        rh8_ok = {chess.H8, chess.G8}
    else:
        rh8_ok = {chess.H8, chess.G8, chess.H7}
    if len(br & ra8_ok) != 1 or len(br & rh8_ok) != 1 or not br.issubset(ra8_ok | rh8_ok):
        return False
    if b.is_attacked_by(b.turn, b.king(not b.turn)):
        return False
    return True

def phi_ext_exact(b: chess.Board) -> int:
    """Verbatim port of P1 verify_c1_c2.cpp phi_ext()."""
    s = 0
    ROOK_SHIFTED = {
        chess.B1, chess.A2, chess.G1, chess.H2,
        chess.B8, chess.A7, chess.G8, chess.H7,
    }
    for sq in b.pieces(chess.ROOK, chess.WHITE) | b.pieces(chess.ROOK, chess.BLACK):
        if sq in ROOK_SHIFTED:
            s ^= 1
    if b.king(chess.WHITE) == chess.D1:
        s ^= 1
    if b.king(chess.BLACK) == chess.D8:
        s ^= 1
    for sq in b.pieces(chess.PAWN, chess.WHITE):
        s ^= (chess.square_rank(sq) - 1) & 1
    for sq in b.pieces(chess.PAWN, chess.BLACK):
        s ^= (6 - chess.square_rank(sq)) & 1
    for sq in b.pieces(chess.KNIGHT, chess.WHITE) | b.pieces(chess.KNIGHT, chess.BLACK):
        s ^= sq_color(sq)
    bp = b.pieces(chess.PAWN, chess.BLACK)
    if chess.E6 in bp:
        s ^= 1
    if chess.G6 in bp:
        s ^= 1
    wp = b.pieces(chess.PAWN, chess.WHITE)
    if chess.B3 in wp:
        s ^= 1
    if b.turn == chess.BLACK:
        s ^= 1
    return s & 1

def retro_bfs(fen: str, label: str, max_nodes: int = 50000):
    start = chess.Board(fen)
    assert start.is_valid(), f"Invalid FEN: {fen}"
    assert start.is_checkmate(), f"Not checkmate: {fen}"
    assert len(start.pieces(chess.PAWN, chess.WHITE)) + len(start.pieces(chess.PAWN, chess.BLACK)) == 16

    s0 = chess.Board()
    init_counts = {
        (c, pt): len(s0.pieces(pt, c))
        for c in (chess.WHITE, chess.BLACK)
        for pt in (chess.PAWN, chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN)
    }

    def get_missing(b: chess.Board):
        miss = []
        for c in (chess.WHITE, chess.BLACK):
            for pt in (chess.PAWN, chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN):
                d = init_counts[(c, pt)] - len(b.pieces(pt, c))
                assert d >= 0
                if d > 0:
                    miss.append((c, pt, d))
        return miss

    def min_pawn_caps(b: chess.Board, color: bool) -> int:
        files = sorted(chess.square_file(sq) for sq in b.pieces(chess.PAWN, color))
        assert len(files) == 8
        return sum(abs(files[i] - i) for i in range(8))

    def static_reachable_ok(b: chess.Board) -> bool:
        # 100% sound necessary conditions for 16-pawn positions (0 promotions possible!):
        # (1) Pawn-file capture lower bound
        mw = 16 - b.occupied_co[chess.WHITE].bit_count()
        mb = 16 - b.occupied_co[chess.BLACK].bit_count()
        if mb < min_pawn_caps(b, chess.WHITE) or mw < min_pawn_caps(b, chess.BLACK):
            return False
        # (2) Home-pawn slider-cage invariant (with 8 pawns per side, 0 promotions -> sliders start at home!)
        wp = b.pieces(chess.PAWN, chess.WHITE)
        bp = b.pieces(chess.PAWN, chess.BLACK)
        if (chess.C2 in wp and chess.D2 in wp and chess.E2 in wp):
            wq = b.pieces(chess.QUEEN, chess.WHITE)
            if wq and wq != chess.BB_D1: return False
        if (chess.B2 in wp and chess.D2 in wp):
            wb = b.pieces(chess.BISHOP, chess.WHITE)
            # light/dark: Bc1 is dark (C1). If any dark-squared white bishop sits off C1, impossible!
            if (wb & chess.BB_DARK_SQUARES) & ~chess.BB_C1: return False
        if (chess.E2 in wp and chess.G2 in wp):
            wb = b.pieces(chess.BISHOP, chess.WHITE)
            if (wb & chess.BB_LIGHT_SQUARES) & ~chess.BB_F1: return False
        if (chess.C7 in bp and chess.D7 in bp and chess.E7 in bp):
            bq = b.pieces(chess.QUEEN, chess.BLACK)
            if bq and bq != chess.BB_D8: return False
        if (chess.B7 in bp and chess.D7 in bp):
            bb = b.pieces(chess.BISHOP, chess.BLACK)
            if (bb & chess.BB_LIGHT_SQUARES) & ~chess.BB_C8: return False
        if (chess.E7 in bp and chess.G7 in bp):
            bb = b.pieces(chess.BISHOP, chess.BLACK)
            if (bb & chess.BB_DARK_SQUARES) & ~chess.BB_F8: return False
        return True

    def key(b: chess.Board):
        return (b.board_fen(), b.turn, b.castling_rights)

    visited = {key(start): 0}
    q = deque([(start, 0)])
    cext_entries = {}
    dead_ends = 0
    max_d = 0

    while q:
        b, d = q.popleft()
        if d > max_d:
            max_d = d
        if in_C_ext_reg1(b):
            ph = phi_ext_exact(b)
            cext_entries[key(b)] = (b.fen(), ph, d)
            continue

        mover = not b.turn
        opp = b.turn
        miss = get_missing(b)
        opp_missing_pts = [pt for (c, pt, cnt) in miss if c == opp]
        preds = []

        def add_with_cr_supersets(u: chess.Board, m: chess.Move):
            if not static_reachable_ok(u):
                return
            geom_cr = 0
            if u.piece_at(chess.E1) == chess.Piece(chess.KING, chess.WHITE):
                if u.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE):
                    geom_cr |= chess.BB_H1
                if u.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE):
                    geom_cr |= chess.BB_A1
            if u.piece_at(chess.E8) == chess.Piece(chess.KING, chess.BLACK):
                if u.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK):
                    geom_cr |= chess.BB_H8
                if u.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK):
                    geom_cr |= chess.BB_A8
            if (geom_cr & b.castling_rights) != b.castling_rights:
                return
            extra = geom_cr & ~b.castling_rights
            sub = extra
            while True:
                cr_u = b.castling_rights | sub
                u.castling_rights = cr_u
                u.ep_square = None
                if not u.is_attacked_by(mover, u.king(opp)):
                    if m in u.legal_moves:
                        u2 = u.copy(stack=False)
                        u2.push(m)
                        if (
                            u2.board_fen() == b.board_fen()
                            and u2.turn == b.turn
                            and u2.castling_rights == b.castling_rights
                        ):
                            preds.append(u.copy(stack=False))
                if sub == 0:
                    break
                sub = (sub - 1) & extra

        for to_sq, piece in b.piece_map().items():
            if piece.color != mover:
                continue
            pt = piece.piece_type
            from_sqs = []
            if pt == chess.PAWN:
                r = chess.square_rank(to_sq)
                f = chess.square_file(to_sq)
                step = 1 if mover == chess.WHITE else -1
                r1 = r - step
                if 1 <= r1 <= 6:
                    sq1 = chess.square(f, r1)
                    if b.piece_at(sq1) is None:
                        from_sqs.append((sq1, False))
                        if (mover == chess.WHITE and r == 3) or (mover == chess.BLACK and r == 4):
                            sq2 = chess.square(f, r - 2 * step)
                            if b.piece_at(sq2) is None:
                                from_sqs.append((sq2, False))
                if opp_missing_pts and 1 <= r1 <= 6:
                    for df in (-1, 1):
                        if 0 <= f + df <= 7:
                            sqc = chess.square(f + df, r1)
                            if b.piece_at(sqc) is None:
                                from_sqs.append((sqc, True))
            elif pt == chess.KNIGHT:
                for sq in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[to_sq]):
                    if b.piece_at(sq) is None:
                        from_sqs.append((sq, None))
            elif pt == chess.KING:
                for sq in chess.SquareSet(chess.BB_KING_ATTACKS[to_sq]):
                    if b.piece_at(sq) is None:
                        from_sqs.append((sq, None))
                # Castling retractions
                if mover == chess.WHITE and to_sq == chess.G1 and b.piece_at(chess.F1) == chess.Piece(chess.ROOK, chess.WHITE) and b.piece_at(chess.E1) is None and b.piece_at(chess.H1) is None:
                    u = b.copy(stack=False)
                    u.remove_piece_at(chess.G1); u.remove_piece_at(chess.F1)
                    u.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
                    u.set_piece_at(chess.H1, chess.Piece(chess.ROOK, chess.WHITE))
                    u.turn = mover
                    add_with_cr_supersets(u, chess.Move(chess.E1, chess.G1))
                if mover == chess.WHITE and to_sq == chess.C1 and b.piece_at(chess.D1) == chess.Piece(chess.ROOK, chess.WHITE) and b.piece_at(chess.E1) is None and b.piece_at(chess.A1) is None and b.piece_at(chess.B1) is None:
                    u = b.copy(stack=False)
                    u.remove_piece_at(chess.C1); u.remove_piece_at(chess.D1)
                    u.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
                    u.set_piece_at(chess.A1, chess.Piece(chess.ROOK, chess.WHITE))
                    u.turn = mover
                    add_with_cr_supersets(u, chess.Move(chess.E1, chess.C1))
                if mover == chess.BLACK and to_sq == chess.G8 and b.piece_at(chess.F8) == chess.Piece(chess.ROOK, chess.BLACK) and b.piece_at(chess.E8) is None and b.piece_at(chess.H8) is None:
                    u = b.copy(stack=False)
                    u.remove_piece_at(chess.G8); u.remove_piece_at(chess.F8)
                    u.set_piece_at(chess.E8, chess.Piece(chess.KING, chess.BLACK))
                    u.set_piece_at(chess.H8, chess.Piece(chess.ROOK, chess.BLACK))
                    u.turn = mover
                    add_with_cr_supersets(u, chess.Move(chess.E8, chess.G8))
                if mover == chess.BLACK and to_sq == chess.C8 and b.piece_at(chess.D8) == chess.Piece(chess.ROOK, chess.BLACK) and b.piece_at(chess.E8) is None and b.piece_at(chess.A8) is None and b.piece_at(chess.B8) is None:
                    u = b.copy(stack=False)
                    u.remove_piece_at(chess.C8); u.remove_piece_at(chess.D8)
                    u.set_piece_at(chess.E8, chess.Piece(chess.KING, chess.BLACK))
                    u.set_piece_at(chess.A8, chess.Piece(chess.ROOK, chess.BLACK))
                    u.turn = mover
                    add_with_cr_supersets(u, chess.Move(chess.E8, chess.C8))
            else:
                dirs = []
                if pt in (chess.BISHOP, chess.QUEEN):
                    dirs += [(-1, -1), (-1, 1), (1, -1), (1, 1)]
                if pt in (chess.ROOK, chess.QUEEN):
                    dirs += [(-1, 0), (1, 0), (0, -1), (0, 1)]
                f0, r0 = chess.square_file(to_sq), chess.square_rank(to_sq)
                for df, dr in dirs:
                    f, r = f0 + df, r0 + dr
                    while 0 <= f <= 7 and 0 <= r <= 7:
                        sq = chess.square(f, r)
                        if b.piece_at(sq) is not None:
                            break
                        from_sqs.append((sq, None))
                        f += df
                        r += dr

            for from_sq, cap_mode in from_sqs:
                if cap_mode is False or cap_mode is None:
                    u = b.copy(stack=False)
                    u.remove_piece_at(to_sq)
                    u.set_piece_at(from_sq, piece)
                    u.turn = mover
                    add_with_cr_supersets(u, chess.Move(from_sq, to_sq))
                if (cap_mode is True or cap_mode is None) and opp_missing_pts:
                    for cap_pt in opp_missing_pts:
                        if cap_pt == chess.PAWN and chess.square_rank(to_sq) in (0, 7):
                            continue
                        u = b.copy(stack=False)
                        u.set_piece_at(from_sq, piece)
                        u.set_piece_at(to_sq, chess.Piece(cap_pt, opp))
                        u.turn = mover
                        add_with_cr_supersets(u, chess.Move(from_sq, to_sq))

        if not preds:
            dead_ends += 1
        for u in preds:
            ku = key(u)
            if ku not in visited:
                visited[ku] = d + 1
                q.append((u, d + 1))
                if len(visited) > max_nodes:
                    print(f"[{label}] ABORT: >{max_nodes} states! cext_entries so far: {len(cext_entries)}, phis: {set(v[1] for v in cext_entries.values())}")
                    return

    phis = set(v[1] for v in cext_entries.values())
    print(f"=== {label} ===")
    print(f"  FEN: {fen}")
    print(f"  Total retro states: {len(visited)}, max depth: {max_d}, dead ends: {dead_ends}")
    print(f"  C_ext entry points: {len(cext_entries)}, distinct phi_ext values: {phis}")
    for k, (efen, ph, ed) in list(cext_entries.items())[:5]:
        print(f"    entry (d={ed}, phi={ph}): {efen}")

if __name__ == "__main__":
    retro_bfs("r1bqkb1r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1KB1R b Kkq - 0 1", "M_VAMP_31 (31p/16p, 21p)")
    retro_bfs("Nrb1kb1r/pp1ppppp/1pn5/8/8/4nPqP/PPPPP1P1/R1BQKB1R w KQk - 0 1", "M_B_VAMP_31 (31p/16p, 20p)")
    retro_bfs("r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq - 0 1", "M_KQKQ_30 (30p/16p, cr=KQkq, 24p)")
    retro_bfs("r1bqkb1r/ppppp1p1/5pQp/8/1N6/1PP5/NPP1PPPP/R1B1KB1R b KQkq - 0 1", "tau(M_KQKQ_30) (30p/16p, cr=KQkq, SHOULD BE phi={1}!)")
