"""
Exact rank-refined pawn-layout ceilings at 29p/8p and 28p/4p (castling allowed),
and exact surviving 6-blocked-file Capture-2 shapes at 27p/0-1p,
explicitly incorporating ALL 6-blocked-file Capture-2 shapes:
  - 54 single-triple (30p/13p) shapes (27 home + 45 E, union 54),
  - 40 two-triple (30p/14p) (3+3) shapes (32 home + 31 E, union 40; 376 rows in model4/starts),
  - All quadruple (30p/14p) (4) shapes (home R(Q(B)) + 48 rows in model4/starts), verified to have
    both neighbors empty and hence contribute 0 to 29p/8p, 28p/4p, and 27p/0-1p!
"""
from itertools import combinations
from collections import defaultdict, Counter
from functools import lru_cache
from pathlib import Path

assert __debug__, "Must run without -O!"

STARTS_FILE = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")
files = "abcdefgh"
fn = lambda s: "".join(files[i] for i in sorted(s))

# 1. Home 6-blocked-file shapes from R(Q(B)):
#    Capture 1: (x, y) in S = {(0,1), (5,4), (5,6), (7,6)} (J-reflections preserve file pairs).
S = {(0, 1), (5, 4), (5, 6), (7, 6)}
# Single-triple (13-locked) home shapes (27):
A = {(y, frozenset([x, z])) for x, y in S for z in range(8) if z not in (x, y)}
B = {(w, frozenset([x, y])) for x, y in S for w in range(8) if w != x and abs(w - y) == 1}
HOME_27 = A | B
assert len(HOME_27) == 27

# Two-triple (14-locked, 3+3) home shapes (32):
# Capture 2 is a pawn on Z != x,y capturing an officer onto W adjacent to Z with W != x,y.
HOME_33 = set()
for x, y in S:
    for z in range(8):
        if z in (x, y): continue
        for w in (z - 1, z + 1):
            if 0 <= w < 8 and w not in (x, y):
                HOME_33.add((frozenset([y, w]), frozenset([x, z])))
assert len(HOME_33) == 32

# Quadruple (14-locked, 4) home shapes: Capture 2 is Z -> y (Z adjacent to y, Z != x).
# Both neighbors of y are {x, Z} = the two holes! Verify 0 adjacent intact files!
HOME_4 = set()
for x, y in S:
    for z in (y - 1, y + 1):
        if 0 <= z < 8 and z != x:
            hs = frozenset([x, z])
            assert all((nb in hs) for nb in (y - 1, y + 1) if 0 <= nb < 8)
            HOME_4.add((y, hs))
assert len(HOME_4) == 3  # (b,ac), (e,df), (g,fh)

# Empty-4 and empty-6 sets from HOME_27 alone vs HOME_27 U HOME_33:
home_e4_13 = {hs | {t, w} for t, hs in HOME_27 for w in (t - 1, t + 1) if 0 <= w < 8 and w not in hs}
home_e4_33 = {hs | ts for ts, hs in HOME_33 if max(ts) == min(ts) + 1}
assert home_e4_33 <= home_e4_13, f"New home empty-4 from (3+3): {home_e4_33 - home_e4_13}"
home_e4 = home_e4_13 | home_e4_33

home_e6_13 = {e4 | {a, a + 1} for e4 in home_e4_13 for a in range(7) if a not in e4 and (a + 1) not in e4}
home_e6_33 = set()
for ts, hs in HOME_33:
    t1, t2 = sorted(ts)
    intact = set(range(8)) - hs - ts
    # Way A: break {t1, t2} (adjacent) + adjacent intact pair {a, a+1}
    if t2 == t1 + 1:
        for a in sorted(intact):
            if (a + 1) in intact:
                home_e6_33.add(hs | ts | {a, a + 1})
    # Way B: break {t1, w1} + {t2, w2} with disjoint adjacent intact files w1 != w2
    for w1 in (t1 - 1, t1 + 1):
        if w1 not in intact: continue
        for w2 in (t2 - 1, t2 + 1):
            if w2 not in intact or w2 == w1: continue
            home_e6_33.add(hs | ts | {w1, w2})
assert home_e6_33 <= home_e6_13, f"New home empty-6 from (3+3): {home_e6_33 - home_e6_13}"
home_e6 = home_e6_13 | home_e6_33

@lru_cache(None)
def pair_mask(s):
    """Bitmask over the 15 ordered pairs (i < j in 0..5) reachable by advancing White up & Black down from s."""
    assert len(s) == 6
    w0 = s.index('1')
    b0 = s.index('2')
    assert w0 < b0 and s.count('1') == 1 and s.count('2') == 1
    m = 0
    for idx, (wi, bi) in enumerate(combinations(range(6), 2)):
        if wi >= w0 and bi <= b0:
            m |= (1 << idx)
    return m

@lru_cache(None)
def box_union_size(boxes):
    if not boxes:
        return 0
    if () in boxes:
        return 1
    groups = Counter(frozenset(row[1:] for row in boxes if row[0] & (1 << j)) for j in range(15))
    return sum(mult * box_union_size(G) for G, mult in groups.items())

