#!/usr/bin/env python3
"""
Independent Dual-Engine Verifier for P3 Round-2 (`python-chess 2.0.0`).
Replays EVERY witness pair in `p3_q3_witnesses.txt` from real `chess.Board()`
(directly for `W` starters, vertically mirrored via `sq ^ 56` for `B` starters),
asserting FIDE legality, < 150 halfmove clock, < 5 repetitions, and exact
4-field `(board_fen, turn, castling_xfen, effective_ep)` state equivalence.
"""
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__, "Must NOT run with python -O"


def mirror_move(mv: chess.Move) -> chess.Move:
    return chess.Move(mv.from_square ^ 56, mv.to_square ^ 56, mv.promotion)


def replay_from_real_startpos(starter: str, uci_str: str) -> chess.Board:
    """
    Replay a game from real startpos (`s0` if starter == 'W', else `tau(G)` from `s0`
    and then mirror the final board back to standard coordinates!).
    """
    assert starter in ("W", "B"), f"Bad starter {starter}"
    b = chess.Board()
    toks = uci_str.strip().split()
    assert len(toks) > 0, "Empty move sequence"
    for idx, tok in enumerate(toks):
        mv = chess.Move.from_uci(tok)
        if starter == "B":
            mv = mirror_move(mv)
        assert not b.is_checkmate() and not b.is_stalemate(), (
            f"Premature game end at ply {idx} before {tok} in {b.fen()}"
        )
        assert b.is_legal(mv), f"Illegal move {mv.uci()} (orig {tok}) at ply {idx} in {b.fen()}"
        b.push(mv)
        assert b.halfmove_clock < 150, f"75-move draw triggered at ply {idx+1}: hmc={b.halfmove_clock}"
        assert not b.is_fivefold_repetition(), f"Fivefold repetition triggered at ply {idx+1}"
    if starter == "B":
        b = b.mirror()
    return b


def canonical_key(b: chess.Board):
    ep = b.ep_square if b.has_legal_en_passant() else None
    return (b.board_fen(), b.turn, b.castling_xfen(), ep)


def main() -> int:
    wit_path = Path(__file__).parent / "p3_q3_witnesses.txt"
    assert wit_path.exists(), f"Missing witness file: {wit_path}"
    lines = [ln.strip() for ln in wit_path.read_text().splitlines() if ln.strip()]
    assert len(lines) > 0, "Empty witness file"

    by_tag = Counter()
    max_plies = 0
    max_hmc = 0

    for i, ln in enumerate(lines, 1):
        parts = ln.split("|")
        assert len(parts) == 6, f"Line {i}: expected 6 fields, got {len(parts)}"
        tag, label, s1, g1, s2, g2 = parts
        assert s1 != s2, f"Line {i} ({label}): starters not opposite ({s1} vs {s2})"

        b1 = replay_from_real_startpos(s1, g1)
        b2 = replay_from_real_startpos(s2, g2)
        k1 = canonical_key(b1)
        k2 = canonical_key(b2)
        assert k1 == k2, (
            f"Line {i} ({tag} :: {label}) STATE MISMATCH!\n"
            f"  {s1}: {k1}\n"
            f"  {s2}: {k2}"
        )
        by_tag[tag] += 1
        max_plies = max(max_plies, len(g1.split()), len(g2.split()))
        max_hmc = max(max_hmc, b1.halfmove_clock, b2.halfmove_clock)

    print(f"python-chess {chess.__version__} INDEPENDENT DUAL-ENGINE VERIFICATION:")
    print(f"  Verified {len(lines)} / {len(lines)} dual-starter pairs (0 errors, 0 mismatches)")
    print(f"  Max plies: {max_plies}, Max halfmove clock: {max_hmc} (< 150)")
    print("  Tag breakdown:")
    for tag, cnt in sorted(by_tag.items()):
        print(f"    {tag} : {cnt}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
