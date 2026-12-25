"""Diagnose all remaining misses in s5 + test 1/3/5-ply paired-neighbor closing on:
  - w5ucorner, w5c3, wave4/bishop (Branch I-postD remainder)
  - Branch II (1,075 pawn31 residuals, 10,090 open captures)
  - Branch III-postD (wave4/late 28,216 boards, 81,349 direct + 22,313 forced)
Also inspect the exact structure of the 70,136 + 1,064 s5 misses!
"""
import os
import sys
import ast
import time
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
TS = FD / 'Checkmate-Three-Steps'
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

def diagnose_s5_file(filepath_str):
    f = Path(filepath_str)
    tag, d_str, _ = f.name.split('.')
    d = int(d_str)
    lines = f.read_text().splitlines()
    if not lines:
        return Counter()
    miss = {tuple(map(int, l.split()[2:])) for l in lines}
    mask = banned(tag, d)
    diag = Counter()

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

        open_caps = {}
        for m in b.generate_legal_captures():
            p = b.copy(stack=False)
            p.push(m)
            if p.castling_rights != b.castling_rights:
                continue
            k, det = cap_kind(b, m)
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                closed = False
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask):
                    a = stage(b, m.from_square, z)
                    if valid(a) and run_seq(a, [c.Move(z, m.to_square)], p):
                        closed = True
                        break
                if closed:
                    continue
            open_caps[m] = (p, k, det)

        if open_caps:
            for x in b.pieces(c.KNIGHT, own):
                if not open_caps:
                    break
                for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    if not open_caps:
                        break
                    for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                        if z == x:
                            continue
                        a = stage(b, x, z)
                        if not valid(a):
                            continue
                        for m, (p, ck, det) in list(open_caps.items()):
                            if m.from_square == x or not a.is_legal(m):
                                continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if a1.castling_rights != a.castling_rights:
                                continue
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait):
                                    continue
                                if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, x)], p):
                                    del open_caps[m]
                                    break
                        if not open_caps:
                            break

        for m, (p, ck, det) in open_caps.items():
            # Classify WHY this missed!
            dst = m.to_square
            tt = b.piece_type_at(dst)
            if det == 'NxB':
                sqn = c.square_name(dst)
                # Is this bishop's wing reserved?
                res = False
                if dst == c.F1 and tag[2] == '2': res = True
                if dst == c.F8 and tag[1] == '2': res = True
                # Note c1 and c8 can ALWAYS be removed keeping all 4 rights!
                diag[('NxB', sqn, 'res' if res else 'FREE_REMOVE')] += 1
            elif det == 'NxP':
                is_home = dst // 8 in (1, 6)
                diag[('NxP', 'home_stat' if is_home else 'moved_D_or_afh', c.square_name(dst))] += 1
            elif det == 'NxN':
                # Check if victim is on rank 1 or rank 8 (corner/back-rank knight!)
                # Also check if victim has ANY legal move on b
                diag[('NxN', f'vic_r{dst//8+1}', f'turn_{int(own)}', tag[0])] += 1
                diag[('NxN_sq', c.square_name(dst))] += 1
            else:
                diag[(det, tag, c.square_name(d), m.uci())] += 1

    return diag

