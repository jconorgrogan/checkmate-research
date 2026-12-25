#!/usr/bin/env python3
"""
reconstruct_bounds.py — Exact 7-prime CRT reconstruction, cryptographic verification,
nonnegativity audit, and world-record checkmate upper bound assembly.
"""
import sys, struct, csv
from collections import Counter

P29 = [536870909, 536870879, 536870869, 536870849, 536870839, 536870837, 536870819]

TARGETS = []
for m in range(23, 29):
    for w in range(max(0, m - 15), min(15, m) + 1):
        TARGETS.append((w, m - w))
assert len(TARGETS) == 33

# Map slot 0..71 -> deficit D = 7 - (min(n,2) + min(r,2) + min(bl,1) + min(bd,1) + min(q,1))
DEFICIT72 = []
for n in range(3):
    for r in range(3):
        for bl in range(2):
            for bd in range(2):
                for q in range(2):
                    DEFICIT72.append(7 - (n + r + bl + bd + q))
assert len(DEFICIT72) == 72

# Precompute Garner CRT constants for 6 primes P29[0..5]
M6 = 1
for p in P29[:6]: M6 *= p
COEFFS = []
for i in range(6):
    Mi = M6 // P29[i]
    inv = pow(Mi % P29[i], -1, P29[i])
    COEFFS.append(Mi * inv)

def crt6_verify7(r):
    # r is list/tuple of 7 residues mod P29[0..6]
    val = (r[0]*COEFFS[0] + r[1]*COEFFS[1] + r[2]*COEFFS[2] +
           r[3]*COEFFS[3] + r[4]*COEFFS[4] + r[5]*COEFFS[5]) % M6
    assert val % P29[6] == r[6], f"7th-prime CRT verification FAILED! val%p6={val%P29[6]} != {r[6]} (r={r})"
    assert val < 10**50, f"Value suspiciously large (possible negative/wraparound!): {val}"
    return val

def main():
    pref = sys.argv[1]
    n_elems = len(TARGETS) * 5184
    raw0 = []
    raw1 = []
    for pi in range(7):
        fn = f"{pref}_p{pi}.bin"
        data = open(fn, "rb").read()
        assert len(data) == 2 * n_elems * 4, f"Bad file size {fn}: {len(data)}"
        arr = struct.unpack(f"<{2*n_elems}I", data)
        raw0.append(arr[:n_elems])
        raw1.append(arr[n_elems:])
    print(f"Loaded all 7 prime tables from {pref}_p[0..6].bin ({n_elems} elements each).")

    # Reconstruct & verify ALL 33 * 5184 * 2 = 342,144 exact integers!
    sum_all_N0 = Counter()
    bound_no_S = Counter()     # Only per-color + min(a,b) (no N1)
    bound_N1_agg = Counter()   # Aggregated by (mW, mB, dW, dB) with N1
    bound_N1_fine = Counter()  # Per-(iw, ib) state with N1

    # Also track per-men breakdown by (dW, dB)
    by_men_d = {men: Counter() for men in range(25, 31)}

    checked = 0
    for ti, (mw, mb) in enumerate(TARGETS):
        men = mw + mb + 2
        c = 32 - men
        base = ti * 5184
        agg0 = Counter()
        agg1 = Counter()
        for iw in range(72):
            dw = DEFICIT72[iw]
            for ib in range(72):
                db = DEFICIT72[ib]
                idx = base + iw * 72 + ib
                v0 = crt6_verify7([raw0[p][idx] for p in range(7)])
                v1 = crt6_verify7([raw1[p][idx] for p in range(7)])
                checked += 2
                sum_all_N0[men] += v0
                if dw > 15 - mw or db > 15 - mb:
                    continue
                req = max(0, dw + db - (2 * c - 8))
                if req > 8:
                    continue
                agg0[(dw, db)] += v0
                agg1[(dw, db)] += v1
                if req == 0:
                    bound_N1_fine[men] += v0
                else:
                    bound_N1_fine[men] += min(v0, v1 // req)
                bound_no_S[men] += v0
        for (dw, db), a0 in agg0.items():
            req = max(0, dw + db - (2 * c - 8))
            a1 = agg1[(dw, db)]
            bval = a0 if req == 0 else min(a0, a1 // req)
            bound_N1_agg[men] += bval
            by_men_d[men][(dw, db)] += bval

    print(f"CRYPTOGRAPHIC 7-PRIME CRT VERIFICATION PASSED ON ALL {checked:,} EXACT INTEGERS (0 ERRORS, 0 NEGATIVES)!\n")

    # Load Supply-Bounds.csv and super_stage1.out
    rec = {}
    for row in csv.DictReader(open('/Users/computer/checkmate-research/data/Supply-Bounds.csv')):
        if row['men'] != 'ALL':
            rec[int(row['men'])] = int(row['upper_each'])
    st1 = {}
    for line in open('/Users/computer/checkmate-work/tracks/t09_upper_bound/super_stage1.out'):
        m, v = map(int, line.split()); st1[m] = v

    print("=== STAGE 2 EXACT RESULTS (25..30 men) ===")
    for men in range(25, 31):
        assert sum_all_N0[men] <= st1[men], f"Sanity fail: sum_all_N0[{men}] > st1[{men}]!"
        print(f"men={men:2d}:")
        print(f"  Old World Record : {rec[men]:46d}")
        print(f"  Stage 1 (no def) : {st1[men]:46d} (sum_all_N0={sum_all_N0[men]})")
        print(f"  Stage 2 (agg)    : {bound_N1_agg[men]:46d} ({rec[men]/bound_N1_agg[men]:.3f}x vs record!)")
        print(f"  Stage 2 (fine)   : {bound_N1_fine[men]:46d} ({rec[men]/bound_N1_fine[men]:.3f}x vs record!)")

    # Assemble FULL global scoreboard across all 2..32 men!
    old_tot = sum(rec.values())
    new_tot = 0
    print("\n=== FULL NEW WORLD-RECORD TABLE (2..32 men, per winner) ===")
    print(f"{'men':>3s} | {'Old Record':>46s} | {'New Record':>46s} | {'Factor':>7s} | {'Source'}")
    print("-" * 125)
    for men in range(2, 33):
        old_v = rec[men]
        cands = [(old_v, "Prior")]
        if men in st1: cands.append((st1[men], "Super-Split S1"))
        if men in bound_N1_fine: cands.append((bound_N1_fine[men], "Super-Split S2 (72x72+N1)"))
        new_v, src = min(cands, key=lambda x: x[0])
        new_tot += new_v
        print(f"{men:3d} | {old_v:46d} | {new_v:46d} | {old_v/new_v if new_v else 1.0:6.2f}x | {src}")
    print("-" * 125)
    print(f"ALL | {old_tot:46d} | {new_tot:46d} | {old_tot/new_tot:6.3f}x | REDUCTION = {100*(1 - new_tot/old_tot):.4f}%!")
    print(f"\nPer-winner OLD: {old_tot:,}")
    print(f"Per-winner NEW: {new_tot:,}")
    print(f"Combined   OLD: {2*old_tot:,}")
    print(f"Combined   NEW: {2*new_tot:,}")

if __name__ == '__main__':
    main()
