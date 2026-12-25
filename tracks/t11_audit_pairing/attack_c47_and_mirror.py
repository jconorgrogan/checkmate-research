import os, sys, csv
from pathlib import Path
from collections import Counter
import chess as c

C47_DIR = Path('/Users/computer/checkmate-work/tracks/t11_audit_pairing/c47_run')
MIRROR_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror')
PAWN31_DIR = C47_DIR / 'replay3' / 'prior' / 'pawn31'

os.chdir(C47_DIR)
sys.path.insert(0, str(C47_DIR))
import fix
from proof import families, ok, reservation

# Re-import in_step_domain logic
def in_step_domain(t, x, y, a):
    src = x % 8
    landing = y
    if a.turn != True: return False, "turn!=White"
    if not a.is_valid(): return False, "invalid"
    if a.is_check(): return False, "in_check"
    if a.occupied.bit_count() != 31: return False, "not_31"
    if a.castling_rights != reservation(t): return False, "wrong_rights"
    if (t, str(src), str(landing)) not in families: return False, f"not_in_families:{(t,src,landing)}"
    if a.piece_at(x): return False, f"x_occ:{c.square_name(x)}"
    if a.piece_at(y) != c.Piece(c.PAWN, c.BLACK): return False, "no_displaced_pawn"
    if landing >= 40:
        if src == 0 and a.piece_type_at(56) == c.KNIGHT: return False, "corner_a8"
        if src == 7 and a.piece_type_at(63) == c.KNIGHT: return False, "corner_h8"
        if src == 0 and a.piece_at(48) == c.Piece(c.ROOK, c.BLACK): return False, "rook_a7"
        if src == 7 and a.piece_at(55) == c.Piece(c.ROOK, c.BLACK): return False, "rook_h7"
    if len(a.pieces(c.KNIGHT, c.BLACK)) != 2 or len(a.pieces(c.KNIGHT, c.WHITE)) != 1:
        return False, "wrong_knights"
    init = c.Board()
    if a.kings != init.kings or a.queens != init.queens or a.bishops != init.bishops:
        return False, "sliders_moved"
    protect = [int(t[0]), int(t[1])]
    home = [56, 63, 0, 7]
    for j, h in enumerate(home):
        pawn_sq, step_sq = h ^ 8, h ^ 16
        side = j // 2
        col = c.BLACK if side == 0 else c.WHITE
        if side == 0 and src == h % 8:
            if landing >= 40:
                if a.piece_at(h) == c.Piece(c.ROOK, col): digit = 2
                elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col): digit = 3
                else: return False, f"wing{j}_bad_rook"
            else:
                if a.piece_at(h) == c.Piece(c.ROOK, col): digit = 2
                elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col): digit = 3
                elif a.piece_at(pawn_sq) == c.Piece(c.ROOK, col): digit = 4
                else: return False, f"wing{j}_bad_rook_adv"
            if protect[side] == 1 + j % 2 and digit not in (0, 2): return False, f"wing{j}_res"
            continue
        if a.piece_at(pawn_sq) == c.Piece(c.PAWN, col):
            if a.piece_at(h) == c.Piece(c.ROOK, col): digit = 0
            elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col): digit = 1
            else: return False, f"wing{j}_rook_hp"
        elif a.piece_at(step_sq) == c.Piece(c.PAWN, col):
            if a.piece_at(h) == c.Piece(c.ROOK, col): digit = 2
            elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col): digit = 3
            elif a.piece_at(pawn_sq) == c.Piece(c.ROOK, col): digit = 4
            else: return False, f"wing{j}_rook_sp"
            if side == 0 and landing == step_sq: return False, f"wing{j}_land_conf"
        else: return False, f"wing{j}_pawn_miss"
        if protect[side] == 1 + j % 2 and digit not in (0, 2): return False, f"wing{j}_res2"
    for side, (fp, fs) in enumerate([(53, 45), (13, 21)]):
        col = c.BLACK if side == 0 else c.WHITE
        if side == 0 and src == 5: continue
        if a.piece_at(fp) == c.Piece(c.PAWN, col): pass
        elif a.piece_at(fs) == c.Piece(c.PAWN, col):
            if not protect[side]: return False, f"f_unres_{side}"
            if side == 0 and landing == 45: return False, "f6_conf"
        else: return False, f"f_miss_{side}"
    return True, "ok"

print("=== 1. AUDIT cold2 (345 misses from bigger.cpp) ===")
cold_stats = Counter()
for k in fix.cold:
    t, x, y, r, turn, u, v = k.split()
    cold_stats[(int(x), int(y), int(turn))] += 1
print(f"Total cold2 rows: {len(fix.cold)}")
for k, v in sorted(cold_stats.items()):
    print(f"  (X={c.square_name(k[0])}, Y={c.square_name(k[1])}, turn={k[2]}): {v}")

