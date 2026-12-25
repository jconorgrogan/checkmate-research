"""Sound Abstract 4-Capture Verifier for the 6-Move Fortress: d3, h4, Be3, Nh3, Nc3, Rc1!

Surgical fixes from Run 2 (which hit 1.98M transitions with only 3 distinct patterns):
  1. Prefer Ke1-f1 BEFORE Ke1-d2 on ...Nxg2+ (avoids walking onto d-file pin!).
  2. When Rg1 is on g1 and Black enters h2, DO NOT walk into ...Qh2xh1; keep Rg1 on g1
     guarding h1/g2/f1 and wait with Qd1-d2 (or Rc1)!
  3. Clear b1 immediately: Rc1xb1 (Cap 1), and if Black recaptures ...Xxb1 (Cap 2),
     play Qd1xb1 (Cap 3 -> 29 men, Qb1 guards c1/d1/c2/b2 and blocks rank 1!).
  Plus: precompute allowed_cache per state for ~6x speedup (100% identical semantics!).
"""
import collections
import time
import chess as c
from verify4_proto import (
    P, N, B, R, Q, K, ALL_PT, NO_N, SLIDERS, DIAG_SLIDERS, ORTH_SLIDERS,
    PT_CHAR, SQ, DIR_BETWEEN, BETWEEN, RAYS, KNIGHT_ATTACKS, KING_ATTACKS,
    BLACK_PAWN_ATTACKERS, DIRS, ray_sliders,
    white_king, allowed_black_types_before, piece_attacks_sq,
    white_move_geometrically_ok, is_white_slider_path_clear_of_black
)

REL_SQ = frozenset(SQ[s] for s in (
    "a1 b1 c1 d1 e1 f1 g1 h1 "
    "a2 b2 c2 d2 e2 f2 g2 h2 "
    "a3 b3 c3 d3 e3 f3 g3 h3 "
    "c4 e4 h4"
).split())


def canonicalize(men, wdict, must_dict, forbid_dict):
    w_tup = tuple(sorted(wdict.items()))
    m_tup = tuple(sorted((sq, frozenset(pts)) for sq, pts in must_dict.items() if sq not in wdict))
    f_tup = tuple(sorted(
        (sq, frozenset(pts))
        for sq, pts in forbid_dict.items()
        if sq in REL_SQ and sq not in wdict and pts
    ))
    return (men, w_tup, m_tup, f_tup)


def enumerate_black_moves_fast(wdict, must_dict, allowed_cache, king_sq, men):
    for u in range(64):
        pts = allowed_cache[u]
        if not pts:
            continue
        uf, ur = c.square_file(u), c.square_rank(u)
        for pt in pts:
            if pt == N:
                for v in KNIGHT_ATTACKS[u]:
                    if v in must_dict or v == king_sq:
                        continue
                    is_cap = v in wdict
                    if is_cap and men == 29:
                        continue
                    yield (pt, u, v, None, is_cap)
            elif pt == K:
                for v in KING_ATTACKS[u]:
                    if v in must_dict or v in KING_ATTACKS[king_sq] or v == king_sq:
                        continue
                    is_cap = v in wdict
                    if is_cap and men == 29:
                        continue
                    yield (pt, u, v, None, is_cap)
            elif pt == P:
                if ur >= 1:
                    v = c.square(uf, ur - 1)
                    if v not in wdict and v not in must_dict:
                        if ur - 1 == 0:
                            for pr in (Q, R, B, N):
                                yield (pt, u, v, pr, False)
                        else:
                            yield (pt, u, v, None, False)
                            if ur == 6:
                                v2 = c.square(uf, 4)
                                if v2 not in wdict and v2 not in must_dict:
                                    yield (pt, u, v2, None, False)
                    if men >= 30:
                        for df in (-1, 1):
                            if 0 <= uf + df < 8:
                                vc = c.square(uf + df, ur - 1)
                                if vc in wdict and vc != king_sq:
                                    if ur - 1 == 0:
                                        for pr in (Q, R, B, N):
                                            yield (pt, u, vc, pr, True)
                                    else:
                                        yield (pt, u, vc, None, True)
            else:
                dirs = DIAG_DIRS_L if pt == B else (ORTH_DIRS_L if pt == R else DIRS)
                for d in dirs:
                    for v in RAYS[(u, d)]:
                        if v in must_dict:
                            break
                        if v in wdict:
                            if men >= 30 and v != king_sq:
                                yield (pt, u, v, None, True)
                            break
                        yield (pt, u, v, None, False)

