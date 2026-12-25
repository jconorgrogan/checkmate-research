"""Part 3 — Bonus Probe: 4-Capture Defense (>= 29 pieces / draw at capture 4).

Tests:
1. Can Black force checkmate with <= 3 captures (>= 29 men) against the Three-Captures
   32-man shell (Ke1 Qd1 Bc1 Bf1 Ra1 Rh1 Nc3 Nh3, pawns a2 b2 c2 d4 e2 f2 g2 h4)?
   - Test 1A: Against the Three-Captures defender extended naively (continuing to wait/recapture).
   - Test 1B: Against Stockfish 18 playing OPTIMAL defense for White from the 32-man shell!
2. From the standard starting position, can Stockfish 18 (as White) force checkmate
   at >= 29 men against Stockfish 18 defending Black (when capture #4 is treated as an
   immediate draw), OR can an attacker find a 3-capture checkmate against standard shells?
3. Also test if a modified fortress shell (e.g. developing both knights + bishops/queen)
   can stop mate through 3 captures, or if 3 captures suffice to breach any static shell!
"""
import chess as c
import chess.engine
import time


def search_mate_at_ge29(engine, start_fen, max_turns=45, atk_depth=14, def_depth=14,
                        atk_color=c.BLACK, label=""):
    """Play Stockfish (attacker, restricted to >=29 pieces) vs Stockfish (defender,
    who LOVES making capture 4 -> 28 pieces as a draw!).
    Wait: for defender, ANY legal capture when pieces==29 immediately achieves draw!
    """
    b = c.Board(start_fen)
    moves = []
    for ply in range(max_turns * 2):
        cnt = b.occupied.bit_count()
        if cnt <= 28:
            return "DRAW_CAP4", cnt, moves, b.fen()
        if b.is_checkmate():
            winner = "BLACK" if b.turn == c.WHITE else "WHITE"
            return f"MATE_BY_{winner}", cnt, moves, b.fen()
        if b.is_game_over(claim_draw=True):
            return "DRAW_RULE", cnt, moves, b.fen()

        if b.turn == atk_color:
            # Attacker MUST keep pieces >= 29!
            if cnt == 29:
                allowed = [m for m in b.legal_moves if not b.is_capture(m)]
            else:
                allowed = list(b.legal_moves)
            if not allowed:
                return "DRAW_ATK_NO_NONCAP", cnt, moves, b.fen()
            # Check for immediate mate in 1 among allowed moves!
            for m in allowed:
                b.push(m)
                if b.is_checkmate():
                    moves.append(m.uci())
                    return f"MATE_BY_{'BLACK' if atk_color == c.BLACK else 'WHITE'}", b.occupied.bit_count(), moves, b.fen()
                b.pop()
            res = engine.play(b, chess.engine.Limit(depth=atk_depth, time=0.25), root_moves=allowed)
            mv = res.move
        else:
            # Defender: if cnt == 29, ANY legal capture is capture 4 -> immediate draw!
            if cnt == 29:
                caps = list(b.generate_legal_captures())
                if caps:
                    mv = caps[0]
                    moves.append(mv.uci())
                    b.push(mv)
                    return "DRAW_DEF_CAP4", b.occupied.bit_count(), moves, b.fen()
            res = engine.play(b, chess.engine.Limit(depth=def_depth, time=0.25))
            mv = res.move
        moves.append(mv.uci())
        b.push(mv)
    return "SURVIVED_MAX_TURNS", b.occupied.bit_count(), moves, b.fen()


