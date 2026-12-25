"""
Diagnose exact tracebacks of all extremal failures + proper Test 2 (L+l=10 & D+d=10 pure cycle).
"""
import sys, traceback
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import chess
from collections import Counter
import compile_sample_pgns as csp

print("=== PROPER TEST 2: L+l=10 and D+d=10 Pure Cycle + e6/f6 occupied in E_goal ===")
L_no_e6 = sorted(csp.TARGETS['L'] - {chess.E6})
R_outside_L = sorted(csp.TARGETS['R'] - csp.TARGETS['L'] - {chess.F6})
Q_outside_L = sorted(csp.TARGETS['Q'] - csp.TARGETS['L'] - {chess.F6} - {R_outside_L[0]})
cur_p, goal_p = {}, {}
for i in range(5):
    cur_p[L_no_e6[i]] = 'L'; goal_p[L_no_e6[i]] = 'l'
for i in range(5, 10):
    cur_p[L_no_e6[i]] = 'l'; goal_p[L_no_e6[i]] = 'L'
cur_p[R_outside_L[0]] = 'R'; goal_p[chess.E6] = 'R'
for i in range(7):
    cur_p[Q_outside_L[i]] = 'Q'; goal_p[Q_outside_L[i]] = 'Q'
try:
    mvs = csp.plan_phase1_moves(cur_p, goal_p, [])
    print(f"  [SURVIVED] L+l=10 pure cycle + R->e6: {len(mvs)} moves")
except Exception as e:
    print(f"  [CAUGHT BUG IN compile_sample_pgns.plan_phase1_moves!] L+l=10 pure cycle + R->e6 CRASHED: {type(e).__name__}: {e}")

D_no_f6 = sorted(csp.TARGETS['D'] - {chess.F6})
R_outside_D = sorted(csp.TARGETS['R'] - csp.TARGETS['D'] - {chess.E6})
Q_outside_D = sorted(csp.TARGETS['Q'] - csp.TARGETS['D'] - {chess.E6} - {R_outside_D[0]})
cur_p2, goal_p2 = {}, {}
for i in range(5):
    cur_p2[D_no_f6[i]] = 'D'; goal_p2[D_no_f6[i]] = 'd'
for i in range(5, 10):
    cur_p2[D_no_f6[i]] = 'd'; goal_p2[D_no_f6[i]] = 'D'
cur_p2[R_outside_D[0]] = 'R'; goal_p2[chess.F6] = 'R'
for i in range(7):
    cur_p2[Q_outside_D[i]] = 'Q'; goal_p2[Q_outside_D[i]] = 'Q'
try:
    mvs2 = csp.plan_phase1_moves(cur_p2, goal_p2, [])
    print(f"  [SURVIVED] D+d=10 pure cycle + R->f6: {len(mvs2)} moves")
except Exception as e:
    print(f"  [CAUGHT BUG IN compile_sample_pgns.plan_phase1_moves!] D+d=10 pure cycle + R->f6 CRASHED: {type(e).__name__}: {e}")

print("\n=== DIAGNOSING OPENING FAILURES ===")
fail_openings = [
    ("27p_minW_minQR", 27, Counter({'N': 3, 'D': 1, 'L': 1, 'R': 2, 'Q': 2, 'n': 3, 'd': 6, 'l': 3, 'r': 1, 'q': 1})),
    ("26p_minW_minQR", 26, Counter({'N': 2, 'D': 1, 'L': 1, 'R': 2, 'Q': 2, 'n': 7, 'd': 4, 'l': 1, 'r': 1, 'q': 1})),
]
for tag, np, inv in fail_openings:
    print(f"\n--- {tag} ---")
    try:
        csp.build_opening_for_inventory(inv, np)
    except Exception:
        traceback.print_exc()

print("\n=== DIAGNOSING SHIELD FAILURES ===")
fail_shields = [
    ("26p_maxDd_minQR", 26, Counter({'N': 1, 'D': 7, 'L': 2, 'R': 2, 'Q': 2, 'n': 2, 'd': 3, 'l': 1, 'r': 1, 'q': 1}), (4, 3, 2, 3, 3)),
    ("26p_maxDd_minQR_2", 26, Counter({'N': 1, 'D': 7, 'L': 2, 'R': 2, 'Q': 2, 'n': 2, 'd': 3, 'l': 1, 'r': 1, 'q': 1}), (4, 4, 3, 2, 3)),
    ("26p_maxAllBish", 26, Counter({'N': 1, 'D': 1, 'L': 5, 'R': 2, 'Q': 2, 'n': 2, 'd': 2, 'l': 5, 'r': 1, 'q': 1}), (5, 2, 3, 2, 2)),
]
for tag, np, inv, sh in fail_shields:
    print(f"\n--- {tag} sh={sh} ---")
    try:
        eng = csp.build_opening_for_inventory(inv, np)
        csp.swap_corner_shields_and_nh6(eng, *sh)
        print("  Shield swap succeeded! hm=", eng.b.halfmove_clock)
    except Exception:
        traceback.print_exc()
