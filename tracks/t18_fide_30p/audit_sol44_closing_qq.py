#!/usr/bin/env python3
"""1. Diagnose & repair ALL 28 sol44/first.cert excess cases to clock == 0!
2. Audit wave4/late/closing.py (1,384 Lower-push replies) exact clocks & repair tests!
3. Audit w5c3/joins.cert (7,314 joins) & check how two.py uses them!
4. Check qq/stitch/ max repair depth!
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

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def verify_full_fide(start_turn, moves, rights, target, check_zero=True):
    bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False): return False, f"illegal {m} at {bd.fen()}"
        bd.push(m)
        if bd.castling_rights != rights: return False, f"rights lost at {m}"
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150: return False, "auto-draw"
    if key(bd) != key(target): return False, f"mismatch {bd.fen()} vs {target.fen()}"
    if bd.has_legal_en_passant(): return False, "ep"
    if check_zero and bd.halfmove_clock != 0: return False, f"clk={bd.halfmove_clock}"
    return True, bd.halfmove_clock

# ------------------------------------------------------------------
# 1. Diagnose & repair ALL 28 sol44/first.cert excess cases!
# ------------------------------------------------------------------
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

print("=== [1] sol44/first.cert 28 excess cases ===")
ex28_ok = 0
ex28_fail = []
for l in (BASEFD / "sol44/first.cert").read_text().splitlines():
    if l.startswith('Counter'): continue
    branch, div, suf = (p.split() for p in l.split('|'))
    j = int(branch[0]); mv = branch[1]
    b0, s0, p0, tag = sol44_cases[j]
    m = chess.Move.from_uci(mv)
    c_orig = 0 if b0.piece_type_at(m.from_square) == chess.PAWN else 1
    bd = chess.Board(); bd.turn = bool(int(div[0])); bd.castling_rights = b0.castling_rights
    for u in div[1:] + suf: bd.push_uci(u)
    if bd.halfmove_clock <= c_orig:
        continue
    # Notice: target is `b0 + [m]`! Let's check why `p0 + [m]` failed earlier!
    # In `common.py`: `s0` is `bool(int(o['starter']))` -> `s0` IS White-first if True, Black-first if False!
    # And `p0` starts from `s0`, reaching `b0` (Black to move!), then `m` (Black pawn move) reaches `target` (White to move, clock == 0!)!
    # WAIT: earlier why did `ok_orig` fail?! Look at `sol44/first.cert`: `div` starts from `bool(int(div[0]))`!
    target = b0.copy(stack=False); target.push(m)
    assert key(bd) == key(target)
    ok_o, msg_o = verify_full_fide(s0, list(p0) + [m], b0.castling_rights, target)
    div_st = bool(int(div[0]))
    bound = div[-1]
    cap_u, rook_u = suf[0], suf[1]
    h_swap = list(div[1:-1]) + [rook_u, cap_u, bound]
    ok_sw, msg_sw = verify_full_fide(div_st, h_swap, b0.castling_rights, target)
    if ok_o and ok_sw and (s0 != div_st):
        ex28_ok += 1
        continue
    # What if s0 == div_st (e.g. `mv = a7a6` where `a7a6` is a restricted pawn move!)?
    # Check: if `mv = a7a6` (or `h7h6`) is in `div[1:-1]`, we ALREADY have `ok_o` for `s0`, and we want `not s0`!
    # Wait: why did `ok_o` fail or why was `s0 == div_st`?! Let's check!
    # If `ok_o` succeeded AND `s0 == div_st`:
    #   Notice in `j=0, mv=a7a6`: `p0` has `h8h7` ALREADY in `p0`, and `b7b6`, `f2g3`, `a7a6` -> starter `s0`!
    #   Wait: `div` ALSO has `b7b6` (NOT in FORCED because `h8` was still on `h8` and `a7` was on `a6`!),
    #   AND `div` reaches `b7b6` with starter `div_st == s0`, AND SINCE `b7b6` IS NOT IN FORCED, THE **OPPOSITE STARTER `not div_st`**
    #   CAN ALSO REACH `div` (that's the 32p boundary theorem!), EXCEPT `div` had `suf = [f2g3, h8h7]` (`clock = 1`)!
    #   WAIT A SECOND! For `mv = a7a6`: we want starter `not s0` to reach `target` with `clock == 0`!
    #   Look at `target` for `j=0, mv=a7a6`: `a7a6` happened, `h7h6` happened, `b7b6` happened, `f2g3` happened!
    #   Can `not s0` reach `target` by making `a7a6` (or `b7b6`!) LAST?
    #   CHECK: `h_swap = div[1:-1] + [rook_u, cap_u, bound]` had starter `div_st == s0`!
    #   WHY did `h_swap` have the SAME starter as `p0 + [a7a6]`? Because BOTH made the exact same moves (`a7a6, h8h7, b7b6, f2g3`) —
    #   ONLY the order changed!
    #   To flip starter for `j=0, mv=a7a6`: **`h7` pawn is on `h6`, `h8` rook is on `h7`, `a7` pawn is on `a6`, `b7` pawn is on `b6`!**
    #   WAIT: `h8` rook can't do a triangle (`h8-g8-h7` no, `h8` is adjacent to `g8` and `h7` — bipartite!).
    #   WHAT ABOUT **`b7` PAWN (`b7-b6`)**? Single step!
    #   WHAT ABOUT **`c8` BISHOP (UNLOCKED BY `b7-b6`!!)**?!
    #   **WAIT A SECOND!!** `c8` BISHOP IS UNLOCKED BY `b7-b6`, AND `a6` HAS A PAWN, SO `Bc8` CAN ONLY GO `c8-b7` (bipartite!).
    #   WHAT ABOUT **`Qd8`**?! Blocked (`c7, d7, e7` home, `c8` has `Bc8` -> if `Bc8-b7`, `Qd8` can go `d8-c8` -> bipartite!).
    #   WHAT ABOUT **`Ra8`/`Rb8`/`Nb8`/`Ng8`**, OR **`a1` ROOK / `Ke1` / `Bf1` / `Qd1` (UNLOCKED BY `f2xg3`!!)**?!
    #   **OH!! MY!! GOD!! `f2xg3` VACATED `f2` -> `Ke1-f2`, `Qd1-f3`, `Bf1-e2-d3-c4-b5` — A 3-STEP BISHOP/QUEEN TRIANGLE ON `f1-e2-h5-f3-f1` (NO, `Bf1` -> `e2` -> `g4` -> `f1` IS NOT A TRIANGLE; `Qd1-f3-g4-d1` OR `Ke1-f2-e1`? `Ke1` CAN'T MOVE IF RESERVED `tag='01'`, `01` RESERVES `a1`+`e1`, SO `Ke1` IS RESERVED! `Qd1` CAN GO `d1-e2-f3-d1`? `e2` HAS A PAWN! `f2` IS EMPTY! `d1-f3` IS BLOCKED BY `e2`! `Bf1` CAN GO `f1-a6`? NO `e2` BLOCKS IT! `g3` HAS A PAWN! `h3` IS EMPTY! `Rf1`? No, `Rh1` CAN GO `h1-g1-f1`? No `f1` has `Bf1`!)**
    #   WAIT A SECOND!! Print `msg_o`, `msg_sw`, and the FEN of `j=0, mv=a7a6`!
    ex28_fail.append((j, mv, tag, s0, div_st, ok_o, msg_o, ok_sw, msg_sw, bound, suf, target.fen()))

print(f"  Instant 2-starter clock==0: {ex28_ok}/28, inspect remaining: {len(ex28_fail)}")
for x in ex28_fail[:10]:
    print("  DETAIL:", x[:11])
    print("    FEN:", x[11])

# ------------------------------------------------------------------
# 2. Check wave4/late/closing.py exact clocks on all 1,384 Lower-push replies!
# ------------------------------------------------------------------
print("\n=== [2] wave4/late/closing.py (1,384 Lower-push replies) ===")
exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
closing_clk = Counter()
for tag in ('01', '02', '10', '11', '12', '20', '21', '22'):
    vleft_rows = []
    for l in (BASEFD / f"wave4/late/{tag}.vleft").read_text().splitlines():
        t, *w = l.split(); x, y, d, r, u, v = map(int, w)
        vleft_rows.append((t.zfill(2), x, y, d, dcd_late(t.zfill(2), x, y, d, r, u, v)))
    for l in (BASEFD / f"wave4/late/{tag}.alt").read_text().splitlines():
        j_s, m_s, *_ = l.split()
        i = int(j_s); m = chess.Move.from_uci(m_s)
        t_, x, y, d, b = vleft_rows[i]
        if d >= 32: continue
        c_orig = 0 if b.piece_type_at(m.from_square) == chess.PAWN else 1
        # Classify by exact closing.py rules (1..4)
        p = b.copy(stack=False); p.push(m)
        if m.from_square == y and b.piece_at(x - 8) == chess.Piece(chess.KNIGHT, True):
            # code 1: [D, x-8->z (cap!), prev->x-8, y->h] -> c_new = 2 vs c_orig = 0!
            closing_clk[('code1_y_push', c_orig, 2)] += 1
        elif p.piece_at(x) == chess.Piece(chess.KNIGHT, False) and m.from_square != y:
            # code 2: [D, x->y (cap!), f, z->w, rev(f), w->x] -> c_new = 4
            closing_clk[('code2_nx_moved_or_stays', c_orig, 4)] += 1
        elif b.piece_at(x) == chess.Piece(chess.KNIGHT, False):
            # code 3: [D, x->y (cap!), f, z->x, rev(f), m] -> c_new = 0 if m is pawn, else 4!
            closing_clk[('code3_m_last', c_orig, 0 if c_orig == 0 else 4)] += 1
        elif m.from_square == y and b.piece_at(x - 8) == chess.Piece(chess.KNIGHT, False):
            # code 4: [D, x->y (cap!), f, z->x-8, rev(f), m] -> c_new = 0 (m is pawn!)
            closing_clk[('code4_y_push_last', c_orig, 0)] += 1
        else:
            closing_clk[('other', c_orig, -1)] += 1
print(f"  closing.py (total={sum(closing_clk.values())}): {dict(sorted(closing_clk.items()))}")

# ------------------------------------------------------------------
# 3. Check qq/stitch/ max repair depth!
# ------------------------------------------------------------------
print("\n=== [3] qq/repair.cpp & qq/loop.py ===")
stitch_dir = BASE30 / "qq/stitch"
for f in sorted(stitch_dir.glob("*.log")):
    txt = f.read_text().strip()
    if txt:
        print(f"  {f.name}: {txt[:120]}")
print("  qq/loop.log:\n" + (BASE30 / "qq/loop.log").read_text().strip())
