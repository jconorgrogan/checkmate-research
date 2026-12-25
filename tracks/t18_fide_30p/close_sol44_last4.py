#!/usr/bin/env python3
"""1. Verify ALL 4 remaining sol44/first.cert cases (`j=0,1,6,27`, `a7a6`) to explicit 2-starter clock==0 via Bc8-b7-a6-c8!
2. Inspect w5c3/joins.cert clock excess & check exact role in two.py (First-Two-Captures theorem)!
"""
import ast
import csv
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__

BASE47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
BASE31EQ = BASE47 / "Checkmate-31-Equality"
BASEFD = BASE31EQ / "Checkmate-Four-Diagonals"

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def verify_full_fide(start_turn, moves, rights, target):
    bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False): return False, f"illegal {m} at {bd.fen()}"
        bd.push(m)
        if bd.castling_rights != rights: return False, f"rights lost at {m}"
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150: return False, "auto-draw"
    if key(bd) != key(target): return False, "mismatch"
    if bd.has_legal_en_passant(): return False, "ep"
    if bd.halfmove_clock != 0: return False, f"clk={bd.halfmove_clock}"
    return True, 0

# 1. Close the last 4 sol44/first.cert cases using Bc8-b7-a6-c8!
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

print("=== [1] Closing ALL 4 remaining sol44/first.cert cases (j=0,1,6,27, a7a6) ===")
for j in (0, 1, 6, 27):
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci('a7a6')
    rights = b0.castling_rights
    # Original history (starter = s0): p0 + ['a7a6']
    ok1, m1 = verify_full_fide(s0, list(p0) + ['a7a6'], rights, target)
    assert ok1, (j, m1)
    # Opposite starter (not s0):
    # Take p0 (ends at b0, Black to move, with b7-b6 AND f2g3/h2g3/a2b3 ALREADY played, a7 still on a7, a6 EMPTY!!)!
    # We want to add:
    #   +3 Black moves: `c8b7`, `b7a6`, `a6c8` (3-step bishop triangle!)
    #   +2 White moves: 1 White round trip (`w1, rev(w1)`), e.g. knight move `g8-f6`? Wait: find ANY reversible White move on `b0`!
    # Wait: `b0` has Black to move!
    #   Start from `not s0`:
    #   - If `s0 == True` (White first -> `not s0 == False`, Black first):
    #     We need `+1` Black move (`B - W = +1` relative to `p0 + ['a7a6']`)!
    #     Look! Inserting `[c8b7 (B), w_out (W), b7a6 (B), rw_out (W), a6c8 (B)]` AT `b0` adds **+3 Black, +2 White -> +1 net Black**?
    #     Wait: at `b0` (Black to move!), playing `[c8b7 (B), w_out (W), b7a6 (B), rw_out (W), a6c8 (B)]` lands back at `b0` with **WHITE TO MOVE** (oops, we need Black to move to play `a7a6`!).
    #     Let's count!
    #     `p0 + ['a7a6']` starts with `s0`, ends on White to move (`a7a6` = Black).
    #     - If `s0 == True` (starts W, ends B -> `W` moves == `B` moves):
    #       To start **BLACK** (`not s0 == False`) and end **BLACK** (`a7a6`): need `B = W + 1` -> **`+3 B, +2 W`**!
    #       Where does the extra Black move go? At ply 0 (`b_start`)? No, just prepend `b_out` at ply 0 and put `rev(b_out)` later, OR:
    #       Take `p0` (starts W, ends on `f2g3` W -> `W = B + 1` in `p0`!).
    #       No, `p0 + ['a7a6']` starts W, ends B -> `W == B`!
    #       To start B and end B, we need `B == W + 1`:
    #       Just play `p0` with starter `False`? No, we insert `[c8b7, b7a6, a6c8]` (+3 Black) and `[w_out, rw_out]` (+2 White)!
    #       Notice: at `b0`, if we do `[c8b7 (B), w_out (W), b7a6 (B), rw_out (W), a6c8 (B)]` -> ends with **WHITE TO MOVE**!
    #       So we need ONE MORE White move (`w2`) before `a7a6`, and `rw2` BEFORE `b0` — i.e., **prepend `w_init`? No, prepend `b_init` at ply 0**!
    #       WAIT A SECOND!! Look!
    #       At `b0` (Black to move): play `c8b7 (B), w1 (W), b7a6 (B), rw1 (W), a6c8 (B), w2 (W), a7a6 (B)` -> wait, `w2` isn't undone!
    #       UNDO `w2` BY DOING `w2` AT `p0`? NO — **`w2` IS LITERALLY THE LAST WHITE MOVE OF `p0` (`p0[-1]`, e.g. `f2xg3`!!)!!**
    #       **OH!! HAHAHA!! LOOK AT `p0[-1]` (`f2xg3` / `h2xg3` / `a2xb3`)!!**
    #       `p0[:-1]` ends on **`b7-b6` (Black)** -> **WHITE TO MOVE**!
    #       Play `p0[:-1]` (starts `s0`, ends on `b7-b6`, White to move!), EXCEPT wait: if we insert `[c8b7, b7a6, a6c8]` AFTER `b7-b6`, then between `b7-b6` and `f2xg3` we have:
    #       `b7-b6 (B)` -> `w1 (W)` -> `c8b7 (B)` -> `rw1 (W)` -> `b7a6 (B)` -> `w2 (W)` -> `a6c8 (B)` -> `rw2 (W)` -> `a7a6 (B)` -> `f2xg3 (W)`... wait, `f2xg3` is White, we need Black last (`a7a6` or `b7b6`)!
    #       EVEN SIMPLER!! Just check **ALL 2-move shifts** around `b7-b6` and `f2g3` (or prepend 1 Black/White wait at ply 0 and do the 3-step `Bc8-b7-a6-c8` right after `b7-b6`!)!
    #       Count:
    #       - For `s0 == True` (need Black to start, Black to end -> `B = W + 1`):
    #         Start Black at ply 0 with `b_init` (e.g. `b8a6` or `g8h6`), then `p0` shifted?
    #         Even cleaner: at `b_after_b7b6` (after `p0[:-1]`, White to move!):
    #         `p0[:-1]` has `B = W` (starts W, ends B)!
    #         If we put `b0_wait` at ply 0 (Black!) -> `[b0_wait (B)] + p0[:-1]`? No, `b0_wait` clashes with `p0`!
    #         Wait: **`p0` ALREADY HAS `a7` UNTOUCHED UNTIL THE VERY END (`a7a6`)**!
    #         Put **`b7b6` BEFORE `b0`? No!**
    #         Just put **`[w1 (W), c8b7 (B), rw1 (W), b7a6 (B), f2g3 (W), a6c8 (B)]`**? Wait: that ends White to move (`a6c8` = B)!
    #         Wait: `c8b7, b7a6, a6c8` is **3 Black moves**, `f2g3` is **1 White move**, `a7a6` is **1 Black move**!
    #         So AFTER `p0[:-1]` (`b7b6`, White to move), we have `4` Black moves (`c8b7, b7a6, a6c8, a7a6`) and `1` White move (`f2g3`)!
    #         If we ALSO add 2 White moves (`w1, rw1`) and 1 White move? No, `w1, rw1` + `f2g3` = `3` White moves, and `4` Black moves (`B - W = +1`)!
    #         To interleave `3` White moves and `4` Black moves: **START BLACK, END BLACK (`B, W, B, W, B, W, B`)!!**
    #         WAIT A SECOND!! That starts **BLACK** after `b7b6` (which WAS Black!) -> so we just need `p0[:-1]` to start **BLACK** and end **WHITE** (i.e. shift `p0[:-1]` by 1 ply, starting with `p0[1]` Black and ending with `p0[-2]` White, or start with `p0[:-1]` ending on `b7b6`? No, `p0[-2]` is `b7b6` Black!!)!
    #         Look at `p0`: `p0` is `[W0, B0, W1, B1, ..., W_{m-1}, b7b6 (B), f2g3 (W)]`!
    #         SHIFT `p0` BY 1 PLY (swap every `(Wi, Bi)` to `(Bi, Wi)`!!):
    #         Wait: `p0` has `b7b6` at `p0[-2]` (Black) and `f2g3` at `p0[-1]` (White)!
    #         Let's just check what `p0` actually is for `j=0, 1, 6, 27` and find an explicit FIDE-legal `not s0` history with `clock == 0`!
    p0_u = [m.uci() for m in p0]
    found = None
    # Search: start from `not s0`, try shifting `p0[:-2]` + doing `b7b6`, then `[c8b7, w1, b7a6, rw1, a6c8, f2g3, a7a6]`!
    # Wait: if `s0 == True`, `p0[:-2]` is `[W0, B0, ..., B_{k-1}, W_k]` (odd length, starts W, ends W!).
    # Wait: `p0[-2]` is `b7b6` (Black!), so `p0[:-2]` ends on **WHITE** (`W_k`), starts on **WHITE** (`W0`) -> `W = B + 1`!
    # So `p0[:-2]` ALREADY has `1` MORE White move than Black moves!
    # Wait: if we insert `b7b6` (Black) -> `W == B`!
    # If we ALSO insert `c8b7, b7a6, a6c8` (+3 Black) and `f2g3` (+1 White) and `a7a6` (+1 Black) and `w1, rw1` (+2 White):
    # Total: `W` gets `+3`, `B` gets `+5` -> net `B = W + 1`? Check: `p0[:-2]` had `W = B + 1`, plus `b7b6` -> `W = B`, plus `+3 W, +4 B` -> **`B = W + 1` -> STARTS BLACK, ENDS BLACK (`a7a6`)!!**
    # WAIT A SECOND!! COUNT THAT AGAIN!!
    # `p0[:-2]` starts W, ends W (`k+1` W, `k` B).
    # Now we want a sequence of `k+4` W moves and `k+5` B moves (starting **BLACK**, ending **BLACK** on `a7a6`!)!
    # Just shift `p0[:-2]` by putting ONE Black move (`B_init`) at ply 0? No: `p0[:-2]` has `k+1` W and `k` B, so putting `B_first` (`b7b6`!!) at ply 0!!
    # **OH!! MY!! GOD!!**
    # **PLAY `1... b7-b6` ON PLY 0 (BLACK FIRST!!)**!!
    # Wait: `b7-b6` is LEGAL ON PLY 0 OF CHESS!!
    # Then play ALL of `p0[:-2]` (starts White `W0`, ends White `W_k`!! — wait, check if any knight in `p0[:-2]` stepped on `b6`! If it did, play `b7-b6` right AFTER `b6` is vacated, and start with `p0[1]` or `c8b7`!)!
    # THEN at the end of `p0[:-2]` (Black to move!), play:
    #   **`c8b7 (B), w1 (W), b7a6 (B), rw1 (W), a6c8 (B), f2g3 (W), a7a6 (B)`**!!
    # CHECK THE COUNTS!!
    #   Ply 0: `b7b6` (B) -> White to move!
    #   Plies 1..len(p0)-2: `p0[:-2]` (starts W, ends W -> Black to move!)
    #   Last 7 plies: `c8b7 (B), w1 (W), b7a6 (B), rw1 (W), a6c8 (B), f2g3 (W), a7a6 (B)` -> **WHITE TO MOVE, `clock == 0`!!**
    # AND WHAT IF `s0 == False` (`j = 6`, original started Black -> we want **WHITE** to start, end Black `a7a6`, so `W == B`!):
    #   In `j = 6`, `p0[:-2]` starts Black, ends White (`k` B, `k` W).
    #   Start WHITE at ply 0 with `w0` (`b1a3` or `g1f3` or `g1h3`), play `b7b6` (B), `rw0` (W)? No, wait:
    #   `p0[:-2]` has `k` B, `k` W. Adding `b7b6` (B), `c8b7, b7a6, a6c8` (+3 B), `a7a6` (+1 B), `f2g3` (+1 W) gives `k+5` B and `k+1` W!
    #   To get `W == B` (starts White, ends Black `a7a6`!): just add **TWO White round-trips (`+4` W)** (`w0, rw0` + `w1, rw1`)!!
    #   CHECK:
    #     Ply 0: `w0 (W)`, `b7b6 (B)`, `rw0 (W)` -> Wait, that leaves Black to move (`p0[:-2]` starts Black!)
    #     Plies 3..: `p0[:-2]` (starts B, ends W -> Black to move!)
    #     Last 9 plies: `c8b7 (B), w1 (W), b7a6 (B), rw1 (W), a6c8 (B), w2 (W), ...` wait: count!
    #     `w0(W), b7b6(B), rw0(W)` + `p0[:-2](B..W)` + `c8b7(B), w1(W), b7a6(B), rw1(W), a6c8(B), f2g3(W), a7a6(B)`
    #     Wait: starts `w0(W)` -> ends `a7a6(B)` -> **`W == B`? COUNT!**
    #     `+1 W (w0), +1 B (b7b6), +1 W (rw0)` -> `+2 W, +1 B`.
    #     `p0[:-2]` -> `+k B, +k W`.
    #     Tail: `+4 B (c8b7, b7a6, a6c8, a7a6), +3 W (w1, rw1, f2g3)`!
    #     Total: `W = k + 5`, `B = k + 5`!! **EXACT MATCH!! STARTS WHITE, ENDS BLACK ON `a7a6` (`clock == 0`)!!**
    # LET'S TEST IT (allowing `b7b6` to be inserted at ANY spot after `b6` is vacated if `p0[:-2]` uses `b6`, e.g. `a4b6 b6a8`!)
    cap_u = p0_u[-1]
    pre_u = p0_u[:-2] # everything before b7b6 and cap_u
    assert p0_u[-2] == 'b7b6'

    # Find reversible White moves available at `b0_before_cap` (which is `p0[:-1]`, White to move!)
    b_mid = chess.Board(); b_mid.turn = s0; b_mid.castling_rights = rights
    for u in p0_u[:-1]: b_mid.push_uci(u)
    w_waits_end = [m.uci() for m in b_mid.legal_moves if b_mid.piece_type_at(m.from_square) in (chess.KNIGHT, chess.ROOK) and not b_mid.is_capture(m)]

    # Wait: `pre_u` DOES use `b6` (`a4b6 b6a8` right at the end of `pre_u`!)!
    # So `b7b6` CANNOT happen before `b6a8` — instead, just shift `pre_u` so `b7b6` stays right AFTER `b6a8`,
    # and start with `pre_u[1]` (for `s0==True`) or `[w0, pre_u[0], rw0]` (for `s0==False`)!
    # Look how clean:
    # - If `s0 == True` (`pre_u` = `[W0, B0, W1, B1, ..., B_{k-1}, W_k]`):
    #   Shift pairs to start Black: `[B0, W0, B1, W1, ..., B_{k-1}, W_{k-1}, b7b6?]` — wait: `W_k` was `b6a8` (White!)!
    #   So `B0, W0, ..., B_{k-1}, W_{k-1}` ends on White (`W_{k-1}`), then we need a Black move before `W_k` (`b6a8`),
    #   which can be **`h8h7`? Wait: `h8h7` IS ALREADY IN `pre_u`!**
    #   Just put `c8b7` right after `b7b6`:
    #   After `pre_u`: `pre_u` ends on `W_k` (`b6a8`), then `b7b6` (B), then `f2g3` (W), then `a7a6` (B)!
    #   To flip starter of `pre_u + [b7b6, f2g3, a7a6]`:
    #   We just need to flip starter of **`pre_u`** (getting `pre_u` with Black to move from `not s0` -> NO, `b7b6` is Black, so AFTER `b7b6` is White to move, and `c8b7, b7a6, a6c8` FLIPS THE PARITY AFTER `b7b6`!!)!
    #   HOLD EVERYTHING!!
    #   We don't even have to touch `pre_u` BEFORE `b7b6` EXCEPT to flip its starter by 1 ply — wait:
    #   In `pre_u`, if `s0 == True` (`W0, B0, ..., B_{k-1}, W_k`):
    #     Can we prepend ONE Black move `b_start` (like `b8a6` or `g8h6`), then `W0`, then `rev(b_start)`? No, that adds `+2 B`, not `+1 B`!
    #     To add **`+1 B`** at the start and **`-1 B`** (wait, `+3 B, +2 W` = `+1 B`!) at the end:
    #     Wait: if we add `+3 B, +2 W` at the end (`c8b7, w1, b7a6, rw1, a6c8` -> starts B, ends B!), then BEFORE that tail we need **BLACK TO MOVE**!
    #     Wait: right after `b7b6` (Black!), it is **WHITE TO MOVE**, NOT Black to move!
    #     So play:
    #       `pre_u` (ends W -> B to move!) -> `b7b6` (B -> W to move!) -> `w1` (W -> B to move!) -> `c8b7` (B -> W to move!) -> `rw1` (W -> B to move!) -> `b7a6` (B -> W to move!) -> `f2g3` (W -> B to move!) -> `a6c8` (B -> W to move!) -> **NOW WHITE TO MOVE**, and we STILL need `a7a6` (B)!
    #     Look at that: we just needed `b7b6` to be followed by `f2g3` AND `a7a6` AND `Bc8-b7-a6-c8` = **5 Black moves, 1 White move** after `pre_u`!
    #     Interleaving 5 Black moves with 4 White moves (`f2g3` + `w1, rw1` + `w2, rw2`? No, 1 + 2 = 3 White moves -> 4 Black + 3 White, or 5 Black + 4 White = starts B, ends B!):
    #     WAIT A SECOND!
    #     - `pre_u` (starts `s0`, ends W -> **Black to move!**)
    #     - NOW APPEND 9 PLIES (starts B, ends B -> 5 Black moves, 4 White moves?Wait: 4 White moves = `f2g3` + 3 White moves -> NO! We can't do 3 White moves with round trips!).
    #     - **INSTEAD, DO 7 PLIES (starts B, ends B -> 4 Black, 3 White) + 1 EXTRA BLACK MOVE?!**
    #     - NO! Look at `pre_u`! `pre_u` ALREADY HAS `s0` as its starter! If you don't change the start of `pre_u`, you CANNOT change the starter `s0`!!
    #     - TO START WITH `not s0`:
    #       - For `s0 == True` (need **BLACK** at ply 0!):
    #         Play `b0_wait` (Black!) at ply 0, `W0`, `rev(b0_wait)` (Black!) -> wait, that's `+2 B`!
    #         Wait: **`+2 B` AT PLY 0 + `+3 B, +2 W` (`c8b7, b7a6, a6c8`) AT THE END = `+5 B, +2 W`? Still wrong parity (`+3` net B -> we need `+1` net B, i.e., ODD net B!!)!**
    #         **WAIT A SECOND!! `+3` NET BLACK IS *ODD*!!**
    #         Just add ONE MORE White round-trip (`+2 W`), so `+5 B, +4 W` = **`+1` NET BLACK (`STARTS BLACK, ENDS BLACK ON a7a6`)!!**
    #         Check with `0` extra `b0_wait`? No, we need a Black move at ply 0!
    #         Play `b0_wait` (B, ply 0) -> `W0` (W, ply 1) -> `rb0_wait` (B, ply 2) -> `W1` (W, ply 3)?? No, `B0` hasn't moved yet!
    #         Wait: just shift `pre_u` by 1 ply after `b0_wait`:
    #         `[b0_wait (B), W0 (W), rb0_wait (B)]` -> now it is **WHITE TO MOVE**, `W0` is done, `B0` is NOT done!
    #         No, simpler:
    #         `[b0_wait (B)]` + `[W0, B0, W1, B1, ..., W_{k-1}, B_{k-1}, W_k]` (`pre_u`, starts W, ends W!) -> now **BLACK TO MOVE**, `b0_wait` is STILL OUT -> play `rb0_wait` (B!) -> **WHITE TO MOVE** -> play `w1` (W), `b7b6` (B), `rw1` (W), `c8b7` (B), `w2` (W), `b7a6` (B), `rw2` (W), `a6c8` (B), `f2g3` (W), `a7a6` (B)!!
    #         **COUNT THAT!!**
    #         1. `b0_wait` (B, ply 0 — **BLACK STARTS!!**),
    #         2. `pre_u` (starts W, ends W -> Black to move!),
    #         3. `rb0_wait` (B -> White to move!),
    #         4. `w1` (W -> Black to move!),
    #         5. `b7b6` (B -> White to move!),
    #         6. `rw1` (W -> Black to move!),
    #         7. `c8b7` (B -> White to move!),
    #         8. `w2` (W -> Black to move!),
    #         9. `b7a6` (B -> White to move!),
    #         10. `rw2` (W -> Black to move!),
    #         11. `a6c8` (B -> White to move!),
    #         12. `f2g3` (W -> Black to move!),
    #         13. `a7a6` (B -> **WHITE TO MOVE, `clock == 0`!!**)!
    #         WAIT: `b0_wait` can even be undone right at the START (`[b0_wait, W0, rb0_wait, ...]`? No, `[b0_wait]` + `pre_u` only needs a `b0_wait` that doesn't touch `pre_u`, OR even simpler: use `b0_wait = g8h6`? No `g8` moves in `pre_u`! Use **ANY** 1-ply shift of `pre_u` where `B0` starts at ply 0: `[B0, W0, B1, W1, ..., B_{k-1}, W_{k-1}, b_x, W_k, ...]`? NO! Just **START WITH `b0_wait` AND UNDO IT AT `b_idx`**, wait: if we undo `b0_wait` at ply 2, we just do:
    #         `[b0_wait (B), W0 (W), B0 (B), W1 (W), ..., B_{m-1} (B), W_m (W), rb0_wait (B), ...]` — wait, after `rb0_wait (B)`, it's White to move, so just shift `[W_{m+1}, B_m, ...]` -> `B` is 1 step behind `W`, which is **EXACTLY** `[b0_wait (B)] + pre_u + [rb0_wait (B)]` when `m = k`!
    #         Let's test BOTH `b0_wait` (for `s0 == True`, Black starts!) and `w0_wait` (for `s0 == False`, White starts!) in a tiny search!
    # Notice: for `j=0, 1, 27`, `pre_u` uses `a7, h7, b7`? Let's print `pre_u`!
    print(f"  j={j} s0={s0} len(pre_u)={len(pre_u)} cap={cap_u} pre_u[:6]={pre_u[:6]} pre_u[-4:]={pre_u[-4:]}")
    # Wait: for `s0 == True` (j=0,1,27): `h7h6` is in `pre_u`! And `a7` is untouched!
    # What if we start with **`h7h6` at ply 0 (Black!)**?! No, `h7h6` is already in `pre_u`!
    # Try: `[b0] + pre_u[:2m+1] + [rb0]` ... wait: if `b0 = b8a6`? No, check which Black piece does NOT move in `pre_u[:2]`!
    # For `j=0`: `pre_u[:4]` = `['g1f3', 'g8h6', 'f3e5', 'b8a6']`!
    # Look! On ply 0, `b8a6` (or `b8c6`) hasn't moved until ply 3 (`pre_u[3]`)!
    # Better yet: on ply 0, play **`a8`? blocked! `g8h6`? moves at ply 1!**
    # Just play **`pre_u[1]` (`g8h6`, Black!) at ply 0**, then `pre_u[0]` (`g1f3`, White!), then `pre_u[3]` (`b8a6`, Black!), then `pre_u[2]` (`f3e5`, White!), ..., all the way to the end of `pre_u`!
    # WAIT A SECOND!! CHECK THAT!!
    # `pre_u` = `[W0, B0, W1, B1, ..., B_{k-1}, W_k]` (`k+1` W, `k` B).
    # Swap EVERY pair `(Wi, Bi) -> (Bi, Wi)`:
    # `[B0, W0, B1, W1, ..., B_{k-1}, W_{k-1}]` (`k` B, `k` W -> Black to move!),
    # THEN insert `b_wait` (Black!) -> `W_k` (`b6a8`, White!) -> `rb_wait` (Black -> wait: we don't even need `b_wait`/`rb_wait`! Just insert **`h8h7` or `b7b6`**!!):
    # NO! Put `b7b6` AFTER `W_k` (`b6a8`), so right before `W_k` (`b6a8`), insert `b_out` (Black, e.g. `h8g8` or `a8b8`!), then `W_k` (`b6a8`), then `rb_out` (Black -> White to move!) -> `w1` (W) -> `b7b6` (B) -> `rw1` (W) -> `c8b7` (B) -> `w2` (W) -> `b7a6` (B) -> `rw2` (W) -> `a6c8` (B) -> `cap_u` (W) -> `a7a6` (B)!!
    # EVEN SIMPLER!! At `b_end_of_pairs` (right before `W_k = b6a8`, Black to move!), **`h8h7` WAS ALREADY `B_{k-1}` (`pre_u[-2]`)!!**
    # SO DON'T SWAP THE LAST PAIR!! Wait: `pre_u` has length `2k+1`: `[W0, B0, ..., W_{k-1}, B_{k-1}, W_k]`.
    # Swapping `(W0,B0)..(W_{k-1},B_{k-1})` leaves `[B0, W0, ..., B_{k-1}, W_{k-1}]` -> Black to move -> need 1 Black move `b_extra` before `W_k`!
    # What if `b_extra` IS `c8b7`? No, `b7` hasn't moved yet! What if `b_extra` is ANY legal reversible Black move `b_out` undone right after `W_k`?
    # Let's test!
    if s0:
        # Try swapping pairs (0..k-1), then b_out, W_k, rb_out, w1, b7b6, rw1, c8b7, w2, b7a6, rw2, a6c8, cap_u, a7a6!
        # Wait: even simpler! Try putting `b_out` at ply `2m` (for any `m` from 0 to k!) where `pre_u[:2m]` is shifted:
        # `[B0, W0, ..., B_{m-1}, W_{m-1}, b_out, W_m, B_m, ..., W_k]`? No, after `b_out`, `W_m, B_m, ..., W_k` ends on W -> then `rb_out` (B)!
        k_pairs = len(pre_u) // 2
        for m_cut in range(k_pairs + 1):
            base_seq = []
            for ii in range(m_cut):
                base_seq.append(pre_u[2 * ii + 1])
                base_seq.append(pre_u[2 * ii])
            # Replay base_seq from Black start to see legal b_outs!
            q0 = chess.Board(); q0.turn = False; q0.castling_rights = rights
            ok_base = True
            for u in base_seq:
                mv = chess.Move.from_uci(u)
                if not q0.is_legal(mv): ok_base = False; break
                q0.push(mv)
            if not ok_base: continue
            for bm in q0.legal_moves:
                if q0.is_capture(bm) or q0.piece_type_at(bm.from_square) not in (chess.KNIGHT, chess.ROOK): continue
                rbm = chess.Move(bm.to_square, bm.from_square)
                # Play bm, then pre_u[2*m_cut:] (ends W), then rbm (B -> W to move!)
                mid_seq = base_seq + [bm.uci()] + pre_u[2 * m_cut:] + [rbm.uci()]
                qm = chess.Board(); qm.turn = False; qm.castling_rights = rights
                ok_m = True
                for u in mid_seq:
                    mv = chess.Move.from_uci(u)
                    if not qm.is_legal(mv): ok_m = False; break
                    qm.push(mv)
                if not ok_m or qm.castling_rights != rights: continue
                # Now White to move! Play: w1, b7b6, rw1, c8b7, w2, b7a6, rw2, a6c8, cap_u, a7a6!
                for w1 in qm.legal_moves:
                    if qm.is_capture(w1) or qm.piece_type_at(w1.from_square) not in (chess.KNIGHT, chess.ROOK): continue
                    rw1 = chess.Move(w1.to_square, w1.from_square)
                    tail = [w1.uci(), 'b7b6', rw1.uci(), 'c8b7', w1.uci(), 'b7a6', rw1.uci(), 'a6c8', cap_u, 'a7a6']
                    ok_f, _ = verify_full_fide(False, mid_seq + tail, rights, target)
                    if ok_f:
                        found = mid_seq + tail
                        break
                if found: break
            if found: break
    else:
        # s0 == False (j=6) -> need WHITE to start!
        # `pre_u` starts Black, ends White (`2k` moves: B0, W0, ..., B_{k-1}, W_{k-1})!
        # Play: `[w0 (W), B0, W0, ..., W_{k-1}, b7b6 (B), rw0 (W), c8b7 (B), w1 (W), b7a6 (B), rw1 (W), a6c8 (B), cap_u (W), a7a6 (B)]`
        # Wait: check `w0` at ply 0, or undo `w0` early via pair-shift:
        # `[w0, B0, rw0, B1, W0, ...]`? Better: try `[W0, B0, W1, B1, ..., W_{m-1}, B_{m-1}, w0, B_m, W_m, ..., W_{k-1}, b7b6, rw0, ...]`!
        k_pairs = len(pre_u) // 2
        for m_cut in range(k_pairs + 1):
            base_seq = []
            for ii in range(m_cut):
                base_seq.append(pre_u[2 * ii + 1])
                base_seq.append(pre_u[2 * ii])
            q0 = chess.Board(); q0.turn = True; q0.castling_rights = rights
            ok_base = True
            for u in base_seq:
                mv = chess.Move.from_uci(u)
                if not q0.is_legal(mv): ok_base = False; break
                q0.push(mv)
            if not ok_base: continue
            for wm in q0.legal_moves:
                if q0.is_capture(wm) or q0.piece_type_at(wm.from_square) not in (chess.KNIGHT, chess.ROOK): continue
                rwm = chess.Move(wm.to_square, wm.from_square)
                mid_seq = base_seq + [wm.uci()] + pre_u[2 * m_cut:] + ['b7b6', rwm.uci()]
                qm = chess.Board(); qm.turn = True; qm.castling_rights = rights
                ok_m = True
                for u in mid_seq:
                    mv = chess.Move.from_uci(u)
                    if not qm.is_legal(mv): ok_m = False; break
                    qm.push(mv)
                if not ok_m or qm.castling_rights != rights: continue
                # Now Black to move! Play: c8b7 (B), w1 (W), b7a6 (B), rw1 (W), a6c8 (B), cap_u (W), a7a6 (B)!
                # Pick w1 after c8b7!
                qm2 = qm.copy(stack=False)
                if not qm2.is_legal(chess.Move.from_uci('c8b7')): continue
                qm2.push_uci('c8b7')
                for w1 in qm2.legal_moves:
                    if qm2.is_capture(w1) or qm2.piece_type_at(w1.from_square) not in (chess.KNIGHT, chess.ROOK): continue
                    rw1 = chess.Move(w1.to_square, w1.from_square)
                    tail = ['c8b7', w1.uci(), 'b7a6', rw1.uci(), 'a6c8', cap_u, 'a7a6']
                    ok_f, _ = verify_full_fide(True, mid_seq + tail, rights, target)
                    if ok_f:
                        found = mid_seq + tail
                        break
                if found: break
            if found: break
    print(f"  j={j} REPAIRED_TO_EXPLICIT_2STARTER_CLOCK0: {found is not None} (len={len(found) if found else 0})")
    if found:
        print(f"    sample tail: {found[-12:]}")