def test_wave4_late_file(filepath_str):
    f = Path(filepath_str)
    lines = f.read_text().splitlines()
    if not lines:
        return Counter(), Counter()
    H = [56, 63, 0, 7]
    def decode(t, x, y, d, r, u, v):
        b = c.Board()
        s = (8 if d < 32 else 48) + d % 8
        for j, h in enumerate(H):
            b.remove_piece_at(h ^ 1)
            a = r // 5**j % 5
            if a >= 2 and (h ^ 8) != s:
                b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
            if a in (1, 3):
                b.set_piece_at(h ^ 1, b.remove_piece_at(h))
        for i, h in enumerate((53, 13)):
            if r // 625 >> i & 1:
                b.set_piece_at(h ^ 24, b.remove_piece_at(h))
        b.set_piece_at(y, b.remove_piece_at(x))
        b.set_piece_at(d, b.remove_piece_at(s))
        for j, h in enumerate(H):
            if r // 5**j % 5 == 4:
                b.set_piece_at(h ^ 8, b.remove_piece_at(h))
        for z in c.scan_forward(u):
            b.set_piece_at(z, c.Piece(2, False))
        b.set_piece_at(v, c.Piece(2, True))
        b.turn = d >= 32
        b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
        return b

    rows = []
    bad = set()
    for line in lines:
        t, *w = line.split()
        t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        b = decode(t, x, y, d, r, u, v)
        rows.append((t, x, y, d, b))
        bad.add((t, x, y, d, key(b)))

    def good(t, x, y, d, a):
        s = (8 if d < 32 else 48) + d % 8
        if (s % 8 not in (0, 7) and not (s % 8 == 5 and t[int(d < 32)] != '0')) and a.piece_at(s):
            return False
        if abs(s - d) == 16 and a.piece_at((s + d) // 2):
            return False
        if x != 53 and int(t[0]) != (1 if x == 48 else 2) and a.piece_type_at(x + 8) != 2:
            return False
        return a.is_valid() and not a.is_check() and (t, x, y, d, key(a)) not in bad

    dstats = Counter()
    fstats = Counter()
    for t, x, y, d, b in rows:
        own = b.turn
        open_caps = {}
        for m in b.generate_legal_captures():
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights:
                continue
            # Skip already closed by C47
            if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False:
                continue
            if b.piece_type_at(m.from_square) == c.PAWN and b.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
                continue
            ck, det = cap_kind(b, m)
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                closed = False
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                    a = stage(b, m.from_square, z)
                    if good(t, x, y, d, a) and run_seq(a, [c.Move(z, m.to_square)], p):
                        dstats[('closed_1ply', ck)] += 1
                        closed = True
                        break
                if closed:
                    continue
            open_caps[m] = (p, ck, det)

        if open_caps:
            for e in b.pieces(c.KNIGHT, own):
                if not open_caps:
                    break
                for w in bits(c.BB_KNIGHT_ATTACKS[e] & ~b.occupied):
                    if not open_caps:
                        break
                    for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied):
                        if z == e:
                            continue
                        a = stage(b, e, z)
                        if not good(t, x, y, d, a):
                            continue
                        for m, (p, ck, det) in list(open_caps.items()):
                            if m.from_square == e or not a.is_legal(m):
                                continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if a1.castling_rights != a.castling_rights:
                                continue
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait):
                                    continue
                                if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, e)], p):
                                    dstats[('closed_5ply', ck)] += 1
                                    del open_caps[m]
                                    break
                        if not open_caps:
                            break
        for m, (p, ck, det) in open_caps.items():
            dstats[('MISS', ck)] += 1
            dstats[('MISS_det', det)] += 1
            # Check if 8 intact pairs!
            if det == 'PxN' and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
                dstats[('MISS_boomerang8', det)] += 1

        # Forced checks
        for m in b.legal_moves:
            if b.is_capture(m):
                continue
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights:
                continue
            if not (p.is_check() and not p.is_checkmate()):
                continue
            has_q = False
            for n in p.legal_moves:
                if p.is_capture(n): continue
                q = p.copy(stack=False); q.push(n)
                if q.castling_rights == p.castling_rights:
                    has_q = True; break
            if has_q:
                continue
            for n in p.generate_legal_captures():
                q = p.copy(stack=False); q.push(n)
                if q.castling_rights != p.castling_rights:
                    continue
                if p.turn == True and x == 53 and n == c.Move(8 + y % 8, 21):
                    continue
                ck, det = cap_kind(p, n)
                closed = False
                if b.piece_type_at(m.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                        a = stage(b, m.from_square, z)
                        if good(t, x, y, d, a) and run_seq(a, [c.Move(z, m.to_square), n], q):
                            fstats[('closed_2ply', ck)] += 1
                            closed = True
                            break
                if closed:
                    continue
                # 6-ply other own knight (if own has 2 knights, i.e. Upper!)
                for e in b.pieces(c.KNIGHT, own):
                    if e == m.from_square or closed:
                        continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[e] & ~b.occupied):
                        if closed: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied):
                            if z == e or closed: continue
                            a = stage(b, e, z)
                            if not good(t, x, y, d, a) or not a.is_legal(m): continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if not a1.is_legal(n): continue
                            a1.push(n)
                            mv1 = c.Move(z, w)
                            if not a1.is_legal(mv1): continue
                            a2 = a1.copy(stack=False); a2.push(mv1)
                            for wait in a2.legal_moves:
                                if a2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a2.is_capture(wait): continue
                                if run_seq(a, [m, n, mv1, wait, c.Move(w, e), rev(wait)], q):
                                    fstats[('closed_6ply', ck)] += 1
                                    closed = True
                                    break
                if not closed:
                    fstats[('MISS', ck)] += 1
                    fstats[('MISS_det', det)] += 1
    return dstats, fstats

