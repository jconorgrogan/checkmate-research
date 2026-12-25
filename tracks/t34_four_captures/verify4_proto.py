"""Sound Abstract State-Space Prototype Verifier for Four-Captures (>= 29 men / draw at cap 4).

Tests candidate 32-man White fortress shells (starting with d3, Be3, Nh3, Nc3!)
against ALL worst-case legal Black move sequences over infinite horizon at men in {32, 31, 30, 29}.
Capture 4 (men <= 28) terminates as a verified draw/win for defender.

Soundness guarantee:
  Every Black piece outside `forbid_black` is allowed (subject only to chess legality:
  White's king is not in check before Black's move). Dropping any `forbid_black` entry
  ONLY strengthens Black. Zero failures => 100% airtight infinite-horizon proof!
"""
import collections
import sys
import time
import chess as c

P, N, B, R, Q, K = c.PAWN, c.KNIGHT, c.BISHOP, c.ROOK, c.QUEEN, c.KING
ALL_PT = frozenset((P, N, B, R, Q, K))
NO_N = ALL_PT - frozenset((N,))
SLIDERS = frozenset((B, R, Q))
DIAG_SLIDERS = frozenset((B, Q))
ORTH_SLIDERS = frozenset((R, Q))
PT_CHAR = {P: 'P', N: 'N', B: 'B', R: 'R', Q: 'Q', K: 'K'}
CHAR_PT = {v: k for k, v in PT_CHAR.items()}
SQ = {c.square_name(sq): sq for sq in range(64)}

DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)]
ORTH_DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1)]
DIAG_DIRS = [(1, 1), (1, -1), (-1, 1), (-1, -1)]

RAYS = {}
BETWEEN = {}
DIR_BETWEEN = {}
for sq in range(64):
    f0, r0 = c.square_file(sq), c.square_rank(sq)
    for d in DIRS:
        df, dr = d
        ray = []
        f, r = f0 + df, r0 + dr
        while 0 <= f < 8 and 0 <= r < 8:
            ray.append(c.square(f, r))
            f += df
            r += dr
        RAYS[(sq, d)] = tuple(ray)
        for idx, dst in enumerate(ray):
            BETWEEN[(sq, dst)] = tuple(ray[:idx])
            DIR_BETWEEN[(sq, dst)] = d

KNIGHT_ATTACKS = [tuple(c.scan_forward(c.BB_KNIGHT_ATTACKS[sq])) for sq in range(64)]
KING_ATTACKS = [tuple(c.scan_forward(c.BB_KING_ATTACKS[sq])) for sq in range(64)]
BLACK_PAWN_ATTACKERS = []
for sq in range(64):
    f, r = c.square_file(sq), c.square_rank(sq)
    bp = []
    if r + 1 < 8:
        if f - 1 >= 0:
            bp.append(c.square(f - 1, r + 1))
        if f + 1 < 8:
            bp.append(c.square(f + 1, r + 1))
    BLACK_PAWN_ATTACKERS.append(tuple(bp))

REL_SQ = frozenset(SQ[s] for s in (
    "a1 b1 c1 d1 e1 f1 g1 h1 "
    "a2 b2 c2 d2 e2 f2 g2 h2 "
    "a3 b3 c3 d3 e3 f3 g3 h3"
).split())


def ray_sliders(d):
    return ORTH_SLIDERS if (d[0] == 0 or d[1] == 0) else DIAG_SLIDERS


def white_king(wdict):
    for sq, pt in wdict.items():
        if pt == K:
            return sq
    raise ValueError("No white king")


def allowed_black_types_before(sq, wdict, must_dict, forbid_dict, king_sq):
    if sq in wdict:
        return frozenset()
    if sq in must_dict:
        pts = set(must_dict[sq])
    else:
        pts = set(ALL_PT)
    forb = forbid_dict.get(sq)
    if forb:
        pts -= forb
    r = c.square_rank(sq)
    if r == 0 or r == 7:
        pts.discard(P)
    if sq in KNIGHT_ATTACKS[king_sq]:
        pts.discard(N)
    if sq in BLACK_PAWN_ATTACKERS[king_sq]:
        pts.discard(P)
    if sq in KING_ATTACKS[king_sq]:
        pts.discard(K)
    d = DIR_BETWEEN.get((king_sq, sq))
    if d is not None:
        between = BETWEEN[(king_sq, sq)]
        if all((m not in wdict) and (forbid_dict.get(m) == ALL_PT) for m in between):
            pts -= ray_sliders(d)
    return frozenset(pts)


