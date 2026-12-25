"""
RUTHLESS ADVERSARIAL EXTREMAL AUDITOR FOR SA-8 (t08_lower_bound).
"""
import sys
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import chess
import random
import time
from collections import Counter, defaultdict, deque
from pathlib import Path
import compile_sample_pgns as csp

t0 = time.time()

# =========================================================================
# TEST 1: EXACT MATHEMATICAL WORST-CASE PHASE-1 PERMUTATION + BONUS BOUND!
# =========================================================================
print("=== TEST 1: Exact Mathematical Worst-Case Phase-1 Diameter & Bonus Bound ===", flush=True)
H_SET = csp.H_SET
E_SET = csp.E_SET
TARGETS = csp.TARGETS
BONUS_ORDER = csp.BONUS_ORDER

# Check e6 and f6 membership
for ch in "NnDdLlRrQq":
    dists = {}
    for u in TARGETS[ch]:
        for v in TARGETS[ch]:
            if u == v:
                dists[(u, v)] = 0
            else:
                p = csp.strict_bfs_path(ch, u, v, H_SET)
                assert p is not None, f"DISCONNECTED TARGETS[{ch}]: {chess.square_name(u)}->{chess.square_name(v)}"
                dists[(u, v)] = len(p)
    max_d = max(dists.values())
    tmp_sq = chess.F6 if ch in 'Dd' else chess.E6
    assert tmp_sq in TARGETS[ch], f"Temp sq {chess.square_name(tmp_sq)} NOT in TARGETS[{ch}]!"
    max_to_tmp = max(dists[(u, tmp_sq)] for u in TARGETS[ch])
    max_from_tmp = max(dists[(tmp_sq, v)] for v in TARGETS[ch])
    print(f"  Class {ch}: |TARGETS|={len(TARGETS[ch]):2d}, max_dist(u,v)={max_d}, "
          f"tmp={chess.square_name(tmp_sq)}, max(u->tmp)={max_to_tmp}, max(tmp->v)={max_from_tmp}")

# Bonus worst-case distance among the 18 shortest launch choices in TARGETS[ch]!
remH = set(H_SET)
tot_bonus_worst = 0
print("\n  Bonus delivery worst-case distances (18th shortest launch in TARGETS[ch]):")
for bsq in BONUS_ORDER:
    worst_b = 0
    details = []
    for ch in "NnDdLlRrQq":
        if not csp.routing_safe(ch, bsq): continue
        ls = []
        for u in TARGETS[ch]:
            p = csp.strict_bfs_path(ch, u, bsq, remH - {bsq})
            if p is not None: ls.append(len(p))
        if len(ls) >= 18:
            ls.sort()
            w18 = ls[17] # 18th shortest (0-indexed 17), since <=17 other Phase-1 pieces!
            worst_b = max(worst_b, w18)
            details.append(f"{ch}:{w18}(n={len(ls)})")
    tot_bonus_worst += worst_b
    print(f"    {chess.square_name(bsq)}: worst_18th={worst_b} | {' '.join(details)}")
    remH.remove(bsq)
print(f"  SUM of worst-case 18th-shortest bonus deliveries across ALL 8 bonus squares = {tot_bonus_worst} useful moves!")

# =========================================================================
# TEST 2: TRY TO BREAK Step 3 OF compile_sample_pgns.plan_phase1_moves WITH L+l=10!
# =========================================================================
print("\n=== TEST 2: Adversarial L+l=10 & D+d=10 Pure-Cycle Attack on plan_phase1_moves ===", flush=True)
# Construct cur_pieces with 10 light bishops on TARGETS[L] \ {e6}, 8 other pieces on E \ TARGETS[L] (none on e6!)
# Construct E_goal with the 10 light bishops rotated into a pure 10-cycle on TARGETS[L] \ {e6}, AND a Rook moved ONTO e6!
L_no_e6 = sorted(TARGETS['L'] - {chess.E6})
assert len(L_no_e6) == 10
other_E = sorted(E_SET - TARGETS['L'] - {chess.F6})
assert len(other_E) >= 8

cur_p = {}
goal_p = {}
# 5 L and 5 l on L_no_e6, rotated so L_i -> l_i (Wait: same-type cycle! Put 10 'L' or 5 'L' + 5 'l' in a pure cycle!)
# Put 5 'L' on L_no_e6[0..4] and 5 'l' on L_no_e6[5..9]; in goal, swap L_no_e6[0..4] <-> L_no_e6[5..9]!
for i in range(5):
    cur_p[L_no_e6[i]] = 'L'
    goal_p[L_no_e6[i]] = 'l'
for i in range(5, 10):
    cur_p[L_no_e6[i]] = 'l'
    goal_p[L_no_e6[i]] = 'L'
# Put 1 White Rook on other_E[0], whose goal is e6! And 7 other pieces fixed on other_E[1..7]!
cur_p[other_E[0]] = 'R'
goal_p[chess.E6] = 'R'
for i in range(1, 8):
    cur_p[other_E[i]] = 'Q'
    goal_p[other_E[i]] = 'Q'

