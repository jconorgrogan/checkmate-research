#!/usr/bin/env python3
"""
Stage-3 Castling-Allowed Domino Cascade Calculator (Gate-1 Exact & J-Symmetry Closed).
Computes exact surviving empty-file sets & rank-refined pawn-layout ceilings across:
  29p/8p, 29p/9p, 29p/10p, 29p/11p,
  28p/4p, 28p/5p, 28p/6p,
  27p/0-1p, 27p/2p,
  26p/0p
for BOTH:
  (A) Pure W(30)=B(30) Domino (raw 1,153,139 audited Capture-3 exits, before closing the 122 (5,10) hits), AND
  (B) Post-122 Stage-3 Domino (after closing all 122 (5,10) exits at Depth 0 via certs_122_29p10p.txt).
"""
from pathlib import Path
from collections import Counter, defaultdict

assert __debug__, "Run without -O"

STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
FILES = 'abcdefgh'

def fmt_mask(m: int) -> str:
    return ''.join(FILES[i] for i in range(8) if m & (1 << i))

def load_all_sigs():
    """Load all Stage-3 clean-room signature exports (nb<=6) + global exit totals."""
    sig_files = sorted(STAGE3.glob('sigs_*.txt'))
    raw_sigs = Counter()
    by_label = defaultdict(Counter)
    for sf in sig_files:
        for line in sf.read_text().splitlines():
            if not line.strip():
                continue
            parts = line.split()
            lbl = parts[0]
            nb, lp, bm, tm, qm, ws, bs, cnt = map(int, parts[1:])
            sig = (nb, lp, bm, tm, qm, ws, bs)
            raw_sigs[sig] += cnt
            by_label[lbl][sig] += cnt
    return raw_sigs, by_label

def close_under_J(sigs: set):
    """Vertical-color involution J preserves files a..h and swaps w_single_mask <-> b_single_mask."""
    out = set()
    for (nb, lp, bm, tm, qm, ws, bs) in sigs:
        out.add((nb, lp, bm, tm, qm, ws, bs))
        out.add((nb, lp, bm, tm, qm, bs, ws))
    return out

def can_break_pair_pxp(bm: int, ws: int, bs: int, f: int) -> bool:
    """True iff adjacent blocked files {f, f+1} can BOTH unblock in a single P x P capture."""
    if not ((bm & (1 << f)) and (bm & (1 << (f + 1)))):
        return False
    w_f = bool(ws & (1 << f))
    b_f = bool(bs & (1 << f))
    w_n = bool(ws & (1 << (f + 1)))
    b_n = bool(bs & (1 << (f + 1)))
    return (w_f and b_n) or (b_f and w_n)

def can_reach_26p0p_from_nb5(bm: int, tm: int, qm: int, ws: int, bs: int) -> bool:
    """
    Exact conservative check: can an nb=5 locked signature reach nb=0 in 3 captures (C4, C5, C6)?
    Sum of nb-drops must be 5 across 3 captures, with each capture dropping nb by <= 2,
    so the drops MUST be {2, 2, 1} in some order!
    Even better: check EVERY possible order of 3 legal file-state transitions on (lw, lb)
    where each file has (lw, lb) reconstructed conservatively from (bm, tm, qm, ws, bs)!
    """
    # Reconstruct exact per-file (lw, lb) (or conservative minimum lw, lb if quad):
    # Actually: for a blocked file f:
    #   if f not in tm and f not in qm: (1, 1)
    #   if f in tm: (1, 2) if ws[f] else (2, 1)
    #   if f in qm: (1, 3) if ws[f] else (3, 1) if bs[f] else (2, 2)
    init = []
    for f in range(8):
        if not (bm & (1 << f)):
            init.append((0, 0))
        elif not ((tm | qm) & (1 << f)):
            init.append((1, 1))
        elif tm & (1 << f):
            assert bool(ws & (1 << f)) != bool(bs & (1 << f))
            init.append((1, 2) if (ws & (1 << f)) else (2, 1))
        else:
            if ws & (1 << f):
                init.append((1, 3))
            elif bs & (1 << f):
                init.append((3, 1))
            else:
                init.append((2, 2))
    init = tuple(init)

    # Exact recursive reachability in k captures (k=3) to all (0,0)!
    # A capture can be:
    #   1) P x P from f to f±1 (either color c in {0=W, 1=B}):
    #      decrements c on f (if >0, or unblocked pawn from f if (0,0)!) and decrements 1-c on f±1 (if >0).
    #      If either file drops to lw==0 or lb==0, that file unblocks -> (0,0)!
    #      Note: the capturer landing on f±1 could add +1 of color c to f±1 if f±1 stays blocked!
    #      To be 100% conservative (never undercount!), ignore adding +1 on f±1 (adding a pawn only makes unblocking HARDER!).
    #   2) O x P or P x O on a single file f: decrements lw[f] or lb[f] by 1; if 0, file becomes (0,0)!
    memo = {}
    def reach(state, caps_left):
        nb_cur = sum(1 for a, b in state if a > 0 and b > 0)
        if nb_cur == 0:
            return True
        if nb_cur > 2 * caps_left:
            return False
        key = (state, caps_left)
        if key in memo:
            return memo[key]
        # Try all single-file drops (O x P, P x O, or unblocked P x blocked P)
        for f in range(8):
            a, b = state[f]
            if a == 0:
                continue
            for da, db in ((1, 0), (0, 1)):
                na, nb_ = a - da, b - db
                ns = list(state)
                ns[f] = (0, 0) if (na == 0 or nb_ == 0) else (na, nb_)
                if reach(tuple(ns), caps_left - 1):
                    memo[key] = True
                    return True
        # Try all adjacent P x P drops between blocked f and blocked f+1
        for f in range(7):
            a1, b1 = state[f]
            a2, b2 = state[f + 1]
            if a1 == 0 or a2 == 0:
                continue
            # W(f) x B(f+1) or B(f+1) x W(f): dec W on f, dec B on f+1
            ns = list(state)
            ns[f] = (0, 0) if (a1 - 1 == 0) else (a1 - 1, b1)
            ns[f + 1] = (0, 0) if (b2 - 1 == 0) else (a2, b2 - 1)
            if reach(tuple(ns), caps_left - 1):
                memo[key] = True
                return True
            # B(f) x W(f+1) or W(f+1) x B(f): dec B on f, dec W on f+1
            ns = list(state)
            ns[f] = (0, 0) if (b1 - 1 == 0) else (a1, b1 - 1)
            ns[f + 1] = (0, 0) if (a2 - 1 == 0) else (a2 - 1, b2)
            if reach(tuple(ns), caps_left - 1):
                memo[key] = True
                return True
        memo[key] = False
        return False

    return reach(init, 3)

