#!/usr/bin/env python3
"""
Independent Exhaustive Co-Inductive Fortress Certificate Verifier (python-chess)
===============================================================================
ZERO trust in the C++ synthesizer, ZERO heuristics, ZERO pruning, ZERO Syzygy!

Verifies all four co-inductive fortress axioms on a certificate (S_WTM, S_BTM, pi_B):
  (A0) Every target seed FEN is a valid legal WTM board in S_WTM.
  (A1) Every state s in S_WTM U S_BTM is a valid legal FIDE board and Black is NOT checkmated.
  (A2) For EVERY s in S_WTM and EVERY SINGLE legal White move m in board.legal_moves:
         s' = push(s, m) satisfies is_atomic_safe_exit(s') OR fen4(s') in S_BTM.
  (A3) For EVERY s in S_BTM:
         pi_B[s] is a 100% legal Black move in board.legal_moves, and
         s'' = push(s, pi_B[s]) satisfies is_atomic_safe_exit(s'') OR fen4(s'') in S_WTM.

AtomicSafeExit(board) holds ONLY under three elementary zero-tablebase FIDE truths:
  1. White has ONLY a bare King (0 non-King White pieces: impossible to ever checkmate Black),
  2. Stalemate (immediate FIDE Art. 5.2.1 draw),
  3. White is checkmated (WTM checkmate: Black won immediately).
"""

import gzip
import json
import sys
import time
from collections import Counter
import chess


def fen4(board: chess.Board) -> str:
    """Canonical 4-field FEN matching FIDE position identity (with legal EP only)."""
    ep = chess.square_name(board.ep_square) if board.has_legal_en_passant() else "-"
    return f"{board.board_fen()} {'w' if board.turn == chess.WHITE else 'b'} {board.castling_xfen()} {ep}"


def is_atomic_safe_exit(board: chess.Board) -> tuple[bool, str]:
    # 1. White has ONLY a bare King (zero mating material possible forever)
    white_occ = board.occupied_co[chess.WHITE]
    if white_occ.bit_count() == 1:
        assert board.king(chess.WHITE) is not None
        return True, "WhiteBareKing"
    # 2 & 3. Terminal zero-legal-move positions
    if not any(board.generate_legal_moves()):
        if board.turn == chess.WHITE:
            if board.is_check():
                return True, "WhiteCheckmated"
            return True, "Stalemate_WTM"
        else:
            if not board.is_check():
                return True, "Stalemate_BTM"
            return False, "BlackCheckmated"
    return False, ""


def verify_certificate(path: str) -> dict:
    t0 = time.perf_counter()
    if path.endswith(".gz"):
        with gzip.open(path, "rt", encoding="utf-8") as f:
            data = json.load(f)
    else:
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)

    label = data["label"]
    seeds = data["seeds"]
    s_wtm_list = data["S_WTM"]
    s_btm_pol = data["S_BTM_policy"]

    s_wtm_set = set(s_wtm_list)
    assert len(s_wtm_set) == len(s_wtm_list), "Duplicate FENs in S_WTM!"

    # (A0) Check all seeds in S_WTM
    for sf in seeds:
        b = chess.Board(sf + " 0 1")
        assert b.is_valid(), f"Invalid seed FEN: {sf}"
        assert b.turn == chess.WHITE, f"Seed is not WTM: {sf}"
        cf = fen4(b)
        assert cf in s_wtm_set, f"Seed not in S_WTM: {cf}"

    # (A1) + (A2) Exhaustive White-to-move check
    w_moves_checked = 0
    w_exits = Counter()
    w_leaks = 0
    w_piece_counts = Counter()

    for sf in s_wtm_list:
        b = chess.Board(sf + " 0 1")
        if not b.is_valid() or b.turn != chess.WHITE:
            raise AssertionError(f"Invalid WTM board: {sf}")
        if fen4(b) != sf:
            raise AssertionError(f"Canonical FEN4 mismatch: {sf} vs {fen4(b)}")
        w_piece_counts[b.occupied.bit_count()] += 1

        is_ex, why = is_atomic_safe_exit(b)
        if is_ex:
            w_exits[f"self_{why}"] += 1
            continue

        for m in b.legal_moves:
            w_moves_checked += 1
            b.push(m)
            ex, ex_why = is_atomic_safe_exit(b)
            if ex:
                w_exits[ex_why] += 1
            else:
                cf = fen4(b)
                if cf not in s_btm_pol:
                    w_leaks += 1
                    raise AssertionError(
                        f"LEAK in S_WTM! From {sf}, White move {m.uci()} -> {cf} not in S_BTM!"
                    )
            b.pop()

    # (A1) + (A3) Exhaustive Black-to-move policy check
    b_moves_checked = 0
    b_exits = Counter()
    b_leaks = 0
    b_piece_counts = Counter()

    for sf, uci in s_btm_pol.items():
        b = chess.Board(sf + " 0 1")
        if not b.is_valid() or b.turn != chess.BLACK:
            raise AssertionError(f"Invalid BTM board: {sf}")
        if fen4(b) != sf:
            raise AssertionError(f"Canonical FEN4 mismatch: {sf} vs {fen4(b)}")
        if b.is_checkmate():
            raise AssertionError(f"DEFEAT! Black checkmated in S_BTM: {sf}")
        b_piece_counts[b.occupied.bit_count()] += 1

        m = chess.Move.from_uci(uci)
        if m not in b.legal_moves:
            raise AssertionError(f"ILLEGAL policy move {uci} in BTM state {sf}!")
        b_moves_checked += 1
        b.push(m)
        ex, ex_why = is_atomic_safe_exit(b)
        if ex:
            b_exits[ex_why] += 1
        else:
            cf = fen4(b)
            if cf not in s_wtm_set:
                b_leaks += 1
                raise AssertionError(
                    f"LEAK in S_BTM! From {sf}, Black policy {uci} -> {cf} not in S_WTM!"
                )
        b.pop()

    elapsed = time.perf_counter() - t0
    res = {
        "label": label,
        "status": "VERIFIED_PASS_ZERO_LEAKS",
        "python_chess_version": chess.__version__,
        "verify_seconds": round(elapsed, 3),
        "seeds_verified": len(seeds),
        "sample_seed": seeds[0],
        "S_WTM": len(s_wtm_set),
        "S_BTM": len(s_btm_pol),
        "S_total": len(s_wtm_set) + len(s_btm_pol),
        "white_legal_moves_checked": w_moves_checked,
        "black_policy_moves_checked": b_moves_checked,
        "total_transitions_checked": w_moves_checked + b_moves_checked,
        "leaks": w_leaks + b_leaks,
        "wtm_piece_counts": dict(sorted(w_piece_counts.items())),
        "btm_piece_counts": dict(sorted(b_piece_counts.items())),
        "white_move_exits": dict(w_exits),
        "black_move_exits": dict(b_exits),
    }
    print(json.dumps(res, indent=2))
    return res


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: verify_fortress_cert.py <cert.json[.gz]> ...", file=sys.stderr)
        sys.exit(2)
    for p in sys.argv[1:]:
        verify_certificate(p)
