"""
Detailed inspection of ALL surviving nb == 6 Capture-2 branches after Stage 1 (SA-3 + SA-4 + SA-7):
1. Branch II (1,075 list): exact surviving 13p & (3+3) branches (total + those reaching 29p/8p, 28p/4p, 27p/0-1p)
2. Branch III-postD (wave4/late): exact surviving (3+3) branches (total + those reaching 29p/8p, 28p/4p, 27p/0-1p)
3. Branch III-preD (4 home diagonals): exact surviving (3+3) templates reaching 29p/8p, 28p/4p, 27p/0-1p
"""
import os, sys, time
from pathlib import Path
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
TS = FD / 'Checkmate-Three-Steps'
LATE_DIR = FD / 'wave4/late'
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T38 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27')

sys.path.insert(0, str(T07))
import close_branch2_and_3postd as cb

FILES = "abcdefgh"
fn = lambda s: "".join(FILES[i] for i in sorted(s))
bits = c.scan_forward


def blocked_sig(b):
    locked = []
    for f in range(8):
        ws = sorted(sq // 8 for sq in bits(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f]))
        bs = sorted(sq // 8 for sq in bits(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f]))
        if ws and bs and ws[0] < bs[-1]:
            mw, mb = ws[0], bs[-1]
            s = ''.join('1' if col else '2' for _, col in sorted([(r, True) for r in ws if r < mb] + [(r, False) for r in bs if r > mw]))
            locked.append(s)
        else:
            locked.append('')
    nb = sum(1 for s in locked if s)
    lp = sum(len(s) for s in locked)
    return nb, lp, tuple(locked)


def reaches_targets(locked):
    """Given a 6-blocked-file locked tuple, returns (reaches_29, reaches_28, reaches_27, shape_tag)."""
    nb = sum(1 for s in locked if s)
    if nb != 6:
        return False, False, False, None
    lp = sum(len(s) for s in locked)
    hs = frozenset(i for i, s in enumerate(locked) if not s)
    lens = tuple(sorted(len(s) for s in locked))
    r29 = r28 = r27 = False
    if lp == 13:
        t = next(i for i, s in enumerate(locked) if len(s) == 3)
        for w in (t - 1, t + 1):
            if 0 <= w < 8 and w not in hs:
                r29 = True
                rem4 = sorted(set(range(8)) - (hs | {t, w}))
                if any((a + 1) in rem4 for a in rem4):
                    r28 = True
                if rem4[1] == rem4[0] + 1 and rem4[3] == rem4[2] + 1:
                    r27 = True
        return r29, r28, r27, ('13p', FILES[t], fn(hs))
    elif lp == 14 and lens == (0, 0, 2, 2, 2, 2, 3, 3):
        t1, t2 = sorted(i for i, s in enumerate(locked) if len(s) == 3)
        p1, p2 = locked[t1], locked[t2]
        intact = set(range(8)) - hs - {t1, t2}
        # Way A (strict polarity!)
        if t2 == t1 + 1 and p1 != p2:
            r29 = True
            rem4 = sorted(intact)
            if any((a + 1) in rem4 for a in rem4):
                r28 = True
            if rem4[1] == rem4[0] + 1 and rem4[3] == rem4[2] + 1:
                r27 = True
        # Way B
        for w1 in (t1 - 1, t1 + 1):
            if w1 not in intact: continue
            for w2 in (t2 - 1, t2 + 1):
                if w2 not in intact or w2 == w1: continue
                r28 = True
                rem2 = sorted(intact - {w1, w2})
                if rem2[1] == rem2[0] + 1:
                    r27 = True
        return r29, r28, r27, ('33', fn(hs), f"{FILES[t1]}({p1}){FILES[t2]}({p2})")
    return False, False, False, ('other', lp, lens)


def inspect_branch_II():
    print("=" * 78)
    print("1. BRANCH II SURVIVING nb == 6 BRANCHES (POST SA-7)")
    print("=" * 78)
    sys.path.insert(0, str(TS / 'Checkmate-30-Proof/pawn31'))
    pairs_dir = TS / 'pairs'
    sys.path.insert(0, str(pairs_dir))
    old_cwd = os.getcwd()
    os.chdir(pairs_dir)
    import proof as pr
    covered = pr.read(['a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'])
    rows = pr.rows

    def other_newseeds(i, m, n, g):
        t, x, y, b = rows[i]
        s = next(iter(b.pieces(2, True)))
        h = s ^ 17
        if b.piece_at(h) != c.Piece(2, False): return None
        for z in bits(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
            a = b.copy(stack=False)
            a.set_piece_at(z, a.remove_piece_at(s))
            a.set_piece_at(s, a.remove_piece_at(h))
            if not pr.ok(t, x, y, a): continue
            seq = [m, c.Move(s, h), c.Move(z, s), n]
            try: q = pr.replay(a, [e.uci() for e in seq], True)
            except AssertionError: continue
            if pr.key(q) == pr.key(g): return a, seq
        return None

    open_items = []
    for i, (tag, x, y, b0) in enumerate(rows):
        for mm in b0.legal_moves:
            if b0.is_capture(mm):
                a = b0.copy(stack=False); a.push(mm)
                if a.castling_rights != b0.castling_rights: continue
                if b0.piece_type_at(mm.to_square) == c.PAWN and mm.to_square % 8 == y % 8 and b0.turn == False: continue
                if b0.piece_type_at(mm.from_square) == c.PAWN and b0.turn == True and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8: continue
                nb, lp, locked = blocked_sig(a)
                if nb > 6: continue
                # Re-run SA-7 closure checks
                closed = False
                if b0.piece_type_at(mm.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[mm.to_square] & ~b0.occupied):
                        cand = cb.stage(b0, mm.from_square, z)
                        if pr.ok(tag, x, y, cand) and cb.run_seq(cand, [c.Move(z, mm.to_square)], a):
                            closed = True; break
                if not closed and b0.piece_type_at(mm.from_square) != c.KNIGHT:
                    lk = next(iter(b0.pieces(c.KNIGHT, c.WHITE)))
                    for w in bits(c.BB_KNIGHT_ATTACKS[lk] & ~b0.occupied):
                        if closed: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b0.occupied):
                            if z == lk: continue
                            cand = cb.stage(b0, lk, z)
                            if not pr.ok(tag, x, y, cand) or not cand.is_legal(mm): continue
                            c1 = cand.copy(stack=False); c1.push(mm)
                            if c1.castling_rights != cand.castling_rights: continue
                            for wait in c1.legal_moves:
                                if c1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or c1.is_capture(wait): continue
                                if cb.run_seq(cand, [mm, wait, c.Move(z, w), cb.rev(wait), c.Move(w, lk)], a):
                                    closed = True; break
                            if closed: break
                if not closed and cb.safe_stationary_removal([b0], mm.to_square, tag):
                    closed = True
                if not closed:
                    r29, r28, r27, stag = reaches_targets(locked)
                    ck, det = cb.cap_kind(b0, mm)
                    open_items.append((1, tag, x, y, det, mm.uci(), r29, r28, r27, stag, a.board_fen(), int(a.turn), a.castling_rights))
                continue

            q = pr.step(b0, mm)
            if not q or (i, mm.uci()) in covered: continue
            for n in q.generate_legal_captures():
                a = q.copy(stack=False); a.push(n)
                if a.castling_rights != q.castling_rights: continue
                if not pr.locks(tag, x, y, b0) and other_newseeds(i, mm, n, a): continue
                if q.piece_type_at(n.to_square) == c.PAWN and n.to_square % 8 == y % 8 and q.turn == False: continue
                if q.piece_type_at(n.from_square) == c.PAWN and q.turn == True and n.from_square % 8 == y % 8 and n.to_square % 8 == x % 8: continue
                nb, lp, locked = blocked_sig(a)
                if nb > 6: continue
                closed = False
                if q.piece_type_at(n.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[n.to_square] & ~b0.occupied):
                        cand = cb.stage(b0, n.from_square, z)
                        if pr.ok(tag, x, y, cand) and cb.run_seq(cand, [mm, c.Move(z, n.to_square)], a):
                            closed = True; break
                if not closed:
                    for uk in b0.pieces(c.KNIGHT, c.BLACK):
                        if uk == n.from_square or closed: continue
                        for w in bits(c.BB_KNIGHT_ATTACKS[uk] & ~b0.occupied):
                            if closed: break
                            for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b0.occupied):
                                if z == uk: continue
                                cand = cb.stage(b0, uk, z)
                                if not pr.ok(tag, x, y, cand) or not cand.is_legal(mm): continue
                                c1 = cand.copy(stack=False); c1.push(mm)
                                if not c1.is_legal(n): continue
                                c2 = c1.copy(stack=False); c2.push(n)
                                if c2.castling_rights != cand.castling_rights: continue
                                for wait in c2.legal_moves:
                                    if c2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or c2.is_capture(wait): continue
                                    if cb.run_seq(cand, [mm, n, wait, c.Move(z, w), cb.rev(wait), c.Move(w, uk)], a):
                                        closed = True; break
                                if closed: break
                if not closed and cb.safe_stationary_removal([b0, q], n.to_square, tag):
                    closed = True
                if not closed:
                    r29, r28, r27, stag = reaches_targets(locked)
                    ck, det = cb.cap_kind(q, n)
                    open_items.append((2, tag, x, y, det, f"{mm.uci()}+{n.uci()}", r29, r28, r27, stag, a.board_fen(), int(a.turn), a.castling_rights))

    os.chdir(old_cwd)
    print(f"Total Branch II open nb==6 branches: {len(open_items)}")
    uniq_all = {(it[10], it[11], it[12]) for it in open_items}
    reach_any = [it for it in open_items if it[6] or it[7] or it[8]]
    uniq_reach = {(it[10], it[11], it[12]) for it in reach_any}
    reach_29 = [it for it in open_items if it[6]]
    uniq_29 = {(it[10], it[11], it[12]) for it in reach_29}
    print(f"  Distinct target states (all nb==6): {len(uniq_all)}")
    print(f"  Reaching ANY of (29p/8p, 28p/4p, 27p/0-1p): {len(reach_any)} raw -> {len(uniq_reach)} DISTINCT targets!")
    print(f"  Reaching 29p/8p: {len(reach_29)} raw -> {len(uniq_29)} DISTINCT targets!")
    by_cat = Counter((it[0], it[4], it[9][0], it[6], it[7], it[8]) for it in open_items)
    for k, v in sorted(by_cat.items()):
        print(f"    ply={k[0]} det={k[1]} kind={k[2]} r29={k[3]} r28={k[4]} r27={k[5]}: {v}")
    by_shape = Counter((it[9], it[0], it[4], it[6], it[7], it[8]) for it in reach_any)
    print("  Breakdown of reaching-any by (shape, ply, det):")
    for k, v in sorted(by_shape.items()):
        print(f"    {k[0]} ply={k[1]} {k[2]} [29={k[3]},28={k[4]},27={k[5]}]: {v}")


def _inspect_late_file(fp_str):
    f = Path(fp_str)
    lines = f.read_text().splitlines()
    if not lines: return []
    H = [56, 63, 0, 7]
    def decode(t, x, y, d, r, u, v):
        b = c.Board()
        s = (8 if d < 32 else 48) + d % 8
        for j, h in enumerate(H):
            b.remove_piece_at(h ^ 1)
            a = r // 5**j % 5
            if a >= 2 and (h ^ 8) != s: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
            if a in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
        for i, h in enumerate((53, 13)):
            if r // 625 >> i & 1: b.set_piece_at(h ^ 24, b.remove_piece_at(h))
        b.set_piece_at(y, b.remove_piece_at(x))
        b.set_piece_at(d, b.remove_piece_at(s))
        for j, h in enumerate(H):
            if r // 5**j % 5 == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
        for z in bits(u): b.set_piece_at(z, c.Piece(2, False))
        b.set_piece_at(v, c.Piece(2, True)); b.turn = d >= 32
        b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
        return b

    rows = []
    bad = set()
    for line in lines:
        t, *w = line.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        b = decode(t, x, y, d, r, u, v)
        rows.append((t, x, y, d, b))
        bad.add((t, x, y, d, cb.key_full(b)))

    def good(t, x, y, d, a):
        s = (8 if d < 32 else 48) + d % 8
        if (s % 8 not in (0, 7) and not (s % 8 == 5 and t[int(d < 32)] != '0')) and a.piece_at(s): return False
        if abs(s - d) == 16 and a.piece_at((s + d) // 2): return False
        if x != 53 and int(t[0]) != (1 if x == 48 else 2) and a.piece_type_at(x + 8) != 2: return False
        return a.is_valid() and not a.is_check() and (t, x, y, d, cb.key_full(a)) not in bad

    out = []
    for t, x, y, d, b in rows:
        own = b.turn
        for m in b.generate_legal_captures():
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False: continue
            if b.piece_type_at(m.from_square) == c.PAWN and b.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8: continue
            nb, lp, locked = blocked_sig(p)
            if nb > 6 or lp <= 13: continue  # 13p is 100% closed by SA-4!
            closed = False
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                    a = cb.stage(b, m.from_square, z)
                    if good(t, x, y, d, a) and cb.run_seq(a, [c.Move(z, m.to_square)], p):
                        closed = True; break
            if not closed:
                for e in b.pieces(c.KNIGHT, own):
                    if e == m.from_square or closed: continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[e] & ~b.occupied):
                        if closed: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied):
                            if z == e or closed: continue
                            a = cb.stage(b, e, z)
                            if not good(t, x, y, d, a) or not a.is_legal(m): continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if a1.castling_rights != a.castling_rights: continue
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait): continue
                                if cb.run_seq(a, [m, wait, c.Move(z, w), cb.rev(wait), c.Move(w, e)], p):
                                    closed = True; break
            if not closed and cb.safe_stationary_removal([b], m.to_square, t):
                closed = True
            if not closed:
                r29, r28, r27, stag = reaches_targets(locked)
                _, det = cb.cap_kind(b, m)
                out.append(('dir', t, x, y, d, det, m.uci(), r29, r28, r27, stag, p.board_fen(), int(p.turn), p.castling_rights))

        for m in b.legal_moves:
            if b.is_capture(m): continue
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            if not (p.is_check() and not p.is_checkmate()): continue
            if any(not p.is_capture(n) and (lambda qq: (qq.push(n), qq.castling_rights == p.castling_rights)[1])(p.copy(stack=False)) for n in p.legal_moves):
                continue
            for n in p.generate_legal_captures():
                q = p.copy(stack=False); q.push(n)
                if q.castling_rights != p.castling_rights: continue
                if p.turn == True and x == 53 and n == c.Move(8 + y % 8, 21): continue
                nb, lp, locked = blocked_sig(q)
                if nb > 6 or lp <= 13: continue
                closed = False
                if b.piece_type_at(m.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                        a = cb.stage(b, m.from_square, z)
                        if good(t, x, y, d, a) and cb.run_seq(a, [c.Move(z, m.to_square), n], q):
                            closed = True; break
                if not closed:
                    for e in b.pieces(c.KNIGHT, own):
                        if e == m.from_square or closed: continue
                        for w in bits(c.BB_KNIGHT_ATTACKS[e] & ~b.occupied):
                            if closed: break
                            for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied):
                                if z == e or closed: continue
                                a = cb.stage(b, e, z)
                                if not good(t, x, y, d, a) or not a.is_legal(m): continue
                                a1 = a.copy(stack=False); a1.push(m)
                                if not a1.is_legal(n): continue
                                a1.push(n)
                                mv1 = c.Move(z, w)
                                if not a1.is_legal(mv1): continue
                                a2 = a1.copy(stack=False); a2.push(mv1)
                                for wait in a2.legal_moves:
                                    if a2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a2.is_capture(wait): continue
                                    if cb.run_seq(a, [m, n, mv1, wait, c.Move(w, e), cb.rev(wait)], q):
                                        closed = True; break
                if not closed:
                    r29, r28, r27, stag = reaches_targets(locked)
                    _, det = cb.cap_kind(p, n)
                    out.append(('fc', t, x, y, d, det, f"{m.uci()}+{n.uci()}", r29, r28, r27, stag, q.board_fen(), int(q.turn), q.castling_rights))
    return out


