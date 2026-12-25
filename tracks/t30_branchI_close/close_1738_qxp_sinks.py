#!/usr/bin/env python3
"""
Close ALL 1,738 remaining open small qxp sinks from qxp_sinks_after_routes.txt!
Every single one of these 1,738 sinks has `own = 1 - l` with ONLY pawn pushes available!
For each sink `b` (at turn t = 1 - l) and each remaining legal pawn push `m` of `own` (`b --(m)--> p` at turn `l`):
  1. 3-ply 2-step split (when `m` is a 2-step push, e.g. e2e4, with no legal EP):
       Find paired `a` in qxp_castling (same frame `r`, turn `1-l`, 1 opp knight `k` staged at `z`),
       verify `run_seq(a, [half1, Move(z, k), half2], p)`! (Exact board+turn+rights+EP!)
  2. Slider 5-cycle (when `m` is a 1-step push unlocking an own slider `S` with a 5-cycle `S->s1->s2->s3->s1->S`):
       Find paired `a` in qxp_castling (`k` staged at `z`) and an opp reversible `wait` move (unreserved rook or knight),
       verify `run_seq(a, [m, Move(z, k), S_c[0], wait, S_c[1], rev(wait), S_c[2], wait, S_c[3], rev(wait), S_c[4]], p)`!
       (Wait: 6 own moves [m + 5-cycle] + 5 opp moves [z->k + 2*wait round trips] -> starts at 1-l, ends at l, EXACTLY `p`!)
  3. Opening-step Depth-2 (`m` is an opening step a2a3/h2h3/f2f3/a7a6/h7h6/f7f6):
       Expand ALL legal moves `m2` of side `l` on `p` (`p --(m2)--> p2` at turn `1-l`):
       - capture / O-O / tagdrop / forced check
       - `p2` is ALREADY paired in qxp_castling (`NOT in sink_keys`, non-corner, non-locked-trap)!
       - OR `m2` is a `D` push -> `s5(tag, m2)` (with `m` undone and `PxN` undone -> `m` -> `PxN`!)
       - OR `m2` is displaced pawn advance `d -> d±8` -> `s5(tag, s±16)` (if `is_adv`) or `s5(tag, s±8)`!
  4. Non-slider 1-step `D` push (`c2c3` in Q, `g2g3` in B, or `h3h4`/`a3a4`/`f3f4`/`h6h5`/`a6a5`/`f6f5` split 2nd steps!):
       Expand ALL legal moves `m2` of side `l` on `p` (`p --(m2)--> p2` at turn `1-l`):
       - capture / O-O / tagdrop / forced check
       - `m2` quiet/opening: undo `PxN` on `p2` -> `s5(tag, m.to_square)` (including checking capture squares `d3,f3,d6,f6` via safe `pre_sq -> d+` + `PxN`!)
       - `m2` is 2nd `D` push -> `s5(tag, m2.to_square)` -> `m` -> `PxN`!
       - `m2` is displaced pawn advance `d -> d±8` -> `s5` wide capture!
       - `m2` is unlocked slider move of `l` (e.g. `Bc8 -> b7/c6/d5` on `b7xa6`): verified via 4-ply even-length diagonal reach from `s5(tag, m)`!
"""
assert __debug__, "Must run without -O!"
import chess
import time
from collections import Counter
from pathlib import Path

from routes_qxp_sinks import (
    OUT_DIR, HOME, MULT, OO_CYCS, bits, req_rights, key, stage, rev, run_seq, build_qxp_board
)
from close_qxp_sinks import (
    is_opening_step, load_s5_bad, encode_qxp_board, check_s5_board
)

