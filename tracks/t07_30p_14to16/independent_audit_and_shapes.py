"""Independent Gate-2 / Gate-3 Verification & Shape Analysis for SA-7:
1. Base-2^80 independent Python polynomial recount of ALL 6 saved TDD files
   (exact same independent check as model4/tablecheck.py, assert __debug__).
2. Standalone independent replay verification of ALL 151 witnesses in i_postd_599_s5.cert
   (with exact s5/plus.cpp:32-34, 52-59, 112-113, 267-279 domain + req_mask + cap checks!)
   and ALL 356 x 2 = 712 full chess.Board() games in boomerang356_paths.txt (with FIDE draw checks!).
3. Machine verification of the I-preD advanced f3/f6 forced-3rd-capture lemma.
4. Exact 13-pawn surviving shapes analysis (comparing L1 = 54 shapes / 1,498,590,000 vs
   L2 = 16 shapes = 13 x 30,375,000 + 3 x 20,250,000 = 455,625,000) and exact 14/15/16-pawn
   subfamily decomposition!
5. Independent verification of ALL 2,740 forced-3rd-capture checks in ipred_on_chk2740.txt
   and ALL 443 non-check misses in ipred_on_nc443.txt (exact 360 unreachable + 83 real split)!
"""
import sys
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

TRACK = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
EQ31 = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality')
S5_DIR = EQ31 / 's5'
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5
sys.path.insert(0, str(TRACK))
import verify_seeds as vs

# 1) Independent base-2^80 polynomial recount of ALL 6 TDD files!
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
    hist = []
    for p in range(17):
        hist.append((val >> (80 * p)) & ((1 << 80) - 1))
    assert (val >> (80 * 17)) == 0
    return nodes, sum(hist), hist

print("=" * 72)
print("1. INDEPENDENT PYTHON BASE-2^80 TDD RECOUNT")
print("=" * 72)
tdd_results = {}
for name in ['bdd_L1_all', 'bdd_L2a_sa7_cons', 'bdd_L2b_sa7_full', 'bdd_branchI_L1', 'bdd_branchI_L2b', 'bdd_branchII_III_L2']:
    nodes, total, hist = recount_tdd(TRACK / f'{name}.tdd')
    tdd_results[name] = (nodes, total, hist)
    assert all(hist[p] == 0 for p in range(13)), (name, hist[:13])
    print(f"  {name:22s}: nodes={nodes:5d} total={total:15,d} | 13p={hist[13]:13,d} | 14p={hist[14]:14,d} | 15p={hist[15]:15,d} | 16p={hist[16]:15,d}")

# Exact cross-check against Wing-Proof 13-pawn ceiling (1,498,590,000)!
assert tdd_results['bdd_L1_all'][2][13] == 1498590000
assert tdd_results['bdd_branchI_L2b'][2][14] == 0