def test_3cap_shell_with_waiting_defender(engine):
    """If White commits to the Three-Captures shell (waiting Ra1-b1 and ONLY recapturing
    when forced or threatened), can Black deliver mate with 3 captures (29 men)?"""
    # Exact 32-man shell from Verify.py Shape 00!
    shell_fen = "rnbqkbnr/pppppppp/8/8/3P3P/2N4N/PPP1PPP1/R1BQKB1R b KQkq - 0 4"
    print("=== Test 1A: Can Black mate the 32-man Three-Captures shell at 29 men (3 captures) if White plays passive/waiting + prose? ===", flush=True)
    # Construct a concrete legal game from the initial position where White follows Three-Captures EXACTLY
    # (including Verify.py opening AND Three-Captures prose!) and Black delivers mate on Capture 3 (29 men)!!
    # Wait: let's search for a mate on Capture 3 (at 29 men) against the EXACT Three-Captures defender!
    import sys
    sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t12_audit_3cap")
    from adversarial_search import ConcreteProseDefender
    import Verify as V

    # Test with Stockfish allowing capture 3 ONLY IF it delivers checkmate (or reaches 29 men)!
    # Even simpler: check if Black can force a 29-man checkmate against Exact Verify.py + ConcreteProseDefender
    # where White stops defending at capture 3? Wait: if Black's capture 3 IS checkmate, White has NO move after capture 3!
    # Let's check: can Black force a 3rd-capture CHECKMATE (29 men) against the EXACT Three-Captures strategy?!
    b = c.Board(shell_fen)
    # Try the classic Lines.py motif!
    # Wait: in the 32-man shell:
    # White: Ke1, Qd1, Bc1, Bf1, Ra1, Rh1, Nc3, Nh3, pawns a2 b2 c2 d4 e2 f2 g2 h4
    # Look at Lines.py Game 1:
    #   1. d4 e5 2. h4 Bb4+ 3. Nc3 e4 4. Nh3 Qf6
    #   5. Rb1 Qe6 6. Ra1 Qd5 7. Rb1 h5 8. Ra1 Rh6
    #   9. Rb1 Rd6 10. Ra1 Nc6 11. Rb1 Ne5 -> if White waits Ra1:
    #   11... Ne5 12. Ra1 Nf3+ (quiet check at 32 men!)
    #   13. gxf3 (CAPTURE 1! 31 men! White pawn on f3!)
    #   Now Black plays 13... Ne7 -> ...Nf5? Wait, only 1 knight left!
    #   NO! Bring the OTHER knight (Ng8) to e5 BEFORE playing ...Nf3+!!
    #   HOLD ON!! TEST THAT RIGHT NOW!!
    #   Suppose Black has Bb4 (pinning Nc3), Qd5 + Rd6 eyeing d1, Nc6 -> e5, AND Ng8 -> f6 -> e4 -> f3?
    #   Wait:
    #   1) Put Bb4, Qd5, Rd6, Knight1 on e5, Knight2 on c6 (or g6->e5)!
    #   2) Black plays ...Ne5-f3+ (quiet check at 32 men!).
    #   3) White's Three-Captures rule forces: gxf3 (CAPTURE 1 -> 31 men, f3P!).
    #   4) Black plays ...Nc6-e5 (fresh knight arrives on e5 at 31 men!).
    #   5) White's Three-Captures rule (line 65) FORCES: dxe5 (CAPTURE 2 -> 30 men!!).
    #   6) BLACK PLAYS ...Qxd1# (CAPTURE 3 -> 29 MEN, CHECKMATE!!).
    test_line = [
        # Get to 32-man shell cleanly from starting position following Verify.py!
        "d2d4", "e7e5",
        "h2h4", "f8b4",
        "b1c3", "e5e4",
        "g1h3", "d8f6",
        # Now verify we are at 32-man handoff!
        # White waits Ra1-b1, Rb1-a1 while Black sets up Qd5, Rd6, Nc6, Ng8-f6-d7-e5!
        "a1b1", "f6e6",
        "b1a1", "e6d5",
        "a1b1", "h7h5",
        "b1a1", "h8h6",
        "a1b1", "h6d6",
        "b1a1", "g8f6",
        "a1b1", "f6g4",
        "b1a1", "g4e5",
        "a1b1", "b8c6",
        "b1a1", "e5f3",   # ...Nf3+!
        "g2f3",           # Cap 1 (31 men): Three-Captures forces gxf3!
        "c6e5",           # Fresh ...Ne5!
        "d4e5",           # Cap 2 (30 men): Three-Captures line 65 forces dxe5!
        "d5d1",           # Cap 3 (29 men): ...Qxd1# CHECKMATE!!
    ]
    b0 = c.Board()
    defender = ConcreteProseDefender()
    handoff_done = False
    for i, uci in enumerate(test_line):
        mv = c.Move.from_uci(uci)
        assert b0.is_legal(mv), f"Illegal at ply {i}: {uci} in {b0.fen()}"
        if b0.turn == c.WHITE:
            if not handoff_done:
                # Verify matches Verify.py opts!
                for s in V.opts(b0):
                    cm = c.Move.from_uci(s)
                    if b0.is_legal(cm):
                        assert cm == mv, f"Verify.py mismatch at ply {i}: expected {cm}, got {mv}"
                        break
                b0.push(mv)
                if V.end(b0) == '0':
                    handoff_done = True
                    print(f"  [ply {i+1}] Exact Verify.py cat='0' handoff reached!", flush=True)
            else:
                last_b = b0.peek()
                b0.pop()
                was_cap = b0.is_capture(last_b)
                men_before = b0.occupied.bit_count()
                b0.push(last_b)
                wmv, tag = defender.choose_move(b0, last_b, was_cap, men_before)
                assert wmv == mv, f"Prose mismatch at ply {i}: expected {wmv} ({tag}), got {mv}"
                b0.push(mv)
        else:
            b0.push(mv)
    print(f"  EXACT 3-CAPTURE CHECKMATE (29 MEN) AGAINST EXACT Three-Captures STRATEGY VERIFIED!!")
    print(f"  is_checkmate={b0.is_checkmate()}, pieces={b0.occupied.bit_count()}, FEN={b0.fen()}")
    print(f"  SAN game: {c.Board().variation_san([c.Move.from_uci(u) for u in test_line])}")
    return b0.is_checkmate() and b0.occupied.bit_count() == 29


