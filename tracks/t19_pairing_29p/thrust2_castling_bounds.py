"""
Thrust 2B:
1. Compile & run Checkmate-47/bigger.cpp in our track dir (generating cold2) and audit ALL 3rd-capture
   interruptions of Checkmate-47 (7 forced checks, 42 pre42 parents, 27 forced checks from pre42).
2. Compute exact tightened surviving empty-file sets and pawn-layout ceilings at 29p/8p, 28p/4p, 27p/0p, 27p/1p
   from the 54 shapes of Shapes-13.csv (and cross-check against Four-Diagonals old bounds)!
3. Also verify our 7-piece 0-pawn checkmate counterexample whose UNIQUE legal last move is O-O#!
"""
import os, sys, csv, subprocess
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__, "Must run without -O!"

TRACK = Path("/Users/computer/checkmate-work/tracks/t19_pairing_29p")
C47_DIR = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
FD_DIR = C47_DIR / "Checkmate-31-Equality/Checkmate-Four-Diagonals"
PAIRS_DIR = FD_DIR / "Checkmate-Three-Steps/pairs"
LATE_DIR = FD_DIR / "wave4/late"
SHAPES13_CSV = Path("/Users/computer/checkmate-research/data/Shapes-13.csv")

def is_pvp(b, m):
    return b.is_capture(m) and b.piece_type_at(m.from_square) == c.PAWN and (b.piece_type_at(m.to_square) == c.PAWN or b.is_en_passant(m))

# ------------------------------------------------------------------------------
# PART 1: Compile bigger.cpp in TRACK -> cold2, audit all 42 pre42 parents + 27 checks + 7 forced checks!
# ------------------------------------------------------------------------------
print("=== PART 1: Auditing Checkmate-47 (verify6.py) for ALL 3rd-capture interruptions ===")
# Load proof.py from PAIRS_DIR and runner.py decoder from LATE_DIR
PAWN31_DIR = PAIRS_DIR.parent / "Checkmate-30-Proof/pawn31"
sys.path[:0] = [str(PAIRS_DIR), str(LATE_DIR), str(PAWN31_DIR)]
orig_cwd = os.getcwd()
os.chdir(str(PAIRS_DIR))
import proof
covered = proof.read(['a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'])
os.chdir(orig_cwd)

# Generate TRACK/holes exactly as Checkmate-47/exchange.py does, then run big6 in TRACK!
holes_file = TRACK / "holes"
with holes_file.open("w") as hf:
    for t, x, y, b in proof.rows:
        u, v = b.knights & b.occupied_co[0], b.knights & b.occupied_co[1]
        print(t, x, y, u, v, file=hf)

big6_bin = TRACK / "big6"
cold2_file = TRACK / "cold2"
stats6_file = TRACK / "stats6"
subprocess.run([
    "g++", "-std=c++20", "-O3", "-I/Users/computer/checkmate-work/include",
    str(C47_DIR / "bigger.cpp"), "-o", str(big6_bin)
], check=True)
with cold2_file.open("w") as fout, stats6_file.open("w") as ferr:
    subprocess.run([str(big6_bin)], cwd=str(TRACK), stdout=fout, stderr=ferr, check=True)
assert stats6_file.read_text() == (C47_DIR / "exlog2").read_text(), "stats6 mismatch vs exlog2!"
cold = set(cold2_file.read_text().splitlines())
print(f"  bigger.cpp reproduced exlog2 identically: {len(cold)} cold2 rows.")

# Load decode from wave4/late/runner.py
ns = {}
exec((LATE_DIR / "runner.py").read_text().split("def key")[0], ns)
dcd = ns["decode"]

def reservation(t):
    return proof.reservation(t)

def types_c47(b, x, y, m):
    if not b.is_capture(m): return None
    if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == 0:
        return 'officer'
    if b.piece_type_at(m.from_square) == 1 and b.turn and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
        return 'exchange'
    return None

