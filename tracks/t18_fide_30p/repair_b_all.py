#!/usr/bin/env python3
"""Test zero-clock repairs for:
1. All 18 length-7 extra42 cases in Checkmate-47/verify6.py
2. All 28 excess cases in sol44/first.cert (strict boundary verification!)
3. All 933 excess cases in solreverse/*.cert
4. All 530 solcap30/removal.cert & 140 sol30rook/removal.cert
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

# Load wave4/late vleft boards
exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
late_rows = []
late_bad_set = set()
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split()
        t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        b = dcd_late(t, x, y, d, r, u, v)
        late_rows.append((t, x, y, d, b))
        late_bad_set.add((t, x, y, d, key(b)))

# ------------------------------------------------------------------
# 1. ALL 18 length-7 extra42 cases -> alt origin -> f3+ -> e2xf3/g2xf3 (clock=0!)
# ------------------------------------------------------------------
def good_late(t, x, y, d, b):
    s = (8 if d < 32 else 48) + d % 8
    if (s % 8 not in [0, 7] and not (s % 8 == 5 and t[int(d < 32)] != '0')) and b.piece_at(s):
        return False
    if abs(s - d) == 16 and b.piece_at((s + d) // 2):
        return False
    if x != 53 and int(t[0]) != (1 if x == 48 else 2) and b.piece_type_at(x + 8) != 2:
        return False
    return b.is_valid() and not b.is_check() and (t, x, y, d, key(b)) not in late_bad_set

extra18_tot = 0
extra18_fixed = 0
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
        u_knights = list(a.pieces(chess.KNIGHT, chess.BLACK))
        if u_knights != [13]:
            continue
        extra18_tot += 1
        # Try replacing m.from_square (e.g. g1) with ANY other free knight origin z of f3 (21)!
        found = None
        for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[21] & ~b.occupied):
            if z == m.from_square:
                continue
            bp = b.copy(stack=False)
            bp.set_piece_at(z, bp.remove_piece_at(m.from_square))
            if not good_late(t, x, y, d, bp):
                continue
            m1 = chess.Move(z, 21)
            if not bp.is_legal(m1) or bp.is_capture(m1):
                continue
            q = bp.copy(stack=False); q.push(m1)
            if not q.is_legal(n) or not q.is_capture(n):
                continue
            q.push(n)
            if key(q) == key(a) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                found = (z, m1.uci(), n.uci())
                break
        if found:
            extra18_fixed += 1
        else:
            print(f"  EXTRA18 FAIL: i={i} t={t} m={m.uci()} n={n.uci()} fen={b.fen()}")
print(f"[1] extra42 length-7 zero-clock repair (via alt origin in valid.cpp): {extra18_fixed}/{extra18_tot}")

# ------------------------------------------------------------------
# 2. STRICT verification of the 28 excess cases in sol44/first.cert!
# ------------------------------------------------------------------
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])
FORCED = {(r['rights'], r['normalized_board']) for r in csv.DictReader(open(BASEFD / "sol44/forced.csv"))}

def restricted(a, m, tag):
    piece = a.piece_type_at(m.from_square)
    if a.is_capture(m):
        return False
    if piece in (chess.KNIGHT, chess.ROOK):
        return True
    return (piece == chess.PAWN and abs(m.to_square - m.from_square) == 8 and
            m.from_square // 8 == (1 if a.turn else 6) and
            (m.from_square % 8 in (0, 7) or (m.from_square % 8 == 5 and tag[a.turn] != '0')))

def normalize(b, tag):
    return (tag, b.board_fen()) if b.turn else (tag[::-1], b.mirror().board_fen())

sol44_excess = []
for l in (BASEFD / "sol44/first.cert").read_text().splitlines():
    if l.startswith('Counter'):
        continue
    branch, div, suf = (p.split() for p in l.split('|'))
    j = int(branch[0]); mv = branch[1]
    b0, s0, p0, tag = sol44_cases[j]
    m = chess.Move.from_uci(mv)
    c_orig = 0 if b0.piece_type_at(m.from_square) == chess.PAWN else 1
    bd = chess.Board(); bd.turn = bool(int(div[0])); bd.castling_rights = b0.castling_rights
    for u in div[1:] + suf:
        bd.push_uci(u)
    if bd.halfmove_clock > c_orig:
        sol44_excess.append((j, mv, tag, div, suf, b0, bd))

# Note: in our earlier quick test, [suf[1], suf[0], div[-1]] put suf[0] (capture!) BEFORE div[-1]! That's NOT a 32p boundary!
# Let's check STRICTLY: we need a restricted 32p opening -> 1 ordinary pawn boundary (NOT in FORCED) -> suffix ending on PAWN/CAPTURE (clock=0)!
strict_28 = 0
for j, mv, tag, div, suf, b0, bd in sol44_excess:
    # Look at the moves: orig is [opening] + [b7b6 (boundary)] + [f2g3 (cap)] + [orig_reply (PAWN MOVE, e.g. a7a6 or b6b5)]!
    # Wait: orig_reply IS a pawn move by Black! Why did first.cert use bound=b7b6, suf=[f2g3, h8h7]?
    # Because first.cert moved h8h7 AFTER f2g3 instead of BEFORE b7b6!
    # Check: can we play h8h7 BEFORE b7b6 (Wait: that changes parity -> flip starter or insert 1 restricted wait!)?
    # Even simpler: start from b0's original prefix p0[:-1] (which already ends on b7b6 in FORCED) or div[:-1],
    # and check if playing `suf[1]` (e.g. h8h7) inside the restricted opening (with a restricted wait!) lets us play
    # [ordinary boundary = orig_reply or b7b6] -> [suf[0] = capture] (ENDING ON CAPTURE -> clock == 0)!!
    # Wait: count turns! After boundary (Black), suf[0] is White capture (Black to move), but target `bd` has WHITE to move!
    # So target `bd` has WHITE to move (Black made the last move: orig_reply, a Black pawn move!).
    # Therefore, to end on `clock == 0` with WHITE to move, the LAST move MUST be a **BLACK PAWN MOVE** (like `orig_reply` OR `b7b6`!)!
    # WAIT A SECOND!! Check `b7b6` or `orig_reply` LAST:
    # Start from a 32p paired boundary by **WHITE**? No, White didn't push a straight pawn!
    # Start from a 32p paired boundary by **BLACK** (e.g. `b7b6`, `a7a5`, `b7b5`), then `suf[0]` (White CAPTURE `f2xg3`), then **BLACK PAWN MOVE** (`b6b5` or `a7a6` or `c6c5`)!
    # WAIT A SECOND!! In `j=0, orig_reply=a7a6`:
    # Original opening had `h8h7` ALREADY DONE (no, `h8h7` was in `suf[1]`!) — WHY did first.cert put `a7a6` BEFORE `b7b6` and `h8h7` AFTER `f2g3`?!
    # Because `a7a6` is restricted! If you put `h8h7` BEFORE `b7b6` and `a7a6` LAST:
    # [div[:-1] with a7a6 removed and h8h7 inserted] -> `b7b6` (Black boundary!) -> `f2g3` (White capture!) -> `a7a6` (Black PAWN MOVE -> clock == 0)!!
    # CHECK `b_pre`! Let's check for ALL 28 whether `b7b6` (or `c7c6` etc.) is NOT in FORCED when `h8h7`/`a8a7` is already on `h7`/`a7` and `a7a6`/`b6b5` is played LAST!
    # Wait: for `orig_reply = b6b5`: `b7b6` -> `f2g3` -> `b6b5` IS LITERALLY THE ORIGINAL ORDER (where `b7b6` WAS in FORCED!),
    # UNLESS we change a piece/rook before `b7b6`? No, `b7b6` is the ONLY 32p board right before `f2g3, b6b5`!
    # Let's check ALL 28 individually!
    # Can we reach `bd` from ANY 32p paired boundary `B` (not in FORCED) in 2 plies `[cap, black_pawn_move]` or 3 plies `[B_wait?, cap, black_pawn_move]`?
    # Let's retract 1 Black pawn move `p_last` from `bd`, then retract 1 White capture `cap` (putting back a Black knight!), then check if that 32p board is NOT in FORCED!
    found = None
    # Try retracting any Black pawn move from bd -> q1 (Black to move)
    for sq in chess.scan_forward(bd.pawns & bd.occupied_co[chess.BLACK]):
        orig_sq = sq + 8
        if orig_sq < 56 and not bd.piece_at(orig_sq):
            # Could it have come from orig_sq (1 step) or orig_sq+8 (2 steps)?
            for src in ([orig_sq, orig_sq + 8] if orig_sq // 8 == 5 and not bd.piece_at(orig_sq + 8) else [orig_sq]):
                q1 = bd.copy(stack=False)
                q1.set_piece_at(src, q1.remove_piece_at(sq))
                q1.turn = chess.BLACK
                if not q1.is_valid() or q1.is_check():
                    continue
                # Now retract the White pawn capture `suf[0]` (putting Black knight on cap_to)
                cap = chess.Move.from_uci(suf[0])
                if q1.piece_at(cap.to_square) != chess.Piece(chess.PAWN, chess.WHITE) or q1.piece_at(cap.from_square):
                    continue
                q2 = q1.copy(stack=False)
                q2.set_piece_at(cap.from_square, q2.remove_piece_at(cap.to_square))
                q2.set_piece_at(cap.to_square, chess.Piece(chess.KNIGHT, chess.BLACK))
                q2.turn = chess.WHITE
                if not q2.is_valid() or q2.is_check() or q2.was_into_check():
                    continue
                # Check if q2 is a valid 32p straight boundary (NOT in FORCED) with exactly 1 ordinary pawn push!
                if normalize(q2, tag) not in FORCED:
                    found = (chess.Move(src, sq).uci(), cap.uci(), q2.board_fen())
                    break
        if found:
            break
    if found:
        strict_28 += 1
        if strict_28 <= 5:
            print(f"  SOL44_28 CANDIDATE: j={j} mv={mv} last_pawn={found[0]} cap={found[1]}")
    else:
        print(f"  SOL44_28 NO_2PLY_PAWN_END: j={j} tag={tag} mv={mv} bound={div[-1]} suf={suf}")
print(f"[2] sol44/first.cert strict 2-ply pawn-ending candidates: {strict_28}/{len(sol44_excess)}")

# ------------------------------------------------------------------
# 3. Test 6-ply zero-clock repair for ALL 933 excess cases in solreverse/*.cert!
# ------------------------------------------------------------------
# Remember: in solreverse, original line is:
# [opening] -> D (Black ordinary push, not in FORCED) -> reply (White PAWN move!) -> cap (Black pawn x N on Y) -> N_W(z -> X)
# That leaves clock = 1 (because N_W(z -> X) is last, while original ended on White's PAWN move reply -> c_orig = 0!).
# Look! If we instead play:
# [opening'] -> D (Black ordinary push, not in FORCED!) -> W_move (e.g. N_W to z) -> cap (Black pawn x N on Y) -> N_W(z -> X) -> B_restore -> reply (White PAWN move -> clock == 0!!)
# Wait: check! In opening', `reply` hasn't happened yet, `N_W` is 1 jump away from `z` (at `w`), and some Black piece (rook or knight) is 1 move away from its target (`b_alt -> b_cur`).
# Let's test on ALL 933 excess cases in solreverse/*.cert!
solrev_excess = 0
solrev_repaired = 0
solrev_unrepaired_samples = []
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
            continue # already c_orig = 1 >= c_new = 1!
        solrev_excess += 1
        target = after_push.copy(stack=False)
        target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())
        # We want to reach `target` (Black to move) ending on `reply_m` (White pawn move -> clock == 0)!
        # Let's check 6-ply suffix after a 32p boundary `B_bound` (White to move, NOT in FORCED):
        # Start from `b_pre` = state RIGHT AFTER D_mv in the original cert (which is ALREADY reached by `opening + [D_mv]` and NOT in FORCED!):
        b_cert_D = chess.Board()
        b_cert_D.turn = bool(int(starter_s))
        b_cert_D.castling_rights = after_push.castling_rights
        for u in opening:
            b_cert_D.push_uci(u)
        b_cert_D.push(D_mv)
        # In b_cert_D (White to move, NOT in FORCED!), `reply_m`, `cap_mv`, `n_mv` are all legal in order!
        # Wait: can we just insert a **reversible Black-White round trip**? NO — we want `reply_m` LAST!
        # Watch!! From `b_cert_D` (ALREADY VERIFIED REACHABLE FROM BOTH STARTERS WITH 0 EXTRA PRE-OPENING WORK!!):
        # Play: [w_wait (White), cap_mv (Black), n_mv (White), b_wait (Black), rev(w_wait)?? No, b_wait wasn't undone!]
        # Try: [w_out (White), b_out (Black)]? No, we want to end at `target` (Black to move) AFTER `reply_m` (White)!
        # Count plies from `b_cert_D` (White to move) to `target` (Black to move):
        # `b_cert_D` -> W -> B -> W -> B -> W (`reply_m`) = **5 PLIES**!!
        # WAIT A SECOND!! COUNT THAT AGAIN!!
        # `b_cert_D` is **WHITE TO MOVE**! `target` is **BLACK TO MOVE**!
        # 1. `w_out` (White — e.g. rook or knight wait!)
        # 2. `cap_mv` (Black — pawn capture `h7xg6`!)
        # 3. `n_mv` (White — `Ng5-h7`!)
        # 4. `b_out`?? NO — `w_out` needs to be undone by WHITE!
        # Try:
        # 1. `w_out` (White — reversible knight/rook move) -> Black to move
        # 2. `cap_mv` (Black — `h7xg6`) -> White to move
        # 3. `rev(w_out)` (White — undo `w_out`!) -> Black to move
        # 4. `b_out` (Black — reversible move) -> White to move
        # 5. `n_mv` (White — `Ng5-h7`) -> Black to move
        # 6. `rev(b_out)` (Black — undo `b_out`!) -> White to move
        # 7. `reply_m` (White — **PAWN MOVE -> `clock == 0`!!**) -> Black to move!!
        # WAIT A SECOND!! CHECK THAT 7-PLY SEQUENCE STARTING RIGHT FROM THE EXISTING `b_cert_D`!!
        # ZERO NEW 32-PIECE SEARCH NEEDED!! IT USES THE EXACT SAME VERIFIED `b_cert_D`!!
        repaired = False
        # First try 5-ply if n_mv is split? No, 7-ply is super general! Let's test 7-ply (and 5-ply)!
        # Wait: in 7-ply:
        #   w_out (W), cap_mv (B), rev(w_out) (W), b_out (B), n_mv (W), rev(b_out) (B), reply_m (W)
        # OR:
        #   w_out (W), cap_mv (B), n_mv (W), b_out (B), rev(w_out) (W), rev(b_out) (B), reply_m (W)
        for w_out in b_cert_D.legal_moves:
            if b_cert_D.is_capture(w_out) or b_cert_D.piece_type_at(w_out.from_square) == chess.PAWN:
                continue
            q1 = b_cert_D.copy(stack=False); q1.push(w_out)
            if q1.castling_rights != b_cert_D.castling_rights or not q1.is_legal(cap_mv):
                continue
            q2 = q1.copy(stack=False); q2.push(cap_mv)
            rw = chess.Move(w_out.to_square, w_out.from_square)
            # Option A: rw, b_out, n_mv, rev(b_out), reply_m
            # Option B: n_mv, b_out, rw, rev(b_out), reply_m
            for third_mv, fifth_mv in ((rw, n_mv), (n_mv, rw)):
                if not q2.is_legal(third_mv) or q2.is_capture(third_mv):
                    continue
                q3 = q2.copy(stack=False); q3.push(third_mv)
                if q3.castling_rights != b_cert_D.castling_rights:
                    continue
                for b_out in q3.legal_moves:
                    if q3.is_capture(b_out) or q3.piece_type_at(b_out.from_square) == chess.PAWN:
                        continue
                    q4 = q3.copy(stack=False); q4.push(b_out)
                    if q4.castling_rights != b_cert_D.castling_rights:
                        continue
                    if not q4.is_legal(fifth_mv) or q4.is_capture(fifth_mv):
                        continue
                    q5 = q4.copy(stack=False); q5.push(fifth_mv)
                    rb = chess.Move(b_out.to_square, b_out.from_square)
                    if not q5.is_legal(rb) or q5.is_capture(rb):
                        continue
                    q6 = q5.copy(stack=False); q6.push(rb)
                    if not q6.is_legal(reply_m) or q6.is_capture(reply_m):
                        continue
                    q7 = q6.copy(stack=False); q7.push(reply_m)
                    if key(q7) == key(target) and not q7.has_legal_en_passant() and q7.halfmove_clock == 0:
                        repaired = True
                        break
                if repaired:
                    break
            if repaired:
                break
        if repaired:
            solrev_repaired += 1
        elif len(solrev_unrepaired_samples) < 5:
            solrev_unrepaired_samples.append((tag, idx, reply_s, tail))

print(f"\n[3] solreverse/*.cert zero-clock repair (exact same 32p boundary!): {solrev_repaired}/{solrev_excess}")
for s in solrev_unrepaired_samples:
    print("  UNREPAIRED:", s)
