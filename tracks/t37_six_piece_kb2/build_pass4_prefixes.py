#!/usr/bin/env python3
"""
Builds verified FIDE opening prefixes for all 1,140 Pass-4 specs (including
7-piece promotion predecessors, 2-White-pawn / doubled-White-pawn specs,
shifted-file pawn-capture predecessors, and passed-pawn + n predecessors).
Every prefix is strictly verified in python-chess 2.0.0 for BOTH White-first
and reflected Black-first games.
"""
import chess
import random
import sys
from collections import Counter, deque
from concurrent.futures import ProcessPoolExecutor, as_completed

assert __debug__, "Do not run with -O!"

def sq_color(sq):
    return ((sq >> 3) + (sq & 7)) & 1

def verify_prefix_strict(moves, expect_rights):
    def run_seq(seq):
        b = chess.Board()
        states = Counter()
        for u in seq:
            m = chess.Move.from_uci(u)
            assert b.is_legal(m)
            assert not b.is_game_over(claim_draw=False)
            b.push(m)
            assert b.halfmove_clock < 150
            if b.halfmove_clock == 0: states.clear()
            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
                   b.occupied_co[0], b.turn, b.castling_rights)
            states[key] += 1
            assert states[key] < 5
        assert not b.is_game_over(claim_draw=False)
        assert not b.has_legal_en_passant()
        assert b.halfmove_clock <= 48
        return b

    f0 = moves[0][0]
    assert moves[0] == f0 + "2" + f0 + "4"
    b = run_seq(moves)
    cr = (1 if b.has_queenside_castling_rights(chess.WHITE) else 0) \
       | (2 if b.has_kingside_castling_rights(chess.WHITE) else 0) \
       | (4 if b.has_queenside_castling_rights(chess.BLACK) else 0) \
       | (8 if b.has_kingside_castling_rights(chess.BLACK) else 0)
    assert cr == expect_rights
    mm = ["g1f3", f0 + "7" + f0 + "6", "f3g1", f0 + "6" + f0 + "5"]
    for u in moves[1:]:
        m = chess.Move.from_uci(u)
        mm.append(chess.Move(m.from_square ^ 56, m.to_square ^ 56, promotion=m.promotion).uci())
    bm = run_seq(mm).mirror()
    assert bm.piece_map() == b.piece_map() and bm.turn == b.turn and bm.castling_rights == b.castling_rights and bm.halfmove_clock == b.halfmove_clock
    return b

def board_sig_tokens(b):
    cr = (1 if b.has_queenside_castling_rights(chess.WHITE) else 0) \
       | (2 if b.has_kingside_castling_rights(chess.WHITE) else 0) \
       | (4 if b.has_queenside_castling_rights(chess.BLACK) else 0) \
       | (8 if b.has_kingside_castling_rights(chess.BLACK) else 0)
    toks = []
    for sq, p in b.piece_map().items():
        if p.piece_type == chess.KING: continue
        sym = p.symbol()
        if p.piece_type == chess.PAWN:
            toks.append(sym + chess.FILE_NAMES[chess.square_file(sq)])
        elif p.piece_type == chess.BISHOP:
            toks.append(sym + ("L" if sq_color(sq) else "D"))
        elif p.piece_type == chess.ROOK and p.color == chess.BLACK:
            if sq == chess.A8 and (cr & 4): toks.append("r@a8")
            elif sq == chess.H8 and (cr & 8): toks.append("r@h8")
            else: toks.append("r")
        else:
            toks.append(sym)
    toks.sort()
    return cr, toks

