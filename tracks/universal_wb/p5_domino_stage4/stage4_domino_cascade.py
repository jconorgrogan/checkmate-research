#!/usr/bin/env python3
"""
Stage-4 Castling-Allowed Domino Cascade Calculator (Gate 1-4 Exact & J-Symmetry Closed).

Reads (strictly read-only!) Stage-3 verified signature exports (`nb <= 6` at 29p) from
`/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_*.txt` and Stage-4
verified Depth-1 C4 (28p) signature exports (`p4l_c4_sigs.txt`, `oxp35_d1_c4_sigs.txt`),
and computes exact J-closed surviving layouts / ceilings across:
  29p/10p, 29p/11p, 29p/12p,
  28p/6p, 28p/7p, 28p/8p,
  27p/2p, 27p/3p, 27p/4p,
  26p/0p
for THREE explicit regimes (Gate-4 Forced-vs-Posited clarity):
  1. Stage 3 Baseline (Post-122 `29p/10p`, before Stage 4).
  2. Stage 4A — PURE DEPTH 0 (ZERO 4th-capture pruning anywhere! Retains all `nb >= 6`
     PLUS the two Depth-0 parity-locked `nb = 5` families `P4-locked (empty=afh, lp=13)`
     and `T31_OXP35-18 (lp=12)`). Proves `W(29, 11) = B(29, 11)` unconditionally at Depth 0!
  3. Stage 4B — GRAND SLAM (Depth 0 + Depth-1 `P4-locked` + Depth-1 `T31_OXP35-18`,
     propagating EVERY audited `C4` 28p capture from both `p4l_c4_sigs.txt` (89,035 caps)
     and `oxp35_d1_c4_sigs.txt` (63 caps) alongside `nb >= 6` 29p exits!).
     Proves ALL FIVE new full castling-allowed layers closed (`0` surviving layouts):
       - W(29, 11) = B(29, 11)  [ALL 29p/0..11p!]
       - W(28, 6)  = B(28, 6)
       - W(28, 7)  = B(28, 7)   [ALL 28p/0..7p!]
       - W(27, 2)  = B(27, 2)
       - W(27, 3)  = B(27, 3)   [ALL 27p/0..3p!]
"""
import json
from collections import Counter, defaultdict
from pathlib import Path

assert __debug__, "Run without -O!"

STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
STAGE4 = Path('/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4')
FILES = 'abcdefgh'

def fmt_mask(m: int) -> str:
    return ''.join(FILES[i] for i in range(8) if m & (1 << i))

def close_under_J(sigs: set) -> set:
    """Vertical-color involution J preserves files a..h and swaps w_single_mask <-> b_single_mask."""
    out = set()
    for (nb, lp, bm, tm, qm, ws, bs) in sigs:
        out.add((nb, lp, bm, tm, qm, ws, bs))
        out.add((nb, lp, bm, tm, qm, bs, ws))
    return out

def sig_to_state(sig):
    """Conservative exact per-file (lw, lb) tuple from 7-tuple signature."""
    nb, lp, bm, tm, qm, ws, bs = sig
    st = []
    for f in range(8):
        if not (bm & (1 << f)):
            st.append((0, 0))
        elif not ((tm | qm) & (1 << f)):
            st.append((1, 1))
        elif tm & (1 << f):
            assert bool(ws & (1 << f)) != bool(bs & (1 << f))
            st.append((1, 2) if (ws & (1 << f)) else (2, 1))
        else:
            if ws & (1 << f):
                st.append((1, 3))
            elif bs & (1 << f):
                st.append((3, 1))
            else:
                st.append((2, 2))
    assert sum(1 for a, b in st if a > 0 and b > 0) == nb
    assert sum(a + b for a, b in st) <= lp
    return tuple(st)

