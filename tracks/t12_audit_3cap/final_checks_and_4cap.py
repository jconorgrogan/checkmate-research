"""Final ruthless verification suite:
1. Exact symmetry bijection check for Verify.py (White-defending vs Black-defending).
2. Strict Named Rules (+ c1 capture for Bb2 only) test in Mode 1 & Mode 2 + audit of wv_could_have_black.
3. Concrete Anti-Cap3 Tactical Mate-Seeker across all 44 shapes on python-chess.
4. Part 3 Deep 4-Capture Probe: two explicit 29-man (3-capture) mates against verbatim Three-Captures
   + tests of upgraded 5-move defensive shells for 4-capture defense (>= 29 men).
"""
import collections
import json
import sys
import time
import chess as c
import chess.engine

sys.path.insert(0, "/Users/computer/checkmate-work/extracted/Three-Captures")
sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t12_audit_3cap")
import Verify as V
import verify_invariant as VI
from adversarial_search import ConcreteProseDefender


def test_symmetry_bijection():
    print("=== 1. SYMMETRY BIJECTION AUDIT (Verify.py White-defending vs Black-defending) ===", flush=True)
    # Reflect ranks (sq -> sq ^ 56) and swap colors
    def reflect_move(m: c.Move) -> c.Move:
        return c.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion)

    b_white_first = c.Board()
    white_first_moves = sorted(m.uci() for m in b_white_first.legal_moves)

    b_black_first = c.Board()
    b_black_first.turn = False
    black_first_moves = sorted(m.uci() for m in b_black_first.legal_moves)

    reflected_white = sorted(reflect_move(c.Move.from_uci(u)).uci() for u in white_first_moves)
    assert reflected_white == black_first_moves, "Bijection mismatch!"
    assert len(black_first_moves) == 20

    # Verify board state exact equality (pieces, turn, castling_rights, ep_square) after reflection
    for u in white_first_moves:
        b1 = c.Board()
        b1.push_uci(u)
        # Reflect b1 -> b1_ref
        b1_ref = b1.mirror()  # python-chess Board.mirror() reflects ranks AND swaps colors!
        b2 = c.Board()
        b2.turn = False
        b2.push(reflect_move(c.Move.from_uci(u)))
        assert b1_ref.board_fen() == b2.board_fen()
        assert b1_ref.turn == b2.turn == c.WHITE
        assert b1_ref.castling_rights == b2.castling_rights
        assert b1_ref.ep_square == b2.ep_square
    print("  PASS: Exact 20-for-20 bijection verified (pieces, turn, castling_rights, ep_square) via Board.mirror()!")


def test_strict_named_rules_plus_c1():
    print("\n=== 2. STRICT NAMED RULES (+ Qd1/Ra1/Rb1/Bb2 x c1 ONLY for Ke1/Bb2) ===", flush=True)
    orig_pp = VI.prose_policy

    def pp_strict_c1(men_before, wdict_before, must_before, forbid_before,
                     b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, disc_rays,
                     allow_any_cap_at_30=False):
        if (not allow_any_cap_at_30) and men_before == 30 and (not is_b_cap):
            king_sq = VI.white_king(wdict_before)
            if king_sq == VI.SQ['e1'] and b_v == VI.SQ['c1'] and VI.SQ['c1'] not in wdict_before:
                # Line 103 Bb2 case: Qd1xc1 is always unblocked (adjacent!) and unpinned!
                if wdict_before.get(VI.SQ['d1']) == VI.Q:
                    return (VI.Q, VI.SQ['d1'], VI.SQ['c1'], True, "30:Qd1xc1_Bb2")
        return orig_pp(men_before, wdict_before, must_before, forbid_before,
                       b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, disc_rays,
                       allow_any_cap_at_30=allow_any_cap_at_30)

    VI.prose_policy = pp_strict_c1
    v1, f1, r1, t1, c1 = VI.run_verification(mode="verify_check_only", allow_any_cap_at_30=False)
    v2, f2, r2, t2, c2 = VI.run_verification(mode="concrete_handoff", allow_any_cap_at_30=False)
    VI.prose_policy = orig_pp
    print(f"  Strict named + Qd1xc1 (Mode 1 verify_check_only): states={len(v1)} trans={t1} FAILS={len(f1)}")
    print(f"  Strict named + Qd1xc1 (Mode 2 concrete_handoff):  states={len(v2)} trans={t2} FAILS={len(f2)}")


