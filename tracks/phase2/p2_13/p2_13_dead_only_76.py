#!/usr/bin/env python3
"""
P2-13 Prize B: Exact Dead-Only (76 arrays) cage-frame & tau_board fixed-point parity analysis
(including ALL subsets of dead immobile pieces, checking which subsets stay bipartite and
counting exact rank-1 states with K_W not in {a1, h1}!).
"""
from __future__ import annotations

import json
from collections import Counter, deque
from pathlib import Path
import chess


def bfs_r1_subset(rank: str, dead_files: set[int]) -> tuple[bool, int, int]:
    """
    Remove knights AND dead_files from rank 1. Run exact rank-1 BFS.
    Returns (is_bipartite, total_r1_boards, r1_boards_with_K_not_corner).
    """
    start = tuple("." if (ch == "N" or f in dead_files) else ch for f, ch in enumerate(rank))
    q = deque([(start, 0)])
    vis = {(start, 0)}
    while q:
        st, par = q.popleft()
        for f in range(8):
            pc = st[f]
            if pc in (".", "B"): continue
            if pc == "K":
                for df in (-1, 1):
                    nf = f + df
                    if 0 <= nf <= 7 and st[nf] == ".":
                        lst = list(st); lst[f], lst[nf] = ".", "K"
                        key = (tuple(lst), par ^ 1)
                        if key == (start, 1):
                            return False, 0, 0
                        if key not in vis:
                            vis.add(key); q.append(key)
            elif pc in ("R", "Q"):
                for df in (-1, 1):
                    nf = f + df
                    while 0 <= nf <= 7 and st[nf] == ".":
                        lst = list(st); lst[f], lst[nf] = ".", pc
                        key = (tuple(lst), par ^ 1)
                        if key == (start, 1):
                            return False, 0, 0
                        if key not in vis:
                            vis.add(key); q.append(key)
                        nf += df
    boards = {st for (st, _) in vis}
    nc = sum(1 for st in boards if st[0] != "K" and st[7] != "K")
    return True, len(boards), nc


def main():
    d = json.loads(Path("p2_13_prize_b_zero_fsafe0.json").read_text())
    dead_only = [r for r in d["details"] if r["immobile_safe_dead"] and not r["safe_caps"]]
    print(f"Analyzing ALL {len(dead_only)} DEAD-ONLY arrays (all subsets of immobile dead pieces)...")

    mod2_dist = Counter()
    summary_rows = []
    for r in dead_only:
        pid = r["pid"]
        rk = r["rank"]
        immob_fs = [chess.FILE_NAMES.index(x["file"]) for x in r["immobile_safe_dead"]]
        k = len(immob_fs)
        # Check all 2^k subsets of immob_fs: a subset S stays in C_0 iff every proper subset stays bipartite
        # AND every piece in S was immobile prior to capture (note: killing one piece in a disjoint component
        # never makes another component's immobile piece mobile; check all subsets S where S is bipartite
        # and each x in S is immobile in S\{x}!).
        tot_sym_frames = 0
        tot_sym_nc = 0
        sub_info = []
        for mask in range(1 << k):
            S = {immob_fs[i] for i in range(k) if (mask >> i) & 1}
            bip, nb, nc = bfs_r1_subset(rk, S)
            if not bip:
                continue
            # Also check reachability: can S be reached via a chain of immobile captures?
            # For each x in S, check if x was immobile when S\{x} was dead (no empty neighbor in x's interval!)
            if len(S) >= 2:
                # Check if at least one ordering keeps each piece immobile before capture
                ok_order = False
                for last_x in S:
                    prev = S - {last_x}
                    pbip, _, _ = bfs_r1_subset(rk, prev)
                    if pbip:
                        # Was last_x mobile in prev? Check if its bishop-separated interval contains any empty square (N or prev)!
                        # Check left/right from last_x stopping at 'B' not in prev
                        mob = False
                        for dstep in (-1, 1):
                            ff = last_x + dstep
                            while 0 <= ff <= 7:
                                if rk[ff] == "B" and ff not in prev:
                                    break
                                if rk[ff] == "N" or ff in prev:
                                    mob = True
                                    break
                                ff += dstep
                        if not mob:
                            ok_order = True
                            break
                if not ok_order:
                    continue
            tot_sym_frames += nb
            tot_sym_nc += nc
            sub_info.append((sorted(chess.FILE_NAMES[f] for f in S), nb, nc))
        m2 = tot_sym_nc % 2
        mod2_dist[m2] += 1
        summary_rows.append({
            "pid": pid, "rank": rk, "tot_sym_frames": tot_sym_frames,
            "tot_sym_nc": tot_sym_nc, "pred_mod2": m2, "subsets": sub_info,
        })

    print(f"DEAD-ONLY ({len(dead_only)} arrays) predicted tau_board mod-2 parity: {dict(mod2_dist)}")
    # Group by structure
    grp = Counter((r["tot_sym_frames"], r["tot_sym_nc"], r["pred_mod2"], tuple((len(s[0]), s[1], s[2]) for s in r["subsets"])) for r in summary_rows)
    for k, v in sorted(grp.items()):
        print(f"  count={v:2d}  tot_frames={k[0]:2d}  tot_nc={k[1]:2d}  mod2={k[2]}  subsets={k[3]}")

    # Print sample odd and even arrays (incl. #397, #493, #24, #28)
    print("\nNotable DEAD-ONLY arrays:")
    for r in summary_rows:
        if r["pid"] in (6, 24, 28, 397, 493, 760, 568) or r["pred_mod2"] == 1:
            print(f"  #{r['pid']:3d} {r['rank']}  tot_frames={r['tot_sym_frames']}  tot_nc={r['tot_sym_nc']}  mod2={r['pred_mod2']}  subsets={r['subsets']}")

    Path("p2_13_dead_only_76.json").write_text(json.dumps(summary_rows, indent=2))


if __name__ == "__main__":
    main()
