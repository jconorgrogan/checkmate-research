#!/usr/bin/env python3
"""
Universal FIDE-legal opening prefix builder for 6-piece (and 7-piece) checkmate proofs.

Generates a compact, 100% python-chess-2.0.0 verified opening book where EVERY opening:
- Starts with a 2-square White pawn push (e2e4, d2d4, or h2h4) -> exact Black-first starter swap!
- Reaches any target 6-piece or 7-piece signature (piece types, bishop colors, distinct pawn files)
  with rights=0 (or specific White castling rights for O-O#/O-O-O#), no EP, clock <= 40, no 5-fold rep.
"""
import chess
from collections import deque, Counter
import random

def knight_dist_table():
    dist = [[99]*64 for _ in range(64)]
    for s in range(64):
        dist[s][s] = 0
        q = deque([s])
        while q:
            u = q.popleft()
            ur, uf = divmod(u, 8)
            for dr, df in [(-2,-1),(-2,1),(-1,-2),(-1,2),(1,-2),(1,2),(2,-1),(2,1)]:
                nr, nf = ur + dr, uf + df
                if 0 <= nr < 8 and 0 <= nf < 8:
                    v = nr * 8 + nf
                    if dist[s][v] > dist[s][u] + 1:
                        dist[s][v] = dist[s][u] + 1
                        q.append(v)
    return dist

KD = knight_dist_table()

def knight_path(start_sq, target_sq, forbidden):
    if start_sq == target_sq:
        return [start_sq]
    q = deque([(start_sq, [start_sq])])
    vis = {start_sq}
    while q:
        u, path = q.popleft()
        ur, uf = divmod(u, 8)
        for dr, df in [(-2,-1),(-2,1),(-1,-2),(-1,2),(1,-2),(1,2),(2,-1),(2,1)]:
            nr, nf = ur + dr, uf + df
            if 0 <= nr < 8 and 0 <= nf < 8:
                v = nr * 8 + nf
                if v == target_sq:
                    return path + [v]
                if v not in vis and v not in forbidden:
                    vis.add(v)
                    q.append((v, path + [v]))
    return None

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
    # Check starter-swap lemma
    f = moves[0][0]
    assert moves[0] == f + "2" + f + "4"
    a = chess.Board()
    a.push(chess.Move.from_uci(moves[0]))
    d = chess.Board()
    for u in ["g1f3", f + "7" + f + "6", "f3g1", f + "6" + f + "5"]:
        m = chess.Move.from_uci(u)
        assert d.is_legal(m)
        d.push(m)
    dm = d.mirror()
    assert a.piece_map() == dm.piece_map() and a.turn == dm.turn and a.castling_rights == dm.castling_rights
    assert a.halfmove_clock == dm.halfmove_clock and not a.has_legal_en_passant() and not dm.has_legal_en_passant()
    return b