try:
    mvs = csp.plan_phase1_moves(cur_p, goal_p, [])
    print(f"  [SURVIVED] plan_phase1_moves handled L+l=10 pure cycle + R->e6 in {len(mvs)} moves")
except AssertionError as e:
    print(f"  [CAUGHT ROUTER BUG IN compile_sample_pgns.py!] L+l=10 pure cycle + R->e6 CRASHED: {e}")

# Same test for D+d=10 + R->f6!
D_no_f6 = sorted(TARGETS['D'] - {chess.F6})
other_E2 = sorted(E_SET - TARGETS['D'] - {chess.E6})
cur_p2, goal_p2 = {}, {}
for i in range(5):
    cur_p2[D_no_f6[i]] = 'D'; goal_p2[D_no_f6[i]] = 'd'
for i in range(5, 10):
    cur_p2[D_no_f6[i]] = 'd'; goal_p2[D_no_f6[i]] = 'D'
cur_p2[other_E2[0]] = 'R'; goal_p2[chess.F6] = 'R'
for i in range(1, 8):
    cur_p2[other_E2[i]] = 'Q'; goal_p2[other_E2[i]] = 'Q'
try:
    mvs2 = csp.plan_phase1_moves(cur_p2, goal_p2, [])
    print(f"  [SURVIVED] plan_phase1_moves handled D+d=10 pure cycle + R->f6 in {len(mvs2)} moves")
except AssertionError as e:
    print(f"  [CAUGHT ROUTER BUG IN compile_sample_pgns.py!] D+d=10 pure cycle + R->f6 CRASHED: {e}")

# =========================================================================
# TEST 3: ADVERSARIAL EXTREMAL INVENTORIES (MINIMAL kW=7, kB=8, MAX BISHOPS L+l=10, D+d=10, SHIELD SWAPS!)
# =========================================================================
print("\n=== TEST 3: Adversarial Extremal Inventories (Opening + Shield-Swap + Clock Audit) ===", flush=True)
v6 = csp.build_valid_tables()

extremal_cases = [
    # (name, n_pieces, inv_cnt, (tg1, tg2, th2, tg7, th7))
    ("26p_minW_kW7_g1Q_g2R_h2R_g7n_h7r", 26,
     Counter({'N':1,'D':1,'L':1,'R':2,'Q':2, 'n':2,'d':1,'l':1,'r':1,'q':10}), # wait check kB=15? max kB=14!
     (chess.QUEEN, chess.ROOK, chess.ROOK, chess.KNIGHT, chess.ROOK)),
]
# Let's build VALID extremal inventories directly from v6!
def pick_valid_invs():
    cases = []
    # 1. Min kW at 26p, 27p, 28p
    for lay, n_p in [(2, 26), (1, 27), (0, 28)]:
        min_kW = min(t[0] for t in v6[lay])
        max_kW = max(t[0] for t in v6[lay])
        min_kB = min(t[1] for t in v6[lay])
        max_kB = max(t[1] for t in v6[lay])
        max_Ll = max(t[2]+t[4] for t in v6[lay])
        max_Dd = max(t[3]+t[5] for t in v6[lay])
        print(f"  Layer {n_p}p valid6 extremes: kW in [{min_kW},{max_kW}], kB in [{min_kB},{max_kB}], max(L+l)={max_Ll}, max(D+d)={max_Dd}")

    # Pick exact valid extremal tuples at 28p and 26p:
    # A) 26p min kW (kW=7, kB=15? No, kB<=14 -> min kW at 26p is 8! Let's inspect actual tuple!)
    for lay, n_p in [(0, 28), (1, 27), (2, 26)]:
        t_minW = min(v6[lay], key=lambda t: (t[0], t[2]+t[3]))
        t_minB = min(v6[lay], key=lambda t: (t[1], t[4]+t[5]))
        t_maxL = max(v6[lay], key=lambda t: (t[2]+t[4], t[2], t[3]+t[5]))
        t_maxD = max(v6[lay], key=lambda t: (t[3]+t[5], t[3], t[2]+t[4]))
        t_maxBish = max(v6[lay], key=lambda t: (t[2]+t[3]+t[4]+t[5], t[2]+t[4]))
        for tag, (kW, kB, L, D, l, d) in [
            (f"{n_p}p_minW", t_minW),
            (f"{n_p}p_minB", t_minB),
            (f"{n_p}p_maxLl", t_maxL),
            (f"{n_p}p_maxDd", t_maxD),
            (f"{n_p}p_maxAllBish", t_maxBish),
        ]:
            # Construct minimal-Q/R/N inventory (all excess into N or Q or R)
            remW = kW - L - D - 5
            remB = kB - l - d - 4
            # Put all excess into N / n (so Q=2, R=2, r=1, q=1 are MINIMAL!)
            inv_minQR = Counter({'N': 1+remW, 'D': D, 'L': L, 'R': 2, 'Q': 2,
                                 'n': 2+remB, 'd': d, 'l': l, 'r': 1, 'q': 1})
            assert csp.is_valid_inv(inv_minQR, n_p, v6)
            cases.append((tag + "_minQR", n_p, inv_minQR))
            # Put all excess into Q / q (so N=1, R=2, n=2, r=1 are MINIMAL!)
            inv_minN = Counter({'N': 1, 'D': D, 'L': L, 'R': 2, 'Q': 2+remW,
                                'n': 2, 'd': d, 'l': l, 'r': 1, 'q': 1+remB})
            assert csp.is_valid_inv(inv_minN, n_p, v6)
            cases.append((tag + "_minNR", n_p, inv_minN))
    return cases