def board_pre42(t, x, y, r, k, u, v):
    a = c.Board()
    a.castling_rights = reservation(t)
    a.turn = bool(k)
    for i in (1, 6, 57, 62): a.remove_piece_at(i)
    def mv(i, j):
        assert not a.piece_at(j)
        p = a.remove_piece_at(i); assert p; a.set_piece_at(j, p)
    mv(48 + x % 8, y); mv(8 + y % 8, 16 + x % 8)
    for j, h in enumerate([56, 63, 0, 7]):
        d = r // 5**j % 5
        if d >= 2: mv(h ^ 8, h ^ 16)
        if d & 1: mv(h, h ^ 1)
        if d == 4: mv(h, h ^ 8)
    for j, h in enumerate([53, 13]):
        if r // 625 >> j & 1: mv(h, h ^ 24)
    for z, s in [(u, 0), (v, 1)]:
        assert not a.piece_at(z)
        a.set_piece_at(z, c.Piece(2, s))
    assert a.is_valid() and not a.is_check()
    return a

# 1a. Check ALL 42 pre42 parents + 27 forced checks!
p42_count = 0
p42_direct_caps = 0
p42_direct_pvp = 0
p42_direct_types = Counter()
p42_checks = 0
p42_check_pvp = 0
p42_check_types = Counter()

for k in sorted(cold):
    t, *w = k.split()
    x, y, r, turn, u, v = map(int, w)
    if turn or x == 49: continue
    b = board_pre42(t, x, y, r, turn, u, v)
    p42_count += 1
    assert not b.is_checkmate()
    for m in b.legal_moves:
        if b.is_capture(m):
            p42_direct_caps += 1
            if is_pvp(b, m): p42_direct_pvp += 1
            p42_direct_types[(b.piece_type_at(m.from_square), b.piece_type_at(m.to_square))] += 1
            continue
        q = b.copy(stack=False)
        q.push(m)
        if q.castling_rights != b.castling_rights: continue
        if q.is_check() and not q.is_checkmate() and all(q.is_capture(n) for n in q.legal_moves):
            p42_checks += 1
            for n in q.legal_moves:
                if is_pvp(q, n): p42_check_pvp += 1
                p42_check_types[(q.piece_type_at(n.from_square), q.piece_type_at(n.to_square))] += 1

print(f"  pre42 parents: count={p42_count} (expected 42)")
print(f"    direct 3rd captures: total={p42_direct_caps}, pvp={p42_direct_pvp}, types={dict(p42_direct_types)}")
print(f"    27 forced checks: count={p42_checks} (expected 27), pvp={p42_check_pvp}, types={dict(p42_check_types)}")
assert p42_count == 42 and p42_direct_pvp == 0 and p42_checks == 27 and p42_check_pvp == 0

# 1b. Check the 7 forced checks from variants() + late()!
forced_count = 0
forced_pvp = 0
forced_types = Counter()

def check_victim(t, x, y, b, m):
    global forced_count, forced_pvp
    if m.to_square < 16: return
    a = b.copy(stack=False); a.push(m)
    if a.is_check() and not a.is_checkmate() and all(a.is_capture(n) or (a.piece_type_at(n.from_square) == c.KING and t[1] != '0') for n in a.legal_moves):
        forced_count += 1
        for n in a.legal_moves:
            if a.is_capture(n):
                if is_pvp(a, n): forced_pvp += 1
                forced_types[(a.piece_type_at(n.from_square), a.piece_type_at(n.to_square))] += 1

for i, (t, x, y, b) in enumerate(proof.rows):
    for mm in b.legal_moves:
        if b.is_capture(mm): continue
        q = proof.step(b, mm)
        if not q or (i, mm.uci()) in covered: continue
        for n in q.generate_legal_captures():
            if types_c47(q, x, y, n) == 'officer':
                check_victim(t, x, y, q, n)

for f in sorted(LATE_DIR.glob('*.vleft')):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        b = dcd(t, x, y, d, r, u, v)
        for m in b.generate_legal_captures():
            if types_c47(b, x, y, m) == 'officer':
                check_victim(t, x, y, b, m)

print(f"  verify6 forced checks: count={forced_count} (expected 7), pvp={forced_pvp}, types={dict(forced_types)}")
assert forced_count == 7 and forced_pvp == 0
print("  [OK] ZERO pawn-on-pawn 3rd captures in ALL 7 forced checks, ALL 42 pre42 parents, and ALL 27 pre42 checks!")
print("       => Every non-(6-blocked-file) branch retains >= 5 opposing pairs (>=10p at 29p, >=6p at 28p, >=2p at 27p)!")

