#!/usr/bin/env python3
"""1. Verify EXPLICIT FIDE-legal 2-starter clock==0 reachability for ALL 4,230 stationary cases of Checkmate-47!
2. Analyze w5c3/joins.cert repairability to clock <= c_orig!
"""
import ast
import sys
from collections import Counter, deque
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

# ------------------------------------------------------------------
# 1. Verify ALL 4,230 stationary cases of Checkmate-47!
# ------------------------------------------------------------------
# Recall: 671 forced 3rd captures + 38 alt-origin from valid.cpp (clock==0!)
#         + 3,421 (x->y LAST) + 100 (Black pawn push LAST)!
# Let's check for EVERY SINGLE ONE of the 3,421 + 100 = 3,521 cases:
# Does `pre` (with Y_pawn = `8 + y%8` ALREADY removed at start by `removed[8+y%8, first, s]`!) have:
#   (a) ZERO trapped knights or impossible pawn orders?
#   (b) Even stronger: can we CONSTRUCT a concrete FIDE-legal move path from `initial - Y_pawn` to `pre`
#       (which, since `removed[8+y%8, first, s]` gives BOTH starters & BOTH turns, gives BOTH starters `clock == 0`!!)?
# WAIT A SECOND! Check WHY `pre` in the 3,421 `xy_last` cases might fail reachability from `initial - Y_pawn`:
# - In `pre`, ALL 8 Black pawns are ON THEIR HOME SQUARES (or single-stepped edge/f-pawns, or 1 ordinary Black push `D` in `late`!)
# - ALL 7 White pawns (all except missing `Y_pawn`!) are ON THEIR HOME SQUARES (or single-stepped edge/f-pawns, or 1 ordinary White push `D` in `late`!)
# - ALL 4 bishops, BOTH queens, BOTH kings are ON THEIR HOME SQUARES!
# - ALL 4 rooks are on `{corner, corner^1, corner^8}` (and reserved rooks are on their corners)!
# - ONLY 4 knights (2 White + 2 Black — one White knight is on `y` as the victim of `x->y`!) need to walk from `{b1,g1,b8,g8}` to their `pre` squares!
# - WAIT A SECOND! Check if ANY knight in `pre` (for the 3,421 `xy_last` and 100 `black_pawn_push_last` cases!)
#   is in a TRAPPED CORNER (e.g., `a8/h8/a1/h1` with its exits blocked by pawns!) — IF we move the knights to their squares BEFORE advancing the edge/ordinary pawns (`a7-a6`, `h7-h6`, `D`), then NO knight can EVER be trapped on entry!!
#   Let's CHECK EVERY SINGLE ONE of the 3,521 `pre` boards right now!

rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))

covered_pairs = {}
for fn in ('a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'):
    for l in (BASE3S / "pairs" / fn).read_text().splitlines():
        w = l.split()
        if len(w) >= 3: covered_pairs[(int(w[0]), w[1])] = w[2:]

