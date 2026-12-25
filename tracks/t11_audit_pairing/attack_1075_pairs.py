import os, sys
from pathlib import Path
from collections import Counter
import chess as c

PAIRS_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/pairs')
PAWN31_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31')
sys.path.insert(0, str(PAWN31_DIR))
sys.path.insert(0, str(PAIRS_DIR))

os.chdir(PAIRS_DIR)
import proof
import filter as flt

# Load full.err (2617 boards) vs filter.log (1075 boards)
full_err_keys = set()
for line in (PAWN31_DIR / 'full.err').read_text().splitlines():
    tag, src, dst, raw, upper, lower = line.split()
    src, dst, raw, upper, lower = map(int, (src, dst, raw, upper, lower))
    b = flt.decode(tag, src, dst, raw, upper, lower)
    origin = (c.A6 if dst < c.A6 else c.A7) + src
    full_err_keys.add((tag, origin, dst, proof.key(b)))
print(f"full.err unique keys: {len(full_err_keys)}, bad (filter.log): {len(proof.bad)}")

# Check step.cpp's EXACT tested target domain for a board a given (t, x, y)
def in_step_domain(t, x, y, a):
    """Return (ok, reason) checking if board `a` is genuinely a tested target of step.cpp."""
    src = x % 8
    landing = y
    if a.turn != True:
        return False, "turn!=White"
    if not a.is_valid():
        return False, "invalid"
    if a.is_check():
        return False, "in_check"
    if a.occupied.bit_count() != 31:
        return False, "not_31_pieces"
    if a.castling_rights != proof.reservation(t):
        return False, "wrong_rights"
    if (t, str(src), str(landing)) not in proof.families:
        return False, f"not_in_families:{(t,src,landing)}"
    # Check x is empty
    if a.piece_at(x):
        return False, f"origin_x_occupied:{c.square_name(x)}"
    # Check displaced pawn at y
    if a.piece_at(y) != c.Piece(c.PAWN, c.BLACK):
        return False, "missing_displaced_pawn"
    # Check corner exclusion in step.cpp line 167-170
    if landing >= 40:
        if src == 0 and a.piece_type_at(56) == c.KNIGHT:
            return False, "corner_knight_a8"
        if src == 7 and a.piece_type_at(63) == c.KNIGHT:
            return False, "corner_knight_h8"
        if src == 0 and a.piece_at(48) == c.Piece(c.ROOK, c.BLACK):
            return False, "rook_on_a7_when_landing>=40"
        if src == 7 and a.piece_at(55) == c.Piece(c.ROOK, c.BLACK):
            return False, "rook_on_h7_when_landing>=40"
    # Check knights count: 2 Black, 1 White
    if len(a.pieces(c.KNIGHT, c.BLACK)) != 2 or len(a.pieces(c.KNIGHT, c.WHITE)) != 1:
        return False, "wrong_knight_counts"
    # Reconstruct mode m and verify every non-knight piece matches step.cpp's Loc::init
    # Verify queens, bishops, kings home
    init = c.Board()
    if a.kings != init.kings or a.queens != init.queens or a.bishops != init.bishops:
        return False, "sliders_or_kings_moved"
    # Check every knight sits on a valid slot of step.cpp (i.e. not on blocked squares)
    # Actually step.cpp's 36 slots are EVERY square NOT occupied by the 28 non-knight pieces!
    # Wait: 64 - 28 = 36!! Let's verify that!
    non_knights = a.occupied & ~a.knights
    if non_knights.bit_count() != 28:
        return False, f"non_knights={non_knights.bit_count()}"
    # Check pawns: all home except x (moved to y) and allowed opening steps
    # Check edge wings and f-pawns match valid modes in step.cpp lines 85-97
    protect = [int(t[0]), int(t[1])]
    home = [56, 63, 0, 7]
    for j, h in enumerate(home):
        pawn_sq = h ^ 8
        step_sq = h ^ 16
        side = j // 2  # 0=Black, 1=White
        col = c.BLACK if side == 0 else c.WHITE
        if side == 0 and src == h % 8:
            # This edge pawn was the capturing pawn
            # Wait: for src==0/7 and landing<40, origin was a6/h6, so a7/h7 is empty or has rook
            if landing >= 40:
                if a.piece_at(h) == c.Piece(c.ROOK, col):
                    digit = 2
                elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col):
                    digit = 3
                else:
                    return False, f"wing{j}_bad_rook_landing>=40"
            else:
                if a.piece_at(h) == c.Piece(c.ROOK, col):
                    digit = 2
                elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col):
                    digit = 3
                elif a.piece_at(pawn_sq) == c.Piece(c.ROOK, col):
                    digit = 4
                else:
                    return False, f"wing{j}_bad_rook_landing<40"
            if protect[side] == 1 + j % 2 and digit not in (0, 2):
                return False, f"wing{j}_violates_reservation"
            continue
        # Normal wing
        if a.piece_at(pawn_sq) == c.Piece(c.PAWN, col):
            if a.piece_at(h) == c.Piece(c.ROOK, col): digit = 0
            elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col): digit = 1
            else: return False, f"wing{j}_bad_rook_homepawn"
        elif a.piece_at(step_sq) == c.Piece(c.PAWN, col):
            if a.piece_at(h) == c.Piece(c.ROOK, col): digit = 2
            elif a.piece_at(h ^ 1) == c.Piece(c.ROOK, col): digit = 3
            elif a.piece_at(pawn_sq) == c.Piece(c.ROOK, col): digit = 4
            else: return False, f"wing{j}_bad_rook_steppedpawn"
            if side == 0 and landing == step_sq:
                return False, f"wing{j}_landing_conflict"
        else:
            return False, f"wing{j}_pawn_missing"
        if protect[side] == 1 + j % 2 and digit not in (0, 2):
            return False, f"wing{j}_violates_reservation"
    # Check f-pawns
    for side, (fp, fs) in enumerate([(53, 45), (13, 21)]):
        col = c.BLACK if side == 0 else c.WHITE
        if side == 0 and src == 5:
            continue
        if a.piece_at(fp) == c.Piece(c.PAWN, col):
            pass
        elif a.piece_at(fs) == c.Piece(c.PAWN, col):
            if not protect[side]:
                return False, f"f_step_unreserved_side{side}"
            if side == 0 and landing == 45:
                return False, "f6_landing_conflict"
        else:
            return False, f"f_pawn_missing_side{side}"
    return True, "ok"