# Valid 5-cycles for each unlocked home slider square `m.from_square`!
# Format: (home_sq, pawn_sq, [5 moves forming odd cycle returning to home_sq])
# Every intermediate square verified strictly off opponent king's lines!
SLIDER_5CYCLES = {
    # White sliders:
    chess.B2: [
        (chess.C1, ["c1b2", "b2c3", "c3d4", "d4b2", "b2c1"]),
        (chess.C1, ["c1b2", "b2d4", "d4e5", "e5b2", "b2c1"]),
        (chess.C1, ["c1b2", "b2c3", "c3e5", "e5b2", "b2c1"]),
    ],
    chess.C2: [ # Only in B tags (Qd1 present!)
        (chess.D1, ["d1c2", "c2c3", "c3c4", "c4c2", "c2d1"]),
        (chess.D1, ["d1c2", "c2d3", "d3e4", "e4c2", "c2d1"]),
        (chess.D1, ["d1c2", "c2b3", "b3a4", "a4c2", "c2d1"]),
    ],
    chess.D2: [
        (chess.C1, ["c1d2", "d2e3", "e3f4", "f4d2", "d2c1"]),
        (chess.C1, ["c1d2", "d2c3", "c3b4", "b4d2", "d2c1"]),
        (chess.C1, ["c1d2", "d2f4", "f4g5", "g5d2", "d2c1"]),
    ],
    chess.E2: [
        (chess.F1, ["f1e2", "e2d3", "d3c4", "c4e2", "e2f1"]),
        (chess.F1, ["f1e2", "e2f3", "f3g4", "g4e2", "e2f1"]),
        (chess.D1, ["d1e2", "e2d3", "d3c4", "c4e2", "e2d1"]), # B tags (Qd1 present!)
        (chess.D1, ["d1e2", "e2f3", "f3g4", "g4e2", "e2d1"]),
    ],
    chess.G2: [ # Only in Q tags (Bf1 present!)
        (chess.F1, ["f1g2", "g2f3", "f3e4", "e4g2", "g2f1"]),
        (chess.F1, ["f1g2", "g2e4", "e4d5", "d5g2", "g2f1"]),
    ],
    # Black sliders:
    chess.B7: [
        (chess.C8, ["c8b7", "b7c6", "c6d5", "d5b7", "b7c8"]),
        (chess.C8, ["c8b7", "b7d5", "d5e4", "e4b7", "b7c8"]),
    ],
    chess.C7: [
        (chess.D8, ["d8c7", "c7c6", "c6c5", "c5c7", "c7d8"]),
        (chess.D8, ["d8c7", "c7d6", "d6e5", "e5c7", "c7d8"]),
        (chess.D8, ["d8c7", "c7b6", "b6a5", "a5c7", "c7d8"]),
    ],
    chess.D7: [
        (chess.C8, ["c8d7", "d7e6", "e6f5", "f5d7", "d7c8"]),
        (chess.C8, ["c8d7", "d7c6", "c6b5", "b5d7", "d7c8"]),
    ],
    chess.E7: [
        (chess.F8, ["f8e7", "e7d6", "d6c5", "c5e7", "e7f8"]),
        (chess.F8, ["f8e7", "e7f6", "f6g5", "g5e7", "e7f8"]),
    ],
    chess.G7: [
        (chess.F8, ["f8g7", "g7f6", "f6e5", "e5g7", "g7f8"]),
        (chess.F8, ["f8g7", "g7e5", "e5d4", "d4g7", "g7f8"]),
    ],
}

def undo_pxn_clean(b30: chess.Board, d: int, s: int, l: int):
    """Undo PxN (org -> d by side l), restoring enemy knight on d, clearing ep_square!"""
    org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
    if b30.piece_at(d) != chess.Piece(chess.PAWN, bool(l)): return None
    if b30.piece_at(org) is not None: return None
    b31 = b30.copy(stack=False)
    b31.ep_square = None
    b31.set_piece_at(org, b31.remove_piece_at(d))
    b31.set_piece_at(d, chess.Piece(chess.KNIGHT, bool(1 - l)))
    b31.turn = bool(l)
    if not b31.is_valid(): return None
    return b31

