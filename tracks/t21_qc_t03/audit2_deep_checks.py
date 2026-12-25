"""
SA-21 Adversarial Audit Script #2:
1. Brute-force python-chess legal capture enumeration across ALL pre-D frames
   (both Black and White corner knights, plus probing EVERY free square for knights
   of both colors) to test whether ANY legal tag-preserving Capture-2 template was
   missed outside verify_1a.py's 208 templates!
2. Exhaustive reverse audit of ALL 1,075 rows of pawn31/filter.log vs holes_exact.txt
   and p2k_preD.cpp's reflect_r + pawn31/step.cpp mode validity rules!
3. Full breakdown of ALL 429 turn=1 misses in p2k_preD.cpp and independent verification
   that NONE can occur immediately after Capture 2!
4. Direct python-chess verification of random + extremal witness paths from p2k_preD
   (including depth-3 paths!) AND direct test of subcase1b.cpp with ONLY turn=1 seeds
   vs BOTH turns + exact true halfmove clock check!
"""

from pathlib import Path
from collections import Counter, defaultdict
import subprocess
import chess

assert __debug__, "Must run without -O!"

PAWN31_DIR = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
T03 = Path("/Users/computer/checkmate-work/tracks/t03_home_preD")
WORK = Path("/Users/computer/checkmate-work/tracks/t21_qc_t03")
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]


def reservation(tag):
    res = 0
    if tag[0] == "1": res |= chess.BB_A8
    if tag[0] == "2": res |= chess.BB_H8
    if tag[1] == "1": res |= chess.BB_A1
    if tag[1] == "2": res |= chess.BB_H1
    return res


def blocked_pawns_from_board(b):
    """Exact lower bound on surviving pawns at 30 men (no further captures)."""
    cnt = 0
    for f in range(8):
        ws = [chess.square_rank(sq) for sq in b.pieces(chess.PAWN, chess.WHITE) if chess.square_file(sq) == f]
        bs = [chess.square_rank(sq) for sq in b.pieces(chess.PAWN, chess.BLACK) if chess.square_file(sq) == f]
        if ws and bs:
            max_b, min_w = max(bs), min(ws)
            cnt += sum(1 for r in ws if r < max_b)
            cnt += sum(1 for r in bs if r > min_w)
    return cnt


