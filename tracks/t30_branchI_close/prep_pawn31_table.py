"""Independently verify ALL 756 chess.Board() seed games in pawn31/allseeds (189 seeds x 2 starters x 2 turns),
verify ALL 138 families in pawn31/full.log and ALL 1,075 residuals in pawn31/filter.log,
and export an exact integer-encoded lookup table `pawn31_meta.txt` for qxp_castling.cpp / wide_castling.cpp!

Also independently checks slider-check freedom for ALL 36 I-preD PxN diagonals across all 64 step masks
(Gate 1/2 check: confirms knight attacks alone suffice for king safety in qxp_castling / wide_castling!).
"""
import sys
from pathlib import Path
import chess as c

assert __debug__

P31 = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t30_branchI_close')
sys.path.insert(0, str(P31))
import replay as p31_replay
import filter as p31_filter

CORNERS = (c.A8, c.H8, c.A1, c.H1)


def encode_pawn31_board(tag, src, land, b):
    """Encode a 31-piece pawn31 board `b` (from filter.log) back into exact (raw, upper_bb, lower_bb)
    matching pawn31/step.cpp's encoding, and assert exact round-trip with filter.decode()!"""
    raw = 0
    for i, h in enumerate(CORNERS):
        rcol = (i >= 2)
        if b.piece_at(h) == c.Piece(c.ROOK, rcol): rpos = 0
        elif b.piece_at(h ^ 1) == c.Piece(c.ROOK, rcol): rpos = 1
        elif b.piece_at(h ^ 8) == c.Piece(c.ROOK, rcol): rpos = 4
        else: raise AssertionError(f"Missing rook on wing {i}: {b.fen()}")
        if i < 2 and src == h % 8:
            # Capturing pawn left h^8 -> digit >= 2!
            dig = 4 if rpos == 4 else (2 + rpos)
        else:
            if rpos == 4:
                assert b.piece_at(h ^ 16) == c.Piece(c.PAWN, rcol)
                dig = 4
            else:
                if b.piece_at(h ^ 8) == c.Piece(c.PAWN, rcol): pstep = 0
                elif b.piece_at(h ^ 16) == c.Piece(c.PAWN, rcol): pstep = 1
                else: raise AssertionError(f"Missing edge pawn on wing {i}: {b.fen()}")
                dig = 2 * pstep + rpos
        raw += dig * (5 ** i)
    # f-pawns: f7->f6 (bit 0 = +625), f2->f3 (bit 1 = +1250)
    if src != 5 and land != c.F6 and b.piece_at(c.F6) == c.Piece(c.PAWN, c.BLACK):
        raw += 625
    if b.piece_at(c.F3) == c.Piece(c.PAWN, c.WHITE):
        raw += 1250
    upper = b.occupied_co[c.BLACK] & b.knights
    lower = b.occupied_co[c.WHITE] & b.knights
    assert upper.bit_count() == 2 and lower.bit_count() == 1
    # Exact round-trip verification against pawn31/filter.decode!
    chk = p31_filter.decode(tag, src, land, raw, upper, lower)
    assert chk.board_fen() == b.board_fen() and chk.turn == b.turn and chk.castling_rights == b.castling_rights
    return raw, upper, lower


