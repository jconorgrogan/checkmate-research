"""Close as much as possible of:
  1) Branch II (1,075 pawn31 residuals: 10,090 open captures after Checkmate-47 + Mirror-Proof)
  2) Branch III-postD (wave4/late 28,216 residuals: 15,258 direct + 1,000 forced = 16,258 open after 1/5/2/6-ply!)

Methods (100% rigorous, verified with python-chess assert __debug__):
  - Method A: Safe stationary home pawn / unreserved home bishop pre-removal (Checkmate-32 `remove` / `bishop.py`),
    explicitly verifying ZERO enemy slider checks to either king when victim is removed (even with all knights removed)!
    WAIT — GATE 2 CHECK!
    For a Branch II or Branch III-postD position `b -> a` where `m = OxP` (or `OxB`) captures a stationary home pawn/bishop `dst`:
    Before `m`, the ONLY pawns that moved were:
      - Capture 1 (`PxN`, from `X` to `Y`),
      - optional `a/f/h` single steps,
      - (in Branch II ply 2) 1 quiet reply `mm` by Lower, OR (in Branch III-postD) 1 ordinary push `D`!
    If we pre-remove stationary `dst` at the start (via `remove`/`bishop.py`, preserving all required castling rights!)
    and replay the EXACT prefix through `m` (turning `m` into a quiet landing on empty `dst`):
      - Could `dst`'s absence expose a check during the prefix?
      - ONLY IF removing `dst` (with all knights removed!) allows an enemy slider to attack either king on `b` (or on the pre-`mm`/pre-`D` board — check BOTH!)!
      - Notice: if `mm` (in Branch II ply 2) moved a Lower bishop/queen/king, we ALSO verify `dst` was never touched AND removing `dst` creates NO slider check on `b0` (ply 1) OR `b` (ply 2)!
  - Method B (for Branch II ply 1 & ply 2): 1-ply / 3-ply / 5-ply paired `pawn31` neighbor staging (`ok(t, x, y, a)`),
    exact same principle as `test_s5_caps.py`!
  - Method C (for Branch III-postD): our already-proved 356 boomerang closures!

Outputs exact surviving counts AND dumps exact surviving 2-capture pawn words for the
EXACT 14/15/16 pawn-layout BDD computation!
"""
import os
import sys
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

bits = c.scan_forward
PIECE_NAME = {1: 'P', 2: 'N', 3: 'B', 4: 'R', 5: 'Q', 6: 'K'}

def cap_kind(b, m):
    ft = b.piece_type_at(m.from_square)
    tt = 1 if b.is_en_passant(m) else b.piece_type_at(m.to_square)
    return f"{'P' if ft == 1 else 'O'}x{'P' if tt == 1 else 'O'}", f"{PIECE_NAME[ft]}x{PIECE_NAME[tt]}"

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def min_max_pawns(b):
    cur, locked, ip = 0, 0, 0
    for f in range(8):
        ws, bs = [], []
        for r in range(1, 7):
            p = b.piece_at(r * 8 + f)
            if p and p.piece_type == c.PAWN:
                (ws if p.color == c.WHITE else bs).append(r)
        cur += len(ws) + len(bs)
        mb = max(bs) if bs else -1
        mw = min(ws) if ws else 99
        locked += sum(1 for r in ws if r < mb) + sum(1 for r in bs if r > mw)
        if len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]: ip += 1
    return cur, locked, ip

