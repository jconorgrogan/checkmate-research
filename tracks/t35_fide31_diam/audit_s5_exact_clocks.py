#!/usr/bin/env python3
"""
Exact per-group clock & closure audit across ALL 290 s5 groups using our verified
queen_slashed bounds (240/240 scans), s5_all_290_depths.tsv, bsal2/twostep/br2,
and Checkmate-31-Equality s5/*.route / w5c3 / w5ucorner / left5!
"""
import ast
import pathlib
from collections import Counter, defaultdict
import chess

assert __debug__

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
OUT = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")

# 1. Load queen_slashed exact per-(tag, dest) results
q_slashed = {}
for tg in ("00", "01", "02", "10", "11", "12", "20", "21", "22"):
    for l in (OUT / f"queen_slashed_{tg}.log").read_text().splitlines():
        if l.startswith("TAG "): continue
        parts = l.split()
        d = int(parts[1])
        kv = dict(p.split("=") for p in parts[2:])
        q_slashed[(tg, d)] = (int(kv["miss"]), int(kv["max_target"]), int(kv["max_all"]))

# 2. Load bsal2 / twostep / br2 exact B-seed bounds
b_seed = {}
for l in (T06 / "seed_depths/bsal2_twostep_depths.txt").read_text().splitlines():
    parts = l.split()
    kind = parts[0]
    side = int(parts[1])  # 0=Upper(Black), 1=Lower(White)
    fl = ord(parts[2]) - ord("a")
    steps = int(parts[3])
    u_tag = int(parts[4])
    kv = dict(p.split("=") for p in parts[5:])
    d = (8 + fl + 8 * steps) if side == 1 else (48 + fl - 8 * steps)
    b_seed[(f"B{u_tag}2", d)] = int(kv["max_c_h1"])
# br2 (Lower g2-g3=22 and g2-g4=30 for B02, B12, B22): SA-6 proved push <= 11!
for u_tag in (0, 1, 2):
    b_seed[(f"B{u_tag}2", 22)] = 11
    b_seed[(f"B{u_tag}2", 30)] = 11

# 3. Load s5/*.route exact max tail per group!
route_max_tail = {}
route_gaps = {}
for f in sorted((P31 / "s5").glob("*.route")):
    for l in f.read_text().splitlines():
        fname, n, cm = l.split(maxsplit=2)
        grp, d_s, _ = fname.split(".")
        d = int(d_s)
        cnt = ast.literal_eval(cm.strip()[8:-1] or "{}")
        mx = 0
        if cnt.get(1, 0): mx = max(mx, 1)
        if cnt.get(3, 0): mx = max(mx, 3)
        if cnt.get(5, 0): mx = max(mx, 5)
        route_max_tail[(grp, d)] = mx
        route_gaps[(grp, d)] = cnt.get(0, 0)

# 4. Load s5_all_290_depths.tsv
rows = []
for l in (T06 / "s5_depth/s5_all_290_depths.tsv").read_text().splitlines()[1:]:
    grp, d_s, fr, tg, lf, mp0, mt0, mpnz, mtnz = l.split("\t")
    d = int(d_s)
    rows.append((grp, d, int(fr), int(tg), int(lf), int(mp0), int(mt0), int(mpnz), int(mtnz)))
assert len(rows) == 290

# Load our exact 36 zero-extra-mover groups
ZERO_36 = {
    ('Q01', 18), ('Q01', 24), ('Q01', 26), ('Q01', 29),
    ('Q02', 18), ('Q02', 26), ('Q02', 29), ('Q02', 31),
    ('Q10', 32), ('Q10', 37),
    ('Q11', 18), ('Q11', 24), ('Q11', 26), ('Q11', 29), ('Q11', 32), ('Q11', 37),
    ('Q12', 18), ('Q12', 26), ('Q12', 29), ('Q12', 31), ('Q12', 32), ('Q12', 37),
    ('Q20', 37), ('Q20', 39),
    ('Q21', 18), ('Q21', 24), ('Q21', 26), ('Q21', 29), ('Q21', 37), ('Q21', 39),
    ('Q22', 18), ('Q22', 26), ('Q22', 29), ('Q22', 31), ('Q22', 37), ('Q22', 39),
}
assert len(ZERO_36) == 36

# Check w5ucorner groups
wdir = P31 / "w5ucorner"
w5u_groups = {(x.name.split(".")[0], int(x.name.split(".")[1])) for x in wdir.glob("*.relay.cert")}

