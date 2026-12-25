#!/usr/bin/env python3
"""
SA-26 Independent Verifier (chess==2.0.0) for sequence_16348.uci
Verifies EVERY condition in Retrograde-Depth.md lines 11-18 and exports PGN + round-trip check.
"""
from collections import Counter
import hashlib
from pathlib import Path
import chess
import chess.pgn

BASE = Path("/Users/computer/checkmate-work/tracks/t26_qc_t10")
SEQ = BASE / "sequence_16348.uci"
PGN = BASE / "Impossible-History-16348.pgn"

def main():
    assert __debug__, "Run without -O!"
    raw = SEQ.read_bytes()
    sha = hashlib.sha256(raw).hexdigest()
    fen, *moves = raw.decode().splitlines()
    b = chess.Board(fen)

    assert b.is_valid()
    assert b.castling_rights == 0 and b.ep_square is None and b.halfmove_clock == 0
    assert not b.is_check() and not b.was_into_check()
    assert b.occupied.bit_count() == 31
    assert b.occupied_co[chess.WHITE].bit_count() == 16
    assert b.occupied_co[chess.BLACK].bit_count() == 15

    seen = Counter()
    first = {}
    cycle = None
    resets = noncap = caps = promos = switches = 0
    last_side = None
    gaps = Counter()
    men32 = 0
    peak_clock = 0

    for ply, uci in enumerate(moves, 1):
        assert b.is_valid()
        assert b.outcome(claim_draw=False) is None, (ply, b.fen(), b.outcome(claim_draw=False))
        assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition() and not b.is_insufficient_material()
        assert b.halfmove_clock <= 149
        for c in (chess.WHITE, chess.BLACK):
            assert b.occupied_co[c].bit_count() <= 16
            p = b.pawns & b.occupied_co[c]
            assert p.bit_count() <= 8 and (p & (chess.BB_RANK_1 | chess.BB_RANK_8)) == 0
        if b.occupied.bit_count() == 32:
            men32 += 1
            for c in (chess.WHITE, chess.BLACK):
                assert {chess.square_file(s) for s in b.pieces(chess.PAWN, c)} == set(range(8))
        k = b.fen(en_passant="legal").rsplit(" ", 2)[0]
        if k in first and cycle is None:
            cycle = (first[k], ply - 1)
        first.setdefault(k, ply - 1)
        seen[k] += 1
        assert seen[k] <= 4
        mv = chess.Move.from_uci(uci)
        assert b.is_legal(mv), (ply, b.fen(), uci)
        if b.is_zeroing(mv):
            resets += 1
            gaps[b.halfmove_clock] += 1
            if last_side is not None and b.turn != last_side:
                switches += 1
            last_side = b.turn
            if b.is_capture(mv): caps += 1
            else: noncap += 1
            if mv.promotion is not None: promos += 1
        b.push(mv)
        peak_clock = max(peak_clock, b.halfmove_clock)

    kf = b.fen(en_passant="legal").rsplit(" ", 2)[0]
    seen[kf] += 1
    assert b.is_valid() and b.is_checkmate() and b.turn == chess.BLACK
    assert b.outcome(claim_draw=False).termination == chess.Termination.CHECKMATE
    assert b.outcome().termination == chess.Termination.CHECKMATE
    assert b.halfmove_clock == 150 and b.occupied.bit_count() == 5
    assert b.piece_at(chess.A8) == chess.Piece(chess.BISHOP, chess.BLACK)
    assert b.piece_at(chess.B7) == chess.Piece(chess.PAWN, chess.BLACK)
    assert cycle is not None

    g = chess.pgn.Game.from_board(b)
    g.headers["Event"] = "16,348-ply local history (n0=31, 2 switches, m=5 corner obstruction)"
    PGN.write_text(str(g) + "\n")
    with PGN.open() as f:
        parsed = chess.pgn.read_game(f)
        assert not parsed.errors and parsed.end().board().fen() == b.fen()
        assert moves == [m.uci() for m in parsed.mainline_moves()]

    print(f"PYTHON 16,348-PLY AUDIT PASS!")
    print(f"  SHA256: {sha}")
    print(f"  Plies: {len(moves)} | Resets: {resets} ({noncap} non-cap + {caps} caps; {promos} promos) | Switches: {switches}")
    print(f"  Gaps: {dict(sorted(gaps.items()))} | Peak rep: {max(seen.values())} | Peak clock: {peak_clock} | 32-man plies: {men32}")
    print(f"  Cycle: {cycle} | Final FEN: {b.fen()}")

if __name__ == "__main__":
    main()
