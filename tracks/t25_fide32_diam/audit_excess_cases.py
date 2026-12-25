#!/usr/bin/env python3
"""
Inspect ALL non-zero-excess rows in:
  1. Checkmate-Castling/continuations.csv
  2. Checkmate-Castling/triangle.csv
  3. Checkmate-Castling/next.csv
  4. Checkmate-Starting-Order/certificates.csv
Specifically:
  - What pawn configurations occur when clock_new > clock_orig?
  - Are any of them quiet replies (so pawns are STILL a single-boundary config (z, E)),
    vs. pawn replies (two moved non-restricted pawns)?
  - For pawn replies in continuations/triangle/next with clock_new > 0:
    what exact pawn pairs (z, m) occur, and can we ALREADY reach them at clock_new == 0
    (or prove their exact quiet diameter)?
"""
import csv
import pathlib
from collections import Counter
import chess

assert __debug__

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CSO = BASE / "Checkmate-Starting-Order"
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

    # Check forced.csv pawn configs (tag, z, E)
    forced_z = Counter()
    for row in forced:
        forced_z[(row[0], chess.square_name(int(row[1])))] += 1
    print("forced.csv (465) by (tag, z):", dict(sorted(forced_z.items())))

    # Check continuations.csv
    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]

    cont_breakdown = Counter()
    cont_pawn_excess_pairs = Counter()
    for case_s, mv_s, alt_s in cont:
        if not alt_s:
            continue
        i = int(case_s)
        tag = forced[i][0]
        z = int(forced[i][1])
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        orig_is_pawn = (b.piece_type_at(mv.from_square) == chess.PAWN)
        a = b.copy(stack=False)
        a.push(mv)
        alts = alt_s.split()
        last_mv = chess.Move.from_uci(alts[-1])
        last_is_pawn = (a.piece_type_at(last_mv.to_square) == chess.PAWN)
        alt_tail = 0 if last_is_pawn else len(alts)
        if len(alts) == 2 and not last_is_pawn:
            prev = a.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                alt_tail = 1
        # Notice: if orig_is_pawn and last_is_pawn -> clock_new == 0 == orig_c (ZERO EXCESS!)
        # If not orig_is_pawn and last_is_pawn -> clock_new == 0 <= 1 (ZERO EXCESS!)
        # If not orig_is_pawn and alt_tail == 1 -> clock_new == 1 == orig_c (ZERO EXCESS!)
        # WAIT A SECOND!! CHECK THAT!!
        # When len(alts) == 2 and alts[0] is a PAWN move and alts[1] is a QUIET move:
        # clock_new AFTER alts is 1 (independent of precursor clock!!)!
        # If orig_is_pawn == False, then orig_c == 1, so clock_new == 1 == orig_c IS ZERO EXCESS!!
        zero_exc = (alt_tail == 0) or (not orig_is_pawn and alt_tail == 1 and len(alts) == 2)
        cont_breakdown[(orig_is_pawn, len(alts), alt_tail, zero_exc)] += 1
        if orig_is_pawn and not zero_exc:
            cont_pawn_excess_pairs[(tag, chess.square_name(z), mv_s, len(alts), alt_tail)] += 1

    print("\ncontinuations.csv (9,077 paired) breakdown (orig_is_pawn, len(alts), alt_tail, zero_exc):")
    for k, v in sorted(cont_breakdown.items()):
        print(f"  {k}: {v}")
    print(f"  -> Pawn-reply excess count (orig_c=0, new_c>0): {sum(cont_pawn_excess_pairs.values())}")
    print("  Top pawn-reply excess (tag, z, mv, len_alts, alt_tail):")
    for k, v in cont_pawn_excess_pairs.most_common(20):
        print(f"    {k}: {v}")

    # Check triangle.csv
    with open(CC / "triangle.csv") as f:
        tri = list(csv.reader(f))
    tri_types = Counter()
    for case_s, mv_s, seq_s in tri:
        i = int(case_s)
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        orig_is_pawn = (b.piece_type_at(mv.from_square) == chess.PAWN)
        tri_types[(forced[i][0], chess.square_name(int(forced[i][1])), mv_s, orig_is_pawn)] += 1
    print(f"\ntriangle.csv (198 rows): ALL orig_is_pawn? {all(k[3] for k in tri_types)}")
    print("  Unique (z, mv) in triangle.csv:", sorted(set((k[1], k[2]) for k in tri_types)))

    # Check next.csv for the 187 one_set
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set
    assert len(one_set) == 187
    one_m_types = Counter()
    for i, m_s in one_set:
        b = root_board(i)
        one_m_types[(b.piece_type_at(chess.Move.from_uci(m_s).from_square) == chess.PAWN, m_s)] += 1
    print("\n187 one_set moves m (is_pawn, mv):", dict(sorted(one_m_types.items())))

    next_breakdown = Counter()
    next_excess_details = Counter()
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s:
                continue
            tag = forced[i][0]
            z = int(forced[i][1])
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
            next_breakdown[(orig_c, len(alts), alt_tail, zero_exc)] += 1
            if not zero_exc:
                next_excess_details[(tag, chess.square_name(z), m_s, n_s, orig_c, len(alts), alt_tail)] += 1

    print("\nnext.csv (3,291 paired) breakdown (orig_c, len(alts), alt_tail, zero_exc):")
    for k, v in sorted(next_breakdown.items()):
        print(f"  {k}: {v}")
    print(f"  -> next.csv non-zero-excess count: {sum(next_excess_details.values())}")
    for k, v in next_excess_details.most_common(25):
        print(f"    {k}: {v}")


if __name__ == "__main__":
    main()
