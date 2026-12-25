#!/usr/bin/env python3
"""
1. Analyze & repair clock excesses in Checkmate-31-Equality (w5c3/joins.cert & w5ucorner/*.cert).
2. Audit all graph depth/clock properties of Checkmate-30-Proof (W_0(30) = B_0(30)) & Checkmate-31-Proof.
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
sys.path.insert(0, str(BASE31 / "w5c3"))

from inspect5 import parse
from routes import key, banned, stage, run, rev
import close as w5c3_close


def repair_w5c3():
    print("=" * 72)
    print("1. REPAIRING CLOCK EXCESSES IN w5c3/joins.cert (7,314 witnesses)")
    print("=" * 72)
    lines = (BASE31 / "w5c3" / "joins.cert").read_text().splitlines()
    # Focus on all rows where clock_new > orig_c OR no reset in route!
    orig_zero_excess = 0
    repaired_to_zero = 0
    still_excess = Counter()
    repaired_certs = []

    for line in lines:
        parent_s, actual_t, seed_s, route_s = ast.literal_eval(line)
        tag = parent_s.split()[0]
        pb = parse(parent_s)
        pb.halfmove_clock = 0
        for u in actual_t:
            pb.push_uci(u)
        orig_c = pb.halfmove_clock
        target = pb

        sb = parse(seed_s)
        sb.halfmove_clock = 0
        route_mvs = [chess.Move.from_uci(u) for u in route_s.split()]
        had_reset = False
        for m in route_mvs:
            if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN:
                had_reset = True
            sb.push(m)
        if had_reset and sb.halfmove_clock <= orig_c:
            orig_zero_excess += 1
            repaired_certs.append((parent_s, actual_t, seed_s, route_s, orig_c, sb.halfmove_clock, "original"))
            continue

        # Try to find a replacement seed + route ending in a PAWN MOVE (or having tail_clock <= orig_c with a reset)!
        # Strategy A: Retract 1 PAWN move from target (if target's last mover can have a pawn move retracted)
        # Wait: if orig_c == 0, the last mover (not target.turn) JUST moved a pawn, so retracting a pawn move
        # gives a state `q` with turn = not target.turn!
        # Check if `q` is directly paired (1-move route = [pawn_move], clock=0!),
        # OR retract 1 pawn move -> q, then search 1-3 quiet moves back to a paired seed `s'`!
        # Wait: if route ends with that pawn move, ANY route ending with a pawn move resets clock to 0!!
        found = None
        side = not target.turn
        # Candidate last pawn moves reaching target:
        pawn_last_cands = []
        for sq in chess.scan_forward(target.pawns & target.occupied_co[side]):
            step = 8 if side else -8
            src1 = sq - step
            if 8 <= src1 < 56 and not target.piece_at(src1):
                q = stage(target, sq, src1)
                q.turn = side
                q.ep_square = None
                mv = chess.Move(src1, sq)
                if not q.was_into_check() and q.is_legal(mv) and run(q, [mv], target):
                    pawn_last_cands.append((q, mv))
                src2 = src1 - step
                if src2 // 8 == (1 if side else 6) and not target.piece_at(src2):
                    q2 = stage(target, sq, src2)
                    q2.turn = side
                    q2.ep_square = None
                    mv2 = chess.Move(src2, sq)
                    if not q2.was_into_check() and q2.is_legal(mv2) and run(q2, [mv2], target):
                        pawn_last_cands.append((q2, mv2))

        # Depth 1 (just [pawn_mv] from paired seed!)
        for q, mv in pawn_last_cands:
            tok = w5c3_close.paired(q, tag)
            if tok is not None:
                found = (tok, (mv,))
                break

        # Depth 2 (1 move before pawn_mv from paired seed!)
        if found is None:
            for q, mv in pawn_last_cands:
                for q2, m2 in w5c3_close.predecessors(q):
                    if q2.castling_rights != w5c3_close.RIGHTS[tag]:
                        continue
                    tok = w5c3_close.paired(q2, tag)
                    if tok is not None:
                        found = (tok, (m2, mv))
                        break
                if found:
                    break

        # Depth 3 (2 moves before pawn_mv from paired seed — e.g. split double push or knight restore!)
        if found is None:
            for q, mv in pawn_last_cands:
                # Only explore up to 80 predecessors to stay super fast
                for q2, m2 in w5c3_close.predecessors(q):
                    if q2.castling_rights != w5c3_close.RIGHTS[tag]:
                        continue
                    for q3, m3 in w5c3_close.predecessors(q2):
                        if q3.castling_rights != w5c3_close.RIGHTS[tag]:
                            continue
                        tok = w5c3_close.paired(q3, tag)
                        if tok is not None:
                            found = (tok, (m3, m2, mv))
                            break
                    if found:
                        break
                if found:
                    break

        # Also if orig_c >= 1, check if ANY 2-move route ending in [pawn_mv, quiet_mv] exists!
        if found is None and orig_c >= 1:
            for q1, m1 in w5c3_close.predecessors(target):
                if q1.castling_rights != w5c3_close.RIGHTS[tag]:
                    continue
                for q2, m2 in w5c3_close.predecessors(q1):
                    if q2.castling_rights != w5c3_close.RIGHTS[tag]:
                        continue
                    if q2.piece_type_at(m2.from_square) != chess.PAWN:
                        continue
                    tok = w5c3_close.paired(q2, tag)
                    if tok is not None:
                        found = (tok, (m2, m1))
                        break
                    for q3, m3 in w5c3_close.predecessors(q2):
                        if q3.castling_rights != w5c3_close.RIGHTS[tag]:
                            continue
                        tok = w5c3_close.paired(q3, tag)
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
            repaired_to_zero += 1
            repaired_certs.append((parent_s, actual_t, tok, " ".join(m.uci() for m in seq), orig_c, sb2.halfmove_clock, "repaired"))
        else:
            still_excess[(len(actual_t), orig_c, had_reset, sb.halfmove_clock, actual_t[-1])] += 1

    print(f"Originally zero-excess: {orig_zero_excess} / {len(lines)}")
    print(f"REPAIRED to zero-excess: +{repaired_to_zero} -> TOTAL ZERO-EXCESS = {orig_zero_excess + repaired_to_zero} / {len(lines)} ({100*(orig_zero_excess+repaired_to_zero)/len(lines):.2f}%)")
    print(f"Remaining non-zero-excess: {sum(still_excess.values())}")
    # Group remaining by (depth, orig_c, had_reset, old_tail)
    agg = Counter()
    for (d, oc, hr, ot, last_m), cnt in still_excess.items():
        agg[(d, oc, hr, ot)] += cnt
    print("  Remaining breakdown (depth, orig_c, had_reset, old_tail):", dict(sorted(agg.items())))
    print("  Top last moves in remaining:", Counter({lm: sum(v for k, v in still_excess.items() if k[4] == lm) for lm in set(k[4] for k in still_excess)}).most_common(12))

    # Save repaired w5c3 cert
    out_p = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift/w5c3_zero_excess_repairs.txt")
    with open(out_p, "w") as f:
        for row in repaired_certs:
            if row[6] == "repaired":
                f.write(repr(row[:4]) + "\n")
    print(f"  Saved {repaired_to_zero} repaired w5c3 witnesses to {out_p}")


def audit_30p_and_31p_cpp_depths():
    print("\n" + "=" * 72)
    print("2. CHECKING BFS / CLOSURE DEPTH TRACKING IN 31p & 30p C++ FILES")
    print("=" * 72)
    root = BASE31 / "Checkmate-Four-Diagonals"
    for cpp in sorted(root.rglob("*.cpp")):
        txt = cpp.read_text(errors="ignore")
        has_bfs_depth = ("depth" in txt or "dep" in txt or "dist" in txt)
        has_while = ("while(" in txt or "while (" in txt)
        rel = cpp.relative_to(root)
        print(f"  {str(rel):65s} has_depth={str(has_bfs_depth):5s} has_while={str(has_while):5s} lines={len(txt.splitlines())}")


if __name__ == "__main__":
    repair_w5c3()
    audit_30p_and_31p_cpp_depths()
