"""Quick diagnostic on the exact failure reasons of the 480 open_mg and 213 mg_clk>0 cases."""
import json
from collections import Counter
from pathlib import Path
import chess as c
from solve_all_abcd import load_remove_table, extract_goals, get_parity_cycles, try_plan

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
p1 = json.loads((OUT_DIR / "pass1_witnesses.json").read_text())

open_mg = [(i, branches[i], p1[str(i)]) for i in range(len(branches)) if not ("1" in p1[str(i)] and "0" in p1[str(i)])]
mg_only = [(i, branches[i], p1[str(i)]) for i in range(len(branches)) if ("1" in p1[str(i)] and "0" in p1[str(i)]) and not (p1[str(i)]["1"]["clock"] == 0 and p1[str(i)]["0"]["clock"] == 0)]

print(f"open_mg: {len(open_mg)}, mg_clk>0: {len(mg_only)}")

# Categorize ALL 480 open_mg cleanly!
cats = Counter()
samples = {}
for i, br, res in open_mg:
    cap = br["ply2_move"] if br["ply"] == 2 else br["ply1_move"]
    b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    cat = (br["first_from"]+br["first_to"], br["ply"], br["mover_type"]+"x"+br["victim_type"], cap, b.is_check(), ("1" in res, "0" in res))
    cats[cat] += 1
    if cat not in samples:
        samples[cat] = (i, br, res)

print("\n=== ALL OPEN_MG CATEGORIES ===")
for cat, cnt in cats.most_common():
    i, br, res = samples[cat]
    print(f"  {cnt:3d}x {cat}  ex: row={br['row_idx']} tag={br['tag']} p1={br['ply1_move']} p2={br['ply2_move']} fen={br['board_fen']} {br['turn']}")

# Also categorize ALL 213 mg_clk>0 cleanly!
cats2 = Counter()
samples2 = {}
for i, br, res in mg_only:
    cap = br["ply2_move"] if br["ply"] == 2 else br["ply1_move"]
    b = c.Board(br["board_fen"] + " " + br["turn"] + " " + br["castling_xfen"] + " - 0 1")
    cat = (br["first_from"]+br["first_to"], br["tag"], br["ply"], br["mover_type"]+"x"+br["victim_type"], cap[2:4], b.is_check(), (res["1"]["clock"] == 0, res["0"]["clock"] == 0))
    cats2[cat] += 1
    if cat not in samples2:
        samples2[cat] = (i, br, res)

print("\n=== ALL MG_CLK>0 CATEGORIES (top 30) ===")
for cat, cnt in cats2.most_common(30):
    i, br, res = samples2[cat]
    print(f"  {cnt:3d}x {cat}  ex: row={br['row_idx']} fen={br['board_fen']} {br['turn']} clks=({res['1']['clock']},{res['0']['clock']})")