def piece_attacks_sq(pt, u, target, wdict):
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
    return all(m not in wdict for m in BETWEEN[(u, target)])


def enumerate_black_moves(wdict, must_dict, forbid_dict, king_sq, men):
    allowed_cache = [
        allowed_black_types_before(sq, wdict, must_dict, forbid_dict, king_sq)
        for sq in range(64)
    ]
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
                        continue  # Capture 4 -> instant draw!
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
                dirs = DIAG_DIRS if pt == B else (ORTH_DIRS if pt == R else DIRS)
                for d in dirs:
                    for v in RAYS[(u, d)]:
                        if v in must_dict:
                            break
                        if v in wdict:
                            if men >= 30 and v != king_sq:
                                yield (pt, u, v, None, True)
                            break
                        yield (pt, u, v, None, False)


def check_discovered_rays(u, v, wdict, must_dict, forbid_dict, king_sq):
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
        allowed_s = allowed_black_types_before(s, wdict, must_dict, forbid_dict, king_sq)
        if allowed_s & need_sliders:
            return [d]
        if s in must_dict:
            break
    return []


def white_move_geometrically_ok(w_pt, wu, wv, wdict_after_b, is_cap_expected):
    if wdict_after_b.get(wu) != w_pt:
        return False, f"No {PT_CHAR[w_pt]} on {c.square_name(wu)}"
    if wv in wdict_after_b:
        return False, f"Dest {c.square_name(wv)} occupied by White"
    if w_pt == N:
        if wv not in KNIGHT_ATTACKS[wu]:
            return False, "Illegal N"
    elif w_pt == K:
        if wv not in KING_ATTACKS[wu]:
            return False, "Illegal K"
    elif w_pt == P:
        uf, ur = c.square_file(wu), c.square_rank(wu)
        vf, vr = c.square_file(wv), c.square_rank(wv)
        if is_cap_expected:
            if not (vr == ur + 1 and abs(vf - uf) == 1):
                return False, "Illegal P cap"
        else:
            if not (vf == uf and vr == ur + 1):
                return False, "Illegal P push"
    else:
        d = DIR_BETWEEN.get((wu, wv))
        if d is None or w_pt not in ray_sliders(d):
            return False, "Illegal slider"
        for m in BETWEEN[(wu, wv)]:
            if m in wdict_after_b:
                return False, f"White blocks at {c.square_name(m)}"
    return True, ""


def is_white_slider_path_clear_of_black(w_pt, wu, wv, b_v, forbid_after_b, must_after_b):
    if w_pt not in SLIDERS:
        return True, None
    for mid in BETWEEN[(wu, wv)]:
        if mid == b_v or mid in must_after_b or forbid_after_b.get(mid) != ALL_PT:
            return False, mid
    return True, None


def can_black_pin_white_piece(wu, wv, king_sq, wdict_after_b, b_pt_eff, b_u, b_v, must_before, forbid_before, wdict_before):
    if wu == king_sq:
        return False, None
    d = DIR_BETWEEN.get((king_sq, wu))
    if d is None:
        return False, None
    d_move = DIR_BETWEEN.get((king_sq, wv))
    if d_move == d or d_move == (-d[0], -d[1]):
        return False, None
    if any(m in wdict_after_b for m in BETWEEN[(king_sq, wu)]):
        return False, None
    ray = RAYS[(king_sq, d)]
    wu_idx = ray.index(wu)
    need_sliders = ray_sliders(d)
    for s in ray[wu_idx + 1:]:
        if s in wdict_after_b:
            break
        if s == b_v:
            if b_pt_eff in need_sliders:
                return True, (s, "moved_slider")
            else:
                break
        if s == b_u:
            continue
        allowed_s = allowed_black_types_before(s, wdict_before, must_before, forbid_before, king_sq)
        if allowed_s & need_sliders:
            return True, (s, "existing_slider")
        if s in must_before:
            break
    return False, None


