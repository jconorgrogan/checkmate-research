#!/usr/bin/env python3
"""Compute exact TDD pawn-layout ceilings (0..16 pawns) after SA-30 Branch-I universal closure!
Reuses the read-only compiled `/Users/computer/checkmate-work/tracks/t07_30p_14to16/exact_pawn_bounds`
binary AND independently verifies every saved `.tdd` via pure-Python base-2^80 polynomial recount!
"""
assert __debug__, "Must run without -O!"
import subprocess
from pathlib import Path
import chess as c

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
OUT = Path('/Users/computer/checkmate-work/tracks/t30_branchI_close')

def word48(b: c.Board) -> str:
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def gen_ipred_oxo_only() -> set:
    """Exact remaining Branch I words after SA-30: ONLY I-preD O×O (16-pawn intact + 64 opening-step masks)!
    (I-preD O×P closed by SA-7; I-preD P×O == I-preD P×N closed 100% by SA-30; I-postD closed 100% by SA-7 + SA-30!)
    """
    words = set()
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]
    for mask in range(64):
        b = c.Board()
        for ksq in (1, 6, 57, 62):
            b.remove_piece_at(ksq)
        for j, (fr, to) in enumerate(steps):
            if (mask >> j) & 1:
                b.set_piece_at(to, b.remove_piece_at(fr))
        words.add(word48(b))
        words.add(word48(b.mirror()))
    return words

def recount_tdd(path: Path):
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

def run_tdd(name: str, words: set):
    txt_p = OUT / f"{name}.txt"
    tdd_p = OUT / f"{name}.tdd"
    txt_p.write_text('\n'.join(sorted(words)) + '\n')
    res = subprocess.run(
        [str(T07 / 'exact_pawn_bounds'), str(tdd_p)],
        input=txt_p.read_text(),
        text=True, capture_output=True, check=True,
    )
    nodes, total, hist = recount_tdd(tdd_p)
    assert all(hist[p] == 0 for p in range(13)), (name, hist[:13])
    # Cross-check C++ stdout TOTAL against independent Python base-2^80 recount!
    first_line = res.stdout.splitlines()[0]
    cpp_total = int(first_line.split('TOTAL=')[1])
    assert cpp_total == total, (cpp_total, total)
    return nodes, total, hist

def main():
    w_bi_sa30 = gen_ipred_oxo_only()
    w_b23_l2 = set((T07 / 'bdd_branchII_III_L2.txt').read_text().splitlines())
    w_all_sa30 = w_bi_sa30 | w_b23_l2

    # Reference baselines from t07 (read-only!)
    _, tot_bi_l1, h_bi_l1 = recount_tdd(T07 / 'bdd_branchI_L1.tdd')
    _, tot_bi_l2b, h_bi_l2b = recount_tdd(T07 / 'bdd_branchI_L2b.tdd')
    _, tot_b23_l2, h_b23_l2 = recount_tdd(T07 / 'bdd_branchII_III_L2.tdd')
    _, tot_all_l1, h_all_l1 = recount_tdd(T07 / 'bdd_L1_all.tdd')
    _, tot_all_l2b, h_all_l2b = recount_tdd(T07 / 'bdd_L2b_sa7_full.tdd')

    n_bi, tot_bi_sa30, h_bi_sa30 = run_tdd('bdd_branchI_SA30', w_bi_sa30)
    n_all, tot_all_sa30, h_all_sa30 = run_tdd('bdd_all_SA30', w_all_sa30)

    print("=" * 92)
    print("EXACT TDD PAWN-LAYOUT CEILINGS (BEFORE vs AFTER SA-30 — BASE-2^80 INDEPENDENTLY VERIFIED)")
    print("=" * 92)
    rows = [
        ("Branch I (L1 baseline)", tot_bi_l1, h_bi_l1),
        ("Branch I (L2b after SA-7)", tot_bi_l2b, h_bi_l2b),
        ("Branch I (SA-30 — intact only)", tot_bi_sa30, h_bi_sa30),
        ("Branch II+III (L2 after SA-7)", tot_b23_l2, h_b23_l2),
        ("All 30p (L1 baseline)", tot_all_l1, h_all_l1),
        ("All 30p (L2b after SA-7)", tot_all_l2b, h_all_l2b),
        ("All 30p (SA-30 union)", tot_all_sa30, h_all_sa30),
    ]
    for label, tot, h in rows:
        print(f"  {label:32s}: total={tot:15,d} | 13p={h[13]:13,d} | 14p={h[14]:14,d} | 15p={h[15]:15,d} | 16p={h[16]:15,d}")

    print("-" * 92)
    print(f"  Branch I reduction (SA-7 -> SA-30): -{tot_bi_l2b - tot_bi_sa30:,d} "
          f"({100.0*(tot_bi_l2b - tot_bi_sa30)/tot_bi_l2b:.2f}% of Branch I L2b!)")
    print(f"    15p Branch I: {h_bi_l2b[15]:,d} -> {h_bi_sa30[15]:,d} (100% CLOSED!)")
    print(f"    16p Branch I: {h_bi_l2b[16]:,d} -> {h_bi_sa30[16]:,d} (ONLY intact 15^8 = {15**8:,d} layouts left!)")
    print(f"  Global 30p union reduction (SA-7 -> SA-30): -{tot_all_l2b - tot_all_sa30:,d}")
    print(f"    15p Global:   {h_all_l2b[15]:,d} -> {h_all_sa30[15]:,d} (-{h_all_l2b[15]-h_all_sa30[15]:,d})")
    print(f"    16p Global:   {h_all_l2b[16]:,d} -> {h_all_sa30[16]:,d} (-{h_all_l2b[16]-h_all_sa30[16]:,d})")
    assert h_bi_sa30[13] == 0 and h_bi_sa30[14] == 0 and h_bi_sa30[15] == 0
    assert h_bi_sa30[16] == 15**8 == 2562890625
    assert tot_bi_sa30 == 2562890625
    print("ALL ASSERTIONS PASSED (15^8 = 2,562,890,625 intact-only in Branch I)!")

if __name__ == "__main__":
    main()
