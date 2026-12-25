#!/usr/bin/env python3
"""
SA-26 Cold Adversarial Independent Verifier (Python chess==2.0.0)
Checks sequence_new.uci AND Impossible-History-New.pgn against EVERY
requirement of Retrograde-Depth.md lines 11-18 and extracted/Retrograde-Depth/verify.py.
"""
from collections import Counter
import hashlib
from pathlib import Path
import chess
import chess.pgn

BASE = Path("/Users/computer/checkmate-work/tracks/t10_depth_and_6p")
SEQ_PATH = BASE / "sequence_new.uci"
PGN_PATH = BASE / "Impossible-History-New.pgn"
CORNER_EX = Path(
    "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/"
    "Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/corner-exclusions.txt"
)

def main():
    assert __debug__, "Must run without -O!"
    assert chess.__version__ == "2.0.0", f"Expected chess 2.0.0, got {chess.__version__}"

    raw_bytes = SEQ_PATH.read_bytes()
    sha = hashlib.sha256(raw_bytes).hexdigest()
    lines = raw_bytes.decode("utf-8").splitlines()
    # Check no blank lines or whitespace artifacts
    for idx, ln in enumerate(lines):
        assert ln == ln.strip() and len(ln) > 0, f"Malformed line {idx}: {ln!r}"

    start_fen = lines[0]
    moves = lines[1:]
    print(f"File: {SEQ_PATH.name} | SHA256: {sha} | Moves: {len(moves)}")
    print(f"Start FEN: {start_fen}")

    b = chess.Board(start_fen)
    # Strict starting setup checks
    assert b.is_valid(), "Start board invalid!"
    assert b.turn == chess.WHITE, f"Start turn: {b.turn}"
    assert b.castling_rights == 0, f"Start castling rights: {b.castling_rights}"
    assert b.ep_square is None, f"Start ep square: {b.ep_square}"
    assert b.halfmove_clock == 0, f"Start halfmove_clock: {b.halfmove_clock}"
    assert b.fullmove_number == 1, f"Start fullmove_number: {b.fullmove_number}"
    assert not b.is_check(), "Start side to move is in check!"
    assert not b.was_into_check(), "Start opponent king is in check!"
    assert b.occupied.bit_count() == 32, f"Start pieces: {b.occupied.bit_count()}"

    # Exact standard 32-piece material check
    for color in (chess.WHITE, chess.BLACK):
        assert len(b.pieces(chess.KING, color)) == 1
        assert len(b.pieces(chess.QUEEN, color)) == 1
        assert len(b.pieces(chess.ROOK, color)) == 2
        assert len(b.pieces(chess.KNIGHT, color)) == 2
        bsqs = list(b.pieces(chess.BISHOP, color))
        assert len(bsqs) == 2
        assert {(chess.square_file(s) + chess.square_rank(s)) % 2 for s in bsqs} == {0, 1}
        psqs = b.pieces(chess.PAWN, color)
        assert len(psqs) == 8
        expected_rank = 1 if color == chess.WHITE else 6
        assert all(chess.square_rank(s) == expected_rank for s in psqs)
        assert {chess.square_file(s) for s in psqs} == set(range(8))

    seen_legal = Counter()
    seen_xfen = Counter()
    first_seen = {}
    cycle = None
    resets = 0
    noncap_pawn = 0
    caps = 0
    pawn_caps = 0
    ep_caps = 0
    castles = 0
    promos = 0
    switches = 0
    last_reset_side = None
    gap_hist = Counter()
    men32_plies = 0
    peak_clock = 0
    max_clock_pre_move = 0

    for ply, uci in enumerate(moves, 1):
        # 1. Validity & non-termination BEFORE move
        assert b.is_valid(), f"Invalid board before ply {ply}: {b.fen()}"
        out = b.outcome(claim_draw=False)
        assert out is None, f"Premature game over before ply {ply}: {out} | {b.fen()}"
        assert not b.is_checkmate(), f"Premature checkmate before ply {ply}"
        assert not b.is_stalemate(), f"Premature stalemate before ply {ply}"
        assert not b.is_insufficient_material(), f"Insufficient material before ply {ply}"
        assert not b.is_seventyfive_moves(), f"75-move draw before ply {ply}"
        assert not b.is_fivefold_repetition(), f"5-fold rep before ply {ply}"
        assert b.halfmove_clock <= 149, f"Clock {b.halfmove_clock} >= 150 before ply {ply}"
        max_clock_pre_move = max(max_clock_pre_move, b.halfmove_clock)

        # 2. Piece count & pawn constraints from Retrograde-Depth.md line 16
        for color in (chess.WHITE, chess.BLACK):
            assert (b.occupied_co[color]).bit_count() <= 16
            p_bb = b.pawns & b.occupied_co[color]
            assert p_bb.bit_count() <= 8
            assert (p_bb & (chess.BB_RANK_1 | chess.BB_RANK_8)) == 0
        if b.occupied.bit_count() == 32:
            men32_plies += 1
            for color in (chess.WHITE, chess.BLACK):
                files = {chess.square_file(s) for s in b.pieces(chess.PAWN, color)}
                assert files == set(range(8)), f"32-man file cond failed at ply {ply}"

        # 3. Repetition tracking (both strict FIDE legal-ep AND xfen)
        k_leg = b.fen(en_passant="legal").rsplit(" ", 2)[0]
        k_xfen = b.fen(en_passant="xfen").rsplit(" ", 2)[0]
        if k_leg in first_seen and cycle is None:
            cycle = (first_seen[k_leg], ply - 1)
        first_seen.setdefault(k_leg, ply - 1)
        seen_legal[k_leg] += 1
        seen_xfen[k_xfen] += 1
        assert seen_legal[k_leg] <= 4, f"5-fold (legal ep) at ply {ply}: {k_leg}"

        # 4. Move legality
        mv = chess.Move.from_uci(uci)
        assert mv.uci() == uci, f"Non-canonical UCI {uci} vs {mv.uci()} at ply {ply}"
        assert b.is_legal(mv), f"Illegal move {uci} at ply {ply}: {b.fen()}"

        is_cap = b.is_capture(mv)
        is_ep = b.is_en_passant(mv)
        is_cas = b.is_castling(mv)
        mover_piece = b.piece_at(mv.from_square)
        is_pawn = mover_piece.piece_type == chess.PAWN
        is_zero = b.is_zeroing(mv)
        assert is_zero == (is_cap or is_pawn), f"Zeroing mismatch at ply {ply}"

        if is_ep: ep_caps += 1
        if is_cas: castles += 1
        if mv.promotion is not None: promos += 1
        if is_zero:
            resets += 1
            gap_hist[b.halfmove_clock] += 1
            if last_reset_side is not None and b.turn != last_reset_side:
                switches += 1
            last_reset_side = b.turn
            if is_cap:
                caps += 1
                if is_pawn:
                    pawn_caps += 1
            else:
                noncap_pawn += 1

        b.push(mv)
        peak_clock = max(peak_clock, b.halfmove_clock)

    # Final position checks
    k_final_leg = b.fen(en_passant="legal").rsplit(" ", 2)[0]
    k_final_xfen = b.fen(en_passant="xfen").rsplit(" ", 2)[0]
    seen_legal[k_final_leg] += 1
    seen_xfen[k_final_xfen] += 1
    assert b.is_valid(), "Final position invalid"
    assert b.is_checkmate(), "Final position not checkmate"
    assert b.turn == chess.BLACK, "Final turn not Black"
    out = b.outcome(claim_draw=False)
    assert out is not None and out.termination == chess.Termination.CHECKMATE and out.winner == chess.WHITE
    out_claim = b.outcome(claim_draw=True)
    assert out_claim is not None and out_claim.termination == chess.Termination.CHECKMATE
    assert b.halfmove_clock == 150, f"Final halfmove_clock={b.halfmove_clock}"
    assert b.occupied.bit_count() == 5, f"Final men={b.occupied.bit_count()}"
    assert b.fen() == "b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8174", f"Unexpected final FEN: {b.fen()}"

    # Check impossibility via Checkmate-Five corner-exclusions.txt
    if CORNER_EX.exists():
        cex_lines = set(CORNER_EX.read_text().splitlines())
        target_key = "0 Kf7kh8Qg7pb7ba8 0 B"
        found = target_key in cex_lines
        # Also check any matching permutation of the 3 non-king pieces
        matching = [ln for ln in cex_lines if "Kf7kh8" in ln and "Qg7" in ln and "pb7" in ln and "ba8" in ln]
        print(f"Checkmate-Five corner-exclusions.txt match: exact={found}, matching={matching}")

    # Check PGN file
    with PGN_PATH.open() as f:
        pgn_game = chess.pgn.read_game(f)
    assert pgn_game is not None, "Failed to parse PGN"
    assert not pgn_game.errors, f"PGN errors: {pgn_game.errors}"
    assert pgn_game.board().fen() == start_fen, "PGN start FEN mismatch"
    pgn_moves = [m.uci() for m in pgn_game.mainline_moves()]
    assert pgn_moves == moves, f"PGN move list mismatch ({len(pgn_moves)} vs {len(moves)})"
    assert pgn_game.end().board().fen() == b.fen(), "PGN final FEN mismatch"

    print(f"PYTHON AUDIT PASS!")
    print(f"  Plies: {len(moves)} | Resets: {resets} ({noncap_pawn} non-cap pawn + {caps} caps; {pawn_caps} pawn caps, {ep_caps} ep, {castles} castles, {promos} promos)")
    print(f"  Switches: {switches} | Gap hist: {dict(sorted(gap_hist.items()))}")
    print(f"  Peak clock pre-move: {max_clock_pre_move} | Final clock: {b.halfmove_clock} | Peak clock: {peak_clock}")
    print(f"  Peak rep (legal-ep): {max(seen_legal.values())} | Peak rep (xfen): {max(seen_xfen.values())}")
    print(f"  32-man plies: {men32_plies} | First cycle: {cycle}")
    print(f"  Final FEN: {b.fen()}")
    print(f"  PGN check: PASS ({len(pgn_moves)} moves exact match)")

if __name__ == "__main__":
    main()
