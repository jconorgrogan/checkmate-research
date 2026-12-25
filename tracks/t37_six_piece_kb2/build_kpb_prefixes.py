#!/usr/bin/env python3
"""
Universal FIDE opening prefix generator for ALL 36 K+P+B+... inventories (w=2,3,4)
and their 7-piece (+n) / promotion / passed-pawn / corner-pocket predecessors!
Supports:
  - Up to 3 White pawns (including doubled f2+f3 AND tripled f2+f3+f4!)
  - Up to 3 White bishops (including 2 promotions for LLL/DDD!)
  - Up to 2 White knights (uses original Nb1, Ng1!)
  - 0..2 Black non-kings (including w=4 lone Black king!)
  - |PASS:f:r and |CORNER:a1/h1/a8/h8
  - Strictly enforces: not b.is_check(), no accidental corner trap, no pawn-file blocker!
Every prefix strictly verified in python-chess 2.0.0 for BOTH White-first and reflected Black-first games!
"""
import chess
import random
import sys
from collections import Counter, deque
from concurrent.futures import ProcessPoolExecutor, as_completed

assert __debug__, "Do not run with -O!"

def sq_color(sq):
    return ((sq >> 3) + (sq & 7)) & 1

def verify_prefix_strict(moves, expect_rights=0):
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
        assert not b.is_check()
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
        if p.piece_type == chess.PAWN: toks.append(sym + chess.FILE_NAMES[chess.square_file(sq)])
        elif p.piece_type == chess.BISHOP: toks.append(sym + ("L" if sq_color(sq) else "D"))
        elif p.piece_type == chess.ROOK and p.color == chess.BLACK:
            if sq == chess.A8 and (cr & 4): toks.append("r@a8")
            elif sq == chess.H8 and (cr & 8): toks.append("r@h8")
            else: toks.append("r")
        else: toks.append(sym)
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