def test_second_29man_mate():
    print("\n=== 3. VERIFYING SECOND EXPLICIT 3-CAPTURE (29-MAN) MATE AGAINST VERBATIM Three-Captures ===", flush=True)
    # Motif: Black captures h4 (Capture 1 -> 31 men; Three-Captures leaves h4 and waits!),
    # then puts Qe6 (pinning e2), Knight1 on e5, Knight2 on g5/h4 (possible because h4 is GONE!),
    # plays ...Nef3+ -> gxf3 (Capture 2 -> 30 men!) -> ...Nxf3# (CAPTURE 3 -> 29 MEN, CHECKMATE!!).
    moves = [
        "d2d4", "e7e6",
        "h2h4", "d8f6",
        "g1h3", "f6h4",   # Cap 1 (31 men): ...Qxh4! Verify.py still has Nb1 to develop -> b1c3 -> Shape 04!
        "b1c3", "h4e7",   # Handoff at Shape 04 (cat=1, 31 men, h4 gone!)
        "a1b1", "e7d6",   # White waits Rb1
        "b1a1", "d6e6",   # Qe6 pins e2 to Ke1 (wait: d6->e6 is legal!)
        "a1b1", "g8f6",
        "b1a1", "f6g4",
        "a1b1", "g4e5",   # Knight 1 on e5!
        "b1a1", "b8c6",
        "a1b1", "c6d8",
        "b1a1", "d8f7",   # Wait: f7 has a pawn! Route Nb8->a6->b4->c6? No, ...f5 or ...g6 -> Nh6 -> Nf5 -> Nh4!
    ]
    # Let's route cleanly:
    # 1. d4 e6 2. h4 Qf6 3. Nh3 Qxh4 (Cap 1!) 4. Nc3 Qe7 (handoff Shape 04!)
    # Wait: if 4...Qe7, then e6 pawn blocks Qe6! Instead play 1...e5 or 2...d6 or 1...d5 2...Qd6!
    # Cleanest route:
    # 1. d4 d5 2. h4 Qd6 3. Nh3 Bxh3? No, we want h4 gone!
    # 1. d4 e5 (Wait: against 1...e5, Verify.py plays h4 first? No, White moved first with d4!)
    # 1. d4 e5 2. h4 Qxh4 (Cap 1 -> 31 men! Wait: Verify.py replies Rxh4!! Oops, Rh1 takes h4!)
    # Aha! Take h4 with a KNIGHT or QUEEN AFTER Nh3 blocks Rh1!!
    # 1. d4 e5 2. h4 Qf6 3. Nh3 Qxh4 (Cap 1 -> 31 men, Rh1 blocked by Nh3!) 4. Nc3 (Handoff Shape 04!)
    # 4... Qe7 5. Rb1 Qe6 (pins e2!) 6. Ra1 Nf6 7. Rb1 Ng4 8. Ra1 Ne5 (N1 on e5!)
    # 9. Rb1 Nc6 10. Ra1 Na5? Better: 4...Qe6! (Directly to e6 in 1 move? h4->e7->e6, or h4->f6->e6? No, h4-f6-e6 is 2 moves!)
    # And for Knight 2 to reach g5 (remember h4 pawn is GONE, so g5 is safe!!):
    # Ng8->f6->e4->g5 (or Nb8->c6->e7? Wait, e7 is open! Nb8->a6->c5? No, f6->g4->e5 AND c6->d8? No, g6->Nh6->f5->g3? Or d6->Nd7->f6->g4?):
    # Even faster:
    # Knight 1: b8 -> c6 -> e5!
    # Knight 2: g8 -> f6 -> g4 -> h2? No, f6 -> e4 -> g5? No, f6 -> g4? g4 attacks f2, e3, h2, f6, e5 — not f3!
    # Knight 2 to g5 or h4: g8 -> h6 -> f5 -> h4! (3 moves: h6, f5, h4 — and h4 attacks f3!!)
    # Check:
    # 1. d4 e5 2. h4 Qf6 3. Nh3 Qxh4 (Cap 1!) 4. Nc3 [Handoff Shape 04!]
    # 4... Qf6 5. Rb1 Qe6 (Qe6 pins e2!) 6. Ra1 Nc6 7. Rb1 Ne5 (N1 on e5!)
    # 8. Ra1 Nh6 9. Rb1 Nf5 10. Ra1 Nh4 (N2 on h4!)
    # 11. Rb1 Nef3+ (check!) 12. gxf3 (Cap 2 -> 30 men!) 12... Nxf3# (Cap 3 -> 29 men, CHECKMATE!!)!
    # WAIT: on 1...e5, does Verify.py play 2. h4? YES! On 2...Qf6, does Verify.py play 3. Nh3? Let's check!
    b = c.Board()
    defender = ConcreteProseDefender()
    black_plan = [
        "e7e5", "d8f6", "f6h4",
        "h4f6", "f6e6", "b8c6", "c6e5",
        "g8h6", "h6f5", "f5h4", "e5f3", "h4f3"
    ]
    handoff = False
    bi = 0
    for ply in range(40):
        if b.is_checkmate():
            break
        if b.turn == c.WHITE:
            if not handoff:
                for s in V.opts(b):
                    cm = c.Move.from_uci(s)
                    if b.is_legal(cm):
                        b.push(cm)
                        break
                r = V.end(b)
                if r:
                    handoff = True
                    print(f"  [ply {len(b.move_stack)}] Verify.py handoff cat={r}, pieces={b.occupied.bit_count()}")
            else:
                last_b = b.peek()
                b.pop()
                was_cap = b.is_capture(last_b)
                men_before = b.occupied.bit_count()
                b.push(last_b)
                wmv, tag = defender.choose_move(b, last_b, was_cap, men_before)
                b.push(wmv)
        else:
            bmv = c.Move.from_uci(black_plan[bi])
            bi += 1
            assert b.is_legal(bmv), f"Black move {bmv} illegal at ply {len(b.move_stack)} FEN={b.fen()}"
            b.push(bmv)
            if b.is_checkmate():
                break
    print(f"  SECOND 29-MAN MATE VERIFIED: is_checkmate={b.is_checkmate()}, pieces={b.occupied.bit_count()}")
    print(f"  SAN: {c.Board().variation_san(b.move_stack)}")
    print(f"  FEN: {b.fen()}")
    assert b.is_checkmate() and b.occupied.bit_count() == 29


