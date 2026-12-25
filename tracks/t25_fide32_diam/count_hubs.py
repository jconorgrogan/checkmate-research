#!/usr/bin/env python3
"""
EXHAUSTIVE HUB BOTH-STARTER VERIFIER (Part of Theorem T):
Enumerate EVERY reachable 32-piece boundary pawn/rights/trapped-knight hub
(u_tag, l_tag, z, E, C_trap) across all 4,720 configs (+ post-castling u_need=0 with f6),
and construct + independently verify in `chess 2.0.0`:
  - A FIDE-legal game from (Start, White) to s_hub (preserving needed rights!), AND
  - A FIDE-legal game from (Start, Black) to s_hub (preserving needed rights!),
  for BOTH turns at s_hub (Upper to move and Lower to move) — OR verify exact parity!
Record the EXACT global maximum `clock_hub` across 100% of reachable hubs!

WAIT A SECOND — CHECK REACHABILITY OF TRAPPED-KNIGHT HUBS FIRST!
Before trying to build a hub for (u_tag, l_tag, z, E, C_trap):
Which trapped squares can ACTUALLY hold a knight in a reachable 32-piece boundary state?
  1. a8 (when z == b6): u_tag != 1 (Ra8 cannot be reserved on a8!).
     Ra8 must have vacated a8 before the knight entered a8 (so Ra8 is on b8, or a7 if a7->a6!).
     WAIT: Before b7-b6, Ra8 could move a8->b8 (or a8->a7 if a7->a6). Then knight enters a8 via b6!
     Then b7-b6 traps the knight on a8!
  2. b8 (when z == c6 and a7->a6): a knight (White or Black — Nb8 starts on b8!) sits on b8;
     then a7-a6 and c7-c6 trap it on b8!
  3. h8 (when z == g6 and not f7->f6): u_tag != 2 (Rh8 cannot be reserved on h8!).
     Rh8 moves h8->g8 (or h7 if h7->h6), knight enters h8 via g6, then g7-g6 traps it!
  4. g8 (when h7->h6 AND (f7->f6 OR (Ke8 fixed on e8 and White knight on g8))):
     - If BOTH f7->f6 and h7->h6: any knight (WN or BN — Ng8 starts on g8!) on g8 is geometrically trapped!
     - If ONLY h7->h6 (f7 home, Ke8 fixed on e8): a WHITE knight on g8 is check-trapped (f6 checks Ke8)!
       Wait: how did a White knight reach g8 before h7->h6? Via h6 -> g8! Then h7-h6 traps it!
  5. g1 (when h2->h3 AND (f2->f3 OR Black knight on g1)):
     - If BOTH f2->f3 and h2->h3: any knight (WN or BN — Ng1 starts on g1!) on g1 is geometrically trapped!
     - If ONLY h2->h3 (f2 home): a BLACK knight on g1 is check-trapped (f3 checks Ke1)!
       How did BN reach g1 before h2->h3? Via h3 -> g1! Then h2-h3 traps it!
  (Note: c8 on b6 and e8 on d6 are UNREACHABLE by any knight!)

Wait: HOW MANY DISTINCT (z, E, C_trap) PAWN+TRAP SIGNATURES EXIST?
Let's count them first and verify our construction on 100% of them!
"""
from collections import Counter, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from audit_4720_graphs import get_fixed_squares

assert __debug__


def flip_uci(u: str) -> str:
    m = chess.Move.from_uci(u)
    return chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion).uci()


