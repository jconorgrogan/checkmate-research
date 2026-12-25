#!/usr/bin/env python3
"""Inspect & zero-clock repair:
1. 36 `bc` cases in Checkmate-47/verify6.py
2. 18 length-7 `extra42` cases in Checkmate-47/verify6.py
3. 28 excess cases in Four-Diagonals/sol44/first.cert
4. 4,230 stationary Y-pawn cases in Checkmate-47/verify6.py
"""
import csv
import os
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__

BASE47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
BASE31EQ = BASE47 / "Checkmate-31-Equality"
BASEFD = BASE31EQ / "Checkmate-Four-Diagonals"
BASE3S = BASEFD / "Checkmate-Three-Steps"
BASE30 = BASE3S / "Checkmate-30-Proof"
BASE31P = BASE30 / "Checkmate-Layers/Checkmate-31-Proof"

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

# Load 1075 rows from pawn31/filter.log
rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1")
    b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))

bad_1075_keys = {(t, x, y, key(b)) for t, x, y, b in rows_1075}
holes_set = set()
for t, x, y, b in rows_1075:
    u = b.knights & b.occupied_co[0]
    v = b.knights & b.occupied_co[1]
    holes_set.add((t, x, y, u, v))

# Load covered 1-ply replies from pairs
covered_pairs = set()
for fn in ('a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'):
    for l in (BASE3S / "pairs" / fn).read_text().splitlines():
        w = l.split()
        if w and w[0].isdigit():
            covered_pairs.add((int(w[0]), w[1]))

# Check variants() as in mix.py
def step_keep_rights(b, m):
    if not b.is_legal(m) or b.is_capture(m):
        return None
    q = b.copy(stack=False)
    q.push(m)
    if q.castling_rights == b.castling_rights:
        return q
    return None

def types(b, x, y, m):
    if not b.is_capture(m):
        return None
    if b.piece_type_at(m.to_square) == chess.PAWN and m.to_square % 8 == y % 8 and b.turn == chess.BLACK:
        return 'officer'
    if b.piece_type_at(m.from_square) == chess.PAWN and b.turn == chess.WHITE and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
        return 'exchange'
    return None

# 1. Check 36 `bc` cases: are they ALREADY clock==0 seeds in bigger.cpp?!
bc_cases = []
stat_rows = []
for i, (t, x, y, b) in enumerate(rows_1075):
    for mm in b.legal_moves:
        if b.is_capture(mm):
            k = types(b, x, y, mm)
            if k == 'exchange' and y == 42:
                a = b.copy(stack=False); a.push(mm)
                bc_cases.append((i, t, x, y, a))
            continue
        q = step_keep_rights(b, mm)
        if not q or (i, mm.uci()) in covered_pairs:
            continue
        for n in q.generate_legal_captures():
            if types(q, x, y, n) == 'officer':
                if n.to_square < 16:
                    stat_rows.append((i, t, x, y, q, n, mm))

