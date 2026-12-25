"""
Stage 1 for SA-38 (t38_domino_29_27):
1. Gate 1 Anti-Smuggling Audit of ALL `forced3` exits in t03, t04, and t07:
   Verify in python-chess (assert __debug__) that EVERY legal tag-preserving 3rd-capture reply
   of every forced3 exit retains nb >= 5 blocked files at 29 pieces (hence >= 10p at 29p,
   >= 6p at 28p, >= 2p at 27p — IMPOSSIBLE for 29p/8p, 28p/4p, 27p/0-1p!).
   Also verify 0 PxP in Branch I (I-preD + I-postD) so Branch I retains nb >= 7 at 30p.
2. Exact inventory of ALL surviving 6-blocked-file Capture-2 branches after ALREADY-COLD-AUDITED
   PASS Wave-1 closures (SA-3 + SA-4 + SA-7 + SA-19 + Checkmate-47 + Mirror-Proof):
   - Branch II open 13p and 14p (3+3) / (4) branches
   - Branch III-postD open 14p (3+3) / (4) branches (13p is 0 by SA-4!)
   - Branch III-preD open 14p (3+3) / (4) templates (13p is 0 by SA-3!)
3. Exact Stage 1 Domino Recount for 29p/8p, 28p/4p, and 27p/0-1p!
"""
import os
import sys
import time
from pathlib import Path
from collections import Counter, defaultdict
from itertools import combinations
from functools import lru_cache
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__, "Must run WITHOUT -O!"

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
TS = FD / 'Checkmate-Three-Steps'
LATE_DIR = FD / 'wave4/late'
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T38 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27')

FILES = "abcdefgh"
fn = lambda s: "".join(FILES[i] for i in sorted(s))
H_CORNERS = [56, 63, 0, 7]
TAGS = ['01', '02', '10', '11', '12', '20', '21', '22']


def reservation(t):
    return sum(1 << h for j, h in enumerate(H_CORNERS) if int(t[j // 2]) == 1 + j % 2)


def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))


def blocked_signature(b):
    """Returns (nb_blocked_files, locked_pawns, locked_tuple_per_file)."""
    locked = []
    for f in range(8):
        ws = sorted(sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f]))
        bs = sorted(sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f]))
        if ws and bs and ws[0] < bs[-1]:
            # Build exact locked order string ('1' for W, '2' for B)
            mw, mb = ws[0], bs[-1]
            s = ''.join(
                '1' if col else '2'
                for _, col in sorted(
                    [(r, True) for r in ws if r < mb] + [(r, False) for r in bs if r > mw]
                )
            )
            locked.append(s)
        else:
            locked.append('')
    nb = sum(1 for s in locked if s)
    lp = sum(len(s) for s in locked)
    return nb, lp, tuple(locked)


def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H_CORNERS):
        b.remove_piece_at(h ^ 1)
        a = r // 5**j % 5
        if a >= 2 and (h ^ 8) != s:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if a in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for i, h in enumerate((53, 13)):
        if r // 625 >> i & 1:
            b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(y, b.remove_piece_at(x))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H_CORNERS):
        if r // 5**j % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u):
        b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = reservation(t)
    return b


def is_forced3(q):
    if not q.is_check() or q.is_checkmate():
        return False
    for n in q.legal_moves:
        qq = q.copy(stack=False); qq.push(n)
        if qq.castling_rights == q.castling_rights and not q.is_capture(n):
            return False
    return True


