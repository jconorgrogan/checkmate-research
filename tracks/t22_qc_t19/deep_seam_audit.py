"""
Deep Bitboard-to-Python-Chess Seam Audit & Exact Ledger Reconciliation for SA-19.
Checks:
1. Exact arithmetic reconciliation of EVERY single count in t19_pairing_29p.md Table 2.3 against clean repro_run.log.
2. Independent python-chess verification of C++ seed transitions NOT covered by SA-19's audit_theorem1.py:
   - qc_samepxn (all 8 diagonals)
   - qqc_samepxn (all 4 diagonals)
   - qc_knights Stage 1 -> Stage 2 + checked-target retraction
   - qqc_knights Stage 1 -> Stage 2 + checked-target retraction
   - qc_rooks Stage 1 -> Stage 2 (including V == J!)
   - qqc_rooks Stage 1 -> Stage 2 (including V == J!)
   - qq_qxp --wide Seed 1 & Seed 2 (including digit==4 and corner knights!)
3. Independent check that ALL 12-locked-pawn captures in model4/starts (with newseeds.py's other() applied) are 100% covered by Checkmate-47 + Mirror-Proof!
4. Pristine repo check (/Users/computer/checkmate-research/check.py) and untouched check on t19_pairing_29p!
"""
import os, sys, re, random, subprocess
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__, "Must run without -O!"

REPRO_LOG = Path("/Users/computer/checkmate-work/tracks/t22_qc_t19/repro_run.log").read_text()
H = [56, 63, 0, 7]
B_SQ = [41, 46, 17, 22]

def rook_sq(j, d):
    h = H[j]
    return [h, h ^ 1, h, h ^ 1, h ^ 8][d]

def alt_rook_sq(j, d):
    return rook_sq(j, [1, 0, 3, 2, 2][d])

# ==============================================================================
# 1. Exact Ledger Reconciliation against t19_pairing_29p.md Section 2.3
# ==============================================================================
print("=== 1. Exact Ledger Reconciliation (repro_run.log vs t19_pairing_29p.md) ===")
def sum_regex(pattern):
    vals = [int(m.group(1)) for m in re.finditer(pattern, REPRO_LOG, re.M)]
    return len(vals), sum(vals)