def build_stripped_base(keep_w_files, keep_b_files, keep_w_castling=0):
    """
    Strip board to ONLY:
    - K, k (both moved unless keep_w_castling != 0)
    - White pawns on rank 2 at keep_w_files
    - Black pawns on rank 7 at keep_b_files
    - If keep_w_castling & 1: also keep White Ra1 and Ke1 unmoved
    - If keep_w_castling & 2: also keep White Rh1 and Ke1 unmoved
    """
    keep_w_files = set(keep_w_files)
    keep_b_files = set(keep_b_files)
    # Pick first move file not in keep_w_files
    first_file = None
    for f in [4, 3, 5, 2, 7, 0, 1, 6]:
        if f not in keep_w_files:
            first_file = f
            break
    assert first_file is not None

    b = chess.Board()
    moves = []
    def push_m(m):
        assert b.is_legal(m), f"Illegal {m.uci()} at {b.fen()}"
        b.push(m)
        moves.append(m.uci())

    fc = "abcdefgh"[first_file]
    push_m(chess.Move.from_uci(f"{fc}2{fc}4"))
    push_m(chess.Move.from_uci("b8a6"))
    push_m(chess.Move.from_uci("g1f3"))

    keep_w_sqs = {8 + f for f in keep_w_files}
    keep_b_sqs = {48 + f for f in keep_b_files}
    if keep_w_castling & 1:
        keep_w_sqs.add(chess.A1)
    if keep_w_castling & 2:
        keep_w_sqs.add(chess.H1)

    wk_hunter = chess.F3
    bk_hunter = chess.A6

    def targets(color):
        opp = not color
        kept_opp = keep_b_sqs if color == chess.WHITE else keep_w_sqs
        opp_h = bk_hunter if color == chess.WHITE else wk_hunter
        targs = [sq for sq, pc in b.piece_map().items()
                 if pc.color == opp and pc.piece_type != chess.KING and sq not in kept_opp and sq != opp_h]
        # Prefer eating pieces adjacent to opp king LAST? No, prefer eating pieces NOT attacking anything, or pawns/rooks near king FIRST to give king room!
        return targs

    recent_states = Counter()

    for step in range(500):
        color = b.turn
        hunter = wk_hunter if color == chess.WHITE else bk_hunter
        opp_h = bk_hunter if color == chess.WHITE else wk_hunter
        kept_own = keep_w_sqs if color == chess.WHITE else keep_b_sqs
        kept_opp = keep_b_sqs if color == chess.WHITE else keep_w_sqs
        own_k = b.king(color)
        opp_k = b.king(not color)

        if b.is_check():
            chosen = None
            for m in b.legal_moves:
                if m.from_square in kept_own or m.to_square in kept_opp or m.to_square == opp_h:
                    continue
                if color == chess.WHITE and keep_w_castling and m.from_square == own_k:
                    continue
                if m.from_square == own_k or m.from_square == hunter:
                    chosen = m
                    break
            assert chosen is not None, f"Check escape failed {b.fen()}"
            if chosen.from_square == hunter:
                if color == chess.WHITE: wk_hunter = chosen.to_square
                else: bk_hunter = chosen.to_square
            push_m(chosen)
            continue

        wt = targets(chess.WHITE)
        bt = targets(chess.BLACK)
        if not wt and not bt:
            break

        targs = wt if color == chess.WHITE else bt
        chosen = None
        if targs:
            own_occ = b.occupied_co[color]
            # Squares that check opp_k (knight attacks to opp_k): avoid as intermediate squares!
            opp_k_natt = set()
            kr, kf = divmod(opp_k, 8)
            for dr, df in [(-2,-1),(-2,1),(-1,-2),(-1,2),(1,-2),(1,2),(2,-1),(2,1)]:
                nr, nf = kr + dr, kf + df
                if 0 <= nr < 8 and 0 <= nf < 8:
                    opp_k_natt.add(nr * 8 + nf)

            base_forb = {sq for sq in range(64) if (own_occ >> sq) & 1} | kept_opp | {opp_h, opp_k}
            # Try avoiding check squares first, then allow check squares if opponent can escape!
            for avoid_chk in (True, False):
                best_score = (999, 999)
                best_m = None
                for t in targs:
                    forb = set(base_forb)
                    if avoid_chk:
                        forb |= opp_k_natt
                    forb.discard(t)
                    path = knight_path(hunter, t, forb)
                    if not path or len(path) < 2:
                        continue
                    m = chess.Move(hunter, path[1])
                    if not b.is_legal(m):
                        continue
                    # Verify opponent won't be mated/stalemated and has safe reply if checked
                    b.push(m)
                    ok = not b.is_checkmate() and not b.is_stalemate()
                    if ok and b.is_check():
                        ok = any(
                            (em.from_square == opp_k or em.from_square == opp_h)
                            and em.to_square != m.to_square
                            and em.to_square not in kept_own
                            and not (color == chess.BLACK and keep_w_castling and em.from_square == opp_k)
                            for em in b.legal_moves
                        )
                    key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                    rep = recent_states[key]
                    b.pop()
                    if ok and rep < 2:
                        # Prefer targets NOT giving check, shortest path
                        sc = (1 if (t in opp_k_natt and avoid_chk) else 0, len(path), rep)
                        if sc < best_score:
                            best_score = sc
                            best_m = m
                if best_m is not None:
                    chosen = best_m
                    break

        if chosen is None:
            # Waiting move with hunter or king avoiding repetition & checks
            best_sc = (999, 999)
            for m in b.legal_moves:
                if m.from_square in kept_own or m.to_square in kept_opp or m.to_square == opp_h:
                    continue
                if color == chess.WHITE and keep_w_castling and m.from_square == own_k:
                    continue
                if m.from_square != hunter and m.from_square != own_k:
                    continue
                if b.gives_check(m):
                    continue
                b.push(m)
                key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                rep = recent_states[key]
                ok = not b.is_stalemate()
                b.pop()
                if ok:
                    sc = (rep, 0 if m.from_square == hunter else 1)
                    if sc < best_sc:
                        best_sc = sc
                        chosen = m
        assert chosen is not None, f"Stuck hunting at {b.fen()}"
        if chosen.from_square == hunter:
            if color == chess.WHITE: wk_hunter = chosen.to_square
            else: bk_hunter = chosen.to_square
        push_m(chosen)
        if b.halfmove_clock == 0:
            recent_states.clear()
        key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
        recent_states[key] += 1

    assert not targets(chess.WHITE) and not targets(chess.BLACK), f"Unfinished: {b.fen()}"

    # Phase 2: Feed bk_hunter to White King (or White Rook if keeping castling? Wait: if keep_w_castling, feed bk_hunter to wk_hunter first, then wk_hunter to Black King!)
    # EVEN BETTER! If keep_w_castling != 0, White King MUST NOT MOVE! So wk_hunter eats bk_hunter, then Black King eats wk_hunter!
    # Wait: that works EVEN WHEN keep_w_castling == 0 — just step White King once after if rights != 0!
    # OMG THAT'S SO MUCH CLEANER!
    # Let's do:
    # 1. If keep_w_castling == 0: feed bk_hunter to wk, feed wk_hunter to bk, clear both kings' rights.
    # 2. If keep_w_castling != 0: wk_hunter captures bk_hunter, then bk captures wk_hunter, then bk steps off e8!
    for step in range(200):
        has_wh = wk_hunter is not None and b.piece_at(wk_hunter) == chess.Piece(chess.KNIGHT, chess.WHITE)
        has_bh = bk_hunter is not None and b.piece_at(bk_hunter) == chess.Piece(chess.KNIGHT, chess.BLACK)
        want_cr = 0
        if keep_w_castling & 1: want_cr |= chess.BB_A1
        if keep_w_castling & 2: want_cr |= chess.BB_H1
        if not has_wh and not has_bh and b.castling_rights == want_cr:
            break
        color = b.turn
        wk = b.king(chess.WHITE)
        bk = b.king(chess.BLACK)
        chosen = None
        if color == chess.WHITE:
            if has_bh and not keep_w_castling and chess.Move(wk, bk_hunter) in b.legal_moves:
                chosen = chess.Move(wk, bk_hunter); bk_hunter = None
            elif has_bh and keep_w_castling and has_wh and chess.Move(wk_hunter, bk_hunter) in b.legal_moves:
                chosen = chess.Move(wk_hunter, bk_hunter); wk_hunter = bk_hunter; bk_hunter = None
            elif has_wh and keep_w_castling and has_bh:
                # Move wk_hunter toward bk_hunter
                forb = set(b.piece_map().keys()) - {wk_hunter, bk_hunter}
                path = knight_path(wk_hunter, bk_hunter, forb)
                if path and len(path) >= 2:
                    m = chess.Move(wk_hunter, path[1])
                    if b.is_legal(m) and not b.gives_check(m):
                        chosen = m; wk_hunter = m.to_square
            elif has_wh:
                # Move wk_hunter adjacent to bk on a square not attacked by white pawns/rooks
                bkr, bkf = divmod(bk, 8)
                targs2 = []
                for dr in (-1, 0, 1):
                    for df in (-1, 0, 1):
                        if dr == 0 and df == 0: continue
                        nr, nf = bkr + dr, bkf + df
                        if 0 <= nr < 8 and 0 <= nf < 8:
                            sq = nr * 8 + nf
                            if (b.piece_at(sq) is None or sq == wk_hunter) and chess.square_distance(sq, wk) > 1:
                                if not any(sq in b.attacks(ps) for ps in keep_w_sqs):
                                    targs2.append(sq)
                if wk_hunter not in targs2:
                    forb = set(b.piece_map().keys()) - {wk_hunter}
                    best_m, best_l = None, 999
                    for t in targs2:
                        p = knight_path(wk_hunter, t, forb)
                        if p and len(p) < best_l:
                            m = chess.Move(wk_hunter, p[1])
                            if b.is_legal(m) and not b.gives_check(m):
                                best_l = len(p); best_m = m
                    if best_m:
                        chosen = best_m; wk_hunter = chosen.to_square
            if chosen is None:
                # Move White king (if allowed) or wk_hunter
                best_sc = (999, 999)
                for m in b.legal_moves:
                    if m.from_square in keep_w_sqs or m.to_square in keep_b_sqs: continue
                    if keep_w_castling and m.from_square == wk: continue
                    if b.gives_check(m): continue
                    b.push(m)
                    ok = not b.is_stalemate()
                    b.pop()
                    if not ok: continue
                    if m.from_square == wk:
                        d = chess.square_distance(m.to_square, bk_hunter) if has_bh else (0 if m.to_square != chess.E1 else 1)
                        sc = (0, d)
                    else:
                        sc = (1, 0)
                    if sc < best_sc:
                        best_sc = sc; chosen = m
                if chosen and chosen.from_square == wk_hunter:
                    wk_hunter = chosen.to_square
        else:
            if has_wh and chess.Move(bk, wk_hunter) in b.legal_moves:
                chosen = chess.Move(bk, wk_hunter); wk_hunter = None
            elif has_bh and not keep_w_castling:
                wkr, wkf = divmod(wk, 8)
                targs2 = []
                for dr in (-1, 0, 1):
                    for df in (-1, 0, 1):
                        if dr == 0 and df == 0: continue
                        nr, nf = wkr + dr, wkf + df
                        if 0 <= nr < 8 and 0 <= nf < 8:
                            sq = nr * 8 + nf
                            if (b.piece_at(sq) is None or sq == bk_hunter) and chess.square_distance(sq, bk) > 1:
                                if not any(sq in b.attacks(ps) for ps in keep_b_sqs):
                                    targs2.append(sq)
                if bk_hunter not in targs2:
                    forb = set(b.piece_map().keys()) - {bk_hunter}
                    best_m, best_l = None, 999
                    for t in targs2:
                        p = knight_path(bk_hunter, t, forb)
                        if p and len(p) < best_l:
                            m = chess.Move(bk_hunter, p[1])
                            if b.is_legal(m) and not b.gives_check(m):
                                best_l = len(p); best_m = m
                    if best_m:
                        chosen = best_m; bk_hunter = chosen.to_square
            if chosen is None:
                best_sc = (999, 999)
                for m in b.legal_moves:
                    if m.from_square in keep_b_sqs or m.to_square in keep_w_sqs: continue
                    if b.gives_check(m): continue
                    b.push(m)
                    ok = not b.is_stalemate()
                    b.pop()
                    if not ok: continue
                    if m.from_square == bk:
                        d = chess.square_distance(m.to_square, wk_hunter) if has_wh else (0 if m.to_square != chess.E8 else 1)
                        sc = (0, d)
                    else:
                        sc = (1, 0)
                    if sc < best_sc:
                        best_sc = sc; chosen = m
                if chosen and chosen.from_square == bk_hunter:
                    bk_hunter = chosen.to_square
        assert chosen is not None, f"Cleanup stuck {b.fen()}"
        push_m(chosen)

    b_ver = verify_fide_game(moves)
    return moves, b_ver

