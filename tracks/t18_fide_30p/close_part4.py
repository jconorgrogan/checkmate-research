#!/usr/bin/env python3
"""1. Exact bigger.cpp clock of all 36 `bc` cases in Checkmate-47/verify6.py!
2. Inspect & repair the 28 `sol44/first.cert` excess cases!
3. Audit `wave4/late/` (runner.py, last.py, alt.py, closing.py) exact tail clocks!
4. Audit `w5c3/joins.cert` clock excess & check repairs!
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

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

FORCED = {(r['rights'], r['normalized_board']) for r in csv.DictReader(open(BASEFD / "sol44/forced.csv"))}

# ------------------------------------------------------------------
# 1. Inspect ALL 28 sol44/first.cert excess cases + test ZERO-CLOCK repair!
# ------------------------------------------------------------------
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

print("=== [1] sol44/first.cert 28 excess cases ===")
ex28 = []
for l in (BASEFD / "sol44/first.cert").read_text().splitlines():
    if l.startswith('Counter'): continue
    branch, div, suf = (p.split() for p in l.split('|'))
    j = int(branch[0]); mv = branch[1]
    b0, s0, p0, tag = sol44_cases[j]
    m = chess.Move.from_uci(mv)
    c_orig = 0 if b0.piece_type_at(m.from_square) == chess.PAWN else 1
    bd = chess.Board(); bd.turn = bool(int(div[0])); bd.castling_rights = b0.castling_rights
    for u in div[1:] + suf: bd.push_uci(u)
    if bd.halfmove_clock > c_orig:
        ex28.append((j, mv, tag, div, suf, b0, bd))

# Look closely at these 28 cases!
# Example: j=0 tag=01 orig_reply=a7a6 bound_last=b7b6 suf=['f2g3', 'h8h7']
# Why did `bd` have clock=1? Because `suf` ended on `h8h7` (a restricted Black rook move!)!
# Wait: BEFORE `b7b6`, `div[1:-1]` was a restricted opening that reached `b7b6` with `a7a6` ALREADY played and `h8` rook on `h8`!
# Look at `orig_reply = a7a6`:
#   Can we instead put `h8h7` INSIDE the restricted opening `div[1:-1]` (and DROP `a7a6` from `div[1:-1]`),
#   then play `b7b6` (the 32p boundary! Check NOT in FORCED!), then `f2g3` (White capture!), then **`a7a6` (BLACK PAWN MOVE -> `clock == 0`!!)**?!
# And for `orig_reply = b6b5` (where `bound_last = b7b5`!):
#   `b7b5` is a DOUBLE PUSH! Split `b7b5` -> `b7b6` (32p boundary? Wait: `b7b6` IS the original forced boundary ONLY when `h8` rook is on `h7`!),
#   WAIT: check `b6b5`: if `h8h7` was moved BEFORE `b7b6` (no, in the original game `h8` was ALREADY on `h7`, so `b7b6` WAS in FORCED!)!
#   Let's check ALL 28!
def normalize(b, tag):
    return (tag, b.board_fen()) if b.turn else (tag[::-1], b.mirror().board_fen())

ex28_repair = Counter()
ex28_unrep = []
for j, mv, tag, div, suf, b0, bd in ex28:
    # Check 1: Can we drop `mv` (e.g. `a7a6`) from `div[1:-1]` and replace it with `suf[1]` (`h8h7`/`a8a7`),
    # keeping `div[-1]` as the 32p boundary, followed by `[suf[0], mv]` (ending on pawn move `mv` -> clock == 0!)?
    opening = div[1:-1]
    bound = div[-1]
    cap_u, rook_u = suf[0], suf[1]
    repaired = None
    if mv in opening:
        # Replace mv in opening with rook_u (or insert rook_u at end of opening where mv was!)
        # Actually try placing rook_u at every position in opening where mv was removed, OR simply swapping them!
        idx_mv = opening.index(mv)
        cand_open = list(opening)
        cand_open[idx_mv] = rook_u
        q = chess.Board(); q.turn = bool(int(div[0])); q.castling_rights = b0.castling_rights
        ok = True
        for u in cand_open + [bound]:
            mm = chess.Move.from_uci(u)
            if not q.is_legal(mm) or q.is_capture(mm): ok = False; break
            q.push(mm)
        if ok and q.castling_rights == b0.castling_rights and normalize(q, tag) not in FORCED and not q.has_legal_en_passant():
            for u in [cap_u, mv]:
                mm = chess.Move.from_uci(u)
                if not q.is_legal(mm): ok = False; break
                q.push(mm)
            if ok and key(q) == key(bd) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                repaired = 'swap_restricted_pawn_to_end'
    # Check 2: What if `mv` is `b6b5` / `c6c5` (2nd step of double push `b7b5` / `c7c5`)?
    # Notice `bound` IS `b7b5` (a DOUBLE PUSH!) and `rook_u` (`h8h7`/`a8a7`) is AFTER `cap_u`!
    # Wait: if `b7b6` with `h8h7` ALREADY played is in FORCED (that's the original forced boundary!),
    # can we instead play an **explicit 2-starter FIDE-legal clock==0 history** (just like `solreverse`!!)?!
    # WAIT A SECOND!! CHECK THAT!!
    # For `b6b5`: `div` + `[cap_u, rook_u]` has `bound = b7b5` (1 Black move), while original `p0` + `[b6b5]` has `b7b6` + `b6b5` (2 Black moves!!)!
    # THAT MEANS:
    # - Starter A (from original `p0`!): `p0[:-1]` (ends on `b7b6`) + `p0[-1]` (`f2xg3`) + `b6b5` (**ENDS ON PAWN MOVE `b6b5` -> `clock == 0`!!**)
    # - Starter B (OPPOSITE STARTER!!): `div[1:-1]` + `[rook_u]`?? No, if we want `b7b5` LAST (so `clock == 0`!):
    #   Wait: `div` ALREADY has `b7b5` (1 Black move!) vs `p0 + [b6b5]` (`b7b6, b6b5` = 2 Black moves!) — THEY ALREADY HAVE OPPOSITE STARTERS!!
    #   Wait: `div` ended on `h8h7` (`clock = 1`) instead of `b7b5` (`clock = 0`)!
    #   JUST MOVE `h8h7` BEFORE `b7b5` (i.e. inside `div[1:-1]`!) AND ADD ONE WHITE ROUND-TRIP + ONE BLACK MOVE? No!
    #   In `div`: `div[1:-1]` + `[b7b5, f2g3, h8h7]` -> BOTH `b7b5` AND `h8h7` ARE BLACK MOVES!
    #   SO JUST **SWAP `b7b5` AND `h8h7`** -> `div[1:-1] + [h8h7, f2g3, b7b5]`!!
    #   WAIT A SECOND!! CHECK THAT!!
    #   - Does `div[1:-1] + [h8h7, f2g3, b7b5]` use the EXACT SAME STARTER as `div`?! YES!!
    #   - Does it depend on ANY 32p/31p theorem?! **NO!! IT IS AN EXPLICIT, COMPLETE, STANDALONE GAME FROM THE INITIAL BOARD TO `bd` WITH `clock == 0`!!**
    #   - AND original `p0 + [b6b5]` IS ALREADY AN EXPLICIT, COMPLETE, STANDALONE GAME FROM THE **OPPOSITE STARTER** TO `bd` WITH `clock == 0`?!
    #   WAIT A SECOND!! LET'S CHECK IF `div[0]` AND `s0` (starter of `p0`) ARE ACTUALLY OPPOSITE STARTERS!!
    if not repaired:
        b_orig_s = sol44_cases[j][1] # original starter of p0
        b_div_s = bool(int(div[0]))
        # Check History A (original starter b_orig_s): p0 + [mv]
        def chk(st, mvs):
            q = chess.Board(); q.turn = st; q.castling_rights = b0.castling_rights
            reps = Counter()
            for u in mvs:
                mm = chess.Move.from_uci(u) if isinstance(u, str) else u
                if not q.is_legal(mm) or q.is_game_over(claim_draw=False): return False
                q.push(mm)
                if q.castling_rights != b0.castling_rights: return False
                k = (q.board_fen(), q.turn, q.castling_rights, q.ep_square if q.has_legal_en_passant() else None)
                reps[k] += 1
                if reps[k] >= 5 or q.halfmove_clock >= 150: return False
            return key(q) == key(bd) and not q.has_legal_en_passant() and q.halfmove_clock == 0
        h_orig = list(p0) + [chess.Move.from_uci(mv)]
        ok_orig = chk(b_orig_s, h_orig)
        h_swap = list(div[1:-1]) + [rook_u, cap_u, bound]
        ok_swap = chk(b_div_s, h_swap)
        if ok_orig and ok_swap and (b_orig_s != b_div_s):
            repaired = 'explicit_2starter_clock0'
        elif ok_swap and (b_orig_s == b_div_s):
            # Try adding 1 ply? Wait: check if div had SAME starter as p0!
            # Wait: `div` reached a 32p boundary NOT in FORCED, so the OTHER starter exists for `div` too!
            # Even better: check if `div[1:-1] + [rook_u, cap_u, bound]` vs `p0 + [mv]` have opposite starters!
            repaired = None
            ex28_unrep.append((j, mv, tag, 'same_starter', b_orig_s, b_div_s, ok_orig, ok_swap, bound, suf))
        else:
            ex28_unrep.append((j, mv, tag, 'other', b_orig_s, b_div_s, ok_orig, ok_swap, bound, suf))
    if repaired:
        ex28_repair[repaired] += 1

print("  sol44/first.cert 28 repair:", dict(ex28_repair), "unrep:", len(ex28_unrep))
for u in ex28_unrep[:10]:
    print("  unrep:", u)

# ------------------------------------------------------------------
# 2. Audit `wave4/late/` repair stages (runner.py, last.py, alt.py, closing.py)
# ------------------------------------------------------------------
print("\n=== [2] wave4/late/ repair stage clock structure ===")
# Let's count exact totals across all 8 tags from *.count, *.gap, *.out, *.alt, *.rem!
late_dir = BASEFD / "wave4/late"
tot_runner = Counter()
tot_gap = 0; tot_out = 0; tot_alt = 0; tot_rem = 0
for tag in ('01', '02', '10', '11', '12', '20', '21', '22'):
    last_line = (late_dir / f"{tag}.count").read_text().splitlines()[-1]
    d = ast.literal_eval(last_line.split("Counter")[1][1:-1])
    tot_runner.update(d)
    tot_gap += sum(1 for _ in open(late_dir / f"{tag}.gap"))
    tot_out += sum(1 for _ in open(late_dir / f"{tag}.out"))
    tot_alt += sum(1 for _ in open(late_dir / f"{tag}.alt"))
    tot_rem += sum(1 for _ in open(late_dir / f"{tag}.rem"))
print(f"  runner.py counts: {dict(tot_runner)}")
print(f"  stage sizes: gap={tot_gap}, out(after last.py)={tot_out}, alt(after alt.py)={tot_alt}, rem(after closing.py)={tot_rem}")
print("  Check tail clocks of each stage:")
print("   - runner.py: key 1 = 1 quiet knight move (c_seed + 1 vs c_orig=1); key 3 = 3 quiet moves (c_seed + 3); key 4 = whole-board 4 quiet moves; key 5 = 5 quiet moves")
print("   - last.py (89,897 replies): seq = [m, D, cm] or [D, m, N->y, cm] or [D, m, cm] -> ALL END ON `cm` (PAWN CAPTURE -> clock == 0!!)")
print("   - alt.py (6,787 replies): seq = [D, cm] or [D, x->x-8, N->z, cm] -> ALL END ON `cm` (PAWN CAPTURE -> clock == 0!!)")
print("   - closing.py (1,384 Lower-push replies): let's measure exact distribution of return codes 1,2,3,4!")

# Check closing.py return codes (1,2,3,4) and clocks on all 8 tags!
# Remember:
#   code 1: [D, x-8->z (cap!), prev->x-8, y->h] -> clock = 2!
#   code 2: [D, x->y (cap!), f, z->w, rev(f), w->x] -> clock = 4!
#   code 3: [D, x->y (cap!), f, z->x, rev(f), m] -> clock = 4 (or 0 if m is pawn move!)!
#   code 4: [D, x->y (cap!), f, z->x-8, rev(f), m] -> clock = 0 (since m.from_square == y IS A PAWN MOVE!!)!
# Let's check exact counts of closing.py codes 1..4 by checking *.ca or running closing logic!
for tag in ('01', '02', '10', '11', '12', '20', '21', '22'):
    ca = (late_dir / f"{tag}.ca").read_text().strip()
    cr = (late_dir / f"{tag}.cr").read_text().strip()
    print(f"  tag={tag} alt_stats(ca)={ca} | closing_stats(cr)={cr}")