def build_kpb_prefix(rights, tokens, passed_spec=None, corner_spec=None, max_attempts=400, seed_offset=0):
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

    pass_file = passed_spec[0] if passed_spec else None
    pass_wp_rk = passed_spec[1] if passed_spec else None
    pass_bp_rk = (pass_wp_rk - 1) if passed_spec else None

    for attempt in range(max_attempts):
        rng = random.Random(50021 * (attempt + seed_offset * 1000) + hash((rights, tuple(expect_tokens_sorted), passed_spec, corner_spec)) % 999983)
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

        # Build queue of White pawn placement tasks!
        # Each distinct file in wp_counts keeps its original f2 pawn (unless pass_file with count==1).
        # Extra copies on file f (2nd -> rank 3, 3rd -> rank 4) are captured onto file f from adjacent disposable pawns!
        wp_cap_tasks = []  # list of (pawn_id, step_targets_list) where each step is a capture square!
        pass_wp_id, pass_wp_src_file = None, None
        used_wp_files = set()

        for wf in sorted(wp_counts.keys()):
            cnt = wp_counts[wf]
            if wf == pass_file and cnt == 1:
                continue  # assigned below
            psq = chess.square(wf, 1)
            kept.add(sq_id[psq]); frozen.add(sq_id[psq]); used_wp_files.add(wf)

        if pass_file is not None and pass_file in wp_counts:
            adj = [af for af in (pass_file - 1, pass_file + 1) if 0 <= af < 8 and af not in used_wp_files]
            if not adj: continue
            pass_wp_src_file = rng.choice(adj)
            used_wp_files.add(pass_wp_src_file)
            pass_wp_id = sq_id[chess.square(pass_wp_src_file, 1)]
            kept.add(pass_wp_id)

        # Extra White pawns on doubled/tripled files!
        extra_ok = True
        for wf, cnt in sorted(wp_counts.items()):
            extra_needed = cnt - (1 if wf in used_wp_files else 0) - (1 if wf == pass_file else 0)
            # Wait: if wf == pass_file and cnt == 1: wf not in used_wp_files, extra_needed = 1 - 0 - 1 = 0!
            # If wf == pass_file and cnt == 2: wf IS in used_wp_files (wf2 frozen) AND pass_wp_id is the 2nd! extra_needed = 2 - 1 - 1 = 0!
            # If wf != pass_file and cnt == 2: extra_needed = 1 (target: (wf, 2) = rank 3!)
            # If wf != pass_file and cnt == 3: extra_needed = 2 (targets: (wf, 2) = rank 3, and (wf, 3) = rank 4!)
            if extra_needed == 1:
                adj = [af for af in (wf - 1, wf + 1) if 0 <= af < 8 and af not in used_wp_files]
                if adj:
                    af = rng.choice(adj)
                    used_wp_files.add(af)
                    pid = sq_id[chess.square(af, 1)]
                    kept.add(pid)
                    wp_cap_tasks.append([pid, [chess.square(wf, 2)]])
                else:
                    # Edge file where sole neighbor is kept (e.g., Pa,Pa,Pb or Pg,Ph,Ph): use distance-2 pawn!
                    adj2 = [wf + 2 * d for d in (-1, 1) if 0 <= wf + 2 * d < 8 and (wf + 2 * d) not in used_wp_files]
                    if not adj2: extra_ok = False; break
                    f2 = rng.choice(adj2)
                    f1_mid = (wf + f2) // 2
                    used_wp_files.add(f2)
                    pid = sq_id[chess.square(f2, 1)]
                    kept.add(pid)
                    wp_cap_tasks.append([pid, [chess.square(f1_mid, 2), chess.square(wf, 3)]])
            elif extra_needed == 2:
                # Need TWO captures onto wf: one to (wf, 2) [rank 3] from distance 1,
                # and one to (wf, 3) [rank 4] from either other distance-1 file OR distance-2 file via 2 captures!
                adj1 = [af for af in (wf - 1, wf + 1) if 0 <= af < 8 and af not in used_wp_files]
                if len(adj1) == 2:
                    f_a, f_b = adj1[0], adj1[1]
                    used_wp_files.add(f_a); used_wp_files.add(f_b)
                    pid1 = sq_id[chess.square(f_a, 1)]; kept.add(pid1)
                    pid2 = sq_id[chess.square(f_b, 1)]; kept.add(pid2)
                    # pid1 captures directly onto (wf, 2); pid2 pushes 1 step to (f_b, 2) then captures onto (wf, 3)!
                    wp_cap_tasks.append([pid1, [chess.square(wf, 2)]])
                    wp_cap_tasks.append([pid2, [chess.square(wf, 3)]])
                elif len(adj1) == 1:
                    # Edge file (a or h)! Use f1 = wf±1 (dist 1 -> (wf, 2)) and f2 = wf±2 (dist 2 -> (f1, 2) -> (wf, 3))!
                    f_a = adj1[0]
                    step_dir = f_a - wf
                    f_b = wf + 2 * step_dir
                    if f_b < 0 or f_b >= 8 or f_b in used_wp_files: extra_ok = False; break
                    used_wp_files.add(f_a); used_wp_files.add(f_b)
                    pid1 = sq_id[chess.square(f_a, 1)]; kept.add(pid1)
                    pid2 = sq_id[chess.square(f_b, 1)]; kept.add(pid2)
                    wp_cap_tasks.append([pid1, [chess.square(wf, 2)]])
                    wp_cap_tasks.append([pid2, [chess.square(f_a, 2), chess.square(wf, 3)]])
                else:
                    extra_ok = False; break
        if not extra_ok: continue

        # Black pawns
        pass_bp_id = None
        for bf in sorted(bp_counts.keys()):
            psq = chess.square(bf, 6)
            kept.add(sq_id[psq])
            if bf == pass_file: pass_bp_id = sq_id[psq]
            else: frozen.add(sq_id[psq])

        # Corner bishop promotion (if requested)
        wb_rem = list(w_bishops)
        bb_rem = list(b_bishops)
        corner_wp_id, corner_wp_file = None, None
        corner_bp_id, corner_bp_file = None, None
        if corner_spec == 'a8':
            wb_rem.remove('L'); corner_wp_file = 0; corner_wp_id = sq_id[chess.A2]
            if corner_wp_id in kept: continue
            kept.add(corner_wp_id); used_wp_files.add(0)
        elif corner_spec == 'h8':
            wb_rem.remove('D'); corner_wp_file = 7; corner_wp_id = sq_id[chess.H2]
            if corner_wp_id in kept: continue
            kept.add(corner_wp_id); used_wp_files.add(7)
        elif corner_spec == 'a1':
            bb_rem.remove('D'); corner_bp_file = 0
            corner_bp_id = sq_id[chess.A7] if sq_id[chess.A7] not in kept else sq_id[chess.B7]
            if corner_bp_id in kept: continue
            kept.add(corner_bp_id)
        elif corner_spec == 'h1':
            bb_rem.remove('L'); corner_bp_file = 7
            corner_bp_id = sq_id[chess.H7] if sq_id[chess.H7] not in kept else sq_id[chess.G7]
            if corner_bp_id in kept: continue
            kept.add(corner_bp_id)

        elif corner_spec == 'c1':
            wb_rem.remove('D'); kept.add(sq_id[chess.C1]); frozen.add(sq_id[chess.C1])
        elif corner_spec == 'f1':
            wb_rem.remove('L'); kept.add(sq_id[chess.F1]); frozen.add(sq_id[chess.F1])

        # Original White bishops & knights (skip c1 if Pb2+Pd2 seals it, skip f1 if Pe2+Pg2 seals it!)
        c1_sealed = (1 in wp_counts and 3 in wp_counts and pass_file != 1 and pass_file != 3)
        f1_sealed = (4 in wp_counts and 6 in wp_counts and pass_file != 4 and pass_file != 6)
        if 'D' in wb_rem and not c1_sealed and sq_id[chess.C1] not in kept:
            kept.add(sq_id[chess.C1]); wb_rem.remove('D')
        if 'L' in wb_rem and not f1_sealed and sq_id[chess.F1] not in kept:
            kept.add(sq_id[chess.F1]); wb_rem.remove('L')
        wn_pool = [chess.B1, chess.G1]
        for _ in range(min(2, w_knights)): kept.add(sq_id[wn_pool.pop(0)])
        w_need_promos = [('B', c) for c in wb_rem] + [('N', None)] * max(0, w_knights - 2)

        # Original Black bishops, knights, queens
        if 'L' in bb_rem: kept.add(sq_id[chess.C8]); bb_rem.remove('L')
        if 'D' in bb_rem: kept.add(sq_id[chess.F8]); bb_rem.remove('D')
        b_need_promos = [('b', c) for c in bb_rem]
        bn_pool = [chess.B8, chess.G8]
        for _ in range(min(2, b_knights)): kept.add(sq_id[bn_pool.pop(0)])
        for _ in range(max(0, b_knights - 2)): b_need_promos.append(('n', None))
        if b_queens >= 1: kept.add(sq_id[chess.D8])
        for _ in range(max(0, b_queens - 1)): b_need_promos.append(('q', None))

        # Assign disposable White pawns for White promotions (up to 2, e.g., LLL or DDD!)
        w_promo_tasks = []  # list of [pid, file, piece_type]
        promo_ok = True
        for ptype, pcol in w_need_promos:
            need_c = None if pcol is None else (1 if pcol == 'L' else 0)
            blocked = set(used_wp_files) | set(bp_counts.keys())
            if rights & 4: blocked.add(0)
            if rights & 8: blocked.add(7)
            if rights != 0: blocked.add(4)
            if 1 in bp_counts: blocked.add(0)
            if 6 in bp_counts: blocked.add(7)
            cands = [f for f in range(8) if f not in blocked and (need_c is None or sq_color(chess.square(f, 7)) == need_c)]
            if not cands:
                cands = [f for f in range(8) if f not in used_wp_files and (need_c is None or sq_color(chess.square(f, 7)) == need_c)
                         and not (1 in bp_counts and f == 0) and not (6 in bp_counts and f == 7)]
            if not cands: promo_ok = False; break
            pf = rng.choice(cands)
            used_wp_files.add(pf)
            pid = sq_id[chess.square(pf, 1)]
            kept.add(pid)
            w_promo_tasks.append([pid, pf, chess.BISHOP if ptype == 'B' else chess.KNIGHT, False])
        if not promo_ok: continue

        # Assign disposable Black pawns for Black promotions
        b_promo_tasks = []
        used_bp_files = set(bp_counts.keys())
        if corner_bp_id is not None: used_bp_files.add(chess.square_file(id_sq[corner_bp_id]))
        for ptype, pcol in b_need_promos:
            need_c = None if pcol is None else (1 if pcol == 'L' else 0)
            blocked = set(used_bp_files) | set(wp_counts.keys())
            if 1 in wp_counts: blocked.add(0)
            if 6 in wp_counts: blocked.add(7)
            cands = [f for f in range(8) if f not in blocked and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            if not cands:
                cands = [f for f in range(8) if f not in used_bp_files and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            if not cands: promo_ok = False; break
            pf = rng.choice(cands)
            used_bp_files.add(pf)
            pid = sq_id[chess.square(pf, 6)]
            kept.add(pid)
            pt_map = {'b': chess.BISHOP, 'q': chess.QUEEN, 'n': chess.KNIGHT}
            b_promo_tasks.append([pid, pf, pt_map[ptype], False])
        if not promo_ok: continue

        # Doubled Black pawn
        doubled_bp_file = next((f for f, c in bp_counts.items() if c == 2), None)
        dbl_bp_id, dbl_bp_src_file, dbl_b_target_sq = None, None, None
        if doubled_bp_file is not None:
            adj = [f for f in (doubled_bp_file - 1, doubled_bp_file + 1) if 0 <= f < 8 and f not in used_bp_files]
            if not adj: continue
            dbl_bp_src_file = rng.choice(adj)
            used_bp_files.add(dbl_bp_src_file)
            dbl_bp_id = sq_id[chess.square(dbl_bp_src_file, 6)]
            dbl_b_target_sq = chess.square(doubled_bp_file, (pass_bp_rk - 1) if (doubled_bp_file == pass_file and pass_wp_rk >= 5) else 5)
            kept.add(dbl_bp_id)

        corner_bp_need_cap = (corner_bp_id is not None and chess.square_file(id_sq[corner_bp_id]) != corner_bp_file)
        corner_bp_cap_sq = chess.square(corner_bp_file, 5) if corner_bp_need_cap else None

        # Choose move 1: a disposable White double pawn push!
        first_cands = [f for f in [4, 3, 2, 5, 1, 6, 0, 7] if f not in used_wp_files]
        if not first_cands: continue
        f1 = first_cands[0] if attempt % 2 == 0 else rng.choice(first_cands[:min(4, len(first_cands))])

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

        do_move(chess.Move(chess.square(f1, 1), chess.square(f1, 3)))

        w_sweep = sq_id[chess.D1]
        b_sweep = sq_id[chess.D8]
        temp_protect = set()
        if w_sweep not in kept: temp_protect.add(w_sweep)
        if b_sweep not in kept: temp_protect.add(b_sweep)

        # Reserve sacrificial pieces if needed (up to 3 Black sacs for tripled White pawns + passed pawn!)
        sac_w_pool = []
        if dbl_bp_id is not None or corner_bp_need_cap:
            for csq in (chess.D1, chess.A1, chess.H1, chess.G1, chess.B1, chess.F1, chess.C1):
                if sq_id[csq] not in kept and sq_id[csq] not in sac_w_pool:
                    sac_w_pool.append(sq_id[csq]); temp_protect.add(sq_id[csq])
                    if len(sac_w_pool) >= 2: break

        need_b_sacs = sum(len(t[1]) for t in wp_cap_tasks) + (1 if passed_spec is not None else 0)
        sac_b_pool = []
        if need_b_sacs > 0:
            for csq in (chess.D8, chess.A8, chess.H8, chess.G8, chess.B8, chess.F8, chess.C8):
                if sq_id[csq] not in kept and sq_id[csq] not in sac_b_pool:
                    sac_b_pool.append(sq_id[csq]); temp_protect.add(sq_id[csq])
                    if len(sac_b_pool) >= need_b_sacs: break
            if len(sac_b_pool) < need_b_sacs: continue

        # Track special pawn IDs so CLEAR never moves them early!
        spec_pawn_ids = {t[0] for t in wp_cap_tasks} | {t[0] for t in w_promo_tasks} | {t[0] for t in b_promo_tasks}
        for x in (pass_wp_id, pass_bp_id, dbl_bp_id, corner_wp_id, corner_bp_id):
            if x is not None: spec_pawn_ids.add(x)

        ok = True
        dbl_b_done = (dbl_bp_id is None)
        pass_bp_done = (passed_spec is None)
        pass_wp_done = (passed_spec is None)
        corner_w_done = (corner_wp_id is None)
        corner_b_cap_done = (not corner_bp_need_cap)
        corner_b_done = (corner_bp_id is None)
        phase = "CLEAR"

        for step in range(360):
            if b.halfmove_clock >= 44 or b.is_game_over(claim_draw=False):
                ok = False; break

            unwanted = [i for i in id_sq if i not in kept and i not in temp_protect]
            if phase == "CLEAR" and not unwanted:
                phase = "SPECIAL"
            wp_caps_done = all(len(t[1]) == 0 for t in wp_cap_tasks)
            w_promos_done = all(t[3] for t in w_promo_tasks)
            b_promos_done = all(t[3] for t in b_promo_tasks)
            if phase == "SPECIAL" and wp_caps_done and w_promos_done and b_promos_done and dbl_b_done and pass_bp_done and pass_wp_done and corner_w_done and corner_b_done:
                temp_protect.discard(w_sweep)
                for sid in sac_w_pool: temp_protect.discard(sid)
                for sid in sac_b_pool: temp_protect.discard(sid)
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
                pawn_files = {chess.square_file(sq) for sq, pc in b.piece_map().items() if pc.piece_type == chess.PAWN}
                blocker_sq = None
                for sq, pc in b.piece_map().items():
                    if pc.piece_type != chess.PAWN and chess.square_file(sq) in pawn_files and sq_id[sq] not in frozen:
                        blocker_sq = sq; break
                if cr_now == rights and toks_now == expect_tokens_sorted and not b.has_legal_en_passant() and not b.is_check() and blocker_sq is None:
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
                elif blocker_sq is not None and b.piece_at(blocker_sq).color == b.turn:
                    bm = [m for m in leg if m.from_square == blocker_sq and not b.is_capture(m) and chess.square_file(m.to_square) not in pawn_files]
                    if bm: chosen = rng.choice(bm)
                if chosen is None:
                    cands = []
                    for m in leg:
                        mid = sq_id[m.from_square]
                        if mid in frozen or b.is_capture(m) or m.promotion: continue
                        if b.piece_at(m.from_square).piece_type == chess.PAWN and mid in kept: continue
                        b.push(m); chk = b.is_check(); b.pop()
                        sc = (100 if chk else 0) + (10 if chess.square_file(m.to_square) in pawn_files else 0) + rng.random()
                        cands.append((sc, m))
                    if not cands: ok = False; break
                    cands.sort(key=lambda x: x[0]); chosen = cands[0][1]
                do_move(chosen)
                continue

            # Clear unwanted castling rights early
            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.WHITE and (b.castling_rights & (chess.BB_H1 | chess.BB_A1)):
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km and step > 4: do_move(rng.choice(km)); continue
            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.BLACK and rights == 0 and (b.castling_rights & (chess.BB_H8 | chess.BB_A8)):
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km and step > 4: do_move(rng.choice(km)); continue

            # Active cap targets allowed in SPECIAL
            active_wp_cap = None
            for t in wp_cap_tasks:
                if t[1]: active_wp_cap = t; break
            active_sac_b = next((sid for sid in sac_b_pool if sid in id_sq), None)
            active_sac_w = next((sid for sid in sac_w_pool if sid in id_sq), None)

            protected = kept | temp_protect
            turn = b.turn
            valid = []
            for m in b.legal_moves:
                mid = sq_id[m.from_square]
                if mid in frozen: continue
                pc = b.piece_at(m.from_square)
                if pc.piece_type == chess.PAWN and mid in kept:
                    if mid not in spec_pawn_ids: continue
                    if phase == "CLEAR": continue
                if b.is_capture(m):
                    csq = m.to_square
                    if b.is_en_passant(m): csq = m.to_square + (-8 if turn == chess.WHITE else 8)
                    cid = sq_id[csq]
                    if cid in protected:
                        ok_spec = False
                        if phase == "SPECIAL":
                            if active_wp_cap is not None and mid == active_wp_cap[0] and m.to_square == active_wp_cap[1][0] and cid in sac_b_pool:
                                ok_spec = True
                            if mid == pass_wp_id and pass_bp_done and not pass_wp_done and m.to_square == chess.square(pass_file, pass_wp_rk) and cid in sac_b_pool:
                                ok_spec = True
                            if mid == dbl_bp_id and not dbl_b_done and m.to_square == dbl_b_target_sq and cid in sac_w_pool:
                                ok_spec = True
                            if mid == corner_bp_id and not corner_b_cap_done and m.to_square == corner_bp_cap_sq and cid in sac_w_pool:
                                ok_spec = True
                        if not ok_spec: continue
                valid.append(m)

            if not valid: ok = False; break
            chosen = None

            if phase == "SPECIAL":
                # 1) White pawn capture tasks (for doubled/tripled White pawns!)
                if active_wp_cap is not None:
                    pid, tgts = active_wp_cap[0], active_wp_cap[1]
                    tgt_sq = tgts[0]
                    cur_sq = id_sq[pid]
                    pre_rk = chess.square_rank(tgt_sq) - 1
                    if turn == chess.WHITE:
                        if chess.square_rank(cur_sq) == pre_rk and abs(chess.square_file(cur_sq) - chess.square_file(tgt_sq)) == 1:
                            for m in valid:
                                if m.from_square == cur_sq and m.to_square == tgt_sq:
                                    chosen = m; tgts.pop(0)
                                    if not tgts: frozen.add(pid)
                                    break
                        elif chess.square_rank(cur_sq) < pre_rk:
                            cands = [m for m in valid if m.from_square == cur_sq and chess.square_file(m.to_square) == chess.square_file(cur_sq) and chess.square_rank(m.to_square) <= pre_rk]
                            if cands: chosen = max(cands, key=lambda m: chess.square_rank(m.to_square))
                            else:
                                bsq = cur_sq + 8
                                if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                                    bm = [m for m in valid if m.from_square == bsq]
                                    if bm: chosen = rng.choice(bm)
                    else:
                        if active_sac_b is not None and id_sq[active_sac_b] != tgt_sq:
                            ms = shortest_step_toward(b, id_sq[active_sac_b], {tgt_sq},
                                                      {id_sq[i] for i in protected if i in id_sq and i != active_sac_b})
                            if ms in valid: chosen = ms

                # 2) Corner promotions
                if chosen is None and not corner_w_done and turn == chess.WHITE:
                    cur = id_sq[corner_wp_id]
                    for m in valid:
                        if m.from_square == cur and chess.square_file(m.to_square) == corner_wp_file:
                            if m.promotion == chess.BISHOP: chosen = m; corner_w_done = True; frozen.add(corner_wp_id); break
                            elif not m.promotion: chosen = m; break
                    if chosen is None:
                        bsq = cur + 8
                        if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                            bm = [m for m in valid if m.from_square == bsq]
                            if bm: chosen = rng.choice(bm)

                if chosen is None and not corner_b_done:
                    if not corner_b_cap_done:
                        if turn == chess.BLACK:
                            for m in valid:
                                if sq_id[m.from_square] == corner_bp_id and m.to_square == corner_bp_cap_sq:
                                    chosen = m; corner_b_cap_done = True; break
                        else:
                            if active_sac_w is not None and id_sq[active_sac_w] != corner_bp_cap_sq:
                                ms = shortest_step_toward(b, id_sq[active_sac_w], {corner_bp_cap_sq},
                                                          {id_sq[i] for i in protected if i in id_sq and i != active_sac_w})
                                if ms in valid: chosen = ms
                    elif turn == chess.BLACK:
                        cur = id_sq[corner_bp_id]
                        for m in valid:
                            if m.from_square == cur and chess.square_file(m.to_square) == corner_bp_file:
                                if m.promotion == chess.BISHOP: chosen = m; corner_b_done = True; frozen.add(corner_bp_id); break
                                elif not m.promotion: chosen = m; break
                        if chosen is None:
                            bsq = cur - 8
                            if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                                bm = [m for m in valid if m.from_square == bsq]
                                if bm: chosen = rng.choice(bm)
                    else:
                        cur = id_sq[corner_bp_id]; bsq = cur - 8
                        if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                            wm = [m for m in valid if m.from_square == bsq]
                            if wm: chosen = rng.choice(wm)

                # 3) Passed pawn
                if chosen is None and not pass_bp_done:
                    if turn == chess.BLACK:
                        cur = id_sq[pass_bp_id]
                        if chess.square_rank(cur) == pass_bp_rk: pass_bp_done = True; frozen.add(pass_bp_id)
                        else:
                            cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == pass_file and chess.square_rank(m.to_square) >= pass_bp_rk]
                            if cands:
                                chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                                if chess.square_rank(chosen.to_square) == pass_bp_rk: pass_bp_done = True; frozen.add(pass_bp_id)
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

                if chosen is None and pass_bp_done and not pass_wp_done and wp_caps_done:
                    target_cap_sq = chess.square(pass_file, pass_wp_rk)
                    target_pre_sq = chess.square(pass_wp_src_file, pass_wp_rk - 1)
                    if turn == chess.WHITE:
                        cur = id_sq[pass_wp_id]
                        if cur == target_pre_sq:
                            for m in valid:
                                if m.from_square == cur and m.to_square == target_cap_sq:
                                    chosen = m; pass_wp_done = True; frozen.add(pass_wp_id); break
                        else:
                            cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == pass_wp_src_file and chess.square_rank(m.to_square) <= pass_wp_rk - 1]
                            if cands: chosen = max(cands, key=lambda m: chess.square_rank(m.to_square))
                            else:
                                bsq = cur + 8
                                if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                                    wm = [m for m in valid if m.from_square == bsq]
                                    if wm: chosen = rng.choice(wm)
                    else:
                        if active_sac_b is not None and id_sq[active_sac_b] != target_cap_sq:
                            ms = shortest_step_toward(b, id_sq[active_sac_b], {target_cap_sq},
                                                      {id_sq[i] for i in protected if i in id_sq and i != active_sac_b})
                            if ms in valid: chosen = ms

                # 4) Doubled black pawn
                if chosen is None and not dbl_b_done and (doubled_bp_file != pass_file or pass_wp_done) and corner_b_cap_done:
                    tgt_rk = chess.square_rank(dbl_b_target_sq)
                    pre_sq = chess.square(dbl_bp_src_file, tgt_rk + 1)
                    if turn == chess.BLACK:
                        cur = id_sq[dbl_bp_id]
                        if cur == pre_sq:
                            for m in valid:
                                if m.from_square == cur and m.to_square == dbl_b_target_sq:
                                    chosen = m; dbl_b_done = True; frozen.add(dbl_bp_id); break
                        else:
                            cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == dbl_bp_src_file and chess.square_rank(m.to_square) >= tgt_rk + 1]
                            if cands: chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                    else:
                        if active_sac_w is not None and id_sq[active_sac_w] != dbl_b_target_sq:
                            ms = shortest_step_toward(b, id_sq[active_sac_w], {dbl_b_target_sq},
                                                      {id_sq[i] for i in protected if i in id_sq and i != active_sac_w})
                            if ms in valid: chosen = ms

                # 5) White promotions (sequentially, up to 2!)
                if chosen is None and turn == chess.WHITE:
                    for wt in w_promo_tasks:
                        if wt[3]: continue
                        cur = id_sq[wt[0]]
                        for m in valid:
                            if m.from_square == cur and chess.square_file(m.to_square) == wt[1]:
                                if m.promotion == wt[2]: chosen = m; wt[3] = True; break
                                elif not m.promotion: chosen = m; break
                        if chosen is None:
                            bsq = cur + 8
                            if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                                bm = [m for m in valid if m.from_square == bsq]
                                if bm: chosen = rng.choice(bm)
                        break

                # 6) Black promotions
                if chosen is None and turn == chess.BLACK:
                    for bt in b_promo_tasks:
                        if bt[3]: continue
                        cur = id_sq[bt[0]]
                        for m in valid:
                            if m.from_square == cur and chess.square_file(m.to_square) == bt[1]:
                                if m.promotion == bt[2]: chosen = m; bt[3] = True; break
                                elif not m.promotion: chosen = m; break
                        if chosen is None:
                            bsq = cur - 8
                            if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                                bm = [m for m in valid if m.from_square == bsq]
                                if bm: chosen = rng.choice(bm)
                        break

            # CLEAR & CLEANUP
            if chosen is None:
                caps = [m for m in valid if b.is_capture(m) and not m.promotion and sq_id[m.from_square] not in spec_pawn_ids]
                if caps:
                    chosen = min(caps, key=lambda m: (-20 if (b.piece_at(m.to_square) and b.piece_at(m.to_square).piece_type == chess.PAWN) else 0) + rng.random())

            if chosen is None:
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
        if cr_now != rights or toks_now != expect_tokens_sorted or b.has_legal_en_passant() or b.is_check():
            continue

        pm = b.piece_map()
        if corner_spec == 'a1' and pm.get(chess.A1) != chess.Piece(chess.BISHOP, chess.BLACK): continue
        if corner_spec == 'h1' and pm.get(chess.H1) != chess.Piece(chess.BISHOP, chess.BLACK): continue
        if corner_spec == 'a8' and pm.get(chess.A8) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec == 'h8' and pm.get(chess.H8) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec == 'c1' and pm.get(chess.C1) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec == 'f1' and pm.get(chess.F1) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec is None:
            if pm.get(56)==chess.Piece(chess.BISHOP,True) and pm.get(49)==chess.Piece(chess.PAWN,False): continue
            if pm.get(63)==chess.Piece(chess.BISHOP,True) and pm.get(54)==chess.Piece(chess.PAWN,False): continue
            if pm.get(0)==chess.Piece(chess.BISHOP,False) and pm.get(9)==chess.Piece(chess.PAWN,True): continue
            if pm.get(7)==chess.Piece(chess.BISHOP,False) and pm.get(14)==chess.Piece(chess.PAWN,True): continue
            if pm.get(2)==chess.Piece(chess.BISHOP,True) and pm.get(9)==chess.Piece(chess.PAWN,True) and pm.get(11)==chess.Piece(chess.PAWN,True): continue
            if pm.get(5)==chess.Piece(chess.BISHOP,True) and pm.get(12)==chess.Piece(chess.PAWN,True) and pm.get(14)==chess.Piece(chess.PAWN,True): continue

        # Verify pawn ranks!
        pawns_ok = True
        for sq, pc in pm.items():
            if pc.piece_type == chess.PAWN:
                fl, rk = chess.square_file(sq), chess.square_rank(sq)
                if pc.color == chess.WHITE:
                    if fl == pass_file:
                        if wp_counts[fl] == 1 and rk != pass_wp_rk: pawns_ok = False
                        if wp_counts[fl] == 2 and rk not in (1, pass_wp_rk): pawns_ok = False
                    elif wp_counts[fl] == 1:
                        if rk != 1: pawns_ok = False
                    elif wp_counts[fl] == 2:
                        if rk not in (1, 2, 3): pawns_ok = False
                    elif wp_counts[fl] == 3:
                        if rk not in (1, 2, 3): pawns_ok = False
                else:
                    if fl == pass_file:
                        if bp_counts[fl] == 1 and rk != pass_bp_rk: pawns_ok = False
                        if bp_counts[fl] == 2 and rk not in (pass_bp_rk, pass_bp_rk - 1, 5, 6): pawns_ok = False
                    elif bp_counts[fl] == 1:
                        if rk != 6: pawns_ok = False
                    elif bp_counts[fl] == 2:
                        if rk not in (5, 6): pawns_ok = False
        if not pawns_ok: continue

        try:
            verify_prefix_strict(moves, rights)
            return moves
        except AssertionError:
            continue
    return None

