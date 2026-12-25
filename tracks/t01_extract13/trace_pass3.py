"""0.2s trace on g6e7, b6d7, f2f3 c8h3, and S5 c2b3."""
import json
from pathlib import Path
import chess as c
from solve_pass3 import load_remove_table, extract_goals_v3, _run_staged_v3, open_knight_origins

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
rem = load_remove_table()

# 1. Inspect row=370 (g6e7) and row=679 (b6d7)
for r_id, move_str in [(370, "g6e7"), (679, "b6d7")]:
    br = next(b for b in branches if b["row_idx"] == r_id and b["ply1_move"] == move_str)
    print(f"\n=== row={r_id} {move_str}: tag={br['tag']} {br['first_from']+br['first_to']} cr={br['castling_xfen']} ===")
    print("  parent:", br["parent_fen"])
    print("  target:", br["board_fen"], br["turn"])
    target = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    # Notice: in parent_fen, White's knight was on g6 (or b6)!
    # Wait: in target, what pieces moved?
    base = c.Board()
    victim_sq = c.parse_square(move_str[2:4])
    orig = c.parse_square(move_str[:2])
    pre = target.copy(stack=False)
    pre.set_piece_at(orig, pre.remove_piece_at(victim_sq))
    pre.set_piece_at(victim_sq, c.Piece(c.PAWN, c.BLACK))
    pre.turn = c.WHITE
    ec = (c.parse_square(br["first_from"]), c.parse_square(br["first_to"]), c.WHITE, c.BLACK)
    goals = extract_goals_v3(base, pre, early_cap=ec)
    print("  S3 pre:", pre.board_fen(), "goals:", goals)
    # Wait: in row=370: r1bqkbrn/1pppNppp/8/1p6/8/7P/PPPPPPPR/R1BQKBn1
    # Black has knight on h8 AND knight on g1!
    # Look at h8: how does a Black knight enter h8? ONLY FROM g6 or f7! f7 has a Black pawn, so ONLY FROM g6!
    # Look at White's orig: g6! Wait: f5/d5/c6 can ALSO take e7!
    print("  open origins for", c.square_name(victim_sq), ":", [c.square_name(s) for s in open_knight_origins(target, victim_sq, orig)])

# 2. Inspect row=136 (f2f3 c8h3)
br = next(b for b in branches if b["row_idx"] == 136 and b["ply2_move"] == "c8h3")
print(f"\n=== row=136 f2f3 c8h3: tag={br['tag']} cr={br['castling_xfen']} ===")
print("  target:", br["board_fen"], br["turn"])
target = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
pre = target.copy(stack=False)
pre.set_piece_at(c.D7, pre.remove_piece_at(c.H3))
pre.set_piece_at(c.H3, c.Piece(c.PAWN, c.WHITE))
pre.turn = c.BLACK
ec = (c.D7, c.C6, c.WHITE, c.BLACK)
goals = extract_goals_v3(c.Board(), pre, early_cap=ec)
print("  Bd7xh3 pre:", pre.board_fen(), "goals:", goals)

# 3. Inspect row=226 (c2b3) S5
br = next(b for b in branches if b["row_idx"] == 226 and b["ply1_move"] == "c2b3")
print(f"\n=== row=226 c2b3 S5: tag={br['tag']} cr={br['castling_xfen']} ===")
target = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
pre = target.copy(stack=False)
pre.set_piece_at(c.C2, pre.remove_piece_at(c.D1))
pre.set_piece_at(c.B7, pre.remove_piece_at(c.A6))
pre.set_piece_at(c.A6, c.Piece(c.KNIGHT, c.WHITE))
pre.turn = c.BLACK
ec = (c.C2, c.B3, c.BLACK, c.WHITE)
goals = extract_goals_v3(c.Board(), pre, early_cap=ec)
print("  S5 pre:", pre.board_fen(), "goals:", goals)
