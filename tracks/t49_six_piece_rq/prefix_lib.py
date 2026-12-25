#!/usr/bin/env python3
"""
SA-49 Self-Contained Universal FIDE-Verified Prefix Library (python-chess==2.0.0, NO -O).

Every generated prefix line is strictly verified to:
  1. Be 100% FIDE-legal from the standard initial array (halfmove_clock < 150, no 5-fold rep).
  2. Satisfy the exact Black-first starter-swap identity on move 1 (X2X4 == g1f3 X7X6 f3g1 X6X5 mirror).
  3. End with castling_rights == 0, ep_square is None, halfmove_clock <= 48, and LIVE material
     (never K-vs-K or monochrome-bishop-only dead material — SA-44 audit hardening).
"""
import chess
from collections import Counter, deque

assert __debug__, "Must run WITHOUT -O!"

W_BL_FILES = [2, 4, 0, 6]  # White promo on rank 8: light = a8(0), c8(2), e8(4), g8(6)
W_BD_FILES = [3, 5, 1, 7]  # White promo on rank 8: dark  = b8(1), d8(3), f8(5), h8(7)
B_BL_FILES = [3, 5, 1, 7]  # Black promo on rank 1: light = b1(1), d1(3), f1(5), h1(7)
B_BD_FILES = [2, 4, 0, 6]  # Black promo on rank 1: dark  = a1(0), c1(2), e1(4), g1(6)
ALL_FILES = [3, 4, 2, 5, 1, 6, 0, 7]


def knight_path(start_sq, target_sq, forbidden):
    if start_sq == target_sq:
        return [start_sq]
    q = deque([(start_sq, [start_sq])])
    vis = {start_sq}
    while q:
        u, path = q.popleft()
        ur, uf = divmod(u, 8)
        for dr, df in ((-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1)):
            nr, nf = ur + dr, uf + df
            if 0 <= nr < 8 and 0 <= nf < 8:
                v = nr * 8 + nf
                if v == target_sq:
                    return path + [v]
                if v not in vis and v not in forbidden:
                    vis.add(v)
                    q.append((v, path + [v]))
    return None


def is_dead_material(b: chess.Board) -> bool:
    n_other = 0
    b_mask = 0
    for sq, pc in b.piece_map().items():
        if pc.piece_type == chess.KING:
            continue
        if pc.piece_type == chess.BISHOP:
            b_mask |= 1 << (((sq >> 3) + (sq & 7)) & 1)
        else:
            n_other += 1
    return n_other == 0 and b_mask != 3


def verify_fide_game(moves):
    b = chess.Board()
    states = Counter()
    for u in moves:
        m = chess.Move.from_uci(u.lower())
        assert b.is_legal(m), f"Illegal {u} at {b.fen()}"
        b.push(m)
        assert b.halfmove_clock < 150, f"75-move breach: {b.halfmove_clock}"
        if b.halfmove_clock == 0:
            states.clear()
        key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
               b.occupied_co[chess.WHITE], b.turn, b.castling_rights, b.has_legal_en_passant())
        states[key] += 1
        assert states[key] < 5, "Fivefold repetition!"
    # Exact starter-swap verification
    f = moves[0][0]
    assert moves[0] == f + "2" + f + "4"
    a = chess.Board()
    a.push(chess.Move.from_uci(moves[0]))
    d = chess.Board()
    for u in ("g1f3", f + "7" + f + "6", "f3g1", f + "6" + f + "5"):
        m = chess.Move.from_uci(u)
        assert d.is_legal(m)
        d.push(m)
    dm = d.mirror()
    assert a.piece_map() == dm.piece_map() and a.turn == dm.turn and a.castling_rights == dm.castling_rights
    assert a.halfmove_clock == dm.halfmove_clock and not a.has_legal_en_passant() and not dm.has_legal_en_passant()
    assert not is_dead_material(b), f"Dead material endpoint: {b.fen()}"
    return b


def format_prefix_line(label, moves):
    b = chess.Board()
    toks = [label]
    for u in moves:
        m = chess.Move.from_uci(u.lower())
        assert b.is_legal(m)
        s = m.uci()
        if m.promotion:
            p = s[4].upper() if b.turn == chess.WHITE else s[4].lower()
            s = s[:4] + p
        toks.append(s)
        b.push(m)
    return " ".join(toks)