ORTH_DIRS_L = [(1, 0), (-1, 0), (0, 1), (0, -1)]
DIAG_DIRS_L = [(1, 1), (1, -1), (-1, 1), (-1, -1)]


def check_disc_fast(u, v, wdict, must_dict, allowed_cache, king_sq):
    d = DIR_BETWEEN.get((king_sq, u))
    if d is None:
        return []
    if any(m in wdict for m in BETWEEN[(king_sq, u)]):
        return []
    ray = RAYS[(king_sq, d)]
    u_idx = ray.index(u)
    need_sliders = ray_sliders(d)
    v_idx = ray.index(v) if v in ray else 999
    for s_idx in range(u_idx + 1, len(ray)):
        s = ray[s_idx]
        if s in wdict:
            break
        if s_idx > v_idx:
            break
        if s == v:
            continue
        if allowed_cache[s] & need_sliders:
            return [d]
        if s in must_dict:
            break
    return []


def can_pin_fast(wu, wv, king_sq, wdict_after_b, b_pt_eff, b_u, b_v, must_before, allowed_cache):
    if wu == king_sq:
        return False
    d = DIR_BETWEEN.get((king_sq, wu))
    if d is None:
        return False
    d_move = DIR_BETWEEN.get((king_sq, wv))
    if d_move == d or d_move == (-d[0], -d[1]):
        return False
    if any(m in wdict_after_b for m in BETWEEN[(king_sq, wu)]):
        return False
    ray = RAYS[(king_sq, d)]
    wu_idx = ray.index(wu)
    need_sliders = ray_sliders(d)
    for s in ray[wu_idx + 1:]:
        if s in wdict_after_b:
            break
        if s == b_v:
            return b_pt_eff in need_sliders
        if s == b_u:
            continue
        if allowed_cache[s] & need_sliders:
            return True
        if s in must_before:
            break
    return False


def piece_attacks_sq_must(pt, u, target, wdict, must_dict):
    if u == target:
        return False
    if pt == N:
        return target in KNIGHT_ATTACKS[u]
    if pt == K:
        return target in KING_ATTACKS[u]
    if pt == P:
        return u in BLACK_PAWN_ATTACKERS[target]
    d = DIR_BETWEEN.get((u, target))
    if d is None or pt not in ray_sliders(d):
        return False
    return all((m not in wdict) and (m not in must_dict) for m in BETWEEN[(u, target)])


def can_att_kdest_fast(dest_sq, wdict_after_w, b_pt_eff, b_u, b_v, w_cap_bv, must_before, allowed_cache):
    must_after_b = {sq: pts for sq, pts in must_before.items() if sq != b_u}
    if not w_cap_bv:
        if piece_attacks_sq_must(b_pt_eff, b_v, dest_sq, wdict_after_w, must_after_b):
            return True
    for s in KNIGHT_ATTACKS[dest_sq]:
        if s != b_u and s != b_v and (s not in wdict_after_w) and (N in allowed_cache[s]):
            return True
    for s in BLACK_PAWN_ATTACKERS[dest_sq]:
        if s != b_u and s != b_v and (s not in wdict_after_w) and (P in allowed_cache[s]):
            return True
    for s in KING_ATTACKS[dest_sq]:
        if s != b_u and s != b_v and (s not in wdict_after_w) and (K in allowed_cache[s]):
            return True
    for d in DIRS:
        need = ray_sliders(d)
        for s in RAYS[(dest_sq, d)]:
            if s in wdict_after_w:
                break
            if s == b_v and not w_cap_bv:
                break
            if s == b_u:
                continue
            if allowed_cache[s] & need:
                return True
            if s in must_before:
                break
    return False


def is_ok_fast(w_pt, wu, wv, is_cap, men_now, king_sq, wdict_after_b,
               must_before, forb_after_b, must_after_b, allowed_cache,
               b_pt_eff, b_u, b_v, direct_check, active_disc):
    if wdict_after_b.get(wu) != w_pt or (wv in wdict_after_b):
        return False
    ok_g, _ = white_move_geometrically_ok(w_pt, wu, wv, wdict_after_b, is_cap)
    if not ok_g:
        return False
    if is_cap and (wv != b_v) and (wv not in must_before or wv == b_u):
        return False
    if (not is_cap) and (wv == b_v or (wv in must_before and wv != b_u)):
        return False
    if (not is_cap) and (forb_after_b.get(wv) != ALL_PT):
        if w_pt == P or men_now >= 30:
            return False
    clear, _ = is_white_slider_path_clear_of_black(w_pt, wu, wv, b_v, forb_after_b, must_after_b)
    if not clear:
        return False
    if can_pin_fast(wu, wv, king_sq, wdict_after_b, b_pt_eff, b_u, b_v, must_before, allowed_cache):
        return False
    if w_pt == K:
        wdict_after_w = dict(wdict_after_b)
        del wdict_after_w[wu]
        wdict_after_w[wv] = K
        if can_att_kdest_fast(wv, wdict_after_w, b_pt_eff, b_u, b_v, wv == b_v, must_before, allowed_cache):
            return False
    else:
        if direct_check:
            if not ((wv == b_v) or (b_pt_eff in SLIDERS and wv in BETWEEN.get((king_sq, b_v), ()))):
                return False
        if active_disc:
            valid_block = set(BETWEEN.get((king_sq, b_u), ())) | {b_u}
            for dr in active_disc:
                if wv not in valid_block:
                    return False
    return True


