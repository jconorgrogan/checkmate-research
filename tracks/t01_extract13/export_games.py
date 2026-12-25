"""Export all raw (starter, white_first_uci) witness games from p4, t2, v4, and witnesses_abd
into a single flat, metadata-free CSV table `t01_games.csv` for zero-trust replay verification.
"""
import csv
import json
from pathlib import Path

assert __debug__, "Must run Python without -O"

OUT = Path("/Users/computer/checkmate-work/tracks/t01_extract13")


def collect_tree_games(node, s, games):
    if not isinstance(node, dict):
        return
    for key in ("witness", "node_witness"):
        w = node.get(key)
        if isinstance(w, dict) and "white_first_uci" in w:
            games.add((int(s), w["white_first_uci"]))
    ch = node.get("children")
    if isinstance(ch, dict):
        for sub in ch.values():
            collect_tree_games(sub, s, games)
    elif isinstance(ch, list):
        for sub in ch:
            collect_tree_games(sub, s, games)


def main():
    p4 = json.load(open(OUT / "pass4_witnesses.json"))
    t2 = json.load(open(OUT / "trees_d2_results.json"))
    f73 = json.load(open(OUT / "fide_73_results.json"))
    v4 = json.load(open(OUT / "vampires_v4_results.json"))
    abd = json.load(open(OUT / "witnesses_abd.json"))

    games = set()

    # 1. pass4 Depth-0 witnesses
    for rec in p4.values():
        for s in ("0", "1"):
            w = rec.get(s)
            if isinstance(w, dict) and "white_first_uci" in w:
                games.add((int(s), w["white_first_uci"]))

    # 2. trees_d2_results (Depth-1 FIDE trees for non-vampires)
    for idx, rec in t2.items():
        if idx in v4:
            continue
        for s, tr in rec.get("trees", {}).items():
            collect_tree_games(tr, s, games)

    # 2b. fide_73_results (exact FIDE Depth<=3 closure for all 87 non-vampire clock>0 branches)
    for idx, rec in f73.items():
        collect_tree_games(rec, rec["needed_starter"], games)

    # 3. vampires_v4_results (all 45 Depth<=3 FIDE vampire trees)
    for idx, rec in v4.items():
        collect_tree_games(rec["tree"], rec["needed_starter"], games)

    # 4. Flagship (a, b, d) full geometric mask witnesses
    for rec in abd.values():
        for s, w in rec.get("games", {}).items():
            if isinstance(w, dict) and "white_first_uci" in w:
                games.add((int(s), w["white_first_uci"]))

    sorted_games = sorted(games)
    out_csv = OUT / "t01_games.csv"
    with open(out_csv, "w", newline="") as f:
        wr = csv.writer(f)
        wr.writerow(["starter", "white_first_uci"])
        for s, uci in sorted_games:
            wr.writerow([s, uci])

    print(f"Exported {len(sorted_games):,} unique raw games to {out_csv} ({out_csv.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
