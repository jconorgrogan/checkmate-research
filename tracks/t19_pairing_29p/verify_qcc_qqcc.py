"""
Module 4 (Q+C+C at Capture 4) + Module 3A Python replay (all 720 erasure/left captures)
+ Module 6 (Q+Q+C+C at ordinary advance D and Capture 5).
Runs strict python-chess 2.0.0 legality & state assertions on EVERY single move!
"""
import os, sys
from pathlib import Path
from collections import Counter
from itertools import combinations, product
import chess as c

assert __debug__, "Must run without -O!"

ROOT = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof")
sys.path.insert(0, str(ROOT / "Checkmate-Layers"))
sys.path.insert(0, str(ROOT / "erasure"))

orig_cwd = os.getcwd()
os.chdir(str(ROOT / "Checkmate-Layers"))
from double import types as cc_types, layout as cc_layout, H, B as B_SQ, digit, toggle, wait, take, key as cc_key
os.chdir(orig_cwd)
from finish import state as left_state

# ==============================================================================
# PART 1: Module 3A — Replay all 720 erasure/left Rxf1/Rxa1/Rxh1 certificates in python-chess!
# ==============================================================================
print("=== PART 1: Module 3A — Replaying all 720 erasure/left Rxa1/Rxh1 certificates ===")
cert_file = Path("/Users/computer/checkmate-work/tracks/t19_pairing_29p/qc_720_certs.txt")
cnt_720 = 0
for line in cert_file.read_text().splitlines():
    J, D, zz, r, x, y, r_pre = map(int, line.split())
    # Target board: left_state(J, D, zz, r, x, y) after Lower plays b1xa1 (J=2) or g1xh1 (J=3)
    orig = left_state(J, D, zz, r, x, y)
    cap_mv = c.Move(H[J] ^ 1, H[J])
    assert orig.is_legal(cap_mv) and orig.is_capture(cap_mv)
    goal = orig.copy(stack=False)
    goal.push(cap_mv)
    assert not goal.is_check() and goal.turn == False and not goal.has_legal_en_passant()

    # Reconstruct pre-D paired board from qc_knights (r_pre, turn=Upper=False, knights at x, y, no knight on H[J]):
    pre = c.Board()
    pre.castling_rights = 0
    for sq in list(c.scan_forward(pre.knights | pre.rooks | c.BB_D1)):
        pre.remove_piece_at(sq)
    if r_pre >= 625:
        pre.set_piece_at(c.D1, pre.remove_piece_at(c.E1))
    # Displaced pawn on wing J:
    pre.set_piece_at(H[J] ^ 17, pre.remove_piece_at(H[J] ^ 8))
    for k, h in enumerate(H):
        v = r_pre // (5 ** k) % 5
        if k == J:
            assert v == 1
            pre.set_piece_at(h ^ 1, c.Piece(c.ROOK, bool(k // 2)))
        else:
            if v >= 2:
                pre.set_piece_at(h ^ 16, pre.remove_piece_at(h ^ 8))
            pre.set_piece_at(h ^ (8 if v == 4 else 1 if v in (1, 3) else 0), c.Piece(c.ROOK, bool(k // 2)))
    for sq in (x, y):
        pre.set_piece_at(sq, c.Piece(c.KNIGHT, c.WHITE))
    pre.turn = c.BLACK  # Upper to move!
    assert pre.is_valid() and not pre.is_check() and len(pre.piece_map()) == 29

    # Play D (Upper ordinary advance) then quiet rook move Rb1-a1 / Rg1-h1!
    d_src = (D + 8) if (D in (32, 39)) else (48 + D % 8)  # a6-a5, h6-h5, f7-f5, f7-f6!
    mv_d = c.Move(d_src, D)
    assert pre.is_legal(mv_d) and not pre.is_capture(mv_d), f"Illegal D {mv_d} at {pre.fen()}"
    pre.push(mv_d)
    mv_r = c.Move(H[J] ^ 1, H[J])
    assert pre.is_legal(mv_r) and not pre.is_capture(mv_r), f"Illegal rook wait {mv_r} at {pre.fen()}"
    pre.push(mv_r)
    assert pre.board_fen() == goal.board_fen() and pre.turn == goal.turn and not pre.has_legal_en_passant()
    cnt_720 += 1

assert cnt_720 == 720
print(f"[OK] All {cnt_720}/720 erasure/left Rxa1/Rxh1 captures replayed and matched identically!")

# ==============================================================================
# PART 2: Module 4 — Exhaust ALL 1,200 4th captures of Q + C + C!
# ==============================================================================
print("=== PART 2: Module 4 — Exhausting ALL 1,200 4th captures of Q+C+C ===")
qcc_stats = Counter()
for i, j, m, t, e, f in cc_types():
    for king in (3, 4):
        a = cc_layout(i, j, m, t, e, f, False)
        a.remove_piece_at(c.D1)
        if king == 3:
            a.set_piece_at(c.D1, a.remove_piece_at(c.E1))
        cc_key(a)
        assert not a.is_checkmate()
        for move in a.legal_moves:
            if not a.is_capture(move):
                continue
            x, y = move.from_square, move.to_square
            assert a.piece_type_at(x) in (c.KNIGHT, c.ROOK)
            assert y in (H[i], H[j], B_SQ[i], B_SQ[j], H[i] ^ 10, H[j] ^ 10)
            goal = a.copy(stack=False)
            goal.push(move)
            if y in (H[i] ^ 10, H[j] ^ 10):
                # Trapped corner knight takes stationary home pawn c7/f7/c2/f2 -> pre-removal!
                assert a.piece_type_at(y) == c.PAWN
                q = a.copy(stack=False)
                q.remove_piece_at(y)
                assert q.is_valid() and not q.is_check()
                qcc_stats["stationary_home_pawn"] += 1
                continue
            # Otherwise y is H[s] (rook takes corner knight) or B_SQ[s] (corner knight takes displaced pawn)
            s = i if y in (H[i], B_SQ[i]) else j
            r = i if s == j else j
            if y == H[s]:
                assert a.piece_type_at(x) == c.ROOK and x == (H[s] ^ 1) and t == (s // 2)
                kind = "rook_takes_knight_via_qc_knights"
            else:
                assert x == H[s] and t != (s // 2)
                kind = "knight_takes_displaced_via_qc_retake"
            # Undo corner capture r and insert opposing rook wait on free wing k!
            k = next(z for z in range(4) if z // 2 != r // 2 and z not in (i, j))
            n = toggle(m, k)
            b = goal.copy(stack=False)
            b.set_piece_at(H[r] ^ 8, b.remove_piece_at(B_SQ[r]))
            b.set_piece_at(B_SQ[r], c.Piece(c.KNIGHT, not bool(r // 2)))
            b.turn = bool(k // 2)
            wait(b, m, n, k)
            b.turn = not bool(t)
            cc_key(b)
            assert len(b.piece_map()) == 29
            # Verify b is a valid target of qc_knights (if rook_takes_knight) or qc_retake (if knight_takes_displaced)!
            if kind == "rook_takes_knight_via_qc_knights":
                # 2 knights remain (one on H[r], one newly placed on B_SQ[r]), rook on H[s], displaced pawn on B_SQ[s], turn = 1 - s//2!
                assert len(b.pieces(c.KNIGHT, True)) + len(b.pieces(c.KNIGHT, False)) == 2
                assert b.piece_at(H[s]) == c.Piece(c.ROOK, bool(s // 2))
                assert b.piece_at(B_SQ[s]) == c.Piece(c.PAWN, bool(s // 2))
                assert b.piece_at(H[s] ^ 8) is None
                assert b.turn == (not bool(s // 2))  # matches qc_knights d_J==0 target turn 1-A!
            else:
                # 3 knights remain (one on H[r], one on B_SQ[r], one on B_SQ[s] of color 1 - s//2), turn = s//2!
                assert len(b.pieces(c.KNIGHT, True)) + len(b.pieces(c.KNIGHT, False)) == 3
                assert b.piece_at(B_SQ[s]) == c.Piece(c.KNIGHT, not bool(s // 2))
                assert b.piece_at(H[s] ^ 8) is None
                assert b.turn == bool(s // 2)  # matches qc_retake target turn A!
            # Replay wait + corner capture r to recover exact goal!
            if t == r // 2:
                wait(b, n, m, k)
            take(b, r)
            if t != r // 2:
                wait(b, n, m, k)
            assert cc_key(b) == cc_key(goal)
            qcc_stats[kind] += 1

print("Q+C+C 4th capture stats:", dict(qcc_stats))
assert sum(qcc_stats.values()) == 1200
print("[OK] ALL 1,200 4th captures of Q+C+C exhausted and verified!")

# ==============================================================================
# PART 3: Module 6 — Exhaust ALL 2,000 states of Q + Q + C + C (ordinary advances + 5th captures)!
# ==============================================================================
print("=== PART 3: Module 6 — Exhausting ALL 2,000 states of Q+Q+C+C ===")
qqcc_stats = Counter()
state_count = 0
for i, j, m, t, e, f in cc_types():
    for lk in (3, 4):
        for uk in (59, 60):
            state_count += 1
            a = cc_layout(i, j, m, t, e, f, False)
            a.remove_piece_at(c.D1)
            a.remove_piece_at(c.D8)
            if lk == 3:
                a.set_piece_at(c.D1, a.remove_piece_at(c.E1))
            if uk == 59:
                a.set_piece_at(c.D8, a.remove_piece_at(c.E8))
            cc_key(a)
            assert not a.is_checkmate()
            for move in a.legal_moves:
                x, y = move.from_square, move.to_square
                cap = a.is_capture(move)
                goal = a.copy(stack=False)
                goal.push(move)
                if cap:
                    assert a.piece_type_at(x) in (c.KNIGHT, c.ROOK)
                    assert y in (H[i], H[j], B_SQ[i], B_SQ[j], H[i] ^ 10, H[j] ^ 10)
                    if y in (H[i] ^ 10, H[j] ^ 10):
                        assert a.piece_type_at(y) == c.PAWN
                        q = a.copy(stack=False)
                        q.remove_piece_at(y)
                        assert q.is_valid() and not q.is_check()
                        qqcc_stats["5th_cap_stationary_pawn"] += 1
                        continue
                    s = i if y in (H[i], B_SQ[i]) else j
                    if y == H[s]:
                        assert a.piece_type_at(x) == c.ROOK and x == (H[s] ^ 1) and t == (s // 2)
                        kind = "5th_cap_rook_takes_knight_via_qqc_knights"
                    else:
                        assert x == H[s] and t != (s // 2)
                        kind = "5th_cap_knight_takes_displaced_via_qqc_retake"
                else:
                    # Quiet move: rook/king/opening-edge-single stays in Q+Q+C+C family!
                    if a.piece_type_at(x) in (c.ROOK, c.KING) or (x in (8, 15, 48, 55) and y == (x ^ 24)):
                        assert x not in (H[i] ^ 1, H[j] ^ 1)
                        qqcc_stats["quiet_within_family"] += 1
                        continue
                    assert a.piece_type_at(x) == c.PAWN
                    s = j if x == B_SQ[j] else i
                    kind = "displaced_advance_via_qq_wide" if x == B_SQ[s] else "ordinary_advance_via_qqc_locked"

                # Undo the OTHER corner capture r, insert opposing rook wait on free wing k!
                r = i if s == j else j
                k = next(z for z in range(4) if z // 2 != r // 2 and z not in (i, j))
                n = toggle(m, k)
                b = goal.copy(stack=False)
                b.set_piece_at(H[r] ^ 8, b.remove_piece_at(B_SQ[r]))
                b.set_piece_at(B_SQ[r], c.Piece(c.KNIGHT, not bool(r // 2)))
                b.turn = bool(k // 2)
                wait(b, m, n, k)
                b.turn = not bool(t)
                cc_key(b)
                if kind == "ordinary_advance_via_qqc_locked":
                    # Valid target of qqc_locked (or J(qqc_locked)): 29 men, both Q gone, corner s frozen, D pushed, turn = not t!
                    assert len(b.piece_map()) == 29
                    assert b.piece_type_at(H[s]) == c.KNIGHT and b.piece_type_at(H[s] ^ 1) == c.ROOK
                    assert b.piece_type_at(B_SQ[s]) == c.PAWN and b.piece_at(H[s] ^ 8) is None
                    assert not b.piece_at(x)
                    if abs(y - x) == 16:
                        assert not b.piece_at((y + x) // 2)
                elif kind == "displaced_advance_via_qq_wide":
                    # Valid target of qq_wide (or J(qq_wide)): 29 men, both Q gone, displaced pawn at y (b5/g5/b4/g4), turn = not t!
                    assert len(b.piece_map()) == 29
                    assert b.piece_type_at(y) == c.PAWN and b.color_at(y) == bool(s // 2)
                    assert b.piece_at(H[s] ^ 8) is None
                    assert len(b.pieces(c.KNIGHT, bool(s // 2))) == 2
                    assert len(b.pieces(c.KNIGHT, not bool(s // 2))) == 1
                elif kind == "5th_cap_rook_takes_knight_via_qqc_knights":
                    # Valid target of qqc_knights (or J(qqc_knights)): 28 men, both Q gone, 2 knights, d_s == 0, turn = 1 - s//2!
                    assert len(b.piece_map()) == 28
                    assert len(b.pieces(c.KNIGHT, True)) + len(b.pieces(c.KNIGHT, False)) == 2
                    assert b.piece_at(H[s]) == c.Piece(c.ROOK, bool(s // 2))
                    assert b.piece_at(B_SQ[s]) == c.Piece(c.PAWN, bool(s // 2))
                    assert b.turn == (not bool(s // 2))
                elif kind == "5th_cap_knight_takes_displaced_via_qqc_retake":
                    # Valid target of qqc_retake (or J(qqc_retake)): 28 men, both Q gone, 3 knights, lone knight on B_SQ[s], turn = s//2!
                    assert len(b.piece_map()) == 28
                    assert len(b.pieces(c.KNIGHT, True)) + len(b.pieces(c.KNIGHT, False)) == 3
                    assert b.piece_at(B_SQ[s]) == c.Piece(c.KNIGHT, not bool(s // 2))
                    assert b.turn == bool(s // 2)
                else:
                    raise AssertionError(kind)

                if t == r // 2:
                    wait(b, n, m, k)
                take(b, r)
                if t != r // 2:
                    wait(b, n, m, k)
                assert cc_key(b) == cc_key(goal)
                qqcc_stats[kind] += 1

assert state_count == 2000
print(f"Q+Q+C+C ({state_count} states) stats:", dict(qqcc_stats))
print("[OK] ALL 2,000 states of Q+Q+C+C (every ordinary/displaced advance and every 5th capture) EXHAUSTED AND VERIFIED!")