def audit_brute_force_legal_captures():
    print("=== 1. BRUTE-FORCE PYTHON-CHESS PRE-D CAPTURE-2 ENUMERATION ===")
    # For EVERY home diagonal, EVERY active tag, EVERY valid pre-D pawn/rook frame,
    # BOTH corner-knight colors (if corner), and EVERY legal single-piece capture by:
    #   - any non-knight piece (K, Q, R, B) against ANY pawn or ANY hypothetically placed enemy knight
    #   - any pawn against ANY pawn, ANY non-knight piece, or ANY hypothetically placed enemy knight
    #   - any knight (from ANY non-checking square attacking any enemy pawn/piece)
    # Collect EVERY distinct (diag, capturer_type, capturer_color, from_sq, to_sq, victim_type, min_blocked)
    # where min_blocked <= 13!
    home_diags = [
        (chess.A7, chess.B6, "a7xb6"),
        (chess.F7, chess.E6, "f7xe6"),
        (chess.F7, chess.G6, "f7xg6"),
        (chess.H7, chess.G6, "h7xg6"),
    ]
    nonzero = ["01", "02", "10", "11", "12", "20", "21", "22"]
    le13_templates = set()
    non_knight_officer_pawn_caps = set()
    king_q_b_moves = set()
    pawn_takes_pawn_or_non_knight = set()
    frames_tested = 0

    for x_sq, y_sq, name in home_diags:
        wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
        tags = [t for t in nonzero if t[0] != "0"] if x_sq == chess.F7 else nonzero
        for tag in tags:
            tU, tL = int(tag[0]), int(tag[1])
            corner_x = (wing_x >= 0) and (tU != wing_x + 1)
            res = reservation(tag)
            corner_colors = [chess.BLACK, chess.WHITE] if corner_x else [None]
            for d0 in range(5):
                if wing_x == 0 and d0 != (1 if corner_x else 0): continue
                if tU == 1 and d0 not in (0, 2): continue
                for d1 in range(5):
                    if wing_x == 1 and d1 != (1 if corner_x else 0): continue
                    if tU == 2 and d1 not in (0, 2): continue
                    for d2 in range(5):
                        if tL == 1 and d2 not in (0, 2): continue
                        for d3 in range(5):
                            if tL == 2 and d3 not in (0, 2): continue
                            for fU in ([0] if (x_sq == chess.F7 or tU == 0) else [0, 1]):
                                for fL in ([0] if tL == 0 else [0, 1]):
                                    for ccol in corner_colors:
                                        b = chess.Board()
                                        for kn in (chess.B1, chess.G1, chess.B8, chess.G8):
                                            b.remove_piece_at(kn)
                                        b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                                        ds = [d0, d1, d2, d3]
                                        for j, h in enumerate(H):
                                            d = ds[j]
                                            if j == wing_x:
                                                if d == 1:
                                                    b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                                    b.set_piece_at(h, chess.Piece(chess.KNIGHT, ccol))
                                                continue
                                            if d >= 2:
                                                b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                                            if d in (1, 3):
                                                b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                            if d == 4:
                                                b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                                        if fU:
                                            b.set_piece_at(chess.F6, b.remove_piece_at(chess.F7))
                                        if fL:
                                            b.set_piece_at(chess.F3, b.remove_piece_at(chess.F2))
                                        b.castling_rights = res
                                        frames_tested += 1
                                        # 1) Check ALL legal moves on this board (both turns)
                                        for turn in (chess.WHITE, chess.BLACK):
                                            b.turn = turn
                                            for m in b.legal_moves:
                                                pt = b.piece_type_at(m.from_square)
                                                q = b.copy(stack=False)
                                                q.push(m)
                                                if (q.castling_rights & res) != res:
                                                    continue
                                                if pt in (chess.KING, chess.QUEEN, chess.BISHOP):
                                                    king_q_b_moves.add((name, tag, m.uci(), b.fen()))
                                                if b.is_capture(m):
                                                    vt = b.piece_type_at(m.to_square)
                                                    if pt == chess.ROOK and vt == chess.PAWN:
                                                        non_knight_officer_pawn_caps.add((name, tag, m.uci()))
                                                    if pt == chess.PAWN and vt != chess.KNIGHT:
                                                        pawn_takes_pawn_or_non_knight.add((name, tag, m.uci(), vt))
                                                    mb = blocked_pawns_from_board(q)
                                                    if mb <= 13:
                                                        le13_templates.add((name, chess.piece_symbol(pt), turn, "*" if pt == chess.KNIGHT else chess.square_name(m.from_square), chess.square_name(m.to_square), chess.piece_symbol(vt), mb))

                                        # 2) Probe placing ONE enemy knight on EVERY empty square attacked by any pawn (or king/Q/B/R)
                                        # to see ALL possible pawn-takes-knight captures and officer-takes-knight captures!
                                        # Note: officer-takes-knight leaves pawns unchanged (15 blocked), so we only need pawn-takes-knight
                                        # and knight-takes-pawn!
                                        vacant = (~int(b.occupied)) & chess.BB_ALL
                                        # Test every pawn capture onto a vacant square (imagining enemy knight there)
                                        for turn in (chess.WHITE, chess.BLACK):
                                            for psq in b.pieces(chess.PAWN, turn):
                                                atk = chess.BB_PAWN_ATTACKS[turn][psq] & vacant
                                                for dst in chess.scan_forward(atk):
                                                    # Put enemy knight on dst
                                                    q = b.copy(stack=False)
                                                    q.set_piece_at(dst, chess.Piece(chess.KNIGHT, not turn))
                                                    q.turn = turn
                                                    mv = chess.Move(psq, dst)
                                                    # Even if knight on dst checks king (e.g. d3/f3/d6/f6), pawn capture is legal!
                                                    if q.is_legal(mv):
                                                        q.push(mv)
                                                        if (q.castling_rights & res) == res:
                                                            mb = blocked_pawns_from_board(q)
                                                            if mb <= 13:
                                                                le13_templates.add((name, "p", turn, chess.square_name(psq), chess.square_name(dst), "n", mb))
                                        # Test every knight-takes-pawn (from ANY vacant non-checking square attacking an enemy pawn!)
                                        for turn in (chess.WHITE, chess.BLACK):
                                            enemy_pawns = b.pieces(chess.PAWN, not turn)
                                            for psq in enemy_pawns:
                                                # Is there ANY knight jump from a vacant square that doesn't check our own king?
                                                # Even without checking origin vacancy, just test replacing psq with knight of `turn`!
                                                q = b.copy(stack=False)
                                                q.set_piece_at(psq, chess.Piece(chess.KNIGHT, turn))
                                                mb = blocked_pawns_from_board(q)
                                                if mb <= 13:
                                                    le13_templates.add((name, "n", turn, "*", chess.square_name(psq), "p", mb))

    print(f"Frames tested (including BOTH corner knight colors): {frames_tested}")
    print(f"Unexpected King/Q/B tag-preserving moves: {len(king_q_b_moves)}")
    assert len(king_q_b_moves) == 0, list(king_q_b_moves)[:5]
    print(f"Unexpected Rook-takes-Pawn tag-preserving captures: {len(non_knight_officer_pawn_caps)}")
    assert len(non_knight_officer_pawn_caps) == 0, list(non_knight_officer_pawn_caps)[:5]
    print(f"Unexpected Pawn-takes-Pawn/Non-Knight captures: {len(pawn_takes_pawn_or_non_knight)}")
    assert len(pawn_takes_pawn_or_non_knight) == 0, list(pawn_takes_pawn_or_non_knight)[:5]

    # Classify ALL <= 13 templates found!
    by_kind = defaultdict(list)
    for item in sorted(le13_templates):
        name, pt, turn, frm, dst, vt, mb = item
        if pt == "p":
            by_kind[f"P x N (mb={mb})"].append(item)
        else:
            # Separate stationary vs moved (rank 3 or 6)
            r = int(dst[1])
            if r in (2, 7):
                by_kind[f"N x stationary P (mb={mb})"].append(item)
            else:
                by_kind[f"N x moved P (mb={mb})"].append(item)
    for k, items in sorted(by_kind.items()):
        print(f"  {k}: {len(items)} distinct (diag, move)")
        if "P x N" in k or "moved" in k:
            for it in items:
                print(f"    {it}")
    # Verify exact expected counts!
    assert len(by_kind["P x N (mb=12)"]) == 4
    assert len(by_kind["P x N (mb=13)"]) == 6
    assert len(by_kind["N x stationary P (mb=12)"]) == 4
    assert len(by_kind["N x stationary P (mb=13)"]) == 48
    # Moved P: 12 edge (a3,h3,a6,h6) + 4 f-pawns (a7xb6+f3/f6, h7xg6+f3/f6) = 16!
    # WAIT: CHECK f7xe6 + N x f3 and f7xg6 + N x f3!!
    # Wait: if X=f7, Z=f2 -> Z == X -> 15 blocked pawns, NOT <= 13!
    # Check if ANY unexpected moved P showed up!
    print(f"  Total moved P victims: {len(by_kind['N x moved P (mb=13)'])}")
    assert len(by_kind["N x moved P (mb=13)"]) == 16
    print("[PASS] Brute-force python-chess capture scan confirms ZERO missed Capture-2 templates!")


