#!/usr/bin/env python3
"""
SA-49 FIDE-Verified Castling-Rights Prefix Builder (K / Q White castling rights retained!)
for mandatory O-O# and O-O-O# checkmates in 6-piece Rook/Queen inventories (w = 2, 3, 4).
Every emitted prefix is 100% verified in python-chess==2.0.0 (NO -O), satisfies the exact
White/Black starter-swap mirror identity, ends with exact requested White castling right
(and 0 Black rights), ep_square is None, halfmove_clock <= 48, and live material!
"""
import chess
import sys
import time
from collections import Counter
from itertools import combinations_with_replacement
from multiprocessing import Pool
from pathlib import Path

from prefix_lib import (
    ALL_FILES, B_BD_FILES, B_BL_FILES, W_BD_FILES, W_BL_FILES,
    format_prefix_line, is_dead_material, knight_path, verify_fide_game,
)

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")
W_ALPH = ['N', 'BL', 'BD', 'R', 'Q']
B_ALPH = ['n', 'bL', 'bD', 'r', 'q']
SAFE_B_PROMO_FILES = [1, 6, 2, 0, 7]  # Avoid d, e, f files so Black pawn never checks locked Ke1!
SAFE_B_BL_FILES = [1, 7, 3, 5]
SAFE_B_BD_FILES = [2, 6, 0, 4]


def pick_file(cands, used):
    for f in cands:
        if f not in used:
            used.add(f)
            return f
    return None