def check_hub_counts():
    # Enumerate all (u_tag, l_tag, z, e_mask, trapped_assignment)
    # Wait: what about post-castling states where u_tag was 1 or 2 (so f7->f6 was allowed in E!),
    # and Upper castled during Q so u_need == 0?
    # Notice: for hub construction, if we construct the hub WITH u_tag preserved (1 or 2),
    # then a hub retaining u_tag (1 or 2) AUTOMATICALLY satisfies u_need == 0 too (extra unused castling rights are ALWAYS allowed by Theorem 1!!)!
    # WAIT A SECOND!! CHECK THAT!!
    # YES!! Extra unused castling rights NEVER hurt (Theorem 1)!
    # So we ONLY need to construct hubs for the exact 4,720 (u_tag, l_tag, z, E) configs (retaining u_tag & l_tag)!
    # Even better: a hub retaining ALL 4 rights (except those broken by moving Ra8/Rh8/Ra1/Rh1/Ke8 in the hub itself)
    # covers EVERY compatible (u_tag, l_tag) at once!

    # Wait: let's count exact reachable (u_tag, l_tag, z, e_mask, c_trap) tuples!
    total_hubs = 0
    by_num_trapped = Counter()
    impossible_checked = 0

    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_fixed_squares(u_tag, l_tag, z, e_mask, b)

                    # Determine which squares can hold a trapped knight of which color(s):
                    # Each slot: (sq, allowed_colors_list)
                    trap_slots = []
                    # 1. a8: trapped iff z == b6 (and u_tag != 1, since Ra8 reserved on a8!)
                    if z == chess.B6 and u_tag != 1:
                        trap_slots.append((chess.A8, [None, chess.WHITE, chess.BLACK]))
                    # 2. b8: trapped iff z == c6 and (e_mask & 1) [a7->a6]
                    if z == chess.C6 and (e_mask & 1):
                        trap_slots.append((chess.B8, [None, chess.WHITE, chess.BLACK]))
                    # 3. h8: trapped iff z == g6 and not (e_mask & 4) [f7 home] and u_tag != 2
                    if z == chess.G6 and not (e_mask & 4) and u_tag != 2:
                        trap_slots.append((chess.H8, [None, chess.WHITE, chess.BLACK]))
                    # 4. g8:
                    #    - if (e_mask & 2) [h7->h6] and (e_mask & 4) [f7->f6] (or z == f6): BOTH colors trapped on g8!
                    #    - elif (e_mask & 2) [h7->h6] and not mob["ke8"] and z not in (e6, e5, f5, f6): WHITE knight check-trapped on g8!
                    #      (Wait: check e6/e5! On e6/e5, e7 is EMPTY so g8 <-> e7 is OPEN! Not trapped!)
                    #      (Check f5: f7 is empty, f6 is empty, so g8 <-> f6 is open unless Ke8 fixed on e8 -> f6 checks Ke8!
                    #       Wait: on f5 with u_tag!=0, Ke8 IS fixed on e8, so White knight on g8 IS check-trapped if h7->h6!)
                    if (e_mask & 2):  # h7->h6
                        if (e_mask & 4) or z == chess.F6:
                            trap_slots.append((chess.G8, [None, chess.WHITE, chess.BLACK]))
                        elif not mob["ke8"] and z not in (chess.E6, chess.E5):
                            trap_slots.append((chess.G8, [None, chess.WHITE]))
                    # 5. g1:
                    #    - if (e_mask & 16) [h2->h3] and (e_mask & 32) [f2->f3]: BOTH colors trapped on g1!
                    #    - elif (e_mask & 16) [h2->h3]: BLACK knight check-trapped on g1!
                    if (e_mask & 16):  # h2->h3
                        if (e_mask & 32):
                            trap_slots.append((chess.G1, [None, chess.WHITE, chess.BLACK]))
                        else:
                            trap_slots.append((chess.G1, [None, chess.BLACK]))

                    # Enumerate combinations (respecting <= 2 White knights and <= 2 Black knights!)
                    import itertools
                    for vals in itertools.product(*(opts for _, opts in trap_slots)):
                        wn_c = sum(1 for v in vals if v == chess.WHITE)
                        bn_c = sum(1 for v in vals if v == chess.BLACK)
                        if wn_c > 2 or bn_c > 2:
                            impossible_checked += 1
                            continue
                        n_tr = wn_c + bn_c
                        by_num_trapped[n_tr] += 1
                        total_hubs += 1

    print(f"Total valid (u_tag, l_tag, z, E, C_trap) hub combinations: {total_hubs:,} (excluded >2N: {impossible_checked})")
    print("By number of trapped knights:", dict(sorted(by_num_trapped.items())))


if __name__ == "__main__":
    check_hub_counts()