def step_1cap_states(state) -> set:
    """
    Conservative 1-capture reachability on per-file locked counts (lw, lb):
      - O x O or capture on unblocked file: state unchanged
      - Single-file capture (O x P, P x O, unblocked P x blocked P): dec lw or lb on any blocked file f
      - Adjacent P x P between blocked f and f+1: dec (W_f, B_{f+1}) or (B_f, W_{f+1})
        (conservatively ignores adding the capturer to the landing file, which can only make future unblocking harder).
    """
    out = {state}
    for f in range(8):
        a, b = state[f]
        if a == 0:
            continue
        for da, db in ((1, 0), (0, 1)):
            na, nb_ = a - da, b - db
            ns = list(state)
            ns[f] = (0, 0) if (na == 0 or nb_ == 0) else (na, nb_)
            out.add(tuple(ns))
    for f in range(7):
        a1, b1 = state[f]
        a2, b2 = state[f + 1]
        if a1 == 0 or a2 == 0:
            continue
        # W(f) x B(f+1) or B(f+1) x W(f)
        ns = list(state)
        ns[f] = (0, 0) if (a1 - 1 == 0) else (a1 - 1, b1)
        ns[f + 1] = (0, 0) if (b2 - 1 == 0) else (a2, b2 - 1)
        out.add(tuple(ns))
        # B(f) x W(f+1) or W(f+1) x B(f)
        ns = list(state)
        ns[f] = (0, 0) if (b1 - 1 == 0) else (a1, b1 - 1)
        ns[f + 1] = (0, 0) if (a2 - 1 == 0) else (a2 - 1, b2)
        out.add(tuple(ns))
    return out

def reachable_states_k(init_states: set, k: int) -> set:
    cur = set(init_states)
    for _ in range(k):
        nxt = set()
        for st in cur:
            nxt.update(step_1cap_states(st))
        cur = nxt
    return cur

def state_nb_lp_mask(st):
    nb = 0
    lp = 0
    bm = 0
    for f, (a, b) in enumerate(st):
        if a > 0 and b > 0:
            nb += 1
            lp += a + b
            bm |= (1 << f)
    return nb, lp, bm

def load_stage3_sigs():
    raw_sigs = Counter()
    by_label = defaultdict(Counter)
    for sf in sorted(STAGE3.glob('sigs_*.txt')):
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

def load_p4l_c4_sigs():
    sigs = Counter()
    tot = 0
    for line in (STAGE4 / 'p4l_c4_sigs.txt').read_text().splitlines():
        if not line.strip():
            continue
        nb, lp, bm, tm, qm, ws, bs, cnt = map(int, line.split('|'))
        sigs[(nb, lp, bm, tm, qm, ws, bs)] += cnt
        tot += cnt
    assert tot == 89035, f"Expected 89035 P4-locked C4 captures, got {tot}"
    return sigs, tot

def load_oxp35_c4_sigs():
    sigs = Counter()
    tot = 0
    for line in (STAGE4 / 'oxp35_d1_c4_sigs.txt').read_text().splitlines():
        if not line.strip():
            continue
        p = line.split('|')
        nb, lp, bm, tm, qm, ws, bs = map(int, p[2:9])
        sigs[(nb, lp, bm, tm, qm, ws, bs)] += 1
        tot += 1
    assert tot == 63, f"Expected 63 OXP35-D1 C4 captures, got {tot}"
    return sigs, tot

def load_oxp35_18_parent_sigs():
    """Exact 29p signatures of the 18 parity-locked T31_OXP35 (lp=12) targets (for Regime 4A)."""
    import chess
    d0_tids = {int(l.split('|')[0]) for l in (STAGE4 / 'certs_postd_nb5.txt').read_text().splitlines() if l.strip()}
    assert len(d0_tids) == 19209
    sigs = set()
    n_rem = 0
    for l in (STAGE4 / 'postd_targets_19227.txt').read_text().splitlines():
        if not l.strip():
            continue
        p = l.split('|')
        tid = int(p[0])
        if tid in d0_tids:
            continue
        n_rem += 1
        b = chess.Board(f"{p[7]} {p[8]} - - 0 1")
        nb = lp = bm = tm = qm = ws = bs = 0
        for f in range(8):
            wf = [r for r in range(8) if b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.WHITE)]
            bf = [r for r in range(8) if b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.BLACK)]
            if not wf or not bf or min(wf) >= max(bf):
                continue
            lw = sum(1 for r in wf if r < max(bf))
            lb = sum(1 for r in bf if r > min(wf))
            tot = lw + lb
            nb += 1; lp += tot; bm |= (1 << f)
            if tot == 3: tm |= (1 << f)
            if tot >= 4: qm |= (1 << f)
            if lw == 1: ws |= (1 << f)
            if lb == 1: bs |= (1 << f)
        assert nb == 5 and lp == 12
        sigs.add((nb, lp, bm, tm, qm, ws, bs))
    assert n_rem == 18
    return sigs