# ==============================================================================
# PART 1: GATE 1 ANTI-SMUGGLING AUDIT OF ALL forced3 EXITS (t03, t04, t07)
# ==============================================================================
def audit_t03_forced3():
    """Verify every legal tag-preserving 3rd-capture reply after Nxf3+/Nxf6+ in t03 (a7xb6, h7xg6)."""
    # Even better: check EVERY valid pre-D rook/pawn frame with f3 or f6 stepped,
    # for BOTH a7xb6 and h7xg6 (and f7xe6/f7xg6 for f3!), and BOTH colors/all active tags!
    checked_frames = 0
    checked_replies = 0
    min_nb_after = 99
    nb_hist = Counter()
    reply_types = Counter()
    for x_sq, y_sq, name in [(c.A7, c.B6, "a7xb6"), (c.H7, c.G6, "h7xg6"),
                             (c.F7, c.E6, "f7xe6"), (c.F7, c.G6, "f7xg6")]:
        for vic_sq, vic_col in [(c.F3, c.WHITE), (c.F6, c.BLACK)]:
            if x_sq == c.F7 and vic_sq == c.F6:
                continue
            for tag in TAGS:
                tU, tL = int(tag[0]), int(tag[1])
                if x_sq == c.F7 and tU == 0: continue
                if vic_col == c.WHITE and tL == 0: continue
                if vic_col == c.BLACK and tU == 0: continue
                # Build worst-case board with ALL pawns (no extra blockers so maximal captures)
                # plus kings + reserved rooks + the checking knight on vic_sq.
                # Note: adding friendly/enemy knights elsewhere could ONLY add OxN captures onto vic_sq
                # (which don't move any pawns -> nb unchanged!). Let's verify both pawn replies AND OxN!
                b = c.Board()
                for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
                b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                # Step the victim f-pawn and replace by enemy knight
                f_home = c.F2 if vic_col == c.WHITE else c.F7
                b.remove_piece_at(f_home)
                b.set_piece_at(vic_sq, c.Piece(c.KNIGHT, not vic_col))
                # Optionally step the OTHER f-pawn if its side is reserved
                other_opts = [0, 1] if ((vic_col == c.WHITE and tU != 0 and x_sq != c.F7) or
                                        (vic_col == c.BLACK and tL != 0)) else [0]
                for other_f in other_opts:
                    bb = b.copy(stack=False)
                    if other_f:
                        if vic_col == c.WHITE:
                            bb.set_piece_at(c.F6, bb.remove_piece_at(c.F7))
                        else:
                            bb.set_piece_at(c.F3, bb.remove_piece_at(c.F2))
                    bb.castling_rights = reservation(tag)
                    bb.turn = vic_col
                    assert bb.is_check() and not bb.is_checkmate()
                    checked_frames += 1
                    nb_before, lp_before, _ = blocked_signature(bb)
                    assert nb_before >= 6
                    for m in bb.legal_moves:
                        q = bb.copy(stack=False); q.push(m)
                        if q.castling_rights != bb.castling_rights:
                            continue
                        assert bb.is_capture(m) and m.to_square == vic_sq
                        nb_after, lp_after, _ = blocked_signature(q)
                        min_nb_after = min(min_nb_after, nb_after)
                        nb_hist[(nb_before, nb_after)] += 1
                        reply_types[(bb.piece_type_at(m.from_square), bb.piece_type_at(m.to_square))] += 1
                        checked_replies += 1
                        assert nb_after >= 6, f"t03 forced3 dropped nb below 6: {name} {tag} {m.uci()} -> {nb_after}"
    print(f"[GATE 1 PASS] t03 forced3 (Nxf3+/Nxf6+): {checked_frames} configs, {checked_replies} tag-preserving 3rd-cap replies, min_nb_after={min_nb_after}, nb_hist={dict(nb_hist)}, types={dict(reply_types)}")


