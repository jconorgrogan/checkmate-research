#!/usr/bin/env python3
"""
Independent, strict verifier for sequence_new.uci matching BOTH:
  - extracted/Retrograde-Depth/verify.py (exact assertions + PGN round-trip)
  - EVERY requirement in Retrograde-Depth.md lines 11-18 (32-man file condition,
    FIDE Art. 5 & 9 automatic draws, standard starting army, corner obstruction).
"""
from collections import Counter
import hashlib
from pathlib import Path
import chess
import chess.pgn


def verify(path: Path, export_pgn: Path | None = None) -> None:
    assert __debug__, "Must run without -O so assertions are enabled!"
    raw = path.read_text()
    sha = hashlib.sha256(raw.encode()).hexdigest()
    fen, *moves = raw.splitlines()
    b = chess.Board(fen)

    # 1. Verify starting setup satisfies Retrograde-Depth.md + standard 32-piece material
    assert b.is_valid(), f"Invalid start FEN: {fen}"
    assert b.halfmove_clock == 0, f"Start clock != 0: {b.halfmove_clock}"
    assert b.occupied.bit_count() == 32, f"Start men != 32: {b.occupied.bit_count()}"
    for color in (chess.WHITE, chess.BLACK):
        pawns = b.pawns & b.occupied_co[color]
        assert pawns.bit_count() == 8
        home_rank = chess.BB_RANK_2 if color == chess.WHITE else chess.BB_RANK_7
        assert pawns == home_rank, "Not all pawns on home rank"
        assert (b.kings & b.occupied_co[color]).bit_count() == 1
        assert (b.queens & b.occupied_co[color]).bit_count() == 1
        assert (b.rooks & b.occupied_co[color]).bit_count() == 2
        assert (b.knights & b.occupied_co[color]).bit_count() == 2
        bsqs = list(b.pieces(chess.BISHOP, color))
        assert len(bsqs) == 2
        bcolors = {(chess.square_file(s) + chess.square_rank(s)) % 2 for s in bsqs}
        assert bcolors == {0, 1}, "Bishops not opposite colors"

    first: dict[str, int] = {}
    cycle: tuple[int, int] | None = None
    seen: Counter[str] = Counter()
    resets = 0
    noncap_pawn = 0
    captures = 0
    pawn_captures = 0
    promotions = 0
    switches = 0
    last_reset_turn: bool | None = None
    peak_clock = 0
    gap_dist: Counter[int] = Counter()
    men32_plies = 0

    for ply, word in enumerate(moves, 1):
        # Exact Retrograde-Depth/verify.py checks BEFORE push
        assert b.is_valid(), (ply, b.fen())
        assert b.outcome(claim_draw=False) is None, (ply, b.fen(), b.outcome(claim_draw=False))
        assert not b.is_seventyfive_moves(), (ply, b.fen())
        assert not b.is_fivefold_repetition(), (ply, b.fen())
        assert not b.is_insufficient_material(), (ply, b.fen())
        assert b.halfmove_clock <= 149, (ply, b.halfmove_clock)

        # 32-man file condition whenever 32 men remain
        if b.occupied.bit_count() == 32:
            men32_plies += 1
            for color in (chess.WHITE, chess.BLACK):
                files = {chess.square_file(s) for s in b.pieces(chess.PAWN, color)}
                assert files == set(range(8)), (ply, color, files)

        k = b.fen(en_passant="legal").rsplit(" ", 2)[0]
        if k in first and cycle is None:
            cycle = (first[k], ply - 1)
        first.setdefault(k, ply - 1)
        seen[k] += 1
        assert seen[k] <= 4, (ply, seen[k], k)

        move = chess.Move.from_uci(word)
        assert b.is_legal(move), (ply, b.fen(), word)

        if b.is_zeroing(move):
            resets += 1
            gap_dist[b.halfmove_clock] += 1
            if last_reset_turn is not None and b.turn != last_reset_turn:
                switches += 1
            last_reset_turn = b.turn
            is_cap = b.is_capture(move)
            is_pawn = b.piece_at(move.from_square).piece_type == chess.PAWN
            if is_cap:
                captures += 1
                if is_pawn:
                    pawn_captures += 1
            elif is_pawn:
                noncap_pawn += 1
            if move.promotion is not None:
                promotions += 1

        b.push(move)
        peak_clock = max(peak_clock, b.halfmove_clock)

    # Check final position!
    k_final = b.fen(en_passant="legal").rsplit(" ", 2)[0]
    seen[k_final] += 1
    assert seen[k_final] == 1, f"Final mate repeated? {seen[k_final]}"
    assert b.is_valid() and b.is_checkmate() and b.turn == chess.BLACK
    assert b.outcome(claim_draw=False).termination == chess.Termination.CHECKMATE
    assert b.outcome().termination == chess.Termination.CHECKMATE
    assert b.occupied.bit_count() == 5

    # Corner obstruction impossibility check (ba8 + pb7)
    assert b.piece_at(chess.A8) == chess.Piece(chess.BISHOP, chess.BLACK)
    assert b.piece_at(chess.B7) == chess.Piece(chess.PAWN, chess.BLACK)
    # Verify geometrically that a8's only diagonal neighbor is b7
    assert chess.SquareSet(chess.BB_DIAG_ATTACKS[chess.A8][1 << chess.B7]) == chess.SquareSet([chess.B7])

    assert cycle is not None, "Expected at least one repetition cycle for no-draw remark"

    print(f"PASS {len(moves)} plies | {resets} resets ({noncap_pawn} non-cap pawn + {captures} caps; {pawn_captures} pawn caps, {promotions} promos)")
    print(f"Switches: {switches} | Gap dist before resets: {dict(sorted(gap_dist.items()))} | Final clock: {b.halfmove_clock}")
    print(f"Peak repetition count: {max(seen.values())} | Peak halfmove clock: {peak_clock} | 32-man plies checked: {men32_plies}")
    print(f"Cycle between ply numbers: {cycle[0]} {cycle[1]}")
    print(f"Start FEN: {fen}")
    print(f"Final FEN: {b.fen()}")
    print(f"SHA256({path.name}): {sha}")

    if export_pgn is not None:
        g = chess.pgn.Game.from_board(b)
        g.headers["Event"] = "Local history from an unreachable 5-man corner-obstruction setup"
        g.headers["White"] = "White"
        g.headers["Black"] = "Black"
        g.comment = (
            "16,347-ply locally legal sequence ending in an impossible 5-man corner-obstruction "
            "checkmate (ba8 + pb7), establishing D >= 16,348."
        )
        export_pgn.write_text(str(g) + "\n")
        with open(export_pgn) as f:
            parsed = chess.pgn.read_game(f)
            assert not parsed.errors and parsed.end().board().fen() == b.fen()
            assert moves == [m.uci() for m in parsed.mainline_moves()]
        print(f"PGN round-trip PASS: {export_pgn}")


if __name__ == "__main__":
    base = Path("/Users/computer/checkmate-work/tracks/t10_depth_and_6p")
    verify(base / "sequence_new.uci", base / "Impossible-History-New.pgn")
