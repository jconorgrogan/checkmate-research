"""Sound Abstract 4-Capture Verifier for the Rc1 Fortress: d3, Be3, Nh3, Nc3, Rc1 (5 moves!)."""
import collections
import time
import chess as c
from verify4_proto import (
    P, N, B, R, Q, K, ALL_PT, NO_N, SLIDERS, DIAG_SLIDERS, ORTH_SLIDERS,
    PT_CHAR, SQ, DIR_BETWEEN, BETWEEN, RAYS, KNIGHT_ATTACKS,
    white_king, enumerate_black_moves, piece_attacks_sq, check_discovered_rays,
    is_move_cleanly_legal
)

REL_SQ = frozenset(SQ[s] for s in (
    "a1 b1 c1 d1 e1 f1 g1 h1 "
    "a2 b2 c2 d2 e2 f2 g2 h2 "
    "a3 b3 c3 d3 e3 f3 g3 h3"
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


def make_shell(ucis, extra_forb_n=("g3",)):
    b = c.Board()
    for uci in ucis:
        b.turn = c.WHITE
        m = c.Move.from_uci(uci)
        assert b.is_legal(m), f"Illegal {uci}"
        b.push(m)
    wdict = {sq: b.piece_at(sq).piece_type for sq in c.SQUARES if b.piece_at(sq) and b.piece_at(sq).color == c.WHITE}
    forb = {}
    for sq in range(16):
        if sq not in wdict:
            forb[sq] = ALL_PT
    for s in extra_forb_n:
        if SQ[s] not in wdict:
            forb[SQ[s]] = frozenset((N,))
    return wdict, {}, forb


def policy_rc1(men_before, wdict_before, must_before, forbid_before,
               b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, active_disc):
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
            # Prefer structural blocks first (Be3-d2, g2-g3, Nh3-f2, etc.)
            blk_pref = [
                (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
                (P, SQ['g2'], SQ['g3'], False, "g2g3"),
                (N, SQ['h3'], SQ['f2'], False, "Nh3f2"),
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
            for dst in (SQ['e1'], SQ['f1'], SQ['d1'], SQ['d2'], SQ['e2'], SQ['f2'], SQ['g1']):
                if ok(K, king_sq, dst, False):
                    return (K, king_sq, dst, False, f"29K_{c.square_name(dst)}")
            return (None, f"29:IN_CHECK_UNRESOLVED direct={direct_check} disc={active_disc}")

        # If Kf1 and e1 is safe -> return to e1? Wait: or just wait!
        # Wait: if Nc3 is missing and d2 is empty and Be3 is on e3 -> seal with Be3-d2!
        if (SQ['c3'] not in wdict) and (SQ['d2'] not in wdict) and wdict.get(SQ['e3']) == B:
            if ok(B, SQ['e3'], SQ['d2'], False):
                return (B, SQ['e3'], SQ['d2'], False, "29seal:Be3d2")

        wait_cands = [
            (R, SQ['h1'], SQ['g1'], False, "Rh1g1"),
            (R, SQ['g1'], SQ['h1'], False, "Rg1h1"),
            (R, SQ['h2'], SQ['h1'], False, "Rh2h1"),
            (R, SQ['a1'], SQ['b1'], False, "Ra1b1"),
            (R, SQ['b1'], SQ['a1'], False, "Rb1a1"),
            (Q, SQ['d1'], SQ['d2'], False, "Qd1d2"),
            (Q, SQ['d2'], SQ['d1'], False, "Qd2d1"),
            (B, SQ['e3'], SQ['d2'], False, "Be3d2"),
            (B, SQ['d2'], SQ['e3'], False, "Bd2e3"),
            (R, SQ['c1'], SQ['b1'], False, "Rc1b1"),
            (R, SQ['b1'], SQ['c1'], False, "Rb1c1"),
            (B, SQ['f1'], SQ['g2'], False, "Bf1g2"),
            (B, SQ['g2'], SQ['f1'], False, "Bg2f1"),
            (N, SQ['h3'], SQ['g1'], False, "Nh3g1"),
            (N, SQ['g1'], SQ['h3'], False, "Ng1h3"),
            (N, SQ['c3'], SQ['b1'], False, "Nc3b1"),
            (N, SQ['b1'], SQ['c3'], False, "Nb1c3"),
        ]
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
            SQ['c1']: [(Q, SQ['d1']), (Q, SQ['d2']), (R, SQ['b1']), (R, SQ['a1'])],
            SQ['c2']: [(R, SQ['c1']), (Q, SQ['d1']), (Q, SQ['d2']), (Q, SQ['c1'])],
            SQ['c3']: [(P, SQ['b2'])],
            SQ['d3']: [(P, SQ['c2']), (Q, SQ['d1']), (P, SQ['e2'])],
            SQ['d2']: [(Q, SQ['d1']), (B, SQ['e3']), (Q, SQ['c1']), (Q, SQ['c2'])],
            SQ['e2']: [(Q, SQ['d1']), (B, SQ['f1']), (Q, SQ['d2']), (Q, SQ['c2'])],
            SQ['e3']: [(P, SQ['f2']), (Q, SQ['d2'])],
            SQ['f2']: [(N, SQ['h3']), (B, SQ['e3']), (R, SQ['f1'])],
            SQ['f3']: [(P, SQ['e2']), (P, SQ['g2']), (B, SQ['e3'])],
            SQ['g2']: [(R, SQ['g1']), (B, SQ['f1']), (R, SQ['h2'])],
            SQ['g3']: [(P, SQ['h2']), (P, SQ['f2'])],
            SQ['h2']: [(R, SQ['h1'])],
            SQ['h3']: [(R, SQ['h1']), (P, SQ['g2']), (B, SQ['f1']), (R, SQ['h2'])],
            SQ['d1']: [(R, SQ['c1']), (R, SQ['b1']), (R, SQ['a1']), (K, SQ['e1'])],
            SQ['f1']: [(R, SQ['h1']), (R, SQ['g1']), (K, SQ['e1'])],
            SQ['g1']: [(R, SQ['h1']), (N, SQ['h3'])],
            SQ['h1']: [(R, SQ['g1'])],
        }
        for wpt, wu in recap_map.get(b_v, []):
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}c:{PT_CHAR[wpt]}x{c.square_name(b_v)}")
        # CRITICAL FIX #2: If Nc3 fell and b2 couldn't recapture, IMMEDIATELY seal a5-e1 with Be3-d2!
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
                (P, SQ['g2'], SQ['g3'], False, "g2g3_blk"),
                (N, SQ['h3'], SQ['f2'], False, "Nh3f2_blk"),
                (N, SQ['h3'], SQ['f2'], True, "Nh3xf2_blk"),
                (B, SQ['e3'], SQ['f2'], True, "Be3xf2_blk"),
            ]:
                if ok(wpt, wu, wv, isc):
                    return (wpt, wu, wv, isc, f"{men_now}chk:{nm}")
        # Prefer Be3-d2 block on a5-e1 check BEFORE moving Qd1!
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
        for dst in (SQ['e1'], SQ['f1'], SQ['d1'], SQ['d2'], SQ['e2']):
            if ok(K, king_sq, dst, False):
                return (K, king_sq, dst, False, f"{men_now}chk:K{c.square_name(dst)}")
        return (None, f"{men_now}:IN_CHECK_UNRESOLVED direct={direct_check} disc={active_disc}")

    # Seal a5-e1 if Nc3 is missing and Be3 can step to d2!
    if (SQ['c3'] not in wdict) and (SQ['d2'] not in wdict) and wdict.get(SQ['e3']) == B:
        if ok(B, SQ['e3'], SQ['d2'], False):
            return (B, SQ['e3'], SQ['d2'], False, f"{men_now}:seal_Be3d2")

    # Clear dangerous quiet entries! (CRITICAL FIX #1: DO NOT move Rc1 off c1 onto b1/a1!)
    clear_rules = {
        SQ['d2']: [(Q, SQ['d1']), (B, SQ['e3']), (Q, SQ['c1']), (Q, SQ['c2'])],
        SQ['c1']: [(Q, SQ['d1']), (R, SQ['b1']), (R, SQ['a1']), (Q, SQ['d2'])],
        SQ['d1']: [(R, SQ['c1']), (R, SQ['b1']), (R, SQ['a1']), (Q, SQ['d2']), (Q, SQ['c1'])],
        SQ['g1']: [(R, SQ['h1']), (N, SQ['h3'])],
        SQ['h1']: [(R, SQ['g1'])],
        SQ['f1']: [(R, SQ['h1']), (R, SQ['g1'])],
        SQ['g2']: [(R, SQ['g1']), (B, SQ['f1']), (B, SQ['h3'])],
        SQ['h2']: [(R, SQ['h1'])],
        SQ['f2']: [(N, SQ['h3']), (B, SQ['e3'])],
        SQ['e2']: [(Q, SQ['d1']), (B, SQ['f1'])],
        SQ['c2']: [(R, SQ['c1']), (Q, SQ['d1'])],
        SQ['d3']: [(P, SQ['c2']), (Q, SQ['d1']), (P, SQ['e2'])],
    }
    if not is_b_cap and b_v in clear_rules:
        for wpt, wu in clear_rules[b_v]:
            if ok(wpt, wu, b_v, True):
                return (wpt, wu, b_v, True, f"{men_now}:clr_{PT_CHAR[wpt]}x{c.square_name(b_v)}")
    # Clear any Black knight landing on g3!
    if not is_b_cap and b_v == SQ['g3'] and b_pt_eff == N:
        for wpt, wu in [(P, SQ['h2']), (P, SQ['f2'])]:
            if ok(wpt, wu, SQ['g3'], True):
                return (wpt, wu, SQ['g3'], True, f"{men_now}:clr_Ng3_{PT_CHAR[wpt]}xg3")
    if not is_b_cap and b_v == SQ['h2'] and wdict.get(SQ['g1']) == R:
        if ok(R, SQ['g1'], SQ['h1'], False):
            return (R, SQ['g1'], SQ['h1'], False, f"{men_now}:Rg1h1_on_h2")
    if wdict.get(SQ['h1']) == R and (SQ['h2'] in must_before) and b_u != SQ['h2']:
        if ok(R, SQ['h1'], SQ['h2'], True):
            return (R, SQ['h1'], SQ['h2'], True, f"{men_now}:Rh1xh2_linger")

    # Wait! ANCHOR Rc1 on c1; shuttle Rh1 <-> Rg1!
    wait_cands = [
        (R, SQ['h1'], SQ['g1'], False, "Rh1g1"),
        (R, SQ['g1'], SQ['h1'], False, "Rg1h1"),
        (R, SQ['h2'], SQ['h1'], False, "Rh2h1"),
        (R, SQ['a1'], SQ['b1'], False, "Ra1b1"),
        (R, SQ['b1'], SQ['a1'], False, "Rb1a1"),
        (Q, SQ['d1'], SQ['d2'], False, "Qd1d2"),
        (Q, SQ['d2'], SQ['d1'], False, "Qd2d1"),
        (R, SQ['c1'], SQ['b1'], False, "Rc1b1"),
        (R, SQ['b1'], SQ['c1'], False, "Rb1c1"),
    ]
    res = try_list(wait_cands, f"{men_now}wait")
    if res:
        return res
    return (None, f"{men_now}:NO_WAIT")


def run_test(name, ucis, max_states=15000):
    t0 = time.time()
    init_w, init_m, init_f = make_shell(ucis, ("g3",))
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
    enqueue(st0, None, f"START {name}")
    failures = []
    trans = 0
    cap4 = 0
    expanded = 0
    keep_all = {SQ[s] for s in "a1 b1 c1 d1 e1 f1 g1 h1 a2 b2 c2 d2 e2 f2 g2 h2".split()}

    while queue:
        st = queue.popleft()
        expanded += 1
        if expanded % 300 == 0:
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
                res = policy_rc1(men, wdict, must_dict, forbid_dict,
                                 b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, active_disc)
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
                    elif b_v == SQ['h2'] and wdict_after_w.get(SQ['h1']) == R and rule_tag.endswith("Rg1h1_on_h2"):
                        new_must[SQ['h2']] = frozenset((b_pt_eff,))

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

                # CRITICAL FIX #3 (100% SOUND!): Before Black's move, no Black knight
                # could legally sit on KNIGHT_ATTACKS[king_sq]! So after Black's move,
                # any sq in KNIGHT_ATTACKS[king_sq] != b_v STILL has no Black knight!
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
                    elif fsq in (SQ['g3'], SQ['f3']) and (N in fpts):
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
    print(f"\n=== [{status}] {name} | t={time.time()-t0:.1f}s | states={len(visited)} exp={expanded} trans={trans} cap4={cap4} ===", flush=True)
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
    run_test("d3_Be3_Nh3_Nc3_Rc1 (5m)", ["d2d3", "c1e3", "g1h3", "b1c3", "a1c1"], max_states=15000)