# 2. Scan EVERY <=6-blocked-file row of model4/starts (n == '2')!
e4_boxes_13 = defaultdict(set)
e4_boxes_all = defaultdict(set)
e6_boxes_13 = defaultdict(set)
e6_boxes_all = defaultdict(set)
shapes_E_13 = set()
shapes_E_33 = set()
rows_12 = rows_13 = rows_33 = rows_4 = 0

for line in STARTS_FILE.read_text().splitlines():
    n, w = line.split()
    if n != '2':
        continue
    assert len(w) == 48
    words = [w[i:i+6] for i in range(0, 48, 6)]
    locked = tuple(s.replace('0', '') if ('1' in s and '2' in s) else '' for s in words)
    assert all(not s or (s[0] == '1' and s[-1] == '2') for s in locked)
    nb = sum(1 for s in locked if s)
    if nb > 6:
        continue
    assert nb == 6
    lp = sum(map(len, locked))
    hs = frozenset(i for i, s in enumerate(locked) if not s)
    if lp == 12:
        # 12-locked rows (all 268 closed by Checkmate-47 + Mirror-Proof + Part 1 3rd-capture audit)
        assert sorted(map(len, locked)) == [0, 0, 2, 2, 2, 2, 2, 2]
        rows_12 += 1
    elif lp == 13:
        assert sorted(map(len, locked)) == [0, 0, 2, 2, 2, 2, 2, 3]
        rows_13 += 1
        t = next(i for i, s in enumerate(locked) if len(s) == 3)
        shapes_E_13.add((t, hs))
        for nb_f in (t - 1, t + 1):
            if 0 <= nb_f < 8 and nb_f not in hs:
                e4 = hs | {t, nb_f}
                rem4 = [i for i in range(8) if i not in e4]
                box4 = tuple(pair_mask(words[i]) for i in rem4)
                e4_boxes_13[e4].add(box4)
                e4_boxes_all[e4].add(box4)
                for a in rem4:
                    if (a + 1) in rem4:
                        e6 = e4 | {a, a + 1}
                        rem2 = [i for i in range(8) if i not in e6]
                        box2 = tuple(pair_mask(words[i]) for i in rem2)
                        e6_boxes_13[e6].add(box2)
                        e6_boxes_all[e6].add(box2)
    elif lp == 14:
        lens = sorted(map(len, locked))
        if lens == [0, 0, 2, 2, 2, 2, 3, 3]:
            rows_33 += 1
            ts = frozenset(i for i, s in enumerate(locked) if len(s) == 3)
            shapes_E_33.add((ts, hs))
            t1, t2 = sorted(ts)
            intact = set(range(8)) - hs - ts
            # Way A: adjacent triples break simultaneously -> 29p/8p and 28p/4p
            if t2 == t1 + 1:
                e4 = hs | ts
                rem4 = [i for i in range(8) if i not in e4]
                box4 = tuple(pair_mask(words[i]) for i in rem4)
                e4_boxes_all[e4].add(box4)
                for a in rem4:
                    if (a + 1) in rem4:
                        e6 = e4 | {a, a + 1}
                        rem2 = [i for i in range(8) if i not in e6]
                        e6_boxes_all[e6].add(tuple(pair_mask(words[i]) for i in rem2))
            # Way B: triples break separately with disjoint adjacent intact files -> 28p/4p
            for w1 in (t1 - 1, t1 + 1):
                if w1 not in intact: continue
                for w2 in (t2 - 1, t2 + 1):
                    if w2 not in intact or w2 == w1: continue
                    e6 = hs | ts | {w1, w2}
                    rem2 = [i for i in range(8) if i not in e6]
                    e6_boxes_all[e6].add(tuple(pair_mask(words[i]) for i in rem2))
        elif lens == [0, 0, 2, 2, 2, 2, 2, 4]:
            rows_4 += 1
            q = next(i for i, s in enumerate(locked) if len(s) == 4)
            # Verify balanced '1122' AND both neighbors already in hs!
            assert locked[q] == '1122'
            assert all((nb_f in hs) for nb_f in (q - 1, q + 1) if 0 <= nb_f < 8)
        else:
            raise AssertionError(f"Unexpected 14-locked signature: {locked}")
    else:
        raise AssertionError(f"Unexpected <=6-blocked row: {locked}")

assert (rows_12, rows_13, rows_33, rows_4) == (268, 1916, 376, 48)
assert len(shapes_E_13) == 45 and len(shapes_E_13 | HOME_27) == 54
assert len(shapes_E_33) == 31 and len(shapes_E_33 | HOME_33) == 40

# 3. Verify +0 impact of ALL 14-locked (3+3) and (4) shapes on 29p/8p and 28p/4p!
all_e4_13 = home_e4_13 | set(e4_boxes_13.keys())
all_e4 = home_e4 | set(e4_boxes_all.keys())
assert all_e4 == all_e4_13 and len(all_e4) == 20

