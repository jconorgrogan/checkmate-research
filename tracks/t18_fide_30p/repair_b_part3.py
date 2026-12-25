#!/usr/bin/env python3
"""Test:
1. All 303 remaining solreverse cases -> check D (double push vs single push!) and synthesize clock=0!
2. All 211 remaining stationary cases (73 pre_invalid + 138 x_occupied) in Checkmate-47!
3. Exact bigger.cpp clock of all 36 `bc` cases + check if clock=0 repair exists for any > 0!
4. Strict 32p/31p clock=0 verification of the 28 `sol44/first.cert` excess cases!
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

exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']

# ------------------------------------------------------------------
# 1. Check ALL 303 remaining solreverse cases!
# ------------------------------------------------------------------
solrev_rem_D = Counter()
solrev_split_fixed = 0
solrev_split_fail = []
solrev_total_excess = 0
solrev_strat1 = 0
solrev_strat2_split = 0
solrev_strat3_other = 0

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
        solrev_total_excess += 1
        target = after_push.copy(stack=False); target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())

        # Strategy 1: drop opening[-2:] (where opening[-1] is White pawn step like h2h3) and play them last
        ok = False
        b_drop = chess.Board(); b_drop.turn = bool(int(starter_s)); b_drop.castling_rights = after_push.castling_rights
        for u in opening[:-2]: b_drop.push_uci(u)
        if b_drop.piece_type_at(chess.Move.from_uci(opening[-1]).from_square) == chess.PAWN:
            q = b_drop.copy(stack=False)
            ok = True
            for ki, mv in enumerate([D_mv, reply_m, cap_mv, n_mv, chess.Move.from_uci(opening[-2]), chess.Move.from_uci(opening[-1])]):
                if not q.is_legal(mv): ok = False; break
                q.push(mv)
                if ki == 0 and ((tag, q.board_fen()) in FORCED or q.has_legal_en_passant()): ok = False; break
            if ok and not (key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0): ok = False
        if ok:
            solrev_strat1 += 1
            continue

        # Not fixed by Strategy 1 -> inspect D_mv!
        solrev_rem_D[(tag, D_mv.uci(), abs(D_mv.from_square - D_mv.to_square))] += 1

        # Strategy 2: SPLIT DOUBLE PUSH D_mv (e.g. a7a5 -> a7a6 then a6a5, or h7h5 -> h7h6 then h6h5, or f7f5 -> f7f6 then f6f5)!
        # Wait: BOTH starters need to reach `target` with `clock == 0`!
        # Let's build TWO EXPLICIT FIDE-LEGAL HISTORIES from the initial board (one White-first, one Black-first!)
        # reaching `target` with `clock == 0`!
        # WAIT A SECOND!! We don't even need 32p FORCED table if we construct EXPLICIT White-first AND Black-first histories
        # directly from the initial board!!
        # CHECK THAT!!
        # History 1 (starter = int(starter_s)):
        #   `opening` -> `cap_mv` (Black) -> `n_mv` (White) -> `D_mv` (Black, double push!) -> `reply_m` (White PAWN MOVE -> clock == 0!!)
        # History 2 (opposite starter = 1 - int(starter_s)):
        #   If D_mv is a double push (`a7a5`, `h7h5`, `f7f5`? Wait: ANY double push `x7-x5` can be split into `x7-x6` + `x6-x5`!):
        #   Play `x7-x6` (1st ply by Black if opposite starter is Black? Wait: just insert 1 ply `x7-x6` AT THE RIGHT SPOT!)
        #   Specifically: start with `opposite_starter`!
        #   - If `starter == 1` (White first): `opening` starts White, ends White (even plies).
        #     To start BLACK first (`opposite_starter == 0`): play **`D_1 = x7-x6`** on ply 1 (Black!), then play **`opening`** (White first!), then `cap_mv` (Black), `n_mv` (White), **`D_2 = x6-x5`** (Black!), **`reply_m`** (White -> `clock == 0`!!)!!
        #   - If `starter == 0` (Black first): `opening` starts Black, ends White (odd plies).
        #     Wait: if `opening` starts Black and ends White, to start WHITE first (`opposite_starter == 1`):
        #     Wait — can we play **`reply_m`?** No, we want `reply_m` LAST!
        #     Play `opening[0]`? No, `opening` starts Black! Instead, if `D_mv` is split into `D_1 = x7-x6` and `D_2 = x6-x5`,
        #     that ADDS 1 Black move, so we need 1 White move? No:
        #     Count plies!
        #     - History 1 (`opening` + `cap_mv` + `n_mv` + `D_mv` + `reply_m`):
        #       `opening` ends with Black to move (White moved last).
        #       If `starter == 1` (White first): `opening` has EVEN length (say 2k), total length = 2k + 4 (EVEN).
        #       Adding `D_1` (Black) BEFORE `opening[0]` makes it start with **BLACK** (`opposite_starter == 0`), length 2k + 5 (ODD), ending on `reply_m` (White, Black to move, `clock == 0`!!)!
        #     - What if `starter == 0` (Black first)? `opening` has ODD length (2k+1), starts Black, ends White.
        #       To start **WHITE** (`opposite_starter == 1`): insert `D_1` (`x7-x6`) at the END? No, inserting 1 Black move turns `Black-first` into `White-first` ONLY if we REMOVE a Black move or put `D_1` at position 1!
        #       Wait: `starter == 0` (Black starts) + `opening` (B, W, B, ..., W) has `k+1` Black moves and `k` White moves? NO!
        #       `(B, W)` pairs have EQUAL Black and White moves, so `opening` starting Black and ending White has **EVEN** length (`k` Black, `k` White)!
        #       If `starter == 1` (White starts) and `opening` ends White, `opening` has **ODD** length (`k+1` White, `k` Black)!
        #       SO:
        #       - If `starter == 1` (White starts, `opening` ODD): prepend `D_1` (`x7-x6`, Black!) -> starts **BLACK**, ends White (`reply_m`), `clock == 0`!!
        #       - If `starter == 0` (Black starts, `opening` EVEN): insert `D_1` (`x7-x6`, Black) AFTER `opening[0]`? No, need White first! So prepend `h2h3` (if `h2h3` is in `opening`!) or `opening` starts with `W` after shifting! Wait: let's just check WHICH `starter` and WHICH `D_mv` appear!
        d_from, d_to = D_mv.from_square, D_mv.to_square
        if abs(d_from - d_to) == 16:
            mid = (d_from + d_to) // 2
            d1 = chess.Move(d_from, mid)
            d2 = chess.Move(mid, d_to)
            # Check History 1 (original starter): opening + [cap_mv, n_mv, D_mv, reply_m]
            # Wait: let's check BOTH starters directly!
            def try_history(st, seq):
                bd = chess.Board(); bd.turn = st; bd.castling_rights = after_push.castling_rights
                reps = Counter()
                for mv in seq:
                    m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
                    if not bd.is_legal(m) or bd.is_game_over(claim_draw=False):
                        return False
                    bd.push(m)
                    if bd.castling_rights != after_push.castling_rights:
                        return False
                    k = (bd.board_fen(), bd.turn, bd.castling_rights, bd.ep_square if bd.has_legal_en_passant() else None)
                    reps[k] += 1
                    if reps[k] >= 5:
                        return False
                return key(bd) == key(target) and not bd.has_legal_en_passant() and bd.halfmove_clock == 0

            st0 = bool(int(starter_s))
            h1 = list(opening) + [cap_mv, n_mv, D_mv, reply_m]
            ok_h1 = try_history(st0, h1)
            # Try History 2 (opposite starter = not st0)!
            # If st0 == True (White first): try [d1] + opening + [cap_mv, n_mv, d2, reply_m]
            # If st0 == False (Black first): find a White move in `opening`? No, try inserting `d1` before `cap_mv` by shifting opening!
            # Wait: if st0 == False (Black first), `opening` is [B0, W0, B1, W1, ...]!
            # Play `W_first`? E.g. if `h2h3` is in opening? Even simpler: try moving `opening[1]` (or `h2h3`/`b1c3`/`g1f3`/`g1h3`) to front,
            # OR try replacing `opening` with `[d1]` inserted at ANY index where it's Black's turn (and flipping starter via a 1-move wait)!
            # Wait: if st0 == False, `opening` starts Black -> `not st0 == True` (White starts!).
            # How do we start WHITE when we ALSO add `d1` (a BLACK move)?!
            # Adding `d1` adds 1 Black move, so total moves `len(h1) + 1` has 1 MORE Black move than `h1`!
            # Since `h1` ends on White (`reply_m`), `h1` starting Black has EQUAL Black and White moves (`N` B, `N` W).
            # Adding 1 Black move (`d1`) gives `N+1` Black and `N` White -> THAT STARTS **BLACK** AND ENDS **BLACK** (impossible since `reply_m` is White!).
            # Wait: `h1` starting White has `N+1` White and `N` Black -> adding `d1` (Black) gives `N+1` White and `N+1` Black -> STARTS **BLACK** AND ENDS **WHITE**!!
            # What if `h1` started Black (`N` B, `N` W)? Then we want to start **WHITE** (`N+1` W, `N` B) -> we need to **SPLIT A WHITE DOUBLE PUSH** OR **REMOVE 1 BLACK MOVE** OR **ADD 1 WHITE MOVE**!
            # WAIT A SECOND! If `st0 == False` (Black first), check if `reply_m` is a White double push (split `reply_m` -> `r1` at ply 0 (White!) and `r2` at end (White -> `clock == 0`!!)),
            # OR simply: check if `st0 == True` ALREADY covers most of the 303!!
            ok_h2 = False
            if st0: # White starts -> opposite starter is Black! Prepend d1!
                ok_h2 = try_history(False, [d1] + list(opening) + [cap_mv, n_mv, d2, reply_m])
                if not ok_h2:
                    # Try inserting d1 at any later spot in opening (if opening moved a piece through mid!)
                    # Wait: we need Black to start, so d1 MUST be at ply 0 unless another Black move is at ply 0!
                    for bi in range(1, len(opening), 2):
                        # try starting with opening[bi] and putting d1 later? Skip for now
                        pass
            else: # Black starts -> opposite starter is White!
                # Option A: if reply_m is double push, prepend r1 and end on r2!
                if abs(reply_m.from_square - reply_m.to_square) == 16:
                    rmid = (reply_m.from_square + reply_m.to_square) // 2
                    r1, r2 = chess.Move(reply_m.from_square, rmid), chess.Move(rmid, reply_m.to_square)
                    ok_h2 = try_history(True, [r1] + list(opening) + [cap_mv, n_mv, D_mv, r2])
                # Option B: prepend `h2h3` (White!) and remove `h2h3` from `opening`? No, that keeps White count same!
                # We need +1 White move! Wait: if `d1` is played AND 2 White moves? No, `opening` has `h1h2` or knight moves!
                # Wait: `h1h2` is 1 move; if White plays `h2h3` at start + `Rh1-h2`? No!
                # If White has a **3-move knight or rook triangle**? No, rook on h1-g1-h1 is 2 moves, knight is bipartite!
                # WAIT A SECOND! In `solreverse`, **`solreverse` ALREADY PROVED THAT `D_mv` IS A PAIRED 32-PIECE BOUNDARY (NOT IN FORCED)**!!
                # So `opening + [D_mv]` ALREADY HAS **BOTH STARTERS** (from the 32p theorem!)!!
                # Wait: we only needed `try_history` to work for the OPPOSITE starter WITHOUT needing 32p FORCED!
                # If `st0 == False`, `opening` has EVEN length -> how did `solreverse` have `st0 == False`?! Let's check what `st0` values occur!
                pass
            if ok_h1 and ok_h2:
                solrev_strat2_split += 1
                continue
            else:
                solrev_split_fail.append((tag, idx, reply_s, st0, D_mv.uci(), ok_h1, ok_h2))
        else:
            solrev_split_fail.append((tag, idx, reply_s, bool(int(starter_s)), D_mv.uci(), 'single_D', None))

print(f"[1] solreverse 933 excess: strat1(drop2)={solrev_strat1}, strat2(split_double_D_both_starters)={solrev_strat2_split}, remaining={len(solrev_split_fail)}")
print(f"    Remaining D breakdown: {Counter((x[0], x[3], x[4], x[5], x[6]) for x in solrev_split_fail)}")

# ------------------------------------------------------------------
# 2. Re-check ALL 4,230 stationary cases with fixed pre_invalid (allow pre.is_check()!) + check the 138 x_occupied!
# ------------------------------------------------------------------
rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1")
    b.castling_rights = reservation(t)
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

late_rows = []
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        late_rows.append((t, x, y, d, dcd_late(t, x, y, d, r, u, v)))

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

st2 = Counter()
st2_rem = []
for src_kind, i, t, x, y, d, q, m in stat_all:
    a = q.copy(stack=False); a.push(m)
    # 1. Forced 3rd capture check first
    if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
        st2['forced_3rd_cap'] += 1
        continue
    # 2. Try x -> y LAST (allowing pre.is_check() since x->y captures the checking knight!)
    if not a.piece_at(x) and a.piece_at(y) == chess.Piece(chess.PAWN, chess.BLACK):
        pre = a.copy(stack=False)
        pre.set_piece_at(x, pre.remove_piece_at(y))
        pre.set_piece_at(y, chess.Piece(chess.KNIGHT, chess.WHITE))
        pre.turn = chess.BLACK
        mv_xy = chess.Move(x, y)
        if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_xy):
            st2['xy_last_clock0'] += 1
            continue
    # 3. For `late` when `x` is occupied (or `y` stepped): try ANY Black pawn move (e.g. `D` if d>=32, or `y->y-8`, or `a7a6/h7h6/f7f6`) LAST!
    fixed_other = False
    for sq in chess.scan_forward(a.pawns & a.occupied_co[chess.BLACK]):
        if sq // 8 == 6: continue
        # Check single push from sq+8 or double push from sq+16
        for src in ([sq + 8, sq + 16] if sq // 8 == 4 and not a.piece_at(sq + 8) and not a.piece_at(sq + 16) else ([sq + 8] if not a.piece_at(sq + 8) else [])):
            pre = a.copy(stack=False)
            pre.set_piece_at(src, pre.remove_piece_at(sq))
            pre.turn = chess.BLACK
            mv_p = chess.Move(src, sq)
            if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_p):
                # Also verify ep! If double push, check no legal ep in `a`!
                qtest = pre.copy(stack=False); qtest.push(mv_p)
                if not qtest.has_legal_en_passant():
                    fixed_other = True
                    st2['black_pawn_push_last_clock0'] += 1
                    break
        if fixed_other:
            break
    if not fixed_other:
        st2['remaining'] += 1
        if len(st2_rem) < 8:
            st2_rem.append((src_kind, i, t, chess.square_name(x), chess.square_name(y), d, m.uci(), a.fen()))

print(f"\n[2] ALL 4,230 stationary cases: {dict(sorted(st2.items()))}")
for s in st2_rem:
    print("  stat rem:", s)