def strip_board_keep(keep_w_sqs, keep_b_sqs):
    """
    Strip starting board using Ng1 (White hunter) and Nb8 (Black hunter), preserving
    exact squares in keep_w_sqs (White) and keep_b_sqs (Black), then feeding both hunters
    to the opposing kings and clearing all castling rights!
    Note: do NOT include chess.G1 in keep_w_sqs or chess.B8 in keep_b_sqs (hunters!).
    Original White pieces available: A1(R), B1(N), C1(BD), D1(Q), F1(BL), H1(R), pawns a2..h2.
    Original Black pieces available: A8(r), C8(bL), D8(q), F8(bD), G8(n), H8(r), pawns a7..h7.
    """
    keep_w_sqs = set(keep_w_sqs)
    keep_b_sqs = set(keep_b_sqs)
    assert chess.G1 not in keep_w_sqs and chess.B8 not in keep_b_sqs
    first_f = next(f for f in (4, 3, 2, 5, 0, 7, 1, 6) if (8 + f) not in keep_w_sqs)
    b = chess.Board()
    moves = []

    def push(m):
        assert b.is_legal(m), f"Illegal {m.uci()} at {b.fen()}"
        b.push(m)
        moves.append(m.uci())

    fc = "abcdefgh"[first_f]
    push(chess.Move.from_uci(f"{fc}2{fc}4"))
    push(chess.Move.from_uci("b8a6"))
    push(chess.Move.from_uci("g1f3"))
    wk_h, bk_h = chess.F3, chess.A6
    rec = Counter()

    def targs(c):
        opp = not c
        ko = keep_b_sqs if c == chess.WHITE else keep_w_sqs
        oh = bk_h if c == chess.WHITE else wk_h
        return [sq for sq, pc in b.piece_map().items()
                if pc.color == opp and pc.piece_type != chess.KING and sq not in ko and sq != oh]

    for _ in range(420):
        c = b.turn
        h = wk_h if c == chess.WHITE else bk_h
        oh = bk_h if c == chess.WHITE else wk_h
        kown = keep_w_sqs if c == chess.WHITE else keep_b_sqs
        kopp = keep_b_sqs if c == chess.WHITE else keep_w_sqs
        ok_sq, opk = b.king(c), b.king(not c)
        if b.is_check():
            ch = next(m for m in b.legal_moves
                      if m.from_square in (ok_sq, h) and m.to_square not in kopp and m.to_square != oh)
            if ch.from_square == h:
                if c == chess.WHITE:
                    wk_h = ch.to_square
                else:
                    bk_h = ch.to_square
            push(ch)
            continue
        wt, bt = targs(chess.WHITE), targs(chess.BLACK)
        if not wt and not bt:
            break
        ts = wt if c == chess.WHITE else bt
        ch = None
        if ts:
            own_occ = b.occupied_co[c]
            opp_natt = {((opk >> 3) + dr) * 8 + ((opk & 7) + df)
                        for dr, df in ((-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1))
                        if 0 <= (opk >> 3) + dr < 8 and 0 <= (opk & 7) + df < 8}
            bf = {sq for sq in range(64) if (own_occ >> sq) & 1} | kopp | {oh, opk}
            for av in (True, False):
                bsc, bm = (999, 999), None
                for t in ts:
                    fb = set(bf) | (opp_natt if av else set())
                    fb.discard(t)
                    p = knight_path(h, t, fb)
                    if not p or len(p) < 2:
                        continue
                    m = chess.Move(h, p[1])
                    if not b.is_legal(m):
                        continue
                    b.push(m)
                    ok = not b.is_checkmate() and not b.is_stalemate()
                    if ok and b.is_check():
                        ok = any(em.from_square in (opk, oh) and em.to_square != m.to_square
                                 and em.to_square not in kown for em in b.legal_moves)
                    rep = rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                    b.pop()
                    if ok and rep < 2:
                        sc = (1 if (t in opp_natt and av) else 0, len(p), rep)
                        if sc < bsc:
                            bsc = sc
                            bm = m
                if bm:
                    ch = bm
                    break
        if ch is None:
            bsc = (999, 999)
            for m in b.legal_moves:
                if m.from_square not in (h, ok_sq) or m.to_square in kopp or m.to_square == oh or b.gives_check(m):
                    continue
                b.push(m)
                rep = rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                ok = not b.is_stalemate()
                b.pop()
                if ok and (rep, 0 if m.from_square == h else 1) < bsc:
                    bsc = (rep, 0 if m.from_square == h else 1)
                    ch = m
        assert ch is not None, f"Strip stuck at {b.fen()}"
        if ch.from_square == h:
            if c == chess.WHITE:
                wk_h = ch.to_square
            else:
                bk_h = ch.to_square
        push(ch)
        if b.halfmove_clock == 0:
            rec.clear()
        rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1

    # Feed both hunters to the enemy kings
    for _ in range(160):
        hw = wk_h is not None and b.piece_at(wk_h) == chess.Piece(chess.KNIGHT, chess.WHITE)
        hb = bk_h is not None and b.piece_at(bk_h) == chess.Piece(chess.KNIGHT, chess.BLACK)
        if not hw and not hb:
            break
        c = b.turn
        wk, bk = b.king(chess.WHITE), b.king(chess.BLACK)
        ch = None
        if c == chess.WHITE:
            if hb and chess.Move(wk, bk_h) in b.legal_moves:
                ch = chess.Move(wk, bk_h)
                bk_h = None
            elif hw:
                t2 = [((bk >> 3) + dr) * 8 + ((bk & 7) + df)
                      for dr in (-1, 0, 1) for df in (-1, 0, 1)
                      if (dr or df) and 0 <= (bk >> 3) + dr < 8 and 0 <= (bk & 7) + df < 8]
                t2 = [s for s in t2 if (b.piece_at(s) is None or s == wk_h)
                      and chess.square_distance(s, wk) > 1
                      and not any(s in b.attacks(ps) for ps in keep_w_sqs)]
                if wk_h not in t2:
                    fb = set(b.piece_map().keys()) - {wk_h}
                    bm, bl = None, 999
                    for t in t2:
                        p = knight_path(wk_h, t, fb)
                        if p and len(p) < bl:
                            m = chess.Move(wk_h, p[1])
                            if b.is_legal(m) and not b.gives_check(m):
                                bl = len(p)
                                bm = m
                    if bm:
                        ch = bm
                        wk_h = bm.to_square
            if ch is None:
                cands = [m for m in b.legal_moves
                         if m.from_square not in keep_w_sqs and m.to_square not in keep_b_sqs and not b.gives_check(m)]
                ch = min(cands, key=lambda m: (0 if m.from_square == wk else 1,
                                               chess.square_distance(m.to_square, bk_h) if hb else 0))
                if ch.from_square == wk_h:
                    wk_h = ch.to_square
        else:
            if hw and chess.Move(bk, wk_h) in b.legal_moves:
                ch = chess.Move(bk, wk_h)
                wk_h = None
            elif hb:
                t2 = [((wk >> 3) + dr) * 8 + ((wk & 7) + df)
                      for dr in (-1, 0, 1) for df in (-1, 0, 1)
                      if (dr or df) and 0 <= (wk >> 3) + dr < 8 and 0 <= (wk & 7) + df < 8]
                t2 = [s for s in t2 if (b.piece_at(s) is None or s == bk_h)
                      and chess.square_distance(s, bk) > 1
                      and not any(s in b.attacks(ps) for ps in keep_b_sqs)]
                if bk_h not in t2:
                    fb = set(b.piece_map().keys()) - {bk_h}
                    bm, bl = None, 999
                    for t in t2:
                        p = knight_path(bk_h, t, fb)
                        if p and len(p) < bl:
                            m = chess.Move(bk_h, p[1])
                            if b.is_legal(m) and not b.gives_check(m):
                                bl = len(p)
                                bm = m
                    if bm:
                        ch = bm
                        bk_h = bm.to_square
            if ch is None:
                cands = [m for m in b.legal_moves
                         if m.from_square not in keep_b_sqs and m.to_square not in keep_w_sqs and not b.gives_check(m)]
                ch = min(cands, key=lambda m: (0 if m.from_square == bk else 1,
                                               chess.square_distance(m.to_square, wk_h) if hw else 0))
                if ch.from_square == bk_h:
                    bk_h = ch.to_square
        push(ch)

    # Ensure all castling rights are cleared cleanly!
    for _ in range(12):
        if b.castling_rights == 0:
            break
        c = b.turn
        k_sq = b.king(c)
        # Prefer moving king if it still has castling rights
        has_cr = bool(b.castling_rights & (chess.BB_RANK_1 if c == chess.WHITE else chess.BB_RANK_8))
        ch = None
        if has_cr:
            for m in b.legal_moves:
                if m.from_square == k_sq and not b.is_capture(m) and not b.gives_check(m):
                    b.push(m)
                    ok = not b.is_stalemate()
                    b.pop()
                    if ok:
                        ch = m
                        break
        if ch is None:
            for m in b.legal_moves:
                if m.from_square in keep_w_sqs or m.from_square in keep_b_sqs:
                    continue
                if not b.is_capture(m) and not b.gives_check(m):
                    b.push(m)
                    ok = not b.is_stalemate()
                    b.pop()
                    if ok:
                        ch = m
                        break
        if ch is None:
            # Move any non-pawn non-capture
            for m in b.legal_moves:
                pc = b.piece_at(m.from_square)
                if pc and pc.piece_type != chess.PAWN and not b.is_capture(m) and not b.gives_check(m):
                    b.push(m)
                    ok = not b.is_stalemate()
                    b.pop()
                    if ok:
                        ch = m
                        break
        assert ch is not None, f"Cannot clear castling rights at {b.fen()}"
        push(ch)
    assert b.castling_rights == 0, f"Castling rights remained: {b.fen()}"
    return moves, b


