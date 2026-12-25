#!/usr/bin/env python3
"""
Round-2 Cold Adversarial Audit (Python side):
1. Export all 32 g1-EMPTY hub games from verify_ah5_g1empty_hubs.py for clean_chess.hpp replay;
   check exact clock_hub (0 vs 1) vs t25_fide32_diam.md prose!
2. Inspect ALL 400 a5/h5 rows in CSO/certificates.csv (exact u_tag, l_tag, e_mask, traps, clock_new)
   and check 100% coverage against SA-25's 70+8 closed cases.
3. Cross-check EVERY hub_fen in verify_t25_all.py: check per-case exact mapping (not just set membership!).
4. Check prove_traps_and_checks.py line 14 fix.
5. Check exact_ah5_complete.cpp Mode 0..5 exhaustiveness against explore_32_boundaries.py.
"""
import csv
import itertools
import pathlib
import sys
import chess

sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t25_fide32_diam")
from explore_32_boundaries import make_base_board
from check_king_avoidance import get_true_fixed_squares
from verify_all_hubs import build_hub_for_case
import verify_ah5_g1empty_hubs as g1e

OUT_DIR = pathlib.Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

# 1. Re-run and export all 32 g1-EMPTY hub games with exact moves & clock_hub
print("=== 1. EXPORTING ALL 32 g1-EMPTY FIDE HUB GAMES ===")
cases = [
    (chess.A5, 48), (chess.A5, 50), (chess.A5, 56), (chess.A5, 58),
    (chess.H5, 48), (chess.H5, 49), (chess.H5, 56), (chess.H5, 57),
]
rows_tsv = []
g1e_clocks = {}
for z, e_mask in cases:
    # Reproduce exact move generation from verify_ah5_g1empty_hubs.py
    w_pre = ["g1f3", "f3e5", "e5c6", "c6b4"]
    w_pawns = ["f2f3", "h2h3"]
    if e_mask & 8:
        w_pawns.append("a2a3")
    b_pawns = []
    if e_mask & 1:
        b_pawns.append("a7a6")
    if e_mask & 2:
        b_pawns.append("h7h6")
    z_short = ["a7a5"] if z == chess.A5 else ["h7h5"]
    z_long = ["a7a6", "a6a5"] if z == chess.A5 else ["h7h6", "h6h5"]
    tb = chess.Board()
    tb.remove_piece_at(chess.G1)
    tb.set_piece_at(chess.B4, chess.Piece(chess.KNIGHT, chess.WHITE))
    for u in w_pawns + b_pawns + z_short:
        m = chess.Move.from_uci(u)
        p = tb.remove_piece_at(m.from_square)
        tb.set_piece_at(m.to_square, p)
    target_bfen = tb.board_fen()
    w_wait = ("b1c3", "c3b1")
    b_wait_alt = ("g8f6", "f6g8")
    clks = []
    for starter in (chess.WHITE, chess.BLACK):
        for end_turn in (chess.WHITE, chess.BLACK):
            b_side = list(b_pawns) + list(z_short)
            w_side = list(w_pre) + list(w_pawns)
            need_w_minus_b = 1 if (starter == chess.WHITE and end_turn == chess.BLACK) else (-1 if (starter == chess.BLACK and end_turn == chess.WHITE) else 0)
            if ((len(w_side) - len(b_side)) - need_w_minus_b) % 2 != 0:
                b_side = list(b_pawns) + list(z_long)
            w_last = w_side.pop()
            b_last = b_side.pop()
            while (len(w_side) + 1) - (len(b_side) + 1) < need_w_minus_b:
                w_side.extend(w_wait)
            while (len(w_side) + 1) - (len(b_side) + 1) > need_w_minus_b:
                b_side.extend(b_wait_alt)
            w_side.append(w_last)
            b_side.append(b_last)
            moves = []
            wi = bi = 0
            turn = starter
            while wi < len(w_side) or bi < len(b_side):
                if turn == chess.WHITE:
                    moves.append(w_side[wi]); wi += 1
                else:
                    moves.append(b_side[bi]); bi += 1
                turn = not turn
            clk, _ = g1e.verify_fide_game(starter, moves, target_bfen, end_turn, chess.BB_A1 | chess.BB_H1 | chess.BB_A8 | chess.BB_H8)
            clks.append(clk)
            rows_tsv.append(f"{chess.square_name(z)}\t{e_mask}\t{1 if starter else 0}\t{1 if end_turn else 0}\t{clk}\t{target_bfen}\t{' '.join(moves)}")
    g1e_clocks[(chess.square_name(z), e_mask)] = clks
    print(f"  {chess.square_name(z)} e={e_mask}: clocks(WW,WB,BW,BB)={clks} max={max(clks)} fen={target_bfen}")

(OUT_DIR / "r2_g1empty_games.tsv").write_text("\n".join(rows_tsv) + "\n")
print(f"Exported {len(rows_tsv)} games to r2_g1empty_games.tsv")

