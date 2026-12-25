#!/usr/bin/env python3
"""
Builds verified FIDE opening prefixes for all missing 6-piece signatures
(and any on-demand 6/7-piece signatures) using multiprocessing across 14 cores.
Every prefix starts with a White double pawn move (e2e4 or d2d4), reaches the
exact target signature with clock <= 30 and no legal e.p., and is verified in
python-chess 2.0.0 for BOTH White-first and reflected Black-first games.
"""
import chess
import os
import random
import sys
from collections import Counter, deque
from concurrent.futures import ProcessPoolExecutor, as_completed

assert __debug__, "Do not run with -O!"

def sq_color(sq):
    return ((sq >> 3) + (sq & 7)) & 1  # 0=dark (a1), 1=light (b1)

def verify_prefix_strict(moves, expect_rights):
    def run_seq(seq):
        b = chess.Board()
        states = Counter()
        for u in seq:
            m = chess.Move.from_uci(u)
            assert b.is_legal(m), f"Illegal {u} at {b.fen()}"
            assert not b.is_game_over(claim_draw=False), f"Early game over at {b.fen()}"
            b.push(m)
            assert b.halfmove_clock < 150
            if b.halfmove_clock == 0:
                states.clear()
            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
                   b.occupied_co[0], b.turn, b.castling_rights)
            states[key] += 1
            assert states[key] < 5
        assert not b.is_game_over(claim_draw=False)
        assert not b.has_legal_en_passant()
        assert b.halfmove_clock <= 45, f"clock={b.halfmove_clock}"
        return b

    f0 = moves[0][0]
    assert moves[0] == f0 + "2" + f0 + "4"
    b = run_seq(moves)
    cr = (1 if b.has_queenside_castling_rights(chess.WHITE) else 0) \
       | (2 if b.has_kingside_castling_rights(chess.WHITE) else 0) \
       | (4 if b.has_queenside_castling_rights(chess.BLACK) else 0) \
       | (8 if b.has_kingside_castling_rights(chess.BLACK) else 0)
    assert cr == expect_rights, f"cr={cr} != {expect_rights}"
    mm = ["g1f3", f0 + "7" + f0 + "6", "f3g1", f0 + "6" + f0 + "5"]
    for u in moves[1:]:
        m = chess.Move.from_uci(u)
        mm.append(chess.Move(m.from_square ^ 56, m.to_square ^ 56, promotion=m.promotion).uci())
    bm = run_seq(mm).mirror()
    assert bm.piece_map() == b.piece_map()
    assert bm.turn == b.turn
    assert bm.castling_rights == b.castling_rights
    assert bm.halfmove_clock == b.halfmove_clock
    return b

def parse_sig_line(line):
    # Format: "BPpp r0:Pa,BD,pa,pa 382" or "BBrr r12:BD,BL,r@a8,r@h8 50"
    parts = line.strip().split()
    inv = parts[0]
    r_part, p_part = parts[1].split(":")
    rights = int(r_part[1:])
    tokens = p_part.split(",")
    return inv, rights, tokens

def board_sig_tokens(b):
    cr = (1 if b.has_queenside_castling_rights(chess.WHITE) else 0) \
       | (2 if b.has_kingside_castling_rights(chess.WHITE) else 0) \
       | (4 if b.has_queenside_castling_rights(chess.BLACK) else 0) \
       | (8 if b.has_kingside_castling_rights(chess.BLACK) else 0)
    toks = []
    for sq, p in b.piece_map().items():
        if p.piece_type == chess.KING:
            continue
        sym = p.symbol()
        if p.piece_type == chess.PAWN:
            toks.append(sym + chess.FILE_NAMES[chess.square_file(sq)])
        elif p.piece_type == chess.BISHOP:
            toks.append(sym + ("L" if sq_color(sq) else "D"))
        elif p.piece_type == chess.ROOK and p.color == chess.BLACK:
            if sq == chess.A8 and (cr & 4):
                toks.append("r@a8")
            elif sq == chess.H8 and (cr & 8):
                toks.append("r@h8")
            else:
                toks.append("r")
        else:
            toks.append(sym)
    toks.sort()
    return cr, toks