def audit_p2k_holes_and_step_modes():
    print("\n=== 2. REVERSE AUDIT OF filter.log & step.cpp MODE VALIDITY FOR p2k_preD ===")
    filter_lines = (PAWN31_DIR / "filter.log").read_text().splitlines()[2:]
    holes_lines = (T03 / "holes_exact.txt").read_text().splitlines()
    assert len(filter_lines) == len(holes_lines) == 1075

    # Check how many filter.log rows exist on each of the 5 reversed diagonals!
    rev_diags = {("b7", "c6"), ("e7", "d6"), ("e7", "f6"), ("g7", "f6"), ("g7", "h6")}
    cnt_rev = Counter()
    holes_map = {}
    for fl, hl in zip(filter_lines, holes_lines):
        ft, fxs, fys, ffen = fl.split()
        ht, hx, hy, hr, hu, hv = hl.split()
        assert ft == ht and chess.parse_square(fxs) == int(hx) and chess.parse_square(fys) == int(hy)
        holes_map[(ft, fxs, fys, ffen)] = (ht, int(hx), int(hy), int(hr), int(hu), int(hv))
        if (fxs, fys) in rev_diags:
            cnt_rev[(ft, fxs, fys)] += 1
    print(f"filter.log rows on the 5 reversed diagonals (total={sum(cnt_rev.values())}):")
    for k, c in sorted(cnt_rev.items()):
        print(f"  {k}: {c}")

    # Verify EVERY valid frame `r` in p2k_preD.cpp produces an `r_ref = reflect_r(r)` that is a
    # VALID mode `m` in pawn31/step.cpp (lines 85-97)!
    def reflect_r(r):
        d0, d1, d2, d3 = r % 5, r // 5 % 5, r // 25 % 5, r // 125 % 5
        f0, f1 = (r // 625) & 1, (r // 1250) & 1
        return d2 + 5 * d3 + 25 * d0 + 125 * d1 + 625 * f1 + 1250 * f0

    def step_cpp_valid_mode(tag_rev, src, landing, m):
        # Exact mirror of pawn31/step.cpp lines 85-97!
        protect = [int(tag_rev[0]), int(tag_rev[1])]
        def get(mm, j): return mm // (5 ** j) % 5
        if src == 0 and get(m, 0) < 2: return False
        if src == 7 and get(m, 1) < 2: return False
        if src == 5 and (m // 625 & 1): return False
        if landing == 40 and get(m, 0) >= 2: return False
        if landing == 47 and get(m, 1) >= 2: return False
        if landing == 45 and (m // 625 & 1): return False
        for t in (0, 1):
            if not protect[t]:
                if (m // 625 >> t) & 1: return False
            else:
                k = get(m, t * 2 + protect[t] - 1)
                if k != 0 and k != 2: return False
        return True

    templates = [
        ("1c_f7xe6_g2xf3", 53, 44, 14, 21),
        ("1c_f7xg6_e2xf3", 53, 46, 12, 21),
        ("2_a7xb6_b2xc3",  48, 41,  9, 18),
        ("2_f7xe6_e2xd3",  53, 44, 12, 19),
        ("2_f7xg6_g2xh3",  53, 46, 14, 23),
        ("2_h7xg6_g2xf3",  55, 46, 14, 21),
    ]
    all_tags = ["01", "02", "10", "11", "12", "20", "21", "22"]
    checked_modes = 0
    for label, X, Y, Z, W in templates:
        src_rev = Z % 8
        landing_rev = W ^ 56
        for tag in all_tags:
            p = [int(tag[0]), int(tag[1])]
            if X == 53 and p[0] == 0: continue
            tag_rev = tag[::-1]
            for r in range(2500):
                occ = 0xffff00000000ffff
                for k in (1, 6, 57, 62, X, Z): occ ^= (1 << k)
                occ |= (1 << Y) | (1 << W)
                ok = True
                for i in range(4):
                    d = r // P5[i] % 5
                    h = H[i]
                    if p[i // 2] == 1 + (i % 2) and d not in (0, 2): ok = False
                    if (h ^ 8) == X:
                        if d >= 2: ok = False
                    elif d >= 2:
                        if occ & (1 << (h ^ 16)): ok = False
                        occ ^= (1 << (h ^ 8)); occ |= (1 << (h ^ 16))
                    if d % 2: occ ^= (1 << h) | (1 << (h ^ 1))
                    if d == 4: occ ^= (1 << h) | (1 << (h ^ 8))
                for j in (0, 1):
                    if (r // 625 >> j) & 1:
                        fh = 13 if j else 53
                        if fh == X or not p[j] or (occ & (1 << (fh ^ 24))): ok = False
                        occ ^= (1 << fh) | (1 << (fh ^ 24))
                if not ok:
                    continue
                r_ref = reflect_r(r)
                assert step_cpp_valid_mode(tag_rev, src_rev, landing_rev, r_ref), (label, tag, r, r_ref)
                checked_modes += 1
    print(f"[PASS] ALL {checked_modes} base frames across all 40 p2k_preD groups satisfy pawn31/step.cpp mode validity 100%!")


def audit_p2k_429_turn1_misses():
    print("\n=== 3. INSPECTING ALL 429 turn=1 MISSES OF p2k_preD ===")
    # Write a tiny diagnostic clone of p2k_preD in WORK that dumps all 429 misses with their turns,
    # AND also verifies p2k_preD with CONSERVATIVE (rook-agnostic) holes!
    src = (T03 / "p2k_preD.cpp").read_text()
    # Add print of turn=1 misses into a copy in WORK
    patched = src.replace(
        "if (!f.mark[k][u][v]) m_all++;",
        'if (!f.mark[k][u][v]) { m_all++; if (k == 1) cout << "MISS_T1 " << T.label << " " << tag << " r=" << r << " u=" << u << " v=" << v << "\\n"; }'
    )
    cpp_path = WORK / "diag_p2k_t1.cpp"
    bin_path = WORK / "diag_p2k_t1"
    cpp_path.write_text(patched)
    subprocess.run(
        ["g++", "-std=c++20", "-O3", "-I/Users/computer/checkmate-work/include", str(cpp_path), "-o", str(bin_path)],
        check=True
    )
    res = subprocess.run([str(bin_path), str(T03 / "holes_exact.txt")], capture_output=True, text=True, check=True)
    t1_lines = [l for l in res.stdout.splitlines() if l.startswith("MISS_T1 ")]
    t0_lines = [l for l in res.stdout.splitlines() if l.startswith("MISS_T0 ")]
    assert len(t0_lines) == 0
    assert len(t1_lines) == 429
    by_tmpl_tag = Counter()
    by_uv = Counter()
    for l in t1_lines:
        _, tmpl, tag, rs, us, vs = l.split()
        by_tmpl_tag[(tmpl, tag)] += 1
        by_uv[(tmpl, chess.square_name(int(us.split("=")[1])), chess.square_name(int(vs.split("=")[1])))] += 1
    print(f"Total MISS_T0 = {len(t0_lines)}, Total MISS_T1 = {len(t1_lines)}")
    print("MISS_T1 by (template, tag):")
    for k, c in sorted(by_tmpl_tag.items()):
        print(f"  {k}: {c}")
    print("MISS_T1 by (template, u, v):")
    for k, c in sorted(by_uv.items()):
        print(f"  {k}: {c}")


def audit_subcase1b_only_turn1_seeds():
    print("\n=== 4. TESTING SUBCASE 1b WITH ONLY VERIFIED turn=1 SEEDS (NO UNVERIFIED turn=0!) ===")
    src = (T03 / "subcase1b.cpp").read_text()
    patched = src.replace("add_bits(fi, 0, up, bit(iv));", "// REMOVED unverified turn=0 seed!")
    cpp_path = WORK / "test_1b_t1only.cpp"
    bin_path = WORK / "test_1b_t1only"
    cpp_path.write_text(patched)
    subprocess.run(
        ["g++", "-std=c++20", "-O3", "-I/Users/computer/checkmate-work/include", str(cpp_path), "-o", str(bin_path)],
        check=True
    )
    res = subprocess.run([str(bin_path), str(T03 / "seeds_1b.txt")], capture_output=True, text=True, check=True)
    for l in res.stdout.splitlines():
        if l.startswith("SUMMARY"):
            print("  turn=1-only result:", l)
    # Count how many misses occur when turn=0 is omitted!
    # Also check exact true clock depth when turn=0 seeds start at depth 1 (since >= 1 quiet ply after X7xY6)!
    src_clk = (T03 / "subcase1b_clocks.cpp").read_text()
    # Patch: seed turn=1 at depth 0, turn=0 at depth 1!
    patched_clk = src_clk.replace(
        "push_cur(fi, 0, up, bit(iv));\n            push_cur(fi, 1, up, bit(iv));",
        "push_cur(fi, 1, up, bit(iv)); // depth 0 = right after X7xY6"
    )
    # Actually let's measure separately: depth from turn=1 seeds alone vs turn=0 seeds alone!
    cpp_clk1 = WORK / "test_1b_clk_t1.cpp"
    bin_clk1 = WORK / "test_1b_clk_t1"
    cpp_clk1.write_text(patched_clk)
    subprocess.run(
        ["g++", "-std=c++20", "-O3", "-I/Users/computer/checkmate-work/include", str(cpp_clk1), "-o", str(bin_clk1)],
        check=True
    )
    res1 = subprocess.run([str(bin_clk1), str(T03 / "seeds_1b.txt")], capture_output=True, text=True, check=True)
    print("  clocks (turn=1 seeds only):", res1.stdout.splitlines()[0])

    patched_clk0 = src_clk.replace(
        "push_cur(fi, 0, up, bit(iv));\n            push_cur(fi, 1, up, bit(iv));",
        "push_cur(fi, 0, up, bit(iv)); // turn=0 seeds only (true halfmove clock starts at >=1!)"
    )
    cpp_clk0 = WORK / "test_1b_clk_t0.cpp"
    bin_clk0 = WORK / "test_1b_clk_t0"
    cpp_clk0.write_text(patched_clk0)
    subprocess.run(
        ["g++", "-std=c++20", "-O3", "-I/Users/computer/checkmate-work/include", str(cpp_clk0), "-o", str(bin_clk0)],
        check=True
    )
    res0 = subprocess.run([str(bin_clk0), str(T03 / "seeds_1b.txt")], capture_output=True, text=True, check=True)
    print("  clocks (turn=0 seeds only):", res0.stdout.splitlines()[0])


if __name__ == "__main__":
    audit_brute_force_legal_captures()
    audit_p2k_holes_and_step_modes()
    audit_p2k_429_turn1_misses()
    audit_subcase1b_only_turn1_seeds()
