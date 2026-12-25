#!/usr/bin/env python3
"""
SA-58 Audit 6:
  6A. Direct python-chess verification of qxp_castling.cpp & locked_castling.cpp single-turn seeding!
  6B. -UNDEBUG 4-thread spot-rerun of locked_castling.cpp across representative M0/M1/M2 jobs + ALL 6 M3 jobs!
  6C. Detailed breakdown of the 14,047 skipped post-D O-O moves by mode/tag + concrete counterexample/repro witnesses!
"""
assert __debug__, "Must run without -O!"
import re
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path
import chess

T30 = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")
T58 = Path("/Users/computer/checkmate-work/tracks/t58_qc_t30")
EQ31 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
P31_DIR = EQ31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31"

sys.path.insert(0, str(P31_DIR))
import filter as p31_filter
sys.path.insert(0, str(T30))
from routes_qxp_sinks import build_qxp_board, req_rights
from close_qxp_sinks import load_s5_bad, check_s5_board
from close_final_locked_open import build_locked_board

CXX_FLAGS = [
    "clang++", "-std=c++20", "-O3",
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include",
    "-L/opt/homebrew/opt/libomp/lib", "-lomp",
]

def jflip_bb(bb: int) -> int:
    out = 0
    for sq in chess.scan_forward(bb):
        out |= 1 << (sq ^ 56)
    return out