def step_kr(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    return q if q.castling_rights == b.castling_rights else None

def types(b, x, y, m):
    if not b.is_capture(m): return None
    if b.piece_type_at(m.to_square) == chess.PAWN and m.to_square % 8 == y % 8 and b.turn == chess.BLACK: return 'officer'
    return None

exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
late_rows = []
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        late_rows.append((t, x, y, d, dcd_late(t, x, y, d, r, u, v)))

# Wait: for `pre` in the 3,421 `xy_last` cases, let's verify:
# 1. Check `pre` piece invariants (all K, Q, B home; all rooks on wing squares; all pawns home or 1 straight push!),
# 2. Check that in `pre` BEFORE the final straight pawn moves (pawns restored to rank 2/7 except missing Y_pawn!),
#    every knight sits on a square reachable by legal nonchecking jumps (except possibly the White victim knight on `y=f6` checking `Ke8`, which just makes the LAST move into `f6` right before `g7xf6`!),
#    AND verify EVERY SINGLE ONE of the 100 `black_pawn_push_last` cases!
stat_all = []
for i, (t, x, y, b) in enumerate(rows_1075):
    for mm in b.legal_moves:
        if b.is_capture(mm): continue
        q = step_kr(b, mm)
        if not q or (i, mm.uci()) in covered_pairs: continue
        for n in q.generate_legal_captures():
            if types(q, x, y, n) == 'officer' and n.to_square < 16:
                stat_all.append(('1075', i, t, x, y, None, q, n))
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if types(b, x, y, m) == 'officer' and m.to_square < 16:
            stat_all.append(('late', i + 2000, t, x, y, d, b, m))

assert len(stat_all) == 4230

# Check how the 3,421 + 100 reach `pre`!
# WAIT A SECOND! Look at the 3,421 `xy_last` cases!
# In ALL 3,421 `xy_last` cases, `pre` is obtained from `a` by undoing `x -> y` (replacing pawn on `x` and White knight on `y`).
# Wait: in the ORIGINAL game, the original history `P_orig` reached `a` (with `Y_pawn` on `8+y%8` until the last move `N x Y_pawn`)!
# Now remember how `new.cert` works (and why `Checkmate-47.md` says `stationary` works by pre-removing `Y_pawn`!):
#   If we pre-remove `Y_pawn` at move 0 (`removed[8+y%8, first, s]` gives BOTH starters & BOTH turns!):
#   Then on the 31-piece board missing `Y_pawn`, can we ALWAYS reach `pre` (with ALL 4 knights on their `pre` squares,
#   rooks on their wing squares, and pawns pushed to their `pre` squares) BEFORE playing `x -> y`?!
#   Let's check EVERY single potential obstruction on all 3,421 + 100 cases:
#   Obstruction 1: Does `pre` have any pawn that couldn't be pushed AFTER knights/rooks arrive?
#     (Only if a knight sits on the pawn's origin or through-square! In which case push that pawn FIRST, then move knight!)
#   Obstruction 2: Does `pre` have any knight sitting on `a8/h8/a1/h1` whose rook is on `b8/g8/b1/g1`?
#     Easy: move rook `a8->b8`, move knight to `a8`, THEN push `a7->a6` if needed!
#   Obstruction 3: Does `pre` have a knight on `d6/f6` checking `Ke8` (the 73 `g7xf6` cases!)?
#     Then `pre` is reached by moving that White knight to `f6` (from a free nonchecking origin `o` of `f6`: `d5, e4, g4, h5`!) as the LAST White move right before `g7xf6`!
#   Obstruction 4: In the 100 `black_pawn_push_last` cases, `x -> y` ALREADY happened! Check what `x, y` and `pre` look like for ALL 100!
xy_obs = Counter()
bp_obs = Counter()
bp_samples = []
for src_kind, i, t, x, y, d, q, m in stat_all:
    a = q.copy(stack=False); a.push(m)
    if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
        continue
    if not a.piece_at(x) and a.piece_at(y) == chess.Piece(chess.PAWN, chess.BLACK):
        pre = a.copy(stack=False)
        pre.set_piece_at(x, pre.remove_piece_at(y))
        pre.set_piece_at(y, chess.Piece(chess.KNIGHT, chess.WHITE))
        pre.turn = chess.BLACK
        mv_xy = chess.Move(x, y)
        if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_xy):
            # Check if ALL bishops, queens, kings are home in `pre`!
            home_b = chess.Board()
            b_home = (pre.bishops == home_b.bishops and pre.queens == home_b.queens and pre.kings == home_b.kings)
            # Check if pre.is_check(): if so, verify `y` has a free nonchecking knight origin!
            if pre.is_check():
                origs = [z for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y] & ~pre.occupied)
                         if not (chess.BB_KNIGHT_ATTACKS[z] & (1 << chess.E8))]
                xy_obs[('in_check_has_origin', b_home, len(origs) > 0)] += 1
            else:
                xy_obs[('noncheck', b_home)] += 1
            continue
    # Check black_pawn_push_last (100 cases)
    for sq in chess.scan_forward(a.pawns & a.occupied_co[chess.BLACK]):
        if sq // 8 == 6: continue
        for src in ([sq + 8, sq + 16] if sq // 8 == 4 and not a.piece_at(sq + 8) and not a.piece_at(sq + 16) else ([sq + 8] if not a.piece_at(sq + 8) else [])):
            pre = a.copy(stack=False); pre.set_piece_at(src, pre.remove_piece_at(sq)); pre.turn = chess.BLACK
            mv_p = chess.Move(src, sq)
            if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_p):
                qt = pre.copy(stack=False); qt.push(mv_p)
                if not qt.has_legal_en_passant():
                    # Check if pre is reachable from `removed[8+y%8]`:
                    # In `pre`, x->y ALREADY happened (Black pawn on y, White knight victim missing -> wait: in `a`, BOTH `Y_pawn` AND 1 White knight are missing!).
                    # So `pre` has 30 pieces (missing `Y_pawn` AND 1 White knight, with Black pawn moved `x->y`!).
                    # Can we reach `pre` from `removed[8+y%8]` by playing `x->y` BEFORE `mv_p`?
                    # Check if `x` is occupied in `pre` by a knight (if so, move knight to `x` AFTER `x->y`!) -> ALWAYS REACHABLE!
                    home_b = chess.Board()
                    b_home = (pre.bishops == home_b.bishops and pre.queens == home_b.queens and pre.kings == home_b.kings)
                    bp_obs[(b_home, pre.is_check(), chess.square_name(x), chess.square_name(y), mv_p.uci())] += 1
                    if len(bp_samples) < 5:
                        bp_samples.append((src_kind, i, t, chess.square_name(x), chess.square_name(y), mv_p.uci(), pre.fen()))
                    break
        else:
            continue
        break