def shortest_step_toward(b, from_sq, target_sqs, blocked_sqs):
    pc = b.piece_at(from_sq)
    if pc is None: return None
    legal_from = [m for m in b.legal_moves if m.from_square == from_sq and not m.promotion]
    if not legal_from: return None
    for m in legal_from:
        if m.to_square in target_sqs: return m
    dist = {ts: 0 for ts in target_sqs}
    q = deque(target_sqs)
    pt = pc.piece_type
    while q:
        s = q.popleft()
        d = dist[s]
        if d >= 5: continue
        sf, sr = chess.square_file(s), chess.square_rank(s)
        if pt == chess.KNIGHT:
            for df, dr in [(-2,-1),(-2,1),(-1,-2),(-1,2),(1,-2),(1,2),(2,-1),(2,1)]:
                nf, nr = sf + df, sr + dr
                if 0 <= nf < 8 and 0 <= nr < 8:
                    ns = chess.square(nf, nr)
                    if ns not in dist and ns not in blocked_sqs:
                        dist[ns] = d + 1; q.append(ns)
        elif pt == chess.KING:
            for df in (-1, 0, 1):
                for dr in (-1, 0, 1):
                    if df == 0 and dr == 0: continue
                    nf, nr = sf + df, sr + dr
                    if 0 <= nf < 8 and 0 <= nr < 8:
                        ns = chess.square(nf, nr)
                        if ns not in dist and ns not in blocked_sqs:
                            dist[ns] = d + 1; q.append(ns)
        elif pt in (chess.BISHOP, chess.ROOK, chess.QUEEN):
            dirs = []
            if pt in (chess.BISHOP, chess.QUEEN): dirs += [(-1,-1),(-1,1),(1,-1),(1,1)]
            if pt in (chess.ROOK, chess.QUEEN): dirs += [(-1,0),(1,0),(0,-1),(0,1)]
            for df, dr in dirs:
                nf, nr = sf + df, sr + dr
                while 0 <= nf < 8 and 0 <= nr < 8:
                    ns = chess.square(nf, nr)
                    if ns not in dist:
                        dist[ns] = d + 1; q.append(ns)
                    if ns in blocked_sqs or b.piece_at(ns) is not None:
                        break
                    nf += df; nr += dr
    return min(legal_from, key=lambda m: (dist.get(m.to_square, 99), chess.square_distance(m.to_square, next(iter(target_sqs)))))