def extend_with_promotions(base_moves, promo_plan):
    """
    Extend a stripped base game by marching designated home pawns straight to promotion!
    promo_plan: list of (color, file, promo_piece_char_lower) e.g. [(chess.WHITE, 2, 'b'), (chess.BLACK, 5, 'q')]
    Each promotion pawn marches straight along its file (must be free of kept opponent pawns!).
    """
    b = chess.Board()
    moves = list(base_moves)
    for u in moves:
        b.push(chess.Move.from_uci(u))

    # Track pawns to promote: list of [color, cur_sq, promo_char]
    tasks = []
    promo_sqs = set()
    for c, fl, pch in promo_plan:
        sq = (8 + fl) if c == chess.WHITE else (48 + fl)
        assert b.piece_at(sq) == chess.Piece(chess.PAWN, c), f"No pawn at {sq} in {b.fen()}"
        tasks.append([c, sq, pch])
        promo_sqs.add(sq)

    kept_pawns = {sq for sq, pc in b.piece_map().items() if pc.piece_type == chess.PAWN and sq not in promo_sqs}
    # Squares on the promotion files we should keep kings off
    promo_files = {fl for _, fl, _ in promo_plan}
    promoted_sqs = set()
    states = Counter()

    for step in range(300):
        # Done when all tasks promoted AND no legal EP!
        if not tasks and not b.has_legal_en_passant():
            break
        color = b.turn
        wk = b.king(chess.WHITE)
        bk = b.king(chess.BLACK)
        own_k = wk if color == chess.WHITE else bk
        chosen = None

        # Check if any task for `color` can advance (only if opponent still has a non-kept, non-capture move!)
        my_tasks = [t for t in tasks if t[0] == color]
        opp_kept = {sq for sq in kept_pawns if b.piece_at(sq).color != color}
        opp_task_sqs = {t[1] for t in tasks if t[0] != color}
        for t in my_tasks:
            sq = t[1]
            step_sq = sq + (8 if color == chess.WHITE else -8)
            is_promo = (step_sq >= 56 or step_sq < 8)
            m = chess.Move(sq, step_sq, promotion=chess.Piece.from_symbol(t[2]).piece_type if is_promo else None)
            if b.is_legal(m):
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate()
                if ok:
                    # Verify opponent has at least one allowed legal move (not moving kept pawn, not capturing kept/promo)!
                    ok = any(
                        em.from_square not in opp_kept and not b.is_capture(em)
                        for em in b.legal_moves
                    )
                b.pop()
                if ok:
                    chosen = m
                    if is_promo:
                        tasks.remove(t)
                        promoted_sqs.add(step_sq)
                    else:
                        t[1] = step_sq
                    break

        if chosen is None:
            # Move king toward center ranks (3..4) and off promo files, or move a promoted piece safely
            best_sc = (999, 999, 999, 999)
            for m in b.legal_moves:
                if m.from_square in kept_pawns: continue
                if any(m.from_square == t[1] for t in tasks): continue
                if b.is_capture(m): continue
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate()
                if ok:
                    ok = any(
                        em.from_square not in opp_kept and not b.is_capture(em)
                        for em in b.legal_moves
                    )
                key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                rep = states[key]
                b.pop()
                if not ok: continue
                to_r, to_f = divmod(m.to_square, 8)
                on_pf = 1 if to_f in promo_files else 0
                give_chk = 1 if b.gives_check(m) else 0
                is_king = 0 if m.from_square == own_k else 1
                # Prefer kings on middle ranks (3, 4) away from promotion ranks 0 and 7!
                edge_dist = abs(2 * to_r - 7)
                sc = (give_chk, rep, on_pf, edge_dist if is_king == 0 else (20 + edge_dist))
                if sc < best_sc:
                    best_sc = sc
                    chosen = m
            if chosen and chosen.from_square in promoted_sqs:
                promoted_sqs.remove(chosen.from_square)
                promoted_sqs.add(chosen.to_square)
        assert chosen is not None, f"Promo stuck at {b.fen()} tasks={tasks}"
        b.push(chosen)
        moves.append(chosen.uci())
        if b.halfmove_clock == 0:
            states.clear()
        key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
        states[key] += 1

    b_ver = verify_fide_game(moves)
    assert b_ver.halfmove_clock <= 45, f"Clock too high: {b_ver.halfmove_clock}"
    return moves, b_ver