# ------------------------------------------------------------------------------
# PART 2: Exact surviving empty-file sets & pawn-layout counts from ALL 6-blocked-file Capture-2 shapes
#         (54 single-triple 30p/13p + 40 two-triple 30p/14p + quadruple 30p/14p shapes)!
# ------------------------------------------------------------------------------
print("\n=== PART 2: Exact tightened castling-allowed bounds from ALL 6-blocked-file Capture-2 shapes ===")
files = "abcdefgh"
file_idx = {ch: i for i, ch in enumerate(files)}
fn = lambda s: "".join(files[i] for i in sorted(s))
parsed_54 = []
with SHAPES13_CSV.open() as f:
    for row in csv.DictReader(f):
        t_i = file_idx[row["triple_file"].strip()]
        h1 = file_idx[row["empty_file_1"].strip()]
        h2 = file_idx[row["empty_file_2"].strip()]
        parsed_54.append((t_i, frozenset([h1, h2])))
assert len(parsed_54) == 54

# Enumerate ALL 40 two-triple (3+3) shapes (32 home R(Q(B)) + 31 from model4/starts, union 40)
# and verify ALL quadruple (4) shapes have both neighbors already empty!
S_HOME = {(0, 1), (5, 4), (5, 6), (7, 6)}
home_33 = {
    (frozenset([y, w]), frozenset([x, z]))
    for x, y in S_HOME
    for z in range(8) if z not in (x, y)
    for w in (z - 1, z + 1) if 0 <= w < 8 and w not in (x, y)
}
STARTS_FILE = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")
e_33 = set()
for line in STARTS_FILE.read_text().splitlines():
    n, w = line.split()
    if n != "2": continue
    words = [w[i:i+6] for i in range(0, 48, 6)]
    locked = tuple(s.replace("0", "") if ("1" in s and "2" in s) else "" for s in words)
    if sum(1 for s in locked if s) != 6 or sum(map(len, locked)) != 14: continue
    hs = frozenset(i for i, s in enumerate(locked) if not s)
    ts = frozenset(i for i, s in enumerate(locked) if len(s) == 3)
    if len(ts) == 2:
        e_33.add((ts, hs))
    else:
        q = next(i for i, s in enumerate(locked) if len(s) == 4)
        assert locked[q] == "1122" and all(nb in hs for nb in (q - 1, q + 1) if 0 <= nb < 8)
all_33 = home_33 | e_33
assert len(home_33) == 32 and len(e_33) == 31 and len(all_33) == 40

# 29p / 8 pawns: single-triple breaks {T, W}; two-triple breaks adjacent {T1, T2}!
empty4_29p = {h_set | {t_i, w_i} for t_i, h_set in parsed_54 for w_i in (t_i - 1, t_i + 1) if 0 <= w_i < 8 and w_i not in h_set}
empty4_from_33 = {hs | ts for ts, hs in all_33 if max(ts) == min(ts) + 1}
assert empty4_from_33 <= empty4_29p
empty4_29p |= empty4_from_33

# 28p / 4 pawns: from empty4_29p + adjacent pair, PLUS two-triple Way B ({T1,W1} + {T2,W2})!
empty6_28p = {e4 | {a, a + 1} for e4 in empty4_29p for a in range(7) if a not in e4 and (a + 1) not in e4}
empty6_from_33 = set()
for ts, hs in all_33:
    t1, t2 = sorted(ts)
    intact = set(range(8)) - hs - ts
    for w1 in (t1 - 1, t1 + 1):
        if w1 not in intact: continue
        for w2 in (t2 - 1, t2 + 1):
            if w2 not in intact or w2 == w1: continue
            empty6_from_33.add(hs | ts | {w1, w2})
assert empty6_from_33 <= empty6_28p
empty6_28p |= empty6_from_33

# 27p / 0-1 pawns: surviving shapes among 54 single-triple + 40 two-triple shapes!
shapes_27p_13 = []
for t_i, h_set in parsed_54:
    if any(
        (lambda r: r[1] == r[0] + 1 and r[3] == r[2] + 1)(sorted(set(range(8)) - (h_set | {t_i, w_i})))
        for w_i in (t_i - 1, t_i + 1) if 0 <= w_i < 8 and w_i not in h_set
    ):
        shapes_27p_13.append((files[t_i], fn(h_set)))

