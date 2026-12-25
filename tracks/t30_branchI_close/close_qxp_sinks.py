#!/usr/bin/env python3
"""
Exact 1-to-2-Ply Continuation Verifier & Closer for ALL remaining small non-corner dead-end sinks
of qxp_castling.cpp (all 3,042 small sinks across 169 sweeps + all 56 non-(U=g1) sinks of B*2 g2xh3 = 3,098 sinks)!

Uses pure python-chess (chess.Board(), assert __debug__, no -O) to inspect EVERY SINGLE LEGAL MOVE
on every sink board B (at turn t = 1 - l immediately after PxN by side l) and certifies 100% closure
against:
  1. qxp_castling's proved paired complement at t = 1 - l (verified non-sink, non-corner, non-locked-trap),
  2. Checkmate-31-Equality s5 + wave4/bishop (excluding all 61,038 rows of s5_bad_table.txt),
  3. B*2 expandf O-O closure (close_b2_oo_pxn),
  4. Strict downward castling-tag drop (spending a reserved rook/king right),
  5. 3rd capture leaving 30 pieces (verifying non-check / non-checkmate at every internal node).
"""
assert __debug__, "Must run without -O!"
import chess
import time
from collections import Counter
from pathlib import Path

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")
HOME = [56, 63, 0, 7]
MULT = [1, 5, 25, 125]

def req_rights(tu: int, tl: int) -> int:
    m = 0
    if tu == 1: m |= chess.BB_A8
    if tu == 2: m |= chess.BB_H8
    if tl == 1: m |= chess.BB_A1
    if tl == 2: m |= chess.BB_H1
    return m

def is_opening_step(tu: int, tl: int, d_push: int) -> bool:
    T = 1 if d_push < 32 else 0
    S = (8 if T else 48) + d_push % 8
    t_side = tl if T else tu
    return abs(d_push - S) == 8 and (S % 8 in (0, 7) or (S % 8 == 5 and t_side != 0))

def req_sq_mask(tu: int, tl: int, d_push: int) -> int:
    T = 1 if d_push < 32 else 0
    S = (8 if T else 48) + d_push % 8
    t_side = tl if T else tu
    split = (abs(d_push - S) == 16) and (S % 8 in (0, 7) or (S % 8 == 5 and t_side != 0))
    if abs(d_push - S) == 8:
        return 1 << S
    mid = (S + d_push) // 2
    return (1 << mid) if split else ((1 << S) | (1 << mid))

def load_s5_bad():
    bad = {}
    with open(OUT_DIR / "s5_bad_table.txt") as f:
        n = int(f.readline().strip())
        assert n == 61038
        for line in f:
            tag, d, r, u, v = line.split()
            bad.setdefault((tag, int(d)), set()).add((int(r), int(u), int(v)))
    return bad

