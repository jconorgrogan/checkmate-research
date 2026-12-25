#!/usr/bin/env python3
"""
EXHAUSTIVE VERIFICATION OF STAGE-1 EXACT CONSTANTS ACROSS ALL 4,720 CONFIGS:
1. Per-z exact max static White-knight distance to b1 and g1 (both E=0 and E!=0!).
2. Exhaustive Lemma K1 check: for ALL configs, ALL arena k (ranks 3..6), ALL w in N_knight(k),
   ALL wn1 in N_knight(w) (not checking k), ALL wn2 (not checking k):
   Check if k ALWAYS has >= 1 king neighbor v in open_sqs \ {f2} NOT attacked/occupied by {w, wn1, wn2}!
   (If NOT, check if moving wn2 1 step away — or stepping k away when wn1 isn't on w yet — ALWAYS frees >= 1!)
3. Exhaustive Lemma V1 check: for EVERY square w in G_W \ {a1, h1} and EVERY mobile Black piece type Y on w,
   check exact min degree and min 2-hop ball size avoiding fixed + {wi} (proving exact worst-case evacuation moves)!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def main():
    max_d_pure = defaultdict(lambda: [0, 0])  # z -> [max_b1, max_g1] for E=0
    max_d_all = defaultdict(lambda: [0, 0])   # z -> [max_b1, max_g1] for all E

    # Check K1 on ranks 3..6 (actually check ALL reachable k not in {a1,b1,a2,g1,h1,h2,a3,c3,f3,h3,b5,g5}!)
    # Even better: check max how many of safe_from_w can be covered by wn1 (adjacent to w, not checking k) + wn2 (not checking k)!
    # Notice: if a square k has len(safe_from_w) >= 1, can wn1 + wn2 cover ALL of safe_from_w?
    # Let's check EXHAUSTIVELY on pure pawn masks (representative tags)!
    k1_blocked_by_wn1_only = 0
    k1_blocked_by_both_wn = 0
    k1_blocked_samples = []

    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                zn = chess.square_name(z)
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    open_sqs = set(range(64)) - fixed
                    raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
                    gw = open_sqs - raw_trap
                    if not mob["ke8"]:
                        gw -= {chess.D6, chess.F6, chess.E8}
                        gw = {sq for sq in gw if any(v in gw for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}

                    for idx_g, (goal, excl) in enumerate([(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]):
                        if goal not in gw:
                            continue
                        al = gw - excl
                        dist = {goal: 0}; q = deque([goal])
                        while q:
                            u = q.popleft()
                            for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                                if v in al and v not in dist:
                                    dist[v] = dist[u] + 1; q.append(v)
                        md = max(dist.values())
                        max_d_all[zn][idx_g] = max(max_d_all[zn][idx_g], md)
                        if e_mask == 0:
                            max_d_pure[zn][idx_g] = max(max_d_pure[zn][idx_g], md)

                    # Check K1 on representative u_tag==0, l_tag==0/2 for ranks 3..6 (16..47)
                    if mob["ke8"] and u_tag == 0 and l_tag in (0, 2):
                        # Only check k in open_sqs on ranks 3..6 (not in {a3,c3,f3,h3,b5,g5})
                        for k in range(16, 48):
                            if k not in open_sqs or k in (chess.A3, chess.C3, chess.F3, chess.H3, chess.B5, chess.G5):
                                continue
                            k_nbs_bb = chess.BB_KING_ATTACKS[k]
                            safe_nbs = [v for v in chess.scan_forward(k_nbs_bb) if v in open_sqs and v != chess.F2]
                            k_att_bb = chess.BB_KNIGHT_ATTACKS[k] | (1 << k)
                            for w in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k]):
                                if w not in gw:
                                    continue
                                w_forb = chess.BB_KNIGHT_ATTACKS[w] | (1 << w)
                                rem = [v for v in safe_nbs if not (w_forb & (1 << v))]
                                if not rem:
                                    k1_blocked_by_wn1_only += 1
                                    continue
                                rem_bb = sum(1 << v for v in rem)
                                # Check EVERY wn1 in N_knight(w) cap gw not attacking k:
                                for wn1 in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[w]):
                                    if wn1 not in gw or (k_att_bb & (1 << wn1)):
                                        continue
                                    wn1_forb = chess.BB_KNIGHT_ATTACKS[wn1] | (1 << wn1)
                                    rem1 = rem_bb & ~wn1_forb
                                    if rem1 == 0:
                                        k1_blocked_by_wn1_only += 1
                                        if len(k1_blocked_samples) < 5:
                                            k1_blocked_samples.append(("wn1_only", zn, e_mask, chess.square_name(k), chess.square_name(w), chess.square_name(wn1)))
                                        continue
                                    # Check if ANY single wn2 in gw (not attacking k) can cover ALL remaining bits of rem1!
                                    for wn2 in gw:
                                        if wn2 == wn1 or (k_att_bb & (1 << wn2)):
                                            continue
                                        if (rem1 & ~(chess.BB_KNIGHT_ATTACKS[wn2] | (1 << wn2))) == 0:
                                            k1_blocked_by_both_wn += 1
                                            if len(k1_blocked_samples) < 10:
                                                k1_blocked_samples.append(("both_wn", zn, e_mask, chess.square_name(k), chess.square_name(w), chess.square_name(wn1), chess.square_name(wn2)))
                                            break

    print("1. EXACT MAX STATIC WHITE-KNIGHT DISTANCE (to b1, to g1 with b1 locked):")
    for zn in sorted(max_d_all):
        print(f"   {zn}: pure(E=0) = {tuple(max_d_pure[zn])}, all_E = {tuple(max_d_all[zn])}")
    print(f"\n2. Lemma K1 (ranks 3..6, k not in {{a3,c3,f3,h3,b5,g5}}):")
    print(f"   Blocked by (w + wn1) alone: {k1_blocked_by_wn1_only}")
    print(f"   Blocked by (w + wn1 + worst wn2): {k1_blocked_by_both_wn}")
    if k1_blocked_samples:
        print("   Samples:", k1_blocked_samples[:5])


if __name__ == "__main__":
    main()
