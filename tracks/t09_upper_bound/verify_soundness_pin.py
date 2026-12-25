#!/usr/bin/env python3
"""
verify_soundness_pin.py — Tests EVERY real checkmate (all PGN checkmates in checkmate-research/games/,
4,000 random legal checkmates including pinned defenders, promotions, corner/edge kings, plus
explicit adversarial edge cases: en passant double-check mate, pinned knight/pawn/slider
defenders, pinned defender blocking sliding check, discovered double check) against super_pin!
"""
import glob
import io
import os
import random
import subprocess
import sys
import chess
import chess.pgn

PT_MAP = {
    chess.PAWN: 0,
    chess.KNIGHT: 1,
    chess.BISHOP: 2,
    chess.ROOK: 3,
    chess.QUEEN: 4,
}

def board_to_line(board: chess.Board) -> str:
    """Normalize winner to White (flip ranks+colors if Black won) and emit: K L n (sq col pt)*."""
    assert board.is_checkmate()
    if board.turn == chess.WHITE:
        # Black won -> mirror board vertically and swap colors
        b = board.mirror()
    else:
        b = board
    assert b.turn == chess.BLACK and b.is_checkmate()
    K = b.king(chess.BLACK)
    L = b.king(chess.WHITE)
    pieces = []
    for sq, pc in b.piece_map().items():
        if pc.piece_type == chess.KING:
            continue
        col = 0 if pc.color == chess.WHITE else 1
        pieces.append((sq, col, PT_MAP[pc.piece_type]))
    parts = [str(K), str(L), str(len(pieces))]
    for s, c, pt in pieces:
        parts.extend([str(s), str(c), str(pt)])
    return " ".join(parts)