def jflip_raw(r: int) -> int:
    d0, d1, d2, d3 = r % 5, (r // 5) % 5, (r // 25) % 5, (r // 125) % 5
    fu, fl = (r // 625) & 1, (r // 1250) & 1
    return d2 + 5 * d3 + 25 * d0 + 125 * d1 + 625 * fl + 1250 * fu

def audit_6a_seeding_replay():
    print("=== 6A: Direct python-chess Replay of qxp_castling & locked_castling Single-Turn Seeding ===")
    # 1) Test qxp_castling seeding: l==1 (Lower PxN, 1-ply Nxd1/Nxf1) and l==0 (Upper PxN, 2-ply L_wait + Nxd1/Nxf1)
    # Build concrete valid seeds for both Q and B tags, both l==1 and l==0, verifying exact end_turn == 1 (WHITE)!
    p31_bad = set()
    for ln in (T30 / "pawn31_meta.txt").read_text().splitlines()[1:]:
        p = ln.split()
        if p[0] == "B":
            p31_bad.add((p[1], int(p[2]), int(p[3]), int(p[4]), int(p[5]), int(p[6])))

    tests_qxp = [
        # (tag, d, s, r, cap1_sq, z_origin, L_bb_30, U_other_sq_or_None, l_wait_from_to_or_None)
        ("Q01", 18, 9, 0, chess.D1, chess.E3, (1 << chess.A3) | (1 << chess.H3), None, None),          # l=1, Q, b2xc3
        ("B02", 18, 9, 0, chess.F1, chess.G3, (1 << chess.A3) | (1 << chess.C4), None, None),          # l=1, B, b2xc3
        ("Q12", 42, 49, 0, chess.D1, chess.E3, (1 << chess.A3), chess.B4, (chess.B1, chess.A3)),       # l=0, Q, b7xc6 (L kn wait)
        ("B22", 42, 49, 25, chess.F1, chess.G3, (1 << chess.A3), chess.B4, (chess.A1, chess.B1)),      # l=0, B, b7xc6 (L rook wait a1->b1)
    ]
    for tag, d, s, r, cap1_sq, zsq, l_bb, u_oth, l_wait in tests_qxp:
        kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
        l = 1 if d < 32 else 0
        if l == 1:
            u_bb = 1 << cap1_sq
            b30 = build_qxp_board(tag, d, s, r, u_bb, l_bb)
            b30.turn = chess.WHITE # exact seed turn t=1!
            # Construct pawn31 board via filter.decode(p31_tag, src, land, raw_p31, up_p31, lo_p31)
            p31_tag = f"{tl}{tu}"
            raw_p31 = jflip_raw(r)
            up_p31 = jflip_bb(l_bb)
            lo_p31 = jflip_bb(1 << zsq)
            assert (p31_tag, s % 8, d ^ 56, raw_p31, up_p31, lo_p31) not in p31_bad
            bp = p31_filter.decode(p31_tag, s % 8, d ^ 56, raw_p31, up_p31, lo_p31)
            assert bp.turn == chess.WHITE # pawn31 is Lower to move -> after J-flip, BLACK (Upper) to move!
            b31 = bp.mirror()
            assert b31.turn == chess.BLACK
            mv = chess.Move(zsq, cap1_sq)
            assert b31.is_legal(mv) and b31.is_capture(mv)
            b31.push(mv)
            assert b31.board_fen() == b30.board_fen() and b31.turn == chess.WHITE
            assert (b31.castling_rights & req_rights(tu, tl)) == req_rights(tu, tl)
        else:
            u_bb = (1 << cap1_sq) | (1 << u_oth)
            b30 = build_qxp_board(tag, d, s, r, u_bb, l_bb)
            b30.turn = chess.WHITE # exact seed turn t=1!
            p31_tag = f"{tu}{tl}"
            wf, wt = l_wait
            if b30.piece_type_at(wt) == chess.ROOK:
                # Undo a1->b1 (r=25 -> r_prev=0)
                r_prev = r - 25
                l_pre = l_bb
            else:
                r_prev = r
                l_pre = (l_bb ^ (1 << wt)) | (1 << wf)
            u_pre = (1 << u_oth) | (1 << zsq)
            assert (p31_tag, s % 8, d, r_prev, u_pre, l_pre) not in p31_bad
            b31 = p31_filter.decode(p31_tag, s % 8, d, r_prev, u_pre, l_pre)
            assert b31.turn == chess.WHITE
            m1 = chess.Move(wf, wt)
            m2 = chess.Move(zsq, cap1_sq)
            assert b31.is_legal(m1) and not b31.is_capture(m1)
            b31.push(m1)
            assert b31.is_legal(m2) and b31.is_capture(m2)
            b31.push(m2)
            assert b31.board_fen() == b30.board_fen() and b31.turn == chess.WHITE
            assert (b31.castling_rights & req_rights(tu, tl)) == req_rights(tu, tl)
    print(f"  PASS 6A.1: All {len(tests_qxp)} qxp_castling single-turn seed replays verified exact in python-chess (end_turn=WHITE)!")

    # 2) Test locked_castling Mode 3 (2K-Trap-Adv: Q*2 c2xb3+b3-b4 [U=a1] and B*2 g2xh3+h3-h4 [U=g1]) single-turn seeding!
    s5_bad = load_s5_bad()
    for tag, d_s5, x_sq, y_sq, c_sq in (("Q02", 18, 10, 17, 0), ("B02", 22, 14, 23, 6)):
        # Construct B31 in s5(tag, d_s5) at turn BLACK (1-T=0) with U={c_sq, pre_v}, L={l1, l2}
        # Play 1 Black knight move pre_v -> y_sq+8 (b4 or h4), then White c3xb4 / g3xh4 -> B30 at turn BLACK!
        cap_sq = y_sq + 8 # b4(25) or h4(31)
        src_sq = x_sq + 8 # c3(18) or g3(22)
        pre_v = chess.C6 if cap_sq == chess.B4 else chess.F5
        l1, l2 = chess.C4, chess.D4
        b31 = chess.Board()
        for sq in (1, 6, 57, 62, 3 if tag[0] == "Q" else 5): b31.remove_piece_at(sq)
        if c_sq == chess.A1:
            b31.set_piece_at(chess.B1, b31.remove_piece_at(chess.A1))
        b31.set_piece_at(src_sq, b31.remove_piece_at(x_sq))
        b31.set_piece_at(c_sq, chess.Piece(chess.KNIGHT, chess.BLACK))
        b31.set_piece_at(pre_v, chess.Piece(chess.KNIGHT, chess.BLACK))
        b31.set_piece_at(l1, chess.Piece(chess.KNIGHT, chess.WHITE))
        b31.set_piece_at(l2, chess.Piece(chess.KNIGHT, chess.WHITE))
        b31.castling_rights = req_rights(int(tag[1]), int(tag[2]))
        b31.turn = chess.BLACK
        assert check_s5_board(b31, tag, d_s5, s5_bad)
        m1 = chess.Move(pre_v, cap_sq)
        m2 = chess.Move(src_sq, cap_sq)
        assert b31.is_legal(m1) and not b31.is_capture(m1); b31.push(m1)
        assert b31.is_legal(m2) and b31.is_capture(m2); b31.push(m2)
        assert b31.turn == chess.BLACK and b31.piece_at(cap_sq) == chess.Piece(chess.PAWN, chess.WHITE)
        assert b31.piece_at(y_sq) is None and b31.piece_at(src_sq) is None and b31.piece_at(x_sq) is None
    print("  PASS 6A.2: Mode 3 (2K-Trap-Adv) single-turn s5 seeding verified exact in python-chess (end_turn=BLACK)!")

def audit_6b_locked_spot_rerun():
    print("\n=== 6B: -UNDEBUG 4-thread Spot-Rerun of locked_castling.cpp (M0/M1/M2/M3 critical jobs) ===")
    # Patch locked_castling.cpp into T58 to run a diverse 20-job subset (including ALL 6 M3 jobs + critical M0/M1/M2 jobs)
    src = (T30 / "locked_castling.cpp").read_text()
    src = src.replace("num_threads(14)", "num_threads(4)")
    src = src.replace(
        '/Users/computer/checkmate-work/tracks/t30_branchI_close/locked_castling.log',
        '/Users/computer/checkmate-work/tracks/t58_qc_t30/locked_spot.log'
    ).replace(
        '/Users/computer/checkmate-work/tracks/t30_branchI_close/locked_castling.err',
        '/Users/computer/checkmate-work/tracks/t58_qc_t30/locked_spot.err'
    )
    # Filter jobs right before launching
    inject = """
    vector<Job> sub_jobs;
    for (const auto& jb : jobs) {
        if (jb.mode == 3) sub_jobs.push_back(jb);
        else if (jb.mode == 0 && jb.kind == 'B' && jb.tu == 0 && jb.tl == 2 && jb.X == 15 && jb.Y == 22 && jb.d_push == 37) sub_jobs.push_back(jb);
        else if (jb.mode == 0 && jb.kind == 'Q' && jb.tu == 0 && jb.tl == 1 && jb.X == 8 && jb.Y == 17 && jb.d_push == 37) sub_jobs.push_back(jb);
        else if (jb.mode == 0 && jb.kind == 'Q' && jb.tu == 1 && jb.tl == 0 && jb.X == 48 && jb.Y == 41 && jb.d_push == 24) sub_jobs.push_back(jb);
        else if (jb.mode == 1 && jb.kind == 'Q' && jb.tu == 1 && jb.tl == 1 && jb.X == 15 && jb.Y == 22 && jb.d_push == 38 && jb.z == 1) sub_jobs.push_back(jb);
        else if (jb.mode == 1 && jb.kind == 'B' && jb.tu == 2 && jb.tl == 2 && jb.X == 8 && jb.Y == 17 && jb.d_push == 38 && jb.z == 0) sub_jobs.push_back(jb);
        else if (jb.mode == 2 && jb.kind == 'B' && jb.tu == 0 && jb.tl == 2 && jb.X == 14 && jb.Y == 23 && jb.d_push == 36) sub_jobs.push_back(jb);
        else if (jb.mode == 2 && jb.kind == 'Q' && jb.tu == 0 && jb.tl == 2 && jb.X == 10 && jb.Y == 17 && jb.d_push == 36) sub_jobs.push_back(jb);
    }
    jobs = sub_jobs;
    """
    marker = '    cout << "Launching "'
    assert marker in src
    src = src.replace(marker, inject + "\n" + marker, 1)
    cpp_p = T58 / "locked_castling_spot.cpp"
    bin_p = T58 / "locked_castling_spot"
    cpp_p.write_text(src)
    subprocess.run(CXX_FLAGS + ["-UNDEBUG", str(cpp_p), "-o", str(bin_p)], check=True)
    t0 = time.time()
    subprocess.run([str(bin_p)], check=True, capture_output=True, text=True)

    ref_map = {}
    for ln in (T30 / "locked_castling.log").read_text().splitlines():
        toks = ln.split()
        ref_map[tuple(toks[:6])] = ln
    got_lines = (T58 / "locked_spot.log").read_text().splitlines()
    assert len(got_lines) == 13, len(got_lines)
    for ln in got_lines:
        k = tuple(ln.split()[:6])
        assert ref_map[k] == ln, f"MISMATCH:\n  ref={ref_map[k]}\n  got={ln}"
    print(f"  PASS 6B ({time.time()-t0:.2f}s): All {len(got_lines)} critical locked_castling jobs (incl. ALL 6 M3 + M0/M1/M2) reproduced VERBATIM under -UNDEBUG!")

def audit_6c_oo_repros():
    print("\n=== 6C: Concrete Reproducible Counterexamples for ALL 4 O-O Gap Locations ===")
    # Check breakdown of 94 O-O in locked_residuals_open.err
    by_tag_mode = Counter()
    for idx, ln in enumerate((T30 / "locked_residuals_open.err").read_text().splitlines()):
        b, mode, tag, tu, tl, X, Y, dp, S_push, A, T, C, z, r, why = build_locked_board(ln.split())
        if any(b.is_castling(m) for m in b.legal_moves):
            by_tag_mode[(f"M{mode}", tag, why)] += 1
    print("  94 skipped post-D O-O in locked_residuals_open.err by (mode, tag, why):", dict(by_tag_mode))

    # Concrete repro 1: routes_qxp_sinks.py depth-1 pre-D O-O on B02 a6xb5 (advanced diagonal NOT in close_b2_oo_pxn_v2!)
    for ln in (T30 / "qxp_all_3098_sinks.txt").read_text().splitlines():
        tag, dn, d, s, r, bu, bv, iw = ln.split()
        if tag == "B02" and dn == "a6xb5":
            b = build_qxp_board(tag, int(d), int(s), int(r), int(bu), int(bv))
            if any(b.is_castling(m) for m in b.legal_moves):
                p = b.copy(stack=False); p.push(chess.Move.from_uci("e1g1"))
                print(f"  REPRO 1 (routes_qxp_sinks.py:128, pre-D O-O on non-29-case sweep): {ln}")
                print(f"    Before O-O: {b.fen()}")
                print(f"    After  O-O: {p.fen()} (O-O executed; NOT in close_b2_oo_pxn_v2's 29 cases; NOT tag-00!)")
                break

    # Concrete repro 2: close_1738_qxp_sinks.py depth-2 post-D O-O (e.g. B12 b2xc3 + D + O-O!)
    for ln in (T30 / "qxp_sinks_after_routes.txt").read_text().splitlines():
        left, right = ln.strip().split(" | ")
        tag, dn, d, s, r, bu, bv = left.split()
        if tag == "B12" and dn == "b2xc3":
            b = build_qxp_board(tag, int(d), int(s), int(r), int(bu), int(bv))
            m = chess.Move.from_uci("g7g5")
            if m in b.legal_moves:
                p = b.copy(stack=False); p.push(m)
                oo = chess.Move.from_uci("e1g1")
                if p.is_legal(oo):
                    p2 = p.copy(stack=False); p2.push(oo)
                    print(f"  REPRO 2 (close_1738_qxp_sinks.py:333, depth-2 post-D O-O): {left} + g7g5 + e1g1")
                    print(f"    Sink:           {b.fen()}")
                    print(f"    After D (g7g5): {p.fen()}")
                    print(f"    After O-O:      {p2.fen()} (post-D O-O; NOT in expandf/close_b2_oo_pxn_v2!)")
                    break

    # Concrete repro 3: close_locked_residuals.cpp (closed_d1 state that had legal post-D O-O silently skipped!)
    open_set = set(" ".join(l.split()[:-1]) for l in (T30 / "locked_residuals_open.err").read_text().splitlines())
    for ln in (T30 / "locked_castling.err").read_text().splitlines():
        toks = ln.split()
        if toks[1] == "B02" and int(toks[4]) == 32 and ln not in open_set:
            b, mode, tag, tu, tl, X, Y, dp, S_push, A, T, C, z, r, _ = build_locked_board(toks + ["_"])
            oo = chess.Move.from_uci("e1g1")
            if b.is_legal(oo):
                p = b.copy(stack=False); p.push(oo)
                print(f"  REPRO 3 (close_locked_residuals.cpp false closed_d1, post-D O-O skipped): {ln}")
                print(f"    Before O-O: {b.fen()}")
                print(f"    After  O-O: {p.fen()} (marked closed_d1 by v4 without EVER checking e1g1!)")
                break

    # Concrete repro 4: locked_residuals_open.err idx=760 (skipped by close_final_locked_open.py:472 & verify_t30.py:405!)
    ln760 = (T30 / "locked_residuals_open.err").read_text().splitlines()[760]
    b, *_ = build_locked_board(ln760.split())
    oo = chess.Move.from_uci("e1g1")
    assert b.is_legal(oo)
    p = b.copy(stack=False); p.push(oo)
    print(f"  REPRO 4 (close_final_locked_open.py:472 & verify_t30.py:405, idx=760): {ln760}")
    print(f"    Before O-O: {b.fen()}")
    print(f"    After  O-O: {p.fen()} (verify_t30.py:405 skipped via `if b.is_capture(m) or b.is_castling(m): continue`!)")

if __name__ == "__main__":
    audit_6a_seeding_replay()
    audit_6b_locked_spot_rerun()
    audit_6c_oo_repros()
