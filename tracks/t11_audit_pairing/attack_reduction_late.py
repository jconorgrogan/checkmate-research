import sys, glob
from pathlib import Path
from collections import Counter, defaultdict
import chess as c

FOUR_DIAG = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals')
LATE_DIR = FOUR_DIAG / 'wave4' / 'late'
PAWN31_DIR = FOUR_DIAG / 'Checkmate-Three-Steps' / 'Checkmate-30-Proof' / 'pawn31'
STARTS_PATH = Path('/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts')

sys.path.insert(0, str(PAWN31_DIR))
import filter as flt

# 1. Verify filter.py's 1,542 restorations and bad <= full_err
print("=== 1. AUDIT filter.py (2,617 -> 1,075) ===")
all_cases = list(flt.cases())
missed_set = {(tag, src, dst, flt.key(board)) for tag, src, dst, board in all_cases}
filter_log_rows = (PAWN31_DIR / 'filter.log').read_text().splitlines()[2:]
log_keys = set()
for line in filter_log_rows:
    t, x, y, fen = line.split()
    b = c.Board(fen + ' w - - 0 1')
    b.castling_rights = flt.reservation(t)
    log_keys.add((t, c.parse_square(x) % 8, c.parse_square(y), flt.key(b)))
print(f"all_cases={len(all_cases)}, log_keys={len(log_keys)}, log_keys <= missed_set: {log_keys <= missed_set}")

# Check every 1,542 restored case in filter.py: does its start `board` have any illegal ep or domain violation?
restored = 0
filter_ep_issues = 0
filter_domain_issues = 0
for tag, source, landing, target in all_cases:
    if (tag, source, landing, flt.key(target)) in log_keys:
        continue
    origin = (c.A6 if landing < c.A6 else c.A7) + source
    pawn_capture_corner = c.A8 + source if source in (0, 7) else None
    found = False
    for end in target.pieces(c.KNIGHT, c.WHITE):
        vacant = ~int(target.occupied) & c.BB_ALL
        for last in c.scan_forward(c.BB_KNIGHT_ATTACKS[end] & vacant):
            for previous in c.scan_forward(c.BB_KNIGHT_ATTACKS[last] & vacant):
                board = target.copy(stack=False)
                board.set_piece_at(previous, board.remove_piece_at(end))
                if board.piece_at(origin) or not board.is_valid() or board.is_check():
                    continue
                if landing >= c.A6 and pawn_capture_corner is not None and board.piece_type_at(pawn_capture_corner) == c.KNIGHT:
                    continue
                if (tag, source, landing, flt.key(board)) in missed_set:
                    continue
                mid = flt.step(board, c.Move(previous, last))
                if mid is None: continue
                for outbound in mid.generate_legal_moves():
                    if mid.piece_type_at(outbound.from_square) == c.PAWN: continue
                    moved = flt.step(mid, outbound)
                    if moved is None: continue
                    back = flt.step(moved, c.Move(last, end))
                    if back is None: continue
                    done = flt.step(back, c.Move(outbound.to_square, outbound.from_square))
                    if done is not None and flt.key(done) == flt.key(target):
                        if done.has_legal_en_passant() or target.has_legal_en_passant():
                            filter_ep_issues += 1
                        # Check corner rook / domain
                        if landing >= 40 and ((source == 0 and board.piece_at(48) == c.Piece(c.ROOK, c.BLACK)) or (source == 7 and board.piece_at(55) == c.Piece(c.ROOK, c.BLACK))):
                            filter_domain_issues += 1
                        found = True
                        break
                if found: break
            if found: break
        if found: break
    assert found
    restored += 1
print(f"Verified all {restored} filter.py restorations: ep_issues={filter_ep_issues}, domain_issues={filter_domain_issues}")

# 2. Audit ALL rows in model4/starts for 13-pawn reachability (including partial promotion & non-12/112/122!)
print("\n=== 2. AUDIT ALL 3,852 ROWS OF model4/starts ===")
def analyze_pawn_word(w):
    """For a 48-char pawn word (8 files x 6 ranks 2..7), analyze min blocked pawns,
    whether any file has Black below White, and what 13-pawn profiles are reachable
    by pure forward pushes + optional promotions of unblocked pawns."""
    files = [w[i:i+6] for i in range(0, 48, 6)]
    min_pawns = 0
    inversions = []
    file_info = []
    for fi, s in enumerate(files):
        whites = [r for r, ch in enumerate(s) if ch == '1']
        blacks = [r for r, ch in enumerate(s) if ch == '2']
        # A White pawn is blocked iff there is a Black pawn strictly above it
        # A Black pawn is blocked iff there is a White pawn strictly below it
        blocked_w = [r for r in whites if any(b > r for b in blacks)]
        free_w = [r for r in whites if not any(b > r for b in blacks)]
        blocked_b = [r for r in blacks if any(ww < r for ww in whites)]
        free_b = [r for r in blacks if not any(ww < r for ww in whites)]
        if whites and blacks and min(blacks) < max(whites):
            inversions.append((fi, s))
        n_blocked = len(blocked_w) + len(blocked_b)
        n_free = len(free_w) + len(free_b)
        min_pawns += n_blocked
        file_info.append((n_blocked, n_free, blocked_w, blocked_b, free_w, free_b, s))
    return min_pawns, inversions, file_info

