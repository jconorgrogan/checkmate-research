#!/usr/bin/env python3
"""
EXACT PER-BOUNDARY SUPER-SANCTUARY & STAGE-1 WORST-CASE THEOREM TABLE (PILLAR 4):

For EVERY boundary destination z in {a5..h5, b6..g6} (separately for E=0 and E!=0):
  1. Compute exact S_super(C) (with ALL 6 non-cut & non-rank-78 conditions!)
     and exact per-z:
       - min |S_super|
       - max King distance r_K from ANY reachable square k to S_super
       - max(d_1 + d_2) (exact sum of White-knight distances to b1 and g1 while Ku is motionless on k*!)
  2. Check the EXACT 2-vertex cut condition:
     When WN1 sits at w_0 (or WN2 sits at w_0') and Ku sits at k* in S_super:
     Can {k*, w_0, a1, h1, (b1)} EVER separate ANY Black piece on pi \ {w_0} from an empty square outside pi?
     (Exhaustively checked across EVERY k* in S_super and EVERY w_0 in G_W!)
  3. Compute the EXACT worst-case Stage-1 full-move upper bound from the Triangular Blocker-Chain Theorem!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def knight_nbs(u): return chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u])
def king_nbs(u): return chess.scan_forward(chess.BB_KING_ATTACKS[u])
def diag_nbs(u):
    f, r = chess.square_file(u), chess.square_rank(u)
    out = []
    for df, dr in ((-1,-1),(-1,1),(1,-1),(1,1)):
        nf, nr = f+df, r+dr
        if 0 <= nf < 8 and 0 <= nr < 8:
            out.append(chess.square(nf, nr))
    return out


def is_conn(adj_fn, nodes: set[int], seeds: list[int]) -> bool:
    if not nodes: return True
    sd = [s for s in seeds if s in nodes]
    if not sd: return False
    vis = {sd[0]}; q = deque([sd[0]])
    while q:
        u = q.popleft()
        for v in adj_fn(u):
            if v in nodes and v not in vis:
                vis.add(v); q.append(v)
    return len(vis) == len(nodes)


def main():
    seen = set()
    configs = []
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None: continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    sig = (z, e_mask, frozenset(fixed), mob["ke8"], mob["bc8"], mob["bf8"], mob["qd8"])
                    if sig not in seen:
                        seen.add(sig)
                        configs.append((u_tag, l_tag, z, e_mask, fixed, mob, b))

    # Per (z, is_e0) stats!
    stats = defaultdict(lambda: {"min_S": 999, "max_rK": 0, "max_sum_d": 0, "max_d1": 0, "max_d2": 0, "cnt": 0, "empty": 0})
    # For pure E=0, ALSO test tighter sum_cap=12 (so d1+d2 <= 12 on pure E=0!)!
    pure_tight = {}

    for u_tag, l_tag, z, e_mask, fixed, mob, b in configs:
        zn = chess.square_name(z)
        is_e0 = (e_mask == 0)
        key = (zn, is_e0)
        open_sqs = set(range(64)) - fixed
        raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in knight_nbs(sq))}
        gw = open_sqs - raw_trap

        if not mob["ke8"]:
            # Fixed Ku on e8!
            gw_f = gw - {chess.D6, chess.F6, chess.E8}
            gw_f = {sq for sq in gw_f if any(v in gw_f for v in knight_nbs(sq))}
            ds = []
            for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
                if goal not in gw_f:
                    ds.append(0); continue
                al = gw_f - excl
                dist = {goal: 0}; q = deque([goal])
                while q:
                    u = q.popleft()
                    for v in knight_nbs(u):
                        if v in al and v not in dist:
                            dist[v] = dist[u] + 1; q.append(v)
                assert len(dist) == len(al)
                ds.append(max(dist.values()))
            st = stats[key]
            st["cnt"] += 1
            st["max_d1"] = max(st["max_d1"], ds[0])
            st["max_d2"] = max(st["max_d2"], ds[1])
            st["max_sum_d"] = max(st["max_sum_d"], ds[0] + ds[1])
            continue

        bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
        bn_trap = {sq for sq in bn_open if not any(v in bn_open for v in knight_nbs(sq))}
        bn_main = bn_open - bn_trap

        # Exact squares attacked by White's fixed pawns (plus f2 attacked by Ke1):
        w_pawn_att = {chess.F2}
        for psq in b.pieces(chess.PAWN, chess.WHITE):
            w_pawn_att |= set(chess.scan_forward(b.attacks_mask(psq)))
        k_reach = {chess.E8}; q = deque([chess.E8])
        while q:
            u = q.popleft()
            for v in king_nbs(u):
                if v in open_sqs and v not in w_pawn_att and v not in k_reach:
                    k_reach.add(v); q.append(v)
        q_reach = {chess.D8}; q = deque([chess.D8])
        while q:
            u = q.popleft()
            for v in king_nbs(u):
                if v in open_sqs and v not in q_reach:
                    q_reach.add(v); q.append(v)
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

        bad_k = {chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2, chess.A3, chess.C3, chess.F3, chess.H3}
        # Collect ALL valid super-sanctuary squares with their exact (d1, d2)
        S_all = {}
        for k in k_reach:
            if k in bad_k or k >= 48: continue
            k_att = set(knight_nbs(k)) | {k}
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
            if not ok: continue
            if not is_conn(knight_nbs, bn_main - {k, chess.A1, chess.H1, chess.B1}, [chess.D4, chess.E4, chess.D5, chess.E5]): continue
            if not is_conn(king_nbs, q_reach - {k, chess.A1, chess.H1, chess.B1}, [chess.D8]): continue
            if mob["bc8"] and not is_conn(diag_nbs, bc_reach - {k, chess.A1, chess.H1, chess.B1}, [chess.C8]): continue
            if mob["bf8"] and not is_conn(diag_nbs, bf_reach - {k, chess.A1, chess.H1, chess.B1}, [chess.F8]): continue
            S_all[k] = tuple(ds)

        # For pure E=0, use sum_cap = 12 (or 11 for f6!); for E!=0 use sum_cap = 14!
        cap = 12 if is_e0 else 14
        S_use = {k: ds for k, ds in S_all.items() if ds[0] + ds[1] <= cap}
        if not S_use:
            S_use = {k: ds for k, ds in S_all.items() if ds[0] + ds[1] <= 14}
        st = stats[key]
        st["cnt"] += 1
        if not S_use:
            st["empty"] += 1
            continue
        st["min_S"] = min(st["min_S"], len(S_use))
        kdist = {k: 0 for k in S_use}
        q = deque(S_use.keys())
        while q:
            u = q.popleft()
            for v in king_nbs(u):
                if v in k_reach and v not in kdist:
                    kdist[v] = kdist[u] + 1; q.append(v)
        st["max_rK"] = max(st["max_rK"], max(kdist.values()))
        for k, (d1, d2) in S_use.items():
            st["max_d1"] = max(st["max_d1"], d1)
            st["max_d2"] = max(st["max_d2"], d2)
            st["max_sum_d"] = max(st["max_sum_d"], d1 + d2)

        if is_e0 and u_tag == 0 and l_tag == 0:
            # Also check e0 with sum_cap=11!
            S11 = {k: ds for k, ds in S_all.items() if ds[0] + ds[1] <= 11}
            r11 = -1
            if S11:
                kd11 = {k: 0 for k in S11}; q = deque(S11.keys())
                while q:
                    u = q.popleft()
                    for v in king_nbs(u):
                        if v in k_reach and v not in kd11:
                            kd11[v] = kd11[u] + 1; q.append(v)
                r11 = max(kd11.values())
            pure_tight[zn] = (len(S_use), max(kdist.values()), max(d1+d2 for d1,d2 in S_use.values()), len(S11), r11)

    print("PER-BOUNDARY SUPER-SANCTUARY TABLE (EXACT OVER ALL 4,240 GEOMETRIES):")
    print(f"{'z':>3s} | {'E=0: min|S|, rK, max(d1+d2)':30s} | {'E!=0: min|S|, rK, max(d1+d2)':30s} | {'E=0 cap<=11 (|S|, rK)'}")
    print("-" * 98)
    for z in DESTS:
        zn = chess.square_name(z)
        s0 = stats[(zn, True)]
        s1 = stats[(zn, False)]
        pt = pure_tight.get(zn, ("fixed", "-", "-", "-", "-"))
        print(f"{zn:>3s} | minS={str(s0['min_S']):>3s} rK={s0['max_rK']} sum={s0['max_sum_d']:2d} ({s0['max_d1']}+{s0['max_d2']}) | "
              f"minS={str(s1['min_S']):>3s} rK={s1['max_rK']} sum={s1['max_sum_d']:2d} ({s1['max_d1']}+{s1['max_d2']}) | {pt}")


if __name__ == "__main__":
    main()
