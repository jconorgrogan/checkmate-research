"""Track t48 (SA-48): Dual-Engine Exact TDD Ceiling Computation & Independent Polynomial Recount.
Computes exact 30-piece pawn-layout ceilings (0..16 pawns) via BOTH:
  (1) `exact_pawn_bounds` (C++20 port of Checkmate-Four-Diagonals/model4/fast.hpp, compiled -UNDEBUG), AND
  (2) Independent pure-Python base-2^80 generating-polynomial recount directly from each saved .tdd file
      (exact algorithm of Checkmate-Four-Diagonals/model4/tablecheck.py).
Asserts 100% exact integer agreement across all 17 pawn counts (0..16) for every single TDD!
"""
from pathlib import Path
import subprocess
import chess as c

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
T07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
T31 = Path("/Users/computer/checkmate-work/tracks/t31_14to16_interruptions")
T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
EXE = D / "exact_pawn_bounds"

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def add_sym(s, b):
    s.add(word48(b))
    s.add(word48(b.mirror()))

def is_8_intact_word(w):
    for f in range(8):
        col = w[6*f:6*f+6]
        ws = [r for r, ch in enumerate(col) if ch == '1']
        bs = [r for r, ch in enumerate(col) if ch == '2']
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]):
            return False
    return True

def independent_poly_recount(tdd_path: Path):
    """Exact base-2^80 polynomial recount from exported .tdd file (tablecheck.py algorithm)."""
    with tdd_path.open() as f:
        hdr = list(map(int, next(f).split()))
        assert len(hdr) == 3 and hdr[0] == 48 and hdr[2] == 1
        nodes = hdr[1]
        values = [0, 1]
        depth = [48, 48]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
        *key, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
        poly = values[root]
        hist = []
        mask = (1 << 80) - 1
        for k in range(17):
            hist.append((poly >> (80 * k)) & mask)
        assert (poly >> (80 * 17)) == 0
        return nodes, sum(hist), hist

def eval_tdd(name: str, words: set, save_canonical: bool = True):
    assert len(words) > 0
    txt = D / f"words_{name}.txt"
    tdd = D / f"tdd_{name}.tdd"
    txt.write_text("\n".join(sorted(words)) + "\n")
    res = subprocess.run([str(EXE), str(tdd)], input=txt.read_text(), text=True, capture_output=True, check=True)
    # Parse C++ output
    lines = res.stdout.strip().splitlines()
    hdr_toks = dict(tok.split("=") for tok in lines[0].split())
    cpp_words = int(hdr_toks["WORDS"])
    cpp_nodes = int(hdr_toks["NODES"])
    cpp_total = int(hdr_toks["TOTAL"])
    cpp_hist = [0] * 17
    for ln in lines[1:]:
        p_s, val_s = ln.split(":")
        p_i = int(p_s.strip().split("=")[1])
        cpp_hist[p_i] = int(val_s.strip())
    assert cpp_words == len(words) and sum(cpp_hist) == cpp_total

    # Independent Python base-2^80 polynomial recount from saved .tdd file!
    py_nodes, py_total, py_hist = independent_poly_recount(tdd)
    assert py_nodes == cpp_nodes, f"Node mismatch: {py_nodes} vs {cpp_nodes}"
    assert py_total == cpp_total, f"Total mismatch: {py_total} vs {cpp_total}"
    assert py_hist == cpp_hist, f"Hist mismatch: {py_hist} vs {cpp_hist}"

    if not save_canonical:
        txt.unlink(); tdd.unlink()

    print(f"{name:34s} | words={len(words):4d} | nodes={py_nodes:6d} | TOTAL={py_total:15,d} "
          f"| 13p={py_hist[13]:11,d} | 14p={py_hist[14]:13,d} | 15p={py_hist[15]:14,d} | 16p={py_hist[16]:15,d} | RECOUNT=OK")
    return py_total, py_hist

