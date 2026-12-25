#!/usr/bin/env python3
"""
Exact arithmetic map of ALL (n0, m, p_final, h_home, w, b) configurations
that can potentially reach L >= 16,349 under Retrograde-Depth.md lines 11-18.
"""
from functools import lru_cache
from itertools import product

@lru_cache(maxsize=None)
def max_W_exact(n0: int, sW_home: int, sW_mov: int, sB_home: int, sB_mov: int, use_file_cond: bool) -> int:
    """
    Exact upper bound on non-capturing pawn moves W across the entire sequence S,
    starting from n0 <= 32 men (pW <= 8 White pawns, pB <= 8 Black pawns, pW+pB <= n0-2),
    ending with:
      - sW_home White pawns on rank 2 (0 moves each!)
      - sW_mov  White pawns on ranks 3..7 (at most 5 non-caps if started on rank 2, at most 4 if started on rank >= 3)
      - sB_home Black pawns on rank 7 (0 moves each!)
      - sB_mov  Black pawns on ranks 2..6 (at most 5 non-caps if started on rank 7, at most 4 if started on rank <= 6)
    """
    if use_file_cond and n0 == 32:
        # At n0 = 32, file condition applies: 1 White pawn and 1 Black pawn on EVERY file a..h!
        # So pW = 8, pB = 8.
        # On each of the 8 files f, there is 1 White pawn (status in {home_surv, mov_surv, gone})
        # and 1 Black pawn (status in {home_surv, mov_surv, gone}), where 'gone' means promoted or captured.
        # Compute max contribution of a single file f for each pair of statuses (stW, stB)!
        # Let's check exact file_max(stW, stB):
        #   - 'home_surv': starts on rank 2 (W) / 7 (B), makes 0 moves!
        #   - 'mov_surv':  ends unpromoted on ranks 3..7 (W) / 2..6 (B):
        #       if starts at rW in 2..7: max non-caps = 7 - rW (if stays on file and doesn't promote),
        #       wait: if it captures onto another file, it STILL cannot promote, so r_end <= 7 => k_nc + k_cap <= 7 - rW => k_nc <= 7 - rW - k_cap!
        #       So for ANY mov_surv White pawn starting at rW: k_nc <= 7 - rW (and <= 6 - rW if k_cap >= 1)!
        #   - 'gone': starts at rW in 2..7: k_nc <= 8 - rW (and <= 7 - rW if k_cap >= 1)!
        #   If rW < rB on file f: they cannot BOTH have k_cap == 0 and cross each other!
        #     - Wait: for (mov_surv, mov_surv) at rW=2, rB=7: if both stay on file f, they can end at rW_end < rB_end,
        #       giving (rW_end - 2) + (7 - rB_end) <= 4! If one leaves by capture (k_cap>=1), that one gets <= 4, other <= 5 => sum <= 9!
        #     - For (gone, mov_surv) at rW=2, rB=7: if W stays (k_nc=6, k_cap=0), B must leave or get captured, wait B SURVIVES so B must capture off file (k_cap>=1 => B<=4), sum <= 10!
        #       If W leaves (k_cap>=1 => W<=5), B stays (B<=5) => sum <= 10!
        #     - For (gone, home_surv) at rW=2, rB=7: B=0, W faces B at b7 so W must leave or stop <= 6 => W<=5!
        #     - For (mov_surv, home_surv) at rW=2, rB=7: B=0, W<=4 (stops <=6 on file, OR captures off file => k_cap>=1 => <= 7-2-1=4)!
        #     - For (home_surv, home_surv): 0 + 0 = 0!
        #     - For (gone, gone): <= 11 (tight at rW=2, rB=7)!
        def file_ub(stW, stB):
            best = 0
            rWs = [2] if stW == 'H' else range(2, 8)
            rBs = [7] if stB == 'H' else range(2, 8)
            for rW in rWs:
                for rB in rBs:
                    if rW == rB:
                        continue
                    w_stay = 0 if stW == 'H' else (7 - rW if stW == 'M' else 8 - rW)
                    w_cap  = 0 if stW == 'H' else max(0, (6 - rW if stW == 'M' else 7 - rW))
                    b_stay = 0 if stB == 'H' else (rB - 2 if stB == 'M' else rB - 1)
                    b_cap  = 0 if stB == 'H' else max(0, (rB - 3 if stB == 'M' else rB - 2))
                    if rW < rB:
                        # Option 1: neither leaves file f -> final ranks satisfy rW_end < rB_end (if both survive)
                        # Wait: if one is 'gone' and captured on file f before crossing, say W captured at r <= rB-1 => W <= rB-1-rW
                        if stW == 'H' and stB == 'H':
                            opt_stay = 0
                        elif stW == 'H':
                            # W fixed at 2, B cannot pass rank 2 -> if B stays, B stops >=3 (rB-3) or is captured >=3
                            opt_stay = max(0, rB - 3)
                        elif stB == 'H':
                            # B fixed at 7, W stays -> stops <= 6 -> 6 - rW
                            opt_stay = max(0, 6 - rW)
                        else:
                            # Both stay without crossing: max (rW_end - rW) + (rB - rB_end) subject to rW_end < rB_end
                            # = (rB - rW - 1)
                            opt_stay = max(0, rB - rW - 1)
                        # Option 2: W captures off file f (w_cap), B stays (b_stay)
                        opt_wcap = (w_cap + b_stay) if stW != 'H' else -1
                        # Option 3: B captures off file f (b_cap), W stays (w_stay)
                        opt_bcap = (w_stay + b_cap) if stB != 'H' else -1
                        ub = max(opt_stay, opt_wcap, opt_bcap)
                    else:
                        # rW > rB: already passed!
                        ub = w_stay + b_stay
                    if ub > best:
                        best = ub
            return best

        # Maximize sum over 8 files with exact counts of H, M, G for W and B via DP
        # Counts: W has sW_home 'H', sW_mov 'M', 8-sW_home-sW_mov 'G'
        #         B has sB_home 'H', sB_mov 'M', 8-sB_home-sB_mov 'G'
        if sW_home + sW_mov > 8 or sB_home + sB_mov > 8:
            return -999
        wG = 8 - sW_home - sW_mov
        bG = 8 - sB_home - sB_mov
        ub_tab = {(a, b): file_ub(a, b) for a in 'HMG' for b in 'HMG'}
        # Greedy/exact small search over pairing matrix (3x3 entries summing to row/col totals)
        best = -999
        for nHH in range(min(sW_home, sB_home) + 1):
            for nHM in range(min(sW_home - nHH, sB_mov) + 1):
                nHG = sW_home - nHH - nHM
                if nHG > bG: continue
                for nMH in range(min(sW_mov, sB_home - nHH) + 1):
                    for nMM in range(min(sW_mov - nMH, sB_mov - nHM) + 1):
                        nMG = sW_mov - nMH - nMM
                        if nHG + nMG > bG: continue
                        nGH = sB_home - nHH - nMH
                        nGM = sB_mov - nHM - nMM
                        nGG = bG - nHG - nMG
                        if nGH < 0 or nGM < 0 or nGG < 0 or nGH + nGM + nGG != wG:
                            continue
                        val = (nHH*ub_tab['H','H'] + nHM*ub_tab['H','M'] + nHG*ub_tab['H','G'] +
                               nMH*ub_tab['M','H'] + nMM*ub_tab['M','M'] + nMG*ub_tab['M','G'] +
                               nGH*ub_tab['G','H'] + nGM*ub_tab['G','M'] + nGG*ub_tab['G','G'])
                        if val > best:
                            best = val
        return best
    else:
        # NO file condition (n0 <= 31 or nofile):
        # White has pW <= 8 pawns, Black has pB <= 8 pawns, pW + pB <= n0 - 2.
        # Surviving home pawns: sW_home on rank 2 (0 moves), sB_home on rank 7 (0 moves).
        # Surviving mobile pawns: sW_mov (split into sWm0 on rank 2 -> <=5, and sWm_off on rank >=3 -> <=4).
        # Gone pawns: gW = pW - sW_home - sW_mov (split into gW0 on rank 2 -> <=6, gW_off on rank >=3 -> <=5).
        # Similarly for Black.
        # Constraint on rank 2: sW_home + sWm0 + gW0 <= 8 (distinct files!).
        # Constraint on rank 7: sB_home + sBm0 + gB0 <= 8 (distinct files!).
        # Pairings on the 8 files between rank-2 White pawns and rank-7 Black pawns:
        #   - If a gW0 meets a gB0 on the same file: loses 1 (6+6 -> 11)
        #   - If a gW0 meets an sB_home: gW0 loses 1 (6+0 -> 5)
        #   - If an sWm0 meets an sB_home: sWm0 loses 1 (5+0 -> 4)
        #   - If a gW0 meets an sBm0: loses 1 (6+5 -> 10)
        #   - If an sWm0 meets an sBm0: loses 1 (5+5 -> 9)
        #   In ALL cases, EVERY file occupied by BOTH a White rank-2 pawn and a Black rank-7 pawn
        #   where at least one is NOT 'H' loses >= 1 from the sum of individual caps (0, 5, 6)!
        #   Wait: if H meets H, individual caps are 0+0 = 0 (loses 0!).
        #   So to maximize, pair H with H as much as possible, and pair remaining rank-2/rank-7 with empty files!
        best = -999
        for pW in range(sW_home + sW_mov, 9):
            for pB in range(sB_home + sB_mov, 9):
                if pW + pB > n0 - 2:
                    continue
                gW = pW - sW_home - sW_mov
                gB = pB - sB_home - sB_mov
                for sWm0 in range(sW_mov + 1):
                    for gW0 in range(gW + 1):
                        r2W = sW_home + sWm0 + gW0
                        if r2W > 8: continue
                        for sBm0 in range(sB_mov + 1):
                            for gB0 in range(gB + 1):
                                r7B = sB_home + sBm0 + gB0
                                if r7B > 8: continue
                                # Base sum without same-file facing penalty:
                                base = (5 * sWm0 + 4 * (sW_mov - sWm0) + 6 * gW0 + 5 * (gW - gW0) +
                                        5 * sBm0 + 4 * (sB_mov - sBm0) + 6 * gB0 + 5 * (gB - gB0))
                                # Minimum number of same-file pairs among the (r2W, r7B) home-rank pawns is max(0, r2W + r7B - 8).
                                # At most min(sW_home, sB_home) of those overlaps can be (H, H) which incur 0 penalty.
                                # Every other overlap incurs >= 1 penalty!
                                overlaps = max(0, r2W + r7B - 8)
                                free_hh = min(sW_home, sB_home)
                                pen = max(0, overlaps - free_hh)
                                val = base - pen
                                if val > best:
                                    best = val
        return best