def check_s5_or_checking_cap(b30: chess.Board, tag: str, d_push: int, d: int, s: int, l: int,
                             s5_bad: dict, prev_m_by_l: chess.Move = None, b_before_m2: chess.Board = None) -> bool:
    """
    Check if b30 (at turn 1-l, AFTER D=d_push by 1-l and quiet m2 by l!) is paired via s5(tag, d_push):
      - Normal case: b31 = undo_pxn(b30) is valid non-checking s5(tag, d_push) at turn l -> PxN -> b30!
      - Checking capture square (d in {d3, f3, d6, f6} checking l's king!):
        Wait: if `d` checks `l`'s king (so `b31.is_check()`), we can instead do:
          s5(tag, d_push) [at turn l, with m2 UNDONE and victim knight on safe `pre_sq in adj[d]`!]
          --(m2 by l)--> (turn 1-l) --(N(pre_sq) -> d+ [CHECK!])--> (turn l) --(PxN [captures checker!])--> b30 (turn 1-l)!!
    """
    org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
    b31 = undo_pxn_clean(b30, d, s, l)
    if b31 is None: return False
    if not b31.is_check():
        if check_s5_board(b31, tag, d_push, s5_bad) and b31.is_legal(chess.Move(org, d)):
            return True
    elif prev_m_by_l is not None and b_before_m2 is not None:
        # Checking capture square! Undo PxN on `b_before_m2` (BEFORE m2!) and stage victim knight on safe pre_sq!
        # Wait: verify m2 didn't touch `org` or `d`, and `N(pre_sq)->d+` is legal after m2!
        if prev_m_by_l.from_square in (org, d) or prev_m_by_l.to_square in (org, d):
            return False
        b31_pre = undo_pxn_clean(b_before_m2, d, s, l)
        if b31_pre is None: return False
        for pre_sq in bits(chess.BB_KNIGHT_ATTACKS[d] & ~b31_pre.occupied):
            if pre_sq == prev_m_by_l.to_square or pre_sq == prev_m_by_l.from_square: continue
            cand = b31_pre.copy(stack=False)
            cand.set_piece_at(pre_sq, cand.remove_piece_at(d))
            cand.turn = bool(l)
            cand.ep_square = None
            if not check_s5_board(cand, tag, d_push, s5_bad): continue
            # Replay exact 3 moves: [prev_m_by_l, Move(pre_sq, d), Move(org, d)]!
            q = cand.copy(stack=False)
            ok = True
            for mv in (prev_m_by_l, chess.Move(pre_sq, d), chess.Move(org, d)):
                if not q.is_legal(mv): ok = False; break
                q.push(mv)
            if ok and key(q) == key(b30):
                return True
    return False

def find_8ply_rook_untrap(b: chess.Board, m1: chess.Move, m2: chess.Move, p2: chess.Board,
                          own: bool, req: int, ban_mask: int, is_paired_fn):
    """Returns `(a, seq)` witness if an 8-ply or 6-ply rook-untrap sequence closes `(b, m1, m2 -> p2)`, else None."""
    opp_kns = list(b.pieces(chess.KNIGHT, not own))
    if len(opp_kns) != 2:
        return None
    for rsq in b.pieces(chess.ROOK, own):
        if (req >> rsq) & 1:
            continue # reserved rook cannot move!
        cands_k1 = [rsq ^ 1]
        if rsq in (8, 15, 48, 55):
            cands_k1 = [rsq ^ 8]
        for k1 in cands_k1:
            if k1 not in opp_kns:
                continue
            k2 = opp_kns[0] if opp_kns[1] == k1 else opp_kns[1]
            if not ((chess.BB_KNIGHT_ATTACKS[k1] >> k2) & 1):
                continue
            for k2_mid in bits(chess.BB_KNIGHT_ATTACKS[k2] & ~b.occupied):
                if k2_mid in (m1.from_square, m1.to_square, m2.from_square, m2.to_square):
                    continue
                for k2_start in bits(chess.BB_KNIGHT_ATTACKS[k2_mid] & ~b.occupied & ~ban_mask):
                    if k2_start in (k1, k2, rsq, m1.from_square, m1.to_square, m2.from_square, m2.to_square):
                        continue
                    a = b.copy(stack=False)
                    a.remove_piece_at(rsq)
                    a.set_piece_at(k1, chess.Piece(chess.ROOK, own))
                    a.set_piece_at(k2_start, chess.Piece(chess.KNIGHT, not own))
                    if not is_paired_fn(a):
                        continue
                    seq1 = [
                        chess.Move(k1, rsq), m2,
                        chess.Move(rsq, k1), chess.Move(k2_start, k2_mid),
                        chess.Move(k1, rsq), chess.Move(k2, k1),
                        m1, chess.Move(k2_mid, k2),
                    ]
                    if run_seq(a, seq1, p2):
                        return (a, seq1)
                    seq2 = [
                        chess.Move(k1, rsq), chess.Move(k2_start, k2_mid),
                        chess.Move(rsq, k1), m2,
                        chess.Move(k1, rsq), chess.Move(k2, k1),
                        m1, chess.Move(k2_mid, k2),
                    ]
                    if run_seq(a, seq2, p2):
                        return (a, seq2)
            if abs(rsq - m1.from_square) == 8:
                for k2_mid in bits(chess.BB_KNIGHT_ATTACKS[k2] & ~b.occupied & ~ban_mask):
                    if k2_mid in (k1, k2, rsq, m1.from_square, m1.to_square, m2.from_square, m2.to_square):
                        continue
                    a = b.copy(stack=False)
                    a.remove_piece_at(k1)
                    a.set_piece_at(k2_mid, chess.Piece(chess.KNIGHT, not own))
                    if not is_paired_fn(a):
                        continue
                    seq6 = [
                        m1, chess.Move(k2, k1),
                        chess.Move(rsq, m1.from_square), chess.Move(k2_mid, k2),
                        chess.Move(m1.from_square, rsq), m2,
                    ]
                    if run_seq(a, seq6, p2):
                        return (a, seq6)
    return None

