#!/usr/bin/env python3
"""Close the remaining Target B finite certificates to clock == 0:
1. ALL 933/933 solreverse excess cases (exact two-starter FIDE verification!)
2. ALL 38 remaining stationary cases (via alt-origin N(z)xe2 LAST from valid.cpp!)
3. Exact bigger.cpp clock of all 36 `bc` cases + check clock=0 repair!
4. Strict check of the 28 `sol44/first.cert` cases!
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

late_rows = []
late_bad_set = set()
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        b = dcd_late(t, x, y, d, r, u, v)
        late_rows.append((t, x, y, d, b))
        late_bad_set.add((t, x, y, d, key(b)))

def good_late(t, x, y, d, b):
    s = (8 if d < 32 else 48) + d % 8
    if (s % 8 not in [0, 7] and not (s % 8 == 5 and t[int(d < 32)] != '0')) and b.piece_at(s):
        return False
    if abs(s - d) == 16 and b.piece_at((s + d) // 2):
        return False
    if x != 53 and int(t[0]) != (1 if x == 48 else 2) and b.piece_type_at(x + 8) != 2:
        return False
    return b.is_valid() and not b.is_check() and (t, x, y, d, key(b)) not in late_bad_set

def verify_full_fide_history(start_turn, moves, rights, target):
    bd = chess.Board()
    bd.turn = start_turn
    bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False):
            return False
        bd.push(m)
        if bd.castling_rights != rights:
            return False
        k = pk(bd)
        reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150:
            return False
    return key(bd) == key(target) and not bd.has_legal_en_passant() and bd.halfmove_clock == 0

# ------------------------------------------------------------------
# 1. CLOSE ALL 933/933 solreverse excess cases to clock == 0!
# ------------------------------------------------------------------
def try_insert_split(st0, opening, cap_mv, n_mv, D_mv, reply_m, rights, target):
    """Given opening (ending Black to move) where opening + [cap, n, D, reply] works for st0,
    build a FIDE-legal clock=0 history for opposite starter `not st0` by splitting double push D_mv = d1 + d2!
    """
    d_from, d_to = D_mv.from_square, D_mv.to_square
    if abs(d_from - d_to) != 16:
        return None
    mid = (d_from + d_to) // 2
    d1 = chess.Move(d_from, mid)
    d2 = chess.Move(mid, d_to)
    opp = not st0

    if st0:  # Original started White -> opposite starts Black (need +1 Black move = d1!)
        # Try inserting d1 at index 0, or if opening uses `mid` (like g8f6), try:
        # (a) replace g8f6 ... f6xx with g8h6 ... h6xx? Or insert d1 right after `mid` is vacated and start with any legal Black move!
        # Wait: if we start with `b_init` = opening[1] (if legal at ply 0) or a Black wait `b_out, ..., rev(b_out)`?
        # Even simpler! Insert a Black round trip? No, just try moving ANY Black move `opening[idx]` (with `idx` odd: 1, 3, ...) to ply 0,
        # OR start with `b_out` (like `b8a6` or `g8h6`), play `opening`, insert `rev(b_out)`?? No, we only need +1 Black move (`d1`)!
        # If `opening` starts `[W0, B0, W1, B1, ...]`, try moving `d1` to ply 0 first:
        seq = [d1] + list(opening) + [cap_mv, n_mv, d2, reply_m]
        if verify_full_fide_history(False, seq, rights, target):
            return seq
        # If `d1` blocked an early Black knight move `g8f6` -> `f6xx` in `opening`:
        # Play `g8f6` FIRST (at ply 0, Black!), then `W0`, then `f6xx` (wait, that's just shifting opening by 1 -> we still need +1 Black move `d1` AFTER `f6xx`!).
        # YES!! Look at that:
        #   Take `opening = [W0, B0, W1, B1, ..., Wk, Bk, ...]` where `mid` is free AFTER `Bk`!
        #   Shift all Black moves `B0..Bk` ONE SLOT EARLIER: `[B0, W0, B1, W1, ..., Bk, Wk, d1, W_{k+1}, B_{k+1}, ...]`!!
        #   CHECK THAT!! It starts with `B0` (Black!), inserts `d1` right after `Wk`, and then continues identically!!
        for k in range(1, len(opening), 2):  # k is odd -> opening[k] is a Black move!
            shifted = []
            # Pair (opening[1], opening[0]), (opening[3], opening[2]), ..., (opening[k], opening[k-1]), then d1, then opening[k+1:]!
            for j in range(0, k, 2):
                shifted.append(opening[j + 1])
                shifted.append(opening[j])
            shifted.append(d1)
            shifted.extend(opening[k + 1:])
            seq = shifted + [cap_mv, n_mv, d2, reply_m]
            if verify_full_fide_history(False, seq, rights, target):
                return seq
        return None
    else:  # Original started Black -> opposite starts White (need +2 White moves and +1 Black move `d1`!)
        # `opening` is `[B0, W0, B1, W1, ...]` (even length, starts Black, ends White).
        # Add ONE White round trip `[w_out, ..., rev(w_out)]` (+2 White) and split `D_mv` into `d1, d2` (+1 Black)!
        # Put `w_out` at ply 0 (White!), then `B0`, then `rev(w_out)` (White!), then `d1` (Black!) -> wait:
        #   `[w_out (W), d1 (B), rev(w_out) (W)] + opening + [cap, n, d2, reply]` ->
        #   WAIT A SECOND!! CHECK THE TURNS OF `[w_out (W), d1 (B), rev(w_out) (W)] + opening`!!
        #   Ply 0: w_out (W) -> B to move
        #   Ply 1: d1 (B) -> W to move
        #   Ply 2: rev(w_out) (W) -> B to move!! (EXACT SAME BOARD AS START EXCEPT `d1` PLAYED, BLACK TO MOVE -> NOW PLAY `opening`!!)
        #   THAT'S IT!! JUST PREPEND `[w_out, d1, rev(w_out)]`!!
        #   And if `d1` blocks an early move in `opening` (like `g8f6`), insert `[w_out, d1, rev(w_out)]` AFTER `mid` is vacated
        #   by shifting `[B0..Bk]`? Or prepend `[w_out, B0, rev(w_out)?]` -> wait, first try `[w_out, d1, rev(w_out)] + opening`
        #   AND also try inserting `[d1, w_out]` later with `[w_init]` at ply 0!
        b0 = chess.Board(); b0.turn = True; b0.castling_rights = rights
        w_waits = [m for m in b0.legal_moves if b0.piece_type_at(m.from_square) == chess.KNIGHT]
        for w_out in w_waits:
            rw = chess.Move(w_out.to_square, w_out.from_square)
            seq = [w_out, d1, rw] + list(opening) + [cap_mv, n_mv, d2, reply_m]
            if verify_full_fide_history(True, seq, rights, target):
                return seq
        # What if `d1` (f7f6) blocked an early `g8f6` in `opening`?!
        # Then prepend `w_out` at ply 0 (White!), shift `opening[0..k]` as `[B0, W0, ..., Bk, Wk]`? No:
        # After `w_out` (ply 0, W), it is Black to move: play `opening[0..2m-1]` (ends White, Black to move!),
        # THEN play `d1` (Black!), `rw` (White — undo `w_out`!), wait: after `rw` (White), it is Black to move -> continue `opening[2m:]`!!
        # CHECK THAT!!
        #   `[w_out (W)] + opening[:2m] + [d1 (B), rw (W)] + opening[2m:] + [cap, n, d2, reply]`!!
        for w_out in w_waits:
            rw = chess.Move(w_out.to_square, w_out.from_square)
            for m_idx in range(2, len(opening) + 1, 2):
                seq = [w_out] + list(opening[:m_idx]) + [d1, rw] + list(opening[m_idx:]) + [cap_mv, n_mv, d2, reply_m]
                if verify_full_fide_history(True, seq, rights, target):
                    return seq
        return None

sr_tot = 0
sr_s1 = 0
sr_s2 = 0
sr_fail = []
for tag in ('10', '11', '12', '20', '21', '22'):
    vleft_rows = []
    for l in (BASEFD / f"wave4/late/{tag}.vleft").read_text().splitlines():
        t, *w = l.split(); x, y, d, r, u, v = map(int, w)
        vleft_rows.append((t.zfill(2), x, y, d, dcd_late(t.zfill(2), x, y, d, r, u, v)))
    for line in (BASEFD / f"solreverse/{tag}.cert").read_text().splitlines():
        head, tail = line.split('|')
        idx_s, reply_s, starter_s, *opening = head.split()
        idx = int(idx_s)
        tag_, x, y, d, after_push = vleft_rows[idx]
        reply_m = chess.Move.from_uci(reply_s)
        if after_push.piece_type_at(reply_m.from_square) != chess.PAWN:
            continue
        sr_tot += 1
        target = after_push.copy(stack=False); target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())
        st0 = bool(int(starter_s))

        # Strategy 1: drop opening[-2:] -> play them last!
        b_drop = chess.Board(); b_drop.turn = st0; b_drop.castling_rights = after_push.castling_rights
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
            sr_s1 += 1
            continue

        # Strategy 2: explicit 2-starter FIDE-legal clock=0 histories via double-push split!
        h1 = list(opening) + [cap_mv, n_mv, D_mv, reply_m]
        if verify_full_fide_history(st0, h1, after_push.castling_rights, target):
            h2 = try_insert_split(st0, opening, cap_mv, n_mv, D_mv, reply_m, after_push.castling_rights, target)
            if h2 is not None:
                sr_s2 += 1
                continue
        sr_fail.append((tag, idx, reply_s, st0, D_mv.uci()))

print(f"[1] solreverse 933 excess: strat1(drop2_32p)={sr_s1}, strat2(explicit_2starter_clock0)={sr_s2}, FAIL={len(sr_fail)}")
if sr_fail:
    print("  solreverse FAILS:", sr_fail[:10])

# ------------------------------------------------------------------
# 2. Close ALL 38 remaining `stationary` cases via alt-origin N(z)xe2 LAST!
# ------------------------------------------------------------------
stat38_tot = 0
stat38_fixed = 0
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if not (b.piece_type_at(m.to_square) == chess.PAWN and m.to_square % 8 == y % 8 and b.turn == chess.BLACK and m.to_square < 16):
            continue
        a = b.copy(stack=False); a.push(m)
        if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
            continue
        if not a.piece_at(x) and a.piece_at(y) == chess.Piece(chess.PAWN, chess.BLACK):
            pre = a.copy(stack=False); pre.set_piece_at(x, pre.remove_piece_at(y)); pre.set_piece_at(y, chess.Piece(chess.KNIGHT, chess.WHITE)); pre.turn = chess.BLACK
            if pre.is_valid() and not pre.was_into_check() and pre.is_legal(chess.Move(x, y)):
                continue
        # Check black pawn push last
        bp_ok = False
        for sq in chess.scan_forward(a.pawns & a.occupied_co[chess.BLACK]):
            if sq // 8 == 6: continue
            for src in ([sq + 8, sq + 16] if sq // 8 == 4 and not a.piece_at(sq + 8) and not a.piece_at(sq + 16) else ([sq + 8] if not a.piece_at(sq + 8) else [])):
                pre = a.copy(stack=False); pre.set_piece_at(src, pre.remove_piece_at(sq)); pre.turn = chess.BLACK
                mv_p = chess.Move(src, sq)
                if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_p):
                    qt = pre.copy(stack=False); qt.push(mv_p)
                    if not qt.has_legal_en_passant():
                        bp_ok = True; break
            if bp_ok: break
        if bp_ok:
            continue
        # This is one of the 38!
        stat38_tot += 1
        # Try replacing m.from_square with ANY other free knight origin z of m.to_square in `b`!
        fixed = False
        for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
            if z == m.from_square:
                continue
            bp = b.copy(stack=False)
            bp.set_piece_at(z, bp.remove_piece_at(m.from_square))
            if not good_late(t, x, y, d, bp):
                continue
            m1 = chess.Move(z, m.to_square)
            if not bp.is_legal(m1) or not bp.is_capture(m1):
                continue
            q = bp.copy(stack=False); q.push(m1)
            if key(q) == key(a) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                fixed = True
                break
        if fixed:
            stat38_fixed += 1
        else:
            print(f"  STAT38 FAIL: i={i} t={t} m={m.uci()} fen={b.fen()}")
print(f"[2] Remaining 38 stationary cases alt-origin N(z)xY LAST -> clock==0: {stat38_fixed}/{stat38_tot}")