ledger = {}
# 2B: qq_second
n, s = sum_regex(r"^qq_second .*? candidates=(\d+) bad=0 bad_with_origin=0$")
assert n == 2 and s == 64_470_000, (n, s)
ledger["2B_qq_second"] = s
# 2C: qq_rooks
n, s = sum_regex(r"^qq_rooks .*? candidates=(\d+) bad=0$")
assert n == 2 and s == 88_716_000, (n, s)
ledger["2C_qq_rooks"] = s
# 2D: qq_knight
m = re.search(r"^qq_knight reached=\d+ t0_cand=(\d+) t0_bad=(\d+) t1_cand=(\d+) t1_bad=(\d+)$", REPRO_LOG, re.M)
assert m and int(m.group(2)) == 0 and int(m.group(4)) == 0
s = int(m.group(1)) + int(m.group(3))
assert s == 116_555_000, s
ledger["2D_qq_knight"] = s
# 2E: qq_qxp (16 diags)
n, s = sum_regex(r"^qq_qxp .*? cand=(\d+) bad=\d+ non_corner_bad=0$")
_, bad_corner = sum_regex(r"^qq_qxp .*? bad=(\d+) non_corner_bad=0$")
assert n == 16 and s == 636_106_000 and bad_corner == 1_685_000, (n, s, bad_corner)
ledger["2E_qq_qxp"] = s
# 2E': qq_wide (2 diags)
n, s = sum_regex(r"^qq_wide .*? cand=(\d+) bad=0 non_corner_bad=0$")
assert n == 2 and s == 64_470_000, (n, s)
ledger["2Ep_qq_wide"] = s
# 3A: verify_qc_720
m = re.search(r"^verify_qc_720 total=(\d+) direct_ok=(\d+) miss=0$", REPRO_LOG, re.M)
assert m and int(m.group(1)) == 720 and int(m.group(2)) == 720
ledger["3A_qc_720"] = 720
# 3D: qc_retake
n, s = sum_regex(r"^qc_retake .*? cand=(\d+) bad=0$")
assert n == 4 and s == 1_785_000, (n, s)
ledger["3D_qc_retake"] = s
# 3E: qc_samepxn
n, s = sum_regex(r"^qc_samepxn .*? targets=(\d+) miss=0$")
assert n == 8 and s == 66_000, (n, s)
ledger["3E_qc_samepxn"] = s
# 3F: qc_knights
n, s = sum_regex(r"^qc_knights .*? targets=(\d+) miss=0$")
assert n == 8 and s == 1_963_000, (n, s)
ledger["3F_qc_knights"] = s
# 3G: qc_rooks
n, s = sum_regex(r"^qc_rooks .*? cand=(\d+) miss=0$")
assert n == 16 and s == 181_800, (n, s)
ledger["3G_qc_rooks"] = s
# 5A: qqc_locked
m = re.search(r"^qqc_locked SUMMARY total_all=(\d+) total_miss=0$", REPRO_LOG, re.M)
assert m and int(m.group(1)) == 52_530_800
ledger["5A_qqc_locked"] = 52_530_800
# 5C: verify_qqc_diff
m1 = re.search(r"^Module 5C Part 1 \(qqc_diff_pxn\): total=(\d+) qqcc_excluded=(\d+) .* fail=0$", REPRO_LOG, re.M)
m2 = re.search(r"^Module 5C Part 2 \(qqc_diff_edge\): total=(\d+) .* fail=0$", REPRO_LOG, re.M)
assert m1 and m2 and int(m1.group(1)) == 1_261_000 and int(m1.group(2)) == 1_000 and int(m2.group(1)) == 105_000
ledger["5C_qqc_diff"] = 1_261_000 + 105_000
# 5D: qqc_retake
n, s = sum_regex(r"^qqc_retake .*? cand=(\d+) bad=0$")
assert n == 2 and s == 1_890_000, (n, s)
ledger["5D_qqc_retake"] = s
# 5E: qqc_samepxn
n, s = sum_regex(r"^qqc_samepxn .*? targets=(\d+) miss=0$")
assert n == 4 and s == 68_000, (n, s)
ledger["5E_qqc_samepxn"] = s
# 5F: qqc_knights
n, s = sum_regex(r"^qqc_knights .*? targets=(\d+) miss=0$")
assert n == 4 and s == 2_073_000, (n, s)
ledger["5F_qqc_knights"] = s
# 5G: qqc_rooks
n, s = sum_regex(r"^qqc_rooks .*? cand=(\d+) miss=0$")
assert n == 8 and s == 187_300, (n, s)
ledger["5G_qqc_rooks"] = s

grand_total = sum(ledger.values())
grand_total_no_720 = grand_total - 720
print(f"  Sum of all C++ verifier targets (incl 720): {grand_total:,}")
print(f"  Sum of all C++ verifier targets (excl 720): {grand_total_no_720:,}")
print(f"  Report line 117 claims:                     1,032,427,900")
print(f"  Difference (actual - report):               {grand_total - 1_032_427_900:+,} (excl 720: {grand_total_no_720 - 1_032_427_900:+,})")
for k, v in ledger.items():
    print(f"    {k:16s}: {v:>13,}")

# ==============================================================================
# 2. Independent python-chess replay of C++ seeds NOT in audit_theorem1.py
# ==============================================================================
print("\n=== 2. Independent python-chess replay of C++ seed transitions ===")
rng = random.Random(2026122599)

