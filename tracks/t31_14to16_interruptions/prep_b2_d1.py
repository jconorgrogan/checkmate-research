"""Generate ALL Depth-1 quiet leaves across ALL 460 remaining Branch II PxN targets
(confirming every capture is a 3rd capture, every check is a forced 3rd capture, 0 mates, 0 castles),
and write flat job specs for solve_b2_d1.cpp!
"""
import json
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
H = [56, 63, 0, 7]

SLIDER_TEMPLATES = [
    # Straight 3-cycles
    (1, 0, 1,  5, 14, 23, -1, 14), # Bf1 g2 h3
    (1, 0, 1,  5, 12, 19, -1, 12), # Bf1 e2 d3
    (1, 0, 1,  2,  9, 16, -1,  9), # Bc1 b2 a3
    (1, 0, 1,  2, 11, 20, -1, 11), # Bc1 d2 e3
    (1, 1, 1,  3, 10, 17, -1, 10), # Qd1 c2 b3
    (1, 1, 1,  3, 11, 19, -1, 11), # Qd1 d2 d3
    (1, 1, 1,  3, 12, 21, -1, 12), # Qd1 e2 f3
    (0, 0, 1, 61, 54, 47, -1, 54), # Bf8 g7 h6
    (0, 0, 1, 61, 52, 43, -1, 52), # Bf8 e7 d6
    (0, 0, 1, 58, 49, 40, -1, 49), # Bc8 b7 a6
    (0, 0, 1, 58, 51, 44, -1, 51), # Bc8 d7 e6
    (0, 1, 1, 59, 50, 41, -1, 50), # Qd8 c7 b6
    (0, 1, 1, 59, 51, 43, -1, 51), # Qd8 d7 d6
    (0, 1, 1, 59, 52, 45, -1, 52), # Qd8 e7 f6
    # Elbow 4-square 5-cycles
    (1, 0, 0,  5, 14, 21, 28, 14),
    (1, 0, 0,  5, 12, 21, 30, 12),
    (1, 0, 0,  2,  9, 18, 27,  9),
    (1, 0, 0,  2, 11, 18, 25, 11),
    (1, 1, 0,  3, 10, 18, 26, 10),
    (1, 1, 0,  3, 12, 20, 28, 12),
    (0, 0, 0, 61, 54, 45, 36, 54),
    (0, 0, 0, 61, 52, 45, 38, 52),
    (0, 0, 0, 58, 49, 42, 35, 49),
    (0, 0, 0, 58, 51, 42, 33, 51),
    (0, 1, 0, 59, 50, 42, 34, 50),
    (0, 1, 0, 59, 52, 44, 36, 52),
]

def fen4(b):
    parts = b.fen().split()[:4]
    if not b.has_legal_en_passant(): parts[3] = '-'
    return ' '.join(parts)

def pick_sliders(b, ext_home):
    wp = set(b.pieces(c.PAWN, c.WHITE))
    bp = set(b.pieces(c.PAWN, c.BLACK))
    allp = wp | bp
    cands = []
    for tpl in SLIDER_TEMPLATES:
        col, is_q, st02, s0, s1, s2, s3, unlock_sq = tpl
        if s0 == ext_home: continue # don't duplicate moving ext piece!
        if (col == 1 and unlock_sq in wp) or (col == 0 and unlock_sq in bp): continue
        score = (0 if st02 else 10) + (5 if s2 in allp else 0) + (5 if s3 >= 0 and s3 in allp else 0)
        cands.append((score, tpl))
    cands.sort(key=lambda x: x[0])
    picked, seen = [], set()
    for _, tpl in cands:
        key = (tpl[3], tpl[4], tpl[2])
        if key not in seen:
            seen.add(key); picked.append(tpl)
        if len(picked) >= 4: break
    return picked