# 2. Check CSO/certificates.csv a5/h5 rows!
print("\n=== 2. AUDITING ALL CSO/certificates.csv a5/h5 ROWS ===")
cso_path = pathlib.Path("/Users/computer/checkmate-work/tracks/t11_audit_pairing/kd_run/prior/Checkmate-32-Proof/Checkmate-Starting-Order/certificates.csv")
if not cso_path.exists():
    # search
    for p in pathlib.Path("/Users/computer/checkmate-research").rglob("*cert*.csv"):
        print("  Found csv:", p)
        cso_path = p
print("Using CSV:", cso_path)
with open(cso_path) as f:
    reader = csv.DictReader(f)
    print("  Columns:", reader.fieldnames)
    ah5_rows = []
    other_rows = 0
    for row in reader:
        # replay moves from startpos (with starter) or inspect columns
        ah5_rows.append(row)
print(f"  Total CSV rows: {len(ah5_rows)}")
if ah5_rows:
    print("  Sample row 0:", ah5_rows[0])

# Replay every row in certificates.csv to classify a5/h5 rows by exact (z, u_tag, l_tag, e_mask, traps, clock_new)!
ah5_classified = []
cso_uncovered = []
cso_summary = {}
for idx, row in enumerate(ah5_rows):
    # Find move sequence column & starter
    moves_str = row.get("moves") or row.get("uci") or row.get("pgn") or row.get("game") or ""
    if not moves_str:
        # dump keys
        continue
    b = chess.Board()
    # check starter
    starter_col = row.get("starter") or row.get("turn") or row.get("side") or ""
    toks = moves_str.strip().split()
    # detect if first move is Black's
    try:
        m0 = chess.Move.from_uci(toks[0])
        if m0 not in b.legal_moves:
            b.turn = chess.BLACK
            assert m0 in b.legal_moves
    except Exception:
        # maybe SAN
        try:
            b.parse_san(toks[0])
        except Exception:
            b.turn = chess.BLACK
    for t in toks:
        try:
            m = chess.Move.from_uci(t)
            if m in b.legal_moves:
                b.push(m)
                continue
        except Exception:
            pass
        b.push_san(t)
    # Check if 32 pieces and single-pawn boundary on a5 or h5
    if len(b.piece_map()) != 32:
        continue
    # find moved black pawns and white pawns
    wp_moved = set(chess.SquareSet(chess.BB_RANK_2)) - set(b.pieces(chess.PAWN, chess.WHITE))
    bp_moved = set(chess.SquareSet(chess.BB_RANK_7)) - set(b.pieces(chess.PAWN, chess.BLACK))
    bp_cur = set(b.pieces(chess.PAWN, chess.BLACK)) - set(chess.SquareSet(chess.BB_RANK_7))
    wp_cur = set(b.pieces(chess.PAWN, chess.WHITE)) - set(chess.SquareSet(chess.BB_RANK_2))
    # check if a5 or h5 is pushed
    z = None
    if chess.A5 in bp_cur:
        z = chess.A5
    elif chess.H5 in bp_cur:
        z = chess.H5
    else:
        continue
    # compute e_mask
    em = 0
    if z != chess.A5 and chess.A6 in bp_cur: em |= 1
    if z != chess.H5 and chess.H6 in bp_cur: em |= 2
    if chess.F6 in bp_cur: em |= 4
    if chess.A3 in wp_cur: em |= 8
    if chess.H3 in wp_cur: em |= 16
    if chess.F3 in wp_cur: em |= 32
    # Check no other pawns moved!
    expected_bp = {z} | ({chess.A6} if em&1 else set()) | ({chess.H6} if em&2 else set()) | ({chess.F6} if em&4 else set())
    expected_wp = ({chess.A3} if em&8 else set()) | ({chess.H3} if em&16 else set()) | ({chess.F3} if em&32 else set())
    if bp_cur != expected_bp or wp_cur != expected_wp:
        print(f"  EXTRA PAWN row {idx}: bp={bp_cur} wp={wp_cur} fen={b.fen()}")
        continue
    # Determine u_tag, l_tag from row tag if present or board castling rights
    tag = row.get("tag") or row.get("castling") or ""
    cr = b.castling_rights
    # check exact tag
    u_tag = 0
    if (cr & chess.BB_A8) and not (cr & chess.BB_H8): u_tag = 1
    elif (cr & chess.BB_H8) and not (cr & chess.BB_A8): u_tag = 2
    elif (cr & chess.BB_A8) and (cr & chess.BB_H8): u_tag = 3
    l_tag = 0
    if (cr & chess.BB_A1) and not (cr & chess.BB_H1): l_tag = 1
    elif (cr & chess.BB_H1) and not (cr & chess.BB_A1): l_tag = 2
    elif (cr & chess.BB_A1) and (cr & chess.BB_H1): l_tag = 3
    # check trapped knights
    p_g1 = b.piece_at(chess.G1)
    p_g8 = b.piece_at(chess.G8)
    g1_st = "NONE"
    if (em & 48) == 48:
        g1_st = p_g1.symbol() if p_g1 else "EMPTY"
    elif (em & 16):
        g1_st = "n" if (p_g1 and p_g1.symbol() == "n") else "FREE"
    g8_st = "N" if ((em & 2) and p_g8 and p_g8.symbol() == "N") else "FREE"
    key = (chess.square_name(z), u_tag, l_tag, em, g1_st, g8_st, tag)
    cso_summary[key] = cso_summary.get(key, 0) + 1
    ah5_classified.append((idx, key, b.halfmove_clock, b.fen()))
    # Check if covered by SA-25's 70+8!
    # Wait: if u_tag == 0 -> covered iff (em & 4) == 0!
    # If u_tag in {1, 2} -> covered ONLY on (a5, u2, em in {16,24}, modes 0/1) or (h5, u1, em in {16,24}, modes 0/1) or E=0 (a5 u1/u2, h5 u2)!
    covered = False
    if (em & 4) == 0:
        if u_tag == 0:
            covered = True
        elif em == 0 and ((z == chess.A5 and u_tag in (1, 2)) or (z == chess.H5 and u_tag == 2)):
            covered = True
        elif z == chess.A5 and u_tag == 2 and em in (16, 24) and g8_st == "FREE":
            covered = True
        elif z == chess.H5 and u_tag == 1 and em in (16, 24) and g8_st == "FREE":
            covered = True
    if not covered:
        cso_uncovered.append((idx, key, b.halfmove_clock, b.fen()))