def can_reach_26p0p_from_nb6(bm: int, ws: int, bs: int) -> bool:
    """
    For nb=6 to reach nb=0 in 3 captures, ALL 3 captures MUST drop nb by 2!
    So the 6 blocked files MUST partition into 3 disjoint adjacent pairs {f1,f1+1}, {f2,f2+1}, {f3,f3+1},
    each breakable by P x P!
    """
    bfiles = [f for f in range(8) if bm & (1 << f)]
    if len(bfiles) != 6:
        return False
    # Unique consecutive pairing of sorted 6 files is (b0,b1), (b2,b3), (b4,b5)!
    for i in (0, 2, 4):
        if bfiles[i + 1] != bfiles[i] + 1:
            return False
        if not can_break_pair_pxp(bm, ws, bs, bfiles[i]):
            return False
    return True

def analyze_regime(name: str, sigs_raw: set):
    sigs = close_under_J(sigs_raw)
    min_nb = min(s[0] for s in sigs) if sigs else 99
    min_lp = min(s[1] for s in sigs) if sigs else 99
    assert min_nb >= 5

    print(f"\n{'=' * 78}")
    print(f"REGIME: {name}")
    print(f"  Distinct nb<=6 sigs (raw={len(sigs_raw)}, J-closed={len(sigs)}) | min_nb={min_nb}, min_lp={min_lp}")
    print(f"{'=' * 78}")

    # 1. 29p/8p, 29p/9p, 29p/10p, 29p/11p
    e3_29p10p = set()
    shapes_29p11p = set()   # (empty3_mask, triple_file, is_ws)
    e3_29p11p = set()
    for (nb, lp, bm, tm, qm, ws, bs) in sigs:
        empty_mask = (~bm) & 0xFF
        if lp <= 10:
            assert nb == 5 and lp == 10
            e3_29p10p.add(empty_mask)
        if lp == 11:
            assert nb == 5 and tm != 0 and qm == 0
            tf = tm.bit_length() - 1
            assert tm == (1 << tf)
            is_ws = bool(ws & (1 << tf))
            shapes_29p11p.add((empty_mask, tf, is_ws))
            e3_29p11p.add(empty_mask)

    ceil_29p10p = len(e3_29p10p) * (15 ** 5)
    # Exact rank-refined ceiling for 29p/11p:
    # Each (empty3_mask, tf, is_ws) has 4 pair files (15^4 = 50,625) and 1 triple file with 20 valid locked triples!
    # Wait: are different (empty3_mask, tf, is_ws) DISJOINT as 11-pawn layouts?
    # YES! Because empty3_mask determines the 5 occupied files, tf is the unique 3-pawn file, and is_ws determines (1W+2B) vs (2W+1B)!
    ceil_29p11p = len(shapes_29p11p) * 20 * (15 ** 4)
    # Note: 29p/11p can ALSO be reached from lp=10 (a (5,10) board with 1 unblocked pawn staying unpromoted):
    #   - on one of the 3 empty files: 3 * 12 * 15^5 = 27,337,500 per empty-3 mask
    #   - on one of the 5 blocked files (unblocked: w1<b<w2 or b1<w<b2): 5 * 40 * 15^4 = 10,125,000 per empty-3 mask
    # Both classes are disjoint from locked-triple 11p layouts (w1<w2<b or w<b1<b2)!
    extra_11p_from_10p = len(e3_29p10p) * (3 * 12 * (15 ** 5) + 5 * 40 * (15 ** 4))

    print(f"  29p / 8p  : 0 / 70 empty-4 sets | 0 layouts -> CLOSED (W(29,8) = B(29,8))")
    print(f"  29p / 9p  : 0 layouts           | 0 layouts -> CLOSED (W(29,9) = B(29,9))")
    if len(e3_29p10p) == 0:
        print(f"  29p / 10p : 0 / 56 empty-3 sets | 0 layouts -> CLOSED (W(29,10) = B(29,10))!")
    else:
        print(f"  29p / 10p : {len(e3_29p10p)} / 56 empty-3 sets ({sorted(fmt_mask(m) for m in e3_29p10p)}) | ceiling = {ceil_29p10p:,}")
    print(f"  29p / 11p : {len(e3_29p11p)} / 56 empty-3 sets ({len(shapes_29p11p)} oriented (e3,tri) shapes) | "
          f"ceiling = {ceil_29p11p + extra_11p_from_10p:,} (vs naive 56*5*40*15^4 + ... = {56*5*40*(15**4):,} triple-only)")

    # 2. 28p/4p, 28p/5p, 28p/6p
    blk3_28p6p = set()  # 3-blocked-file masks (equivalent to empty-5 sets out of 56!)
    for (nb, lp, bm, tm, qm, ws, bs) in sigs:
        if nb != 5:
            continue
        for f in range(7):
            if not can_break_pair_pxp(bm, ws, bs, f):
                continue
            rem_bm = bm & ~(1 << f) & ~(1 << (f + 1))
            # Check NO triple or quad remains on rem_bm!
            if (tm | qm) & rem_bm:
                continue
            assert bin(rem_bm).count('1') == 3
            blk3_28p6p.add(rem_bm)

    ceil_28p6p = len(blk3_28p6p) * (15 ** 3)
    print(f"  28p / 4p  : 0 / 28 empty-6 sets | 0 layouts -> CLOSED (W(28,4) = B(28,4))!")
    print(f"  28p / 5p  : 0 layouts           | 0 layouts -> CLOSED (W(28,5) = B(28,5))!")
    print(f"  28p / 6p  : {len(blk3_28p6p)} / 56 intact-3 sets | ceiling = {ceil_28p6p:,} (vs full 56*15^3 = {56*15**3:,})")
    if len(blk3_28p6p) < 56:
        closed_blk3 = sorted(fmt_mask(m) for m in range(256) if bin(m).count('1') == 3 and m not in blk3_28p6p)
        print(f"              PROVED-PAIRED intact-3 sets at 28p/6p ({len(closed_blk3)}/56): {' '.join(closed_blk3)}")

    # 3. 27p/0-1p, 27p/2p
    blk1_27p2p = set()
    for (nb, lp, bm, tm, qm, ws, bs) in sigs:
        if nb != 5:
            continue
        for f1 in range(7):
            if not can_break_pair_pxp(bm, ws, bs, f1):
                continue
            for f2 in range(f1 + 2, 7):
                if not can_break_pair_pxp(bm, ws, bs, f2):
                    continue
                rem_bm = bm & ~(1 << f1) & ~(1 << (f1 + 1)) & ~(1 << f2) & ~(1 << (f2 + 1))
                if (tm | qm) & rem_bm:
                    continue
                assert bin(rem_bm).count('1') == 1
                blk1_27p2p.add(rem_bm.bit_length() - 1)

    ceil_27p2p = len(blk1_27p2p) * 15
    print(f"  27p / 0-1p: 0 / 94 Cap-2 shapes | 0 layouts -> CLOSED (W(27,0..1) = B(27,0..1))!")
    print(f"  27p / 2p  : {len(blk1_27p2p)} / 8 intact-1 files ({''.join(FILES[f] for f in sorted(blk1_27p2p))}) | ceiling = {ceil_27p2p:,} (vs 8*15 = 120)")
    closed_27p2p = [FILES[f] for f in range(8) if f not in blk1_27p2p]
    if closed_27p2p:
        print(f"              PROVED-PAIRED intact-1 files at 27p/2p ({len(closed_27p2p)}/8): {' '.join(closed_27p2p)}")

    # 4. 26p/0p
    reach_26_nb5 = set()
    reach_26_nb6 = set()
    nb5_tot = nb6_tot = 0
    for s in sigs:
        nb, lp, bm, tm, qm, ws, bs = s
        if nb == 5:
            nb5_tot += 1
            if can_reach_26p0p_from_nb5(bm, tm, qm, ws, bs):
                reach_26_nb5.add(s)
        elif nb == 6:
            nb6_tot += 1
            if can_reach_26p0p_from_nb6(bm, ws, bs):
                reach_26_nb6.add(s)

    e3_26_nb5 = sorted(set(fmt_mask((~s[2]) & 0xFF) for s in reach_26_nb5))
    e2_26_nb6 = sorted(set(fmt_mask((~s[2]) & 0xFF) for s in reach_26_nb6))
    print(f"  26p / 0p  : {len(reach_26_nb5)}/{nb5_tot} J-closed nb=5 sigs ({len(e3_26_nb5)}/56 empty-3 masks) "
          f"+ {len(reach_26_nb6)}/{nb6_tot} J-closed nb=6 sigs ({len(e2_26_nb6)}/28 empty-2 masks)")
    print(f"              26p/0p nb=6 empty-2 masks ({len(e2_26_nb6)}/28): {' '.join(e2_26_nb6)}")

    return {
        'e3_29p10p': e3_29p10p, 'ceil_29p10p': ceil_29p10p,
        'e3_29p11p': e3_29p11p, 'shapes_29p11p': shapes_29p11p, 'ceil_29p11p': ceil_29p11p + extra_11p_from_10p,
        'blk3_28p6p': blk3_28p6p, 'ceil_28p6p': ceil_28p6p,
        'blk1_27p2p': blk1_27p2p, 'ceil_27p2p': ceil_27p2p,
        'reach_26_nb5': reach_26_nb5, 'reach_26_nb6': reach_26_nb6,
        'e3_26_nb5': e3_26_nb5, 'e2_26_nb6': e2_26_nb6,
    }