total_29p_13 = total_29p_all = 0
print(f"Total surviving empty-4 sets at 29p/8p: {len(all_e4)} / 70 (home={len(home_e4)}, E-only={len(all_e4 - home_e4)})")
for e4 in sorted(all_e4, key=fn):
    if e4 in home_e4:
        c13 = c_all = 15 ** 4
        tag = "home"
    else:
        c13 = box_union_size(frozenset(e4_boxes_13[e4]))
        c_all = box_union_size(frozenset(e4_boxes_all[e4]))
        assert c_all == c13, f"Rank box change at {fn(e4)}: {c13} -> {c_all}"
        tag = "E-only"
    total_29p_13 += c13
    total_29p_all += c_all
    print(f"  29p/8p {fn(e4)}: {c_all:>6,} ({tag}, delta_from_14locked=+{c_all - c13})")
assert total_29p_all == total_29p_13 == 1008075
print(f"=> EXACT RANK-REFINED 29p/8p CEILING (incl. ALL 14-locked shapes) = {total_29p_all:,} (+0 from 14-locked; -33.47% vs 1,515,150)")

all_e6_13 = home_e6_13 | set(e6_boxes_13.keys())
all_e6 = home_e6 | set(e6_boxes_all.keys())
assert all_e6 == all_e6_13 and len(all_e6) == 22

total_28p_13 = total_28p_all = 0
print(f"\nTotal surviving empty-6 sets at 28p/4p: {len(all_e6)} / 28 (home={len(home_e6)}, E-only={len(all_e6 - home_e6)})")
for e6 in sorted(all_e6, key=fn):
    rem_name = "".join(files[i] for i in range(8) if i not in e6)
    if e6 in home_e6:
        c13 = c_all = 15 ** 2
        tag = "home"
    else:
        c13 = box_union_size(frozenset(e6_boxes_13[e6]))
        c_all = box_union_size(frozenset(e6_boxes_all[e6]))
        assert c_all == c13, f"Rank box change at {fn(e6)}: {c13} -> {c_all}"
        tag = "E-only"
    total_28p_13 += c13
    total_28p_all += c_all
    if tag == "E-only":
        print(f"  28p/4p {fn(e6)} (rem={rem_name}): {c_all:>3} ({tag}, delta_from_14locked=+{c_all - c13})")
assert total_28p_all == total_28p_13 == 4950
print(f"=> EXACT RANK-REFINED 28p/4p CEILING (incl. ALL 14-locked shapes) = {total_28p_all:,} (+0 from 14-locked; -4.35% vs 5,175)")

# 4. Exact surviving 6-blocked-file Capture-2 shapes reaching 27p/0-1p:
all_54 = HOME_27 | shapes_E_13
all_40 = HOME_33 | shapes_E_33

s27_13 = []
for t, hs in sorted(all_54, key=lambda p: (p[0], sorted(p[1]))):
    ok = False
    for w in (t - 1, t + 1):
        if 0 <= w < 8 and w not in hs:
            rem = sorted(set(range(8)) - (hs | {t, w}))
            if rem[1] == rem[0] + 1 and rem[3] == rem[2] + 1:
                ok = True
    if ok:
        s27_13.append((files[t], fn(hs)))

s27_33_home = set()
s27_33_E = set()
s27_33_wayA = set()
s27_33_wayB = set()
for ts, hs in all_40:
    t1, t2 = sorted(ts)
    intact = set(range(8)) - hs - ts
    okA = (t2 == t1 + 1) and (lambda r: r[1] == r[0] + 1 and r[3] == r[2] + 1)(sorted(intact))
    okB = any(
        (lambda r: r[1] == r[0] + 1)(sorted(intact - {w1, w2}))
        for w1 in (t1 - 1, t1 + 1) if w1 in intact
        for w2 in (t2 - 1, t2 + 1) if w2 in intact and w2 != w1
    )
    if okA: s27_33_wayA.add((fn(hs), fn(ts)))
    if okB: s27_33_wayB.add((fn(hs), fn(ts)))
    if okA or okB:
        if (ts, hs) in HOME_33: s27_33_home.add((fn(hs), fn(ts)))
        if (ts, hs) in shapes_E_33: s27_33_E.add((fn(hs), fn(ts)))

s27_33 = sorted(s27_33_wayA | s27_33_wayB)
assert len(s27_13) == 20 and len(s27_33) == 15
assert len(s27_33_home) == 14 and len(s27_33_E) == 11
print(f"\nExact 6-blocked-file Capture-2 shapes reaching 27p/0-1p: {len(s27_13) + len(s27_33)} total")
print(f"  Single-triple (30p/13p): {len(s27_13)} / 54 -> {s27_13}")
print(f"  Two-triple (30p/14p, 3+3): {len(s27_33)} / 40 (home={len(s27_33_home)}, E={len(s27_33_E)}, WayA={len(s27_33_wayA)}, WayB_only={len(s27_33_wayB - s27_33_wayA)}) -> {s27_33}")
print(f"  Quadruple (30p/14p, 4): 0 (all have both neighbors already empty)")
print("[OK] ALL ASSERTIONS PASSED!")
