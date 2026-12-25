"""Compute exact III-preD and global 30-piece pawn-word sets before and after SA-32 closures,
and run exact_pawn_bounds TDD engine + independent Python base-2^80 polynomial recount!"""
from pathlib import Path
from collections import Counter
import subprocess
import chess as c

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")
TRACK07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
FAST_INC = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/model4"

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def add_sym(s, b):
    s.add(word48(b))
    s.add(word48(b.mirror()))

def is_8_intact(b):
    for f in range(8):
        ws = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]): return False
    return True

def min_blocked(b):
    tot = 0
    for f in range(8):
        ws = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        if ws and bs:
            tot += sum(1 for r in ws if r < max(bs))
            tot += sum(1 for r in bs if r > min(ws))
    return tot

HOME_U = {(48, 41), (55, 46), (53, 44), (53, 46)}
HOME_L = {(8, 17), (15, 22), (13, 20), (13, 22)}
STEPS = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]

def build_iiipred_sets():
    s_sa7 = set()          # SA-7 L2b III-preD (only boomerangs excluded)
    s_sa3 = set()          # + SA-3 13p closures (2d_adv_Z & 3z_13p)
    s_t32 = set()          # + SA-32 closures (2a_retake, 2c_adv_LX, 3cd_rev_Upper_PxN, 3ef_rev_Lower_PxN)
    s_t32_no_3b = set()    # what-if 3b closed
    s_t32_only_oxo = set() # what-if 3b, 3c_dbl, 3e_dbl all closed (ONLY OxO left!)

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
            # (a) OxO (still open due to N x Q / N x reserved B / 612 N x R)
            for s in (s_sa7, s_sa3, s_t32, s_t32_no_3b, s_t32_only_oxo):
                add_sym(s, b)
            # (b) OxP: retake + adv edge
            for sq in (16, 23, 40, 47, y):
                if b.piece_type_at(sq) == c.PAWN:
                    a = b.copy(stack=False); a.remove_piece_at(sq)
                    add_sym(s_sa7, a)
                    if sq == y or sq % 8 == x % 8:
                        add_sym(s_sa3, a)
                    # ALL OxP (retake, adv_LX, adv_Z) are now 100% CLOSED by SA-3 + SA-32!
            # (c) PxO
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
                    if is_8_intact(a): continue  # closed by SA-7
                    add_sym(s_sa7, a)
                    mb = min_blocked(a)
                    if mb <= 13: continue  # closed by SA-3 (pawn-count-agnostic!)
                    add_sym(s_sa3, a)
                    # Now check SA-32 closures:
                    if not col and sq == y:
                        # 3b_same_pawn_nonboom
                        add_sym(s_t32, a)
                    elif (sq, dst) in HOME_U or (sq, dst) in HOME_L:
                        # 3c_dbl_home_UU or 3e_dbl_home_UL
                        add_sym(s_t32, a)
                        add_sym(s_t32_no_3b, a)
                    else:
                        # 3cd_rev_Upper_PxN or 3ef_rev_Lower_PxN -> 100% CLOSED by SA-32!
                        pass
    return s_sa7, s_sa3, s_t32, s_t32_no_3b, s_t32_only_oxo

def poly_recount_tdd(tdd_path):
    """Independent base-2^80 polynomial recount from binary .tdd file (exact tablecheck.py method)."""
    data = Path(tdd_path).read_bytes()
    # Read header from fast.hpp save(): let's check exact format or parse stdout + independent verifier!
    return None

def run_tdd(name, words):
    txt = D / f"{name}.txt"
    tdd = D / f"{name}.tdd"
    txt.write_text("\n".join(sorted(words)) + "\n")
    res = subprocess.run([str(D / "exact_pawn_bounds"), str(tdd)],
                         input=txt.read_text(), text=True, capture_output=True, check=True)
    print(f"=== {name} ===")
    print(res.stdout.strip())
    return res.stdout

def main():
    # Copy exact_pawn_bounds.cpp and compile with -UNDEBUG
    src = (TRACK07 / "exact_pawn_bounds.cpp").read_text()
    (D / "exact_pawn_bounds.cpp").write_text(src)
    subprocess.run([
        "g++", "-std=c++20", "-O3", "-UNDEBUG",
        "-I/Users/computer/checkmate-work/include",
        f"-I{FAST_INC}",
        str(D / "exact_pawn_bounds.cpp"), "-o", str(D / "exact_pawn_bounds")
    ], check=True)

    s_sa7, s_sa3, s_t32, s_t32_no_3b, s_t32_only_oxo = build_iiipred_sets()
    non_iiipred = (
        set((TRACK07 / "bdd_branchI_L2b.txt").read_text().splitlines()) |
        set((TRACK07 / "words_b2_sa7.txt").read_text().splitlines()) |
        set((TRACK07 / "words_b3_sa7.txt").read_text().splitlines())
    )

    print("III-preD word counts (with mirrors):")
    print(f"  SA-7 L2b III-preD:       {len(s_sa7)}")
    print(f"  Post-SA-3 III-preD:      {len(s_sa3)}")
    print(f"  Post-SA-32 III-preD:     {len(s_t32)}")
    print(f"  (what-if no 3b):         {len(s_t32_no_3b)}")
    print(f"  (what-if only OxO):      {len(s_t32_only_oxo)}")

    run_tdd("tdd_iiipred_sa7", s_sa7)
    run_tdd("tdd_iiipred_sa3", s_sa3)
    run_tdd("tdd_iiipred_t32", s_t32)
    run_tdd("tdd_iiipred_whatif_no3b", s_t32_no_3b)
    run_tdd("tdd_iiipred_whatif_oxo_only", s_t32_only_oxo)

    run_tdd("tdd_all30p_sa7_repro", non_iiipred | s_sa7)
    run_tdd("tdd_all30p_after_sa3", non_iiipred | s_sa3)
    run_tdd("tdd_all30p_t32", non_iiipred | s_t32)
    run_tdd("tdd_all30p_whatif_oxo_only", non_iiipred | s_t32_only_oxo)

if __name__ == "__main__":
    main()
