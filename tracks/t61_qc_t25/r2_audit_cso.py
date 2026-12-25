#!/usr/bin/env python3
"""Audit ALL a5/h5 rows in CSO/certificates.csv (both upper_first & lower_first!)."""
import csv
from collections import Counter
import chess

CSV_PATH = "/Users/computer/checkmate-work/tracks/t11_audit_pairing/kd_run/prior/Checkmate-32-Proof/Checkmate-Starting-Order/certificates.csv"

with open(CSV_PATH) as f:
    rows = list(csv.DictReader(f))

print(f"Total rows in certificates.csv: {len(rows)}")
pawn_counts = Counter(int(r["pawn"]) for r in rows)
print("Pawn distribution:", sorted((chess.square_name(k), k, v) for k, v in pawn_counts.items()))

ah5_rows = [r for r in rows if int(r["pawn"]) in (chess.A5, chess.H5)]
print(f"\nTotal a5/h5 rows in certificates.csv: {len(ah5_rows)}")

summary = Counter()
uncovered = []
max_clk_all = 0
max_clk_by_side = Counter()
ra7_rh7_rows = 0

for idx, r in enumerate(ah5_rows):
    z = int(r["pawn"])
    cfg = int(r["configuration"])
    for side_col, starter in [("upper_first", chess.BLACK), ("lower_first", chess.WHITE)]:
        b = chess.Board()
        b.turn = starter
        for u in r[side_col].strip().split():
            m = chess.Move.from_uci(u)
            assert m in b.legal_moves, f"Illegal {u} in row {idx} {side_col}"
            b.push(m)
        max_clk_all = max(max_clk_all, b.halfmove_clock)
        max_clk_by_side[side_col] = max(max_clk_by_side[side_col], b.halfmove_clock)
        bp_cur = set(b.pieces(chess.PAWN, chess.BLACK)) - set(chess.SquareSet(chess.BB_RANK_7))
        wp_cur = set(b.pieces(chess.PAWN, chess.WHITE)) - set(chess.SquareSet(chess.BB_RANK_2))
        em = 0
        if z != chess.A5 and chess.A6 in bp_cur: em |= 1
        if z != chess.H5 and chess.H6 in bp_cur: em |= 2
        if chess.F6 in bp_cur: em |= 4
        if chess.A3 in wp_cur: em |= 8
        if chess.H3 in wp_cur: em |= 16
        if chess.F3 in wp_cur: em |= 32
        exp_bp = {z} | ({chess.A6} if em&1 else set()) | ({chess.H6} if em&2 else set()) | ({chess.F6} if em&4 else set())
        exp_wp = ({chess.A3} if em&8 else set()) | ({chess.H3} if em&16 else set()) | ({chess.F3} if em&32 else set())
        assert bp_cur == exp_bp and wp_cur == exp_wp, f"Unexpected pawns row {idx}: {bp_cur} {wp_cur}"
        # Check castling rights at end of certificate:
        cr = b.castling_rights
        u_cr = (1 if (cr & chess.BB_A8) else 0) | (2 if (cr & chess.BB_H8) else 0)
        l_cr = (1 if (cr & chess.BB_A1) else 0) | (2 if (cr & chess.BB_H1) else 0)
        # Check Ra7/Rh7!
        if side_col == "upper_first" and ((b.piece_at(chess.A7) == chess.Piece(chess.ROOK, chess.BLACK)) or (b.piece_at(chess.H7) == chess.Piece(chess.ROOK, chess.BLACK))):
            ra7_rh7_rows += 1
        # Traps:
        p_g1 = b.piece_at(chess.G1)
        p_g8 = b.piece_at(chess.G8)
        g1_st = "NONE"
        if (em & 48) == 48: g1_st = p_g1.symbol() if p_g1 else "EMPTY"
        elif em & 16: g1_st = "n" if (p_g1 and p_g1.symbol() == "n") else "FREE"
        g8_st = "N" if ((em & 2) and p_g8 and p_g8.symbol() == "N") else "FREE"
        key = (chess.square_name(z), u_cr, l_cr, em, g1_st, g8_st, b.halfmove_clock)
        summary[(chess.square_name(z), u_cr, l_cr, em, g1_st, g8_st)] += 1
        # Check coverage in SA-25's exact_ah5_complete (70 u_tag=0 + 8 CSO_LOCK):
        # NOTE: u_cr is the castling rights REMAINING after certificate:
        #   0 -> u_tag=0 (neither black castle right preserved)
        #   1 -> u_tag=1 (Ra8 preserved, q)
        #   2 -> u_tag=2 (Rh8 preserved, k)
        #   3 -> both kq preserved!
        covered = False
        if (em & 4) == 0:
            if u_cr == 0:
                covered = True
            elif u_cr == 2 and z == chess.A5 and em in (0, 16, 24) and g8_st == "FREE":
                covered = True
            elif u_cr == 1 and z == chess.H5 and em in (0, 16, 24) and g8_st == "FREE":
                covered = True
            elif em == 0 and z == chess.A5 and u_cr == 1:
                covered = True
        if not covered:
            uncovered.append((idx, side_col, cfg, key, b.fen()))

print(f"Max halfmove_clock across all 800 replays: {max_clk_all}, by_side={dict(max_clk_by_side)}, Ra7/Rh7 rows (upper_first)={ra7_rh7_rows}")
print("\nUnique (z, u_cr, l_cr, em, g1_st, g8_st) classes (counting 2 games/row):")
for k, v in sorted(summary.items()):
    print(f"  {k}: {v}")
print(f"\nUNCOVERED replays: {len(uncovered)}")
for x in uncovered[:20]:
    print("  UNCOVERED:", x)
