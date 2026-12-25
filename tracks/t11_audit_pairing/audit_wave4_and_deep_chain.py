import os, sys, glob, subprocess
from pathlib import Path
from collections import Counter
import chess as c

FOUR_DIAG = Path('/Users/computer/checkmate-work/tracks/t11_audit_pairing/c47_run')
LATE_DIR = FOUR_DIAG / 'wave4' / 'late'
MIRROR_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror')

print("=== 1. AUDIT wave4/late/runner.py DOMAIN CHECK (incl. rook k^1 staging!) ===")
H = [56, 63, 0, 7]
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
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
    return b

def in_valid_cpp_domain(t, x, y, d, b):
    """Exact target domain check for wave4/late/valid.cpp."""
    tag = [int(t[0]), int(t[1])]
    l = int(d < 32)
    s = (8 if l else 48) + d % 8
    wing = 0 if x == 48 else (1 if x == 55 else -1)
    corner = wing >= 0 and tag[0] != wing + 1
    if b.turn != (d >= 32): return False, "turn"
    if not b.is_valid() or b.is_check(): return False, "invalid/check"
    if b.occupied.bit_count() != 31: return False, "count"
    if len(b.pieces(2, False)) != 2 or len(b.pieces(2, True)) != 1: return False, "knights"
    init = c.Board()
    if b.kings != init.kings or b.queens != init.queens or b.bishops != init.bishops: return False, "sliders"
    # Check rooks are strictly on allowed {h, h^1, h^8} squares!
    for j, h in enumerate(H):
        col = c.BLACK if j < 2 else c.WHITE
        rk_mask = b.rooks & b.occupied_co[col] & ((1 << h) | (1 << (h ^ 1)) | (1 << (h ^ 8)))
        if rk_mask.bit_count() != 1:
            return False, f"ROOK_OUTSIDE_WING_{j}:rooks={bin(b.rooks & b.occupied_co[col])}"
        rk = rk_mask.bit_length() - 1
        if tag[j // 2] == 1 + j % 2 and rk != h:
            return False, f"ROOK_MOVED_RESERVED_{j}"
        if j == wing:
            if corner and rk != (h ^ 1): return False, f"WING_CORNER_ROOK_{j}"
            if not corner and rk != h: return False, f"WING_RES_ROOK_{j}"
        if rk == (h ^ 8):
            # Must have edge pawn stepped (or moved as s)
            if b.piece_at(h ^ 8) != c.Piece(c.ROOK, col): return False, "impossible"
            if (h ^ 8) != s and b.piece_at(h ^ 16) != c.Piece(c.PAWN, col):
                return False, f"ROOK_ON_PAWN_SQ_WITHOUT_STEP_{j}"
    if corner and b.piece_type_at(x + 8) != c.KNIGHT:
        return False, "NO_CORNER_KNIGHT"
    # Check ban squares (origin s if not special, middle square if double)
    special = (s % 8 in (0, 7)) or (s % 8 == 5 and tag[l] != 0)
    if not special and b.piece_at(s): return False, "ORIGIN_OCCUPIED"
    if abs(s - d) == 16 and b.piece_at((s + d) // 2): return False, "MID_OCCUPIED"
    return True, "ok"

def rkey(b):
    return b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns, b.bishops, b.queens, b.kings, b.turn, b.castling_rights
def rstep(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    if b.castling_rights == q.castling_rights: return q
def rstage(b, e, z):
    q = b.copy(stack=False); q.set_piece_at(z, q.remove_piece_at(e)); return q

# Test rook k^1 staging specifically across ALL 28,216 rows of wave4/late!
rook_k1_bad = []
rook_k1_used = 0
for tag in ['01','02','10','11','12','20','21','22']:
    vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
    rows = []
    for l in vleft_lines:
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        rows.append((t, x, y, d, decode_late(t, x, y, d, r, u, v)))
    bad = {(t, x, y, d, rkey(b)) for t, x, y, d, b in rows}
    def good(t, x, y, d, b):
        s = (8 if d < 32 else 48) + d % 8
        if (s % 8 not in [0, 7] and not (s % 8 == 5 and t[int(d < 32)] != '0')) and b.piece_at(s): return False
        if abs(s - d) == 16 and b.piece_at((s + d) // 2): return False
        if x != 53 and int(t[0]) != (1 if x == 48 else 2) and b.piece_type_at(x + 8) != 2: return False
        return b.is_valid() and not b.is_check() and (t, x, y, d, rkey(b)) not in bad

    for i, (t, x, y, d, b) in enumerate(rows):
        # Check if any rook of (not b.turn) is on a2/h2/a7/h7 (i.e. not on rank 1/8) and k^1 is empty!
        for k in b.pieces(4, not b.turn):
            if b.castling_rights & (1 << k): continue
            if k // 8 in (1, 6):  # rook on rank 2 or 7 (digit == 4)!
                # Check if k^1 could EVER pass good(t, x, y, d, g)!
                for e in b.pieces(2, b.turn):
                    for w in c.scan_forward(c.BB_KNIGHT_ATTACKS[e] & ~b.occupied):
                        a = rstage(b, e, w)
                        if a.piece_at(k ^ 1): continue
                        g = rstage(a, k, k ^ 1)
                        if good(t, x, y, d, g):
                            ok_g, rsn_g = in_valid_cpp_domain(t, x, y, d, g)
                            if not ok_g:
                                rook_k1_bad.append((tag, i, t, c.square_name(x), c.square_name(y), c.square_name(d), c.square_name(k), c.square_name(k^1), rsn_g))
            else:
                # Rook on rank 1 or 8: check if staging k -> k^1 could ever violate valid.cpp domain!
                if not b.piece_at(k ^ 1):
                    g = rstage(b, k, k ^ 1)
                    if good(t, x, y, d, g):
                        ok_g, rsn_g = in_valid_cpp_domain(t, x, y, d, g)
                        if not ok_g:
                            rook_k1_bad.append((tag, i, t, c.square_name(x), c.square_name(y), c.square_name(d), c.square_name(k), c.square_name(k^1), rsn_g))

print(f"runner.py rook k^1 domain violations across all 28,216 vleft rows: {len(rook_k1_bad)}")
for item in rook_k1_bad[:10]:
    print("  VIOLATION:", item)

print("\n=== 2. EXHAUSTIVE PRE-D PAWN-CAPTURE TOPOLOGY CHECK FOR reduction.md ===")
# Check ALL possible pre-D pawn configurations of the 4 home diagonals (including all permitted opening single steps on a, h, f for both sides),
# AND EVERY possible second capture involving at least one officer (officer takes pawn, pawn takes officer on adjacent file, officer takes officer).
S_home = {(0, 1), (5, 4), (5, 6), (7, 6)}
A_home = {(y, tuple(sorted([x, z]))) for x, y in S_home for z in range(8) if z not in (x, y)}
B_home = {(w, tuple(sorted([x, y]))) for x, y in S_home for w in range(8) if w != x and abs(w - y) == 1}
AB_home = A_home | B_home

preD_anomalies = []
preD_checked = 0
for x, y in sorted(S_home):
    # Permitted opening single steps before D: Upper a7(0), f7(5), h7(7) [except x]; Lower a2(0), f2(5), h2(7)
    u_step_files = [f for f in (0, 5, 7) if f != x]
    l_step_files = [0, 5, 7]
    for umask in range(1 << len(u_step_files)):
        for lmask in range(1 << len(l_step_files)):
            # Build pawn dict: file -> list of (rank 0..5, color 1=Lower/2=Upper)
            pawns = {}
            for f in range(8):
                lst = []
                lr = 1 if (f in l_step_files and (lmask >> l_step_files.index(f) & 1)) else 0
                lst.append((lr, 1))
                if f != x:
                    ur = 4 if (f in u_step_files and (umask >> u_step_files.index(f) & 1)) else 5
                    lst.append((ur, 2))
                if f == y:
                    lst.append((4, 2))  # displaced Upper pawn on rank 6 (index 4)
                pawns[f] = sorted(lst)

            # Generate EVERY possible Capture 2 involving an officer:
            # (a) Officer takes any existing pawn (except displaced pawn or Lower Y-pawn -> check ALL!)
            # (b) Any existing pawn captures an officer diagonally forward (onto an empty square on adjacent file!)
            transitions = []
            for f in range(8):
                for idx, (rk, col) in enumerate(pawns[f]):
                    # Officer takes this pawn
                    p2 = {ff: list(v) for ff, v in pawns.items()}
                    p2[f].pop(idx)
                    transitions.append((f"off_takes_f{f}r{rk+2}c{col}", f, col, p2))
                    # This pawn takes officer on adjacent file df in (-1, +1)
                    nr = rk + (1 if col == 1 else -1)
                    if 0 <= nr <= 5:
                        for df in (-1, 1):
                            nf = f + df
                            if 0 <= nf < 8 and all(r != nr for r, _ in pawns[nf]):
                                p2 = {ff: list(v) for ff, v in pawns.items()}
                                p2[f].pop(idx)
                                p2[nf] = sorted(p2[nf] + [(nr, col)])
                                transitions.append((f"p_f{f}r{rk+2}c{col}_to_f{nf}r{nr+2}", f, col, p2))

            for desc, src_f, src_col, p2 in transitions:
                preD_checked += 1
                # Analyze blocked pawns
                min_p = 0
                invs = []
                counts = []
                for f in range(8):
                    ws = [r for r, col in p2[f] if col == 1]
                    bs = [r for r, col in p2[f] if col == 2]
                    if ws and bs and min(bs) < max(ws):
                        invs.append((f, p2[f]))
                    nb = sum(1 for r in ws if any(b > r for b in bs)) + sum(1 for r in bs if any(w < r for w in ws))
                    min_p += nb
                    counts.append(nb)
                if invs:
                    preD_anomalies.append(("PRE_D_INVERSION", (x, y), desc, invs))
                elif min_p == 12:
                    # Must be Officer takes Lower Y-pawn OR Lower Y-pawn takes officer on X!
                    is_off_Y = desc.startswith(f"off_takes_f{y}") and src_col == 1
                    is_Y_to_X = desc.startswith(f"p_f{y}") and src_col == 1 and f"_to_f{x}" in desc
                    if not (is_off_Y or is_Y_to_X):
                        preD_anomalies.append(("PRE_D_UNEXPECTED_12", (x, y), desc, counts))
                elif min_p == 13:
                    if sorted(counts) != [0, 0, 2, 2, 2, 2, 2, 3]:
                        preD_anomalies.append(("PRE_D_BAD_MULT_13", (x, y), desc, counts))
                    else:
                        tr = counts.index(3)
                        holes = tuple(f for f in range(8) if counts[f] == 0)
                        if (tr, holes) not in AB_home:
                            preD_anomalies.append(("PRE_D_OUTSIDE_AB27", (x, y), desc, (tr, holes)))

print(f"Pre-D transitions exhaustively tested: {preD_checked}, anomalies: {len(preD_anomalies)}")
for a in preD_anomalies[:10]:
    print("  ANOMALY:", a)

print("\n=== 3. AUDIT Mirror-Proof verify.py last() RETRACTION COMPLETENESS ===")
# Check whether ANY of the 41 forced-starter keys in Rights-Counts.csv or 34 forced keys in prove.py
# could have a predecessor missed by verify.py's last() (e.g. uncapturing a non-knight, un-promoting, un-en-passant, un-castling)
sys.path.insert(0, str(MIRROR_DIR))
os.chdir(MIRROR_DIR)
import verify as mverify
import lockproof

# Check all 41 forced-starter roots in verify.py:
# In verify.py, all 33 placements have 16 pawns, 30 pieces (2 knights missing, all other officers present: 2Q, 4R, 4B, 2K)!
for line in Path('Residual-47.txt').read_text().splitlines():
    i, t, x, y, z, d = line.split(maxsplit=5)
    b = c.Board(d)
    assert b.occupied.bit_count() == 30
    assert b.pawns.bit_count() == 16
    assert len(b.pieces(c.QUEEN, 0)) == len(b.pieces(c.QUEEN, 1)) == 1
    assert len(b.pieces(c.ROOK, 0)) == len(b.pieces(c.ROOK, 1)) == 2
    assert len(b.pieces(c.BISHOP, 0)) == len(b.pieces(c.BISHOP, 1)) == 2
    assert len(b.pieces(c.KNIGHT, 0)) == len(b.pieces(c.KNIGHT, 1)) == 1
    assert b.kings == (c.BB_E1 | c.BB_E8)
print("All 33 placements have 16 pawns, 2Q, 4R, 4B, 2K (both home on e1/e8), 2N -> ONLY knights were ever captured, ZERO promotions possible, ZERO castling happened!")
# Wait: what about un-en-passant in last()? Since all 16 pawns are still on the board, NO pawn was ever captured (including en passant)!
# What about un-capturing a knight by a NON-PAWN (e.g., Rook/Queen/Bishop/King/Knight taking a knight) in last()?!
# WAIT A SECOND!! CHECK verify.py LINE 32!!
print("HOLD ON! Checking verify.py line 30-32: does last() allow a NON-PAWN to un-capture a knight?!")
# Let's inspect all 41 forced-starter roots with a FULL non-pawn-uncapture-enabled last_full()!
def last_full(b):
    side = not b.turn
    missing_enemy_knight = (len(b.pieces(c.KNIGHT, not side)) == 1)
    for i in c.scan_forward(b.occupied_co[side]):
        t = b.piece_type_at(i)
        if t == c.KING and b.castling_rights & b.occupied_co[side]: continue
        if t == c.ROOK and b.castling_rights >> i & 1: continue
        if t == c.PAWN:
            j = i + (-8 if side else 8)
            if j // 8 in (0, 7): continue
            origins = [(j, False)]
            if i // 8 == (3 if side else 4) and not b.piece_at(j): origins.append((2 * j - i, False))
            if missing_enemy_knight:
                origins.extend((k, True) for k in c.scan_forward(c.BB_PAWN_ATTACKS[not side][i]))
        else:
            # ALLOW BOTH quiet AND un-capturing a missing enemy knight!
            origins = []
            for k in c.scan_forward(b.attacks_mask(i)):
                origins.append((k, False))
                if missing_enemy_knight:
                    origins.append((k, True))
        for j, take in origins:
            if b.piece_at(j): continue
            a = b.copy(stack=False); a.turn = side
            a.set_piece_at(j, a.remove_piece_at(i))
            if take: a.set_piece_at(i, c.Piece(c.KNIGHT, not side))
            if a.was_into_check(): continue
            # Note: verify.py line 38 only checked `attackers_mask(side, king(not side)) & a.knights` (a superset!)
            # Check if a.is_legal(Move(j, i))
            mv = c.Move(j, i)
            if not a.is_legal(mv): continue
            if len(a.pieces(c.KNIGHT, not side)) == 2:
                # Could 16 pawns with < 8 files on `side` still have been reached if an enemy knight was captured by `side`'s pawn earlier? No, if `side` lost 0 enemy knights, `side` made 0 captures, so all 8 of `side`'s pawns MUST be on their 8 original files!
                if len({k % 8 for k in a.pieces(c.PAWN, side)}) < 8: continue
            yield a, c.square_name(j) + c.square_name(i), take, t

# Compare last() vs last_full() on ALL 41 forced-starter keys in Rights-Counts.csv!
import csv as csvmod
extra_nonpawn_uncaps = []
for r in csvmod.DictReader(open('Rights-Counts.csv')):
    if r['possible_starters'] == 'Both': continue
    b = c.Board(r['normalized_fen4'] + ' 0 1')
    orig_preds = {(a.board_fen(), m, tk) for a, m, tk in mverify.last(b)}
    full_preds = {(a.board_fen(), m, tk, pt) for a, m, tk, pt in last_full(b)}
    for bf, m, tk, pt in full_preds:
        if (bf, m, tk) not in orig_preds:
            extra_nonpawn_uncaps.append((r['family'], r['castling_rights'], m, pt, bf))
print(f"Extra non-pawn un-captures at depth 1 of 41 forced-starter keys: {len(extra_nonpawn_uncaps)}")
for item in extra_nonpawn_uncaps[:10]:
    print("  EXTRA:", item)