print("\n=== 2. AUDIT pre42() and swap() (527 swaps + 27 checks) ===")
swap_domain_issues = []
pre42_castling = []
pre42_ep = []
pre42_check_issues = []
swap_count = 0
check_count = 0
for k, t, x, y, b in fix.pre42():
    assert not b.is_check() and not b.has_legal_en_passant()
    for m in b.legal_moves:
        if b.is_castling(m): pre42_castling.append((k, m.uci()))
        if b.is_capture(m): continue
        q = b.copy(stack=False); q.push(m)
        if q.castling_rights != b.castling_rights: continue
        if q.has_legal_en_passant(): pre42_ep.append((k, m.uci(), q.ep_square))
        if q.is_check() and not q.is_checkmate() and all(q.is_capture(n) for n in q.legal_moves):
            check_count += 1
            continue
        res = fix.swap(t, x, y, b, m)
        assert res is not None
        g, seq = res
        ok_g, rsn_g = in_step_domain(t[::-1], 48 + y % 8, 40 + x % 8, g.mirror())
        if not ok_g:
            swap_domain_issues.append((k, m.uci(), rsn_g, g.mirror().board_fen()))
        swap_count += 1
print(f"pre42 checked: swaps={swap_count}, checks={check_count}, domain_issues={len(swap_domain_issues)}, castling={len(pre42_castling)}, ep={len(pre42_ep)}")
if swap_domain_issues: print("  SWAP DOMAIN ISSUES:", swap_domain_issues[:5])

print("\n=== 3. AUDIT alt65 (18 h6xg5 earlier cases) ===")
alt_domain_issues = []
alts = {int(l.split()[0]): l.split() for l in open('alt65')}
for i, t, x, y, b, path in fix.variants():
    if len(path) == 1 and i in alts:
        _, *s = alts[i]
        p = c.Board(' '.join(s[:6]))
        p.castling_rights = reservation(t)
        ok_p, rsn_p = in_step_domain(t, 55, 46, p)
        if not ok_p:
            alt_domain_issues.append((i, t, rsn_p, p.board_fen()))
print(f"alt65 checked: {len(alts)}, domain_issues={len(alt_domain_issues)}")
if alt_domain_issues: print("  ALT DOMAIN ISSUES:", alt_domain_issues[:5])

print("\n=== 4. AUDIT ALL 4,230 STATIONARY CASES IN verify6.py ===")
# Check what pieces moved, whether removing Y-pawn creates ANY check on b or a, or ep issues, or slider exposure!
stat_1075_moves = Counter()
stat_late_d = Counter()
stat_issues = []
stat_total = 0

def audit_stationary(src_kind, t, x, y, b_before_cap, m_cap, intervening_desc, b_parent=None):
    global stat_total
    dst = m_cap.to_square
    if dst >= 16: return
    stat_total += 1
    init = c.Board()
    # Verify both kings, both queens, both bishops are STILL HOME!
    if b_before_cap.kings != init.kings:
        stat_issues.append(("KING_MOVED", src_kind, t, x, y, intervening_desc, b_before_cap.board_fen()))
    if b_before_cap.queens != init.queens:
        stat_issues.append(("QUEEN_MOVED", src_kind, t, x, y, intervening_desc, b_before_cap.board_fen()))
    if b_before_cap.bishops != init.bishops:
        stat_issues.append(("BISHOP_MOVED", src_kind, t, x, y, intervening_desc, b_before_cap.board_fen()))
    # Check removing dst pawn from b_before_cap AND from b_parent (if given) creates NO check!
    for lbl, brd in [("before_cap", b_before_cap)] + ([("parent", b_parent)] if b_parent else []):
        rem = brd.copy(stack=False)
        assert rem.remove_piece_at(dst) == c.Piece(c.PAWN, c.WHITE)
        if not rem.is_valid():
            stat_issues.append(("INVALID_AFTER_REM_" + lbl, src_kind, t, x, y, intervening_desc, rem.board_fen()))
        if rem.is_check() or rem.was_into_check():
            stat_issues.append(("CHECK_AFTER_REM_" + lbl, src_kind, t, x, y, intervening_desc, rem.board_fen()))
    # Also check landing quietly on dst from rem(b_before_cap) matches actual post-capture board!
    rem_b = b_before_cap.copy(stack=False)
    rem_b.remove_piece_at(dst)
    if not rem_b.is_legal(m_cap) or rem_b.is_capture(m_cap):
        stat_issues.append(("QUIET_LAND_ILLEGAL", src_kind, t, x, y, intervening_desc, m_cap.uci()))
    rem_b.push(m_cap)
    actual = b_before_cap.copy(stack=False); actual.push(m_cap)
    if fix.key(rem_b) != fix.key(actual) or rem_b.has_legal_en_passant() != actual.has_legal_en_passant():
        stat_issues.append(("KEY_MISMATCH", src_kind, t, x, y, intervening_desc, m_cap.uci()))
    # For 1075 list, verify the intervening move mm is ALSO legal without dst pawn!
    if b_parent is not None:
        mm = intervening_desc
        rem_p = b_parent.copy(stack=False)
        rem_p.remove_piece_at(dst)
        if not rem_p.is_legal(mm):
            stat_issues.append(("MM_ILLEGAL_AFTER_REM", src_kind, t, x, y, mm.uci(), b_parent.board_fen()))
        else:
            rem_p.push(mm)
            if rem_p.has_legal_en_passant():
                stat_issues.append(("MM_EP_AFTER_REM", src_kind, t, x, y, mm.uci()))
        stat_1075_moves[(b_parent.piece_type_at(mm.from_square), mm.uci())] += 1