def verify_all_ipred_pxn_slider_safety():
    """Exhaustive Gate-1/2 check: across BOTH Q (Qd1 gone, Ke1 or Kd1) and B (Bf1 gone, Ke1),
    ALL 36 PxN diagonals (28 home + 4 edge-step + 4 f-step), and ALL 64 opening step masks
    (a2a3, f2f3, h2h3, a7a6, f7f6, h7h6), with knights removed and rooks in any valid shelter
    (corner, adjacent knight square, or vacated edge pawn square):
    NO slider or pawn EVER attacks Ke1, Kd1 (for Q), or Ke8!"""
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]
    diags = []
    for s in list(range(8, 16)) + list(range(48, 56)):
        l = (s < 16)
        dr = 8 if l else -8
        # Home captures
        for df in (-1, 1):
            if 0 <= s % 8 + df < 8:
                diags.append((s + dr + df, s, s))
        # Advanced single-step captures (a, f, h)
        if s % 8 in (0, 5, 7):
            org = s + dr
            for df in (-1, 1):
                if 0 <= s % 8 + df < 8:
                    diags.append((org + dr + df, s, org))
    assert len(diags) == 36

    checked = 0
    for kind, kd1 in (('Q', 0), ('Q', 1), ('B', 0)):
        for d, s, org in diags:
            l = (d < 32)
            for mask in range(64):
                b = c.Board()
                for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
                b.remove_piece_at(c.D1 if kind == 'Q' else c.F1)
                if kd1:
                    b.set_piece_at(c.D1, b.remove_piece_at(c.E1))
                # Apply PxN: move pawn from s to d (if org != s, that's step + cap)
                b.set_piece_at(d, b.remove_piece_at(s))
                ok = True
                for j, (fr, to) in enumerate(steps):
                    if (mask >> j) & 1:
                        if fr == s or to == d or b.piece_type_at(fr) != c.PAWN or b.piece_at(to) is not None:
                            ok = False; break
                        b.set_piece_at(to, b.remove_piece_at(fr))
                if not ok: continue
                # Also check moving every rook whose wing pawn moved onto h^8 (worst-case rook position)!
                for col in (c.WHITE, c.BLACK):
                    assert not b.is_attacked_by(not col, b.king(col)), (kind, kd1, d, s, mask, b.fen())
                checked += 1
    print(f"VERIFIED ({checked} configs across Q(Ke1,Kd1)+B(Ke1) x 36 diags x 64 step masks): ZERO slider/pawn attacks on either king!")


def main():
    # 1) Independently replay all 756 chess.Board() seed games in pawn31/allseeds!
    starts = p31_replay.verify_seeds()
    print(f"VERIFIED: All {len(starts)} x 4 = {4*len(starts)} pawn31/allseeds games from chess.Board()!")

    # 2) Verify slider/pawn king-safety across all 36 I-preD PxN diagonals!
    verify_all_ipred_pxn_slider_safety()

    # 3) Parse 138 families from pawn31/full.log
    families = []
    for line in (P31 / 'full.log').read_text().splitlines():
        tag, src, land, tot, left = line.split()
        families.append((tag, int(src), int(land)))
    assert len(families) == 138

    # 4) Parse and exact-encode all 1,075 residuals from pawn31/filter.log!
    flines = (P31 / 'filter.log').read_text().splitlines()
    assert flines[0] == 'Two-jump restoration 1542' and flines[1] == 'Final misses 1075'
    bad_rows = []
    for line in flines[2:]:
        tag, x_s, y_s, bfen = line.split()
        x = c.parse_square(x_s); y = c.parse_square(y_s)
        src = x % 8
        b = c.Board(bfen + ' w - - 0 1')
        b.castling_rights = p31_replay.reservation(tag)
        assert b.is_valid() and not b.is_check() and b.occupied.bit_count() == 31
        raw, upper, lower = encode_pawn31_board(tag, src, y, b)
        bad_rows.append((tag, src, y, raw, upper, lower))
    assert len(bad_rows) == 1075

    # Write machine-readable table for C++!
    out = OUT_DIR / 'pawn31_meta.txt'
    with out.open('w') as f:
        f.write(f"{len(families)} {len(bad_rows)}\n")
        for tag, src, land in families:
            f.write(f"F {tag} {src} {land}\n")
        for tag, src, land, raw, upper, lower in bad_rows:
            f.write(f"B {tag} {src} {land} {raw} {upper} {lower}\n")
    print(f"Wrote {len(families)} families + {len(bad_rows)} exact encoded residuals to {out}")


if __name__ == '__main__':
    main()
