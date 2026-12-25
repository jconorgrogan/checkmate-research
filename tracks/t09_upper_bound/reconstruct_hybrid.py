#!/usr/bin/env python3
"""
reconstruct_hybrid.py — Exact 7-Prime CRT Reconstruction & 3-Table Greedy-Knapsack Dual Verifier.

Combines up to 3 exact arbitrary-precision tables (all 100%-sound auto_cov + 3-state K-ray pin automaton, ord=3):
  1. q0_1d_pin_p{0..6}.bin  : Exact 72x72 1D Q0 for men = 26, 27, 28 (3 * 5184 uint32_t / prime)
  2. s32_1d_pin_p{0..6}.bin : Exact 32x32 1D Q0 + Q1 (P_pairs) for men = 26, 27, 28 (2 * 3 * 1024 uint32_t / prime)
  3. s8_2d_pin_p{0..6}.bin  : Optional Exact 8x8 2D (mW, mB) Q0 + Q1 (P_pairs) for men = 26, 27, 28
                              (2 * 18 * 64 uint32_t / prime)
Plus Stage 1 exact 4-prime CRT tables (4 x 61-bit primes, product ~2.8e73):
  - super_pin_ord1.out (men = 3..32, K-rays -> L-rays -> def-rays)
  - super_pin_ord3.out (men = 3..32, K-pin -> L-rays -> K-nopin -> def-rays)
  - Supply-Bounds.csv  (prior world records for men = 2..32)

Enforces:
  - 100% exact 7th-prime CRT verification (P29[6]) on EVERY SINGLE integer (0 mismatches allowed!)
  - Exact cross-table identities:
      * For EVERY (cw, cb) in 32x32: sum_{cell72 in (cw,cb)} Q0_1D_72 == N0_1D_32[cw, cb] (EXACT!)
      * If s8_2d_pin loaded:
          - sum_{all valid mW,mB,gw,gb} N0_2D_8 == super_pin_ord3[men] (EXACT!)
          - For EVERY (gw, gb) in 8x8:
              sum_{mW,mB} N0_2D_8(mW, mB, gw, gb) <= sum_{(cw,cb) in (gw,gb)} N0_1D_32(cw, cb)
              sum_{mW,mB} N1_2D_8(mW, mB, gw, gb) <= sum_{(cw,cb) in (gw,gb)} N1_1D_32(cw, cb)
"""
import argparse
import csv
import math
import os
import struct

P29 = [536870909, 536870879, 536870869, 536870849, 536870839, 536870837, 536870819]
PROD6 = math.prod(P29[:6])
assert PROD6 > 2 * 10**52

INV6, M_PREFIX = [], []
cur_m = 1
for i in range(6):
    M_PREFIX.append(cur_m)
    INV6.append(pow(cur_m, -1, P29[i]) if i > 0 else 1)
    cur_m *= P29[i]

def crt6_verify7(residues):
    x = residues[0]
    for i in range(1, 6):
        t = ((residues[i] - x) % P29[i]) * INV6[i] % P29[i]
        x += t * M_PREFIX[i]
    if x % P29[6] != residues[6]:
        raise ValueError(f"CRT 7th-prime mismatch! x%p6={x%P29[6]} vs r6={residues[6]} (residues={residues})")
    if x >= 10**49:
        raise ValueError(f"Reconstructed integer unexpectedly huge: {x}")
    return x

def decode72(idx):
    q = idx & 1; idx >>= 1
    bd = idx & 1; idx >>= 1
    bl = idx & 1; idx >>= 1
    r = idx % 3; idx //= 3
    n = idx
    return (n, r, bl, bd, q)

def deficit72(idx):
    n, r, bl, bd, q = decode72(idx)
    return (2 - n) + (2 - r) + (1 - bl) + (1 - bd) + (1 - q)

def cell72_to_32(idx):
    n, r, bl, bd, q = decode72(idx)
    return (1 if n >= 1 else 0) | ((1 if r >= 1 else 0) << 1) | (bl << 2) | (bd << 3) | (q << 4)

def deficit32(bm):
    n1, r1, bl, bd, q = (bm>>0)&1, (bm>>1)&1, (bm>>2)&1, (bm>>3)&1, (bm>>4)&1
    return (2 if not n1 else 0) + (2 if not r1 else 0) + (1 - bl) + (1 - bd) + (1 - q)