def build_prefix_v4(rights, tokens, passed_spec=None, max_attempts=350):
    w_pawns, w_bishops, w_knights = [], [], 0
    b_pawns, b_bishops, b_knights = [], [], 0
    b_rooks_locked, b_rooks_free, b_queens = [], 0, 0

    for t in tokens:
        if t[0] == 'P': w_pawns.append(chess.FILE_NAMES.index(t[1]))
        elif t[0] == 'B': w_bishops.append(t[1])
        elif t == 'N': w_knights += 1
        elif t[0] == 'p': b_pawns.append(chess.FILE_NAMES.index(t[1]))
        elif t[0] == 'b': b_bishops.append(t[1])
        elif t == 'n': b_knights += 1
        elif t == 'r@a8': b_rooks_locked.append(chess.A8)
        elif t == 'r@h8': b_rooks_locked.append(chess.H8)
        elif t == 'r': b_rooks_free += 1
        elif t == 'q': b_queens += 1
        else: raise ValueError(t)

    expect_tokens_sorted = sorted(tokens)
    wp_counts = Counter(w_pawns)
    bp_counts = Counter(b_pawns)
    doubled_wp_file = next((f for f, c in wp_counts.items() if c == 2), None)
    doubled_bp_file = next((f for f, c in bp_counts.items() if c == 2), None)

    pass_file = passed_spec[0] if passed_spec else None
    pass_wp_rk = passed_spec[1] if passed_spec else None  # 0-based: 2..6
    pass_bp_rk = (pass_wp_rk - 1) if passed_spec else None  # 0-based: 1..5

    for attempt in range(max_attempts):
        rng = random.Random(30011 * attempt + hash((rights, tuple(expect_tokens_sorted), passed_spec)) % 999983)
        b = chess.Board()
        moves = []
        sq_id, id_sq = {}, {}
        for pid, (sq, _) in enumerate(sorted(b.piece_map().items())):
            sq_id[sq] = pid; id_sq[pid] = sq

        kept, frozen = set(), set()
        kept.add(sq_id[chess.E1]); kept.add(sq_id[chess.E8])
        if rights != 0: frozen.add(sq_id[chess.E8])
        for rsq in b_rooks_locked:
            kept.add(sq_id[rsq]); frozen.add(sq_id[rsq])
        free_r_pool = [sq for sq in (chess.A8, chess.H8) if sq_id[sq] not in kept]
        for _ in range(b_rooks_free):
            kept.add(sq_id[free_r_pool.pop(0)])

        # White pawns (distinct files kept at rank 2, except pass_file uses adjacent pawn!)
        pass_wp_id, pass_wp_src_file = None, None
        for wf in sorted(wp_counts.keys()):
            if wf == pass_file:
                adj = [af for af in (wf - 1, wf + 1) if 0 <= af < 8 and af not in wp_counts]
                if not adj: adj = [af for af in (wf - 1, wf + 1) if 0 <= af < 8]
                pass_wp_src_file = rng.choice(adj)
                pass_wp_id = sq_id[chess.square(pass_wp_src_file, 1)]
                kept.add(pass_wp_id)
                if wp_counts[wf] == 2:
                    # Also keep wf2 home pawn!
                    psq = chess.square(wf, 1)
                    kept.add(sq_id[psq]); frozen.add(sq_id[psq])
            else:
                psq = chess.square(wf, 1)
                kept.add(sq_id[psq]); frozen.add(sq_id[psq])

        dbl_wp_id, dbl_w_target_sq = None, None
        if doubled_wp_file is not None and doubled_wp_file != pass_file:
            adj = [f for f in (doubled_wp_file - 1, doubled_wp_file + 1) if 0 <= f < 8 and f not in wp_counts and f != pass_wp_src_file]
            if not adj:
                adj = [f for f in (doubled_wp_file - 1, doubled_wp_file + 1) if 0 <= f < 8 and f not in wp_counts]
            af = rng.choice(adj)
            dbl_wp_id = sq_id[chess.square(af, 1)]
            dbl_w_target_sq = chess.square(doubled_wp_file, 2)  # rank 3!
            kept.add(dbl_wp_id); frozen.add(dbl_wp_id)

        # Black pawns
        pass_bp_id = None
        for bf in sorted(bp_counts.keys()):
            psq = chess.square(bf, 6)
            kept.add(sq_id[psq])
            if bf == pass_file:
                pass_bp_id = sq_id[psq]
            else:
                frozen.add(sq_id[psq])

        # White bishops & knight
        wb_rem = list(w_bishops)
        if 'D' in wb_rem: kept.add(sq_id[chess.C1]); wb_rem.remove('D')
        if 'L' in wb_rem: kept.add(sq_id[chess.F1]); wb_rem.remove('L')
        w_need_promo_B = wb_rem
        if w_knights >= 1: kept.add(sq_id[chess.B1])

        # Black bishops, knights, queens
        b_need_promo = []
        bb_rem = list(b_bishops)
        if 'L' in bb_rem: kept.add(sq_id[chess.C8]); bb_rem.remove('L')
        if 'D' in bb_rem: kept.add(sq_id[chess.F8]); bb_rem.remove('D')
        for c in bb_rem: b_need_promo.append(('b', c))

        bn_pool = [chess.B8, chess.G8]
        for _ in range(min(2, b_knights)):
            kept.add(sq_id[bn_pool.pop(0)])
        for _ in range(max(0, b_knights - 2)):
            b_need_promo.append(('n', None))

        if b_queens >= 1: kept.add(sq_id[chess.D8])
        for _ in range(max(0, b_queens - 1)):
            b_need_promo.append(('q', None))

        promo_wp_id, promo_wp_file = None, None
        if w_need_promo_B:
            need_c = 1 if w_need_promo_B[0] == 'L' else 0
            blocked = set(wp_counts.keys()) | set(bp_counts.keys())
            if pass_wp_src_file is not None: blocked.add(pass_wp_src_file)
            if dbl_wp_id is not None: blocked.add(chess.square_file(id_sq[dbl_wp_id]))
            if rights & 4: blocked.add(0)
            if rights & 8: blocked.add(7)
            if rights != 0: blocked.add(4)
            cands = [f for f in range(8) if f not in blocked and sq_color(chess.square(f, 7)) == need_c]
            if not cands:
                cands = [f for f in range(8) if sq_id[chess.square(f, 1)] not in kept and sq_color(chess.square(f, 7)) == need_c
                         and not ((rights & 4) and f == 0) and not ((rights & 8) and f == 7) and not (rights != 0 and f == 4)]
            promo_wp_file = rng.choice(cands)
            promo_wp_id = sq_id[chess.square(promo_wp_file, 1)]
            kept.add(promo_wp_id)

        promo_bp_id, promo_bp_file = None, None
        if b_need_promo:
            ptype, pcol = b_need_promo[0]
            need_c = None if pcol is None else (1 if pcol == 'L' else 0)
            blocked = set(wp_counts.keys()) | set(bp_counts.keys())
            if pass_wp_src_file is not None: blocked.add(pass_wp_src_file)
            if promo_wp_file is not None: blocked.add(promo_wp_file)
            cands = [f for f in range(8) if f not in blocked and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            if not cands:
                cands = [f for f in range(8) if sq_id[chess.square(f, 6)] not in kept and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            promo_bp_file = rng.choice(cands)
            promo_bp_id = sq_id[chess.square(promo_bp_file, 6)]
            kept.add(promo_bp_id)

        # Doubled black pawn helper!
        # If doubled_bp_file == pass_file and pass_wp_rk >= 5 (rank 6 or 7),
        # we place the 2nd black pawn at rank `pass_bp_rk - 1` (below pass_bp_id) via adjacent pawn advancing down to pass_bp_rk then capturing onto (pass_file, pass_bp_rk - 1)!
        dbl_bp_id, dbl_bp_src_file, dbl_b_target_sq = None, None, None
        if doubled_bp_file is not None:
            adj = [f for f in (doubled_bp_file - 1, doubled_bp_file + 1) if 0 <= f < 8 and f not in bp_counts and f != promo_bp_file]
            if not adj:
                adj = [f for f in (doubled_bp_file - 1, doubled_bp_file + 1) if 0 <= f < 8 and f not in bp_counts]
            dbl_bp_src_file = rng.choice(adj)
            dbl_bp_id = sq_id[chess.square(dbl_bp_src_file, 6)]
            if doubled_bp_file == pass_file and pass_wp_rk >= 5:
                # Put 2nd black pawn at pass_bp_rk - 1 (below pass_bp_id!)
                dbl_b_target_sq = chess.square(doubled_bp_file, pass_bp_rk - 1)
            else:
                dbl_b_target_sq = chess.square(doubled_bp_file, 5)  # rank 6
            kept.add(dbl_bp_id)
            if chess.square_rank(dbl_b_target_sq) == 5:
                frozen.add(dbl_bp_id)

        def do_move(m):
            assert b.is_legal(m)
            if m.to_square in sq_id:
                cid = sq_id.pop(m.to_square); del id_sq[cid]
            elif b.is_en_passant(m):
                csq = m.to_square + (-8 if b.turn == chess.WHITE else 8)
                cid = sq_id.pop(csq); del id_sq[cid]
            mid = sq_id.pop(m.from_square)
            sq_id[m.to_square] = mid; id_sq[mid] = m.to_square
            if b.is_castling(m):
                if m.to_square == chess.G1: rf, rt = chess.H1, chess.F1
                elif m.to_square == chess.C1: rf, rt = chess.A1, chess.D1
                elif m.to_square == chess.G8: rf, rt = chess.H8, chess.F8
                else: rf, rt = chess.A8, chess.D8
                rid = sq_id.pop(rf); sq_id[rt] = rid; id_sq[rid] = rt
            b.push(m); moves.append(m.uci())

        first_cands = [f for f in [4, 3, 2, 5, 1, 6, 0, 7] if sq_id[chess.square(f, 1)] not in kept]
        f1 = first_cands[0] if attempt % 2 == 0 else rng.choice(first_cands[:4])
        do_move(chess.Move(chess.square(f1, 1), chess.square(f1, 3)))

        w_sweep = sq_id[chess.D1]
        b_sweep = sq_id[chess.D8]
        temp_protect = set()
        if w_sweep not in kept: temp_protect.add(w_sweep)
        if b_sweep not in kept: temp_protect.add(b_sweep)

        sac_w_id = None
        if doubled_bp_file is not None:
            for csq in (chess.G1, chess.B1, chess.F1, chess.C1, chess.H1, chess.A1, chess.D1):
                if sq_id[csq] not in kept:
                    sac_w_id = sq_id[csq]; temp_protect.add(sac_w_id); break

        sac_b_id = None
        if passed_spec is not None or dbl_wp_id is not None:
            for csq in (chess.G8, chess.B8, chess.F8, chess.C8, chess.H8, chess.A8, chess.D8):
                if sq_id[csq] not in kept:
                    sac_b_id = sq_id[csq]; temp_protect.add(sac_b_id); break

        ok = True
        dbl_b_done = (dbl_bp_id is None)
        dbl_w_done = (dbl_wp_id is None)
        w_promo_done = (promo_wp_id is None)
        b_promo_done = (promo_bp_id is None)
        pass_bp_done = (passed_spec is None)
        pass_wp_done = (passed_spec is None)
        phase = "CLEAR"

        for step in range(320):
            if b.halfmove_clock >= 44 or b.is_game_over(claim_draw=False):
                ok = False; break

            unwanted = [i for i in id_sq if i not in kept and i not in temp_protect]
            if phase == "CLEAR" and not unwanted:
                phase = "SPECIAL"
            if phase == "SPECIAL" and dbl_b_done and dbl_w_done and w_promo_done and b_promo_done and pass_bp_done and pass_wp_done:
                temp_protect.discard(w_sweep)
                if sac_w_id is not None: temp_protect.discard(sac_w_id)
                if sac_b_id is not None: temp_protect.discard(sac_b_id)
                phase = "CLEANUP"
            if phase == "CLEANUP":
                unwanted_w = [i for i in id_sq if i not in kept and b.piece_at(id_sq[i]).color == chess.WHITE]
                cr_cur, _ = board_sig_tokens(b)
                if not unwanted_w and cr_cur == rights:
                    temp_protect.clear()
                rem_unwanted = [i for i in id_sq if i not in kept]
                if not rem_unwanted:
                    phase = "RIGHTS"

            if phase == "RIGHTS":
                cr_now, toks_now = board_sig_tokens(b)
                if cr_now == rights and toks_now == expect_tokens_sorted and not b.has_legal_en_passant():
                    break
                chosen = None
                leg = list(b.legal_moves)
                if b.turn == chess.WHITE and (cr_now & 3):
                    for m in leg:
                        if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m):
                            chosen = m; break
                elif b.turn == chess.BLACK and (cr_now & ~rights):
                    if rights == 0:
                        for m in leg:
                            if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m):
                                chosen = m; break
                    else:
                        need_sq = chess.A8 if ((cr_now & 4) and not (rights & 4)) else chess.H8
                        for m in leg:
                            if m.from_square == need_sq and not b.is_capture(m):
                                chosen = m; break
                if chosen is None:
                    for m in leg:
                        mid = sq_id[m.from_square]
                        if mid in frozen or b.is_capture(m) or m.promotion: continue
                        if b.piece_at(m.from_square).piece_type == chess.PAWN and mid in kept: continue
                        chosen = m; break
                if chosen is None:
                    ok = False; break
                do_move(chosen)
                continue

            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.WHITE and (b.castling_rights & (chess.BB_H1 | chess.BB_A1)):
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km and step > 4:
                    do_move(rng.choice(km)); continue
            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.BLACK and rights in (4, 8):
                usq = chess.H8 if rights == 4 else chess.A8
                if (usq == chess.H8 and b.has_kingside_castling_rights(chess.BLACK)) or (usq == chess.A8 and b.has_queenside_castling_rights(chess.BLACK)):
                    rm = [m for m in b.legal_moves if m.from_square == usq and not b.is_capture(m)]
                    if rm and step > 4:
                        do_move(rng.choice(rm)); continue

            protected = kept | temp_protect
            turn = b.turn
            valid = []
            for m in b.legal_moves:
                mid = sq_id[m.from_square]
                if mid in frozen:
                    ok_frz = (mid == dbl_bp_id and m.to_square == dbl_b_target_sq and not dbl_b_done) \
                          or (mid == dbl_wp_id and m.to_square == dbl_w_target_sq and not dbl_w_done)
                    if not ok_frz: continue
                pc = b.piece_at(m.from_square)
                if pc.piece_type == chess.PAWN and mid in kept:
                    if mid not in (promo_wp_id, promo_bp_id, dbl_bp_id, dbl_wp_id, pass_wp_id, pass_bp_id):
                        continue
                    if phase == "CLEAR" and mid in (pass_wp_id, pass_bp_id, dbl_bp_id, dbl_wp_id):
                        continue
                if b.is_capture(m):
                    csq = m.to_square
                    if b.is_en_passant(m): csq = m.to_square + (-8 if turn == chess.WHITE else 8)
                    cid = sq_id[csq]
                    if cid in protected:
                        ok_spec = (mid == dbl_bp_id and cid == sac_w_id and m.to_square == dbl_b_target_sq and not dbl_b_done) \
                               or (mid == dbl_wp_id and cid == sac_b_id and m.to_square == dbl_w_target_sq and not dbl_w_done) \
                               or (mid == pass_wp_id and cid == sac_b_id and m.to_square == chess.square(pass_file, pass_wp_rk) and pass_bp_done and not pass_wp_done)
                        if not ok_spec: continue
                valid.append(m)

            if not valid:
                ok = False; break

            chosen = None

            if phase == "SPECIAL":
                # 1) Passed pawn
                if not pass_bp_done:
                    if turn == chess.BLACK:
                        cur = id_sq[pass_bp_id]
                        if chess.square_rank(cur) == pass_bp_rk:
                            pass_bp_done = True; frozen.add(pass_bp_id)
                        else:
                            cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == pass_file and chess.square_rank(m.to_square) >= pass_bp_rk]
                            if cands:
                                chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                                if chess.square_rank(chosen.to_square) == pass_bp_rk:
                                    pass_bp_done = True; frozen.add(pass_bp_id)
                            else:
                                bsq = cur - 8
                                if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                                    bm = [m for m in valid if m.from_square == bsq]
                                    if bm: chosen = rng.choice(bm)
                    else:
                        cur = id_sq[pass_bp_id]; bsq = cur - 8
                        if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                            wm = [m for m in valid if m.from_square == bsq]
                            if wm: chosen = rng.choice(wm)

                if chosen is None and pass_bp_done and not pass_wp_done:
                    target_cap_sq = chess.square(pass_file, pass_wp_rk)
                    target_pre_sq = chess.square(pass_wp_src_file, pass_wp_rk - 1)
                    if turn == chess.WHITE:
                        cur = id_sq[pass_wp_id]
                        if cur == target_pre_sq:
                            for m in valid:
                                if m.from_square == cur and m.to_square == target_cap_sq:
                                    chosen = m; pass_wp_done = True; frozen.add(pass_wp_id)
                                    if dbl_w_done: temp_protect.discard(sac_b_id)
                                    break
                        else:
                            cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == pass_wp_src_file and chess.square_rank(m.to_square) <= pass_wp_rk - 1]
                            if cands: chosen = max(cands, key=lambda m: chess.square_rank(m.to_square))
                            else:
                                bsq = cur + 8
                                if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                                    wm = [m for m in valid if m.from_square == bsq]
                                    if wm: chosen = rng.choice(wm)
                    else:
                        if sac_b_id in id_sq and id_sq[sac_b_id] != target_cap_sq:
                            ms = shortest_step_toward(b, id_sq[sac_b_id], {target_cap_sq},
                                                      {id_sq[i] for i in protected if i in id_sq and i != sac_b_id})
                            if ms in valid: chosen = ms

                # 2) Doubled White pawn
                if chosen is None and not dbl_w_done and pass_wp_done:
                    if turn == chess.WHITE:
                        for m in valid:
                            if sq_id[m.from_square] == dbl_wp_id and m.to_square == dbl_w_target_sq:
                                chosen = m; dbl_w_done = True; frozen.add(dbl_wp_id); temp_protect.discard(sac_b_id); break
                    else:
                        if sac_b_id in id_sq and id_sq[sac_b_id] != dbl_w_target_sq:
                            ms = shortest_step_toward(b, id_sq[sac_b_id], {dbl_w_target_sq},
                                                      {id_sq[i] for i in protected if i in id_sq and i != sac_b_id})
                            if ms in valid: chosen = ms

                # 3) Doubled Black pawn (possibly advancing down to dbl_b_target_sq + 1 rank first!)
                if chosen is None and not dbl_b_done and (doubled_bp_file != pass_file or pass_wp_done):
                    tgt_rk = chess.square_rank(dbl_b_target_sq)
                    pre_sq = chess.square(dbl_bp_src_file, tgt_rk + 1)
                    if turn == chess.BLACK:
                        cur = id_sq[dbl_bp_id]
                        if cur == pre_sq:
                            for m in valid:
                                if m.from_square == cur and m.to_square == dbl_b_target_sq:
                                    chosen = m; dbl_b_done = True; frozen.add(dbl_bp_id); temp_protect.discard(sac_w_id); break
                        else:
                            cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == dbl_bp_src_file and chess.square_rank(m.to_square) >= tgt_rk + 1]
                            if cands: chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                    else:
                        if sac_w_id in id_sq and id_sq[sac_w_id] != dbl_b_target_sq:
                            ms = shortest_step_toward(b, id_sq[sac_w_id], {dbl_b_target_sq},
                                                      {id_sq[i] for i in protected if i in id_sq and i != sac_w_id})
                            if ms in valid: chosen = ms

                # 4) White promo
                if chosen is None and not w_promo_done and turn == chess.WHITE:
                    cur = id_sq[promo_wp_id]
                    for m in valid:
                        if m.from_square == cur and chess.square_file(m.to_square) == promo_wp_file:
                            if m.promotion == chess.BISHOP: chosen = m; w_promo_done = True; break
                            elif not m.promotion: chosen = m; break
                    if chosen is None:
                        bsq = cur + 8
                        if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                            bm = [m for m in valid if m.from_square == bsq]
                            if bm: chosen = rng.choice(bm)

                # 5) Black promo
                if chosen is None and not b_promo_done and turn == chess.BLACK:
                    cur = id_sq[promo_bp_id]
                    pt_map = {'b': chess.BISHOP, 'q': chess.QUEEN, 'n': chess.KNIGHT}
                    want_pt = pt_map[b_need_promo[0][0]]
                    for m in valid:
                        if m.from_square == cur and chess.square_file(m.to_square) == promo_bp_file:
                            if m.promotion == want_pt: chosen = m; b_promo_done = True; break
                            elif not m.promotion: chosen = m; break
                    if chosen is None:
                        bsq = cur - 8
                        if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                            bm = [m for m in valid if m.from_square == bsq]
                            if bm: chosen = rng.choice(bm)

            # CLEAR & CLEANUP
            if chosen is None:
                caps = [m for m in valid if b.is_capture(m) and not m.promotion and sq_id[m.from_square] not in (pass_wp_id, pass_bp_id, dbl_bp_id, dbl_wp_id)]
                if caps:
                    chosen = min(caps, key=lambda m: (-20 if (b.piece_at(m.to_square) and b.piece_at(m.to_square).piece_type == chess.PAWN) else 0) + rng.random())

            if chosen is None:
                enemy_unwanted_sqs = {id_sq[i] for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color != turn}
                own_unwanted_ids = [i for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color == turn]
                sacs = []
                for m in valid:
                    if m.promotion: continue
                    mid = sq_id[m.from_square]
                    if mid in own_unwanted_ids and b.is_attacked_by(not turn, m.to_square):
                        attackers = b.attackers(not turn, m.to_square)
                        if any(sq_id[asq] not in frozen and not (b.piece_at(asq).piece_type == chess.PAWN and sq_id[asq] in kept) for asq in attackers):
                            sacs.append(m)
                if sacs: chosen = rng.choice(sacs)

            if chosen is None:
                enemy_unwanted_sqs = {id_sq[i] for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color != turn}
                own_unwanted_ids = [i for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color == turn]
                if enemy_unwanted_sqs:
                    scored = []
                    for m in valid:
                        if m.promotion: continue
                        mid = sq_id[m.from_square]
                        if b.piece_at(m.from_square).piece_type == chess.PAWN and mid in kept: continue
                        d = min(chess.square_distance(m.to_square, esq) for esq in enemy_unwanted_sqs)
                        b.push(m)
                        ab = -5 if any(b.is_attacked_by(turn, esq) for esq in enemy_unwanted_sqs) else 0
                        cp = 8 if b.is_check() else 0
                        b.pop()
                        sb = -2 if mid in (w_sweep, b_sweep) else 0
                        if mid in own_unwanted_ids:
                            eh = [id_sq[i] for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color != turn
                                  and not (b.piece_at(id_sq[i]).piece_type == chess.PAWN and i in kept)]
                            if eh: d = min(d, min(chess.square_distance(m.to_square, e) for e in eh))
                        scored.append((d + ab + cp + sb + rng.random() * 1.5, m))
                    if scored:
                        scored.sort(key=lambda x: x[0]); chosen = scored[0][1]

                if chosen is None and own_unwanted_ids:
                    eh = [id_sq[i] for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color != turn
                          and not (b.piece_at(id_sq[i]).piece_type == chess.PAWN and i in kept)]
                    scored = [(min(chess.square_distance(m.to_square, e) for e in eh) + rng.random(), m)
                              for m in valid if not m.promotion and sq_id[m.from_square] in own_unwanted_ids and eh]
                    if scored:
                        scored.sort(key=lambda x: x[0]); chosen = scored[0][1]

                if chosen is None:
                    non_kp = [m for m in valid if not m.promotion and not (b.piece_at(m.from_square).piece_type == chess.PAWN and sq_id[m.from_square] in kept)]
                    chosen = rng.choice(non_kp) if non_kp else rng.choice(valid)

            do_move(chosen)

        if not ok: continue
        cr_now, toks_now = board_sig_tokens(b)
        if cr_now != rights or toks_now != expect_tokens_sorted or b.has_legal_en_passant():
            continue

        # Check pawn ranks match!
        pawns_ok = True
        for sq, pc in b.piece_map().items():
            if pc.piece_type == chess.PAWN:
                fl, rk = chess.square_file(sq), chess.square_rank(sq)
                if pc.color == chess.WHITE:
                    if fl == pass_file:
                        if wp_counts[fl] == 1 and rk != pass_wp_rk: pawns_ok = False
                        if wp_counts[fl] == 2 and rk not in (1, pass_wp_rk): pawns_ok = False
                    elif fl == doubled_wp_file:
                        if rk not in (1, 2): pawns_ok = False
                    else:
                        if rk != 1: pawns_ok = False
                else:
                    if fl == pass_file:
                        if bp_counts[fl] == 1 and rk != pass_bp_rk: pawns_ok = False
                        if bp_counts[fl] == 2 and rk not in (pass_bp_rk, pass_bp_rk - 1, 5, 6): pawns_ok = False
                    elif fl == doubled_bp_file:
                        if rk not in (5, 6): pawns_ok = False
                    else:
                        if rk != 6: pawns_ok = False
        if not pawns_ok: continue

        try:
            verify_prefix_strict(moves, rights)
            return moves
        except AssertionError:
            continue
    return None

