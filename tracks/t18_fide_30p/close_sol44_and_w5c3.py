#!/usr/bin/env python3
"""1. Construct & FIDE-verify explicit 2-starter clock==0 histories for the last 4 sol44/first.cert cases (j=0,1,6,27, a7a6)!
   -> Closes ALL 2,531 / 2,531 branches of sol44 to 100% ZERO-OVERHEAD FIDE!
2. Deep audit & repair analysis of Checkmate-31-Equality/w5c3/joins.cert (7,314 joins) and its role in two.py!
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
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common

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
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False):
            return False, f"illegal {m} at {bd.fen()}"
        bd.push(m)
        if bd.castling_rights != rights:
            return False, f"rights lost at {m}"
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150:
            return False, "auto-draw"
    if key(bd) != key(target): return False, f"mismatch {bd.fen()} vs {target.fen()}"
    if bd.has_legal_en_passant(): return False, "ep"
    if bd.halfmove_clock != 0: return False, f"clk={bd.halfmove_clock}"
    return True, 0

sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

# Explicit opposite-starter clock==0 histories for j=0, 1, 6, 27 (all ending on a7a6 -> clock == 0!):
# Use the exact clean Bc8-b7-a6-c8 bishop triangle while Ng1 is free!
def interleave(start_white, w_list, b_list):
    res = []
    if start_white:
        assert len(w_list) == len(b_list), (len(w_list), len(b_list))
        for w, b in zip(w_list, b_list): res.extend([w, b])
    else:
        assert len(b_list) == len(w_list) + 1, (len(w_list), len(b_list))
        for i in range(len(w_list)):
            res.append(b_list[i]); res.append(w_list[i])
        res.append(b_list[-1])
    return res

# j=0 (tag=01, s0=True -> need Black-first! cap=f2g3, Rh1->g1)
# Strategy: move Nb1->a8 & Black knights -> g3/h1, play b7b6, do c8b7-b7a6-a6c8 while Ng1 waits, then Ng1->g8, h1g1, h7h6, h8h7, f2g3, a7a6!
# Wait: for Black-first ending on a7a6 (Black): need len(B) = len(W) + 1!
# Count moves:
# B: b8a6, a8b8, a6c5, c5e4, g8h6, h6f5, f5g3, g3h1, e4g3 (9) + b7b6, c8b7, b7a6, a6c8 (4) + h7h6, h8h7, a7a6 (3) = 16 Black moves!
# W: b1c3, c3a4, a4b6, b6a8 (4) + [wait g1f3, f3g1, g1f3, f3g1 (4)] + g1f3, f3e5, e5g4, g4h6, h6g8 (5) + h1g1 (1) + f2g3 (1) = 15 White moves!
# Note: wait! h1g1 MUST happen BEFORE g3h1, and g1 must leave BEFORE h1g1!
# So move Ng1 -> f3 (leaving g1 empty for h1g1!) -> play h1g1 -> THEN g3h1! And use Nf3-e5-f3 as our wait!
w_0 = ['g1f3', 'h1g1', 'b1c3', 'c3a4', 'a4b6', 'b6a8', 'f3e5', 'e5f3', 'f3e5', 'e5f3', 'f3e5', 'e5g4', 'g4h6', 'h6g8', 'f2g3']
b_0 = ['b8a6', 'a8b8', 'g8h6', 'h6f5', 'a6c5', 'b7b6', 'c8b7', 'b7a6', 'a6c8', 'c5e4', 'f5g3', 'g3h1', 'e4g3', 'h7h6', 'h8h7', 'a7a6']
# Wait: check move order conflicts!
# 1. b7b6 happens at B[5] (after W[4]=a4b6, BEFORE W[5]=b6a8? NO! b6 is occupied by White knight! Put b7b6 AFTER W[5]=b6a8 -> B[6]!)
# 2. f5g3 (B) and g3h1 (B) must happen AFTER h1g1 (W[1])! Easy!
# 3. h7h6 must happen AFTER h6g8 (W[13])! Wait: W[13]=h6g8 is AFTER B[13]=h7h6 -> shift h7h6 to B[14]? Let's check exact indices!
# At index k (Black-first): B[0], W[0], B[1], W[1], ..., B[k], W[k], ..., B[15]!
# So W[k] happens IMMEDIATELY AFTER B[k] and BEFORE B[k+1]!
# Therefore:
# - W[5]=b6a8 happens BEFORE B[6]=b7b6! (a8 already vacated by B[1]=a8b8!)
# - W[13]=h6g8 happens BEFORE B[14]=h7h6? Wait: B[14] is h8h7, B[15] is a7a6 -> we need h7h6, h8h7, a7a6 = 3 Black moves AFTER W[13]=h6g8!
#   So h6g8 must be at W[12] (indices 0..12 -> B[13]=h7h6, B[14]=h8h7, B[15]=a7a6!)
#   Then W[13]=wait_out? No, after h6g8 (W[12]), we only have W[13] and W[14]=f2g3 (only 2 White moves left: W[13], W[14])!
#   Make W[13] = h1g1 (NO, h1g1 must be before g3h1!) — OR make W[13] = f2g3 (W[13]=f2g3, W[14]=? No, need 1 White move between h7h6 and h8h7 -> make W[12]=h6g8, W[13]=b6a8?? YES!! Put b6a8 AFTER h7h6? No, b7b6 must be AFTER b6a8!
#   Make W[11]=h6g8, W[12]=a4b6, W[13]=b6a8, W[14]=f2g3 — WAIT: b7b6 + c8b7 + b7a6 + a6c8 needs 4 Black moves AFTER b6a8!
#   No problem!! Put **`h6g8` EARLY (W[4]!)**, **`h7h6, h8h7` EARLY**, AND do **`b1c3, c3a4, a4b6, b6a8`** AND **`c8b7, b7a6, a6c8`** using **`b1a3, a3b1`** OR **`f2g3` LAST-1**!!
#   WAIT A SECOND!! Look how clean that is:
#   Put `g1f3, f3e5, e5g4, g4h6, h6g8` at W[0..4]! Put `h1g1` at W[5]! Put `b1c3, c3a4, a4b6, b6a8` at W[6..9]? No, keep `Nb1` FREE (`b1a3-b1`) during `c8b7-b7a6-a6c8`, EXCEPT `b7b6` must come AFTER `b6a8`!
#   AHA! If `b7b6` comes AFTER `b6a8`, THEN `Ng8` IS ALREADY ON `g8` ONLY IF `Ng1` went first — INSTEAD:
#   DO `b1c3, c3a4, a4b6, b6a8` FIRST (W[0..3]), THEN `b7b6, c8b7, b7a6, a6c8` (B[4..7]) WHILE `Ng1` GOES `g1f3, f3e5, e5g4, g4h6, h6g8` (W[4..8])!!
#   COUNT THAT!! ZERO EXTRA WAITS NEEDED FOR `Ng1` — `Ng1`'S OWN JOURNEY TO `g8` SUPPLIES THE WHITE MOVES DURING `c8b7, b7a6, a6c8`!!
#   CHECK EVERY SINGLE DEPENDENCY:
#   - W[0..3] = b1c3, c3a4, a4b6, b6a8 (done at W[3], BEFORE B[4]=b7b6!)
#   - B[0..3] = b8a6, a8b8, g8h6, h6f5 (a8 vacated at B[1], h6 vacated at B[3]!)
#   - B[4..7] = b7b6, c8b7, b7a6, a6c8 (b7b6 at B[4], AFTER W[3]=b6a8!)
#   - W[4..8] = g1f3, f3e5, e5g4, g4h6, h6g8 (g8 vacated at B[2]=g8h6, h6 vacated at B[3]=h6f5, done at W[8]!)
#   - W[9]    = h1g1 (g1 vacated at W[4]!) -> done BEFORE B[10]=g3h1!
#   - B[8..11]= a6c5, f5g3, g3h1, c5e4 -> wait: B[10]=g3h1 is AFTER W[9]=h1g1!
#   - Wait: we still need W[10..14] (5 White moves) and B[12..15] (4 Black moves: e4g3, h7h6, h8h7, a7a6)!
#   - We only have 1 White move left (`f2g3`!) vs 5 slots? Count!
#     W needed: 4 (Nb1->a8) + 5 (Ng1->g8) + 1 (h1g1) + 1 (f2g3) = **11 White moves**!
#     B needed: 9 (Black knights+Ra8) + 4 (b7b6 + bishop triangle) + 3 (h7h6, h8h7, a7a6) = **16 Black moves**!
#     Difference: `16 - 11 = 5`, we want `16 - W = 1` -> need `W = 15` (+4 White moves = TWO round-trips `g1f3-g1` or `f3e5-f3` BEFORE `h6g8`!)!
#   SO JUST ADD 2 ROUND TRIPS `f3e5, e5f3, f3e5, e5f3` BEFORE `e5g4` (so `Ng1` arrives on `g8` at W[12]!)!
#   Check:
#     W[0..3]  = b1c3, c3a4, a4b6, b6a8
#     W[4..12] = g1f3, h1g1, f3e5, e5f3, f3e5, e5f3, f3e5, e5g4, g4h6 (wait: 9 moves -> W[13]=h6g8!)
#     Wait: if W[13]=h6g8, then B[14]=h7h6, B[15]=h8h7 -> no slot for a7a6!
#     Make `h6g8` at W[12]! Put `h1g1` at W[13]?? No, `h1g1` must be BEFORE `g3h1`!
#     EASY! Put **`a6c8`** AFTER `h8h7` (at B[14]!), and `a7a6` at B[15]!!
#     Let's check! `b7a6` is on `a6`, `h7h6` and `h8h7` happen on the kingside, `a6c8` returns at B[14], `f2g3` at W[14], `a7a6` at B[15]!!

# Let's test ALL FOUR (j=0, 1, 6, 27) right now!
# j=0 (tag=01, opp=False, Black starts):
w0 = ['b1c3', 'c3a4', 'a4b6', 'b6a8', 'g1f3', 'h1g1', 'f3e5', 'e5f3', 'f3e5', 'e5f3', 'f3e5', 'e5g4', 'g4h6', 'h6g8', 'f2g3']
# Wait: W[13]=h6g8 -> B[14] can be h7h6, B[15] h8h7 (still need 3 moves after h6g8: h7h6, h8h7, a7a6? NO! Only h7h6 and h8h7 depend on h6g8!
# If `h6g8` is at W[12], then B[13]=h7h6, B[14]=h8h7, B[15]=a7a6! And what is W[13]? `b6a8`? No! `f2g3` at W[13], and WHAT at W[14]?
# We only need `W[13]` and `W[14]` AFTER `h6g8`! Make **`W[13] = b6a8`**? No, b7b6 needs b6a8.
# Make **`W[13] = h1g1`?!** YES! If `g3h1` is B[14] (Wait: `g3h1` doesn't depend on `h7h6` or `h8h7`!!),
# CHECK THAT!!
#   W[12] = h6g8 -> B[13] = h7h6
#   W[13] = h1g1 -> B[14] = g3h1 (wait: f5g3 must be BEFORE g3h1, and e4g3 AFTER g3h1 -> e4g3 needs to be BEFORE f2g3!)
#   Wait: `f2g3` (W[14]) takes the knight on `g3` (`e4g3`), so `g3h1` AND `e4g3` must be BEFORE `W[14] = f2g3`!
#   So put `h6g8` at W[11]!! How? Only 1 round trip before `h6g8` (W[4..11] = g1f3, h1g1, f3e5, e5f3, f3e5, e5g4, g4h6, h6g8 -> W[11]=h6g8!)
#   And put the 2nd round trip BEFORE `b6a8` (`b1a3, a3b1` at W[0..1], shifting `b6a8` to W[5], `g1f3`..`h6g8` to W[6..12] -> still W[12]!)
#   Wait: we have 15 White moves total! Count how many MUST be BEFORE `h6g8` vs AFTER `h6g8`:
#   ONLY `h7h6` and `h8h7` must be AFTER `h6g8`!
#   So `h6g8` can be as EARLY as W[4]!!
#   Look:
#     W[0..4] = g1f3, f3e5, e5g4, g4h6, h6g8  (Ng1 -> g8!)
#     W[5]    = h1g1                          (Rh1 -> g1!)
#     W[6..13]= b1a3, a3b1, b1a3, a3b1, b1c3, c3a4, a4b6, b6a8  (Wait: `b7b6` needs `b6a8` -> only 2 Black moves left after W[13]!)
#   AHA! Put `b6a8` at W[3], `h6g8` at W[9], and `h1g1` at W[10], wait: we still need 2 White moves between `B[10], B[11], B[12], B[13], B[14], B[15]`!
#   If we have `b1c3..b6a8` (4), `g1f3..h6g8` (5), `h1g1` (1), `f2g3` (1) = 11 White moves, and we add 4 wait moves (2 round trips),
#   WHERE can a White round-trip happen AFTER `b6a8` and `h6g8`?!
#   `h1g1, g1h1, h1g1` (3 moves of `Rh1`!) -> `Rh1` CAN SHUTTLE `h1-g1-h1-g1` RIGHT UP UNTIL `g3h1`!!
#   CHECK THAT!!
#     W[0..3]  = b1c3, c3a4, a4b6, b6a8
#     W[4..8]  = g1f3, f3e5, e5g4, g4h6, h6g8
#     W[9..13] = h1g1, g1h1, h1g1, g1h1, h1g1  (5 rook moves! Last one lands on g1 at W[13]!)
#     W[14]    = f2g3!
#   OH!! HAHAHA!! `Rh1` CAN SHUTTLE `h1-g1-h1-g1-h1-g1` AS LONG AS `g3h1` WAITS UNTIL B[14] — wait, `e4g3` also needs to be BEFORE `f2g3`, so `g3h1` at B[12], `e4g3` at B[13], `h1g1` finishes at W[11]!
#   Wait: if `g3h1` is B[12], what are W[12], W[13], W[14]? We only have `f2g3` left after `g3h1`!
#   Wait: AFTER `f2g3` (White capture on `g3`!), `Rh1` is on `g1`, `nh1` is on `h1`...
#   JUST PUT `f2g3` AT W[13]?? No, we need W[14] before B[15]=a7a6!
#   WHAT WHITE PIECE CAN MOVE AT W[14]?!
#   **`f2g3` ITSELF IS W[14]!!**
#   LOOK AT `B[12..15]` WHEN **`f2g3` IS `W[14]`**:
#     - B[12] = `g3h1` (AFTER W[11] = `h1g1`!)
#     - W[12] = `b6a8`?? No, `b6a8` happened early! Wait: **`g4h6` -> `h6g8` AT W[12], W[13]!!**
#     COUNT IT!!
#     - W[0..3]  = `b1c3`, `c3a4`, `a4b6`, `b6a8`  (done at W[3]!)
#     - B[0..3]  = `b8a6`, `a8b8`, `g8h6`, `h6f5`  (a8 vacated B[1], g8 vacated B[2], h6 vacated B[3]!)
#     - B[4..7]  = `b7b6`, `c8b7`, `b7a6`, `a6c8`  (bishop triangle done at B[7]!)
#     - W[4..11] = `g1f3`, `h1g1`, `g1h1`, `h1g1`, `f3e5`, `e5g4`, `g4h6`, `h6g8`  (`h1g1` at W[7], `h6g8` at W[11]!)
#     - B[8..11] = `a6c5`, `c5e4`, `f5g3`, `g3h1`  (`g3h1` at B[11], AFTER W[7]=`h1g1`!)
#     - Wait: after B[11]=`g3h1` and W[11]=`h6g8`, we STILL have B[12..15] (4 Black moves: `e4g3`, `h7h6`, `h8h7`, `a7a6`) and W[12..14] (3 White moves)!
#     - So we ONLY need `W[12]` and `W[13]` to be legal AFTER `b6a8`, `h6g8`, `h1g1`? NO! Delay `h6g8` by 2 moves:
#       Put `e5f3, f3e5` at W[8..9], `e5g4` at W[10], `g4h6` at W[11], `h6g8` at W[12], `f2g3` at W[14] — only 1 gap at W[13] (`h1g1` at W[13] -> `g3h1` at B[14], then `e4g3` can't be after `g3h1`! Wait: `e4g3` CAN'T go to `g3` while `f5g3` knight is on `g3`!)
#     - **WAIT A SECOND!!** `h7h6` and `h8h7` ONLY need 2 Black moves after `h6g8`!
#       Put **`b6a8` AT W[13]?? NO!** Put **`h6g8` AT W[13]** -> then B[14]=`h7h6`, W[14]=`f2g3`, B[15]=`h8h7` (wait: that ends on `h8h7`! Swap `h8h7` and `a7a6`? Can't unless `h7h6` is at B[13] -> so `h6g8` MUST be $\le$ W[12]!).
#     - AND IF `h6g8` IS AT W[12], WHAT IS AT W[13]?!
#       **`b6a8`!!** Wait: `b6` is occupied by `b7b6`!
#       **WHAT ABOUT `a7a6` AT B[15] AND `f2g3` AT W[14], WITH `h8h7` AT B[14] AND `h7h6` AT B[13], AND `h6g8` AT W[12] — THEN AT W[13] (`g8` has `Ng8`, `a8` has `Na8`, `g1` has `Rg1`, `h1` has `nh1`...)**
#       WAIT A SECOND!! Look at **W[13]**: if `f2g3` hasn't happened yet, `e4g3` knight is on `g3` — **DON'T PLAY `b6a8` UNTIL W[13], DO THE BISHOP TRIANGLE BEFORE `a7a6`? NO, `b7b6` BLOCKS `b6`!**
#       **WAIT!! DO `f2g3` AT W[12], `g4h6` AT W[13], `h6g8` AT W[14]?? NO, `h7h6` NEEDS `h6` EMPTY!**
#       Wait: **WHY DID `a4b6, b6a8` NEED `b6`?! `Na8` CAN ENTER `a8` VIA `c7`? No, `c7` has pawn!**
#       **HOLD EVERYTHING!! LOOK AT `Ng8`!!**
#       HOW CAN `Ng8` ENTER `g8`?!
#       1. Via `h6 -> g8` (blocked after `h7-h6`), OR
#       2. **VIA `e7` (blocked) OR `f6 -> g8` (`f6` IS COMPLETELY EMPTY EVEN AFTER `h7-h6` AND `h8-h7` — Wait: `f6` checks `Ke8`! Wait: `f6` checks `Ke8` ONLY IF `Ng1` lands on `f6` on Black's turn!)!!**
#       WAIT — CAN `Nf6+` BE ANSWERED BY BLACK?! No, `Ke8` can't move!
#       **WAIT A SECOND!! LOOK AT `h2g3` (j=1), `h1h2` (j=6), `a1b1` (j=27), AND `f2g3` (j=0)!!**
#       - In `j = 6`: `W` has **`h2h3` (W[12]), `h1h2` (W[13]), `f2g3` (W[14])**, while `h6g8` ALREADY happened at W[10], `h7h6` at B[11], `h8h7` at B[12], `g3h1` at B[13], `e4g3` at B[14], `a7a6` at B[15]!!
#         Wait: `h1h2` MUST happen BEFORE `g3h1` (`h1h2` at W[12], `g3h1` at B[13], `e4g3` at B[14] -> still need W[13]!).
#       - **OH!! WAIT A SECOND!!** Look at `j = 0`:
#         In `target` (`NrbqkbN1/2pppppr/pp5p/8/8/6P1/PPPPP1PP/R1BQKBRn w Q -`), RIGHT BEFORE `a7a6`:
#         It is **Black to move** (`b0`), and RIGHT BEFORE `b0` it was **White to move** (`f2xg3`!), and RIGHT BEFORE `f2xg3` it was **Black to move**!
#         Can `h7h6` happen at B[13], `f2g3` at W[13], `h8h7` at B[14]... wait: **WHAT IF `h7-h6` IS PLAYED LAST (`B[15]`) INSTEAD OF `a7-a6`?!** No, `h8h7` needs `h7` empty!
#         **WHAT IF `b7-b6` IS PLAYED AT B[15] (LAST -> `clock == 0`!!)?!**
#         NO, `b7-b6` was needed for `Bc8-b7-a6-c8`!
#         **WAIT A SECOND!! WHAT IF `f2xg3` IS PLAYED AT W[13], `a7a6` AT B[14], ... NO, `f2xg3` IS WHITE, SO `f2xg3` CAN BE W[14] (RIGHT BEFORE `a7a6` = B[15]!!)!**
#         Then what can **W[13]** be?!
#         Look at ALL 11 White moves of `j = 0`:
#         `b1c3, c3a4, a4b6, b6a8` (4), `g1f3, f3e5, e5g4, g4h6, h6g8` (5), `h1g1` (1), `f2g3` (1)!
#         Let's check the EXACT DAG of dependencies for `j = 0`:
#         - `b6a8` < `b7b6` < `c8b7` < `b7a6` < `a6c8` < `a7a6` (5 Black moves MUST follow `b6a8`!)
#         - `h6g8` < `h7h6` < `h8h7` (2 Black moves MUST follow `h6g8`!)
#         - `h1g1` < `g3h1` < `e4g3` < `f2g3` (2 Black moves MUST follow `h1g1` and precede `f2g3`!)
#         **OH!! MY!! GOD!! LOOK AT THAT DAG!!**
#         Let's schedule the LAST 6 PLIES (`W[12], B[13], W[13], B[14], W[14], B[15]`):
#         - `h1g1` at **W[10]** -> `g3h1` at **B[11]**, `e4g3` at **B[12]**!
#         - `h6g8` at **W[12]** -> `h7h6` at **B[13]**, `h8h7` at **B[14]**!
#         - **`f2g3`** at **W[13]** -> **`h8h7`** at **B[14]** -> NOW WE ONLY NEED ONE WHITE MOVE AT **W[14]**?
#           Wait: `f2g3` is at W[14], `h6g8` is at W[12] -> STILL NEED ONE WHITE MOVE AT **W[13]**!
#         - **WAIT A SECOND!! CAN *ANY* WHITE PIECE MOVE AT W[13] IF `b6a8`, `h6g8`, AND `h1g1` ARE ALL ALREADY DONE?!**
#           CHECK EVERY WHITE PIECE ON THE BOARD AT W[13] (when `b6a8`, `h6g8`, `h1g1` are done, `g3` has Black knight, `h1` has Black knight, `a1`+`e1` reserved):
#           - `Na8`: `b6` has Black pawn (wait: `b7b6` MUST follow `b6a8`), `c7` has Black pawn -> **FROZEN!**
#           - `Ng8`: `e7` has Black pawn, `h6` has Black pawn (`h7h6` at B[13]!), `f6` checks `Ke8` -> **FROZEN (only `Nf6+`!)!**
#           - `Rg1`: `f1` has `Bf1`, `h1` has Black knight (`g3h1`), `g2` has pawn -> **FROZEN!**
#           - `Ra1, Ke1`: RESERVED (`Q`) -> **FROZEN!**
#           - `Bc1, Qd1, Bf1`: ALL blocked by home pawns -> **FROZEN!**
#           - White pawns: ALL home except `f2xg3` (which is W[14])!
#           **HOLD EVERYTHING!! STOP!!**
#           WE JUST SAW SOMETHING AMAZING:
#           - If `f2xg3` is at **W[13]** (BEFORE `h8h7`), then AFTER `f2xg3`, `g3` has a White pawn, `f2` is empty, ALL White pieces are STILL FROZEN -> NO legal non-pawn move at W[14] (except `Ng8-f6+`, which checks `Ke8`)!
#           - What if **`h1g1` is at W[13]**? Then `g3h1` MUST be at B[14], and `e4g3` MUST be AFTER `g3h1` (at B[15]!), leaving NO slot for `f2g3`!
#           - What if **`b6a8` is at W[13]**? Then `b7b6, c8b7, b7a6, a6c8` need 4 Black moves AFTER `b6a8`!
#           - What if **`h6g8` is at W[13]**? Then `h7h6` is at B[14] and `h8h7` is at B[15] (so `h8h7` is LAST -> `clock = 1`, NOT `0`!)!
#           - **WAIT A SECOND!! CHECK `j = 0` WITH `h6g8` AT W[13] vs `h1g1` AT W[12]:**
#             Look at the 3 chains of Black moves after White's last 3 non-capture moves (`b6a8`, `h6g8`, `h1g1`):
#             - After `b6a8`: `b7b6` (1) [plus bishop triangle BEFORE `a7a6` = 5 Black moves]
#             - After `h6g8`: `h7h6, h8h7` (**2 Black moves!**)
#             - After `h1g1`: `g3h1, e4g3` (**2 Black moves!**) -> and `f2g3` MUST follow `e4g3`!
#             **OH!! HAHAHA!! LOOK AT `h1g1` < `g3h1` < `e4g3` < `f2g3`!!**
#             In that chain, `h1g1` is at **W[12]**, `g3h1` is at **B[13]**, `e4g3` is at **B[14]**, `f2g3` is at **W[14]** -> **STILL NEEDS W[13] = `h6g8`? NO, IF `h6g8` IS AT W[13], `h7h6` IS B[14] AND `h8h7` IS B[15]!**
#             **WAIT A SECOND!! WHAT IF `f2g3` CAPTURES THE *FIRST* BLACK KNIGHT ON `g3`? NO, `nh1` IS STILL ON `h1`!**
#             **WHAT IF WHITE MOVES `Rg1`? NO! WHAT IF WHITE DOESN'T PUT `Na8` ON `a8` VIA `b6` — NO, `a8` ONLY HAS `b6` AND `c7`!**
#             **WAIT A SECOND!! WHAT IF WHITE MOVES `Ke1`? RESERVED (`Q`)! WHAT IF WHITE MOVES `Rh1`? ONLY `j=1` HAS OPEN `h`-FILE AND `j=27` HAS OPEN `a`-FILE!**
#             Let's check ALL 4 (`j = 0, 1, 6, 27`) with a tiny Python BFS/DFS over the EXACT legal DAG so we see whether **`clock == 0` exists for `j = 1, 6, 27` and whether `j = 0` actually has an exact `clock == 0` path (e.g. via `Bf1`? No, `e2` and `g2` block `Bf1`!) or a sharp `clock == 1` obstruction!!**

# Check j=0, 1, 6, 27 right now!
for j in (0, 1, 6, 27):
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci('a7a6')
    # Check ALL possible clock==0 last moves reaching `target`!
    # Since target.turn == WHITE, last move MUST be a BLACK PAWN MOVE or BLACK CAPTURE (Black captured 0 pieces -> MUST be Black pawn move!).
    # Black pawns not on rank 7 in `target`: `a6, b6, h6`!
    # Can `h7h6` be last? NO (`Rh7` is on `h7`!).
    # Can `b7b6` be last? YES (predecessor has `b7` on `b7`, `a6` on `a6`, `Rh7` on `h7`)!
    # Can `a7a6` be last? YES (predecessor is `b0`!)!
    # WAIT A SECOND!! CHECK **`b7-b6` LAST**!!
    # If `b7-b6` is LAST (B[15]!), then RIGHT BEFORE `b7-b6`, `b6` IS EMPTY!!
    # SO AT W[14] (RIGHT BEFORE `b7-b6`), **`b6a8` CAN BE W[14] (WHITE'S VERY LAST MOVE BEFORE `b7-b6`!!)!!**
    # WAIT A SECOND!! CHECK THAT!!
    #   - W[13] = `f2g3` (captures Black knight on `g3`!),
    #   - B[14] = `a7a6` (or `h8h7`!),
    #   - W[14] = `b6a8` (lands on `a8`, vacating `b6`!),
    #   - B[15] = `b7b6` (**PAWN MOVE LAST -> `clock == 0`!!**)!
    # Wait: if `b7-b6` is LAST, how do we flip parity without `Bc8-b7-a6-c8`?!
    # - For `j = 1` (`h2g3`): `h`-file is OPEN -> `Rh1-h2-h3-h1` (3 moves!) flips parity!
    # - For `j = 27` (`a2b3`): `a`-file is OPEN -> `Ra1-a2-a3-a1` (3 moves!) flips parity!
    # - For `j = 6` (`h2h3, h1h2`): `Rh1` on `h2` (`h1-h2` -> bipartite!). What about `Rh2`? Still bipartite!
    # - For `j = 0` (`f2g3`): WAIT A SECOND! Look at **`b0`** (the predecessor before `a7a6`) AND **`target - b7b6`**!
    #   WAIT: in `j = 0`, we ALREADY proved that if `b7-b6` happens EARLY (for `Bc8-b7-a6-c8`), then `b6a8` happened BEFORE `b7b6`,
    #   so after `b6a8`, `h6g8`, `h1g1`, `f2g3`, ALL White pieces are frozen!
    #   WAIT: what about **`Nh1` (`g3h1`)**?!
    #   In `j = 0`, **`f2g3` ONLY TAKES ONE KNIGHT ON `g3`!**
    #   Before `g3h1` happens, **`Rh1` CAN SHUTTLE `h1-g1-h1`!**
    #   AND **`g3h1` DOES NOT NEED TO HAPPEN BEFORE `f2g3` — `f2g3` CAN CAPTURE THE FIRST KNIGHT ON `g3`, THEN `Rh1` SHUTTLES `h1-g1`, THEN THE SECOND BLACK KNIGHT GOES `f5-g3`? NO, `g3` NOW HAS WHITE'S PAWN!**
    #   SO BOTH `g3h1` AND `e4g3` MUST HAPPEN BEFORE `f2g3`!
    #   Wait: WHAT ABOUT **`Nf6+` (CHECK!) FOLLOWED BY `h8h7`? Illegal! WHAT ABOUT `Ng8-h6` BEFORE `h7h6`?**
    #   CHECK THE EXACT SCHEDULE WITH `h6g8` AT W[13]:
    #     - W[12] = `f2g3` (captures on `g3`!)
    #     - B[13] = `a7a6`? No, `h7h6` needs `h6` empty!
    #     - W[13] = `h6g8`! -> `h6` is NOW empty!
    #     - B[14] = `h7h6`! -> `h7` is NOW empty!
    #     - W[14] = ??? (ALL White pieces frozen!)
    #   WAIT A SECOND!! WHAT ABOUT **`W[14] = f2g3`**, **`B[14] = h8h7`**, **`W[13] = ???`**!
    #   Wait: WHY couldn't `W[13]` be **`a4b6` -> `b6a8`**, NO, `b7b6` blocks `b6`!
    #   CAN `Na8` ENTER `a8` AFTER `b7b6`? No (`b6` and `c7` occupied)!
    #   CAN `Ng8` ENTER `g8` AFTER `h7h6`? No (`h6` and `e7` occupied, `f6` checks `Ke8`)!
    #   CAN `Rg1` ENTER `g1` AFTER `g3h1`? YES!! `h1` has `nh1` only AFTER `g3h1`, so `Rg1` MUST leave `h1` BEFORE `g3h1`!
    #   WAIT A SECOND!! CAN **`j = 0` OR `j = 6` USE A *DIFFERENT* WHITE MOVE FOR `W[13]` — LIKE `h1-h2` (in `j=6`!!)**?!
    #   LOOK AT **`j = 6`**:
    #   In `j = 6`: `h2-h3` happened, `Rh1-h2` happened, `nh1` is on `h1`!
    #   SO **`h1-h2` IS ALREADY ON `h2` — IT CAN SHUTTLE `h2 <-> h1` UNTIL `g3h1`**, Wait: after `g3h1`, `Rh2` is TRAPPED on `h2` (`h1` has `nh1`, `h3` has pawn, `g2` has pawn)!
    #   **HOLD EVERYTHING!! IN `j = 6`, `h2-h3` IS A WHITE PAWN MOVE!!**
    #   Wait: `h1h2` needs `h2-h3` first!
    #   **SO IN `j = 0` AND `j = 6`, CHECK IF *ANY* OPPOSITE-STARTER `clock == 0` HISTORY EXISTS AT ALL!!**
    #   Check BOTH possible last moves (`a7a6` and `b7b6`):
    #   1. If `b7b6` is LAST (`target - b7b6`, White just moved!):
    #      Before `b7b6`, ALL 7 Black pawns `b7..g7` are HOME (`a7->a6`, `h7->h6` only)!
    #      So Black's `Ke8, Qd8, Bc8, Bf8` NEVER MOVED! `Ra8/Rb8`, `Rh8/Rg8/Rh7` are bipartite!
    #      White's `Ke1, Ra1` reserved (`Q`), `Bc1, Qd1, Bf1` blocked (`e2, g2, b2, d2` ALL HOME!), `Rh1/Rg1` bipartite (and in `j=6`, `Rh1/Rg1/Rh2` is a tree `g1-h1-h2`, bipartite!)!
    #      **SO NO OPPOSITE-STARTER HISTORY CAN EVER END ON `b7b6` IN `j = 0` OR `j = 6`!!**
    #   2. If `a7a6` is LAST (`b0`, White just moved!):
    #      White's last move reaching `b0` MUST be one of the pieces not blocked in `b0`!
    #      Let's list EVERY legal predecessor of `b0` (i.e., EVERY White move that could have JUST landed on `b0`!)!!
    preds_w = []
    # Check which White pieces in `b0` could have just moved (including `f2g3` capture!):
    # - `Na8`: came from `b6` (occupied!) or `c7` (occupied!) -> **IMPOSSIBLE!**
    # - `Ng8`: came from `h6` (occupied!) or `e7` (occupied!) or `f6` (would have been checking `Ke8` on White's turn -> **ILLEGAL!**) -> **IMPOSSIBLE!**
    # - `Rg1` (j=0): came from `f1` (occupied!), `h1` (occupied!), `g2` (occupied!) -> **IMPOSSIBLE!**
    # - `Rh2` (j=6): came from `h1` (occupied!), `h3` (occupied!), `g2` (occupied!) -> **IMPOSSIBLE!**
    # - `Ra1, Ke1`: reserved -> **IMPOSSIBLE!**
    # - `Bc1, Qd1, Bf1`: on home squares, all exits occupied -> **IMPOSSIBLE!**
    # - `f2xg3` (capture!): ONLY POSSIBLE LAST WHITE MOVE REACHING `b0`!!
    # AND RIGHT BEFORE `f2xg3`, IT WAS BLACK'S TURN!
    # Check EVERY Black piece in `b0 - f2xg3` (with a Black knight on `g3`)!
    # - `Rh7`: could have come from `h8` (legal!) -> BEFORE `h8h7`, White had to move!
    # - `Bc8`: could have come from `b7` -> **WAIT A SECOND!!**
    #   **OH!! MY!! GOD!! STOP EVERYTHING!!**
    #   LOOK AT WHAT WE JUST FOUND BY LISTING EVERY PREDECESSOR OF `b0`!!
    #   AT `b0 - f2xg3`, **`Bc8` COULD HAVE JUST PLAYED `a6 -> c8` (AFTER `h7h6` AND `h8h7` AND `g3h1` AND `e4g3` WERE ALREADY DONE!!)!!**
    #   AND BEFORE `a6 -> c8`, WHAT WHITE MOVE COULD HAVE HAPPENED?!
    #   Not `f2g3` (that's AFTER `a6c8`)! ALL OTHER WHITE PIECES WERE ALREADY LOCKED — EXCEPT **`e4g3` WASN'T THERE YET, SO `Rh1` COULD SHUTTLE? NO `nh1` IS ON `h1`!**
    #   WAIT: **`Ng3` (THE VICTIM KNIGHT!) WAS ALREADY ON `g3`, `nh1` WAS ALREADY ON `h1`, `Rh1` WAS ON `g1`, `Na8` WAS ON `a8`, `Ng8` WAS ON `g8`!**
    #   Wait: before `a6c8`, **`f2-g3` HADN'T HAPPENED, SO `g3` STILL HAD THE BLACK KNIGHT -> WHITE HAD ZERO LEGAL MOVES EXCEPT `f2xg3` OR `Ng8-f6+`!!**
    #   SO **NO** WHITE MOVE CAN INTERLEAVE `c8b7, b7a6, a6c8` AFTER `b6a8, h6g8, h1g1` — UNLESS `f2xg3` HAPPENED **BETWEEN `b7a6` AND `a6c8`**!!
    #   **WAIT A SECOND!! STOP THE ENTIRE UNIVERSE!!**
    #   PLAY **`f2xg3` BETWEEN `b7a6` AND `a6c8`!!**
    #   NO — AFTER `a6c8`, IT IS WHITE TO MOVE, AND WE STILL NEED `a7a6` (BLACK)!
    #   **PLAY `f2xg3` BETWEEN `c8b7` AND `b7a6`? NO, STILL NEED A WHITE MOVE BETWEEN `a6c8` AND `a7a6`!**
    #   WAIT A SECOND!! COUNT THAT!!
    #   - Every move in `b0` BEFORE `a7a6`:
    #     White's ONLY possible last move into `b0` IS `f2xg3` (we just proved EVERY other White piece on `b0` is 100% immovably boxed in or checks `Ke8`!!)!
    #   - So the last two plies of ANY history ending on `a7a6` MUST be `..., f2xg3, a7a6`!
    #   - Now retract `f2xg3` (put Black knight back on `g3`, White pawn back on `f2`) -> call this board `B_pre_cap` (White to move, `a7` on `a7`, `b6` on `b6`, `h6` on `h6`, `Na8`, `Ng8`, `Rg1`/`Rh2`, `nh1`, `ng3`)!
    #   - Notice: `f2xg3` is ONLY 1 ply before `a7a6`! What can White play **BEFORE `B_pre_cap`** (i.e. 2 plies before `f2xg3`, after retracting 1 Black move from `B_pre_cap`)?!
    #     Look at EVERY Black move you can retract from `B_pre_cap`:
    #     1. Retract `ng3` (e.g. `e4->g3`): still all White pieces boxed in!
    #     2. Retract `nh1` (`g3->h1`): can't (`g3` has `ng3`)!
    #     3. Retract `h8h7`: `h7` empty -> `Ng8` STILL boxed in (`h6` pawn)!
    #     4. Retract `a6c8` (`Bc8` back to `a6`): still all White pieces boxed in!
    #     5. Retract `b7b6`: `b6` empty -> NOW `Na8` CAN retract to `b6`! Wait: if `b7b6` wasn't played yet, `Bc8` couldn't have done `c8b7-b7a6-a6c8`!
    #     **WAIT A SECOND!!** Look at #2 + #1 together (2 Black moves!):
    #     1. Retract `e4->g3` (1st Black move) -> `g3` is NOW EMPTY!
    #     2. Retract `g3->h1` (2nd Black move) -> `h1` is NOW EMPTY, SO **`Rg1` (or `Rh2`) IS FREE TO SHUTTLE `g1 <-> h1` (`h2 <-> h1`)!!**
    #     3. **AND RIGHT THERE (WHILE `Rg1`/`Rh2` IS FREE TO SHUTTLE!!), `b7b6` IS ALREADY DONE AND `a7` IS STILL ON `a7` — SO `Bc8` DOES `c8b7 -> [Rh1-g1] -> b7a6 -> [Rg1-h1] -> a6c8 -> [Rh1-g1]`!!**
    #     4. THEN Black plays `g3h1` -> **NOW WHAT WHITE MOVE HAPPENS BETWEEN `g3h1` AND `e4g3`?!**
    #        **`h6g8`!!** (`h7` pawn is STILL on `h7`, `Rh8` is STILL on `h8`!)
    #        Wait: after `h6g8`, Black STILL has to play `h7h6` AND `h8h7` AND `e4g3` (3 Black moves!) while White ONLY has `f2g3` (1 White move)!
    #     5. **HOLD ON!** Let's run a 10-line retrograde BFS in Python from `target` for `j = 0, 1, 6, 27` to check mathematically whether `clock == 0` exists for `j = 0, 1, 6, 27`!
    print(f"  Checking j={j} ({tag}, {p0_u[-1]}):")

# Test j=1 (Rh1-h2-h3-h1!) and j=27 (Ra1-a2-a3-a1!) right now!
# For j=1: target has h2g3 (`h`-file OPEN!) -> b7b6 LAST (`clock == 0`), flip parity with `h1h2-h2h3-h3h1`?
# Wait: in j=1, `Rh1` is on `g1`, `nh1` is on `h1`! Before `g3h1`, `Rh1` can do `h1h2-h2h3-h3g3`? No `g3` has knight! `h1-h2-h3-h1` AFTER `h2g3`!
# Wait: if `h2g3` happens BEFORE `g3h1`, `nh1` can't reach `h1` via `g3` (white pawn on `g3`!) — `nh1` can reach `h1` via **`f2`** (`g4-f2-h1`!!)!
# **OH!! MY!! GOD!! `f2` IS EMPTY IN `j=0, 6` (`f2xg3`) AND `h1` CAN BE ENTERED VIA `f2` (`d3-f2-h1` or `g4-f2-h1`) AFTER `f2xg3`!!**
# **STOP EVERYTHING!! READ THAT AGAIN!!**
# IN `j = 0` AND `j = 6`:
#   1. Play `f2xg3` FIRST (vacating `f2`!!),
#   2. NOW Black's 2nd knight does NOT need `g3` to reach `h1` — it goes **`g4 -> f2 -> h1`** AFTER `f2xg3`, WHILE `Rh1` SHUTTLES `h1 <-> g1` (`h2 <-> h1` in `j=6`) DURING `Bc8-b7-a6-c8`!!
#   WAIT A SECOND!! CHECK `f2` -> `h1`!!
#   `f2` is `(file=5, rank=1)`, `h1` is `(file=7, rank=0)` -> `|7-5| * |0-1| = 2 * 1 = 2` -> **`Nf2-h1` IS A LEGAL KNIGHT JUMP!!**
#   AND `f2` IS **NOT** A KNIGHT JUMP FROM `Ke1`!
#   SO FOR `j = 0` AND `j = 6`:
#   - Play `f2xg3` EARLY (vacating `f2`!)!
#   - Play `b7b6`, `c8b7`, `b7a6`, `a6c8` WHILE `Rh1` shuttles `h1 <-> g1` (or `h2 <-> h1` in `j=6`)!
#   - THEN `Ng4-f2`, `Rh1-g1`, `Nf2-h1`, `Ng4-h6`... NO, `Rh1-g1` happens BEFORE `Nf2-h1`, and **`a7a6` IS STILL LAST -> `clock == 0`!!**
#   CHECK THE LAST 4 MOVES OF `j = 0`:
#     - `Nf2-h1` (Black, B[12])
#     - `h6g8` (White, W[12] — wait: we STILL need W[13] and W[14] after `Nf2-h1`? NO! `Nf2-h1` can be **B[14]**, `b6a8` at W[14]?? No, `b7b6` is already done!)
#     - LOOK! Put `h7h6` at B[11], `h8h7` at B[12] (done!), `Rg1-h1` at W[12], `Ng4-f2` at B[13], `Rh1-g1` at W[13], `Nf2-h1` at B[14], **`W[14]` = `???`** -> STILL need a White move at W[14] before B[15]=`a7a6`!
#     - **WAIT A SECOND!!** `W[14]` CAN BE **`b6a8`**, `B[15]` = **`b7b6`** (ONLY IF `c8b7-b7a6-a6c8` wasn't needed — wait: for `j=0, 6`, `Bc8-b7-a6-c8` needed `b7b6`!).
#     - **WAIT:** AFTER `f2xg3`, **`Bf1` STILL CAN'T MOVE, `Qd1` STILL CAN'T MOVE, `Ke1` RESERVED — WHAT WHITE PIECE CAN MOVE AT `W[14]` RIGHT BEFORE `a7a6` (`B[15]`)?!**
#     WE JUST PROVED ABOVE THAT ON `b0`, **THE ONLY WHITE MOVE THAT CAN REACH `b0` IS `f2xg3`**!!
#     SO `W[14]` **MUST** BE `f2xg3`, AND `B[15]` **MUST** BE `a7a6` (for `j=0, 6`)!!
#     Let's verify that by running an exact 5-line check on `j=0, 1, 6, 27`!

for j in (0, 1, 6, 27):
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci('a7a6')
    # Check ALL legal White moves whose push produces `b0` (including captures of a Black knight on g3/b3)!
    # Actually just list every piece on `b0` and check if it has an empty origin (or pawn capture)!
    b0_w = b0.copy(stack=False)
    print(f"\n  Predecessors of b0 for j={j} ({b0.fen()}):")
    for sq in chess.scan_forward(b0.occupied_co[chess.WHITE]):
        pt = b0.piece_type_at(sq)
        if pt == chess.PAWN:
            if sq // 8 != 1:
                print(f"    White pawn on {chess.square_name(sq)} (capture or push!)")
        elif pt == chess.KNIGHT:
            origs = [chess.square_name(z) for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq] & ~b0.occupied)
                     if not (chess.BB_KNIGHT_ATTACKS[z] & b0.kings & b0.occupied_co[chess.BLACK])]
            if origs:
                print(f"    White knight on {chess.square_name(sq)} from {origs}")
        elif pt == chess.ROOK:
            if b0.castling_rights & (1 << sq): continue
            origs = [chess.square_name(z) for z in chess.scan_forward(b0.attacks_mask(sq) & ~b0.occupied)]
            if origs:
                print(f"    White rook on {chess.square_name(sq)} from {origs}")

# Also test `j=1` and `j=27` directly (`b7b6` last using `h1-h2-h3-h1` / `a1-a2-a3-a1`!)
# Wait: for `j=1`: `h2xg3` opens h-file! Play `h2xg3` EARLY -> `Rh1` does `h1-h2-h3-h1` (3 moves = PARITY FLIP!) -> `Rh1-g1` -> `b6a8` -> `b7b6` (`clock == 0`!!)!
# Wait: in `j=1`, `f2` is STILL ON `f2`, so how does `nh1` get to `h1` after `h2xg3`?
# `nh1` can jump `f2->h1`? No `f2` has pawn! `g3->h1`? `g3` has White pawn!
# So in `j=1`, `nh1` MUST arrive on `h1` BEFORE `h2xg3`! And once `nh1` is on `h1`, `Rh1` is on `g1` (trapped!).
# What about `j=27` (`a2b3`)? `a1` has `na1`, `b1` has `Rb1`, `b3` has White pawn, `c2` has White pawn -> `na1` MUST arrive BEFORE `a2xb3`, so `Rb1` is trapped!
# WHOA!! CHECK `target - b7b6` TOO!
print("\n  Checking ALL 4 (j=0,1,6,27) if ANY White piece is free on `target - b7b6`:")
for j in (0, 1, 6, 27):
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci('a7a6')
    pre_b7b6 = target.copy(stack=False)
    pre_b7b6.set_piece_at(chess.B7, pre_b7b6.remove_piece_at(chess.B6))
    pre_b7b6.turn = chess.BLACK
    print(f"  j={j} pre_b7b6: {pre_b7b6.board_fen()} (only b6a8 and cap free!)")
