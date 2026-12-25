"""Fast diagnostic on a small slice of ABCD branches to see why any fail in Pass 1."""
import json
from pathlib import Path
import chess as c
from solve_all_abcd import load_remove_table, solve_placement

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
rem = load_remove_table()
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())

seen_bt = set()
fails = []
mg_only = []
ok = 0
for idx, br in enumerate(branches):
    bt = (br["board_fen"], br["turn"])
    if bt in seen_bt:
        continue
    seen_bt.add(bt)
    if len(seen_bt) > 60:
        break
    target = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
    target.castling_rights = br["castling_rights"]
    res = solve_placement(target, br, br["castling_rights"], rem)
    if 1 in res and 0 in res and res[1]["clock"] == 0 and res[0]["clock"] == 0:
        ok += 1
    elif 1 in res and 0 in res:
        mg_only.append((br, res))
    else:
        fails.append((br, res))

print(f"First 60 distinct placements: fide0={ok}, mg_clk>0={len(mg_only)}, open_mg={len(fails)}")
print("\nSample open_mg:")
for br, res in fails[:15]:
    print("  FAIL:", br["shape"], br["row_idx"], br["tag"], br["first_from"]+br["first_to"], br["ply"], br["ply1_move"], br["ply2_move"], br["mover_type"]+"x"+br["victim_type"], br["board_fen"], br["turn"], "found:", list(res.keys()))
print("\nSample mg_clk>0:")
for br, res in mg_only[:10]:
    print("  CLK>0:", br["shape"], br["row_idx"], br["tag"], br["first_from"]+br["first_to"], br["ply"], br["ply1_move"], br["ply2_move"], br["board_fen"], br["turn"], [(s, res[s]["clock"], res[s]["method"]) for s in (1, 0)])