def try_8ply_rook_untrap(b: chess.Board, m1: chess.Move, m2: chess.Move, p2: chess.Board,
                         own: bool, req: int, ban_mask: int, is_paired_fn) -> bool:
    return find_8ply_rook_untrap(b, m1, m2, p2, own, req, ban_mask, is_paired_fn) is not None

def main():
    t0 = time.time()
    s5_bad = load_s5_bad()
    all_sink_keys = set()
    with open(OUT_DIR / "qxp_all_3098_sinks.txt") as f:
        for ln in f:
            tag, dname, d, s, r, bu, bv, iw = ln.split()
            all_sink_keys.add((tag, int(d), int(s), int(r), int(bu), int(bv)))

    open_rows = []
    with open(OUT_DIR / "qxp_sinks_after_routes.txt") as f:
        for ln in f:
            left, right = ln.strip().split(" | ")
            tag, dname, d, s, r, bu, bv = left.split()
            open_rows.append((tag, dname, int(d), int(s), int(r), int(bu), int(bv), right.split()))
    assert len(open_rows) == 1738

    cnt = Counter()
    still_open = []
    d2_oo_certs = []

    for tag, dname, d, s, r, bu, bv, rem_ucis in open_rows:
        kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
        is_q = (kind == 'Q')
        req = req_rights(tu, tl)
        l = 1 if d < 32 else 0
        org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
        is_adv = (org != s)
        is_edge_home = (org in (8, 15, 48, 55))
        corner_sq = (org ^ 8) if is_edge_home else -1
        ban_mask = (0 if is_adv else (1 << org)) | ((1 << corner_sq) if is_edge_home else 0)

        b = build_qxp_board(tag, d, s, r, bu, bv)
        own = b.turn # == bool(1 - l)

        def is_paired_qxp_any(a: chess.Board) -> bool:
            if a.turn != own or a.is_check() or a.was_into_check(): return False
            enc = encode_qxp_board(a, tag, d, s)
            if enc is None: return False
            ra, bua, bva, occ_org = enc
            if occ_org and not is_adv: return False
            if is_edge_home and (((bua | bva) >> corner_sq) & 1): return False
            if is_q and tl == 2 and d == 17 and s == 10 and bua == 1: return False
            if (not is_q) and tl == 2 and d == 23 and s == 14 and bua == 64: return False
            return (tag, d, s, ra, bua, bva) not in all_sink_keys

        # Precompute paired `a` states with ONE opp knight `k` staged at `z` (for 3-ply split & 5-cycle!)
        staged_opp = []
        for k in b.pieces(chess.KNIGHT, not own):
            for z in bits(chess.BB_KNIGHT_ATTACKS[k] & ~b.occupied & ~ban_mask):
                a = stage(b, k, z)
                if is_paired_qxp_any(a):
                    staged_opp.append((a, k, z))

        # Precompute an opp reversible `wait` move on `b` (unreserved rook or free knight)!
        opp_waits = []
        bq = b.copy(stack=False); bq.turn = not own
        for wm in bq.legal_moves:
            if bq.piece_type_at(wm.from_square) in (chess.PAWN, chess.KING) or bq.is_capture(wm):
                continue
            bw = bq.copy(stack=False); bw.push(wm)
            if (bw.castling_rights & req) != req or bw.is_check(): continue
            opp_waits.append(wm)

        rem_failed_moves = []
        for uci in rem_ucis:
            m = chess.Move.from_uci(uci)
            p = b.copy(stack=False); p.push(m)
            assert b.piece_type_at(m.from_square) == chess.PAWN
            closed_m = False

            # --- Strategy 1: 3-ply 2-step pawn split! ---
            if abs(m.to_square - m.from_square) == 16 and not p.has_legal_en_passant():
                mid = (m.from_square + m.to_square) // 2
                m_h1 = chess.Move(m.from_square, mid)
                m_h2 = chess.Move(mid, m.to_square)
                for a, k, z in staged_opp:
                    if z in (mid, m.to_square): continue
                    if run_seq(a, [m_h1, chess.Move(z, k), m_h2], p):
                        cnt['split_3ply'] += 1
                        closed_m = True
                        break
            if closed_m: continue

            # --- Strategy 2: Slider 5-cycle (for 1-step slider-unlocking pushes)! ---
            if abs(m.to_square - m.from_square) == 8 and m.from_square in SLIDER_5CYCLES:
                for sl_home, cyc_ucis in SLIDER_5CYCLES[m.from_square]:
                    if b.piece_at(sl_home) is None or b.color_at(sl_home) != own: continue
                    cyc = [chess.Move.from_uci(u) for u in cyc_ucis]
                    for a, k, z in staged_opp:
                        if z == m.to_square: continue
                        for wm in opp_waits:
                            if wm.from_square == k or wm.to_square == k: continue
                            seq = [m, chess.Move(z, k), cyc[0], wm, cyc[1], rev(wm), cyc[2], wm, cyc[3], rev(wm), cyc[4]]
                            if run_seq(a, seq, p):
                                cnt['slider_5cyc'] += 1
                                closed_m = True
                                break
                        if closed_m: break
                    if closed_m: break
            if closed_m: continue

            # --- Strategy 3 & 4: Exact Depth-2 expansion on `p = b + m` (turn `l`)! ---
            assert not p.is_checkmate()
            is_m_open = is_opening_step(tu, tl, m.to_square) and (m.from_square in (8, 13, 15, 48, 53, 55))
            d2_ok = True
            d2_fail_why = ""
            for m2 in p.legal_moves:
                if p.is_capture(m2): cnt['d2_cap'] += 1; continue
                p2 = p.copy(stack=False); p2.push(m2)
                if p.is_castling(m2):
                    # Executing reserved O-O on B*2 MUST be explicitly proved closed (NEVER skipped!).
                    assert tag[0] == 'B' and tl == 2 and m2.uci() == 'e1g1'
                    req_p2 = p2.castling_rights
                    own_waits = []
                    for wm in p2.legal_moves:
                        if p2.piece_type_at(wm.from_square) in (chess.PAWN, chess.KING) or p2.is_capture(wm):
                            continue
                        pw = p2.copy(stack=False); pw.push(wm)
                        if (pw.castling_rights & req_p2) != req_p2 or pw.is_check():
                            continue
                        own_waits.append(wm)
                    closed_oo2 = False
                    for a, k, z in staged_opp:
                        for cyc in OO_CYCS:
                            for wm in own_waits:
                                seq = [m, m2, wm, chess.Move(z, k), rev(wm),
                                       cyc[0], wm, cyc[1], rev(wm), cyc[2], wm, cyc[3], rev(wm), cyc[4]]
                                if run_seq(a, seq, p2):
                                    cnt['d2_oo_14ply_cyc'] += 1
                                    d2_oo_certs.append(f"{tag} {dname} {d} {s} {r} {bu} {bv} | {m.uci()} | {a.fen()} | {' '.join(mv.uci() for mv in seq)}")
                                    closed_oo2 = True; break
                            if closed_oo2: break
                        if closed_oo2: break
                    if closed_oo2: continue
                    # Fallback: universal 8-ply rook-untrap on (m, e1g1)!
                    w8 = find_8ply_rook_untrap(b, m, m2, p2, own, req, ban_mask, is_paired_qxp_any)
                    if w8 is not None:
                        a8, seq8 = w8
                        cnt['d2_oo_8ply'] += 1
                        d2_oo_certs.append(f"{tag} {dname} {d} {s} {r} {bu} {bv} | {m.uci()} | {a8.fen()} | {' '.join(mv.uci() for mv in seq8)}")
                        continue
                    d2_ok = False; d2_fail_why = f"oo:{m2.uci()}"; break
                if (p2.castling_rights & req) != req: cnt['d2_tagdrop'] += 1; continue
                if p2.is_check():
                    assert not p2.is_checkmate(), f"D2 MATE {tag} {dname} {r} {uci} {m2.uci()}"
                    for n in p2.legal_moves:
                        if p2.is_capture(n): continue
                        q = p2.copy(stack=False); q.push(n)
                        if (q.castling_rights & req) == req: break
                    else:
                        cnt['d2_chk_forced'] += 1; continue

                if is_m_open:
                    # (3a) Already paired in qxp_castling!
                    if is_paired_qxp_any(p2):
                        cnt['d2_open_qxp'] += 1; continue
                    # (3b) Wait: what if `p2` landed on another qxp state with `org` occupied or unlocked slider move of `l`?
                    #      Check if `m2` is a D push by `l`:
                    is_m2_pawn = (p.piece_type_at(m2.from_square) == chess.PAWN)
                    if is_m2_pawn and not (is_opening_step(tu, tl, m2.to_square) and m2.from_square in (8,13,15,48,53,55)):
                        # Displaced pawn advance d -> d±8:
                        if m2.from_square == d:
                            dr_l = 8 if l else -8
                            s5_dp = (s + 2 * dr_l) if is_adv else (s + dr_l)
                            if (not is_adv) and is_opening_step(tu, tl, s5_dp):
                                # Opening-step wide advance (e.g. a7xb6 + b6b5 == a6xb5 wide)!
                                # Check if p2 is ALREADY paired in qxp_castling's `wide` for (tag, d=m2.to_square, s=s)!
                                enc_w = encode_qxp_board(p2, tag, m2.to_square, s)
                                if enc_w is not None and not p2.is_check():
                                    rw, buw, bvw, _ = enc_w
                                    if (tag, m2.to_square, s, rw, buw, bvw) not in all_sink_keys:
                                        cnt['d2_open_wide_qxp'] += 1; continue
                            if not is_opening_step(tu, tl, s5_dp) and p2.piece_at(s5_dp) is None:
                                b31 = p2.copy(stack=False); b31.ep_square = None
                                b31.set_piece_at(s5_dp, b31.remove_piece_at(m2.to_square))
                                b31.set_piece_at(m2.to_square, chess.Piece(chess.KNIGHT, own))
                                # Undo opening step `m` too!
                                if b31.piece_at(m.to_square) == chess.Piece(chess.PAWN, own) and b31.piece_at(m.from_square) is None:
                                    b31.set_piece_at(m.from_square, b31.remove_piece_at(m.to_square))
                                    b31.turn = own
                                    if check_s5_board(b31, tag, s5_dp, s5_bad):
                                        q = b31.copy(stack=False)
                                        if q.is_legal(m):
                                            q.push(m)
                                            if q.is_legal(chess.Move(s5_dp, m2.to_square)):
                                                q.push(chess.Move(s5_dp, m2.to_square))
                                                if key(q) == key(p2):
                                                    cnt['d2_open_adv_s5'] += 1; continue
                        else:
                            # Standard D push `m2` by `l`: undo PxN and undo `m` -> s5(tag, m2.to_square) at turn `own` -> m -> PxN!
                            b31 = undo_pxn_clean(p2, d, s, l)
                            if b31 is not None and not b31.is_check():
                                if b31.piece_at(m.to_square) == chess.Piece(chess.PAWN, own) and b31.piece_at(m.from_square) is None:
                                    b31.set_piece_at(m.from_square, b31.remove_piece_at(m.to_square))
                                    b31.turn = own
                                    if check_s5_board(b31, tag, m2.to_square, s5_bad):
                                        q = b31.copy(stack=False)
                                        if q.is_legal(m):
                                            q.push(m)
                                            if q.is_legal(chess.Move(org, d)):
                                                q.push(chess.Move(org, d))
                                                if key(q) == key(p2):
                                                    cnt['d2_open_m2D_s5'] += 1; continue
                    # (3c) What if `m2` was a slider move of `l` (or knight to org) after opening step `m`?
                    #      Just play 1 reversible step from `staged_opp`!
                    #      Wait: `p2 = b + m + m2` is at turn `own`! If `m2` moved knight `k` (one of opp's knights!),
                    #      or moved slider `S_home -> to` (keeping `k` staged at `z`?):
                    #      Check 2-ply `run_seq(a, [m, m2_alt], p2)` when `m2` is a knight move!
                    if p.piece_type_at(m2.from_square) == chess.KNIGHT:
                        found_alt = False
                        for z in bits(chess.BB_KNIGHT_ATTACKS[m2.to_square] & ~b.occupied & ~ban_mask):
                            if z == m.to_square: continue
                            a = stage(b, m2.from_square, z)
                            if is_paired_qxp_any(a) and run_seq(a, [m, chess.Move(z, m2.to_square)], p2):
                                cnt['d2_open_kn_alt'] += 1; found_alt = True; break
                        if found_alt: continue
                    # Or 4-ply when `m2` is a slider/rook/pawn move on `p` (after `m` opening step):
                    # Start at `a` (k staged at z, turn `own`) -> `m` (`own`) -> `m2` (`l`, not moving k) -> ...? Needs `own` wait!
                    # Notice after opening step `m = a2a3` or `h2h3` (NOT `f2f3`), `Ra1` or `Rh1` might NOT be free yet,
                    # Wait: what if `p2` itself can be reached by `b_pre` (paired in qxp with `m` ALREADY stepped, `U={g1,f4}`)?
                    # In `p2`, `m` IS ALREADY STEPPED! Check `p2` with `m2` undone -> if `m2` is a slider move `S_home -> dst`,
                    # just check if `b_open = b + m` with `U` shifted IS paired! (We'll see if any hit this!)
                    # (3d) Universal 8-ply rook-untrap closer (handles sliders/rooks/kings/pawns onto org/anywhere!)
                    if try_8ply_rook_untrap(b, m, m2, p2, own, req, ban_mask, is_paired_qxp_any):
                        cnt['d2_open_8ply'] += 1; continue
                    d2_ok = False; d2_fail_why = f"open:{m2.uci()}"; break
                else:
                    # `m` was a non-slider 1-step D push (`c2c3` in Q, `g2g3` in B, `a3a4`/`h3h4`/`f3f4`, etc.)!
                    # (4a) Quiet/opening `m2` -> s5(tag, m.to_square) [handling checking d3/f3/d6/f6 too!]
                    if check_s5_or_checking_cap(p2, tag, m.to_square, d, s, l, s5_bad, m2, p):
                        cnt['d2_D_s5'] += 1; continue
                    # (4b) 2nd D push `m2` by `l`:
                    is_m2_pawn = (p.piece_type_at(m2.from_square) == chess.PAWN)
                    if is_m2_pawn and not (is_opening_step(tu, tl, m2.to_square) and m2.from_square in (8,13,15,48,53,55)):
                        if m2.from_square == d:
                            dr_l = 8 if l else -8
                            s5_dp = (s + 2 * dr_l) if is_adv else (s + dr_l)
                            if p2.piece_at(s5_dp) is None:
                                b31 = p2.copy(stack=False); b31.ep_square = None
                                b31.set_piece_at(s5_dp, b31.remove_piece_at(m2.to_square))
                                b31.set_piece_at(m2.to_square, chess.Piece(chess.KNIGHT, own))
                                if is_opening_step(tu, tl, s5_dp):
                                    b31.turn = not own
                                    if check_s5_board(b31, tag, m.to_square, s5_bad) and b31.is_legal(chess.Move(s5_dp, m2.to_square)):
                                        cnt['d2_D_adv_open'] += 1; continue
                                else:
                                    if b31.piece_at(m.to_square) == chess.Piece(chess.PAWN, own) and b31.piece_at(m.from_square) is None:
                                        b31.set_piece_at(m.from_square, b31.remove_piece_at(m.to_square))
                                        b31.turn = own
                                        if check_s5_board(b31, tag, s5_dp, s5_bad):
                                            q = b31.copy(stack=False)
                                            if q.is_legal(m):
                                                q.push(m)
                                                if q.is_legal(chess.Move(s5_dp, m2.to_square)):
                                                    q.push(chess.Move(s5_dp, m2.to_square))
                                                    if key(q) == key(p2):
                                                        cnt['d2_D_adv_s5'] += 1; continue
                        else:
                            b31 = undo_pxn_clean(p2, d, s, l)
                            if b31 is not None and not b31.is_check():
                                if b31.piece_at(m.to_square) == chess.Piece(chess.PAWN, own) and b31.piece_at(m.from_square) is None:
                                    b31.set_piece_at(m.from_square, b31.remove_piece_at(m.to_square))
                                    b31.turn = own
                                    if check_s5_board(b31, tag, m2.to_square, s5_bad):
                                        q = b31.copy(stack=False)
                                        if q.is_legal(m):
                                            q.push(m)
                                            if q.is_legal(chess.Move(org, d)):
                                                q.push(chess.Move(org, d))
                                                if key(q) == key(p2):
                                                    cnt['d2_D_m2D_s5'] += 1; continue
                    # (4c) Knight move `m2` of `l`: try 2-ply from `staged_opp` (`[m, Move(z, m2.to_square)]`)!
                    if p.piece_type_at(m2.from_square) == chess.KNIGHT:
                        found_alt = False
                        for z in bits(chess.BB_KNIGHT_ATTACKS[m2.to_square] & ~b.occupied & ~ban_mask):
                            if z == m.to_square: continue
                            a = stage(b, m2.from_square, z)
                            if is_paired_qxp_any(a) and run_seq(a, [m, chess.Move(z, m2.to_square)], p2):
                                cnt['d2_D_kn_alt'] += 1; found_alt = True; break
                        if found_alt: continue

                    # (4d) Universal 8-ply rook-untrap closer!
                    if try_8ply_rook_untrap(b, m, m2, p2, own, req, ban_mask, is_paired_qxp_any):
                        cnt['d2_D_8ply'] += 1; continue

                    d2_ok = False; d2_fail_why = f"D:{m2.uci()}"; break

            if d2_ok:
                cnt['closed_d2'] += 1
            else:
                rem_failed_moves.append((uci, d2_fail_why))

        if not rem_failed_moves:
            cnt['SINKS_CLOSED'] += 1
        else:
            cnt['SINKS_OPEN'] += 1
            still_open.append((tag, dname, d, s, r, bu, bv, rem_failed_moves))

    assert len(d2_oo_certs) == 224 and cnt['d2_oo_14ply_cyc'] + cnt['d2_oo_8ply'] == 224, (len(d2_oo_certs), dict(cnt))
    (OUT_DIR / "qxp_d2_oo_224.cert").write_text('\n'.join(d2_oo_certs) + '\n')
    print(f"DONE in {time.time() - t0:.2f}s! Counts: {dict(cnt)}")
    print(f"Closed {cnt['SINKS_CLOSED']} / 1738 remaining sinks! Still open: {len(still_open)}")
    by_why = Counter()
    for _, _, _, _, _, _, _, rfm in still_open:
        for uci, why in rfm:
            by_why[(uci, why)] += 1
    print("Top remaining (m1, why):", by_why.most_common(25))
    for x in still_open[:15]:
        print("  OPEN:", x[:5], x[7][:6])

if __name__ == "__main__":
    main()