print(f"Found {len(bc_cases)} bc cases, {len(stat_rows)} stationary-from-rows cases")
# Test if each bc_case is a direct clock=0 seed of bigger.cpp!
# In bigger.cpp for X=49, Y=42: A=49, B=10, Z=17, flip=False.
# Seed condition for k=0 (turn=0=Black to move, which is `a.turn` after White plays c2xb3!):
# if (!flip): u!=X && v!=X && !jump(Z,4) && !bad.count({tag, X, Y, bit(u)|bit(Z), bit(v)})
def is_jump(a, b):
    return abs(a // 8 - b // 8) * abs(a % 8 - b % 8) == 2

bc_seed_clk = Counter()
for i, t, x, y, a in bc_cases:
    assert a.turn == chess.BLACK and x == 49 and y == 42
    u, = a.pieces(chess.KNIGHT, chess.BLACK)
    v, = a.pieces(chess.KNIGHT, chess.WHITE)
    A, B, Z = 49, 10, 17
    is_seed0 = (u != A and u != B and v != A and v != B and u != x and v != x and not is_jump(Z, 4)
                and (t, x, y, (1 << u) | (1 << Z), 1 << v) not in holes_set)
    # Wait: could it have been reached with clock==0 via an edge/f-pawn step? Only if we check bigger's dist!
    bc_seed_clk[is_seed0] += 1
    if not is_seed0:
        print(f"  Non-seed0 BC: i={i} t={t} u={chess.square_name(u)} v={chess.square_name(v)} fen={a.board_fen()}")
print(f"[1] 36 BC cases direct clock=0 seed status: {dict(bc_seed_clk)}")

# 2. Check the 28 excess cases in sol44/first.cert!
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

FORCED = {(r['rights'], r['normalized_board']) for r in csv.DictReader(open(BASEFD / "sol44/forced.csv"))}

excess28 = []
for l in (BASEFD / "sol44/first.cert").read_text().splitlines():
    if l.startswith('Counter'):
        continue
    branch, div, suf = (p.split() for p in l.split('|'))
    j = int(branch[0]); mv = branch[1]
    b0, s0, p0, tag = sol44_cases[j]
    m = chess.Move.from_uci(mv)
    c_orig = 0 if b0.piece_type_at(m.from_square) == chess.PAWN else 1
    # Check suffix clock
    bd = chess.Board(); bd.turn = bool(int(div[0])); bd.castling_rights = b0.castling_rights
    for u in div[1:]:
        bd.push_uci(u)
    for u in suf:
        bd.push_uci(u)
    if bd.halfmove_clock > c_orig:
        excess28.append((j, mv, tag, div, suf, c_orig, bd.halfmove_clock, b0, bd))

print(f"\n[2] sol44/first.cert excess cases: {len(excess28)}")
for item in excess28[:10]:
    j, mv, tag, div, suf, co, cn, b0, bd = item
    print(f"  j={j} tag={tag} orig_reply={mv} bound_last={div[-1]} suf={suf} c_orig={co} c_new={cn}")

# Can we repair ALL 28 excess cases in sol44/first.cert to c_new == 0?!
# Look at them: orig_reply is a PAWN move (`c_orig == 0`), and `div[-1]` was `orig_reply` followed by `suf = [capture, quiet]`!
# WAIT A SECOND! If we instead end on `orig_reply` (or capture) -> test simple reorder:
# Original: [opening_to_32p_bound] -> bound_push -> capture -> orig_reply (PAWN MOVE!)
# What if `suf` is `[orig_reply, capture]` or `[bound_push, orig_reply, capture]` or `[orig_reply]` LAST?!
repaired_28 = 0
for j, mv, tag, div, suf, co, cn, b0, bd in excess28:
    # Let's see what suf[0], suf[1] and div[-1] are!
    # Try: can we reach `bd` with a DIFFERENT 32p boundary (NOT in FORCED) where suf ends on a PAWN MOVE or CAPTURE (len 2 or 3 or 4)?
    # Even simpler: check if `div[:-1]` + `[suf[1]]` is a valid 32p boundary (not in FORCED) followed by `[suf[0], div[-1]]`!!
    b_pre = chess.Board(); b_pre.turn = bool(int(div[0])); b_pre.castling_rights = b0.castling_rights
    for u in div[1:-1]:
        b_pre.push_uci(u)
    # Try swapping div[-1] (the boundary push) with suf[1] (or trying all permutations of [div[-1], suf[0], suf[1]] where last is pawn/cap!)
    found = None
    # Wait: in first.cert, div[-1] is Black's pawn push (say a7a5), suf[0] is White's capture (f2g3), suf[1] is Black's move (b7b6)!
    # Wait: if suf[1] IS a pawn move (`b7b6`), why did `bd.halfmove_clock` equal 1?!
    # Let's check!
    cand_seqs = [
        [suf[1], suf[0], div[-1]],
        [div[-1], suf[1], suf[0]],
    ]
    for seq in cand_seqs:
        q = b_pre.copy(stack=False)
        ok = True
        for k_i, u in enumerate(seq):
            mm = chess.Move.from_uci(u)
            if not q.is_legal(mm):
                ok = False; break
            q.push(mm)
            if k_i == 0:
                norm = (tag, q.board_fen()) if q.turn else (tag[::-1], q.mirror().board_fen())
                if norm in FORCED or q.has_legal_en_passant():
                    ok = False; break
        if ok and key(q) == key(bd) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
            found = seq
            break
    if found:
        repaired_28 += 1
    else:
        print(f"  UNREPAIRED_SIMPLE: j={j} tag={tag} mv={mv} bound={div[-1]} suf={suf}")
print(f"[2] sol44/first.cert simple swap repaired: {repaired_28}/{len(excess28)}")

# 3. Inspect the 18 length-7 extra42 cases in Checkmate-47/verify6.py!
exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
late_rows = []
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split()
        t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        late_rows.append((t, x, y, d, dcd_late(t, x, y, d, r, u, v)))

# Check stationary from late too!
stat_late = []
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if types(b, x, y, m) == 'officer' and m.to_square < 16:
            stat_late.append((i + 2000, t, x, y, d, b, m))

print(f"\n[3] Stationary cases total: {len(stat_rows)} (from 1075) + {len(stat_late)} (from late) = {len(stat_rows) + len(stat_late)}")

# Inspect the 18 length-7 extra42 cases!
# Read fmiss or reproduce verify6 lines 78-94 using cold2 from audit_bigger!
print("\n[4] Inspecting extra42 length-7 cases directly...")
# Let's reproduce cold2 or check what extra42 length-7 looks like by checking f2-f4/f3-f4 in late_rows where x==53 and d==29!
cand_f53 = 0
for i, (t, x, y, d, b) in enumerate(late_rows):
    if b.turn or x != 53 or d != 29:
        continue
    for m in b.generate_legal_moves(from_mask=b.knights, to_mask=1 << 21):
        if b.is_capture(m):
            continue
        a = b.copy(stack=False); a.push(m)
        n = chess.Move(8 + y % 8, 21)
        if not a.is_legal(n):
            continue
        a.push(n)
        # Check if orig knight == 13 (f2)
        u_knights = list(a.pieces(chess.KNIGHT, chess.BLACK))
        if u_knights == [13]:
            cand_f53 += 1
            if cand_f53 <= 5:
                print(f"  f2-knight case: i={i} t={t} x={x} y={y} d={d} m={m.uci()} n={n.uci()} fen={a.fen()}")
print(f"  Total f2-knight candidates (d=29, orig=f2): {cand_f53}")