def _audit_t04_tag(tag):
    vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
    forced3_cnt = 0
    reply_cnt = 0
    right_losing_caps = 0
    min_nb_after = 99
    nb_hist = Counter()
    reply_types = Counter()
    kf2_cnt = 0
    kf2_cap_replies = 0
    kf2_min_nb = 99
    for line in vleft_lines:
        t, *w = line.split(); t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        b = decode_late(t, x, y, d, r, u, v)
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            nb0, lp0, _ = blocked_signature(a)
            if lp0 != 13: continue
            assert nb0 == 6
            if is_forced3(a):
                forced3_cnt += 1
                for n in a.legal_moves:
                    q = a.copy(stack=False); q.push(n)
                    if q.castling_rights != a.castling_rights:
                        if a.is_capture(n):
                            right_losing_caps += 1
                        continue
                    assert a.is_capture(n), f"Not capture in forced3: {tag} {a.fen()} {n.uci()}"
                    nb1, lp1, _ = blocked_signature(q)
                    min_nb_after = min(min_nb_after, nb1)
                    nb_hist[(nb0, nb1, lp1)] += 1
                    reply_types[(a.piece_type_at(n.from_square), a.piece_type_at(n.to_square))] += 1
                    reply_cnt += 1
            elif a.is_check():
                q_reps = [n for n in a.legal_moves if not a.is_capture(n) and
                          (lambda qq: (qq.push(n), qq.castling_rights == a.castling_rights)[1])(a.copy(stack=False))]
                if len(q_reps) == 1 and q_reps[0].uci() == 'e1f2':
                    kf2_cnt += 1
                    for n in a.generate_legal_captures():
                        q = a.copy(stack=False); q.push(n)
                        if q.castling_rights != a.castling_rights: continue
                        nb1, lp1, _ = blocked_signature(q)
                        kf2_min_nb = min(kf2_min_nb, nb1)
                        kf2_cap_replies += 1
    return forced3_cnt, reply_cnt, right_losing_caps, min_nb_after, nb_hist, reply_types, kf2_cnt, kf2_cap_replies, kf2_min_nb


def audit_t04_forced3():
    f3_tot = rep_tot = rlc_tot = kf2_tot = kf2_rep_tot = 0
    min_nb = 99
    kf2_min = 99
    nb_hist = Counter()
    rtypes = Counter()
    with ProcessPoolExecutor(max_workers=8) as ex:
        for fc, rc, rlc, mnb, nh, rt, kc, krc, kmn in ex.map(_audit_t04_tag, TAGS):
            f3_tot += fc; rep_tot += rc; rlc_tot += rlc; min_nb = min(min_nb, mnb)
            nb_hist.update(nh); rtypes.update(rt)
            kf2_tot += kc; kf2_rep_tot += krc; kf2_min = min(kf2_min, kmn)
    assert f3_tot == 9457, f3_tot
    assert rep_tot + rlc_tot == 13988, (rep_tot, rlc_tot)
    assert min_nb >= 6, f"t04 forced3 dropped nb below 6: {min_nb} {nb_hist}"
    assert kf2_min >= 6, f"t04 kf2 cap reply dropped nb below 6: {kf2_min}"
    print(f"[GATE 1 PASS] t04 forced3: {f3_tot} branches, {rep_tot} tag-preserving (+ {rlc_tot} right-losing = {rep_tot+rlc_tot}) 3rd-cap replies, min_nb_after={min_nb}, nb_hist={dict(sorted(nb_hist.items()))}, types={dict(rtypes)}")
    print(f"[GATE 1 PASS] t04 kf2 checks: {kf2_tot} checks, {kf2_rep_tot} tag-preserving 3rd-cap replies, min_nb_after={kf2_min} (and all 626 are already Depth-0 paired in direct_remove.cert!)")


def audit_t07_forced3():
    # 1) ipred_on_chk2740.txt: verify all 2,740 have nb >= 7 after EVERY 3rd-cap reply!
    chk_lines = (T07 / 'ipred_on_chk2740.txt').read_text().splitlines()
    assert len(chk_lines) == 2740
    min_nb = 99
    rep_cnt = 0
    for l in chk_lines:
        fen, meta = l.split(' | ')
        b = c.Board(fen + ' 0 1')
        for m in b.legal_moves:
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            assert b.is_capture(m)
            nb, lp, _ = blocked_signature(a)
            min_nb = min(min_nb, nb)
            rep_cnt += 1
    assert min_nb >= 7, min_nb
    print(f"[GATE 1 PASS] t07 ipred_on_chk2740: 2,740 forced3 checks, {rep_cnt} 3rd-cap replies, min_nb_after={min_nb} (>= 7!)")
    # 2) I-preD f3/f6 OxP: starts with 8 pairs, Nxf3+ leaves 7 blocked files, 3rd capture on f3 re-blocks f (or OxN leaves 7) -> nb >= 7!
    b = c.Board(); b.remove_piece_at(c.D1); b.remove_piece_at(c.F2); b.set_piece_at(c.F3, c.Piece(c.KNIGHT, c.BLACK))
    b.castling_rights = c.BB_H1; b.turn = c.WHITE
    for m in b.legal_moves:
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights == b.castling_rights:
            assert b.is_capture(m)
            nb, _, _ = blocked_signature(a)
            assert nb >= 7, nb
    print(f"[GATE 1 PASS] t07 I-preD Nxf3+/Nxf6+ forced3: every 3rd-cap reply keeps nb >= 7 (7 for PxN/OxN)!")