def main():
    done_fens = set()
    for p in ('remove_certs.txt', 'oxp35_d12_certs.txt', 'twocap_certs.txt', 'twocap_rem691_certs.txt', 'king_certs.txt'):
        for l in (OUT / p).read_text().splitlines():
            done_fens.add(l.split(' | ')[1])
    for l in (OUT / 'oxp35_tree_leaves.jsonl').read_text().splitlines():
        done_fens.add(json.loads(l)['parent_fen'])

    recs = [json.loads(l) for l in (OUT / 'open_13467.jsonl').read_text().splitlines()]
    rem460 = [r for r in recs if r['fen'] not in done_fens]
    assert len(rem460) == 460

    leaves = []
    stats = Counter()
    for r in rem460:
        b = c.Board(r['fen'] + ' 0 1')
        assert b.turn == c.BLACK
        for m in b.legal_moves:
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights and not b.is_castling(m):
                stats['lose_rights'] += 1; continue
            if b.is_capture(m):
                stats['cap3'] += 1; continue
            assert not q.is_checkmate() and not b.is_castling(m)
            if q.is_check():
                has_q = any(not q.is_capture(n) and (lambda t: (t.push(n), t.castling_rights == q.castling_rights or q.is_castling(n))[1])(q.copy(stack=False)) for n in q.legal_moves)
                assert not has_q
                stats['chk_forced3'] += 1; continue
            stats['quiet'] += 1
            leaves.append({
                'parent_fen': r['fen'], 'm1': m.uci(), 'leaf_fen': fen4(q),
                'x': r['x'], 'y': r['y'], 'B': r['cap_from'], 'Z': r['cap_to'],
                'tag': r['tag'], 'has_ep': q.has_legal_en_passant(),
            })
    print("Branch II 460 Depth-1 stats:", dict(sorted(stats.items())))
    with (OUT / 'b2_460_d1_leaves.jsonl').open('w') as f:
        for lf in leaves:
            f.write(json.dumps(lf) + '\n')

    # Deduplicate by leaf_fen!
    uniq = {}
    for lf in leaves:
        uniq.setdefault(lf['leaf_fen'], lf)
    print(f"Distinct Depth-1 leaves: {len(uniq)}")

    jobs = []
    for fen, lf in sorted(uniq.items()):
        pb = c.Board(lf['parent_fen'] + ' 0 1')
        b = c.Board(fen + ' 0 1')
        m1 = c.Move.from_uci(lf['m1'])
        x, y, B, Z = lf['x'], lf['y'], lf['B'], lf['Z']
        x_home = 48 + (x % 8)

        wn = sorted(b.pieces(c.KNIGHT, c.WHITE))
        bn = sorted(b.pieces(c.KNIGHT, c.BLACK))
        wr = sorted(b.pieces(c.ROOK, c.WHITE))
        br = sorted(b.pieces(c.ROOK, c.BLACK))
        wp = sorted(b.pieces(c.PAWN, c.WHITE))
        bp = sorted(b.pieces(c.PAWN, c.BLACK))
        assert len(wn) == 1 and len(bn) == 1 and len(wr) == 2 and len(br) == 2

        # Track rooks from parent!
        p_br = sorted(pb.pieces(c.ROOK, c.BLACK))
        p_ra8 = [s for s in p_br if s % 8 < 4][0]
        p_rh8 = [s for s in p_br if s % 8 >= 4][0]
        rsq = [p_ra8, p_rh8, 64, 64]
        for sq in wr:
            if sq % 8 < 4: rsq[2] = sq
            else: rsq[3] = sq
        if m1.from_square == p_ra8: rsq[0] = m1.to_square
        elif m1.from_square == p_rh8: rsq[1] = m1.to_square
        assert {rsq[0], rsq[1]} == set(br)

        # Extra Black piece moved by m1 (if B, Q, or K; note R is in rsq[0..1], N in bn, P in pawns/y_dst!)
        ext_type, ext_home, ext_cur = 0, 64, 64
        pt = pb.piece_type_at(m1.from_square)
        if pt in (c.BISHOP, c.QUEEN, c.KING):
            ext_type = pt
            ext_home = m1.from_square
            ext_cur = m1.to_square

        # Displaced Black pawn push?
        y_dst = y
        if pt == c.PAWN and m1.from_square == y:
            y_dst = m1.to_square

        rmask = 0
        for j, h in enumerate(H):
            if b.castling_rights & (1 << h): rmask |= (1 << j)

        # Other moved pawns (up to 7!)
        wp_rem = list(wp); wp_rem.remove(Z)
        bp_rem = list(bp); bp_rem.remove(y_dst)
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
        assert len(pawns) <= 7, (len(pawns), fen)

        sliders = pick_sliders(b, ext_home)
        jobs.append((len(jobs), fen, x_home, x, y, y_dst, B, Z, rmask, ext_type, ext_home, ext_cur,
                     int(b.turn), rsq[0], rsq[1], rsq[2], rsq[3], bn[0], wn[0], pawns, sliders))

    with (OUT / 'b2_d1_jobs.txt').open('w') as f:
        for job in jobs:
            (jid, fen, x_home, x, y, y_dst, B, Z, rmask, et, eh, ec,
             turn, r0, r1, r2, r3, u1, v1, pawns, sliders) = job
            pstr = ' '.join(f"{col} {home} {mid} {dst}" for col, home, mid, dst in pawns)
            sstr = ' '.join(f"{t[0]} {t[1]} {t[2]} {t[3]} {t[4]} {t[5]} {t[6]}" for t in sliders)
            f.write(f"{jid} {x_home} {x} {y} {y_dst} {B} {Z} {rmask} {et} {eh} {ec} {turn} {r0} {r1} {r2} {r3} {u1} {v1} {len(pawns)} {pstr} | {len(sliders)} {sstr} | {fen}\n")
    print(f"Wrote {len(jobs)} jobs to {OUT / 'b2_d1_jobs.txt'}")

if __name__ == '__main__':
    main()
