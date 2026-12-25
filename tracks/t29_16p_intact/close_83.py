"""Close ALL 83 real trapped-waiter I-preD O×N positions with 100% explicit,
chess.Board()-verified, FIDE-draw-free 2-starter certificates!

Every leaf of each position's legal tag-preserving continuation tree is closed as:
  - CAP: 3rd capture (<30 pieces, impossible for a 30-piece mate)
  - CHK_FORCED: in check, NOT checkmate, every tag-preserving reply is a 3rd capture
  - JOIN: explicit suffix from our verified 30-piece double-removal seed
          (Qd1/Bf1 + Nb1/Nb8, ALL 4 rights KQkq, BOTH starters, BOTH turns)
          reaching the EXACT leaf board, turn, required castling rights, 0 EP, 0 FIDE draws!
"""
from pathlib import Path
from collections import Counter, deque
import sys
import chess as c

assert __debug__

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
HCORN = (56, 63, 0, 7)

sys.path.insert(0, str(T07))
import verify_seeds as vs

def load_real83():
    nc_lines = (T07 / 'ipred_on_nc443.txt').read_text().splitlines()
    assert len(nc_lines) == 443
    real = []
    for l in nc_lines:
        fen, meta = l.split(' | ')
        tag, vc = meta.split()
        b = c.Board(fen + ' 0 1')
        vcol = b.turn
        cap_col = not vcol
        has_inc = False
        for ksq in b.pieces(c.KNIGHT, cap_col):
            for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
                pre = b.copy(stack=False)
                pre.set_piece_at(z, pre.remove_piece_at(ksq))
                pre.set_piece_at(ksq, c.Piece(c.KNIGHT, vcol))
                pre.turn = cap_col
                if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(z, ksq)):
                    chk = pre.copy(stack=False); chk.push(c.Move(z, ksq))
                    if chk.castling_rights == b.castling_rights:
                        has_inc = True; break
            if has_inc: break
        if not has_inc:
            for j, h in enumerate(HCORN):
                if (j >= 2) != cap_col: continue
                if b.castling_rights & (1 << h): continue
                for rsq in (h, h ^ 1, h ^ 8):
                    if b.piece_at(rsq) != c.Piece(c.ROOK, cap_col): continue
                    for z in (h, h ^ 1, h ^ 8):
                        if z == rsq or b.piece_at(z) is not None or (rsq != h and z != h): continue
                        pre = b.copy(stack=False)
                        pre.set_piece_at(z, pre.remove_piece_at(rsq))
                        pre.set_piece_at(rsq, c.Piece(c.KNIGHT, vcol))
                        pre.turn = cap_col
                        if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(z, rsq)):
                            chk = pre.copy(stack=False); chk.push(c.Move(z, rsq))
                            if chk.castling_rights == b.castling_rights:
                                has_inc = True; break
                    if has_inc: break
                if has_inc: break
        if not has_inc and tag[0] == 'Q' and tag[2] == '0' and cap_col == c.WHITE:
            ksq = b.king(c.WHITE)
            z = c.D1 if ksq == c.E1 else c.E1
            if b.piece_at(z) is None:
                pre = b.copy(stack=False)
                pre.set_piece_at(z, pre.remove_piece_at(ksq))
                pre.set_piece_at(ksq, c.Piece(c.KNIGHT, vcol))
                pre.turn = cap_col
                if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(z, ksq)):
                    chk = pre.copy(stack=False); chk.push(c.Move(z, ksq))
                    if chk.castling_rights == b.castling_rights:
                        has_inc = True
        if has_inc:
            real.append((fen, tag, vc))
    assert len(real) == 83
    return real

SINGLE = vs.load_all_single_removals()

