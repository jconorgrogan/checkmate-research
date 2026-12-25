"""Trace why 4 specific open_mg samples failed (takes < 0.2s)."""
import json
from pathlib import Path
import chess as c
from solve_all_abcd import load_remove_table, extract_goals, get_parity_cycles, _run_staged_quiet

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())

targets = [
    ("g1f3", lambda b: b["row_idx"] == 0 and b["ply2_move"] == "g1f3"),
    ("a1c2", lambda b: b["row_idx"] == 216 and b["ply2_move"] == "a1c2"),
    ("c8h3", lambda b: b["row_idx"] == 131 and b["ply2_move"] == "c8h3"),
    ("c2b3", lambda b: b["row_idx"] == 300 and b["ply1_move"] == "c2b3"),
    ("a2b3", lambda b: b["row_idx"] == 234 and b["ply1_move"] == "a2b3"),
]

for name, pred in targets:
    br = next(b for b in branches if pred(b))
    print(f"\n=== {name}: row={br['row_idx']} tag={br['tag']} {br['first_from']+br['first_to']} p1={br['ply1_move']} p2={br['ply2_move']} ===")
    print("  target:", br["board_fen"], br["turn"], br["castling_xfen"])
    target = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    first_from = c.parse_square(br["first_from"])
    first_to = c.parse_square(br["first_to"])
    cap_uci = br["ply2_move"] if br["ply"] == 2 else br["ply1_move"]
    cap_from = c.parse_square(cap_uci[:2])
    cap_to = c.parse_square(cap_uci[2:4])
    base = c.Board()

    # Check S3 pre!
    if br["mover_type"] == "pawn":
        pre = target.copy(stack=False)
        pre.set_piece_at(cap_from, pre.remove_piece_at(cap_to))
        pre.set_piece_at(cap_to, c.Piece(c.KNIGHT, c.BLACK))
        pre.turn = c.WHITE
    elif br["mover_type"] == "bishop":
        pre = target.copy(stack=False)
        pre.set_piece_at(c.C8, pre.remove_piece_at(cap_to))
        pre.set_piece_at(cap_to, c.Piece(c.PAWN, c.WHITE))
        pre.turn = c.BLACK
    else:
        pre = target.copy(stack=False)
        orig = cap_from
        if orig == c.A1: orig = c.D4
        if orig == c.G1: orig = c.D4
        pre.set_piece_at(orig, pre.remove_piece_at(cap_to))
        pre.set_piece_at(cap_to, c.Piece(c.PAWN, c.WHITE))
        pre.turn = c.BLACK

    print("  pre:", pre.board_fen(), "turn=", pre.turn, "valid=", pre.is_valid(), "check=", pre.is_check())
    ec = (first_from, first_to, c.WHITE, c.BLACK)
    goals = extract_goals(base, pre, early_cap=ec)
    print("  goals:", goals)
    if goals:
        wp, bp, wr, brk, wkd, bkd = goals
        for s in (True, False):
            seq = _run_staged_quiet(base, pre, c.Move(cap_from if br["mover_type"] in ("pawn","bishop") else orig, cap_to), br["castling_rights"], s, wp, bp, wr, brk, (c.B1, c.G1), tuple(wkd), (c.B8, c.G8), tuple(bkd), early_cap=ec)
            print(f"    direct s={s}: {'OK len='+str(len(seq)) if seq else 'FAIL'}")
