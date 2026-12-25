"""SA-24 Cold Adversarial Audit Part 4:
1. Measure EXACT impact of removing the 168 INVALID s5_fc PxN rows from i_postd_599_s5.cert
   on bdd_branchI_L2b and bdd_L2b_sa7_full (recomputing TDDs cleanly via our -UNDEBUG binary!).
2. Check if bdd_L1_all / bdd_branchI_L1 missed ANY pawn words from w5ucorner / w5c3 / wave4/bishop.
3. Inspect the 16 surviving 13-pawn shapes in bdd_L2b_sa7_full and explain why exact TDD = 455,625,000.
4. Independently verify Branch II pr.validate_start & Branch III-postD stat_remove (no pawn capturer).
5. Check `real83_replies.txt` vs the 83 real I-preD O×N positions from audit2.
"""
import os
import sys
import ast
import subprocess
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T24 = Path('/Users/computer/checkmate-work/tracks/t24_qc_t07')
BIN_TDD = T24 / 'bin/exact_pawn_bounds'
BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
S5_DIR = EQ31 / 's5'
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

H = [56, 63, 0, 7]
P5 = [1, 5, 25, 125]

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def add_sym(s, b):
    s.add(word48(b))
    s.add(word48(b.mirror()))

def recount_tdd(path):
    with path.open() as f:
        n_vars, nodes, n_roots = map(int, next(f).split())
        assert n_vars == 48 and n_roots == 1
        values = [0, 1]
        depth = [48, 48]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
        *_, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
    val = values[root]
    hist = [(val >> (80 * p)) & ((1 << 80) - 1) for p in range(17)]
    assert (val >> (80 * 17)) == 0
    return nodes, sum(hist), hist

def run_tdd(words, name):
    txt = T24 / f"{name}.txt"
    tdd = T24 / f"{name}.tdd"
    txt.write_text('\n'.join(sorted(words)) + '\n')
    with txt.open('rb') as fin:
        p = subprocess.run([str(BIN_TDD), str(tdd)], stdin=fin, capture_output=True, text=True, check=True)
    nodes, total, hist = recount_tdd(tdd)
    return nodes, total, hist