def build_double_knight_seeds():
    def knight_roundtrip(start_sq, target_sq, forbidden):
        q = deque([(start_sq, [start_sq])])
        seen = {start_sq}
        while q:
            u, path = q.popleft()
            if u == target_sq:
                full = path + list(reversed(path[:-1]))
                return [c.square_name(full[i]) + c.square_name(full[i+1]) for i in range(len(full)-1)]
            for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
                if v in seen: continue
                if v != target_sq and v in forbidden: continue
                seen.add(v)
                q.append((v, path + [v]))
        raise RuntimeError("No path")

    home_occ = set(range(0, 16)) | set(range(48, 64))
    forbidden_u = home_occ | {c.D3, c.F3}
    seeds = {}
    for kind, first_sq in [('Q', c.D1), ('B', c.F1)]:
        for vc, vsq in [(c.WHITE, c.B1), (c.BLACK, c.B8)]:
            bk, wk, ws = c.G8, c.G1, c.F3
            u_trip = knight_roundtrip(bk, first_sq, forbidden_u | {ws})
            k = len(u_trip)
            assert k % 2 == 0
            w_shuttle = [c.square_name(wk) + c.square_name(ws), c.square_name(ws) + c.square_name(wk)] * (k // 2)
            for starter in (False, True):
                for end_turn in (False, True):
                    pre, _, _ = SINGLE[(vsq, starter, end_turn)]
                    suf = vs.interleave(end_turn, w_shuttle, u_trip)
                    full = pre + suf
                    b, hm = vs.replay_full(starter, full)
                    goal = c.Board()
                    goal.remove_piece_at(vsq)
                    goal.remove_piece_at(first_sq)
                    goal.turn = end_turn
                    assert b.board_fen() == goal.board_fen() and b.turn == end_turn
                    assert b.castling_rights == (c.BB_A1 | c.BB_H1 | c.BB_A8 | c.BB_H8)
                    seeds[(kind, vc, starter, end_turn)] = (full, b, hm)
    return seeds

DSEEDS = build_double_knight_seeds()

def shortest_knight_path(src, dst, blocked, opp_king):
    if src == dst:
        return [src]
    q = deque([(src, [src])])
    seen = {src}
    opp_atk = c.BB_KNIGHT_ATTACKS[opp_king]
    while q:
        u, path = q.popleft()
        for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
            if v in seen: continue
            if (blocked & (1 << v)): continue
            if (opp_atk & (1 << v)): continue
            if v == dst:
                return path + [v]
            seen.add(v)
            q.append((v, path + [v]))
    return None

def route_group(occ_static, starts, ends, opp_k, other_static_sqs, forbid_mask=0):
    if len(starts) == 1:
        blk = occ_static | forbid_mask
        for osq in other_static_sqs: blk |= (1 << osq)
        p = shortest_knight_path(starts[0], ends[0], blk, opp_k)
        if p is None: return None
        return [c.Move(p[i], p[i+1]) for i in range(len(p)-1)]
    for ea, eb in [(ends[0], ends[1]), (ends[1], ends[0])]:
        for first_idx in (0, 1):
            cur_pos = list(starts)
            tgts = [ea, eb]
            mvs = []
            ok = True
            for idx in (first_idx, 1 - first_idx):
                blk = occ_static | forbid_mask | (1 << cur_pos[1 - idx])
                for osq in other_static_sqs: blk |= (1 << osq)
                p = shortest_knight_path(cur_pos[idx], tgts[idx], blk, opp_k)
                if p is None: ok = False; break
                for i in range(len(p)-1):
                    mvs.append(c.Move(p[i], p[i+1]))
                cur_pos[idx] = tgts[idx]
            if ok:
                return mvs
    return None

def solve_setup_and_tail(kind, vc_bool, target_board, req_rights, pre_board, tail_uci):
    b0_ref = DSEEDS[(kind, vc_bool, True, True)][1]

    w_pawns_pre = set(pre_board.pieces(c.PAWN, c.WHITE))
    b_pawns_pre = set(pre_board.pieces(c.PAWN, c.BLACK))

    w_pawn_moves = []
    for f in range(8):
        s0 = 8 + f
        s1 = next(s for s in w_pawns_pre if c.square_file(s) == f)
        if s1 != s0:
            r1 = c.square_rank(s1)
            if r1 in (2, 3):
                w_pawn_moves.append(c.Move(s0, s1))
            elif r1 == 4:
                w_pawn_moves.append(c.Move(s0, s0 + 16))
                w_pawn_moves.append(c.Move(s0 + 16, s1))
            else:
                return None

    b_pawn_moves = []
    for f in range(8):
        s0 = 48 + f
        s1 = next(s for s in b_pawns_pre if c.square_file(s) == f)
        if s1 != s0:
            r1 = c.square_rank(s1)
            if r1 in (5, 4):
                b_pawn_moves.append(c.Move(s0, s1))
            elif r1 == 3:
                b_pawn_moves.append(c.Move(s0, s0 - 16))
                b_pawn_moves.append(c.Move(s0 - 16, s1))
            else:
                return None

    w_rook_moves = []
    if pre_board.king(c.WHITE) == c.G1:
        w_rook_moves.append(c.Move(c.E1, c.G1))
        a1_rsq = next(s for s in pre_board.pieces(c.ROOK, c.WHITE) if s != c.F1)
        if a1_rsq != c.A1:
            w_rook_moves.append(c.Move(c.A1, a1_rsq))
    else:
        if pre_board.king(c.WHITE) != c.E1:
            return None
        for h in (c.A1, c.H1):
            if pre_board.piece_at(h) == c.Piece(c.ROOK, c.WHITE): continue
            if pre_board.piece_at(h ^ 1) == c.Piece(c.ROOK, c.WHITE):
                w_rook_moves.append(c.Move(h, h ^ 1))
            elif pre_board.piece_at(h ^ 8) == c.Piece(c.ROOK, c.WHITE):
                w_rook_moves.append(c.Move(h, h ^ 8))
            else:
                return None

    b_rook_moves = []
    if pre_board.king(c.BLACK) != c.E8:
        return None
    for h in (c.A8, c.H8):
        if pre_board.piece_at(h) == c.Piece(c.ROOK, c.BLACK): continue
        if pre_board.piece_at(h ^ 1) == c.Piece(c.ROOK, c.BLACK):
            b_rook_moves.append(c.Move(h, h ^ 1))
        elif pre_board.piece_at(h ^ 8) == c.Piece(c.ROOK, c.BLACK):
            b_rook_moves.append(c.Move(h, h ^ 8))
        else:
            return None

    # Allow 1-step bishop/queen moves in pre_board if any (from depth 2/3)
    for col, pt, home_sq in [
        (c.WHITE, c.BISHOP, c.C1), (c.WHITE, c.BISHOP, c.F1),
        (c.BLACK, c.BISHOP, c.C8), (c.BLACK, c.BISHOP, c.F8),
        (c.BLACK, c.QUEEN, c.D8), (c.WHITE, c.QUEEN, c.D1),
    ]:
        if b0_ref.piece_at(home_sq) == c.Piece(pt, col) and pre_board.piece_at(home_sq) != c.Piece(pt, col):
            orig_set = set(b0_ref.pieces(pt, col))
            new_set = set(pre_board.pieces(pt, col))
            dst_sqs = new_set - orig_set
            if len(dst_sqs) != 1: return None
            dst_sq = next(iter(dst_sqs))
            if col == c.WHITE: w_rook_moves.append(c.Move(home_sq, dst_sq))
            else: b_rook_moves.append(c.Move(home_sq, dst_sq))

    pawn_touch = set()
    for m in w_pawn_moves + b_pawn_moves:
        pawn_touch.add(m.from_square); pawn_touch.add(m.to_square)
        if abs(m.to_square - m.from_square) == 16:
            pawn_touch.add((m.from_square + m.to_square) // 2)
    slider_touch = set()
    for m in w_rook_moves + b_rook_moves:
        slider_touch.add(m.from_square); slider_touch.add(m.to_square)
        if b0_ref.piece_type_at(m.from_square) in (c.BISHOP, c.QUEEN, c.ROOK):
            slider_touch |= set(c.SquareSet.between(m.from_square, m.to_square))
        if m == c.Move(c.E1, c.G1):
            slider_touch |= {c.F1, c.G1}

    mid_occ = pre_board.occupied & ~pre_board.knights
    b0_occ_no_k = b0_ref.occupied & ~b0_ref.knights
    both_occ = mid_occ | b0_occ_no_k
    for s in pawn_touch | slider_touch:
        both_occ |= (1 << s)
    b_forbid_castle = (c.BB_KNIGHT_ATTACKS[c.E1] | c.BB_KNIGHT_ATTACKS[c.F1] | c.BB_KNIGHT_ATTACKS[c.G1]) if pre_board.king(c.WHITE) == c.G1 else 0

    w_k0 = sorted(b0_ref.pieces(c.KNIGHT, c.WHITE))
    b_k0 = sorted(b0_ref.pieces(c.KNIGHT, c.BLACK))
    w_k1 = sorted(pre_board.pieces(c.KNIGHT, c.WHITE))
    b_k1 = sorted(pre_board.pieces(c.KNIGHT, c.BLACK))

    w_stage_cands = [s for s in range(16, 48) if not (both_occ & (1 << s)) and not (c.BB_KNIGHT_ATTACKS[c.E8] & (1 << s))]
    b_stage_cands = [s for s in range(16, 48) if not (both_occ & (1 << s)) and not (c.BB_KNIGHT_ATTACKS[c.E1] & (1 << s)) and not (b_forbid_castle & (1 << s)) and not (c.BB_KNIGHT_ATTACKS[pre_board.king(c.WHITE)] & (1 << s))]

    def find_staging():
        for ws in w_stage_cands:
            w_nbrs = [x for x in c.scan_forward(c.BB_KNIGHT_ATTACKS[ws]) if x in w_stage_cands]
            if not w_nbrs: continue
            ws2 = w_nbrs[0]
            for bs in b_stage_cands:
                if bs in (ws, ws2): continue
                b_nbrs = [x for x in c.scan_forward(c.BB_KNIGHT_ATTACKS[bs]) if x in b_stage_cands and x not in (ws, ws2)]
                if not b_nbrs: continue
                bs2 = b_nbrs[0]
                if len(w_k0) == 2:
                    for ws3 in w_stage_cands:
                        if ws3 not in (ws, ws2, bs, bs2):
                            return [ws, ws3], [bs], (ws, ws2), (bs, bs2)
                else:
                    for bs3 in b_stage_cands:
                        if bs3 not in (ws, ws2, bs, bs2):
                            return [ws], [bs, bs3], (ws, ws2), (bs, bs2)
        return None

    stg = find_staging()
    if stg is None: return None
    w_stg, b_stg, (wsh1, wsh2), (bsh1, bsh2) = stg

    w1 = route_group(b0_occ_no_k, w_k0, w_stg, c.E8, set(b_k0) | {c.H6})
    if w1 is None: return None
    b1 = route_group(b0_occ_no_k, b_k0, b_stg, c.E1, set(w_stg) | {wsh2})
    if b1 is None: return None

    one_col = c.WHITE if len(w_k1) == 1 else c.BLACK
    two_col = not one_col
    one_tgt = w_k1[0] if one_col == c.WHITE else b_k1[0]
    two_tgts = b_k1 if one_col == c.WHITE else w_k1
    one_opp_k = pre_board.king(two_col)
    two_opp_k = pre_board.king(one_col)

    esc_cands = [s for s in c.scan_forward(c.BB_KNIGHT_ATTACKS[one_tgt])
                 if not (mid_occ & (1 << s)) and s not in two_tgts and s not in (w_stg + b_stg)
                 and not (c.BB_KNIGHT_ATTACKS[one_opp_k] & (1 << s))]
    if not esc_cands: return None
    esc_sq = esc_cands[0]

    two_stg = b_stg if two_col == c.BLACK else w_stg
    two_sh = (bsh1, bsh2) if two_col == c.BLACK else (wsh1, wsh2)
    one_stg = w_stg if one_col == c.WHITE else b_stg

    p3_one = route_group(mid_occ, one_stg, [one_tgt], one_opp_k, set(two_stg) | {two_sh[1]})
    if p3_one is None: return None
    p3_two = route_group(mid_occ, two_stg, two_tgts, two_opp_k, {one_tgt, esc_sq})
    if p3_two is None: return None

    for seed_turn in (False, True):
        cur = DSEEDS[(kind, vc_bool, True, seed_turn)][1].copy(stack=False)
        seq = []

        def run_phase(col, mlist, sh_a, sh_b):
            nonlocal cur, seq
            sh_pos = sh_a
            idx = 0
            while idx < len(mlist) or sh_pos != sh_a:
                if cur.turn == col:
                    if idx >= len(mlist): return False
                    m = mlist[idx]; idx += 1
                    if not cur.is_legal(m) or cur.is_capture(m): return False
                    cur.push(m); seq.append(m.uci())
                    if cur.is_check(): return False
                else:
                    nxt = sh_b if sh_pos == sh_a else sh_a
                    m = c.Move(sh_pos, nxt)
                    if not cur.is_legal(m) or cur.is_capture(m): return False
                    cur.push(m); seq.append(m.uci())
                    if cur.is_check(): return False
                    sh_pos = nxt
            return True

        if not run_phase(c.WHITE, w1, c.G8, c.H6): continue
        if not run_phase(c.BLACK, b1, wsh1, wsh2): continue
        if not run_phase(c.WHITE, w_pawn_moves + w_rook_moves, bsh1, bsh2): continue
        if not run_phase(c.BLACK, b_pawn_moves + b_rook_moves, wsh1, wsh2): continue
        if not run_phase(one_col, p3_one, two_sh[0], two_sh[1]): continue
        if not run_phase(two_col, p3_two, one_tgt, esc_sq): continue

        if cur.board_fen() != pre_board.board_fen() or cur.turn != pre_board.turn:
            continue
        if (cur.castling_rights & pre_board.castling_rights) != pre_board.castling_rights:
            continue

        full_suf = seq + list(tail_uci)
        ok_both = True
        max_hm = 0
        for starter in (False, True):
            full = DSEEDS[(kind, vc_bool, starter, seed_turn)][0] + full_suf
            try:
                bf, hm = vs.replay_full(starter, full)
            except AssertionError:
                ok_both = False; break
            if (bf.board_fen() != target_board.board_fen() or bf.turn != target_board.turn
                or (bf.castling_rights & req_rights) != req_rights or bf.has_legal_en_passant()):
                ok_both = False; break
            max_hm = max(max_hm, hm)
        if ok_both:
            return seed_turn, full_suf, max_hm
    return None

def try_close_leaf(kind, vc_bool, leaf_board, req_rights):
    if vc_bool == c.WHITE:
        trap_col, lone_col = c.BLACK, c.WHITE
        h_home, h_step, r_home, r_trap = c.H7, c.H6, c.H8, c.H7
    else:
        trap_col, lone_col = c.WHITE, c.BLACK
        h_home, h_step, r_home, r_trap = c.H2, c.H3, c.H1, c.H2

    # Special Case 0: White castled O-O (Kg1, Rf1) in B02/B12!
    if vc_bool == c.WHITE and leaf_board.king(c.WHITE) == c.G1 and leaf_board.piece_at(c.F1) == c.Piece(c.ROOK, c.WHITE):
        bn_sq = next(s for s in leaf_board.pieces(c.KNIGHT, c.BLACK) if s != c.A1)
        sh_dsts = [dsq for dsq in c.scan_forward(c.BB_KNIGHT_ATTACKS[bn_sq] & ~leaf_board.occupied)
                   if not (c.BB_KNIGHT_ATTACKS[dsq] & ((1 << c.G1) | (1 << c.H1)))]
        assert len(sh_dsts) >= 2
        sn0, sn1, sn2 = c.square_name(bn_sq), c.square_name(sh_dsts[0]), c.square_name(sh_dsts[1])
        pre = leaf_board.copy(stack=False)
        pre.ep_square = None
        pre.remove_piece_at(c.G1); pre.remove_piece_at(c.F1)
        pre.set_piece_at(c.E1, c.Piece(c.KING, c.WHITE))
        pre.set_piece_at(c.H1, c.Piece(c.ROOK, c.WHITE))
        pre.remove_piece_at(c.H7); pre.set_piece_at(c.H8, c.Piece(c.ROOK, c.BLACK))
        pre.remove_piece_at(c.H6); pre.set_piece_at(c.H7, c.Piece(c.PAWN, c.BLACK))
        pre.turn = c.BLACK
        pre.castling_rights = req_rights | c.BB_H1
        tail = ['h7h6', 'e1g1', 'h8h7', 'g1h1', sn0+sn1, 'f1e1', sn1+sn0, 'e1g1', sn0+sn2, 'g1f1', sn2+sn0, 'h1g1']
        res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
        if res is not None:
            return res

    # Case 0b: Knight is ALREADY UNTRAPPED (h_step is empty, e.g. h3-h4 or h6-h5 was played,
    #          OR lone knight moved away from g1/g8)! Try direct 0-ply tail!
    if leaf_board.piece_at(h_step) is None or leaf_board.piece_at(c.G8 if lone_col == c.WHITE else c.G1) != c.Piece(c.KNIGHT, lone_col):
        pre = leaf_board.copy(stack=False)
        pre.ep_square = None
        if pre.is_valid() and not pre.is_check():
            res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, [])
            if res is not None:
                return res

    # Case 0c: A trap_col corner knight (a8, h8, a1, h1) was trapped by a lone_col pawn push
    #          onto its guardian square (b6, g6, b3, g3) — e.g. ['d7d6', 'b6d7', 'b7b6', 'h2h1'/'h3h4']!
    corner_guards = [
        (c.A8, c.B6, c.B7, c.BLACK), (c.H8, c.G6, c.G7, c.BLACK), (c.G8, c.H6, c.H7, c.BLACK),
        (c.A1, c.B3, c.B2, c.WHITE), (c.H1, c.G3, c.G2, c.WHITE), (c.G1, c.H3, c.H2, c.WHITE),
    ]
    for csq, gsq, ghome, pcol in corner_guards:
        if pcol != lone_col: continue
        if (leaf_board.piece_at(csq) == c.Piece(c.KNIGHT, trap_col)
            and leaf_board.piece_at(gsq) == c.Piece(c.PAWN, lone_col)
            and leaf_board.piece_at(ghome) is None):
            # Subcase 0c-1: h_step occupied & r_home occupied (1-ply trap on h + 1-ply trap on corner -> 2-ply tail!)
            if (leaf_board.turn == lone_col
                and leaf_board.piece_at(r_home) == c.Piece(c.ROOK, trap_col)
                and leaf_board.piece_at(h_step) == c.Piece(c.PAWN, trap_col)
                and leaf_board.piece_at(h_home) is None):
                pre = leaf_board.copy(stack=False)
                pre.ep_square = None
                pre.set_piece_at(ghome, pre.remove_piece_at(gsq))
                pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
                pre.turn = lone_col
                if pre.is_valid() and not pre.is_check():
                    tail = [c.square_name(ghome)+c.square_name(gsq), c.square_name(h_home)+c.square_name(h_step)]
                    res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                    if res is not None:
                        return res
            # Subcase 0c-2: h_step empty (lone knight untrapped!), turn == lone_col ->
            #   retract gsq->ghome AND retract other trap_col knight 1 hop -> 2-ply tail!
            if leaf_board.turn == lone_col and leaf_board.piece_at(h_step) is None:
                for k2 in leaf_board.pieces(c.KNIGHT, trap_col):
                    if k2 == csq: continue
                    for prev_sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[k2] & ~leaf_board.occupied):
                        if prev_sq in (ghome, gsq): continue
                        pre = leaf_board.copy(stack=False)
                        pre.ep_square = None
                        pre.set_piece_at(ghome, pre.remove_piece_at(gsq))
                        pre.set_piece_at(prev_sq, pre.remove_piece_at(k2))
                        pre.turn = lone_col
                        if not pre.is_valid() or pre.is_check(): continue
                        tail = [c.square_name(ghome)+c.square_name(gsq), c.square_name(prev_sq)+c.square_name(k2)]
                        res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                        if res is not None:
                            return res
            # Subcase 0c-3: h_step empty and turn == trap_col -> 1-ply tail [ghome->gsq]!
            if leaf_board.turn == trap_col and leaf_board.piece_at(h_step) is None:
                pre = leaf_board.copy(stack=False)
                pre.ep_square = None
                pre.set_piece_at(ghome, pre.remove_piece_at(gsq))
                pre.turn = lone_col
                if pre.is_valid() and not pre.is_check():
                    res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, [c.square_name(ghome)+c.square_name(gsq)])
                    if res is not None:
                        return res
            # Subcase 0c-4: r_trap occupied, h_step occupied, turn == lone_col -> 3-ply tail [h_home->h_step, ghome->gsq, r_home->r_trap]!
            if (leaf_board.turn == lone_col
                and leaf_board.piece_at(r_trap) == c.Piece(c.ROOK, trap_col)
                and leaf_board.piece_at(h_step) == c.Piece(c.PAWN, trap_col)
                and leaf_board.piece_at(r_home) is None):
                pre = leaf_board.copy(stack=False)
                pre.ep_square = None
                pre.set_piece_at(r_home, pre.remove_piece_at(r_trap))
                pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
                pre.set_piece_at(ghome, pre.remove_piece_at(gsq))
                pre.turn = trap_col
                if pre.is_valid() and not pre.is_check():
                    tail = [
                        c.square_name(h_home)+c.square_name(h_step),
                        c.square_name(ghome)+c.square_name(gsq),
                        c.square_name(r_home)+c.square_name(r_trap),
                    ]
                    res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                    if res is not None:
                        return res

    # Case 1: Trapping rook already on r_home -> 1-ply tail (h_home -> h_step)!
    if leaf_board.piece_at(r_home) == c.Piece(c.ROOK, trap_col) and leaf_board.piece_at(h_step) == c.Piece(c.PAWN, trap_col) and leaf_board.piece_at(h_home) is None:
        if leaf_board.turn == lone_col:
            pre = leaf_board.copy(stack=False)
            pre.ep_square = None
            pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
            pre.turn = trap_col
            if pre.is_valid() and not pre.is_check():
                res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, [c.square_name(h_home) + c.square_name(h_step)])
                if res is not None:
                    return res

    # Case 2: Trapping rook on r_trap, pawn on h_step, r_home empty!
    if (leaf_board.piece_at(r_trap) == c.Piece(c.ROOK, trap_col)
        and leaf_board.piece_at(h_step) == c.Piece(c.PAWN, trap_col)
        and leaf_board.piece_at(r_home) is None):

        # Gather all retractible pawn single/double steps of lone_col!
        cand_lone_steps = []
        for psq in sorted(leaf_board.pieces(c.PAWN, lone_col)):
            r = c.square_rank(psq)
            if lone_col == c.WHITE:
                if r == 2 and leaf_board.piece_at(psq - 8) is None:
                    cand_lone_steps.append((psq - 8, psq))
                elif r == 3 and leaf_board.piece_at(psq - 8) is None:
                    cand_lone_steps.append((psq - 8, psq))
                    if leaf_board.piece_at(psq - 16) is None:
                        cand_lone_steps.append((psq - 16, psq))
                elif r == 4 and leaf_board.piece_at(psq - 8) is None:
                    cand_lone_steps.append((psq - 8, psq))
            else:
                if r == 5 and leaf_board.piece_at(psq + 8) is None:
                    cand_lone_steps.append((psq + 8, psq))
                elif r == 4 and leaf_board.piece_at(psq + 8) is None:
                    cand_lone_steps.append((psq + 8, psq))
                    if leaf_board.piece_at(psq + 16) is None:
                        cand_lone_steps.append((psq + 16, psq))
                elif r == 3 and leaf_board.piece_at(psq + 8) is None:
                    cand_lone_steps.append((psq + 8, psq))

        # Also include retractible unreserved rook moves of lone_col (e.g. Rh8-g8, Ra8-b8, Rh1-g1, Ra1-b1)!
        for h in ((c.A1, c.H1) if lone_col == c.WHITE else (c.A8, c.H8)):
            if req_rights & (1 << h): continue
            if leaf_board.piece_at(h) is not None: continue
            for rsq in (h ^ 1, h ^ 8):
                if leaf_board.piece_at(rsq) == c.Piece(c.ROOK, lone_col):
                    cand_lone_steps.append((h, rsq))

        if leaf_board.turn == lone_col:
            # 3-ply tail: [h_home->h_step, src->dst, r_home->r_trap]
            for src, dst in cand_lone_steps:
                pre = leaf_board.copy(stack=False)
                pre.ep_square = None
                pre.set_piece_at(r_home, pre.remove_piece_at(r_trap))
                pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
                pre.set_piece_at(src, pre.remove_piece_at(dst))
                pre.turn = trap_col
                if not pre.is_valid() or pre.is_check(): continue
                tail = [
                    c.square_name(h_home) + c.square_name(h_step),
                    c.square_name(src) + c.square_name(dst),
                    c.square_name(r_home) + c.square_name(r_trap),
                ]
                res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                if res is not None:
                    return res
        else:
            # leaf_board.turn == trap_col! Need 4-ply tail!
            # (a) Split a double-step pawn on rank 4 (White) or rank 5 (Black): src->mid, mid->dst!
            for psq in sorted(leaf_board.pieces(c.PAWN, lone_col)):
                r = c.square_rank(psq)
                if (lone_col == c.WHITE and r == 3) or (lone_col == c.BLACK and r == 4):
                    step = -8 if lone_col == c.WHITE else 8
                    mid, src = psq + step, psq + 2 * step
                    if leaf_board.piece_at(mid) is None and leaf_board.piece_at(src) is None:
                        pre = leaf_board.copy(stack=False)
                        pre.ep_square = None
                        pre.set_piece_at(r_home, pre.remove_piece_at(r_trap))
                        pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
                        pre.set_piece_at(src, pre.remove_piece_at(psq))
                        pre.turn = trap_col
                        if pre.is_valid() and not pre.is_check():
                            tail = [
                                c.square_name(h_home) + c.square_name(h_step),
                                c.square_name(src) + c.square_name(mid),
                                c.square_name(r_home) + c.square_name(r_trap),
                                c.square_name(mid) + c.square_name(psq),
                            ]
                            res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                            if res is not None:
                                return res
            # (b) Two distinct retractible pawn steps of lone_col!
            if len(cand_lone_steps) >= 2:
                for i in range(len(cand_lone_steps)):
                    for j in range(i + 1, len(cand_lone_steps)):
                        s1, d1 = cand_lone_steps[i]
                        s2, d2 = cand_lone_steps[j]
                        if c.square_file(d1) == c.square_file(d2): continue
                        pre = leaf_board.copy(stack=False)
                        pre.ep_square = None
                        pre.set_piece_at(r_home, pre.remove_piece_at(r_trap))
                        pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
                        pre.set_piece_at(s1, pre.remove_piece_at(d1))
                        pre.set_piece_at(s2, pre.remove_piece_at(d2))
                        pre.turn = trap_col
                        if not pre.is_valid() or pre.is_check(): continue
                        tail = [
                            c.square_name(h_home) + c.square_name(h_step),
                            c.square_name(s1) + c.square_name(d1),
                            c.square_name(r_home) + c.square_name(r_trap),
                            c.square_name(s2) + c.square_name(d2),
                        ]
                        res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                        if res is not None:
                            return res
            # (c) One retractible pawn step + one retractible slider (bishop/queen/rook) move of lone_col!
            for src, dst in cand_lone_steps:
                for pt, home_sq in ([(c.BISHOP, c.C1), (c.BISHOP, c.F1), (c.QUEEN, c.D1)] if lone_col == c.WHITE
                                    else [(c.BISHOP, c.C8), (c.BISHOP, c.F8), (c.QUEEN, c.D8)]):
                    if DSEEDS[(kind, vc_bool, True, True)][1].piece_at(home_sq) != c.Piece(pt, lone_col):
                        continue
                    if leaf_board.piece_at(home_sq) is not None:
                        continue
                    for cur_sq in leaf_board.pieces(pt, lone_col):
                        if cur_sq == home_sq: continue
                        pre = leaf_board.copy(stack=False)
                        pre.ep_square = None
                        pre.set_piece_at(r_home, pre.remove_piece_at(r_trap))
                        pre.set_piece_at(h_home, pre.remove_piece_at(h_step))
                        pre.set_piece_at(src, pre.remove_piece_at(dst))
                        pre.set_piece_at(home_sq, pre.remove_piece_at(cur_sq))
                        pre.turn = trap_col
                        if not pre.is_valid() or pre.is_check(): continue
                        tail = [
                            c.square_name(h_home) + c.square_name(h_step),
                            c.square_name(src) + c.square_name(dst),
                            c.square_name(r_home) + c.square_name(r_trap),
                            c.square_name(home_sq) + c.square_name(cur_sq),
                        ]
                        res = solve_setup_and_tail(kind, vc_bool, leaf_board, req_rights, pre, tail)
                        if res is not None:
                            return res
    return None

