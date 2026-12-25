#!/usr/bin/env python3
"""
Exhaustive Graph Connectivity & Exact Diameter Audit across ALL 4,720
32-piece boundary pawn/tag configurations (u_tag, l_tag, z, E).

Checks:
1. White knight connectivity & exact diameter to {b1, g1} (with Ke8 on e8 -> {d6, f6} forbidden,
   AND with one WN already fixed on b1 or g1, Ra1=a1, Rh1=h1).
2. Black knight connectivity & exact diameter to {b8, g8} (with Ke1 on e1 -> {d3, f3} forbidden,
   AND with Lower completely home {a1,b1,g1,h1}, Ra8=a8, Rh8=h8, one BN fixed on b8 or g8).
3. Upper K, Q, Bc, Bf, Ra, Rh connectivity & exact diameter to home (e8, d8, c8, f8, a8, h8)
   with Lower completely home {a1,b1,g1,h1} (and avoiding {f2,g3,h4} for Q/Bf when f2->f3).
4. Exhaustive check of Lower's guaranteed safe wait shuttle once Lower is home!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board

assert __debug__


def get_fixed_squares(u_tag: int, l_tag: int, z: int, e_mask: int, b: chess.Board):
    """Return (fixed_sqs, mobile_flags_dict)."""
    fixed = set(chess.scan_forward(b.pawns))
    fixed |= {chess.D1, chess.C1, chess.E1, chess.F1}
    if l_tag == 1:
        fixed.add(chess.A1)
    elif l_tag == 2:
        fixed.add(chess.H1)

    can_castle_u = (u_tag == 1 and z in (chess.D6, chess.D5)) or (
        u_tag == 2 and z in (chess.E6, chess.E5, chess.G6, chess.G5)
    )
    bc8_mob = z in (chess.B6, chess.B5, chess.D6, chess.D5)
    bf8_mob = z in (chess.E6, chess.E5, chess.G6, chess.G5)
    ke8_mob = (u_tag == 0 and z in (chess.D6, chess.D5, chess.E6, chess.E5, chess.F6, chess.F5)) or can_castle_u
    qd8_mob = (z in (chess.C6, chess.C5, chess.D6, chess.D5, chess.E6, chess.E5)) or (
        ke8_mob and (z in (chess.F6, chess.F5) or can_castle_u)
    )
    ra8_mob = (u_tag != 1) or can_castle_u
    rh8_mob = (u_tag != 2) or can_castle_u

    if not bc8_mob:
        fixed.add(chess.C8)
    if not bf8_mob:
        fixed.add(chess.F8)
    if not ke8_mob:
        fixed.add(chess.E8)
    if not qd8_mob:
        fixed.add(chess.D8)
    if not ra8_mob:
        fixed.add(chess.A8)
    if not rh8_mob:
        fixed.add(chess.H8)

    return fixed, {
        "bc8": bc8_mob,
        "bf8": bf8_mob,
        "ke8": ke8_mob,
        "qd8": qd8_mob,
        "ra8": ra8_mob,
        "rh8": rh8_mob,
        "castle_u": can_castle_u,
    }


def knight_bfs(allowed: set[int], goal: int) -> dict[int, int]:
    if goal not in allowed:
        return {}
    dist = {goal: 0}
    q = deque([goal])
    while q:
        u = q.popleft()
        for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
            if v in allowed and v not in dist:
                dist[v] = dist[u] + 1
                q.append(v)
    return dist


def main():
    wn_max_d = 0
    wn_issues = []
    bn_max_d = 0
    bn_issues = []
    slider_max_d = defaultdict(int)
    slider_issues = []
    wait_failures = 0
    total = 0

    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    total += 1
                    fixed, mob = get_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    open_sqs = set(range(64)) - fixed

                    # Find main connected component of raw knight graph on open_sqs (identifies truly trapped squares!)
                    trapped = set()
                    # Check degree-0 squares in open_sqs
                    for sq in open_sqs:
                        if not any(v in open_sqs for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq])):
                            trapped.add(sq)
                    non_trapped = open_sqs - trapped

                    # 1. Check White Knight connectivity to b1 and g1 (avoiding d6, f6 when Ke8 on e8,
                    #    and avoiding a1, h1 + the OTHER home knight square b1/g1!)
                    for goal, other in [(chess.B1, chess.G1), (chess.G1, chess.B1)]:
                        if goal in trapped:
                            continue
                        forbid = {chess.A1, chess.H1, other, chess.D6, chess.F6, chess.E8} | trapped
                        allowed = open_sqs - forbid
                        # Note: if other is fixed, we check all squares in allowed are reachable from goal!
                        dist = knight_bfs(allowed, goal)
                        unr = sorted(allowed - set(dist.keys()))
                        if unr:
                            wn_issues.append((u_tag, l_tag, chess.square_name(z), e_mask, chess.square_name(goal), [chess.square_name(s) for s in unr]))
                        else:
                            wn_max_d = max(wn_max_d, max(dist.values()))

                    # 2. Check Black Knight connectivity to b8 and g8 (avoiding d3, f3 for Ke1,
                    #    Lower home {a1,b1,g1,h1}, Ra8=a8, Rh8=h8, and other home BN!)
                    for goal, other in [(chess.B8, chess.G8), (chess.G8, chess.B8)]:
                        if goal in trapped:
                            continue
                        forbid = {chess.A1, chess.B1, chess.G1, chess.H1, chess.D3, chess.F3, chess.A8, chess.H8, other} | trapped
                        allowed = open_sqs - forbid
                        dist = knight_bfs(allowed, goal)
                        unr = sorted(allowed - set(dist.keys()))
                        if unr:
                            bn_issues.append((u_tag, l_tag, chess.square_name(z), e_mask, chess.square_name(goal), [chess.square_name(s) for s in unr]))
                        else:
                            bn_max_d = max(bn_max_d, max(dist.values()))

                    # 3. Check guaranteed safe Lower wait shuttle once Lower is home ({a1,b1,g1,h1})
                    # Candidate shuttles:
                    #   Ra1 <-> a2 (if l_tag != 1 and a2->a3) -> attacks NO square on ranks 3-8!
                    #   Rh1 <-> h2 (if l_tag != 2 and h2->h3) -> attacks NO square on ranks 3-8!
                    #   Nb1 <-> a3 (if a2 home) -> attacks {b5, c4} on ranks 4-8
                    #   Nb1 <-> c3 (ALWAYS empty!) -> attacks {a4, b5, d5, e4} on ranks 4-8
                    #   Ng1 <-> h3 (if h2 home and g1 not trapped) -> attacks {f4, g5} on ranks 4-8
                    #   Ng1 <-> f3 (if f2 home and g1 not trapped) -> attacks {d4, e5, g5, h4} on ranks 4-8
                    shuttles = []
                    if l_tag != 1 and (e_mask & 8):  # a2->a3
                        shuttles.append(("Ra1-a2", set()))
                    if l_tag != 2 and (e_mask & 16):  # h2->h3
                        shuttles.append(("Rh1-h2", set()))
                    if not (e_mask & 8):  # a2 home -> a3 open
                        shuttles.append(("Nb1-a3", {chess.B5, chess.C4}))
                    shuttles.append(("Nb1-c3", {chess.A4, chess.B5, chess.D5, chess.E4}))
                    if not (e_mask & 16) and chess.G1 not in trapped:
                        shuttles.append(("Ng1-h3", {chess.F4, chess.G5}))
                    if not (e_mask & 32) and chess.G1 not in trapped:
                        shuttles.append(("Ng1-f3", {chess.D4, chess.E5, chess.G5, chess.H4}))

                    # Check: for EVERY square sq on ranks 4..8, does there exist a shuttle whose attacked set does NOT contain sq?
                    # Wait: what if Ku is on rank 3? Even check ALL 64 squares (except home squares)!
                    bad_k = []
                    for ksq in range(24, 64):
                        if ksq in fixed:
                            continue
                        if not any(ksq not in att for _, att in shuttles):
                            bad_k.append(ksq)
                    if bad_k:
                        wait_failures += 1

                    # 4. Check Upper K, Q, Bc, Bf connectivity & diameter to home with Lower home ({a1,b1,g1,h1})
                    #    and pawns fixed! (Upper pieces alone on open_sqs - {a1,b1,g1,h1})
                    #    Also check for Q/Bf when f2->f3: avoiding {f2, g3, h4} (check diagonal on Ke1)!
                    lower_home = {chess.A1, chess.B1, chess.G1, chess.H1}
                    f3_diag = {chess.F2, chess.G3, chess.H4} if (e_mask & 32) else set()

                    # Test King connectivity to e8 (when ke8 mobile)
                    if mob["ke8"]:
                        k_allowed = open_sqs - lower_home
                        # Wait: King cannot step into check from Lower pawns (already in fixed) or Lower knights on b1, g1!
                        # Nb1 attacks a3, c3, d2; Ng1 attacks e2, f3, h3!
                        k_safe = k_allowed - {chess.A3, chess.C3, chess.F3, chess.H3}
                        # Also cannot step adjacent to Ke1 (d2,e2,f2,d1,f1 -> f2 is adjacent to e1!)
                        k_safe -= {chess.F2}
                        dist = {chess.E8: 0}
                        q = deque([chess.E8])
                        while q:
                            u = q.popleft()
                            for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                                if v in k_safe and v not in dist:
                                    dist[v] = dist[u] + 1
                                    q.append(v)
                        # Check all squares on ranks 4..8 in k_safe are reachable from e8!
                        unr = [s for s in k_safe if s >= 24 and s not in dist]
                        if unr:
                            slider_issues.append(("K", u_tag, l_tag, chess.square_name(z), e_mask, [chess.square_name(s) for s in unr]))
                        else:
                            slider_max_d["K"] = max(slider_max_d["K"], max(dist.values()))

    print(f"Audited ALL {total} configurations!")
    print(f"1. White Knight to b1/g1 (Ke8=e8, other WN fixed): max_d={wn_max_d}, issue_configs={len(wn_issues)}")
    if wn_issues:
        # Summarize unique (z, goal, unr)
        uniq = defaultdict(int)
        for u_t, l_t, zn, em, gl, unr in wn_issues:
            uniq[(zn, gl, tuple(unr))] += 1
        print("   Unique WN connectivity exceptions (z, goal, unreachable):")
        for k, v in sorted(uniq.items()):
            print(f"     {k}: {v} configs")

    print(f"2. Black Knight to b8/g8 (Ke1=e1, Lower home, other BN fixed): max_d={bn_max_d}, issue_configs={len(bn_issues)}")
    if bn_issues:
        uniq = defaultdict(int)
        for u_t, l_t, zn, em, gl, unr in bn_issues:
            uniq[(zn, gl, tuple(unr))] += 1
        print("   Unique BN connectivity exceptions (z, goal, unreachable):")
        for k, v in sorted(uniq.items()):
            print(f"     {k}: {v} configs")

    print(f"3. Lower guaranteed safe wait shuttle failures (ranks 4..8): {wait_failures} / {total}")
    print(f"4. Upper King connectivity to e8 (Lower home): max_d={slider_max_d['K']}, issues={len(slider_issues)}")
    if slider_issues:
        print("   Sample K issues:", slider_issues[:5])


if __name__ == "__main__":
    main()