def parse_spec(line):
    tok0 = line.strip().split()[0]
    parts = tok0.split("|")
    sig_part = parts[0]
    passed, corner = None, None
    for p in parts[1:]:
        if p.startswith("PASS:"):
            _, fl_ch, rk_str = p.split(":")
            passed = (chess.FILE_NAMES.index(fl_ch), int(rk_str))
        elif p.startswith("CORNER:"):
            corner = p.split(":")[1]
    r_part, p_part = sig_part.split(":")
    return int(r_part[1:]), p_part.split(","), passed, corner

def worker(task):
    idx, seed_off, line = task
    rights, tokens, passed, corner = parse_spec(line)
    moves = build_kpb_prefix(rights, tokens, passed_spec=passed, corner_spec=corner, max_attempts=350, seed_offset=seed_off)
    return idx, seed_off, line.strip().split()[0], moves

def main():
    in_path = sys.argv[1]
    out_path = sys.argv[2]
    copies = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    raw = [ln.strip() for ln in open(in_path) if ln.strip()]
    tasks = [(i, s, ln) for i, ln in enumerate(raw) for s in range(copies)]
    print(f"Building {len(tasks)} KPB prefixes ({len(raw)} specs x {copies}) across 14 cores...", flush=True)
    ok_cnt, fails, results = 0, [], []
    with ProcessPoolExecutor(max_workers=14) as ex:
        futs = [ex.submit(worker, t) for t in tasks]
        for fut in as_completed(futs):
            i, s, spec, moves = fut.result()
            if moves is not None:
                ok_cnt += 1
                results.append((i, s, f"kpb_{i}_{s} " + " ".join(moves)))
            else:
                fails.append((s, spec))
            done = ok_cnt + len(fails)
            if done % 200 == 0 or done == len(tasks):
                print(f"  progress: {done}/{len(tasks)} (ok={ok_cnt}, fail={len(fails)})", flush=True)
    results.sort()
    with open(out_path, "w") as out:
        for _, _, line in results:
            out.write(line + "\n")
    print(f"DONE: built & verified {ok_cnt}/{len(tasks)} -> {out_path}")
    if fails:
        print(f"FAILED ({len(fails)}):", fails[:25])

if __name__ == "__main__":
    main()