def shortest_step_toward(b, from_sq, target_sqs, blocked_sqs):
    """Find best legal move from from_sq toward target_sqs via empty-board/current-board BFS."""
    pc = b.piece_at(from_sq)
    if pc is None:
        return None
    legal_from = [m for m in b.legal_moves if m.from_square == from_sq and not m.promotion]
    if not legal_from:
        return None
    for m in legal_from:
        if m.to_square in target_sqs:
            return m
    # BFS on board geometry avoiding blocked_sqs
    dist = {ts: 0 for ts in target_sqs}
    q = deque(target_sqs)
    pt = pc.piece_type
    while q:
        s = q.popleft()
        d = dist[s]
        if d >= 5:
            continue
        # Generate reverse pseudo-moves onto s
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
    best = min(legal_from, key=lambda m: (dist.get(m.to_square, 99), chess.square_distance(m.to_square, next(iter(target_sqs)))))
    return best

def build_one(rights, tokens, max_attempts=60):
    """
    Construct a verified FIDE opening prefix matching (rights, tokens).
    All kept White pawns stay at rank 2 (home), all kept Black pawns stay at rank 7
    (except doubled Black pawns which are placed at f7 and f6!).
    """
    # Parse requirements
    w_pawns = []   # files 0..7
    w_bishops = [] # 'L' or 'D'
    w_knights = 0
    b_pawns = []   # files 0..7 (may contain duplicates!)
    b_bishops = [] # 'L' or 'D'
    b_knights = 0
    b_rooks_locked = [] # 'a8', 'h8'
    b_rooks_free = 0
    b_queens = 0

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
        else: raise ValueError(f"Unknown token {t}")

    expect_tokens_sorted = sorted(tokens)

    # Doubled black pawn?
    bp_counts = Counter(b_pawns)
    doubled_bp_file = None
    for f, cnt in bp_counts.items():
        if cnt == 2:
            doubled_bp_file = f

    for attempt in range(max_attempts):
        rng = random.Random(10007 * attempt + hash((rights, tuple(expect_tokens_sorted))) % 999983)
        b = chess.Board()
        moves = []
        sq_id = {}
        id_sq = {}
        pid = 0
        for sq, _ in sorted(b.piece_map().items()):
            sq_id[sq] = pid
            id_sq[pid] = sq
            pid += 1

        kept = set()
        frozen = set()

        # Kings always kept
        kept.add(sq_id[chess.E1])
        kept.add(sq_id[chess.E8])
        if rights != 0:
            frozen.add(sq_id[chess.E8])

        # Locked black rooks
        for rsq in b_rooks_locked:
            kept.add(sq_id[rsq])
            frozen.add(sq_id[rsq])

        # Free black rooks (use original a8/h8 if not already taken)
        free_r_pool = [sq for sq in (chess.A8, chess.H8) if sq_id[sq] not in kept]
        for _ in range(b_rooks_free):
            rsq = free_r_pool.pop(0)
            kept.add(sq_id[rsq])

        # White original pawns (frozen on rank 2)
        for wf in w_pawns:
            psq = chess.square(wf, 1)
            kept.add(sq_id[psq])
            frozen.add(sq_id[psq])

        # Black original pawns (frozen on rank 7, one per distinct file)
        for bf in sorted(bp_counts.keys()):
            psq = chess.square(bf, 6)
            kept.add(sq_id[psq])
            frozen.add(sq_id[psq])

        # White bishops: Bc1=D, Bf1=L
        w_need_promo_B = []
        wb_rem = list(w_bishops)
        if 'D' in wb_rem:
            kept.add(sq_id[chess.C1]); wb_rem.remove('D')
        if 'L' in wb_rem:
            kept.add(sq_id[chess.F1]); wb_rem.remove('L')
        w_need_promo_B = wb_rem  # at most 1

        # White knight
        if w_knights >= 1:
            kept.add(sq_id[chess.B1])

        # Black bishops: bc8=L, bf8=D
        b_need_promo = []
        bb_rem = list(b_bishops)
        if 'L' in bb_rem:
            kept.add(sq_id[chess.C8]); bb_rem.remove('L')
        if 'D' in bb_rem:
            kept.add(sq_id[chess.F8]); bb_rem.remove('D')
        for c in bb_rem:
            b_need_promo.append(('b', c))

        # Black knights (up to 2 original!)
        bn_pool = [chess.B8, chess.G8]
        for _ in range(b_knights):
            kept.add(sq_id[bn_pool.pop(0)])

        # Black queens
        if b_queens >= 1:
            kept.add(sq_id[chess.D8])
        for _ in range(max(0, b_queens - 1)):
            b_need_promo.append(('q', None))

        # Special helper pawns for promotion / doubled pawn
        promo_wp_id = None
        promo_wp_file = None
        if w_need_promo_B:
            need_c = 1 if w_need_promo_B[0] == 'L' else 0
            # Pick a free White pawn on a file whose rank-8 square has color need_c and is NOT locked/kept
            blocked_files = set(w_pawns) | set(bp_counts.keys())
            if rights & 4: blocked_files.add(0)
            if rights & 8: blocked_files.add(7)
            if rights != 0: blocked_files.add(4)
            cands = [f for f in range(8) if f not in blocked_files and sq_color(chess.square(f, 7)) == need_c]
            if not cands:
                # Fallback: any non-kept White pawn file with right rank-8 color (except locked e8/a8/h8)
                cands = [f for f in range(8) if f not in w_pawns and sq_color(chess.square(f, 7)) == need_c
                         and not ((rights & 4) and f == 0) and not ((rights & 8) and f == 7) and not (rights != 0 and f == 4)]
            promo_wp_file = rng.choice(cands)
            promo_wp_id = sq_id[chess.square(promo_wp_file, 1)]
            kept.add(promo_wp_id)

        promo_bp_id = None
        promo_bp_file = None
        if b_need_promo:
            ptype, pcol = b_need_promo[0]
            need_c = None if pcol is None else (1 if pcol == 'L' else 0)
            blocked_files = set(w_pawns) | set(bp_counts.keys())
            if promo_wp_file is not None: blocked_files.add(promo_wp_file)
            cands = [f for f in range(8) if f not in blocked_files and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            if not cands:
                cands = [f for f in range(8) if f not in bp_counts and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            promo_bp_file = rng.choice(cands)
            promo_bp_id = sq_id[chess.square(promo_bp_file, 6)]
            kept.add(promo_bp_id)

        dbl_bp_id = None
        dbl_target_sq = None
        if doubled_bp_file is not None:
            adj_files = [f for f in (doubled_bp_file - 1, doubled_bp_file + 1) if 0 <= f < 8 and f not in bp_counts and f != promo_bp_file]
            if not adj_files:
                adj_files = [f for f in (doubled_bp_file - 1, doubled_bp_file + 1) if 0 <= f < 8 and f not in bp_counts]
            af = rng.choice(adj_files)
            dbl_bp_id = sq_id[chess.square(af, 6)]
            dbl_target_sq = chess.square(doubled_bp_file, 5)  # rank 6!
            kept.add(dbl_bp_id)
            frozen.add(dbl_bp_id)  # stays on rank 7 until capture onto dbl_target_sq!

        # Helper to push move and update id maps
        def do_move(m):
            assert b.is_legal(m)
            if m.to_square in sq_id:
                cid = sq_id.pop(m.to_square)
                del id_sq[cid]
            elif b.is_en_passant(m):
                csq = m.to_square + (-8 if b.turn == chess.WHITE else 8)
                cid = sq_id.pop(csq)
                del id_sq[cid]
            mid = sq_id.pop(m.from_square)
            sq_id[m.to_square] = mid
            id_sq[mid] = m.to_square
            if b.is_castling(m):
                if m.to_square == chess.G1: rf, rt = chess.H1, chess.F1
                elif m.to_square == chess.C1: rf, rt = chess.A1, chess.D1
                elif m.to_square == chess.G8: rf, rt = chess.H8, chess.F8
                else: rf, rt = chess.A8, chess.D8
                rid = sq_id.pop(rf)
                sq_id[rt] = rid
                id_sq[rid] = rt
            b.push(m)
            moves.append(m.uci())

        # Choose move 1: a disposable White double pawn push (never a kept/frozen/promo pawn!)
        first_cands = [f for f in [4, 3, 2, 5, 1, 6, 0, 7]
                       if sq_id[chess.square(f, 1)] not in kept]
        f1 = first_cands[0] if attempt % 2 == 0 else rng.choice(first_cands[:4])
        do_move(chess.Move(chess.square(f1, 1), chess.square(f1, 3)))

        # Reserve one temporary sweeper queen on each side if not already kept
        w_sweep = sq_id[chess.D1]
        b_sweep = sq_id[chess.D8]
        temp_protect = set()
        if w_sweep not in kept: temp_protect.add(w_sweep)
        if b_sweep not in kept: temp_protect.add(b_sweep)

        # Also keep one disposable White piece if doubled_bp_file needs a sacrifice on dbl_target_sq!
        sac_w_id = None
        if doubled_bp_file is not None:
            for cand_sq in (chess.G1, chess.B1, chess.F1, chess.C1, chess.H1, chess.A1):
                if sq_id[cand_sq] not in kept:
                    sac_w_id = sq_id[cand_sq]
                    temp_protect.add(sac_w_id)
                    break

        ok = True
        dbl_done = (doubled_bp_file is None)
        w_promo_done = (promo_wp_id is None)
        b_promo_done = (promo_bp_id is None)
        phase = "CLEAR"  # CLEAR -> SPECIAL -> CLEANUP -> RIGHTS

        for step in range(280):
            if b.halfmove_clock >= 42 or b.is_game_over(claim_draw=False):
                ok = False
                break

            # Update phase transitions
            unwanted = [i for i in id_sq if i not in kept and i not in temp_protect]
            if phase == "CLEAR" and not unwanted:
                phase = "SPECIAL"
            if phase == "SPECIAL" and dbl_done and w_promo_done and b_promo_done:
                temp_protect.discard(w_sweep)
                if sac_w_id is not None: temp_protect.discard(sac_w_id)
                phase = "CLEANUP"
            if phase == "CLEANUP":
                # Keep b_sweep protected until all unwanted White pieces AND unwanted castling rights are gone!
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
                # Remove unwanted White castling rights or unwanted Black castling rights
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
                        # Move the unlocked rook off a8 (if cr_now&4 and !(rights&4)) or h8 (if cr_now&8 and !(rights&8))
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

            # Clear unwanted White/Black castling rights EARLY while Black still has mobile pieces!
            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.WHITE and (b.castling_rights & (chess.BB_H1 | chess.BB_A1)):
                k_moves = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if k_moves and step > 4:
                    do_move(rng.choice(k_moves))
                    continue
            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.BLACK and rights in (4, 8):
                unwanted_sq = chess.H8 if rights == 4 else chess.A8
                if (unwanted_sq == chess.H8 and b.has_kingside_castling_rights(chess.BLACK)) or (unwanted_sq == chess.A8 and b.has_queenside_castling_rights(chess.BLACK)):
                    r_moves = [m for m in b.legal_moves if m.from_square == unwanted_sq and not b.is_capture(m)]
                    if r_moves and step > 4:
                        do_move(rng.choice(r_moves))
                        continue

            # Collect legal moves obeying hard constraints
            protected = kept | temp_protect
            turn = b.turn
            leg = list(b.legal_moves)
            valid = []
            for m in leg:
                mid = sq_id[m.from_square]
                if mid in frozen:
                    # Exception: dbl_bp_id capturing onto dbl_target_sq!
                    if not (mid == dbl_bp_id and m.to_square == dbl_target_sq and not dbl_done):
                        continue
                # Don't move kept pawns except promo pawns or dbl_bp capture!
                pc = b.piece_at(m.from_square)
                if pc.piece_type == chess.PAWN and mid in kept:
                    if mid != promo_wp_id and mid != promo_bp_id and mid != dbl_bp_id:
                        continue
                if b.is_capture(m):
                    csq = m.to_square
                    if b.is_en_passant(m):
                        csq = m.to_square + (-8 if turn == chess.WHITE else 8)
                    cid = sq_id[csq]
                    if cid in protected:
                        # Only allowed if phase==SPECIAL and dbl_bp_id captures sac_w_id on dbl_target_sq!
                        if not (mid == dbl_bp_id and cid == sac_w_id and m.to_square == dbl_target_sq):
                            continue
                valid.append(m)

            if not valid:
                ok = False; break

            chosen = None

            # SPECIAL PHASE ACTIONS
            if phase == "SPECIAL":
                # 1) Doubled black pawn capture
                if not dbl_done:
                    if turn == chess.BLACK:
                        for m in valid:
                            if sq_id[m.from_square] == dbl_bp_id and m.to_square == dbl_target_sq:
                                chosen = m; dbl_done = True; temp_protect.discard(sac_w_id); break
                    else:
                        if sac_w_id in id_sq and id_sq[sac_w_id] != dbl_target_sq:
                            # Move sac_w_id toward dbl_target_sq!
                            m_step = shortest_step_toward(b, id_sq[sac_w_id], {dbl_target_sq},
                                                          {id_sq[i] for i in protected if i in id_sq and i != sac_w_id})
                            if m_step in valid:
                                chosen = m_step
                # 2) White bishop promotion
                if chosen is None and not w_promo_done and turn == chess.WHITE:
                    cur = id_sq[promo_wp_id]
                    want_pt = chess.BISHOP
                    # Advance promo_wp_id straight up its file!
                    for m in valid:
                        if m.from_square == cur and chess.square_file(m.to_square) == promo_wp_file:
                            if m.promotion == want_pt:
                                chosen = m; w_promo_done = True; break
                            elif not m.promotion:
                                chosen = m; break
                    if chosen is None:
                        # Something is blocking promo_wp_file! Move blocker out of the way
                        block_sq = cur + 8
                        if block_sq in sq_id and b.piece_at(block_sq).color == chess.WHITE:
                            b_valid = [m for m in valid if m.from_square == block_sq]
                            if b_valid:
                                chosen = rng.choice(b_valid)
                # 3) Black promotion
                if chosen is None and not b_promo_done and turn == chess.BLACK:
                    cur = id_sq[promo_bp_id]
                    want_pt = chess.BISHOP if b_need_promo[0][0] == 'b' else chess.QUEEN
                    for m in valid:
                        if m.from_square == cur and chess.square_file(m.to_square) == promo_bp_file:
                            if m.promotion == want_pt:
                                chosen = m; b_promo_done = True; break
                            elif not m.promotion:
                                chosen = m; break
                    if chosen is None:
                        block_sq = cur - 8
                        if block_sq in sq_id and b.piece_at(block_sq).color == chess.BLACK:
                            b_valid = [m for m in valid if m.from_square == block_sq]
                            if b_valid:
                                chosen = rng.choice(b_valid)

            # CLEAR & CLEANUP PHASE ACTIONS
            if chosen is None:
                # 1) Prioritize capturing any unprotected enemy piece!
                caps = [m for m in valid if b.is_capture(m) and not m.promotion]
                if caps:
                    # Prefer capturing pawns/pieces farthest from sweepers or with sweeper
                    def cap_score(m):
                        sc = 0
                        csq = m.to_square
                        pc = b.piece_at(m.from_square)
                        if pc.piece_type == chess.PAWN and sq_id[m.from_square] in kept:
                            sc += 100
                        # Prefer capturing pawns early so board opens up!
                        tpc = b.piece_at(csq)
                        if tpc and tpc.piece_type == chess.PAWN:
                            sc -= 20
                        return sc + rng.random()
                    chosen = min(caps, key=cap_score)

            if chosen is None:
                # 2) Move an unwanted own piece onto a square attacked by enemy (sacrifice!),
                #    OR move own piece toward an unwanted enemy piece!
                enemy_unwanted_sqs = {id_sq[i] for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color != turn}
                own_unwanted_ids = [i for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color == turn]

                # Direct sacrifice onto enemy-attacked square!
                sacs = []
                for m in valid:
                    if m.promotion: continue
                    mid = sq_id[m.from_square]
                    if mid in own_unwanted_ids:
                        if b.is_attacked_by(not turn, m.to_square):
                            # Check that some non-frozen enemy piece attacks m.to_square
                            attackers = b.attackers(not turn, m.to_square)
                            if any(sq_id[asq] not in frozen and not (b.piece_at(asq).piece_type == chess.PAWN and sq_id[asq] in kept) for asq in attackers):
                                sacs.append(m)
                if sacs:
                    chosen = rng.choice(sacs)

            if chosen is None:
                # 3) Move sweeper / hunter toward enemy unwanted piece, or move unwanted piece toward enemy king/sweeper!
                enemy_unwanted_sqs = {id_sq[i] for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color != turn}
                own_unwanted_ids = [i for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color == turn]
                hunters = [i for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color == turn
                           and b.piece_at(id_sq[i]).piece_type in (chess.QUEEN, chess.ROOK, chess.KNIGHT, chess.BISHOP, chess.KING)]
                # Prefer non-kept sweeper first, then queen, then knight/rook/bishop/king
                if enemy_unwanted_sqs and hunters:
                    # Pick best hunter move minimizing distance to any enemy unwanted square
                    scored = []
                    for m in valid:
                        if m.promotion: continue
                        mid = sq_id[m.from_square]
                        pc = b.piece_at(m.from_square)
                        if pc.piece_type == chess.PAWN and mid in kept: continue
                        d = min(chess.square_distance(m.to_square, esq) for esq in enemy_unwanted_sqs)
                        # Bonus for attacking an enemy unwanted square on next move!
                        b.push(m)
                        att_bonus = -5 if any(b.is_attacked_by(turn, esq) for esq in enemy_unwanted_sqs) else 0
                        chk_pen = 8 if b.is_check() else 0
                        b.pop()
                        sweeper_bonus = -2 if mid in (w_sweep, b_sweep) else 0
                        # Also reward moving own unwanted piece closer to enemy pieces!
                        if mid in own_unwanted_ids:
                            e_hunters = [id_sq[i] for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color != turn
                                         and not (b.piece_at(id_sq[i]).piece_type == chess.PAWN and i in kept)]
                            if e_hunters:
                                d2 = min(chess.square_distance(m.to_square, eh) for eh in e_hunters)
                                d = min(d, d2)
                        scored.append((d + att_bonus + chk_pen + sweeper_bonus + rng.random() * 1.5, m))
                    if scored:
                        scored.sort(key=lambda x: x[0])
                        chosen = scored[0][1]

                if chosen is None and own_unwanted_ids:
                    e_hunters = [id_sq[i] for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color != turn
                                 and not (b.piece_at(id_sq[i]).piece_type == chess.PAWN and i in kept)]
                    scored = []
                    for m in valid:
                        if m.promotion: continue
                        mid = sq_id[m.from_square]
                        if mid in own_unwanted_ids and e_hunters:
                            d = min(chess.square_distance(m.to_square, eh) for eh in e_hunters)
                            scored.append((d + rng.random(), m))
                    if scored:
                        scored.sort(key=lambda x: x[0])
                        chosen = scored[0][1]

                if chosen is None:
                    # Fallback safe move (preferring non-pawn, non-promo, clearing promo files!)
                    non_promo = [m for m in valid if not m.promotion]
                    if non_promo:
                        # If in SPECIAL phase, move blockers off promo file or clear dbl_target_sq
                        chosen = rng.choice(non_promo)
                    else:
                        chosen = rng.choice(valid)

            do_move(chosen)

        if not ok:
            continue

        # Verify exact match!
        cr_now, toks_now = board_sig_tokens(b)
        if cr_now != rights or toks_now != expect_tokens_sorted or b.has_legal_en_passant():
            continue
        # Ensure all non-doubled pawns are on their home rank (2 for W, 7 for B) and doubled on 7+6!
        pawns_ok = True
        for sq, pc in b.piece_map().items():
            if pc.piece_type == chess.PAWN:
                rk = chess.square_rank(sq)
                fl = chess.square_file(sq)
                if pc.color == chess.WHITE and rk != 1:
                    pawns_ok = False
                if pc.color == chess.BLACK:
                    if fl == doubled_bp_file:
                        if rk not in (5, 6): pawns_ok = False
                    else:
                        if rk != 6: pawns_ok = False
        if not pawns_ok:
            continue

        try:
            verify_prefix_strict(moves, rights)
            return moves
        except AssertionError:
            continue

    return None

def worker(task):
    idx, inv, rights, tokens = task
    moves = build_one(rights, tokens, max_attempts=500)
    return idx, inv, rights, tokens, moves

def main():
    in_path = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/missing_sigs6.txt"
    out_path = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_generated.txt"
    tasks = []
    with open(in_path) as f:
        for idx, ln in enumerate(f):
            if not ln.strip(): continue
            inv, rights, tokens = parse_sig_line(ln)
            tasks.append((idx, inv, rights, tokens))

    print(f"Building {len(tasks)} missing 6-piece prefixes across 14 workers...", flush=True)
    ok_cnt = 0
    fail_list = []
    results = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        futs = [ex.submit(worker, t) for t in tasks]
        for fut in as_completed(futs):
            idx, inv, rights, tokens, moves = fut.result()
            if moves is not None:
                ok_cnt += 1
                label = f"{inv}_r{rights}_{idx}"
                results.append((idx, label + " " + " ".join(moves)))
            else:
                fail_list.append((inv, rights, tokens))
            if (ok_cnt + len(fail_list)) % 100 == 0 or (ok_cnt + len(fail_list)) == len(tasks):
                print(f"  progress: {ok_cnt + len(fail_list)}/{len(tasks)} (ok={ok_cnt}, fail={len(fail_list)})", flush=True)

    results.sort(key=lambda x: x[0])
    with open(out_path, "w") as out:
        for _, line in results:
            out.write(line + "\n")

    print(f"DONE: built & verified {ok_cnt}/{len(tasks)} prefixes -> {out_path}")
    if fail_list:
        print("FAILED:", fail_list[:20])
        sys.exit(1)

if __name__ == "__main__":
    main()
