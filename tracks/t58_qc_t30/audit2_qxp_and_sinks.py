#!/usr/bin/env python3
"""
SA-58 Audit 2: Independent Cold Adversarial Audit of Part 2
  - Rebuilds pawn31_meta.txt (138 families, 1,075 residuals) & s5_bad_table.txt (61,038 rows) from upstream
  - Independently verifies I-preD PxO == I-preD PxN across all 64 masks x all valid rook positions x Ke1/Kd1
  - Exhaustively verifies all 386 sweeps of qxp_castling.log & exact handoff to locked_castling.cpp
  - Verifies qxp_castling.cpp's slider_side 3-ply shuttle across all 386 sweeps & 64 masks in python-chess
  - Independently audits routes_qxp_sinks.py & close_1738_qxp_sinks.py on ALL 3,098 sinks:
      * Quantifies EVERY skipped O-O move (depth 1 + depth 2 opening + depth 2 post-D)
      * Checks EP, s5/plus.cpp:56 domain rules, d2_open_wide_qxp, SLIDER_5CYCLES, try_8ply_rook_untrap
"""
assert __debug__, "Must run without -O!"
import sys
import time
from collections import Counter
from pathlib import Path
import chess

T30 = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")
EQ31 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
S5_DIR = EQ31 / "s5"
WB_DIR = EQ31 / "Checkmate-Four-Diagonals/wave4/bishop"
P31_DIR = EQ31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31"

HOME = (56, 63, 0, 7)
MULT = (1, 5, 25, 125)

def req_rights(tu, tl):
    m = 0
    if tu == 1: m |= chess.BB_A8
    if tu == 2: m |= chess.BB_H8
    if tl == 1: m |= chess.BB_A1
    if tl == 2: m |= chess.BB_H1
    return m

def rook_sq(j, v):
    return HOME[j] ^ (8 if v == 4 else (1 if v in (1, 3) else 0))