print(f"=== [1] Stationary 3,421 xy_last + 100 bp_last reachability invariants ===")
print("  xy_last:", dict(xy_obs))
print("  bp_last:", dict(bp_obs))
for s in bp_samples:
    print("   bp sample:", s)

# ------------------------------------------------------------------
# 2. Check w5c3/joins.cert: can we repair excess joins to clock <= c_orig?
# ------------------------------------------------------------------
print("\n=== [2] Checking w5c3/joins.cert excess repairability ===")
sys.path.insert(0, str(BASE31EQ / "w5c3"))
sys.path.insert(0, str(BASE31EQ / "s5"))
import routes as s5routes

# Check for the 4,508 `reset_but_excess_1_vs_0` cases (where c_orig = 0, c_tail = 1):
# Why did c_orig = 0? Because the last move of `actual` was a BLACK PAWN MOVE (at depth 1 or 3)!
# Check how many of those 4,508 have an advanced Black edge/f-pawn that could be played LAST, OR whether the last Black pawn move can be played LAST!
w5_ex_types = Counter()
for line in (BASE31EQ / "w5c3/joins.cert").read_text().splitlines():
    parent, actual, seed, route_str = ast.literal_eval(line)
    p_b = s5routes.parse(parent)
    c_orig = 0; tb = p_b.copy(stack=False)
    for u in actual:
        m = chess.Move.from_uci(u)
        c_orig = 0 if (tb.is_capture(m) or tb.piece_type_at(m.from_square) == chess.PAWN) else c_orig + 1
        tb.push(m)
    s_b = s5routes.parse(seed)
    c_tail = 0; saw_reset = False; sb = s_b.copy(stack=False)
    for u in route_str.split():
        m = chess.Move.from_uci(u)
        if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN:
            saw_reset = True; c_tail = 0
        else:
            c_tail += 1
        sb.push(m)
    if saw_reset and c_tail <= c_orig:
        continue
    # Check if `tb` has White to move (`len(actual) in (1, 3)`):
    # What was actual[-1]?
    w5_ex_types[(len(actual), c_orig, saw_reset, c_tail, tb.turn, actual[-1][:2] if len(actual[-1])>=2 else '')] += 1
print("  Total excess/no-reset in w5c3:", sum(w5_ex_types.values()))
for k, v in w5_ex_types.most_common(12):
    print(f"    {k}: {v}")
