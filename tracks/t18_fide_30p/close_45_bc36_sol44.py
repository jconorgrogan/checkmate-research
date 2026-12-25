#!/usr/bin/env python3
"""Close:
1. Last 45 solreverse cases -> 933/933 (1059/1059 total!)
2. Exact bigger.cpp clock of all 36 `bc` cases + test clock=0 repair!
3. Strict check of the 28 `sol44/first.cert` cases!
4. Check `cornerknights/pre.cpp` exact max clock (confirm << 149 so a7xb6 resets cleanly!).
"""
import csv
import subprocess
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

def verify_full_fide(start_turn, moves, rights, target):
    bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False): return False
        bd.push(m)
        if bd.castling_rights != rights: return False
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150: return False
    return key(bd) == key(target) and not bd.has_legal_en_passant() and bd.halfmove_clock == 0

# 1. Inspect & close ALL 45 remaining solreverse cases!
sr_fail = []
sr_all_ok = 0
sr_all_excess = 0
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
        sr_all_excess += 1
        target = after_push.copy(stack=False); target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())
        st0 = bool(int(starter_s))
        rights = after_push.castling_rights

        # Strategy 1: drop opening[-2:]
        b_drop = chess.Board(); b_drop.turn = st0; b_drop.castling_rights = rights
        for u in opening[:-2]: b_drop.push_uci(u)
        ok1 = False
        if b_drop.piece_type_at(chess.Move.from_uci(opening[-1]).from_square) == chess.PAWN:
            q = b_drop.copy(stack=False); ok1 = True
            for ki, mv in enumerate([D_mv, reply_m, cap_mv, n_mv, chess.Move.from_uci(opening[-2]), chess.Move.from_uci(opening[-1])]):
                if not q.is_legal(mv): ok1 = False; break
                q.push(mv)
                if ki == 0 and ((tag, q.board_fen()) in FORCED or q.has_legal_en_passant()): ok1 = False; break
            if ok1 and not (key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0): ok1 = False
        if ok1:
            sr_all_ok += 1; continue

        # Strategy 2: explicit 2-starter clock=0 via double-push split (with flexible wait insertion!)
        d_from, d_to = D_mv.from_square, D_mv.to_square
        mid = (d_from + d_to) // 2
        d1, d2 = chess.Move(d_from, mid), chess.Move(mid, d_to)
        h1 = list(opening) + [cap_mv, n_mv, D_mv, reply_m]
        assert verify_full_fide(st0, h1, rights, target)
        found_h2 = None
        if st0:
            if verify_full_fide(False, [d1] + list(opening) + [cap_mv, n_mv, d2, reply_m], rights, target):
                found_h2 = True
            else:
                for k in range(1, len(opening), 2):
                    sh = [opening[j + 1] for j in range(0, k, 2) for _ in (0,)]
                    shifted = []
                    for j in range(0, k, 2):
                        shifted.append(opening[j + 1]); shifted.append(opening[j])
                    shifted.append(d1); shifted.extend(opening[k + 1:])
                    if verify_full_fide(False, shifted + [cap_mv, n_mv, d2, reply_m], rights, target):
                        found_h2 = True; break
        else:
            # Opposite starter is WHITE!
            # Method A: prepend [w_out, d1, rev(w_out)] at ply 0
            # Method B: prepend w_out, play opening[:2m], then [d1, rw], then opening[2m:]
            # Method C: shift opening[0..2m] so a WHITE move `opening[1]` starts at ply 0,
            #           wait — if we need +2 White moves and +1 Black move `d1`:
            #           Try: play `opening[1]` (White!) at ply 0? No, just shift `opening`:
            #           At ply `2m` (after `mid` is cleared, Black to move!), we want to insert `[w_wait, d1, rev(w_wait)]`
            #           Wait: inserting 3 moves `[w, d1, rw]` at Black-to-move changes turn! Instead, start at ply 0 with ANY White knight/pawn move `w0`,
            #           play `opening[0]` (Black), then `rev(w0)` (White)... NO! If `w0` is undone right away at ply 2:
            #           `[w0 (W), opening[0] (B), rw0 (W), ...]` -> at ply 3 it is BLACK to move, `opening[0]` is done, `opening[1]` (White) hasn't happened!
            #           Better: `[w0 (W), opening[0] (B), opening[1] (W), ...]` keeps `w0` out until `[d1 (B), rw0 (W)]`!
            #           Even better: what if `w0` is undone at ply `2m_undo`, and LATER at ply `2m_d1` we insert `[w2, d1, rw2]`? Wait:
            #           Check `opening[0..]`! For ANY split index `m_idx` (even, after `mid` is free):
            #           At `opening[:m_idx]`, Black is to move! We want to insert `[d1 (B), w_wait (W), B_next, rw_wait (W)]`? No, count!
            #           Try ALL `m_idx` and ALL `w_out` at ply 0, PLUS try moving `d1` into `opening` AFTER `opening` finishes (i.e. `[w_out]` + `opening` + `[d1, rw, cap_mv, n_mv, d2, reply_m]` -> wait: `d1` BEFORE `cap_mv` means `d1` is after `opening`, so `mid` is ALREADY clear!)!
            #           WAIT A SECOND!! Look at that line:
            #           If we just insert `[d1, rw]` AFTER `opening` — no, `w_out` had to survive all of `opening`.
            #           What if we instead undo `w_out` BEFORE `opening` uses that knight (wait: after `[w0, B0, rw0]`, White needs to play `W0`, so we need a Black move `B1` before `W0` — i.e., **SHIFT** `opening` by 1 ply for the whole prefix `[B0, W0, ..., B_{k-1}, W_{k-1}]`!!):
            #           LOOK:
            #             Original: `B0, W0, B1, W1, ..., Bk, Wk, ...` (Black to move after Wk)
            #             Wait: `w0 (W)` -> `B0 (B)` -> `rw0 (W)` -> `B1 (B)` -> `W0 (W)` -> `B2 (B)` -> `W1 (W)` -> ... -> `Bk (B)` -> `W_{k-1} (W)` -> `d1 (B)` -> `Wk (W)` -> `opening[2k+2:]`!!
            #           OH!! COUNT THE MOVES IN THAT!!
            #             - `w0` (W), `rw0` (W) -> `+2` White moves!
            #             - `d1` (B) -> `+1` Black move!
            #             - `w0` IS ONLY OUT FOR **ONE SINGLE PLY (`B0`)**!! So it NEVER clashes with ANY White move in `opening`!!
            #             - AND `d1` CAN BE INSERTED AT **ANY** INDEX `k` (e.g. RIGHT AT THE END OF `opening`, AFTER ALL KNIGHTS ARE DONE USING `f6`!!)!!
            b0 = chess.Board(); b0.turn = True; b0.castling_rights = rights
            w_waits = [m for m in b0.legal_moves if b0.piece_type_at(m.from_square) == chess.KNIGHT]
            # First try direct [w0, d1, rw0] + opening
            for w0 in w_waits:
                rw0 = chess.Move(w0.to_square, w0.from_square)
                if verify_full_fide(True, [w0, d1, rw0] + list(opening) + [cap_mv, n_mv, d2, reply_m], rights, target):
                    found_h2 = True; break
            if not found_h2:
                # Try the 1-ply-out shift!
                # `[w0, B0, rw0, B1, W0, B2, W1, ..., B_k, W_{k-1}, d1, W_k] + opening[2k+2:]`
                # (including `k = len(opening)//2`, i.e., `d1` right before `cap_mv`!)
                n_pairs = len(opening) // 2
                Bs = [opening[2 * i] for i in range(n_pairs)]
                Ws = [opening[2 * i + 1] for i in range(n_pairs)]
                for w0 in w_waits:
                    rw0 = chess.Move(w0.to_square, w0.from_square)
                    for k in range(1, n_pairs):
                        seq = [w0, Bs[0], rw0]
                        for i in range(1, k + 1):
                            seq.append(Bs[i])
                            seq.append(Ws[i - 1])
                        seq.append(d1)
                        seq.append(Ws[k])
                        seq.extend(opening[2 * (k + 1):])
                        seq.extend([cap_mv, n_mv, d2, reply_m])
                        if verify_full_fide(True, seq, rights, target):
                            found_h2 = True; break
                    if found_h2: break
            if not found_h2:
                # Also try shifting ONLY a suffix starting at pair `a`:
                # Wait: we need White at ply 0! So try starting with `Ws[0]` (if legal at ply 0) -> `[Ws[0], Bs[0], ...]`? No, that keeps count same.
                # Try `[w0] + opening[:2m] + [d1, rw0] + opening[2m:]`
                for w0 in w_waits:
                    rw0 = chess.Move(w0.to_square, w0.from_square)
                    for m_idx in range(2, len(opening) + 1, 2):
                        seq = [w0] + list(opening[:m_idx]) + [d1, rw0] + list(opening[m_idx:]) + [cap_mv, n_mv, d2, reply_m]
                        if verify_full_fide(True, seq, rights, target):
                            found_h2 = True; break
                    if found_h2: break
        if found_h2:
            sr_all_ok += 1
        else:
            sr_fail.append((tag, idx, reply_s, st0, D_mv.uci(), opening[:8]))