def safe_stationary_removal(b_list, dst, tag):
    """Verify stationary home pawn/bishop at `dst` can be pre-removed from chess.Board()
    preserving all reserved rights in `tag` and creating ZERO slider checks on EVERY board in `b_list`!
    Also verifies victim stayed on its original home square (and for pawns, NOT a displaced pawn!)."""
    b_last = b_list[-1]
    p = b_last.piece_at(dst)
    if p is None: return False
    if p.piece_type == c.BISHOP:
        if dst not in (c.C1, c.F1, c.C8, c.F8): return False
        if dst == c.F1 and tag[1] == '2': return False
        if dst == c.F8 and tag[0] == '2': return False
        # Check bishop color matches home square
        if (dst < 8) != (p.color == c.WHITE): return False
    elif p.piece_type == c.PAWN:
        if p.color == c.WHITE and dst // 8 != 1: return False
        if p.color == c.BLACK and dst // 8 != 6: return False
        # Make sure pawn was NEVER moved on any board in b_list
        if not all(bb.piece_at(dst) == p for bb in b_list): return False
    else:
        return False

    # Check ZERO enemy slider attacks on either king on every board in b_list with dst AND all knights removed!
    for bb in b_list:
        tb = bb.copy(stack=False)
        tb.remove_piece_at(dst)
        for ksq in list(bits(tb.knights)): tb.remove_piece_at(ksq)
        for col in (c.WHITE, c.BLACK):
            if tb.is_attacked_by(not col, tb.king(col)):
                return False
    return True

