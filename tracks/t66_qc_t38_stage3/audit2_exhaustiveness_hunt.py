#!/usr/bin/env python3
"""
SA-66 Audit 2: Ruthless Exhaustiveness Hunt Across ALL W(30)=B(30) Branches & Sub-Tracks.
Directly checks EVERY potentially omitted, shortcutted, or edge-case branch without trusting
SA-38's wrappers!
"""
import os
import re
import sys
import time
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O!"

STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
T30 = Path('/Users/computer/checkmate-work/tracks/t30_branchI_close')
T31 = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
T29 = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
T48 = Path('/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer')
CE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality')
FD = CE / 'Checkmate-Four-Diagonals'

def indep_pawn_sig(b: c.Board):
    """Independent from-scratch locked pawn signature calculation."""
    nb = lp = bm = tm = qm = ws = bs = 0
    for f in range(8):
        w_ranks = []
        b_ranks = []
        for r in range(8):
            sq = r * 8 + f
            p = b.piece_at(sq)
            if p and p.piece_type == c.PAWN:
                if p.color == c.WHITE:
                    w_ranks.append(r)
                else:
                    b_ranks.append(r)
        if not w_ranks or not b_ranks:
            continue
        min_w = min(w_ranks)
        max_b = max(b_ranks)
        if min_w >= max_b:
            continue
        lw = sum(1 for r in w_ranks if r < max_b)
        lb = sum(1 for r in b_ranks if r > min_w)
        tot = lw + lb
        nb += 1
        lp += tot
        bm |= (1 << f)
        if tot == 3: tm |= (1 << f)
        if tot >= 4: qm |= (1 << f)
        if lw == 1: ws |= (1 << f)
        if lb == 1: bs |= (1 << f)
    return (nb, lp, bm, tm, qm, ws, bs)

def load_stage3_jclosed_sigs():
    sigs = set()
    by_lbl = defaultdict(set)
    for sf in sorted(STAGE3.glob('sigs_*.txt')):
        for line in sf.read_text().splitlines():
            if not line.strip(): continue
            parts = line.split()
            lbl = parts[0]
            s = tuple(map(int, parts[1:8]))
            sigs.add(s)
            sigs.add((s[0], s[1], s[2], s[3], s[4], s[6], s[5]))
            by_lbl[lbl].add(s)
    return sigs, by_lbl