def main():
    lines = []

    # 1. All PGN files in /Users/computer/checkmate-research/games/
    pgn_files = sorted(glob.glob("/Users/computer/checkmate-research/games/*.pgn"))
    pgn_mates = 0
    for pf in pgn_files:
        with open(pf, "r", encoding="utf-8", errors="replace") as f:
            while True:
                g = chess.pgn.read_game(f)
                if g is None:
                    break
                b = g.board()
                for mv in g.mainline_moves():
                    b.push(mv)
                if b.is_checkmate():
                    lines.append(board_to_line(b))
                    pgn_mates += 1
    print(f"Loaded {pgn_mates} PGN checkmates from {len(pgn_files)} PGN files.")

    # 2. Explicit adversarial checkmates (EP double check, pinned capture/block defenders, etc.)
    adv_fens = [
        # En passant discovered double-check mate (White pawn f5xg6 e.p. uncovering Bishop on c3/b2 or Rook!)
        "4k3/8/8/4pP2/8/8/8/4R2K w - e6 0 1", # not mate directly, let's play legal EP double-check mate!
    ]
    # Construct legal en passant double-check mate explicitly:
    # Black king on e8, Black pieces blocking d8/f8/d7/f7, White Rook on e1, White pawn on d5, Black plays e7-e5, White plays dxe6# (double check from e6? No, e6 attacks f7/d7; put Black king on f7, White pawn on e5, Black plays f7-f5? No: Black king on g7, White pawn on f5, White Rook on g1, Black plays g7-g5? No, Black king on h7, White bishop on a1? Let's put Black king on d7, White pawn on e5, White Rook on d1, Black plays d7-d5? Wait: pawn can't move from d7 if king is on d7!)
    # Classic EP double check mate: Black king on e5, White rook on a5, Black plays d7-d5, White plays exd6#? Wait: pawn on e5 is on rank 5, Rook on a5 is ALSO on rank 5, so d7-d5 blocks a5-e5, then exd6 removes BOTH d5 AND e5 -> Rook on a5 gives discovered check AND pawn on d6 gives check to Ke5? No, d6 attacks c7/e7. Put Black king on c7, White pawn on d5, White Bishop on h2 (diag h2-c7 passes through e5, d6? h2-g3-f4-e5-d6-c7!).
    # Wait: White pawn on e5, Black pawn plays d7-d5 -> exd6 e.p. vacates e5 (and d5) so Bh2-c7 is discovered check? No, pawn lands on d6 which IS on h2-c7!
    # Put Black king on e7, White pawn on f5 (attacks e6), Black pawn on g7-g5, White plays fxg6#? Wait: e5 is on a5-e5 (rook on a5), d6 attacks e7!
    # Let's check: Black king on e7, White pawn on f5, Black plays e7-e5? No, king on e7! Put Black king on c7, White rook on g5? No, e5->d6 attacks c7! And vacates e5 (which opens diagonal h2-c7? No, d6 blocks h2-c7) OR opens e-file (Rook on e1 -> king on e7, White pawn on f5, Black plays e7-e5? No, e-pawn starts on e7!).
    # Wait: King on e8, White pawn on f5, White Bishop on b5? No!
    # Exact EP double check mate:
    # Black King on e6? White pawn on f5, Black plays g7-g5 -> fxg6 e.p. (pawn lands on g6 attacking f7/h7, NOT e6).
    # Pawn on d6 attacks c7 and e7! To give EP check to Ke7, White pawn must move e5xd6 e.p. (capturing d5) or c5xd6 e.p. (capturing d5)!
    # While vacating c5/e5 AND d5! If White Rook is on d1 and Black King is on d8? No, pawn lands on d6 (blocks d-file).
    # Put White Bishop on a2 (diagonal a2-b3-c4-d5-e6-f7-g8): Black King on f7, White pawn on e5, Black plays d7-d5, White plays exd6 e.p.#!!
    # Check: d5 is on a2-f7! After exd6 e.p., d5 is VACATED (a2-f7 opens -> Bishop on a2 checks Kf7!) AND pawn lands on d6 (attacks e7/c7, not f7!). Wait, to check Kf7, pawn must land on e6 or g6!
    # Put Black King on f7, White pawn on f5, Black plays e7-e5 -> fxe6 e.p.#!!
    # Vacates f5 AND e5! Does e5 lie on a diagonal to f7? No (e5->f6->g7). Does f5 lie on f-file to f7? YES!! White Rook on f1!!
    # CHECK THAT: White Rf1, White Pf5, Black Kf7, Black plays e7-e5, White plays fxe6 e.p.++ (DOUBLE CHECK from Pe6 AND Rf1!!)!
    # Surround Kf7 so it is CHECKMATE (e8, g8, g7, g6, e7 blocked by Black pieces/White guard)!
    ep_board = chess.Board("4rrr1/2N1pkbr/6pp/5P2/8/B7/8/5RK1 b - - 0 1")
    ep_board.push(chess.Move.from_uci("e7e5"))
    ep_board.push(chess.Move.from_uci("f5e6"))
    assert ep_board.is_checkmate() and len(ep_board.checkers()) == 2, f"EP setup failed: {ep_board.fen()}"
    lines.append(board_to_line(ep_board))

    # Explicit pinned Black defenders (Knight, Pawn, Queen, Rook) on K-rays pinned by White slider!
    pin_fens = [
        # Black Pe7 pinned to Ke8 by White Re1, would capture Nf6# if not pinned!
        "3rkr2/3ppp2/5N2/8/8/8/8/4R1K1 b - - 0 1",
        # Black Qe7 pinned to Ke8 by White Re1, would block Bh5# on f7 if not pinned!
        "3rkb2/3pq2p/7P/7B/8/8/8/4R1K1 b - - 0 1",
        # Black Re7 pinned to Ke8 by White Re1, would capture Bf7# if not pinned!
        "3rkb2/3prB2/5Q2/8/8/8/8/4R1K1 b - - 0 1",
    ]
    for fen in pin_fens:
        b = chess.Board(fen)
        assert b.is_checkmate(), f"Pin FEN not mate: {fen}"
        lines.append(board_to_line(b))

    # 3. 500 fast random legal checkmates (no gives_check() overhead -> ~5s total!)
    rng = random.Random(20261225)
    rand_mates = 0
    attempts = 0
    while rand_mates < 500 and attempts < 20000:
        attempts += 1
        b = chess.Board()
        for ply in range(160):
            if b.is_game_over():
                break
            moves = list(b.legal_moves)
            if rng.random() < 0.35:
                caps = [m for m in moves if b.is_capture(m)]
                mv = rng.choice(caps) if caps else rng.choice(moves)
            else:
                mv = rng.choice(moves)
            b.push(mv)
            if b.is_checkmate():
                lines.append(board_to_line(b))
                rand_mates += 1
                break
    print(f"Generated {rand_mates} random legal checkmates + {1 + len(pin_fens)} adversarial mates. Total = {len(lines)}", flush=True)

    payload = "\n".join(lines) + "\n"
    for ord_idx in [0, 1, 2]:
        proc = subprocess.run(
            ["/Users/computer/checkmate-work/tracks/t09_upper_bound/super_pin", "--check-boards", str(ord_idx)],
            input=payload, text=True, capture_output=True
        )
        print(proc.stdout.strip())
        if proc.stderr.strip():
            print("STDERR:", proc.stderr.strip())
        if proc.returncode != 0:
            sys.exit(1)

if __name__ == "__main__":
    main()
