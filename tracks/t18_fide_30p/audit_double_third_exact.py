#!/usr/bin/env python3
"""1. Exact quiet eccentricity of ALL 400 `expanded` clock==1 cases in Checkmate-Layers/double.py!
   2. Exact structural & quiet eccentricity audit of ALL 6,800 `clock==1` cases in Checkmate-30-Proof/third.py!
"""
import os, sys, time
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

def qmoves(b):
    return [m for m in b.legal_moves if not b.is_capture(m) and b.piece_type_at(m.from_square) != chess.PAWN and not b.is_castling(m)]

def skey(bd):
    return (bd.occupied_co[1], bd.occupied_co[0], bd.rooks, bd.knights, bd.pawns,
            bd.bishops, bd.queens, bd.kings, bd.turn)

t0 = time.time()
print("=== [1] ALL 400 `expanded` clock==1 cases in double.py ===")
# Deduplicate exact board layouts modulo color-mirror & file-mirror? Even simpler: cache by (skey) — many share same component!
comp_cache = {} # skey -> (states, max_d, capped)
exp_stats = Counter()
max_ecc_all = 0
max_states_all = 0
capped_cnt = 0
exp_count = 0

for i, j, m, t, e, f in sorted(dbl.types()):
    b = dbl.layout(i, j, m, t, e, f, False)
    for mv in list(b.legal_moves):
        x, y = mv.from_square, mv.to_square
        if b.is_capture(mv): continue
        if b.piece_type_at(x) == chess.ROOK or (x in [8, 15, 48, 55] and y == x ^ 24): continue
        if x in (dbl.B[i], dbl.B[j]):
            s = i if x == dbl.B[i] else j
            r = j if s == i else i
            if t != r // 2:
                exp_count += 1
                goal = b.copy(stack=False); goal.push(mv)
                # Normalize by file-mirror (a<->h) and color-mirror (rank 1<->8) to cut 400 -> ~50 BFSes?
                # Wait: NO shortcuts! Cache by exact component membership so EVERY SINGLE ONE of the 400 gets its EXACT eccentricity!
                # Actually, we can't reuse max_d from a different starting node inside the component, only exact (fen, turn) under file/color symmetry!
                # Wait: color-mirror + file-mirror IS an exact isomorphism of FIDE quiet moves (since castling_rights == 0 on all double.py boards!).
                assert goal.castling_rights == 0
                def canon(bd):
                    cands = []
                    for fm in (False, True):
                        q = bd.transform(chess.flip_horizontal) if fm else bd
                        for cm in (False, True):
                            qq = q.mirror() if cm else q
                            cands.append((qq.board_fen(), qq.turn))
                    return min(cands)
                ck = canon(goal)
                if ck in comp_cache:
                    st, md, cap = comp_cache[ck]
                else:
                    seen = {skey(goal): 0}
                    q = deque([(goal.copy(stack=False), 0)])
                    md = 0
                    while q and len(seen) < 40000:
                        bd, d = q.popleft()
                        if d > md: md = d
                        for qm in qmoves(bd):
                            nb = bd.copy(stack=False); nb.push(qm)
                            nk = skey(nb)
                            if nk not in seen:
                                seen[nk] = d + 1; q.append((nb, d + 1))
                    st = len(seen); cap = (st >= 40000)
                    comp_cache[ck] = (st, md, cap)
                if cap: capped_cnt += 1
                if md > max_ecc_all: max_ecc_all = md
                if st > max_states_all: max_states_all = st
                exp_stats[md] += 1

print(f"  Double.py expanded checked: {exp_count}/400 (unique sym classes: {len(comp_cache)}) in {time.time()-t0:.2f}s")
print(f"  capped={capped_cnt}, max_states={max_states_all}, MAX_QUIET_ECC={max_ecc_all} (c_new + ecc <= {1 + max_ecc_all} << 149!)")
print(f"  ecc histogram: {dict(sorted(exp_stats.items()))}")

print("\n=== [2] Audit ALL clock==1 cases in Checkmate-30-Proof/third.py ===")
t1 = time.time()
third_stats = Counter()
third_ecc_cache = {}
third_ecc_by_kind = {}
for i, j, m, t, e, f in sorted(dbl.types()):
    for king in [None, 3, 4]:
        a = dbl.layout(i, j, m, t, e, f, False)
        if king is not None:
            a.remove_piece_at(3)
            if king == 3: a.set_piece_at(3, a.remove_piece_at(4))
        for move in a.legal_moves:
            x, y = move.from_square, move.to_square
            cap = a.is_capture(move)
            goal = a.copy(stack=False); goal.push(move)
            if cap:
                if king is not None: continue # 4th capture
                if y in [dbl.H[i] ^ 10, dbl.H[j] ^ 10]: continue # stationary 3rd loss
                s = i if y in [dbl.H[i], dbl.B[i]] else j
                kind = 'rook_takes_N' if y == dbl.H[s] else 'N_takes_P'
            else:
                if king is None: continue
                if a.piece_type_at(x) in [4, 6] or (x in [8, 15, 48, 55] and y == x ^ 24): continue
                s = j if x == dbl.B[j] else i
                kind = 'displaced_adv' if x == dbl.B[s] else 'ordinary_adv'
            r = i if s == j else j
            c_new = 0 if (t == r // 2) else 1
            if c_new == 0:
                third_stats[(kind, 'clk0')] += 1
                continue
            # Check ply-1 forced reset!
            qm1 = qmoves(goal)
            if not qm1:
                third_stats[(kind, 'clk1_ply1_zero_quiet_reset')] += 1
                continue
            # Check exact quiet component size (cap at 25000, deduplicate by exact symmetry!)
            # Note: king=3/4 breaks color symmetry (Qd1 missing, not Qd8), only file symmetry if king==None!
            # Actually exact canonical key: (board_fen, turn) — wait, check horizontal flip ONLY when king is None (Qd1 is on d1, not symmetric under a<->h!).
            ck = (goal.board_fen(), goal.turn)
            if ck not in third_ecc_cache:
                seen = {skey(goal): 0}
                q = deque([(goal.copy(stack=False), 0)])
                md = 0
                # For rook_takes_N (king=None), cap 30000; for king!=None, cap 5000 first to test!
                cap_lim = 30000 if kind == 'rook_takes_N' else 3000
                while q and len(seen) < cap_lim:
                    bd, d = q.popleft()
                    if d > md: md = d
                    for qm in qmoves(bd):
                        nb = bd.copy(stack=False); nb.push(qm)
                        nk = skey(nb)
                        if nk not in seen:
                            seen[nk] = d + 1; q.append((nb, d + 1))
                third_ecc_cache[ck] = (len(seen), md, len(seen) >= cap_lim)
            st, md, cap_flag = third_ecc_cache[ck]
            if cap_flag:
                third_stats[(kind, 'clk1_large_comp')] += 1
            else:
                third_stats[(kind, 'clk1_small_comp')] += 1
                third_ecc_by_kind[kind] = max(third_ecc_by_kind.get(kind, 0), md)

print(f"  Third.py audited in {time.time()-t1:.2f}s:")
for k, v in sorted(third_stats.items()):
    print(f"    {k}: {v}")
print(f"  Max ecc for small components by kind: {third_ecc_by_kind}")
