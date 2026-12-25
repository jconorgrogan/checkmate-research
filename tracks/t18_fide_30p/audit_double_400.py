#!/usr/bin/env python3
"""Fast exact quiet eccentricity for ALL 400 `expanded` clock==1 cases in Checkmate-Layers/double.py
AND fast structural/eccentricity audit of ALL 6,800 `clock==1` cases in Checkmate-30-Proof/third.py!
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
print("=== [1] ALL 400 `expanded` clock==1 cases in double.py ===", flush=True)
comp_cache = {}
exp_stats = Counter()
max_ecc_all = max_states_all = capped_cnt = exp_count = 0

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
                assert goal.castling_rights == 0
                cands = []
                for fm in (False, True):
                    q = goal.transform(chess.flip_horizontal) if fm else goal
                    for cm in (False, True):
                        qq = q.mirror() if cm else q
                        cands.append((qq.board_fen(), qq.turn))
                ck = min(cands)
                if ck not in comp_cache:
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
                    comp_cache[ck] = (len(seen), md, len(seen) >= 40000)
                st, md, cap = comp_cache[ck]
                if cap: capped_cnt += 1
                max_ecc_all = max(max_ecc_all, md)
                max_states_all = max(max_states_all, st)
                exp_stats[md] += 1

print(f"  Double.py expanded: {exp_count}/400 (unique sym classes: {len(comp_cache)}) in {time.time()-t0:.2f}s", flush=True)
print(f"  capped={capped_cnt}, max_states={max_states_all}, MAX_QUIET_ECC={max_ecc_all} (c_new + ecc <= {1 + max_ecc_all} << 149!)", flush=True)
print(f"  ecc histogram: {dict(sorted(exp_stats.items()))}", flush=True)

print("\n=== [2] Fast audit of Checkmate-30-Proof/third.py ===", flush=True)
t1 = time.time()
third_stats = Counter()
rk_cache = {}
rk_max_ecc = 0
rk_max_st = 0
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
                if king is not None:
                    third_stats[('4th_cap', 'skip')] += 1; continue
                if y in [dbl.H[i] ^ 10, dbl.H[j] ^ 10]:
                    third_stats[('stationary_3rd', 'skip')] += 1; continue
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
            qm1 = qmoves(goal)
            if not qm1:
                third_stats[(kind, 'clk1_ply1_zero_quiet_reset')] += 1
                continue
            if kind == 'rook_takes_N':
                # Only 1 rook + 2 corner rooks can move (zero free knights!) — compute EXACT eccentricity!
                cands = []
                for fm in (False, True):
                    q = goal.transform(chess.flip_horizontal) if fm else goal
                    for cm in (False, True):
                        qq = q.mirror() if cm else q
                        cands.append((qq.board_fen(), qq.turn))
                ck = min(cands)
                if ck not in rk_cache:
                    seen = {skey(goal): 0}
                    q = deque([(goal.copy(stack=False), 0)])
                    md = 0
                    while q and len(seen) < 20000:
                        bd, d = q.popleft()
                        if d > md: md = d
                        for qm in qmoves(bd):
                            nb = bd.copy(stack=False); nb.push(qm)
                            nk = skey(nb)
                            if nk not in seen:
                                seen[nk] = d + 1; q.append((nb, d + 1))
                    rk_cache[ck] = (len(seen), md, len(seen) >= 20000)
                st, md, capf = rk_cache[ck]
                rk_max_ecc = max(rk_max_ecc, md); rk_max_st = max(rk_max_st, st)
                third_stats[(kind, 'clk1_capped' if capf else 'clk1_EXACT_CLOSED')] += 1
            else:
                # Classify movable piece set on `goal` (displaced_adv or ordinary_adv with Qd1 removed!)
                # Check if ply-1 quiet moves are ONLY Ke1<->Kd1 or rooks, or if bishops/queens/knights can move!
                mv_types = tuple(sorted({goal.piece_type_at(qm.from_square) for qm in qm1}))
                third_stats[(kind, f'clk1_ply1_types_{mv_types}')] += 1

print(f"  Third.py audited in {time.time()-t1:.2f}s:", flush=True)
for k, v in sorted(third_stats.items()):
    print(f"    {k}: {v}", flush=True)
print(f"  rook_takes_N (200 cases): unique sym={len(rk_cache)}, max_states={rk_max_st}, MAX_ECC={rk_max_ecc} (1+ecc={1+rk_max_ecc} << 149!)", flush=True)