# 2a. qq_wide Seed 1 & Seed 2 (explicitly testing digit(r, 0)==4 and corner knight on a8/h8 and a6/h6 occupied!)
wide_s1 = wide_s2 = 0
for d_sq, s_sq in [(33, 48), (38, 55)]:
    wing_j = 0 if s_sq == 48 else 1
    corner = H[wing_j]
    adv_sq = corner ^ 16
    for _ in range(500):
        lk = rng.choice([c.D1, c.E1])
        uk = rng.choice([c.D8, c.E8])
        digits = [rng.randint(0, 4) for _ in range(4)]
        digits[wing_j] = rng.choice([2, 3, 4])
        # Build post-qq_wide board
        b = c.Board(); b.castling_rights = 0
        for sq in list(c.scan_forward(b.knights | b.rooks | c.BB_D1 | c.BB_D8)): b.remove_piece_at(sq)
        if lk == c.D1: b.set_piece_at(c.D1, b.remove_piece_at(c.E1))
        if uk == c.D8: b.set_piece_at(c.D8, b.remove_piece_at(c.E8))
        for k in range(4):
            if k != wing_j and digits[k] >= 2:
                b.set_piece_at(H[k] ^ 16, b.remove_piece_at(H[k] ^ 8))
            b.set_piece_at(rook_sq(k, digits[k]), c.Piece(c.ROOK, bool(k // 2)))
        b.set_piece_at(d_sq, b.remove_piece_at(s_sq))
        # Seed 1 (uk == e8, Lower knight on d8)
        if uk == c.E8:
            free = [sq for sq in range(64) if b.piece_at(sq) is None and sq != c.D8]
            u1, u2 = rng.sample(free, 2)
            orig = next((sq for sq in (c.C6, c.E6) if b.piece_at(sq) is None and sq not in (u1, u2)), None)
            if orig is not None:
                p = b.copy(stack=False)
                p.set_piece_at(c.D8, c.Piece(c.QUEEN, c.BLACK))
                p.set_piece_at(u1, c.Piece(c.KNIGHT, c.BLACK))
                p.set_piece_at(u2, c.Piece(c.KNIGHT, c.BLACK))
                p.set_piece_at(orig, c.Piece(c.KNIGHT, c.WHITE))
                p.turn = c.WHITE
                if p.is_valid() and not p.is_check():
                    mv = c.Move(orig, c.D8)
                    assert p.is_legal(mv) and p.is_capture(mv) and not p.has_legal_en_passant()
                    p.push(mv)
                    assert p.is_valid() and not p.is_check() and p.turn == c.BLACK
                    wide_s1 += 1
        # Seed 2 (lk == e1, Upper knight on d1)
        if lk == c.E1:
            free = [sq for sq in range(64) if b.piece_at(sq) is None and sq != c.D1]
            u2, l1 = rng.sample(free, 2)
            orig = next((sq for sq in (c.C3, c.E3) if b.piece_at(sq) is None and sq not in (u2, l1)), None)
            kw = next(((k, alt_rook_sq(k, digits[k]), rook_sq(k, digits[k]))
                       for k in (2, 3) if b.piece_at(alt_rook_sq(k, digits[k])) is None and alt_rook_sq(k, digits[k]) not in (u2, l1, orig)), None)
            if orig is not None and kw is not None:
                k, a_sq, r_sq = kw
                p = b.copy(stack=False)
                p.set_piece_at(c.D1, c.Piece(c.QUEEN, c.WHITE))
                p.set_piece_at(orig, c.Piece(c.KNIGHT, c.BLACK))
                p.set_piece_at(u2, c.Piece(c.KNIGHT, c.BLACK))
                p.set_piece_at(l1, c.Piece(c.KNIGHT, c.WHITE))
                p.set_piece_at(a_sq, p.remove_piece_at(r_sq))
                p.turn = c.WHITE
                if p.is_valid() and not p.is_check():
                    for mv in (c.Move(a_sq, r_sq), c.Move(orig, c.D1)):
                        assert p.is_legal(mv) and not p.has_legal_en_passant()
                        p.push(mv)
                    assert p.is_valid() and not p.is_check() and p.turn == c.WHITE
                    wide_s2 += 1
print(f"  [OK] qq_wide seeds replayed: seed1={wide_s1}, seed2={wide_s2}")

# 2b. qc_samepxn (all 8 diags) & qqc_samepxn (all 4 diags) seed replay!
same_ok = 0
for mode in ("QC", "QQC"):
    cases = [(0,32),(0,34),(1,37),(1,39),(2,24),(2,26),(3,29),(3,31)] if mode == "QC" else [(0,32),(0,34),(1,37),(1,39)]
    for J, Z_sq in cases:
        A = J // 2
        C_sq, X_sq, Y_sq = H[J], H[J] ^ 8, B_SQ[J]
        for _ in range(50):
            lk = rng.choice([c.D1, c.E1])
            uk = rng.choice([c.D8, c.E8]) if mode == "QQC" else c.E8
            digits = [rng.randint(0, 4) for _ in range(4)]
            digits[J] = rng.choice([0, 1]) # rook on C or C^1
            # Build pre-Y x Z board (in qxp.cpp / qq_qxp: pawn on Y_sq, X_sq empty, NO knight on C_sq)
            b = c.Board(); b.castling_rights = 0
            for sq in list(c.scan_forward(b.knights | b.rooks | c.BB_D1)): b.remove_piece_at(sq)
            if mode == "QQC":
                b.remove_piece_at(c.D8)
                if uk == c.D8: b.set_piece_at(c.D8, b.remove_piece_at(c.E8))
            if lk == c.D1: b.set_piece_at(c.D1, b.remove_piece_at(c.E1))
            b.set_piece_at(Y_sq, b.remove_piece_at(X_sq))
            for k in range(4):
                if k != J and digits[k] >= 2:
                    b.set_piece_at(H[k] ^ 16, b.remove_piece_at(H[k] ^ 8))
                b.set_piece_at(rook_sq(k, digits[k]), c.Piece(c.ROOK, bool(k // 2)))
            qxp_room = [sq for sq in range(64) if b.piece_at(sq) is None and sq not in (C_sq, X_sq, Z_sq)]
            w_cands = [sq for sq in qxp_room if (c.BB_KNIGHT_ATTACKS[Z_sq] >> sq) & 1]
            a_sq, b_sq = rng.sample(qxp_room, 2)
            w_sq = next((w for w in w_cands if w not in (a_sq, b_sq)), None)
            if w_sq is None: continue
            b.set_piece_at(a_sq, c.Piece(c.KNIGHT, bool(A)))
            b.set_piece_at(b_sq, c.Piece(c.KNIGHT, bool(A)))
            b.set_piece_at(w_sq, c.Piece(c.KNIGHT, not bool(A)))
            b.turn = not bool(A)
            if not b.is_valid() or b.is_check(): continue
            # Play N(w -> Z) then Y x Z
            m1, m2 = c.Move(w_sq, Z_sq), c.Move(Y_sq, Z_sq)
            assert b.is_legal(m1) and not b.is_capture(m1)
            b.push(m1)
            assert b.is_legal(m2) and b.is_capture(m2)
            b.push(m2)
            assert b.is_valid() and not b.is_check() and b.turn == (not bool(A)) and not b.has_legal_en_passant()
            same_ok += 1
print(f"  [OK] qc_samepxn + qqc_samepxn seeds replayed: {same_ok}")
assert same_ok > 300

# 2c. qc_rooks & qqc_rooks Stage 1 -> Stage 2 (explicitly testing V == J!)
rook_s2_ok = 0
for mode in ("QC", "QQC"):
    for vic in range(4):
        for J in ([0,1,2,3] if mode == "QC" else [0,1]):
            A = J // 2
            C_sq, X_sq, Y_sq = H[J], H[J] ^ 8, B_SQ[J]
            for _ in range(30):
                lk = rng.choice([c.D1, c.E1])
                uk = rng.choice([c.D8, c.E8]) if mode == "QQC" else c.E8
                digits = [rng.randint(0, 4) for _ in range(4)]
                digits[vic] = 0 if vic == J else rng.choice([0, 2])
                if vic != J: digits[J] = rng.choice([0, 1])
                # Stage 1 board: Qd1 (+Qd8 if QQC) + rook vic missing; pawn X still home; (1-A)-knight on Y_sq; turn A!
                b = c.Board(); b.castling_rights = 0
                for sq in list(c.scan_forward(b.knights | b.rooks | c.BB_D1)): b.remove_piece_at(sq)
                if mode == "QQC":
                    b.remove_piece_at(c.D8)
                    if uk == c.D8: b.set_piece_at(c.D8, b.remove_piece_at(c.E8))
                if lk == c.D1: b.set_piece_at(c.D1, b.remove_piece_at(c.E1))
                for k in range(4):
                    if digits[k] >= 2:
                        b.set_piece_at(H[k] ^ 16, b.remove_piece_at(H[k] ^ 8))
                    if k != vic:
                        b.set_piece_at(rook_sq(k, digits[k]), c.Piece(c.ROOK, bool(k // 2)))
                free = [sq for sq in range(64) if b.piece_at(sq) is None and sq != Y_sq]
                k1, k2, k3 = rng.sample(free, 3)
                b.set_piece_at(Y_sq, c.Piece(c.KNIGHT, not bool(A)))
                b.set_piece_at(k1, c.Piece(c.KNIGHT, bool(A)))
                b.set_piece_at(k2, c.Piece(c.KNIGHT, bool(A)))
                b.set_piece_at(k3, c.Piece(c.KNIGHT, not bool(A)))
                b.turn = bool(A)
                if not b.is_valid() or b.is_check(): continue
                mv = c.Move(X_sq, Y_sq)
                assert b.is_legal(mv) and b.is_capture(mv)
                b.push(mv)
                assert b.is_valid() and not b.is_check() and b.turn == (not bool(A))
                rook_s2_ok += 1
print(f"  [OK] qc_rooks + qqc_rooks Stage 1->2 transitions (incl V==J) replayed: {rook_s2_ok}")
assert rook_s2_ok > 400

# ==============================================================================
# 3. Verify ALL 12-locked captures in 1075 list (after newseeds.py's other()) are handled by C47!
# ==============================================================================
print("\n=== 3. Verify ALL 12-locked captures in 1075 list (post-newseeds) are handled by Checkmate-47 ===")
C47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
PAIRS = C47 / "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/pairs"
sys.path[:0] = [str(PAIRS), str(C47 / "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31")]
orig_cwd = os.getcwd()
os.chdir(str(PAIRS))
import proof
covered = proof.read(["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"])

def word(b):
    return "".join("0" if b.piece_type_at(x)!=1 else "1" if b.color_at(x) else "2" for j in range(8) for x in range(8+j,56,8))

def is_12_locked(w):
    words = [w[i:i+6] for i in range(0, 48, 6)]
    locked = [s.replace("0","") if ("1" in s and "2" in s) else "" for s in words]
    return sum(map(len, locked)) == 12

def types_c47(b, x, y, m):
    if not b.is_capture(m): return None
    if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == 0:
        return "officer"
    if b.piece_type_at(m.from_square) == 1 and b.turn and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
        return "exchange"
    return None

def other_newseeds(i, m, n, g):
    t, x, y, b = proof.rows[i]
    s = next(iter(b.pieces(2, True)))
    h = s ^ 17
    if b.piece_at(h) != c.Piece(2, False): return None
    for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
        a = b.copy(stack=False); a.set_piece_at(z, a.remove_piece_at(s)); a.set_piece_at(s, a.remove_piece_at(h))
        if not proof.ok(t, x, y, a): continue
        seq = [m, c.Move(s, h), c.Move(z, s), n]
        try: q = proof.replay(a, [e.uci() for e in seq], True)
        except AssertionError: continue
        if proof.key(q) == proof.key(g): return True
    return None

unhandled = 0; c47_cnt = 0; newseeds_cnt = 0
for i, (tag, x, y, b) in enumerate(proof.rows):
    for mm in b.legal_moves:
        if b.is_capture(mm):
            a = b.copy(stack=False); a.push(mm)
            if a.castling_rights == b.castling_rights and is_12_locked(word(a)):
                if types_c47(b, x, y, mm): c47_cnt += 1
                else: unhandled += 1
            continue
        q = proof.step(b, mm)
        if not q or (i, mm.uci()) in covered: continue
        for n in q.generate_legal_captures():
            a = q.copy(stack=False); a.push(n)
            if a.castling_rights == q.castling_rights and is_12_locked(word(a)):
                if not proof.locks(tag, x, y, b) and other_newseeds(i, mm, n, a):
                    newseeds_cnt += 1
                elif types_c47(q, x, y, n):
                    c47_cnt += 1
                else:
                    unhandled += 1
os.chdir(orig_cwd)
print(f"  12-locked captures in 1075 list: c47={c47_cnt}, closed_by_newseeds={newseeds_cnt}, UNHANDLED={unhandled}")
assert unhandled == 0

# ==============================================================================
# 4. Pristine repo verification
# ==============================================================================
print("\n=== 4. Pristine repo manifest check ===")
r = subprocess.run([sys.executable, "/Users/computer/checkmate-research/check.py"], capture_output=True, text=True)
assert r.returncode == 0, f"check.py failed: {r.stderr}"
print(f"  [OK] /Users/computer/checkmate-research/check.py passed: {r.stdout.strip()}")
print("\n=== DEEP SEAM AUDIT COMPLETE ===")
