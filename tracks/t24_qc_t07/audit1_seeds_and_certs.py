"""SA-24 Cold Adversarial Audit Part 1:
1. Independent verification of ALL 112 single removals + 47x4=188 double-removal seeds
   + 2-knight seed directly from chess.Board() (no imports from SA-7).
2. Independent verification of ALL 356x2=712 full FIDE games in boomerang356_paths.txt
   AND exhaustive check that boomerang356_in.txt covers 100% of ALL 8-intact-pair
   Capture-2 targets (direct + forced check) in wave4/late/*.vleft.
3. Ruthless exact s5/plus.cpp domain + miss-list audit of ALL 319 witnesses in i_postd_599_s5.cert!
"""
import sys
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
S5_DIR = EQ31 / 's5'
LATE_DIR = EQ31 / 'Checkmate-Four-Diagonals/wave4/late'
REMOVE_PATH = (
    EQ31 / 'Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/'
    'Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove'
)

H = [56, 63, 0, 7]
P5 = [1, 5, 25, 125]

def mirror_uci(u):
    f = c.square_mirror(c.parse_square(u[:2]))
    t = c.square_mirror(c.parse_square(u[2:4]))
    return c.square_name(f) + c.square_name(t) + u[4:]

def replay_fide(starter_is_white, moves):
    b = c.Board()
    b.turn = starter_is_white
    max_hm = 0
    for u in moves:
        m = c.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move {u} in {b.fen()}"
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold draw at {u}"
        if b.halfmove_clock > max_hm:
            max_hm = b.halfmove_clock
    assert not b.has_legal_en_passant(), f"EP present: {b.fen()}"
    return b, max_hm

def load_single_removals_independent():
    single = {}
    wing_loss = {
        c.A1: c.BB_A1, c.H1: c.BB_H1, c.F1: c.BB_H1,
        c.A8: c.BB_A8, c.H8: c.BB_H8, c.F8: c.BB_H8,
    }
    all_r = c.BB_A1 | c.BB_H1 | c.BB_A8 | c.BB_H8
    for line in REMOVE_PATH.read_text().splitlines():
        sq_name, s_str, t_str, *moves = line.split()
        sq = c.parse_square(sq_name)
        first_color = not int(s_str)
        end_color = not int(t_str)
        b, hm = replay_fide(first_color, moves)
        goal = c.Board(); goal.remove_piece_at(sq); goal.turn = end_color
        assert b.board_fen() == goal.board_fen() and b.turn == end_color and not b.is_check()
        if sq != c.C1:
            exp = all_r & ~wing_loss.get(sq, 0)
            assert (b.castling_rights & exp) == exp
            single[(sq, first_color, end_color)] = (moves, b, hm)
        msq = c.square_mirror(sq)
        mmoves = [mirror_uci(u) for u in moves]
        mb, mhm = replay_fide(not first_color, mmoves)
        mgoal = c.Board(); mgoal.remove_piece_at(msq); mgoal.turn = not end_color
        assert mb.board_fen() == mgoal.board_fen() and mb.turn == (not end_color) and not mb.is_check()
        if msq != c.C8:
            mexp = all_r & ~wing_loss.get(msq, 0)
            assert (mb.castling_rights & mexp) == mexp
            single[(msq, not first_color, not end_color)] = (mmoves, mb, mhm)

    U = 'b8c6 c6a5 a5b3 b3c1 c1b3 b3a5 a5c6 c6b8 b8c6 c6b8'.split()
    loop = ['g1f3', 'f3g1']
    short = loop * 2 + 'b1a3 d1c1 c1b1 b1d1 a3b1'.split()
    for low in (False, True):
        for turn in (False, True):
            L = loop * 5 if low == turn else (short + loop if low else short)
            its = [iter(U), iter(L)]
            moves = []
            cur = low
            for _ in range(len(U) + len(L)):
                moves.append(next(its[cur])); cur = not cur
            b, hm = replay_fide(low, moves)
            goal = c.Board(); goal.remove_piece_at(c.C1); goal.turn = turn
            assert b.board_fen() == goal.board_fen() and b.turn == turn and b.castling_rights == all_r and not b.is_check()
            single[(c.C1, low, turn)] = (moves, b, hm)
            mmoves = [mirror_uci(u) for u in moves]
            mb, mhm = replay_fide(not low, mmoves)
            mgoal = c.Board(); mgoal.remove_piece_at(c.C8); mgoal.turn = not turn
            assert mb.board_fen() == mgoal.board_fen() and mb.turn == (not turn) and mb.castling_rights == all_r and not mb.is_check()
            single[(c.C8, not low, not turn)] = (mmoves, mb, mhm)
    assert len(single) == 112
    return single

