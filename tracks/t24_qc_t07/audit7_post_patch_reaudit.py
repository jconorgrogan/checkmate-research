"""SA-24 Post-Patch Independent Re-Audit (audit7):
1. Independently verify ALL 151 witnesses in regenerated i_postd_599_s5.cert against exact
   s5/plus.cpp:32-34, 52-59, 112-113, 267-279 domain + miss list (must be 151/151 valid, 0 invalid!).
2. Independently verify ALL 6 rebuilt .tdd files in tracks/t07_30p_14to16/ via base-2^80 polynomial
   recount and compare byte-exact counts against SA-24's independent audit4 builds!
3. Independently verify bdd_branchI_L2b.txt & bdd_L2b_sa7_full.txt include ALL 448 open I-postD PxN
   pawn words (including the 48 words from the 168 removed bogus certs) AND bdd_L1_all.txt includes
   all 330 previously-missing w5ucorner/w5c3/wave4/bishop words!
4. Scan t07_30p_14to16.md for ANY leftover stale pre-patch numbers!
"""
import sys
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T24 = Path('/Users/computer/checkmate-work/tracks/t24_qc_t07')
RPT = Path('/Users/computer/checkmate-work/reports/t07_30p_14to16.md')
S5_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/s5')
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

H = [56, 63, 0, 7]
P5 = [1, 5, 25, 125]

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def recount_tdd(path):
    with path.open() as f:
        n_vars, nodes, n_roots = map(int, next(f).split())
        assert n_vars == 48 and n_roots == 1
        values = [0, 1]
        depth = [48, 48]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
        *_, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
    val = values[root]
    hist = [(val >> (80 * p)) & ((1 << 80) - 1) for p in range(17)]
    assert (val >> (80 * 17)) == 0
    return nodes, sum(hist), hist