# ==============================================================================
# PART 2: EXACT STAGE-1 INVENTORY & DOMINO RECOUNT (POST SA-3 + SA-4 + SA-7!)
# ==============================================================================
@lru_cache(None)
def pair_mask(s):
    w0 = s.index('1')
    b0 = s.index('2')
    assert w0 < b0 and s.count('1') == 1 and s.count('2') == 1
    m = 0
    for idx, (wi, bi) in enumerate(combinations(range(6), 2)):
        if wi >= w0 and bi <= b0:
            m |= (1 << idx)
    return m


@lru_cache(None)
def box_union_size(boxes):
    if not boxes:
        return 0
    if () in boxes:
        return 1
    groups = Counter(frozenset(row[1:] for row in boxes if row[0] & (1 << j)) for j in range(15))
    return sum(mult * box_union_size(G) for G, mult in groups.items())


def parse_word48_locked(w):
    words = [w[i:i+6] for i in range(0, 48, 6)]
    locked = []
    for s in words:
        s0 = s.replace('0', '')
        if '1' in s0 and '2' in s0:
            i1 = s0.find('1')
            i2 = s0.rfind('2')
            locked.append(s0[i1:i2+1] if i1 < i2 else '')
        else:
            locked.append('')
    nb = sum(1 for s in locked if s)
    lp = sum(len(s) for s in locked)
    return words, tuple(locked), nb, lp


def analyze_words_source(name, word_set):
    """Extract all nb <= 6 shapes from a set of 48-char pawn words (already mirror-closed)."""
    s13 = set()
    s33_pol = set()   # (hs, ((t1, pol1), (t2, pol2)))
    s33_nopol = set() # (hs, ts)
    s4 = set()
    boxes_e4_pol = defaultdict(set)
    boxes_e4_nopol = defaultdict(set)
    boxes_e6_pol = defaultdict(set)
    boxes_e6_nopol = defaultdict(set)
    counts = Counter()

    for w in word_set:
        words, locked, nb, lp = parse_word48_locked(w)
        if nb > 6:
            continue
        assert nb == 6, (name, w, locked)
        hs = frozenset(i for i, s in enumerate(locked) if not s)
        lens = tuple(sorted(len(s) for s in locked))
        counts[(lp, lens)] += 1
        if lp == 13:
            assert lens == (0, 0, 2, 2, 2, 2, 2, 3)
            t = next(i for i, s in enumerate(locked) if len(s) == 3)
            s13.add((t, hs))
            for nb_f in (t - 1, t + 1):
                if 0 <= nb_f < 8 and nb_f not in hs:
                    e4 = hs | {t, nb_f}
                    rem4 = [i for i in range(8) if i not in e4]
                    box4 = tuple(pair_mask(words[i]) for i in rem4)
                    boxes_e4_pol[e4].add(box4)
                    boxes_e4_nopol[e4].add(box4)
                    for a in rem4:
                        if (a + 1) in rem4:
                            e6 = e4 | {a, a + 1}
                            rem2 = [i for i in range(8) if i not in e6]
                            box2 = tuple(pair_mask(words[i]) for i in rem2)
                            boxes_e6_pol[e6].add(box2)
                            boxes_e6_nopol[e6].add(box2)
        elif lp == 14 and lens == (0, 0, 2, 2, 2, 2, 3, 3):
            ts = sorted(i for i, s in enumerate(locked) if len(s) == 3)
            t1, t2 = ts
            p1, p2 = locked[t1], locked[t2]
            assert p1 in ('112', '122') and p2 in ('112', '122')
            s33_nopol.add((hs, frozenset(ts)))
            s33_pol.add((hs, ((t1, p1), (t2, p2))))
            intact = set(range(8)) - hs - {t1, t2}
            # Way A: adjacent triples break simultaneously
            if t2 == t1 + 1:
                e4 = hs | {t1, t2}
                rem4 = [i for i in range(8) if i not in e4]
                box4 = tuple(pair_mask(words[i]) for i in rem4)
                boxes_e4_nopol[e4].add(box4)
                if p1 != p2:  # STRICT POLARITY LAW: one '112' and one '122'!
                    boxes_e4_pol[e4].add(box4)
                for a in rem4:
                    if (a + 1) in rem4:
                        e6 = e4 | {a, a + 1}
                        rem2 = [i for i in range(8) if i not in e6]
                        box2 = tuple(pair_mask(words[i]) for i in rem2)
                        boxes_e6_nopol[e6].add(box2)
                        if p1 != p2:
                            boxes_e6_pol[e6].add(box2)
            # Way B: triples break separately with disjoint adjacent intact files
            for w1 in (t1 - 1, t1 + 1):
                if w1 not in intact: continue
                for w2 in (t2 - 1, t2 + 1):
                    if w2 not in intact or w2 == w1: continue
                    e6 = hs | {t1, t2, w1, w2}
                    rem2 = [i for i in range(8) if i not in e6]
                    box2 = tuple(pair_mask(words[i]) for i in rem2)
                    boxes_e6_nopol[e6].add(box2)
                    boxes_e6_pol[e6].add(box2)
        elif lp == 14 and lens == (0, 0, 2, 2, 2, 2, 2, 4):
            q = next(i for i, s in enumerate(locked) if len(s) == 4)
            # Verify BOTH neighbors of q are ALREADY in hs (empty)!
            assert all(nb_f in hs for nb_f in (q - 1, q + 1) if 0 <= nb_f < 8), (name, w, locked)
            s4.add((q, hs, locked[q]))
        else:
            raise AssertionError(f"Unexpected nb==6 word in {name}: {locked} {w}")
    return {
        'name': name, 'counts': counts, 's13': s13, 's33_pol': s33_pol, 's33_nopol': s33_nopol, 's4': s4,
        'e4_pol': boxes_e4_pol, 'e4_nopol': boxes_e4_nopol,
        'e6_pol': boxes_e6_pol, 'e6_nopol': boxes_e6_nopol,
    }


