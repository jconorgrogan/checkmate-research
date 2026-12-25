#!/usr/bin/env python3
"""Check exact quiet eccentricity / forced immediate reset for ALL `clock == 1` cases in:
1. Checkmate-Layers/double.py (700 `same_opponent` + 400 `expanded` = 1,100 cases!)
2. Checkmate-30-Proof/third.py (5,800 `ordinary_adv` + 800 `displaced_adv` + 200 `rook_takes_N` = 6,800 cases!)
Remember: for `W_0` (no castling), castling is excluded!
"""
import os
import sys
from collections import Counter, deque
from pathlib import Path
import chess

assert __debug__

BASELAYERS = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers")
orig_cwd = os.getcwd()
os.chdir(BASELAYERS)
sys.path.insert(0, str(BASELAYERS))
import double as dbl
os.chdir(orig_cwd)

def quiet_moves_nocastle(b):
    for m in b.legal_moves:
        if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN or b.is_castling(m):
            continue
        yield m

def bfs_ecc_capped(start_b, cap=50000):
    def skey(b):
        return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
                b.bishops, b.queens, b.kings, b.turn)
    seen = {skey(start_b): 0}
    q = deque([(start_b.copy(stack=False), 0)])
    max_d = 0
    while q:
        b, d = q.popleft()
        if d > max_d: max_d = d
        if b.is_checkmate() or b.is_stalemate(): continue
        for m in quiet_moves_nocastle(b):
            nb = b.copy(stack=False); nb.push(m)
            nk = skey(nb)
            if nk not in seen:
                seen[nk] = d + 1
                if len(seen) > cap:
                    return -1, max_d
                q.append((nb, d + 1))
    return len(seen), max_d

print("=== [1] Checkmate-Layers/double.py (1,100 clock==1 cases) ===")
dbl_res = Counter()
dbl_max_ecc = 0
dbl_big = Counter()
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
            if t == r // 2: continue # already clock == 0!
            kind = 'expanded'
        elif i // 2 != j // 2:
            continue # already clock == 0!
        else:
            if t == i // 2: continue # already clock == 0!
            kind = 'same_opponent'
        # Check immediate quiet moves!
        qms = list(quiet_moves_nocastle(goal))
        if not qms:
            dbl_res[(kind, 'zero_quiet_moves_reset_ply1')] += 1
        else:
            # Check how many distinct pieces can move quietly across the component (run capped BFS on unique boards!)
            n_st, ecc = bfs_ecc_capped(goal, cap=5000)
            if n_st >= 0:
                dbl_res[(kind, f'bounded_ecc<={ecc}')] += 1
                dbl_max_ecc = max(dbl_max_ecc, ecc)
            else:
                # Count which pieces moved!
                dbl_res[(kind, 'larger_than_5k')] += 1
                dbl_big[(kind, i // 2 == j // 2, chess.square_name(x), chess.square_name(y))] += 1

print("  double.py clock==1 summary:", dict(sorted(dbl_res.items())), "max_small_ecc=", dbl_max_ecc)
if dbl_big:
    print("  double.py >5k breakdown:", dict(sorted(dbl_big.items())))

print("\n=== [2] Checkmate-30-Proof/third.py (6,800 clock==1 cases) ===")
th_res = Counter()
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
            if t == r // 2: continue # already clock == 0!
            goal = a.copy(stack=False); goal.push(move)
            qms = list(quiet_moves_nocastle(goal))
            if not qms:
                th_res[(kind, 'zero_quiet_moves_reset_ply1')] += 1
            else:
                # Check if ALL quiet moves lead to a state with zero quiet moves or small component!
                # Just check 1-ply + classify!
                th_res[(kind, 'has_quiet_moves', i // 2 == j // 2, bool(goal.turn))] += 1
print("  third.py clock==1 summary:")
for k, v in sorted(th_res.items()):
    print(f"    {k}: {v}")
