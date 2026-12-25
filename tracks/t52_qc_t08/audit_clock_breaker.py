"""
Try to BREAK SA-8's UNMODIFIED compile_sample_pgns.py on REAL counted valid boards from witnesses_v3/!
Specifically tests:
  1) Can we trigger halfmove_clock >= 150 during swap_corner_shields_and_nh6 + clear_set (before a2 moves)?
  2) Do REAL counted valid boards crash SA-8's unmodified compile_sample_pgns.compile_one_board()?
"""
import sys, random, time
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import chess
from collections import Counter, defaultdict
from pathlib import Path
import compile_sample_pgns as csp

t0 = time.time()
v6 = csp.build_valid_tables()

# Sweep 200 diverse valid 28p inventories (including high-bishop & all-5-shields-swapped!) through UNMODIFIED csp!
all_v6_28 = sorted(v6[0])
rng = random.Random(777)
sh_all5 = [
    (chess.QUEEN, chess.ROOK, chess.ROOK, chess.KNIGHT, chess.ROOK),
    (chess.QUEEN, chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.KNIGHT),
    (chess.QUEEN, chess.ROOK, chess.KNIGHT, chess.KNIGHT, chess.BISHOP),
    (chess.QUEEN, chess.QUEEN, chess.ROOK, chess.KNIGHT, chess.ROOK),
    (chess.QUEEN, chess.KNIGHT, chess.ROOK, chess.KNIGHT, chess.BISHOP),
]
max_hm = 0
max_hm_info = None
hits_75 = []
crashes = Counter()
crash_examples = {}
tested = 0

# Prioritize high-bishop and extreme kW/kB tuples
cands = sorted(all_v6_28, key=lambda t: -(t[2]+t[4] + t[3]+t[5]))[:40] + rng.sample(all_v6_28, 40)
for (kW, kB, L, D, l, d) in cands:
    remW = kW - L - D - 5; remB = kB - l - d - 4
    inv = Counter({'N': 1 + remW // 2, 'D': D, 'L': L, 'R': 2, 'Q': 2 + (remW - remW // 2),
                   'n': 2 + remB // 2, 'd': d, 'l': l, 'r': 1, 'q': 1 + (remB - remB // 2)})
    assert csp.is_valid_inv(inv, 28, v6)
    try:
        eng0 = csp.build_opening_for_inventory(inv, 28)
    except Exception as e:
        key = f"OPENING:{type(e).__name__}:{str(e)[:60]}"
        crashes[key] += 1
        crash_examples.setdefault(key, (dict(inv), None))
        continue
    base_b = eng0.b.copy()
    for sh in sh_all5:
        tg1, tg2, th2, tg7, th7 = sh
        nw = Counter([tg1, tg2, th2])
        if nw[chess.QUEEN] > inv['Q'] - 1 or nw[chess.ROOK] > inv['R'] or nw[chess.KNIGHT] > inv['N']: continue
        nb = Counter([tg7, th7])
        if nb[chess.KNIGHT] > inv['n'] or nb[chess.ROOK] > inv['r'] or nb[chess.QUEEN] > inv['q']: continue
        tested += 1
        try:
            eng = csp.OpeningEngine(base_b.copy())
            csp.swap_corner_shields_and_nh6(eng, tg1, tg2, th2, tg7, th7)
            eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.H6, chess.A2}
            clear_set = [chess.F1, chess.F8, chess.F7, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8]
            for _ in range(10):
                dirty = [sq for sq in clear_set if eng.b.piece_at(sq) is not None]
                if not dirty: break
                for sq in dirty:
                    if eng.b.piece_at(sq) is not None: eng.evacuate(sq, avoid=eng.locked | set(clear_set))
            hm = eng.b.halfmove_clock
            if hm > max_hm:
                max_hm = hm; max_hm_info = (dict(inv), sh)
            if hm >= 140:
                print(f"  [HIGH HM={hm}] inv={dict(inv)} sh={sh}", flush=True)
        except Exception as e:
            msg = str(e)
            if "75-move" in msg:
                hits_75.append((dict(inv), sh, msg))
                print(f"  [75-MOVE HIT!] inv={dict(inv)} sh={sh}: {msg}", flush=True)
            key = f"SHIELD:{type(e).__name__}:{msg[:70]}"
            crashes[key] += 1
            crash_examples.setdefault(key, (dict(inv), sh))

print(f"\n=== UNMODIFIED compile_sample_pgns.py STRESS RESULTS ({time.time()-t0:.1f}s) ===")
print(f"  Tested (inv, shield) pairs: {tested}")
print(f"  Max halfmove_clock BEFORE first a2 push: {max_hm} ({max_hm_info})")
print(f"  75-move hits during shield-swap/clear:   {len(hits_75)}")
print(f"  Crash breakdown:")
for k, v in crashes.most_common():
    print(f"    [{v:3d}x] {k} | ex={crash_examples[k]}")
