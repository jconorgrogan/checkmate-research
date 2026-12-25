"""Prepare flat job specs for solve_oxp35_d12.cpp covering ALL 1,904 distinct Depth-1/2
leaves of the 35 remaining Branch II OxP targets!
"""
import json
from pathlib import Path
import chess as c

assert __debug__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
H = [56, 63, 0, 7]

def main():
    leaves = [json.loads(l) for l in (OUT / 'oxp35_tree_leaves.jsonl').read_text().splitlines()]
    uniq = {}
    for lf in leaves:
        uniq.setdefault(lf['leaf_fen'], lf)
    print(f"Preparing {len(uniq)} distinct OxP-35 leaf jobs...")

    jobs = []
    for fen, lf in sorted(uniq.items()):
        b = c.Board(fen + ' 0 1')
        v_rem = lf['v_rem']
        x_home, x, y = lf['x_home'], lf['x'], lf['y']
        is_bxp = lf['is_bxp']
        m1, m2 = lf['m1'], lf['m2']

        wn = sorted(b.pieces(c.KNIGHT, c.WHITE))
        bn = sorted(b.pieces(c.KNIGHT, c.BLACK))
        wr = sorted(b.pieces(c.ROOK, c.WHITE))
        br = sorted(b.pieces(c.ROOK, c.BLACK))
        wp = sorted(b.pieces(c.PAWN, c.WHITE))
        bp = sorted(b.pieces(c.PAWN, c.BLACK))
        wb = sorted(b.pieces(c.BISHOP, c.WHITE))
        bb = sorted(b.pieces(c.BISHOP, c.BLACK))
        bq = sorted(b.pieces(c.QUEEN, c.BLACK))
        bk = b.king(c.BLACK)
        assert len(wn) == 1 and len(bn) == 2 and len(wr) == 2 and len(br) == 2

        # Rooks: track a8, h8, a1, h1.
        # In RxP, Ra8 might have moved off a-file (e.g. a3-b3..g3)! Find which Black rook is Ra8 vs Rh8!
        # Rh8 is on {h8, g8, h7} (only moves in corner; wait: could m2 move Rh8? Yes, e.g. h7->h8 or h7->g7 if g7 moved? g7 never moved!).
        # Let's check parent board to identify exactly which rook is Ra8 vs Rh8!
        pb = c.Board(lf['parent_fen'] + ' 0 1')
        # On parent board:
        p_br = sorted(pb.pieces(c.ROOK, c.BLACK))
        p_ra8 = [s for s in p_br if s % 8 < 4][0]
        p_rh8 = [s for s in p_br if s % 8 >= 4][0]
        rsq = [p_ra8, p_rh8, 64, 64]
        for sq in wr:
            if sq % 8 < 4: rsq[2] = sq
            else: rsq[3] = sq
        if m2:
            m2_obj = c.Move.from_uci(m2)
            if m2_obj.from_square == p_ra8: rsq[0] = m2_obj.to_square
            elif m2_obj.from_square == p_rh8: rsq[1] = m2_obj.to_square
        assert {rsq[0], rsq[1]} == set(br), (rsq, br, fen, m2)

        # Moving Bc8 (in BxP): on parent board Bc8 is on h3(23), Bf8 is on f8(61)
        bc8_sq = 58
        if is_bxp:
            other_bb = [s for s in bb if s != c.F8]
            assert len(other_bb) == 1
            bc8_sq = other_bb[0]

        # Extra Black piece moved by m2 (if Qd8, Ke8, or Bf8 moved!)
        # Format: ext_type (0=none, 3=Bf8, 5=Qd8, 6=Ke8), ext_home, ext_cur
        ext_type, ext_home, ext_cur = 0, 64, 64
        if bq[0] != c.D8:
            ext_type, ext_home, ext_cur = 5, c.D8, bq[0]
        elif bk != c.E8:
            ext_type, ext_home, ext_cur = 6, c.E8, bk
        elif c.F8 not in bb:
            # Bf8 moved!
            assert not is_bxp # wait: could Bf8 move in BxP? Check!
            ext_type, ext_home, ext_cur = 3, c.F8, [s for s in bb if s != c.C8][0]

        # Optional White waiter slider unlocked by m1 (for Depth-1 single pushes b2b3/c2c3/d2d3/e2e3/g2g3!)
        # wsl_type (0=none, 3=B, 5=Q), wsl_home, wsl_step
        wsl_map = {
            'b2b3': (3, c.C1, c.B2),
            'c2c3': (5, c.D1, c.C2),
            'd2d3': (5, c.D1, c.D2),
            'e2e3': (5, c.D1, c.E2),
            'g2g3': (3, c.F1, c.G2),
        }
        wsl_type, wsl_home, wsl_step = wsl_map.get(m1, (0, 64, 64))

        # Check if displaced Black pawn on y moved via m2 (e.g. c6-c5 or b6-b5 or b5-b4)!
        y_dst = y
        if m2:
            m2_obj = c.Move.from_uci(m2)
            if m2_obj.from_square == y and pb.piece_at(y) == c.Piece(c.PAWN, c.BLACK):
                y_dst = m2_obj.to_square

        # Rights mask
        rmask = 0
        for j, h in enumerate(H):
            if b.castling_rights & (1 << h): rmask |= (1 << j)

        # Other moved pawns (up to 7!)
        pawns = []
        for sq in wp:
            home = 8 + (sq % 8)
            if sq != home:
                mid = home + 8 if sq - home == 16 else -1
                pawns.append((1, home, mid, sq))
        bp_rem = list(bp)
        bp_rem.remove(y_dst)
        for sq in bp_rem:
            home = 48 + (sq % 8)
            if sq != home:
                mid = home - 8 if home - sq == 16 else -1
                pawns.append((0, home, mid, sq))
        assert len(pawns) <= 7, (len(pawns), fen)

        jobs.append((len(jobs), fen, v_rem, x_home, x, y, y_dst, rmask, is_bxp, bc8_sq,
                     ext_type, ext_home, ext_cur, wsl_type, wsl_home, wsl_step,
                     int(b.turn), rsq[0], rsq[1], rsq[2], rsq[3], bn[0], bn[1], wn[0], pawns))

    with (OUT / 'oxp35_d12_jobs.txt').open('w') as f:
        for job in jobs:
            (jid, fen, v_rem, x_home, x, y, y_dst, rmask, is_bxp, bc8_sq,
             et, eh, ec, wt, wh, ws, turn, r0, r1, r2, r3, u1, u2, v1, pawns) = job
            pstr = ' '.join(f"{col} {home} {mid} {dst}" for col, home, mid, dst in pawns)
            f.write(f"{jid} {v_rem} {x_home} {x} {y} {y_dst} {rmask} {is_bxp} {bc8_sq} {et} {eh} {ec} {wt} {wh} {ws} {turn} {r0} {r1} {r2} {r3} {u1} {u2} {v1} {len(pawns)} {pstr} | {fen}\n")
    print(f"Wrote {len(jobs)} jobs to {OUT / 'oxp35_d12_jobs.txt'}")

if __name__ == '__main__':
    main()
