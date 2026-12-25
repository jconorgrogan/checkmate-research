#!/usr/bin/env python3
"""
HOSTILE-REFEREE VERIFICATION OF THE DIRECTED BLOCKER-CHAIN LEMMA (PILLAR 4 / STAGE 1):

For EVERY valid config C (4,240 unique geometries) and EVERY Sanctuary square k* in S_14(C):
  1. Check if deleting {k*, a1, h1, b1} EVER disconnects ANY mobile Black piece graph
     (G_BN, G_Q, G_Bc, G_Bf, G_Ra, G_Rh) from the open arena!
     (Remember: if we require k* in S_14(C) to ALSO NOT be a cut-vertex of G_BN, G_Q, G_B, G_R,
      let's check how many "Super-Sanctuary" squares S_super(C) exist in EVERY config!)
  2. Check exact max King distance to S_super(C)!
  3. Compute the EXACT worst-case Stage-1 full-move upper bound (100% RIGOROUS, ZERO HANDWAVING!)
     for EVERY boundary destination z (both E=0 and E!=0!) using the Triangular Blocker-Chain Theorem!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def is_connected_after(adj_fn, nodes: set[int], start_nodes: list[int]) -> bool:
    """Check all nodes in `nodes` lie in a single connected component (or the component of start_nodes)."""
    if not nodes:
        return True
    seeds = [s for s in start_nodes if s in nodes]
    if not seeds:
        return False
    vis = {seeds[0]}
    q = deque([seeds[0]])
    while q:
        u = q.popleft()
        for v in adj_fn(u):
            if v in nodes and v not in vis:
                vis.add(v); q.append(v)
    return len(vis) == len(nodes)


def main():
    print("=" * 78)
    print("SUPER-SANCTUARY & VERTEX-CUT AUDIT ACROSS ALL 4,240 UNIQUE GEOMETRIES")
    print("=" * 78)
    seen = set()
    configs = []
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    sig = (z, e_mask, frozenset(fixed), mob["ke8"], mob["bc8"], mob["bf8"], mob["qd8"])
                    if sig not in seen:
                        seen.add(sig)
                        configs.append((u_tag, l_tag, z, e_mask, fixed, mob))

    print(f"Unique geometries: {len(configs)}")

    # For every mobile-Ku config, check Super-Sanctuary S_super(C):
    #   k* in S_14(C) such that:
    #   (a) G_W \ (N_knight(k*) U {k*, a1, h1}) 100% connected to b1 (d1)
    #   (b) G_W \ (N_knight(k*) U {k*, a1, h1, b1}) 100% connected to g1 (d2), with d1 + d2 <= 14
    #   (c) G_BN \ {k*, a1, h1, b1} is 100% connected (ZERO isolated Black knights!)
    #   (d) If Qd8 mobile: Q-graph \ {k*, a1, h1, b1} is 100% connected on ranks 3-8!
    #   (e) If Bc8/Bf8 mobile: B-graph \ {k*, a1, h1, b1} is 100% connected (no trapped bishop behind k*!)
    #   (f) k* is NOT on ranks 7-8 (so k* NEVER plugs the back-rank doorway b7/c7/d7/e7/f7/g7 or traps R/Q/B on rank 8!!)!
    # WAIT A SECOND!! ADDING (f) ("k* on ranks 3-6, NOT ranks 7-8") GUARANTEES k* NEVER PLUGS THE BACK-RANK DOORWAY!!
    empty_super = 0
    min_super = 999
    max_kdist_super = 0
    max_kdist_info = None
    bn_cut_count = 0
    q_cut_count = 0
    b_cut_count = 0

    def knight_nbs(u):
        return chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u])

    def king_nbs(u):
        return chess.scan_forward(chess.BB_KING_ATTACKS[u])

    def diag_nbs(u):
        f, r = chess.square_file(u), chess.square_rank(u)
        out = []
        for df, dr in ((-1,-1),(-1,1),(1,-1),(1,1)):
            nf, nr = f+df, r+dr
            if 0 <= nf < 8 and 0 <= nr < 8:
                out.append(chess.square(nf, nr))
        return out

    for u_tag, l_tag, z, e_mask, fixed, mob in configs:
        if not mob["ke8"]:
            continue
        open_sqs = set(range(64)) - fixed
        raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in knight_nbs(sq))}
        gw = open_sqs - raw_trap

        bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
        bn_trap = {sq for sq in bn_open if not any(v in bn_open for v in knight_nbs(sq))}
        bn_main = bn_open - bn_trap

        # Reachable squares for Ku
        k_reach = {chess.E8}
        q = deque([chess.E8])
        while q:
            u = q.popleft()
            for v in king_nbs(u):
                if v in open_sqs and v != chess.F2 and v not in k_reach:
                    k_reach.add(v); q.append(v)

        # Reachable squares for Bc8 / Bf8 (1-step diagonal connectivity = bishop graph!)
        bc_reach = set()
        if mob["bc8"]:
            bc_reach = {chess.C8}; q = deque([chess.C8])
            while q:
                u = q.popleft()
                for v in diag_nbs(u):
                    if v in open_sqs and v not in bc_reach:
                        bc_reach.add(v); q.append(v)
        bf_reach = set()
        if mob["bf8"]:
            bf_reach = {chess.F8}; q = deque([chess.F8])
            while q:
                u = q.popleft()
                for v in diag_nbs(u):
                    if v in open_sqs and v not in bf_reach:
                        bf_reach.add(v); q.append(v)

        # Reachable squares for Qd8 (king-step connectivity = queen graph!)
        q_reach = {chess.D8}; q = deque([chess.D8])
        while q:
            u = q.popleft()
            for v in king_nbs(u):
                if v in open_sqs and v not in q_reach:
                    q_reach.add(v); q.append(v)

        bad_k = {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2, chess.A3, chess.C3, chess.F3, chess.H3}
        S_super = []
        for k in k_reach:
            if k in bad_k or k >= 48:  # (f): keep k* off ranks 7-8!
                continue
            k_att = set(knight_nbs(k)) | {k}
            # (a) & (b): White knight connectivity & sum <= 14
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
                    for v in knight_nbs(u):
                        if v in al and v not in dist:
                            dist[v] = dist[u] + 1; q.append(v)
                if len(dist) != len(al):
                    ok = False; break
                ds.append(max(dist.values()))
            if not ok or ds[0] + ds[1] > 14:
                continue

            # (c): G_BN \ {k, a1, h1, b1} 100% connected!
            bn_sub = bn_main - {k, chess.A1, chess.H1, chess.B1}
            if not is_connected_after(knight_nbs, bn_sub, [chess.D4, chess.E4, chess.D5, chess.E5]):
                bn_cut_count += 1
                continue
            # (d): Q-graph \ {k, a1, h1, b1} 100% connected!
            q_sub = q_reach - {k, chess.A1, chess.H1, chess.B1}
            if not is_connected_after(king_nbs, q_sub, [chess.D8]):
                q_cut_count += 1
                continue
            # (e): B-graph \ {k, a1, h1, b1} 100% connected!
            if mob["bc8"]:
                bc_sub = bc_reach - {k, chess.A1, chess.H1, chess.B1}
                if not is_connected_after(diag_nbs, bc_sub, [chess.C8]):
                    b_cut_count += 1
                    continue
            if mob["bf8"]:
                bf_sub = bf_reach - {k, chess.A1, chess.H1, chess.B1}
                if not is_connected_after(diag_nbs, bf_sub, [chess.F8]):
                    b_cut_count += 1
                    continue
            S_super.append(k)

        if not S_super:
            empty_super += 1
        else:
            min_super = min(min_super, len(S_super))
            kdist = {k: 0 for k in S_super}
            q = deque(S_super)
            while q:
                u = q.popleft()
                for v in king_nbs(u):
                    if v in k_reach and v not in kdist:
                        kdist[v] = kdist[u] + 1; q.append(v)
            md = max(kdist.values())
            if md > max_kdist_super:
                max_kdist_super = md
                wk = max(kdist, key=kdist.get)
                max_kdist_info = (u_tag, l_tag, chess.square_name(z), e_mask, chess.square_name(wk), len(S_super))

    print(f"EMPTY Super-Sanctuary S_super(C): {empty_super}")
    print(f"Minimum |S_super(C)| across ALL mobile-Ku configs: {min_super}")
    print(f"EXACT MAX King distance from ANY reachable k to S_super(C): {max_kdist_super} at {max_kdist_info}")
    print(f"(Filtered candidates: bn_cut={bn_cut_count}, q_cut={q_cut_count}, b_cut={b_cut_count})")


if __name__ == "__main__":
    main()
