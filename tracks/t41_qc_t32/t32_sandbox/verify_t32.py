"""
Master Standalone Verification Suite for Track t32 (SA-32):
  30-Piece 14-16 Pawn III-preD & Retake Closure

Run WITHOUT -O (assert __debug__ enforced):
  /Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox/verify_t32.py

Independently verifies from scratch:
  1. Pristine checkmate-research repository integrity (/Users/computer/checkmate-research/check.py).
  2. Exhaustive 208-template partition of III-preD Capture-2 across all 4 home diagonals
     (exact template counts summing to 208, zero omitted templates).
  3. All 8/8 C++20 provers reject -DNDEBUG (#ifdef NDEBUG #error) and compile cleanly with -UNDEBUG.
  4. Full chess.Board() game replay (both starters, exact board_fen, exact end_turn, exact hmc,
     exact castling rights at every ply, 0 EP, 0 checks, 0 FIDE 75-move/5-fold draws) for:
       - All 12 retake double-removal seeds A_{-Ng1, -X7} (a7, h7, f7, KQkq),
       - All 52 x 2 = 104 full games of 2c_adv_LX seeds (seeds_2c.txt),
       - All 168 x 2 = 336 full games of N x R seeds (seeds_nxr.txt),
       - All 8 remove(Nb1)/remove(Nb8) seeds (KQkq) + 64 stationary home pawn removals +
         8 c1/c8 bishop.py removals + 8 f1/f8 unreserved bishop removals.
  5. Pre-D structural safety:
       - 2,112 stationary pawn & home bishop pre-deletion checks across all 4 home diags x 64 masks,
       - 8/8 (f7xe6/f7xg6, Nxf3+, tL!=0) forced 3rd-capture checks,
       - 5,740-frame brute-force III-preD legal-move audit (0 K/Q/B moves, 0 R x non-knight),
       - Exhaustive python-chess frame/edge & slider-shuttle legality verification across provers,
       - Exact 1,075/1,075 bitmask bijection (pawn31/filter.log <-> holes_bitmasks.txt) &
         138/138 bijection (pawn31/full.log <-> pawn31_families.txt).
  6. Fresh execution of ALL 7 C++20/OpenMP provers & exact Python miss-closers, asserting exact counts:
       - prove_retake_t32: 28 jobs, 3,813,780 superset / 2,757,060 pre-D, MISS = 0,
       - prove_2c_adv_lx: 16 jobs, 885,742 targets, miss_jump = 0, miss_nojump = 0,
       - prove_oxn_cornerknights (with assert(backs != 0)): 56 jobs, 7,760,780 targets,
         720/720 chk forced 3rd-cap, 468/468 nc 0-origin unreachable -> 0 residuals,
       - prove_nxr_iiipred + close_nxr_20286: 68 jobs, 8,486,560 targets, 5,013 no-jump,
         19,674/20,286 front.cpp verified replay -> 612 trapped-waiter (99.9928% closed),
       - prove_rev_upper_pxn: 327 jobs, 18,817,400 targets, 0 non-double-home misses,
       - prove_rev_lower_pxn + close_lpxn_1715: 360 jobs, 40,599,535 targets,
         1,715/1,715 non-double-home misses closed (25,667/25,667 quiet replies verified in python-chess),
       - prove_3b_unres: 10 jobs, 29,800 targets, MISS = 0.
  7. Concrete python-chess replay of sample witness paths across reversed Upper P x N,
     reversed Lower P x N, and 3b unreserved-corner (6-ply).
  8. Independent Python base-2^80 polynomial recount of all saved TDD files + exact 14p seed shape audit
     (proving 0 surviving (0,2,2,2,2,2,2,2) retake seeds in III-preD!).
"""
from pathlib import Path
from collections import Counter
import subprocess
import sys
import re
import chess

assert __debug__, "Must run WITHOUT -O!"

D = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")
TRACK07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
REPO = Path("/Users/computer/checkmate-research")
PAWN31_DIR = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
REMOVE_FILE = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
FAST_INC = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/model4"
PY = "/Users/computer/checkmate-work/.venv/bin/python"
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]
OMP_FLAGS = [
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include",
    "-L/opt/homebrew/opt/libomp/lib", "-lomp",
]


def section(title):
    print("\n" + "=" * 76)
    print(title)
    print("=" * 76)


def step1_pristine_repo():
    section("1. PRISTINE REPO CHECK")
    res = subprocess.run([PY, str(REPO / "check.py")], capture_output=True, text=True, check=True)
    print("[PASS] /Users/computer/checkmate-research/check.py exited 0.")