d = proof.read(['a0.txt','a270.txt','a540.txt','a810.txt','split.txt'])
stats = Counter()
ep_p_issues = []
ep_g_issues = []
castling_issues = []
promo_issues = []
domain_issues = []
full_err_hits = Counter()
ply2_cap_rights_lost = []
ply1_cap_rights_lost = []
ply2_quiet_rights_lost = []
ply1_quiet_rights_lost = []
ply1_check_in_covered = []
ply2_check_in_extra = []
newseeds_other_ep_issues = []
newseeds_other_domain_issues = []

def newseeds_other(i, m, n, g):
    t, x, y, b = proof.rows[i]
    s = next(iter(b.pieces(2, True)))
    h = s ^ 17
    if b.piece_at(h) != c.Piece(2, False): return None
    for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
        a = b.copy(stack=False)
        a.set_piece_at(z, a.remove_piece_at(s))
        a.set_piece_at(s, a.remove_piece_at(h))
        if not proof.ok(t, x, y, a): continue
        seq = [m, c.Move(s, h), c.Move(z, s), n]
        try:
            q = proof.replay(a, [e.uci() for e in seq], True)
        except AssertionError:
            continue
        if proof.key(q) == proof.key(g):
            return a, seq, q
    return None

for i, (t, x, y, b) in enumerate(proof.rows):
    assert not b.is_check()
    assert not b.has_legal_en_passant()
    assert b.castling_rights == proof.reservation(t)
    ok_b, rsn_b = in_step_domain(t, x, y, b)
    if not ok_b:
        domain_issues.append(("row", i, t, x, y, rsn_b))

    for m in b.legal_moves:
        stats['ply1_total'] += 1
        if b.is_castling(m):
            castling_issues.append(("ply1", i, m.uci()))
        if m.promotion:
            promo_issues.append(("ply1", i, m.uci()))
        if b.is_en_passant(m):
            ep_p_issues.append(("ply1_ep_cap", i, m.uci()))

        q = b.copy(stack=False)
        q.push(m)
        if b.is_capture(m):
            if q.castling_rights != b.castling_rights:
                ply1_cap_rights_lost.append((i, t, x, y, m.uci(), b.piece_type_at(m.from_square), b.piece_type_at(m.to_square)))
            stats['ply1_cap'] += 1
            continue

        if q.castling_rights != b.castling_rights:
            ply1_quiet_rights_lost.append((i, t, x, y, m.uci()))
            stats['ply1_quiet_lost_rights'] += 1
            continue

        # Quiet rights-preserving move m -> q
        has_ep = q.has_legal_en_passant()
        if (i, m.uci()) in d:
            stats['ply1_covered'] += 1
            if has_ep:
                ep_p_issues.append(("ply1_covered_HAS_LEGAL_EP", i, t, c.square_name(x), c.square_name(y), m.uci(), c.square_name(q.ep_square), d[i, m.uci()]))
            if q.is_check():
                ply1_check_in_covered.append((i, m.uci()))
            fen, *seq = d[i, m.uci()]
            a = proof.start(t, fen)
            ok_a, rsn_a = in_step_domain(t, x, y, a)
            if not ok_a:
                domain_issues.append(("covered_start", i, t, x, y, m.uci(), rsn_a, fen))
            if (t, x, y, proof.key(a)) in full_err_keys:
                full_err_hits['covered_uses_filter1542'] += 1
            r = proof.replay(a, seq)
            assert proof.key(r) == proof.key(q)
            if r.has_legal_en_passant() != q.has_legal_en_passant():
                ep_p_issues.append(("ply1_covered_EP_MISMATCH", i, t, c.square_name(x), c.square_name(y), m.uci(), q.ep_square, r.ep_square, seq))
            continue

        # Not in covered -> extra
        stats['ply1_extra'] += 1
        if has_ep:
            ep_p_issues.append(("ply1_extra_HAS_LEGAL_EP", i, t, c.square_name(x), c.square_name(y), m.uci(), c.square_name(q.ep_square)))
        assert not q.is_check()
        assert not q.is_checkmate() and not q.is_stalemate()
        for n in q.legal_moves:
            stats['ply2_total'] += 1
            if q.is_castling(n):
                castling_issues.append(("ply2", i, m.uci(), n.uci()))
            if n.promotion:
                promo_issues.append(("ply2", i, m.uci(), n.uci()))
            if q.is_en_passant(n):
                ep_g_issues.append(("ply2_ep_cap", i, t, c.square_name(x), c.square_name(y), m.uci(), n.uci()))

            g = q.copy(stack=False)
            g.push(n)
            if q.is_capture(n):
                if g.castling_rights != q.castling_rights:
                    ply2_cap_rights_lost.append((i, t, x, y, m.uci(), n.uci(), q.piece_type_at(n.from_square), q.piece_type_at(n.to_square)))
                    stats['ply2_cap_lost_rights'] += 1
                    continue
                stats['ply2_cap_kept_rights'] += 1
                if not proof.locks(t, x, y, b):
                    w = newseeds_other(i, m, n, g)
                    if w:
                        a2, seq2, r2 = w
                        ok_a2, rsn_a2 = in_step_domain(t, x, y, a2)
                        if not ok_a2:
                            newseeds_other_domain_issues.append((i, t, x, y, m.uci(), n.uci(), rsn_a2))
                        if (t, x, y, proof.key(a2)) in full_err_keys:
                            full_err_hits['newseeds_other_uses_filter1542'] += 1
                        if g.has_legal_en_passant() or r2.has_legal_en_passant():
                            newseeds_other_ep_issues.append((i, m.uci(), n.uci()))
                        stats['ply2_cap_joined'] += 1
                continue

            if g.castling_rights != q.castling_rights:
                ply2_quiet_rights_lost.append((i, t, x, y, m.uci(), n.uci()))
                stats['ply2_quiet_lost_rights'] += 1
                continue

            # Quiet rights-preserving ply 2 move n -> g
            stats['ply2_quiet_kept'] += 1
            if g.has_legal_en_passant():
                ep_g_issues.append(("ply2_quiet_HAS_LEGAL_EP", i, t, c.square_name(x), c.square_name(y), m.uci(), n.uci(), c.square_name(g.ep_square)))
            if g.is_check():
                ply2_check_in_extra.append((i, m.uci(), n.uci()))
            if not proof.locks(t, x, y, b):
                res = proof.other(i, m, n, g)
            elif q.piece_type_at(n.from_square) == 2:
                res = proof.knight(t, x, y, b, m, n, g)
            else:
                res = proof.lock(i, m, n, g)
            assert res is not None, f"UNPAIRED PLY 2 QUIET: {i} {m} {n}"
            a, seq = res
            ok_a, rsn_a = in_step_domain(t, x, y, a)
            if not ok_a:
                domain_issues.append(("extra_ply2_start", i, t, x, y, m.uci(), n.uci(), rsn_a, a.board_fen()))
            if (t, x, y, proof.key(a)) in full_err_keys:
                full_err_hits['extra_ply2_uses_filter1542'] += 1
            r = proof.replay(a, [w.uci() for w in seq])
            assert proof.key(r) == proof.key(g)
            if r.has_legal_en_passant() != g.has_legal_en_passant():
                ep_g_issues.append(("ply2_quiet_EP_MISMATCH", i, t, c.square_name(x), c.square_name(y), m.uci(), n.uci(), g.ep_square, r.ep_square))

