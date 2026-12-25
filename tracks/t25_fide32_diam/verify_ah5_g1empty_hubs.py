#!/usr/bin/env python3
"""
Standalone 100% FIDE-legal (`chess 2.0.0`, no `-O`) verifier for the 8 `g1`-EMPTY hubs on
`a5/h5` with `f7` home and `(e_mask & 48) == 48` (`f2->f3` AND `h2->h3`), where BOTH White
knights escaped `g1` BEFORE `f3` and `h3` were pushed (leaving `g1` empty for `Rh1` and both
`WN`s free at `(b1, b4)`, distinct from `WN@g1` and `BN@g1`!).

Also verifies all 4 `(starter in {W, B}) x (end_turn in {W, B})` FIDE games for each of the 8
hubs (32 FIDE games total), preserving ALL 4 castling rights (`KQkq`) with `clock_hub == 1`!
"""
from collections import Counter
import chess

assert __debug__


def verify_fide_game(starter: bool, moves: list[str], target_bfen: str, end_turn: bool, req_rights: int):
    b = chess.Board()
    b.turn = starter
    seen = Counter()
    seen[(b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)] += 1
    for u in moves:
        assert not b.is_game_over(claim_draw=False), f"Premature game over before {u}"
        m = chess.Move.from_uci(u)
        assert m in b.legal_moves, f"Illegal move {u} in {b.fen()}"
        assert not b.is_capture(m), f"Capture {u}"
        b.push(m)
        key = (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)
        seen[key] += 1
        assert seen[key] <= 4, f"5-fold rep on {u}"
        assert b.halfmove_clock < 150, f"75-move draw on {u}"
    assert not b.is_game_over(claim_draw=False), f"Ended in game over: {b.fen()}"
    assert not b.has_legal_en_passant(), f"Legal en passant at hub: {b.fen()}"
    assert b.board_fen() == target_bfen, f"Board mismatch: {b.board_fen()} != {target_bfen}"
    assert b.turn == end_turn, f"Turn mismatch: {b.turn} != {end_turn}"
    assert (b.castling_rights & req_rights) == req_rights, f"Castling lost: {b.castling_rights} vs {req_rights}"
    return b.halfmove_clock, len(moves)


def build_and_verify_g1empty(z: int, e_mask: int):
    assert z in (chess.A5, chess.H5)
    assert (e_mask & 4) == 0 and (e_mask & 48) == 48
    # Pre-pawn sequence: move Ng1 -> f3 -> e5 -> c6 -> b4 (4 White moves, zero captures, zero checks!)
    w_pre = ["g1f3", "f3e5", "e5c6", "c6b4"]
    # Pawn pushes:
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

    # Target board FEN:
    tb = chess.Board()
    tb.remove_piece_at(chess.G1)
    tb.set_piece_at(chess.B4, chess.Piece(chess.KNIGHT, chess.WHITE))
    for u in w_pawns + b_pawns + z_short:
        m = chess.Move.from_uci(u)
        p = tb.remove_piece_at(m.from_square)
        tb.set_piece_at(m.to_square, p)
    target_bfen = tb.board_fen()

    w_wait = ("b1c3", "c3b1")
    b_wait = ("b8c6", "c6b8")
    b_wait_alt = ("g8f6", "f6g8")

    # Build 4 games: (starter, end_turn)
    max_clk = 0
    for starter in (chess.WHITE, chess.BLACK):
        for end_turn in (chess.WHITE, chess.BLACK):
            # Choose parity: after total_plies from starter, turn == end_turn
            # We want last move (or second-to-last move) to be a pawn push so clock_hub <= 1!
            # Strategy:
            #   1. Move Ng1 -> b4 while Black waits on g8<->f6 (never collides with f3/e5/c6/b4!).
            #   2. Push all non-final pawns while the other side waits (Nb1<->c3 / Ng8<->f6).
            #   3. End with z_short or z_long (or final White pawn `h2h3`) matching exact parity!
            # Wait: let's simply interleave `w_seq` and `b_seq` with even wait-pairs on whichever side is shorter,
            # making sure the VERY LAST move is a pawn push (or at most 1 wait ply after the last pawn push -> clock <= 1)!
            b_side = list(b_pawns) + list(z_short)
            w_side = list(w_pre) + list(w_pawns)

            # Determine required lengths (L_w, L_b):
            # If starter==W and end_turn==W: L_w == L_b (Black moves last!).
            # If starter==W and end_turn==B: L_w == L_b + 1 (White moves last!).
            # If starter==B and end_turn==B: L_b == L_w (White moves last!).
            # If starter==B and end_turn==W: L_b == L_w + 1 (Black moves last!).
            need_w_minus_b = 0
            if starter == chess.WHITE and end_turn == chess.BLACK:
                need_w_minus_b = 1
            elif starter == chess.BLACK and end_turn == chess.WHITE:
                need_w_minus_b = -1

            # Adjust z_short vs z_long so parity of (len(w_side) - len(b_side)) matches need_w_minus_b mod 2!
            if ((len(w_side) - len(b_side)) - need_w_minus_b) % 2 != 0:
                b_side = list(b_pawns) + list(z_long)
            assert ((len(w_side) - len(b_side)) - need_w_minus_b) % 2 == 0

            # Pad the shorter list with reversible 2-ply waits BEFORE the final pawn push!
            # Keep the last element of both lists as a pawn push so clock_hub == 0 whenever possible!
            w_last = w_side.pop()
            b_last = b_side.pop()
            while (len(w_side) + 1) - (len(b_side) + 1) < need_w_minus_b:
                w_side.extend(w_wait)
            while (len(w_side) + 1) - (len(b_side) + 1) > need_w_minus_b:
                b_side.extend(b_wait_alt)
            w_side.append(w_last)
            b_side.append(b_last)

            # Interleave from starter:
            moves = []
            wi = bi = 0
            turn = starter
            while wi < len(w_side) or bi < len(b_side):
                if turn == chess.WHITE:
                    moves.append(w_side[wi]); wi += 1
                else:
                    moves.append(b_side[bi]); bi += 1
                turn = not turn
            assert turn == end_turn

            # Verify in chess 2.0.0!
            req = chess.BB_A1 | chess.BB_H1 | chess.BB_A8 | chess.BB_H8
            clk, _ = verify_fide_game(starter, moves, target_bfen, end_turn, req)
            assert clk <= 1, f"clock_hub={clk} > 1 on z={chess.square_name(z)} e={e_mask}"
            max_clk = max(max_clk, clk)
    return target_bfen, max_clk


def main():
    print("=" * 78)
    print("VERIFYING 8 g1-EMPTY HUBS ON f7-HOME a5/h5 WITH (e_mask & 48) == 48 (32 GAMES)")
    print("=" * 78)
    cases = [
        (chess.A5, 48), (chess.A5, 50), (chess.A5, 56), (chess.A5, 58),
        (chess.H5, 48), (chess.H5, 49), (chess.H5, 56), (chess.H5, 57),
    ]
    fens = {}
    for z, em in cases:
        bfen, clk = build_and_verify_g1empty(z, em)
        fens[(chess.square_name(z), em)] = bfen
        print(f"  PASS z={chess.square_name(z)} e={em:2d} g1-EMPTY | clock_hub={clk} | hub_fen={bfen}")
    print(f"ALL {len(cases)}/8 g1-EMPTY hubs verified (32/32 FIDE games, max clock_hub <= 1)!")


if __name__ == "__main__":
    main()