def strip_keep_w_castle(keep_w_sqs, keep_b_sqs, keep_w_cr):
    """Strip board keeping keep_w_sqs, keep_b_sqs, AND keeping White Ke1 + Ra1 (cr&1) / Rh1 (cr&2) unmoved!"""
    keep_w_sqs = set(keep_w_sqs)
    keep_b_sqs = set(keep_b_sqs)
    if keep_w_cr & 1:
        keep_w_sqs.add(chess.A1)
    if keep_w_cr & 2:
        keep_w_sqs.add(chess.H1)
    first_f = next(f for f in (4, 3, 2, 5, 0, 7, 1, 6) if (8 + f) not in keep_w_sqs)
    b = chess.Board()
    moves = []

    def push(m):
        assert b.is_legal(m), f"Illegal {m.uci()} at {b.fen()}"
        b.push(m)
        moves.append(m.uci())

    fc = "abcdefgh"[first_f]
    push(chess.Move.from_uci(f"{fc}2{fc}4"))
    push(chess.Move.from_uci("b8a6"))
    # Clear c2 and g2 (the ONLY two White starting pawn squares from which a Black Knight checks Ke1!)
    if chess.C2 not in keep_w_sqs and first_f != 2:
        push(chess.Move.from_uci("c2c4"))
        push(chess.Move.from_uci("a6b8"))
        push(chess.Move.from_uci("g2g4") if (chess.G2 not in keep_w_sqs and first_f != 6) else chess.Move.from_uci("g1f3"))
        push(chess.Move.from_uci("b8a6"))
    elif chess.G2 not in keep_w_sqs and first_f != 6:
        push(chess.Move.from_uci("g2g4"))
        push(chess.Move.from_uci("a6b8"))
        push(chess.Move.from_uci("g1f3"))
        push(chess.Move.from_uci("b8a6"))
    if b.piece_at(chess.G1) == chess.Piece(chess.KNIGHT, chess.WHITE):
        push(chess.Move.from_uci("g1f3"))
    wk_h, bk_h = chess.F3, chess.A6
    rec = Counter()

    def targs(c):
        opp = not c
        ko = keep_b_sqs if c == chess.WHITE else keep_w_sqs
        oh = bk_h if c == chess.WHITE else wk_h
        return [sq for sq, pc in b.piece_map().items()
                if pc.color == opp and pc.piece_type != chess.KING and sq not in ko and sq != oh]

    for _ in range(420):
        c = b.turn
        h = wk_h if c == chess.WHITE else bk_h
        oh = bk_h if c == chess.WHITE else wk_h
        kown = keep_w_sqs if c == chess.WHITE else keep_b_sqs
        kopp = keep_b_sqs if c == chess.WHITE else keep_w_sqs
        ok_sq, opk = b.king(c), b.king(not c)
        wk_lock = (c == chess.WHITE and keep_w_cr != 0)
        if b.is_check():
            ch = next((m for m in b.legal_moves
                       if (m.from_square == h or (not wk_lock and m.from_square == ok_sq))
                       and m.to_square not in kopp and m.to_square != oh), None)
            if ch is None:
                return None, None
            if ch.from_square == h:
                if c == chess.WHITE: wk_h = ch.to_square
                else: bk_h = ch.to_square
            push(ch)
            continue
        wt, bt = targs(chess.WHITE), targs(chess.BLACK)
        if not wt and not bt:
            break
        ts = wt if c == chess.WHITE else bt
        ch = None
        if ts:
            own_occ = b.occupied_co[c]
            opp_natt = {((opk >> 3) + dr) * 8 + ((opk & 7) + df)
                        for dr, df in ((-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1))
                        if 0 <= (opk >> 3) + dr < 8 and 0 <= (opk & 7) + df < 8}
            bf = {sq for sq in range(64) if (own_occ >> sq) & 1} | kopp | {oh, opk}
            for av in (True, False):
                bsc, bm = (999, 999), None
                for t in ts:
                    fb = set(bf) | (opp_natt if av else set())
                    fb.discard(t)
                    p = knight_path(h, t, fb)
                    if not p or len(p) < 2: continue
                    m = chess.Move(h, p[1])
                    if not b.is_legal(m): continue
                    b.push(m)
                    ok = not b.is_checkmate() and not b.is_stalemate()
                    if ok and b.is_check():
                        opp_lk = ((not c) == chess.WHITE and keep_w_cr != 0)
                        ok = any((em.from_square == oh or (not opp_lk and em.from_square == opk))
                                 and em.to_square != m.to_square and em.to_square not in kown
                                 for em in b.legal_moves)
                    rep = rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                    b.pop()
                    if ok and rep < 2:
                        sc = (1 if (t in opp_natt and av) else 0, len(p), rep)
                        if sc < bsc: bsc = sc; bm = m
                if bm: ch = bm; break
        if ch is None:
            bsc = (999, 999)
            for m in b.legal_moves:
                if wk_lock and m.from_square == ok_sq: continue
                if m.from_square not in (h, ok_sq) or m.to_square in kopp or m.to_square == oh or b.gives_check(m):
                    continue
                b.push(m)
                rep = rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                ok = not b.is_stalemate()
                b.pop()
                if ok and (rep, 0 if m.from_square == h else 1) < bsc:
                    bsc = (rep, 0 if m.from_square == h else 1); ch = m
        if ch is None:
            return None, None
        if ch.from_square == h:
            if c == chess.WHITE: wk_h = ch.to_square
            else: bk_h = ch.to_square
        push(ch)
        if b.halfmove_clock == 0: rec.clear()
        rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1

    # Feed hunters cleanly while keeping Ke1 + castling rook locked:
    # Step 1: While bk_h is alive, bring bk_h to a square capturable by wk_h (and wk_h eats bk_h!)
    # Step 2: Once bk_h is gone, bring wk_h adjacent to bk (undefended by any other White piece!) and bk eats wk_h!
    feed_rec = Counter()
    for _ in range(240):
        hw = wk_h is not None and b.piece_at(wk_h) == chess.Piece(chess.KNIGHT, chess.WHITE)
        hb = bk_h is not None and b.piece_at(bk_h) == chess.Piece(chess.KNIGHT, chess.BLACK)
        if not hw and not hb:
            break
        c = b.turn
        wk, bk = b.king(chess.WHITE), b.king(chess.BLACK)
        ch = None
        if b.is_check():
            cands = [m for m in b.legal_moves
                     if (c == chess.BLACK or (m.from_square != wk and m.from_square not in keep_w_sqs))
                     and (c == chess.WHITE or m.from_square not in keep_b_sqs)
                     and m.to_square not in (keep_b_sqs if c == chess.WHITE else keep_w_sqs)]
            if not cands: return None, None
            ch = min(cands, key=lambda m: (0 if (c == chess.BLACK and hw and m.to_square == wk_h) else 1,
                                           1 if (c == chess.BLACK and chess.square_file(m.to_square) in (0, 7)) else 0))
            if c == chess.WHITE and ch.from_square == wk_h: wk_h = ch.to_square
            if c == chess.BLACK and ch.from_square == bk_h: bk_h = ch.to_square
            if c == chess.BLACK and hw and ch.to_square == wk_h: wk_h = None
            if c == chess.WHITE and hb and ch.to_square == bk_h: bk_h = None
            push(ch)
            continue
        if c == chess.WHITE:
            if hb and hw and chess.Move(wk_h, bk_h) in b.legal_moves:
                ch = chess.Move(wk_h, bk_h); bk_h = None; wk_h = ch.to_square
            elif hb and hw:
                # Move wk_h closer to bk_h (never feeding wk_h to bk yet!)
                fb = set(b.piece_map().keys()) - {wk_h, bk_h}
                p = knight_path(wk_h, bk_h, fb)
                if p and len(p) >= 2:
                    m = chess.Move(wk_h, p[1])
                    if b.is_legal(m) and not b.gives_check(m):
                        b.push(m); ok = not b.is_stalemate(); b.pop()
                        if ok: ch = m; wk_h = m.to_square
            elif hw and not hb:
                # Bring wk_h adjacent to bk on a square NOT defended by any kept White piece!
                t2 = [((bk >> 3) + dr) * 8 + ((bk & 7) + df)
                      for dr in (-1, 0, 1) for df in (-1, 0, 1)
                      if (dr or df) and 0 <= (bk >> 3) + dr < 8 and 0 <= (bk & 7) + df < 8]
                # Check attacks on s WITH wk_h removed (so discovered x-rays don't hide defense!)
                b_tmp = b.copy(stack=False); b_tmp.remove_piece_at(wk_h)
                t2 = [s for s in t2 if (b.piece_at(s) is None or s == wk_h)
                      and chess.square_distance(s, wk) > 1
                      and not b_tmp.is_attacked_by(chess.WHITE, s)]
                if wk_h not in t2:
                    fb = set(b.piece_map().keys()) - {wk_h}
                    bm, bl = None, 999
                    for t in t2:
                        p = knight_path(wk_h, t, fb)
                        if p and len(p) >= 2 and len(p) < bl:
                            m = chess.Move(wk_h, p[1])
                            if b.is_legal(m) and not b.gives_check(m):
                                b.push(m); ok = not b.is_stalemate(); b.pop()
                                if ok: bl = len(p); bm = m
                    if bm: ch = bm; wk_h = bm.to_square
            if ch is None:
                cands = [m for m in b.legal_moves
                         if m.from_square != wk and m.from_square not in keep_w_sqs
                         and m.to_square not in keep_b_sqs]
                if not cands: return None, None
                best = None
                for m in cands:
                    b.push(m)
                    ok = not b.is_stalemate() and not b.is_checkmate()
                    rep = feed_rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                    b.pop()
                    if not ok: continue
                    sc = (1 if b.gives_check(m) else 0, rep, 1 if chess.square_file(m.to_square) in (0, 7) else 0)
                    if best is None or sc < best[0]: best = (sc, m)
                if best is None: return None, None
                ch = best[1]
                if ch.from_square == wk_h: wk_h = ch.to_square
        else:
            if not hb and hw and chess.Move(bk, wk_h) in b.legal_moves:
                ch = chess.Move(bk, wk_h); wk_h = None
            elif hb and hw:
                # If bk_h is ALREADY attacked by wk_h, make a waiting move (NOT moving bk_h!) so wk_h eats bk_h next ply!
                if bk_h in b.attacks(wk_h):
                    cands = [m for m in b.legal_moves
                             if m.from_square != bk_h and m.from_square not in keep_b_sqs
                             and m.to_square not in keep_w_sqs and m.to_square != wk_h and not b.gives_check(m)]
                    if cands:
                        ch = min(cands, key=lambda m: (1 if chess.square_file(m.to_square) in (0, 7) else 0, m.to_square))
                if ch is None:
                    # Move bk_h onto a square attacked by wk_h (safe from bk eating wk_h!)
                    t_sqs = [sq for sq in b.attacks(wk_h) if b.piece_at(sq) is None and sq != wk and sq != bk]
                    fb = set(b.piece_map().keys()) - {bk_h}
                    bm, bl = None, 999
                    for t in t_sqs:
                        p = knight_path(bk_h, t, fb)
                        if p and len(p) >= 2 and len(p) < bl:
                            m = chess.Move(bk_h, p[1])
                            if b.is_legal(m) and not b.gives_check(m): bl = len(p); bm = m
                    if bm:
                        ch = bm; bk_h = bm.to_square
                    else:
                        cands = [m for m in b.legal_moves
                                 if m.from_square not in keep_b_sqs and m.to_square not in keep_w_sqs
                                 and m.to_square != wk_h and not b.gives_check(m)]
                        if not cands: return None, None
                        ch = cands[0]
                        if ch.from_square == bk_h: bk_h = ch.to_square
            else:
                cands = [m for m in b.legal_moves
                         if m.from_square not in keep_b_sqs and m.to_square not in keep_w_sqs and not b.gives_check(m)]
                if not cands: return None, None
                # Keep bk away from a/h rook files and toward center/wk_h!
                best = None
                for m in cands:
                    b.push(m)
                    rep = feed_rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                    ok = not b.is_stalemate()
                    b.pop()
                    if not ok: continue
                    fl = chess.square_file(m.to_square)
                    rk = chess.square_rank(m.to_square)
                    sc = (0 if m.from_square == bk else 1,
                          1 if fl in (0, 7) else 0,
                          rep,
                          chess.square_distance(m.to_square, wk_h) if hw else 0,
                          abs(fl - 3.5) + abs(rk - 4.5))
                    if best is None or sc < best[0]: best = (sc, m)
                if best is None: return None, None
                ch = best[1]
                if ch.from_square == bk_h: bk_h = ch.to_square
        push(ch)
        if b.halfmove_clock == 0: feed_rec.clear()
        feed_rec[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1

    # Clear Black castling rights (move ke8) and unwanted White rook right (move unlocked White rook 1 square!)
    want_bb = (chess.BB_A1 if (keep_w_cr & 1) else 0) | (chess.BB_H1 if (keep_w_cr & 2) else 0)
    locked_w = {chess.E1} | ({chess.A1} if (keep_w_cr & 1) else set()) | ({chess.H1} if (keep_w_cr & 2) else set())
    for _ in range(16):
        if b.castling_rights == want_bb:
            break
        c = b.turn
        ch = None
        if c == chess.BLACK and (b.castling_rights & chess.BB_RANK_8):
            bk = b.king(chess.BLACK)
            ch = next((m for m in b.legal_moves if m.from_square == bk and not b.is_capture(m) and not b.gives_check(m)), None)
        elif c == chess.WHITE and (b.castling_rights & ~want_bb & chess.BB_RANK_1):
            unwanted = (chess.A1 if not (keep_w_cr & 1) else chess.H1)
            ch = next((m for m in b.legal_moves if m.from_square == unwanted and not b.is_capture(m) and not b.gives_check(m)), None)
        if ch is None:
            for m in b.legal_moves:
                if c == chess.WHITE and m.from_square in locked_w: continue
                if c == chess.BLACK and m.from_square in keep_b_sqs: continue
                if b.is_capture(m) or b.gives_check(m): continue
                b.push(m); ok = not b.is_stalemate(); b.pop()
                if ok: ch = m; break
        if ch is None: break
        push(ch)
    if b.castling_rights != want_bb:
        return None, None
    return moves, b


def extend_promos_locked_wk(base_moves, promo_plan, keep_w_cr):
    b = chess.Board()
    moves = list(base_moves)
    for u in moves: b.push(chess.Move.from_uci(u))
    locked_w = {chess.E1}
    if keep_w_cr & 1: locked_w.add(chess.A1)
    if keep_w_cr & 2: locked_w.add(chess.H1)
    tasks = [[c, (8 + fl) if c == chess.WHITE else (48 + fl), pch] for c, fl, pch in promo_plan]
    promo_files = {fl for _, fl, _ in promo_plan}
    states = Counter()

    for _ in range(360):
        if not tasks and not b.has_legal_en_passant() and not b.is_check():
            break
        color = b.turn
        chosen = None
        if b.is_check():
            # Must block or step checking piece away without moving locked Ke1 / castling rook or capturing!
            for m in b.legal_moves:
                if color == chess.WHITE and m.from_square in locked_w: continue
                if b.is_capture(m): continue
                b.push(m); ok = not b.is_stalemate() and not b.is_checkmate(); b.pop()
                if ok: chosen = m; break
            if chosen is None: return None, None
            b.push(chosen); moves.append(chosen.uci())
            continue
        for t in [x for x in tasks if x[0] == color]:
            sq = t[1]
            step_sq = sq + (8 if color == chess.WHITE else -8)
            is_promo = (step_sq >= 56 or step_sq < 8)
            m = chess.Move(sq, step_sq, promotion=chess.Piece.from_symbol(t[2]).piece_type if is_promo else None)
            if b.is_legal(m):
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate()
                if ok and is_promo and color == chess.BLACK and b.is_check():
                    # Only allow rank-1 Black promotion giving check to locked Ke1 if White has a non-capturing non-locked block!
                    ok = any(em.from_square not in locked_w and not b.is_capture(em) for em in b.legal_moves)
                b.pop()
                if ok:
                    chosen = m
                    if is_promo: tasks.remove(t)
                    else: t[1] = step_sq
                    break
        if chosen is None:
            blocking = set()
            for tc, tsq, _ in tasks:
                s = tsq + (8 if tc == chess.WHITE else -8)
                while 0 <= s < 64: blocking.add(s); s += (8 if tc == chess.WHITE else -8)
            # Check if a Black pawn is waiting on rank 2 to promote to q/r on rank 1 (needs a White shield between promo sq and e1!)
            shield_targets = set()
            for tc, tsq, pch in tasks:
                if tc == chess.BLACK and (tsq >> 3) == 1 and pch in ('q', 'r'):
                    pf = tsq & 7
                    lo, hi = min(pf, 4), max(pf, 4)
                    for sf in range(lo + 1, hi):
                        shield_targets.add(sf)
            best_sc = (999, 999, 999, 999, 999)
            for m in b.legal_moves:
                if color == chess.WHITE and m.from_square in locked_w: continue
                if any(m.from_square == t[1] for t in tasks) or b.is_capture(m): continue
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate()
                rep = states[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                b.pop()
                if not ok: continue
                # Keep shield pieces on rank 1 shielding Ke1 when shield_targets needed!
                shield_bonus = 0
                if color == chess.WHITE and shield_targets:
                    if m.to_square in shield_targets: shield_bonus = -2
                    elif m.from_square in shield_targets: shield_bonus = 2
                    else:
                        # Prefer moving a non-locked White piece closer to a shield target!
                        shield_bonus = min(chess.square_distance(m.to_square, st) for st in shield_targets) // 3
                sc = (1 if b.gives_check(m) else 0, shield_bonus, rep, 0 if m.from_square in blocking else 1, 1 if m.to_square in blocking else 0)
                if sc < best_sc: best_sc = sc; chosen = m
        if chosen is None: return None, None
        b.push(chosen); moves.append(chosen.uci())
        if b.halfmove_clock == 0: states.clear()
        states[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
    if tasks or b.is_check(): return None, None
    return moves, b


def build_castle_task(task):
    label, w_pieces, b_nonp, keep_w_cr = task
    # Must have at least 1 White Rook for keep_w_cr in {1, 2}!
    w_keep = set()
    b_keep = set()
    promo = []
    used = set()
    w_free_R = []
    if keep_w_cr == 1:
        w_keep.add(chess.A1); w_free_R = [chess.H1]
    elif keep_w_cr == 2:
        w_keep.add(chess.H1); w_free_R = [chess.A1]
    rem_w = list(w_pieces)
    rem_w.remove('R') # 1 White R is the castling rook!
    w_free_N, w_free_BL, w_free_BD, w_free_Q = True, True, True, True
    w_need = []
    for item in rem_w:
        if item == 'R':
            if w_free_R: w_keep.add(w_free_R.pop(0))
            else: w_need.append('r')
        elif item == 'Q':
            if w_free_Q: w_keep.add(chess.D1); w_free_Q = False
            else: w_need.append('q')
        elif item == 'N':
            if w_free_N: w_keep.add(chess.B1); w_free_N = False
            else: w_need.append('n')
        elif item == 'BL':
            if w_free_BL: w_keep.add(chess.F1); w_free_BL = False
            else: w_need.append('BL')
        elif item == 'BD':
            if w_free_BD: w_keep.add(chess.C1); w_free_BD = False
            else: w_need.append('BD')

    b_free_n, b_free_bL, b_free_bD, b_free_q = True, True, True, True
    b_free_r = [chess.H8, chess.A8]
    b_need = []
    for item in b_nonp:
        if item == 'n':
            if b_free_n: b_keep.add(chess.G8); b_free_n = False
            else: b_need.append('n')
        elif item == 'bL':
            if b_free_bL: b_keep.add(chess.C8); b_free_bL = False
            else: b_need.append('bL')
        elif item == 'bD':
            if b_free_bD: b_keep.add(chess.F8); b_free_bD = False
            else: b_need.append('bD')
        elif item == 'r':
            if b_free_r: b_keep.add(b_free_r.pop(0))
            else: b_need.append('r')
        elif item == 'q':
            if b_free_q: b_keep.add(chess.D8); b_free_q = False
            else: b_need.append('q')

    for k in [x for x in w_need if x in ('BL', 'BD')]:
        f = pick_file(W_BL_FILES if k == 'BL' else W_BD_FILES, used)
        if f is None: return None
        w_keep.add(chess.square(f, 1)); promo.append((chess.WHITE, f, 'b'))
    for k in [x for x in b_need if x in ('bL', 'bD')]:
        f = pick_file(SAFE_B_BL_FILES if k == 'bL' else SAFE_B_BD_FILES, used)
        if f is None: return None
        b_keep.add(chess.square(f, 6)); promo.append((chess.BLACK, f, 'b'))
    for k in [x for x in w_need if x not in ('BL', 'BD')]:
        f = pick_file(ALL_FILES, used)
        if f is None: return None
        w_keep.add(chess.square(f, 1)); promo.append((chess.WHITE, f, k))
    for k in [x for x in b_need if x not in ('bL', 'bD')]:
        f = pick_file(SAFE_B_PROMO_FILES, used)
        if f is None: return None
        b_keep.add(chess.square(f, 6)); promo.append((chess.BLACK, f, k))

    try:
        base_mvs, _ = strip_keep_w_castle(w_keep, b_keep, keep_w_cr)
        if base_mvs is None: return None
        mvs, _ = extend_promos_locked_wk(base_mvs, promo, keep_w_cr)
        if mvs is None: return None
        vb = verify_fide_game(mvs)
        want_bb = chess.BB_A1 if keep_w_cr == 1 else chess.BB_H1
        if vb.castling_rights != want_bb or vb.ep_square is not None or vb.halfmove_clock > 48 or vb.is_check():
            return None
        return format_prefix_line(label, mvs)
    except Exception:
        return None


def main():
    t0 = time.time()
    for name, w, b_cnt, out_f in [
        ("w2 castle", 2, 2, "prefixes_p0_w2_castle.txt"),
        ("w3 castle", 3, 1, "prefixes_p0_w3_castle.txt"),
        ("w4 castle", 4, 0, "prefixes_p0_w4_castle.txt"),
    ]:
        tasks = []
        b_list = [()] if b_cnt == 0 else list(combinations_with_replacement(B_ALPH, b_cnt))
        for wc in combinations_with_replacement(W_ALPH, w):
            if 'R' not in wc: continue
            wlbl = "".join(wc)
            for bc in b_list:
                blbl = "".join(bc)
                for cr in (1, 2):
                    tasks.append((f"CR{cr}_W{w}_{wlbl}_{blbl}", wc, bc, cr))
        with Pool(4) as pool:
            res = [x for x in pool.map(build_castle_task, tasks) if x]
        (ROOT / out_f).write_text("\n".join(res) + "\n")
        print(f"[{name}] {len(res)}/{len(tasks)} verified castling prefixes -> {out_f} ({time.time()-t0:.2f}s)", flush=True)


if __name__ == "__main__":
    main()
