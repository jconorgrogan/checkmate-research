"""Test closing ALL 251,053 direct Capture-2 interruptions AND 38,493 forced-check
Capture-2 replies from the 60,683 s5 residuals of Checkmate-31-Equality!

Uses ONLY independently-proved 31-piece paired states (outside s5/*.out) as seeds,
replaying legal move sequences (with python-chess, assert __debug__) to exact 30-piece targets.
"""
import sys
import time
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

EQ31 = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality')
S5_DIR = EQ31 / 's5'
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

bits = c.scan_forward
PIECE_NAME = {1: 'P', 2: 'N', 3: 'B', 4: 'R', 5: 'Q', 6: 'K'}

def key(b):
    return (
        b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns,
        b.rooks, b.kings, b.bishops, b.queens,
        b.turn, b.castling_rights,
        b.ep_square if b.has_legal_en_passant() else None,
    )

def stage(b, x, z):
    a = b.copy(stack=False)
    a.set_piece_at(z, a.remove_piece_at(x))
    return a

def rev(m):
    return c.Move(m.to_square, m.from_square)

def banned(tag, d):
    s = (8 if d < 32 else 48) + d % 8
    double = abs(d - s) == 16
    split = double and (s % 8 in (0, 7) or (s % 8 == 5 and tag[1 + int(d < 32)] != '0'))
    return (0 if split else 1 << s) | (1 << ((d + s) // 2) if double else 0)

def run_seq(a, seq, target):
    q = a.copy(stack=False)
    for m in seq:
        if not q.is_legal(m):
            return False
        q.push(m)
    return key(q) == key(target)

def cap_kind(b, m):
    ft = b.piece_type_at(m.from_square)
    tt = 1 if b.is_en_passant(m) else b.piece_type_at(m.to_square)
    return f"{'P' if ft == 1 else 'O'}x{'P' if tt == 1 else 'O'}", f"{PIECE_NAME[ft]}x{PIECE_NAME[tt]}"

def solve_file(filepath_str):
    f = Path(filepath_str)
    tag, d_str, _ = f.name.split('.')
    d = int(d_str)
    lines = f.read_text().splitlines()
    if not lines:
        return f.name, Counter(), Counter(), ([], [])
    miss = {tuple(map(int, l.split()[2:])) for l in lines}
    mask = banned(tag, d)

    direct_stats = Counter()
    forced_stats = Counter()
    direct_misses = []
    forced_misses = []

    for l in lines:
        b = parse5(l)
        r = int(l.split()[2])
        own = b.turn

        def valid(a):
            return (
                not (mask & a.knights)
                and not a.was_into_check()
                and not a.is_check()
                and (r, a.occupied_co[0] & a.knights, a.occupied_co[1] & a.knights) not in miss
            )

        # ---- PART A: Direct tag-preserving captures from b ----
        open_caps = {}
        for m in b.generate_legal_captures():
            p = b.copy(stack=False)
            p.push(m)
            if p.castling_rights != b.castling_rights:
                continue
            k, det = cap_kind(b, m)
            # Method 1: 1-ply alternate knight origin (for knight captures)
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                closed = False
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask):
                    a = stage(b, m.from_square, z)
                    if valid(a) and run_seq(a, [c.Move(z, m.to_square)], p):
                        direct_stats[('closed_1ply', k)] += 1
                        closed = True
                        break
                if closed:
                    continue
            open_caps[m] = (p, k, det)

        if open_caps:
            # Method 2 & 3: 3-ply (stage own knight 1 jump + enemy knight 1 jump)
            # and 5-ply (stage own knight 2 jumps + enemy wait/unwait)
            for x in b.pieces(c.KNIGHT, own):
                if not open_caps:
                    break
                for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    if not open_caps:
                        break
                    # 3-ply first (cheaper!): stage own x->w, enemy k->z
                    if not (mask >> w & 1):
                        for k_sq in b.pieces(c.KNIGHT, not own):
                            if not open_caps:
                                break
                            for z in bits(c.BB_KNIGHT_ATTACKS[k_sq] & ~b.occupied & ~mask & ~(1 << w)):
                                a = stage(stage(b, x, w), k_sq, z)
                                if not valid(a):
                                    continue
                                for m, (p, ck, det) in list(open_caps.items()):
                                    if m.from_square == x or m.to_square == k_sq:
                                        continue
                                    if run_seq(a, [m, c.Move(z, k_sq), c.Move(w, x)], p):
                                        direct_stats[('closed_3ply', ck)] += 1
                                        del open_caps[m]
                                if not open_caps:
                                    break
                    if not open_caps:
                        break
                    # 5-ply: stage own x -> w -> z, play [m, wait, z->w, rev(wait), w->x]
                    for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                        if z == x:
                            continue
                        a = stage(b, x, z)
                        if not valid(a):
                            continue
                        # Find enemy waits (note: we test wait after m!)
                        for m, (p, ck, det) in list(open_caps.items()):
                            if m.from_square == x:
                                continue
                            # Play m on a first to get enemy's legal quiet waits on post-m board
                            if not a.is_legal(m):
                                continue
                            a1 = a.copy(stack=False)
                            a1.push(m)
                            if a1.castling_rights != a.castling_rights:
                                continue
                            found = False
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait):
                                    continue
                                if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, x)], p):
                                    direct_stats[('closed_5ply', ck)] += 1
                                    del open_caps[m]
                                    found = True
                                    break
                        if not open_caps:
                            break

        # Method 4: For remaining open_caps where an ENEMY knight is NOT captured (or IS captured!),
        # try 3-ply with enemy knight staged at z (wait: if m captures enemy knight on m.to_square,
        # can we stage THAT enemy knight? No, it has to be on m.to_square for m to take it!
        # Wait: what if we stage an ENEMY knight 2 jumps away z->w->k_sq and OWN plays a wait?
        # Turn order: a (own) -> m (30p, enemy) -> z->w (own) -> wait (enemy) -> w->k (own)! That's 4 plies, wrong turn!
        # Wait: if own knight is staged 1 jump away AND enemy makes a quiet rook move? No, that changes rook!
        # Wait: what about 3-ply when m is NOT a knight move (e.g. RxN) where own knight x->w and enemy knight k->z? Already tried!
        # What if m captures enemy knight k_sq, and we stage the OTHER enemy knight? Already tried!
        for m, (p, ck, det) in open_caps.items():
            direct_stats[('MISS', ck)] += 1
            direct_stats[('MISS_det', det)] += 1
            if len(direct_misses) < 200:
                direct_misses.append((tag, d, l, m.uci(), ck, det))

        # ---- PART B: Forced-capture checks from b ----
        for m in b.legal_moves:
            if b.is_capture(m):
                continue
            p_chk = b.copy(stack=False)
            p_chk.push(m)
            if p_chk.castling_rights != b.castling_rights and not b.is_castling(m):
                continue
            if not (p_chk.is_check() and not p_chk.is_checkmate()):
                continue
            has_quiet = False
            for n in p_chk.legal_moves:
                if p_chk.is_capture(n):
                    continue
                q = p_chk.copy(stack=False)
                q.push(n)
                if q.castling_rights == p_chk.castling_rights:
                    has_quiet = True
                    break
            if has_quiet:
                continue
            # Collect all tag-preserving capture replies to p_chk
            open_rep = {}
            for n in p_chk.generate_legal_captures():
                q = p_chk.copy(stack=False)
                q.push(n)
                if q.castling_rights != p_chk.castling_rights:
                    continue
                ck, det = cap_kind(p_chk, n)
                # Method F1: 2-ply alt knight origin for checking knight m
                closed = False
                if b.piece_type_at(m.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask):
                        a = stage(b, m.from_square, z)
                        if valid(a) and run_seq(a, [c.Move(z, m.to_square), n], q):
                            forced_stats[('closed_2ply', ck)] += 1
                            closed = True
                            break
                if not closed:
                    open_rep[n] = (q, ck, det)
            # Method F2: 4-ply stage OTHER own knight x->w and enemy knight k->z: [m, n, w->x, z->k]
            if open_rep:
                for x in b.pieces(c.KNIGHT, own):
                    if x == m.from_square or not open_rep:
                        continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied & ~mask):
                        if not open_rep:
                            break
                        for k_sq in b.pieces(c.KNIGHT, not own):
                            if not open_rep:
                                break
                            for z in bits(c.BB_KNIGHT_ATTACKS[k_sq] & ~b.occupied & ~mask & ~(1 << w)):
                                a = stage(stage(b, x, w), k_sq, z)
                                if not valid(a):
                                    continue
                                for n, (q, ck, det) in list(open_rep.items()):
                                    if n.from_square == k_sq:
                                        continue
                                    if run_seq(a, [m, n, c.Move(w, x), c.Move(z, k_sq)], q):
                                        forced_stats[('closed_4ply', ck)] += 1
                                        del open_rep[n]
                                if not open_rep:
                                    break
            # Method F3: 6-ply stage OTHER own knight x->w->z + enemy wait: [m, n, z->w, wait, w->x, rev(wait)]
            if open_rep:
                for x in b.pieces(c.KNIGHT, own):
                    if x == m.from_square or not open_rep:
                        continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                        if not open_rep:
                            break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                            if z == x:
                                continue
                            a = stage(b, x, z)
                            if not valid(a):
                                continue
                            for n, (q, ck, det) in list(open_rep.items()):
                                if not a.is_legal(m):
                                    continue
                                a1 = a.copy(stack=False); a1.push(m)
                                if not a1.is_legal(n):
                                    continue
                                a1.push(n)
                                a2 = a1.copy(stack=False)
                                mv1 = c.Move(z, w)
                                if not a2.is_legal(mv1):
                                    continue
                                a2.push(mv1)
                                for wait in a2.legal_moves:
                                    if a2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a2.is_capture(wait):
                                        continue
                                    if run_seq(a, [m, n, mv1, wait, c.Move(w, x), rev(wait)], q):
                                        forced_stats[('closed_6ply', ck)] += 1
                                        del open_rep[n]
                                        break
                            if not open_rep:
                                break
            for n, (q, ck, det) in open_rep.items():
                forced_stats[('MISS', ck)] += 1
                if len(forced_misses) < 50:
                    forced_misses.append((tag, d, l, m.uci(), n.uci(), ck, det))

    return f.name, direct_stats, forced_stats, (direct_misses, forced_misses)

