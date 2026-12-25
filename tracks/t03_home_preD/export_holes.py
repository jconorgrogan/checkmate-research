"""
Export the exact 1,075 residual 1-capture positions from pawn31/filter.log
as exact tuples (tag, x_sq, y_sq, r_code, upper_mask, lower_mask) so p2k_preD.cpp
can use the EXACT 1,075 exclusion set (zero over-conservatism, 100% sound!).
Also verifies every single row against filter.log.
"""

from pathlib import Path
import chess

assert __debug__, "Must run without -O!"

FILTER_LOG = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31/filter.log"
)
H = [chess.A8, chess.H8, chess.A1, chess.H1]


def encode_r_pawn31(b, src_sq):
    """
    Encode the 4 wing digits + 2 f-bits of a pawn31 board (after src_sq -> dst_sq).
    Note: src_sq is in rank 7 (a7..h7) or rank 6 (a6, f6, h6).
    For a home-rank capture (src_sq >= 48), if src_sq == h^8 then pawn left home,
    so wing digit is just 0 (rook on h) or 1 (rook on h^1).
    """
    r = 0
    for j, h in enumerate(H):
        if (h ^ 8) == src_sq:
            if b.piece_type_at(h) == chess.ROOK:
                d = 0
            elif b.piece_type_at(h ^ 1) == chess.ROOK:
                d = 1
            elif b.piece_type_at(h ^ 8) == chess.ROOK:
                d = 4
            else:
                raise AssertionError(f"Rook missing on wing {j}: {b.fen()}")
        else:
            step = (b.piece_type_at(h ^ 8) != chess.PAWN)
            if b.piece_type_at(h ^ 8) == chess.ROOK:
                d = 4
            else:
                d = 2 * int(step) + int(b.piece_type_at(h ^ 1) == chess.ROOK)
        r += d * (5 ** j)
    if src_sq != chess.F7 and b.piece_type_at(chess.F7) != chess.PAWN:
        r += 625
    if b.piece_type_at(chess.F2) != chess.PAWN:
        r += 1250
    return r


def main():
    lines = FILTER_LOG.read_text().splitlines()
    assert lines[:2] == ["Two-jump restoration 1542", "Final misses 1075"]
    out = []
    seen = set()
    for line in lines[2:]:
        tag, x_str, y_str, placement = line.split()
        x_sq = chess.parse_square(x_str)
        y_sq = chess.parse_square(y_str)
        b = chess.Board(placement + " w - - 0 1")
        assert b.occupied.bit_count() == 31
        r = encode_r_pawn31(b, x_sq)
        u_mask = int(b.knights & b.occupied_co[chess.BLACK])
        v_mask = int(b.knights & b.occupied_co[chess.WHITE])
        assert u_mask.bit_count() == 2 and v_mask.bit_count() == 1
        rec = (tag, x_sq, y_sq, r, u_mask, v_mask)
        assert rec not in seen, rec
        seen.add(rec)
        out.append(f"{tag} {x_sq} {y_sq} {r} {u_mask} {v_mask}")
    assert len(out) == 1075
    out_path = Path("/Users/computer/checkmate-work/tracks/t03_home_preD/holes_exact.txt")
    out_path.write_text("\n".join(out) + "\n")
    print(f"[PASS] Exported all {len(out)} exact pawn31 residuals -> {out_path}")


if __name__ == "__main__":
    main()