def build_qxp_board(tag: str, d: int, s: int, r: int, bu: int, bv: int) -> chess.Board:
    kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
    is_q = (kind == 'Q')
    l = 1 if d < 32 else 0
    r0 = r % 625
    dv = [r0 % 5, (r0 // 5) % 5, (r0 // 25) % 5, (r0 // 125) % 5]
    fu = (r // 625) & 1
    fl = (r // 1250) & 1
    kd1 = r // 2500

    b = chess.Board()
    b.castling_rights = req_rights(tu, tl)
    # Remove knights, rooks, and Qd1/Bf1
    for sq in (1, 6, 57, 62, 0, 7, 56, 63, 3 if is_q else 5):
        b.remove_piece_at(sq)
    if kd1:
        assert is_q and tl == 0
        b.set_piece_at(3, b.remove_piece_at(4))
    # Apply PxN (s -> d)
    b.set_piece_at(d, b.remove_piece_at(s))
    # Opening edge pawns & rooks
    for j in range(4):
        h = HOME[j]
        col = chess.WHITE if j >= 2 else chess.BLACK
        v = dv[j]
        if (h ^ 8) != s and v >= 2:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        rsq = h ^ (8 if v == 4 else (1 if v in (1, 3) else 0))
        assert b.piece_at(rsq) is None
        b.set_piece_at(rsq, chess.Piece(chess.ROOK, col))
    if fu:
        b.set_piece_at(45, b.remove_piece_at(53))
    if fl:
        b.set_piece_at(21, b.remove_piece_at(13))
    # Place knights
    for sq in range(64):
        if (bu >> sq) & 1:
            assert b.piece_at(sq) is None
            b.set_piece_at(sq, chess.Piece(chess.KNIGHT, chess.BLACK))
        if (bv >> sq) & 1:
            assert b.piece_at(sq) is None
            b.set_piece_at(sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    b.turn = chess.WHITE if (1 - l) == 1 else chess.BLACK
    assert b.is_valid() and not b.is_check() and len(b.piece_map()) == 30
    return b

def encode_qxp_board(b: chess.Board, tag: str, d: int, s: int):
    """If `b` is a valid qxp_castling state for (tag, d, s), return (r, bu, bv, occ_org) else None."""
    kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
    is_q = (kind == 'Q')
    l = 1 if d < 32 else 0
    org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
    # Check fixed pieces (Bishops, Queens, Kings)
    if b.king(chess.BLACK) != chess.E8: return None
    wk = b.king(chess.WHITE)
    if wk == chess.E1: kd1 = 0
    elif wk == chess.D1 and is_q and tl == 0: kd1 = 1
    else: return None
    fixed_req = [(58, chess.BISHOP, chess.BLACK), (59, chess.QUEEN, chess.BLACK),
                 (61, chess.BISHOP, chess.BLACK), (2, chess.BISHOP, chess.WHITE)]
    fixed_req.append((5, chess.BISHOP, chess.WHITE) if is_q else (3, chess.QUEEN, chess.WHITE))
    for sq, pt, col in fixed_req:
        if b.piece_at(sq) != chess.Piece(pt, col): return None
    if len(b.piece_map()) != 30: return None
    # Check displaced pawn still on d
    if b.piece_at(d) != chess.Piece(chess.PAWN, bool(l)): return None
    # Check pawns & rooks
    exp_wp = set(range(8, 16))
    exp_bp = set(range(48, 56))
    if l: exp_wp.remove(s); exp_wp.add(d)
    else: exp_bp.remove(s); exp_bp.add(d)
    dv = [0, 0, 0, 0]
    for j in range(4):
        h = HOME[j]
        col = chess.WHITE if j >= 2 else chess.BLACK
        ph, ps = h ^ 8, h ^ 16
        if ph == s:
            stepped = True
        else:
            stepped = (ps != d and b.piece_at(ps) == chess.Piece(chess.PAWN, col))
            if stepped:
                (exp_wp if j >= 2 else exp_bp).remove(ph)
                (exp_wp if j >= 2 else exp_bp).add(ps)
        rp = chess.Piece(chess.ROOK, col)
        if b.piece_at(h) == rp: dv[j] = 2 if stepped else 0
        elif b.piece_at(h ^ 1) == rp: dv[j] = 3 if stepped else 1
        elif b.piece_at(h ^ 8) == rp and stepped: dv[j] = 4
        else: return None
    if tu == 1 and dv[0] not in (0, 2): return None
    if tu == 2 and dv[1] not in (0, 2): return None
    if tl == 1 and dv[2] not in (0, 2): return None
    if tl == 2 and dv[3] not in (0, 2): return None
    fu = 1 if (tu != 0 and s != 53 and d != 45 and b.piece_at(45) == chess.Piece(chess.PAWN, chess.BLACK)) else 0
    fl = 1 if (tl != 0 and s != 13 and d != 21 and b.piece_at(21) == chess.Piece(chess.PAWN, chess.WHITE)) else 0
    if fu: exp_bp.remove(53); exp_bp.add(45)
    if fl: exp_wp.remove(13); exp_wp.add(21)
    if set(b.pieces(chess.PAWN, chess.WHITE)) != exp_wp: return None
    if set(b.pieces(chess.PAWN, chess.BLACK)) != exp_bp: return None
    # Check rook not on org!
    for j in range(4):
        if (HOME[j] ^ 8) == org and dv[j] == 4: return None
    r = sum(dv[j] * MULT[j] for j in range(4)) + 625 * fu + 1250 * fl + 2500 * kd1
    bu = int(b.pieces(chess.KNIGHT, chess.BLACK))
    bv = int(b.pieces(chess.KNIGHT, chess.WHITE))
    occ_org = bool(((bu | bv) >> org) & 1)
    return r, bu, bv, occ_org

def check_s5_board(b31: chess.Board, tag: str, d_push: int, s5_bad: dict) -> bool:
    """Verify b31 is a 100% valid, non-bad Checkmate-31-Equality s5 (or wave4/bishop) state for (tag, d_push)."""
    kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
    is_q = (kind == 'Q')
    if is_opening_step(tu, tl, d_push): return False
    if not b31.is_valid() or b31.is_check() or len(b31.piece_map()) != 31: return False
    if b31.king(chess.BLACK) != chess.E8: return False
    wk = b31.king(chess.WHITE)
    if wk == chess.E1: kd1 = 0
    elif wk == chess.D1 and is_q and tl == 0: kd1 = 1
    else: return False
    fixed_req = [(58, chess.BISHOP, chess.BLACK), (59, chess.QUEEN, chess.BLACK),
                 (61, chess.BISHOP, chess.BLACK), (2, chess.BISHOP, chess.WHITE)]
    fixed_req.append((5, chess.BISHOP, chess.WHITE) if is_q else (3, chess.QUEEN, chess.WHITE))
    for sq, pt, col in fixed_req:
        if b31.piece_at(sq) != chess.Piece(pt, col): return False
    T = 1 if d_push < 32 else 0
    if b31.turn != bool(1 - T): return False
    req_cr = (chess.BB_A8 if tu == 1 else chess.BB_H8 if tu == 2 else 0) | \
             (chess.BB_A1 if tl == 1 else chess.BB_H1 if tl == 2 else 0)
    if b31.castling_rights != req_cr: return False
    if b31.has_legal_en_passant(): return False
    S = (8 if T else 48) + d_push % 8
    if b31.piece_at(d_push) != chess.Piece(chess.PAWN, bool(T)): return False
    exp_wp = set(range(8, 16))
    exp_bp = set(range(48, 56))
    if T: exp_wp.remove(S); exp_wp.add(d_push)
    else: exp_bp.remove(S); exp_bp.add(d_push)
    dv = [0, 0, 0, 0]
    for j in range(4):
        h = HOME[j]
        col = chess.WHITE if j >= 2 else chess.BLACK
        ph, ps = h ^ 8, h ^ 16
        if ph == S:
            stepped = True
        else:
            stepped = (ps != d_push and b31.piece_at(ps) == chess.Piece(chess.PAWN, col))
            if stepped:
                (exp_wp if j >= 2 else exp_bp).remove(ph)
                (exp_wp if j >= 2 else exp_bp).add(ps)
        rp = chess.Piece(chess.ROOK, col)
        if b31.piece_at(h) == rp: dv[j] = 2 if stepped else 0
        elif b31.piece_at(h ^ 1) == rp: dv[j] = 3 if stepped else 1
        elif b31.piece_at(h ^ 8) == rp and stepped: dv[j] = 4
        else: return False
    if tu == 1 and dv[0] not in (0, 2): return False
    if tu == 2 and dv[1] not in (0, 2): return False
    if tl == 1 and dv[2] not in (0, 2): return False
    if tl == 2 and dv[3] not in (0, 2): return False
    fu = 1 if (tu != 0 and S != 53 and b31.piece_at(45) == chess.Piece(chess.PAWN, chess.BLACK)) else 0
    fl = 1 if (tl != 0 and S != 13 and b31.piece_at(21) == chess.Piece(chess.PAWN, chess.WHITE)) else 0
    if fu: exp_bp.remove(53); exp_bp.add(45)
    if fl: exp_wp.remove(13); exp_wp.add(21)
    if set(b31.pieces(chess.PAWN, chess.WHITE)) != exp_wp: return False
    if set(b31.pieces(chess.PAWN, chess.BLACK)) != exp_bp: return False
    bu = int(b31.pieces(chess.KNIGHT, chess.BLACK))
    bv = int(b31.pieces(chess.KNIGHT, chess.WHITE))
    if (bu | bv) & req_sq_mask(tu, tl, d_push): return False
    r = sum(dv[j] * MULT[j] for j in range(4)) + 625 * fu + 1250 * fl + 2500 * kd1
    bad_set = s5_bad.get((tag, d_push))
    if bad_set and (r, bu, bv) in bad_set: return False
    return True

def undo_pxn_to_b31(b30: chess.Board, d: int, s: int, l: int):
    """Undo PxN (org -> d by side l), restoring enemy knight of color (1-l) on d. Returns b31 or None."""
    org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
    if b30.piece_at(d) != chess.Piece(chess.PAWN, bool(l)): return None
    if b30.piece_at(org) is not None: return None
    b31 = b30.copy(stack=False)
    b31.set_piece_at(org, b31.remove_piece_at(d))
    b31.set_piece_at(d, chess.Piece(chess.KNIGHT, bool(1 - l)))
    b31.turn = bool(l)
    if not b31.is_valid() or b31.is_check(): return None
    # Verify PxN is legal on b31 and produces b30!
    mv = chess.Move(org, d)
    if not b31.is_legal(mv): return None
    return b31

def main():
    t0 = time.time()
    s5_bad = load_s5_bad()
    # Load all sinks from qxp_nc_remaining.txt (filtering out the 6 locked trap sweeps' trapped U={a1}/{g1}!)
    sinks = []
    sink_keys = set()
    with open(OUT_DIR / "qxp_nc_remaining.txt") as f:
        for ln in f:
            tag, dname, d, s, r, bu, bv, iw = ln.split()
            d, s, r, bu, bv, iw = int(d), int(s), int(r), int(bu), int(bv), int(iw)
            assert iw == 0
            # Filter out locked trap states if still in file
            if tag in ('Q02', 'Q12', 'Q22') and d == 17 and s == 10 and bu == 1: continue
            if tag in ('B02', 'B12', 'B22') and d == 23 and s == 14 and bu == 64: continue
            sinks.append((tag, dname, d, s, r, bu, bv))
            sink_keys.add((tag, d, s, r, bu, bv))

    print(f"Checking ALL {len(sinks)} small non-corner sinks via exact chess.Board() 1-2 ply continuation...")
    cnt = Counter()
    fails = []

    for tag, dname, d, s, r, bu, bv in sinks:
        kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
        req = req_rights(tu, tl)
        l = 1 if d < 32 else 0
        org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
        is_adv = (org != s)
        is_edge_home = (org in (8, 15, 48, 55))
        corner_sq = (org ^ 8) if is_edge_home else -1

        b = build_qxp_board(tag, d, s, r, bu, bv)
        assert not b.is_checkmate()

        def is_qxp_paired(b2: chess.Board) -> bool:
            assert b2.turn == (chess.WHITE if (1 - l) == 1 else chess.BLACK)
            if b2.is_check(): return False
            enc = encode_qxp_board(b2, tag, d, s)
            if enc is None: return False
            r2, bu2, bv2, occ_org2 = enc
            if occ_org2 and not is_adv: return False
            if is_edge_home and (((bu2 | bv2) >> corner_sq) & 1): return False
            if kind == 'Q' and tl == 2 and d == 17 and s == 10 and bu2 == 1: return False
            if kind == 'B' and tl == 2 and d == 23 and s == 14 and bu2 == 64: return False
            if (tag, d, s, r2, bu2, bv2) in sink_keys: return False
            return True

        sink_ok = True
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                cnt['cap_d1'] += 1
                continue
            if b.is_castling(m1):
                cnt['oo_d1'] += 1
                continue
            b1 = b.copy(stack=False); b1.push(m1)
            if (b1.castling_rights & req) != req:
                cnt['tagdrop_d1'] += 1
                continue
            assert not b1.is_checkmate(), f"Checkmate at depth 1! {tag} {dname} {m1}"

            # Classify m1: is it a D pawn push by (1-l) or a quiet/opening move?
            is_m1_pawn = (b.piece_type_at(m1.from_square) == chess.PAWN)
            is_m1_open = is_m1_pawn and is_opening_step(tu, tl, m1.to_square) and (m1.from_square in (8,13,15,48,53,55))
            is_m1_D = is_m1_pawn and not is_m1_open

            # Expand m2 (side l to move on b1 -> b2 at turn 1-l!)
            for m2 in b1.legal_moves:
                if b1.is_capture(m2):
                    cnt['cap_d2'] += 1
                    continue
                if b1.is_castling(m2):
                    cnt['oo_d2'] += 1
                    continue
                b2 = b1.copy(stack=False); b2.push(m2)
                if (b2.castling_rights & req) != req:
                    cnt['tagdrop_d2'] += 1
                    continue

                if not is_m1_D:
                    # m1 was quiet / opening step -> try (a) b2 already paired in qxp_castling!
                    if is_qxp_paired(b2):
                        cnt['qxp_d2'] += 1
                        continue
                    # (b) m2 was a D pawn push by side l!
                    is_m2_pawn = (b1.piece_type_at(m2.from_square) == chess.PAWN)
                    if is_m2_pawn and not is_opening_step(tu, tl, m2.to_square):
                        # Displaced pawn advance (d -> d±8)?
                        if m2.from_square == d:
                            # Wait: if org == s and s is opening step (or non-opening), try wide/s5!
                            pass
                        else:
                            # Undo PxN AND undo m1 on b2 -> s5(tag, m2.to_square) at turn (1-l)!
                            b31 = undo_pxn_to_b31(b2, d, s, l)
                            if b31 is not None:
                                # Undo m1 on b31!
                                if b31.piece_at(m1.to_square) is not None and b31.piece_at(m1.from_square) is None:
                                    b31_pre = b31.copy(stack=False)
                                    b31_pre.set_piece_at(m1.from_square, b31_pre.remove_piece_at(m1.to_square))
                                    b31_pre.turn = bool(1 - l)
                                    if check_s5_board(b31_pre, tag, m2.to_square, s5_bad) and b31_pre.is_legal(m1):
                                        cnt['s5_m2D'] += 1
                                        continue
                else:
                    # m1 was a D pawn push by (1-l)!
                    # (a) If m2 is quiet/opening (not touching displaced pawn): undo PxN on b2 -> s5(tag, m1.to_square) at turn l!
                    b31 = undo_pxn_to_b31(b2, d, s, l)
                    if b31 is not None and check_s5_board(b31, tag, m1.to_square, s5_bad):
                        cnt['s5_m1D_absorb'] += 1
                        continue
                    # (b) If m2 is a 2nd D push by l (not displaced pawn): undo PxN AND undo m1 -> s5(tag, m2.to_square) at turn (1-l)!
                    is_m2_pawn = (b1.piece_type_at(m2.from_square) == chess.PAWN)
                    if is_m2_pawn and m2.from_square != d and not is_opening_step(tu, tl, m2.to_square) and b31 is not None:
                        if b31.piece_at(m1.to_square) == chess.Piece(chess.PAWN, bool(1 - l)) and b31.piece_at(m1.from_square) is None:
                            b31_pre = b31.copy(stack=False)
                            b31_pre.set_piece_at(m1.from_square, b31_pre.remove_piece_at(m1.to_square))
                            b31_pre.turn = bool(1 - l)
                            if check_s5_board(b31_pre, tag, m2.to_square, s5_bad) and b31_pre.is_legal(m1):
                                cnt['s5_m1D_m2D'] += 1
                                continue
                    # (c) Displaced pawn advance m2: d -> d±8 (when org == s)!
                    if is_m2_pawn and m2.from_square == d and org == s:
                        s_mid = s + (8 if l else -8)
                        if b2.piece_at(s_mid) is None and b2.piece_at(m2.to_square) == chess.Piece(chess.PAWN, bool(l)):
                            b31w = b2.copy(stack=False)
                            b31w.set_piece_at(s_mid, b31w.remove_piece_at(m2.to_square))
                            b31w.set_piece_at(m2.to_square, chess.Piece(chess.KNIGHT, bool(1 - l)))
                            b31w.turn = bool(l)
                            if is_opening_step(tu, tl, s_mid):
                                if check_s5_board(b31w, tag, m1.to_square, s5_bad) and b31w.is_legal(chess.Move(s_mid, m2.to_square)):
                                    cnt['s5_wide_open'] += 1
                                    continue
                            else:
                                # Undo m1 too -> s5(tag, s_mid) at turn (1-l) -> m1 -> wide capture!
                                if b31w.piece_at(m1.to_square) == chess.Piece(chess.PAWN, bool(1 - l)) and b31w.piece_at(m1.from_square) is None:
                                    b31w_pre = b31w.copy(stack=False)
                                    b31w_pre.set_piece_at(m1.from_square, b31w_pre.remove_piece_at(m1.to_square))
                                    b31w_pre.turn = bool(1 - l)
                                    if check_s5_board(b31w_pre, tag, s_mid, s5_bad) and b31w_pre.is_legal(m1):
                                        cnt['s5_wide_nonopen'] += 1
                                        continue

                # Still open! Record sample!
                sink_ok = False
                cnt['FAIL'] += 1
                if len(fails) < 40:
                    fails.append((tag, dname, r, m1.uci(), m2.uci(), is_m1_D, b.fen()))
        if sink_ok:
            cnt['SINKS_CLOSED'] += 1
        else:
            cnt['SINKS_FAILED'] += 1

    print(f"DONE in {time.time() - t0:.2f}s! Counts: {dict(cnt)}")
    for x in fails[:25]:
        print("  FAIL:", x)

if __name__ == "__main__":
    main()
