#!/usr/bin/env python3
"""Verify EVERY SINGLE plan in track_a_witness.py's EXPORT_BOT and EXPORT_TOP across ALL 2^10 = 1,024 subsets!"""
import sys
sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t17_32p_bounds")
import chess
from track_a_witness import OFFICERS, S_U, S_U_FLIP, EXPORT_BOT, EXPORT_TOP, legal_u17_step

def verify_all_1024(parking, piece, target_sq, plan):
    others = [p for p in OFFICERS if p != piece]
    for mask in range(1 << len(others)):
        pos = {piece: parking[piece]}
        for i, p in enumerate(others):
            if mask & (1 << i):
                pos[p] = parking[p]
        for mp, src, dst in plan:
            if mp not in pos:
                continue
            assert pos[mp] == src, f"Mismatch {mp} for {piece}->{chess.square_name(target_sq)} mask={mask}"
            occ = set(pos.values())
            assert legal_u17_step(mp, src, dst, occ), f"ILLEGAL step {(mp, src, dst)} for {piece}->{chess.square_name(target_sq)} mask={mask}"
            pos[mp] = dst
        assert pos[piece] == target_sq
        for i, p in enumerate(others):
            if mask & (1 << i):
                assert pos[p] == parking[p]

cnt = 0
for (p, sq), plan in EXPORT_BOT.items():
    verify_all_1024(S_U, p, sq, plan)
    cnt += 1
for (p, sq), plan in EXPORT_TOP.items():
    verify_all_1024(S_U_FLIP, p, sq, plan)
    cnt += 1
print(f"[EXPORT SUBSET PROOF PASS] Verified ALL {cnt} EXPORT_BOT + EXPORT_TOP plans (from track_a_witness.py, max_disp=3) across ALL 1,024/1,024 subsets (0 failures)!")