def make_shell_h4():
    ucis = ["d2d3", "h2h4", "c1e3", "g1h3", "b1c3", "a1c1"]
    b = c.Board()
    for uci in ucis:
        b.turn = c.WHITE
        b.push_uci(uci)
    wdict = {sq: b.piece_at(sq).piece_type for sq in c.SQUARES if b.piece_at(sq) and b.piece_at(sq).color == c.WHITE}
    forb = {}
    for sq in range(16):
        if sq not in wdict:
            forb[sq] = ALL_PT
    forb[SQ['g3']] = ALL_PT
    for s in ("b3", "c4", "e4"):
        forb[SQ[s]] = frozenset((N,))
    return wdict, {}, forb


def policy_h4_rc1(men_before, wdict_before, wdict, must_before, forbid_before,
                  forb_after_b, must_after_b, allowed_cache, king_sq,
                  b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, active_disc):
    b_pt_eff = b_promo if b_promo is not None else b_pt
    men_now = men_before - (1 if is_b_cap else 0)

    def ok(w_pt, wu, wv, is_cap):
        return is_ok_fast(
            w_pt, wu, wv, is_cap, men_now, king_sq, wdict,
            must_before, forb_after_b, must_after_b, allowed_cache,
            b_pt_eff, b_u, b_v, direct_check, active_disc
        )

    def try_list(cands, tag_prefix):
        for w_pt, wu, wv, is_cap, name in cands:
            if ok(w_pt, wu, wv, is_cap):
                return (w_pt, wu, wv, is_cap, f"{tag_prefix}:{name}")
        return None

    # =============================================================
    # PHASE A: men_now == 29 -> ANY clean capture is Capture 4 -> DRAW!
    # =============================================================
    if men_now == 29:
        non_k = sorted((wu, wpt) for wu, wpt in wdict.items() if wpt != K)
        for wu, wpt in non_k:
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"29:cap4_bv_{PT_CHAR[wpt]}")
        if ok(K, king_sq, b_v, True):
            return (K, king_sq, b_v, True, "29:cap4_bv_K")
        for msq in sorted(must_before):
            if msq == b_u:
                continue
            for wu, wpt in non_k:
                if ok(wpt, wu, msq, True):
                    return (wpt, wu, msq, True, f"29:cap4_must_{PT_CHAR[wpt]}")
            if ok(K, king_sq, msq, True):
                return (K, king_sq, msq, True, "29:cap4_must_K")
        if direct_check or active_disc:
            blk_pref = [
                (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
                (N, SQ['h3'], SQ['f2'], False, "Nh3f2"),
                (P, SQ['g2'], SQ['g3'], False, "g2g3"),
                (B, SQ['f1'], SQ['g2'], False, "Bf1g2"),
                (B, SQ['f1'], SQ['e2'], False, "Bf1e2"),
                (R, SQ['h1'], SQ['g1'], False, "Rh1g1"),
                (R, SQ['g1'], SQ['f1'], False, "Rg1f1"),
                (Q, SQ['d1'], SQ['d2'], False, "Qd1d2"),
            ]
            res = try_list(blk_pref, "29blk")
            if res:
                return res
            for wu, wpt in non_k:
                for dst in range(24):
                    if wpt == P and abs(c.square_rank(dst) - c.square_rank(wu)) != 1:
                        continue
                    if ok(wpt, wu, dst, False):
                        return (wpt, wu, dst, False, f"29blk:{PT_CHAR[wpt]}{c.square_name(wu)}-{c.square_name(dst)}")
            # FIX #1: Prefer f1 BEFORE d2 (and e1/g1 first when returning)!
            for dst in (SQ['e1'], SQ['f1'], SQ['g1'], SQ['d2'], SQ['d1'], SQ['e2'], SQ['f2']):
                if ok(K, king_sq, dst, False):
                    return (K, king_sq, dst, False, f"29K_{c.square_name(dst)}")
            return (None, f"29:IN_CHECK_UNRESOLVED direct={direct_check} disc={active_disc}")

        if (SQ['c3'] not in wdict) and (SQ['d2'] not in wdict) and wdict.get(SQ['e3']) == B:
            if ok(B, SQ['e3'], SQ['d2'], False):
                return (B, SQ['e3'], SQ['d2'], False, "29seal:Be3d2")

        wait_cands = []
        if king_sq != SQ['f1']:
            wait_cands.append((R, SQ['h1'], SQ['g1'], False, "Rh1g1"))
        wait_cands.extend([
            (R, SQ['g1'], SQ['h1'], False, "Rg1h1"),
            (R, SQ['h2'], SQ['h1'], False, "Rh2h1"),
            (R, SQ['a1'], SQ['b1'], False, "Ra1b1"),
            (R, SQ['b1'], SQ['a1'], False, "Rb1a1"),
            (Q, SQ['d1'], SQ['d2'], False, "Qd1d2"),
            (Q, SQ['d2'], SQ['d1'], False, "Qd2d1"),
            (Q, SQ['b1'], SQ['c1'], False, "Qb1c1"),
            (Q, SQ['c1'], SQ['b1'], False, "Qc1b1"),
            (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
            (B, SQ['d2'], SQ['e3'], False, "Bd2e3"),
            (R, SQ['c1'], SQ['b1'], False, "Rc1b1"),
            (R, SQ['b1'], SQ['c1'], False, "Rb1c1"),
            (B, SQ['f1'], SQ['g2'], False, "Bf1g2"),
            (B, SQ['g2'], SQ['f1'], False, "Bg2f1"),
            (N, SQ['h3'], SQ['g1'], False, "Nh3g1"),
            (N, SQ['g1'], SQ['h3'], False, "Ng1h3"),
        ])
        res = try_list(wait_cands, "29wait")
        if res:
            return res
        for wu, wpt in non_k:
            if wpt == P:
                continue
            for dst in range(24):
                if ok(wpt, wu, dst, False):
                    return (wpt, wu, dst, False, f"29wait_any:{PT_CHAR[wpt]}{c.square_name(wu)}-{c.square_name(dst)}")
        return (None, "29:NO_WAIT")

    # =============================================================
    # PHASE B: men_now in {32, 31, 30}
    # =============================================================
    if is_b_cap:
        recap_map = {
            SQ['b1']: [(Q, SQ['d1']), (Q, SQ['d2']), (R, SQ['c1'])],  # FIX #3: Qd1xb1 after Rc1xb1 ...Xxb1!
            SQ['c1']: [(Q, SQ['d1']), (Q, SQ['d2']), (R, SQ['b1']), (R, SQ['a1'])],
            SQ['c2']: [(R, SQ['c1']), (Q, SQ['d1']), (Q, SQ['d2']), (Q, SQ['c1']), (Q, SQ['b1'])],
            SQ['c3']: [(P, SQ['b2']), (Q, SQ['d2'])],
            SQ['d3']: [(P, SQ['c2']), (Q, SQ['d1']), (P, SQ['e2'])],
            SQ['d2']: [(Q, SQ['d1']), (B, SQ['e3']), (Q, SQ['c1']), (Q, SQ['c2'])],
            SQ['e2']: [(Q, SQ['d1']), (B, SQ['f1']), (Q, SQ['d2']), (Q, SQ['c2'])],
            SQ['e3']: [(P, SQ['f2']), (Q, SQ['d2'])],
            SQ['f2']: [(N, SQ['h3']), (B, SQ['e3']), (R, SQ['f1'])],
            SQ['f3']: [(P, SQ['e2']), (P, SQ['g2']), (B, SQ['e3'])],
            SQ['g2']: [(R, SQ['g1']), (B, SQ['f1']), (R, SQ['h2'])],
            SQ['g3']: [(P, SQ['f2']), (P, SQ['h2'])],
            SQ['h2']: [(R, SQ['h1'])],
            SQ['h3']: [(R, SQ['h1']), (R, SQ['h2']), (P, SQ['g2']), (B, SQ['f1'])],
            SQ['d1']: [(R, SQ['c1']), (R, SQ['b1']), (R, SQ['a1']), (Q, SQ['b1']), (K, SQ['e1'])],
            SQ['f1']: [(R, SQ['h1']), (R, SQ['g1']), (K, SQ['e1'])],
            SQ['g1']: [(R, SQ['h1']), (N, SQ['h3'])],
            SQ['h1']: [(R, SQ['g1'])],
        }
        for wpt, wu in recap_map.get(b_v, []):
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}c:{PT_CHAR[wpt]}x{c.square_name(b_v)}")
        if b_v == SQ['c3'] and ok(B, SQ['e3'], SQ['d2'], False):
            return (B, SQ['e3'], SQ['d2'], False, f"{men_now}c:seal_Be3d2")
        if direct_check or active_disc:
            for wu, wpt in sorted(wdict.items()):
                if wpt != K and ok(wpt, wu, b_v, True):
                    return (wpt, wu, b_v, True, f"{men_now}c:chk_{PT_CHAR[wpt]}")
            if ok(K, king_sq, b_v, True):
                return (K, king_sq, b_v, True, f"{men_now}c:chk_K")

    # Handle checks!
    if direct_check or active_disc:
        if b_v == SQ['f3']:
            for wpt, wu, nm in [(P, SQ['g2'], "gxf3"), (P, SQ['e2'], "exf3")]:
                if ok(wpt, wu, SQ['f3'], True):
                    return (wpt, wu, SQ['f3'], True, f"{men_now}chk:{nm}")
        if b_v == SQ['d3']:
            for wpt, wu, nm in [(P, SQ['c2'], "cxd3"), (Q, SQ['d1'], "Qxd3"), (P, SQ['e2'], "exd3")]:
                if ok(wpt, wu, SQ['d3'], True):
                    return (wpt, wu, SQ['d3'], True, f"{men_now}chk:{nm}")
        if b_pt_eff in DIAG_SLIDERS and DIR_BETWEEN.get((king_sq, b_v)) == (1, 1):
            for wpt, wu, wv, isc, nm in [
                (N, SQ['h3'], SQ['f2'], False, "Nh3f2_blk"),
                (P, SQ['g2'], SQ['g3'], False, "g2g3_blk"),
                (N, SQ['h3'], SQ['f2'], True, "Nh3xf2_blk"),
                (B, SQ['e3'], SQ['f2'], True, "Be3xf2_blk"),
            ]:
                if ok(wpt, wu, wv, isc):
                    return (wpt, wu, wv, isc, f"{men_now}chk:{nm}")
        if ok(B, SQ['e3'], SQ['d2'], False):
            return (B, SQ['e3'], SQ['d2'], False, f"{men_now}chk:blk_Be3d2")
        for wu, wpt in sorted(wdict.items()):
            if wpt != K and ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}chk:cap_{PT_CHAR[wpt]}")
        for wu, wpt in sorted(wdict.items()):
            if wpt == K:
                continue
            for dst in range(24):
                if wpt == P and abs(c.square_rank(dst) - c.square_rank(wu)) != 1:
                    continue
                if ok(wpt, wu, dst, False):
                    return (wpt, wu, dst, False, f"{men_now}chk:blk_{PT_CHAR[wpt]}{c.square_name(dst)}")
        if ok(K, king_sq, b_v, True):
            return (K, king_sq, b_v, True, f"{men_now}chk:Kx")
        for dst in (SQ['e1'], SQ['f1'], SQ['g1'], SQ['d2'], SQ['d1'], SQ['e2']):
            if ok(K, king_sq, dst, False):
                return (K, king_sq, dst, False, f"{men_now}chk:K{c.square_name(dst)}")
        return (None, f"{men_now}:IN_CHECK_UNRESOLVED direct={direct_check} disc={active_disc}")

    # Seal a5-e1 if Nc3 is missing
    if (SQ['c3'] not in wdict) and (SQ['d2'] not in wdict) and wdict.get(SQ['e3']) == B:
        if ok(B, SQ['e3'], SQ['d2'], False):
            return (B, SQ['e3'], SQ['d2'], False, f"{men_now}:seal_Be3d2")

    # Clear ANY Black piece landing on g3 immediately with f2xg3!
    if not is_b_cap and b_v == SQ['g3']:
        if ok(P, SQ['f2'], SQ['g3'], True):
            return (P, SQ['f2'], SQ['g3'], True, f"{men_now}:clr_f2xg3")

    # Clear Black knights on b3, c4, e4 AND b1 (FIX #3: Rc1xb1 clears Nb1 so d2 stays unattacked!)
    if not is_b_cap and b_pt_eff == N:
        if b_v == SQ['b1'] and ok(R, SQ['c1'], SQ['b1'], True):
            return (R, SQ['c1'], SQ['b1'], True, f"{men_now}:clr_Rc1xb1")
        if b_v == SQ['b3'] and ok(P, SQ['a2'], SQ['b3'], True):
            return (P, SQ['a2'], SQ['b3'], True, f"{men_now}:clr_a2xb3")
        if b_v == SQ['c4'] and ok(P, SQ['d3'], SQ['c4'], True):
            return (P, SQ['d3'], SQ['c4'], True, f"{men_now}:clr_d3xc4")
        if b_v == SQ['e4'] and ok(P, SQ['d3'], SQ['e4'], True):
            return (P, SQ['d3'], SQ['e4'], True, f"{men_now}:clr_d3xe4")

    clear_rules = {
        SQ['d2']: [(Q, SQ['d1']), (B, SQ['e3']), (Q, SQ['c1']), (Q, SQ['c2'])],
        SQ['c1']: [(Q, SQ['d1']), (Q, SQ['b1']), (R, SQ['b1']), (R, SQ['a1']), (Q, SQ['d2'])],
        SQ['d1']: [(R, SQ['c1']), (R, SQ['b1']), (Q, SQ['b1']), (R, SQ['a1']), (Q, SQ['d2']), (Q, SQ['c1'])],
        SQ['g1']: [(R, SQ['h1']), (N, SQ['h3'])],
        SQ['h1']: [(R, SQ['g1']), (R, SQ['h2'])],
        SQ['f1']: [(R, SQ['h1']), (R, SQ['g1'])],
        SQ['g2']: [(R, SQ['g1']), (B, SQ['f1']), (B, SQ['h3'])],
        SQ['f2']: [(N, SQ['h3']), (B, SQ['e3'])],
        SQ['e2']: [(Q, SQ['d1']), (B, SQ['f1'])],
        SQ['c2']: [(R, SQ['c1']), (Q, SQ['d1']), (Q, SQ['b1'])],
        SQ['d3']: [(P, SQ['c2']), (Q, SQ['d1']), (P, SQ['e2'])],
    }
    if not is_b_cap and b_v in clear_rules:
        for wpt, wu in clear_rules[b_v]:
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}:clr_{PT_CHAR[wpt]}x{c.square_name(b_v)}")

    # FIX #2: Only capture h2 from h1 (when f2 occupied). NEVER step Rg1->h1 into an enemy on h2!
    if not is_b_cap and b_v == SQ['h2'] and (SQ['f2'] in wdict):
        if ok(R, SQ['h1'], SQ['h2'], True):
            return (R, SQ['h1'], SQ['h2'], True, f"{men_now}:clr_Rh1xh2")
        # If Rg1 is on g1, DO NOT walk into h1! Wait with Qd1-d2 (or Qd2-d1) keeping Rg1 guarding h1,g2,f1!
        if wdict.get(SQ['g1']) == R:
            res = try_list([
                (Q, SQ['d1'], SQ['d2'], False, "Qd1d2_keepRg1"),
                (Q, SQ['d2'], SQ['d1'], False, "Qd2d1_keepRg1"),
                (R, SQ['c1'], SQ['b1'], False, "Rc1b1_keepRg1"),
                (R, SQ['b1'], SQ['c1'], False, "Rb1c1_keepRg1"),
            ], f"{men_now}h2")
            if res:
                return res

    # Wait! Note: do NOT move Rg1->h1 if an enemy might sit on h2 (forb_after_b[h2] != ALL_PT)!
    h2_empty = (forb_after_b.get(SQ['h2']) == ALL_PT) and (SQ['h2'] not in wdict)
    wait_cands = []
    if wdict.get(SQ['d1']) == R:
        wait_cands.append((R, SQ['d1'], SQ['c1'], False, "Rd1c1"))
    if wdict.get(SQ['h1']) == R:
        wait_cands.append((R, SQ['h1'], SQ['g1'], False, "Rh1g1"))
    if wdict.get(SQ['g1']) == R and h2_empty:
        wait_cands.append((R, SQ['g1'], SQ['h1'], False, "Rg1h1"))
    wait_cands.extend([
        (R, SQ['h2'], SQ['h1'], False, "Rh2h1"),
        (R, SQ['a1'], SQ['b1'], False, "Ra1b1"),
        (R, SQ['b1'], SQ['a1'], False, "Rb1a1"),
        (Q, SQ['d1'], SQ['d2'], False, "Qd1d2"),
    ])
    if SQ['c3'] in wdict:
        wait_cands.append((Q, SQ['d2'], SQ['d1'], False, "Qd2d1"))
    wait_cands.extend([
        (Q, SQ['b1'], SQ['c1'], False, "Qb1c1"),
        (Q, SQ['c1'], SQ['b1'], False, "Qc1b1"),
        (R, SQ['c1'], SQ['b1'], False, "Rc1b1"),
        (R, SQ['b1'], SQ['c1'], False, "Rb1c1"),
        (R, SQ['d1'], SQ['b1'], False, "Rd1b1"),
        (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
        (B, SQ['d2'], SQ['e3'], False, "Bd2e3"),
        (B, SQ['f1'], SQ['g2'], False, "Bf1g2"),
        (B, SQ['g2'], SQ['f1'], False, "Bg2f1"),
        (N, SQ['h3'], SQ['g1'], False, "Nh3g1"),
        (N, SQ['g1'], SQ['h3'], False, "Ng1h3"),
    ])
    res = try_list(wait_cands, f"{men_now}wait")
    if res:
        return res
    return (None, f"{men_now}:NO_WAIT")


def run_test(max_states=20000):
    t0 = time.time()
    init_w, init_m, init_f = make_shell_h4()
    visited = {}
    subsumed_by = collections.defaultdict(list)
    queue = collections.deque()

    def is_subsumed(men, w_tup, m_tup, f_dict):
        for old_f in subsumed_by[(men, w_tup, m_tup)]:
            if all(old_pts.issubset(f_dict.get(sq, ())) for sq, old_pts in old_f.items()):
                return True
        return False

    def enqueue(st, parent, desc):
        men, w_tup, m_tup, f_tup = st
        f_dict = dict(f_tup)
        if is_subsumed(men, w_tup, m_tup, f_dict):
            return False
        subsumed_by[(men, w_tup, m_tup)].append(f_dict)
        visited[st] = (parent, desc)
        queue.append(st)
        return True

    st0 = canonicalize(32, init_w, init_m, init_f)
    enqueue(st0, None, "START d3_h4_Be3_Nh3_Nc3_Rc1")
    failures = []
    trans = 0
    cap4 = 0
    expanded = 0
    keep_all = {SQ[s] for s in "a1 b1 c1 d1 e1 f1 g1 h1 a2 b2 c2 d2 e2 f2 g2 h2 g3".split()}
    keep_n = {SQ[s] for s in "b3 c4 e4 f3 d3".split()}

    while queue:
        st = queue.popleft()
        expanded += 1
        if expanded % 500 == 0:
            print(f"  [h4_rc1] exp={expanded} q={len(queue)} states={len(visited)} trans={trans} cap4={cap4} fails={len(failures)} t={time.time()-t0:.1f}s", flush=True)
        men, w_tup, m_tup, f_tup = st
        wdict = dict(w_tup)
        must_dict = dict(m_tup)
        forbid_dict = dict(f_tup)
        king_sq = white_king(wdict)
        allowed_cache = [
            allowed_black_types_before(sq, wdict, must_dict, forbid_dict, king_sq)
            for sq in range(64)
        ]

        for b_pt, b_u, b_v, b_promo, is_b_cap in enumerate_black_moves_fast(wdict, must_dict, allowed_cache, king_sq, men):
            trans += 1
            b_pt_eff = b_promo if b_promo is not None else b_pt
            wdict_after_b = dict(wdict)
            if is_b_cap:
                del wdict_after_b[b_v]
            must_after_b = dict(must_dict)
            must_after_b.pop(b_u, None)
            must_after_b[b_v] = frozenset((b_pt_eff,))
            direct_check = piece_attacks_sq_must(b_pt_eff, b_v, king_sq, wdict_after_b, must_after_b)
            disc_rays = check_disc_fast(b_u, b_v, wdict, must_dict, allowed_cache, king_sq)
            branches = [disc_rays, []] if disc_rays else [[]]

            forb_after_b = dict(forbid_dict)
            forb_after_b[b_u] = ALL_PT
            if b_v in forb_after_b:
                rem = forb_after_b[b_v] - frozenset((b_pt_eff,))
                if rem:
                    forb_after_b[b_v] = rem
                else:
                    del forb_after_b[b_v]

            for active_disc in branches:
                res = policy_h4_rc1(
                    men, wdict, wdict_after_b, must_dict, forbid_dict,
                    forb_after_b, must_after_b, allowed_cache, king_sq,
                    b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, active_disc
                )
                if res[0] is None:
                    failures.append((st, (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v),
                                          PT_CHAR[b_promo] if b_promo else None, is_b_cap, direct_check, active_disc),
                                     res[1]))
                    if len(failures) >= 30:
                        break
                    continue
                w_pt, wu, wv, is_w_cap, rule_tag = res
                if w_pt == P:
                    assert abs(c.square_rank(wv) - c.square_rank(wu)) == 1
                men_after_w = men - (1 if is_b_cap else 0) - (1 if is_w_cap else 0)
                if men_after_w <= 28:
                    cap4 += 1
                    continue
                wdict_after_w = dict(wdict_after_b)
                del wdict_after_w[wu]
                wdict_after_w[wv] = w_pt

                new_must = {msq: mpts for msq, mpts in must_dict.items() if msq != b_u and msq != wv}
                if wv != b_v:
                    if b_v == SQ['h1'] and b_pt_eff == N and (SQ['h1'] not in wdict_after_w):
                        new_must[SQ['h1']] = frozenset((N,))
                    elif b_v == SQ['g2'] and b_pt_eff == N and w_pt == K and wv == SQ['f1']:
                        new_must[SQ['g2']] = frozenset((N,))
                    elif b_v == SQ['g3'] and b_pt_eff == N and w_pt == K and wv == SQ['g1']:
                        new_must[SQ['g3']] = frozenset((N,))

                new_forb = {}
                for fsq, fpts in forbid_dict.items():
                    if fsq == b_v and wv != b_v:
                        rem = fpts - frozenset((b_pt_eff,))
                        if rem:
                            new_forb[fsq] = rem
                    else:
                        new_forb[fsq] = fpts
                new_forb[wu] = ALL_PT
                if b_u != wv and b_u in REL_SQ:
                    new_forb[b_u] = ALL_PT
                if w_pt == K:
                    for ksq in KNIGHT_ATTACKS[king_sq]:
                        if ksq != b_v and ksq not in wdict_after_w:
                            new_forb[ksq] = new_forb.get(ksq, frozenset()) | frozenset((N,))

                pruned = {}
                for fsq, fpts in new_forb.items():
                    if fsq in wdict_after_w:
                        continue
                    if fsq in keep_all:
                        if fpts == ALL_PT:
                            pruned[fsq] = ALL_PT
                        elif NO_N.issubset(fpts):
                            pruned[fsq] = NO_N
                        elif fsq == SQ['g3'] and (N in fpts):
                            pruned[fsq] = frozenset((N,))
                    elif fsq in keep_n and (N in fpts):
                        pruned[fsq] = frozenset((N,))

                nxt = canonicalize(men_after_w, wdict_after_w, new_must, pruned)
                if nxt not in visited:
                    enqueue(
                        nxt, st,
                        f"B:{PT_CHAR[b_pt]}{c.square_name(b_u)}{'x' if is_b_cap else '-'}{c.square_name(b_v)}"
                        f" -> W:{PT_CHAR[w_pt]}{c.square_name(wu)}{'x' if is_w_cap else '-'}{c.square_name(wv)} [{rule_tag}]"
                    )
                    if len(visited) >= max_states:
                        break
            if len(failures) >= 30 or len(visited) >= max_states:
                break
        if len(failures) >= 30 or len(visited) >= max_states:
            break

    status = "ZERO_FAIL!!!" if (len(failures) == 0 and len(visited) < max_states) else (
        f"FAIL({len(failures)})" if failures else f"ABORT({len(visited)})"
    )
    print(f"\n=== [{status}] d3_h4_Be3_Nh3_Nc3_Rc1 | t={time.time()-t0:.1f}s | states={len(visited)} exp={expanded} trans={trans} cap4={cap4} ===", flush=True)
    by_men = collections.Counter(s[0] for s in visited)
    print(f"States by men: {sorted(by_men.items())}")
    seen_pat = set()
    for st, bm, reason in failures:
        pat = (reason, bm[0], bm[2], bm[4], bm[5], bool(bm[6]))
        if pat in seen_pat:
            continue
        seen_pat.add(pat)
        if len(seen_pat) <= 15:
            print(f"\n  [FAIL #{len(seen_pat)}] {reason} | B={bm}", flush=True)
            trace = []
            cur = st
            while cur is not None:
                par, desc = visited[cur]
                trace.append(desc)
                cur = par
            for step in reversed(trace):
                print(f"    {step}", flush=True)
            men, w_tup, m_tup, f_tup = st
            w_str = ' '.join(f"{c.square_name(sq)}{PT_CHAR[pt]}" for sq, pt in w_tup)
            f_str = {c.square_name(sq): ('ALL' if pts == ALL_PT else ''.join(PT_CHAR[p] for p in sorted(pts))) for sq, pts in f_tup}
            print(f"    state: men={men} W=[{w_str}]")
            print(f"           forb={f_str}")


if __name__ == "__main__":
    run_test(max_states=60000)