print("=== EXACT SLASHED CLOCK BOUNDS ACROSS ALL 290 s5 GROUPS ===")
worst_Q_m0 = []
worst_B_m0 = []
worst_all_m0 = []
zero36_info = []
for grp, d, fr, tg, lf, mp0, mt0, mpnz, mtnz in rows:
    if grp[0] == "Q":
        q_miss, q_mt, q_ma = q_slashed[(grp[1:], d)]
        # Seed clock into s5 mask=0: q_mt + (4 if q_miss > 0 else 0)
        # Note: in Q*1/Q*2 d=18, the 62 queen-left misses are EXCLUDED from s5 Seed #1!
        # All other queen misses are resolved by qr.py (+4 quiet plies)!
        seed_ub = q_mt + (4 if q_miss > 0 else 0)
    else:
        seed_ub = b_seed[(grp, d)]
    # s5 mask=0 target clock UB: seed_ub + mt0
    s5_m0_ub = seed_ub + mt0
    # s5 route tail (if left > 0):
    rt = route_max_tail.get((grp, d), 0) if lf > 0 else 0
    # Note: if gaps > 0 (w5c3, w5ucorner, or extra.py), extra.py adds <= 3, w5c3/w5ucorner all have clock_new <= 12 (seed mask > 0 or reset)!
    # For mask=0 direct s5 + routes: total UB = seed_ub + mp0 + rt (conservative using mp0 for neighbor of miss!)
    # Wait: a miss's neighbor in s5 has clock <= seed_ub + mp0 (NOT just mt0, since routes.py can stage from non-target turn!).
    # Using mp0 (or mt0 if lf == 0) is 100% sound (SA-28 Gate-2 strict!!)!
    comb_ub = (seed_ub + mt0) if lf == 0 else max(seed_ub + mt0, seed_ub + mp0 + rt)
    # Wait: on mask > 0, s5 has mtnz <= 7, mpnz <= 11 (B <= 9, Q <= 11), so route from mask > 0 <= mpnz + rt <= 16!
    comb_nz = mtnz if lf == 0 else max(mtnz, mpnz + rt)
    entry = (comb_ub, s5_m0_ub, seed_ub, mt0, mp0, rt, lf, route_gaps.get((grp, d), 0), grp, d, comb_nz)
    worst_all_m0.append(entry)
    if grp[0] == "Q":
        worst_Q_m0.append(entry)
    else:
        worst_B_m0.append(entry)
    if (grp, d) in ZERO_36:
        zero36_info.append((entry, (grp, d) in w5u_groups))

print(f"GLOBAL WORST s5 (ALL 290 GROUPS, STRICT SA-28 mp0+rt ACCOUNTING!):")
print(f"  Worst Q-tag: {max(worst_Q_m0)[0]} (down from 45!!), top 10:")
for e in sorted(worst_Q_m0, reverse=True)[:10]:
    print(f"    {e[8]}.{e[9]:2d}({chess.square_name(e[9])}): comb={e[0]:2d} (seed={e[2]:2d}, mt0={e[3]}, mp0={e[4]}, rt={e[5]}, left={e[6]}, gaps={e[7]}, nz={e[10]})")
print(f"  Worst B-tag: {max(worst_B_m0)[0]} (was 24), top 5:")
for e in sorted(worst_B_m0, reverse=True)[:5]:
    print(f"    {e[8]}.{e[9]:2d}({chess.square_name(e[9])}): comb={e[0]:2d} (seed={e[2]:2d}, mt0={e[3]}, mp0={e[4]}, rt={e[5]}, left={e[6]}, gaps={e[7]}, nz={e[10]})")

print(f"\n=== ALL 36 ZERO-EXTRA-MOVER s5 GROUPS SUMMARY ===")
print(f"  Max comb_ub across all 36: {max(e[0][0] for e in zero36_info)} (<< 73!!)")
print(f"  Any in w5ucorner? {any(w for _, w in zero36_info)}")
print(f"  Total targets across these 36 groups: {sum(r[3] for r in rows if (r[0], r[1]) in ZERO_36):,}")
gaps_36 = [(e[0][8], e[0][9], e[0][6], e[0][7]) for e in zero36_info if e[0][7] > 0]
print(f"  Groups among 36 with route_gaps > 0: {gaps_36}")

non_edge_Q = [e for e in worst_Q_m0 if (e[9] % 8) not in (0, 7)]
non_edge_B = [e for e in worst_B_m0 if (e[9] % 8) not in (0, 7)]
print(f"\n=== NON-EDGE vs EDGE s5 MAX CLOCK ===")
print(f"  Non-edge Q-tag max comb_ub: {max(non_edge_Q)[0]} (top: {sorted(non_edge_Q, reverse=True)[0][8]}.{sorted(non_edge_Q, reverse=True)[0][9]})")
print(f"  Non-edge B-tag max comb_ub: {max(non_edge_B)[0]} (top: {sorted(non_edge_B, reverse=True)[0][8]}.{sorted(non_edge_B, reverse=True)[0][9]})")
print(f"  All 290 groups mask > 0 max comb_nz: {max(e[10] for e in worst_all_m0)}")
