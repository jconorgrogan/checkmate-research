#!/usr/bin/env python3
"""
Builds ALL Pass-3 specialized K+P+B+... prefixes (including:
  - Black-capture passed pawn method: keeps Pb2/Pg2 FROZEN while pushing a2->a(r+1)
    and capturing b(r+1)xa(r) to create Pa@a(r+1) + pa@a(r) + Pb@b2!
  - Sandwich same-file (:S): keeps pa7 FROZEN, pushes a2->a(r+1), captures b(r+1)xa(r)
    to create pa7 > Pa(r+1) > pa(r)!
  - Double-White + Black (:W): keeps Pa2 FROZEN, captures b->a(r+1), pushes pa7->a(r)
    or b->a(r) to create Pa > pa > Pa!
  - En passant 2-ply predecessors (7-piece +p)!
  - Corner/c1/f1 bishop pockets!
Strictly verified in python-chess 2.0.0 for BOTH White-first and reflected Black-first games.
Runs with modest worker count (6 workers) to respect sibling swarm agents.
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

def build_pass3_prefix(rights, tokens, passed_list=None, corner_spec=None, max_attempts=350, seed_offset=0):
    """
    passed_list: list of (file_idx, wp_rk, is_sandwich_S, is_w_below_W)
      Note: wp_rk is 0-based (2..6 = ranks 3..7), bp_rk = wp_rk - 1 (1..5 = ranks 2..6).
      We support BOTH:
        - Black-capture mode: push White's original `file_idx` pawn up to wp_rk,
          and capture an adjacent Black pawn `(file_idx±1) -> (file_idx, bp_rk)`!
          (Works even when Pb2 is frozen AND works for Sandwich `:S` with pa7 frozen!)
        - White-capture mode: push Black's original `file_idx` pawn down to bp_rk,
          and capture an adjacent White pawn `(file_idx±1) -> (file_idx, wp_rk)`!
    """
    w_pawns, w_bishops, w_knights, w_rooks = [], [], 0, 0
    b_pawns, b_bishops, b_knights = [], [], 0
    b_rooks_locked, b_rooks_free, b_queens = [], 0, 0

    for t in tokens:
        if t[0] == 'P': w_pawns.append(chess.FILE_NAMES.index(t[1]))
        elif t[0] == 'B': w_bishops.append(t[1])
        elif t == 'N': w_knights += 1
        elif t == 'R': w_rooks += 1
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
    passed_list = passed_list or []
    # For now handle 1st passed spec (all our 389 specs have <= 1 passed file!)
    pspec = passed_list[0] if passed_list else None
    pass_file = pspec[0] if pspec else None
    pass_wp_rk = pspec[1] if pspec else None
    pass_bp_rk = (pass_wp_rk - 1) if pspec else None
    pass_sand_S = (pspec[2] and bp_counts[pass_file] >= 2) if pspec else False
    pass_w_below = (pspec[3] and wp_counts[pass_file] >= 2) if pspec else False

    for attempt in range(max_attempts):
        rng = random.Random(60013 * (attempt + seed_offset * 1000) + hash((rights, tuple(expect_tokens_sorted), tuple(passed_list), corner_spec)) % 999983)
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

        used_wp_files = set()
        used_bp_files = set()
        # General pawn-move tasks!
        # wp_tasks: list of [pid, list_of_(target_sq, is_capture)]
        # bp_tasks: list of [pid, list_of_(target_sq, is_capture)]
        wp_tasks = []
        bp_tasks = []

        # Assign all non-pass_file pawns first
        # Special case: CORNER:a1 with Pa in wp_counts -> push Pa2 to a3 FIRST (not frozen on a2!) so Black b3xa2 -> a2-a1=b works!
        # Special case: CORNER:h1 with Ph in wp_counts -> push Ph2 to h3 FIRST (not frozen on h2!) so Black g3xh2 -> h2-h1=b works!
        for wf in sorted(wp_counts.keys()):
            if wf == pass_file: continue
            psq = chess.square(wf, 1)
            kept.add(sq_id[psq]); used_wp_files.add(wf)
            if (corner_spec == 'a1' and wf == 0) or (corner_spec == 'h1' and wf == 7):
                wp_tasks.append([sq_id[psq], [(chess.square(wf, 2), False)]])
            else:
                frozen.add(sq_id[psq])
        for bf in sorted(bp_counts.keys()):
            if bf == pass_file: continue
            psq = chess.square(bf, 6)
            kept.add(sq_id[psq]); frozen.add(sq_id[psq]); used_bp_files.add(bf)

        # Now handle pass_file (if any)!
        # Decide mode: BLACK-CAPTURE mode vs WHITE-CAPTURE mode!
        # Black-capture mode:
        #   - White keeps original `pass_file` pawn, pushes it UP to (pass_file, pass_wp_rk) [non-cap!]
        #   - If wp_counts[pass_file] == 2 (e.g., Pa,Pa,pa): ALSO capture a 2nd White pawn onto (pass_file, 2 or pass_wp_rk+1)!
        #   - Black uses adjacent `(pass_file ± 1)` pawn, walks down to rank `pass_bp_rk + 1`, captures onto `(pass_file, pass_bp_rk)`!
        #   - If bp_counts[pass_file] == 2 AND pass_sand_S (pa7 > Pa > pa): keep original `(pass_file, 6)` FROZEN!
        #   - If bp_counts[pass_file] == 2 AND NOT pass_sand_S (Pa > pa > pa): ALSO walk original `(pass_file, 6)` down? No, push White up AFTER Black drops, OR capture TWO Black pawns below White!
        use_black_cap_mode = False
        if pass_file is not None:
            b_adj = [af for af in (pass_file - 1, pass_file + 1) if 0 <= af < 8 and af not in used_bp_files]
            w_adj = [af for af in (pass_file - 1, pass_file + 1) if 0 <= af < 8 and af not in used_wp_files]
            if pass_sand_S or (not w_adj) or (b_adj and attempt % 2 == 0):
                use_black_cap_mode = True
            if use_black_cap_mode and not b_adj:
                use_black_cap_mode = False
            if not use_black_cap_mode and not w_adj:
                continue

            if use_black_cap_mode:
                # 1) White pawn(s) on pass_file:
                if not pass_w_below:
                    # Push original White pawn on pass_file up to (pass_file, pass_wp_rk)!
                    wpid = sq_id[chess.square(pass_file, 1)]
                    kept.add(wpid); used_wp_files.add(pass_file)
                    wp_tasks.append([wpid, [(chess.square(pass_file, pass_wp_rk), False)]])
                    if wp_counts[pass_file] == 2:
                        # Need a 2nd White pawn on pass_file ABOVE pass_bp_rk (at pass_wp_rk + 1, or if pass_wp_rk==6 at rank 2 below? Wait: if pass_wp_rk==2, rank 3 & 4!)
                        # Actually if Pa,Pa,pa|PASS:a:2 (both Pa above pa2!): push a2->a4 (rk 3) and capture b2->b3->a4? Better: a2->a3 (rk 2) and b2->b3->a4 (rk 3)!
                        w_adj2 = [af for af in (pass_file - 1, pass_file + 1) if 0 <= af < 8 and af not in used_wp_files]
                        if not w_adj2:
                            # Use dist-2 White pawn!
                            d2 = [pass_file + 2 * d for d in (-1, 1) if 0 <= pass_file + 2 * d < 8 and (pass_file + 2 * d) not in used_wp_files]
                            if not d2: continue
                            f2 = rng.choice(d2); fm = (pass_file + f2) // 2
                            used_wp_files.add(f2); wpid2 = sq_id[chess.square(f2, 1)]; kept.add(wpid2)
                            tgt2 = chess.square(pass_file, min(6, pass_wp_rk + 1))
                            wp_tasks.append([wpid2, [(chess.square(fm, 2), True), (tgt2, True)]])
                        else:
                            af = rng.choice(w_adj2); used_wp_files.add(af)
                            wpid2 = sq_id[chess.square(af, 1)]; kept.add(wpid2)
                            tgt2 = chess.square(pass_file, min(6, pass_wp_rk + 1))
                            wp_tasks.append([wpid2, [(tgt2, True)]])
                else:
                    # pass_w_below (Pa2 < pa < Pa): keep pass_file@rank2 frozen, capture 2nd White pawn onto pass_wp_rk!
                    psq = chess.square(pass_file, 1); kept.add(sq_id[psq]); frozen.add(sq_id[psq]); used_wp_files.add(pass_file)
                    if not w_adj: continue
                    af = rng.choice(w_adj); used_wp_files.add(af)
                    wpid2 = sq_id[chess.square(af, 1)]; kept.add(wpid2)
                    wp_tasks.append([wpid2, [(chess.square(pass_file, pass_wp_rk), True)]])

                # 2) Black pawn(s) on pass_file:
                if pass_sand_S:
                    # Keep original (pass_file, 6) FROZEN above White!
                    psq = chess.square(pass_file, 6); kept.add(sq_id[psq]); frozen.add(sq_id[psq]); used_bp_files.add(pass_file)
                    baf = rng.choice(b_adj); used_bp_files.add(baf)
                    bpid = sq_id[chess.square(baf, 6)]; kept.add(bpid)
                    bp_tasks.append([bpid, [(chess.square(pass_file, pass_bp_rk), True)]])
                else:
                    # Capture 1 adjacent Black pawn onto (pass_file, pass_bp_rk)!
                    baf = rng.choice(b_adj); used_bp_files.add(baf)
                    bpid = sq_id[chess.square(baf, 6)]; kept.add(bpid)
                    bp_tasks.append([bpid, [(chess.square(pass_file, pass_bp_rk), True)]])
                    if bp_counts[pass_file] == 2:
                        # Need 2nd Black pawn BELOW pass_bp_rk (at pass_bp_rk - 1, via other neighbor or dist-2)!
                        if pass_bp_rk <= 1: continue
                        b_adj2 = [af for af in (pass_file - 1, pass_file + 1) if 0 <= af < 8 and af not in used_bp_files]
                        if b_adj2:
                            baf2 = rng.choice(b_adj2); used_bp_files.add(baf2)
                            bpid2 = sq_id[chess.square(baf2, 6)]; kept.add(bpid2)
                            bp_tasks.append([bpid2, [(chess.square(pass_file, pass_bp_rk - 1), True)]])
                        else:
                            d2 = [pass_file + 2 * d for d in (-1, 1) if 0 <= pass_file + 2 * d < 8 and (pass_file + 2 * d) not in used_bp_files]
                            if not d2: continue
                            f2 = rng.choice(d2); fm = (pass_file + f2) // 2
                            used_bp_files.add(f2); bpid2 = sq_id[chess.square(f2, 6)]; kept.add(bpid2)
                            bp_tasks.append([bpid2, [(chess.square(fm, 5), True), (chess.square(pass_file, pass_bp_rk - 1), True)]])
            else:
                # White-capture mode (Black drops original pass_file pawn to pass_bp_rk, White captures from w_adj onto pass_wp_rk!)
                bpid = sq_id[chess.square(pass_file, 6)]; kept.add(bpid); used_bp_files.add(pass_file)
                bp_tasks.append([bpid, [(chess.square(pass_file, pass_bp_rk), False)]])
                if bp_counts[pass_file] == 2:
                    if pass_bp_rk <= 1: continue
                    b_adj2 = [af for af in (pass_file - 1, pass_file + 1) if 0 <= af < 8 and af not in used_bp_files]
                    if not b_adj2: continue
                    baf2 = rng.choice(b_adj2); used_bp_files.add(baf2)
                    bpid2 = sq_id[chess.square(baf2, 6)]; kept.add(bpid2)
                    bp_tasks.append([bpid2, [(chess.square(pass_file, pass_bp_rk - 1), True)]])
                af = rng.choice(w_adj); used_wp_files.add(af)
                wpid = sq_id[chess.square(af, 1)]; kept.add(wpid)
                wp_tasks.append([wpid, [(chess.square(pass_file, pass_wp_rk), True)]])
                if wp_counts[pass_file] == 2:
                    if pass_w_below:
                        psq = chess.square(pass_file, 1); kept.add(sq_id[psq]); frozen.add(sq_id[psq]); used_wp_files.add(pass_file)
                    else:
                        w_adj2 = [af2 for af2 in (pass_file - 1, pass_file + 1) if 0 <= af2 < 8 and af2 not in used_wp_files]
                        if not w_adj2: continue
                        af2 = rng.choice(w_adj2); used_wp_files.add(af2)
                        wpid2 = sq_id[chess.square(af2, 1)]; kept.add(wpid2)
                        wp_tasks.append([wpid2, [(chess.square(pass_file, min(6, pass_wp_rk + 1)), True)]])

        # Non-pass doubled/tripled White pawns
        extra_ok = True
        for wf, cnt in sorted(wp_counts.items()):
            if wf == pass_file or cnt == 1: continue
            if cnt == 2:
                adj = [af for af in (wf - 1, wf + 1) if 0 <= af < 8 and af not in used_wp_files]
                if adj:
                    af = rng.choice(adj); used_wp_files.add(af)
                    pid = sq_id[chess.square(af, 1)]; kept.add(pid)
                    wp_tasks.append([pid, [(chess.square(wf, 2), True)]])
                else:
                    adj2 = [wf + 2 * d for d in (-1, 1) if 0 <= wf + 2 * d < 8 and (wf + 2 * d) not in used_wp_files]
                    if adj2:
                        f2 = rng.choice(adj2); fm = (wf + f2) // 2
                        used_wp_files.add(f2); pid = sq_id[chess.square(f2, 1)]; kept.add(pid)
                        wp_tasks.append([pid, [(chess.square(fm, 2), True), (chess.square(wf, 3), True)]])
                    else:
                        adj3 = [wf + 3 * d for d in (-1, 1) if 0 <= wf + 3 * d < 8 and (wf + 3 * d) not in used_wp_files]
                        if not adj3: extra_ok = False; break
                        f3 = rng.choice(adj3); sgn = 1 if wf > f3 else -1
                        used_wp_files.add(f3); pid = sq_id[chess.square(f3, 1)]; kept.add(pid)
                        wp_tasks.append([pid, [(chess.square(f3 + sgn, 2), True), (chess.square(f3 + 2 * sgn, 3), True), (chess.square(wf, 4), True)]])
            elif cnt == 3:
                adj1 = [af for af in (wf - 1, wf + 1) if 0 <= af < 8 and af not in used_wp_files]
                if len(adj1) == 2:
                    used_wp_files.add(adj1[0]); used_wp_files.add(adj1[1])
                    p1 = sq_id[chess.square(adj1[0], 1)]; p2 = sq_id[chess.square(adj1[1], 1)]
                    kept.add(p1); kept.add(p2)
                    wp_tasks.append([p1, [(chess.square(wf, 2), True)]])
                    wp_tasks.append([p2, [(chess.square(wf, 3), True)]])
                elif len(adj1) == 1:
                    fa = adj1[0]; fb = wf + 2 * (fa - wf)
                    if not (0 <= fb < 8) or fb in used_wp_files: extra_ok = False; break
                    used_wp_files.add(fa); used_wp_files.add(fb)
                    p1 = sq_id[chess.square(fa, 1)]; p2 = sq_id[chess.square(fb, 1)]
                    kept.add(p1); kept.add(p2)
                    wp_tasks.append([p1, [(chess.square(wf, 2), True)]])
                    wp_tasks.append([p2, [(chess.square(fa, 2), True), (chess.square(wf, 3), True)]])
                else:
                    extra_ok = False; break
        if not extra_ok: continue

        # Non-pass doubled Black pawns
        for bf, cnt in sorted(bp_counts.items()):
            if bf == pass_file or cnt == 1: continue
            adj = [af for af in (bf - 1, bf + 1) if 0 <= af < 8 and af not in used_bp_files]
            if not adj: extra_ok = False; break
            af = rng.choice(adj); used_bp_files.add(af)
            pid = sq_id[chess.square(af, 6)]; kept.add(pid)
            bp_tasks.append([pid, [(chess.square(bf, 5), True)]])
        if not extra_ok: continue

        # Bishops, knights, queens, corner pockets
        wb_rem = list(w_bishops); bb_rem = list(b_bishops)
        corner_wp_id, corner_wp_file = None, None
        corner_bp_id, corner_bp_file = None, None
        if corner_spec == 'a8':
            if 'L' not in wb_rem or 0 in used_wp_files: continue
            wb_rem.remove('L'); corner_wp_file = 0; corner_wp_id = sq_id[chess.A2]; kept.add(corner_wp_id); used_wp_files.add(0)
        elif corner_spec == 'h8':
            if 'D' not in wb_rem or 7 in used_wp_files: continue
            wb_rem.remove('D'); corner_wp_file = 7; corner_wp_id = sq_id[chess.H2]; kept.add(corner_wp_id); used_wp_files.add(7)
        elif corner_spec == 'b8':
            if 'D' not in wb_rem or 1 in used_wp_files: continue
            wb_rem.remove('D'); corner_wp_file = 1; corner_wp_id = sq_id[chess.B2]; kept.add(corner_wp_id); used_wp_files.add(1)
        elif corner_spec == 'g8':
            if 'L' not in wb_rem or 6 in used_wp_files: continue
            wb_rem.remove('L'); corner_wp_file = 6; corner_wp_id = sq_id[chess.G2]; kept.add(corner_wp_id); used_wp_files.add(6)
        elif corner_spec == 'a1':
            if 'D' not in bb_rem: continue
            bb_rem.remove('D'); corner_bp_file = 0
            # If Pa is in wp_counts (pushed to a3!), Black must capture b3xa2 -> a2-a1=b!
            if 0 in wp_counts:
                fsrc = 1 if 1 not in used_bp_files else -1
                if fsrc < 0: continue
                corner_bp_id = sq_id[chess.square(fsrc, 6)]; kept.add(corner_bp_id); used_bp_files.add(fsrc)
            else:
                fsrc = 0 if 0 not in used_bp_files else 1
                if fsrc in used_bp_files: continue
                corner_bp_id = sq_id[chess.square(fsrc, 6)]; kept.add(corner_bp_id); used_bp_files.add(fsrc)
        elif corner_spec == 'h1':
            if 'L' not in bb_rem: continue
            bb_rem.remove('L'); corner_bp_file = 7
            if 7 in wp_counts:
                fsrc = 6 if 6 not in used_bp_files else -1
                if fsrc < 0: continue
                corner_bp_id = sq_id[chess.square(fsrc, 6)]; kept.add(corner_bp_id); used_bp_files.add(fsrc)
            else:
                fsrc = 7 if 7 not in used_bp_files else 6
                if fsrc in used_bp_files: continue
                corner_bp_id = sq_id[chess.square(fsrc, 6)]; kept.add(corner_bp_id); used_bp_files.add(fsrc)
        elif corner_spec == 'c1':
            if 'D' not in wb_rem: continue
            wb_rem.remove('D'); kept.add(sq_id[chess.C1]); frozen.add(sq_id[chess.C1])
        elif corner_spec == 'f1':
            if 'L' not in wb_rem: continue
            wb_rem.remove('L'); kept.add(sq_id[chess.F1]); frozen.add(sq_id[chess.F1])

        c1_sealed = (1 in wp_counts and 3 in wp_counts and pass_file != 1 and pass_file != 3)
        f1_sealed = (4 in wp_counts and 6 in wp_counts and pass_file != 4 and pass_file != 6)
        if 'D' in wb_rem and not c1_sealed and sq_id[chess.C1] not in kept:
            kept.add(sq_id[chess.C1]); wb_rem.remove('D')
        if 'L' in wb_rem and not f1_sealed and sq_id[chess.F1] not in kept:
            kept.add(sq_id[chess.F1]); wb_rem.remove('L')
        wn_pool = [chess.B1, chess.G1]
        for _ in range(min(2, w_knights)): kept.add(sq_id[wn_pool.pop(0)])
        wr_pool = [chess.A1, chess.H1]
        for _ in range(min(2, w_rooks)): kept.add(sq_id[wr_pool.pop(0)])
        w_need_promos = [('B', c) for c in wb_rem] + [('N', None)] * max(0, w_knights - 2)

        if 'L' in bb_rem: kept.add(sq_id[chess.C8]); bb_rem.remove('L')
        if 'D' in bb_rem: kept.add(sq_id[chess.F8]); bb_rem.remove('D')
        b_need_promos = [('b', c) for c in bb_rem]
        bn_pool = [chess.B8, chess.G8]
        for _ in range(min(2, b_knights)): kept.add(sq_id[bn_pool.pop(0)])
        for _ in range(max(0, b_knights - 2)): b_need_promos.append(('n', None))
        if b_queens >= 1: kept.add(sq_id[chess.D8])
        for _ in range(max(0, b_queens - 1)): b_need_promos.append(('q', None))

        w_promo_tasks = []
        promo_ok = True
        for ptype, pcol in w_need_promos:
            need_c = None if pcol is None else (1 if pcol == 'L' else 0)
            blocked = set(used_wp_files) | set(bp_counts.keys())
            if 1 in bp_counts: blocked.add(0)
            if 6 in bp_counts: blocked.add(7)
            cands = [f for f in range(8) if f not in blocked and (need_c is None or sq_color(chess.square(f, 7)) == need_c)]
            if not cands:
                cands = [f for f in range(8) if f not in used_wp_files and (need_c is None or sq_color(chess.square(f, 7)) == need_c)
                         and not (1 in bp_counts and f == 0) and not (6 in bp_counts and f == 7)]
            if not cands: promo_ok = False; break
            pf = rng.choice(cands); used_wp_files.add(pf)
            pid = sq_id[chess.square(pf, 1)]; kept.add(pid)
            w_promo_tasks.append([pid, pf, chess.BISHOP if ptype == 'B' else chess.KNIGHT, False])
        if not promo_ok: continue

        b_promo_tasks = []
        for ptype, pcol in b_need_promos:
            need_c = None if pcol is None else (1 if pcol == 'L' else 0)
            blocked = set(used_bp_files) | set(wp_counts.keys())
            if 1 in wp_counts: blocked.add(0)
            if 6 in wp_counts: blocked.add(7)
            cands = [f for f in range(8) if f not in blocked and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            if not cands:
                cands = [f for f in range(8) if f not in used_bp_files and (need_c is None or sq_color(chess.square(f, 0)) == need_c)]
            if not cands: promo_ok = False; break
            pf = rng.choice(cands); used_bp_files.add(pf)
            pid = sq_id[chess.square(pf, 6)]; kept.add(pid)
            b_promo_tasks.append([pid, pf, {'b': chess.BISHOP, 'q': chess.QUEEN, 'n': chess.KNIGHT}[ptype], False])
        if not promo_ok: continue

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

        w_sweep = sq_id[chess.D1]; b_sweep = sq_id[chess.D8]
        temp_protect = set()
        if w_sweep not in kept: temp_protect.add(w_sweep)
        if b_sweep not in kept: temp_protect.add(b_sweep)

        corner_bp_need_cap = (corner_bp_id is not None and chess.square_file(id_sq[corner_bp_id]) != corner_bp_file)
        # If Pa/Ph pushed to rank 3 (0-based 2), capture onto rank 2 (0-based 1) via b3xa2 / g3xh2!
        corner_bp_cap_rk = 1 if ((corner_spec == 'a1' and 0 in wp_counts) or (corner_spec == 'h1' and 7 in wp_counts)) else 5
        corner_bp_cap_sq = chess.square(corner_bp_file, corner_bp_cap_rk) if corner_bp_need_cap else None

        need_w_sacs = sum(1 for t in bp_tasks for _, isc in t[1] if isc) + (1 if corner_bp_need_cap else 0)
        need_b_sacs = sum(1 for t in wp_tasks for _, isc in t[1] if isc)
        sac_w_pool, sac_b_pool = [], []
        if need_w_sacs > 0:
            for csq in (chess.D1, chess.A1, chess.H1, chess.G1, chess.B1, chess.F1, chess.C1):
                if sq_id[csq] not in kept and sq_id[csq] not in sac_w_pool:
                    sac_w_pool.append(sq_id[csq]); temp_protect.add(sq_id[csq])
                    if len(sac_w_pool) >= need_w_sacs: break
            if len(sac_w_pool) < need_w_sacs: continue
        if need_b_sacs > 0:
            for csq in (chess.D8, chess.A8, chess.H8, chess.G8, chess.B8, chess.F8, chess.C8):
                if sq_id[csq] not in kept and sq_id[csq] not in sac_b_pool:
                    sac_b_pool.append(sq_id[csq]); temp_protect.add(sq_id[csq])
                    if len(sac_b_pool) >= need_b_sacs: break
            if len(sac_b_pool) < need_b_sacs: continue

        spec_pawn_ids = {t[0] for t in wp_tasks} | {t[0] for t in bp_tasks} | {t[0] for t in w_promo_tasks} | {t[0] for t in b_promo_tasks}
        if corner_wp_id is not None: spec_pawn_ids.add(corner_wp_id)
        if corner_bp_id is not None: spec_pawn_ids.add(corner_bp_id)

        ok = True
        corner_w_done = (corner_wp_id is None)
        corner_b_cap_done = (not corner_bp_need_cap)
        corner_b_done = (corner_bp_id is None)
        phase = "CLEAR"

        # Task execution order in SPECIAL:
        #   - If use_black_cap_mode: do White pawn tasks FIRST (so a2 reaches a(r+1) BEFORE b(r+1)xa(r)!), THEN Black pawn tasks!
        #   - Otherwise: do Black pawn tasks FIRST (so a7 drops to a(r) BEFORE b(r)xa(r+1)!), THEN White pawn tasks!
        for step in range(380):
            if b.halfmove_clock >= 44 or b.is_game_over(claim_draw=False):
                ok = False; break

            unwanted = [i for i in id_sq if i not in kept and i not in temp_protect]
            if phase == "CLEAR" and not unwanted:
                phase = "SPECIAL"
            wp_done = all(len(t[1]) == 0 for t in wp_tasks)
            bp_done = all(len(t[1]) == 0 for t in bp_tasks)
            w_pr_done = all(t[3] for t in w_promo_tasks)
            b_pr_done = all(t[3] for t in b_promo_tasks)
            if phase == "SPECIAL" and wp_done and bp_done and w_pr_done and b_pr_done and corner_w_done and corner_b_done:
                temp_protect.discard(w_sweep)
                for sid in sac_w_pool: temp_protect.discard(sid)
                for sid in sac_b_pool: temp_protect.discard(sid)
                phase = "CLEANUP"
            if phase == "CLEANUP":
                unwanted_w = [i for i in id_sq if i not in kept and b.piece_at(id_sq[i]).color == chess.WHITE]
                cr_cur, _ = board_sig_tokens(b)
                if not unwanted_w and cr_cur == rights:
                    temp_protect.clear()
                if not [i for i in id_sq if i not in kept]:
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
                        if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m): chosen = m; break
                elif b.turn == chess.BLACK and (cr_now & ~rights):
                    for m in leg:
                        if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m): chosen = m; break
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
                        cands.append(((100 if chk else 0) + (10 if chess.square_file(m.to_square) in pawn_files else 0) + rng.random(), m))
                    if not cands: ok = False; break
                    cands.sort(key=lambda x: x[0]); chosen = cands[0][1]
                do_move(chosen); continue

            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.WHITE and (b.castling_rights & (chess.BB_H1 | chess.BB_A1)):
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km and step > 4: do_move(rng.choice(km)); continue
            if phase in ("CLEAR", "SPECIAL", "CLEANUP") and b.turn == chess.BLACK and rights == 0 and (b.castling_rights & (chess.BB_H8 | chess.BB_A8)):
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km and step > 4: do_move(rng.choice(km)); continue

            # Find currently active pawn task!
            active_wp = next((t for t in wp_tasks if t[1]), None)
            active_bp = next((t for t in bp_tasks if t[1]), None)
            # Enforce ordering between wp and bp!
            do_wp_now = (active_wp is not None) and (use_black_cap_mode or bp_done)
            do_bp_now = (active_bp is not None) and ((not use_black_cap_mode) or wp_done)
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
                    if mid not in spec_pawn_ids or phase == "CLEAR": continue
                if b.is_capture(m):
                    csq = m.to_square
                    if b.is_en_passant(m): csq = m.to_square + (-8 if turn == chess.WHITE else 8)
                    cid = sq_id[csq]
                    if cid in protected:
                        ok_spec = False
                        if phase == "SPECIAL":
                            if do_wp_now and mid == active_wp[0] and active_wp[1][0][1] and m.to_square == active_wp[1][0][0] and cid in sac_b_pool:
                                ok_spec = True
                            if do_bp_now and mid == active_bp[0] and active_bp[1][0][1] and m.to_square == active_bp[1][0][0] and cid in sac_w_pool:
                                ok_spec = True
                            if mid == corner_bp_id and not corner_b_cap_done and m.to_square == corner_bp_cap_sq and cid in sac_w_pool:
                                ok_spec = True
                        if not ok_spec: continue
                valid.append(m)

            if not valid: ok = False; break
            chosen = None

            if phase == "SPECIAL":
                # Execute active White pawn task
                if do_wp_now:
                    pid, tgts = active_wp[0], active_wp[1]
                    tgt_sq, is_cap = tgts[0]
                    cur_sq = id_sq[pid]
                    if cur_sq == tgt_sq:
                        tgts.pop(0)
                        if not tgts: frozen.add(pid)
                    elif is_cap:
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
                    else:
                        # Straight push to tgt_sq!
                        tgt_rk = chess.square_rank(tgt_sq)
                        if turn == chess.WHITE:
                            cands = [m for m in valid if m.from_square == cur_sq and chess.square_file(m.to_square) == chess.square_file(cur_sq) and chess.square_rank(m.to_square) <= tgt_rk]
                            if cands:
                                chosen = max(cands, key=lambda m: chess.square_rank(m.to_square))
                                if chosen.to_square == tgt_sq:
                                    tgts.pop(0)
                                    if not tgts: frozen.add(pid)
                            else:
                                bsq = cur_sq + 8
                                if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                                    bm = [m for m in valid if m.from_square == bsq]
                                    if bm: chosen = rng.choice(bm)
                        else:
                            bsq = cur_sq + 8
                            if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                                bm = [m for m in valid if m.from_square == bsq]
                                if bm: chosen = rng.choice(bm)

                # Execute active Black pawn task
                if chosen is None and do_bp_now:
                    pid, tgts = active_bp[0], active_bp[1]
                    tgt_sq, is_cap = tgts[0]
                    cur_sq = id_sq[pid]
                    if cur_sq == tgt_sq:
                        tgts.pop(0)
                        if not tgts: frozen.add(pid)
                    elif is_cap:
                        pre_rk = chess.square_rank(tgt_sq) + 1
                        if turn == chess.BLACK:
                            if chess.square_rank(cur_sq) == pre_rk and abs(chess.square_file(cur_sq) - chess.square_file(tgt_sq)) == 1:
                                for m in valid:
                                    if m.from_square == cur_sq and m.to_square == tgt_sq:
                                        chosen = m; tgts.pop(0)
                                        if not tgts: frozen.add(pid)
                                        break
                            elif chess.square_rank(cur_sq) > pre_rk:
                                cands = [m for m in valid if m.from_square == cur_sq and chess.square_file(m.to_square) == chess.square_file(cur_sq) and chess.square_rank(m.to_square) >= pre_rk]
                                if cands: chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                                else:
                                    bsq = cur_sq - 8
                                    if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                                        bm = [m for m in valid if m.from_square == bsq]
                                        if bm: chosen = rng.choice(bm)
                        else:
                            if active_sac_w is not None and id_sq[active_sac_w] != tgt_sq:
                                ms = shortest_step_toward(b, id_sq[active_sac_w], {tgt_sq},
                                                          {id_sq[i] for i in protected if i in id_sq and i != active_sac_w})
                                if ms in valid: chosen = ms
                    else:
                        tgt_rk = chess.square_rank(tgt_sq)
                        if turn == chess.BLACK:
                            cands = [m for m in valid if m.from_square == cur_sq and chess.square_file(m.to_square) == chess.square_file(cur_sq) and chess.square_rank(m.to_square) >= tgt_rk]
                            if cands:
                                chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                                if chosen.to_square == tgt_sq:
                                    tgts.pop(0)
                                    if not tgts: frozen.add(pid)
                            else:
                                bsq = cur_sq - 8
                                if bsq in sq_id and b.piece_at(bsq).color == chess.BLACK:
                                    bm = [m for m in valid if m.from_square == bsq]
                                    if bm: chosen = rng.choice(bm)
                        else:
                            bsq = cur_sq - 8
                            if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                                bm = [m for m in valid if m.from_square == bsq]
                                if bm: chosen = rng.choice(bm)

                # Corner promotions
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

                if chosen is None and not corner_b_done and bp_done and wp_done:
                    if not corner_b_cap_done:
                        cur = id_sq[corner_bp_id]
                        pre_rk = corner_bp_cap_rk + 1
                        if turn == chess.BLACK:
                            if chess.square_rank(cur) == pre_rk:
                                for m in valid:
                                    if m.from_square == cur and m.to_square == corner_bp_cap_sq:
                                        chosen = m; corner_b_cap_done = True; break
                            else:
                                cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == chess.square_file(cur) and chess.square_rank(m.to_square) >= pre_rk]
                                if cands: chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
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
                            bm = [m for m in valid if m.from_square == bsq]
                            if bm: chosen = rng.choice(bm)

                # Normal promotions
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
        if corner_spec == 'b8' and pm.get(chess.B8) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec == 'g8' and pm.get(chess.G8) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec == 'c1' and pm.get(chess.C1) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec == 'f1' and pm.get(chess.F1) != chess.Piece(chess.BISHOP, chess.WHITE): continue
        if corner_spec is None:
            if pm.get(56)==chess.Piece(chess.BISHOP,True) and pm.get(49)==chess.Piece(chess.PAWN,False): continue
            if pm.get(63)==chess.Piece(chess.BISHOP,True) and pm.get(54)==chess.Piece(chess.PAWN,False): continue
            if pm.get(0)==chess.Piece(chess.BISHOP,False) and pm.get(9)==chess.Piece(chess.PAWN,True): continue
            if pm.get(7)==chess.Piece(chess.BISHOP,False) and pm.get(14)==chess.Piece(chess.PAWN,True): continue
            if pm.get(2)==chess.Piece(chess.BISHOP,True) and pm.get(9)==chess.Piece(chess.PAWN,True) and pm.get(11)==chess.Piece(chess.PAWN,True): continue
            if pm.get(5)==chess.Piece(chess.BISHOP,True) and pm.get(12)==chess.Piece(chess.PAWN,True) and pm.get(14)==chess.Piece(chess.PAWN,True): continue

        # Verify passed/sandwich order on pass_file!
        if pass_file is not None:
            wrs = sorted(chess.square_rank(sq) for sq, pc in pm.items() if pc.piece_type == chess.PAWN and pc.color == chess.WHITE and chess.square_file(sq) == pass_file)
            brs = sorted(chess.square_rank(sq) for sq, pc in pm.items() if pc.piece_type == chess.PAWN and pc.color == chess.BLACK and chess.square_file(sq) == pass_file)
            if not wrs or not brs: continue
            if pass_sand_S:
                if not (brs[0] == pass_bp_rk and wrs[0] == pass_wp_rk and brs[-1] == 6): continue
            elif pass_w_below:
                if not (wrs[0] == 1 and brs[0] == pass_bp_rk and wrs[-1] == pass_wp_rk): continue
            else:
                if wrs[0] != pass_wp_rk or brs[-1] != pass_bp_rk: continue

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
    passed_list, corner = [], None
    for p in parts[1:]:
        if p.startswith("PASS:"):
            sub = p.split(":")
            fl = chess.FILE_NAMES.index(sub[1])
            rk = int(sub[2])
            flags = sub[3:]
            passed_list.append((fl, rk, "S" in flags, "W" in flags))
        elif p.startswith("CORNER:"):
            corner = p.split(":")[1]
    r_part, p_part = sig_part.split(":")
    return int(r_part[1:]), p_part.split(","), passed_list, corner

def worker(task):
    idx, seed_off, line = task
    rights, tokens, passed_list, corner = parse_spec(line)
    moves = build_pass3_prefix(rights, tokens, passed_list=passed_list, corner_spec=corner, max_attempts=350, seed_offset=seed_off)
    return idx, seed_off, line.strip().split()[0], moves

def main():
    in_path = sys.argv[1]
    out_path = sys.argv[2]
    copies = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    raw = [ln.strip() for ln in open(in_path) if ln.strip() and not ln.startswith("OTHER:") and not ln.startswith("DEEP3:")]
    tasks = [(i, s, ln) for i, ln in enumerate(raw) for s in range(copies)]
    print(f"Building {len(tasks)} Pass-3 prefixes ({len(raw)} specs x {copies}) across 6 workers...", flush=True)
    ok_cnt, fails, results = 0, [], []
    with ProcessPoolExecutor(max_workers=6) as ex:
        futs = [ex.submit(worker, t) for t in tasks]
        for fut in as_completed(futs):
            i, s, spec, moves = fut.result()
            if moves is not None:
                ok_cnt += 1
                results.append((i, s, f"p3k_{i}_{s} " + " ".join(moves)))
            else:
                fails.append((s, spec))
            done = ok_cnt + len(fails)
            if done % 100 == 0 or done == len(tasks):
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