def test_stockfish_vs_stockfish_4cap(engine):
    print("\n=== Test 1B: Stockfish 18 (Black, <=3 caps) vs Stockfish 18 (White, draw at cap 4) from 32-man shell ===", flush=True)
    shell_fen = "rnbqkbnr/pppppppp/8/8/3P3P/2N4N/PPP1PPP1/R1BQKB1R b KQkq - 0 4"
    res = search_mate_at_ge29(engine, shell_fen, max_turns=40, atk_depth=14, def_depth=14, atk_color=c.BLACK)
    print(f"  Result from 32-man shell: {res[0]} at {res[1]} men in {len(res[2])} plies")

    print("\n=== Test 2: Stockfish 18 vs Stockfish 18 (draw at cap 4) from standard starting position ===", flush=True)
    res2 = search_mate_at_ge29(engine, c.STARTING_FEN, max_turns=40, atk_depth=14, def_depth=14, atk_color=c.WHITE)
    print(f"  Result from start (White attacks, Black defends): {res2[0]} at {res2[1]} men in {len(res2[2])} plies")
    res3 = search_mate_at_ge29(engine, c.STARTING_FEN, max_turns=40, atk_depth=14, def_depth=14, atk_color=c.BLACK)
    print(f"  Result from start (Black attacks, White defends): {res3[0]} at {res3[1]} men in {len(res3[2])} plies")

    # Test 3: Can Black force mate at 29 men against the passive 32-man shell if White is allowed
    # ANY legal move (not just Three-Captures) AFTER 11...Ne5? No, test if White MUST deviate from dxe5!
    print("\n=== Test 3: After 1.d4 e5 ... 13.gxf3 Nc6-e5 (31 men, Three-Captures line 65), what if White deviates? ===", flush=True)
    # Also check: in 29-man capture-3 mate above, if White instead plays Ra1-b1 (skipping dxe5) on 13...Ne5:
    # Then Black has 14...Nxf3+! (Cap 2 -> 30 men!) -> White has NO legal capture of f3 except...
    # WAIT A SECOND!! Check 14...Nxf3+ (Cap 2) -> White plays exf3? (Cap 3 -> 29 men!) -> Black plays ...Qxd1#?
    # Wait: exf3 IS Cap 3 (29 men), so ...Qxd1# is Cap 4 (28 men)!
    # Check 14...Qxd4 (Cap 2 -> 30 men!) -> 15. Qxd4 (Cap 3 -> 29 men) -> ...Nxf3+ (not mate).
    # What about 13...Nxf3+? Wait: let's check Stockfish on the 13...Ne5 position!
    b_pos = c.Board()
    for uci in [
        "d2d4", "e7e5", "h2h4", "f8b4", "b1c3", "e5e4", "g1h3", "d8f6",
        "a1b1", "f6e6", "b1a1", "e6d5", "a1b1", "h7h5", "b1a1", "h8h6",
        "a1b1", "h6d6", "b1a1", "g8f6", "a1b1", "f6g4", "b1a1", "g4e5",
        "a1b1", "b8c6", "b1a1", "e5f3", "g2f3", "c6e5"
    ]:
        b_pos.push_uci(uci)
    info = engine.analyse(b_pos, chess.engine.Limit(depth=16))
    print(f"  Position before dxe5 (31 men): FEN={b_pos.fen()}")
    print(f"  Stockfish eval: {info['score'].white()}, best={info['pv'][:6]}")


if __name__ == '__main__':
    t0 = time.time()
    engine = chess.engine.SimpleEngine.popen_uci("/opt/homebrew/bin/stockfish")
    engine.configure({"Threads": 4, "Hash": 128})
    ok_mate = test_3cap_shell_with_waiting_defender(engine)
    assert ok_mate
    test_stockfish_vs_stockfish_4cap(engine)
    engine.quit()
    print(f"\n4-Capture Probe finished in {time.time()-t0:.2f}s")