def parse_spec(line):
    tok0 = line.strip().split()[0]
    passed = None
    if "|PASS:" in tok0:
        sig_part, p_part = tok0.split("|PASS:")
        fl_ch, rk_str = p_part.split(":")
        passed = (chess.FILE_NAMES.index(fl_ch), int(rk_str))
    else:
        sig_part = tok0
    r_part, p_part = sig_part.split(":")
    return int(r_part[1:]), p_part.split(","), passed

def worker(task):
    idx, line = task
    rights, tokens, passed = parse_spec(line)
    moves = build_prefix_v4(rights, tokens, passed_spec=passed, max_attempts=350)
    return idx, line.strip().split()[0], moves

def main():
    in_path = sys.argv[1] if len(sys.argv) > 1 else "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_pass4_specs.txt"
    out_path = sys.argv[2] if len(sys.argv) > 2 else "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_pass4.txt"
    tasks = [(i, ln.strip()) for i, ln in enumerate(open(in_path)) if ln.strip()]
    print(f"Building {len(tasks)} Pass-4 prefixes across 14 cores...", flush=True)
    ok_cnt, fails, results = 0, [], []
    with ProcessPoolExecutor(max_workers=14) as ex:
        futs = [ex.submit(worker, t) for t in tasks]
        for fut in as_completed(futs):
            i, spec, moves = fut.result()
            if moves is not None:
                ok_cnt += 1
                results.append((i, f"p4_{i} " + " ".join(moves)))
            else:
                fails.append(spec)
            done = ok_cnt + len(fails)
            if done % 200 == 0 or done == len(tasks):
                print(f"  progress: {done}/{len(tasks)} (ok={ok_cnt}, fail={len(fails)})", flush=True)
    results.sort(key=lambda x: x[0])
    with open(out_path, "w") as out:
        for _, line in results:
            out.write(line + "\n")
    print(f"DONE: built & verified {ok_cnt}/{len(tasks)} -> {out_path}")
    if fails:
        print(f"FAILED ({len(fails)}):", fails[:20])

if __name__ == "__main__":
    main()