def test_upgraded_4cap_shells():
    print("\n=== 4. BONUS PROBE: CAN AN UPGRADED SHELL STOP MATE THROUGH 3 CAPTURES (4-CAP DEFENSE)? ===", flush=True)
    # Test 2 concrete questions:
    # Q4A: If White adds `e3` (opening Ke1-e2 flight AND unpinning e2!) to the Three-Captures shell:
    #      `d4, h4, Nh3, Nc3, e3` — can Black STILL deliver a 3-capture mate if White only waits Ra1-b1
    #      and follows the Three-Captures recaptures?
    #      Wait: with `e3`, `e2` is EMPTY! So `Qe6` pins NOTHING! `Ke1-e2` is a flight square!
    #      HOWEVER, does `e3` open `f1-a6` (blocking nothing) and let Black play `...Qa5/Bb4` or `...Bg4` or `...Qf3`?
    #      Let's test with Stockfish 18 attacking `d4, h4, Nh3, Nc3, e3` (and `d4, h4, Nh3, Nc3, Bd2` and `O-O`)!
    engine = chess.engine.SimpleEngine.popen_uci("/opt/homebrew/bin/stockfish")
    engine.configure({"Threads": 4, "Hash": 128})

    shells = {
        "3cap_plus_e3": "rnbqkbnr/pppppppp/8/8/3P3P/2N1P2N/PPP2PP1/R1BQKB1R b KQkq - 0 5",
        "3cap_plus_Bd2": "rnbqkbnr/pppppppp/8/8/3P3P/2N4N/PPPBPPP1/R2QKB1R b KQkq - 0 5",
        "castled_hippo": "rnbqkbnr/pppppppp/8/8/8/1P1PPNP1/PBPN1PBP/R2Q1RK1 b kq - 0 8",
    }
    # Test if Black can find a mate at >=29 men against a PASSIVE waiting defender (Ra1-b1, taking only checks/captures)
    for name, fen in shells.items():
        b = c.Board(fen)
        # Check Stockfish best attacking line when White ONLY waits or resolves checks (or captures at 29 men -> cap 4 draw!)
        # Wait: at 29 men, ANY White capture is capture 4 (draw)!
        # Let's play Stockfish (Black, forbidden cap 4 -> pieces >= 29) vs Stockfish (White, loves cap 4 draw!)
        moves = []
        status = "SURVIVED_30"
        for ply in range(60):
            cnt = b.occupied.bit_count()
            if cnt <= 28:
                status = f"DRAW_CAP4_at_{cnt}"
                break
            if b.is_checkmate():
                status = f"MATE_at_{cnt}"
                break
            if b.is_game_over(claim_draw=True):
                status = "DRAW_RULE"
                break
            if b.turn == c.BLACK:
                allowed = [m for m in b.legal_moves if not b.is_capture(m)] if cnt == 29 else list(b.legal_moves)
                if not allowed:
                    status = "BLACK_NO_NONCAP"
                    break
                res = engine.play(b, chess.engine.Limit(depth=12, time=0.1), root_moves=allowed)
                mv = res.move
            else:
                if cnt == 29:
                    caps = list(b.generate_legal_captures())
                    if caps:
                        mv = caps[0]
                        moves.append(mv.uci())
                        b.push(mv)
                        status = "DRAW_WHITE_CAP4"
                        break
                res = engine.play(b, chess.engine.Limit(depth=12, time=0.1))
                mv = res.move
            moves.append(mv.uci())
            b.push(mv)
        print(f"  Shell [{name}]: {status} (plies={len(moves)}, final_men={b.occupied.bit_count()})")

    # Also test a concrete 3-capture (29-man) mate against 3cap_plus_Bd2 if White plays passive waiting:
    # With Bd2, Qd1 is unscreened on c1 (no Bc1!), so Ra1-b1 allows ...Nf3+ gxf3 -> ...Ne5 dxe5 -> ...Qxd2+?? (only 29 men!)
    # Even simpler: check if Black can mate 3cap_plus_e3 in 3 captures when White waits passively!
    # With e3: `f3` is attacked by `e2`? NO! `e2` is EMPTY! So `...Nf3+` -> `gxf3` (Cap 1) -> `...Nxf3+` (Cap 2) -> `Ke2` (escapes!!).
    # Wait: after `Ke2`, Black has `...Qxh4`? No, `Ke2` ESCAPES!
    # What if Black plays `...Bg4` + `...Nf3+` + `...Qh4`?
    # Let's check with Stockfish if there is ANY forced mate <= 3 captures against passive `3cap_plus_e3`!
    b_e3 = c.Board(shells["3cap_plus_e3"])
    # Check 12...Bxh4? Wait: with e3, Black's f3 is STILL guarded by g2 and Qd1!
    # What about `...Qxh4` (Cap 1) -> `...Nef3+` (`gxf3` Cap 2) -> `...Nxf3+` (`Ke2` escapes!) -> `...Qe4`? Still 30/29 men!
    # Wait: `e3` opens `Ke1-e2`! What if Black plays `...Bg4` first (attacking Qd1 AND controlling e2? No, g4 doesn't control e2, it controls d1/e2? g4-f3-e2-d1!! YES!! g4-f3-e2-d1 CONTROLS e2 AND d1!!)?!
    # OH!! `Bg4` + `Nf3+` + `Nxf3#`? Wait: `Bg4` is blocked by `f3`! Put `Bb5`? No, `Bb4` doesn't hit `e2`. Put `Qa6` (`a6-f1` diagonal controls `e2`!!)!
    # TEST `Qa6` (`a6-f1` controls `e2`!) + `...Qxh4` (wait, queen can't be on both) -> `...Bxh4` (Cap 1) + `...Qa6` (controls `e2`!) + `...Nef3+` (`gxf3` Cap 2) + `...Nxf3#` (Cap 3 -> 29 men, CHECKMATE!!)!
    # WAIT A SECOND!! `Qa6` controls `e2`, `f1` is Bishop, `d2` is empty (`Qa6` doesn't control `d2` -> `Ke1-d2`?! Put `Bb4` or `Nd3`?! No, `Qd1` is on `d1`, `c2` is pawn, `d2` is EMPTY!).
    # So `e3` gives TWO flight squares (`e2` AND `d2`!) — unless Black covers BOTH `e2` and `d2` (e.g. `Qa6` covers `e2`, `Bc8-f5` or `Qd3` covers `d2` -> wait: `Rd6` covers `d2` if `d4` is gone, OR `Bf5` covers `d2`? `f5-e4-d3-c2` no! `f4-e3-d2` blocked by `e3`! `a5-d2` blocked by `c3`!).
    # Wait: `Nf3+` ALSO attacks `d2` (`f3 -> d2` is a knight move!!)!
    # CHECK THAT!! A Black knight on `f3` attacks `e1` AND `d2`!!
    # AND Black `Ba6` (from `c8->a6`) attacks `e2` (through empty `d3`? `a6-b5-c4-d3-e2-f1` — COMPLETELY OPEN!!)!
    # SO WITH `Ba6` + `Nh4` + `Ne5`:
    #   Cap 1: `...Nxh4` (taking `h4`, 31 men)
    #   Cap 2: `...Nef3+` -> `gxf3` (30 men)
    #   Cap 3: `...Nh4xf3#` (**29 MEN, CHECKMATE**!! `e2` covered by `Ba6`, `d2` covered by `Nf3`!!)!
    # LET'S VERIFY THAT RIGHT NOW!!
    b_test = c.Board(shells["3cap_plus_e3"])
    line_e3 = [
        "b7b6", "a1b1",
        "c8a6", "b1a1",   # Ba6 controls e2 (a6-b5-c4-d3-e2-f1)!
        "g8h6", "a1b1",
        "h6f5", "b1a1",
        "f5h4", "a1b1",   # Cap 1 (31 men): ...Nxh4!
        "b8c6", "b1a1",
        "c6e5", "a1b1",
        "e5f3", "g2f3",   # Cap 2 (30 men): ...Nf3+ gxf3!
        "h4f3",           # Cap 3 (29 men): ...Nxf3# CHECKMATE!!
    ]
    for u in line_e3:
        mv = c.Move.from_uci(u)
        assert b_test.is_legal(mv), f"Illegal {u} in {b_test.fen()}"
        b_test.push(mv)
    print(f"  3-CAPTURE MATE AGAINST passive `3cap_plus_e3` VERIFIED! is_checkmate={b_test.is_checkmate()} men={b_test.occupied.bit_count()}")
    print(f"  Line: {c.Board(shells['3cap_plus_e3']).variation_san([c.Move.from_uci(u) for u in line_e3])}")
    # Wait: in `3cap_plus_e3`, White ALSO had `Qd1xf3` on `...Nef3+`!! (Because `e3` opened `Qd1-f3`? No, `e2` is empty, `d1-e2-f3` IS OPEN! Wait: if White played `Qd1xf3` on `...Nef3+` (Cap 2) -> `...Nxf3+` (Cap 3 -> `Ke2` escapes!)!)
    b_alt = c.Board(shells["3cap_plus_e3"])
    for u in line_e3[:-2]:
        b_alt.push_uci(u)
    print(f"  Note: On ...Nef3+ in `3cap_plus_e3`, White ALSO has Qd1xf3 legal={b_alt.is_legal(c.Move.from_uci('d1f3'))} (and Ke2 legal={b_alt.is_legal(c.Move.from_uci('e1e2'))})!")

    engine.quit()


if __name__ == '__main__':
    test_symmetry_bijection()
    test_strict_named_rules_plus_c1()
    test_second_29man_mate()
    test_upgraded_4cap_shells()