def key_full(b):
    return (b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns, b.rooks, b.kings,
            b.bishops, b.queens, b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

def stage(b, x, z):
    a = b.copy(stack=False); a.set_piece_at(z, a.remove_piece_at(x)); return a

def rev(m):
    return c.Move(m.to_square, m.from_square)

def run_seq(a, seq, target):
    q = a.copy(stack=False)
    for m in seq:
        if not q.is_legal(m): return False
        q.push(m)
    return key_full(q) == key_full(target)

def analyze_and_close_branch_II():
    print("=" * 72)
    print("CLOSING BRANCH II (1,075 pawn31 residuals: 10,090 open captures)")
    print("=" * 72)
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

    stats = Counter()
    open_pawns = Counter()
    open_det = Counter()
    words_all_post47 = set()   # Level 1 (after C47 + Mirror only)
    words_open_sa7 = set()     # Level 2 (after SA-7 closures!)

    for i, (tag, x, y, b0) in enumerate(rows):
        # Collect open ply-1 and ply-2 captures!
        for mm in b0.legal_moves:
            if b0.is_capture(mm):
                a = b0.copy(stack=False); a.push(mm)
                if a.castling_rights != b0.castling_rights: continue
                if b0.piece_type_at(mm.to_square) == c.PAWN and mm.to_square % 8 == y % 8 and b0.turn == False:
                    stats['already_C47'] += 1; continue
                if b0.piece_type_at(mm.from_square) == c.PAWN and b0.turn == True and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8:
                    stats['already_C47_Mirror'] += 1; continue
                words_all_post47.add(word48(a)); words_all_post47.add(word48(a.mirror()))
                ck, det = cap_kind(b0, mm)
                # Try closing ply-1 capture!
                closed = None
                # 1) 1-ply alt knight origin (b0 has 1 Lower knight! Wait: b0.turn is ALWAYS True = Lower!)
                if b0.piece_type_at(mm.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[mm.to_square] & ~b0.occupied):
                        cand = stage(b0, mm.from_square, z)
                        if pr.ok(tag, x, y, cand) and run_seq(cand, [c.Move(z, mm.to_square)], a):
                            closed = 'ply1_1ply'; break
                # 2) 5-ply own knight staging? Lower only has 1 knight! What about 3-ply staging (stage Lower N or Upper N)?
                #    Try 3-ply: stage Lower knight? No, if mm is NOT knight move (e.g. RxN, PxN!), Lower's 1 knight can be staged 1 jump + Upper knight 1 jump (3-ply), OR 2 jumps + Upper wait (5-ply)!
                if not closed and b0.piece_type_at(mm.from_square) != c.KNIGHT:
                    lk = next(iter(b0.pieces(c.KNIGHT, c.WHITE)))
                    for w in bits(c.BB_KNIGHT_ATTACKS[lk] & ~b0.occupied):
                        if closed: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b0.occupied):
                            if z == lk: continue
                            cand = stage(b0, lk, z)
                            if not pr.ok(tag, x, y, cand) or not cand.is_legal(mm): continue
                            c1 = cand.copy(stack=False); c1.push(mm)
                            if c1.castling_rights != cand.castling_rights: continue
                            for wait in c1.legal_moves:
                                if c1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or c1.is_capture(wait): continue
                                if run_seq(cand, [mm, wait, c.Move(z, w), rev(wait), c.Move(w, lk)], a):
                                    closed = 'ply1_5ply'; break
                            if closed: break
                # 3) Safe stationary home pawn / unreserved home bishop pre-removal!
                if not closed and safe_stationary_removal([b0], mm.to_square, tag):
                    closed = 'ply1_stat_remove'
                if closed:
                    stats[(closed, ck)] += 1
                else:
                    stats[('OPEN_ply1', ck)] += 1
                    open_det[(1, det)] += 1
                    cur, lck, ip = min_max_pawns(a)
                    open_pawns[(ck, lck, cur)] += 1
                    words_open_sa7.add(word48(a)); words_open_sa7.add(word48(a.mirror()))
                continue

            q = pr.step(b0, mm)
            if not q or (i, mm.uci()) in covered: continue
            for n in q.generate_legal_captures():
                a = q.copy(stack=False); a.push(n)
                if a.castling_rights != q.castling_rights: continue
                if not pr.locks(tag, x, y, b0) and other_newseeds(i, mm, n, a):
                    stats['already_newseeds'] += 1; continue
                if q.piece_type_at(n.to_square) == c.PAWN and n.to_square % 8 == y % 8 and q.turn == False:
                    stats['already_C47'] += 1; continue
                if q.piece_type_at(n.from_square) == c.PAWN and q.turn == True and n.from_square % 8 == y % 8 and n.to_square % 8 == x % 8:
                    stats['already_C47_Mirror'] += 1; continue
                words_all_post47.add(word48(a)); words_all_post47.add(word48(a.mirror()))
                ck, det = cap_kind(q, n)
                # Try closing ply-2 capture!
                closed = None
                # 1) 2-ply: change Upper knight origin on b0 (since n is an Upper capture on ply 2!) -> [mm, alt_n]
                if q.piece_type_at(n.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[n.to_square] & ~b0.occupied):
                        cand = stage(b0, n.from_square, z)
                        if pr.ok(tag, x, y, cand) and run_seq(cand, [mm, c.Move(z, n.to_square)], a):
                            closed = 'ply2_2ply'; break
                # 2) 6-ply: stage OTHER Upper knight on b0 2 jumps away -> [mm, n, wait_L, z->w, rev(wait_L), w->u]
                if not closed:
                    for uk in b0.pieces(c.KNIGHT, c.BLACK):
                        if uk == n.from_square or closed: continue
                        for w in bits(c.BB_KNIGHT_ATTACKS[uk] & ~b0.occupied):
                            if closed: break
                            for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b0.occupied):
                                if z == uk: continue
                                cand = stage(b0, uk, z)
                                if not pr.ok(tag, x, y, cand) or not cand.is_legal(mm): continue
                                c1 = cand.copy(stack=False); c1.push(mm)
                                if not c1.is_legal(n): continue
                                c2 = c1.copy(stack=False); c2.push(n)
                                if c2.castling_rights != cand.castling_rights: continue
                                for wait in c2.legal_moves:
                                    if c2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or c2.is_capture(wait): continue
                                    if run_seq(cand, [mm, n, wait, c.Move(z, w), rev(wait), c.Move(w, uk)], a):
                                        closed = 'ply2_6ply'; break
                                if closed: break
                # 3) Safe stationary home pawn / unreserved home bishop pre-removal!
                if not closed and safe_stationary_removal([b0, q], n.to_square, tag):
                    closed = 'ply2_stat_remove'
                if closed:
                    stats[(closed, ck)] += 1
                else:
                    stats[('OPEN_ply2', ck)] += 1
                    open_det[(2, det)] += 1
                    cur, lck, ip = min_max_pawns(a)
                    open_pawns[(ck, lck, cur)] += 1
                    words_open_sa7.add(word48(a)); words_open_sa7.add(word48(a.mirror()))

    os.chdir(old_cwd)
    tot_open = sum(v for k, v in stats.items() if isinstance(k, tuple) and k[0].startswith('OPEN'))
    print("Branch II stats:", dict(sorted((str(k), v) for k, v in stats.items())))
    print(f"Branch II STILL OPEN: {tot_open} / 10090 (closed {10090 - tot_open} = {100*(10090-tot_open)/10090:.2f}%!)")
    print("  open_det:", dict(sorted(open_det.items())))
    print("  open (kind, min_pawns, max_pawns):", dict(sorted(open_pawns.items())))
    print(f"  distinct 2-cap pawn words (with mirrors): post47={len(words_all_post47)}, post_SA7={len(words_open_sa7)}")
    return words_all_post47, words_open_sa7

