#!/usr/bin/env python3
"""
Repair clock excesses across w5ucorner (14 groups, 6,565 witnesses),
w5again (435 endpoints), w5cap (104 branches), and Checkmate-32 triangle.csv (198 rows).
"""
import ast
import pathlib
import sys
from collections import Counter
import chess

assert __debug__

BASE31 = pathlib.Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality"
)
sys.path.insert(0, str(BASE31 / "s5"))
sys.path.insert(0, str(BASE31 / "w5ucorner"))

from inspect5 import parse
from routes import key, stage, run
import reverse as w5u_rev


def repair_w5ucorner():
    print("=" * 72)
    print("REPAIRING CLOCK EXCESSES IN w5ucorner (14 groups, 6,565 witnesses)")
    print("=" * 72)
    wdir = BASE31 / "w5ucorner"
    groups = sorted(x.name[:-11] for x in wdir.glob("*.relay.cert"))

    total = 0
    orig_zero = 0
    repaired_zero = 0
    still_excess = Counter()
    repaired_rows = []

    for g in groups:
        tag = g.split(".")[0]
        for kind in ("relay", "reverse"):
            for line in (wdir / f"{g}.{kind}.cert").read_text().splitlines():
                total += 1
                parent_line, second, seed_s, sol_s = ast.literal_eval(line)
                parts = parent_line.split()
                parent_tok = " ".join(parts[:5])
                first = parts[5]
                actual = [first] + ([second] if second is not None else [])
                pb = parse(parent_tok)
                pb.halfmove_clock = 0
                for u in actual:
                    pb.push_uci(u)
                orig_c = pb.halfmove_clock
                target = pb

                sb = parse(seed_s)
                sb.halfmove_clock = 0
                sol_mvs = [chess.Move.from_uci(u) for u in sol_s.split()]
                had_reset = False
                for m in sol_mvs:
                    if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN:
                        had_reset = True
                    sb.push(m)
                if had_reset and sb.halfmove_clock <= orig_c:
                    orig_zero += 1
                    continue

                # Try to find a replacement ending in a pawn move (clock=0) or [pawn_mv, quiet] if orig_c>=1!
                found = None
                side = not target.turn
                pawn_cands = []
                for sq in chess.scan_forward(target.pawns & target.occupied_co[side]):
                    step = 8 if side else -8
                    src1 = sq - step
                    if 8 <= src1 < 56 and not target.piece_at(src1):
                        q = stage(target, sq, src1)
                        q.turn = side
                        q.ep_square = None
                        mv = chess.Move(src1, sq)
                        if not q.was_into_check() and q.is_legal(mv) and run(q, [mv], target):
                            pawn_cands.append((q, mv))
                        src2 = src1 - step
                        if src2 // 8 == (1 if side else 6) and not target.piece_at(src2):
                            q2 = stage(target, sq, src2)
                            q2.turn = side
                            q2.ep_square = None
                            mv2 = chess.Move(src2, sq)
                            if not q2.was_into_check() and q2.is_legal(mv2) and run(q2, [mv2], target):
                                pawn_cands.append((q2, mv2))

                # Depth 1
                for q, mv in pawn_cands:
                    tok = w5u_rev.paired(q, tag)
                    if tok is not None:
                        found = (tok, (mv,))
                        break
                # Depth 2
                if found is None:
                    for q, mv in pawn_cands:
                        for q2, m2 in w5u_rev.pred(q):
                            tok = w5u_rev.paired(q2, tag)
                            if tok is not None:
                                found = (tok, (m2, mv))
                                break
                        if found:
                            break
                # Depth 3
                if found is None:
                    for q, mv in pawn_cands:
                        for q2, m2 in w5u_rev.pred(q):
                            for q3, m3 in w5u_rev.pred(q2):
                                tok = w5u_rev.paired(q3, tag)
                                if tok is not None:
                                    found = (tok, (m3, m2, mv))
                                    break
                            if found:
                                break
                        if found:
                            break
                # If orig_c >= 1: check [..., pawn_mv, quiet_mv] up to depth 3
                if found is None and orig_c >= 1:
                    for q1, m1 in w5u_rev.pred(target):
                        for q2, m2 in w5u_rev.pred(q1):
                            if q2.piece_type_at(m2.from_square) != chess.PAWN:
                                continue
                            tok = w5u_rev.paired(q2, tag)
                            if tok is not None:
                                found = (tok, (m2, m1))
                                break
                            for q3, m3 in w5u_rev.pred(q2):
                                tok = w5u_rev.paired(q3, tag)
                                if tok is not None:
                                    found = (tok, (m3, m2, m1))
                                    break
                            if found:
                                break
                        if found:
                            break

                if found is not None:
                    tok, seq = found
                    sb2 = parse(tok)
                    sb2.halfmove_clock = 0
                    for m in seq:
                        sb2.push(m)
                    assert key(sb2) == key(target)
                    assert sb2.halfmove_clock <= orig_c
                    repaired_zero += 1
                    repaired_rows.append((g, kind, parent_line, second, tok, " ".join(m.uci() for m in seq), orig_c, sb2.halfmove_clock))
                else:
                    still_excess[(kind, len(actual), orig_c, had_reset, sb.halfmove_clock)] += 1

    print(f"Total w5ucorner witnesses: {total}")
    print(f"  Originally zero-excess: {orig_zero}")
    print(f"  REPAIRED to zero-excess: +{repaired_zero} -> TOTAL = {orig_zero + repaired_zero} / {total} ({100*(orig_zero+repaired_zero)/total:.2f}%)")
    print(f"  Remaining non-zero-excess: {sum(still_excess.values())}")
    for k, v in sorted(still_excess.items()):
        print(f"    {k}: {v}")
    out_p = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift/w5ucorner_zero_excess_repairs.txt")
    with open(out_p, "w") as f:
        for r in repaired_rows:
            f.write(repr(r) + "\n")
    print(f"  Saved {repaired_zero} repaired witnesses to {out_p}")


if __name__ == "__main__":
    repair_w5ucorner()
