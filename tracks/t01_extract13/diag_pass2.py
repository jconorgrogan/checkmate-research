"""Trace the exact step where each of the 6 remaining open_mg categories gets stuck."""
import json
from pathlib import Path
import chess as c
from solve_pass2 import load_remove_table, extract_goals_v2, open_knight_origins, _run_staged_v2, get_parity_cycles_v2

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
p2 = json.loads((OUT_DIR / "pass2_witnesses.json").read_text())
rem = load_remove_table()

open_list = [(i, branches[i], p2[str(i)]) for i in range(len(branches)) if not ("1" in p2[str(i)] and "0" in p2[str(i)])]

# Print 1 example of each distinct failure pattern!
wanted = [
    ("c8h3", lambda b, r: b["ply2_move"] == "c8h3"),
    ("g6e7", lambda b, r: b["ply1_move"] == "g6e7"),
    ("b6d7", lambda b, r: b["ply1_move"] == "b6d7"),
    ("tag21_h1f2", lambda b, r: b["tag"] == "21" and b["ply2_move"] == "h1f2"),
    ("a1c2_fail", lambda b, r: b["ply2_move"] == "a1c2"),
    ("g1f3_1sided", lambda b, r: b["ply2_move"] == "g1f3"),
    ("c2b3_1sided", lambda b, r: b["ply1_move"] == "c2b3"),
    ("a2b3_1sided", lambda b, r: b["ply1_move"] == "a2b3"),
]

for name, pred in wanted:
    item = next(((i, b, r) for i, b, r in open_list if pred(b, r)), None)
    if not item:
        print(f"=== {name}: NONE ===")
        continue
    i, br, res = item
    print(f"\n=== {name}: idx={i} row={br['row_idx']} tag={br['tag']} {br['first_from']+br['first_to']} p1={br['ply1_move']} p2={br['ply2_move']} cr={br['castling_xfen']} ===")
    print(f"  fen: {br['board_fen']} {br['turn']}  existing_starters={list(res.keys())}")
    target = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    # Print ALL open_mg sharing this pattern
    cnt = sum(1 for _, b, r in open_list if pred(b, r))
    print(f"  count in open_mg: {cnt}")
    if name == "a1c2_fail":
        for _, b, _ in open_list:
            if b["ply2_move"] == "a1c2":
                print(f"    a1c2: row={b['row_idx']} tag={b['tag']} {b['first_from']+b['first_to']} p1={b['ply1_move']} {b['board_fen']}")
    if name == "tag21_h1f2":
        for _, b, _ in open_list:
            if b["tag"] == "21" and b["ply"] == 2:
                print(f"    tag21: row={b['row_idx']} {b['first_from']+b['first_to']} p1={b['ply1_move']} p2={b['ply2_move']} {b['board_fen']}")