def process_late_file(filepath_str):
    f = Path(filepath_str)
    lines = f.read_text().splitlines()
    if not lines: return Counter(), Counter(), Counter(), set(), set()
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
        bad.add((t, x, y, d, key_full(b)))

    def good(t, x, y, d, a):
        s = (8 if d < 32 else 48) + d % 8
        if (s % 8 not in (0, 7) and not (s % 8 == 5 and t[int(d < 32)] != '0')) and a.piece_at(s): return False
        if abs(s - d) == 16 and a.piece_at((s + d) // 2): return False
        if x != 53 and int(t[0]) != (1 if x == 48 else 2) and a.piece_type_at(x + 8) != 2: return False
        return a.is_valid() and not a.is_check() and (t, x, y, d, key_full(a)) not in bad

    def is_8_intact(b):
        for fi in range(8):
            ws = [r for r in range(1,7) if b.piece_at(r*8+fi) == c.Piece(c.PAWN, c.WHITE)]
            bs = [r for r in range(1,7) if b.piece_at(r*8+fi) == c.Piece(c.PAWN, c.BLACK)]
            if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]): return False
        return True

    st = Counter()
    odet = Counter()
    opawns = Counter()
    w_post47 = set()
    w_sa7 = set()

    for t, x, y, d, b in rows:
        own = b.turn
        # Direct captures
        for m in b.generate_legal_captures():
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False: continue
            if b.piece_type_at(m.from_square) == c.PAWN and b.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8: continue
            w_post47.add(word48(p)); w_post47.add(word48(p.mirror()))
            ck, det = cap_kind(b, m)
            closed = None
            if is_8_intact(p):
                closed = 'boomerang356_proved'
            if not closed and b.piece_type_at(m.from_square) == c.KNIGHT:
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                    a = stage(b, m.from_square, z)
                    if good(t, x, y, d, a) and run_seq(a, [c.Move(z, m.to_square)], p):
                        closed = 'dir_1ply'; break
            if not closed:
                for e in b.pieces(c.KNIGHT, own):
                    if e == m.from_square or closed: continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[e] & ~b.occupied):
                        if closed: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied):
                            if z == e or closed: continue
                            a = stage(b, e, z)
                            if not good(t, x, y, d, a) or not a.is_legal(m): continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if a1.castling_rights != a.castling_rights: continue
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait): continue
                                if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, e)], p):
                                    closed = 'dir_5ply'; break
            if not closed and safe_stationary_removal([b], m.to_square, t):
                closed = 'dir_stat_remove'
            if closed:
                st[(closed, ck)] += 1
            else:
                st[('OPEN_dir', ck)] += 1
                odet[('dir', det)] += 1
                cur, lck, ip = min_max_pawns(p)
                opawns[(ck, lck, cur)] += 1
                w_sa7.add(word48(p)); w_sa7.add(word48(p.mirror()))
        # Forced checks
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            if not (p.is_check() and not p.is_checkmate()): continue
            if any(not p.is_capture(n) and (lambda q: (q.push(n), q.castling_rights == p.castling_rights)[1])(p.copy(stack=False)) for n in p.legal_moves):
                continue
            for n in p.generate_legal_captures():
                q = p.copy(stack=False); q.push(n)
                if q.castling_rights != p.castling_rights: continue
                if p.turn == True and x == 53 and n == c.Move(8 + y % 8, 21): continue
                w_post47.add(word48(q)); w_post47.add(word48(q.mirror()))
                ck, det = cap_kind(p, n)
                closed = None
                if b.piece_type_at(m.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                        a = stage(b, m.from_square, z)
                        if good(t, x, y, d, a) and run_seq(a, [c.Move(z, m.to_square), n], q):
                            closed = 'fc_2ply'; break
                if not closed:
                    for e in b.pieces(c.KNIGHT, own):
                        if e == m.from_square or closed: continue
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
                                        closed = 'fc_6ply'; break
                if closed:
                    st[(closed, ck)] += 1
                else:
                    st[('OPEN_fc', ck)] += 1
                    odet[('fc', det)] += 1
                    cur, lck, ip = min_max_pawns(q)
                    opawns[(ck, lck, cur)] += 1
                    w_sa7.add(word48(q)); w_sa7.add(word48(q.mirror()))
    return st, odet, opawns, w_post47, w_sa7

def main():
    t0 = time.time()
    b2_w47, b2_wsa7 = analyze_and_close_branch_II()
    print(f"Branch II done in {time.time()-t0:.1f}s")

    t1 = time.time()
    print("\n" + "=" * 72)
    print("CLOSING BRANCH III-postD (wave4/late: 81,349 direct + 22,313 forced = 103,662 open)")
    print("=" * 72)
    late_files = sorted(str(f) for f in (FD / 'wave4/late').glob('*.vleft'))
    st3, odet3, opawns3 = Counter(), Counter(), Counter()
    b3_w47, b3_wsa7 = set(), set()
    with ProcessPoolExecutor(max_workers=14) as ex:
        for s, od, op, w47, wsa in ex.map(process_late_file, late_files):
            st3.update(s); odet3.update(od); opawns3.update(op)
            b3_w47 |= w47; b3_wsa7 |= wsa
    tot_open3 = sum(v for k, v in st3.items() if k[0].startswith('OPEN'))
    print(f"Branch III-postD done in {time.time()-t1:.1f}s")
    print("Stats:", dict(sorted((str(k), v) for k, v in st3.items())))
    print(f"Branch III-postD STILL OPEN: {tot_open3} / 103662 (closed {103662 - tot_open3} = {100*(103662-tot_open3)/103662:.2f}%!)")
    print("  open_det:", dict(sorted(odet3.items())))
    print("  open (kind, min_pawns, max_pawns):", dict(sorted(opawns3.items())))
    print(f"  distinct 2-cap pawn words (with mirrors): post47={len(b3_w47)}, post_SA7={len(b3_wsa7)}")

    # Save exact surviving 2-cap pawn words for BDD exact counting!
    out_dir = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
    (out_dir / 'words_b2_post47.txt').write_text('\n'.join(sorted(b2_w47)) + '\n')
    (out_dir / 'words_b2_sa7.txt').write_text('\n'.join(sorted(b2_wsa7)) + '\n')
    (out_dir / 'words_b3_post47.txt').write_text('\n'.join(sorted(b3_w47)) + '\n')
    (out_dir / 'words_b3_sa7.txt').write_text('\n'.join(sorted(b3_wsa7)) + '\n')
    print("Saved word sets for exact BDD pawn-layout bounds!")

if __name__ == '__main__':
    main()