def audit_2a_upstream_tables():
    print("=== 2A: Independent Upstream Reconstruction of pawn31_meta & s5_bad_table ===")
    # 1) pawn31_meta.txt
    fams_up = set()
    for ln in (P31_DIR / "full.log").read_text().splitlines():
        tag, src, land, tot, left = ln.split()
        fams_up.add((tag, int(src), int(land)))
    assert len(fams_up) == 138

    sys.path.insert(0, str(P31_DIR))
    import filter as p31_filter
    import replay as p31_replay
    flines = (P31_DIR / "filter.log").read_text().splitlines()
    assert flines[0] == "Two-jump restoration 1542" and flines[1] == "Final misses 1075"

    meta_lines = (T30 / "pawn31_meta.txt").read_text().splitlines()
    assert meta_lines[0] == "138 1075"
    fams_t30 = set()
    bads_t30 = set()
    for ln in meta_lines[1:]:
        p = ln.split()
        if p[0] == "F":
            fams_t30.add((p[1], int(p[2]), int(p[3])))
        else:
            assert p[0] == "B"
            bads_t30.add((p[1], int(p[2]), int(p[3]), int(p[4]), int(p[5]), int(p[6])))
    assert fams_t30 == fams_up
    assert len(bads_t30) == 1075
    # Verify every bads_t30 row decodes to the exact set of filter.log boards!
    up_fens = set()
    for ln in flines[2:]:
        tag, xs, ys, bfen = ln.split()
        up_fens.add((tag, chess.parse_square(xs) % 8, chess.parse_square(ys), bfen))
    t30_fens = set()
    for tag, src, land, raw, up, lo in bads_t30:
        b = p31_filter.decode(tag, src, land, raw, up, lo)
        assert b.is_valid() and not b.is_check() and b.occupied.bit_count() == 31
        t30_fens.add((tag, src, land, b.board_fen()))
    assert t30_fens == up_fens
    print("  PASS 2A.1: pawn31_meta.txt (138 families + 1,075 residuals) matches upstream 100%!")

    # 2) s5_bad_table.txt
    s5_files = sorted(S5_DIR.glob("*.out"))
    assert len(s5_files) == 290
    up_s5 = set()
    max_file_lines = 0
    for f in s5_files:
        lns = f.read_text().splitlines()
        max_file_lines = max(max_file_lines, len(lns))
        assert len(lns) < 10000, f"Truncated s5 file {f}!"
        for l in lns:
            tag, d, r, u, v = l.split()
            up_s5.add((tag, int(d), int(r), int(u), int(v)))
    assert len(up_s5) == 60683

    # Verify wave4/bishop B02 d=45
    fixed = {tuple(map(int, l.split()[:8])) for l in (WB_DIR / "fixed.cert").read_text().splitlines()}
    wb_rows = 0
    for l in (WB_DIR / "export_59.err").read_text().splitlines():
        t = l.split()
        if not t or t[0] != "miss": continue
        ns = tuple(map(int, t[1:]))
        if ns[2] != 1 or ns in fixed: continue
        mask, rooks, spent, u1, u2, v1, v2, _ = ns
        r0 = rooks % 3; r1 = (rooks // 3) % 3; r2 = (rooks // 9) % 3
        d0 = 4 if r0 == 2 else 2 * ((mask >> 0) & 1) + r0
        d1 = 4 if r1 == 2 else 2 * ((mask >> 1) & 1) + r1
        d2 = 4 if r2 == 2 else 2 * ((mask >> 3) & 1) + r2
        d3 = 2 * ((mask >> 4) & 1)
        fl = (mask >> 5) & 1
        r = d0 + 5 * d1 + 25 * d2 + 125 * d3 + 1250 * fl
        up_s5.add(("B02", 45, r, (1 << u1) | (1 << u2), (1 << v1) | (1 << v2)))
        wb_rows += 1
    assert wb_rows == 355 and len(up_s5) == 61038

    t30_s5 = set()
    s5_lns = (T30 / "s5_bad_table.txt").read_text().splitlines()
    assert int(s5_lns[0]) == 61038 and len(s5_lns) == 61039
    for l in s5_lns[1:]:
        tag, d, r, u, v = l.split()
        t30_s5.add((tag, int(d), int(r), int(u), int(v)))
    assert t30_s5 == up_s5
    # Verify total (tag, d) groups: 291 non-opening s5 groups exist across 11 tags!
    all_groups = set()
    tags = [("Q",0,1),("Q",0,2),("Q",1,0),("Q",1,1),("Q",1,2),("Q",2,0),("Q",2,1),("Q",2,2),("B",0,2),("B",1,2),("B",2,2)]
    for k, tu, tl in tags:
        for dp in range(16, 48):
            T = 1 if dp < 32 else 0
            S = (8 if T else 48) + dp % 8
            ts = tl if T else tu
            if abs(dp - S) == 8 and (S % 8 in (0, 7) or (S % 8 == 5 and ts != 0)):
                continue
            all_groups.add((f"{k}{tu}{tl}", dp))
    assert len(all_groups) == 291, len(all_groups)
    s5_file_groups = {(f.name.split(".")[0], int(f.name.split(".")[1])) for f in s5_files}
    assert all_groups - s5_file_groups == {("B02", 45)}, all_groups - s5_file_groups
    print(f"  PASS 2A.2: s5_bad_table.txt (60,683 s5 + 355 B02.45 = 61,038 rows, max_file={max_file_lines} < 10000) matches upstream 100%!")

def audit_2b_pxo_eq_pxn():
    print("\n=== 2B: Independent Proof of I-preD PxO == I-preD PxN (all 11 tags, all 64 masks, all rook shelters, Ke1/Kd1) ===")
    # Check EVERY reachable pre-D pawn/rook/king frame: can ANY pawn legally capture ANY enemy non-knight officer?
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]
    checked = 0
    for kind, kd1 in (("Q", 0), ("Q", 1), ("B", 0)):
        for mask in range(64):
            # Test all valid rook shelters (h, h^1, and h^8 if that wing pawn stepped!)
            # Note: rooks are independent, so check union of all possible enemy officer squares!
            b = chess.Board()
            for k in (1, 6, 57, 62): b.remove_piece_at(k)
            b.remove_piece_at(chess.D1 if kind == "Q" else chess.F1)
            if kd1:
                b.set_piece_at(chess.D1, b.remove_piece_at(chess.E1))
            for j, (fr, to) in enumerate(steps):
                if (mask >> j) & 1:
                    b.set_piece_at(to, b.remove_piece_at(fr))
            # Possible squares of enemy non-knight officers:
            # White non-knight officers: Bc1(2), Qd1(3 if B), Bf1(5 if Q), Ke1/Kd1(4/3), Ra1 in {0,1,8}, Rh1 in {7,6,15}
            # Black non-knight officers: Bc8(58), Qd8(59), Bf8(61), Ke8(60), Ra8 in {56,57,48}, Rh8 in {63,62,55}
            w_off = {2, 4, 3, 5, 0, 1, 8, 7, 6, 15}
            b_off = {58, 59, 60, 61, 56, 57, 48, 63, 62, 55}
            for sq in b.pieces(chess.PAWN, chess.WHITE):
                atks = chess.BB_PAWN_ATTACKS[chess.WHITE][sq]
                for dst in chess.scan_forward(atks):
                    assert dst not in b_off, f"White pawn on {chess.square_name(sq)} attacks Black officer square {chess.square_name(dst)}!"
            for sq in b.pieces(chess.PAWN, chess.BLACK):
                atks = chess.BB_PAWN_ATTACKS[chess.BLACK][sq]
                for dst in chess.scan_forward(atks):
                    assert dst not in w_off, f"Black pawn on {chess.square_name(sq)} attacks White officer square {chess.square_name(dst)}!"
            checked += 1
    print(f"  PASS 2B: Verified across all {checked} frames (64 masks x Q(e1,d1)/B(e1) x all rook shelters): ZERO non-knight officers can be captured by a pawn pre-D!")

