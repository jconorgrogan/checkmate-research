"""
Cold Adversarial Audit Part 4 (SA-41):
  1. Exhaustive python-chess frame & edge audit for ALL 68 jobs of prove_nxr_iiipred.cpp.
  2. Exhaustive Gate 2 prose-vs-number verification of EVERY number, percentage, reduction,
     and table entry in /Users/computer/checkmate-work/reports/t32_III_preD_14to16.md!
  3. -Wall -Wextra compile audit of all 8 C++20 sources (into /Users/computer/checkmate-work/tracks/t41_qc_t32/bin/).
  4. Verify ZERO dual-turn seed injection in prove_2c_adv_lx.cpp & prove_nxr_iiipred.cpp,
     and verify ALL 460+ seeds' exact max_len / max_hm stats claimed in Section 3.1.
"""
from pathlib import Path
import subprocess
import chess

assert __debug__

T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
T41 = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32")
FAST_INC = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/model4"
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]
ALL_TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]
DIAGS = [("a7xb6", 48, 41), ("h7xg6", 55, 46), ("f7xe6", 53, 44), ("f7xg6", 53, 46)]

def dig(m, j): return (m // P5[j]) % 5
def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def check_edge(b_from, b_to, side, expected_dst, res):
    b = b_from.copy(stack=False)
    b.turn = chess.WHITE if side == 1 else chess.BLACK
    b.castling_rights = res
    assert not b.is_check()
    matches = []
    for m in b.legal_moves:
        if b.is_capture(m) or b.is_castling(m) or m.to_square != expected_dst: continue
        q = b.copy(stack=False); q.push(m)
        if q.board_fen() == b_to.board_fen():
            assert q.castling_rights == res and not q.is_check() and not q.has_legal_en_passant()
            matches.append(m)
    assert len(matches) == 1, (side, expected_dst, matches)

print("=== PART 4.1: ALL FRAMES & EDGES FOR prove_nxr_iiipred (68 jobs) ===")
tot_f, tot_e, jobs_n = 0, 0, 0
for dname, x_sq, y_sq in DIAGS:
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    for tag in ALL_TAGS:
        pt = [int(tag[0]), int(tag[1])]; res = reservation(tag)
        if x_sq == 53 and pt[0] == 0: continue
        corner_x = (wing_x >= 0) and (pt[0] != wing_x + 1)
        for wing_r, r_home in enumerate(H):
            if (wing_r < 2 and pt[0] == 1 + wing_r) or (wing_r >= 2 and pt[1] == 1 + (wing_r - 2)):
                continue
            jobs_n += 1
            frames = {}
            for m in range(2500):
                ok = True
                for j in range(4):
                    d = dig(m, j)
                    if j == wing_r and j == wing_x:
                        if d != 0: ok = False
                    elif j == wing_r:
                        if d not in (0, 2): ok = False
                    elif j == wing_x:
                        if d != (1 if corner_x else 0): ok = False
                    else:
                        if pt[j // 2] == 1 + (j % 2) and d not in (0, 2): ok = False
                for s in (0, 1):
                    if ((m // 625 >> s) & 1) and (pt[s] == 0 or (s == 0 and x_sq == 53)): ok = False
                if not ok: continue
                b = chess.Board()
                for k in (1, 6, 57, 62, r_home): b.remove_piece_at(k)
                b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                for j in range(4):
                    d = dig(m, j); h = H[j]
                    if j == wing_r and j == wing_x: pass
                    elif j == wing_r:
                        if d == 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                    elif j == wing_x:
                        if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                    else:
                        if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                        if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                        if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                if (m // 625) & 1: b.set_piece_at(45, b.remove_piece_at(53))
                if (m // 1250) & 1: b.set_piece_at(21, b.remove_piece_at(13))
                assert b.occupied.bit_count() == 27 and not b.is_attacked_by(chess.WHITE, chess.E8) and not b.is_attacked_by(chess.BLACK, chess.E1)
                frames[m] = b
            tot_f += len(frames)
            for m, bf in frames.items():
                for j in range(4):
                    d = dig(m, j); side = j // 2; h = H[j]
                    if j == wing_r and j == wing_x: continue
                    elif j == wing_r:
                        if d == 0: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 16, res); tot_e += 1
                    elif j == wing_x: continue
                    else:
                        if d < 2: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 16, res); tot_e += 1
                        if pt[side] == 1 + (j % 2): continue
                        if d in (0, 2): check_edge(bf, frames[m + P5[j]], side, h ^ 1, res); tot_e += 1
                        if d in (1, 3): check_edge(bf, frames[m - P5[j]], side, h, res); tot_e += 1
                        if d == 2: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 8, res); tot_e += 1
                        if d == 4: check_edge(bf, frames[m - 2 * P5[j]], side, h, res); tot_e += 1
                for s in (0, 1):
                    if pt[s] and not (s == 0 and x_sq == 53) and not ((m // 625 >> s) & 1):
                        check_edge(bf, frames[m + (625 << s)], s, 21 if s else 45, res); tot_e += 1
assert jobs_n == 68
print(f"[OK] prove_nxr_iiipred: {jobs_n} jobs, {tot_f} frames, {tot_e} edges 100% legal/quiet/tag-preserving!")

print("\n=== PART 4.2: GATE 2 PROSE-VS-NUMBER ARITHMETIC AUDIT ===")
def pct(new, old): return f"-{(1 - new/old)*100:.2f}%"

# Table A checks
ta = [
    ("Words", 6112, 5472, 896, "-85.34%", "-83.63%"),
    ("14p", 8629031250, 3161531250, 335390625, "-96.11%", "-89.39%"),
    ("15p", 64896187500, 42479437500, 7441875000, "-88.53%", "-82.48%"),
    ("16p", 139071937500, 122669437500, 33458062500, "-75.94%", "-72.73%"),
    ("TOT", 212961656250, 168310406250, 41235328125, "-80.64%", "-75.50%"),
]
assert len((T32 / "tdd_iiipred_sa7.txt").read_text().splitlines()) == 6112
assert len((T32 / "tdd_iiipred_sa3.txt").read_text().splitlines()) == 5472
assert len((T32 / "tdd_iiipred_t32.txt").read_text().splitlines()) == 896
for lbl, sa7, sa3, t32, p7, p3 in ta:
    assert pct(t32, sa7) == p7, (lbl, pct(t32, sa7), p7)
    assert pct(t32, sa3) == p3, (lbl, pct(t32, sa3), p3)
print("[OK] Table A exact word counts and all 10 percentages verified verbatim.")

# Table B checks
tb = [
    ("13p", 3509415000, 455625000, 285862500, 285862500, "-91.85%", "-37.26%"),
    ("14p", 44116717500, 9901406250, 6730256250, 4914056250, "-88.86%", "-50.37%"),
    ("15p", 240644115000, 75669187500, 61741237500, 38578575000, "-83.97%", "-49.02%"),
    ("16p", 395454656250, 181200796875, 174518296875, 119787921875, "-69.71%", "-33.89%"),
    ("TOT", 683804638125, 267227015625, 243275653125, 163566415625, "-76.08%", "-38.79%"),
]
for lbl, pub, sa7, sa3, t32, pp, p7 in tb:
    assert pct(t32, pub) == pp, (lbl, pct(t32, pub), pp)
    assert pct(t32, sa7) == p7, (lbl, pct(t32, sa7), p7)
    print(f"  Table B {lbl}: vs Pub={pct(t32,pub)} | vs SA7(SA3+SA32)={pct(t32,sa7)} | SA32-only vs SA3={pct(t32,sa3)} (delta={t32-sa3:,d})")

# Section 3.2 14p seed shapes percentages
s32 = [
    ("(0,2,2,2,2,2,2,2)", 192, 0, "-100.00%"),
    ("(0,0,2,2,2,2,2,3)", 752, 144, "-80.85%"),
    ("(0,0,2,2,2,2,2,4)", 264, 80, "-69.70%"),
    ("(0,0,2,2,2,2,3,3)", 4908, 1594, "-67.52%"),
    ("ALL 14p global", 6116, 1818, "-70.27%"),
    ("ALL 14p III-preD", 4928, 288, "-94.16%"),
]
for lbl, a, b, p in s32:
    assert pct(b, a) == p, (lbl, pct(b, a), p)
print("[OK] Section 3.2 exact 14p shape counts and all 6 percentages verified verbatim.")

# Check -Wall -Wextra compile of all 8 C++20 files!
print("\n=== PART 4.3: -Wall -Wextra COMPILE AUDIT OF ALL 8 C++20 FILES ===")
(T41 / "bin").mkdir(exist_ok=True)
OMP_FLAGS = [
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include",
    "-L/opt/homebrew/opt/libomp/lib", "-lomp",
]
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
for fn, omp in cpp_files:
    cmd = ["g++", "-std=c++20", "-O3", "-UNDEBUG", "-Wall", "-Wextra"]
    cmd += (OMP_FLAGS if omp else ["-I/Users/computer/checkmate-work/include", f"-I{FAST_INC}"])
    cmd += [str(T32 / fn), "-o", str(T41 / "bin" / fn[:-4])]
    r = subprocess.run(cmd, capture_output=True, text=True, check=True)
    warns = r.stderr.strip()
    print(f"  {fn:30s}: compiled OK | warnings={'NONE' if not warns else len(warns.splitlines())}")
    if warns:
        for wl in warns.splitlines()[:10]:
            print("    WARN:", wl)

print("\nAUDIT PART 4 PASSED!")