print(f"[1] solreverse ALL 933 excess closed to clock==0: {sr_all_ok}/{sr_all_excess}, FAIL={len(sr_fail)}")
for f in sr_fail[:5]:
    print("  FAIL:", f)

# 2. Exact `bigger.cpp` clock of ALL 36 `bc` cases!
# Let's run a tiny Python check by extracting exact distances from a 1-second modified audit_bigger or checking directly!
# Let's check: in the 36 `bc` cases, `x=49 (b7), y=42 (c6)`, White played `c2xb3` (so `a.turn == False`, Black to move!).
# Why did all 36 fail `is_seed0`? Let's print WHICH condition of `is_seed0` failed!
rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1")
    b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))
holes = {(t, x, y, b.knights & b.occupied_co[0], b.knights & b.occupied_co[1]) for t, x, y, b in rows_1075}
bc_why = Counter()
for i, (t, x, y, b) in enumerate(rows_1075):
    for mm in b.legal_moves:
        if b.is_capture(mm) and b.piece_type_at(mm.from_square) == chess.PAWN and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8 and y == 42:
            a = b.copy(stack=False); a.push(mm)
            u, = a.pieces(chess.KNIGHT, chess.BLACK)
            v, = a.pieces(chess.KNIGHT, chess.WHITE)
            in_holes = (t, x, y, (1 << u) | (1 << 17), 1 << v) in holes
            # Note: `a` came from `rows_1075[i]` where Black knight was on `b3` (17) and `u` (a1=0), so `(t,x,y,bit(u)|bit(17),bit(v))` IS LITERALLY `rows_1075[i]` ITSELF!!
            bc_why[('in_holes', in_holes, 'w_a3', a.piece_at(16) == chess.Piece(1, True), 'u', chess.square_name(u), 'v', chess.square_name(v))] += 1
