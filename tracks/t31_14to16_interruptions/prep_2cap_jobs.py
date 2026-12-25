"""Prepare flat job specification file for solve_2cap_astar.cpp covering ALL
60 NxQ + ALL 2,596 PxO = 2,656 distinct targets!
"""
import json
from pathlib import Path
import chess as c

assert __debug__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
H = [56, 63, 0, 7] # a8, h8, a1, h1

# Candidate slider templates: (name, col, is_queen, straight02, s0, s1, s2, s3, unlock_pawn_sq)
SLIDER_TEMPLATES = [
    # Straight 3-cycles (3 moves! shortest!)
    ('Bf1_g2h3', 1, 0, 1,  5, 14, 23, -1, 14),
    ('Bf1_e2d3', 1, 0, 1,  5, 12, 19, -1, 12),
    ('Bc1_b2a3', 1, 0, 1,  2,  9, 16, -1,  9),
    ('Bc1_d2e3', 1, 0, 1,  2, 11, 20, -1, 11),
    ('Qd1_c2b3', 1, 1, 1,  3, 10, 17, -1, 10),
    ('Qd1_d2d3', 1, 1, 1,  3, 11, 19, -1, 11),
    ('Qd1_e2f3', 1, 1, 1,  3, 12, 21, -1, 12),
    ('Bf8_g7h6', 0, 0, 1, 61, 54, 47, -1, 54),
    ('Bf8_e7d6', 0, 0, 1, 61, 52, 43, -1, 52),
    ('Bc8_b7a6', 0, 0, 1, 58, 49, 40, -1, 49),
    ('Bc8_d7e6', 0, 0, 1, 58, 51, 44, -1, 51),
    ('Qd8_c7b6', 0, 1, 1, 59, 50, 41, -1, 50),
    ('Qd8_d7d6', 0, 1, 1, 59, 51, 43, -1, 51),
    ('Qd8_e7f6', 0, 1, 1, 59, 52, 45, -1, 52),
    # Elbow 4-square 5-cycles (works even if diagonal rank-3/6 sq is occupied!)
    ('Bf1_g2f3e4', 1, 0, 0,  5, 14, 21, 28, 14),
    ('Bf1_e2f3g4', 1, 0, 0,  5, 12, 21, 30, 12),
    ('Bc1_b2c3d4', 1, 0, 0,  2,  9, 18, 27,  9),
    ('Bc1_d2c3b4', 1, 0, 0,  2, 11, 18, 25, 11),
    ('Qd1_c2c3c4', 1, 1, 0,  3, 10, 18, 26, 10),
    ('Qd1_e2e3e4', 1, 1, 0,  3, 12, 20, 28, 12),
    ('Bf8_g7f6e5', 0, 0, 0, 61, 54, 45, 36, 54),
    ('Bf8_e7f6g5', 0, 0, 0, 61, 52, 45, 38, 52),
    ('Bc8_b7c6d5', 0, 0, 0, 58, 49, 42, 35, 49),
    ('Bc8_d7c6b5', 0, 0, 0, 58, 51, 42, 33, 51),
    ('Qd8_c7c6c5', 0, 1, 0, 59, 50, 42, 34, 50),
    ('Qd8_e7e6e5', 0, 1, 0, 59, 52, 44, 36, 52),
]

def pick_sliders(b, is_nxq):
    """Return up to 3 unlocked slider templates for board `b` (preferring straight3 with unobstructed s2!)."""
    w_pawns = set(b.pieces(c.PAWN, c.WHITE))
    b_pawns = set(b.pieces(c.PAWN, c.BLACK))
    all_pawns = w_pawns | b_pawns
    cands = []
    for tpl in SLIDER_TEMPLATES:
        name, col, is_q, st02, s0, s1, s2, s3, unlock_sq = tpl
        if is_nxq and s0 == c.D1:
            continue # Qd1 is captured in NxQ!
        # Check unlock_sq no longer has its original home pawn in target
        if (col == 1 and unlock_sq in w_pawns) or (col == 0 and unlock_sq in b_pawns):
            continue
        # Rank candidates: prefer straight3 whose s2 is NOT permanently occupied by a non-moving pawn
        # Note: a pawn that moved to s2 can be retracted before doing the slider cycle!
        # Prefer s2 not occupied at all by a pawn in target, and straight02==1
        score = 0
        if st02 == 0: score += 10
        if s2 in all_pawns: score += 5
        if s3 >= 0 and s3 in all_pawns: score += 5
        cands.append((score, tpl))
    cands.sort(key=lambda x: x[0])
    # Deduplicate by s0+st02 and take up to 3
    picked = []
    seen = set()
    for _, tpl in cands:
        key = (tpl[4], tpl[5], tpl[3])
        if key not in seen:
            seen.add(key)
            picked.append(tpl)
    return picked