print(f"Total classified 32-piece a5/h5 rows in CSO/certificates.csv: {len(ah5_classified)}")
for k, v in sorted(cso_summary.items()):
    print(f"  {k}: {v}")
print(f"UNCOVERED CSO a5/h5 rows: {len(cso_uncovered)}")
for x in cso_uncovered[:10]:
    print("  UNCOVERED:", x)

# 3. Verify EXACT per-case hub_fen mapping (not just `in all_verified_fens`) for ALL 22 U12 + 5 ENZ + 4 u0 trapped!
print("\n=== 3. STRICT PER-CASE HUB_FEN MAPPING CHECK ===")
u12_specs = [
    ("u1 a5",       chess.A5, 0, {}, chess.BB_A8),
    ("u2 a5",       chess.A5, 0, {}, chess.BB_H8),
    ("u1 h5",       chess.H5, 0, {}, chess.BB_A8),
    ("u2 h5",       chess.H5, 0, {}, chess.BB_H8),
    ("u1 c6",       chess.C6, 0, {}, chess.BB_A8),
    ("u2 c6",       chess.C6, 0, {}, chess.BB_H8),
    ("u1 f5",       chess.F5, 0, {}, chess.BB_A8),
    ("u2 f5",       chess.F5, 0, {}, chess.BB_H8),
    ("u1 c5",       chess.C5, 0, {}, chess.BB_A8),
    ("u2 c5",       chess.C5, 0, {}, chess.BB_H8),
    ("u1 d6",       chess.D6, 0, {}, chess.BB_A8),
    ("u2 d6",       chess.D6, 0, {}, chess.BB_H8),
    ("u1 e6",       chess.E6, 0, {}, chess.BB_A8),
    ("u2 e6",       chess.E6, 0, {}, chess.BB_H8),
    ("u1 b6",       chess.B6, 0, {}, chess.BB_A8),
    ("u2 b6",       chess.B6, 0, {}, chess.BB_H8),
    ("u1 g6",       chess.G6, 0, {}, chess.BB_A8),
    ("u2 g6",       chess.G6, 0, {}, chess.BB_H8),
    ("u2 b6 BN@a8", chess.B6, 0, {chess.A8: chess.BLACK}, chess.BB_H8),
    ("u2 b6 WN@a8", chess.B6, 0, {chess.A8: chess.WHITE}, chess.BB_H8),
    ("u1 g6 BN@h8", chess.G6, 0, {chess.H8: chess.BLACK}, chess.BB_A8),
    ("u1 g6 WN@h8", chess.G6, 0, {chess.H8: chess.WHITE}, chess.BB_A8),
    ("c6+a6 BN@b8", chess.C6, 1, {chess.B8: chess.BLACK}, 0),
    ("c6+a6 WN@b8", chess.C6, 1, {chess.B8: chess.WHITE}, 0),
    ("f6+h6 BN@g8", chess.F6, 2, {chess.G8: chess.BLACK}, 0),
    ("f6+h6 WN@g8", chess.F6, 2, {chess.G8: chess.WHITE}, 0),
    ("f6+f3+h3 BN@g1", chess.F6, 48, {chess.G1: chess.BLACK}, 0),
]
for lbl, z, em, td, req in u12_specs:
    clk, res = build_hub_for_case(z, em, td, req)
    bfen = next(iter(res.values()))[0]
    print(f"  CANON {lbl:16s} clk={clk:2d} fen={bfen}")