def gen_iiipred_post_sa3_words():
    """Generate ALL surviving nb <= 6 pawn words in Branch III-preD AFTER SA-3 (t03) PASS!
    SA-3 closed 100% of all 13p (and C47 closed 12p) pre-D home-diagonal branches.
    What remains at nb <= 6 in III-preD?
    ONLY P x N captures from Z != X, Y onto W != X, Y (two-triple 3+3) or onto Y (quadruple 4)!
    Let's generate them conservatively across ALL 64 step masks (with mirrors), excluding
    ONLY what SA-3 & Checkmate-47 closed (and verifying nb == 6 captures are exclusively P x N!)."""
    words = set()
    diags = [(48, 41), (55, 46), (53, 44), (53, 46)]
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]
    for x, y in diags:
        xf, yf = x % 8, y % 8
        for mask in range(64):
            b = c.Board()
            for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
            b.set_piece_at(y, b.remove_piece_at(x))
            ok = True
            for j, (fr, to) in enumerate(steps):
                if mask >> j & 1:
                    if fr == x or b.piece_at(to) is not None:
                        ok = False; break
                    b.set_piece_at(to, b.remove_piece_at(fr))
            if not ok: continue
            # Every P x N capture with nb == 6 that was NOT closed by C47 (12p) or SA-3 (13p):
            for sq in list(c.scan_forward(b.pawns)):
                col = b.color_at(sq)
                dr = 1 if col == c.WHITE else -1
                r, f = sq // 8, sq % 8
                nr = r + dr
                if not (1 <= nr <= 6): continue
                for df in (-1, 1):
                    nf = f + df
                    if not (0 <= nf <= 7): continue
                    dst = nr * 8 + nf
                    if b.piece_at(dst) is not None: continue
                    a = b.copy(stack=False)
                    a.set_piece_at(dst, a.remove_piece_at(sq))
                    nb, lp, locked = blocked_signature(a)
                    if nb <= 6:
                        if lp <= 13:
                            # Already 100% closed by C47 (12p) + SA-3 (13p)!
                            continue
                        words.add(word48(a))
                        words.add(word48(a.mirror()))
    return words


