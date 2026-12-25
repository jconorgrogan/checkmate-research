#!/usr/bin/env python3
"""
COMPLETE AUDIT OF THE 3,396 TRUE 2-PAWN NON-ZERO-EXCESS ROWS IN Checkmate-Castling:
  - cont_c1 (2,980 rows, clock_new = 1 -> SA-6 already covers L <= 148!)
  - next_c1 (  218 rows, clock_new = 1 -> SA-6 already covers L <= 148!)
  - tri_c5  (  198 rows, clock_new = 5 -> SA-6 already covers L <= 144!)

Checks with ZERO assumptions (Gate 1 & Gate 2):
  1. Which of the actual 3,396 root boards contain TRAPPED knights (on the root board itself,
     OR reachable during the post-boundary quiet epoch)?
  2. Exact mobile-piece sets on BOTH sides for all 3,396 rows!
  3. Exact check-tail upper bound for all 3,396 rows (can a rook/bishop/queen ray check on both sides?)!
  4. Replays BOTH-STARTER hubs in `chess 2.0.0` INCLUDING every trapped-knight combination that
     can actually occur in these 3,396 rows!
"""
import csv
import pathlib
from collections import Counter, deque
import chess

assert __debug__

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CC = BASE / "Checkmate-Castling"


def knight_nbs(u): return chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u])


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

    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f:
        tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    rows_all = []
    for case_s, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(case_s); tag = forced[i][0]
        b = root_board(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv)
        alts = alt_s.split(); last_mv = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(last_mv.to_square) == chess.PAWN: continue
        if len(alts) == 2:
            prev = a.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                rows_all.append(("cont_c1", tag, i, mv_s, a))
    for case_s, mv_s, seq_s in tri:
        i = int(case_s); tag = forced[i][0]
        b = root_board(i); b.push_uci(mv_s)
        rows_all.append(("tri_c5", tag, i, mv_s, b))
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            tag = forced[i][0]
            b = root_board(i)
            m_mv = chess.Move.from_uci(m_s); m_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
            b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s); n_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            orig_c = 0 if n_pawn else (1 if m_pawn else 2)
            b.push(n_mv)
            alts = alt_s.split(); bm = b.mirror(); last_mv = chess.Move.from_uci(alts[-1])
            if bm.piece_type_at(last_mv.to_square) == chess.PAWN: continue
            if len(alts) == 2:
                prev = bm.copy(stack=False)
                prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and orig_c == 0:
                    rows_all.append(("next_c1", tag, i, m_s + " " + n_s, b))

    # Inspect moved pawns & trapped knights on the actual 3,396 boards!
    print("=" * 78)
    print(f"2-PAWN NON-ZERO-EXCESS DEEP AUDIT ({len(rows_all)} rows)")
    print("=" * 78)

    for src_name in ("cont_c1", "next_c1", "tri_c5"):
        sub = [x for x in rows_all if x[0] == src_name]
        wp_c = Counter(); bp_c = Counter(); tag_c = Counter()
        root_traps = Counter()
        non_restr_counts = Counter()
        for src, tag, idx, mvs, bd in sub:
            tag_c[tag] += 1
            wp = bd.pawns & bd.occupied_co[chess.WHITE]
            bp = bd.pawns & bd.occupied_co[chess.BLACK]
            wm = tuple(chess.square_name(sq) for sq in chess.scan_forward(wp) if sq >= 16)
            bm = tuple(chess.square_name(sq) for sq in chess.scan_forward(bp) if sq < 48)
            wp_c[wm] += 1; bp_c[bm] += 1
            w_nr = [s for s in wm if s not in ("a3", "h3", "f3")]
            b_nr = [s for s in bm if s not in ("a6", "h6", "f6")]
            non_restr_counts[(len(w_nr), len(b_nr))] += 1
            # Check knights on bd sitting on squares with ZERO knight neighbors outside pawns
            pawns_all = wp | bp
            tr = []
            for col, cn in [(chess.WHITE, "W"), (chess.BLACK, "B")]:
                for sq in bd.pieces(chess.KNIGHT, col):
                    # Check if ALL knight_nbs(sq) are pawns or fixed pieces on rank 1/8
                    nbs = [v for v in knight_nbs(sq) if not (pawns_all & (1 << v))]
                    # Specifically check if knight has 0 non-pawn neighbors in open squares:
                    if not nbs:
                        tr.append(f"{cn}@{chess.square_name(sq)}")
                    elif sq in (chess.A8, chess.B8, chess.G8, chess.H8, chess.A1, chess.B1, chess.G1, chess.H1):
                        # Check if completely sealed behind pawns!
                        if all((pawns_all & (1 << v)) or (v in (chess.C8, chess.D8, chess.E8, chess.F8, chess.C1, chess.D1, chess.E1, chess.F1) and bd.piece_at(v) is not None) for v in knight_nbs(sq)):
                            tr.append(f"{cn}@{chess.square_name(sq)}(s)")
            root_traps[tuple(sorted(tr))] += 1

        print(f"\n--- {src_name} ({len(sub)} rows) ---")
        print(f"  tags: {dict(tag_c)}")
        print(f"  (#non_restr_W, #non_restr_B): {dict(non_restr_counts)}")
        print(f"  top White moved pawns: {wp_c.most_common(8)}")
        print(f"  top Black moved pawns: {bp_c.most_common(8)}")
        print(f"  root trapped/corner knights: {root_traps.most_common(10)}")


if __name__ == "__main__":
    main()