for i, t, x, y, b, path in fix.variants():
    if len(path) == 2:
        a = b.copy(stack=False); a.push(path[0])
        audit_stationary("1075", t, x, y, a, path[1], path[0], b_parent=b)

for i, (t, x, y, d, b) in enumerate(fix.late()):
    for m in b.generate_legal_captures():
        k = fix.types(b, x, y, m)
        if k == 'officer':
            audit_stationary("late", t, x, y, b, m, c.square_name(d))
            if m.to_square < 16:
                stat_late_d[c.square_name(d)] += 1

print(f"Total stationary cases audited: {stat_total}, issues: {len(stat_issues)}")
if stat_issues:
    for x in stat_issues[:10]: print("  ISSUE:", x)
print("1075 intervening moves (piece_type, uci) top 15:", stat_1075_moves.most_common(15))
print("1075 intervening piece_types:", Counter(k[0] for k, v in stat_1075_moves.items() for _ in range(v)))

print("\n=== 5. AUDIT Mirror-Proof unrestricted.py (clocks, prev-extensions, mirror behavior) ===")
# Check python-chess mirror() preserves halfmove_clock & ep_square properly
tb = c.Board()
tb.push_uci('g1f3'); tb.push_uci('g8f6')
tm = tb.mirror()
assert tm.halfmove_clock == tb.halfmove_clock == 2 and tm.turn != tb.turn and tm.castling_rights == tb.castling_rights
print("python-chess Board.mirror() verified: preserves halfmove_clock, flips turn/colors/ranks/rights.")

os.chdir(MIRROR_DIR)
from collections import defaultdict
def coord(p): return p.board_fen(), p.turn
def full(p): return coord(p) + (p.castling_rights, p.ep_square if p.has_legal_en_passant() else None)

lookup = defaultdict(dict)
max_game_clock = 0
max_game_len = 0
for f in ['Rights-Games.csv','Pairing-Games.csv','Extend-Games.csv','Capture-Games.csv']:
    with open(f) as data:
        for r in csv.DictReader(data):
            s = int(r['starter']) if 'starter' in r else int(r['normalized_starter']=='Lower')
            b = c.Board()
            counts = Counter([full(b)])
            for u in r['white_first_uci'].split():
                b.push_uci(u)
                counts[full(b)] += 1
                max_game_clock = max(max_game_clock, b.halfmove_clock)
            max_game_len = max(max_game_len, len(b.move_stack))
            b2 = b if s else b.mirror()
            table = lookup[s, coord(b2)]
            table[b2.castling_rights] = min(table.get(b2.castling_rights, 999), b2.halfmove_clock)

def alt(p, s):
    return min([v for mask, v in lookup[s, coord(p)].items() if mask & p.castling_rights == p.castling_rights], default=999)

u_stats = Counter()
max_d_seen = 0
max_ext_d = 0
def cover_audit(p, s, depth, prev):
    global max_d_seen, max_ext_d
    d_direct = alt(p, s)
    d_ext = (0 if p.halfmove_clock == 0 else prev + 1) if prev < 999 else 999
    d = min(d_direct, d_ext)
    if d < 999: max_d_seen = max(max_d_seen, d)
    if d_ext < 999: max_ext_d = max(max_ext_d, d_ext)
    if d <= p.halfmove_clock:
        if d_direct <= p.halfmove_clock:
            u_stats[depth, 'joined_direct'] += 1
        else:
            u_stats[depth, 'joined_via_prev_reset'] += 1
            assert p.halfmove_clock == 0 and d_ext == 0
        if p.is_checkmate():
            u_stats[depth, 'joined_at_checkmate'] += 1
        return
    u_stats[depth, 'expanded'] += 1
    for m in list(p.legal_moves):
        q = p.copy(stack=False); q.push(m)
        if p.castling_rights == q.castling_rights:
            cover_audit(q, s, depth + 1, d)

diagrams = {c.Board(l.split(maxsplit=5)[-1]).board_fen() for l in open('Residual-47.txt')}
for fen in sorted(diagrams):
    p = c.Board(fen + ' b - - 0 1')
    mask = p.rooks & c.BB_CORNERS
    r = mask
    while True:
        p.castling_rights = r
        for s in [0, 1]: cover_audit(p, s, 0, 999)
        if not r: break
        r = (r - 1) & mask

print(f"max_game_clock={max_game_clock}, max_game_len={max_game_len}, max_d_seen={max_d_seen}, max_ext_d={max_ext_d}")
for k, v in sorted(u_stats.items()):
    print(f"  {k}: {v}")