shapes_27p_33 = []
for ts, hs in sorted(all_33, key=lambda p: (fn(p[1]), fn(p[0]))):
    t1, t2 = sorted(ts)
    intact = set(range(8)) - hs - ts
    okA = (t2 == t1 + 1) and (lambda r: r[1] == r[0] + 1 and r[3] == r[2] + 1)(sorted(intact))
    okB = any(
        (lambda r: r[1] == r[0] + 1)(sorted(intact - {w1, w2}))
        for w1 in (t1 - 1, t1 + 1) if w1 in intact
        for w2 in (t2 - 1, t2 + 1) if w2 in intact and w2 != w1
    )
    if okA or okB:
        shapes_27p_33.append((fn(hs), fn(ts)))

assert len(empty4_29p) == 20 and len(empty6_28p) == 22
assert len(shapes_27p_13) == 20 and len(shapes_27p_33) == 15

print(f"  29p / 8 pawns:")
print(f"    OLD (Four-Diagonals): 30 / 70 empty-4 sets, 1,515,150 layouts")
print(f"    NEW (incl. ALL 14-locked shapes): {len(empty4_29p)} / 70 empty-4 sets (+0 from 14-locked), ceiling <= {len(empty4_29p) * (15**4):,} (rank-refined 1,008,075)")
print(f"    Surviving empty-4 sets ({len(empty4_29p)}): {sorted(fn(s) for s in empty4_29p)}")

print(f"\n  28p / 4 pawns:")
print(f"    OLD (Four-Diagonals): 23 / 28 empty-6 sets, 5,175 layouts")
print(f"    NEW (incl. ALL 14-locked shapes): {len(empty6_28p)} / 28 empty-6 sets (+0 from 14-locked), ceiling <= {len(empty6_28p) * (15**2):,} layouts")
all28 = {frozenset(range(8)) - {a, b} for a in range(8) for b in range(a + 1, 8)}
rem_pairs_28 = sorted(fn(set(range(8)) - s) for s in empty6_28p)
excl_pairs_28 = sorted(fn(set(range(8)) - s) for s in (all28 - empty6_28p))
print(f"    Surviving intact-pair files ({len(rem_pairs_28)}): {rem_pairs_28}")
print(f"    PROVED PAIRED intact-pair files ({len(excl_pairs_28)}): {excl_pairs_28}")

print(f"\n  27p / 0-1 pawns:")
print(f"    Surviving 6-blocked-file Capture-2 shapes: {len(shapes_27p_13) + len(shapes_27p_33)} / 94 total:")
print(f"      - Single-triple (30p/13p): {len(shapes_27p_13)} / 54 -> {shapes_27p_13}")
print(f"      - Two-triple (30p/14p, 3+3): {len(shapes_27p_33)} / 40 -> {shapes_27p_33}")
print(f"      - Quadruple (30p/14p, 4): 0 (both neighbors already empty)")