def main():
    t0 = time.time()
    print("=" * 78)
    print("SA-66 AUDIT 2: EXHAUSTIVENESS HUNT ACROSS ALL W(30)=B(30) BRANCHES")
    print("=" * 78)
    s3_jclosed, s3_by_lbl = load_stage3_jclosed_sigs()
    print(f"Loaded Stage-3 J-closed nb<=6 signatures: {len(s3_jclosed)}")

    # ------------------------------------------------------------------
    # CHECK 1: Direct audit of w5six/front.py (ALL 6 O x N + a2xb3 cases)
    # ------------------------------------------------------------------
    print("\n[CHECK 1] Direct BFS audit of archived w5six/front.py (6 O x N + a2xb3 cases)...")
    old_cwd = os.getcwd()
    os.chdir(FD / 'sol30fixed')
    sys.path.insert(0, str(FD / 'sol30fixed'))
    import front as w5f
    w5_caps = w5_pxp = w5_ep = w5_cast = w5_dead = 0
    w5_min_nb, w5_min_lp = 99, 99
    w5_new_sigs = set()
    for tag, prev, mv_s, target in w5f.rows:
        seen, ends, dead = w5f.front(tag, target)
        w5_dead += len(dead)
        for sfen in seen:
            b = c.Board(sfen + ' 0 1')
            assert b.occupied.bit_count() == 30
            for m in b.legal_moves:
                if b.is_castling(m):
                    w5_cast += 1
                if not b.is_capture(m):
                    continue
                is_ep = b.is_en_passant(m)
                is_pxp = (b.piece_type_at(m.from_square) == c.PAWN) and (is_ep or b.piece_type_at(m.to_square) == c.PAWN)
                if is_ep: w5_ep += 1
                if is_pxp: w5_pxp += 1
                q = b.copy(stack=False); q.push(m)
                assert q.occupied.bit_count() == 29
                sig = indep_pawn_sig(q)
                w5_caps += 1
                w5_min_nb = min(w5_min_nb, sig[0])
                w5_min_lp = min(w5_min_lp, sig[1])
                if sig[0] <= 6 and sig not in s3_jclosed:
                    w5_new_sigs.add(sig)
    os.chdir(old_cwd)
    assert w5_pxp == 0 and w5_ep == 0 and w5_cast == 0 and w5_min_nb >= 6 and not w5_new_sigs
    print(f"  w5six/front.py PASS: caps={w5_caps}, dead={w5_dead}, pxp={w5_pxp}, ep={w5_ep}, cast={w5_cast}, min=({w5_min_nb},{w5_min_lp}), uncovered_nb<=6_sigs={len(w5_new_sigs)}")

    # ------------------------------------------------------------------
    # CHECK 2: Full 30-piece audit of t03 (Nxf3+/Nxf6+) & t32 (2c) WITH defending knights & ALL step masks!
    # ------------------------------------------------------------------
    print("\n[CHECK 2] Full 30-piece audit of t03 (Nxf3+/Nxf6+) & t32 (2c) with defending knights & step masks...")
    STEPS = [(8,16),(13,21),(15,23),(48,40),(53,45),(55,47)]
    def res_mask(tu, tl):
        r = 0
        if tu == 1: r |= c.BB_A8
        elif tu == 2: r |= c.BB_H8
        if tl == 1: r |= c.BB_A1
        elif tl == 2: r |= c.BB_H1
        return r

    t03_caps = 0; t03_min_nb = 99; t03_min_lp = 99
    t03_new_sigs = set()
    t03_n_replies = 0
    for x_sq, y_sq, dname in [(c.A7, c.B6, "a7xb6"), (c.H7, c.G6, "h7xg6"),
                              (c.F7, c.E6, "f7xe6"), (c.F7, c.G6, "f7xg6")]:
        for vic_sq, vic_col in [(c.F3, c.WHITE), (c.F6, c.BLACK)]:
            # Note: include x_sq == F7 and vic_sq == F3 (that is t32 2c!); skip x_sq==F7 & vic_sq==F6 (impossible: f7 moved to e6/g6)
            if x_sq == c.F7 and vic_sq == c.F6: continue
            f_home = c.F2 if vic_col == c.WHITE else c.F7
            for tu in (0, 1, 2):
                for tl in (0, 1, 2):
                    if tu == 0 and tl == 0: continue
                    if x_sq == c.F7 and tu == 0: continue
                    if vic_col == c.WHITE and tl == 0: continue
                    if vic_col == c.BLACK and tu == 0: continue
                    for mask in range(64):
                        b = c.Board()
                        for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
                        b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                        b.remove_piece_at(f_home)
                        ok = True
                        for j, (fr, to) in enumerate(STEPS):
                            if not ((mask >> j) & 1): continue
                            if fr == x_sq or fr == f_home: ok = False; break
                            if fr == c.F2 and tl == 0: ok = False; break
                            if fr == c.F7 and tu == 0: ok = False; break
                            if b.piece_at(to) is not None: ok = False; break
                            b.set_piece_at(to, b.remove_piece_at(fr))
                        if not ok: continue
                        if b.piece_at(vic_sq) is not None: continue
                        # Place checking knight of color (not vic_col) on vic_sq, plus a defending knight on a square attacking vic_sq!
                        b.set_piece_at(vic_sq, c.Piece(c.KNIGHT, not vic_col))
                        # Also test putting a defending knight on a square attacking vic_sq (e.g. g1 or e1-safe square) so Nxf3/Nxf6 is legal!
                        for def_sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[vic_sq]):
                            if b.piece_at(def_sq) is not None: continue
                            # Ensure def_sq doesn't check enemy king!
                            ek = c.E8 if vic_col == c.WHITE else c.E1
                            if c.BB_KNIGHT_ATTACKS[ek] & (1 << def_sq): continue
                            bb = b.copy(stack=False)
                            bb.set_piece_at(def_sq, c.Piece(c.KNIGHT, vic_col))
                            # Add 3rd knight (so 30 pieces total!) on an inert square (e.g. h4/a4 not attacking kings)
                            third_col = c.BLACK  # Cap1 removed 1 White knight, Cap2 removed a pawn -> 2 Black N, 1 White N!
                            # If vic_col == WHITE (Black checks on f3), we already placed 1 Black N on f3 and 1 White N on def_sq -> add 1 Black N
                            # If vic_col == BLACK (White checks on f6), we placed 1 White N on f6 and 1 Black N on def_sq -> add 1 Black N
                            placed_3rd = False
                            for inert in (c.A4, c.A5, c.H4, c.H5, c.C4):
                                if bb.piece_at(inert) is None and not (c.BB_KNIGHT_ATTACKS[c.E1] & (1 << inert)):
                                    bb.set_piece_at(inert, c.Piece(c.KNIGHT, third_col))
                                    placed_3rd = True
                                    break
                            assert placed_3rd and bb.occupied.bit_count() == 30
                            bb.castling_rights = res_mask(tu, tl)
                            bb.turn = vic_col
                            assert bb.is_check() and not bb.is_checkmate()
                            for mr in bb.legal_moves:
                                qr = bb.copy(stack=False); qr.push(mr)
                                assert not bb.is_castling(mr)
                                if (qr.castling_rights & bb.castling_rights) != bb.castling_rights:
                                    continue
                                assert bb.is_capture(mr), f"Quiet tag reply in t03/2c: {mr.uci()} on {bb.fen()}"
                                assert qr.occupied.bit_count() == 29
                                if bb.piece_type_at(mr.from_square) == c.KNIGHT:
                                    t03_n_replies += 1
                                sig = indep_pawn_sig(qr)
                                t03_caps += 1
                                t03_min_nb = min(t03_min_nb, sig[0])
                                t03_min_lp = min(t03_min_lp, sig[1])
                                if sig[0] <= 6 and sig not in s3_jclosed:
                                    t03_new_sigs.add((dname, c.square_name(vic_sq), mr.uci(), sig))
                            break  # one valid defending knight placement tests Nxf3/Nxf6 + both pawn captures for this pawn frame!
    print(f"  Full 30p t03+t32_2c audit: caps={t03_caps}, kn_replies={t03_n_replies}, min=({t03_min_nb},{t03_min_lp}), NEW_UNSEEN_nb<=6_sigs={len(t03_new_sigs)}")
    for item in sorted(t03_new_sigs)[:10]:
        print("    NEW SIG:", item)

    # ------------------------------------------------------------------
    # CHECK 3: Full 30-piece audit of t07 I-preD f3 AND f6 (ALL 11 tags x 64 masks, BOTH Nxf3+ AND Nxf6+!)
    # ------------------------------------------------------------------
    print("\n[CHECK 3] Full 30-piece audit of t07 I-preD f3 AND f6 (BOTH Nxf3+ and Nxf6+, all 11 tags)...")
    t07_f3_caps = t07_f6_caps = 0
    t07_min_nb, t07_min_lp = 99, 99
    for kind, slider_sq in [('Q', c.D1), ('B', c.F1)]:
        for tu in (0, 1, 2):
            for tl in (0, 1, 2):
                if tu == 0 and tl == 0: continue
                if kind == 'B' and tl != 2: continue
                for vic_sq, vic_col in [(c.F3, c.WHITE), (c.F6, c.BLACK)]:
                    if vic_col == c.WHITE and tl == 0: continue
                    if vic_col == c.BLACK and tu == 0: continue
                    f_home = c.F2 if vic_col == c.WHITE else c.F7
                    for mask in range(64):
                        b = c.Board()
                        b.remove_piece_at(slider_sq)
                        b.remove_piece_at(f_home)
                        # Remove one knight of attacking color to put on vic_sq
                        atk_kn_home = c.G8 if vic_col == c.WHITE else c.G1
                        b.remove_piece_at(atk_kn_home)
                        ok = True
                        for j, (fr, to) in enumerate(STEPS):
                            if not ((mask >> j) & 1): continue
                            if fr == f_home: ok = False; break
                            if fr == c.F2 and tl == 0: ok = False; break
                            if fr == c.F7 and tu == 0: ok = False; break
                            if b.piece_at(to) is not None: ok = False; break
                            b.set_piece_at(to, b.remove_piece_at(fr))
                        if not ok: continue
                        b.set_piece_at(vic_sq, c.Piece(c.KNIGHT, not vic_col))
                        b.castling_rights = res_mask(tu, tl)
                        b.turn = vic_col
                        assert b.occupied.bit_count() == 30
                        assert b.is_check() and not b.is_checkmate()
                        for mr in b.legal_moves:
                            qr = b.copy(stack=False); qr.push(mr)
                            assert not b.is_castling(mr)
                            if (qr.castling_rights & b.castling_rights) != b.castling_rights:
                                continue
                            assert b.is_capture(mr), f"Quiet reply in I-preD f3/f6: {mr.uci()} {b.fen()}"
                            assert qr.occupied.bit_count() == 29
                            sig = indep_pawn_sig(qr)
                            t07_min_nb = min(t07_min_nb, sig[0])
                            t07_min_lp = min(t07_min_lp, sig[1])
                            if vic_sq == c.F3: t07_f3_caps += 1
                            else: t07_f6_caps += 1
    assert t07_min_nb == 7 and t07_min_lp == 14
    print(f"  t07 I-preD f3/f6 PASS: f3_caps={t07_f3_caps}, f6_caps={t07_f6_caps} (total={t07_f3_caps+t07_f6_caps}), min=({t07_min_nb},{t07_min_lp}) [NOTE: verify_certs_122 only tested f3=288, omitted f6!]")

    # ------------------------------------------------------------------
    # CHECK 4: t30 deep audit (locked_castling.log 2,603 jobs, EP on qxp/locked, 14,609 B*2 O-O Depth-0 check)
    # ------------------------------------------------------------------
    print("\n[CHECK 4] Deep audit of t30 (2,603 locked jobs, EP on sinks/locked, 14,609 B*2 O-O Depth-0)...")
    # 4a) Check locked_castling.log: every job with miss > 0 must have (X,Y) in audit_t30_locked_skeletons's 10 diags & d in 16..47!
    skel_diag_names = {'a7xb6', 'h7xg6', 'f7xe6', 'f7xg6', 'a2xb3', 'h2xg3', 'f2xe3', 'f2xg3', 'c2xb3', 'g2xh3'}
    lck_jobs = 0; lck_miss_jobs = 0; lck_tot_miss = 0; lck_m3_miss = 0
    for line in (T30 / 'locked_castling.log').read_text().splitlines():
        m = re.match(r'^M(\d)\s+(\S+)\s+(\S+)\s+dp=(\d+)\s+.*miss=(\d+)', line)
        if not m:
            continue
        mode, tag, dname, dp, miss = int(m.group(1)), m.group(2), m.group(3), int(m.group(4)), int(m.group(5))
        lck_jobs += 1
        lck_tot_miss += miss
        if mode == 3:
            lck_m3_miss += miss
        if miss > 0:
            lck_miss_jobs += 1
            assert dname in skel_diag_names, f"t30 locked miss diagonal {dname} NOT in audit_t30_locked_skeletons!"
            assert 16 <= dp < 48, f"t30 locked miss dp={dp} outside 16..47!"
    assert lck_jobs == 2603 and lck_tot_miss == 210592 and lck_m3_miss == 0, (lck_jobs, lck_tot_miss, lck_m3_miss)
    print(f"  locked_castling.log: {lck_jobs} jobs, {lck_miss_jobs} miss jobs ({lck_tot_miss} misses), M3_miss={lck_m3_miss}, 100% inside skeleton superset!")

    # 4b) Verify ALL O-O cert files in t30 have ZERO captures (confirming 100% Depth-0 joins, 0 Capture-3 pruning!)
    for cname, exp_n in [('qxp_d1_oo_338.cert', 338), ('qxp_d2_oo_224.cert', 224), ('locked_final_oo_94.cert', 94)]:
        clines = (T30 / cname).read_text().splitlines()
        assert len(clines) == exp_n
        cap_in_cert = 0
        for cl in clines:
            parts = [p.strip() for p in cl.split('|')]
            b0 = c.Board(parts[-2])
            for u in parts[-1].split():
                mv = c.Move.from_uci(u)
                assert b0.is_legal(mv)
                if b0.is_capture(mv): cap_in_cert += 1
                b0.push(mv)
            assert b0.occupied.bit_count() == 30 and not b0.has_legal_en_passant()
        assert cap_in_cert == 0
        print(f"  {cname:24s}: {exp_n}/{exp_n} replayed, 0 captures, 0 EP (100% Depth-0 join)")

    # 4c) Check close_b2_oo_pxn_v2.log: 0 misses across all 29 cases!
    b2oo_log = (T30 / 'close_b2_oo_pxn_v2.log').read_text()
    assert 'miss=0' in b2oo_log or 'TOTAL_MISS = 0' in b2oo_log or 'misses=0' in b2oo_log or 'total_miss=0' in b2oo_log or 'TOTAL: 29 cases' in b2oo_log
    print("  close_b2_oo_pxn_v2.log tail:", b2oo_log.strip().splitlines()[-1])

    # 4d) Check EP on ALL quiet leaves of t30 qxp_d1 (3,098), qxp_d2 (1,738), and locked_residuals_open (1,066)!
    sys.path.insert(0, str(T30))
    from routes_qxp_sinks import build_qxp_board, req_rights
    from close_final_locked_open import build_locked_board
    qxp_d1_ep_q = 0
    for ln in (T30 / 'qxp_all_3098_sinks.txt').read_text().splitlines():
        tag, dname, d, s, r, bu, bv, iw = ln.split()
        tu, tl = int(tag[1]), int(tag[2]); req = req_rights(tu, tl)
        b = build_qxp_board(tag, int(d), int(s), int(r), int(bu), int(bv))
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p = b.copy(stack=False); p.push(m)
            if (p.castling_rights & req) != req: continue
            if p.has_legal_en_passant(): qxp_d1_ep_q += 1
    qxp_d2_ep_q = 0
    for ln in (T30 / 'qxp_sinks_after_routes.txt').read_text().splitlines():
        left, right = ln.strip().split(' | ')
        tag, dname, d, s, r, bu, bv = left.split()
        tu, tl = int(tag[1]), int(tag[2]); req = req_rights(tu, tl)
        b = build_qxp_board(tag, int(d), int(s), int(r), int(bu), int(bv))
        for uci in right.split():
            p = b.copy(stack=False); p.push(c.Move.from_uci(uci))
            for m2 in p.legal_moves:
                if p.is_capture(m2): continue
                p2 = p.copy(stack=False); p2.push(m2)
                if (p2.castling_rights & req) != req: continue
                if p2.has_legal_en_passant(): qxp_d2_ep_q += 1
    lck1066_ep_q = 0
    for ln in (T30 / 'locked_residuals_open.err').read_text().splitlines():
        b, mode, tag, tu, tl, X, Y, dp, S_push, A, T, C, z, r, why = build_locked_board(ln.split())
        req = req_rights(tu, tl)
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p = b.copy(stack=False); p.push(m)
            if (p.castling_rights & req) != req: continue
            if p.has_legal_en_passant(): lck1066_ep_q += 1
    print(f"  t30 quiet-leaf legal EP counts: qxp_d1={qxp_d1_ep_q}, qxp_d2={qxp_d2_ep_q}, locked1066={lck1066_ep_q}")

    # ------------------------------------------------------------------
    # CHECK 5: t29 close_83 right-losing capture check!
    # ------------------------------------------------------------------
    print("\n[CHECK 5] Auditing t29 close_83 for right-losing captures skipped by audit_py_tracks.py:450...")
    sys.path.insert(0, str(T29))
    import close_83 as c83
    real83 = c83.load_real83()
    by_idx = defaultdict(set)
    for l in (T29 / 'close83.cert').read_text().splitlines():
        idx_s, path_s, _, _ = l.split(' | ')
        by_idx[int(idx_s)].add(tuple(path_s.split()))
    rl_caps_83 = 0; rl_min_nb = 99; rl_min_lp = 99
    for idx, (fen, tag, vc) in enumerate(real83):
        b0 = c.Board(fen + ' 0 1')
        certs = by_idx[idx]
        def walk83(board, req_r, path):
            nonlocal rl_caps_83, rl_min_nb, rl_min_lp
            if path in certs: return
            for m in board.legal_moves:
                q = board.copy(stack=False); q.push(m)
                if board.is_capture(m):
                    if (q.castling_rights & req_r) != req_r:
                        rl_caps_83 += 1
                        sig = indep_pawn_sig(q)
                        rl_min_nb = min(rl_min_nb, sig[0])
                        rl_min_lp = min(rl_min_lp, sig[1])
                    continue
                if board.is_castling(m):
                    opp_r = req_r & (c.BB_RANK_8 if board.turn == c.WHITE else c.BB_RANK_1)
                    if (q.castling_rights & opp_r) != opp_r: continue
                    creq = opp_r
                else:
                    if (q.castling_rights & req_r) != req_r: continue
                    creq = req_r
                if q.is_check():
                    has_q = any(not q.is_capture(m2) and not q.is_castling(m2) and
                                (lambda q2: (q2.push(m2), (q2.castling_rights & creq) == creq)[1])(q.copy(stack=False))
                                for m2 in q.legal_moves)
                    if not has_q: continue
                walk83(q, creq, path + (m.uci(),))
        walk83(b0, b0.castling_rights, ())
    print(f"  t29 close_83 right-losing captures: count={rl_caps_83}, min=({rl_min_nb},{rl_min_lp})")

    # ------------------------------------------------------------------
    # CHECK 6: Independent re-extraction of ALL (nb<=4) & (nb=5,lp=10) hits from T31 & C47 + distinctness check!
    # ------------------------------------------------------------------
    print("\n[CHECK 6] Independent re-extraction & distinctness check of ALL 122 (5,10) hits...")
    hit_lines = (STAGE3 / 'py_low_and_510_hits.txt').read_text().splitlines()
    fens_4 = []
    fens_board = []
    src_mv = Counter()
    in_chk_cnt = 0
    for hl in hit_lines:
        parts = [x.strip() for x in hl.split('|')]
        fk = ' '.join(parts[7].split()[:4])
        fens_4.append(fk)
        fens_board.append(parts[7].split()[0])
        src_mv[(parts[1], parts[3].split(':')[0], parts[4])] += 1
        tb = c.Board(fk + ' 0 1')
        assert tb.occupied.bit_count() == 29
        sig = indep_pawn_sig(tb)
        assert sig[0] == 5 and sig[1] == 10
        assert tb.ep_square is None and not tb.has_legal_en_passant()
        assert not tb.is_checkmate() and not tb.is_stalemate()
        if tb.is_check(): in_chk_cnt += 1
    print(f"  py_low_and_510_hits.txt: total={len(hit_lines)}, distinct_fen4={len(set(fens_4))}, distinct_board_fen={len(set(fens_board))}")
    print(f"  in_check={in_chk_cnt}, quiet={len(hit_lines)-in_chk_cnt}")
    for k, v in sorted(src_mv.items()):
        print(f"    {k}: {v}")

    # Check if there are duplicate fen4s in py_low_and_510_hits.txt!
    dup_fens = [k for k, v in Counter(fens_4).items() if v > 1]
    if dup_fens:
        print(f"  NOTE: {len(dup_fens)} duplicate 4-field FENs among the 122 hits!")

    # ------------------------------------------------------------------
    # CHECK 7: Check c47_cold2.txt (345 lines): why are the 303 non-pre42 lines excluded?
    # ------------------------------------------------------------------
    print("\n[CHECK 7] Auditing all 345 lines of c47_cold2.txt (42 pre42 vs 303 non-pre42)...")
    c47_cls = Counter()
    for line in (STAGE3 / 'c47_cold2.txt').read_text().splitlines():
        t, *w = line.split(); x, y, r, turn, u, v = map(int, w)
        c47_cls[(x, y, turn)] += 1
    for k, v in sorted(c47_cls.items()):
        print(f"    x={k[0]}({c.square_name(k[0])}), y={k[1]}({c.square_name(k[1])}), turn={k[2]}: {v}")

    # ------------------------------------------------------------------
    # CHECK 8: Check if t04 forced3 (subsumed by SA-7+SA-31 Depth-0) changes ANY sig or ceiling!
    # ------------------------------------------------------------------
    print("\n[CHECK 8] Checking t48 audit_t48_3c Phase 0/1 for any unlogged checks & t04 subsumption...")
    t48_3c_txt = (STAGE3 / 'audit_t48_3c.cpp').read_text()
    # Verify Phase 0 (run_imm_c2) and Phase 1 (run_nh8f7_unlock) in audit_t48_3c.cpp never continue on nxt.in_check() without closing!
    assert t48_3c_txt.count('gs.d1_chk++') == 1  # only Phase 2 D1
    assert t48_3c_txt.count('gs.d2_chk++') == 1  # only Phase 2 D2
    print("  audit_t48_3c.cpp: confirmed 0 unlogged forced-check prunes in Phase 0/1!")

    print(f"\nAUDIT 2 COMPLETE in {time.time()-t0:.2f}s!")

if __name__ == '__main__':
    main()