def inspect_branch_III_postD():
    print("\n" + "=" * 78)
    print("2. BRANCH III-postD SURVIVING nb == 6 (14p 3+3) BRANCHES (POST SA-4 + SA-7)")
    print("=" * 78)
    late_files = sorted(str(f) for f in LATE_DIR.glob('*.vleft'))
    items = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for part in ex.map(_inspect_late_file, late_files):
            items.extend(part)
    uniq_all = {(it[11], it[12], it[13]) for it in items}
    reach_any = [it for it in items if it[7] or it[8] or it[9]]
    uniq_reach = {(it[11], it[12], it[13]) for it in reach_any}
    reach_29 = [it for it in items if it[7]]
    uniq_29 = {(it[11], it[12], it[13]) for it in reach_29}
    print(f"Total Branch III-postD open (3+3) branches: {len(items)} raw -> {len(uniq_all)} DISTINCT targets!")
    print(f"  Reaching ANY of (29p/8p, 28p/4p, 27p/0-1p): {len(reach_any)} raw -> {len(uniq_reach)} DISTINCT targets!")
    print(f"  Reaching 29p/8p: {len(reach_29)} raw -> {len(uniq_29)} DISTINCT targets!")
    by_cat = Counter((it[0], it[5], it[7], it[8], it[9]) for it in items)
    for k, v in sorted(by_cat.items()):
        print(f"    src={k[0]} det={k[1]} r29={k[2]} r28={k[3]} r27={k[4]}: {v}")
    by_pair = Counter((f"{c.square_name(it[2])}x{c.square_name(it[3])}", it[0], it[10], it[7], it[8], it[9]) for it in reach_any)
    print("  Breakdown of reaching-any by (cap1, src, shape):")
    for k, v in sorted(by_pair.items()):
        print(f"    {k[0]} {k[1]} {k[2]} [29={k[3]},28={k[4]},27={k[5]}]: {v}")


