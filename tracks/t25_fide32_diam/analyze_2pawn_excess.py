#!/usr/bin/env python3
"""
1. Run SA-6's verify_f3_exact.py logic and print the EXACT boards where its greedy unwinder stalled,
   so we see every real geometric deadlock pattern with zero guesswork.
2. Check how many of the non-zero-excess pawn-reply rows in continuations.csv (3,192),
   triangle.csv (198), and next.csv (230) are IMMEDIATELY repairable to clock_new == 0
   (or check what exact 2-pawn configs remain!).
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


def analyze_2pawn_excess():
    with open(CC / "forced.csv") as f:
        forced = list(csv.reader(f))[1:]

    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    # Analyze the exact pawn configurations (u_tag, l_tag, pawn_squares) of ALL non-zero-excess rows in:
    # - continuations.csv (orig_is_pawn == True)
    # - triangle.csv (198 rows)
    # - next.csv (orig_c == 0)
    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f:
        tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    pawn_configs_2p = Counter()
    max_clock_2p = Counter()

    # continuations.csv
    for case_s, mv_s, alt_s in cont:
        if not alt_s:
            continue
        i = int(case_s)
        tag = forced[i][0]
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN:
            continue
        a = b.copy(stack=False)
        a.push(mv)
        alts = alt_s.split()
        last_mv = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(last_mv.to_square) == chess.PAWN:
            continue  # already clock_new == 0!
        # Compute clock_new type
        if len(alts) == 2:
            prev = a.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            c_tag = "c=1" if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN else "c<=35"
        else:
            c_tag = "c<=35(len1)"
        # Extract moved pawns vs start
        p_key = (tag, a.pawns & a.occupied_co[chess.WHITE], a.pawns & a.occupied_co[chess.BLACK])
        pawn_configs_2p[("cont", c_tag, p_key)] += 1
        max_clock_2p[("cont", c_tag)] += 1

    # triangle.csv
    for case_s, mv_s, seq_s in tri:
        i = int(case_s)
        tag = forced[i][0]
        b = root_board(i)
        b.push_uci(mv_s)
        p_key = (tag, b.pawns & b.occupied_co[chess.WHITE], b.pawns & b.occupied_co[chess.BLACK])
        pawn_configs_2p[("tri", "c=5", p_key)] += 1
        max_clock_2p[("tri", "c=5")] += 1

    # next.csv
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s:
                continue
            tag = forced[i][0]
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
            if bm.piece_type_at(last_mv.to_square) == chess.PAWN:
                continue
            if len(alts) == 2:
                prev = bm.copy(stack=False)
                prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                first_p = (prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN)
                if first_p and orig_c >= 1:
                    continue  # zero excess!
                c_tag = "c=1" if first_p else "c<=36"
            else:
                c_tag = "c<=36(len1)"
            p_key = (tag, b.pawns & b.occupied_co[chess.WHITE], b.pawns & b.occupied_co[chess.BLACK])
            pawn_configs_2p[("next", c_tag, p_key)] += 1
            max_clock_2p[("next", c_tag)] += 1

    print("Non-zero-excess 2-pawn/reply summary:", dict(sorted(max_clock_2p.items())))
    uniq_p = set(k[2] for k in pawn_configs_2p)
    print(f"Total DISTINCT (tag, white_pawns, black_pawns) configs across ALL non-zero-excess cont/tri/next rows: {len(uniq_p)}")

    # Print breakdown of the 212 cont (len1) and 32 next (c<=36) rows!
    print("\nBreakdown of cont c<=35(len1) — wait: what IS mv in those 212 rows?!")
    # In those 212 rows, mv was a2a3, h2h3, f2f3 — WHICH ARE RESTRICTED PAWN STEPS!!
    # So the board STILL HAS ONLY ONE NON-RESTRICTED PAWN (it IS already one of our 4,720 single-boundary configs)!!
    c11_mvs = Counter()
    for case_s, mv_s, alt_s in cont:
        if not alt_s:
            continue
        i = int(case_s)
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN:
            continue
        a = b.copy(stack=False)
        a.push(mv)
        alts = alt_s.split()
        if len(alts) == 1 and a.piece_type_at(chess.Move.from_uci(alts[-1]).to_square) != chess.PAWN:
            c11_mvs[(forced[i][0], chess.square_name(int(forced[i][1])), mv_s)] += 1
    print("  cont c<=35(len1) unique (tag, z, mv):", sorted(c11_mvs.items()))

    # Check ALL next c<=36 rows!
    print("\nALL 32 next c<=36 rows:")
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s:
                continue
            tag = forced[i][0]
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
            if bm.piece_type_at(last_mv.to_square) == chess.PAWN:
                continue
            prev = bm.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            first_p = len(alts) == 2 and (prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN)
            if not first_p:
                print(f"  case={i} tag={tag} z={chess.square_name(int(forced[i][1]))} m={m_s} n={n_s} orig_c={orig_c} alts={alts}")


if __name__ == "__main__":
    analyze_2pawn_excess()