def main():
    t0 = time.time()
    files = sorted(str(f) for f in S5_DIR.glob('*.out'))
    tot_d = Counter()
    tot_f = Counter()
    d_miss_samples = []
    f_miss_samples = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for fname, ds, fs, (dm, fm) in ex.map(solve_file, files):
            tot_d.update(ds)
            tot_f.update(fs)
            if len(d_miss_samples) < 30:
                d_miss_samples.extend(dm[:5])
            if len(f_miss_samples) < 30:
                f_miss_samples.extend(fm[:5])
    dt = time.time() - t0
    print(f"Finished 290 s5 files in {dt:.1f}s")
    print("\n=== DIRECT CAPTURES FROM 60,683 s5 PARENTS ===")
    for k, v in sorted(tot_d.items()):
        print(f"  {k}: {v}")
    tot_dir = sum(v for (cat, _), v in tot_d.items() if cat != 'MISS_det')
    tot_dir_miss = sum(v for (cat, _), v in tot_d.items() if cat == 'MISS')
    print(f"TOTAL DIRECT: {tot_dir}, CLOSED: {tot_dir - tot_dir_miss} ({100*(tot_dir-tot_dir_miss)/tot_dir:.3f}%), MISS: {tot_dir_miss}")
    print("\n=== FORCED-CHECK CAPTURES FROM 28,657 s5 CHECKS ===")
    for k, v in sorted(tot_f.items()):
        print(f"  {k}: {v}")
    tot_fc = sum(tot_f.values())
    tot_fc_miss = sum(v for (cat, _), v in tot_f.items() if cat == 'MISS')
    print(f"TOTAL FORCED-CHECK REPLIES: {tot_fc}, CLOSED: {tot_fc - tot_fc_miss} ({100*(tot_fc-tot_fc_miss)/tot_fc:.3f}%), MISS: {tot_fc_miss}")
    print("\nSample direct misses:", d_miss_samples[:10])
    print("Sample forced misses:", f_miss_samples[:10])

if __name__ == '__main__':
    main()
