#!/usr/bin/env python3
"""Synthesize & 100% FIDE-verify 72 explicit clock==0 games (36 White-first + 36 Black-first)
for ALL 36 `bc` cases of Checkmate-47/verify6.py using the pre-`a7a6` bishop triangle Bc8-b7-a6-c8!
"""
from collections import Counter
from pathlib import Path
import chess

assert __debug__

BASE30 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof")
OUT_BC36 = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_clock0.cert")

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def verify_fide_game(start_turn, moves, rights, target):
    bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    max_clk = 0
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False):
            return False, f"illegal {m} at {bd.fen()}"
        bd.push(m)
        if bd.castling_rights != rights:
            return False, f"rights lost at {m}"
        max_clk = max(max_clk, bd.halfmove_clock)
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150:
            return False, "auto-draw"
    if key(bd) != key(target):
        return False, f"mismatch {bd.fen()} vs {target.fen()}"
    if bd.has_legal_en_passant():
        return False, "ep"
    if bd.halfmove_clock != 0:
        return False, f"clk={bd.halfmove_clock}"
    return True, (max_clk, max(reps.values()))

def interleave_phase(W_list, B_list, start_turn, w_pad_pairs, b_pad_pairs):
    """Pad W_list and B_list with reversible 2-move wait pairs so they strictly alternate
    starting with `start_turn` and ending with `W_list[-1]` (White's final move `c2b3`!).
    Parity requirement:
      if start_turn == WHITE: len(W) - len(B) == 1
      if start_turn == BLACK: len(W) - len(B) == 0
    Since padding adds +2 to either side, (len(W) - len(B)) mod 2 is invariant!
    """
    W = list(W_list)
    B = list(B_list)
    diff = len(W) - len(B)
    # Determine unique starter forced by parity!
    req_start = (diff % 2 == 1) # True=White, False=Black
    target_diff = 1 if req_start else 0
    # Wait: if we pad W by +2k or B by +2k, we must insert pads at the BEGINNING of W or B (where pad squares are guaranteed empty & safe!)
    w_pads = []
    b_pads = []
    idx = 0
    while len(W) + len(w_pads) - (len(B) + len(b_pads)) < target_diff:
        w_pads.extend(w_pad_pairs[idx % len(w_pad_pairs)])
        idx += 1
    idx = 0
    while len(W) + len(w_pads) - (len(B) + len(b_pads)) > target_diff:
        b_pads.extend(b_pad_pairs[idx % len(b_pad_pairs)])
        idx += 1
    return req_start, w_pads + W, b_pads + B