def cell32_to_8(bm):
    return bm >> 2

def deficit8(g):
    return (1 - (g & 1)) + (1 - ((g >> 1) & 1)) + (1 - ((g >> 2) & 1))

def get_targets():
    t = []
    for m in range(24, 27):
        for w in range(max(0, m - 15), min(15, m) + 1):
            t.append((w, m - w))
    assert len(t) == 18
    return t

def load_q0_1d(prefix):
    raw = []
    n_elems = 3 * 5184
    for pi in range(7):
        fn = f"{prefix}_p{pi}.bin"
        with open(fn, "rb") as f:
            data = f.read()
        assert len(data) == n_elems * 4, f"{fn}: got {len(data)}, expected {n_elems*4}"
        raw.append(struct.unpack(f"<{n_elems}I", data))
    out = [[crt6_verify7([raw[pi][oi*5184 + s] for pi in range(7)]) for s in range(5184)] for oi in range(3)]
    print(f"[OK] Verified 7-prime CRT on {n_elems:,} exact integers from {prefix}_p0..6.bin")
    return out

def load_s32_1d(prefix):
    raw0, raw1 = [], []
    n_elems = 3 * 1024
    for pi in range(7):
        fn = f"{prefix}_p{pi}.bin"
        with open(fn, "rb") as f:
            data = f.read()
        assert len(data) == 2 * n_elems * 4, f"{fn}: got {len(data)}, expected {2*n_elems*4}"
        vals = struct.unpack(f"<{2*n_elems}I", data)
        raw0.append(vals[:n_elems])
        raw1.append(vals[n_elems:])
    N0 = [[crt6_verify7([raw0[pi][oi*1024 + s] for pi in range(7)]) for s in range(1024)] for oi in range(3)]
    N1 = [[crt6_verify7([raw1[pi][oi*1024 + s] for pi in range(7)]) for s in range(1024)] for oi in range(3)]
    print(f"[OK] Verified 7-prime CRT on {2*n_elems:,} exact integers from {prefix}_p0..6.bin")
    return N0, N1

def load_s8_2d(prefix):
    raw0, raw1 = [], []
    n_elems = 18 * 64
    for pi in range(7):
        fn = f"{prefix}_p{pi}.bin"
        with open(fn, "rb") as f:
            data = f.read()
        assert len(data) == 2 * n_elems * 4, f"{fn}: got {len(data)}, expected {2*n_elems*4}"
        vals = struct.unpack(f"<{2*n_elems}I", data)
        raw0.append(vals[:n_elems])
        raw1.append(vals[n_elems:])
    N0 = [[crt6_verify7([raw0[pi][ti*64 + s] for pi in range(7)]) for s in range(64)] for ti in range(18)]
    N1 = [[crt6_verify7([raw1[pi][ti*64 + s] for pi in range(7)]) for s in range(64)] for ti in range(18)]
    print(f"[OK] Verified 7-prime CRT on {2*n_elems:,} exact integers from {prefix}_p0..6.bin")
    return N0, N1

