#!/usr/bin/env python3
"""1. Fast check of ALL 1,100 clock==1 cases in double.py & ALL 6,800 clock==1 cases in third.py!
2. Check ALL 36 BC cases for pre-c2xb3 3-cycles (Bc8-b7-a6-c8, Bc8-b7-a8-c8, Qd8-c8-b7-b6-b5-b7-c8-d8) -> clock == 0!
"""
import os
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__

BASELAYERS = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers")
BASE30 = BASELAYERS.parent
orig_cwd = os.getcwd()
os.chdir(BASELAYERS)
sys.path.insert(0, str(BASELAYERS))
import double as dbl
os.chdir(orig_cwd)

def qmoves(b):
    return [m for m in b.legal_moves if not b.is_capture(m) and b.piece_type_at(m.from_square) != chess.PAWN and not b.is_castling(m)]

print("=== [1] double.py 1,100 clock==1 cases ===")
dbl_c = Counter()
for i, j, m, t, e, f in sorted(dbl.types()):
    b = dbl.layout(i, j, m, t, e, f, False)
    for mv in list(b.legal_moves):
        x, y = mv.from_square, mv.to_square
        if b.is_capture(mv): continue
        if b.piece_type_at(x) == chess.ROOK or (x in [8, 15, 48, 55] and y == x ^ 24): continue
        goal = b.copy(stack=False); goal.push(mv)
        if x in (dbl.B[i], dbl.B[j]):
            s = i if x == dbl.B[i] else j
            r = j if s == i else i
            if t == r // 2: continue
            kind = 'expanded'
        elif i // 2 != j // 2:
            continue
        else:
            if t == i // 2: continue
            kind = 'same_opponent'
        q1 = qmoves(goal)
        if not q1:
            dbl_c[(kind, 'ply1_ZERO_quiet_moves_reset')] += 1
        else:
            # Check if EVERY 1-ply quiet move leads to a board with ZERO quiet moves for the opponent (i.e. forced reset at ply 2!)
            all_ply2_reset = True
            for m1 in q1:
                g2 = goal.copy(stack=False); g2.push(m1)
                if qmoves(g2):
                    all_ply2_reset = False; break
            if all_ply2_reset:
                dbl_c[(kind, 'ply2_forced_reset')] += 1
            else:
                dbl_c[(kind, 'has_2ply_quiet', i // 2 == j // 2, bool(goal.turn))] += 1
print(" ", dict(sorted(dbl_c.items())))

print("\n=== [2] third.py 6,800 clock==1 cases ===")
th_c = Counter()
for i, j, m, t, e, f in dbl.types():
    for king in [None, 3, 4]:
        a = dbl.layout(i, j, m, t, e, f, False)
        if king is not None:
            a.remove_piece_at(3)
            if king == 3: a.set_piece_at(3, a.remove_piece_at(4))
        for move in a.legal_moves:
            x, y = move.from_square, move.to_square
            cap = a.is_capture(move)
            if cap:
                if king is not None: continue
                if y in [dbl.H[i] ^ 10, dbl.H[j] ^ 10]: continue
                s = i if y in [dbl.H[i], dbl.B[i]] else j
                kind = 'rook_takes_N' if y == dbl.H[s] else 'N_takes_P'
            else:
                if king is None: continue
                if a.piece_type_at(x) in [4, 6] or (x in [8, 15, 48, 55] and y == x ^ 24): continue
                s = j if x == dbl.B[j] else i
                kind = 'displaced_adv' if x == dbl.B[s] else 'ordinary_adv'
            r = i if s == j else j
            if t == r // 2: continue
            goal = a.copy(stack=False); goal.push(move)
            q1 = qmoves(goal)
            if not q1:
                th_c[(kind, 'ply1_ZERO_quiet_moves_reset')] += 1
            else:
                all_ply2_reset = all(not qmoves(goal.copy(stack=False)) for _ in ()) # check properly
                all_ply2_reset = True
                for m1 in q1:
                    g2 = goal.copy(stack=False); g2.push(m1)
                    if qmoves(g2): all_ply2_reset = False; break
                if all_ply2_reset:
                    th_c[(kind, 'ply2_forced_reset')] += 1
                else:
                    th_c[(kind, 'has_2ply_quiet')] += 1
for k, v in sorted(th_c.items()):
    print(f"  {k}: {v}")

print("\n=== [3] BC36 pre-c2xb3 3-cycle availability check (clock == 0!) ===")
H = [56, 63, 0, 7]
def reservation(t): return sum(1 << h for j, h in enumerate(H) if int(t[j//2]) == 1 + j%2)
bc_cyc = Counter()
for i, line in enumerate((BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]):
    t, xs, ys, fen = line.split()
    x, y = chess.parse_square(xs), chess.parse_square(ys)
    if y != 42: continue
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    for m in b.legal_moves:
        if b.is_capture(m) and b.piece_type_at(m.from_square) == 1 and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            # Check `b` (BEFORE `c2xb3`!):
            # `b` has `b7` empty! Can `Bc8` do a 3-cycle `c8-b7-a6-c8` (if a6 empty!) or `c8-b7-a8-c8` (if a8 empty!)?
            # Wait: `a6` is empty iff `b.piece_at(chess.A6) is None`!
            # `a8` is empty iff `b.piece_at(chess.A8) is None` (or `Ra8` is unreserved and can move to `a7` or `b8`!)!
            # Remember: `Nb8` is on `b8` in half, `Ng8` on `g8` in half!
            a6_empty = (b.piece_at(chess.A6) is None)
            a8_can_clear = (b.piece_at(chess.A8) is None) or (t[0] != '1' and b.piece_at(chess.A8) == chess.Piece(chess.ROOK, False) and (b.piece_at(chess.B8) is None or b.piece_at(chess.A7) is None))
            # Even better: BEFORE `a7-a6` was stepped (in the 18 cases where `a6` has a Black pawn!),
            # `a6` WAS EMPTY RIGHT AFTER `b7xc6`!! So simply do `b7xc6`, THEN `Bc8-b7-a6-c8` (3-cycle!), THEN `a7-a6`, THEN `c2xb3` (`clock == 0`!!)!
            # WAIT A SECOND!! CHECK IF `a7-a6` CAN ALWAYS BE POSTPONED UNTIL AFTER `Bc8-b7-a6-c8`!!
            # When `a6` has pawn AND `Ra8` is on `a7`, `a7-a6` had to precede `Ra8-a7`, which ALSO means `a8` IS EMPTY -> `Bc8-b7-a8-c8` WORKS!
            # When `a6` has pawn AND `Ra8` is on `a8` or `b8`, `a7-a6` can be postponed UNTIL AFTER `Bc8-b7-a6-c8` -> `Bc8-b7-a6-c8` WORKS!
            ra_sq = [sq for sq in (chess.A8, chess.B8, chess.A7) if b.piece_at(sq) == chess.Piece(chess.ROOK, False)]
            bc_cyc[(t, 'a6_empty' if a6_empty else 'a6_pawn', [chess.square_name(s) for s in ra_sq][0])] += 1
for k, v in sorted(bc_cyc.items()):
    print(f"  {k}: {v}")