def main():
    t0 = time.time()
    print("=== DIAGNOSING s5 70,136 MISSES ===")
    s5_files = sorted(str(f) for f in S5_DIR.glob('*.out'))
    tot_diag = Counter()
    with ProcessPoolExecutor(max_workers=14) as ex:
        for d in ex.map(diagnose_s5_file, s5_files):
            tot_diag.update(d)
    print(f"s5 diag done in {time.time()-t0:.1f}s")
    for prefix in ('NxB', 'NxN', 'NxN_sq', 'NxP'):
        items = [(k, v) for k, v in tot_diag.items() if k[0] == prefix]
        items.sort(key=lambda kv: -kv[1])
        print(f"  {prefix} (total={sum(v for _, v in items)}): {items[:15]}")
    others = [(k, v) for k, v in tot_diag.items() if k[0] not in ('NxB', 'NxN', 'NxN_sq', 'NxP')]
    others.sort(key=lambda kv: -kv[1])
    print(f"  Others (NxR/RxN/PxN, total={sum(v for _, v in others)}): {others[:15]}")

    t1 = time.time()
    print("\n=== TESTING wave4/late (Branch III-postD: 81,349 direct + 22,313 forced) ===")
    late_files = sorted(str(f) for f in (FD / 'wave4/late').glob('*.vleft'))
    tot_ld, tot_lf = Counter(), Counter()
    with ProcessPoolExecutor(max_workers=14) as ex:
        for ds, fs in ex.map(test_wave4_late_file, late_files):
            tot_ld.update(ds)
            tot_lf.update(fs)
    print(f"wave4/late done in {time.time()-t1:.1f}s")
    print("  Direct:", dict(sorted(tot_ld.items())))
    ld_tot = sum(v for (cat, _), v in tot_ld.items() if cat not in ('MISS_det', 'MISS_boomerang8'))
    ld_miss = sum(v for (cat, _), v in tot_ld.items() if cat == 'MISS')
    print(f"  DIRECT TOTAL={ld_tot}, CLOSED={ld_tot - ld_miss} ({100*(ld_tot-ld_miss)/ld_tot:.2f}%), MISS={ld_miss}")
    print("  Forced:", dict(sorted(tot_lf.items())))
    lf_tot = sum(v for (cat, _), v in tot_lf.items() if cat != 'MISS_det')
    lf_miss = sum(v for (cat, _), v in tot_lf.items() if cat == 'MISS')
    print(f"  FORCED TOTAL={lf_tot}, CLOSED={lf_tot - lf_miss} ({100*(lf_tot-lf_miss)/lf_tot:.2f}%), MISS={lf_miss}")

if __name__ == '__main__':
    main()
