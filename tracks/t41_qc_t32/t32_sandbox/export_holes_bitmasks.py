"""Export exact 1,075 pawn31/filter.log residuals as exact piece bitmasks
(tag, pawns_mask, rooks_mask, u_knights, v_knights) — zero dependence on r-code conventions!
Also exports all 138 (tag, src_file, landing) families from pawn31/full.log."""
from pathlib import Path
import chess

assert __debug__

PAWN31_DIR = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")

lines = (PAWN31_DIR / "filter.log").read_text().splitlines()
assert lines[:2] == ["Two-jump restoration 1542", "Final misses 1075"]

seen = set()
out = []
for line in lines[2:]:
    tag, x_str, y_str, placement = line.split()
    b = chess.Board(placement + " w - - 0 1")
    assert b.occupied.bit_count() == 31
    # Check standard non-pawn, non-rook, non-knight pieces are all on home squares!
    assert int(b.kings) == (chess.BB_E1 | chess.BB_E8)
    assert int(b.queens) == (chess.BB_D1 | chess.BB_D8)
    assert int(b.bishops) == (chess.BB_C1 | chess.BB_F1 | chess.BB_C8 | chess.BB_F8)
    wp = int(b.pieces_mask(chess.PAWN, chess.WHITE))
    bp = int(b.pieces_mask(chess.PAWN, chess.BLACK))
    wr = int(b.pieces_mask(chess.ROOK, chess.WHITE))
    br = int(b.pieces_mask(chess.ROOK, chess.BLACK))
    uk = int(b.pieces_mask(chess.KNIGHT, chess.BLACK))
    vk = int(b.pieces_mask(chess.KNIGHT, chess.WHITE))
    assert uk.bit_count() == 2 and vk.bit_count() == 1
    assert wp.bit_count() == 8 and bp.bit_count() == 8
    assert wr.bit_count() == 2 and br.bit_count() == 2
    rec = (tag, wp, bp, wr, br, uk, vk)
    assert rec not in seen, line
    seen.add(rec)
    out.append(f"{tag} {wp} {bp} {wr} {br} {uk} {vk}")

assert len(out) == 1075
(OUT_DIR / "holes_bitmasks.txt").write_text("\n".join(out) + "\n")

fams = []
for line in (PAWN31_DIR / "full.log").read_text().splitlines():
    t, src, dst, *_ = line.split()
    fams.append(f"{t} {int(src)} {int(dst)}")
assert len(fams) == 138
(OUT_DIR / "pawn31_families.txt").write_text("\n".join(fams) + "\n")
print(f"[PASS] Exported {len(out)} exact bitmask holes and {len(fams)} pawn31 families.")