def greedy_knapsack_bound(A, M1):
    """Exact integer maximum of sum x_k s.t. 0 <= x_k <= A[k] and sum_{k>=1} k*x_k <= M1."""
    rem = M1
    u = A[0]
    for k in range(1, len(A)):
        if k * A[k] <= rem:
            u += A[k]
            rem -= k * A[k]
        else:
            u += rem // k
            rem = 0
            break
    return u

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--q0-1d", default="/Users/computer/checkmate-work/tracks/t09_upper_bound/q0_1d_pin")
    ap.add_argument("--s32-1d", default="/Users/computer/checkmate-work/tracks/t09_upper_bound/s32_1d_pin")
    ap.add_argument("--s8-2d", default="/Users/computer/checkmate-work/tracks/t09_upper_bound/s8_2d_pin")
    ap.add_argument("--pin1", default="/Users/computer/checkmate-work/tracks/t09_upper_bound/super_pin_ord1.out")
    ap.add_argument("--pin3", default="/Users/computer/checkmate-work/tracks/t09_upper_bound/super_pin_ord3.out")
    ap.add_argument("--supply", default="/Users/computer/checkmate-research/data/Supply-Bounds.csv")
    args = ap.parse_args()

    old_bounds = {}
    with open(args.supply) as f:
        for row in csv.DictReader(f):
            if row["men"] == "ALL":
                old_all = int(row["upper_each"])
            else:
                old_bounds[int(row["men"])] = int(row["upper_each"])

    def load_stage1(fn):
        d = {}
        if fn and os.path.exists(fn):
            with open(fn) as f:
                for line in f:
                    p = line.strip().split()
                    if len(p) == 2:
                        d[int(p[0])] = int(p[1])
        return d

    pin1 = load_stage1(args.pin1)
    pin3 = load_stage1(args.pin3)

    Q0_1D = load_q0_1d(args.q0_1d)
    S32_N0, S32_N1 = load_s32_1d(args.s32_1d)
    has_s8 = all(os.path.exists(f"{args.s8_2d}_p{pi}.bin") for pi in range(7))
    S8_N0, S8_N1 = load_s8_2d(args.s8_2d) if has_s8 else (None, None)

    targets = get_targets()
    d72 = [deficit72(i) for i in range(72)]
    c72 = [cell72_to_32(i) for i in range(72)]
    d32 = [deficit32(i) for i in range(32)]
    d8  = [deficit8(i) for i in range(8)]

    for i in range(72):
        assert d8[cell32_to_8(c72[i])] <= d32[c72[i]] <= d72[i]

    coarse32_to_72 = [[[] for _ in range(32)] for _ in range(32)]
    for iw in range(72):
        for ib in range(72):
            coarse32_to_72[c72[iw]][c72[ib]].append((iw, ib))

    coarse8_to_32 = [[[] for _ in range(8)] for _ in range(8)]
    for cw in range(32):
        for cb in range(32):
            coarse8_to_32[cell32_to_8(cw)][cell32_to_8(cb)].append((cw, cb))

    hybrid_bounds = {}
    print("\n=== CROSS-TABLE EXACT INVARIANTS & HYBRID BOUNDS (men = 26, 27, 28) ===")
    for oi, men in enumerate([26, 27, 28]):
        m = men - 2
        c = 32 - men
        t_indices = [ti for ti, (mw, mb) in enumerate(targets) if mw + mb == m]

        # 1. EXACT cell-by-cell identity: sum_{72 in (cw,cb)} Q0_1D == S32_N0[cw, cb]!
        for cw in range(32):
            for cb in range(32):
                s72 = sum(Q0_1D[oi][iw*72 + ib] for (iw, ib) in coarse32_to_72[cw][cb])
                assert s72 == S32_N0[oi][cw*32 + cb], f"men={men} ({cw},{cb}): s72={s72} != s32={S32_N0[oi][cw*32+cb]}"
        print(f"men={men}: [EXACT MATCH] All 1,024 coarse cells satisfy sum(Q0_1D_72x72) == N0_1D_32x32! (total={sum(S32_N0[oi]):,})")

        if has_s8:
            tot_2d = sum(sum(S8_N0[ti]) for ti in t_indices)
            assert tot_2d == pin3[men], f"men={men}: sum(S8_N0_2D)={tot_2d} != super_pin_ord3={pin3[men]}"
            for gw in range(8):
                for gb in range(8):
                    gslot = gw * 8 + gb
                    s2d_0 = sum(S8_N0[ti][gslot] for ti in t_indices)
                    s2d_1 = sum(S8_N1[ti][gslot] for ti in t_indices)
                    s1d_0 = sum(S32_N0[oi][cw*32 + cb] for (cw, cb) in coarse8_to_32[gw][gb])
                    s1d_1 = sum(S32_N1[oi][cw*32 + cb] for (cw, cb) in coarse8_to_32[gw][gb])
                    assert s2d_0 <= s1d_0 and s2d_1 <= s1d_1, f"men={men} 8x8 ({gw},{gb}): 2D > 1D violation!"
            print(f"men={men}: [EXACT MATCH] sum(S8_2D_N0) == super_pin_ord3 = {tot_2d:,} & ALL 64 8x8 cells satisfy 2D <= 1D!")

        pure_72_1d = 0
        hybrid_1d_only = 0
        hybrid_3table = 0

        for gw in range(8):
            dw8 = d8[gw]
            for gb in range(8):
                db8 = d8[gb]
                if dw8 + db8 > c:
                    continue
                gslot = gw * 8 + gb
                B_cap = [0] * (c + 1)
                sum_u32 = 0
                sum_m1_32 = 0

                for (cw, cb) in coarse8_to_32[gw][gb]:
                    if d32[cw] + d32[cb] > c:
                        continue
                    slot = cw * 32 + cb
                    A = [0] * (c + 1)
                    for (iw, ib) in coarse32_to_72[cw][cb]:
                        ds = d72[iw] + d72[ib]
                        if ds <= c:
                            r72 = max(0, ds - (2 * c - 8))
                            A[r72] += Q0_1D[oi][iw * 72 + ib]
                    pure_72_1d += sum(A)
                    m1_32 = S32_N1[oi][slot]
                    u32 = greedy_knapsack_bound(A, m1_32)
                    sum_u32 += u32
                    sum_m1_32 += m1_32
                    B_cap[0] += A[0]
                    for k in range(1, c + 1):
                        B_cap[k] += min(A[k], m1_32 // k)

                hybrid_1d_only += sum_u32

                if has_s8:
                    # Exact 2D valid (mW <= 15 - d8[gw], mB <= 15 - d8[gb]) counts and P_pairs sums!
                    m0_2d = sum(
                        S8_N0[ti][gslot]
                        for ti in t_indices
                        if targets[ti][0] <= 15 - dw8 and targets[ti][1] <= 15 - db8
                    )
                    m1_2d = sum(
                        S8_N1[ti][gslot]
                        for ti in t_indices
                        if targets[ti][0] <= 15 - dw8 and targets[ti][1] <= 15 - db8
                    )
                    u_2d = min(m0_2d, greedy_knapsack_bound(B_cap, min(m1_2d, sum_m1_32)))
                    hybrid_3table += min(sum_u32, u_2d)
                else:
                    hybrid_3table += sum_u32

        hybrid_bounds[men] = hybrid_3table
        old_v = old_bounds[men]
        print(f"\n  --- men = {men} (c={c}, 2c-8={2*c-8}) ---")
        print(f"    Old World Record       : {old_v:,} ({old_v:.6e})")
        print(f"    Super-Pin ord=3 (2D)   : {pin3[men]:,} ({pin3[men]:.6e})")
        print(f"    Pure 72x72 1D Deficit  : {pure_72_1d:,} ({pure_72_1d:.6e})")
        print(f"    Hybrid 72+32 (1D Q1)   : {hybrid_1d_only:,} ({hybrid_1d_only:.6e})")
        if has_s8:
            print(f"    Hybrid 3-Table (+8x8 2D): {hybrid_3table:,} ({hybrid_3table:.6e})")
        print(f"    vs World Record        : {hybrid_3table/old_v:.6f}x ({(1 - hybrid_3table/old_v)*100:+.2f}%)")

    print("\n=== FULL GLOBAL SCOREBOARD (men = 2..32, per winner) ===")
    new_total = 0
    old_total_check = 0
    for men in range(2, 33):
        old_v = old_bounds[men]
        old_total_check += old_v
        cands = [("Supply-Bounds", old_v)]
        if men in pin1:
            cands.append(("Super-Pin-ord1", pin1[men]))
        if men in pin3:
            cands.append(("Super-Pin-ord3", pin3[men]))
        if men in hybrid_bounds:
            cands.append(("Hybrid-3Table-Pin" if has_s8 else "Hybrid-Pin-72+32", hybrid_bounds[men]))
        best_src, best_v = min(cands, key=lambda x: x[1])
        new_total += best_v
        tag = "NEW!" if best_v < old_v else "keep"
        ratio = (best_v / old_v) if old_v > 0 else 1.0
        print(f"  men={men:2d}: old={old_v:46,d} | new={best_v:46,d} | {ratio:7.4f}x | {tag:4s} ({best_src})")

    assert old_total_check == old_all
    print("\n" + "=" * 95)
    print(f"OLD GLOBAL PER WINNER : {old_all:,} ({old_all:.6e})")
    print(f"NEW GLOBAL PER WINNER : {new_total:,} ({new_total:.6e})")
    print(f"REDUCTION             : {old_all - new_total:,} ({(1 - new_total/old_all)*100:.4f}% cut, {old_all/new_total:.4f}x tighter!)")
    print(f"OLD GLOBAL COMBINED   : {2*old_all:,} ({2*old_all:.6e})")
    print(f"NEW GLOBAL COMBINED   : {2*new_total:,} ({2*new_total:.6e})")
    print("=" * 95)

if __name__ == "__main__":
    main()