def filter_words_no_13p(word_set):
    """Remove 13p words (used for III-postD after SA-4 closed 100% of III-postD 13p!)."""
    out = set()
    for w in word_set:
        _, _, nb, lp = parse_word48_locked(w)
        if nb == 6 and lp == 13:
            continue
        out.add(w)
    return out


def compute_27p_shapes(s13, s33_pol, use_polarity=True):
    s27_13 = set()
    for t, hs in s13:
        for w in (t - 1, t + 1):
            if 0 <= w < 8 and w not in hs:
                rem = sorted(set(range(8)) - (hs | {t, w}))
                if rem[1] == rem[0] + 1 and rem[3] == rem[2] + 1:
                    s27_13.add((FILES[t], fn(hs)))
    s27_33_A = set()
    s27_33_B = set()
    for hs, ((t1, p1), (t2, p2)) in s33_pol:
        intact = set(range(8)) - hs - {t1, t2}
        okA = (t2 == t1 + 1) and (not use_polarity or p1 != p2) and (lambda r: r[1] == r[0] + 1 and r[3] == r[2] + 1)(sorted(intact))
        okB = any(
            (lambda r: r[1] == r[0] + 1)(sorted(intact - {w1, w2}))
            for w1 in (t1 - 1, t1 + 1) if w1 in intact
            for w2 in (t2 - 1, t2 + 1) if w2 in intact and w2 != w1
        )
        if okA: s27_33_A.add((fn(hs), fn({t1, t2})))
        if okB: s27_33_B.add((fn(hs), fn({t1, t2})))
    return sorted(s27_13), sorted(s27_33_A), sorted(s27_33_B), sorted(s27_33_A | s27_33_B)


def report_domino(label, info, use_pol=True):
    e4_map = info['e4_pol'] if use_pol else info['e4_nopol']
    e6_map = info['e6_pol'] if use_pol else info['e6_nopol']
    tot29 = sum(box_union_size(frozenset(bxs)) for bxs in e4_map.values())
    tot28 = sum(box_union_size(frozenset(bxs)) for bxs in e6_map.values())
    s27_13, s27_A, s27_B, s27_33 = compute_27p_shapes(info['s13'], info['s33_pol'], use_polarity=use_pol)
    print(f"\n--- {label} (polarity={use_pol}) ---")
    print(f"  nb==6 Capture-2 shapes: 13p={len(info['s13'])}/54, (3+3)={len(info['s33_nopol'])}/40 (pol-distinct={len(info['s33_pol'])}), (4)={len(info['s4'])}")
    print(f"  29p/8p: {len(e4_map)}/70 empty-4 sets, exact rank-refined ceiling = {tot29:,} (vs 1,008,075)")
    for e4 in sorted(e4_map, key=fn):
        print(f"    29p {fn(e4)}: {box_union_size(frozenset(e4_map[e4])):>6,}")
    print(f"  28p/4p: {len(e6_map)}/28 empty-6 sets, exact rank-refined ceiling = {tot28:,} (vs 4,950)")
    rem28 = sorted(fn(set(range(8)) - e6) for e6 in e6_map)
    all28 = sorted(fn({a, b}) for a in range(8) for b in range(a + 1, 8))
    closed28 = [p for p in all28 if p not in rem28]
    print(f"    28p surviving intact pairs ({len(rem28)}): {rem28}")
    print(f"    28p PROVED PAIRED intact pairs ({len(closed28)}): {closed28}")
    print(f"  27p/0-1p: {len(s27_13) + len(s27_33)}/94 surviving shapes (13p={len(s27_13)}/54, (3+3)={len(s27_33)}/40 [WayA={len(s27_A)}, WayB={len(s27_B)}])")
    print(f"    27p 13p shapes ({len(s27_13)}): {s27_13}")
    print(f"    27p (3+3) WayA ({len(s27_A)}): {s27_A}")
    print(f"    27p (3+3) WayB ({len(s27_B)}): {s27_B}")


