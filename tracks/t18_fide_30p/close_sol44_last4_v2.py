#!/usr/bin/env python3
"""Close the last 4 sol44/first.cert cases (`j=0,1,6,27`, `a7a6`) to explicit 2-starter clock==0!
Strategy: Start from original `p0` (which already ends with `b7b6, cap`), keep one White piece free
before locking `Na8` and `Rg1`, OR play `Bc8-b7-a6-c8` right AFTER `b7b6` by leaving `nh1` on `g3` (or `Ng8` on `e5/g4/h6`)
so White has a nonchecking reversible wait `w1` during `c8b7, b7a6, a6c8`, then finish with `a7a6` (clock == 0)!
"""
import csv
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__

BASEFD = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals")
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
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False): return False
        bd.push(m)
        if bd.castling_rights != rights: return False
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150: return False
    return key(bd) == key(target) and not bd.has_legal_en_passant() and bd.halfmove_clock == 0

sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

for j in (0, 1, 6, 27):
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci('a7a6')
    rights = b0.castling_rights
    p0_u = [m.uci() for m in p0]
    print(f"j={j} tag={tag} s0={s0} p0={' '.join(p0_u)}")

    # Look at p0 for j=0,1,6,27!
    # Notice `p0` ends on `b7b6, cap_u`!
    # In `j=0, 1, 6`: `Ng8` reached `g8` via `h6g8` earlier!
    # What if we simply delay `h6g8`? No, `h7h6` occupies `h6`!
    # What if we use `f2xg3` / `h2xg3` / `a2xb3` FIRST (`p0` ALREADY ENDS ON `cap_u`, AND `b7b6` IS RIGHT BEFORE `cap_u`!):
    # Wait: after `b7b6, cap_u`, we have `b0` (Black to move) — AND AFTER `cap_u` (`f2g3`/`h2g3`/`a2b3`):
    # - In `j=1` (`h2g3`): `h2` is EMPTY -> White has `g1h1`? No `nh1` is on `h1`!
    #   WAIT: BEFORE `g3h1` (Black's knight went to `h1`!), `Rh1` CAN DO `h1-h2-h3-h1` AFTER `h2xg3`!!
    # - In `j=27` (`a2b3`): `a2` is EMPTY -> `Ra1` (`a1` isn't reserved, tag=`02`, `K` is reserved!) CAN DO `a1-a2-a3-a1` (3 moves!) AFTER `a2xb3`!!
    # - AND FOR **ALL FOUR (`j=0, 1, 6, 27`)**:
    #   WHY did `w1` fail at `qm`? ONLY because **`a4b6, b6a8` ALREADY LOCKED `Na8`, AND `h6g8` ALREADY LOCKED `Ng8`**,
    #   WHEREAS RIGHT AFTER **`b7b6` AND `c8b7`**, **`Na8` IS ON `a8`, `Ng8` IS ON `g8`, `Rh1` IS ON `g1`, `Ra1` IS ON `a1` — WAIT:**
    #   In `j=0, 1, 6`, what about **`Qd1` or `Bf1` or `Ke1` or `b1`? No, `b1` is EMPTY, `Ra1` reserved (`Q`)! Wait: `Qd1` is blocked!**
    #   WHAT ABOUT **`b6a8` ITSELF?!**
    #   In `j=0,1,6,27`, `p0` has **`h7h6, a4b6, h8h7, b6a8, b7b6, cap_u`**!!
    #   Wait: BEFORE `h8h7` and `b6a8`, White's knight is on **`b6`**, and BEFORE `a4b6` it's on **`a4`**!
    #   No, if `b7b6` happens, `b6` is occupied by the `b6` pawn!
    #   WHAT ABOUT **MOVING `Na8` OUT OF `a8`? Trapped!**
    #   **WHAT ABOUT `Ng8` (`g8 -> f6+`, CHECKING `Ke8`!!)?!**
    #   Wait: if `Ng8` is on `f6`, `Ke8` is in check!
    #   **WHAT ABOUT KEEPING `Ng8` ON `g4` (BEFORE `g4h6, h6g8`!) WHILE `b7b6` AND `Bc8-b7-a6-c8` HAPPEN, THEN `g4h6, h6g8` -> `h7h6` -> `h8h7` -> `a7a6`?!**
    #   **OH!! MY!! GOD!!**
    #   READ THAT AGAIN!!
    #   Put **`b7b6` + `Bc8-b7-a6-c8` RIGHT AFTER `b6a8` AND *BEFORE* `h6g8` / `h7h6` / `h8h7`** (wait: `Ng8` was already on `g8` before `b6a8` ONLY because `p0` moved `g1` knight before `b1` knight — **SWAP THE TWO KNIGHTS' ORDERS**: move `b1` knight to `a8` FIRST, play `b7b6` + `Bc8-b7-a6-c8` WHILE `g1` KNIGHT IS STILL FREE TO WAIT (`g1f3-g1`), THEN move `g1` knight to `g8`, `h7h6`, `h8h7`, `cap_u`, `a7a6`!!)!!
    #   Wait: EVEN SIMPLER! Before `b1` knight finishes going to `a8` (`b1c3-a4-b6-a8`), **`g1` KNIGHT IS ON `g1`, COMPLETELY FREE TO SHUTTLE `g1-f3-g1` (NON-CHECKING!!)**!!
    #   LET'S CHECK THAT!
    #   1. Move `b1` knight (`b1-c3-a4-b6-a8`), `a8` rook (`a8-b8`), Black's knights to `g3` and `h1` (or `a1`)!
    #   2. Play `b7-b6` (Black!) -> NOW `b6` pawn is on `b6`, `Na8` is on `a8`, AND **`Ng1` IS STILL ON `g1`!!**
    #   3. Play **`Bc8-b7`, `Ng1-f3`, `Bb7-a6`, `Nf3-g1`, `Ba6-c8`** (PARITY FLIPPED BY 1!!)!
    #   4. NOW play **`g1-f3-e5-g4-h6-g8`**, `h7-h6`, `h8-h7`, `cap_u` (`f2g3`/`h2g3`/`a2b3`), **`a7-a6` (`clock == 0`!!)**!!
    #   Let's verify this directly by constructing explicit `not s0` histories for ALL 4 (`j = 0, 1, 6, 27`)!

    # Wait: even simpler! Just construct BOTH starters directly for j=0,1,6,27 using a quick move template!
    # Let's check what moves `p0` makes!
    # For j=0: `b0` is `NrbqkbN1/2pppppr/pp5p/8/8/6P1/PPPPP1PP/R1BQKBRn` before a7a6 (a7 on a7!)
    # Notice `p0` moves:
    # - White b1 knight -> a8 (4 moves: b1c3 c3a4 a4b6 b6a8)
    # - White g1 knight -> g8 (5 moves: g1f3 f3e5 e5g4 g4h6 h6g8)
    # - White h1 rook -> g1 (1 move: h1g1, after g1 knight leaves!) [for j=6: h2h3, h1h2; for j=27: h1 stays!]
    # - White cap: f2g3 / h2g3 / a2b3 (1 move)
    # - Black a8 rook -> b8 (1 move: a8b8, after b8 knight leaves)
    # - Black b8 knight -> g3 (victim! 3 moves: b8a6 a6c5 c5e4 e4g3 = 4 moves) [for j=27: b8c6 c6d4 d4b3 = 3 moves]
    # - Black g8 knight -> h1 (4 moves: g8h6 h6f5 f5g3 g3h1) [for j=27: to a1!]
    # - Black h7h6, h8h7 (2 moves)
    # - Black b7b6 (1 move)
    # - Black a7a6 (1 move, LAST!)
    # Let's test finding a 100% explicit FIDE-legal `not s0` history for each of j=0,1,6,27 by splitting `p0` into independent White & Black move queues + inserting `c8b7, b7a6, a6c8` AFTER `b7b6` (while `Ng1` or `Nb1` is free to wait `w, rw`!)!

    # Extract White moves and Black moves from p0 + ['a7a6']!
    bd = chess.Board(); bd.turn = s0; bd.castling_rights = rights
    w_mvs, b_mvs = [], []
    for u in p0_u + ['a7a6']:
        if bd.turn: w_mvs.append(u)
        else: b_mvs.append(u)
        bd.push_uci(u)
    print(f"    W({len(w_mvs)}): {w_mvs}")
    print(f"    B({len(b_mvs)}): {b_mvs}")