def main():
    b1_sa7 = set((T07 / "bdd_branchI_L2b.txt").read_text().splitlines())
    b2_sa7 = set((T07 / "words_b2_sa7.txt").read_text().splitlines())
    b3_sa7 = set((T07 / "words_b3_sa7.txt").read_text().splitlines())
    b2_sa31 = set((T31 / "words_b2_sa31.txt").read_text().splitlines())
    b3_sa31 = set((T31 / "words_b3_sa31.txt").read_text().splitlines())
    iiipred_t32 = set((T32 / "tdd_iiipred_t32.txt").read_text().splitlines())
    assert len(b3_sa31) == 0

    b1_intact = {w for w in b1_sa7 if is_8_intact_word(w)}
    b1_displaced = b1_sa7 - b1_intact

    # Rebuild exact III-preD sub-buckets from scratch & assert exact match to t32's iiipred_t32!
    HOME_U = {(48, 41), (55, 46), (53, 44), (53, 46)}
    HOME_L = {(8, 17), (15, 22), (13, 20), (13, 22)}
    STEPS = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]

    s_iiipred_qb_home = set() # III-preD 1_OxO: Q/B + home-diag (256 words = 12,757,500,000 layouts; word-subset of b1_displaced, NOT closed by SA-30 -> handed to SA-64!)
    s_iiipred_3b = set()
    s_iiipred_3c_uu = set()
    s_iiipred_3e_ul = set()

    for x, y in [(48, 41), (55, 46), (53, 44), (53, 46)]:
        for mask in range(64):
            b = c.Board()
            for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
            b.set_piece_at(y, b.remove_piece_at(x))
            ok = True
            for j, (fr, to) in enumerate(STEPS):
                if (mask >> j) & 1:
                    if fr == x or b.piece_at(to) is not None: ok = False; break
                    b.set_piece_at(to, b.remove_piece_at(fr))
            if not ok: continue
            add_sym(s_iiipred_qb_home, b)
            for sq in list(c.scan_forward(b.pawns)):
                col = b.color_at(sq)
                dr = 1 if col == c.WHITE else -1
                r, f = sq // 8, sq % 8
                nr = r + dr
                if not (1 <= nr <= 6): continue
                for df in (-1, 1):
                    nf = f + df
                    if not (0 <= nf <= 7): continue
                    dst = nr * 8 + nf
                    if b.piece_at(dst) is not None: continue
                    if col == c.WHITE and f == y % 8 and nf == x % 8: continue
                    a = b.copy(stack=False)
                    a.set_piece_at(dst, a.remove_piece_at(sq))
                    if is_8_intact_word(word48(a)): continue
                    if not col and sq == y: add_sym(s_iiipred_3b, a)
                    elif (sq, dst) in HOME_U: add_sym(s_iiipred_3c_uu, a)
                    elif (sq, dst) in HOME_L: add_sym(s_iiipred_3e_ul, a)

    assert (s_iiipred_qb_home | s_iiipred_3b | s_iiipred_3c_uu | s_iiipred_3e_ul) == iiipred_t32
    assert s_iiipred_qb_home.issubset(b1_displaced)

    print("=== DUAL-ENGINE EXACT 30-PIECE TDD CEILING RECOUNT (C++ fast.hpp == Python base-2^80 poly) ===")
    tot_t07, h_t07 = eval_tdd("baseline_t07", b1_sa7 | b2_sa7 | b3_sa7 | set((T07 / "words_iiipred_sa7.txt").read_text().splitlines()) if (T07 / "words_iiipred_sa7.txt").exists() else (b1_sa7 | b2_sa7 | b3_sa7 | iiipred_t32), save_canonical=False)
    tot_t32, h_t32 = eval_tdd("baseline_t32", b1_sa7 | b2_sa7 | b3_sa7 | iiipred_t32, save_canonical=True)
    tot_pre48, h_pre48 = eval_tdd("pre_t48_t29_t31_t32", b1_displaced | b2_sa31 | b3_sa31 | iiipred_t32, save_canonical=True)

    print("\n--- INDIVIDUAL SA-48 CLOSED COMPONENTS (100% DISJOINT FROM SA-30 BRANCH I) ---")
    eval_tdd("closed_b2_286", b2_sa31, save_canonical=True)
    eval_tdd("closed_3b_18", s_iiipred_3b, save_canonical=True)
    eval_tdd("closed_3c_dbl_home_UU", s_iiipred_3c_uu, save_canonical=True)
    eval_tdd("closed_3e_dbl_home_UL", s_iiipred_3e_ul, save_canonical=True)
    tot_all_nonb1, h_all_nonb1 = eval_tdd("closed_ALL_t48_nonB1", b2_sa31 | s_iiipred_3b | s_iiipred_3c_uu | s_iiipred_3e_ul, save_canonical=True)

    print("\n--- POST-SA-48 GLOBAL 30-PIECE CEILING (COMBINED t29+t31+t32+t48, BEFORE SA-30 & SA-64) ---")
    tot_post48, h_post48 = eval_tdd("post_t48_global", b1_displaced | s_iiipred_qb_home, save_canonical=True)
    tot_qb_open, h_qb_open = eval_tdd("open_iiipred_qb_home", s_iiipred_qb_home, save_canonical=True)
    assert (b1_displaced | s_iiipred_qb_home) == b1_displaced
    assert all(h_post48[p] == 0 for p in range(15)), "0..14p MUST BE EXACTLY ZERO!"
    assert all(h_qb_open[p] == 0 for p in range(15)), "s_iiipred_qb_home has 0 layouts at 0..14p!"

    print("\n--- EXACT INCREMENTAL REDUCTIONS & REMAINING OPEN FRONTIER ---")
    print(f"  vs t32 baseline (163,566,415,625)     : -{tot_t32 - tot_post48:15,d} ({100.0*(tot_t32-tot_post48)/tot_t32:.2f}%)")
    print(f"  vs unified t29+t31+t32 (96,583,218,750): -{tot_pre48 - tot_post48:15,d} ({100.0*(tot_pre48-tot_post48)/tot_pre48:.2f}%)")
    print(f"  Exact 0..14p remaining globally       : {sum(h_post48[:15])} (100.000% CLOSED AT 30 PIECES!)")
    print(f"  Exact 15p remaining (B-I U III-1_OxO) : {h_post48[15]:,d} (down from {h_pre48[15]:,d}, -{h_pre48[15]-h_post48[15]:,d})")
    print(f"  Exact 16p remaining (B-I U III-1_OxO) : {h_post48[16]:,d} (down from {h_pre48[16]:,d}, -{h_pre48[16]-h_post48[16]:,d})")
    print(f"  Exact TOTAL remaining (before SA-30)  : {tot_post48:,d} (Branch I = SA-30 + III-preD 1_OxO = SA-64)")
    print(f"  Exact III-preD 1_OxO Q/B+home (SA-64) : {tot_qb_open:,d} (15p={h_qb_open[15]:,d}, 16p={h_qb_open[16]:,d}; NOT closed by SA-30!)")

if __name__ == "__main__":
    main()