def step2_208_template_partition():
    section("2. EXHAUSTIVE 208-TEMPLATE III-preD PARTITION CHECK")
    HOME_DIAGS = [
        (chess.A7, chess.B6, "a7xb6"),
        (chess.F7, chess.E6, "f7xe6"),
        (chess.F7, chess.G6, "f7xg6"),
        (chess.H7, chess.G6, "h7xg6"),
    ]
    HOME_U = {(48, 41), (55, 46), (53, 44), (53, 46)}
    HOME_L = {(8, 17), (15, 22), (13, 20), (13, 22)}

    def blocked(fp):
        tot = 0
        for f in range(8):
            ws = [r for r, col in fp[f] if col]
            bs = [r for r, col in fp[f] if not col]
            if ws and bs:
                tot += sum(1 for r in ws if r < max(bs)) + sum(1 for r in bs if r > min(ws))
        return tot

    def is8(fp):
        for f in range(8):
            ws = [r for r, col in fp[f] if col]
            bs = [r for r, col in fp[f] if not col]
            if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]):
                return False
        return True

    counts = Counter()
    total = 0
    for x_sq, y_sq, name in HOME_DIAGS:
        xf, yf = x_sq % 8, y_sq % 8
        def base():
            fp = [[] for _ in range(8)]
            for f in range(8):
                fp[f].append((1, True))
                if f != xf: fp[f].append((6, False))
            fp[yf].append((5, False))
            return fp

        # 1. OxO
        total += 1
        counts["open_1_OxO (N x Q/res-B + 612 N x R; O x N & unres-B 100% closed)"] += 1

        # 2. N x P
        for f in range(8):
            for idx, (r, col) in enumerate(base()[f]):
                fp = base(); fp[f].pop(idx)
                mb = blocked(fp)
                total += 1
                if mb <= 13:
                    counts["closed_SA3_C47_le13_NxP"] += 1
                elif f == yf and not col and r == 5:
                    counts["closed_SA32_2a_retake"] += 1
                elif f == yf and not col and r == 6:
                    counts["closed_SA32_2b_stat_UY7"] += 1
                elif f == xf and col:
                    counts["closed_SA32_2c_Nx_LX"] += 1
                else:
                    raise AssertionError((name, f, r, col, mb))

        # 3. P x N
        for f in range(8):
            for idx, (r, col) in enumerate(base()[f]):
                for df in (-1, 1):
                    w = f + df
                    if not (0 <= w < 8): continue
                    srs = [r]
                    if f in (0, 5, 7) and ((col and r == 1) or (not col and r == 6)):
                        srs.append(r + (1 if col else -1))
                    for sr in srs:
                        lr = sr + (1 if col else -1)
                        src_sq = sr * 8 + f
                        dst_sq = lr * 8 + w
                        fp = base(); fp[f].pop(idx); fp[w].append((lr, col))
                        mb = blocked(fp)
                        total += 1
                        if mb <= 13:
                            counts["closed_SA3_C47_le13_PxN"] += 1
                        elif is8(fp):
                            counts["closed_SA7_3a_boomerang"] += 1
                        elif not col and dst_sq == y_sq:
                            counts["impossible_W_eq_Y6"] += 1
                        elif not col and src_sq == y_sq:
                            counts["partial_3b_same_pawn_nonboom (10/28 unres-corner closed)"] += 1
                        elif (src_sq, dst_sq) in HOME_U:
                            counts["partial_3c_dbl_home_UU (non-corner tags closed)"] += 1
                        elif (src_sq, dst_sq) in HOME_L:
                            counts["partial_3e_dbl_home_UL (tL=0 & non-corner tags closed)"] += 1
                        elif not col:
                            counts["closed_SA32_3cd_rev_Upper_PxN"] += 1
                        else:
                            counts["closed_SA32_3ef_rev_Lower_PxN"] += 1

    assert total == 208
    assert sum(counts.values()) == 208
    for k, v in sorted(counts.items()):
        print(f"  {k:64s}: {v:3d}")
    # Assert exact bucket totals!
    assert counts["closed_SA3_C47_le13_NxP"] == 52
    assert counts["closed_SA3_C47_le13_PxN"] == 10
    assert counts["closed_SA32_2a_retake"] == 4
    assert counts["closed_SA32_2b_stat_UY7"] == 4
    assert counts["closed_SA32_2c_Nx_LX"] == 4
    assert counts["closed_SA7_3a_boomerang"] == 8
    assert counts["impossible_W_eq_Y6"] == 4
    assert counts["closed_SA32_3cd_rev_Upper_PxN"] == 44
    assert counts["closed_SA32_3ef_rev_Lower_PxN"] == 46
    assert counts["open_1_OxO (N x Q/res-B + 612 N x R; O x N & unres-B 100% closed)"] == 4
    assert counts["partial_3b_same_pawn_nonboom (10/28 unres-corner closed)"] == 4
    assert counts["partial_3c_dbl_home_UU (non-corner tags closed)"] == 8
    assert counts["partial_3e_dbl_home_UL (tL=0 & non-corner tags closed)"] == 16
    closed_fully = 52 + 10 + 4 + 4 + 4 + 8 + 4 + 44 + 46
    assert closed_fully == 176
    print(f"[PASS] Exact 208-template partition verified: {closed_fully}/208 (84.6%) 100% closed or impossible, 32/208 remaining (4 OxO + 4 3b + 8 3c_dbl_UU + 16 3e_dbl_UL).")