def main():
    recs = [json.loads(l) for l in (OUT / 'open_13467.jsonl').read_text().splitlines()]
    by_fen = {}
    for r in recs:
        by_fen.setdefault(r['fen'], []).append(r)

    jobs = []
    for fen, rl in sorted(by_fen.items()):
        r0 = rl[0]
        if not (r0['ck'] == 'PxO' or r0['det'] == 'NxQ'):
            continue
        b = c.Board(fen + ' 0 1')

        wn = sorted(b.pieces(c.KNIGHT, c.WHITE))
        bn = sorted(b.pieces(c.KNIGHT, c.BLACK))
        wr = sorted(b.pieces(c.ROOK, c.WHITE))
        br = sorted(b.pieces(c.ROOK, c.BLACK))
        wp = sorted(b.pieces(c.PAWN, c.WHITE))
        bp = sorted(b.pieces(c.PAWN, c.BLACK))

        assert len(wr) == 2 and len(br) == 2 and len(wp) == 8 and len(bp) == 8
        rsq = [64, 64, 64, 64]
        for sq in br:
            if sq % 8 < 4: rsq[0] = sq
            else: rsq[1] = sq
        for sq in wr:
            if sq % 8 < 4: rsq[2] = sq
            else: rsq[3] = sq
        assert all(s < 64 for s in rsq)

        rmask = 0
        for j, h in enumerate(H):
            if b.castling_rights & (1 << h):
                rmask |= (1 << j)

        x, y = r0['x'], r0['y']
        x_home = 48 + (x % 8)

        if r0['det'] == 'NxQ':
            mode = 0
            B_sq, Z_sq = -1, c.D1
            # Remove displaced pawn at y from bp
            bp_rem = list(bp); bp_rem.remove(y)
            wp_rem = list(wp)
        elif r0['cap_mover'] == 1:
            mode = 1
            B_sq, Z_sq = r0['cap_from'], r0['cap_to']
            assert B_sq // 8 == 1
            bp_rem = list(bp); bp_rem.remove(y)
            wp_rem = list(wp); wp_rem.remove(Z_sq)
        else:
            B_sq, Z_sq = r0['cap_from'], r0['cap_to']
            if B_sq == y:
                mode = 3 # chain: x -> y -> Z
                assert x == x_home
                bp_rem = list(bp); bp_rem.remove(Z_sq)
                wp_rem = list(wp)
            else:
                mode = 2 # independent Black PxN: x -> y and B -> Z
                assert x == x_home and B_sq // 8 == 6
                bp_rem = list(bp); bp_rem.remove(y); bp_rem.remove(Z_sq)
                wp_rem = list(wp)

        pawns = []
        for sq in wp_rem:
            home = 8 + (sq % 8)
            if sq != home:
                mid = home + 8 if sq - home == 16 else -1
                pawns.append((1, home, mid, sq))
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

        sliders = pick_sliders(b, mode == 0)
        jobs.append((len(jobs), fen, r0['branch'], r0['det'], mode, x_home, x, y, B_sq, Z_sq,
                     rmask, int(b.turn), rsq[0], rsq[1], rsq[2], rsq[3], u1, u2, v1, v2, pawns, sliders))

    print(f"Prepared {len(jobs)} 2cap jobs (expected 2656 = 60 NxQ + 2596 PxO)")
    assert len(jobs) == 2656

    with (OUT / 'twocap_jobs.txt').open('w') as f:
        for job in jobs:
            (jid, fen, br, det, mode, x_home, x, y, B_sq, Z_sq,
             rmask, turn, r0s, r1s, r2s, r3s, u1, u2, v1, v2, pawns, sliders) = job
            pstr = ' '.join(f"{col} {home} {mid} {dst}" for col, home, mid, dst in pawns)
            sstr = ' '.join(f"{t[1]} {t[2]} {t[3]} {t[4]} {t[5]} {t[6]} {t[7]}" for t in sliders)
            f.write(f"{jid} {mode} {x_home} {x} {y} {B_sq} {Z_sq} {rmask} {turn} {r0s} {r1s} {r2s} {r3s} {u1} {u2} {v1} {v2} {len(pawns)} {pstr} | {len(sliders)} {sstr} | {fen} | {br} {det}\n")
    print(f"Wrote {OUT / 'twocap_jobs.txt'}")

if __name__ == '__main__':
    main()
