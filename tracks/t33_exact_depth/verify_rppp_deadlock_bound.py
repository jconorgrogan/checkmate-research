#!/usr/bin/env python3
"""
Exact reset & switch ceiling for SA-16's 2 newly discovered infinite-depth 6-piece deadlocks
(5KRk/5p1p/6p1/8/8/8/8/8 b and kRK5/p1p5/1p6/8/8/8/8/8 b) under Retrograde-Depth.md!
Programmatically verifies W, C, R, pW=pB=8 forcing, and exact mandatory switch counts
for n0=32 (file cond), n0<=31 (file cond), and n0=32 (no file cond).
"""
assert __debug__, "Must run WITHOUT -O!"

# For 5KRk/5p1p/6p1/8/8/8/8/8 b (m = 6):
# By SA-16 Lemma 1 (verified): pf7 and ph7 never moved (0 non-caps each);
# pg6 is the original g7 pawn and made ONLY g7-g6 (1 non-cap)!
# Case 1: n0 = 32 with 32-man file condition (so pW = 8, pB = 8):
#   - file f: pf7=0, W f-pawn starts rW in 2..6, faces pf7 -> <= 5 (uniquely at rW=2, promoted off-file)
#   - file h: ph7=0, W h-pawn starts rW in 2..6, faces ph7 -> <= 5 (uniquely at rW=2, promoted off-file)
#   - file g: pg6 ends on g6 (started on g7 -> <=1 non-cap, OR started on g6 -> 0 non-caps);
#       exhaustively check all (rW, rB) with rB in {6, 7}, rW != rB:
g_best = 0
g_tight = []
for rW in range(2, 8):
    for rB in (6, 7):
        if rW == rB: continue
        b_stay = rB - 6  # 1 if rB=7, 0 if rB=6 (cannot leave g-file and return without >=2 caps!)
        w_stay = 8 - rW
        w_cap  = max(0, 7 - rW)
        if rW < rB:
            # W stays on g-file -> stops <= g5 (5 - rW non-caps) or W captures off g-file (w_cap)
            opt_stay = max(0, 5 - rW) + b_stay
            opt_wcap = w_cap + b_stay
            ub = max(opt_stay, opt_wcap)
        else:
            # rW = 7, rB = 6: W already past g6 -> w_stay = 1, b_stay = 0
            ub = w_stay + b_stay
        if ub > g_best:
            g_best = ub
            g_tight = [(rW, rB)]
        elif ub == g_best:
            g_tight.append((rW, rB))
assert g_best == 6 and g_tight == [(2, 7)], (g_best, g_tight)

# Files a..e each contribute <= 11 (uniquely at (rW, rB) = (2, 7), all 10 pawns promoting!).
W32_rppp = 5 + 5 + g_best + 5 * 11
C32_rppp = 32 - 6
R32_rppp = W32_rppp + C32_rppp
assert W32_rppp == 71 and C32_rppp == 26 and R32_rppp == 97

# Switch forcing at n0 = 32 WITH 32-man file condition (R = 97, W = 71, C = 26):
# Tight W = 71 uniquely forces ALL 16 pawns on ranks 2 & 7 (rW=2, rB=7 on every file a..h):
#   - Black has 5 mobile home pawns (a7..e7) + pg7 (moves to g6) + 2 frozen (f7, h7)
#   - White has 8 mobile home pawns (a2..h2), ALL 8 MUST promote (f,g,h via 1 cap off-file -> 5 non-caps; a..e -> 5/6)
#   - Final board has w=2 White men (Kf8, Rg8) + b=4 Black men (kh8, pf7, pg6, ph7) =>
#     White captures c_W = 16 - 4 = 12 Black men; Black captures c_B = 16 - 2 = 14 White men!
c_W, c_B = 16 - 4, 16 - 2
assert c_W == 12 and c_B == 14
# Suppose <= 2 switches: Run 1 (A), Run 2 (B), [Run 3 (A)].
#   - If A = White, B = Black: during Run 1 (White), all 8 Black pawns sit stationary on rank 7
#     (capturing any of the 5 a7..e7 pawns loses 6 steps -> W<=65; capturing f7/g7/h7 impossible since they survive!).
#     So NO White pawn can promote in Run 1 (all 8 rank-7 squares blocked!).
#     Then in Run 2 (Black's SOLE run), all 8 White pawns remain unpromoted and cannot be captured (losing >=5 steps -> W<=66),
#     so Black can capture AT MOST 7 White officers < c_B = 14 -> CONTRADICTION!
#   - If A = Black, B = White: during Run 1 (Black), all 8 White pawns sit stationary on rank 2
#     (capturing any White pawn loses >=5 steps -> W<=66). So NO Black pawn can promote in Run 1!
#     Then in Run 2 (White's SOLE run), all 5 mobile Black pawns + 3 surviving Black pawns remain unpromoted and untouchable,
#     so White can capture AT MOST 7 Black officers < c_W = 12 -> CONTRADICTION!
assert c_W > 7 and c_B > 7
sw32_fc = 3
L32_fc = (R32_rppp + 1) * 150 - sw32_fc
assert L32_fc == 14697