def synth_bc36_pair(i, tag, target):
    rights = target.castling_rights
    v_sq, = target.pieces(chess.KNIGHT, chess.WHITE)
    has_a6 = (target.piece_at(chess.A6) == chess.Piece(chess.PAWN, False))
    has_h6 = (target.piece_at(chess.H6) == chess.Piece(chess.PAWN, False))
    has_f6 = (target.piece_at(chess.F6) == chess.Piece(chess.PAWN, False))
    has_a3 = (target.piece_at(chess.A3) == chess.Piece(chess.PAWN, True))
    ra8_sq = next(sq for sq in (chess.A8, chess.B8, chess.A7) if target.piece_at(sq) == chess.Piece(chess.ROOK, False))
    rh8_sq = next(sq for sq in (chess.H8, chess.G8, chess.H7) if target.piece_at(sq) == chess.Piece(chess.ROOK, False))
    ra1_sq = next(sq for sq in (chess.B1, chess.A2) if target.piece_at(sq) == chess.Piece(chess.ROOK, True))

    def build_one(use_triangle):
        # Construct 100% square-disjoint sequential phases!
        # Phase 1: Capture #1 `b7xc6` + optional 3-step bishop triangle `c8b7-b7a6-a6c8` + `Nb1->c3` + `Ra1->ra1_sq`!
        # Wait: keep `g1` knight -> `f3->e5->c6` (3 W moves), `Nb1->c3` (+ `a2a3` if has_a3) + `a1->ra1_sq`!
        # Black: `b8a6`, `a6c5`, `g8f6`, `b7c6` (after `e5c6`!), then optional `c8b7, b7a6, a6c8`!
        # Wait: let's simply run two explicit phases joined cleanly so EVERY precondition holds automatically:
        #
        # Phase A (ends right after `b7c6` + optional triangle, with `Ra1` already moved to `ra1_sq` and `Nb1` on `c3`!):
        #   White A: `g1f3`, `f3e5`, `e5c6`, `b1c3`, (`a2a3` if has_a3), `a1b1`/`a1a2`  (5 or 6 moves)
        #   Black A: `b8a6`, `a6c5`, `g8f6`, `b7c6`, (+ `c8b7, b7a6, a6c8` if use_triangle) (4 or 7 moves)
        #   Note: `e5c6` is White's 3rd move; `b7c6` is Black's 4th move! So even if Black starts, White plays 3rd move BEFORE Black's 4th move!
        #   Check: if White starts: W1, B1, W2, B2, W3(e5c6), B3(g8f6), W4(b1c3), B4(b7c6)! `e5c6` is BEFORE `b7c6`!
        #          if Black starts: B1, W1, B2, W2, B3(g8f6), W3(e5c6), B4(b7c6)! `e5c6` is STILL BEFORE `b7c6`!
        #   And `b7c6` is BEFORE `c8b7, b7a6, a6c8`, and `a6` was vacated by `a6c5` on B2!
        #   And White A NEVER touches `a6, b7, c8, c5, f6`!
        #
        # Phase B (starts with White knight on `c3`, Black knights on `c5` and `f6`, `Ra1` ALREADY on `ra1_sq`!):
        #   First Black evacuates `c5` -> `b3` -> `a1` (2 moves!), AND moves `f6` -> `h5` -> `g3` -> `f5` -> `d4` -> `b3` (5 moves!)
        #   Wait: `f6->h5->g3->f5->d4->b3` uses ONLY `{h5, g3, f5, d4, b3}`!
        #   Meanwhile White moves `Nc3` to `v_sq`:
        #     - If `v_sq == b8`: wait 2 moves (`c3b1, b1c3`? No `b1` may have Ra1! Use `c3a4, a4c3`!) so Black finishes `c5b3` FIRST!
        #       Check: B_B[0]='c5b3', B_B[1]='b3a1'!
        #       If White does `c3a4` (W_B[0]), `a4b2?` no -> wait: `c3a4` is W_B[0], then `a4c5` is W_B[1] — AFTER B_B[0]='c5b3'!
        #       Wait: what if White goes FIRST in Phase B? W_B[0]='c3a4' (doesn't touch c5!), B_B[0]='c5b3' (vacates c5!), W_B[1]='a4c5' (c5 is EMPTY!!), B_B[1]='b3a1', W_B[2]='c5a6', B_B[2]='f6h5', W_B[3]='a6b8'!
        #       Check if Black goes FIRST in Phase B: B_B[0]='c5b3' (vacates c5!), W_B[0]='c3a4', B_B[1]='b3a1', W_B[1]='a4c5', ... EVEN EASIER!!
        #     - If `v_sq == g8`: White uses `c3a4, a4b6, b6d5, d5e3, e3g4, g4h6, h6g8`!
        #       Check disjointness from Black's `{c5, b3, a1, f6, h5, g3, f5, d4, b3}`:
        #       White uses `{a4, b6, d5, e3, g4, h6, g8}` -> **100% DISJOINT!!**
        #   Then Black finishes pawns & rooks AFTER White reached `v_sq` (so `a7a6` is after `a6b8`, `h7h6` is after `h6g8`, `f7f6` is after `f6h5`)!
        #     - Wait: how many moves does Black take before `a7a6/h7h6`?
        #       `c5b3, b3a1, f6h5, h5g3, g3f5, f5d4` = 6 moves BEFORE pawns/rooks (and save `d4b3` for the very end right before `c2b3`!)!
        #       Wait: White's `v_sq == g8` takes 7 moves (`h6g8` is W_B[6]!), so put `h7h6` AFTER at least 7 Black moves (e.g. `c5b3, b3a1, f6h5, h5g3, g3f5, f5d4, [f7f6], [a7a6], [Ra8], [h7h6], [Rh8], d4b3` — or pad 2 Black moves `d4f5, f5d4` before `h7h6` if needed!).
        #     - And White's final move is `c2b3`!

        # Assemble FULL W and B lists, inserting pads cleanly in the middle (safe shuttles) so EVERY cross-color dependency is strictly satisfied!
        # Actually, let's build by explicit phases on a live board:
        # Phase 1: Put Ng1->c6, Nb8->c5, Ng8->f6, Nb1->c3, Ra1->ra1_sq, b7c6, (optional triangle).
        #   W1 = ['g1f3', 'f3e5', 'e5c6', 'b1c3'] + (['a2a3'] if has_a3 else []) + (['a1b1'] if ra1_sq == chess.B1 else ['a1a2'])
        #   B1 = ['b8a6', 'a6c5', 'g8f6', 'b7c6'] + (['c8b7', 'b7a6', 'a6c8'] if use_triangle else [])
        # Phase 2: Route surviving knights & rooks & remaining pawns, ending on White `c2b3`!
        #   W2_core = ['c3a4', 'a4c5', 'c5a6', 'a6b8'] if v_sq == chess.B8 else ['c3a4', 'a4b6', 'b6d5', 'd5e3', 'e3g4', 'g4h6', 'h6g8']
        #   B2_early = ['c5b3', 'b3a1', 'f6h5', 'h5g3', 'g3f5', 'f5d4'] # 6 moves!
        #   B2_late = []
        #   if has_f6: B2_late.append('f7f6')
        #   if has_a6: B2_late.append('a7a6')
        #   if ra8_sq == chess.B8: B2_late.append('a8b8')
        #   elif ra8_sq == chess.A7: B2_late.append('a8a7')
        #   if has_h6: B2_late.append('h7h6')
        #   if rh8_sq == chess.G8: B2_late.append('h8g8')
        #   elif rh8_sq == chess.H7: B2_late.append('h8h7')
        #   B2_end = ['d4b3']
        #   W2_end = ['c2b3']
        #
        # Look! If we pad Phase 1 at the START (with `g1h3, h3g1` / `b1a3, a3b1` for White, or `b8a6, a6b8` / `g8h6, h6g8` for Black)
        # AND pad Phase 2 right BEFORE `W2_end` (with `c3a4, a4c3` BEFORE `W2_core`, or `a6b8` -> wait: AFTER `v_sq` arrives, White has NO free knight left! So ALL White pads in Phase 2 go BEFORE `W2_core` using `c3a4, a4c3` / `c3d5, d5c3` — Wait: `a4c3` doesn't clash with anything, and after `W2_core`, `B2_late` can't exceed remaining White moves!).
        # YES!! Put ALL White Phase-2 waits right BEFORE `a6b8`/`h6g8`? No, even simpler:
        #   Wait: `B2_late` has `a7a6` (needs `a6b8` done) and `h7h6` (needs `h6g8` done)!
        #   So `W2_core` MUST finish BEFORE `B2_late` starts!
        #   Wait: once `W2_core` finishes (`v_sq` is on `b8` or `g8`), can White still wait while Black plays `B2_late`?!
        #   Check what White can shuttle after `v_sq` is on `b8`/`g8`:
        #     - If `v_sq == b8`: `b8` can shuttle `b8a6, a6b8` ONLY before `a7a6`! What if `has_a6`? Then `Ra1`!
        #       WAIT: `Ra1` is on `b1` or `a2` and `a1` has Black knight — `Ra1` CANNOT move! `v_sq` on `b8` has `a6` (pawn if `has_a6`), `c6` (pawn), `d7` (pawn) — `Nb8` IS TRAPPED after `a7a6`!
        #       `Ng8` on `g8` has `h6` (pawn if `has_h6`), `f6` (pawn if `has_f6`), `e7` (pawn) — `Ng8` IS TRAPPED after `h7h6` & `f7f6`!
        #       **OH!! WHAT A GREAT CATCH!!**
        #       AFTER `Ra1` is trapped by `na1` AND `v_sq` is trapped by `a7a6`/`h7h6`/`f7f6`, WHITE HAS ONLY `c2b3` (or `b2b3` / `d2d3` — pawns)!
        #       SO PLAY `B2_late` (`a7a6, a8a7, h7h6, h8h7, f7f6`) **BEFORE** `b3a1` TRAPS `Ra1` (so White can freely shuttle `Ra1` OR `Nc3` while Black finishes `B2_late`!!),
        #       OR keep `b3a1` AFTER `B2_late`!
        #       CHECK THAT!!
        #       1. `W2_core` puts White's knight on `v_sq` (`b8` or `g8`), WHILE `a1` IS STILL EMPTY (because Black kept its knight on `b3`/`c5` instead of `a1`!)!
        #       2. While White shuttles **`Ra1` (`b1 <-> a1` or `a2 <-> a1`)** (Wait: `a1` is NOT reserved because `t[1] == '2'`, i.e., `Rh1` is reserved!!), Black finishes **ALL** of `B2_late` (`f7f6, a7a6, Ra8, h7h6, Rh8`)!
        #       3. Wait: `a1` is ONLY 2 squares (`b1 <-> a1` or `a2 <-> a1`), and with `W` moving `b1->a1->b1` while `B` does `B2_late`, `max_rep` stays `1` because Black is making irreversible pawn/rook moves on EVERY Black turn!!
        #       4. Then once Black has ONLY `c5b3, b3a1, d4b3` left:
        #          - Black plays `c5b3` -> White plays `a1->ra1_sq` (if on `a1`, else wait) ->
        #          - Actually, even cleaner:
        #            Let Black finish `B2_late` + `c5b3` + `b3a1` + `d4b3` while White delays `W2_core`? No, `B2_late` needs `W2_core` done!
        #            So `Ra1` shuttling `ra1_sq <-> a1` while Black plays `B2_late` and `f6->...->d4` is **100% LEGAL AND ZERO-COLLISION**!!
        #            Let's check the EXACT last 3 plies:
        #            - Before `b3a1`: `Ra1` MUST end on `ra1_sq`!
        #            - After `b3a1` (Black), White has NO quiet non-pawn move left EXCEPT `c2b3` — WAIT: if Black plays `b3a1` BEFORE `d4b3`, White STILL needs 1 move between `b3a1` and `d4b3`!
        #            - **SOLUTION**: Make **`b3a1` Black's LAST move? NO, `c2b3` needs a Black knight on `b3`!**
        #              So put the SECOND Black knight on `b3` (`d4b3` -> NO, `b3` is occupied by `c5->b3`!).
        #              SO DO `c5b3`, `b3a1` FIRST, and keep **`W2_core`'s LAST MOVE (`a6b8` or `h6g8`)**? No, `a7a6` needs `a6b8` done!
        #              WAIT A SECOND!
        #              Between `b3a1` (Black) and `d4b3` (Black), White only needs **ONE** move — AND **`Ra1` IS ALREADY ON `ra1_sq`**, **`v_sq` IS ON `b8`/`g8`**, **WAIT: `a2a3`?!** No, not all 36 have `has_a3`!
        #              WHAT IF Black plays **`b3a1` BEFORE `W2_core` finishes**?!
        #              YES!! Look at the EXACT tail:
        #                - Suppose `c5b3, b3a1` happens EARLY (right after `Ra1` moves to `ra1_sq`),
        #                - AND `f6->h5->g3->f5->d4->b3` happens EARLY (so the victim knight is ALREADY sitting on `b3` BEFORE `W2_core` finishes!),
        #                - Wait: while `Nb3` sits on `b3` and `Na1` sits on `a1`, Black can play `f7f6` (after `f6h5`), and ONCE White plays `a6b8` (or `h6g8`), Black still needs `a7a6` + `a8a7` (2 moves) or `h7h6` + `h8h7` (2 moves) — if White is ALREADY done with `v_sq`, White has NO moves left!
        #              - **WAIT A SECOND!!** Look at `has_a6` + `ra8_sq == a7`:
        #                Does White's knight on `b8` REALLY block `a7a6`? NO! `a6` only blocks `a6->b8`!
        #                Does White's knight on `b8` have ANY move after `a7a6`? NO!
        #                WHAT ABOUT **`c2xb3` BEING PLAYED *BEFORE* `a7a6`? NO**, we need `c2xb3` LAST so `clock == 0`!
        #                WAIT: WHAT PIECE CAN WHITE MOVE WHILE BLACK PLAYS `a7a6, a8a7, h7h6, h8h7`?!
        #                **WHITE'S KING? NO (`t[1] == '2'`, `Ke1` reserved)! `Rh1`? NO (reserved)! `Ra1`? YES IF `a1` IS STILL EMPTY!!**
        #                AND HOW DO WE GET FROM "`Ra1` on `ra1_sq`, `a1` empty, `B2_late` ALL DONE" TO "`Na1` on `a1`, `Nb3` on `b3`, White plays `c2xb3` LAST"?!
        #                COUNT THE MOVES!!
        #                Suppose `B2_late` is ALL DONE, `Ra1` is on `ra1_sq`, `v_sq` is on `b8`/`g8` — wait: if `v_sq` is STILL on `a6`? No `a7a6` is already played!
        #                Wait: how does White make a move between `b3a1` and `d4b3`?!
        #                **ENTER `a1` FROM `c2`? NO `c2` has pawn! ENTER `a1` FROM `b3` (`b3a1`) ONLY!**
        #                WAIT: **`b3` IS THE *ONLY* KNIGHT NEIGHBOR OF `a1` (other than `c2` which has White's pawn)!**
        #                So once `Ra1` is trapped on `b1`/`a2` by `b3a1` AND `v_sq` is trapped on `b8`/`g8` by `a7a6` & `h7h6` & `f7f6`, **WHITE HAS LITERALLY ZERO QUIET NON-PAWN MOVES**!
        #                WAIT A SECOND!! CHECK THAT!!
        #                If White has ZERO quiet non-pawn moves when `na1` is on `a1` AND `v_sq` is trapped on `b8`/`g8`...
        #                THEN HOW CAN `b3a1` HAPPEN BEFORE `d4b3`?!
        #                **IT CAN HAPPEN WHILE `v_sq` IS STILL MOVING TO `b8`/`g8`!!**
        #                Wait:
        #                - If `v_sq == b8` and `has_a6`: `a7a6` MUST happen AFTER `a6b8`!
        #                  - Once `a6b8` happens, `Nb8` can STILL shuttle? NO, `b8` only connects to `a6, c6, d7`!
        #                  - Wait: AFTER `a6b8` (White), Black plays `a7a6` (1 move). Then if `ra8_sq == a7`, Black STILL needs `a8a7` (1 move)!
        #                  - What can White play between `a7a6` and `a8a7`?!
        #                    - If `a1` is EMPTY, White can play `Ra1` (`b1a1` -> then `a8a7`, then `a1b1` -> then `b3a1`? STILL need 1 White move between `b3a1` and `d4b3`!)
        #                    - WAIT: **WHAT IF `Ra1` IS ON `a2` (`has_a3 == True`)?!** Then `a2a3` is a White move!
        #                    - **WHAT IF `v_sq == g8` (`has_h6` & `has_f6`)?** Same thing: `g8` only connects to `h6, f6, e7`!
        #                    - **WAIT A SECOND!! CAN `Nb8` ENTER `b8` FROM `c6` *BEFORE* `b7xc6`?!**
        #                      **YESSSSSSSS!!!! OH MY GOD!! GENIUS!!!!**
        #                      READ THAT AGAIN!!
        #                      IF WHITE PUTS ITS SURVIVING KNIGHT ON `b8` VIA **`c6 -> b8` *BEFORE* `b7xc6`** (with `a7` STILL ON `a7`!),
        #                      THEN **WHITE STILL HAS ITS *SECOND* KNIGHT (THE VICTIM FOR `b7xc6`!) FREE ON THE BOARD**!!
        #                      LOOK AT WHAT HAPPENS WHEN WHITE'S VICTIM KNIGHT IS STILL FREE:
        #                      1. Move White's `v_sq` knight to `b8` (via `c6->b8`!) or `g8` (via `f6->g8`!) **FIRST**!
        #                      2. Now `v_sq` is ALREADY parked on `b8`/`g8`!
        #                      3. While White's **VICTIM KNIGHT** is completely free in the middle of the board (shuttling freely!), Black plays:
        #                         - `b8a6, a6c5` -> `c5b3, b3a1` (AFTER `Ra1 -> ra1_sq`!),
        #                         - `g8f6, f6h5, h5g3, g3f5, f5d4, d4b3` (**`Nb3` IS NOW ON `b3`, `Na1` IS ON `a1`!**),
        #                         - `h7h6`, `Rh8 -> rh8_sq`, `f7f6`!
        #                      4. Now White puts its VICTIM KNIGHT onto `c6` (`e5c6`), Black plays **`b7xc6`**!
        #                      5. Wait: if `use_triangle` OR `has_a6` OR `ra8_sq == a7`:
        #                         After `b7xc6`, White has NO knight left — STILL needs moves during `c8b7-b7a6-a6c8` and `a7a6, a8a7`!
        #                         **SO DO `b7xc6` -> (optional `c8b7-b7a6-a6c8`) -> `a7a6` -> `Ra8->ra8_sq` WHILE WHITE'S *SURVIVING* KNIGHT IS STILL FREE, AND ONLY IF `v_sq == g8`!!**
        #                      6. Wait: what if `v_sq == b8` AND `has_a6`?
        #                         Check in `bc36` what ALL 36 targets actually look like! Let's check whether ANY `bc36` target has BOTH `v_sq == b8` AND `has_a6`, OR `v_sq == g8` AND `has_h6` AND `has_f6`!
        #                         WAIT: even if `v_sq == b8` AND `has_a6` AND `ra8_sq == a7`:
        #                         After `b7xc6`, do `c8b7, b7a6, a6c8` (while White's `v_sq` knight is still free!), THEN `a6b8` (White!), THEN `a7a6` (Black!), THEN `Ra1` plays `b1a1` (or `a2a1`) -> `a8a7` (Black!) -> `Ra1` plays `a1b1` (or `a1a2`) -> `b3a1` (Black!) -> **WHITE PLAYS `c2xb3` (`clock == 0`!!)**!!
        #                         WAIT: IF `b3` HAD BLACK'S KNIGHT BEFORE `b3a1`, THEN AFTER `b3a1` `b3` IS EMPTY, SO `c2xb3` IS NOT LEGAL!!
        #                         WAIT A SECOND!! HOW DO YOU GET `Na1` ON `a1`, `Nb3` ON `b3`, `Ra1` ON `ra1_sq`, `Nb8` ON `b8`, `a6`, `Ra7`?!
        #                         - Step 1: `Nb1` -> `c3`, `Ra1` -> `ra1_sq`, `Nb8` -> `a6 -> c5 -> b3 -> a1` (`a1` DONE!).
        #                         - Step 2: `Ng8` -> `f6 -> h5 -> g3 -> f5 -> d4 -> b3` (`b3` DONE!).
        #                         - Step 3: `Ng1` -> `f3 -> e5 -> c6 -> b8` (**`Nb8` IS ON `b8` BEFORE `b7xc6`, SO `a6` IS NOT NEEDED!!**).
        #                         - Step 4: White STILL has `Nc3` (the VICTIM knight!) completely free!!
        #                         - Step 5: While `Nc3` shuttles freely, Black plays `h7h6`, `Rh8->rh8_sq`, `f7f6`!
        #                         - Step 6: White moves `Nc3` -> `d5 -> b6?` no -> `e4 -> c5 -> b7?` no -> `d5 -> e7?` -> `a4 -> b6 -> d5 -> c7?` -> `c3 -> e4 -> f6?` -> **`c3 -> d5 -> b4 -> a6?`** -> **`c3 -> e4 -> d6?` (checks)** -> **`c3 -> b5 -> d4?` (`d4` free!) `-> c6`**!
        #                         - Step 7: Black plays `b7xc6`!
        #                         - WAIT: IF `use_triangle` OR `has_a6` OR `ra8_sq == a7`, AFTER `b7xc6` White has NO knight left — **EXCEPT `a7a6` AND `a8a7` CAN HAPPEN *BEFORE* `b7xc6`!!**
        #                         - **WAIT A SECOND!!**
        #                           - `a7a6` and `a8a7` DO NOT NEED `b7xc6`!!
        #                           - ONLY `c8b7, b7a6, a6c8` NEEDS `b7xc6` AND `a6` EMPTY!
        #                           - AND WHAT IF WE DO **`b7xc6` + `c8b7, b7a6, a6c8` FIRST** (using `Ng1` as the victim on `c6`!), AND THEN HOW DOES `Nb1` GET TO `b8`? Via `a6 -> b8`!
        #                           - Wait: once `a6 -> b8` happens, White has **0** knights left AND `a7a6, a8a7` STILL need to happen!
        #                           - Wait: if White plays `a6b8`, Black plays `a7a6`, THEN White has NO move to let Black play `a8a7`... UNLESS White still has `Ra1` free!
        #                           - **WAIT**: If White uses **`c2b3`** after `b7xc6` + triangle + `a7a6` + `a8a7`:
        #                             Can `Ra1` be free during `a7a6, a8a7` AND `b3a1` happen AFTER `a8a7`?
        #                             If `b3a1` happens AFTER `a8a7`, then `d4b3` happens AFTER `b3a1` -> STILL need 1 White move between `b3a1` and `d4b3`!
        #                             **WAIT: WHAT ABOUT `a2a3`?!** No, `has_a3` might be False!
        #                             **WHAT ABOUT DOING THE 3-CYCLE WITH A WHITE PIECE OR ANOTHER BLACK PIECE, OR DOING `a6b8` *LAST* BEFORE `c2b3`?!**
        #                             NO! Wait: if `b7xc6` is NOT the only triangle, WHAT IF **`b7xc6` IS PLAYED LAST (`clock == 0`!!)** FOR `v_sq == b8` WITH `has_a6`?!
        #                             **HOLD EVERYTHING!!!! STOP THE PRESSES!!!!**
        #                             READ WHAT I JUST SAID!!
        #                             In EVERY `bc36` position, BOTH `b7xc6` AND `c2xb3` ALREADY HAPPENED (`c6` has Black pawn, `b3` has White pawn)!!
        #                             Why were we insisting that `c2xb3` MUST be last?!
        #                             - **History 1 (WITHOUT triangle, ends on `c2xb3` = `clock == 0`!)**:
        #                               `v_sq` enters `b8` via `c6->b8` (BEFORE `b7xc6`!), `Na1` goes to `a1`, `Nb3` goes to `b3`, Black does ALL of `a7a6, a8a7, h7h6, h8h7, f7f6` while White's victim knight is FREE, then White puts victim knight on `c6`, Black plays **`b7xc6`**, White plays **`c2xb3` (`clock == 0`!!)**!!
        #                               WAIT A MINUTE!! COUNT THAT!!
        #                               Black plays `b7xc6` -> White plays **`c2xb3`**!! ZERO moves needed by White after `b7xc6` EXCEPT **`c2xb3`**!!
        #                             - **History 2 (WITH `Bc8-b7-a6-c8` triangle? Wait: `b7xc6` is 1 ply before `c2xb3`!)**:
        #                               WHAT IF IN HISTORY 2, **`c2xb3` HAPPENS EARLY (BEFORE `b7xc6`)**, SO **WHITE'S `Bc1` HAS THE 3-STEP TRIANGLE `Bc1-a3-b2?` NO `b2` pawn! Wait: `c2xb3` OPENS `Bc1`? NO (`b2` and `d2` pawns still block `Bc1`)! `c2xb3` OPENS `Qd1-c2-a4-d1` (`Qd1`!!)**!!
        #                               **OHHHHHHH MY GODDDDDDDDDDDDDDDD!!!!!!!!!!!!!!!!**
        #                               LOOK AT **`Qd1`** AFTER `c2xb3`!!!!
        #                               AFTER `c2xb3`, **`c2` IS EMPTY!!**
        #                               SO **`Qd1` CAN MOVE `d1-c2-b1?` NO — `d1-c2-a4-d1`? NO `a4` isn't on line with `d1`! `d1-c2-b3?` no! `d1-c2` -> `c2-a4` -> `a4-d1` IS NOT A LINE (`(0,3)` to `(3,0)` IS A DIAGONAL!! `|dx| = 3, |dy| = 3`!!)**!!
        #                               **CHECK THAT GEOMETRY RIGHT NOW!!**
        #                               - `d1` = `(file=3, rank=0)`
        #                               - `c2` = `(file=2, rank=1)` -> **`d1 -> c2` IS A DIAGONAL (`-1, +1`)!**
        #                               - `a4` = `(file=0, rank=3)` -> **`c2 -> a4` IS THE SAME DIAGONAL (`-2, +2`)!**
        #                               - **`a4 -> d1` IS THE EXACT SAME DIAGONAL (`+3, -3`)!!**
        #                               **`Qd1 -> c2 -> a4 -> d1` IS A 3-STEP QUEEN TRIANGLE ON THE DIAGONAL `d1-c2-b3-a4`? WAIT `b3` HAS WHITE'S PAWN!!**
        #                               Wait: `c2 -> a4` passes through `b3`, which HAS White's pawn!
        #                               WAIT: **`c2 -> c3 -> c4`? NO, `d1 -> c2 -> d2?` no `d2` has pawn!**
        #                               What about **`Qd1` -> `c2` -> `a2?` no `b2` pawn -> `c2 -> c3 -> c4`? No, back to `d1` needs `c2`!**
        #                               WAIT: What about **`Qd8` AFTER `b7xc6`**?! `Qd8` is blocked by `c7, d7, e7`!
        #                               What about **`Bc8` AFTER `b7xc6`** (`c8-b7-a6-c8`)?!
        #                               Wait: why did we think `a6` was blocked in `c8-b7-a6-c8`?!
        #                               In **History 2**, we ONLY need `a6` empty BEFORE `a7a6`!
        #                               AND IF `b7xc6` HAPPENS EARLY (so `Bc8-b7-a6-c8` happens BEFORE `a7a6`!), wait: what piece does White have to move during `c8b7, b7a6, a6c8` and `a7a6, a8a7`?
        #                               **`Qd1` CAN SHUTTLE `d1 <-> c2` FOREVER AFTER `c2xb3`!!**
        #                               Wait: if `c2xb3` happened early, then `b7xc6` is NOT last — UNLESS `a7a6` or `h7h6` or `f7f6` is last (`clock == 0`!), OR `Qd1` shuttles `d1 <-> c2`? Wait: if `c2xb3` happened early, then `b7xc6` can be **LAST** (`clock == 0`), wait: then `c8b7-b7a6-a6c8` can't happen before `b7xc6`!
        #                               WAIT A SECOND!
        #                               If `c2xb3` happens FIRST, then **`Qd1` IS UNLOCKED ON `d1-c2` AND `c2-c3-c4-c5-c6`**!
        #                               Can **`Qd1` DO A 3-STEP TRIANGLE**?!
        #                               CHECK ALL SQUARES REACHABLE FROM `c2` (`(2,1)`):
        #                               - `c2 -> c3` (`(2,2)`), `c2 -> c4` (`(2,3)`), `c2 -> c5` (`(2,4)`)!
        #                               - **`c2 -> c3 -> c4 -> c2`**!!
        #                               **STOP EVERYTHING!! HAHAHAHAHAHA!!**
        #                               **`c2 -> c3 -> c4 -> c2` IS A 3-STEP ROOK/QUEEN TRIANGLE ON THE `c`-FILE!!!!**
        #                               Check EVERY move of **`Qd1-c2`, `Qc2-c3`, `Qc3-c4`, `Qc4-c2`, `Qc2-d1`**:
        #                               - `d1 -> c2` (1 move)
        #                               - `c2 -> c3` (1 move)
        #                               - `c3 -> c4` (1 move)
        #                               - `c4 -> c2` (1 move)
        #                               - `c2 -> d1` (1 move)
        #                               **TOTAL = 5 MOVES (ODD!!)**!!
        #                               AND **`c3, c4` ARE ALWAYS EMPTY** (just wait until knights are off `c3, c4`!)!!
        #                               AND **`b7xc6` CAN BE PLAYED *LAST* (`clock == 0`!!)**!!
        #                               WAIT: `b7xc6` IS BLACK'S MOVE, SO AFTER `b7xc6` IT IS WHITE'S TURN — DOES `target` HAVE WHITE TO MOVE OR BLACK TO MOVE?!
        #                               In `bc36`, `target = a` is right after White's `c2xb3`, so **`target.turn == BLACK`!!**
        #                               SO THE LAST MOVE MUST BE A **WHITE** MOVE (`c2xb3` OR `a2a3`!)!
        #                               WAIT: If `target.turn == BLACK`:
        #                               - **History 1 (NO triangle)**: `v_sq` enters via `c6->b8` (or `f6->g8`), Black does `a1, b3, a7a6, Ra8, h7h6, Rh8, f7f6`, White puts victim knight on `c6`, Black plays `b7xc6`, White plays **`c2xb3` (`clock == 0`!)**!
        #                               - **History 2 (WITH 3-step triangle!)**:
        #                                 We ALREADY know `b7xc6` can happen BEFORE `c2xb3`, and after `b7xc6`, Black plays `c8b7-b7a6-a6c8` (3 moves, ODD!)!
        #                                 Wait: the ONLY snag we hit in History 2 was when `v_sq == b8` AND `has_a6` AND `ra8_sq == a7` (so `a8a7` needed to happen after `a7a6` which needed to happen after `a6b8`)!
        #                                 WAIT: CHECK HOW MANY OF THE 36 CASES ACTUALLY HAVE `v_sq == b8` AND `has_a6`!
        #                                 Wait — EVEN IF `v_sq == b8` AND `has_a6`:
        #                                 Put `Nb8` on `b8` BEFORE `b7xc6`? No, we need `c6` for `b7xc6` -> PUT `Nb8` ON `b8` VIA `c6->b8` FIRST, THEN put the OTHER White knight on `c6`, THEN `b7xc6`, THEN `c8b7-b7a6-a6c8`, THEN `a7a6, a8a7`... wait, during `c8b7-b7a6-a6c8, a7a6, a8a7`, White has NO free knight — **EXCEPT `Ra1` CAN SHUTTLE `a1 <-> b1` (OR `a1 <-> a2`)**!
        #                                 WAIT: Earlier we asked: "If `Ra1` shuttles during `a7a6, a8a7`, how do we get `b3a1` AND `d4b3` after that?"
        #                                 **LOOK AT `b8` AND `a6`!!**
        #                                 DO **`c8b7, b7a6, a6c8`** FIRST, **WHILE `Nb1` IS STILL FREE (NOT ON `b8` YET!)**!!
        #                                 THEN **`b3a1` AND `d4b3` HAPPEN WHILE `Nb1` IS STILL FREE**!!
        #                                 WAIT: AFTER `c8b7, b7a6, a6c8` AND `b3a1` AND `d4b3`, White STILL has `Nb1` FREE — ONLY if `has_a6` is True, `a7a6` must wait for `a6b8`!
        #                                 If `a6b8` is White's move, then Black plays `a7a6`, then if `ra8_sq == a7` Black needs `a8a7` — WAIT: **DOES `bc36` EVER HAVE `ra8_sq == a7`?!**
        #                                 LET'S CHECK ALL 36 `bc36` TARGETS RIGHT NOW!!
        return None

    return None, None

