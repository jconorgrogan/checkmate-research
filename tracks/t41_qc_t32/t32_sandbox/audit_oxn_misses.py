"""Audit ALL 1,188 misses (468 nc + 720 chk) of prove_oxn_cornerknights.cpp in python-chess!"""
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
    assert bd.piece_at(a) is None and bd.piece_at(b_sq) is None
    bd.set_piece_at(a, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(b_sq, chess.Piece(chess.KNIGHT, chess.WHITE if mixed else chess.BLACK))
    bd.turn = chess.BLACK if mixed else chess.WHITE
    bd.castling_rights = reservation(tag)
    assert bd.occupied.bit_count() == 30
    return bd

lines = [l for l in (D / "oxn_misses.txt").read_text().splitlines() if l.startswith("MISS_OXN ")]
print(f"Loaded {len(lines)} MISS_OXN lines")

chk_forced = 0
chk_other = 0
nc_stats = Counter()
nc_examples = []

for l in lines:
    _, diag, tag, mix_s, raw_s, a_s, b_s, chk_s = l.split()
    mixed, raw, a, b_sq, chk = int(mix_s), int(raw_s), int(a_s), int(b_s), int(chk_s)
    bd = decode_oxn(diag, tag, mixed, raw, a, b_sq)
    res = bd.castling_rights
    if chk:
        assert bd.is_check() and not bd.is_checkmate()
        # Check EVERY legal tag-preserving reply!
        quiet_tp = []
        cap_tp = []
        for m in bd.legal_moves:
            q = bd.copy(stack=False); q.push(m)
            if q.castling_rights != res: continue
            if bd.is_capture(m): cap_tp.append(m)
            else: quiet_tp.append(m)
        if not quiet_tp and cap_tp:
            chk_forced += 1
        else:
            chk_other += 1
            print(f"  CHK NOT FORCED: {l} quiet_tp={[m.uci() for m in quiet_tp]}")
    else:
        assert not bd.is_check()
        # Check whether the capturing Lower piece (b_sq or unreserved White rook!) could actually have reached here!
        # Wait: in mixed=1, Lower just captured an Upper knight (by Lower knight b_sq OR Lower rook)!
        # Check if Lower knight b_sq has ANY legal origin (jump from free square not checking e8),
        # and check if Upper knight a is trapped!
        a_moves = [m for m in bd.legal_moves if m.from_square == a]
        b_jumps_free = [sq for sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[b_sq])
                        if bd.piece_at(sq) is None and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[sq])]
        a_jumps_free = [sq for sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[a])
                        if bd.piece_at(sq) is None]
        d2 = (raw // 25) % 5
        d3 = (raw // 125) % 5
        nc_stats[(tag, diag, chess.square_name(a), chess.square_name(b_sq), d2, d3, len(b_jumps_free) > 0, len(a_jumps_free) > 0)] += 1
        if len(nc_examples) < 15:
            nc_examples.append((l, chess.square_name(a), chess.square_name(b_sq), d2, d3, len(b_jumps_free), len(a_jumps_free), bd.fen()))

print(f"CHK misses: forced_3rd_cap={chk_forced}, other={chk_other}")
print(f"NC misses total={sum(nc_stats.values())}, distinct patterns={len(nc_stats)}")
by_sq = Counter()
for k, cnt in nc_stats.items():
    by_sq[(k[2], k[4], k[5], k[6], k[7])] += cnt
print("NC grouped by (a_sq, d2, d3, b_has_jump, a_has_jump):")
for k, cnt in sorted(by_sq.items()):
    print(f"  {k}: {cnt}")
for ex in nc_examples[:10]:
    print("  EX:", ex)