starts_by_min = Counter()
starts_inversions = []
starts_le13_non13 = []
starts_n2_count = 0
for line in STARTS_PATH.read_text().splitlines():
    n, w = line.split()
    if n != '2': continue
    starts_n2_count += 1
    min_p, invs, finfo = analyze_pawn_word(w)
    starts_by_min[min_p] += 1
    if invs:
        starts_inversions.append((w, min_p, invs))
    if min_p <= 12:
        starts_le13_non13.append((w, min_p, [(fi, x[0], x[1], x[6]) for fi, x in enumerate(finfo) if x[0] != 2 or x[1] != 0]))
print(f"model4/starts (n==2) count: {starts_n2_count}")
print(f"Distribution of min_blocked_pawns across model4/starts (n==2): {sorted(starts_by_min.items())}")
print(f"Rows with pawn color inversion (Black below White): {len(starts_inversions)}")
if starts_inversions:
    for item in starts_inversions[:5]:
        print("  INVERSION:", item)
print(f"Rows with min_blocked_pawns <= 12 (COULD REACH 13 WITH A LONE PAWN?!): {len(starts_le13_non13)}")
for item in starts_le13_non13[:10]:
    print("  LE12:", item)

# 3. Audit ALL 28,216 wave4/late/*.vleft residuals AND ALL 14,134 forcing checks!
print("\n=== 3. AUDIT ALL 28,216 wave4/late RESIDUALS + 14,134 FORCING CHECKS ===")
H = [56, 63, 0, 7]
def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H):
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
    for j, h in enumerate(H):
        if r // 5**j % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u):
        b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
    assert b.occupied.bit_count() == 31 and b.is_valid() and not b.is_check()
    return b