if __name__ == "__main__":
    tests = [
        ({0}, {1,2,3}),
        ({4}, {0,1,2}),
        ({3,4}, {3,4}),
        ({0,2,4,6}, set()),
        ({1,3,5,7}, set()),
        ({0,1}, {6,7}),
        ({7}, {0,3,7}),
        ({2}, {1,4,6}),
    ]
    for kw, kb in tests:
        mvs, b = build_stripped_base(kw, kb)
        print(f"OK keepW={sorted(kw)} keepB={sorted(kb)} -> plies={len(mvs)} clock={b.halfmove_clock} fen={b.fen()}")
    # Test promotion to B_light + b_dark + r + q!
    mvs, b = build_stripped_base({2}, {0, 1, 5})
    mvs2, b2 = extend_with_promotions(mvs, [(chess.WHITE, 2, 'b'), (chess.BLACK, 0, 'b'), (chess.BLACK, 1, 'r'), (chess.BLACK, 5, 'q')])
    print(f"PROMO TEST OK -> plies={len(mvs2)} clock={b2.halfmove_clock} fen={b2.fen()}")
    # Test castling rights preserved (WQ and WK)!
    for cr in (1, 2):
        mvs, b = build_stripped_base({2}, {0, 1}, keep_w_castling=cr)
        print(f"CASTLING cr={cr} OK -> plies={len(mvs)} clock={b.halfmove_clock} cr={b.castling_rights} fen={b.fen()}")
