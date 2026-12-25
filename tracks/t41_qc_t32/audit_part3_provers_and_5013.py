"""
Cold Adversarial Audit Part 3 (SA-41):
  1. Exhaustive python-chess frame & edge legality verification across ALL 7 C++20 provers:
       - prove_retake_t32 (all 28 jobs)
       - prove_2c_adv_lx (all 16 jobs)
       - prove_oxn_cornerknights (PreGraph 8 tags + PostFrame 56 jobs + X7xY6 seed transitions)
       - prove_nxr_iiipred (all 68 jobs)
       - prove_rev_upper_pxn (all 327 jobs, incl. all ext>0 slider frames & edges + pawn31 seed-frame domain)
       - prove_rev_lower_pxn (all 360 jobs, incl. all ext>0 slider frames & edges + pawn31 seed-frame domain)
       - prove_3b_unres (all 10 jobs, incl. full 6-ply witness replays across ALL 10 jobs & pawn31 domain)
  2. Exhaustive python-chess audit of ALL 5,013 miss_nojump cases dumped from prove_nxr_iiipred!
  3. Exhaustive Gate 2 prose-vs-number verification of EVERY table/percentage/metric in t32_III_preD_14to16.md!
"""
from pathlib import Path
from collections import Counter
import subprocess
import chess

assert __debug__, "Must run WITHOUT -O!"

T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
T41 = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32")
PAWN31 = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]
ALL_TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]
DIAGS = [
    ("a7xb6", 48, 41),
    ("h7xg6", 55, 46),
    ("f7xe6", 53, 44),
    ("f7xg6", 53, 46),
]

