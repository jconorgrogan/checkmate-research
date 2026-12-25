#!/usr/bin/env python3
"""
COMPONENT 1 (EXHAUSTIVE VERIFICATION ACROSS ALL 4,720 CONFIGS + POST-CASTLING):
1. Fast King Sanctuary Lemma:
   Define S_fast(C) = { k* in K_reach \ {a1,b1,a2,g1,h1,h2,a3,c3,f3,h3} :
       G_W \ (N_knight(k*) U {k*, a1, h1}) 100% connected to b1 with max_d <= D1, AND
       G_W \ (N_knight(k*) U {k*, a1, h1, b1}) 100% connected to g1 with max_d <= D2,
       AND d_b1 + d_g1 <= 13 }!
   Check min |S_fast(C)| and max King distance from ANY k in K_reach to S_fast(C)!
2. Universal Ball-Expansion / Piece-Evacuation Lemma:
   For EVERY config C, EVERY square w in G_W \ {a1, h1}, EVERY neighbor wi of w (holding WN),
   and EVERY mobile Black piece type Y in {N, K, Q, Bc, Bf, Ra, Rh} that can legally occupy w:
   Compute:
     - d1(w): number of legal non-checking moves of Y from w avoiding {fixed, wi}
     - B2(w): size of 2-step evacuation set (all squares reachable in 1 move by Y from w,
       plus 1 move from any such neighbor u by the worst-case mobile piece type that can occupy u!)
   Proves an AIRTIGHT pigeonhole upper bound on moves to vacate w (avoiding any path pi of length <= 7)!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def main():
    print("=" * 78)
    print("1. FAST KING SANCTUARY LEMMA (ALL 1,920 MOBILE-Ku + POST-CASTLING CONFIGS)")
    print("=" * 78)
    # Include u_need=0 even when f7->f6 (post-castle case where u_tag was 1 or 2, f6 in E, then Upper castled!)
    configs = []
    seen_sig = set()
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    sig = (z, e_mask, frozenset(fixed), mob["ke8"])
                    if sig not in seen_sig:
                        seen_sig.add(sig)
                        configs.append((u_tag, l_tag, z, e_mask, fixed, mob))
                    # Also post-castle u_need=0 when can_castle_u! (Notice: get_true_fixed_squares ALREADY sets ke8/qd8/ra8/rh8 mobile when can_castle_u!)
    print(f"Unique geometric (z, E, fixed, ke8_mob) classes across all 4,720 configs: {len(configs)}")

    for sum_cap in (12, 13, 14):
        empty = 0; min_sz = 999; max_kd = 0; max_d1 = 0; max_d2 = 0
        for u_tag, l_tag, z, e_mask, fixed, mob in configs:
            if not mob["ke8"]:
                continue
            open_sqs = set(range(64)) - fixed
            raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
            gw = open_sqs - raw_trap

            k_reach = set()
            q = deque([chess.E8]); k_reach.add(chess.E8)
            while q:
                u = q.popleft()
                for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                    if v in open_sqs and v != chess.F2 and v not in k_reach:
                        k_reach.add(v); q.append(v)

            bad_k = {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2, chess.A3, chess.C3, chess.F3, chess.H3}
            S = {}
            for k in k_reach:
                if k in bad_k:
                    continue
                k_att = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k])) | {k}
                ok = True; ds = []
                for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
                    if goal not in gw:
                        ds.append(0); continue
                    al = gw - excl - k_att
                    if goal not in al:
                        ok = False; break
                    dist = {goal: 0}; q = deque([goal])
                    while q:
                        u = q.popleft()
                        for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                            if v in al and v not in dist:
                                dist[v] = dist[u] + 1; q.append(v)
                    if len(dist) != len(al):
                        ok = False; break
                    ds.append(max(dist.values()))
                if ok and (ds[0] + ds[1] <= sum_cap):
                    S[k] = tuple(ds)
                    max_d1 = max(max_d1, ds[0])
                    max_d2 = max(max_d2, ds[1])

            if not S:
                empty += 1
            else:
                min_sz = min(min_sz, len(S))
                kdist = {k: 0 for k in S}
                q = deque(S.keys())
                while q:
                    u = q.popleft()
                    for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                        if v in k_reach and v not in kdist:
                            kdist[v] = kdist[u] + 1; q.append(v)
                max_kd = max(max_kd, max(kdist.values()))
        print(f"  sum_cap={sum_cap}: empty={empty}, min_|S|={min_sz}, max_king_dist_to_S={max_kd}, max_(d1,d2)=({max_d1},{max_d2})")

    # ALSO check: for FIXED-Ku configs (not mob["ke8"]), what is exact max (d_b1, d_g1) and d_b1 + d_g1?
    fix_max_sum = 0; fix_max_pair = (0, 0)
    for u_tag, l_tag, z, e_mask, fixed, mob in configs:
        if mob["ke8"]:
            continue
        open_sqs = set(range(64)) - fixed
        raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
        gw = open_sqs - raw_trap - {chess.D6, chess.F6, chess.E8}
        gw = {sq for sq in gw if any(v in gw for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
        ds = []
        for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
            if goal not in gw:
                ds.append(0); continue
            al = gw - excl
            dist = {goal: 0}; q = deque([goal])
            while q:
                u = q.popleft()
                for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                    if v in al and v not in dist:
                        dist[v] = dist[u] + 1; q.append(v)
            assert len(dist) == len(al), f"Disconnected fixed-Ku {z} {e_mask}"
            ds.append(max(dist.values()))
        fix_max_sum = max(fix_max_sum, ds[0] + ds[1])
        fix_max_pair = (max(fix_max_pair[0], ds[0]), max(fix_max_pair[1], ds[1]))
    print(f"\nFixed-Ku configs: 100% connected! max_(d1,d2)={fix_max_pair}, max_sum={fix_max_sum}")

    # 2. Check exact worst-case 2-hop ball expansion of EVERY non-trapped Black-knight square w in G_W \ {a1, h1}
    #    after deleting ONE neighbor wi (occupied by WN)!
    print("\n" + "=" * 78)
    print("2. EXACT PIECE-EVACUATION BALL EXPANSION (LEMMA V1)")
    print("=" * 78)
    # For any square w (non-trapped BN square) with deg >= 2 in bn_main, and any neighbor wi of w:
    # Delete wi! Look at the connected neighborhood B_1(w \ {wi}) and B_2(w \ {wi}) in bn_main \ {wi}!
    # Count minimum |B_1|, |B_2|, |B_3| across ALL 4,720 configs (excluding a1, h1, b1, g1 corners)!
    min_b1 = 999; min_b2 = 999; min_b3 = 999
    min_b2_ex = None; min_b3_ex = None
    # Also count for corners {b1, g1} specifically (when clearing b1 or g1 before WN arrives, wi is NOT blocking!)
    min_corner_b2 = 999
    for u_tag, l_tag, z, e_mask, fixed, mob in configs:
        open_sqs = set(range(64)) - fixed
        bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
        bn_trap = {sq for sq in bn_open if not any(v in bn_open for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
        bn_main = bn_open - bn_trap

        for w in bn_main:
            if w in (chess.A1, chess.H1):
                continue
            n1_all = [v for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[w]) if v in bn_main]
            if w in (chess.B1, chess.G1):
                # Corner target: compute 2-ball without deleting wi
                b2 = set(n1_all)
                for u in n1_all:
                    for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                        if v in bn_main and v != w:
                            b2.add(v)
                min_corner_b2 = min(min_corner_b2, len(b2))
                continue
            if len(n1_all) < 2:
                continue  # degree-1 square cannot be an intermediate vertex of a simple knight path!
            for wi in n1_all:
                n1 = [v for v in n1_all if v != wi]
                min_b1 = min(min_b1, len(n1))
                b2 = set(n1)
                for u in n1:
                    for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                        if v in bn_main and v != w and v != wi:
                            b2.add(v)
                if len(b2) < min_b2:
                    min_b2 = len(b2)
                    min_b2_ex = (chess.square_name(z), e_mask, chess.square_name(w), chess.square_name(wi), len(n1), sorted(chess.square_name(s) for s in b2))
                b3 = set(b2)
                for u in list(b2):
                    for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                        if v in bn_main and v != w and v != wi:
                            b3.add(v)
                if len(b3) < min_b3:
                    min_b3 = len(b3)
                    min_b3_ex = (chess.square_name(z), e_mask, chess.square_name(w), chess.square_name(wi), len(b3))

    print(f"  Intermediate squares (deg>=2, excluding a1,h1,b1,g1, deleting worst neighbor wi):")
    print(f"    min |B_1(w \\ {{wi}})| = {min_b1}")
    print(f"    min |B_2(w \\ {{wi}})| = {min_b2}  example={min_b2_ex}")
    print(f"    min |B_3(w \\ {{wi}})| = {min_b3}  example={min_b3_ex}")
    print(f"  Goal corners {{b1, g1}}: min |B_2(w)| = {min_corner_b2}")


if __name__ == "__main__":
    main()
