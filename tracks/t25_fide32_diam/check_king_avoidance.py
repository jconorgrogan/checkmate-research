#!/usr/bin/env python3
"""
MIND-BLOWING CHECK:
For ALL 4,720 boundary configs (with TRUE mobile piece sets — including b6/c6/g6 Ke8+Qd8 mobile when u_tag==0!)
and EVERY possible square k that Black's King Ku can legally occupy (NOT attacking b1 or g1, i.e., k not in {a3, c3, f3, h3, d2, e2}):
  Is G_W \ (N_knight(k) U {k} U {a1, h1, other_goal}) CONNECTED to b1 (resp. g1)?
  What are the EXACT unreachable squares (if any), and what is the EXACT max diameter?!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board

assert __debug__


def get_true_fixed_squares(u_tag: int, l_tag: int, z: int, e_mask: int, b: chess.Board):
    """
    TRUE exact fixed squares (after Gate-1 catch that b6/b5/c6/c5/g6/g5 ALSO free Qd8 & Ke8 when u_tag==0!).
    Let's compute exact fixed pieces directly from pawn blockers:
      Lower: Qd1, Bc1, Ke1, Bf1 ALWAYS fixed; Ra1 fixed if l_tag==1; Rh1 fixed if l_tag==2.
      Upper:
        - Bc8 fixed iff BOTH b7 and d7 have pawns (i.e. z not in {b6,b5,d6,d5}).
        - Bf8 fixed iff BOTH e7 and g7 have pawns (i.e. z not in {e6,e5,g6,g5}).
        - Can Upper castle during Q?
            u_tag==1 and z in {d6,d5} (O-O-O), OR u_tag==2 and z in {e6,e5,g6,g5} (O-O).
        - Ke8 mobile iff:
            (u_tag == 0 and z not in {a5, h5})  [any of b,c,d,e,f,g opens a path to e8 via Bc8/Qd8/Bf8/f7!]
            OR can_castle_u!
          Wait: double check!
            - b6/b5: Bc8 leaves c8 -> Qd8 leaves d8 -> Ke8 leaves e8! (if u_tag==0)
            - c6/c5: Qd8 leaves d8 -> Ke8 leaves e8! (if u_tag==0)
            - d6/d5: d7 open -> Ke8 leaves e8! (if u_tag==0 or O-O-O)
            - e6/e5: e7 open -> Ke8 leaves e8! (if u_tag==0 or O-O)
            - f6/f5: f7 open -> Ke8 leaves e8! (if u_tag==0)
            - g6/g5: Bf8 leaves f8 -> Ke8 leaves e8! (if u_tag==0 or O-O)
            - a5/h5: b7..g7 all pawns (except maybe f6 if u_tag!=0 -> Ke8 reserved!) -> Ke8 FIXED!
        - Qd8 mobile iff:
            z in {b6,b5,c6,c5,d6,d5,e6,e5}  [direct or via vacated c8!]
            OR (ke8_mob)  [once Ke8 vacates e8, Qd8 slides d8->e8->...]
          Wait: check b6 with u_tag!=0 (`Ke8` reserved, `Bc8` mobile!): `Bc8` vacates `c8` -> `Qd8` STILL moves `d8->c8->b7->...`!!
          Check c6 with u_tag!=0: `Qd8` moves `d8->c7->...`!
          Check g6 with u_tag==1 (`Ke8` reserved, `Bf8` mobile, `O-O` impossible): `Ke8` stays on `e8`, `c7,d7,e7` pawns -> `Qd8` FIXED on `d8`!
          Check f5 with u_tag!=0: `Ke8` reserved on `e8` -> `Qd8` FIXED on `d8`!
        - Ra8 fixed iff u_tag==1 and not can_castle_u.
        - Rh8 fixed iff u_tag==2 and not can_castle_u.
    """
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
    ke8_mob = (u_tag == 0 and z not in (chess.A5, chess.H5)) or can_castle_u
    qd8_mob = (z in (chess.B6, chess.B5, chess.C6, chess.C5, chess.D6, chess.D5, chess.E6, chess.E5)) or ke8_mob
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
    return fixed, {"bc8": bc8_mob, "bf8": bf8_mob, "ke8": ke8_mob, "qd8": qd8_mob, "ra8": ra8_mob, "rh8": rh8_mob, "castle_u": can_castle_u}


def main():
    # Test on ALL 4,720 configs: for every king position k (with k not in fixed, and not attacking b1/g1: {a3,c3,f3,h3})
    # Check connectivity of G_W \ (N_knight(k) U {k} U {a1, h1, other_goal}) to goal in {b1, g1}!
    # Actually only test k in the connected component of e8 in the king graph!
    total_pairs = 0
    connected_all = 0
    max_d_when_conn = 0
    unr_summary = defaultdict(int)
    multi_unr_examples = []

    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    open_sqs = set(range(64)) - fixed
                    # Raw trapped knight squares (degree 0 in open_sqs)
                    raw_trap = {sq for sq in open_sqs if not any(v in open_sqs for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}

                    # Reachable squares for Ku (just e8 if not ke8_mob, else king-BFS from e8 on open_sqs - {f2})
                    if not mob["ke8"]:
                        k_reach = [chess.E8]
                    else:
                        k_reach = []
                        q = deque([chess.E8]); sn = {chess.E8}
                        while q:
                            u = q.popleft(); k_reach.append(u)
                            for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
                                if v in open_sqs and v != chess.F2 and v not in sn:
                                    sn.add(v); q.append(v)

                    for k in k_reach:
                        # Skip k that directly check b1 or g1 (we lift Ku off {a3,c3,f3,h3} first!)
                        if k in (chess.A3, chess.C3, chess.F3, chess.H3):
                            continue
                        k_att = set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k])) | {k}
                        for goal, other in [(chess.B1, chess.G1), (chess.G1, chess.B1)]:
                            if goal in raw_trap or goal in k_att:
                                continue
                            total_pairs += 1
                            allowed = open_sqs - raw_trap - k_att - {chess.A1, chess.H1, other}
                            if goal not in allowed:
                                continue
                            dist = {goal: 0}
                            q = deque([goal])
                            while q:
                                u = q.popleft()
                                for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                                    if v in allowed and v not in dist:
                                        dist[v] = dist[u] + 1
                                        q.append(v)
                            unr = allowed - set(dist.keys())
                            if not unr:
                                connected_all += 1
                                max_d_when_conn = max(max_d_when_conn, max(dist.values()))
                            else:
                                unr_summary[(chess.square_name(z), len(unr), tuple(sorted(chess.square_name(s) for s in unr)))] += 1
                                if len(unr) >= 3 and len(multi_unr_examples) < 10:
                                    multi_unr_examples.append((u_tag, l_tag, chess.square_name(z), e_mask, chess.square_name(k), chess.square_name(goal), sorted(chess.square_name(s) for s in unr)))

    print(f"Tested {total_pairs:,} (config, Ku_sq, goal) triples!")
    print(f"100% connected WITHOUT moving Ku at all: {connected_all:,} / {total_pairs:,} ({100.0*connected_all/total_pairs:.2f}%), max_d={max_d_when_conn}")
    print("Top unreachable sets (when Ku sits still):")
    for k, v in sorted(unr_summary.items(), key=lambda x: -x[1])[:20]:
        print(f"  {k}: {v}")
    if multi_unr_examples:
        print("Examples with >= 3 unreachable squares:")
        for ex in multi_unr_examples[:5]:
            print(" ", ex)


if __name__ == "__main__":
    main()