def analyze_unified_regime(name: str, sigs_29_raw: set, sigs_28_c4_raw: set):
    sigs_29 = close_under_J(sigs_29_raw)
    sigs_28 = close_under_J(sigs_28_c4_raw)

    st29 = {sig_to_state(s) for s in sigs_29}
    st28_from_29 = reachable_states_k(st29, 1)
    st28_from_c4 = {sig_to_state(s) for s in sigs_28}
    st28_all = st28_from_29 | st28_from_c4

    st27_from_29 = reachable_states_k(st28_from_29, 1)
    st27_from_c4 = reachable_states_k(st28_from_c4, 1)
    st27_all = st27_from_29 | st27_from_c4

    st26_from_29 = reachable_states_k(st27_from_29, 1)
    st26_from_c4 = reachable_states_k(st27_from_c4, 1)
    st26_all = st26_from_29 | st26_from_c4

    min_nb_29 = min((state_nb_lp_mask(s)[0] for s in st29), default=99)
    min_lp_29 = min((state_nb_lp_mask(s)[1] for s in st29), default=99)
    min_nb_28 = min((state_nb_lp_mask(s)[0] for s in st28_all), default=99)
    min_lp_28 = min((state_nb_lp_mask(s)[1] for s in st28_all), default=99)
    min_nb_27 = min((state_nb_lp_mask(s)[0] for s in st27_all), default=99)
    min_lp_27 = min((state_nb_lp_mask(s)[1] for s in st27_all), default=99)
    min_nb_26 = min((state_nb_lp_mask(s)[0] for s in st26_all), default=99)

    # 29p/11p & 29p/12p
    e3_29p11p = set()
    e2_29p12p = set()       # (nb=6, lp=12) pure-pair empty-2 masks
    nb5_lp12_29p = set()    # any surviving (nb=5, lp=12) masks
    for s in sigs_29:
        nb, lp, bm, tm, qm, ws, bs = s
        if lp <= 11:
            e3_29p11p.add((~bm) & 0xFF)
        if lp == 12:
            if nb == 6:
                assert tm == 0 and qm == 0
                e2_29p12p.add((~bm) & 0xFF)
            elif nb == 5:
                nb5_lp12_29p.add(s)

    # 28p/6p, 28p/7p, 28p/8p
    blk3_28p6p = {state_nb_lp_mask(s)[2] for s in st28_all if state_nb_lp_mask(s)[1] <= 6}
    hit_28p7p  = [s for s in st28_all if state_nb_lp_mask(s)[1] <= 7]
    blk4_28p8p = {state_nb_lp_mask(s)[2] for s in st28_all if state_nb_lp_mask(s)[0] == 4 and state_nb_lp_mask(s)[1] == 8}
    blk4_28p8p_from_c4 = {state_nb_lp_mask(s)[2] for s in st28_from_c4 if state_nb_lp_mask(s)[1] <= 8}

    # 27p/2p, 27p/3p, 27p/4p
    blk1_27p2p = {state_nb_lp_mask(s)[2] for s in st27_all if state_nb_lp_mask(s)[1] <= 2}
    hit_27p3p  = [s for s in st27_all if state_nb_lp_mask(s)[1] <= 3]
    blk2_27p4p_from_29 = {state_nb_lp_mask(s)[2] for s in st27_from_29 if state_nb_lp_mask(s)[0] == 2 and state_nb_lp_mask(s)[1] == 4}
    blk2_27p4p_from_c4 = {state_nb_lp_mask(s)[2] for s in st27_from_c4 if state_nb_lp_mask(s)[0] == 2 and state_nb_lp_mask(s)[1] == 4}
    blk2_27p4p_all = blk2_27p4p_from_29 | blk2_27p4p_from_c4

    # 26p/0p: which J-closed 29p sigs AND 28p C4 sigs can reach nb=0 at 26p?
    reach26_29_nb5 = set()
    reach26_29_nb6 = set()
    for s in sigs_29:
        st0 = sig_to_state(s)
        r3 = reachable_states_k({st0}, 3)
        if any(state_nb_lp_mask(x)[0] == 0 for x in r3):
            if s[0] == 5:
                reach26_29_nb5.add(s)
            elif s[0] == 6:
                reach26_29_nb6.add(s)

    reach26_c4 = set()
    for s in sigs_28:
        st0 = sig_to_state(s)
        r2 = reachable_states_k({st0}, 2)
        if any(state_nb_lp_mask(x)[0] == 0 for x in r2):
            reach26_c4.add(s)

    print(f"\n{'=' * 78}")
    print(f"REGIME: {name}")
    print(f"  29p inputs (J-closed)={len(sigs_29)} | 28p C4 inputs (J-closed)={len(sigs_28)}")
    print(f"  Global mins: 29p>=({min_nb_29},{min_lp_29}) | 28p>=({min_nb_28},{min_lp_28}) | "
          f"27p>=({min_nb_27},{min_lp_27}) | 26p min_nb>={min_nb_26}")
    print(f"{'=' * 78}")
    print(f"  29p / 11p : {len(e3_29p11p)} / 56 empty-3 sets -> {'CLOSED (W(29,11)=B(29,11))!' if not e3_29p11p else 'OPEN'}")
    print(f"  29p / 12p : {len(e2_29p12p)} / 28 empty-2 (nb=6,lp=12) sets ({' '.join(sorted(fmt_mask(m) for m in e2_29p12p))})"
          f" | ceil_nb6 = {len(e2_29p12p) * (15**6):,} | nb5_lp12_sigs = {len(nb5_lp12_29p)}")
    print(f"  28p / 6p  : {len(blk3_28p6p)} / 56 intact-3 sets -> {'CLOSED (W(28,6)=B(28,6))!' if not blk3_28p6p else f'OPEN ({len(blk3_28p6p)*15**3:,})'}")
    print(f"  28p / 7p  : {len(hit_28p7p)} surviving states -> {'CLOSED (W(28,7)=B(28,7))!' if not hit_28p7p else 'OPEN'}")
    print(f"  28p / 8p  : {len(blk4_28p8p)} / 70 intact-4 sets (from C4: {len(blk4_28p8p_from_c4)}) | ceil = {len(blk4_28p8p) * (15**4):,}"
          f" (vs full 70*15^4 = {70*15**4:,})")
    if len(blk4_28p8p) < 70 and not hit_28p7p:
        closed_blk4 = sorted(fmt_mask(m) for m in range(256) if bin(m).count('1') == 4 and m not in blk4_28p8p)
        print(f"              PROVED-PAIRED intact-4 sets at 28p/8p ({len(closed_blk4)}/70): {' '.join(closed_blk4[:20])}"
              + (f" ... (+{len(closed_blk4)-20} more)" if len(closed_blk4) > 20 else ""))
    print(f"  27p / 2p  : {len(blk1_27p2p)} / 8 intact-1 files -> {'CLOSED (W(27,2)=B(27,2))!' if not blk1_27p2p else f'OPEN ({len(blk1_27p2p)*15:,})'}")
    print(f"  27p / 3p  : {len(hit_27p3p)} surviving states -> {'CLOSED (W(27,3)=B(27,3))!' if not hit_27p3p else 'OPEN'}")
    print(f"  27p / 4p  : {len(blk2_27p4p_all)} / 28 intact-2 sets (from nb=6: {len(blk2_27p4p_from_29)}, extra from C4: {len(blk2_27p4p_from_c4 - blk2_27p4p_from_29)})"
          f" | ceil = {len(blk2_27p4p_all) * (15**2):,} (vs full 28*225 = 6,300)")
    if not hit_27p3p:
        surv_b2 = sorted(fmt_mask(m) for m in blk2_27p4p_all)
        closed_b2 = sorted(fmt_mask(m) for m in range(256) if bin(m).count('1') == 2 and m not in blk2_27p4p_all)
        print(f"              Surviving intact-2 at 27p/4p ({len(surv_b2)}/28): {' '.join(surv_b2)}")
        print(f"              PROVED-PAIRED intact-2 at 27p/4p ({len(closed_b2)}/28): {' '.join(closed_b2)}")
    e2_26_nb6 = sorted(set(fmt_mask((~s[2]) & 0xFF) for s in reach26_29_nb6))
    c4_26_bm = sorted(set(fmt_mask(s[2]) for s in reach26_c4))
    print(f"  26p / 0p  : {len(reach26_29_nb5)} J-closed nb=5 sigs + {len(reach26_29_nb6)} J-closed nb=6 sigs ({len(e2_26_nb6)}/28 empty-2: {' '.join(e2_26_nb6)})"
          f" + {len(reach26_c4)} J-closed 28p-C4 sigs (blocked masks: {' '.join(c4_26_bm)})")

    return {
        'min_nb_29': min_nb_29, 'min_lp_29': min_lp_29,
        'min_nb_28': min_nb_28, 'min_lp_28': min_lp_28,
        'min_nb_27': min_nb_27, 'min_lp_27': min_lp_27,
        'min_nb_26': min_nb_26,
        '29p11p_e3': len(e3_29p11p),
        '29p12p_e2': len(e2_29p12p), '29p12p_e2_list': sorted(fmt_mask(m) for m in e2_29p12p),
        '29p12p_nb6_ceil': len(e2_29p12p) * (15**6), '29p12p_nb5_sigs': len(nb5_lp12_29p),
        '28p6p_blk3': len(blk3_28p6p), '28p7p_hits': len(hit_28p7p),
        '28p8p_blk4': len(blk4_28p8p), '28p8p_blk4_from_c4': len(blk4_28p8p_from_c4),
        '28p8p_ceil': len(blk4_28p8p) * (15**4),
        '28p8p_closed_blk4': sorted(fmt_mask(m) for m in range(256) if bin(m).count('1') == 4 and m not in blk4_28p8p),
        '27p2p_blk1': len(blk1_27p2p), '27p3p_hits': len(hit_27p3p),
        '27p4p_blk2': len(blk2_27p4p_all),
        '27p4p_blk2_from_nb6': len(blk2_27p4p_from_29),
        '27p4p_blk2_from_c4': sorted(fmt_mask(m) for m in blk2_27p4p_from_c4),
        '27p4p_blk2_list': sorted(fmt_mask(m) for m in blk2_27p4p_all),
        '27p4p_closed_blk2': sorted(fmt_mask(m) for m in range(256) if bin(m).count('1') == 2 and m not in blk2_27p4p_all),
        '27p4p_ceil': len(blk2_27p4p_all) * (15**2),
        '26p0p_nb5_sigs': len(reach26_29_nb5),
        '26p0p_nb6_sigs': len(reach26_29_nb6),
        '26p0p_nb6_e2': e2_26_nb6,
        '26p0p_c4_sigs': len(reach26_c4),
        '26p0p_c4_bms': c4_26_bm,
    }