print("=== 1. VERIFY REGENERATED i_postd_599_s5.cert (EXACT s5/plus.cpp DOMAIN) ===")
miss_cache = {}
cert_lines = (T07 / 'i_postd_599_s5.cert').read_text().splitlines()
assert len(cert_lines) == 151, f"Expected 151 cert lines, got {len(cert_lines)}"
solved_fens = set()
by_det = Counter()
for l in cert_lines:
    fen, meta, sline, mvs = l.split(' | ')
    tag, det = meta.split()
    st, sd, sr, su, sv = sline.split()
    sd, sr, su, sv = map(int, (sd, sr, su, sv))
    assert st == tag
    Q = (st[0] == 'Q')
    t0, t1 = int(st[1]), int(st[2])
    tt = int(sd < 32)
    s = (8 if tt else 48) + sd % 8
    assert 16 <= sd < 48
    assert not ((s % 8 in (0, 7) or (s % 8 == 5 and (t1 if tt else t0))) and abs(sd - s) == 8)
    assert 0 <= sr < 5000 and (sr < 2500 or (Q and t1 == 0))
    for j in range(4):
        dig = (sr // P5[j]) % 5
        if (t0 if j < 2 else t1) == (j % 2 + 1):
            assert dig in (0, 2)
        if (H[j] ^ 8) == s:
            assert dig >= 2, f"STILL VIOLATES plus.cpp:56! {sline}"
    for j in (0, 1):
        if ((sr // 625) >> j) & 1:
            assert (t1 if j else t0) and s != (13 if j else 53)
    double = (abs(sd - s) == 16)
    split = double and (s % 8 in (0, 7) or (s % 8 == 5 and (t1 if tt else t0)))
    req_mask = (0 if split else (1 << s)) | ((1 << ((s + sd) // 2)) if double else 0)
    assert ((su | sv) & req_mask) == 0 and (su & sv) == 0 and su.bit_count() == 2 and sv.bit_count() == 2
    if (st, sd) not in miss_cache:
        ml = (S5_DIR / f"{st}.{sd}.out").read_text().splitlines()
        assert len(ml) < 10000
        miss_cache[(st, sd)] = {tuple(map(int, x.split()[2:])) for x in ml}
    assert (sr, su, sv) not in miss_cache[(st, sd)], f"IN MISS SET! {sline}"
    sb = parse5(sline)
    assert not sb.is_check() and not sb.was_into_check() and not sb.has_legal_en_passant()
    cur = sb.copy(stack=False)
    for uci in mvs.split():
        m = c.Move.from_uci(uci)
        assert cur.is_legal(m)
        cur.push(m)
    tar = c.Board(fen + ' 0 1')
    assert cur.board_fen() == tar.board_fen() and cur.turn == tar.turn and cur.castling_rights == tar.castling_rights and not cur.has_legal_en_passant()
    solved_fens.add(fen)
    by_det[det] += 1

assert by_det == {'NxP': 63, 'NxR': 28, 'PxN': 60}
print(f"PASS: 151/151 witnesses in i_postd_599_s5.cert verified under exact s5/plus.cpp domain! {dict(by_det)}")

print("\n=== 2. VERIFY ALL 6 REBUILT .tdd FILES & WORD COMPLETENESS ===")
expected_tdd = {
    'bdd_L1_all':          (355022919811, {13: 1498590000, 14: 26977843336, 15: 145345689600, 16: 181200796875}),
    'bdd_L2a_sa7_cons':    (267227015625, {13:  455625000, 14:  9901406250, 15:  75669187500, 16: 181200796875}),
    'bdd_L2b_sa7_full':    (267227015625, {13:  455625000, 14:  9901406250, 15:  75669187500, 16: 181200796875}),
    'bdd_branchI_L1':      ( 64878518730, {13:          0, 14:  1365190005, 15:  22677938100, 16:  40835390625}),
    'bdd_branchI_L2b':     ( 47214140625, {13:          0, 14:           0, 15:   6378750000, 16:  40835390625}),
    'bdd_branchII_III_L2': (252615375000, {13:  455625000, 14:  9901406250, 15:  73947937500, 16: 168310406250}),
}
for name, (exp_tot, exp_h) in expected_tdd.items():
    nodes, total, hist = recount_tdd(T07 / f"{name}.tdd")
    assert total == exp_tot, (name, total, exp_tot)
    assert all(hist[p] == 0 for p in range(13))
    for p, ev in exp_h.items():
        assert hist[p] == ev, (name, p, hist[p], ev)
    print(f"  PASS {name:20s}: nodes={nodes:5d} total={total:15,d}")

# Check ALL 448 open PxN words are inside bdd_branchI_L2b.txt & bdd_L2b_sa7_full.txt!
open_pxn_words = set()
open_cnt = 0
for l in (T07 / 'i_postd_small.txt').read_text().splitlines():
    fk = l.split(' | ')[0]
    if fk not in solved_fens:
        open_cnt += 1
        b = c.Board(fk + ' 0 1')
        open_pxn_words.add(word48(b))
        open_pxn_words.add(word48(b.mirror()))
assert open_cnt == 448
bI_L2b_words = set((T07 / 'bdd_branchI_L2b.txt').read_text().splitlines())
L2b_words = set((T07 / 'bdd_L2b_sa7_full.txt').read_text().splitlines())
assert open_pxn_words <= bI_L2b_words, f"Missing open PxN words in branchI_L2b: {len(open_pxn_words - bI_L2b_words)}"
assert open_pxn_words <= L2b_words, f"Missing open PxN words in L2b: {len(open_pxn_words - L2b_words)}"
# Compare bdd_L1_all.txt against our independent fixed_L1_all.txt from audit4!
our_L1 = set((T24 / 'fixed_L1_all.txt').read_text().splitlines())
sa7_L1 = set((T07 / 'bdd_L1_all.txt').read_text().splitlines())
assert our_L1 == sa7_L1, f"L1 word diff: only_ours={len(our_L1 - sa7_L1)}, only_sa7={len(sa7_L1 - our_L1)}"
our_bI_L1 = set((T24 / 'fixed_branchI_L1.txt').read_text().splitlines())
sa7_bI_L1 = set((T07 / 'bdd_branchI_L1.txt').read_text().splitlines())
assert our_bI_L1 == sa7_bI_L1, f"branchI_L1 word diff: only_ours={len(our_bI_L1 - sa7_bI_L1)}, only_sa7={len(sa7_bI_L1 - our_bI_L1)}"
print(f"PASS: ALL 448 open PxN words present in L2b; exact word-set equality on L1 ({len(sa7_L1):,d}) & branchI_L1 ({len(sa7_bI_L1):,d})!")

print("\n=== 3. SCAN t07_30p_14to16.md FOR STALE PRE-PATCH NUMBERS ===")
rpt_txt = RPT.read_text()
stale_tokens = [
    '292,090', '99.790', '616', '280', '319', '1,229', '38,462', '98.42',
    '14,083', '96.54%', '355,004,483,555', '355.00', '1,365,160,365',
    '26,977,815,680', '145,327,281,000', '22.65B', '3 symmetric', '9 symm', '37 other',
    '392,375',
]
found_stale = []
for tok in stale_tokens:
    if tok in rpt_txt:
        # Show line numbers
        lns = [i + 1 for i, ln in enumerate(rpt_txt.splitlines()) if tok in ln]
        found_stale.append((tok, lns))
print(f"Stale tokens found: {found_stale}")
assert len(found_stale) == 0, f"FOUND STALE NUMBERS IN REPORT: {found_stale}"
print("PASS: ZERO stale pre-patch numbers in t07_30p_14to16.md!")