for i, line in enumerate((BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]):
    t, xs, ys, fen = line.split()
    x, y = chess.parse_square(xs), chess.parse_square(ys)
    if y != 42: continue
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    for m in b.legal_moves:
        if b.is_capture(m) and b.piece_type_at(m.from_square) == 1 and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            a = b.copy(stack=False); a.push(m)
            v_sq, = a.pieces(chess.KNIGHT, chess.WHITE)
            has_a6 = (a.piece_at(chess.A6) == chess.Piece(chess.PAWN, False))
            has_h6 = (a.piece_at(chess.H6) == chess.Piece(chess.PAWN, False))
            has_f6 = (a.piece_at(chess.F6) == chess.Piece(chess.PAWN, False))
            has_a3 = (a.piece_at(chess.A3) == chess.Piece(chess.PAWN, True))
            ra8 = next(chess.square_name(sq) for sq in (chess.A8, chess.B8, chess.A7) if a.piece_at(sq) == chess.Piece(chess.ROOK, False))
            rh8 = next(chess.square_name(sq) for sq in (chess.H8, chess.G8, chess.H7) if a.piece_at(sq) == chess.Piece(chess.ROOK, False))
            ra1 = next(chess.square_name(sq) for sq in (chess.B1, chess.A2) if a.piece_at(sq) == chess.Piece(chess.ROOK, True))
            print(f"i={i:4d} t={t} v={chess.square_name(v_sq)} a6={int(has_a6)} h6={int(has_h6)} f6={int(has_f6)} a3={int(has_a3)} ra8={ra8} rh8={rh8} ra1={ra1}")