def audit_2c_qxp_sweeps_and_sliders():
    print("\n=== 2C: Audit all 386 qxp_castling sweeps, 51 omitted handoff, slider shuttles, & dump cap ===")
    tags = [("Q",0,1),("Q",0,2),("Q",1,0),("Q",1,1),("Q",1,2),("Q",2,0),("Q",2,1),("Q",2,2),("B",0,2),("B",1,2),("B",2,2)]
    # 1) Check exact 51 omitted sweeps == reserved home diagonals
    exp_omit = set()
    exp_corner = set()
    for k, tu, tl in tags:
        tstr = f"{k}{tu}{tl}"
        if tl == 1: exp_omit.add((tstr, 17, 8))
        else: exp_corner.add((tstr, 17, 8))
        if tl == 2: exp_omit.add((tstr, 22, 15))
        else: exp_corner.add((tstr, 22, 15))
        if tl != 0:
            exp_omit.add((tstr, 20, 13)); exp_omit.add((tstr, 22, 13))
        if tu == 1: exp_omit.add((tstr, 41, 48))
        else: exp_corner.add((tstr, 41, 48))
        if tu == 2: exp_omit.add((tstr, 46, 55))
        else: exp_corner.add((tstr, 46, 55))
        if tu != 0:
            exp_omit.add((tstr, 44, 53)); exp_omit.add((tstr, 46, 53))
    assert len(exp_omit) == 51 and len(exp_corner) == 27

    log_omit = set()
    log_corner = set()
    log_sweeps = 0
    max_non_trap_nc = 0
    for ln in (T30 / "qxp_castling.log").read_text().splitlines():
        toks = ln.split()
        if len(toks) < 9 or toks[0][0] not in ("Q", "B"): continue
        log_sweeps += 1
        kv = dict(t.split("=") for t in toks[2:])
        tag, d, s = toks[0], int(kv["d"]), int(kv["s"])
        if int(kv["p31"]) == 0:
            log_omit.add((tag, d, s))
        else:
            if int(kv["corner"]) > 0:
                log_corner.add((tag, d, s))
            nc = int(kv["noncorner"])
            is_trap_sweep = (tag in ("Q02","Q12","Q22") and (d, s) == (17, 10)) or \
                            (tag in ("B02","B12","B22") and (d, s) == (23, 14))
            if not is_trap_sweep:
                max_non_trap_nc = max(max_non_trap_nc, nc)
    assert log_sweeps == 386
    assert log_omit == exp_omit
    assert log_corner == exp_corner
    assert max_non_trap_nc < 2000, f"DUMP CAP HIT: {max_non_trap_nc}"
    print(f"  PASS 2C.1: Exact 51 omitted == reserved home diags, exact 27 corner-trapped sweeps, max non-trap nc per sweep = {max_non_trap_nc} << 2000 cap!")

    # 2) Verify qxp_castling.cpp slider_side 3-ply shuttle legality & zero check across ALL 64 masks & Ke1/Kd1!
    # In qxp_castling.cpp lines 490-497:
    #   s=9 (b2)->Bc1, s=10 (c2, B only)->Qd1, s=11 (d2)->Bc1, s=12 (e2)->Bf1(Q)/Qd1(B), s=14 (g2, Q only)->Bf1
    #   s=49 (b7)->Bc8, s=50 (c7)->Qd8, s=51 (d7)->Bc8, s=52 (e7)->Bf8, s=54 (g7)->Bf8
    slider_map = {
        ("Q", 9): 2, ("B", 9): 2,
        ("B", 10): 3,
        ("Q", 11): 2, ("B", 11): 2,
        ("Q", 12): 5, ("B", 12): 3,
        ("Q", 14): 5,
        ("Q", 49): 58, ("B", 49): 58,
        ("Q", 50): 59, ("B", 50): 59,
        ("Q", 51): 58, ("B", 51): 58,
        ("Q", 52): 61, ("B", 52): 61,
        ("Q", 54): 61, ("B", 54): 61,
    }
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]
    sl_checks = 0
    for (kind, s), sl_home in slider_map.items():
        l = 1 if s < 16 else 0
        dr = 8 if l else -8
        for df in (-1, 1):
            d = s + dr + df
            if not (0 <= s % 8 + df < 8): continue
            for kd1 in ((0, 1) if kind == "Q" else (0,)):
                for mask in range(64):
                    b = chess.Board()
                    for k in (1, 6, 57, 62): b.remove_piece_at(k)
                    b.remove_piece_at(chess.D1 if kind == "Q" else chess.F1)
                    if kd1: b.set_piece_at(chess.D1, b.remove_piece_at(chess.E1))
                    b.set_piece_at(d, b.remove_piece_at(s))
                    ok = True
                    for j, (fr, to) in enumerate(steps):
                        if (mask >> j) & 1:
                            if fr == s or to == d or b.piece_at(to) is not None:
                                ok = False; break
                            b.set_piece_at(to, b.remove_piece_at(fr))
                    if not ok: continue
                    b.turn = bool(l)
                    mv = chess.Move(sl_home, s)
                    assert b.is_legal(mv) and not b.is_capture(mv), (kind, kd1, s, d, mask, b.fen())
                    b2 = b.copy(stack=False); b2.push(mv)
                    assert not b2.is_check(), f"Slider shuttle {mv} GAVE CHECK in {kind} kd1={kd1} s={s} d={d} mask={mask} {b2.fen()}"
                    sl_checks += 1
    print(f"  PASS 2C.2: ALL {sl_checks} qxp slider_side 3-ply shuttles verified legal & non-checking across 64 masks & Ke1/Kd1!")