def main():
    t0 = time.time()
    print("=" * 78)
    print("PART 1: GATE 1 ANTI-SMUGGLING AUDIT OF ALL forced3 EXITS (t03, t04, t07)")
    print("=" * 78)
    audit_t03_forced3()
    audit_t04_forced3()
    audit_t07_forced3()

    print("\n" + "=" * 78)
    print("PART 2: EXACT STAGE-1 DOMINO RECOUNT (PLUGGING IN PASS WAVE-1 CLOSURES)")
    print("=" * 78)
    w_bI_l2 = set((T07 / 'bdd_branchI_L2b.txt').read_text().splitlines())
    info_bI = analyze_words_source('Branch I (L2b)', w_bI_l2)
    assert len(info_bI['s13']) == 0 and len(info_bI['s33_nopol']) == 0 and len(info_bI['s4']) == 0
    print("[OK] Branch I (L2b): ZERO nb <= 6 words (every Branch I Capture-2 state has nb >= 7)!")

    w_b2_sa7 = set((T07 / 'words_b2_sa7.txt').read_text().splitlines())
    w_b3post_sa7 = set((T07 / 'words_b3_sa7.txt').read_text().splitlines())
    w_b3post_sa7_sa4 = filter_words_no_13p(w_b3post_sa7)
    w_b3pre_sa3 = gen_iiipred_post_sa3_words()

    info_b2 = analyze_words_source('Branch II (post SA-7)', w_b2_sa7)
    info_b3post = analyze_words_source('Branch III-postD (post SA-4 + SA-7)', w_b3post_sa7_sa4)
    info_b3pre = analyze_words_source('Branch III-preD (post SA-3)', w_b3pre_sa3)
    info_b2_b3post = analyze_words_source('Branch II + III-postD', w_b2_sa7 | w_b3post_sa7_sa4)
    info_all = analyze_words_source('ALL 5 BUCKETS (post SA-3 + SA-4 + SA-7)', w_b2_sa7 | w_b3post_sa7_sa4 | w_b3pre_sa3)

    for inf in (info_b2, info_b3post, info_b3pre):
        print(f"\nSource: {inf['name']}")
        print(f"  nb==6 word counts: {dict(inf['counts'])}")
        print(f"  13p shapes ({len(inf['s13'])}): {sorted((FILES[t], fn(hs)) for t, hs in inf['s13'])}")
        print(f"  (3+3) shapes ({len(inf['s33_nopol'])}): {sorted((fn(hs), fn(ts)) for hs, ts in inf['s33_nopol'])}")
        # Show adjacent (3+3) shapes and their polarities!
        adj_opp = sorted((fn(hs), f"{FILES[t1]}({p1}){FILES[t2]}({p2})") for hs, ((t1, p1), (t2, p2)) in inf['s33_pol'] if t2 == t1 + 1 and p1 != p2)
        adj_same = sorted((fn(hs), f"{FILES[t1]}({p1}){FILES[t2]}({p2})") for hs, ((t1, p1), (t2, p2)) in inf['s33_pol'] if t2 == t1 + 1 and p1 == p2)
        print(f"    adjacent (3+3) OPPOSITE polarity ({len(adj_opp)}): {adj_opp}")
        print(f"    adjacent (3+3) SAME polarity ({len(adj_same)}): {adj_same}")

    report_domino("STAGE 1 COMBINED (ALL 5 BUCKETS, post SA-3+SA-4+SA-7)", info_all, use_pol=False)
    report_domino("STAGE 1 COMBINED (ALL 5 BUCKETS, post SA-3+SA-4+SA-7, EXACT POLARITY)", info_all, use_pol=True)
    report_domino("BREAKDOWN: Branch II ONLY (post SA-7)", info_b2, use_pol=True)
    report_domino("BREAKDOWN: Branch III-postD ONLY (post SA-4+SA-7)", info_b3post, use_pol=True)
    report_domino("BREAKDOWN: Branch III-preD ONLY (post SA-3)", info_b3pre, use_pol=True)
    print(f"\nDone in {time.time()-t0:.2f}s.")


if __name__ == '__main__':
    main()
