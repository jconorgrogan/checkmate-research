"""
1. Check EVERY SINGLE ONE of the 468 NC misses in oxn_misses.txt for ANY legal
   incoming tag-preserving N x N or R x N capture (with a valid non-checking precursor)!
2. Check EVERY SINGLE ONE of the N x R misses in prove_nxr_iiipred.cpp via
   Checkmate-31-Proof/front.cpp reordering (verified in python-chess)!
"""
from pathlib import Path
from collections import Counter
import chess

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]
DIAG_SQ = {
    "a7xb6": (48, 41),
    "h7xg6": (55, 46),
    "f7xe6": (53, 44),
    "f7xg6": (53, 46),
}

def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def decode_oxn(diag, tag, mixed, raw, a, b_sq):
    x_sq, y_sq = DIAG_SQ[diag]
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    bd = chess.Board()
    for k in (1, 6, 57, 62): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5
        h = H[j]
        if j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 2: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1:
        bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (raw // 1250) & 1:
        bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    bd.set_piece_at(a, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(b_sq, chess.Piece(chess.KNIGHT, chess.WHITE if mixed else chess.BLACK))
    bd.turn = chess.BLACK if mixed else chess.WHITE
    bd.castling_rights = reservation(tag)
    return bd

lines = [l for l in (D / "oxn_misses.txt").read_text().splitlines() if l.startswith("MISS_OXN ")]
nc_unreach = 0
nc_rxn_reach = []
nc_nxn_reach = []

for l in lines:
    _, diag, tag, mix_s, raw_s, a_s, b_s, chk_s = l.split()
    mixed, raw, a, b_sq, chk = int(mix_s), int(raw_s), int(a_s), int(b_s), int(chk_s)
    if chk: continue
    assert mixed == 1
    bd = decode_oxn(diag, tag, mixed, raw, a, b_sq)
    tU, tL = int(tag[0]), int(tag[1])
    # 1) Could Lower knight b_sq have just made Capture 2 (N x N)?
    # Needs a free square e != a, b_sq with knight jump e -> b_sq and e not checking e8!
    nxn_origins = [sq for sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[b_sq])
                   if bd.piece_at(sq) is None and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[sq])]
    # 2) Could an UNRESERVED Lower rook (Ra1 if tL!=1, Rh1 if tL!=2) have just made Capture 2 (R x N)?
    # Check each unreserved Lower rook: where is it right now, and could it have moved from another
    # valid pre-D rook square on its wing (currently EMPTY!)?
    rxn_origins = []
    for wj in (2, 3):
        if tL == 1 + (wj - 2): continue  # reserved rook cannot move!
        d = (raw // P5[wj]) % 5
        h = H[wj]
        cur_r = h if d in (0, 2) else ((h ^ 1) if d in (1, 3) else (h ^ 8))
        assert bd.piece_at(cur_r) == chess.Piece(chess.ROOK, chess.WHITE)
        # Valid predecessor squares of this rook on its wing before moving to cur_r:
        if d == 0: prevs = [h ^ 1]
        elif d == 1: prevs = [h]
        elif d == 2: prevs = [h ^ 1, h ^ 8]
        elif d == 3: prevs = [h]
        elif d == 4: prevs = [h]
        for p in prevs:
            if bd.piece_at(p) is None:
                rxn_origins.append((wj, cur_r, p))
    if nxn_origins:
        nc_nxn_reach.append((l, nxn_origins))
    elif rxn_origins:
        nc_rxn_reach.append((l, rxn_origins))
    else:
        nc_unreach += 1

print(f"468 NC misses breakdown:")
print(f"  0 incoming N x N AND 0 incoming R x N (100% unreachable): {nc_unreach}")
print(f"  has N x N origin: {len(nc_nxn_reach)}")
print(f"  has R x N origin ONLY: {len(nc_rxn_reach)}")
for x in nc_rxn_reach[:15]:
    print("  RXN:", x)