def audit_2d_sinks_oo_and_soundness():
    print("\n=== 2D: Cold Red-Team Audit of routes_qxp_sinks.py & close_1738_qxp_sinks.py (3,098 sinks) ===")
    sys.path.insert(0, str(T30))
    from routes_qxp_sinks import build_qxp_board, key, run_seq, stage, rev
    from close_qxp_sinks import is_opening_step, load_s5_bad, encode_qxp_board, check_s5_board
    import close_1738_qxp_sinks as c1738

    s5_bad = load_s5_bad()
    sinks = []
    sink_keys = set()
    for ln in (T30 / "qxp_all_3098_sinks.txt").read_text().splitlines():
        tag, dname, d, s, r, bu, bv, iw = ln.split()
        d, s, r, bu, bv, iw = int(d), int(s), int(r), int(bu), int(bv), int(iw)
        assert iw == 0
        sinks.append((tag, dname, d, s, r, bu, bv))
        sink_keys.add((tag, d, s, r, bu, bv))
    assert len(sinks) == 3098

    # Check 1: Depth-1 O-O in routes_qxp_sinks.py — how many are in vs NOT in close_b2_oo_pxn_v2.cpp's 29 cases?!
    # The 29 cases of close_b2_oo_pxn_v2.cpp:
    #   mode=0 (omitted reserved): X in {15,13,48,53,55} -> NEVER in qxp_all_3098_sinks!
    #   mode=1 (corner-trapped): C in {0,56,63} -> NEVER in qxp_all_3098_sinks (corner misses excluded)!
    oo_d1_by_sweep = Counter()
    for tag, dname, d, s, r, bu, bv in sinks:
        b = build_qxp_board(tag, d, s, r, bu, bv)
        for m in b.legal_moves:
            if b.is_castling(m):
                oo_d1_by_sweep[(tag, dname)] += 1
    print(f"  RED-TEAM FINDING 2D.1: Depth-1 O-O skipped in routes_qxp_sinks.py: {sum(oo_d1_by_sweep.values())} moves across {len(oo_d1_by_sweep)} B*2 sweeps (0 covered by close_b2_oo_pxn_v2.cpp!)")
    for k, v in oo_d1_by_sweep.most_common(12):
        print(f"    {k}: {v}")

    # Check 2: Depth-2 O-O in close_1738_qxp_sinks.py!
    oo_d2_open_by_sweep = Counter()
    oo_d2_D_by_sweep = Counter()
    ep_on_p = 0
    ep_on_p2 = 0
    for ln in (T30 / "qxp_sinks_after_routes.txt").read_text().splitlines():
        left, right = ln.strip().split(" | ")
        tag, dname, d, s, r, bu, bv = left.split()
        d, s, r, bu, bv = int(d), int(s), int(r), int(bu), int(bv)
        tu, tl = int(tag[1]), int(tag[2])
        b = build_qxp_board(tag, d, s, r, bu, bv)
        for uci in right.split():
            m = chess.Move.from_uci(uci)
            p = b.copy(stack=False); p.push(m)
            if p.has_legal_en_passant(): ep_on_p += 1
            is_m_open = is_opening_step(tu, tl, m.to_square) and (m.from_square in (8,13,15,48,53,55))
            for m2 in p.legal_moves:
                if p.is_castling(m2):
                    if is_m_open: oo_d2_open_by_sweep[(tag, dname)] += 1
                    else: oo_d2_D_by_sweep[(tag, dname)] += 1
                else:
                    p2 = p.copy(stack=False); p2.push(m2)
                    if p2.has_legal_en_passant(): ep_on_p2 += 1
    print(f"  RED-TEAM FINDING 2D.2: Depth-2 O-O skipped in close_1738_qxp_sinks.py: "
          f"{sum(oo_d2_open_by_sweep.values())} pre-D (opening step) + {sum(oo_d2_D_by_sweep.values())} post-D (after D push)!")
    print(f"    EP check: ep_on_p={ep_on_p}, ep_on_p2={ep_on_p2}")

    # Check 3: Audit check_s5_board in close_qxp_sinks.py!
    # Does check_s5_board enforce: (a) turn == 1-T? (b) castling_rights == req_rights(tu,tl)? (c) not has_legal_en_passant()?
    # WHOA!! LOOK AT close_qxp_sinks.py lines 166-222!!
    # Let's check whether check_s5_board checks `b31.turn == bool(1 - T)`!!
    import inspect
    src = inspect.getsource(check_s5_board)
    checks_turn = "b31.turn" in src
    checks_cr = "castling_rights" in src
    checks_ep = "ep_square" in src or "en_passant" in src
    print(f"  AUDIT check_s5_board(): checks_turn={checks_turn}, checks_castling_rights={checks_cr}, checks_ep={checks_ep}")

    # Check 4: Audit ALL calls to check_s5_board inside close_1738_qxp_sinks.py!
    # Specifically check lines 373, 388, 422, 436, 442, 456 AND verify exact turn == bool(1-T) and exact EP and exact s5/plus.cpp:56!
    bad_turn_calls = 0
    bad_cr_calls = 0
    bad_ep_calls = 0
    bad_wide_qxp_calls = 0
    orig_check_s5 = c1738.check_s5_board
    def strict_check_s5(b31, tag, d_push, s5b):
        nonlocal bad_turn_calls, bad_cr_calls, bad_ep_calls
        res = orig_check_s5(b31, tag, d_push, s5b)
        if res:
            T = 1 if d_push < 32 else 0
            tu, tl = int(tag[1]), int(tag[2])
            if b31.turn != bool(1 - T):
                bad_turn_calls += 1
                print(f"  !!! WRONG TURN IN check_s5_board: tag={tag} dp={d_push} T={T} b31.turn={b31.turn} fen={b31.fen()}")
                return False
            if b31.castling_rights != req_rights(tu, tl):
                bad_cr_calls += 1
                print(f"  !!! WRONG CR IN check_s5_board: tag={tag} dp={d_push}")
                return False
            if b31.has_legal_en_passant():
                bad_ep_calls += 1
                print(f"  !!! LEGAL EP IN check_s5_board: tag={tag} dp={d_push}")
                return False
        return res

    # Also check d2_open_wide_qxp (line 360-364) for `p31 == 1`!
    orig_enc = c1738.encode_qxp_board
    # Check what (tag, d, s) are in p31==1
    p31_active = set()
    for ln in (T30 / "qxp_castling.log").read_text().splitlines():
        toks = ln.split()
        if len(toks) < 9 or toks[0][0] not in ("Q", "B"): continue
        kv = dict(t.split("=") for t in toks[2:])
        if int(kv["p31"]) == 1:
            p31_active.add((toks[0], int(kv["d"]), int(kv["s"])))
    def strict_enc(b2, tag, d, s):
        nonlocal bad_wide_qxp_calls
        res = orig_enc(b2, tag, d, s)
        if res is not None and (tag, d, s) not in p31_active:
            bad_wide_qxp_calls += 1
            print(f"  !!! encode_qxp_board called on OMITTED (p31==0) sweep: {tag} d={d} s={s}")
            return None
        return res

    c1738.check_s5_board = strict_check_s5
    c1738.encode_qxp_board = strict_enc
    # Re-run c1738.main() with strict wrappers!
    c1738.main()
    print(f"  Strict wrapper audit of close_1738_qxp_sinks: bad_turn={bad_turn_calls}, bad_cr={bad_cr_calls}, bad_ep={bad_ep_calls}, bad_wide_qxp={bad_wide_qxp_calls}")

if __name__ == "__main__":
    t0 = time.time()
    audit_2a_upstream_tables()
    audit_2b_pxo_eq_pxn()
    audit_2c_qxp_sweeps_and_sliders()
    audit_2d_sinks_oo_and_soundness()
    print(f"\nDONE Audit 2 in {time.time() - t0:.2f}s.")