ext_invs = pick_valid_invs()
# Test shield swaps on EVERY extremal inventory across nasty shield combos!
nasty_shields = [
    (chess.QUEEN, chess.ROOK, chess.ROOK, chess.KNIGHT, chess.ROOK),   # g1=Q, g2=R, h2=R, g7=n, h7=r (uses ALL R=2 and Q=1 before a8!)
    (chess.QUEEN, chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.KNIGHT), # g1=Q, g2=N, h2=D, g7=n, h7=n (uses N=1, D=1, n=2!)
    (chess.ROOK, chess.BISHOP, chess.KNIGHT, chess.BISHOP, chess.BISHOP),  # g1=R, g2=L, h2=N, g7=d, h7=l
    (chess.QUEEN, chess.QUEEN, chess.QUEEN, chess.KNIGHT, chess.QUEEN),    # QQQ (only if Q >= 4!)
    (chess.ROOK, chess.ROOK, chess.BISHOP, chess.KNIGHT, chess.BISHOP),    # g1=R, g2=R, h2=D, g7=n, h7=l
]

max_opening_hm = 0
max_swap_hm = 0
max_clear_hm = 0
failures = []

for tag, n_p, inv in ext_invs:
    try:
        eng0 = csp.build_opening_for_inventory(inv, n_p)
        # Check max halfmove_clock during opening!
        tb = chess.Board()
        op_max_hm = 0
        for mv in eng0.b.move_stack:
            tb.push(mv)
            op_max_hm = max(op_max_hm, tb.halfmove_clock)
        max_opening_hm = max(max_opening_hm, op_max_hm)
        base_b = eng0.b.copy()
    except Exception as e:
        failures.append((tag, "OPENING", str(e)))
        print(f"  [FAIL OPENING] {tag} inv={dict(inv)}: {e}", flush=True)
        continue

    for sh in nasty_shields:
        tg1, tg2, th2, tg7, th7 = sh
        # Check if inventory can supply these shields BEFORE a7-a8=Q!
        needW = Counter([tg1, tg2, th2])
        # Note: tg2==BISHOP means L; th2==BISHOP means D; Q available before a8 is inv['Q']-1!
        if needW[chess.QUEEN] > inv['Q'] - 1: continue
        if needW[chess.ROOK] > inv['R']: continue
        if needW[chess.KNIGHT] > inv['N']: continue
        if (tg2 == chess.BISHOP and inv['L'] < 1) or (th2 == chess.BISHOP and inv['D'] < 1): continue
        needB = Counter([tg7, th7])
        if needB[chess.KNIGHT] > inv['n']: continue
        if needB[chess.ROOK] > inv['r']: continue
        if needB[chess.QUEEN] > inv['q']: continue

        try:
            eng = csp.OpeningEngine(base_b.copy())
            csp.swap_corner_shields_and_nh6(eng, tg1, tg2, th2, tg7, th7)
            sw_hm = eng.b.halfmove_clock
            max_swap_hm = max(max_swap_hm, sw_hm)

            eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.H6, chess.A2}
            clear_set = [chess.F1, chess.F8, chess.F7, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8]
            for _ in range(10):
                dirty = [sq for sq in clear_set if eng.b.piece_at(sq) is not None]
                if not dirty: break
                for sq in dirty:
                    if eng.b.piece_at(sq) is not None:
                        eng.evacuate(sq, avoid=eng.locked | set(clear_set))
            cl_hm = eng.b.halfmove_clock
            max_clear_hm = max(max_clear_hm, cl_hm)
            # Verify all clear_set are ACTUALLY empty!
            still_dirty = [chess.square_name(sq) for sq in clear_set if eng.b.piece_at(sq) is not None]
            if still_dirty:
                raise RuntimeError(f"clear_set not empty: {still_dirty}")
        except Exception as e:
            failures.append((tag, f"SHIELD_{sh}", str(e)))
            print(f"  [FAIL SHIELD/CLEAR] {tag} sh={sh} inv={dict(inv)}: {e}", flush=True)

print(f"\n  Test 3 Summary: max_opening_hm={max_opening_hm}, max_swap_hm={max_swap_hm}, max_clear_hm={max_clear_hm}, failures={len(failures)} ({time.time()-t0:.1f}s)")