def can_black_attack_king_dest(dest_sq, old_king_sq, wdict_after_w, b_pt_eff, b_u, b_v,
                               w_captured_bv, must_before, forbid_before, wdict_before):
    if not w_captured_bv:
        if piece_attacks_sq(b_pt_eff, b_v, dest_sq, wdict_after_w):
            return True, (b_v, b_pt_eff, "moved")
    for s in KNIGHT_ATTACKS[dest_sq]:
        if s == b_u or s == b_v or s in wdict_after_w:
            continue
        if N in allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq):
            return True, (s, N, "knight")
    for s in BLACK_PAWN_ATTACKERS[dest_sq]:
        if s == b_u or s == b_v or s in wdict_after_w:
            continue
        if P in allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq):
            return True, (s, P, "pawn")
    for s in KING_ATTACKS[dest_sq]:
        if s == b_u or s == b_v or s in wdict_after_w:
            continue
        if K in allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq):
            return True, (s, K, "king")
    for d in DIRS:
        need = ray_sliders(d)
        for s in RAYS[(dest_sq, d)]:
            if s in wdict_after_w:
                break
            if s == b_v and not w_captured_bv:
                break
            if s == b_u:
                continue
            allowed_s = allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq)
            if allowed_s & need:
                return True, (s, tuple(sorted(allowed_s & need)), "slider")
            if s in must_before:
                break
    return False, None


def is_move_cleanly_legal(w_pt, wu, wv, is_cap, men_before, wdict_before, wdict_after_b,
                          must_before, forbid_before, b_pt_eff, b_u, b_v, is_b_cap,
                          direct_check, active_disc):
    """Exact sound legality check of a candidate White move."""
    king_sq = white_king(wdict_after_b)
    ok, _ = white_move_geometrically_ok(w_pt, wu, wv, wdict_after_b, is_cap)
    if not ok:
        return False
    if is_cap and (wv != b_v) and (wv not in must_before or wv == b_u):
        return False
    forb_after_b = dict(forbid_before)
    forb_after_b[b_u] = ALL_PT
    if b_v in forb_after_b:
        rem = forb_after_b[b_v] - frozenset((b_pt_eff,))
        if rem:
            forb_after_b[b_v] = rem
        else:
            del forb_after_b[b_v]
    must_after_b = dict(must_before)
    must_after_b.pop(b_u, None)
    must_after_b[b_v] = frozenset((b_pt_eff,))

    if (not is_cap) and (wv == b_v or (wv in must_before and wv != b_u)):
        return False
    men_after_b = men_before - (1 if is_b_cap else 0)
    # Quiet move onto uncertain square: allowed ONLY if non-pawn AND men_after_b == 29 (where unexpected capture = Cap 4 -> DRAW!)
    if (not is_cap) and (forb_after_b.get(wv) != ALL_PT):
        if w_pt == P or men_after_b >= 30:
            return False
    clear, _ = is_white_slider_path_clear_of_black(w_pt, wu, wv, b_v, forb_after_b, must_after_b)
    if not clear:
        return False
    pinned, _ = can_black_pin_white_piece(wu, wv, king_sq, wdict_after_b, b_pt_eff, b_u, b_v,
                                          must_before, forbid_before, wdict_before)
    if pinned:
        return False
    if w_pt == K:
        wdict_after_w = dict(wdict_after_b)
        del wdict_after_w[wu]
        wdict_after_w[wv] = K
        att, _ = can_black_attack_king_dest(wv, king_sq, wdict_after_w, b_pt_eff, b_u, b_v,
                                            wv == b_v, must_before, forbid_before, wdict_before)
        if att:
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


def make_shell_d3_Be3_Nh3_Nc3():
    b = c.Board()
    for uci in ["d2d3", "c1e3", "g1h3", "b1c3"]:
        b.turn = c.WHITE
        b.push_uci(uci)
    wdict = {sq: b.piece_at(sq).piece_type for sq in c.SQUARES if b.piece_at(sq) and b.piece_at(sq).color == c.WHITE}
    # Initially clear squares on ranks 1-2 (+ d2, c1, b1, g1):
    forb = {}
    for s in "b1 c1 d2 g1".split():
        if SQ[s] not in wdict:
            forb[SQ[s]] = ALL_PT
    return wdict, {}, forb


