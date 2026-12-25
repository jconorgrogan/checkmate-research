#!/usr/bin/env python3
"""
TEST THE "KING SANCTUARY LEMMA" ACROSS ALL 4,720 CONFIGS:
For EVERY config where Ku is mobile:
  Define S(C) = { k* in K_reach \ {a1,b1,a2,g1,h1,h2,a3,c3,f3,h3} :
                  G_W \ (N_knight(k*) U {k*, a1, h1}) is 100% connected to b1 AND
                  G_W \ (N_knight(k*) U {k*, a1, h1, b1}) is 100% connected to g1 }!
  (Also test relaxed S_relax(C) where at most a back-rank corner {a8,b8,g8,h8} is outside,
   if S(C) is ever empty!)
Compute:
  - Minimum |S(C)| across ALL mobile-Ku configs!
  - Exact maximum King-BFS distance from ANY k in K_reach to S(C)!
  - Exact maximum White-knight distance d(u, b1) + d(u, g1) when Ku sits in S(C)!
"""
from collections import deque
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def main():
    min_S = 999
    empty_S = []
    max_k_dist_to_S = 0
    max_k_dist_info = None
    max_wn_d_in_S = 0
    max_wn_sum_in_S = 0
    max_wn_info = None
    tested = 0

    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    if not mob["ke8"]:
                        continue
                    # Only need unique (z, e_mask, fixed) — skip duplicate l_tag/u_tag with identical fixed!
                    if u_tag != 0 and not mob["castle_u"]:
                        continue
                    tested += 1
                    open_sqs = set(range(64)) - fixed
                    raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
                    gw = open_sqs - raw_trap

                    # Reachable squares for Ku
                    k_reach = set()
                    q = deque([chess.E8]); k_reach.add(chess.E8)
                    while q:
                        u = q.popleft()
                        for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                            if v in open_sqs and v != chess.F2 and v not in k_reach:
                                k_reach.add(v); q.append(v)

                    bad_k = {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2, chess.A3, chess.C3, chess.F3, chess.H3}
                    S = {}  # k* -> (d_b1, d_g1)
                    for k in k_reach:
                        if k in bad_k:
                            continue
                        k_att = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k])) | {k}
                        ok = True
                        ds = []
                        for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
                            if goal not in gw:
                                ds.append(0)
                                continue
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
                        if ok:
                            S[k] = tuple(ds)

                    if len(S) < min_S:
                        min_S = len(S)
                    if not S:
                        empty_S.append((u_tag, l_tag, chess.square_name(z), e_mask))
                        continue

                    # Multi-source King BFS from S to all k in k_reach!
                    kdist = {k: 0 for k in S}
                    q = deque(S.keys())
                    while q:
                        u = q.popleft()
                        for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                            if v in k_reach and v not in kdist:
                                kdist[v] = kdist[u] + 1
                                q.append(v)
                    md = max(kdist.values())
                    if md > max_k_dist_to_S:
                        max_k_dist_to_S = md
                        worst_k = max(kdist, key=kdist.get)
                        max_k_dist_info = (u_tag, l_tag, chess.square_name(z), e_mask, chess.square_name(worst_k), len(S))

                    # Best (minimum) WN max_d among S (or worst across S used as nearest sanctuary!)
                    # Actually check worst over ALL k* in S!
                    for k, (d1, d2) in S.items():
                        if max(d1, d2) > max_wn_d_in_S:
                            max_wn_d_in_S = max(d1, d2)
                        if d1 + d2 > max_wn_sum_in_S:
                            max_wn_sum_in_S = d1 + d2
                            max_wn_info = (u_tag, l_tag, chess.square_name(z), e_mask, chess.square_name(k), d1, d2)

    print(f"Tested {tested} mobile-Ku configs!")
    print(f"Empty sanctuary S(C): {len(empty_S)}  {empty_S[:5]}")
    print(f"Minimum |S(C)| across ALL mobile-Ku configs: {min_S}")
    print(f"EXACT MAX King distance from ANY reachable k to S(C): {max_k_dist_to_S} at {max_k_dist_info}")
    print(f"Worst WN (d_b1, d_g1) across ALL k* in S(C): max_single={max_wn_d_in_S}, max_sum={max_wn_sum_in_S} at {max_wn_info}")


if __name__ == "__main__":
    main()
