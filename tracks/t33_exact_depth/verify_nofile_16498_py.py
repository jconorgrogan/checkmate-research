#!/usr/bin/env python3
"""
Independent strict verifier (chess==2.0.0, assertions enabled) for sequence_nofile_16498.uci
under the EXACT no-file-condition test of Retrograde-Depth.md line 52 (and lines 11-18 sans file cond).
Also exports and round-trips Impossible-History-NoFile-16498.pgn and checks SHA256.
"""
from collections import Counter
import hashlib
from pathlib import Path
import chess
import chess.pgn

assert __debug__, "Must run WITHOUT -O so assertions are enabled!"

UCI_PATH = Path("/Users/computer/checkmate-work/tracks/t33_exact_depth/sequence_nofile_16498.uci")
PGN_PATH = Path("/Users/computer/checkmate-work/tracks/t33_exact_depth/Impossible-History-NoFile-16498.pgn")

def verify():
    raw = UCI_PATH.read_bytes()
    sha = hashlib.sha256(raw).hexdigest()
    lines = raw.decode().splitlines()
    start_fen, moves = lines[0], lines[1:]

    b = chess.Board(start_fen)
    assert b.is_valid() and not b.is_check(), f"Invalid start FEN: {start_fen}"
    assert b.occupied.bit_count() == 32
    assert b.castling_rights == 0 and b.ep_square is None and b.halfmove_clock == 0

    # Verify exact standard 32-piece material + opposite-colored bishops for BOTH colors!
    for col in (chess.WHITE, chess.BLACK):
        assert len(b.pieces(chess.KING, col)) == 1
        assert len(b.pieces(chess.QUEEN, col)) == 1
        assert len(b.pieces(chess.ROOK, col)) == 2
        assert len(b.pieces(chess.KNIGHT, col)) == 2
        assert len(b.pieces(chess.PAWN, col)) == 8
        bs = list(b.pieces(chess.BISHOP, col))
        assert len(bs) == 2
        cols = {(chess.square_file(s) + chess.square_rank(s)) % 2 for s in bs}
        assert cols == {0, 1}, f"Same-colored bishops for {col}!"
    assert not (b.pawns & (chess.BB_RANK_1 | chess.BB_RANK_8))

    first = {}
    cycle = None
    seen = Counter()
    resets = noncap_pawn = caps = pawn_caps = promos = ep_cnt = castle_cnt = 0
    switches = 0
    last_rmover = None
    gaps = Counter()
    max_pre_clock = 0

    for ply, word in enumerate(moves, 1):
        assert b.is_valid(), (ply, b.fen())
        assert b.outcome(claim_draw=False) is None, (ply, b.fen(), b.outcome(claim_draw=False))
        assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition() and not b.is_insufficient_material()
        assert b.halfmove_clock <= 149, (ply, b.halfmove_clock)
        max_pre_clock = max(max_pre_clock, b.halfmove_clock)

        k = b.fen(en_passant="legal").rsplit(" ", 2)[0]
        if k in first and cycle is None:
            cycle = (first[k], ply - 1)
        first.setdefault(k, ply - 1)
        seen[k] += 1
        assert seen[k] <= 4, (ply, seen[k], k)

        mv = chess.Move.from_uci(word)
        assert b.is_legal(mv), (ply, b.fen(), word)
        is_cap = b.is_capture(mv)
        is_ep = b.is_en_passant(mv)
        is_cas = b.is_castling(mv)
        is_z = b.is_zeroing(mv)
        p = b.piece_at(mv.from_square)
        if is_z:
            gaps[b.halfmove_clock] += 1
            resets += 1
            if is_cap:
                caps += 1
                if p.piece_type == chess.PAWN: pawn_caps += 1
            else:
                noncap_pawn += 1
            if mv.promotion is not None: promos += 1
            if is_ep: ep_cnt += 1
            if last_rmover is not None and b.turn != last_rmover:
                switches += 1
            last_rmover = b.turn
        if is_cas: castle_cnt += 1
        b.push(mv)

    assert b.is_valid() and b.is_checkmate() and b.turn == chess.BLACK
    assert b.outcome(claim_draw=False).termination == chess.Termination.CHECKMATE
    assert not b.is_seventyfive_moves()
    assert b.halfmove_clock == 150
    assert b.occupied.bit_count() == 5
    # Verify unreachable corner obstruction: ba8 + pb7
    assert b.piece_at(chess.A8) == chess.Piece(chess.BISHOP, chess.BLACK)
    assert b.piece_at(chess.B7) == chess.Piece(chess.PAWN, chess.BLACK)
    assert cycle is not None

    print(f"PASS (chess=={chess.__version__}): {len(moves)} plies | {resets} resets ({noncap_pawn} non-cap pawn + {caps} caps; {pawn_caps} pawn caps, {promos} promos, {ep_cnt} ep, {castle_cnt} castles)")
    print(f"Switches: {switches} | Gap dist: {dict(gaps)} | Max pre-clock: {max_pre_clock} | Final clock: {b.halfmove_clock}")
    print(f"Peak repetition count: {max(seen.values())} | Cycle: {cycle}")
    print(f"Start FEN: {start_fen}")
    print(f"Final FEN: {b.fen()}")
    print(f"SHA256(sequence_nofile_16498.uci): {sha}")

    # Export and round-trip PGN
    g = chess.pgn.Game.from_board(b)
    g.headers["Event"] = "SA-33 16,498-ply No-File-Condition Counterexample (D_nofile >= 16,499)"
    g.headers["White"] = "White"
    g.headers["Black"] = "Black"
    PGN_PATH.write_text(str(g) + "\n")
    with open(PGN_PATH) as f:
        parsed = chess.pgn.read_game(f)
        assert not parsed.errors, parsed.errors
        assert parsed.end().board().fen() == b.fen()
        assert moves == [m.uci() for m in parsed.mainline_moves()]
    print(f"PGN round-trip PASS: {PGN_PATH}")

if __name__ == "__main__":
    verify()