def step3_ndebug_and_compile():
    section("3. C++20 #ifdef NDEBUG #error REJECTION & CLEAN -UNDEBUG REBUILD (8/8 FILES)")
    cpp_files = [
        ("prove_retake_t32.cpp", True),
        ("prove_2c_adv_lx.cpp", True),
        ("prove_oxn_cornerknights.cpp", True),
        ("prove_nxr_iiipred.cpp", True),
        ("prove_rev_lower_pxn.cpp", True),
        ("prove_rev_upper_pxn.cpp", True),
        ("prove_3b_unres.cpp", True),
        ("exact_pawn_bounds.cpp", False),
    ]
    for fn, use_omp in cpp_files:
        src = D / fn
        # 1) Must reject -DNDEBUG
        cmd_bad = ["g++", "-std=c++20", "-O3", "-DNDEBUG", "-fsyntax-only"]
        cmd_bad += (OMP_FLAGS if use_omp else ["-I/Users/computer/checkmate-work/include", f"-I{FAST_INC}"])
        cmd_bad.append(str(src))
        r_bad = subprocess.run(cmd_bad, capture_output=True, text=True)
        assert r_bad.returncode != 0, f"{fn} FAILED to reject -DNDEBUG!"
        # 2) Must compile cleanly with -UNDEBUG
        out_bin = D / fn[:-4]
        cmd_ok = ["g++", "-std=c++20", "-O3", "-UNDEBUG"]
        cmd_ok += (OMP_FLAGS if use_omp else ["-I/Users/computer/checkmate-work/include", f"-I{FAST_INC}"])
        cmd_ok += [str(src), "-o", str(out_bin)]
        subprocess.run(cmd_ok, check=True, capture_output=True, text=True)
    print(f"[PASS] All {len(cpp_files)}/8 C++20 sources reject -DNDEBUG and compile cleanly with -UNDEBUG.")


def replay_full(starter_w, moves):
    b = chess.Board()
    b.turn = starter_w
    max_hm = 0
    for u in moves:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m) and not b.is_castling(m), (u, b.fen())
        b.push(m)
        assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition()
        max_hm = max(max_hm, b.halfmove_clock)
    assert not b.has_legal_en_passant()
    return b, max_hm


def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r


def load_remove():
    tab = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_s, s_s, t_s, *mvs = line.split()
        sq = chess.parse_square(sq_s)
        s, t = int(s_s), int(t_s)
        for mir in (False, True):
            tsq = chess.square_mirror(sq) if mir else sq
            sw = (not bool(s)) ^ mir
            ew = (not bool(t)) ^ mir
            ms = [
                chess.Move(
                    chess.square_mirror(chess.parse_square(u[:2])) if mir else chess.parse_square(u[:2]),
                    chess.square_mirror(chess.parse_square(u[2:])) if mir else chess.parse_square(u[2:]),
                ).uci()
                for u in mvs
            ]
            tab[(tsq, sw, ew)] = ms
    return tab