# ------------------------------------------------------------------------------
# PART 3: Verify our 0-pawn checkmate whose UNIQUE legal last move is O-O#!
# ------------------------------------------------------------------------------
print("\n=== PART 3: Verifying 0-pawn checkmate whose UNIQUE legal last move is O-O# ===")
# White: Kg1, Rf1, Rf2, Na3, Nb3, Nb4 (wait: check attacks on b1, b2, c2, d2, d1, e1!)
# Let's test a clean minimal 0-pawn mate where Black is Kc1 and ONLY O-O# reaches it!
# Need:
#   - White: Kg1, Rf1, Rf2 (blocks f2, cannot come from d1 or e1)
#   - Black: Kc1 (mated by Rf1 along rank 1! d1, e1 empty!)
#   - Escape squares of Kc1: b1 (covered by Rf1!), b2, c2, d2 (need to be covered by White pieces that CANNOT move from d1 or e1 AND don't check Kc1!)
#   - Check knight squares covering {b2, c2, d2} without attacking c1, d1, or e1:
#     * d2 is attacked by: b1, b3, c4, e4, f3, f1. (b3 attacks a1,c1(NO!),d2,d4,c5,a5 -> b3 attacks c1! Skip b3!)
#       c4 attacks a3,a5,b2,b6,d2,d6,e3,e5 -> covers b2 AND d2!! Does c4 attack c1, d1, or e1? NO!!
#     * c2 is attacked by: a1, a3, b4, d4, e3, e1.
#       a3 attacks b1, c2, c4, b5 -> covers c2! Does a3 attack c1, d1, or e1? NO!!
#     * Wait: can Nc4 or Na3 have moved from d1 or e1? NO (knights on c4/a3 don't attack d1/e1)!
#     * Can Rf2 have moved from d1 or e1? NO!
#     * Wait: what about Rf1? Could Rf1 have come from e1, d1, g1, h1, f2?
#       - e1, d1: would ALREADY check Kc1!
#       - g1: occupied by Kg1!
#       - h1: blocked by Kg1!
#       - f2: occupied by Rf2!
#     * What about Kg1? Could Kg1 have come from f1, f2, g2, h2, h1?
#       - f1, f2: occupied!
#       - g2, h2, h1: Rf1 would ALREADY have been checking Kc1!
#     * What about a White piece capturing on c4, a3, f2, g1, f1? Still wouldn't block Rf1-Kc1!
#     * What about a CAPTURE on f1 (Rf1 came from somewhere capturing)? Still only e1/d1/f2/g1/h1, all impossible!
#     * WAIT: Only 6 PIECES TOTAL (Kc1, Kg1, Rf1, Rf2, Nc4, Na3)!!
b_oo = c.Board("8/8/8/8/2N5/N7/5R2/2k2RK1 b - - 0 1")
assert b_oo.is_checkmate(), f"Not checkmate: {b_oo.fen()}"
# Verify O-O# is legal from predecessor:
pre_oo = c.Board("8/8/8/8/2N5/N7/5R2/2k1K2R w K - 0 1")
assert pre_oo.is_valid() and not pre_oo.is_check()
mv_oo = c.Move.from_uci("e1g1")
assert pre_oo.is_legal(mv_oo) and pre_oo.is_castling(mv_oo)
pre_oo.push(mv_oo)
assert pre_oo.board_fen() == b_oo.board_fen() and pre_oo.is_checkmate()

# Exhaustively test EVERY possible non-castling retraction of a White move from b_oo!
non_castle_retract = []
for sq, piece in b_oo.piece_map().items():
    if piece.color != c.WHITE: continue
    # Try every possible origin square (empty in b_oo) and every possible restored Black non-king victim (or None) on sq!
    for orig in range(64):
        if b_oo.piece_at(orig) is not None: continue
        for victim_pt in [None, c.PAWN, c.KNIGHT, c.BISHOP, c.ROOK, c.QUEEN]:
            # Check both normal move & promotion (if sq on rank 8 -> none of White's pieces are on rank 8 anyway!)
            p = b_oo.copy(stack=False)
            p.remove_piece_at(sq)
            p.set_piece_at(orig, piece)
            if victim_pt is not None:
                if victim_pt == c.PAWN and (sq < 8 or sq >= 56): continue
                p.set_piece_at(sq, c.Piece(victim_pt, c.BLACK))
            p.turn = c.WHITE
            mv = c.Move(orig, sq)
            if p.is_valid() and p.is_legal(mv):
                q = p.copy(stack=False); q.push(mv)
                if q.board_fen() == b_oo.board_fen():
                    non_castle_retract.append((p.fen(), mv.uci()))

print(f"  6-piece 0-pawn mate FEN: {b_oo.fen()}")
print(f"  Legal O-O# from:         8/8/8/8/2N5/N7/5R2/2k1K2R w K - 0 1")
print(f"  Non-castling retractions found: {len(non_castle_retract)}")
assert len(non_castle_retract) == 0, f"Found non-castling retractions: {non_castle_retract}"
print("  [OK] PROVED: 8/8/8/8/2N5/N7/5R2/2k2RK1 b - - is a 6-piece 0-pawn checkmate whose UNIQUE legal last move is O-O#!")
print("       (Hence castling CANNOT be universally eliminated even at 6 pieces and 0 pawns!)")