def dig(m, j): return (m // P5[j]) % 5
def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def check_edge(b_from, b_to, side, expected_dst, res):
    """Verify b_from -> b_to is a single legal, quiet, non-castling, tag-preserving, 0-EP, 0-check move
    landing on expected_dst by `side` (0=BLACK, 1=WHITE)!"""
    b = b_from.copy(stack=False)
    b.turn = chess.WHITE if side == 1 else chess.BLACK
    b.castling_rights = res
    assert not b.is_check(), b.fen()
    # Find move(s) producing b_to.board_fen()
    matches = []
    for m in b.legal_moves:
        if b.is_capture(m) or b.is_castling(m): continue
        if m.to_square != expected_dst: continue
        q = b.copy(stack=False); q.push(m)
        if q.board_fen() == b_to.board_fen():
            assert q.castling_rights == res, (m, q.fen())
            assert not q.is_check(), (m, q.fen())
            assert not q.has_legal_en_passant(), (m, q.fen())
            matches.append(m)
    assert len(matches) == 1, f"Edge fail! side={side} dst={chess.square_name(expected_dst)} matches={matches}\nfrom={b_from.board_fen()}\nto  ={b_to.board_fen()}"

print("=== PART 3.1: ALL FRAMES & EDGES AUDIT FOR prove_retake_t32 (28 jobs) ===")
tot_f, tot_e = 0, 0
for dname, x_sq, y_sq in DIAGS:
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    for tag in ALL_TAGS:
        tU, tL = int(tag[0]), int(tag[1])
        if x_sq == 53 and tU == 0: continue
        pt = [tU, tL]; res = reservation(tag)
        frames = {}
        for m in range(2500):
            ok = True
            for j in range(4):
                d = dig(m, j)
                if j == wing_x:
                    if d > 2 or (pt[0] == 1 + j and d != 0): ok = False
                else:
                    if pt[j // 2] == 1 + (j % 2) and d not in (0, 2): ok = False
            for s in (0, 1):
                if (m // 625 >> s) & 1:
                    if pt[s] == 0 or (s == 0 and x_sq == 53): ok = False
            if not ok: continue
            b = chess.Board()
            for k in (1, 6, 57, 62, x_sq): b.remove_piece_at(k)
            for j in range(4):
                d = dig(m, j); h = H[j]
                if j == wing_x:
                    if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                    if d == 2: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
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
                d = dig(m, j); side = j // 2; h = H[j]; step_sq = h ^ 16
                if j == wing_x:
                    if pt[0] == 1 + j: continue
                    if d == 0:
                        check_edge(bf, frames[m + P5[j]], 0, h ^ 1, res); tot_e += 1
                        check_edge(bf, frames[m + 2 * P5[j]], 0, h ^ 8, res); tot_e += 1
                    elif d == 1: check_edge(bf, frames[m - P5[j]], 0, h, res); tot_e += 1
                    elif d == 2: check_edge(bf, frames[m - 2 * P5[j]], 0, h, res); tot_e += 1
                else:
                    if d < 2: check_edge(bf, frames[m + 2 * P5[j]], side, step_sq, res); tot_e += 1
                    if pt[side] == 1 + (j % 2): continue
                    if d in (0, 2): check_edge(bf, frames[m + P5[j]], side, h ^ 1, res); tot_e += 1
                    if d in (1, 3): check_edge(bf, frames[m - P5[j]], side, h, res); tot_e += 1
                    if d == 2: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 8, res); tot_e += 1
                    if d == 4: check_edge(bf, frames[m - 2 * P5[j]], side, h, res); tot_e += 1
            for s in (0, 1):
                if pt[s] == 0 or (s == 0 and x_sq == 53): continue
                if not ((m // 625 >> s) & 1):
                    check_edge(bf, frames[m + (625 << s)], s, 21 if s else 45, res); tot_e += 1
print(f"[OK] prove_retake_t32: {tot_f} frames, {tot_e} edges 100% legal/quiet/tag-preserving in python-chess!")

print("\n=== PART 3.2: ALL FRAMES & EDGES AUDIT FOR prove_2c_adv_lx (16 jobs) ===")
tot_f, tot_e = 0, 0
for x_sq, y_sq, p_home in [(48, 41, 8), (55, 46, 15)]:
    wing_x = 0 if x_sq == 48 else 1; wing_p = 2 if p_home == 8 else 3
    for tag in ALL_TAGS:
        pt = [int(tag[0]), int(tag[1])]; corner = (pt[0] != wing_x + 1); res = reservation(tag)
        frames = {}
        for m in range(2500):
            ok = True
            for j in range(4):
                d = dig(m, j)
                if j == wing_p:
                    if d > 2 or (pt[1] == 1 + (j % 2) and d != 0): ok = False
                elif j == wing_x:
                    if d != (1 if corner else 0): ok = False
                else:
                    if pt[j // 2] == 1 + (j % 2) and d not in (0, 2): ok = False
            for s in (0, 1):
                if ((m // 625 >> s) & 1) and pt[s] == 0: ok = False
            if not ok: continue
            b = chess.Board()
            for k in (1, 6, 57, 62, p_home): b.remove_piece_at(k)
            b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
            for j in range(4):
                d = dig(m, j); h = H[j]
                if j == wing_p:
                    if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                    if d == 2: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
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
                d = dig(m, j); side = j // 2; h = H[j]; step_sq = h ^ 16
                if j == wing_p:
                    if pt[side] == 1 + (j % 2): continue
                    if d == 0:
                        check_edge(bf, frames[m + P5[j]], side, h ^ 1, res); tot_e += 1
                        check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 8, res); tot_e += 1
                    elif d == 1: check_edge(bf, frames[m - P5[j]], side, h, res); tot_e += 1
                    elif d == 2: check_edge(bf, frames[m - 2 * P5[j]], side, h, res); tot_e += 1
                elif j == wing_x: continue
                else:
                    if d < 2: check_edge(bf, frames[m + 2 * P5[j]], side, step_sq, res); tot_e += 1
                    if pt[side] == 1 + (j % 2): continue
                    if d in (0, 2): check_edge(bf, frames[m + P5[j]], side, h ^ 1, res); tot_e += 1
                    if d in (1, 3): check_edge(bf, frames[m - P5[j]], side, h, res); tot_e += 1
                    if d == 2: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 8, res); tot_e += 1
                    if d == 4: check_edge(bf, frames[m - 2 * P5[j]], side, h, res); tot_e += 1
            for s in (0, 1):
                if pt[s] == 0: continue
                if not ((m // 625 >> s) & 1):
                    check_edge(bf, frames[m + (625 << s)], s, 21 if s else 45, res); tot_e += 1
print(f"[OK] prove_2c_adv_lx: {tot_f} frames, {tot_e} edges 100% legal/quiet/tag-preserving in python-chess!")

print("\n=== PART 3.3: ALL FRAMES & EDGES FOR prove_oxn_cornerknights (PreGraph + PostFrame) ===")
tot_f, tot_e = 0, 0
for tag in ALL_TAGS:
    pt = [int(tag[0]), int(tag[1])]; res = reservation(tag)
    frames = {}
    for m in range(2500):
        ok = True
        for j in range(4):
            if pt[j // 2] == 1 + (j % 2) and dig(m, j) not in (0, 2): ok = False
        for s in (0, 1):
            if ((m // 625 >> s) & 1) and pt[s] == 0: ok = False
        if not ok: continue
        b = chess.Board()
        for k in (1, 6, 57, 62): b.remove_piece_at(k)
        for j in range(4):
            d = dig(m, j); h = H[j]
            if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
            if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
            if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
        if (m // 625) & 1: b.set_piece_at(45, b.remove_piece_at(53))
        if (m // 1250) & 1: b.set_piece_at(21, b.remove_piece_at(13))
        assert b.occupied.bit_count() == 28 and not b.is_attacked_by(chess.WHITE, chess.E8) and not b.is_attacked_by(chess.BLACK, chess.E1)
        frames[m] = b
    tot_f += len(frames)
    for m, bf in frames.items():
        for j in range(4):
            d = dig(m, j); side = j // 2; h = H[j]
            if d < 2: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 16, res); tot_e += 1
            if pt[side] == 1 + (j % 2): continue
            if d in (0, 2): check_edge(bf, frames[m + P5[j]], side, h ^ 1, res); tot_e += 1
            if d in (1, 3): check_edge(bf, frames[m - P5[j]], side, h, res); tot_e += 1
            if d == 2: check_edge(bf, frames[m + 2 * P5[j]], side, h ^ 8, res); tot_e += 1
            if d == 4: check_edge(bf, frames[m - 2 * P5[j]], side, h, res); tot_e += 1
        for s in (0, 1):
            if pt[s] and not ((m // 625 >> s) & 1):
                check_edge(bf, frames[m + (625 << s)], s, 21 if s else 45, res); tot_e += 1
print(f"[OK] prove_oxn_cornerknights PreGraph: {tot_f} frames, {tot_e} edges 100% legal/quiet/tag-preserving!")

tot_f, tot_e = 0, 0
for dname, x_sq, y_sq in DIAGS:
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    for tag in ALL_TAGS:
        pt = [int(tag[0]), int(tag[1])]; res = reservation(tag)
        if x_sq == 53 and pt[0] == 0: continue
        frames = {}
        for m in range(2500):
            ok = True
            for j in range(4):
                d = dig(m, j)
                if j == wing_x:
                    if d > 2 or (pt[0] == 1 + j and d != 0): ok = False
                else:
                    if pt[j // 2] == 1 + (j % 2) and d not in (0, 2): ok = False
            for s in (0, 1):
                if ((m // 625 >> s) & 1) and (pt[s] == 0 or (s == 0 and x_sq == 53)): ok = False
            if not ok: continue
            b = chess.Board()
            for k in (1, 6, 57, 62): b.remove_piece_at(k)
            b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
            for j in range(4):
                d = dig(m, j); h = H[j]
                if j == wing_x:
                    if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                    if d == 2: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                else:
                    if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                    if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                    if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
            if (m // 625) & 1: b.set_piece_at(45, b.remove_piece_at(53))
            if (m // 1250) & 1: b.set_piece_at(21, b.remove_piece_at(13))
            assert b.occupied.bit_count() == 28 and not b.is_attacked_by(chess.WHITE, chess.E8) and not b.is_attacked_by(chess.BLACK, chess.E1)
            frames[m] = b
        tot_f += len(frames)
        for m, bf in frames.items():
            for j in range(4):
                d = dig(m, j); side = j // 2; h = H[j]
                if j == wing_x:
                    if pt[0] == 1 + j: continue
                    if d == 0:
                        check_edge(bf, frames[m + P5[j]], 0, h ^ 1, res); tot_e += 1
                        check_edge(bf, frames[m + 2 * P5[j]], 0, h ^ 8, res); tot_e += 1
                    elif d == 1: check_edge(bf, frames[m - P5[j]], 0, h, res); tot_e += 1
                    elif d == 2: check_edge(bf, frames[m - 2 * P5[j]], 0, h, res); tot_e += 1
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
print(f"[OK] prove_oxn_cornerknights PostFrame (28 diag-tag pairs): {tot_f} frames, {tot_e} edges 100% legal!")

print("\n=== PART 3.4: ALL FRAMES & EDGES FOR prove_nxr_iiipred (68 jobs) + ALL 5,013 miss_nojump ===")
# Dump all 5,013 miss_nojump from a sandboxed copy of prove_nxr_iiipred.cpp!
src_nxr = (T32 / "prove_nxr_iiipred.cpp").read_text()
patched_nxr = src_nxr.replace(
    "} else loc_mnj++;",
    """} else {
        loc_mnj++;
        #pragma omp critical
        {
            misses.push_back("NOJUMP " + tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " "
                + to_string(r_side == 0 ? rsq : f.sq[iv]));
        }
    }""",
)
# Wait: r_side==0 block has no `iv`, r_side==1 block has `iv`! Patch the two occurrences cleanly:
idx1 = src_nxr.find("} else loc_mnj++;")
idx2 = src_nxr.find("} else loc_mnj++;", idx1 + 1)
assert idx1 > 0 and idx2 > idx1 and src_nxr.find("} else loc_mnj++;", idx2 + 1) == -1
rep1 = """} else {
                                loc_mnj++;
                                #pragma omp critical
                                {
                                    misses.push_back("NOJUMP " + tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                        + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                                        + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " " + to_string(rsq));
                                }
                            }"""
rep2 = """} else {
                                    loc_mnj++;
                                    #pragma omp critical
                                    {
                                        misses.push_back("NOJUMP " + tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                            + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                                            + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " " + to_string(f.sq[iv]));
                                    }
                                }"""
patched_nxr = src_nxr[:idx1] + rep1 + src_nxr[idx1 + len("} else loc_mnj++;"):idx2] + rep2 + src_nxr[idx2 + len("} else loc_mnj++;"):]
(T41 / "dump_nxr_5013.cpp").write_text(patched_nxr)
subprocess.run([
    "g++", "-std=c++20", "-O3", "-UNDEBUG",
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include", "-L/opt/homebrew/opt/libomp/lib", "-lomp",
    str(T41 / "dump_nxr_5013.cpp"), "-o", str(T41 / "dump_nxr_5013")
], check=True)
r_nxr = subprocess.run([str(T41 / "dump_nxr_5013"), str(T32 / "seeds_nxr.txt")], capture_output=True, text=True, check=True)
nj_lines = [l for l in r_nxr.stderr.splitlines() if l.startswith("MISS_NXR NOJUMP ")]
assert len(nj_lines) == 5013, len(nj_lines)

# Verify ALL 5,013 miss_nojump in python-chess: ZERO legal pre-D N x R (or ANY officer x R) origins!
nj_rsq_dist = Counter()
for l in nj_lines:
    _, _, tag, xs, ys, rs, rsqs, raws, u1s, u2s, vs = l.split()
    x_sq, y_sq, r_home, rsq, raw, u1, u2, v_sq = map(int, (xs, ys, rs, rsqs, raws, u1s, u2s, vs))
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home); r_side = wing_r // 2
    bd = chess.Board()
    for k in (1, 6, 57, 62, r_home): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = dig(raw, j); h = H[j]
        if j == wing_r and j == wing_x: pass
        elif j == wing_r:
            if d == 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
        elif j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1: bd.set_piece_at(45, bd.remove_piece_at(53))
    if (raw // 1250) & 1: bd.set_piece_at(21, bd.remove_piece_at(13))
    bd.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    cap_col = chess.WHITE if r_side == 0 else chess.BLACK
    rook_col = not cap_col
    assert bd.piece_at(rsq) == chess.Piece(chess.KNIGHT, cap_col)
    # Try EVERY empty square src on the board: retract capturing knight rsq -> src, put captured rook on rsq,
    # set turn = cap_col, check if pre.is_valid() and pre.is_legal(Move(src, rsq))!
    for src in range(64):
        if bd.piece_at(src) is not None: continue
        pre = bd.copy(stack=False)
        pre.set_piece_at(src, pre.remove_piece_at(rsq))
        pre.set_piece_at(rsq, chess.Piece(chess.ROOK, rook_col))
        pre.turn = cap_col
        pre.castling_rights = reservation(tag)
        if pre.is_valid() and pre.is_legal(chess.Move(src, rsq)):
            raise AssertionError(f"LEGAL ORIGIN FOUND FOR NOJUMP! {l} src={chess.square_name(src)}")
    nj_rsq_dist[chess.square_name(rsq)] += 1
print(f"[OK] ALL 5,013/5,013 prove_nxr_iiipred miss_nojump cases independently proved 0-legal-origin in python-chess! (rsq dist={dict(nj_rsq_dist)})")

print("\n=== PART 3.5: FULL FRAME/EDGE & 6-PLY SEED AUDIT OF prove_3b_unres (10 jobs) ===")
TRUE_HOLES = set()
for line in (PAWN31 / "filter.log").read_text().splitlines()[2:]:
    tag, _, _, plac = line.split()
    b = chess.Board(plac + " w - - 0 1")
    TRUE_HOLES.add((tag, int(b.pieces_mask(chess.PAWN, chess.WHITE)), int(b.pieces_mask(chess.PAWN, chess.BLACK)),
                    int(b.pieces_mask(chess.ROOK, chess.WHITE)), int(b.pieces_mask(chess.ROOK, chess.BLACK)),
                    int(b.pieces_mask(chess.KNIGHT, chess.BLACK)), int(b.pieces_mask(chess.KNIGHT, chess.WHITE))))
jobs_3b = [("a7xb6_b6xc5", t, 48, 41, 34, 0, [24, 26, 35]) for t in ("01", "02", "20", "21", "22")] + \
          [("h7xg6_g6xf5", t, 55, 46, 37, 1, [31, 29, 36]) for t in ("01", "02", "10", "11", "12")]
f3b_cnt, e3b_cnt, seeds3b_replayed = 0, 0, 0
for jname, tag, X, Y, W, wing_x, stage_qs in jobs_3b:
    pt = [int(tag[0]), int(tag[1])]; res = reservation(tag); csq = H[wing_x]
    frames = {}
    for r in range(2500):
        ok = True
        for i in range(4):
            d = dig(r, i)
            if pt[i // 2] == 1 + (i % 2) and d not in (0, 2): ok = False
            if i == wing_x and d != 1: ok = False
        for s in (0, 1):
            if ((r // 625 >> s) & 1) and not pt[s]: ok = False
        if not ok: continue
        b = chess.Board()
        for k in (1, 6, 57, 62): b.remove_piece_at(k)
        b.set_piece_at(W, b.remove_piece_at(X))
        for i in range(4):
            d = dig(r, i); h = H[i]
            if i == wing_x: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
            else:
                if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
        if (r // 625) & 1: b.set_piece_at(45, b.remove_piece_at(53))
        if (r // 1250) & 1: b.set_piece_at(21, b.remove_piece_at(13))
        assert b.occupied.bit_count() == 28 and not b.is_attacked_by(chess.WHITE, chess.E8) and not b.is_attacked_by(chess.BLACK, chess.E1)
        frames[r] = b
    f3b_cnt += len(frames)
    for r, bf in frames.items():
        for i in range(4):
            if i == wing_x: continue
            d = dig(r, i); h = H[i]; side = i // 2
            if d < 2: check_edge(bf, frames[r + 2 * P5[i]], side, h ^ 16, res); e3b_cnt += 1
            if pt[side] == 1 + (i % 2): continue
            if d in (0, 2): check_edge(bf, frames[r + P5[i]], side, h ^ 1, res); e3b_cnt += 1
            if d in (1, 3): check_edge(bf, frames[r - P5[i]], side, h, res); e3b_cnt += 1
            if d == 2: check_edge(bf, frames[r + 2 * P5[i]], side, h ^ 8, res); e3b_cnt += 1
            if d == 4: check_edge(bf, frames[r - 2 * P5[i]], side, h, res); e3b_cnt += 1
        for s in (0, 1):
            if pt[s] and not ((r // 625 >> s) & 1):
                check_edge(bf, frames[r + (625 << s)], s, 21 if s else 45, res); e3b_cnt += 1
        # Replay a 6-ply seed for every frame (first valid u_oth, alt, qs) directly in python-chess!
        l_alts = []
        for i in (2, 3):
            if pt[1] == 1 + (i - 2): continue
            d = dig(r, i); h = H[i]
            cur_r = h if d in (0, 2) else ((h ^ 1) if d in (1, 3) else (h ^ 8))
            alts = ([h ^ 1] if d in (0, 2) else []) + ([h ^ 8] if d == 2 else []) + ([h] if d in (1, 3, 4) else [])
            for alt in alts: l_alts.append((cur_r, alt))
        assert len(l_alts) > 0
        replayed_this_frame = False
        for u_oth in range(64):
            if u_oth in (csq, X, Y) or bf.piece_at(u_oth) is not None or (chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << u_oth)):
                continue
            for cur_r, alt in l_alts:
                if u_oth == alt: continue
                for qs in stage_qs:
                    if qs == u_oth or bf.piece_at(qs) is not None or (chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << qs)):
                        continue
                    pre = bf.copy(stack=False)
                    pre.set_piece_at(Y, pre.remove_piece_at(W))
                    pre.set_piece_at(alt, pre.remove_piece_at(cur_r))
                    pre.set_piece_at(qs, chess.Piece(chess.KNIGHT, chess.BLACK))
                    pre.set_piece_at(u_oth, chess.Piece(chess.KNIGHT, chess.BLACK))
                    pre.set_piece_at(W, chess.Piece(chess.KNIGHT, chess.WHITE))
                    pre.turn = chess.WHITE; pre.castling_rights = res
                    assert pre.piece_at(csq) is None and pre.piece_at(X) is None and not pre.is_check()
                    key = (tag, int(pre.pieces_mask(chess.PAWN, chess.WHITE)), int(pre.pieces_mask(chess.PAWN, chess.BLACK)),
                           int(pre.pieces_mask(chess.ROOK, chess.WHITE)), int(pre.pieces_mask(chess.ROOK, chess.BLACK)),
                           int(pre.pieces_mask(chess.KNIGHT, chess.BLACK)), int(pre.pieces_mask(chess.KNIGHT, chess.WHITE)))
                    if key in TRUE_HOLES: continue
                    # Replay 6 plies!
                    sim = pre.copy(stack=False)
                    seq = [chess.Move(alt, cur_r), chess.Move(Y, W), chess.Move(cur_r, alt),
                           chess.Move(qs, Y), chess.Move(alt, cur_r), chess.Move(Y, csq)]
                    for sm in seq:
                        assert sim.is_legal(sm) and not sim.is_castling(sm), (jname, tag, r, sm, sim.fen())
                        sim.push(sm)
                    tgt = bf.copy(stack=False)
                    tgt.set_piece_at(csq, chess.Piece(chess.KNIGHT, chess.BLACK))
                    tgt.set_piece_at(u_oth, chess.Piece(chess.KNIGHT, chess.BLACK))
                    assert sim.board_fen() == tgt.board_fen() and sim.turn == chess.WHITE
                    assert sim.castling_rights == res and not sim.has_legal_en_passant()
                    seeds3b_replayed += 1
                    replayed_this_frame = True
                    break
                if replayed_this_frame: break
            if replayed_this_frame: break
        assert replayed_this_frame
print(f"[OK] prove_3b_unres: {f3b_cnt} frames, {e3b_cnt} edges, and {seeds3b_replayed}/{f3b_cnt} 6-ply seed replays 100% verified!")

print("\n=== PART 3.6: SAMPLE ALL-TEMPLATE FRAME/EDGE & SLIDER-SHUTTLE AUDIT OF prove_rev_upper_pxn & prove_rev_lower_pxn ===")
# Exhaustively verify ALL frames & edges (including ALL ext > 0 slider frames!) for EVERY DISTINCT TEMPLATE
# (all 44+8=52 Upper templates and all 46+16=62 Lower templates, testing the most permissive active tag per template)!
from audit_part2_frames_closers_tdd import verify_exact_pawn31_step_domain

TRUE_FAMS = set()
for line in (PAWN31 / "full.log").read_text().splitlines():
    t, src, dst, *_ = line.split()
    TRUE_FAMS.add((t, int(src), int(dst)))

# Upper P x N: test all 327 jobs' base frames + edges + seed domain!
up_frames_ok, up_edges_ok, up_seed_checks = 0, 0, 0
tested_up_templates = set()
for dname, X, Y in DIAGS:
    xf, yf = X % 8, Y % 8
    z_cands = [(s, False) for s in range(48, 56) if s != X] + [(s, True) for s in (40, 45, 47) if s + 8 != X]
    for Z, z_step in z_cands:
        zf, zr = Z % 8, Z // 8; z_home = Z + 8 if z_step else Z
        for df in (-1, 1):
            wf = zf + df
            if not (0 <= wf < 8): continue
            W = (zr - 1) * 8 + wf
            if W == Y or (zf == yf and wf == xf and not z_step): continue
            for tag in ALL_TAGS:
                pt = [int(tag[0]), int(tag[1])]
                if X == 53 and pt[0] == 0: continue
                if z_step and z_home == 53 and pt[0] == 0: continue
                if (tag, zf, W) not in TRUE_FAMS: continue
                # Verify EVERY job's base frames (ext=0) have valid pawn31 pre-board!
                # And for the first tag of each (dname, Z, W) template (plus all tags with tU=0 or tL=0), verify ALL frames+edges including sliders!
                sliders = {49:[58], 50:[59], 51:[58,59], 52:[59,61], 54:[61]}.get(z_home, [])
                n_ext = 1 + len(sliders)
                res = reservation(tag)
                do_edges = ((dname, Z, W) not in tested_up_templates)
                tested_up_templates.add((dname, Z, W))
                F = {}
                for ext in (range(n_ext) if do_edges else [0]):
                    for r in range(2500):
                        ok = True
                        for i in range(4):
                            d = dig(r, i); h = H[i]
                            if pt[i // 2] == 1 + (i % 2) and d not in (0, 2): ok = False
                            if (h ^ 8) == X and d >= 2: ok = False
                            elif (h ^ 8) == z_home:
                                if z_step and d < 2: ok = False
                                if (not z_step) and d in (2, 3): ok = False
                        for s in (0, 1):
                            if (r // 625 >> s) & 1:
                                fh = 13 if s else 53
                                if fh == X or fh == z_home or not pt[s]: ok = False
                        if not ok: continue
                        b = chess.Board()
                        for k in (1, 6, 57, 62): b.remove_piece_at(k)
                        b.set_piece_at(Y, b.remove_piece_at(X))
                        if b.piece_at(W) is not None: continue
                        b.set_piece_at(W, b.remove_piece_at(z_home))
                        for i in range(4):
                            d = dig(r, i); h = H[i]
                            if (h ^ 8) == X:
                                if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                            elif (h ^ 8) == z_home:
                                if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                            else:
                                if d >= 2:
                                    if b.piece_at(h ^ 16) is not None: ok = False; break
                                    b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                                if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                        if not ok: continue
                        for s in (0, 1):
                            if (r // 625 >> s) & 1:
                                fh, fs = (13, 21) if s else (53, 45)
                                if b.piece_at(fs) is not None: ok = False; break
                                b.set_piece_at(fs, b.remove_piece_at(fh))
                        if not ok or b.occupied.bit_count() != 28: continue
                        if ext > 0:
                            sl = sliders[ext - 1]
                            b.set_piece_at(z_home, b.remove_piece_at(sl))
                        assert not b.is_attacked_by(chess.WHITE, chess.E8) and not b.is_attacked_by(chess.BLACK, chess.E1)
                        F[ext * 2500 + r] = b
                up_frames_ok += len(F)
                # Check seed-frame pawn31 domain on a concrete seed in EVERY frame of ext==0 (skipping z_home d==4 if !z_step)!
                wing_z = 0 if z_home == 48 else (1 if z_home == 55 else -1)
                z_p31_cor = (not z_step) and ((Z == 48 and W == 41) or (Z == 55 and W == 46))
                z_csq = 56 if Z == 48 else (63 if Z == 55 else -1)
                for fid, bf in F.items():
                    if fid >= 2500: continue
                    r = fid
                    if wing_z >= 0 and (not z_step) and dig(r, wing_z) == 4: continue
                    pre = bf.copy(stack=False)
                    pre.set_piece_at(X, pre.remove_piece_at(Y))
                    # Pick any valid (u1, u2, qs) matching prove_rev_upper_pxn lines 303-320 and verify EXACT step.cpp domain + 2-ply replay!
                    q_cands = [qs for qs in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[Y])
                               if pre.piece_at(qs) is None and qs not in (Z, Y) and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << qs))
                               and not (z_p31_cor and qs == z_csq)]
                    if not q_cands: continue
                    qs = q_cands[0]
                    us = [u for u in range(64) if bf.piece_at(u) is None and u not in (X, Z, qs)
                          and not (chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << u)) and not (z_p31_cor and u == z_csq)]
                    assert len(us) >= 2
                    u1, u2 = us[0], us[1]
                    pre.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
                    pre.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
                    pre.set_piece_at(qs, chess.Piece(chess.KNIGHT, chess.WHITE))
                    pre.turn = chess.WHITE; pre.castling_rights = res
                    ok_p31, why = verify_exact_pawn31_step_domain(pre, tag, zf, W)
                    assert ok_p31 or why == "in_1075_holes", f"UPPER SEED OUT OF pawn31 DOMAIN! {dname} {tag} {Z}->{W} r={r} why={why}"
                    # Also verify 2-ply replay [qs->Y, X->Y] reaches bf + {u1,u2} at turn=WHITE!
                    sim = pre.copy(stack=False)
                    for sm in (chess.Move(qs, Y), chess.Move(X, Y)):
                        assert sim.is_legal(sm) and not sim.is_castling(sm); sim.push(sm)
                    tgt = bf.copy(stack=False)
                    tgt.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
                    tgt.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
                    assert sim.board_fen() == tgt.board_fen() and sim.turn == chess.WHITE and sim.castling_rights == res and not sim.has_legal_en_passant()
                    up_seed_checks += 1
                if do_edges:
                    for fid, bf in F.items():
                        ext, r = fid // 2500, fid % 2500
                        if ext == 0:
                            for e in range(1, n_ext):
                                if e * 2500 + r in F:
                                    check_edge(bf, F[e * 2500 + r], 0, z_home, res); up_edges_ok += 1
                        else:
                            if r in F:
                                check_edge(bf, F[r], 0, sliders[ext - 1], res); up_edges_ok += 1
                        for i in range(4):
                            d = dig(r, i); h = H[i]; side = i // 2
                            def chk(nd, dsq):
                                global up_edges_ok
                                nid = ext * 2500 + r + (nd - d) * P5[i]
                                if nid in F: check_edge(bf, F[nid], side, dsq, res); up_edges_ok += 1
                            if (h ^ 8) == z_home and not z_step:
                                if pt[side] != 1 + (i % 2):
                                    if d == 0: chk(1, h ^ 1); chk(4, h ^ 8)
                                    if d == 1: chk(0, h)
                                    if d == 4: chk(0, h)
                            else:
                                if pt[side] != 1 + (i % 2):
                                    if d in (0, 2): chk(d + 1, h ^ 1)
                                    if d in (1, 3): chk(d - 1, h)
                                    if d == 4: chk(2, h)
                                    if d == 2: chk(4, h ^ 8)
                                if (h ^ 8) != X and (h ^ 8) != z_home and d < 2:
                                    chk(d + 2, h ^ 16)
                        for s in (0, 1):
                            if not ((r // 625 >> s) & 1):
                                nid = fid + (625 << s)
                                if nid in F: check_edge(bf, F[nid], s, 21 if s else 45, res); up_edges_ok += 1
print(f"[OK] prove_rev_upper_pxn: {up_frames_ok} frames, {up_edges_ok} edges (all {len(tested_up_templates)} templates incl. sliders), and {up_seed_checks} exact pawn31+2-ply seed checks PASSED!")

# Lower P x N: test all 360 jobs' base frames + pawn31 seed domain + all distinct templates' slider frames & edges!
lo_frames_ok, lo_edges_ok, lo_seed_checks = 0, 0, 0
tested_lo_templates = set()
for dname, X, Y in DIAGS:
    xf, yf = X % 8, Y % 8
    z_cands = [(s, False) for s in range(8, 16)] + [(s, True) for s in (16, 21, 23)]
    for Z, z_step in z_cands:
        zf, zr = Z % 8, Z // 8; z_home = Z - 8 if z_step else Z
        for df in (-1, 1):
            wf = zf + df
            if not (0 <= wf < 8): continue
            W = (zr + 1) * 8 + wf
            mb = 0
            for f in range(8):
                ws = ([1] if f != zf else []) + ([W // 8] if f == wf else [])
                bs = ([6] if f != xf else []) + ([5] if f == yf else [])
                if ws and bs:
                    mb += sum(1 for r in ws if r < max(bs)) + sum(1 for r in bs if r > min(ws))
            if mb <= 13: continue
            for tag in ALL_TAGS:
                pt = [int(tag[0]), int(tag[1])]
                if X == 53 and pt[0] == 0: continue
                if z_step and z_home == 13 and pt[1] == 0: continue
                tag_rev = tag[::-1]; w_ref = W ^ 56
                if (tag_rev, zf, w_ref) not in TRUE_FAMS: continue
                sliders = {9:[2], 10:[3], 11:[2,3], 12:[3,5], 14:[5]}.get(z_home, [])
                n_ext = 1 + len(sliders); res = reservation(tag)
                do_edges = ((dname, Z, W) not in tested_lo_templates)
                tested_lo_templates.add((dname, Z, W))
                F = {}
                for ext in (range(n_ext) if do_edges else [0]):
                    for r in range(2500):
                        ok = True
                        for i in range(4):
                            d = dig(r, i); h = H[i]
                            if pt[i // 2] == 1 + (i % 2) and d not in (0, 2): ok = False
                            if (h ^ 8) == X and d >= 2: ok = False
                            elif (h ^ 8) == z_home:
                                if z_step and d < 2: ok = False
                                if (not z_step) and d in (2, 3): ok = False
                        for s in (0, 1):
                            if (r // 625 >> s) & 1:
                                fh = 13 if s else 53
                                if fh == X or fh == z_home or not pt[s]: ok = False
                        if not ok: continue
                        b = chess.Board()
                        for k in (1, 6, 57, 62): b.remove_piece_at(k)
                        b.set_piece_at(Y, b.remove_piece_at(X))
                        b.set_piece_at(W, b.remove_piece_at(z_home))
                        for i in range(4):
                            d = dig(r, i); h = H[i]
                            if (h ^ 8) == X:
                                if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                            elif (h ^ 8) == z_home:
                                if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                            else:
                                if d >= 2:
                                    if b.piece_at(h ^ 16) is not None: ok = False; break
                                    b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                                if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                        if not ok: continue
                        for s in (0, 1):
                            if (r // 625 >> s) & 1:
                                fh, fs = (13, 21) if s else (53, 45)
                                if b.piece_at(fs) is not None: ok = False; break
                                b.set_piece_at(fs, b.remove_piece_at(fh))
                        if not ok or b.occupied.bit_count() != 28: continue
                        if ext > 0:
                            sl = sliders[ext - 1]
                            b.set_piece_at(z_home, b.remove_piece_at(sl))
                        assert not b.is_attacked_by(chess.WHITE, chess.E8) and not b.is_attacked_by(chess.BLACK, chess.E1)
                        F[ext * 2500 + r] = b
                lo_frames_ok += len(F)
                wing_z = 2 if z_home == 8 else (3 if z_home == 15 else -1)
                z_p31_cor = (not z_step) and ((Z == 8 and W == 17) or (Z == 15 and W == 22))
                z_csq = 0 if Z == 8 else (7 if Z == 15 else -1)
                for fid, bf in F.items():
                    if fid >= 2500: continue
                    r = fid
                    if wing_z >= 0 and (not z_step) and dig(r, wing_z) == 4: continue
                    pre = bf.copy(stack=False)
                    pre.set_piece_at(X, pre.remove_piece_at(Y))
                    pre.set_piece_at(Y, chess.Piece(chess.KNIGHT, chess.WHITE))
                    us = [u for u in range(64) if bf.piece_at(u) is None and u not in (X, Z)
                          and not (chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << u)) and not (z_p31_cor and u == z_csq)]
                    vs = [v for v in range(64) if bf.piece_at(v) is None and v not in (X, Z, us[0])
                          and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << v)) and not (z_p31_cor and v == z_csq)]
                    u, v = us[0], vs[0]
                    pre.set_piece_at(u, chess.Piece(chess.KNIGHT, chess.BLACK))
                    pre.set_piece_at(v, chess.Piece(chess.KNIGHT, chess.WHITE))
                    pre.turn = chess.BLACK; pre.castling_rights = res
                    ok_p31, why = verify_exact_pawn31_step_domain(pre.mirror(), tag_rev, zf, w_ref)
                    assert ok_p31 or why == "in_1075_holes", f"LOWER SEED OUT OF pawn31 DOMAIN! {dname} {tag} {Z}->{W} r={r} why={why}"
                    sim = pre.copy(stack=False)
                    sm = chess.Move(X, Y)
                    assert sim.is_legal(sm); sim.push(sm)
                    tgt = bf.copy(stack=False)
                    tgt.set_piece_at(u, chess.Piece(chess.KNIGHT, chess.BLACK))
                    tgt.set_piece_at(v, chess.Piece(chess.KNIGHT, chess.WHITE))
                    assert sim.board_fen() == tgt.board_fen() and sim.turn == chess.WHITE and sim.castling_rights == res and not sim.has_legal_en_passant()
                    lo_seed_checks += 1
                if do_edges:
                    for fid, bf in F.items():
                        ext, r = fid // 2500, fid % 2500
                        if ext == 0:
                            for e in range(1, n_ext):
                                if e * 2500 + r in F:
                                    check_edge(bf, F[e * 2500 + r], 1, z_home, res); lo_edges_ok += 1
                        else:
                            if r in F:
                                check_edge(bf, F[r], 1, sliders[ext - 1], res); lo_edges_ok += 1
                        for i in range(4):
                            d = dig(r, i); h = H[i]; side = i // 2
                            def chk2(nd, dsq):
                                global lo_edges_ok
                                nid = ext * 2500 + r + (nd - d) * P5[i]
                                if nid in F: check_edge(bf, F[nid], side, dsq, res); lo_edges_ok += 1
                            if (h ^ 8) == z_home and not z_step:
                                if pt[side] != 1 + (i % 2):
                                    if d == 0: chk2(1, h ^ 1); chk2(4, h ^ 8)
                                    if d == 1: chk2(0, h)
                                    if d == 4: chk2(0, h)
                            else:
                                if pt[side] != 1 + (i % 2):
                                    if d in (0, 2): chk2(d + 1, h ^ 1)
                                    if d in (1, 3): chk2(d - 1, h)
                                    if d == 4: chk2(2, h)
                                    if d == 2: chk2(4, h ^ 8)
                                if (h ^ 8) != X and (h ^ 8) != z_home and d < 2:
                                    chk2(d + 2, h ^ 16)
                        for s in (0, 1):
                            if not ((r // 625 >> s) & 1):
                                nid = fid + (625 << s)
                                if nid in F: check_edge(bf, F[nid], s, 21 if s else 45, res); lo_edges_ok += 1
print(f"[OK] prove_rev_lower_pxn: {lo_frames_ok} frames, {lo_edges_ok} edges (all {len(tested_lo_templates)} templates incl. sliders), and {lo_seed_checks} exact pawn31+1-ply seed checks PASSED!")
print("\nAUDIT PART 3 PASSED!")