def main():
    raw_sigs, by_label = load_all_sigs()
    all_raw = set(raw_sigs.keys())
    post122_raw = {s for s in all_raw if not (s[0] == 5 and s[1] == 10)}
    removed_122_cnt = sum(c for s, c in raw_sigs.items() if s[0] == 5 and s[1] == 10)
    assert removed_122_cnt == 122, f"Expected 122 (5,10) hits, got {removed_122_cnt}"

    res_A = analyze_regime("A. Pure W(30)=B(30) Domino (Before Closing 122 (5,10) Hits)", all_raw)
    res_B = analyze_regime("B. Stage-3 Domino + 122/122 Depth-0 (5,10) Closure", post122_raw)

    # Bonus diagnostic: which sources produce the surviving 28p/6p and 27p/2p hits in Regime B?
    print(f"\n{'=' * 78}")
    print("SOURCE ATTRIBUTION FOR SURVIVING 28p/6p & 27p/2p & 29p/11p HITS (REGIME B)")
    print(f"{'=' * 78}")
    for target_name in ('29p/11p', '28p/6p', '27p/2p'):
        src_hits = Counter()
        for lbl, ctr in by_label.items():
            for sig, cnt in ctr.items():
                nb, lp, bm, tm, qm, ws, bs = sig
                if nb == 5 and lp == 10:
                    continue
                if target_name == '29p/11p':
                    if lp == 11:
                        src_hits[lbl] += cnt
                elif target_name == '28p/6p' and nb == 5:
                    for s_j in ((bm, tm, qm, ws, bs), (bm, tm, qm, bs, ws)):
                        ok = False
                        for f in range(7):
                            if can_break_pair_pxp(s_j[0], s_j[3], s_j[4], f):
                                rem = s_j[0] & ~(1 << f) & ~(1 << (f + 1))
                                if not ((s_j[1] | s_j[2]) & rem):
                                    ok = True; break
                        if ok:
                            src_hits[lbl] += cnt; break
                elif target_name == '27p/2p' and nb == 5:
                    for s_j in ((bm, tm, qm, ws, bs), (bm, tm, qm, bs, ws)):
                        ok = False
                        for f1 in range(7):
                            if not can_break_pair_pxp(s_j[0], s_j[3], s_j[4], f1): continue
                            for f2 in range(f1 + 2, 7):
                                if not can_break_pair_pxp(s_j[0], s_j[3], s_j[4], f2): continue
                                rem = s_j[0] & ~(1 << f1) & ~(1 << (f1 + 1)) & ~(1 << f2) & ~(1 << (f2 + 1))
                                if not ((s_j[1] | s_j[2]) & rem):
                                    ok = True; break
                            if ok: break
                        if ok:
                            src_hits[lbl] += cnt; break
        print(f"  {target_name}: {dict(sorted(src_hits.items()))}")

if __name__ == '__main__':
    main()