def extend_promotions_and_ops(base_moves, promo_plan, pawn_ops=None):
    """
    promo_plan: list of (color, file, promo_char_lower, is_sac_bool)
    pawn_ops: list of ('cap', color, from_sq, to_sq) or ('push', color, from_sq, to_sq)
              For ('cap', color, from_sq, to_sq), routes an enemy sac knight onto to_sq,
              then color plays from_sq x to_sq!
    """
    b = chess.Board()
    moves = list(base_moves)
    for u in moves:
        b.push(chess.Move.from_uci(u))

    tasks = []
    promo_sqs = set()
    for item in promo_plan:
        c, fl, pch = item[0], item[1], item[2]
        is_sac = item[3] if len(item) > 3 else False
        sq = (8 + fl) if c == chess.WHITE else (48 + fl)
        assert b.piece_at(sq) == chess.Piece(chess.PAWN, c), f"Missing pawn at {sq} in {b.fen()}"
        tasks.append([c, sq, pch, is_sac])
        promo_sqs.add(sq)

    kept_pawns = {sq for sq, pc in b.piece_map().items() if pc.piece_type == chess.PAWN and sq not in promo_sqs}
    promo_files = {item[1] for item in promo_plan}
    sac_knights = {chess.WHITE: set(), chess.BLACK: set()}
    states = Counter()

    def opp_has_safe_move(color_just_moved):
        opp_kept = {sq for sq in kept_pawns if b.piece_at(sq) and b.piece_at(sq).color != color_just_moved}
        for em in b.legal_moves:
            if em.from_square in opp_kept or b.is_capture(em):
                continue
            return True
        return False

    # Phase A: Straight-file promotions
    for _ in range(380):
        if not tasks and not b.has_legal_en_passant():
            break
        color = b.turn
        own_k = b.king(color)
        chosen = None
        for t in [x for x in tasks if x[0] == color]:
            sq = t[1]
            step_sq = sq + (8 if color == chess.WHITE else -8)
            is_promo = (step_sq >= 56 or step_sq < 8)
            m = chess.Move(sq, step_sq, promotion=chess.Piece.from_symbol(t[2]).piece_type if is_promo else None)
            if b.is_legal(m):
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate() and opp_has_safe_move(color)
                b.pop()
                if ok:
                    chosen = m
                    if is_promo:
                        tasks.remove(t)
                        if t[3]:
                            sac_knights[color].add(step_sq)
                    else:
                        t[1] = step_sq
                    break
        if chosen is None:
            blocking_sqs = set()
            for t in tasks:
                tc, tsq = t[0], t[1]
                s = tsq + (8 if tc == chess.WHITE else -8)
                while 0 <= s < 64:
                    blocking_sqs.add(s)
                    s += (8 if tc == chess.WHITE else -8)
            best_sc = (999, 999, 999, 999, 999)
            for m in b.legal_moves:
                if m.from_square in kept_pawns or any(m.from_square == t[1] for t in tasks) or b.is_capture(m):
                    continue
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate() and opp_has_safe_move(color)
                key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                rep = states[key]
                b.pop()
                if not ok:
                    continue
                to_r, to_f = divmod(m.to_square, 8)
                evac_blk = 0 if (m.from_square in blocking_sqs) else 1
                to_blk = 1 if m.to_square in blocking_sqs else 0
                on_pf = 1 if to_f in promo_files else 0
                give_chk = 1 if b.gives_check(m) else 0
                is_king = 0 if m.from_square == own_k else 1
                edge_dist = abs(2 * to_r - 7)
                sc = (give_chk, rep, evac_blk, to_blk, on_pf * 30 + (edge_dist if is_king == 0 else (15 + edge_dist)))
                if sc < best_sc:
                    best_sc = sc
                    chosen = m
            if chosen and chosen.from_square in sac_knights[color]:
                sac_knights[color].remove(chosen.from_square)
                sac_knights[color].add(chosen.to_square)
        assert chosen is not None, f"Promo stuck {b.fen()} tasks={tasks}"
        b.push(chosen)
        moves.append(chosen.uci())
        if b.halfmove_clock == 0:
            states.clear()
        states[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
    assert not tasks, f"Unfinished promo tasks: {tasks}"

    # Phase B: Pawn pushes & captures (for doubled/tripled pawns or passed pawns!)
    if pawn_ops:
        for op in pawn_ops:
            kind, pcol, fsq, tsq = op
            if kind == 'push':
                done = False
                for _ in range(50):
                    if b.turn == pcol:
                        m = chess.Move(fsq, tsq)
                        if b.is_legal(m):
                            b.push(m)
                            moves.append(m.uci())
                            kept_pawns.discard(fsq)
                            kept_pawns.add(tsq)
                            done = True
                            break
                    c = b.turn
                    ch = None
                    for m in b.legal_moves:
                        if m.from_square in kept_pawns or b.is_capture(m) or m.to_square == tsq or b.gives_check(m):
                            continue
                        b.push(m)
                        ok = not b.is_stalemate()
                        b.pop()
                        if not ok:
                            continue
                        if m.from_square == tsq:
                            ch = m
                            break
                        if ch is None:
                            ch = m
                    assert ch is not None, f"Push wait stuck {b.fen()}"
                    if ch.from_square in sac_knights[c]:
                        sac_knights[c].remove(ch.from_square)
                        sac_knights[c].add(ch.to_square)
                    b.push(ch)
                    moves.append(ch.uci())
                assert done, f"Push {op} failed at {b.fen()}"
            else:
                # ('cap', pcol, fsq, tsq): enemy sac knight routes to tsq, then pcol captures fsq x tsq!
                sac_col = not pcol
                assert sac_knights[sac_col], f"No sac knight for {op} at {b.fen()}"
                sk = next(iter(sac_knights[sac_col]))
                done_cap = False
                cap_st = Counter()
                for _ in range(80):
                    if b.turn == pcol and sk == tsq:
                        m = chess.Move(fsq, tsq)
                        if b.is_legal(m):
                            b.push(m)
                            moves.append(m.uci())
                            sac_knights[sac_col].remove(sk)
                            kept_pawns.discard(fsq)
                            kept_pawns.add(tsq)
                            done_cap = True
                            break
                    c = b.turn
                    ch = None
                    if c == sac_col and sk != tsq:
                        fb = (set(b.piece_map().keys()) - {sk}) | {b.king(pcol)}
                        # Also avoid squares attacked by enemy king or kept_pawns
                        p = knight_path(sk, tsq, fb)
                        if p and len(p) >= 2:
                            cand_m = chess.Move(sk, p[1])
                            if b.is_legal(cand_m) and not b.is_capture(cand_m) and not b.gives_check(cand_m):
                                b.push(cand_m)
                                ok = not b.is_stalemate()
                                b.pop()
                                if ok:
                                    ch = cand_m
                                    sk = cand_m.to_square
                    if ch is None:
                        bsc = (999, 999, 999)
                        for m in b.legal_moves:
                            if m.from_square in kept_pawns or b.is_capture(m):
                                continue
                            if c == sac_col and sk == tsq and m.from_square == sk:
                                continue
                            if m.to_square == tsq and not (c == sac_col and m.from_square == sk):
                                continue
                            b.push(m)
                            ok = not b.is_stalemate() and not b.is_checkmate()
                            rep = cap_st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                            b.pop()
                            if not ok:
                                continue
                            evac = 0 if m.from_square == tsq else 1
                            chk = 1 if b.gives_check(m) else 0
                            sc = (chk, rep, evac)
                            if sc < bsc:
                                bsc = sc
                                ch = m
                    assert ch is not None, f"Cap wait stuck {b.fen()} for {op}"
                    if ch.from_square in sac_knights[c]:
                        sac_knights[c].remove(ch.from_square)
                        sac_knights[c].add(ch.to_square)
                        if c == sac_col and ch.from_square == sk:
                            sk = ch.to_square
                    elif c == sac_col and ch.from_square == sk:
                        sk = ch.to_square
                    b.push(ch)
                    moves.append(ch.uci())
                    cap_st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
                assert done_cap, f"Cap {op} failed at {b.fen()}"

    # Phase C: Clean parking — keep White pieces/kings mobile & open, tuck Black heavy sliders (q, r)
    # onto corners/edges (so they don't slice the center of the board into check walls!), clock <= 40!
    for _ in range(14):
        if b.halfmove_clock >= 36:
            break
        if not b.has_legal_en_passant():
            bad_w = [sq for sq, pc in b.piece_map().items()
                     if pc.color == chess.WHITE and pc.piece_type != chess.PAWN and (sq >> 3) in (0, 7)]
            bad_bq = [sq for sq, pc in b.piece_map().items()
                      if pc.color == chess.BLACK and pc.piece_type in (chess.QUEEN, chess.ROOK)
                      and 1 <= (sq >> 3) <= 6 and 1 <= (sq & 7) <= 6]
            if not bad_w and not bad_bq:
                break
        best_m = None
        best_sc = (999, 999, 999)
        for m in b.legal_moves:
            if m.from_square in kept_pawns or b.is_capture(m) or b.gives_check(m):
                continue
            b.push(m)
            ok = not b.is_stalemate() and not b.has_legal_en_passant()
            b.pop()
            if not ok:
                continue
            pc = b.piece_at(m.from_square)
            fr, ff = divmod(m.from_square, 8)
            tr, tf = divmod(m.to_square, 8)
            if pc.color == chess.BLACK and pc.piece_type in (chess.QUEEN, chess.ROOK):
                # Pull Black Q/R to the corner/edge (minimizing distance to a8 or a1!)
                was_in = 0 if (1 <= fr <= 6 and 1 <= ff <= 6) else 1
                now_edge = 0 if (tr in (0, 7) or tf in (0, 7)) else 1
                corner_d = min(tr + tf, (7 - tr) + tf)
                sc = (was_in, now_edge, corner_d)
            else:
                leave_edge = 0 if (fr in (0, 7) and tr not in (0, 7)) else 1
                sc = (leave_edge, abs(2 * tr - 7) + abs(2 * tf - 7), 0)
            if sc < best_sc:
                best_sc = sc
                best_m = m
        if best_m is None:
            break
        b.push(best_m)
        moves.append(best_m.uci())

    assert b.castling_rights == 0 and b.ep_square is None and b.halfmove_clock <= 48
    return moves, b


def scatter_variants(moves, label, n_variants=2):
    """Create n_variants scattered copies of a verified prefix (different quadrants/ranks) for instant Stage-1 routing!"""
    out = []
    # Target anchor preferences for kings/sliders: variant 0 -> center/east, variant 1 -> north-west, variant 2 -> south-east
    targets = [(4, 5), (5, 2), (2, 5)]
    for vi in range(min(n_variants, len(targets))):
        tr_pref, tf_pref = targets[vi]
        b = chess.Board()
        mvs = list(moves)
        for u in mvs:
            b.push(chess.Move.from_uci(u))
        pawn_sqs = {sq for sq, pc in b.piece_map().items() if pc.piece_type == chess.PAWN}
        seen = set()
        for step in range(8):
            if b.halfmove_clock >= 42:
                break
            best_m, best_sc = None, (999, 999)
            for m in b.legal_moves:
                if m.from_square in pawn_sqs or b.is_capture(m) or b.gives_check(m):
                    continue
                b.push(m)
                ok = not b.is_stalemate() and not b.has_legal_en_passant()
                key = (b.occupied, b.turn)
                b.pop()
                if not ok or key in seen:
                    continue
                r, f = divmod(m.to_square, 8)
                d = abs(r - tr_pref) + abs(f - tf_pref) + (step & 1)
                if (d, m.to_square) < best_sc:
                    best_sc = (d, m.to_square)
                    best_m = m
            if best_m is None:
                break
            b.push(best_m)
            seen.add((b.occupied, b.turn))
            mvs.append(best_m.uci())
        try:
            vb = verify_fide_game(mvs)
            if vb.halfmove_clock <= 48 and vb.castling_rights == 0 and vb.ep_square is None:
                out.append(format_prefix_line(f"{label}_s{vi}", mvs))
        except Exception:
            pass
    return out