def step_late(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    if b.castling_rights == q.castling_rights:
        return q
    return None

def board_to_word(b):
    return ''.join('0' if b.piece_type_at(sq) != 1 else '1' if b.color_at(sq) else '2'
                   for f in range(8) for sq in range(8 + f, 56, 8))

S_home = {(0, 1), (5, 4), (5, 6), (7, 6)}
A_home = {(y, tuple(sorted([x, z]))) for x, y in S_home for z in range(8) if z not in (x, y)}
B_home = {(w, tuple(sorted([x, y]))) for x, y in S_home for w in range(8) if w != x and abs(w - y) == 1}
AB_home = A_home | B_home

def check_30_board(label, t, x, y, d, b_after, move_desc):
    """Check a 30-piece board after Capture 2 for 12-pawn and 13-pawn anomalies."""
    anomalies = []
    # Check both b_after and b_after.mirror() (reduction.md works up to color/rank reflection J? Wait: check S_home in BOTH orientations?!)
    # Wait: S_home is ALREADY in the Upper-capturer orientation (x in {a,f,h}, y in {b,e,g})!
    # Wait: in reduction.md / rank13.py, A|B is ONLY for S={(0,1),(5,4),(5,6),(7,6)} (NO mirror of files, because rank reflection J keeps files FIXED and only swaps colors 1<->2 and reverses ranks!)
    w = board_to_word(b_after)
    min_p, invs, finfo = analyze_pawn_word(w)
    if invs:
        anomalies.append(("INVERSION", label, t, c.square_name(x), c.square_name(y), c.square_name(d), move_desc, invs, b_after.board_fen()))
    if min_p <= 12:
        # Check if this is one of the two Z==Y cases handled by Checkmate-47!
        anomalies.append(("MIN_PAWNS_LE_12", min_p, label, t, c.square_name(x), c.square_name(y), c.square_name(d), move_desc, b_after.board_fen()))
    elif min_p == 13:
        counts_per_file = [info[0] for info in finfo]
        if sorted(counts_per_file) != [0, 0, 2, 2, 2, 2, 2, 3]:
            anomalies.append(("BAD_MULTIPLICITY_13", counts_per_file, label, t, c.square_name(x), c.square_name(y), c.square_name(d), move_desc, b_after.board_fen()))
        else:
            tr = next(fi for fi, cnt in enumerate(counts_per_file) if cnt == 3)
            holes = tuple(fi for fi, cnt in enumerate(counts_per_file) if cnt == 0)
            if (tr, holes) not in AB_home:
                anomalies.append(("OUTSIDE_AB_HOME_27", (tr, holes), label, t, c.square_name(x), c.square_name(y), c.square_name(d), move_desc, b_after.board_fen()))
    return min_p, anomalies

late_stats = Counter()
late_anomalies = []
late_12_cases = Counter()
late_13_shapes = Counter()
late_ep_issues = []
late_castling_issues = []

for fpath in sorted(LATE_DIR.glob('*.vleft')):
    for line in fpath.read_text().splitlines():
        t, *rest = line.split()
        t = t.zfill(2)
        x, y, d, r, u, v = map(int, rest)
        b = decode_late(t, x, y, d, r, u, v)
        late_stats['total_vleft'] += 1
        if b.has_legal_en_passant():
            late_ep_issues.append(("vleft_base_ep", t, x, y, d, b.board_fen()))

        # Check ALL legal moves from b
        for m in b.legal_moves:
            if b.is_castling(m):
                late_castling_issues.append(("vleft_castling", t, x, y, d, m.uci()))
            if b.is_capture(m):
                q = b.copy(stack=False); q.push(m)
                if q.castling_rights != b.castling_rights:
                    late_stats['direct_cap_lost_rights'] += 1
                    continue
                late_stats['direct_cap_kept'] += 1
                if b.piece_type_at(m.from_square) == 1 and (b.piece_type_at(m.to_square) == 1 or b.is_en_passant(m)):
                    late_anomalies.append(("DIRECT_PVP", t, x, y, d, m.uci(), b.board_fen()))
                min_p, anoms = check_30_board("direct_cap", t, x, y, d, q, m.uci())
                late_stats[f'direct_cap_minp_{min_p}'] += 1
                if min_p <= 12:
                    # Classify why min_p <= 12
                    k_from = b.piece_type_at(m.from_square)
                    k_to = b.piece_type_at(m.to_square)
                    late_12_cases[("direct", b.turn, c.square_name(x), c.square_name(y), k_from, k_to, m.from_square % 8, m.to_square % 8)] += 1
                for a in anoms:
                    if a[0] != "MIN_PAWNS_LE_12":
                        late_anomalies.append(a)
                continue

            # Quiet move m
            p = step_late(b, m)
            if p is None:
                late_stats['quiet_lost_rights'] += 1
                continue
            if p.has_legal_en_passant():
                late_ep_issues.append(("vleft_quiet_ep", t, x, y, d, m.uci(), p.ep_square, b.board_fen()))
            late_stats['quiet_kept'] += 1
            # Check if forcing check!
            if p.is_check() and not p.is_checkmate() and all(step_late(p, n) is None for n in p.legal_moves):
                late_stats['forced_check'] += 1
                for n in p.legal_moves:
                    q = p.copy(stack=False); q.push(n)
                    if q.castling_rights != p.castling_rights:
                        late_stats['forced_reply_lost_rights'] += 1
                        continue
                    assert p.is_capture(n)
                    late_stats['forced_reply_cap'] += 1
                    if p.piece_type_at(n.from_square) == 1 and (p.piece_type_at(n.to_square) == 1 or p.is_en_passant(n)):
                        late_anomalies.append(("FORCED_PVP", t, x, y, d, m.uci(), n.uci(), b.board_fen()))
                    min_p, anoms = check_30_board("forced_cap", t, x, y, d, q, m.uci() + " " + n.uci())
                    late_stats[f'forced_cap_minp_{min_p}'] += 1
                    if min_p <= 12:
                        k_from = p.piece_type_at(n.from_square)
                        k_to = p.piece_type_at(n.to_square)
                        late_12_cases[("forced", p.turn, c.square_name(x), c.square_name(y), k_from, k_to, n.from_square % 8, n.to_square % 8)] += 1
                    for a in anoms:
                        if a[0] != "MIN_PAWNS_LE_12":
                            late_anomalies.append(a)

print("late_stats:")
for k, v in sorted(late_stats.items()):
    print(f"  {k}: {v}")
print(f"\nlate_ep_issues ({len(late_ep_issues)}):", late_ep_issues[:5])
print(f"late_castling_issues ({len(late_castling_issues)}):", late_castling_issues[:5])
print(f"late_anomalies ({len(late_anomalies)}):")
for a in late_anomalies[:20]:
    print("  ANOMALY:", a)
print(f"\nlate_12_cases (all min_p <= 12 outcomes in wave4/late):")
for k, v in sorted(late_12_cases.items()):
    print(f"  {k}: {v}")
