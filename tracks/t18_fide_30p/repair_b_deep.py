#!/usr/bin/env python3
"""Deep audit & zero-clock repair of remaining Target B finite cases:
1. Exact clocks of all 36 `bc` cases in Checkmate-47/verify6.py
2. All 4,230 `stationary` cases in Checkmate-47/verify6.py (test zero-clock reordering!)
3. Remaining 39 `solcap30/removal.cert` cases (check Nc7+ / Nf7+ forced-capture or clock-1/0 repair!)
4. Remaining 303 `solreverse/*.cert` cases (test broader zero-clock reorderings!)
5. Strict check of the 28 `sol44/first.cert` excess cases!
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

FORCED = {(r['rights'], r['normalized_board']) for r in csv.DictReader(open(BASEFD / "sol44/forced.csv"))}

# Load 1075 rows and covered pairs (exact same logic as proof.py!)
rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1")
    b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))

bad_1075 = {(t, x, y, key(b)) for t, x, y, b in rows_1075}

covered_pairs = {}
for fn in ('a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'):
    for l in (BASE3S / "pairs" / fn).read_text().splitlines():
        w = l.split()
        if len(w) >= 3:
            covered_pairs[(int(w[0]), w[1])] = w[2:]

def step_kr(b, m):
    if not b.is_legal(m) or b.is_capture(m):
        return None
    q = b.copy(stack=False); q.push(m)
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

# Load late rows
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

# ------------------------------------------------------------------
# 1. Exact check of ALL 4,230 `stationary` cases in Checkmate-47/verify6.py!
# ------------------------------------------------------------------
stat_from_1075 = []
bc_36 = []
for i, (t, x, y, b) in enumerate(rows_1075):
    for mm in b.legal_moves:
        if b.is_capture(mm):
            if types(b, x, y, mm) == 'exchange' and y == 42:
                a = b.copy(stack=False); a.push(mm)
                bc_36.append((i, t, x, y, a))
            continue
        q = step_kr(b, mm)
        if not q or (i, mm.uci()) in covered_pairs:
            continue
        for n in q.generate_legal_captures():
            if types(q, x, y, n) == 'officer' and n.to_square < 16:
                stat_from_1075.append((i, t, x, y, q, n, mm))

stat_from_late = []
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if types(b, x, y, m) == 'officer' and m.to_square < 16:
            stat_from_late.append((i + 2000, t, x, y, d, b, m))

print(f"[1] Stationary counts: from_1075={len(stat_from_1075)}, from_late={len(stat_from_late)}, total={len(stat_from_1075)+len(stat_from_late)} (expected 4230!)")
assert len(stat_from_1075) + len(stat_from_late) == 4230

# Test ZERO-CLOCK construction for ALL 4,230 stationary cases!
# Recall: In BOTH `from_1075` and `from_late`, the target `a` is reached by Black playing `m` = `N x Y_pawn` (taking stationary White pawn on rank 2, square `8 + y%8`)!
# So in `a`, it is **WHITE TO MOVE**, `Y_pawn` (`8 + y%8`) is occupied by a **BLACK KNIGHT**, and Upper's pawn is on `y` (having captured a White knight via `x -> y`)!
# HOW TO REACH `a` WITH `clock == 0` FROM BOTH STARTERS (just like `new.cert`!):
#   Pre-remove the stationary White pawn `8 + y%8` at move 0 (using `removed[8+y%8, first, s]` -> BOTH starters & BOTH turns, `clock <= 9`!).
#   Now we are in a 31-piece board missing ONLY `8 + y%8` (with 15 pawns, all castling rights intact!).
#   In the 31-piece board (missing `8 + y%8`):
#   Put the capturing Upper pawn BACK on `x` (`48 + x%8` or `x`!), put a White knight victim on `y`, keep the Black knight ALREADY on `8 + y%8` (its target square!),
#   and check if `a` can be reached by playing **`x -> y` (Black pawn capture!) AS THE VERY LAST MOVE (`clock == 0`!!)**!!
# WAIT A SECOND! Check legality of the predecessor `pre_cap` right before `x -> y`:
#   In `a`: `8 + y%8` has a Black knight, `y` has a Black pawn, `x` is empty (wait: what if `x` is occupied by a piece in `a`? If `x` is occupied, check!).
#   Move Black pawn `y -> x`, place White knight on `y`, set `turn = BLACK`!
#   Wait: is `pre_cap` ALWAYS reachable from `removed[8+y%8, first, s]` (both starters, same turn)?
#   CHECK! `removed[8+y%8, first, s]` ALREADY gives BOTH starters and BOTH turns to the initial array minus `8+y%8`!
#   Wait: does `pre_cap` have ALL required castling rights, NO check on White (whose turn just ended), AND can EVERY piece in `pre_cap` be reached legally from `initial - Y_pawn` with `clock < 149`?!
#   LET'S CHECK EVERY SINGLE ONE OF THE 4,230 CASES RIGHT NOW!!
stat_check = Counter()
stat_hard = []
for src_kind, item in ([('1075', it) for it in stat_from_1075] + [('late', it) for it in stat_from_late]):
    if src_kind == '1075':
        i, t, x, y, q, m, mm = item
        d = None
    else:
        i, t, x, y, d, q, m = item
    a = q.copy(stack=False); a.push(m)
    assert a.turn == chess.WHITE
    # Check if `x` is empty in `a` (so pawn can move x->y as the very last move!)
    # Note: for `1075`, `x` might be on rank 6 (`a6`/`h6` -> `x=40/47`), or rank 7 (`48..55`).
    if not a.piece_at(x) and a.piece_at(y) == chess.Piece(chess.PAWN, chess.BLACK):
        pre = a.copy(stack=False)
        pre.set_piece_at(x, pre.remove_piece_at(y))
        pre.set_piece_at(y, chess.Piece(chess.KNIGHT, chess.WHITE))
        pre.turn = chess.BLACK
        mv_xy = chess.Move(x, y)
        if pre.is_valid() and not pre.is_check() and not pre.was_into_check() and pre.is_legal(mv_xy):
            # Also check if `a` itself is in check? (e.g., if `m` gave check from `8+y%8`!)
            # Wait: if `a` IS in check from `m` (`N` on `8+y%8` checks `Ke1`!), then `pre` ALREADY has `N` on `8+y%8` checking `Ke1` on Black's turn -> `was_into_check()` is True!
            stat_check[(src_kind, 'direct_xy_last_valid')] += 1
            continue
        elif a.is_check():
            # `N` on `8+y%8` checks `Ke1` (e.g., `c2` or `g2` checks `e1`! Wait: `c2` and `g2` ARE knight jumps from `e1`!!)!
            # Check if ALL legal replies to `a` capture or move king (forced) OR if White has quiet replies!
            forced_cap = (not a.is_checkmate()) and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves)
            stat_check[(src_kind, 'in_check_forced' if forced_cap else 'in_check_unforced')] += 1
            if not forced_cap and len(stat_hard) < 5:
                stat_hard.append((src_kind, 'in_check', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))
            continue
        else:
            stat_check[(src_kind, 'pre_invalid_other')] += 1
            if len(stat_hard) < 5:
                stat_hard.append((src_kind, 'pre_invalid', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))
            continue
    else:
        stat_check[(src_kind, 'x_occupied_or_pawn_moved')] += 1
        if len(stat_hard) < 5:
            stat_hard.append((src_kind, 'x_occ', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))

print(f"  Stationary x->y LAST analysis: {dict(sorted(stat_check.items()))}")
for s in stat_hard:
    print("   sample:", s)

# ------------------------------------------------------------------
# 2. Exact clock of all 36 `bc` cases in bigger.cpp!
# ------------------------------------------------------------------
# Let's check for each of the 36 `bc` cases whether an edge/f-pawn single step by BLACK is already advanced,
# so `bigger.cpp` reaches it at `clock == 0` via a Black pawn step!
# Wait: better yet, check directly with a tiny C++ or Python query — let's check which Black pawns are stepped in the 36 `bc` cases!
bc_pawn_last = Counter()
for i, t, x, y, a in bc_36:
    # Target `a` has Black to move (White just played `c2xb3`), so last move was WHITE!
    # Therefore, a `clock == 0` last move in `bigger.cpp` MUST be a WHITE pawn step (`a2-a3`, `h2-h3`, `f2-f3`) OR a WHITE capture (`c2xb3`)!
    # Wait: in `bigger.cpp`, White has `a2-a3` stepped in half of the 36 cases (`PP6/RP1PPPPP`)!
    w_a3 = a.piece_at(chess.A3) == chess.Piece(chess.PAWN, chess.WHITE)
    w_h3 = a.piece_at(chess.H3) == chess.Piece(chess.PAWN, chess.WHITE)
    w_f3 = a.piece_at(chess.F3) == chess.Piece(chess.PAWN, chess.WHITE)
    bc_pawn_last[(t, w_a3, w_h3, w_f3)] += 1
print(f"\n[2] 36 BC cases White stepped pawns (t, a3, h3, f3): {dict(sorted(bc_pawn_last.items()))}")

# ------------------------------------------------------------------
# 3. Inspect the 39 remaining `solcap30/removal.cert` cases!
# ------------------------------------------------------------------
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

cap39_info = Counter()
for line in (BASEFD / "solcap30/removal.cert").read_text().splitlines():
    branch, pawn, *paths = (part.split() for part in line.split('|'))
    j = int(branch[0])
    b0, s0, p0, tag = sol44_cases[j]
    suffix = paths[2]
    b_start = chess.Board(); b_start.turn = False; b_start.castling_rights = b0.castling_rights
    for u in paths[0]: b_start.push_uci(u)
    target = b_start.copy(stack=False)
    for u in suffix: target.push_uci(u)
    cand = list(suffix)
    cand[-1], cand[-3] = cand[-3], cand[-1]
    q = b_start.copy(stack=False)
    ok = True
    for u in cand:
        m = chess.Move.from_uci(u)
        if not q.is_legal(m): ok = False; break
        q.push(m)
    if ok and key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
        continue
    # Analyze this remaining case!
    # Check if target is in check, and what legal non-capturing tag-preserving replies exist!
    quiet_replies = []
    for r in target.legal_moves:
        if target.is_capture(r): continue
        t2 = target.copy(stack=False); t2.push(r)
        if t2.castling_rights == target.castling_rights:
            quiet_replies.append(r.uci())
    cap39_info[(tag, target.is_check(), target.is_checkmate(), len(quiet_replies), tuple(quiet_replies[:3]), suffix[-1])] += 1

print(f"\n[3] Remaining 39 solcap30/removal.cert cases:")
for k, v in sorted(cap39_info.items()):
    print(f"  {k}: {v}")

# ------------------------------------------------------------------
# 4. Inspect the 303 remaining `solreverse/*.cert` cases!
# ------------------------------------------------------------------
# Remember why Strategy 1 failed on those 303: opening[-1] was NOT `h2h3` (it was e.g. `f4g6`),
# while `h2h3` happened EARLIER in `opening` OR `Rh1-h2` moved onto `h2`!
# Let's check for ALL 303:
#   (a) Does `opening` have `h2h3` (and is `Rh2` on `h2` or `h1`)?
#   (b) What about `a2a3` or `f2f3`?
#   (c) Can we repair them by finding ANY White pawn move (reply_m, h2h3, a2a3, f2f3) to put LAST,
#       paired with ANY earlier Black move (from `opening`) moved to the second-to-last slot?!
solrev303_info = Counter()
solrev303_repaired = 0
for tag in ('10', '11', '12', '20', '21', '22'):
    vleft_rows = []
    for l in (BASEFD / f"wave4/late/{tag}.vleft").read_text().splitlines():
        t, *w = l.split()
        x, y, d, r, u, v = map(int, w)
        vleft_rows.append((t.zfill(2), x, y, d, dcd_late(t.zfill(2), x, y, d, r, u, v)))
    for line in (BASEFD / f"solreverse/{tag}.cert").read_text().splitlines():
        head, tail = line.split('|')
        idx_s, reply_s, starter_s, *opening = head.split()
        idx = int(idx_s)
        tag_, x, y, d, after_push = vleft_rows[idx]
        reply_m = chess.Move.from_uci(reply_s)
        if after_push.piece_type_at(reply_m.from_square) != chess.PAWN:
            continue
        target = after_push.copy(stack=False); target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())
        # Check if Strategy 1 already worked
        b_drop = chess.Board(); b_drop.turn = bool(int(starter_s)); b_drop.castling_rights = after_push.castling_rights
        for u in opening[:-2]: b_drop.push_uci(u)
        ok1 = False
        if b_drop.piece_type_at(chess.Move.from_uci(opening[-1]).from_square) == chess.PAWN:
            q = b_drop.copy(stack=False)
            ok1 = True
            for ki, mv in enumerate([D_mv, reply_m, cap_mv, n_mv, chess.Move.from_uci(opening[-2]), chess.Move.from_uci(opening[-1])]):
                if not q.is_legal(mv): ok1 = False; break
                q.push(mv)
                if ki == 0 and ((tag, q.board_fen()) in FORCED or q.has_legal_en_passant()): ok1 = False; break
            if ok1 and not (key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0): ok1 = False
        if ok1:
            continue
        # Inspect this remaining case!
        # Can we remove a White pawn move (like h2h3, a2a3, f2f3) AND some Black move from `opening`?
        # Look at where White's rooks are in `target`:
        w_rooks = tuple(sorted(chess.square_name(sq) for sq in target.pieces(chess.ROOK, chess.WHITE)))
        b_rooks = tuple(sorted(chess.square_name(sq) for sq in target.pieces(chess.ROOK, chess.BLACK)))
        # Strategy 2: Check if moving `Rh1-h2` (or `Ra1-a2`) out of `opening` and playing `[D, reply, cap, n_mv, m_b, h2h3]` works? No, `Rh2` must move AFTER `h2h3`!
        # WAIT A SECOND! What if we move `reply_m` LAST, and play `D, [w_wait], cap, n_mv, [b_move], reply_m`?
        # Wait: earlier we found NO `b_move` because Black's rooks/knights were frozen in `2915` (tag 10).
        # What about `2920` (and the 303 cases)? What pieces of Black are NOT frozen in `2920`?!
        # Try ANY Black move `b_pre` retracted from `target - reply_m` (i.e. `after_push`)!
        # Wait: in `after_push`, `opening[-2]` was `g6h8` (or `h3g1`), and `Rh2` is on `h2` (`h1h2`)!
        # Check what White/Black rooks are on!
        solrev303_info[(tag, w_rooks, b_rooks, opening[-2], opening[-1])] += 1

print(f"\n[4] Remaining 303 solreverse cases breakdown (top 12):")
for k, v in solrev303_info.most_common(12):
    print(f"  {k}: {v}")
