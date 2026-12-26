#!/usr/bin/env python3
"""
Deduplicate ALL 25,802 extracted post-D nb=5 exits into exact unique canonical targets
(board_fen, turn, req_cr, ep) -> `postd_targets_19227.txt` + full exit-to-target index map!
"""
assert __debug__, "Must run WITHOUT -O!"
from pathlib import Path
import chess as c

P5 = Path("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4")

def main():
    files = ["exits_py.txt", "exits_t48_b2.txt", "exits_t48_3c.txt", "exits_t48_3e.txt"]
    uniq = {}
    targets = []
    tot_rows = 0
    for fn in files:
        for line in (P5 / fn).read_text().splitlines():
            if not line.strip(): continue
            tot_rows += 1
            p = line.split("|")
            lbl = p[0]
            nb, lp, bm, tm, qm, ws, bs, req, acr, inchk, has_ep = map(int, p[1:12])
            mv, ctx, fen_b, fen_a = p[12], p[13], p[14], p[15]
            assert nb == 5 and lp >= 11 and (acr & req) == req and has_ep == 0
            b = c.Board(fen_a)
            assert b.occupied.bit_count() == 29 and b.ep_square is None
            k = (b.board_fen(), 'w' if b.turn else 'b', acr)
            if k not in uniq:
                tid = len(targets)
                uniq[k] = tid
                targets.append((tid, lbl, lp, acr, inchk, mv, ctx, b.board_fen(), 'w' if b.turn else 'b'))

    assert tot_rows == 25802, tot_rows
    assert len(targets) == 19227, len(targets)

    out_lines = []
    for tid, lbl, lp, acr, inchk, mv, ctx, bfen, turn_s in targets:
        out_lines.append(f"{tid}|{lbl}|{lp}|{acr}|{inchk}|{mv}|{ctx}|{bfen}|{turn_s}")
    (P5 / "postd_targets_19227.txt").write_text("\n".join(out_lines) + "\n")
    n511 = sum(1 for t in targets if t[2] == 11)
    n512 = sum(1 for t in targets if t[2] == 12)
    n513 = sum(1 for t in targets if t[2] == 13)
    print(f"Wrote {len(targets):,} unique post-D nb=5 targets (511={n511:,}, 512={n512:,}, 513={n513:,}) covering all {tot_rows:,} raw exits!")

if __name__ == "__main__":
    main()
