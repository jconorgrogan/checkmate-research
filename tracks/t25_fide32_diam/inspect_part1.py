#!/usr/bin/env python3
"""
Inspect ALL non-zero-excess rows in continuations.csv, triangle.csv, and next.csv:
1. Why did continuations.csv have 2,980 (True,2,1) and 212 (True,1,1)?
2. Why did next.csv have 250 non-zero-excess rows?
3. What exact moves are in alts for each category? Can we simply put the pawn move LAST
   (so clock_new == 0 == orig_c, i.e., ZERO EXCESS)?
"""
import csv
import pathlib
from collections import Counter
import chess

assert __debug__

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CC = BASE / "Checkmate-Castling"


def rights_mask(p: str) -> int:
    return sum(
        chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)]
        for a, q in enumerate(p)
        if q != "0"
    )


def main():
    with open(CC / "forced.csv") as f:
        forced = list(csv.reader(f))[1:]

    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    # Inspect sample rows of continuations.csv for (True, 1, 1) and (True, 2, 1)
    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]

    samples = {}
    c_21_types = Counter()
    c_11_types = Counter()
    for case_s, mv_s, alt_s in cont:
        if not alt_s:
            continue
        i = int(case_s)
        tag = forced[i][0]
        z = int(forced[i][1])
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN:
            continue
        a = b.copy(stack=False)
        a.push(mv)
        alts = alt_s.split()
        last_mv = chess.Move.from_uci(alts[-1])
        last_is_pawn = (a.piece_type_at(last_mv.to_square) == chess.PAWN)
        if last_is_pawn:
            continue
        if len(alts) == 1:
            c_11_types[(tag, chess.square_name(z), mv_s, alt_s)] += 1
            if "11" not in samples:
                samples["11"] = (i, tag, chess.square_name(z), b.fen(), mv_s, alts)
        else:
            prev = a.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            first_is_pawn = (prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN)
            c_21_types[(tag, chess.square_name(z), first_is_pawn, mv_s, alts[0], alts[1])] += 1
            if "21" not in samples:
                samples["21"] = (i, tag, chess.square_name(z), b.fen(), mv_s, alts)

    print("continuations.csv (True, 1, 1) total:", sum(c_11_types.values()))
    for k, v in c_11_types.most_common(15):
        print("  ", k, ":", v)
    print("Sample (True, 1, 1):", samples.get("11"))

    print("\ncontinuations.csv (True, 2, 1) total:", sum(c_21_types.values()))
    print("  All have first_is_pawn == True?", all(k[2] for k in c_21_types))
    for k, v in c_21_types.most_common(15):
        print("  ", k, ":", v)
    print("Sample (True, 2, 1):", samples.get("21"))

    # Inspect triangle.csv samples!
    with open(CC / "triangle.csv") as f:
        tri = list(csv.reader(f))
    print("\ntriangle.csv samples (first 5):")
    for row in tri[:5]:
        i = int(row[0])
        print(f"  case={i} tag={forced[i][0]} z={chess.square_name(int(forced[i][1]))} mv={row[1]} seq={row[2]} fen={forced[i][6]}")

    # Inspect next.csv non-zero-excess!
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set
    with open(CC / "next.csv") as f:
        next_rows = list(csv.reader(f))
    next_exc = []
    for r in next_rows:
        i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
        if (i, m_s) not in one_set or not alt_s:
            continue
        b = root_board(i)
        m_mv = chess.Move.from_uci(m_s)
        m_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
        b.push(m_mv)
        n_mv = chess.Move.from_uci(n_s)
        n_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
        orig_c = 0 if n_pawn else (1 if m_pawn else 2)
        b.push(n_mv)
        alts = alt_s.split()
        bm = b.mirror()
        last_mv = chess.Move.from_uci(alts[-1])
        last_is_pawn = (bm.piece_type_at(last_mv.to_square) == chess.PAWN)
        alt_tail = 0 if last_is_pawn else len(alts)
        if len(alts) == 2 and not last_is_pawn:
            prev = bm.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                alt_tail = 1
        zero_exc = (alt_tail == 0) or (len(alts) == 2 and alt_tail == 1 and orig_c >= 1)
        if not zero_exc:
            next_exc.append((i, forced[i][0], chess.square_name(int(forced[i][1])), m_s, n_s, orig_c, alts))
    print(f"\nnext.csv non-zero-excess total: {len(next_exc)}")
    by_orig_c = Counter(x[5] for x in next_exc)
    print("  By orig_c:", dict(by_orig_c))
    for x in next_exc[:10]:
        print("  ", x)


if __name__ == "__main__":
    main()