assert __debug__, "Must run WITHOUT -O!"

# ==============================================================================
# PART 1: Verify exact global bound across ALL (n0, m, p_fin, h_hom) for m in 6..32
#   W <= 88 - p_fin - 5*h_hom + min(h_W, h_B) <= 88 - p_fin - 5*h_hom + (h_hom // 2)
#   R <= 120 - m - p_fin - 5*h_hom + (h_hom // 2)  (n0 = 32)
#   R <= 119 - m - p_fin - 5*h_hom + (h_hom // 2)  (n0 <= 31)
# ==============================================================================
checked_splits = 0
for m in range(6, 33):
    for p_fin in range(0, min(m - 2, 16) + 1):
        for h_hom in range(0, p_fin + 1):
            for sWh in range(h_hom + 1):
                sBh = h_hom - sWh
                if sWh > 8 or sBh > 8:
                    continue
                for sWm in range(p_fin - h_hom + 1):
                    sBm = (p_fin - h_hom) - sWm
                    if sWh + sWm > 8 or sBh + sBm > 8:
                        continue
                    checked_splits += 1
                    w32_fc = max_W_exact(32, sWh, sWm, sBh, sBm, True)
                    w32_nf = max_W_exact(32, sWh, sWm, sBh, sBm, False)
                    w31_nf = max_W_exact(31, sWh, sWm, sBh, sBm, False)
                    tight_ub = 88 - p_fin - 5 * h_hom + min(sWh, sBh)
                    coarse_ub = 88 - p_fin - 5 * h_hom + (h_hom // 2)
                    assert w32_fc <= tight_ub <= coarse_ub, (m, p_fin, h_hom, sWh, sBh, w32_fc, tight_ub)
                    assert w32_nf <= tight_ub <= coarse_ub, (m, p_fin, h_hom, sWh, sBh, w32_nf, tight_ub)
                    assert w31_nf <= tight_ub <= coarse_ub, (m, p_fin, h_hom, sWh, sBh, w31_nf, tight_ub)
                    assert w32_fc + (32 - m) <= 120 - m - p_fin - 5 * h_hom + (h_hom // 2)
                    assert w32_nf + (32 - m) <= 120 - m - p_fin - 5 * h_hom + (h_hom // 2)
                    assert w31_nf + (31 - m) <= 119 - m - p_fin - 5 * h_hom + (h_hom // 2)

# Verify exact sharpness at (m=6, p_fin=2, h_hom=2): opposing home-pawn pair (H,H) attains W=77, R=103!
w_6_2_2 = max_W_exact(32, 1, 0, 1, 0, True)
assert w_6_2_2 == 77 and w_6_2_2 + (32 - 6) == 103
print(f"VERIFIED EXACT GLOBAL BOUND across ALL {checked_splits:,} (m, p_fin, h_hom, split) tuples (m in 6..32, 0 violations):")
print("  W <= 88 - p_fin - 5*h_hom + min(h_W, h_B) <= 88 - p_fin - 5*h_hom + floor(h_hom/2)")
print("  Sharpness check at (m=6, p_fin=2, h_hom=2, h_W=1, h_B=1): W32 = 77, R32 = 103 (<< 108)\n")

print("=== EXACT MAX R = W + C BY (m, p_final, h_home) FOR ALL m in 6..12 (R >= 108 PLUS h_hom=2 CHECK) ===")
print(f"{'m':>2} {'p_fin':>5} {'h_hom':>5} | {'W32':>3} {'C32':>2} {'R32':>3} | {'W31':>3} {'C31':>2} {'R31':>3} | {'maxR':>4} {'L_ub(0sw)':>9}")
print("-" * 70)
for m in range(6, 13):
    for p_fin in range(0, min(m - 2, 16) + 1):
        for h_hom in range(0, p_fin + 1):
            # maximize over splits (sW_home, sW_mov, sB_home, sB_mov)
            best32 = -999
            best31 = -999
            for sWh in range(h_hom + 1):
                sBh = h_hom - sWh
                for sWm in range(p_fin - h_hom + 1):
                    sBm = (p_fin - h_hom) - sWm
                    if sWh + sWm > 8 or sBh + sBm > 8: continue
                    best32 = max(best32, max_W_exact(32, sWh, sWm, sBh, sBm, True))
                    best31 = max(best31, max_W_exact(31, sWh, sWm, sBh, sBm, False))
            R32 = best32 + (32 - m)
            R31 = best31 + (31 - m)
            maxR = max(R32, R31)
            if maxR >= 108 or (m == 6 and p_fin == 2 and h_hom == 2):
                print(f"{m:2d} {p_fin:5d} {h_hom:5d} | {best32:3d} {32-m:2d} {R32:3d} | {best31:3d} {31-m:2d} {R31:3d} | {maxR:4d} {150*(maxR+1):9d}")
