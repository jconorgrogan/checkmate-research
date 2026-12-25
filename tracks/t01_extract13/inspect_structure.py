"""Inspect exact piece configurations across all 2,159 ABCD branches to design an exact universal planner."""
import json
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())

print("=== 1. ALL 44 PAWN x KNIGHT BRANCHES ===")
for br in branches:
    if br["mover_type"] == "pawn":
        print(f"  shape={tuple(br['shape'])} row={br['row_idx']:4d} tag={br['tag']} {br['first_from']+br['first_to']} {br['ply1_move']} cr={br['castling_xfen']:4s} {br['board_fen']} {br['turn']}")

print("\n=== 2. SAMPLE BISHOP x PAWN BRANCHES (first 10 of 45) ===")
cnt = 0
for br in branches:
    if br["mover_type"] == "bishop":
        if cnt < 10:
            print(f"  shape={tuple(br['shape'])} row={br['row_idx']:4d} tag={br['tag']} {br['first_from']+br['first_to']} {br['ply1_move']} {br['ply2_move']} cr={br['castling_xfen']:4s} {br['board_fen']} {br['turn']}")
        cnt += 1

print("\n=== 3. IN-CHECK BRANCHES BREAKDOWN ===")
chk = Counter()
for br in branches:
    b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    if b.is_check():
        cap = br["ply2_move"] if br["ply"] == 2 else br["ply1_move"]
        chk[(br["ply"], br["mover_type"], br["victim_type"], cap[2:4], tuple(br["shape"]))] += 1
for k, v in chk.most_common(30):
    print(f"  CHECK {k}: {v}")

print("\n=== 4. NON-PAWN PIECE LOCATIONS ACROSS ALL 2159 BRANCHES ===")
# Check if bishops, queens, kings are ALWAYS on home squares (except the 45 Bc8->h3)!
non_home = Counter()
home = c.Board()
for br in branches:
    b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    for pt in (c.BISHOP, c.QUEEN, c.KING):
        for col in (c.WHITE, c.BLACK):
            if b.pieces_mask(pt, col) != home.pieces_mask(pt, col):
                non_home[(c.piece_name(pt), col, br["mover_type"])] += 1
    # Check rook squares
print("Non-home bishops/queens/kings:", dict(non_home))

rook_sq = Counter()
for br in branches:
    b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    for col in (c.WHITE, c.BLACK):
        for sq in b.pieces(c.ROOK, col):
            rook_sq[(col, c.square_name(sq))] += 1
print("Rook squares:", dict(sorted(rook_sq.items())))

knight_sq = Counter()
for br in branches:
    b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    for col in (c.WHITE, c.BLACK):
        for sq in b.pieces(c.KNIGHT, col):
            knight_sq[(col, c.square_name(sq))] += 1
print("Knight squares:", dict(sorted(knight_sq.items())))

# Check for ply=1 knight x pawn: how many have a White pawn off rank 2 (e.g. a3/f3/h3)?
p1_wp = Counter()
for br in branches:
    if br["ply"] == 1 and br["mover_type"] == "knight":
        b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
        moved_wp = tuple(sorted(c.square_name(s) for s in b.pieces(c.PAWN, c.WHITE) if c.square_rank(s) != 1))
        has_a2_rook = bool(b.piece_at(c.A2) == c.Piece(c.ROOK, c.WHITE))
        has_h2_rook = bool(b.piece_at(c.H2) == c.Piece(c.ROOK, c.WHITE))
        cap = br["ply1_move"]
        p1_wp[(moved_wp, has_a2_rook, has_h2_rook, cap[2:4], b.is_check())] += 1
print("\n=== 5. PLY=1 KNIGHTxPAWN: WHITE MOVED PAWNS & ROOKS ===")
for k, v in p1_wp.most_common(30):
    print(f"  {k}: {v}")