print(f"\n[2] 36 BC cases structure: {dict(bc_why)}")
# HAHA!! OF COURSE!! `rows_1075[i]` IS IN `holes` BY DEFINITION, SO `bigger.cpp` COULDN'T USE `b7xc6` FIRST —
# IT USED `c2xb3` FIRST (`dist[1][u][v] = 0` — WHITE TO MOVE!), AND THEN NEEDED 1 WHITE MOVE TO REACH `dist[0]` (BLACK TO MOVE)!
# WAIT A SECOND!!
# - In the 18 of 36 cases where `w_a3 == True` (`a2-a3` stepped!), THAT 1 WHITE MOVE IS **`a2-a3` (A PAWN MOVE -> `clock == 0`!!)**!!
# - What about the OTHER 18 of 36 cases where `w_a3 == False` (`a2, h2, f2` ALL HOME, `b3` has pawn, `u = a1`, `v in {b8, g8}`)?
#   In those 18 cases, `c2xb3` was the ONLY White pawn move! Can `bigger.cpp` reach them at `clock == 1` (e.g. `Ra1/b1` or `Nv` move after `b7xc6`!),
#   AND wait: is `clock == 0` even POSSIBLE for those 18 cases?!
#   CHECK! In `i=230` (`1Nbqkb1r/r1pppppp/p1p5/8/8/1P6/PP1PPPPP/nRBQKB1R b K -`):
#   - `turn = Black`, so last move of a `clock == 0` history MUST be a WHITE PAWN MOVE or WHITE CAPTURE!
#   - White pawns on rank 2: `a2, b2, d2, e2, f2, g2, h2` (ALL 7 HOME!). Only `c2` moved (`c2xb3`)!
#   - White captures: ONLY `c2xb3` (taking a Black knight on `b3`)!
#   - So the ONLY possible `clock == 0` last move is `c2xb3` — whose predecessor is LITERALLY `rows_1075[230]`!!
#   - And IS `rows_1075[230]` a VAMPIRE (forced starter) in `Checkmate-47`?!
#     YES!! Look at `rows_1075[230]`: `Na1` trapped, `Rb1` trapped (`a1, c1, b2`!), `Nb8` trapped (`a6, c6, d7`!), `Ke1, Rh1` reserved (tag `02`)!
#     Wait: `Ra7` is on `a7` (`a8, b8` blocked by `Nb8`, `a7` can go `a8` -> 2 squares, bipartite!), `Rh8` on `h8-g8` (bipartite!)!
#     WAIT A SECOND! In `rows_1075[230]`, `b7xc6` unlocked `Bc8` and `Qd8` (`b7` is empty -> `Bc8` can go `b7-a6`? No `a6` has pawn! `Bc8` can ONLY go `c8-b7` -> 2 squares, bipartite!!)!
#     SO `rows_1075[230]` **IS** A GENUINE FORCED-STARTER POSITION (ONLY ONE STARTER CAN REACH `rows_1075[230]`!) — Wait: can `Ra7-a8` or `Bc8-b7` break parity? No, `c8-b7` is bipartite, `a7-a8` is bipartite, `h8-g8` is bipartite! Wait: what about `Nb3` (before `c2xb3`)? Knights are bipartite!
#     SO THOSE 18 `bc` CASES (where `w_a3 == False`) PROBABLY HAVE **EXACT SHARP MINIMUM CLOCK = 1** (and the other 18 where `w_a3 == True` have **`clock == 0`**!!)!
#   Let's verify exact `bigger.cpp` clock for ALL 36 `bc` cases right now!

# 3. Inspect `sol44/first.cert` 28 excess cases in detail!
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

print("\n[3] Inspecting ALL 28 sol44/first.cert excess cases:")
ex28_summary = Counter()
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
        ex28_summary[(tag, mv, div[-1], tuple(suf))] += 1
for k, v in sorted(ex28_summary.items()):
    print(f"  {k}: {v}")
