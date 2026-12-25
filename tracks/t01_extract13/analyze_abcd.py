"""Detailed structural analysis of all 2,159 ABCD 13-pawn interruption branches."""
import json
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())

print(f"Total ABCD branches: {len(branches)}")
shapes = sorted({tuple(b["shape"]) for b in branches})
print(f"Distinct ABCD shapes ({len(shapes)}): {shapes}")

by_kind = Counter((b["ply"], b["mover_type"], b["victim_type"]) for b in branches)
print("By (ply, mover, victim):", dict(by_kind))

# Check victim squares, stationary status, ply1 moves, etc.
victim_info = Counter()
non_stationary = []
pawn_x_knight = []
bishop_x_pawn = []
has_ep = 0
in_check = 0
is_mate = 0

for idx, br in enumerate(branches):
    b_post = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    if br["has_ep"]:
        has_ep += 1
    if b_post.is_check():
        in_check += 1
    if b_post.is_checkmate():
        is_mate += 1

    cap_uci = br["ply2_move"] if br["ply"] == 2 else br["ply1_move"]
    dst = c.parse_square(cap_uci[2:4])
    src = c.parse_square(cap_uci[0:2])
    dst_rank = c.square_rank(dst) + 1  # 1..8
    victim_info[(br["ply"], br["mover_type"], br["victim_type"], c.square_name(dst))] += 1

    if br["victim_type"] == "pawn":
        # ply=1: White moves, takes Black pawn (home rank 7)
        # ply=2: Black moves, takes White pawn (home rank 2)
        home_rank = 7 if br["ply"] == 1 else 2
        if dst_rank != home_rank:
            non_stationary.append((idx, br))
    if br["mover_type"] == "pawn":
        pawn_x_knight.append((idx, br))
    if br["mover_type"] == "bishop":
        bishop_x_pawn.append((idx, br))

print(f"\nhas_ep={has_ep}, in_check={in_check}, is_mate={is_mate}")
print(f"Non-stationary pawn victims: {len(non_stationary)}")
for idx, br in non_stationary[:15]:
    print("  NON-STAT:", br["shape"], br["row_idx"], br["tag"], br["first_from"]+br["first_to"], br["ply"], br["ply1_move"], br["ply2_move"], br["board_fen"])

print(f"\nPawn x Knight captures: {len(pawn_x_knight)}")
pxn_summary = Counter((tuple(br["shape"]), br["tag"], br["first_from"]+br["first_to"], br["ply1_move"]) for _, br in pawn_x_knight)
for k, v in sorted(pxn_summary.items()):
    print(f"  PxN {k}: {v}")

print(f"\nBishop x Pawn captures: {len(bishop_x_pawn)}")
bxp_summary = Counter((tuple(br["shape"]), br["tag"], br["first_from"]+br["first_to"], br["ply1_move"], br["ply2_move"]) for _, br in bishop_x_pawn)
for k, v in sorted(bxp_summary.items()):
    print(f"  BxP {k}: {v}")

print("\nVictim squares summary (top 40):")
for k, v in victim_info.most_common(40):
    print(f"  {k}: {v}")

# Check ply1_move distribution when ply == 2
ply1_for_2 = Counter(br["ply1_move"] for br in branches if br["ply"] == 2)
print("\nply1_move for ply=2 branches:", dict(ply1_for_2))

# Check first_capture distribution across all ABCD
first_caps = Counter((br["first_from"]+br["first_to"], br["tag"]) for br in branches)
print("\n(first_capture, tag) distribution:")
for k, v in sorted(first_caps.items()):
    print(f"  {k}: {v}")

# Check distinct rows[i] used in ABCD
used_rows = sorted({br["row_idx"] for br in branches})
print(f"\nDistinct rows[i] used in ABCD: {len(used_rows)} (out of 1075)")
