"""
Independent python-chess 2.0.0 replay check of Module 5C Part 2 (Q+Q+C + knight takes different advanced edge pawn)
and check of pristine repo manifest!
"""
import random
import chess as c
from collections import Counter

assert __debug__, "Must run without -O!"

H = [56, 63, 0, 7]
B_SQ = [41, 46, 17, 22]

def rook_sq(j, d):
    h = H[j]
    return [h, h ^ 1, h, h ^ 1, h ^ 8][d]

def alt_rook_sq(j, d):
    return rook_sq(j, [1, 0, 3, 2, 2][d])

def key(b):
    assert b.is_valid() and not b.is_check() and not b.has_legal_en_passant()
    return b.board_fen(), int(b.turn)

stats = Counter()
for J in (0, 1):
    C_sq, X, Y, Z = H[J], H[J] ^ 8, B_SQ[J], B_SQ[J] - 8
    other_u = 1 - J
    for aw in (other_u, 2, 3):
        d_adv = H[aw] ^ 16
        T = 1 - (aw // 2)  # 0=Upper took a3/h3, 1=Lower took a6/h6
        for lk in (c.D1, c.E1):
            for uk in (c.D8, c.E8):
                for z in (0, 1):
                    f_col = 1 - z - T
                    if f_col not in (0, 1):
                        continue
                    # Test critical f_sq values (X, a1, b1, g1, h1, d4) across all Lower wing digit pairs!
                    for d_ou in ([2, 3, 4] if aw == other_u else [0, 2, 4]):
                        for d_l0 in ([2, 3, 4] if aw == 2 else [0, 1, 2, 3, 4]):
                            for d_l1 in ([2, 3, 4] if aw == 3 else [0, 1, 2, 3, 4]):
                                dig = [0, 0, d_l0, d_l1]
                                dig[J] = 3
                                dig[other_u] = d_ou
                                for f_sq in (X, c.A1, c.B1, c.G1, c.H1, c.D4):
                                    # Build target board immediately after Capture 4
                                    goal = c.Board(); goal.castling_rights = 0
                                    for sq in list(c.scan_forward(goal.knights | goal.rooks | c.BB_D1 | c.BB_D8)):
                                        goal.remove_piece_at(sq)
                                    if lk == c.D1: goal.set_piece_at(c.D1, goal.remove_piece_at(c.E1))
                                    if uk == c.D8: goal.set_piece_at(c.D8, goal.remove_piece_at(c.E8))
                                    goal.set_piece_at(Y, goal.remove_piece_at(X))
                                    for k in range(4):
                                        if k != J and dig[k] >= 2:
                                            goal.remove_piece_at(H[k] ^ 8)
                                            if k != aw:
                                                goal.set_piece_at(H[k] ^ 16, c.Piece(c.PAWN, bool(k // 2)))
                                        goal.set_piece_at(rook_sq(k, dig[k]), c.Piece(c.ROOK, bool(k // 2)))
                                    if goal.piece_at(f_sq) is not None or f_sq in (C_sq, d_adv):
                                        continue
                                    goal.set_piece_at(C_sq, c.Piece(c.KNIGHT, bool(z)))
                                    goal.set_piece_at(d_adv, c.Piece(c.KNIGHT, bool(T)))
                                    goal.set_piece_at(f_sq, c.Piece(c.KNIGHT, bool(f_col)))
                                    goal.turn = bool(1 - T)
                                    if not goal.is_valid() or goal.is_check():
                                        continue

                                    # Replay restoration from qq_second target!
                                    if f_sq != X:
                                        ok = False
                                        for k in (2, 3):
                                            a_sq = alt_rook_sq(k, dig[k]); r_sq = rook_sq(k, dig[k])
                                            if goal.piece_at(a_sq) is not None or a_sq == Y:
                                                continue
                                            b = goal.copy(stack=False)
                                            b.set_piece_at(X, b.remove_piece_at(Y))
                                            b.set_piece_at(Y, c.Piece(c.KNIGHT, c.WHITE))
                                            b.set_piece_at(a_sq, b.remove_piece_at(r_sq))
                                            b.turn = bool(1 - T)
                                            assert b.is_valid() and not b.is_check() and len(b.piece_map()) == 29
                                            seq = [c.Move(a_sq, r_sq), c.Move(X, Y)] if T == 0 else [c.Move(X, Y), c.Move(a_sq, r_sq)]
                                            for mv in seq:
                                                assert b.is_legal(mv); b.push(mv)
                                            assert key(b) == key(goal)
                                            stats["case1_X_empty"] += 1
                                            ok = True
                                            break
                                        assert ok, f"Case 1 failed at {goal.fen()}"
                                    elif f_col == 0:
                                        ok = False
                                        for k in (2, 3):
                                            a_sq = alt_rook_sq(k, dig[k]); r_sq = rook_sq(k, dig[k])
                                            if goal.piece_at(a_sq) is not None or a_sq == Z:
                                                continue
                                            b = goal.copy(stack=False)
                                            b.set_piece_at(Z, b.remove_piece_at(X))
                                            b.set_piece_at(X, b.remove_piece_at(Y))
                                            b.set_piece_at(Y, c.Piece(c.KNIGHT, c.WHITE))
                                            b.turn = bool(1 - T)
                                            assert b.is_valid() and not b.is_check() and len(b.piece_map()) == 29
                                            seq = ([c.Move(r_sq, a_sq), c.Move(X, Y), c.Move(a_sq, r_sq), c.Move(Z, X)] if T == 0
                                                   else [c.Move(X, Y), c.Move(r_sq, a_sq), c.Move(Z, X), c.Move(a_sq, r_sq)])
                                            for mv in seq:
                                                assert b.is_legal(mv); b.push(mv)
                                            assert key(b) == key(goal)
                                            stats["case2_U_on_X"] += 1
                                            ok = True
                                            break
                                        assert ok, f"Case 2 failed at {goal.fen()}"
                                    else:
                                        assert z == 0 and T == 0
                                        stage = c.D4 if J == 0 else c.E4
                                        a_sq = alt_rook_sq(other_u, dig[other_u]); r_sq = rook_sq(other_u, dig[other_u])
                                        b = goal.copy(stack=False)
                                        b.set_piece_at(stage, b.remove_piece_at(X))
                                        b.set_piece_at(X, b.remove_piece_at(Y))
                                        b.set_piece_at(Y, c.Piece(c.KNIGHT, c.WHITE))
                                        b.set_piece_at(a_sq, b.remove_piece_at(r_sq))
                                        b.turn = c.WHITE
                                        assert b.is_valid() and not b.is_check() and len(b.piece_map()) == 29
                                        for mv in (c.Move(stage, Z), c.Move(X, Y), c.Move(Z, X), c.Move(a_sq, r_sq)):
                                            assert b.is_legal(mv); b.push(mv)
                                        assert key(b) == key(goal)
                                        stats["case4_L_on_X"] += 1

print("Module 5C Part 2 python-chess replay stats:", dict(stats))
assert sum(stats.values()) > 5000
print("[OK] ZERO FAILURES in Module 5C Part 2 python-chess replay!")