print("=== 1. EXACT IMPACT OF 168 BOGUS s5_fc PxN CERTS ON TDD BOUNDS ===")
# Identify the exact 151 VALID certs vs 168 INVALID certs in i_postd_599_s5.cert
valid_certs = set()
invalid_certs = set()
for l in (T07 / 'i_postd_599_s5.cert').read_text().splitlines():
    fen, meta, sline, mvs = l.split(' | ')
    st, sd, sr, su, sv = sline.split()
    sd, sr = int(sd), int(sr)
    s = (8 if sd < 32 else 48) + sd % 8
    bad_edge = any((H[j] ^ 8) == s and ((sr // P5[j]) % 5) < 2 for j in range(4))
    if bad_edge:
        invalid_certs.add(fen)
    else:
        valid_certs.add(fen)
print(f"Cert split: valid={len(valid_certs)}, invalid={len(invalid_certs)}")
assert len(valid_certs) == 151 and len(invalid_certs) == 168

# Words of the 168 invalid certs (with mirrors)
invalid_words = set()
for fen in invalid_certs:
    add_sym(invalid_words, c.Board(fen + ' 0 1'))

orig_bI_L2b = set((T07 / 'bdd_branchI_L2b.txt').read_text().splitlines())
orig_L2b = set((T07 / 'bdd_L2b_sa7_full.txt').read_text().splitlines())
new_in_bI = invalid_words - orig_bI_L2b
new_in_L2b = invalid_words - orig_L2b
print(f"Invalid 168 PxN pawn words (with mirrors): {len(invalid_words)}")
print(f"  Missing from bdd_branchI_L2b.txt: {len(new_in_bI)}")
print(f"  Missing from bdd_L2b_sa7_full.txt: {len(new_in_L2b)}")

for label, wset in [
    ('fixed_branchI_L2b', orig_bI_L2b | invalid_words),
    ('fixed_L2b_sa7_full', orig_L2b | invalid_words),
]:
    nodes, total, hist = run_tdd(wset, label)
    print(f"  {label:20s}: nodes={nodes:5d} total={total:15,d} | 13p={hist[13]:13,d} | 14p={hist[14]:14,d} | 15p={hist[15]:15,d} | 16p={hist[16]:15,d}")

print("\n=== 2. CHECK IF bdd_L1_all / bdd_branchI_L1 MISSED ANY w5ucorner / w5c3 / wave4/bishop WORDS ===")
extra_l1_words = set()
# w5ucorner
for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
    prefix = revf.name[:-len('.reverse.cert')]
    expanded = set()
    for g in ('reverse', 'relay'):
        for r in (EQ31 / 'w5ucorner' / f'{prefix}.{g}.cert').read_text().splitlines():
            line, second, *_ = ast.literal_eval(r)
            if second is not None: expanded.add(line)
    for line in sorted(expanded):
        b = parse5(line); b.push_uci(line.split()[5])
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights == b.castling_rights:
                add_sym(extra_l1_words, a)
# w5c3
paired_c3 = {(p, path) for p, path, *_ in map(ast.literal_eval, (EQ31 / 'w5c3/joins.cert').read_text().splitlines())}
def walk_c3(parent, b, path):
    for m in b.generate_legal_captures():
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights == b.castling_rights: add_sym(extra_l1_words, a)
    for m in b.legal_moves:
        if b.is_capture(m): continue
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights != b.castling_rights and not b.is_castling(m): continue
        child = path + (m.uci(),)
        if (parent, child) in paired_c3: continue
        if a.is_check() and not a.is_checkmate():
            has_q = any(not a.is_capture(n) and (lambda q: (q.push(n), q.castling_rights == a.castling_rights)[1])(a.copy(stack=False)) for n in a.legal_moves)
            if not has_q:
                for n in a.generate_legal_captures():
                    q = a.copy(stack=False); q.push(n)
                    if q.castling_rights == a.castling_rights: add_sym(extra_l1_words, q)
                continue
        walk_c3(parent, a, child)
for tag in ('Q02', 'Q12', 'Q22'):
    for l in (S5_DIR / f'{tag}.18.out.gap').read_text().splitlines():
        w = l.split(); p = ' '.join(w[:5]); path = (w[5],)
        if (p, path) in paired_c3: continue
        a = parse5(l); a.push_uci(w[5])
        walk_c3(p, a, path)
# wave4/bishop
wb_dir = FD / 'wave4/bishop'
PAWN_HOME = (48, 55, 53, 8, 15, 13)
ROOK_POS = ((56, 57, 48), (63, 62, 55), (0, 1, 8))
def wb_board(mask, rooks, spent, u1, u2, v1, v2):
    b = c.Board(); b.castling_rights = c.BB_H1; b.turn = c.WHITE
    for sq in (57, 62, 1, 6, 56, 63, 0): b.remove_piece_at(sq)
    for j, sq in enumerate(PAWN_HOME):
        if (mask | 4) & (1 << j):
            p = b.remove_piece_at(sq); b.set_piece_at(sq + (8 if j >= 3 else -8), p)
    for j, squares in enumerate(ROOK_POS):
        b.set_piece_at(squares[rooks % 3], c.Piece(c.ROOK, j == 2)); rooks //= 3
    if spent: b.remove_piece_at(c.F1)
    for j, sq in enumerate((u1, u2, v1, v2)): b.set_piece_at(sq, c.Piece(c.KNIGHT, j >= 2))
    return b
fixed_set = {tuple(map(int, l.split()[:8])) for l in (wb_dir / 'fixed.cert').read_text().splitlines()}
for l in (wb_dir / 'export_59.err').read_text().splitlines():
    toks = l.split()
    if not toks or toks[0] != 'miss': continue
    ns = tuple(map(int, toks[1:]))
    if ns[2] != 1 or ns in fixed_set: continue
    b = wb_board(*ns[:-1])
    for m in b.generate_legal_captures():
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights == b.castling_rights: add_sym(extra_l1_words, a)

orig_bI_L1 = set((T07 / 'bdd_branchI_L1.txt').read_text().splitlines())
orig_L1 = set((T07 / 'bdd_L1_all.txt').read_text().splitlines())
miss_bI_L1 = extra_l1_words - orig_bI_L1
miss_L1 = extra_l1_words - orig_L1
print(f"Extra w5uc/w5c3/w4b words: total={len(extra_l1_words)}, missing_from_branchI_L1={len(miss_bI_L1)}, missing_from_L1_all={len(miss_L1)}")
if miss_bI_L1 or miss_L1:
    for label, wset in [
        ('fixed_branchI_L1', orig_bI_L1 | extra_l1_words),
        ('fixed_L1_all', orig_L1 | extra_l1_words),
    ]:
        nodes, total, hist = run_tdd(wset, label)
        print(f"  {label:20s}: nodes={nodes:5d} total={total:15,d} | 13p={hist[13]:13,d} | 14p={hist[14]:14,d} | 15p={hist[15]:15,d} | 16p={hist[16]:15,d}")

print("\n=== 3. INSPECT THE 16 SURVIVING 13-PAWN SHAPES IN L2b ===")
# Compute exact layout count per (triple, holes) shape using the exact options() method from audit13.py!
from itertools import combinations
from math import prod
from collections import defaultdict

def options(s):
    white = tuple(i for i, ch in enumerate(s) if ch == '1')
    black = tuple(i for i, ch in enumerate(s) if ch == '2')
    if not white or not black: return '', frozenset([()])
    if max(white) >= min(black):
        # Some pawn can pass/promote! Keep ONLY locked subset:
        mb = max(black); mw = min(white)
        lw = tuple(i for i in white if i < mb)
        lb = tuple(i for i in black if i > mw)
        if not lw or not lb: return '', frozenset([()])
        white, black = lw, lb
    opts = frozenset(
        (x, y)
        for x in combinations(range(6), len(white)) if min(i - j for i, j in zip(x, white)) >= 0
        for y in combinations(range(6), len(black)) if max(i - j for i, j in zip(y, black)) <= 0 and max(x) < min(y)
    )
    return '1' * len(white) + '2' * len(black), opts

by_word = defaultdict(set)
for w in orig_L2b:
    f, box = zip(*(options(w[i:i+6]) for i in range(0, 48, 6)))
    if len(''.join(f)) == 13:
        by_word[f].add(box)

FILES = 'abcdefgh'
shape_totals = Counter()
for f, boxes in sorted(by_word.items()):
    terms = Counter()
    for box in boxes:
        add = Counter({box: 1})
        for prev, k in terms.items():
            if k:
                add[tuple(a & b for a, b in zip(prev, box))] -= k
        terms.update(add)
    cnt = sum(k * prod(map(len, box)) for box, k in terms.items())
    t = next(i for i, s in enumerate(f) if len(s) == 3)
    holes = tuple(i for i, s in enumerate(f) if not s)
    shape_totals[(t, holes)] += cnt
    print(f"  triple={FILES[t]}({f[t]}), holes={FILES[holes[0]]}{FILES[holes[1]]}: {cnt:12,d}")

print(f"Distinct (triple, holes) shapes: {len(shape_totals)}, sum={sum(shape_totals.values()):,d}")
for (t, holes), cnt in sorted(shape_totals.items()):
    print(f"  SHAPE triple={FILES[t]}, holes={FILES[holes[0]]}{FILES[holes[1]]}: {cnt:12,d} ({cnt/30375000:.4f} full shapes)")

print("\n=== 4. CHECK real83_replies.txt ===")
r83_lines = (T07 / 'real83_replies.txt').read_text().splitlines()
print(f"real83_replies.txt lines: {len(r83_lines)}")
# Check if all 1145 lines in real83_replies.txt are 1-ply quiet replies of the 83 real I-preD O×N positions!
print("First 3 lines:", r83_lines[:3])