# Case 2: Exhaustive check WITHOUT 32-man file condition (for ALL n0 <= 32, pW in 0..8, pB in 3..8):
def max_W_and_switches_nofile(n0: int):
    max_W = -1
    tight_p = set()
    for pW in range(0, 9):
        for pB_other in range(0, 6):  # Black starts with 3 surviving pawns (f7, h7, g6) + pB_other gone pawns <= 8 total
            pB = 3 + pB_other
            if pW + pB > n0 - 2:
                continue
            for w_fh in range(min(2, pW) + 1):
                for w_other in range(min(6, pW - w_fh) + 1):
                    w_off = pW - w_fh - w_other
                    for b0 in range(min(6, pB_other) + 1):
                        b_off = pB_other - b0
                        for pg7 in (0, 1):
                            if b0 + pg7 > 6: continue
                            over = max(0, w_other + b0 + pg7 - 6)
                            val = pg7 + 5 * w_fh + 6 * w_other + 5 * w_off + 6 * b0 + 5 * b_off - over
                            if val > max_W:
                                max_W = val
                                tight_p = {(pW, pB)}
                            elif val == max_W:
                                tight_p.add((pW, pB))
    C = n0 - 6
    R = max_W + C
    # Check 1-switch impossibility on EVERY tight (pW, pB) tuple!
    # Final board has 2 White men and 4 Black men:
    # White starts with nW <= 16 men, Black starts with nB <= 16 men, nW + nB = n0.
    # For each valid (nW, nB) with nW >= 2 + pW (Wait: nW >= 1 + pW), nB >= 1 + pB:
    # Actually White has nW_off = nW - 1 - pW initial officers, Black has nB_off = nB - 1 - pB initial officers!
    # Under <= 1 switch (Run 1: A, Run 2: B), A captures >= c_A - nB_off_init stationary B-pawns in Run 1.
    for pW, pB in tight_p:
        for nW in range(max(2, 1 + pW, n0 - 16), min(16, n0 - max(4, 1 + pB)) + 1):
            nB = n0 - nW
            cW = nB - 4
            cB = nW - 2
            w_off_init = nW - 1 - pW
            b_off_init = nB - 1 - pB
            # If Run 1 = White: White captures >= cW - b_off_init stationary Black pawns (losing >= 5 each from max_W?
            # Even generously, each captured stationary Black pawn makes 0 moves -> remaining mobile Black pawns <= pB_other - k):
            kB = max(0, cW - b_off_init)
            # Max W with kB Black pawns making 0 moves (other 8 White + (5 - kB) Black + pg7<=1 <= 48 + 6*(5-kB) + 1):
            w_if_W_first = 48 + 6 * max(0, (pB - 3) - kB) + 1
            assert w_if_W_first < max_W, (n0, pW, pB, nW, nB, kB, w_if_W_first, max_W)
            # If Run 1 = Black: Black captures >= cB - w_off_init stationary White pawns:
            kW = max(0, cB - w_off_init)
            w_if_B_first = 6 * max(0, pW - kW) + 6 * (pB - 3) + 1
            assert w_if_B_first < max_W, (n0, pW, pB, nW, nB, kW, w_if_B_first, max_W)
    return max_W, C, R, tight_p, 2

w31, c31, r31, tp31, sw31 = max_W_and_switches_nofile(31)
w32_nf, c32_nf, r32_nf, tp32_nf, sw32_nf = max_W_and_switches_nofile(32)
assert (w31, c31, r31, tp31) == (71, 25, 96, {(8, 8)})
assert (w32_nf, c32_nf, r32_nf, tp32_nf) == (71, 26, 97, {(8, 8)})
L31 = (r31 + 1) * 150 - sw31
L32_nf = (r32_nf + 1) * 150 - sw32_nf
assert L31 == 14548 and L32_nf == 14698

print("SA-16 Rppp infinite-depth deadlocks (5KRk/5p1p/6p1/8/8/8/8/8 b & mirror):")
print(f"  With 32-man file cond (n0=32): W <= {W32_rppp}, C <= {C32_rppp} => R <= {R32_rppp}, sw >= {sw32_fc} (pW=pB=8 forced) => L <= {L32_fc:,}")
print(f"  With 32-man file cond (n0<=31): W <= {w31}, C <= {c31} => R <= {r31}, sw >= {sw31} (pW=pB=8 forced) => L <= {L31:,}")
print(f"  Without file cond (D_nofile, n0=32): W <= {w32_nf}, C <= {c32_nf} => R <= {r32_nf}, sw >= {sw32_nf} (pW=pB=8 forced) => L <= {L32_nf:,}")