def inspect_branch_III_preD():
    print("\n" + "=" * 78)
    print("3. BRANCH III-preD SURVIVING (3+3) TEMPLATES REACHING 29p/8p, 28p/4p, 27p/0-1p")
    print("=" * 78)
    diags = [(c.A7, c.B6), (c.F7, c.E6), (c.F7, c.G6), (c.H7, c.G6)]
    HOME_PAIRS = {(0, 1), (5, 4), (5, 6), (7, 6)}
    templates = []
    for x, y in diags:
        xf, yf = x % 8, y % 8
        for col in (c.WHITE, c.BLACK):
            for zf in range(8):
                if zf in (xf, yf): continue
                for wf in (zf - 1, zf + 1):
                    if not (0 <= wf < 8) or wf in (xf, yf): continue
                    # Check if Z can be stepped before D (only a, f, h)
                    step_opts = [False, True] if zf in (0, 5, 7) else [False]
                    for stepped in step_opts:
                        b = c.Board()
                        for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
                        b.set_piece_at(y, b.remove_piece_at(x))
                        sr = (2 if stepped else 1) if col == c.WHITE else (5 if stepped else 6)
                        home_sq = (8 if col == c.WHITE else 48) + zf
                        src_sq = sr * 8 + zf
                        dst_sq = (sr + (1 if col == c.WHITE else -1)) * 8 + wf
                        b.remove_piece_at(home_sq)
                        b.set_piece_at(dst_sq, c.Piece(c.PAWN, col))
                        nb, lp, locked = blocked_sig(b)
                        assert nb == 6 and lp == 14
                        r29, r28, r27, stag = reaches_targets(locked)
                        if r29 or r28 or r27:
                            is_home2 = (zf, wf) in HOME_PAIRS and not stepped
                            kind = "DOUBLE_HOME_SAME" if (is_home2 and col == c.BLACK) else \
                                   "DOUBLE_HOME_OPP" if (is_home2 and col == c.WHITE) else \
                                   ("STEPPED_CAP2" if stepped else "NONHOME_PAWN31")
                            templates.append((kind, c.square_name(x)+'x'+c.square_name(y),
                                              ('L' if col else 'U') + ' ' + c.square_name(src_sq)+'x'+c.square_name(dst_sq),
                                              r29, r28, r27, stag))
    by_kind = Counter(t[0] for t in templates)
    print(f"Total III-preD (3+3) templates reaching any of 29p/28p/27p: {len(templates)} -> {dict(by_kind)}")
    for t in sorted(templates):
        print(f"  {t[0]:18s} | Cap1={t[1]} | Cap2={t[2]:9s} | 29={str(t[3]):5s} 28={str(t[4]):5s} 27={str(t[5]):5s} | {t[6]}")


if __name__ == '__main__':
    t0 = time.time()
    inspect_branch_II()
    inspect_branch_III_postD()
    inspect_branch_III_preD()
    print(f"\nInspection finished in {time.time()-t0:.2f}s.")