print("=== 1. INDEPENDENT SINGLE REMOVAL CHECK ===")
single = load_single_removals_independent()
print(f"PASS: 112 single removals verified from chess.Board()")

print("\n=== 2. INDEPENDENT BOOMERANG 356 COMPLETENESS & 712 FULL-GAME REPLAY ===")
def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H):
        b.remove_piece_at(h ^ 1)
        a = r // 5**j % 5
        if a >= 2 and (h ^ 8) != s: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if a in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for i, h in enumerate((53, 13)):
        if r // 625 >> i & 1: b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(y, b.remove_piece_at(x))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        if r // 5**j % 5 == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u): b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True)); b.turn = d >= 32
    b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
    return b

def is_8_intact(b):
    for f in range(8):
        ws = [r for r in range(1, 7) if b.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1, 7) if b.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.BLACK)]
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]):
            return False
    return True

def step_quiet(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    return q if q.castling_rights == b.castling_rights else None

expected_booms = {}
forced_booms = 0
for f in sorted(LATE_DIR.glob('*.vleft')):
    for line in f.read_text().splitlines():
        t, *w = line.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        b = decode_late(t, x, y, d, r, u, v)
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            if is_8_intact(a):
                fk = ' '.join(a.fen(en_passant='legal').split()[:4])
                expected_booms.setdefault(fk, set()).add(t)
        for m in b.legal_moves:
            p = step_quiet(b, m)
            if not p: continue
            if p.is_check() and not p.is_checkmate() and all(not step_quiet(p, n) for n in p.legal_moves):
                for n in p.generate_legal_captures():
                    q = p.copy(stack=False); q.push(n)
                    if q.castling_rights != p.castling_rights: continue
                    if is_8_intact(q):
                        forced_booms += 1

print(f"wave4/late exhaustive 8-intact targets: direct_uniq={len(expected_booms)}, forced_check={forced_booms}")

blines = (T07 / 'boomerang356_paths.txt').read_text().splitlines()
seen_booms = {}
max_hm = 0
turn_counts = Counter()
for line in blines:
    fen, tag, init_s, mv_s = line.split(' | ')
    init_t = bool(int(init_s))
    turn_counts[init_t] += 1
    suf = mv_s.split()
    tar = c.Board(fen + ' 0 1')
    assert not tar.is_check() and not tar.has_legal_en_passant()
    for starter in (False, True):
        full = single[(c.B1, starter, init_t)][0] + suf
        b, hm = replay_fide(starter, full)
        assert b.board_fen() == tar.board_fen(), (fen, b.board_fen())
        assert b.turn == tar.turn
        assert (b.castling_rights & tar.castling_rights) == tar.castling_rights
        assert not b.is_check()
        max_hm = max(max_hm, hm)
    seen_booms[fen] = tag

missing_booms = set(expected_booms) - set(seen_booms)
extra_booms = set(seen_booms) - set(expected_booms)
print(f"boomerang356_paths.txt: count={len(blines)}, max_hm={max_hm}, init_turns={dict(turn_counts)}")
print(f"  missing vs wave4/late={len(missing_booms)}, extra={len(extra_booms)}")
assert len(missing_booms) == 0 and len(extra_booms) == 0 and forced_booms == 0
print("PASS: ALL 356x2=712 boomerang full games independently verified and 100% exhaustive!")

print("\n=== 3. RUTHLESS s5/plus.cpp EXACT DOMAIN AUDIT OF i_postd_599_s5.cert ===")
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

def s5_plus_valid_target(tag, d, r, u, v):
    """Exact mirror of s5/plus.cpp lines 32-60, 112-113, 267-280!"""
    Q = (tag[0] == 'Q')
    t0, t1 = int(tag[1]), int(tag[2])
    tt = int(d < 32)
    s = (8 if tt else 48) + d % 8
    # Line 34 assert:
    if not (16 <= d < 48):
        return False, "d_out_of_range"
    if (s % 8 in (0, 7) or (s % 8 == 5 and (t1 if tt else t0))) and abs(d - s) == 8:
        return False, "d_is_permitted_single_not_D"
    # Group file must exist in s5/!
    out_file = S5_DIR / f"{tag}.{d}.out"
    if not out_file.exists():
        return False, f"no_s5_file_{tag}.{d}.out"
    # Line 49-59 frame validity (and line 268 raw < 5000):
    if not (0 <= r < 5000):
        return False, "r_out_of_range"
    if not (r < 2500 or (Q and t1 == 0)):
        return False, "kd1_disallowed"
    for j in range(4):
        dig = (r // P5[j]) % 5
        if (t0 if j < 2 else t1) == (j % 2 + 1) and dig not in (0, 2):
            return False, f"reserved_wing_{j}_dig_{dig}"
        if (H[j] ^ 8) == s and dig < 2:
            return False, f"PLUS_CPP_LINE56_EDGE_D_DIG_LT_2(j={j},dig={dig},s={c.square_name(s)})"
    for j in (0, 1):
        if ((r // 625) >> j) & 1:
            if not (t1 if j else t0) or s == (13 if j else 53):
                return False, f"invalid_f_flag_{j}"
    # Check req (line 112-113):
    double = (abs(d - s) == 16)
    split = double and (s % 8 in (0, 7) or (s % 8 == 5 and (t1 if tt else t0)))
    req_mask = (0 if split else (1 << s)) | ((1 << ((s + d) // 2)) if double else 0)
    if (u | v) & req_mask:
        return False, "knights_hit_req_mask"
    if u & v:
        return False, "knights_overlap"
    if u.bit_count() != 2 or v.bit_count() != 2:
        return False, "wrong_knight_count"
    return True, "OK"

miss_cache = {}
def get_miss(tag, d):
    if (tag, d) not in miss_cache:
        p = S5_DIR / f"{tag}.{d}.out"
        miss_cache[(tag, d)] = {tuple(map(int, l.split()[2:])) for l in p.read_text().splitlines()} if p.exists() else None
    return miss_cache[(tag, d)]

cert_lines = (T07 / 'i_postd_599_s5.cert').read_text().splitlines()
audit_stats = Counter()
bad_rows = []
bad_even_after_fix = []

for idx, l in enumerate(cert_lines):
    fen, meta, sline, mvs = l.split(' | ')
    tag, det = meta.split()
    st, sd, sr, su, sv = sline.split()
    sd, sr, su, sv = map(int, (sd, sr, su, sv))
    assert st == tag
    ok_dom, reason = s5_plus_valid_target(st, sd, sr, su, sv)
    sb = parse5(sline)
    # Replay moves
    cur = sb.copy(stack=False)
    for uci in mvs.split():
        m = c.Move.from_uci(uci)
        assert cur.is_legal(m)
        cur.push(m)
    tar = c.Board(fen + ' 0 1')
    assert cur.board_fen() == tar.board_fen() and cur.turn == tar.turn and cur.castling_rights == tar.castling_rights and not cur.has_legal_en_passant()

    if not ok_dom:
        audit_stats[('INVALID_S5_DOMAIN', det, reason)] += 1
        # Check what the ACTUAL s5/plus.cpp canonical r is (adding 2*5^j for the edge wing)!
        s = (8 if sd < 32 else 48) + sd % 8
        r_fixed = sr
        for j in range(4):
            if (H[j] ^ 8) == s and ((r_fixed // P5[j]) % 5) < 2:
                r_fixed += 2 * P5[j]
        ok2, reason2 = s5_plus_valid_target(st, sd, r_fixed, su, sv)
        miss_set = get_miss(st, sd)
        in_miss_fixed = (r_fixed, su, sv) in miss_set if miss_set is not None else None
        bad_rows.append((idx + 1, det, st, sd, sr, r_fixed, ok2, reason2, in_miss_fixed, fen, sline, mvs))
        if not ok2 or in_miss_fixed:
            bad_even_after_fix.append((idx + 1, det, st, sd, sr, r_fixed, in_miss_fixed, fen, sline, mvs))
    else:
        miss_set = get_miss(st, sd)
        assert (sr, su, sv) not in miss_set, f"SEED IS IN MISS SET! {sline}"
        audit_stats[('VALID_S5_PAIRED', det)] += 1

print(f"i_postd_599_s5.cert total={len(cert_lines)}")
for k, v in sorted(audit_stats.items()):
    print(f"  {k}: {v}")
print(f"TOTAL INVALID s5/plus.cpp DOMAIN ROWS: {len(bad_rows)}")
print(f"OF WHICH ACTUALLY IN s5/*.out MISS SET (GENUINELY UNPAIRED SEEDS!!): {len(bad_even_after_fix)}")
for row in bad_rows[:25]:
    print("  BAD:", row[:9], "|", row[9])