print("=== STATS ===")
for k, v in sorted(stats.items()):
    print(f"  {k}: {v}")
print(f"full_err_hits (uses 1542 filter.py-resolved starts): {full_err_hits}")
print(f"ep_p_issues ({len(ep_p_issues)}):", ep_p_issues[:10])
print(f"ep_g_issues ({len(ep_g_issues)}):", ep_g_issues[:10])
print(f"castling_issues ({len(castling_issues)}):", castling_issues[:10])
print(f"promo_issues ({len(promo_issues)}):", promo_issues[:10])
print(f"domain_issues ({len(domain_issues)}):", domain_issues[:10])
print(f"newseeds_other_domain_issues ({len(newseeds_other_domain_issues)}):", newseeds_other_domain_issues[:10])
print(f"newseeds_other_ep_issues ({len(newseeds_other_ep_issues)}):", newseeds_other_ep_issues[:10])
print(f"ply1_cap_rights_lost ({len(ply1_cap_rights_lost)}):", ply1_cap_rights_lost[:5])
print(f"ply2_cap_rights_lost ({len(ply2_cap_rights_lost)}):", ply2_cap_rights_lost[:5])
print(f"ply1_check_in_covered ({len(ply1_check_in_covered)}):", ply1_check_in_covered[:5])
print(f"ply2_check_in_extra ({len(ply2_check_in_extra)}):", ply2_check_in_extra[:5])