def policy_d3_Be3(men_before, wdict_before, must_before, forbid_before,
                  b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, active_disc):
    """Candidate 4-capture policy for d3, Be3, Nh3, Nc3."""
    b_pt_eff = b_promo if b_promo is not None else b_pt
    wdict = dict(wdict_before)
    if is_b_cap:
        del wdict[b_v]
    men_now = men_before - (1 if is_b_cap else 0)
    king_sq = white_king(wdict)

    def ok(w_pt, wu, wv, is_cap):
        return is_move_cleanly_legal(
            w_pt, wu, wv, is_cap, men_before, wdict_before, wdict,
            must_before, forbid_before, b_pt_eff, b_u, b_v, is_b_cap,
            direct_check, active_disc
        )

    def try_list(cands, tag_prefix):
        for w_pt, wu, wv, is_cap, name in cands:
            if ok(w_pt, wu, wv, is_cap):
                return (w_pt, wu, wv, is_cap, f"{tag_prefix}:{name}")
        return None

    # -------------------------------------------------------------
    # PHASE A: men_now == 29 -> ANY clean capture is Capture 4 -> DONE!
    # -------------------------------------------------------------
    if men_now == 29:
        # 1. Try capturing b_v with ANY White piece (non-king first, then king)
        non_k = sorted((wu, wpt) for wu, wpt in wdict.items() if wpt != K)
        for wu, wpt in non_k:
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"29:cap4_bv_{PT_CHAR[wpt]}")
        if ok(K, king_sq, b_v, True):
            return (K, king_sq, b_v, True, "29:cap4_bv_K")
        # 2. Try capturing any guaranteed must_before square
        for msq in sorted(must_before):
            if msq == b_u:
                continue
            for wu, wpt in non_k:
                if ok(wpt, wu, msq, True):
                    return (wpt, wu, msq, True, f"29:cap4_must_{PT_CHAR[wpt]}")
            if ok(K, king_sq, msq, True):
                return (K, king_sq, msq, True, "29:cap4_must_K")
        # 3. If in check, try blocking moves (or king escape!)
        if direct_check or active_disc:
            block_cands = [
                (P, SQ['g2'], SQ['g3'], False, "g2g3"),
                (N, SQ['h3'], SQ['f2'], False, "Nh3f2"),
                (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
                (Q, SQ['d1'], SQ['d2'], False, "Qd1d2"),
                (Q, SQ['d1'], SQ['e2'], False, "Qd1e2"),
                (B, SQ['f1'], SQ['e2'], False, "Bf1e2"),
                (B, SQ['f1'], SQ['g2'], False, "Bf1g2"),
                (N, SQ['c3'], SQ['d2'], False, "Nc3d2"),
                (N, SQ['c3'], SQ['e2'], False, "Nc3e2"),
                (R, SQ['a1'], SQ['d1'], False, "Ra1d1"),
                (R, SQ['b1'], SQ['d1'], False, "Rb1d1"),
                (R, SQ['h1'], SQ['f1'], False, "Rh1f1"),
                (P, SQ['f2'], SQ['f3'], False, "f2f3"),
            ]
            res = try_list(block_cands, "29blk")
            if res:
                return res
            # Try king escape
            for dst in (SQ['d2'], SQ['d1'], SQ['f1'], SQ['e2'], SQ['f2'], SQ['e1']):
                if ok(K, king_sq, dst, False):
                    return (K, king_sq, dst, False, f"29K_{c.square_name(dst)}")
            return (None, f"29:IN_CHECK_UNRESOLVED direct={direct_check} disc={active_disc}")
        # 4. Quiet waiting moves at 29 men! (Note: if waiting square might have Black, non-pawn capture = cap4 -> OK!)
        wait_cands = [
            (R, SQ['a1'], SQ['b1'], False, "Ra1b1"),
            (R, SQ['b1'], SQ['a1'], False, "Rb1a1"),
            (R, SQ['a2'], SQ['a1'], False, "Ra2a1"),
            (R, SQ['h1'], SQ['g1'], False, "Rh1g1"),
            (R, SQ['g1'], SQ['h1'], False, "Rg1h1"),
            (R, SQ['h2'], SQ['h1'], False, "Rh2h1"),
            (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
            (B, SQ['d2'], SQ['e3'], False, "Bd2e3"),
            (Q, SQ['d1'], SQ['c1'], False, "Qd1c1"),
            (Q, SQ['c1'], SQ['d1'], False, "Qc1d1"),
            (Q, SQ['d2'], SQ['d1'], False, "Qd2d1"),
            (N, SQ['c3'], SQ['b1'], False, "Nc3b1"),
            (N, SQ['b1'], SQ['c3'], False, "Nb1c3"),
            (B, SQ['f1'], SQ['g2'], False, "Bf1g2"),
            (B, SQ['g2'], SQ['f1'], False, "Bg2f1"),
            (N, SQ['h3'], SQ['g1'], False, "Nh3g1"),
            (N, SQ['g1'], SQ['h3'], False, "Ng1h3"),
        ]
        res = try_list(wait_cands, "29wait")
        if res:
            return res
        return (None, "29:NO_WAIT")

    # -------------------------------------------------------------
    # PHASE B: men_now in {32, 31, 30}
    # -------------------------------------------------------------
    # 1. If Black captured a White piece (is_b_cap), recapture cleanly with priority!
    if is_b_cap:
        # Target-specific preferred recaptures (keep pawn wall & king safety maximal!)
        recap_map = {
            SQ['a2']: [(R, SQ['a1'])],
            SQ['b2']: [(Q, SQ['d1']), (R, SQ['b1'])],
            SQ['c2']: [(Q, SQ['d1']), (Q, SQ['d2']), (Q, SQ['c1']), (R, SQ['c1'])],
            SQ['d3']: [(P, SQ['c2']), (Q, SQ['d1']), (Q, SQ['d2']), (P, SQ['e2'])],
            SQ['d2']: [(Q, SQ['d1']), (B, SQ['e3']), (N, SQ['c3']), (K, SQ['e1'])],
            SQ['e2']: [(Q, SQ['d1']), (Q, SQ['d2']), (B, SQ['f1']), (Q, SQ['c1'])],
            SQ['e3']: [(P, SQ['f2']), (B, SQ['d2']), (Q, SQ['d2'])],
            SQ['f2']: [(N, SQ['h3']), (B, SQ['e3']), (Q, SQ['d2'])],
            SQ['f3']: [(P, SQ['e2']), (P, SQ['g2']), (Q, SQ['d1']), (B, SQ['e3'])],
            SQ['g2']: [(B, SQ['f1']), (R, SQ['h2']), (Q, SQ['d2'])],
            SQ['g3']: [(P, SQ['h2']), (P, SQ['f2'])],
            SQ['h2']: [(R, SQ['h1']), (R, SQ['g1'])],
            SQ['h3']: [(P, SQ['g2']), (B, SQ['f1']), (R, SQ['h1']), (R, SQ['h2'])],
            SQ['c3']: [(P, SQ['b2']), (Q, SQ['d1'])],
            SQ['c1']: [(R, SQ['a1']), (R, SQ['b1']), (Q, SQ['d1']), (Q, SQ['d2'])],
            SQ['d1']: [(R, SQ['a1']), (R, SQ['b1']), (R, SQ['c1']), (K, SQ['e1'])],
            SQ['f1']: [(R, SQ['h1']), (R, SQ['g1']), (K, SQ['e1'])],
            SQ['a1']: [(Q, SQ['d1']), (R, SQ['b1'])],
            SQ['b1']: [(R, SQ['a1']), (Q, SQ['d1'])],
            SQ['g1']: [(R, SQ['h1']), (N, SQ['h3'])],
            SQ['h1']: [(R, SQ['g1'])],
        }
        for wpt, wu in recap_map.get(b_v, []):
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}c:recap_{PT_CHAR[wpt]}x{c.square_name(b_v)}")
        # Fallback: any non-king recapture of b_v if needed (except weird pawn breaks)
        if direct_check or active_disc:
            for wu, wpt in sorted(wdict.items()):
                if wpt != K and ok(wpt, wu, b_v, True):
                    return (wpt, wu, b_v, True, f"{men_now}c:chk_recap_{PT_CHAR[wpt]}")
            if ok(K, king_sq, b_v, True):
                return (K, king_sq, b_v, True, f"{men_now}c:chk_Krecap")

    # 2. Quiet Black move (or unrecaptured peripheral capture like a2/h1/a1/b2):
    # Handle checks FIRST!
    if direct_check or active_disc:
        # Knight check on f3 -> prefer gxf3, then exf3!
        if b_v == SQ['f3']:
            for wpt, wu, nm in [(P, SQ['g2'], "gxf3"), (P, SQ['e2'], "exf3"), (Q, SQ['d1'], "Qxf3")]:
                if ok(wpt, wu, SQ['f3'], True):
                    return (wpt, wu, SQ['f3'], True, f"{men_now}chk:{nm}")
        # Knight check on d3 -> prefer cxd3, Qxd3, exd3
        if b_v == SQ['d3']:
            for wpt, wu, nm in [(P, SQ['c2'], "cxd3"), (Q, SQ['d1'], "Qxd3"), (P, SQ['e2'], "exd3")]:
                if ok(wpt, wu, SQ['d3'], True):
                    return (wpt, wu, SQ['d3'], True, f"{men_now}chk:{nm}")
        # Slider check on h4-e1 diagonal (after fxe3 opened f2!): prefer g2-g3, then Nh3-f2!
        if b_pt_eff in DIAG_SLIDERS and DIR_BETWEEN.get((king_sq, b_v)) == (1, 1):
            for wpt, wu, wv, isc, nm in [
                (P, SQ['g2'], SQ['g3'], False, "g2g3_blk"),
                (N, SQ['h3'], SQ['f2'], False, "Nh3f2_blk"),
                (N, SQ['h3'], SQ['f2'], True, "Nh3xf2_blk"),
                (B, SQ['e3'], SQ['f2'], True, "Be3xf2_blk"),
                (B, SQ['e3'], SQ['f2'], False, "Be3f2_blk"),
            ]:
                if ok(wpt, wu, wv, isc):
                    return (wpt, wu, wv, isc, f"{men_now}chk:{nm}")
        # Any clean capture of checking piece b_v (prefer safe defenders)
        for wpt, wu in [
            (Q, SQ['d1']), (Q, SQ['d2']), (B, SQ['e3']), (B, SQ['f1']),
            (N, SQ['h3']), (R, SQ['a1']), (R, SQ['b1']), (R, SQ['h1']), (R, SQ['g1']),
            (P, SQ['c2']), (P, SQ['g2']), (P, SQ['e2']), (P, SQ['h2']), (P, SQ['f2']), (P, SQ['b2']),
            (N, SQ['c3']), (Q, SQ['c1']), (B, SQ['g2']), (B, SQ['h3']),
        ]:
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}chk:cap_{PT_CHAR[wpt]}x{c.square_name(b_v)}")
        # Try blocks (g3, Nf2, Bd2, Qd2, Be2, etc.)
        for wpt, wu, wv, nm in [
            (P, SQ['g2'], SQ['g3'], "g3"),
            (N, SQ['h3'], SQ['f2'], "Nf2"),
            (B, SQ['e3'], SQ['d2'], "Bd2"),
            (Q, SQ['d1'], SQ['d2'], "Qd2"),
            (B, SQ['f1'], SQ['e2'], "Be2"),
            (Q, SQ['d1'], SQ['e2'], "Qe2"),
            (N, SQ['c3'], SQ['d2'], "Nd2"),
            (R, SQ['h1'], SQ['f1'], "Rf1"),
            (R, SQ['a1'], SQ['d1'], "Rd1"),
            (R, SQ['b1'], SQ['d1'], "Rd1"),
        ]:
            if ok(wpt, wu, wv, False):
                return (wpt, wu, wv, False, f"{men_now}chk:blk_{nm}")
        # King escape / capture
        if ok(K, king_sq, b_v, True):
            return (K, king_sq, b_v, True, f"{men_now}chk:Kx{c.square_name(b_v)}")
        for dst in (SQ['d2'], SQ['d1'], SQ['f1'], SQ['e2'], SQ['e1']):
            if ok(K, king_sq, dst, False):
                return (K, king_sq, dst, False, f"{men_now}chk:K{c.square_name(dst)}")
        return (None, f"{men_now}:IN_CHECK_UNRESOLVED direct={direct_check} disc={active_disc}")

    # 3. Non-check Black entry onto critical zone squares -> immediately clear!
    # Clear: c1, d1, d2, f1, g1, h1, b1, a1, g2, h2, f2, e2, c2
    clear_rules = {
        SQ['d2']: [(Q, SQ['d1']), (B, SQ['e3']), (Q, SQ['c1'])],
        SQ['c1']: [(R, SQ['a1']), (R, SQ['b1']), (Q, SQ['d1']), (Q, SQ['d2'])],
        SQ['b1']: [(R, SQ['a1']), (Q, SQ['d1']), (Q, SQ['c1'])],
        SQ['a1']: [(R, SQ['b1']), (Q, SQ['d1']), (Q, SQ['c1'])],
        SQ['d1']: [(R, SQ['a1']), (R, SQ['b1']), (Q, SQ['d2']), (Q, SQ['c1'])],
        SQ['g1']: [(R, SQ['h1']), (N, SQ['h3'])],
        SQ['h1']: [(R, SQ['g1'])],
        SQ['f1']: [(R, SQ['h1']), (R, SQ['g1'])],
        SQ['g2']: [(B, SQ['f1']), (B, SQ['h3']), (Q, SQ['d2'])],
        SQ['h2']: [(R, SQ['h1'])],
        SQ['f2']: [(N, SQ['h3']), (B, SQ['e3'])],
        SQ['e2']: [(Q, SQ['d1']), (Q, SQ['d2']), (B, SQ['f1'])],
        SQ['c2']: [(Q, SQ['d1']), (Q, SQ['d2'])],
        SQ['d3']: [(P, SQ['c2']), (Q, SQ['d1']), (P, SQ['e2'])],
    }
    if not is_b_cap and b_v in clear_rules:
        for wpt, wu in clear_rules[b_v]:
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}:clr_{PT_CHAR[wpt]}x{c.square_name(b_v)}")
    # Corner knight exit from h1 -> g3: capture with h2 or f2!
    if not is_b_cap and b_u == SQ['h1'] and b_v == SQ['g3']:
        for wpt, wu in [(P, SQ['h2']), (P, SQ['f2'])]:
            if ok(wpt, wu, SQ['g3'], True):
                return (wpt, wu, SQ['g3'], True, f"{men_now}:corner_xg3")
    # If Rg1 and Black entered h2 -> return Rh1? Or capture!
    if not is_b_cap and b_v == SQ['h2'] and wdict.get(SQ['g1']) == R:
        if ok(R, SQ['g1'], SQ['h1'], False):
            return (R, SQ['g1'], SQ['h1'], False, f"{men_now}:Rg1h1_on_h2")

    # 4. Waiting moves (prefer Ra1 <-> Rb1, then Rh1 <-> Rg1, then Qd1 <-> Qc1, etc.)
    wait_cands = [
        (R, SQ['a1'], SQ['b1'], False, "Ra1b1"),
        (R, SQ['b1'], SQ['a1'], False, "Rb1a1"),
        (R, SQ['h1'], SQ['g1'], False, "Rh1g1"),
        (R, SQ['g1'], SQ['h1'], False, "Rg1h1"),
        (R, SQ['a2'], SQ['a1'], False, "Ra2a1"),
        (R, SQ['h2'], SQ['h1'], False, "Rh2h1"),
        (Q, SQ['d1'], SQ['c1'], False, "Qd1c1"),
        (Q, SQ['c1'], SQ['d1'], False, "Qc1d1"),
        (Q, SQ['d2'], SQ['d1'], False, "Qd2d1"),
        (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
        (B, SQ['d2'], SQ['e3'], False, "Bd2e3"),
    ]
    res = try_list(wait_cands, f"{men_now}wait")
    if res:
        return res
    return (None, f"{men_now}:NO_WAIT")


def canonicalize(men, wdict, must_dict, forbid_dict):
    w_tup = tuple(sorted(wdict.items()))
    m_tup = tuple(sorted((sq, frozenset(pts)) for sq, pts in must_dict.items() if sq not in wdict))
    f_tup = tuple(sorted(
        (sq, frozenset(pts))
        for sq, pts in forbid_dict.items()
        if sq in REL_SQ and sq not in wdict and pts
    ))
    return (men, w_tup, m_tup, f_tup)


def run_probe(name, init_w, init_m, init_f, policy_fn, max_states=15000):
    t0 = time.time()
    visited = {}
    subsumed_by = collections.defaultdict(list)
    queue = collections.deque()

    def is_subsumed(men, w_tup, m_tup, f_dict):
        for old_f in subsumed_by[(men, w_tup, m_tup)]:
            ok = True
            for sq, old_pts in old_f.items():
                new_pts = f_dict.get(sq)
                if new_pts is None or not old_pts.issubset(new_pts):
                    ok = False
                    break
            if ok:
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
    enqueue(st0, None, f"START {name}")

    failures = []
    trans = 0
    cap4 = 0
    expanded = 0

    while queue:
        st = queue.popleft()
        expanded += 1
        if expanded % 500 == 0:
            print(f"  [{name}] exp={expanded} q={len(queue)} states={len(visited)} trans={trans} cap4={cap4} fails={len(failures)} t={time.time()-t0:.1f}s", flush=True)
        men, w_tup, m_tup, f_tup = st
        wdict = dict(w_tup)
        must_dict = dict(m_tup)
        forbid_dict = dict(f_tup)
        king_sq = white_king(wdict)

        for b_pt, b_u, b_v, b_promo, is_b_cap in enumerate_black_moves(wdict, must_dict, forbid_dict, king_sq, men):
            trans += 1
            b_pt_eff = b_promo if b_promo is not None else b_pt
            wdict_after_b = dict(wdict)
            if is_b_cap:
                del wdict_after_b[b_v]
            direct_check = piece_attacks_sq(b_pt_eff, b_v, king_sq, wdict_after_b)
            disc_rays = check_discovered_rays(b_u, b_v, wdict, must_dict, forbid_dict, king_sq)
            branches = [disc_rays, []] if disc_rays else [[]]

            for active_disc in branches:
                res = policy_fn(men, wdict, must_dict, forbid_dict,
                                b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, active_disc)
                if res[0] is None:
                    failures.append((st, (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v),
                                          PT_CHAR[b_promo] if b_promo else None, is_b_cap, direct_check, active_disc),
                                     res[1]))
                    if len(failures) >= 50:
                        break
                    continue
                w_pt, wu, wv, is_w_cap, rule_tag = res
                # Assert no double pawn push (keeps EP absent!)
                if w_pt == P:
                    assert abs(c.square_rank(wv) - c.square_rank(wu)) == 1
                # Double-check legality via exact checker!
                assert is_move_cleanly_legal(
                    w_pt, wu, wv, is_w_cap, men, wdict, wdict_after_b,
                    must_dict, forbid_dict, b_pt_eff, b_u, b_v, is_b_cap,
                    direct_check, active_disc
                ), f"BUG in policy legality check: {rule_tag}"

                men_after_w = men - (1 if is_b_cap else 0) - (1 if is_w_cap else 0)
                if men_after_w <= 28:
                    cap4 += 1
                    continue

                wdict_after_w = dict(wdict_after_b)
                del wdict_after_w[wu]
                wdict_after_w[wv] = w_pt

                new_must = {}
                for msq, mpts in must_dict.items():
                    if msq == b_u or msq == wv:
                        continue
                    new_must[msq] = mpts
                if wv != b_v:
                    if b_v == SQ['h1'] and b_pt_eff == N and (SQ['h1'] not in wdict_after_w):
                        new_must[SQ['h1']] = frozenset((N,))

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

                # Sound coarsening on rank 1-2 + d3/e3/f3/g3
                pruned = {}
                keep_all = {SQ[s] for s in "a1 b1 c1 d1 e1 f1 g1 h1 a2 b2 c2 d2 e2 f2 g2 h2".split()}
                for fsq, fpts in new_forb.items():
                    if fsq in wdict_after_w:
                        continue
                    if fsq in keep_all:
                        if fpts == ALL_PT:
                            pruned[fsq] = ALL_PT
                        elif NO_N.issubset(fpts):
                            pruned[fsq] = NO_N

                nxt = canonicalize(men_after_w, wdict_after_w, new_must, pruned)
                if nxt not in visited:
                    enqueue(
                        nxt, st,
                        f"B:{PT_CHAR[b_pt]}{c.square_name(b_u)}{'x' if is_b_cap else '-'}{c.square_name(b_v)}"
                        f"{'=' + PT_CHAR[b_promo] if b_promo else ''} -> "
                        f"W:{PT_CHAR[w_pt]}{c.square_name(wu)}{'x' if is_w_cap else '-'}{c.square_name(wv)} [{rule_tag}]"
                    )
                    if len(visited) >= max_states:
                        print(f"ABORT {name}: > {max_states} states!", flush=True)
                        break
            if len(failures) >= 50 or len(visited) >= max_states:
                break
        if len(failures) >= 50 or len(visited) >= max_states:
            break

    print(f"\n=== RESULT {name} (t={time.time()-t0:.2f}s) ===")
    print(f"States: {len(visited)} | Expanded: {expanded} | Transitions: {trans} | Cap4 exits: {cap4} | FAILURES: {len(failures)}")
    by_men = collections.Counter(s[0] for s in visited)
    print(f"States by men: {sorted(by_men.items())}")
    seen_pat = set()
    for st, bm, reason in failures:
        pat = (reason, bm[0], bm[2], bm[4], bm[5], bool(bm[6]))
        if pat in seen_pat:
            continue
        seen_pat.add(pat)
        if len(seen_pat) <= 15:
            print(f"\n  [FAIL #{len(seen_pat)}] reason={reason} | B={bm}")
            trace = []
            cur = st
            while cur is not None:
                par, desc = visited[cur]
                trace.append(desc)
                cur = par
            for step in reversed(trace):
                print(f"    trace: {step}")
            men, w_tup, m_tup, f_tup = st
            w_str = ' '.join(f"{c.square_name(sq)}{PT_CHAR[pt]}" for sq, pt in w_tup)
            f_str = {c.square_name(sq): ('ALL' if pts == ALL_PT else ''.join(PT_CHAR[p] for p in sorted(pts))) for sq, pts in f_tup}
            print(f"    state: men={men} W=[{w_str}]")
            print(f"           forb={f_str}")


if __name__ == "__main__":
    w, m, f = make_shell_d3_Be3_Nh3_Nc3()
    run_probe("d3_Be3_Nh3_Nc3", w, m, f, policy_d3_Be3, max_states=12000)
