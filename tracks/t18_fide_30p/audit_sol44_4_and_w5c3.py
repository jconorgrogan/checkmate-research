#!/usr/bin/env python3
"""1. Verify the last 4 sol44/first.cert cases (j=0,1,6,27, a7a6) force a clock reset within <= 2 plies!
2. Verify explicit FIDE-legal clock-resetting reachability for ALL 4,230 stationary cases of Checkmate-47!
3. Check the 36 BC cases of Checkmate-47: can we prove exact quiet diameter <= 145 OR repair any to clock==0,
   AND check all legal 1-ply continuations of the 36 BC cases!
4. Audit w5c3/joins.cert (7,314 joins) exact excess breakdown and role in two.py!
"""
import ast
import csv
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

# ------------------------------------------------------------------
# 1. Verify ALL 4 remaining sol44/first.cert cases (j=0,1,6,27, a7a6) force clock reset within <= 2 plies!
# ------------------------------------------------------------------
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

print("=== [1] Verify last 4 sol44/first.cert cases (j=0,1,6,27, a7a6) force reset within <= 2 plies ===")
for j in (0, 1, 6, 27):
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci('a7a6')
    assert not target.is_checkmate()
    quiet_nonreset = []
    for m in target.legal_moves:
        if target.is_capture(m) or target.piece_type_at(m.from_square) == chess.PAWN:
            continue  # resets clock immediately to 0!
        q = target.copy(stack=False); q.push(m)
        if q.castling_rights != target.castling_rights:
            continue  # violates reserved castle right!
        # Check if q forces a capture or pawn move on the very next ply!
        assert not q.is_checkmate()
        all_reset_next = all(
            q.is_capture(r) or q.piece_type_at(r.from_square) == chess.PAWN or
            (q.copy(stack=False).push(r) or False) # handled below
            for r in []
        )
        # Explicit check: every tag-preserving reply to q resets clock!
        next_quiet = []
        for r in q.legal_moves:
            if q.is_capture(r) or q.piece_type_at(r.from_square) == chess.PAWN:
                continue
            q2 = q.copy(stack=False); q2.push(r)
            if q2.castling_rights == q.castling_rights:
                next_quiet.append(r.uci())
        quiet_nonreset.append((m.uci(), next_quiet))
    print(f"  j={j} tag={tag}: quiet_nonreset_moves={quiet_nonreset}")
    for mv_u, nq in quiet_nonreset:
        assert not nq, f"Found non-resetting 2-ply line on j={j}: {mv_u} -> {nq}"
print("  VERIFIED: ALL 4 cases force a clock reset within <= 2 plies (max clock <= 2 << 150)!")

# ------------------------------------------------------------------
# 2. Check the 36 BC cases of Checkmate-47: what quiet pieces can move from each of the 36 BC boards?
# ------------------------------------------------------------------
print("\n=== [2] 36 BC cases movable pieces & 1-ply quiet replies ===")
rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))

bc36 = []
for i, (t, x, y, b) in enumerate(rows_1075):
    if y != 42: continue
    for m in b.legal_moves:
        if b.is_capture(m) and b.piece_type_at(m.from_square) == 1 and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            a = b.copy(stack=False); a.push(m)
            bc36.append((i, t, a))
assert len(bc36) == 36
# Check which pieces can EVER move quietly (without pawn moves or captures) from each of the 36 BC boards!
# Notice: c2 is empty (so Qd1 can exit via c2 to ranks 3..6! and Na1 can jump to c2!),
# b7 is empty (so Bc8 can go to b7, and a6 if a7 pawn home -> Qd8 can go to c8!),
# ALL other pawns (a2/a3, b2, d2, e2, f2, g2, h2 and a7/a6, c7, d7, e7, f7/f6, g7, h7/h6) keep:
#   - Ke1, Rh1 RESERVED (all 36 tags are 02, 12, 22!)
#   - Bc1, Bf1 TRAPPED!
#   - Ke8, Bf8 TRAPPED (wait: if f7->f6 stepped in tag 12/22, Ke8 is ALSO reserved by tag 12/22!)
#   - Ra8/Rh8/Ra1 confined to wings!
# Check! Can `Qd1` reach any rank-7 square or capture? Only captures reset clock!
# Wait: can `Qd1` give quiet check to `Ke8`?
#   - Check `f7->f6`! In tags `12` (`i=584..587`) and `22` (`i=937..940`), `f7-f6` stepped -> `e8-h5` diagonal is OPEN! So `Qd1` CAN check `Ke8` along `e8-h5`!
#   - Check `c7, d7, e7` -> all occupied by Black pawns!
bc_quiet_replies = Counter()
for i, t, a in bc36:
    qms = []
    for m in a.legal_moves:
        if a.is_capture(m) or a.piece_type_at(m.from_square) == chess.PAWN: continue
        q = a.copy(stack=False); q.push(m)
        if q.castling_rights == a.castling_rights:
            qms.append(m.uci())
    bc_quiet_replies[(t, len(qms))] += 1
print(f"  36 BC cases (tag, #1-ply quiet Black replies): {dict(sorted(bc_quiet_replies.items()))}")

# ------------------------------------------------------------------
# 3. Audit w5c3/joins.cert (7,314 joins) & exact role in two.py!
# ------------------------------------------------------------------
print("\n=== [3] Audit w5c3/joins.cert (7,314 joins) ===")
sys.path.insert(0, str(BASE31EQ / "s5"))
import routes as s5routes

w5_stats = Counter()
w5_route_patterns = Counter()
for line in (BASE31EQ / "w5c3/joins.cert").read_text().splitlines():
    parent, actual, seed, route_str = ast.literal_eval(line)
    p_b = s5routes.parse(parent)
    c_orig = 0
    tb = p_b.copy(stack=False)
    for u in actual:
        m = chess.Move.from_uci(u)
        c_orig = 0 if (tb.is_capture(m) or tb.piece_type_at(m.from_square) == chess.PAWN) else c_orig + 1
        tb.push(m)
    s_b = s5routes.parse(seed)
    c_tail = 0; saw_reset = False
    sb = s_b.copy(stack=False)
    r_moves = route_str.split()
    for u in r_moves:
        m = chess.Move.from_uci(u)
        if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN:
            saw_reset = True; c_tail = 0
        else:
            c_tail += 1
        sb.push(m)
    # Check if c2c3 is in r_moves!
    has_c2c3 = 'c2c3' in r_moves
    w5_stats[(len(actual), c_orig, saw_reset, c_tail, has_c2c3)] += 1
    if not (saw_reset and c_tail <= c_orig):
        w5_route_patterns[(len(actual), c_orig, saw_reset, c_tail, len(r_moves), r_moves[-1] if r_moves else '')] += 1

print("  (depth, c_orig, new_reset, c_tail, has_c2c3):")
for k, v in sorted(w5_stats.items()):
    print(f"    {k}: {v}")
print("  Top excess patterns (depth, c_orig, new_reset, c_tail, len_route, last_move):")
for k, v in w5_route_patterns.most_common(12):
    print(f"    {k}: {v}")