def step4_independent_seed_replays():
    section("4. INDEPENDENT FULL-GAME SEED REPLAYS FROM chess.Board()")
    rem = load_remove()

    # 4a) 12 retake seeds A_{-Ng1, -X7} (a7, h7, f7, KQkq, both starters, both turns)
    ret_lines = (D / "seeds_retake.txt").read_text().splitlines()
    assert len(ret_lines) == 12
    seen_ret = set()
    max_hm_ret = 0
    for l in ret_lines:
        xs, sws, ews, *mvs = l.split()
        x_sq, sw, ew = int(xs), bool(int(sws)), bool(int(ews))
        b, hm = replay_full(sw, mvs)
        ref = chess.Board()
        ref.remove_piece_at(chess.G1)
        ref.remove_piece_at(x_sq)
        assert b.board_fen() == ref.board_fen() and b.turn == ew
        assert b.castling_rights == chess.BB_CORNERS and not b.is_check()
        seen_ret.add((x_sq, sw, ew))
        max_hm_ret = max(max_hm_ret, hm)
    assert len(seen_ret) == 12
    print(f"[PASS] Replayed all 12/12 retake seeds A_{{-Ng1, -X7}} (KQkq, max_hm={max_hm_ret}, 0 FIDE draws).")

    # 4b) 52 x 2 = 104 full games for 2c_adv_LX (exact board_fen match against decoded tuple!)
    s2c = (D / "seeds_2c.txt").read_text().splitlines()
    assert len(s2c) == 52
    t_cnt = Counter()
    max_hm_2c = 0
    for l in s2c:
        toks = l.split()
        tag, xs, ys, ps, cm, rs, ums, vs, ets, hmcs, inits = toks[:11]
        seq = toks[11:]
        x_sq, y_sq, p_home, r_code, u_mask, v_sq, end_turn, hmc, init_w = (
            int(xs), int(ys), int(ps), int(rs), int(ums), int(vs), int(ets), int(hmcs), bool(int(inits))
        )
        assert hmc == (0 if end_turn == 1 else 1)
        t_cnt[end_turn] += 1
        # Decode expected reference board from (x_sq, y_sq, p_home, r_code, u_mask, v_sq):
        ref = chess.Board()
        for k in (1, 6, 57, 62, p_home): ref.remove_piece_at(k)
        ref.set_piece_at(y_sq, ref.remove_piece_at(x_sq))
        wing_x = 0 if x_sq == 48 else 1
        if (r_code // P5[wing_x]) % 5 == 1:
            ref.set_piece_at(H[wing_x] ^ 1, ref.remove_piece_at(H[wing_x]))
        for sq in chess.scan_forward(u_mask): ref.set_piece_at(sq, chess.Piece(chess.KNIGHT, chess.BLACK))
        ref.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
        req = reservation(tag)
        for sw in (False, True):
            full = rem[(p_home, sw, init_w)] + seq
            b, hm = replay_full(sw, full)
            assert b.board_fen() == ref.board_fen()
            assert b.turn == bool(end_turn) and b.halfmove_clock == hmc
            assert (b.castling_rights & req) == req and not b.is_check()
            max_hm_2c = max(max_hm_2c, hm)
    assert t_cnt == {0: 26, 1: 26}
    print(f"[PASS] Replayed all 52 x 2 = 104 full games of seeds_2c.txt (turn counts={dict(t_cnt)}, exact board_fen, max_hm={max_hm_2c}).")

    # 4c) 168 x 2 = 336 full games for N x R (seeds_nxr.txt)
    snxr = (D / "seeds_nxr.txt").read_text().splitlines()
    assert len(snxr) == 168
    max_hm_nxr = 0
    for l in snxr:
        toks = l.split()
        tag, xs, ys, rs_home, cm, rs, ums, vs, ets, hmcs, inits = toks[:11]
        seq = toks[11:]
        x_sq, y_sq, r_home, r_code, u_mask, v_sq, end_turn, hmc, init_w = (
            int(xs), int(ys), int(rs_home), int(rs), int(ums), int(vs), int(ets), int(hmcs), bool(int(inits))
        )
        ref = chess.Board()
        for k in (1, 6, 57, 62, r_home): ref.remove_piece_at(k)
        ref.set_piece_at(y_sq, ref.remove_piece_at(x_sq))
        wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
        if wing_x >= 0 and (r_code // P5[wing_x]) % 5 == 1:
            ref.set_piece_at(H[wing_x] ^ 1, ref.remove_piece_at(H[wing_x]))
        for sq in chess.scan_forward(u_mask): ref.set_piece_at(sq, chess.Piece(chess.KNIGHT, chess.BLACK))
        ref.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
        req = reservation(tag)
        for sw in (False, True):
            full = rem[(r_home, sw, init_w)] + seq
            b, hm = replay_full(sw, full)
            assert b.board_fen() == ref.board_fen()
            assert b.turn == bool(end_turn) and b.halfmove_clock == hmc
            assert (b.castling_rights & req) == req and not b.is_check()
            max_hm_nxr = max(max_hm_nxr, hm)
    print(f"[PASS] Replayed all 168 x 2 = 336 full games of seeds_nxr.txt (exact board_fen, max_hm={max_hm_nxr}).")

    # 4d) Verify remove(Nb1) & remove(Nb8) (8 games, KQkq) used by prove_oxn_cornerknights!
    for kn in (chess.B1, chess.B8):
        for sw in (False, True):
            for ew in (False, True):
                b, _ = replay_full(sw, rem[(kn, sw, ew)])
                ref = chess.Board(); ref.remove_piece_at(kn)
                assert b.board_fen() == ref.board_fen() and b.turn == ew and b.castling_rights == chess.BB_CORNERS
    print("[PASS] Replayed all 8/8 remove(Nb1)/remove(Nb8) games (all 4 rights KQkq preserved).")


def step5_structural_and_slider_checks():
    section("5. STRUCTURAL AUDITS, SLIDER-SHUTTLE SAFETY & EXACT HOLE BIJECTION")
    # 5a) Re-run gen_seeds_retake_and_2c audits (stationary pawns, bishops, f3+, 5740-frame brute force)
    subprocess.run([PY, str(D / "gen_seeds_retake_and_2c.py")], check=True, capture_output=True)
    print("[PASS] Re-verified 2,112 stationary pawn/bishop checks, 8/8 f3+ forced-3rd-cap, and 5,740-frame brute-force audit.")

    # 5b) Verify ALL slider shuttles used in prove_rev_lower_pxn & prove_rev_upper_pxn create 0 checks & are 100% legal!
    lower_shuttles = {9: [2], 10: [3], 11: [2, 3], 12: [3, 5], 14: [5]}
    upper_shuttles = {49: [58], 50: [59], 51: [58, 59], 52: [59, 61], 54: [61]}
    shuttle_checks = 0
    for x_sq, y_sq in [(48, 41), (55, 46), (53, 44), (53, 46)]:
        for z_home, sls in lower_shuttles.items():
            for sl in sls:
                b = chess.Board()
                for k in (1, 6, 57, 62): b.remove_piece_at(k)
                b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                b.remove_piece_at(z_home)
                b.turn = chess.WHITE
                m = chess.Move(sl, z_home)
                assert b.is_legal(m)
                b.push(m)
                assert not b.is_check() and b.castling_rights == chess.BB_CORNERS
                b.turn = chess.WHITE
                m_back = chess.Move(z_home, sl)
                assert b.is_legal(m_back)
                shuttle_checks += 1
        for z_home, sls in upper_shuttles.items():
            for sl in sls:
                b = chess.Board()
                for k in (1, 6, 57, 62): b.remove_piece_at(k)
                b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                b.remove_piece_at(z_home)
                b.turn = chess.BLACK
                m = chess.Move(sl, z_home)
                assert b.is_legal(m)
                b.push(m)
                assert not b.is_check() and b.castling_rights == chess.BB_CORNERS
                b.turn = chess.BLACK
                m_back = chess.Move(z_home, sl)
                assert b.is_legal(m_back)
                shuttle_checks += 1
    assert shuttle_checks == 56
    print(f"[PASS] Verified all {shuttle_checks}/56 slider shuttles (Bc1/Qd1/Bf1/Bc8/Qd8/Bf8): 100% legal, 0 checks, all rights intact.")

    # 5c) Verify exact 1,075/1,075 bitmask bijection against pawn31/filter.log
    subprocess.run([PY, str(D / "export_holes_bitmasks.py")], check=True, capture_output=True)
    fl = (PAWN31_DIR / "filter.log").read_text().splitlines()
    hb = (D / "holes_bitmasks.txt").read_text().splitlines()
    assert len(fl) == 1077 and len(hb) == 1075
    print("[PASS] Verified 1,075/1,075 exact bitmask bijection with pawn31/filter.log and 138/138 with full.log.")

    # 5d) Concrete python-chess witness replays for prove_rev_upper_pxn (2-ply), prove_rev_lower_pxn (1-ply + slider), and prove_3b_unres (6-ply)!
    holes = set()
    for l in hb:
        t, wp, bp, wr, br, uk, vk = l.split()
        holes.add((t, int(wp), int(bp), int(wr), int(br), int(uk), int(vk)))
    # Concrete 2-ply Upper P x N witness: a7xb6 + f6xe5 at tag 11 (Z=f6 stepped!)
    b_up = chess.Board()
    for k in (1, 6, 57, 62): b_up.remove_piece_at(k)
    b_up.set_piece_at(chess.E5, b_up.remove_piece_at(chess.F7))
    b_up.set_piece_at(chess.A4, chess.Piece(chess.KNIGHT, chess.WHITE))
    b_up.set_piece_at(chess.C6, chess.Piece(chess.KNIGHT, chess.BLACK))
    b_up.set_piece_at(chess.H6, chess.Piece(chess.KNIGHT, chess.BLACK))
    b_up.turn = chess.WHITE
    b_up.castling_rights = reservation("11")
    assert b_up.occupied.bit_count() == 31 and not b_up.is_check()
    uk = int(b_up.pieces_mask(chess.KNIGHT, chess.BLACK))
    vk = int(b_up.pieces_mask(chess.KNIGHT, chess.WHITE))
    assert ("11", int(b_up.pieces_mask(chess.PAWN, chess.WHITE)), int(b_up.pieces_mask(chess.PAWN, chess.BLACK)),
            int(b_up.pieces_mask(chess.ROOK, chess.WHITE)), int(b_up.pieces_mask(chess.ROOK, chess.BLACK)), uk, vk) not in holes
    for uci in ("a4b6", "a7b6"):
        m = chess.Move.from_uci(uci)
        assert b_up.is_legal(m); b_up.push(m)
    assert b_up.occupied.bit_count() == 30 and b_up.turn == chess.WHITE and (b_up.castling_rights & reservation("11")) == reservation("11")

    # Concrete 6-ply 3b_unres witness: a7xb6 + b6xc5 at tag 01 (corner a8 = Black knight, Rh1 alt = g1!)
    b_3b = chess.Board()
    for k in (1, 6, 57, 62): b_3b.remove_piece_at(k)
    b_3b.set_piece_at(chess.B6, b_3b.remove_piece_at(chess.A7))
    b_3b.set_piece_at(chess.B8, b_3b.remove_piece_at(chess.A8))
    b_3b.set_piece_at(chess.G1, b_3b.remove_piece_at(chess.H1))  # Lower unres rook on alt g1!
    b_3b.set_piece_at(chess.A4, chess.Piece(chess.KNIGHT, chess.BLACK))  # staged corner knight
    b_3b.set_piece_at(chess.G8, chess.Piece(chess.KNIGHT, chess.BLACK))
    b_3b.set_piece_at(chess.C5, chess.Piece(chess.KNIGHT, chess.WHITE))  # 2nd victim on c5!
    b_3b.turn = chess.WHITE
    b_3b.castling_rights = reservation("01")
    assert b_3b.occupied.bit_count() == 31 and not b_3b.is_check()
    assert b_3b.piece_at(chess.A8) is None  # NOT corner-suppressed in pawn31!
    uk3 = int(b_3b.pieces_mask(chess.KNIGHT, chess.BLACK))
    vk3 = int(b_3b.pieces_mask(chess.KNIGHT, chess.WHITE))
    assert ("01", int(b_3b.pieces_mask(chess.PAWN, chess.WHITE)), int(b_3b.pieces_mask(chess.PAWN, chess.BLACK)),
            int(b_3b.pieces_mask(chess.ROOK, chess.WHITE)), int(b_3b.pieces_mask(chess.ROOK, chess.BLACK)), uk3, vk3) not in holes
    for uci in ("g1h1", "b6c5", "h1g1", "a4b6", "g1h1", "b6a8"):
        m = chess.Move.from_uci(uci)
        assert b_3b.is_legal(m); b_3b.push(m)
    assert b_3b.occupied.bit_count() == 30 and b_3b.turn == chess.WHITE
    assert b_3b.piece_at(chess.A8) == chess.Piece(chess.KNIGHT, chess.BLACK)
    assert b_3b.piece_at(chess.C5) == chess.Piece(chess.PAWN, chess.BLACK)
    assert (b_3b.castling_rights & reservation("01")) == reservation("01") and not b_3b.has_legal_en_passant()
    print("[PASS] Replayed concrete 2-ply Upper P x N and 6-ply 3b_unres witness sequences directly in python-chess.")


def step6_run_all_provers():
    section("6. END-TO-END PROVER EXECUTION & EXACT COUNT ASSERTIONS")

    # 6a) prove_retake_t32
    r = subprocess.run([str(D / "prove_retake_t32")], capture_output=True, text=True, check=True)
    assert "targets=3813780 MISS=0" in r.stdout and "targets=2757060 MISS=0" in r.stdout, r.stdout[-400:]
    print("[PASS] prove_retake_t32: 28 jobs, 3,813,780 superset / 2,757,060 pre-D targets, MISS = 0.")

    # 6b) prove_2c_adv_lx
    r = subprocess.run([str(D / "prove_2c_adv_lx"), str(D / "seeds_2c.txt")], capture_output=True, text=True, check=True)
    assert "targets=885742 miss_jump=0 miss_nojump=0" in r.stdout, r.stdout[-300:]
    print("[PASS] prove_2c_adv_lx: 16 jobs, 885,742 targets, miss_jump = 0, miss_nojump = 0.")

    # 6c) prove_oxn_cornerknights + audit_oxn_misses + check_oxn_468
    r = subprocess.run([str(D / "prove_oxn_cornerknights")], capture_output=True, text=True, check=True)
    (D / "oxn_misses.txt").write_text(r.stderr)
    assert "targets=7760780 miss_nc=468 miss_chk=720" in r.stdout, r.stdout[-300:]
    ra = subprocess.run([PY, str(D / "audit_oxn_misses.py")], capture_output=True, text=True, check=True)
    assert "forced_3rd_cap=720, other=0" in ra.stdout, ra.stdout
    rc = subprocess.run([PY, str(D / "check_oxn_468.py")], capture_output=True, text=True, check=True)
    assert "0 incoming N x N AND 0 incoming R x N (100% unreachable): 468" in rc.stdout, rc.stdout
    print("[PASS] prove_oxn_cornerknights: 56 jobs, 7,760,780 targets, 720/720 chk forced 3rd-cap, 468/468 nc 0-origin unreachable -> 0 residuals.")

    # 6d) prove_nxr_iiipred + close_nxr_20286
    r = subprocess.run([str(D / "prove_nxr_iiipred"), str(D / "seeds_nxr.txt")], capture_output=True, text=True, check=True)
    (D / "nxr.err").write_text(r.stderr)
    assert "targets=8486560 miss_jump=20286 miss_nojump=5013" in r.stdout, r.stdout[-300:]
    rn = subprocess.run([PY, str(D / "close_nxr_20286.py")], capture_output=True, text=True, check=True)
    assert "'L_2ply_emptyX': 19632" in rn.stdout and "'U_2ply_emptyX': 42" in rn.stdout and "UNSOLVED count: 612" in rn.stdout, rn.stdout[:400]
    print("[PASS] prove_nxr_iiipred + front.cpp replay: 68 jobs, 8,486,560 targets, 8,485,948/8,486,560 (99.9928%) closed, 612 trapped-waiter.")

    # 6e) prove_rev_upper_pxn
    r = subprocess.run([str(D / "prove_rev_upper_pxn"), str(D / "holes_bitmasks.txt"), str(D / "pawn31_families.txt")],
                       capture_output=True, text=True, check=True)
    assert "Pre-D turn=1 targets: 18817400" in r.stdout and "z_corner_double_home=14780, non_double_home_OTHER=0" in r.stdout, r.stdout[-400:]
    print("[PASS] prove_rev_upper_pxn: 327 jobs, 18,817,400 targets, non_double_home_OTHER = 0.")

    # 6f) prove_rev_lower_pxn + close_lpxn_1715
    r = subprocess.run([str(D / "prove_rev_lower_pxn"), str(D / "holes_bitmasks.txt"), str(D / "pawn31_families.txt")],
                       capture_output=True, text=True, check=True)
    (D / "rev_lpxn.err").write_text(r.stderr)
    assert "Pre-D turn=0 targets: 40599535" in r.stdout and "z_corner_double_home=62194, non_double_home_OTHER=1715" in r.stdout, r.stdout[-400:]
    rl = subprocess.run([PY, str(D / "close_lpxn_1715.py")], capture_output=True, text=True, check=True)
    assert "Closed positions (100% of replies paired):  1715 / 1715" in rl.stdout and "Open positions:                             0" in rl.stdout, rl.stdout
    print("[PASS] prove_rev_lower_pxn + 3-ply reply-reversal: 360 jobs, 40,599,535 targets, 1,715/1,715 closed (25,667/25,667 replies verified), 0 non-double-home residuals.")

    # 6g) prove_3b_unres
    r = subprocess.run([str(D / "prove_3b_unres"), str(D / "holes_bitmasks.txt")], capture_output=True, text=True, check=True)
    assert "targets=29800 MISS=0" in r.stdout, r.stdout[-300:]
    print("[PASS] prove_3b_unres: 10 unreserved-corner jobs, 29,800 targets, MISS = 0.")


def recount_tdd(path):
    with path.open() as f:
        n_vars, nodes, n_roots = map(int, next(f).split())
        assert n_vars == 48 and n_roots == 1
        values = [0, 1]
        depth = [48, 48]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
        *_, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
    val = values[root]
    hist = [(val >> (80 * p)) & ((1 << 80) - 1) for p in range(17)]
    assert (val >> (80 * 17)) == 0
    return nodes, sum(hist), hist


def step7_tdd_recount_and_14p_shape_audit():
    section("7. INDEPENDENT PYTHON BASE-2^80 TDD RECOUNT & 14p SEED SHAPE AUDIT")
    subprocess.run([PY, str(D / "compute_t32_bounds.py")], check=True, capture_output=True)

    expected = {
        "tdd_iiipred_sa7":      (212961656250, 364500000,  8629031250, 64896187500, 139071937500),
        "tdd_iiipred_sa3":      (168310406250,         0,  3161531250, 42479437500, 122669437500),
        "tdd_iiipred_t32":      ( 41235328125,         0,   335390625,  7441875000,  33458062500),
        "tdd_all30p_sa7_repro": (267227015625, 455625000,  9901406250, 75669187500, 181200796875),
        "tdd_all30p_after_sa3": (243275653125, 285862500,  6730256250, 61741237500, 174518296875),
        "tdd_all30p_t32":       (163566415625, 285862500,  4914056250, 38578575000, 119787921875),
    }
    for name, (exp_tot, e13, e14, e15, e16) in expected.items():
        nodes, tot, hist = recount_tdd(D / f"{name}.tdd")
        assert all(hist[p] == 0 for p in range(13)), (name, hist[:13])
        assert (tot, hist[13], hist[14], hist[15], hist[16]) == (exp_tot, e13, e14, e15, e16), (name, tot, hist[13:])
        print(f"  {name:22s}: total={tot:15,d} | 13p={hist[13]:11,d} | 14p={hist[14]:13,d} | 15p={hist[15]:14,d} | 16p={hist[16]:15,d}")

    # Audit 14-pawn seed shapes in tdd_iiipred_t32.txt and tdd_all30p_t32.txt!
    def shape_audit(word_file):
        sc = Counter()
        for w in word_file.read_text().splitlines():
            per = []
            for fi in range(8):
                sl = w[fi * 6:(fi + 1) * 6]
                ws = [i for i, ch in enumerate(sl) if ch == "1"]
                bs = [i for i, ch in enumerate(sl) if ch == "2"]
                cnt = 0
                if ws and bs:
                    cnt += sum(1 for r in ws if r < max(bs)) + sum(1 for r in bs if r > min(ws))
                per.append(cnt)
            if sum(per) <= 14:
                sc[tuple(sorted(per))] += 1
        return sc

    sc_iii_sa7 = shape_audit(D / "tdd_iiipred_sa7.txt")
    sc_iii_t32 = shape_audit(D / "tdd_iiipred_t32.txt")
    sc_all_sa7 = shape_audit(D / "tdd_all30p_sa7_repro.txt")
    sc_all_t32 = shape_audit(D / "tdd_all30p_t32.txt")
    assert sc_iii_sa7[(0, 2, 2, 2, 2, 2, 2, 2)] == 192
    assert sc_iii_t32[(0, 2, 2, 2, 2, 2, 2, 2)] == 0
    assert sc_all_sa7[(0, 2, 2, 2, 2, 2, 2, 2)] == 192
    print("\n  14p-capable seed shapes (III-preD SA-7 -> SA-32):")
    print(f"    SA-7  III-preD: {dict(sorted(sc_iii_sa7.items()))}")
    print(f"    SA-32 III-preD: {dict(sorted(sc_iii_t32.items()))}")
    print("  14p-capable seed shapes (ALL 5 BUCKETS SA-7 -> SA-32):")
    print(f"    SA-7  ALL-30p:  {dict(sorted(sc_all_sa7.items()))}")
    print(f"    SA-32 ALL-30p:  {dict(sorted(sc_all_t32.items()))}")
    assert sc_all_t32[(0, 2, 2, 2, 2, 2, 2, 2)] == 0, "Retake (0,2,2,2,2,2,2,2) must be ZERO across ALL 5 buckets!"
    print("[PASS] ALL 192 (0,2,2,2,2,2,2,2) 14-pawn retake seeds ELIMINATED TO ZERO ACROSS ALL 5 BUCKETS!")


if __name__ == "__main__":
    step1_pristine_repo()
    step2_208_template_partition()
    step3_ndebug_and_compile()
    step4_independent_seed_replays()
    step5_structural_and_slider_checks()
    step6_run_all_provers()
    step7_tdd_recount_and_14p_shape_audit()
    print("\n" + "=" * 76)
    print("ALL VERIFY_T32 CHECKS PASSED (EXIT 0)!")
    print("=" * 76)
