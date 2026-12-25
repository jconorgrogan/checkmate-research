"""Pack ALL 60,683 s5/*.out residuals (290 groups) + ALL 355 open wave4/bishop (B02 d=45) residuals
into one verified lookup table `s5_bad_table.txt` for `locked_castling.cpp`, verifying exact round-trip
encoding against s5/inspect5.py!"""
import sys
from pathlib import Path
import chess as c

assert __debug__

EQ31 = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality')
S5_DIR = EQ31 / 's5'
WB_DIR = EQ31 / 'Checkmate-Four-Diagonals/wave4/bishop'
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t30_branchI_close')

sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

PAWN_HOME = (48, 55, 53, 8, 15, 13)
ROOK_POS = ((56, 57, 48), (63, 62, 55), (0, 1, 8))

def wb_to_board_and_r(mask, rooks, spent, u1, u2, v1, v2):
    assert spent == 1
    b = c.Board(); b.castling_rights = c.BB_H1; b.turn = c.WHITE
    for sq in (57, 62, 1, 6, 56, 63, 0): b.remove_piece_at(sq)
    for j, sq in enumerate(PAWN_HOME):
        if (mask | 4) & (1 << j):
            p = b.remove_piece_at(sq); b.set_piece_at(sq + (8 if j >= 3 else -8), p)
    rr = rooks
    rpos = []
    for j, squares in enumerate(ROOK_POS):
        rpos.append(rr % 3)
        b.set_piece_at(squares[rr % 3], c.Piece(c.ROOK, j == 2)); rr //= 3
    b.remove_piece_at(c.F1)
    for j, sq in enumerate((u1, u2, v1, v2)): b.set_piece_at(sq, c.Piece(c.KNIGHT, j >= 2))
    # Encode into standard s5 r (for B02, d=45 -> f7-f6 is D so fu=0; fl is bit 5 of mask; wings 0,1,2,3 = a8,h8,a1,h1)!
    # Wing j in {0,1,2}: pawn moved iff (mask >> [0,1,3][j]) & 1; rook pos rpos[j] in {0=h, 1=h^1, 2=h^8}
    d0 = (4 if rpos[0] == 2 else (2 * ((mask >> 0) & 1) + rpos[0]))
    d1 = (4 if rpos[1] == 2 else (2 * ((mask >> 1) & 1) + rpos[1]))
    d2 = (4 if rpos[2] == 2 else (2 * ((mask >> 3) & 1) + rpos[2]))
    d3 = 2 * ((mask >> 4) & 1)  # h1 reserved in B02!
    fl = (mask >> 5) & 1
    r = d0 + 5 * d1 + 25 * d2 + 125 * d3 + 1250 * fl
    u = (1 << u1) | (1 << u2)
    v = (1 << v1) | (1 << v2)
    # Cross-check exact equivalence with parse5("B02 45 r u v")!
    chk = parse5(f"B02 45 {r} {u} {v}")
    assert chk.board_fen() == b.board_fen() and chk.turn == b.turn and chk.castling_rights == b.castling_rights
    return r, u, v


def main():
    rows = []
    # 1) Load all 290 s5/*.out files (60,683 rows; assert < 10,000 per file -> no truncation!)
    s5_files = sorted(S5_DIR.glob('*.out'))
    assert len(s5_files) == 290
    s5_cnt = 0
    for f in s5_files:
        lines = f.read_text().splitlines()
        assert len(lines) < 10000, f"Output cap hit: {f}"
        for l in lines:
            tag, d, r, u, v = l.split()
            rows.append((tag, int(d), int(r), int(u), int(v)))
            s5_cnt += 1
    assert s5_cnt == 60683

    # 2) Load all 355 open wave4/bishop (B02 d=45) bishop-absent parents!
    fixed_set = {tuple(map(int, l.split()[:8])) for l in (WB_DIR / 'fixed.cert').read_text().splitlines()}
    wb_cnt = 0
    for l in (WB_DIR / 'export_59.err').read_text().splitlines():
        toks = l.split()
        if not toks or toks[0] != 'miss': continue
        ns = tuple(map(int, toks[1:]))
        if ns[2] != 1 or ns in fixed_set: continue
        r, u, v = wb_to_board_and_r(*ns[:-1])
        rows.append(('B02', 45, r, u, v))
        wb_cnt += 1
    assert wb_cnt == 355

    # Verify total 291 (tag, d) groups exist!
    groups = {(t, d) for t, d, *_ in rows}
    print(f"Loaded {s5_cnt} s5/*.out rows + {wb_cnt} wave4/bishop (B02 d=45) rows = {len(rows)} total rows across {len(groups)} non-empty (tag,d) groups!")

    out = OUT_DIR / 's5_bad_table.txt'
    with out.open('w') as f:
        f.write(f"{len(rows)}\n")
        for tag, d, r, u, v in rows:
            f.write(f"{tag} {d} {r} {u} {v}\n")
    print(f"Wrote {out}")


if __name__ == '__main__':
    main()