def main():
    real = load_real83()
    stats = Counter()
    cert_lines = []
    max_hm_all = 0
    failed = []

    def expand(idx, kind, vc_bool, board, req_rights, path, depth):
        nonlocal max_hm_all
        assert not board.is_checkmate() and not board.is_stalemate()
        if depth >= 1:
            res = try_close_leaf(kind, vc_bool, board, req_rights)
            if res is not None:
                seed_turn, suf, hm = res
                max_hm_all = max(max_hm_all, hm)
                stats[('JOIN', depth)] += 1
                cert_lines.append(f"{idx} | {' '.join(path)} | {int(seed_turn)} | {' '.join(suf)}")
                return True
        if depth >= 6:
            failed.append((idx, path, board.fen()))
            return False

        stats[('EXPAND', depth)] += 1
        all_ok = True
        for m in board.legal_moves:
            q = board.copy(stack=False); q.push(m)
            if board.is_castling(m):
                opp_r = req_rights & (c.BB_RANK_8 if board.turn == c.WHITE else c.BB_RANK_1)
                if (q.castling_rights & opp_r) != opp_r:
                    continue
                child_req = opp_r
            else:
                if (q.castling_rights & req_rights) != req_rights:
                    continue
                child_req = req_rights

            if board.is_capture(m):
                stats[('CAP', depth + 1)] += 1
                continue
            if q.is_check():
                assert not q.is_checkmate(), f"CHECKMATE at {idx} {path} {m.uci()}"
                has_q = False
                for m2 in q.legal_moves:
                    q2 = q.copy(stack=False); q2.push(m2)
                    if q.is_castling(m2): continue
                    if (q2.castling_rights & child_req) != child_req: continue
                    if not q.is_capture(m2): has_q = True; break
                if not has_q:
                    stats[('CHK_FORCED', depth + 1)] += 1
                    continue
            if not expand(idx, kind, vc_bool, q, child_req, path + [m.uci()], depth + 1):
                all_ok = False
        return all_ok

    for idx, (fen, tag, vc) in enumerate(real):
        b = c.Board(fen + ' 0 1')
        expand(idx, tag[0], vc == 'L', b, b.castling_rights, [], 0)
        if (idx + 1) % 10 == 0 or idx == 82:
            print(f"Progress: {idx+1}/83 | stats={dict(sorted(stats.items()))} | failed={len(failed)}", flush=True)

    print("\nFINAL SUMMARY:")
    print(f"  83 positions processed, failed leaves = {len(failed)}, max FIDE halfmove_clock = {max_hm_all}")
    for k, v in sorted(stats.items()):
        print(f"  {k}: {v}")
    if failed:
        print("FAILED LEAVES (first 15):")
        for f in failed[:15]:
            print(" ", f)
        sys.exit(1)

    cert_path = OUT_DIR / 'close83.cert'
    cert_path.write_text('\n'.join(cert_lines) + '\n')
    print(f"Wrote {len(cert_lines)} verified 2-starter JOIN certificates to {cert_path}!")

if __name__ == '__main__':
    main()