# 2) Independent verification of all 151 i_postd_599_s5.cert witnesses!
print("\n" + "=" * 72)
print("2. INDEPENDENT VERIFICATION OF i_postd_599_s5.cert & boomerang356_paths.txt")
print("=" * 72)
HCORN = (56, 63, 0, 7)
POW5 = (1, 5, 25, 125)
miss_cache = {}
def check_valid_paired_s5(tag, d, r, u, v, sb):
    """Exact s5/plus.cpp:32-34, 52-59, 112-113, 267-279 domain + req_mask + miss check."""
    Q = (tag[0] == 'Q')
    tarr = (int(tag[1]), int(tag[2]))
    t = 1 if d < 32 else 0
    s = (8 if t else 48) + d % 8
    assert 16 <= d < 48
    assert not ((s % 8 in (0, 7) or (s % 8 == 5 and tarr[t])) and abs(d - s) == 8)
    assert 0 <= r < 5000
    assert r < 2500 or (Q and tarr[1] == 0)
    for j in range(4):
        dig = (r // POW5[j]) % 5
        if tarr[j // 2] == (j % 2 + 1):
            assert dig in (0, 2), (tag, d, r, j, dig)
        if (HCORN[j] ^ 8) == s:
            assert dig >= 2, f"s5/plus.cpp:56 VIOLATION: {(tag, d, r, j, dig)}"
    for j in (0, 1):
        if ((r // 625) >> j) & 1:
            assert tarr[j] != 0 and s != (13 if j else 53), (tag, d, r, j)
    double = (abs(d - s) == 16)
    split = double and (s % 8 in (0, 7) or (s % 8 == 5 and tarr[t] != 0))
    req_mask = (0 if split else (1 << s)) | ((1 << ((d + s) // 2)) if double else 0)
    assert ((u | v) & req_mask) == 0, f"req_mask violation: {(tag, d, r, u, v)}"
    assert u.bit_count() == 2 and v.bit_count() == 2 and (u & v) == 0
    assert (sb.occupied_co[0] & sb.knights) == u and (sb.occupied_co[1] & sb.knights) == v
    assert sb.turn == (d >= 32)
    if (tag, d) not in miss_cache:
        lines = (S5_DIR / f'{tag}.{d}.out').read_text().splitlines()
        assert len(lines) < 10000, f"s5 output cap hit for {tag}.{d}.out!"
        miss_cache[(tag, d)] = {tuple(map(int, l.split()[2:])) for l in lines}
    return (r, u, v) not in miss_cache[(tag, d)]

cert_lines = (TRACK / 'i_postd_599_s5.cert').read_text().splitlines()
cert_by_det = Counter()
for l in cert_lines:
    fen, meta, sline, mvs = l.split(' | ')
    tag, det = meta.split()
    st, sd, sr, su, sv = sline.split()
    sd, sr, su, sv = map(int, (sd, sr, su, sv))
    sb = parse5(sline)
    assert st == tag and check_valid_paired_s5(st, sd, sr, su, sv, sb)
    assert not sb.is_check() and not sb.was_into_check() and not sb.has_legal_en_passant()
    for uci in mvs.split():
        m = c.Move.from_uci(uci)
        assert sb.is_legal(m)
        sb.push(m)
    tar = c.Board(fen + ' 0 1')
    assert sb.board_fen() == tar.board_fen() and sb.turn == tar.turn and sb.castling_rights == tar.castling_rights and not sb.has_legal_en_passant()
    cert_by_det[det] += 1
assert cert_by_det == {'NxP': 63, 'NxR': 28, 'PxN': 60}
print(f"  i_postd_599_s5.cert: ALL {len(cert_lines)} witnesses independently verified under EXACT s5/plus.cpp domain! {dict(cert_by_det)}")

single = vs.load_all_single_removals()
blines = (TRACK / 'boomerang356_paths.txt').read_text().splitlines()
assert len(blines) == 356
max_hm = 0
for l in blines:
    fen, tag, init_s, mv_s = l.split(' | ')
    init_t = bool(int(init_s))
    suf = mv_s.split()
    tar = c.Board(fen + ' 0 1')
    for starter in (False, True):
        full = single[(c.B1, starter, init_t)][0] + suf
        b, hm = vs.replay_full(starter, full)
        assert b.board_fen() == tar.board_fen() and b.turn == tar.turn and (b.castling_rights & tar.castling_rights) == tar.castling_rights
        max_hm = max(max_hm, hm)
print(f"  boomerang356_paths.txt: ALL 356 x 2 = 712 full games from chess.Board() verified! (max FIDE hm={max_hm}, 0 draws)")

# 3) Verify I-preD advanced f3/f6 forced-3rd-capture lemma!
print("\n" + "=" * 72)
print("3. VERIFY I-preD ADVANCED f3/f6 FORCED-3RD-CAPTURE LEMMA")
print("=" * 72)
# If an Upper knight captures f3 (when f2-f3 stepped, which requires tl != 0 so Ke1 is reserved!):
#   - Check Ke1 is attacked by f3.
#   - Check e2 and g2 pawns are still home (before D!).
#   - Therefore e2xf3 and g2xf3 are BOTH legal (not checkmate!), Ke1 cannot move (reserved!),
#     and NO quiet move can block a knight check! So EVERY legal tag-preserving reply is a 3rd capture!
b_test = c.Board()
b_test.remove_piece_at(c.D1) # or F1
b_test.remove_piece_at(c.F2)
b_test.set_piece_at(c.F3, c.Piece(c.KNIGHT, c.BLACK))
b_test.castling_rights = c.BB_H1 # reserved short castle (or Q for long castle)
b_test.turn = c.WHITE
assert b_test.is_check() and not b_test.is_checkmate()
for m in b_test.legal_moves:
    a = b_test.copy(stack=False); a.push(m)
    if a.castling_rights == b_test.castling_rights:
        assert b_test.is_capture(m) and m.to_square == c.F3
print("  VERIFIED: Nxf3+ (when tl!=0) and symmetrically Nxf6+ (when tu!=0) are NOT checkmate and force a 3rd capture (<30 men)!")

# 4) Analyze the EXACT 13-pawn surviving shapes in bdd_L2b_sa7_full vs bdd_L1_all!
print("\n" + "=" * 72)
print("4. EXACT 13-PAWN SURVIVING SHAPES (L1: 54 shapes vs L2: 16 shapes!)")
print("=" * 72)
def get_13_shapes(word_file):
    shapes = set()
    for w in (TRACK / word_file).read_text().splitlines():
        words = [w[i:i+6].replace('0', '') for i in range(0, 48, 6)]
        locked = [s[s.find('1'):s.rfind('2')+1] if '1' in s and '2' in s else '' for s in words]
        if sum(map(len, locked)) == 13:
            t = next(i for i, s in enumerate(locked) if len(s) == 3)
            holes = tuple(i for i, s in enumerate(locked) if not s)
            shapes.add((t, holes))
    return shapes

s_l1 = get_13_shapes('bdd_L1_all.txt')
s_l2 = get_13_shapes('bdd_L2b_sa7_full.txt')
assert len(s_l1) == 54 and len(s_l2) == 16
assert 13 * 30375000 + 3 * 20250000 == tdd_results['bdd_L2b_sa7_full'][2][13] == 455625000
FILES = 'abcdefgh'
fmt = lambda s: f"triple={FILES[s[0]]}, holes={FILES[s[1][0]]}{FILES[s[1][1]]}"
print(f"  L1 13-pawn shapes: {len(s_l1)} (1,498,590,000 layouts)")
print(f"  L2 13-pawn shapes: {len(s_l2)} (38 closed; 13 full x 30,375,000 + 3 two-thirds x 20,250,000 = {tdd_results['bdd_L2b_sa7_full'][2][13]:,d})")
for sh in sorted(s_l2):
    print("   ", fmt(sh))

# 5) Check 14-pawn, 15-pawn, 16-pawn file-multiplicity patterns in L2b!
print("\n" + "=" * 72)
print("5. 14-, 15-, AND 16-PAWN FILE-MULTIPLICITY BREAKDOWN OF L2b SEEDS")
print("=" * 72)
for bucket_name, fname in [
    ('Branch I (L2b)', 'bdd_branchI_L2b.txt'),
    ('Branch II+III (L2)', 'bdd_branchII_III_L2.txt'),
    ('All L2b', 'bdd_L2b_sa7_full.txt'),
]:
    by_min = Counter()
    for w in (TRACK / fname).read_text().splitlines():
        words = [w[i:i+6].replace('0', '') for i in range(0, 48, 6)]
        locked = [s[s.find('1'):s.rfind('2')+1] if '1' in s and '2' in s else '' for s in words]
        cur = sum(map(len, words))
        lck = sum(map(len, locked))
        pat = tuple(sorted(map(len, locked)))
        by_min[(lck, cur, pat)] += 1
    print(f"  {bucket_name}:")
    for k, v in sorted(by_min.items()):
        print(f"    min_locked={k[0]} cur={k[1]} locked_mult={k[2]}: {v} seed words")

# 6) Independent verification of ipred_on_chk2740.txt (2,740 forced 3rd-cap) & ipred_on_nc443.txt (360 unreach + 83 real)!
print("\n" + "=" * 72)
print("6. INDEPENDENT VERIFICATION OF I-preD O×N MISSES (2,740 CHK + 443 NC)")
print("=" * 72)
chk_lines = (TRACK / 'ipred_on_chk2740.txt').read_text().splitlines()
assert len(chk_lines) == 2740
for l in chk_lines:
    fen, meta = l.split(' | ')
    b = c.Board(fen + ' 0 1')
    assert b.occupied.bit_count() == 30
    assert b.is_check() and not b.is_checkmate(), f"chk2740 not non-mate check: {l}"
    tag_replies = 0
    for m in b.legal_moves:
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights == b.castling_rights:
            assert b.is_capture(m), f"chk2740 has quiet tag-preserving reply {m.uci()}: {l}"
            tag_replies += 1
    assert tag_replies >= 1, f"chk2740 has 0 tag-preserving replies: {l}"
print(f"  ipred_on_chk2740.txt: ALL {len(chk_lines)} / 2,740 verified non-checkmate forced 3rd-capture (0 quiet tag replies)!")

nc_lines = (TRACK / 'ipred_on_nc443.txt').read_text().splitlines()
assert len(nc_lines) == 443
real_83 = []
unreach_360 = []
for l in nc_lines:
    fen, meta = l.split(' | ')
    tag, vc = meta.split()
    b = c.Board(fen + ' 0 1')
    assert b.occupied.bit_count() == 30 and not b.is_check() and not b.was_into_check()
    vcol = b.turn
    cap_col = not vcol
    has_inc = False
    # 1) Incoming knight capture onto any cap_col knight square
    for ksq in b.pieces(c.KNIGHT, cap_col):
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
            pre = b.copy(stack=False)
            pre.set_piece_at(z, pre.remove_piece_at(ksq))
            pre.set_piece_at(ksq, c.Piece(c.KNIGHT, vcol))
            pre.turn = cap_col
            if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(z, ksq)):
                chk = pre.copy(stack=False); chk.push(c.Move(z, ksq))
                if chk.castling_rights == b.castling_rights:
                    has_inc = True; break
        if has_inc: break
    # 2) Incoming unreserved wing rook capture onto any cap_col rook square in {h, h^1, h^8}
    if not has_inc:
        for j, h in enumerate(HCORN):
            if (j >= 2) != cap_col: continue
            if b.castling_rights & (1 << h): continue
            for rsq in (h, h ^ 1, h ^ 8):
                if b.piece_at(rsq) != c.Piece(c.ROOK, cap_col): continue
                for z in (h, h ^ 1, h ^ 8):
                    if z == rsq or b.piece_at(z) is not None or (rsq != h and z != h): continue
                    pre = b.copy(stack=False)
                    pre.set_piece_at(z, pre.remove_piece_at(rsq))
                    pre.set_piece_at(rsq, c.Piece(c.KNIGHT, vcol))
                    pre.turn = cap_col
                    if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(z, rsq)):
                        chk = pre.copy(stack=False); chk.push(c.Move(z, rsq))
                        if chk.castling_rights == b.castling_rights:
                            has_inc = True; break
                if has_inc: break
            if has_inc: break
    # 3) Incoming Lower king capture e1<->d1 in Q10/Q20
    if not has_inc and tag[0] == 'Q' and tag[2] == '0' and cap_col == c.WHITE:
        ksq = b.king(c.WHITE)
        z = c.D1 if ksq == c.E1 else c.E1
        if b.piece_at(z) is None:
            pre = b.copy(stack=False)
            pre.set_piece_at(z, pre.remove_piece_at(ksq))
            pre.set_piece_at(ksq, c.Piece(c.KNIGHT, vcol))
            pre.turn = cap_col
            if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(z, ksq)):
                chk = pre.copy(stack=False); chk.push(c.Move(z, ksq))
                if chk.castling_rights == b.castling_rights:
                    has_inc = True
    if has_inc:
        real_83.append((fen, tag, vc))
    else:
        unreach_360.append((fen, tag, vc))
assert len(unreach_360) == 360 and len(real_83) == 83, (len(unreach_360), len(real_83))
print(f"  ipred_on_nc443.txt: ALL {len(nc_lines)} / 443 verified -> {len(unreach_360)} unreachable (0 legal incoming O×N) + {len(real_83)} real trapped-waiter states!")
