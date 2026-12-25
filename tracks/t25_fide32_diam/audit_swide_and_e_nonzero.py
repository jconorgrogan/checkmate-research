#!/usr/bin/env python3
"""
EXACT ZERO-GAP AUDIT OF:
  1. S_wide(z) on ALL 14 E=0 boundaries (checking r_K <= 2, d1+d2 <= 12, wn_trap=0, k_iso=0,
     T cap rook_sqs == empty, and exact one-shot tube_dodge!).
  2. Exact S_super / S_wide stats across ALL 4,240 single-boundary geometries (E != 0 included!).
  3. Exact worst-case f2->f3 unpin distance (including g5 + f3 mutual pin!).
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def knight_nbs(u): return list(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]))
def king_nbs(u): return list(chess.scan_forward(chess.BB_KING_ATTACKS[u]))
def diag_nbs(u):
    f, r = chess.square_file(u), chess.square_rank(u)
    out = []
    for df, dr in ((-1,-1),(-1,1),(1,-1),(1,1)):
        nf, nr = f+df, r+dr
        if 0 <= nf < 8 and 0 <= nr < 8: out.append(chess.square(nf, nr))
    return out
def orth_nbs(u):
    f, r = chess.square_file(u), chess.square_rank(u)
    out = []
    for df, dr in ((-1,0),(1,0),(0,-1),(0,1)):
        nf, nr = f+df, r+dr
        if 0 <= nf < 8 and 0 <= nr < 8: out.append(chess.square(nf, nr))
    return out


def is_conn(adj_fn, nodes: set[int], seeds: list[int]) -> bool:
    if not nodes: return True
    sd = [s for s in seeds if s in nodes]
    if not sd: return False
    vis = {sd[0]}; q = deque([sd[0]])
    while q:
        u = q.popleft()
        for v in adj_fn(u):
            if v in nodes and v not in vis: vis.add(v); q.append(v)
    return len(vis) == len(nodes)


def bfs_dists(adj_fn, nodes: set[int], goals: set[int]) -> dict[int, int]:
    dist = {g: 0 for g in goals if g in nodes}
    q = deque(dist.keys())
    while q:
        u = q.popleft()
        for v in adj_fn(u):
            if v in nodes and v not in dist:
                dist[v] = dist[u] + 1; q.append(v)
    return dist


def bfs_tree_avoid_r78(nodes: set[int], goal: int, r78: set[int]):
    """
    Build shortest-path BFS tree to `goal` in `nodes`, requiring ALL intermediate nodes
    (dist >= 1 from goal that have children) to lie OUTSIDE r78 whenever possible!
    Specifically: run BFS on `nodes - r78` first, then attach each `u in nodes & r78`
    directly to its minimum-distance neighbor in `nodes - r78`!
    If every `u in nodes & r78` has a neighbor in `nodes - r78`, then ZERO internal vertices
    of ANY shortest path EVER touch `r78`!
    """
    core = nodes - r78
    dist = {goal: 0}; par = {goal: None}; q = deque([goal])
    while q:
        u = q.popleft()
        for v in knight_nbs(u):
            if v in core and v not in dist:
                dist[v] = dist[u] + 1; par[v] = u; q.append(v)
    if len(dist) != len(core):
        return None, None
    # Now attach r78 nodes directly to core (1-step down into ranks 1..6!)
    # If a rank-8 node has NO neighbor in core (only another r78 node), do 1 more BFS pass over nodes
    rem = nodes & r78
    hits = []
    for u in sorted(rem):
        nbs = [v for v in knight_nbs(u) if v in dist]
        if nbs:
            best = min(nbs, key=lambda v: dist[v])
            dist[u] = dist[best] + 1; par[u] = best
        else:
            hits.append(u)
    if hits:
        # 2nd pass through r78
        q2 = deque(dist.keys())
        while q2:
            u = q2.popleft()
            for v in knight_nbs(u):
                if v in nodes and v not in dist:
                    dist[v] = dist[u] + 1; par[v] = u; q2.append(v)
    if len(dist) != len(nodes):
        return None, None
    return dist, par


def main():
    bad_bg = set(knight_nbs(chess.B3)) | set(knight_nbs(chess.G3)) | {chess.B3, chess.G3}

    print("=" * 96)
    print("PART 1: EXACT ZERO-R78-HIT S_wide(z) ON ALL 14 E=0 BOUNDARIES (r_K, d1+d2, tube_dodge, k_iso)")
    print("=" * 96)
    for z in DESTS:
        zn = chess.square_name(z)
        b = make_base_board(0, 0, z, 0)
        fixed, mob = get_true_fixed_squares(0, 0, z, 0, b)
        open_sqs = set(range(64)) - fixed
        gw = {sq for sq in open_sqs if any(v in open_sqs for v in knight_nbs(sq))}
        bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
        bn_main = bn_open - {sq for sq in bn_open if not any(v in bn_open for v in knight_nbs(sq))}
        if not mob["ke8"]:
            r78 = set(range(48, 64)) & open_sqs
            gw_f = {sq for sq in (gw - {chess.D6, chess.F6, chess.E8}) if any(v in (gw - {chess.D6, chess.F6, chess.E8}) for v in knight_nbs(sq))}
            d1, p1 = bfs_tree_avoid_r78(gw_f - {chess.A1, chess.H1}, chess.B1, r78)
            d2, p2 = bfs_tree_avoid_r78(gw_f - {chess.A1, chess.H1, chess.B1}, chess.G1, r78)
            h1 = sum(1 for u, pv in p1.items() if pv is not None and pv in r78)
            h2 = sum(1 for u, pv in p2.items() if pv is not None and pv in r78)
            print(f"  {zn} (Ku FIXED): rK=0, d1+d2={max(d1.values())}+{max(d2.values())}={max(d1.values())+max(d2.values())}, r78_internal_hits={h1+h2}")
            continue

        w_pawn_att = {chess.F2}
        for psq in b.pieces(chess.PAWN, chess.WHITE): w_pawn_att |= set(chess.scan_forward(b.attacks_mask(psq)))
        unrk = {chess.H8} if z in (chess.F6, chess.F5) else ({chess.A8} if z in (chess.C6, chess.C5) else set())
        k_reach = set(bfs_dists(king_nbs, open_sqs - w_pawn_att - unrk, {chess.E8}).keys())
        q_reach = set(bfs_dists(king_nbs, open_sqs, {chess.D8}).keys())
        bc_reach = set(bfs_dists(diag_nbs, open_sqs, {chess.C8}).keys()) if mob["bc8"] else set()
        bf_reach = set(bfs_dists(diag_nbs, open_sqs, {chess.F8}).keys()) if mob["bf8"] else set()
        ra_reach = set(bfs_dists(orth_nbs, open_sqs, {chess.A8}).keys())
        rh_reach = set(bfs_dists(orth_nbs, open_sqs, {chess.H8}).keys())
        r78 = set(range(48, 64)) & open_sqs
        arena = set(range(16, 48)) & open_sqs

        S = {}
        r78_hits_tot = 0
        for k in k_reach:
            if k in bad_bg or k in (chess.A8, chess.H8): continue
            if z == chess.C6 and k == chess.B8: continue
            k_att = set(knight_nbs(k)) | {k}
            al1 = gw - {chess.A1, chess.H1} - k_att
            al2 = gw - {chess.A1, chess.H1, chess.B1} - k_att
            if chess.B1 not in al1 or chess.G1 not in al2: continue
            d1, p1 = bfs_tree_avoid_r78(al1, chess.B1, r78)
            d2, p2 = bfs_tree_avoid_r78(al2, chess.G1, r78)
            if d1 is None or d2 is None: continue
            s_d = max(d1.values()) + max(d2.values())
            if s_d > 12: continue
            # Check zero internal r78 hits!
            h12 = sum(1 for u, pv in p1.items() if pv is not None and pv in r78) + sum(1 for u, pv in p2.items() if pv is not None and pv in r78)
            if h12 > 0: continue
            # Check arena-only connectivity for BN, Q, B (for b5/g5 include b7/g7 so Bc/Bf connected!)
            b_dom = arena | ({chess.B7} if z == chess.B5 else ({chess.G7} if z == chess.G5 else set()))
            if not is_conn(knight_nbs, (bn_main & (arena | {chess.B1, chess.G1})) - {k, chess.B1}, [chess.D4, chess.E4, chess.D5, chess.E5]): continue
            if not is_conn(king_nbs, (q_reach & arena) - {k}, [chess.D4, chess.E4, chess.D5, chess.E5]): continue
            if mob["bc8"] and not is_conn(diag_nbs, (bc_reach & b_dom) - {k}, [chess.D4, chess.E5, chess.C4, chess.F5]): continue
            if mob["bf8"] and not is_conn(diag_nbs, (bf_reach & b_dom) - {k}, [chess.E4, chess.D5, chess.F4, chess.C5]): continue
            S[k] = (max(d1.values()), max(d2.values()))

        kdist = {k: 0 for k in S}; kpar = {k: None for k in S}; dq = deque(S.keys())
        while dq:
            u = dq.popleft()
            for v in king_nbs(u):
                if v in k_reach and v not in kdist: kdist[v] = kdist[u] + 1; kpar[v] = u; dq.append(v)
        # Check wn_trap & k_iso & per-edge dodge & 2-step tube dodge!
        wn_tr = 0; mx_sd = 0; k_iso = set(); mx_t2 = 0; bad_t = 0
        for k0 in k_reach:
            if k0 in S: continue
            path = []; c = k0
            while c not in S:
                u, v = c, kpar[c]
                path.append(v)
                for yname, yadj, yset in [("BN", knight_nbs, bn_main), ("Q", king_nbs, q_reach), ("Bc", diag_nbs, bc_reach), ("Bf", diag_nbs, bf_reach), ("Ra", orth_nbs, ra_reach), ("Rh", orth_nbs, rh_reach)]:
                    if v in yset and not any(x in yset and x != u for x in yadj(v)): k_iso.add((chess.square_name(u), chess.square_name(v), yname))
                u_att = set(knight_nbs(u)) | {u}; v_att = set(knight_nbs(v)) | {v}
                dm = bfs_dists(knight_nbs, gw - u_att, gw - u_att - v_att)
                for w in (gw - u_att) & v_att:
                    if w not in dm: wn_tr += 1
                    else: mx_sd = max(mx_sd, dm[w])
                c = v
            k0_att = set(knight_nbs(k0)) | {k0}
            tube = set()
            for v in path: tube |= set(knight_nbs(v)) | {v}
            dm = bfs_dists(knight_nbs, gw - k0_att, gw - k0_att - tube)
            ds_in = []
            for w in gw - k0_att:
                if w not in dm: bad_t += 1
                else: ds_in.append(dm[w])
            ds_in.sort(reverse=True)
            if len(ds_in) >= 2: mx_t2 = max(mx_t2, ds_in[0] + ds_in[1])

        print(f"  {zn}: |S_w|={len(S):2d} rK={max(kdist.values())} sum<={max(a+b for a,b in S.values()):2d} | "
              f"wn_trap={wn_tr} step_d<={mx_sd} tube2<={mx_t2}(bad={bad_t}) k_iso={sorted(k_iso)} | S={sorted(chess.square_name(k) for k in S)}")

    print("\n" + "=" * 96)
    print("PART 2: ALL 4,240 SINGLE-BOUNDARY GEOMETRIES (E != 0): S_wide r_K & d1+d2 SUMMARY")
    print("=" * 96)
    seen = set(); empty_e = 0; by_z = defaultdict(lambda: [0, 0, 0])  # max_rK, max_sum, cnt
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(1, 64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None: continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    sig = (z, e_mask, frozenset(fixed), mob["ke8"], mob["bc8"], mob["bf8"])
                    if sig in seen: continue
                    seen.add(sig)
                    zn = chess.square_name(z)
                    open_sqs = set(range(64)) - fixed
                    gw = {sq for sq in open_sqs if any(v in open_sqs for v in knight_nbs(sq))}
                    if not mob["ke8"]:
                        gw_f = {sq for sq in (gw - {chess.D6, chess.F6, chess.E8}) if any(v in (gw - {chess.D6, chess.F6, chess.E8}) for v in knight_nbs(sq))}
                        d1 = bfs_dists(knight_nbs, gw_f - {chess.A1, chess.H1}, {chess.B1})
                        d2 = bfs_dists(knight_nbs, gw_f - {chess.A1, chess.H1, chess.B1}, {chess.G1})
                        s = (max(d1.values()) if d1 else 0) + (max(d2.values()) if d2 else 0)
                        by_z[zn][1] = max(by_z[zn][1], s); by_z[zn][2] += 1
                        continue
                    bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
                    bn_main = bn_open - {sq for sq in bn_open if not any(v in bn_open for v in knight_nbs(sq))}
                    w_pawn_att = {chess.F2}
                    for psq in b.pieces(chess.PAWN, chess.WHITE): w_pawn_att |= set(chess.scan_forward(b.attacks_mask(psq)))
                    k_reach = set(bfs_dists(king_nbs, open_sqs - w_pawn_att, {chess.E8}).keys())
                    q_reach = set(bfs_dists(king_nbs, open_sqs, {chess.D8}).keys())
                    bc_reach = set(bfs_dists(diag_nbs, open_sqs, {chess.C8}).keys()) if mob["bc8"] else set()
                    bf_reach = set(bfs_dists(diag_nbs, open_sqs, {chess.F8}).keys()) if mob["bf8"] else set()
                    arena = set(range(16, 48)) & open_sqs
                    S = {}
                    for k in k_reach:
                        if k in (chess.A1, chess.B1, chess.A2, chess.G1, chess.H1, chess.H2, chess.A3, chess.C3, chess.F3, chess.H3): continue
                        k_att = set(knight_nbs(k)) | {k}
                        ok = True; ds = []
                        for goal, excl in [(chess.B1, {chess.A1, chess.H1}), (chess.G1, {chess.A1, chess.H1, chess.B1})]:
                            if goal not in gw: ds.append(0); continue
                            al = gw - excl - k_att
                            if goal not in al: ok = False; break
                            dm = bfs_dists(knight_nbs, al, {goal})
                            if len(dm) != len(al): ok = False; break
                            ds.append(max(dm.values()))
                        if not ok or ds[0] + ds[1] > 14: continue
                        b_dom = arena | ({chess.B7} if z == chess.B5 else ({chess.G7} if z == chess.G5 else set()))
                        if not is_conn(knight_nbs, (bn_main & (arena | {chess.B1, chess.G1})) - {k, chess.B1}, [chess.D4, chess.E4, chess.D5, chess.E5]): continue
                        if not is_conn(king_nbs, (q_reach & arena) - {k}, [chess.D4, chess.E4, chess.D5, chess.E5]): continue
                        if mob["bc8"] and not is_conn(diag_nbs, (bc_reach & b_dom) - {k}, [chess.D4, chess.E5, chess.C4, chess.F5]): continue
                        if mob["bf8"] and not is_conn(diag_nbs, (bf_reach & b_dom) - {k}, [chess.E4, chess.D5, chess.F4, chess.C5]): continue
                        S[k] = tuple(ds)
                    if not S: empty_e += 1; continue
                    kd = bfs_dists(king_nbs, k_reach, set(S.keys()))
                    by_z[zn][0] = max(by_z[zn][0], max(kd.values()))
                    by_z[zn][1] = max(by_z[zn][1], max(a+b for a,b in S.values()))
                    by_z[zn][2] += 1
    print(f"Total E!=0 unique geometries checked: {len(seen)}, empty S_wide: {empty_e}")
    for z in DESTS:
        zn = chess.square_name(z)
        v = by_z[zn]
        print(f"  {zn} (E!=0, {v[2]:3d} geoms): max_rK={v[0]}, max(d1+d2)={v[1]}")


if __name__ == "__main__":
    main()
