"""Prepare flat job specification file for solve_remove_astar.cpp covering ALL
9,602 non-NxQ OxO distinct targets + ALL 157 OxP distinct targets = 9,759 distinct targets!
"""
import json
from pathlib import Path
import chess as c

assert __debug__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
H = [56, 63, 0, 7] # a8, h8, a1, h1

def main():
    recs = [json.loads(l) for l in (OUT / 'open_13467.jsonl').read_text().splitlines()]
    by_fen = {}
    for r in recs:
        by_fen.setdefault(r['fen'], []).append(r)

    jobs = []
    for fen, rl in sorted(by_fen.items()):
        r0 = rl[0]
        if r0['ck'] == 'PxO': continue
        if r0['det'] == 'NxQ': continue
        b = c.Board(fen + ' 0 1')

        # Determine v_rem (primary) and fallback v_rem2 if applicable
        wn = sorted(b.pieces(c.KNIGHT, c.WHITE))
        bn = sorted(b.pieces(c.KNIGHT, c.BLACK))
        wr = sorted(b.pieces(c.ROOK, c.WHITE))
        br = sorted(b.pieces(c.ROOK, c.BLACK))
        wb = sorted(b.pieces(c.BISHOP, c.WHITE))
        bb = sorted(b.pieces(c.BISHOP, c.BLACK))
        wp = sorted(b.pieces(c.PAWN, c.WHITE))
        bp = sorted(b.pieces(c.PAWN, c.BLACK))

        assert len(br) == 2 and len(wb) == 2 and len(bb) == 2
        if r0['ck'] == 'OxO':
            assert len(wp) == 8 and len(bp) == 8
            if len(wn) == 1 and len(bn) == 1:
                v_rem, v_rem2 = c.B8, c.G8
            elif len(wn) == 0 and len(bn) == 2:
                v_rem, v_rem2 = c.B1, c.G1
            elif len(wn) == 1 and len(bn) == 2 and len(wr) == 1:
                # Missing unreserved White rook
                v_rem = c.H1 if wr[0] % 8 < 4 else c.A1
                v_rem2 = -1
            else:
                raise RuntimeError(f"Unexpected OxO counts: {fen}")
        else:
            # OxP: missing 1 White pawn + 1 White knight (from x->y)
            assert len(wn) == 1 and len(bn) == 2 and len(wr) == 2 and len(bp) == 8 and len(wp) == 7
            wp_files = {sq % 8 for sq in wp}
            miss_f = (set(range(8)) - wp_files).pop()
            v_rem = 8 + miss_f
            v_rem2 = -1

        x, y = r0['x'], r0['y']
        x_home = 48 + (x % 8) # Black pawn home square on rank 7
        assert x == x_home or x == x_home - 8
        assert b.piece_at(y) == c.Piece(c.PAWN, c.BLACK)

        # Assign rooks to wings 0=a8, 1=h8, 2=a1, 3=h1
        rsq = [64, 64, 64, 64]
        for sq in br:
            if sq % 8 < 4: rsq[0] = sq
            else: rsq[1] = sq
        for sq in wr:
            if sq % 8 < 4: rsq[2] = sq
            else: rsq[3] = sq
        if v_rem == c.A1: assert rsq[2] == 64 and rsq[3] != 64
        elif v_rem == c.H1: assert rsq[3] == 64 and rsq[2] != 64
        else: assert all(s != 64 for s in rsq)

        # Extra rook mode: 0=normal corner, 1=Ra8 on a-file (a8..a3), 2=Rh1 on {h1,g1,h2,g2}
        extra_rook_mode = 0
        if rsq[0] not in (56, 57, 48):
            assert rsq[0] == c.A3
            extra_rook_mode = 1
        if rsq[3] not in (7, 6, 15, 64):
            assert rsq[3] == c.G2
            extra_rook_mode = 2

        # Bishop mode: 0=none, 1=Bc8 on c8-h3 diagonal, 2=Bf1 on f1-h3 diagonal
        bishop_mode = 0
        b_sq = 64
        if c.C8 not in bb:
            other = [s for s in bb if s != c.F8][0]
            assert other == c.H3
            bishop_mode = 1
            b_sq = other
        elif c.F1 not in wb:
            other = [s for s in wb if s != c.C1][0]
            assert other == c.G2
            bishop_mode = 2
            b_sq = other

        # Rights mask (4 bits: bit0=a8, bit1=h8, bit2=a1, bit3=h1)
        rmask = 0
        for j, h in enumerate(H):
            if b.castling_rights & (1 << h):
                rmask |= (1 << j)

        # Other moved pawns (exclude v_rem if pawn, and exclude displaced pawn at y whose home is x_home)
        pawns = []
        for sq in wp:
            home = 8 + (sq % 8)
            if sq != home:
                mid = home + 8 if sq - home == 16 else -1
                pawns.append((1, home, mid, sq))
        # Black pawns: remove one copy of y (the displaced pawn from x_home)
        bp_rem = list(bp)
        bp_rem.remove(y)
        for sq in bp_rem:
            home = 48 + (sq % 8)
            if sq != home:
                mid = home - 8 if home - sq == 16 else -1
                pawns.append((0, home, mid, sq))
        assert len(pawns) <= 6, (len(pawns), fen)

        u1 = bn[0] if len(bn) >= 1 else 64
        u2 = bn[1] if len(bn) >= 2 else 64
        v1 = wn[0] if len(wn) >= 1 else 64
        v2 = wn[1] if len(wn) >= 2 else 64
        assert v2 == 64 # Since cap1 took 1 White knight, at most 1 White knight survives!

        jobs.append((len(jobs), fen, r0['branch'], r0['det'], v_rem, v_rem2, x_home, x, y,
                     rmask, extra_rook_mode, bishop_mode, b_sq, int(b.turn),
                     rsq[0], rsq[1], rsq[2], rsq[3], u1, u2, v1, pawns))

    print(f"Prepared {len(jobs)} jobs (expected 9759)")
    assert len(jobs) == 9759

    with (OUT / 'remove_jobs.txt').open('w') as f:
        for job in jobs:
            (jid, fen, br, det, v_rem, v_rem2, x_home, x, y,
             rmask, erm, bm, b_sq, turn, r0s, r1s, r2s, r3s, u1, u2, v1, pawns) = job
            pstr = ' '.join(f"{col} {home} {mid} {dst}" for col, home, mid, dst in pawns)
            f.write(f"{jid} {v_rem} {v_rem2} {x_home} {x} {y} {rmask} {erm} {bm} {b_sq} {turn} {r0s} {r1s} {r2s} {r3s} {u1} {u2} {v1} {len(pawns)} {pstr} | {fen} | {br} {det}\n")
    print(f"Wrote {OUT / 'remove_jobs.txt'}")

if __name__ == '__main__':
    main()
