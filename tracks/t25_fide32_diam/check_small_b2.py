#!/usr/bin/env python3
"""
Check exact evacuation depth across ALL 4,720 configs when we distinguish:
  - Target zone {a1, b1, g1, h1, a2, h2} (evacuated FIRST before WN arrives!)
  - Any intermediate square w on a shortest path pi from u to {b1, g1} avoiding {k*, N(k*)}!
Specifically: for EVERY square w in G_W \ {a1, b1, g1, h1} and EVERY piece type Y in {N, Q, B, R}
that can legally occupy w, check if there is ANY square w with |B_2(w \ {wi})| <= 6!
"""
from collections import deque, defaultdict
import chess
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

assert __debug__


def main():
    small_b2 = defaultdict(list)
    configs_checked = 0
    seen = set()
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    sig = (z, e_mask, frozenset(fixed))
                    if sig in seen:
                        continue
                    seen.add(sig)
                    configs_checked += 1
                    open_sqs = set(range(64)) - fixed
                    bn_open = open_sqs - {chess.D3, chess.F3, chess.E1}
                    bn_trap = {sq for sq in bn_open if not any(v in bn_open for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]))}
                    bn_main = bn_open - bn_trap

                    for w in bn_main:
                        if w in (chess.A1, chess.B1, chess.G1, chess.H1):
                            continue
                        n1_all = [v for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[w]) if v in bn_main]
                        if len(n1_all) < 2:
                            continue
                        for wi in n1_all:
                            n1 = [v for v in n1_all if v != wi]
                            b2 = set(n1)
                            for u in n1:
                                for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                                    if v in bn_main and v != w and v != wi:
                                        b2.add(v)
                            if len(b2) <= 6:
                                small_b2[(chess.square_name(w), chess.square_name(wi), len(b2))].append((chess.square_name(z), e_mask))

    print(f"Checked {configs_checked} unique geometric configs!")
    print(f"Unique (w, wi, |B2|) with |B2(w \\ {{wi}})| <= 6 (excluding a1,b1,g1,h1): {len(small_b2)}")
    for k, v in sorted(small_b2.items()):
        print(f"  w={k[0]}, wi={k[1]}, |B2|={k[2]}: {len(v)} configs (e.g. {v[:3]})")


if __name__ == "__main__":
    main()
