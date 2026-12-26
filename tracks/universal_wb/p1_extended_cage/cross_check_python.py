#!/usr/bin/env python3
"""
Independent Clean-Room Python Cross-Check (python-chess 2.0.0) for P1.
Verifies every single counterexample, refutation, and exit witness from
verify_c1_c2.cpp independently in a second chess engine (no -O).
"""
assert __debug__, "Do not run with -O!"

import chess

def board_key(b: chess.Board):
    """Exact Markovian state key in V_leg (board, turn, castling, effective legal EP)."""
    ep = b.ep_square if b.has_legal_en_passant() else None
    return (b.board_fen(), b.turn, b.castling_rights, ep)

def replay(start_fen: str, ucis: list[str]) -> chess.Board:
    b = chess.Board(start_fen)
    for i, u in enumerate(ucis, 1):
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move at ply {i}: {u} in {b.fen()}"
        b.push(m)
    return b

S0W = chess.STARTING_FEN
S0B = chess.Board(S0W).mirror().fen()

def main():
    print(f"python-chess version: {chess.__version__}")
    assert chess.__version__ == "2.0.0"

    # E1: Nh7# L3' (Kf8, rg8, h6, cr=KQ) foil -> PROVED IN P!
    e1_w = replay(S0W, [
        "g1f3", "g8f6", "f3e5", "f6e4", "e5g6", "b8c6", "g6f8", "h7h6",
        "f8g6", "h8g8", "g6f4", "e8f8", "f4h5", "c6a5", "h5f6", "a5c6",
        "b1c3", "c6a5", "c3b5", "a5c6", "b5d6", "c6a5", "f6h7"
    ])
    e1_b = replay(S0B, [
        "g8f6", "g1f3", "f6e4", "f3e5", "b8c6", "e5g6", "h7h6", "g6f8",
        "c6a5", "f8g6", "h8g8", "g6f4", "g8f8", "f4h5", "f8h8", "b1c3",
        "h8g8", "c3b5", "e8f8", "h5f6", "a5c6", "b5d6", "c6a5", "f6h7"
    ])
    assert e1_w.is_checkmate() and board_key(e1_w) == board_key(e1_b)
    print(f"[E1 OK] Nh7# L3' foil in P: {e1_w.fen()}")

    # E2: Refutation of M10 K_max missing-Bc1 -> startpos-{Bc1,Qd1} (cr=15) in P!
    e2_w = replay(S0W, [
        "g1f3", "b8a6", "f3g1", "a6c5", "g1f3", "c5b3", "f3g1", "b3c1",
        "g1f3", "c1b3", "f3g1", "b3c5", "g1f3", "c5a6", "f3g1", "a6b8",
        "g1f3", "g8f6", "f3g1", "f6e4", "g1f3", "e4c3", "f3g1", "c3d1",
        "g1f3", "d1c3", "f3g1", "c3e4", "g1f3", "e4f6", "f3g1", "f6g8"
    ])
    e2_b = replay(S0B, [
        "b8a6", "g1f3", "a6c5", "f3g1", "c5b3", "g1f3", "b3c1", "f3g1",
        "c1b3", "b1a3", "b3c5", "d1c1", "c5a6", "c1b1", "a6b8", "b1d1",
        "g8f6", "a3b1", "f6e4", "g1f3", "e4c3", "f3g1", "c3d1", "g1f3",
        "d1c3", "f3g1", "c3e4", "g1f3", "e4f6", "f3g1", "f6g8"
    ])
    assert board_key(e2_w) == board_key(e2_b)
    print(f"[E2 OK] M10 K_max missing-Bc1 refuted (in P): {e2_w.fen()}")

    # E3: Pawn-Knight Commutation (a2xb3, b3-b4) -> IN P!
    e3_w = replay(S0W, ["b1c3","g8f6","c3b1","f6e4","b1c3","e4c5","c3b1","c5b3","a2b3","b8c6","b3b4"])
    e3_b = replay(S0B, ["g8f6","a2a3","f6d5","b1c3","d5b4","a3b4","b8c6","c3b1"])
    assert board_key(e3_w) == board_key(e3_b)
    print(f"[E3 OK] Pawn-Knight Commutation a2xb3,b3-b4 in P: {e3_w.fen()}")

    # E4: Conor Underpromotion Catch — ALL 4 zig-zag returns closed at rank 4!
    for label, gw, gb in [
        ("a2xb3xa4",
         ["b1c3","g8f6","c3b1","f6e4","b1c3","e4c5","c3b1","c5b3","a2b3","b8a6","b1c3","a6c5","c3b1","c5a4","b3a4"],
         ["g8f6","a2a3","f6g4","a3a4","g4e5","g1f3","b8c6","f3e5","c6a5","e5f3","a5c4","f3g1","c4a3","b1c3","a3b1","c3b1"]),
        ("f2xe3xf4",
         ["b1c3","g8f6","c3b1","f6g4","b1c3","g4e3","f2e3","b8c6","c3b1","c6e5","b1c3","e5g6","c3b1","g6f4","e3f4"],
         ["g8f6","f2f3","f6g4","f3f4","g4e5","g1f3","b8c6","f3e5","c6a5","e5f3","a5c4","f3g1","c4a3","b1c3","a3b1","c3b1"]),
        ("f2xg3xf4",
         ["b1c3","g8f6","c3b1","f6h5","b1c3","h5g3","f2g3","b8c6","c3b1","c6e5","b1c3","e5g6","c3b1","g6f4","g3f4"],
         ["g8f6","f2f3","f6g4","f3f4","g4e5","g1f3","b8c6","f3e5","c6a5","e5f3","a5c4","f3g1","c4a3","b1c3","a3b1","c3b1"]),
        ("h2xg3xh4",
         ["b1c3","g8f6","c3b1","f6h5","b1c3","h5g3","h2g3","b8c6","c3b1","c6e5","b1c3","e5g6","c3b1","g6h4","g3h4"],
         ["g8f6","h2h3","f6g4","h3h4","g4e5","g1f3","b8c6","f3e5","c6a5","e5f3","a5c4","f3g1","c4a3","b1c3","a3b1","c3b1"]),
    ]:
        bw, bb = replay(S0W, gw), replay(S0B, gb)
        assert board_key(bw) == board_key(bb)
    print("[E4 OK] All 4 Conor zig-zag underpromotion return origins verified in P at rank 4!")

    # E5: C-CrossPP Dark-Square Meeting (f2->e3->d4->c5->c6)
    e5 = replay(S0W, [
        "b1c3","g8f6","c3d5","f6g4","d5b6","a7b6","g1h3","g4e3",
        "f2e3","b8c6","h3f4","c6d4","e3d4","h7h6","f4e6","f7f6",
        "e6c5","b6c5","d4c5","h8h7","c5c6"
    ])
    assert e5.piece_at(chess.C6) == chess.Piece(chess.PAWN, chess.WHITE)
    assert len(e5.pieces(chess.KNIGHT, chess.WHITE)) == 0 and len(e5.pieces(chess.KNIGHT, chess.BLACK)) == 0
    print(f"[E5 OK] C-CrossPP Dark-Square Meeting verified: {e5.fen()}")

    # E6a..d: All 4 Immediate-Mate Exit Types (Nxc7#, Nxg7#, Nxf7#, Rh1xh8#)
    e6a = replay(S0W, ["g1f3","g8f6","f3e5","f6g4","e5c6","g4h6","c6d8","b8c6","d8e6","c6a5","b1c3","a5b3","c3b5","b3a5","b5c7"])
    e6b = replay(S0W, ["g1f3","g8f6","f3e5","f6g4","e5g6","g4h6","g6f8","b8a6","f8e6","a6b4","b1c3","b4a6","c3d5","a6b4","d5f4","b4a6","f4h5","a6b4","h5g7"])
    e6c = replay(S0W, ["g1f3","g8f6","f3e5","f6g4","e5c6","g4h6","c6d8","b8a6","d8e6","h6g4","e6g5","e8d8","b1c3","a6b4","c3b5","b4a6","b5d6","a6b4","g5f7"])
    e6d_w = replay(S0W, ["g1f3","g8f6","f3e5","f6h5","e5g6","h5g3","h2g3","h7g6","b1c3","b8a6","c3e4","a6b4","e4g5","b4a6","g5h7","a6b4","h7f8","b4a6","f8e6","a6b4","h1h8"])
    e6d_b = replay(S0B, ["g8f6","g1f3","f6h5","f3e5","h5g3","e5g6","h7g6","h2g3","b8a6","b1c3","a6b4","c3e4","b4a6","e4g5","a6b4","g5h7","b4a6","h7f8","a6b4","f8e6","h8g8","e6c5","g8f8","c5e6","f8h8","h1h8"])
    for tag, b in [("X2a Nxc7#", e6a), ("X2b Nxg7#", e6b), ("X2c Nxf7#", e6c), ("X2d Rh1xh8#", e6d_w)]:
        assert b.is_checkmate(), f"{tag} not mate!"
    assert board_key(e6d_w) == board_key(e6d_b)
    print("[E6 OK] All 4 Immediate-Mate Exit Types (X2a/X2b/X2c/X2d) verified in python-chess 2.0.0!")

    # E7: Refutation of M1's P_trap
    e7_w = replay(S0W, ["b1c3","b8c6","c3a4","c6a5","a4c5","a5c4","c5a6","c4a3","b2a3","b7a6","g1f3","g8f6","f3h4","f6h5","h4f5","h5f4","f5h6","f4h3","g2h3","g7h6"])
    e7_b = replay(S0B, ["b8c6","b1c3","c6a5","c3a4","a5c4","a4c5","c4a3","c5a6","b7a6","b2a3","g8f6","c1b2","f6g8","b2c3","g8f6","c3d4","f6g8","d4b2","g8f6","b2c1","f6h5","g1f3","h5f4","f3h4","f4h3","h4f5","h3g5","f5h6","g5h3","g2h3","g7h6"])
    assert board_key(e7_w) == board_key(e7_b)
    print("[E7 OK] M1's P_trap refuted (in P via Bc1 5-cycle)!")

    # E8: Refutation of R4's P_kill (4... Nxc1 8. Nxd6+) -> ACTUALLY IN P via Qd1-c1-b1-d1!
    e8_w = replay(S0W, ["b1a3","b8c6","a3c4","c6d4","c4a5","d4b3","g1f3","b3c1","a5b3","g8f6","f3d4","f6e4","d4b5","e4d6","b5d6"])
    e8_b = replay(S0B, ["b8c6","b1a3","c6d4","a3c4","d4b3","c4a5","b3c1","g1f3","c1b3","d1c1","g8f6","c1b1","f6e4","b1d1","b3c1","a5b3","e4f6","f3d4","f6e4","d4b5","e4d6","b5d6"])
    assert board_key(e8_w) == board_key(e8_b)
    print(f"[E8 OK] R4's P_kill REFUTED (in P via Qd1-c1-b1-d1): {e8_w.fen()}")

    # E9: P1's TRUE n=31 counterexample P_kill_g1 (ng1 trapped by Nh3, Nxd6+ -> ONLY c7xd6 & e7xd6 legal!)
    e9 = replay(S0W, [
        "g1f3","g8f6","f3g5","f6h5","b1c3","h5f4","c3b1","f4h3","b1c3","h3g1",
        "g5h3","b8a6","c3b1","a6c5","b1c3","c5e4","c3b5","e4d6","b5d6"
    ])
    lms = sorted(m.uci() for m in e9.legal_moves)
    assert lms == ["c7d6", "e7d6"], f"Unexpected replies: {lms}"
    print(f"[E9 OK] P1's TRUE n=31 P_kill_g1 verified (legal replies={lms}): {e9.fen()}")

    # E10: R2's 16-ply Sealed-Corner Trap + Wa1-seal + h1-seal
    e10a = replay(S0B, [
        "g8f6","b1c3","f6e4","c3d5","e4c5","a1b1","c5b3","g1f3",
        "b3a1","f3e5","b8c6","e5c4","c6d4","c4e3","d4b3","a2b3"
    ])
    assert e10a.piece_at(chess.A1) == chess.Piece(chess.KNIGHT, chess.BLACK)
    assert e10a.piece_at(chess.B1) == chess.Piece(chess.ROOK, chess.WHITE)
    assert e10a.piece_at(chess.B3) == chess.Piece(chess.PAWN, chess.WHITE)
    assert e10a.castling_rights == (chess.BB_H1 | chess.BB_H8 | chess.BB_A8)
    # Verify Na1 has ONLY 2 capture moves (a1b3, a1c2) and 0 quiet moves!
    na1_moves = sorted(m.uci() for m in e10a.legal_moves if m.from_square == chess.A1)
    assert na1_moves == ["a1b3", "a1c2"]
    e10b = replay(S0W, [
        "b1c3","g8f6","a1b1","f6e4","c3a4","e4g5","a4c5","g5e4","c5b3","e4g5",
        "b3a1","g5e4","g1f3","e4c5","f3g1","c5b3","a2b3","b8c6","g1f3","c6a5","f3g1","a5c4"
    ])
    assert e10b.piece_at(chess.A1) == chess.Piece(chess.KNIGHT, chess.WHITE)
    assert [m for m in e10b.legal_moves if m.from_square in (chess.A1, chess.B1)] == []
    assert e10b.is_legal(chess.Move.from_uci("b3c4"))
    e10c = replay(S0W, [
        "g1f3","g8f6","h1g1","f6h5","f3e5","h5g3","b1c3","g3h1","c3b1","b8a6",
        "b1c3","a6c5","c3b1","c5e4","b1c3","e4g3","h2g3","a7a6"
    ])
    assert e10c.piece_at(chess.H1) == chess.Piece(chess.KNIGHT, chess.BLACK)
    assert e10c.piece_at(chess.G1) == chess.Piece(chess.ROOK, chess.WHITE)
    assert e10c.piece_at(chess.G3) == chess.Piece(chess.PAWN, chess.WHITE)
    assert e10c.piece_at(chess.F2) == chess.Piece(chess.PAWN, chess.WHITE)
    assert e10c.is_legal(chess.Move.from_uci("f2f3"))
    print(f"[E10 OK] R2's 16-ply Sealed-Corner Trap + Wa1-seal (0 moves on a1/b1!) + h1-seal verified: {e10a.fen()}")

    print("\nALL 13 PYTHON-CHESS 2.0.0 CROSS-CHECKS PASSED WITH 0 FAILURES!")

if __name__ == "__main__":
    main()
