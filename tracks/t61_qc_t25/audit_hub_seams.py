#!/usr/bin/env python3
"""
SA-61 Hub-to-Stage-2 Seam Checker + Gate-2 Prose Audit:
Checks exact board_fen produced by verify_all_hubs.py against the hardcoded home_u
used by SA-25's Stage-2 C++ solvers (exact_stage2_trapped, exact_stage1_trapped_bg,
exact_stage1_airtight_alt, exact_stage1_e_nonzero_3p, verify_e_nonzero_ah5).
"""
import pathlib

tsv = pathlib.Path("/Users/computer/checkmate-work/tracks/t61_qc_t25/exported_single_hubs.tsv")
seen = {}
with open(tsv) as f:
    for line in f:
        hid, zn, em, req, st, tt, bfen, clk, mvs = line.rstrip("\n").split("\t")
        em = int(em)
        # Keep first game per hub_id
        if hid not in seen:
            seen[hid] = (zn, em, int(req), bfen, int(clk))

print("=== HUB-TO-STAGE-2 SEAM CHECK (exported_single_hubs.tsv vs C++ Stage-2 home_u) ===")
checks = [
    ("b6", 0, "N"),   # WN@a8 on b6 E=0
    ("g6", 0, "N"),   # WN@h8 on g6 E=0
    ("c6", 1, "N"),   # WN@b8 on c6+a6
    ("f6", 2, "N"),   # WN@g8 on f6+h6
    ("f6", 48, "n"),  # BN@g1 on f6+f3+h3
    ("a5", 48, "n"),  # BN@g1 on a5+f3+h3
    ("a5", 50, "N"),  # WN@g8+WN@g1 on a5+h6+h3+f3
]
for zn, em, ch in checks:
    print(f"\n  Filter z={zn}, e_mask={em}:")
    for hid, (z0, e0, req, bfen, clk) in seen.items():
        if z0 == zn and e0 == em:
            # Show non-standard boards (trapped knights!)
            ranks = bfen.split("/")
            r8, r1 = ranks[0], ranks[7]
            if ("N" in r8) or ("n" in r1) or ("n" in r8 and r8 != "rnbqkbnr"):
                print(f"    hub={hid} req={req} clk={clk} board_fen={bfen}")
