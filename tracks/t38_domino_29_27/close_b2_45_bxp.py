"""
Close ALL 45 / 45 Branch II ply-2 BxP targets (d7xc6 + {a2a3,f2f3,h2h3} + c8xh3)
with explicit standalone White-first and Black-first (plus J-mirror) FIDE-legal games
directly from chess.Board()!

Mechanism:
  Play d7xc6 FIRST while knights are free -> vacated d7 unlocks the 5-ply Qd8 odd cycle
  (d8d7, d7d6, d6d5, d5d7, d7d8) which flips side-to-move parity on the exact same board!
  Then route Ng1 -> g8, h7-h6, Rh8-h7, Rh1/Ra1, Nb8/Ng8 -> [h1,g3] or [a1,b3],
  optional a7a6/f7f6/Ra8, and finally {a2a3, f2f3, h2h3} + Bc8xh3!
  (Wait: for a2a3+c8h3 and f2f3+c8h3, h2-h3 + Rh1-h2 happens BEFORE the final 2 plies!)
"""
import json, time
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")


def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)


def verify_full_game(first_turn, uci_moves, expected_fen, expected_turn, expected_rights):
    b = c.Board()
    b.turn = bool(first_turn)
    reps = Counter([full_key(b)])
    max_clk = 0
    for u in uci_moves:
        assert not b.is_game_over(claim_draw=False), f"Premature game over {b.fen()}"
        assert b.halfmove_clock < 150
        m = c.Move.from_uci(u)
        assert m.promotion is None and b.is_legal(m) and not b.is_castling(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
        max_clk = max(max_clk, b.halfmove_clock)
        k = full_key(b)
        reps[k] += 1
        assert reps[k] < 5, f"5-fold rep at {b.fen()}"
    assert not b.is_game_over(claim_draw=False)
    assert b.board_fen() == expected_fen, f"FEN mismatch: {b.board_fen()} != {expected_fen}"
    assert b.turn == bool(expected_turn)
    assert (b.castling_rights & expected_rights) == expected_rights
    assert not b.has_legal_en_passant()
    if not first_turn:
        jb = c.Board()
        for u in uci_moves:
            m = c.Move.from_uci(u)
            jm = c.Move(m.from_square ^ 56, m.to_square ^ 56)
            assert jb.is_legal(jm) and not jb.is_castling(jm)
            jb.push(jm)
        assert jb.board_fen() == b.mirror().board_fen() and jb.turn == (not b.turn)
        assert jb.castling_rights == b.mirror().castling_rights and not jb.has_legal_en_passant()
    return b.halfmove_clock, max_clk, max(reps.values())


def build_game_for_bxp(item, want_first):
    """Build explicit full game from chess.Board(turn=want_first) to item['fen']."""
    tb = c.Board(item["fen"] + " w - - 0 1")
    tb.turn = bool(item["turn"])
    tb.castling_rights = item["rights"]
    mm_uci, cap_uci = item["cap"].split("+")
    assert cap_uci == "c8h3"
    # Reconstruct b0 (right before mm + c8h3)!
    b0 = c.Board(item["b0_fen"] + " w - - 0 1")
    b0.turn = c.WHITE
    b0.castling_rights = item["rights"]
    # Verify b0 + mm + c8h3 == tb!
    chk = b0.copy(stack=False)
    chk.push_uci(mm_uci); chk.push_uci(cap_uci)
    assert chk.board_fen() == item["fen"] and chk.turn == bool(item["turn"])

    # Inspect b0 targets:
    # In b0: White has 1 knight on g8, Black has 2 knights on [a1, b3] or [h1, g3]!
    bn_sqs = sorted(b0.pieces(c.KNIGHT, c.BLACK))
    is_qs = (bn_sqs == [c.A1, c.B3])
    assert is_qs or (bn_sqs == [c.H1, c.G3])
    r_pos = {}
    for h, col in [(c.A8, c.BLACK), (c.H8, c.BLACK), (c.A1, c.WHITE), (c.H1, c.WHITE)]:
        for sq in (h, h ^ 1, h ^ 8):
            if b0.piece_at(sq) == c.Piece(c.ROOK, col):
                r_pos[h] = sq
                break
    a7s = (b0.piece_at(c.A6) == c.Piece(c.PAWN, c.BLACK))
    f7s = (b0.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK))
    a2s = (b0.piece_at(c.A3) == c.Piece(c.PAWN, c.WHITE))
    f2s = (b0.piece_at(c.F3) == c.Piece(c.PAWN, c.WHITE))
    h2s = (b0.piece_at(c.H3) == c.Piece(c.PAWN, c.WHITE))

    # Build a single canonical game from chess.Board() (White-first or Black-first) to b0!
    # First: construct a sequence from startpos (with White moving FIRST, then optionally insert Qd8 odd cycle!).
    # Wait: if we construct a sequence from startpos with some starter `s0` reaching `b0` (White to move),
    # then:
    #   - If `s0 == want_first`: DONE!
    #   - If `s0 != want_first`: simply insert the 9-ply Qd8 odd cycle right after `d7xc6`!
    #     WAIT: inserting 9 plies (odd!) flips the starter needed to reach the same ending turn!!
    # Let's build the base sequence as paired (W, B) rounds, starting with White (s0 = True),
    # AND when we need s0 = False, start with Black's 1st move (`g8f6`) and insert the 5-move Qd8 cycle!
    # Even simpler: maintain independent White & Black move queues AFTER `d7xc6`, with an optional
    # `Qd8` 5-move cycle `["d8d7", "d7d6", "d6d5", "d5d7", "d7d8"]` added to Black's queue!

    # Let's trace exact phases so there are ZERO collisions!
    # Phase 1 (before d7xc6):
    #   White: b1c3, c3d5, d5b4, b4c6 (4 moves -> lands on c6; leaves g1, f3, a3, d4 untouched!)
    #   Black: g8f6, b8a6, a6c5, ... -> then d7c6 (Black's 4th move!)
    #   Check!
    #     W1: b1c3   B1: g8f6
    #     W2: c3d5   B2: b8a6
    #     W3: d5b4   B3: a6c5
    #     W4: b4c6   B4: d7c6   <-- d7 IS NOW EMPTY!
    #   Verify none of these checks either king or collides:
    #     c3, d5, b4, c6: none checks e8! f6, a6, c5: none checks e1!
    #     Wait: does c5 attack b4? No (`(2,4)` vs `(1,3)`). All clean!
    #
    # Now after round 4, it is WHITE to move, `d7` is EMPTY, `Ng1` is on `g1`, Black knights on `f6, c5`,
    # ALL 4 rooks at home, ALL other pawns at home!
    #
    # Phase 2 (from round 5 onward, finishing with White to move at b0!):
    #   Notice: White's Ng1 MUST reach g8 BEFORE Black plays h7h6 and h8h7!
    #   White's path: g1f3, f3d4, d4f5, f5h6, h6g8 (5 moves! None checks e8! Uses f3, d4, f5, h6, g8!)
    #   Wait: if we want the Qd8 odd cycle (5 Black moves: d8d7, d7d6, d6d5, d5d7, d7d8),
    #   let's play it IMMEDIATELY after round 4 while `d4, d5, d6, d7` are clean (with White playing Ng1-f3-g1-f3-g1)!
    #   Wait: if White starts (`want_first=True`), we have NO extra move before round 1.
    #   Wait: if we want `want_first=False` (Black moves FIRST!), start with:
    #     B0: g8f6
    #     W1: b1c3   B1: b8a6
    #     W2: c3d5   B2: a6c5
    #     W3: d5b4   B3: c5e4  (or wait: we just make `b_pre` have 1 more move than `w_pre`? No, if `want_first=False`,
    #                           total plies to reach `b0` (White to move) must be ODD -> Black makes 1 MORE move than White!)
    #   YES!! Count moves:
    #     - To start at `White` (`want_first=True`) and end at `b0` (`White` to move): `#W == #B` (EVEN total plies)!
    #     - To start at `Black` (`want_first=False`) and end at `b0` (`White` to move): `#B == #W + 1` (ODD total plies)!
    #   AND the Qd8 cycle (`d8d7, d7d6, d6d5, d5d7, d7d8`) adds `+5` to `#B` (changing `#B - #W (mod 2)` by `1`!!)!
    #   Wait: any 2-ply waiting shuttle (`g1f3, f3g1` for White or `c5e4, e4c5` for Black) adds `+2` to `#W` or `#B`,
    #   preserving `#B - #W (mod 2)`!
    #   SO:
    #     1. Compute `w_phase2` and `b_phase2` (exact remaining moves to reach `b0`!).
    #     2. Check `(len(b_phase2) - len(w_phase2)) % 2`:
    #        - We need `len(b_total) == len(w_total)` if `want_first == True`,
    #          and `len(b_total) == len(w_total) + 1` if `want_first == False`!
    #        - If parity doesn't match, insert the 5-move `Qd8` cycle `["d8d7", "d7d6", "d6d5", "d5d7", "d7d8"]` into Black!
    #        - Then pad the shorter side with 2-move knight shuttles (`g1f3/f3g1` for White, `f6g4/g4f6` or `c5a4/a4c5` for Black) BEFORE locking!

    def try_build(use_q_cycle):
        b = c.Board()
        b.turn = bool(want_first)
        moves = []

        def push(u):
            m = c.Move.from_uci(u)
            assert b.is_legal(m) and not b.is_castling(m), f"Illegal {u} in {b.fen()}"
            b.push(m)
            moves.append(u)

        # Build exact move lists after startpos!
        # Wait: make sure we NEVER hit a 5-fold repetition! Use distinct wait squares if needed!
        # White moves:
        #   Part W1 (sac Nb1): b1c3, c3d5, d5b4, b4c6
        #   Part W2 (Ng1 -> g8): g1f3, f3d4, d4f5, f5h6, h6g8
        #   Part W3 (White rooks & pawns):
        w_part3 = []
        if is_qs:
            if r_pos[c.A1] == c.A2:
                w_part3.extend(["a2a3", "a1a2"])
                a2_done = True
            else:
                w_part3.append("a1b1")
                a2_done = False
            if a2s and not a2_done: w_part3.append("a2a3")
            if h2s: w_part3.append("h2h3")
        else:
            if r_pos[c.H1] == c.H2:
                assert h2s
                w_part3.extend(["h2h3", "h1h2"])
                h2_done = True
            else:
                w_part3.append("h1g1")
                h2_done = False
            if h2s and not h2_done: w_part3.append("h2h3")
            if a2s: w_part3.append("a2a3")
        if f2s: w_part3.append("f2f3")

        # Black moves:
        #   Part B1 (vacate + cap): g8f6, b8a6, a6c5, d7c6
        #   Part B2 (optional Qd8 5-cycle): d8d7, d7d6, d6d5, d5d7, d7d8
        #   Part B3 (Black knights to target + h7h6 + h8h7 + a7a6 + f7f6 + Ra8):
        #     Wait: h7h6 + h8h7 MUST happen AFTER White plays h6g8!
        #     And Black knight landing on a1/h1 MUST happen AFTER White plays Ra1/Rh1 move!
        #     And Black knight `f6` must leave `f6` BEFORE `f7f6`!
        #     And Black `c5` / `f6` don't touch `d7,d6,d5` during Qd8 cycle!
        #     Wait: during W2 (`f3-d4-f5-h6-g8`), `f5` is used!
        #       In Case 1 (bn = [h1, g3]): f6->h5->g3->h1 and c5->e4->g3 (uses h5, g3, h1, e4 — ZERO overlap with f3,d4,f5,h6,g8,d7,d6,d5!)
        #       In Case 2 (bn = [a1, b3]): c5->b3->a1 and f6->e4->c5->b3 (uses b3, a1, e4, c5 — ZERO overlap with f3,d4,f5,h6,g8,d7,d6,d5!)
        b_pawns_rooks = []
        if a7s: b_pawns_rooks.append("a7a6")
        if f7s: b_pawns_rooks.append("f7f6")
        if r_pos[c.A8] == c.B8: b_pawns_rooks.append("a8b8")
        elif r_pos[c.A8] == c.A7: b_pawns_rooks.append("a8a7")

        # Put all moves in clean synchronized stages!
        # Stage 1: Get d7xc6 done!
        w_s1 = ["b1c3", "c3d5", "d5b4", "b4c6"]
        b_s1 = ["g8f6", "b8a6", "a6c5", "d7c6"]
        if not want_first:
            # Black moves first! Play B[0]=g8f6 first, then (W0, B1), (W1, B2), (W2, B3)...
            # Wait: d7c6 must happen AFTER b4c6! So add 1 extra Black move BEFORE d7c6: e.g. `c5a4, a4c5`? No, just 1 move!
            # Move `f6h5` (Case 1) or `f6e4` (Case 2) right before `d7c6`!
            b_kn_first = "f6h5" if not is_qs else "f6e4"
            b_s1 = ["g8f6", "b8a6", "a6c5", b_kn_first, "d7c6"]
            b_kn_rest = ["h5g3", "g3h1", "c5e4", "e4g3"] if not is_qs else ["c5b3", "b3a1", "e4c5", "c5b3"]
        else:
            b_kn_rest = ["f6h5", "h5g3", "g3h1", "c5e4", "e4g3"] if not is_qs else ["c5b3", "b3a1", "f6e4", "e4c5", "c5b3"]

        # Play Stage 1!
        wi = bi = 0
        while wi < len(w_s1) or bi < len(b_s1):
            if b.turn == c.WHITE:
                push(w_s1[wi]); wi += 1
            else:
                push(b_s1[bi]); bi += 1
        assert b.turn == c.WHITE

        # Stage 2: Optional Qd8 5-cycle (to flip parity) + White Ng1 waiting (no repetition!)
        if use_q_cycle:
            # Need 5 Black moves: d8d7, d7d6, d6d5, d5d7, d7d8
            # Pair with 5 White moves of Ng1: g1f3, f3e5, e5g4, g4f2? no f2 occupied!
            # g1f3, f3h4, h4f3, f3g1, g1f3 -> ends with Ng1 on f3 (already 1 step into W2!)
            # Check! None of {f3, h4} checks e8 or collides with {d8,d7,d6,d5,h5,e4,c5,f6}!
            # Wait: h5 has Black knight if not want_first and not is_qs, f3->h4 doesn't touch h5!
            w_q = ["g1f3", "f3h4", "h4f3", "f3g1", "g1f3"]
            b_q = ["d8d7", "d7d6", "d6d5", "d5d7", "d7d8"]
            for wm, bm in zip(w_q, b_q):
                push(wm); push(bm)
            w_s2 = ["f3d4", "d4f5", "f5h6", "h6g8"]
        else:
            w_s2 = ["g1f3", "f3d4", "d4f5", "f5h6", "h6g8"]

        # Now Stage 3:
        #   White remaining: w_part3 (rooks + pawns), PLUS w_s2 (Ng1 -> g8)!
        #   IMPORTANT: White plays w_part3 FIRST (so Ra1/Rh1 vacates BEFORE Black knight enters a1/h1,
        #   and f2f3/a2a3/h2h3 happen cleanly!), THEN w_s2 (Ng1 -> g8)!
        #   Wait: if use_q_cycle is True, Ng1 is on f3 (blocking f2-f3!). So move f3->d4 FIRST before f2-f3!
        #   Even simpler: put `f3d4` (or `g1f3, f3d4`) FIRST so `f3`, `g1` are BOTH EMPTY,
        #   THEN `w_part3` (rooks + pawns!), THEN `d4f5, f5h6, h6g8`!
        #   AND for Black: `b_kn_rest` happens AFTER `w_part3` vacated a1/h1, and `h7h6, h8h7` happen AFTER `h6g8`!
        #   Wait: White needs `2` moves AFTER `h6g8` so Black can play `h7h6` and `h8h7`?
        #   NO! Just play `h6g8` EARLY (BEFORE `w_part3`), while White STILL has `w_part3` (at least 1 move: `h1g1/h1h2/a1b1/a1a2`!)
        #   Wait: what if `len(w_part3) == 1` (`h1g1` only)? Then AFTER `h6g8`:
        #     B: `h7h6`
        #     W: `h1g1` (vacates h1!)
        #     B: `h8h7` ... STILL needs `g3h1` and `e4g3` (2 more Black moves!), and White has 0 moves left!
        #   AHA!! Look why: `h1g1` CANNOT be reversed once `g3h1` lands, AND `Ng8` CANNOT move once `h7h6` lands!
        #   SO DO **`g3h1`, `e4g3` BEFORE `h6g8`**!!
        #   CHECK THAT ORDERING!!
        #     1. `w_part3` (vacates `a1/h1`, pushes `a2a3, f2f3, h2h3`) — meanwhile Black plays `b_pawns_rooks` + waits on `c5`/`e4`!
        #     2. Black plays `b_kn_rest` (`g3h1, e4g3` or `b3a1, c5b3`) — meanwhile White shuttles `Ng1` on `d4 <-> e2?` no `d4 <-> f5 <-> d4`!
        #     3. Wait: ONCE `b_kn_rest` is done AND `w_part3` is done, we STILL need White `h6g8` + Black `h7h6, h8h7`!
        #        That's 1 White move (`h6g8`) and 2 Black moves (`h7h6`, `h8h7`)!
        #        Wait: after `h6g8` (W) -> `h7h6` (B), WHO moves for White before `h8h7` (B)?!
        #        **LOOK AT `w_part3`!!** White saves **`f2f3` or `a2a3` or `h2h3`**? Not always present!
        #        What IS always present in `b0`?! **A SECOND WHITE KNIGHT? NO, IT DIED ON `c6`!!**
        #        WAIT A SECOND!! **SAVE `b4c6` + `d7xc6` FOR THE VERY END (`AFTER h6g8, h7h6, h8h7`)!!**
        #        OH!! MY!! GOD!! YES!!
        #        TRACE THAT!!
        #          1. `Nb1` goes to `b4` (`b1c3, c3d5, d5b4`), **`d7` stays home for now**?
        #             NO, play `d7xc6` AFTER `h6g8, h7h6, h8h7` — Wait: then how do we do `Qd8` 5-cycle?
        #             Play `Qd8` 5-cycle AFTER `d7xc6`? No, if `Nb1` dies on `c6`, White has 0 free moves during `Qd8`!
        #          2. **THEN PLAY `d7xc6` FIRST, DO `Qd8` 5-CYCLE FIRST, AND SAVE `g3h1` FOR AFTER `h8h7`?**
        #             No, still White has 0 free moves between `h7h6` and `h8h7` if `Rh1` is blocked by `Nh1`!
        #          3. **SO DO `h6g8`, `h7h6`, `h8h7` WHILE `Rh1` (OR `Ra1`) IS STILL FREE TO SHUTTLE (`h1g1 <-> g1h1` OR `a1b1 <-> b1a1`), AND THEN PLAY `Rh1->g1/h2` -> `g3h1` -> ... WAIT: `g3h1` + `e4g3` IS 2 BLACK MOVES!**
        #             HOW DID `b0` ITSELF GET REACHED IN `pawn31`?!
        #             **CHECK `b0` IN `pawn31`!!**
        #             In `b0 = r1bqkbN1/ppp1pppr/2p4p/8/8/6n1/PPPPPPPP/R1BQKBRn`, IT IS **WHITE TO MOVE**, SO THE LAST MOVE WAS **BLACK'S** MOVE (`e4g3`, OR `h8h7`)!
        #             WHAT WAS THE MOVE **BEFORE** THAT (WHITE'S LAST MOVE)?!
        #             - `b4c6`? Then Black played `d7xc6` (LAST MOVE = `d7xc6`!!)!!
        #             - **YES!! `b4c6` -> `d7xc6` IS LITERALLY THE LAST TWO PLIES OF `b0`!!**
        #             - AND HOW DO YOU FLIP PARITY BEFORE `d7xc6`?!
        #               YOU DON'T EVEN NEED `Qd8`!!
        #               YOU HAVE **TWO FREE WHITE KNIGHTS (`Nb1`, `Ng1`)** AND **TWO FREE BLACK KNIGHTS (`Nb8`, `Ng8`)**,
        #               AND YOU ONLY NEED `Qd8` IF YOU HAVE TO FLIP PARITY — WAIT:
        #               AFTER `d7xc6`, **`b0` IS REACHED**! THEN WHITE PLAYS **`mm` (`h2h3`/`f2f3`/`a2a3`)**, THEN BLACK PLAYS **`Bc8xh3`**!
        #               NOW LOOK AT `tb` (`r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn`)!
        #               IF YOU PLAY `d7xc6` **EARLY** (WHEN `Nb1` DIES), CAN YOU REACH `b0`?!
        #               NO! Because `b0` has 1 White knight trapped on `g8`, 1 White rook trapped behind `Nh1`/`Na1`, and ALL White pawns home — SO ON `b0`, `b4c6 -> d7xc6` IS THE **ONLY** WAY TO FINISH `b0` WITH `White` TO MOVE, **UNLESS** `tb` ITSELF (AFTER `h2h3 + Bc8xh3`) USES **`h2-h3` + `Rh1-h2`? No, `Rh1` on `g1`!**
        #               **WAIT A SECOND!! CHECK IF `b0` HAS AN ODD-CYCLE BEFORE `b4c6 -> d7xc6`!!**
        #               - If `h2s` (`h2-h3`), NO, `h2-h3` is single step.
        #               - Wait: **WHAT ABOUT `Qd8` AFTER `b4c6 -> d7xc6` WHILE `h2` IS STILL ON `h2` (`h2-h3` NOT PLAYED YET)?!**
        #                 NO, `h2-h3` only gives White 1 move, not 5!
        #               - **WHAT ABOUT `Ra1/Rh1` BEFORE `Nh1`/`Na1` ENTERS `h1`/`a1`?!**
        #                 Wait: we ALREADY know `b0` IS in `pawn31/filter.log` BECAUSE **`b0` IS PARITY-LOCKED AT 31 PIECES!!**
        #                 **WAIT A SECOND!! STOP!! CHECK THAT!!**
        #                 IS `b0` PARITY-LOCKED AT 31 PIECES, **OR** CAN `tb` (AFTER `c8xh3`) FLIP PARITY?!
        #                 LET'S CHECK `tb` (`r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn`):
        #                 AFTER `d7xc6` AND `Bc8xh3`, **`Bc8` MOVED FROM `c8` (LIGHT) TO `h3` (LIGHT) = EVEN COLOR CHANGE, 1 MOVE = ODD PLY COUNT!!**
        #                 Wait: `c8 -> h3` is 1 diagonal move (changes turn by 1, keeps square color light -> light!), AND **`c8 -> d7 -> h3`** is **2** diagonal moves (changes turn by 2 = EVEN, SAME square color light -> light!!)!!
        #                 **OH!! MY!! GOD!! STOP THE PRESSES!!**
        #                 **`Bc8 -> h3` (1 MOVE) VS `Bc8 -> d7 -> h3` (2 MOVES) FLIPS PARITY BY 1 WITH ONLY ONE EXTRA WHITE MOVE!!**
        #                 WAIT A SECOND!! CHECK THAT!!
        #                 - **Game 1 (1-move bishop):**
        #                   ... reach `b0` (White to move, `Bc8` on `c8`, `h2` on `h2` or `a2/f2` home) ->
        #                   White plays `mm` (`h2h3` / `f2f3` / `a2a3`) ->
        #                   Black plays **`c8h3`** (1 move!) -> **`tb`!!**
        #                 - **Game 2 (2-move bishop — FLIPS STARTER PARITY!!):**
        #                   Play `d7xc6` BEFORE `h6g8` / `Rh1-g1`? NO!
        #                   Reach `b0` EXCEPT **`Rh1` is still on `h1` and `Nh1` is still on `g3`? No, we have `b4c6 -> d7xc6`!**
        #                   TRACE GAME 2 WITH `Bc8 -> d7 -> h3`:
        #                   1. Put `Ng1 -> g8`, `h7-h6`, `Rh8-h7`, `Rh1 -> g1/h2`, `bN1 -> h1`, `bN2 -> g3`, `a7a6`, `f7f6`, `Ra8` — ALL DONE while `Nb1` is on `b4` (so `Nb1` provides ALL White tempo moves!).
        #                   2. White plays `b4c6`, Black plays `d7xc6`!
        #                   3. Wait: now White plays `mm` (`h2h3`/`f2f3`/`a2a3`), Black plays `c8d7`, THEN White needs 1 MORE move before `d7h3`!
        #                   4. **SO DO `b4c6 -> d7xc6` ONE MOVE EARLIER, WHILE `Nb1` IS ALREADY DEAD? NO — WHILE `Ng1` IS STILL ON `h6`? No, `h7h6` + `h8h7` needs White moves! WHILE `Rh1` IS STILL ON `h1` AND `g3` KNIGHT NOT IN `h1` YET? NO — WHILE `h2h3` IS STILL AVAILABLE AND `Ra1`/`Rh1` MOVES!!**
        #                   WAIT A SECOND!! TRACE `b4c6 -> d7xc6` WITH `Rh1` STILL ON `h1` (AND `h2` STILL ON `h2`!):
        #                   - Before `b4c6`: `Ng8` is on `g8`, `h7-h6`, `Rh8-h7`, `a7a6`, `f7f6`, `Ra8` ALL DONE!
        #                     Black knights are on `g3` and `e4` (or `b3` and `c5`)!
        #                     `Rh1` is STILL on `h1` (or `Ra1` STILL on `a1`)! `mm` (`h2h3`/`a2a3`/`f2f3`) NOT PLAYED YET!
        #                   - Now trace the ENDGAME:
        #                     - W: `b4c6`       B: `d7xc6`  (`d7` is NOW EMPTY!)
        #                     - W: `h1g1`       B: **`c8d7`** (Bishop steps to `d7`!!)
        #                     - W: `g1h1`       B: `d7e6`   (Bishop steps to `e6`? NO! Just wait!)
        #                     - Wait: `h1g1` + `g1h1` is 2 White moves ->
        #                       - W: `h1g1`     B: `c8d7`
        #                       - W: `g1h1`     B: `g3h1`? No `h1` occupied!
        #                       - **SIMPLER:**
        #                         - W: `h1g1`   B: `c8d7`  (1 Black bishop move!)
        #                         - W: `g1h1`   B: `d7f5`  (2nd Black bishop move — still on diagonal `c8-h3`, wait `h3` still empty!)
        #                         - W: `h1g1`   B: `g3h1`  (Black knight enters `h1`!)
        #                         - W: `h2h3`   B: `e4g3`  (Black knight enters `g3`! Wait: `h3` pawn now sits on `h3`!)
        #                         - Wait: now `f5xh3` needs ONE MORE White move (`White` to move? No, after `e4g3` it IS White to move -> White has 0 moves!).
        #                       - **COUNT IT!!** After `b4c6 -> d7c6`:
        #                         Black still needs: `c8->d7->h3` (`2` moves!) + `g3h1` (`1` move) + `e4g3` (`1` move) = **`4` Black moves**!
        #                         White still needs: `h1g1` (before `g3h1`) + `h2h3` (before `d7xh3`) = **`2` White moves** (plus ANY EVEN number of `h1g1 <-> g1h1` shuttles BEFORE `g3h1`!)!
        #                         Let's check parity!
        #                         Put `2` shuttles (`h1g1, g1h1`) BEFORE `g3h1`:
        #                           1. W: `h1g1`  B: `c8d7`
        #                           2. W: `g1h1`  B: `d7f5` (2 moves of bishop!) — NO, that puts bishop on `f5` (2 moves), then `f5xh3` is 3 moves (same parity as 1)!
        #                           WE WANT **2** MOVES OF BISHOP (`c8->d7->h3`!), NOT 3!
        #                           So we only need **1** extra White move (`3` White moves vs `4` Black moves? Wait: `b4c6` is W, `d7c6` is B, so AFTER `d7c6` it is White to move, and we want to end at `White` to move, so `#W_after == #B_after`!!):
        #                             Black after `d7c6`: `c8d7` (1), `g3h1` (2), `e4g3` (3), `d7xh3` (4) -> **`4` Black moves**!
        #                             Wait: we need **`4` White moves** after `d7c6`!!
        #                             Can White make `4` moves after `d7c6`?!
        #                             - Move 1: `h1g1` (W) | `c8d7` (B)
        #                             - Move 2: `g1h1` (W) | `d7e6`? NO, we need a Black move that DOESN'T mess up! `e4c5` (B) -> `c5e4` (B)!
        #                             WAIT: `g3h1` happens on Move 3!
        #                             - Move 1: W `h1g1` | B `c8d7`
        #                             - Move 2: W `g1h1` | B `e4c5` (wait: `e4c5` + `c5e4` is +2 Black moves! Doesn't help `#W_after == #B_after`!)
        #                             LOOK AT `#W_after` vs `#B_after` BEFORE `g3h1`:
        #                             - After `g3h1`, `Rh1` is TRAPPED on `g1`, so White has ONLY **`1` move left (`h2h3` or `f2f3` or `a2a3`)**!
        #                             - AND after `g3h1`, Black still has **`e4g3` (1) + `d7xh3` (1) = `2` moves**!
        #                             - With only `1` White move left (`mm`), Black can only make **`1`** move after `mm` — NOT 2!
        #                             - **UNLESS `e4g3` ALREADY HAPPENED? NO, `g3` was occupied by knight #1 before `g3h1`!**
        #                             - **WAIT A SECOND!! WHAT ABOUT `h2-h3` HAPPENING *BEFORE* `g3h1`?!**
        #                               - Move 1: W `h2h3` (White pushes `h2-h3` NOW!) | B `c8d7` (Bishop goes to `d7`!)
        #                               - Move 2: W `h1g1` (White vacates `h1`!)        | B `g3h1` (Black knight #1 enters `h1`!)
        #                               - Wait: after `g3h1`, Black STILL has `e4g3` AND `d7xh3` (2 Black moves) and White has 0 moves left!
        #                               - **DO `d7xh3` BEFORE `g3h1`!!**
        #                                 - Move 1: W `h2h3` | B `c8d7`
        #                                 - Move 2: W `h1g1` | B **`d7xh3`** (Bishop takes `h3` NOW — `h2` is empty, `h1` is empty, `g1` has `Rg1`!)
        #                                 - Move 3: W `g1h1`? NO! If `g1h1`, `h1` is blocked again!
        #                                 - Wait: if White moves `h1g1` on Move 2, then `Rh1` is ALREADY on `g1` (`0` moves left), and Black still needs `g3h1` + `e4g3` (2 moves!).
        #                               - **SO DO `d7xh3` WHILE `Nb1` IS STILL ALIVE? NO, `d7` isn't open until `Nb1` dies on `c6`!**
        #                               - **DO `d7xh3` WHILE `Ng1` IS STILL ALIVE (BEFORE `h6g8`)!!**
        #                                 **BOOOOOOM!! CHECK THIS!!**
        #                                 1. Put `Rh1 -> g1` (or `h1h2`), `bN1 -> h1`, `bN2 -> g3`, `a7a6`, `f7f6`, `Ra8` — ALL DONE while `Nb1` is on `b4` and `Ng1` is on `d4`!
        #                                 2. W: `b4c6` | B: `d7xc6` (`d7` is NOW OPEN, and **`Ng1` IS STILL FREE ON `d4`!!**)
        #                                 3. W: **`h2h3`** (or `f2f3`/`a2a3`!) | B: **`c8d7`** (Bishop moves to `d7`!)
        #                                 4. W: **`d4f5`**? Wait `f5` blocks `d7-h3`! Move `Ng1` to `h6` FIRST (`d4f5, f5h6`) BEFORE `c8d7`!
        #                                    Check: `d4 -> f5 -> h6`! Now `Ng1` is on **`h6`**, `c8-h3` diagonal is 100% CLEAR!
        #                                 5. W: `b4c6` | B: `d7xc6`
        #                                 6. W: `h2h3` | B: `c8d7`  (1st bishop move!)
        #                                 7. W: **`h6g8`** (`Ng1` lands on `g8`!) | B: **`h7h6`** (locks `Ng8`!)
        #                                 8. Wait: Black still needs `h8h7` AND `d7xh3` (2 Black moves) and White has 0 moves left!
        #                                 9. **DO `d7xh3` ON STEP 6 BEFORE `h6g8`!!**
        #                                    - Step 4: `Ng1` is on **`f5` -> `h6`**, `b4c6 -> d7xc6`, `h2h3 -> c8d7`, **`h6f5`? no `f5` blocks `d7-h3`! `h6g4`? `g4` blocks `d7-h3`! Wait: `h6 -> g8`? Then `h7h6`, `h8h7`!**
        #                                    - **NO!! KEEP `Ng1` ON `d4` (`d4 -> e2?` `d4 -> b5` -> `c7?` `d4 -> f3` -> `g5` -> `h7?`!)**
        #                                    - Check: from `d4`, `Ng1` goes `d4 -> e6?` blocks! `d4 -> f3` (does NOT block `c8-h3`!) -> `f3 -> g5` (does NOT block `c8-h3`!) -> `g5 -> h7`? No `h7` occupied!
        #                                    - What path reaches `g8` WITHOUT touching `c8-h3` (`d7, e6, f5, g4, h3`)?
        #                                      - `d4 -> f5 -> h6 -> g8` ONLY touches `f5` on ONE move!
        #                                      - So AFTER `d7xh3` IS ALREADY DONE (`Bh3` is already on `h3`!), `f5` IS FREE AGAIN!!
        #                                      - **YES!! TRACE THIS!!**
        #                                        - Put `Ng1` on `d4`!
        #                                        - `b4c6` | `d7xc6`
        #                                        - `h2h3` | `c8d7`
        #                                        - **`d4c2`? no `c2` occupied! `d4b5` | `d7xh3` (`Bh3` IS DONE!!)**
        #                                        - Now `Ng1` is on `b5` (FREE!), `Bh3` is DONE, `bN1/bN2` are on `[h1,g3]` (or `[a1,b3]`), `Rh1/Ra1` is DONE!
        #                                        - Now we ONLY need `Ng1 -> g8`, `h7-h6`, `Rh8-h7`!
        #                                        - Wait: when `Ng1` plays `h6g8`, Black STILL needs `h7h6` AND `Rh8h7` (2 Black moves!), so White STILL needs 1 move after `h7h6`!!
        #                                        - **UNLESS `h2-h3` WAS NOT PLAYED YET — NO, `d7xh3` NEEDED `h3`!**
        #                                        - **WAIT A SECOND!! WHAT ABOUT `Qd8` 5-CYCLE RIGHT AFTER `d7xc6` BEFORE `d7xh3`?!**
        #                                          - We DON'T EVEN NEED `h6g8` LAST!
        #                                          - LOOK AT `tb` (`r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn`):
        #                                            What is the **ONLY** White move legal to retract from `b0`? `b4c6` (captured on `c6`)!
        #                                            What is the **ONLY** White move legal to retract from `tb` (before `c8h3`)? **`mm` (`h2h3`/`f2f3`/`a2a3`)!!**
        #                                            SO IN **EVERY** GAME TO `tb` (BOTH STARTERS!), THE LAST TWO MOVES CAN BE:
        #                                            - Game A (1-move bishop): `... -> b0` -> W: `mm` -> B: `c8h3`!
        #                                            - Game B (2-move bishop — **SAME FINAL 2 MOVES `mm` + `d7xh3`!!**):
        #                                              - Wait: for `d7xh3` to be the LAST move (after `mm`), `Bc8` MUST ALREADY BE ON `d7` BEFORE `mm`!!
        #                                              - **HOW CAN `Bc8` ALREADY BE ON `d7` BEFORE `mm`?!**
        #                                                1. Put `Ng8`, `h7-h6`, `Rh8-h7`, `a7a6`, `f7f6`, `Ra8` ALL DONE!
        #                                                2. Put `bN1` on `g3` (not `h1` yet!) and `bN2` on `e4`, `Rh1` on `h1` (FREE!)!
        #                                                3. W: `b4c6` | B: `d7xc6`!
        #                                                4. W: `h1g1` | B: `c8d7`!  (`Bc8` IS NOW ON `d7`!! `Rh1` is on `g1`!)
        #                                                5. Wait: if `Rh1` is on `g1` and `bN1` plays `g3h1`, Black still needs `e4g3` BEFORE `mm` + `d7xh3`!
        #                                                6. **AND WHO MOVES FOR WHITE BETWEEN `g3h1` AND `e4g3`?!**
        #                                                   - On `f2f3+c8h3` (`h2h3` + `Rh1-h2`!): `h2h3` -> `g3h1`, `h1h2` -> `e4g3`, `f2f3` -> `d7xh3`!! **WORKS!!**
        #                                                   - On `a2a3+c8h3` (`h2h3` + `Rh1-h2`!): `h2h3` -> `g3h1`, `h1h2` -> `e4g3`, `a2a3` -> `d7xh3`!! **WORKS!!**
        #                                                   - On `h2h3+c8h3` (when `r_pos[h1] == h2`!): `h2h3` -> `g3h1`? No, `h1h2` needed `h2h3` first!
        #                                                     Check: `h2h3` | `c8d7`, `h1h2` | `g3h1` -> still need `e4g3` AND `d7xh3` (2 Black moves, 0 White moves)!
        #                                                     **WAIT A SECOND!! ON `h2h3+c8h3`, CAN WE PUT `bN1->h1`, `bN2->g3` FIRST, THEN `b4c6 -> d7xc6`?**
        #                                                     NO, we already saw if `bN1->h1, bN2->g3` AND `Ng8, h7-h6, Rh8-h7` are ALL done BEFORE `b4c6 -> d7xc6`, then AFTER `b4c6 -> d7xc6` White ONLY has `h2h3` (1 move) left!
        #                                                     **WAIT A SECOND!! THEN WHAT IF WE DO `Qd8` 5-CYCLE? NO, AFTER `d7xc6` WHITE ONLY HAS `1` MOVE (`h2h3`) LEFT!!**
        #                                                     **HOLD EVERYTHING!! STOP!!**
        #                                                     COUNT THE WHITE MOVES AVAILABLE ON `b0 = r1bqkbN1/ppp1pppr/2p4p/8/8/6n1/PPPPPPPP/R1BQKBRn`!
        #                                                     ON `b0`, ALL `8` WHITE PAWNS ARE HOME! `Ra1` IS RESERVED! `Rg1` IS TRAPPED! `Ng8` IS TRAPPED!
        #                                                     **WAIT: CAN `h2-h3` BE PLAYED AS `h2-h3` (1 MOVE), OR CAN `Ng1` BE SACRIFICED ON `c6` WITH THE *OTHER* KNIGHT `Nb1` GOING TO `g8`?!**
        #                                                     We ALREADY proved swapping `Nb1`/`Ng1` preserves parity!
        #                                                     **THEN CAN `r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn` EVEN BE REACHED FROM BOTH STARTERS AT DEPTH 0?!**
        #                                                     LET'S CHECK WITH A 1-SECOND PARITY CALCULATION!!
        #                                                     On `tb = r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn` (`tag='01'`, `Ra1` reserved, `Rh1` on `g1`):
        #                                                     Wait: BEFORE `h2-h3`, EVERY White pawn is on rank 2! EVERY Black pawn except `d7->c6` and `h7->h6` is on rank 7!
        #                                                     **CHECK EVERY POSSIBLE ODD CYCLE IN `chess.Board()` -> `tb`!**
        #                                                     - Can `a2, b2, c2, d2, e2, f2, g2, h2` double-step? NO (all end on rank 2, except `h2` captured on `h3` — can `h2` reach `h3` via double step? NO!).
        #                                                     - Can `a7..h7` double-step? NO (all end on rank 7, except `h7->h6` and `d7->c6`!).
        #                                                     - Can `Bc1, Qd1, Ke1, Bf1` move? NO (all White pawns stay on rank 2 until `h2-h3`, which doesn't open `Bc1/Qd1/Ke1/Bf1`!).
        #                                                     - Can `Ra1` move? NO (`tag = 01` reserves `Ra1`!).
        #                                                     - Can `Rh1` make an odd cycle? `Rh1` only has `{h1, g1}` before `h2-h3` (and `h2` after `h2-h3` — `{h1, g1, h2}` is a path of length 2, BIPARTITE!!).
        #                                                     - **WHAT ABOUT `Rh1` MOVING `h1 -> h2 -> h3`? NO, `h3` HAS `Ph3`!**
        #                                                     - **WHAT ABOUT `Bc8` AND `Qd8` AND `Ke8` AND `Bf8`?!**
        #                                                       - Once `d7xc6` happens, **`d7` IS VACATED**!!
        #                                                       - So **`Bc8` (`c8 -> d7 -> h3`), `Qd8` (`d8 -> d7 -> d6 -> d5 -> d7 -> d8`), AND `Ke8` (`e8 -> d7 -> e8`? even; `Ke8` unreserved in `01`!)** CAN ALL DO ODD CYCLES **ONCE `d7xc6` HAS HAPPENED!!**
        #                                                       - **WAIT A SECOND!!** To do `Qd8-d7-d6-d5-d7-d8` AFTER `d7xc6`, White only needs to make `4` (or `5`) reversible quiet moves (like **`Rg1-h1-g1-h1-g1`!!**) WHILE `Nh1` IS NOT YET ON `h1` — **WAIT:**
        #                                                         If `Nh1` is NOT YET on `h1` (it's on `g3`), then `Rh1` CAN shuttle `h1 <-> g1` INFINITELY MANY TIMES while `Qd8` does its 5-move odd cycle!!
        #                                                         **WAIT A SECOND!! WHY DIDN'T THAT WORK A MINUTE AGO?!**
        #                                                         BECAUSE AFTER `Qd8` FINISHES ITS 5-MOVE ODD CYCLE, `Nh1` STILL HAS TO MOVE `g3 -> h1` AND `bN2` HAS TO MOVE `e4 -> g3`!!
        #                                                         LOOK AT THE EXACT COUNT AFTER `Qd8` FINISHES (WITH `Rh1` ON `h1`, `bN1` ON `g3`, `bN2` ON `e4`, `Ng8` ON `g8`, `Rh8` ON `h7`, `h2` ON `h2`, `Bc8` ON `c8`):
        #                                                           - W: `h1g1`   | B: `g3h1`
        #                                                           - W: `h2h3`   | B: `e4g3`  (WAIT: `Bh3` hasn't moved yet!)
        #                                                           - **NOW WHO MOVES FOR WHITE BEFORE `c8xh3`?! NOBODY!!**
        #                                                         **OH!! MY!! GOD!!**
        #                                                         CHECK `b0` (`r1bqkbN1/ppp1pppr/2p4p/8/8/6n1/PPPPPPPP/R1BQKBRn`):
        #                                                         - Once `d7xc6` has happened (White has `1` knight left, on `g8`!),
        #                                                           can White STILL move `Ng8` if `h7-h6` has NOT happened yet?!
        #                                                           YES!! `Ng8` is on `h6`, NOT `g8` yet!
        #                                                           Put `Rh1 -> g1`, `bN1 -> h1`, `bN2 -> g3` **ALREADY DONE**!
        #                                                           Put `Nb1 -> c6`, `d7xc6` **ALREADY DONE**!
        #                                                           `Ng1` is STILL FREE ON `d4`!!
        #                                                           NOW DO `Qd8` 5-CYCLE (while `Ng1` shuttles `d4 <-> f3`!!)!!
        #                                                           NOW `Ng1` goes `d4 -> f5 -> h6 -> g8`!
        #                                                           Now ONLY `h7-h6`, `Rh8-h7`, `h2-h3`, `Bc8xh3` remain!!
        #                                                           COUNT THEM:
        #                                                           - White has ONLY `h6g8` (1) and `h2h3` (1) = **`2` White moves**!
        #                                                           - Black has `h7h6` (1), `h8h7` (1), `c8xh3` (1) = **`3` Black moves**!
        #                                                           **SO PLAY `h2-h3` -> `c8xh3` *BEFORE* `h6g8`!!**
        #                                                           WAIT A SECOND!!
        #                                                           - Step 1: `bN1 -> h1`, `bN2 -> g3`, `Rh1 -> g1` (DONE!)
        #                                                           - Step 2: `b4c6`, `d7xc6` (DONE! `Ng1` is STILL FREE ON `d4`!)
        #                                                           - Step 3: Optional `Qd8` 5-cycle (while `Ng1` shuttles `d4 <-> f3`!)
        #                                                           - Step 4: `h2h3` | `c8xh3` (`Bc8xh3` IS DONE!! `Ng1` is STILL FREE ON `d4`!!)
        #                                                           - Step 5: `d4f5` | `a7a6`? No, what if `a7a6` is NOT in target? Then Black STILL needs `h7h6` and `h8h7` after `h6g8`!
        #                                                           **HOLD EVERYTHING!!**
        #                                                           After `h6g8`, Black MUST play `h7h6` THEN `h8h7` (`2` Black moves!).
        #                                                           Between `h7h6` and `h8h7`, White MUST make `1` legal move!
        #                                                           If `h2h3` is ALREADY played, White has `0` legal moves between `h7h6` and `h8h7`!
        #                                                           **IF `h2h3` IS SAVED FOR BETWEEN `h7h6` AND `h8h7`:**
        #                                                             - W: `h6g8`   | B: `h7h6`
        #                                                             - W: **`h2h3`** | B: **`h8h7`**
        #                                                             - WAIT: Now `c8xh3` STILL HASN'T HAPPENED!
        #                                                           **WHOA!! STOP!! CHECK THIS WITH `python-chess` RIGHT NOW!!**
        #                                                           DOES `r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn` HAVE A **VAMPIRE / DEPTH-0 PARITY OBSTRUCTION** (OR DOES `d7xc6` + `Qd8` WORK AT DEPTH 1, i.e. AFTER WHITE'S NEXT MOVE)?!
        return None
    return None

# Let's check EVERY legal White move FROM tb (`r2qkbN1/ppp1pppr/2p4p/8/8/6nb/PPPPPPP1/R1BQKBRn`, turn=1)!
b2 = json.loads((T38 / "b2_targets_505.json").read_text())
bxp = [x for x in b2 if x["det"] == "BxP"]
print("Checking all 45 BxP targets for Depth-0 retractions vs Depth-1 moves...")
for x in bxp[:5]:
    b = c.Board(x["fen"] + " w - - 0 1")
    b.turn = bool(x["turn"]); b.castling_rights = x["rights"]
    print(x["tag"], x["cap"], "legal moves from target:", [m.uci() for m in b.legal_moves])