def main():
    raw_sigs, by_label = load_stage3_sigs()
    post122_29 = {s for s in raw_sigs if not (s[0] == 5 and s[1] == 10)}
    nb6_only_29 = {s for s in raw_sigs if s[0] >= 6}

    # P4-locked 29p signatures (from PRED_3C_UU & PRED_3E_UL: nb=5, lp=13, empty=afh -> bm=94)
    p4l_29_sigs = {
        s for lbl in ('PRED_3C_UU', 'PRED_3E_UL')
        for s in by_label[lbl]
        if s[0] == 5 and s[1] == 13 and ((~s[2]) & 0xFF) == ((1 << 0) | (1 << 5) | (1 << 7))
    }
    assert len(p4l_29_sigs) > 0
    oxp35_18_29_sigs = load_oxp35_18_parent_sigs()

    p4l_c4_ctr, p4l_c4_tot = load_p4l_c4_sigs()
    oxp35_c4_ctr, oxp35_c4_tot = load_oxp35_c4_sigs()
    all_c4_28 = set(p4l_c4_ctr.keys()) | set(oxp35_c4_ctr.keys())

    res_s3 = analyze_unified_regime("1. Stage 3 Baseline (Post-122 29p/10p)", post122_29, set())
    res_4a = analyze_unified_regime(
        "2. Stage 4A — PURE DEPTH 0 (ZERO 4th-Capture Pruning; nb>=6 + P4-locked + OXP35-18)",
        nb6_only_29 | p4l_29_sigs | oxp35_18_29_sigs,
        set(),
    )
    res_4b = analyze_unified_regime(
        "3. Stage 4B — GRAND SLAM (Depth 0 + Depth-1 P4-locked [89,035 C4] + Depth-1 OXP35-18 [63 C4])",
        nb6_only_29,
        all_c4_28,
    )

    # Hard Stage-4 assertions!
    assert res_4a['29p11p_e3'] == 0, "Stage 4A MUST close 29p/11p at Pure Depth 0!"
    assert res_4b['29p11p_e3'] == 0
    assert res_4b['28p6p_blk3'] == 0 and res_4b['28p7p_hits'] == 0
    assert res_4b['27p2p_blk1'] == 0 and res_4b['27p3p_hits'] == 0
    assert res_4b['28p8p_blk4_from_c4'] == 0
    assert res_4b['26p0p_nb5_sigs'] == 0

    out_path = STAGE4 / 'stage4_domino_summary.json'
    out_path.write_text(json.dumps({
        'stage3': res_s3,
        'stage4a_pure_depth0': res_4a,
        'stage4b_grand_slam': res_4b,
        'p4l_c4_total_caps': p4l_c4_tot,
        'oxp35_c4_total_caps': oxp35_c4_tot,
    }, indent=2) + '\n')
    print(f"\nWrote exact Stage-4 Domino summary to {out_path}!")

if __name__ == '__main__':
    main()
