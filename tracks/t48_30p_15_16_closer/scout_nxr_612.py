"""Inspect all 612 unsolved III-preD N x R states from t32/nxr.err and verify their exact pre-D tree."""
from pathlib import Path
from collections import Counter, deque
import sys
import chess

assert __debug__

T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
D = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]

def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def decode_nxr(tag, x_sq, y_sq, r_home, raw, u1, u2, v_sq):
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    bd = chess.Board()
    for k in (1, 6, 57, 62, r_home): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5
        h = H[j]
        if j == wing_r and j == wing_x:
            pass
        elif j == wing_r:
            if d == 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
        elif j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1:
        bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (raw // 1250) & 1:
        bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    bd.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    bd.turn = chess.WHITE if wing_r >= 2 else chess.BLACK
    bd.castling_rights = reservation(tag)
    assert bd.occupied.bit_count() == 30
    return bd

def is_valid_front_seed(bd, tag, r_home, rsq):
    wing_r = H.index(r_home)
    r_side = wing_r // 2
    cap_col = chess.BLACK if r_side == 1 else chess.WHITE
    enemy_k = chess.E1 if cap_col == chess.BLACK else chess.E8
    own_k = chess.E8 if cap_col == chess.BLACK else chess.E1
    if bd.is_check(): return False
    for sq in chess.scan_forward(bd.pieces_mask(chess.KNIGHT, cap_col)):
        if chess.BB_KNIGHT_ATTACKS[enemy_k] & chess.BB_SQUARES[sq]: return False
    for sq in chess.scan_forward(bd.pieces_mask(chess.KNIGHT, not cap_col)):
        if chess.BB_KNIGHT_ATTACKS[own_k] & chess.BB_SQUARES[sq]: return False
    origins = [sq for sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[rsq])
               if bd.piece_at(sq) is None and not (chess.BB_KNIGHT_ATTACKS[enemy_k] & chess.BB_SQUARES[sq])]
    return len(origins) > 0

def rook_alternates(bd, tag, wing_r, wing_x, side):
    t = int(tag[side])
    res = []
    for j in (2 * side, 2 * side + 1):
        if j == wing_r or j == wing_x: continue
        if t == 1 + (j % 2): continue
        h = H[j]
        col = chess.WHITE if side == 1 else chess.BLACK
        if bd.piece_at(h) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h ^ 1) is None: res.append((j, h, h ^ 1))
            if bd.piece_at(h ^ 8) is None: res.append((j, h, h ^ 8))
        elif bd.piece_at(h ^ 1) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h) is None: res.append((j, h ^ 1, h))
        elif bd.piece_at(h ^ 8) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h) is None: res.append((j, h ^ 8, h))
    return res

# Extract the exact 612 unsolved lines using t32's exact logic
unsolved = []
for l in (T32 / "nxr.err").read_text().splitlines():
    if not l.startswith("MISS_NXR "): continue
    _, tag, xs, ys, rs, rsqs, raws, u1s, u2s, vs = l.split()
    x_sq, y_sq, r_home, rsq, raw = int(xs), int(ys), int(rs), int(rsqs), int(raws)
    u1, u2, v_sq = int(u1s), int(u2s), int(vs)
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    r_side = wing_r // 2
    target = decode_nxr(tag, x_sq, y_sq, r_home, raw, u1, u2, v_sq)
    x_occ = target.piece_at(x_sq)
    closed = False
    if r_side == 1:
        if x_occ is None:
            for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y_sq]):
                if target.piece_at(q_sq) is not None or q_sq == x_sq: continue
                if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[q_sq]: continue
                pre = target.copy(stack=False)
                pre.set_piece_at(x_sq, pre.remove_piece_at(y_sq))
                pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                if is_valid_front_seed(pre, tag, r_home, rsq): closed = True; break
    else:
        if x_occ is None:
            pre0 = target.copy(stack=False)
            pre0.set_piece_at(x_sq, pre0.remove_piece_at(y_sq))
            pre0.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
            for _, r_cur, r_alt in rook_alternates(pre0, tag, wing_r, wing_x, 1):
                pre = pre0.copy(stack=False)
                pre.set_piece_at(r_alt, pre.remove_piece_at(r_cur))
                if is_valid_front_seed(pre, tag, r_home, rsq): closed = True; break
    if not closed:
        unsolved.append((tag, x_sq, y_sq, r_home, rsq, raw, u1, u2, v_sq, target))

print(f"Extracted {len(unsolved)} unsolved N x R states (expected 612)")
assert len(unsolved) == 612

# Save to file for C++/Python solvers
out_lines = []
stats = Counter()
for tag, x_sq, y_sq, r_home, rsq, raw, u1, u2, v_sq, bd in unsolved:
    wing_r = H.index(r_home)
    r_side = wing_r // 2
    x_occ = bd.piece_at(x_sq)
    stats[(tag, chess.square_name(x_sq), chess.square_name(r_home), chess.square_name(v_sq), str(x_occ), bd.turn)] += 1
    out_lines.append(f"{tag} {x_sq} {y_sq} {r_home} {rsq} {raw} {u1} {u2} {v_sq} | {bd.fen()}")
(D / "nxr_612.txt").write_text("\n".join(out_lines) + "\n")

print("Breakdown of 612 N x R states:")
for k, v in sorted(stats.items()):
    print(f"  {k}: {v}")

# Check legal moves of the side to move on all 612!
move_types = Counter()
can_move_nonpawn = 0
for tag, x_sq, y_sq, r_home, rsq, raw, u1, u2, v_sq, bd in unsolved:
    req = reservation(tag)
    has_nonpawn_quiet = False
    for m in bd.legal_moves:
        if bd.is_capture(m):
            move_types['cap'] += 1; continue
        nxt = bd.copy(stack=False); nxt.push(m)
        if (nxt.castling_rights & req) != req:
            move_types['lose_tag'] += 1; continue
        pt = bd.piece_type_at(m.from_square)
        move_types[chess.piece_name(pt)] += 1
        if pt != chess.PAWN:
            has_nonpawn_quiet = True
    if has_nonpawn_quiet:
        can_move_nonpawn += 1
print(f"Move types on 612: {dict(move_types)}, states with quiet non-pawn move: {can_move_nonpawn}")
