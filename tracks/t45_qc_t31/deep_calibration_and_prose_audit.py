"""SA-45 Deep Adversarial Calibration, Residual, TDD, and Prose-to-Proof Audit for t31.
Run WITHOUT -O: /Users/computer/checkmate-work/.venv/bin/python deep_calibration_and_prose_audit.py
"""
import json
import os
import subprocess
import sys
import time
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import chess as c

assert __debug__, "Must run WITHOUT -O!"
assert c.__version__ == '2.0.0', c.__version__

T31 = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T45 = Path('/Users/computer/checkmate-work/tracks/t45_qc_t31')
CERTS = T31 / 'certs'

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
TS = FD / 'Checkmate-Three-Steps'

bits = c.scan_forward
PIECE_NAME = {1: 'P', 2: 'N', 3: 'B', 4: 'R', 5: 'Q', 6: 'K'}
H = [56, 63, 0, 7]

def reservation_bb(tag):
    return sum(1 << h for j, h in enumerate(H) if int(tag[j // 2]) == 1 + j % 2)

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def fen4(b):
    parts = b.fen().split()[:4]
    if not b.has_legal_en_passant():
        parts[3] = '-'
    return ' '.join(parts)

def key_full(b):
    return (b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns, b.rooks, b.kings,
            b.bishops, b.queens, b.turn, b.castling_rights,
            b.ep_square if b.has_legal_en_passant() else None)

def stage(b, x, z):
    a = b.copy(stack=False)
    a.set_piece_at(z, a.remove_piece_at(x))
    return a

def rev(m):
    return c.Move(m.to_square, m.from_square)

def run_seq(a, seq, target):
    q = a.copy(stack=False)
    for m in seq:
        if not q.is_legal(m):
            return False
        q.push(m)
    return key_full(q) == key_full(target)

def safe_stationary_removal(b_list, dst, tag):
    b_last = b_list[-1]
    p = b_last.piece_at(dst)
    if p is None:
        return False
    if p.piece_type == c.BISHOP:
        if dst not in (c.C1, c.F1, c.C8, c.F8): return False
        if dst == c.F1 and tag[1] == '2': return False
        if dst == c.F8 and tag[0] == '2': return False
        if (dst < 8) != (p.color == c.WHITE): return False
    elif p.piece_type == c.PAWN:
        if p.color == c.WHITE and dst // 8 != 1: return False
        if p.color == c.BLACK and dst // 8 != 6: return False
        if not all(bb.piece_at(dst) == p for bb in b_list): return False
    else:
        return False
    for bb in b_list:
        tb = bb.copy(stack=False)
        tb.remove_piece_at(dst)
        for ksq in list(bits(tb.knights)):
            tb.remove_piece_at(ksq)
        for col in (c.WHITE, c.BLACK):
            if tb.is_attacked_by(not col, tb.king(col)):
                return False
    return True

def indep_branch_II():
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
        if b.piece_at(h) != c.Piece(2, False):
            return None
        for z in bits(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
            a = b.copy(stack=False)
            a.set_piece_at(z, a.remove_piece_at(s))
            a.set_piece_at(s, a.remove_piece_at(h))
            if not pr.ok(t, x, y, a):
                continue
            seq = [m, c.Move(s, h), c.Move(z, s), n]
            try:
                q = pr.replay(a, [e.uci() for e in seq], True)
            except AssertionError:
                continue
            if pr.key(q) == pr.key(g):
                return a, seq
        return None

    out = []
    for i, (tag, x, y, b0) in enumerate(rows):
        for mm in b0.legal_moves:
            if b0.is_capture(mm):
                a = b0.copy(stack=False); a.push(mm)
                if a.castling_rights != b0.castling_rights: continue
                if b0.piece_type_at(mm.to_square) == c.PAWN and mm.to_square % 8 == y % 8 and b0.turn == False:
                    continue
                if b0.piece_type_at(mm.from_square) == c.PAWN and b0.turn == True and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8:
                    continue
                closed = None
                if b0.piece_type_at(mm.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[mm.to_square] & ~b0.occupied):
                        cand = stage(b0, mm.from_square, z)
                        if pr.ok(tag, x, y, cand) and run_seq(cand, [c.Move(z, mm.to_square)], a):
                            closed = 'ply1_1ply'; break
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
                if not closed and safe_stationary_removal([b0], mm.to_square, tag):
                    closed = 'ply1_stat_remove'
                if not closed:
                    out.append(('II', 'ply1', tag, fen4(a), (mm.uci(),)))
                continue

            q = pr.step(b0, mm)
            if not q or (i, mm.uci()) in covered: continue
            for n in q.generate_legal_captures():
                a = q.copy(stack=False); a.push(n)
                if a.castling_rights != q.castling_rights: continue
                if not pr.locks(tag, x, y, b0) and other_newseeds(i, mm, n, a):
                    continue
                if q.piece_type_at(n.to_square) == c.PAWN and n.to_square % 8 == y % 8 and q.turn == False:
                    continue
                if q.piece_type_at(n.from_square) == c.PAWN and q.turn == True and n.from_square % 8 == y % 8 and n.to_square % 8 == x % 8:
                    continue
                closed = None
                if q.piece_type_at(n.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[n.to_square] & ~b0.occupied):
                        cand = stage(b0, n.from_square, z)
                        if pr.ok(tag, x, y, cand) and run_seq(cand, [mm, c.Move(z, n.to_square)], a):
                            closed = 'ply2_2ply'; break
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
                if not closed and safe_stationary_removal([b0, q], n.to_square, tag):
                    closed = 'ply2_stat_remove'
                if not closed:
                    out.append(('II', 'ply2', tag, fen4(a), (mm.uci(), n.uci())))
    os.chdir(old_cwd)
    return out

def indep_late_file(fp_str):
    f = Path(fp_str)
    pos_f = f.with_suffix('.pos')
    pos_lines = set(pos_f.read_text().splitlines()) if pos_f.exists() else set()
    lines = f.read_text().splitlines()
    if not lines:
        return [], 0, 0, 0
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
        rows.append((t, x, y, d, line in pos_lines, b))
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

    out = []
    c47_count = 0
    sa7_closed = 0
    not_in_pos_open = 0
    for t, x, y, d, in_pos, b in rows:
        own = b.turn
        for m in b.generate_legal_captures():
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False:
                c47_count += 1; continue
            if b.piece_type_at(m.from_square) == c.PAWN and b.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
                c47_count += 1; continue
            closed = None
            if is_8_intact(p): closed = 'boom'
            if not closed and b.piece_type_at(m.from_square) == c.KNIGHT:
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                    a = stage(b, m.from_square, z)
                    if good(t, x, y, d, a) and run_seq(a, [c.Move(z, m.to_square)], p):
                        closed = '1ply'; break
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
                                    closed = '5ply'; break
            if not closed and safe_stationary_removal([b], m.to_square, t):
                closed = 'stat'
            if closed:
                sa7_closed += 1
            else:
                if not in_pos: not_in_pos_open += 1
                out.append(('III', 'dir', t, fen4(p), (m.uci(),)))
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
                if p.turn == True and x == 53 and n == c.Move(8 + y % 8, 21):
                    c47_count += 1; continue
                closed = None
                if b.piece_type_at(m.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
                        a = stage(b, m.from_square, z)
                        if good(t, x, y, d, a) and run_seq(a, [c.Move(z, m.to_square), n], q):
                            closed = 'fc2'; break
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
                                        closed = 'fc6'; break
                if closed:
                    sa7_closed += 1
                else:
                    if not in_pos: not_in_pos_open += 1
                    out.append(('III', 'fc', t, fen4(q), (m.uci(), n.uci())))
    return out, c47_count, sa7_closed, not_in_pos_open

def recount_tdd(path):
    with path.open() as f:
        n_vars, nodes, n_roots = map(int, next(f).split())
        assert n_vars == 48 and n_roots == 1
        values = [0, 1]
        depth = [48, 48]
        children = [None, None]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
            children.append((h, a, b, cc))
        *_, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
    val = values[root]
    hist = [(val >> (80 * p)) & ((1 << 80) - 1) for p in range(17)]
    assert (val >> (80 * 17)) == 0
    return nodes, sum(hist), hist, children, root

def tdd_contains(children, root, word48_str):
    cur = root
    for idx, ch in enumerate(word48_str):
        if cur == 0:
            return False
        h, a, b, cc = children[cur]
        assert h == idx
        cur = (a, b, cc)[int(ch)]
    return cur == 1

def main():
    t0 = time.time()
    print("=" * 76)
    print("SA-45 DEEP ADVERSARIAL CALIBRATION, RESIDUAL, TDD & PROSE AUDIT")
    print("=" * 76)

    # 1. Pristine check.py + all 6 C++20 -DNDEBUG reject & -UNDEBUG compile
    r_chk = subprocess.run([sys.executable, '/Users/computer/checkmate-research/check.py'],
                           capture_output=True, text=True)
    assert r_chk.returncode == 0, r_chk.stderr
    print("[1/6] Pristine /Users/computer/checkmate-research/check.py: PASS")

    cpp_files = [
        'solve_remove_astar.cpp', 'solve_2cap_astar.cpp', 'solve_oxp35_d12.cpp',
        'solve_king_29.cpp', 'solve_sub9_dual.cpp', 'solve_b2_d1.cpp',
    ]
    for fn in cpp_files:
        p = T31 / fn
        r_nd = subprocess.run(
            ['g++', '-std=c++20', '-DNDEBUG', '-fsyntax-only',
             '-I/Users/computer/checkmate-work/include', str(p)],
            capture_output=True, text=True
        )
        assert r_nd.returncode != 0 and '#error' in r_nd.stderr or 'error:' in r_nd.stderr.lower(), f"{fn} accepted -DNDEBUG!"
        r_un = subprocess.run(
            ['g++', '-std=c++20', '-O3', '-UNDEBUG', '-fsyntax-only',
             '-I/Users/computer/checkmate-work/include',
             '-Xpreprocessor', '-fopenmp', '-I/opt/homebrew/opt/libomp/include', str(p)],
            capture_output=True, text=True
        )
        assert r_un.returncode == 0, f"{fn} failed -UNDEBUG syntax check:\n{r_un.stderr}"
    print("[2/6] All 6/6 C++20 solvers reject -DNDEBUG AND pass -UNDEBUG compile check: PASS")

    # 2. Independent calibration against upstream raw files + SA-7!
    b2_indep = indep_branch_II()
    late_files = sorted(str(f) for f in (FD / 'wave4/late').glob('*.vleft'))
    b3_indep = []
    tot_c47 = 0; tot_sa7 = 0; tot_not_in_pos = 0
    with ProcessPoolExecutor(max_workers=4) as ex:
        for out, c47, sa7, nip in ex.map(indep_late_file, late_files):
            b3_indep.extend(out)
            tot_c47 += c47; tot_sa7 += sa7; tot_not_in_pos += nip

    assert len(b2_indep) == 2714, len(b2_indep)
    assert len(b3_indep) == 10753, len(b3_indep)
    print(f"      Indep wave4/late accounting: C47={tot_c47}, SA7_closed={tot_sa7}, SA7_open={len(b3_indep)}, TOTAL={tot_c47+tot_sa7+len(b3_indep)}, not_in_pos_open={tot_not_in_pos}")
    assert tot_c47 == 5923, f"C47 count mismatch: {tot_c47}"
    assert tot_sa7 == 92909, f"SA7 closed count mismatch: {tot_sa7}"
    assert tot_c47 + tot_sa7 + len(b3_indep) == 109585
    assert tot_not_in_pos == 0, f"Found {tot_not_in_pos} open records with in_pos==False!"

    recs = [json.loads(l) for l in (T31 / 'open_13467.jsonl').read_text().splitlines()]
    assert len(recs) == 13467
    t31_multiset = Counter((r['branch'], r['sub'], r['tag'], r['fen'], tuple(r['moves'])) for r in recs)
    indep_multiset = Counter(b2_indep + b3_indep)
    assert t31_multiset == indep_multiset, (
        f"Mismatch vs indep! extra_in_t31={sum((t31_multiset - indep_multiset).values())}, "
        f"missing_in_t31={sum((indep_multiset - t31_multiset).values())}"
    )

    # Verify EVERY record's castling rights == reservation(tag), 30p, no check, no EP, in_pos==True
    w_b2_open = set(); w_b3_open = set()
    for r in recs:
        b = c.Board(r['fen'] + ' 0 1')
        assert b.occupied.bit_count() == 30
        assert b.castling_rights == reservation_bb(r['tag']), (r['tag'], bin(b.castling_rights), bin(reservation_bb(r['tag'])))
        assert not b.is_check(), r['fen']
        assert not b.has_legal_en_passant(), r['fen']
        if r['branch'] == 'III':
            assert r['in_pos'] is True
            w_b3_open.add(word48(b)); w_b3_open.add(word48(b.mirror()))
        else:
            w_b2_open.add(word48(b)); w_b2_open.add(word48(b.mirror()))

    sa7_w_b2 = set((T07 / 'words_b2_sa7.txt').read_text().splitlines())
    sa7_w_b3 = set((T07 / 'words_b3_sa7.txt').read_text().splitlines())
    assert w_b2_open == sa7_w_b2, (len(w_b2_open), len(sa7_w_b2))
    assert w_b3_open == sa7_w_b3, (len(w_b3_open), len(sa7_w_b3))
    print(f"[3/6] Exact 13,467 (2,714 B2 + 10,753 B3) calibration vs upstream + SA-7 word sets: PASS")

    # 3. Audit EVERY cell in Table 2 + Section 1 sub-family claims + Section 3 sub-solver claims!
    d0_rem_fens = {l.split(' | ')[1] for l in (CERTS / 'depth0_remove.cert').read_text().splitlines()}
    d0_2cap_fens = {l.split(' | ')[1] for l in (CERTS / 'depth0_2cap.cert').read_text().splitlines()}
    oxp35_fens = set((CERTS / 'oxp35_parents.txt').read_text().splitlines())
    pxn165_fens = set((CERTS / 'b2_pxn165_parents.txt').read_text().splitlines())

    by_cell = Counter()
    uniq_by_cell = defaultdict(set)
    det_by_br_ck = Counter()
    for r in recs:
        f = r['fen']
        br, ck, det = r['branch'], r['ck'], r['det']
        det_by_br_ck[(br, ck, det)] += 1
        uniq_by_cell[(br, ck)].add(f)
        if f in d0_rem_fens: m = 'D0_rem'
        elif f in d0_2cap_fens: m = 'D0_2cap'
        elif f in oxp35_fens: m = 'D12_oxp35'
        elif f in pxn165_fens: m = 'D1_pxn165'
        else: m = 'OPEN'
        by_cell[(br, ck, m)] += 1
        uniq_by_cell[(br, ck, m)].add(f)

    # Check Section 1 exact sub-family counts!
    assert det_by_br_ck[('II', 'OxO', 'NxN')] == 280
    assert det_by_br_ck[('II', 'OxO', 'RxN')] == 1359
    assert det_by_br_ck[('III', 'OxO', 'NxN')] == 5692
    assert det_by_br_ck[('III', 'OxO', 'NxR')] == 2150
    assert det_by_br_ck[('III', 'OxO', 'RxN')] == 327
    assert det_by_br_ck[('III', 'OxO', 'BxN')] == 180
    assert det_by_br_ck[('III', 'OxO', 'NxQ')] == 120
    assert len(uniq_by_cell[('II', 'OxO')]) == 1531
    assert len(uniq_by_cell[('II', 'OxP')]) == 57
    assert len(uniq_by_cell[('II', 'PxO')]) == 1012
    assert len(uniq_by_cell[('III', 'OxO')]) == 8131
    assert len(uniq_by_cell[('III', 'OxP')]) == 100
    assert len(uniq_by_cell[('III', 'PxO')]) == 1584
    assert len(set(r['fen'] for r in recs)) == 12415
    assert len(uniq_by_cell[('II', 'OxP', 'D0_rem')]) == 22
    assert len(uniq_by_cell[('II', 'OxP', 'D12_oxp35')]) == 35
    assert len(uniq_by_cell[('III', 'OxO', 'D0_rem')]) == 8071
    assert len(uniq_by_cell[('III', 'OxO', 'D0_2cap')]) == 60
    assert len(uniq_by_cell[('III', 'OxP', 'D0_rem')]) == 100

    # Check OxP-35 composition: 27 BxP c8xh3 + 8 RxP a8xa3
    oxp35_det = Counter()
    for f in oxp35_fens:
        r0 = next(r for r in recs if r['fen'] == f)
        oxp35_det[(r0['det'], c.square_name(r0['cap_from']) + 'x' + c.square_name(r0['cap_to']))] += 1
    assert oxp35_det == Counter({('BxP', 'c8xh3'): 27, ('RxP', 'a8xa3'): 8}), oxp35_det

    # Check sub-solver claims: king_certs.txt (29, max_hm=25), sub9_d0_certs.txt (9, max_hm=28, max_len=39)
    def check_2cap_subfile(path, exp_n):
        lines = path.read_text().splitlines()
        assert len(lines) == exp_n, (path.name, len(lines), exp_n)
        mhm = 0; mlen = 0
        for l in lines:
            parts = l.split(' | ')
            for starter, seq in [(True, parts[2].split()), (False, parts[3].split())]:
                b = c.Board(); b.turn = starter
                mlen = max(mlen, len(seq))
                for u in seq:
                    b.push(c.Move.from_uci(u))
                    mhm = max(mhm, b.halfmove_clock)
        return mhm, mlen

    king_hm, king_len = check_2cap_subfile(T31 / 'king_certs.txt', 29)
    sub9_hm, sub9_len = check_2cap_subfile(T31 / 'sub9_d0_certs.txt', 9)
    print(f"      Sub-solver prose checks: king_29 (max_hm={king_hm}, max_len={king_len}), sub9_dual (max_hm={sub9_hm}, max_len={sub9_len})")
    assert king_hm == 25, f"king_29 max_hm mismatch: got {king_hm}, report says 25"
    assert sub9_hm == 28 and sub9_len == 39, f"sub9_dual mismatch: got hm={sub9_hm}, len={sub9_len}, report says 28/39"

    # Check h6xg5 count (168 total, 112 slider-free solved via h7g6+g6g5 alt route!)
    h6xg5_recs = [r for r in recs if r['det'] == 'PxN' and r['x'] == c.H6 and r['y'] == c.G5]
    h6xg5_b2 = [r for r in h6xg5_recs if r['branch'] == 'II']
    h6xg5_closed = [r for r in h6xg5_recs if r['fen'] in d0_2cap_fens]
    h6xg5_slider_free = 0
    for r in h6xg5_b2:
        b = c.Board(r['fen'] + ' 0 1')
        has_sl = False
        for col in (c.WHITE, c.BLACK):
            bt = b.copy(stack=False); bt.turn = col
            if any(bt.piece_type_at(m.from_square) in (c.BISHOP, c.QUEEN) for m in bt.legal_moves):
                has_sl = True
        if not has_sl:
            h6xg5_slider_free += 1
    d0_2cap_map = {l.split(' | ')[1]: l for l in (CERTS / 'depth0_2cap.cert').read_text().splitlines()}
    h6xg5_alt = sum(1 for r in h6xg5_recs if 'h7g6' in d0_2cap_map[r['fen']] and 'g6g5' in d0_2cap_map[r['fen']])
    print(f"      h6xg5 PxN check: total={len(h6xg5_recs)}, B2={len(h6xg5_b2)}, closed_D0={len(h6xg5_closed)}, slider_free_B2={h6xg5_slider_free}, used_alt_h7g6_g6g5={h6xg5_alt}")
    assert len(h6xg5_recs) == 168 and len(h6xg5_closed) == 168 and h6xg5_slider_free == 112 and h6xg5_alt == 112

    # Check king_29 structural claim: tl=0, f2-f3 pushed, both White knights gone, III-dir PxN
    rec_by_fen = defaultdict(list)
    for r in recs:
        rec_by_fen[r['fen']].append(r)
    for l in (T31 / 'king_certs.txt').read_text().splitlines():
        f = l.split(' | ')[1]
        rlist = rec_by_fen[f]
        assert all(r['branch'] == 'III' and r['sub'] == 'dir' and r['det'] == 'PxN' and r['tag'][1] == '0' for r in rlist)
        b = c.Board(f + ' 0 1')
        assert len(b.pieces(c.KNIGHT, c.WHITE)) == 0
        assert b.piece_at(c.F2) is None and b.piece_at(c.F3) == c.Piece(c.PAWN, c.WHITE)

    # Check sub9_d0_certs.txt structural claim: c7xb6/g7xh6 + c2xb3/g2xh3 Branch II targets
    for l in (T31 / 'sub9_d0_certs.txt').read_text().splitlines():
        f = l.split(' | ')[1]
        rlist = rec_by_fen[f]
        assert all(r['branch'] == 'II' and r['det'] == 'PxN' for r in rlist)
        r0 = rlist[0]
        c1 = f"{c.square_name(r0['x'])}x{c.square_name(r0['y'])}"
        c2 = f"{c.square_name(r0['cap_from'])}x{c.square_name(r0['cap_to'])}"
        assert c1 in ('c7xb6', 'g7xh6') and c2 in ('c2xb3', 'g2xh3'), (c1, c2)

    # Check v_rem set in depth0_remove.cert and oxp35_tree.cert
    vrem_d0 = {c.square_name(int(l.split(' | ')[2].split()[0])) for l in (CERTS / 'depth0_remove.cert').read_text().splitlines()}
    vrem_oxp = {c.square_name(int(l.split(' | ')[2].split()[0])) for l in (CERTS / 'oxp35_tree.cert').read_text().splitlines()}
    print(f"      v_rem squares used: depth0_remove={sorted(vrem_d0)}, oxp35_tree={sorted(vrem_oxp)}")
    assert vrem_d0.issubset({'a1', 'a2', 'b1', 'b8', 'g1', 'g2', 'g8', 'h1', 'h2'}), vrem_d0
    assert vrem_d0 == {'a1', 'a2', 'b1', 'b8', 'g2', 'h1', 'h2'}, vrem_d0
    assert vrem_oxp == {'a2', 'h2'}, vrem_oxp

    print("[4/6] All Section 1, Table 2 & sub-solver metrics match verbatim: PASS")

    # 4. Audit surviving_286_residuals.txt & EVERY claim in Section 4!
    all_closed = d0_rem_fens | d0_2cap_fens | oxp35_fens | pxn165_fens
    surv = [r for r in recs if r['fen'] not in all_closed]
    assert len(surv) == 286
    surv_lines = (T31 / 'surviving_286_residuals.txt').read_text().splitlines()
    assert len(surv_lines) == 286
    surv_file_fens = [l.split(' | ')[-1] for l in surv_lines]
    assert sorted(r['fen'] for r in surv) == sorted(surv_file_fens)

    by_minp = Counter(r['min_p'] for r in surv)
    by_tag = Counter(r['tag'] for r in surv)
    by_caps = Counter((f"{c.square_name(r['x'])}x{c.square_name(r['y'])}",
                       f"{c.square_name(r['cap_from'])}x{c.square_name(r['cap_to'])}") for r in surv)

    assert by_minp == Counter({13: 38, 14: 247, 16: 1}), by_minp
    assert by_tag == Counter({'01': 106, '02': 36, '11': 50, '12': 16, '21': 56, '22': 22}), by_tag
    exp_caps = Counter({
        ('c7xb6', 'f2xg3'): 72, ('g7xh6', 'f2xg3'): 38, ('c7xb6', 'a2xb3'): 36,
        ('c7xb6', 'h2xg3'): 36, ('g7xh6', 'a2xb3'): 19, ('d7xc6', 'f2xg3'): 18,
        ('d7xe6', 'f2xg3'): 18, ('d7xc6', 'a2xb3'): 9,  ('d7xc6', 'h2xg3'): 9,
        ('d7xe6', 'a2xb3'): 9,  ('d7xe6', 'h2xg3'): 9,  ('b7xa6', 'f2xg3'): 8,
        ('b7xa6', 'h2xg3'): 4,  ('a7xb6', 'a2xb3'): 1,
    })
    assert by_caps == exp_caps, (by_caps - exp_caps, exp_caps - by_caps)

    # Verify structural claims on all 286 residuals:
    # Branch II ply1 PxN, tl in {1, 2}, cap2 in {a2xb3, f2xg3, h2xg3}, zero White sliders unlocked, corner-trapped knights!
    for r in surv:
        assert r['branch'] == 'II' and r['sub'] == 'ply1' and r['det'] == 'PxN'
        assert r['tag'][1] in ('1', '2'), r['tag']
        cap2_s = f"{c.square_name(r['cap_from'])}x{c.square_name(r['cap_to'])}"
        assert cap2_s in ('a2xb3', 'f2xg3', 'h2xg3'), cap2_s
        b = c.Board(r['fen'] + ' 0 1')
        # Check White has b2, c2, d2, e2, g2 pawns still home (Wait: f2 or a2 or h2 moved -> check White B/Q mobility!)
        b_w = b.copy(stack=False); b_w.turn = c.WHITE
        slider_moves = [m for m in b_w.legal_moves if b_w.piece_type_at(m.from_square) in (c.BISHOP, c.QUEEN)]
        assert len(slider_moves) == 0, f"Unlocked White slider in residual {r['fen']}: {[m.uci() for m in slider_moves]}"
        if r['min_p'] == 13:
            assert (f"{c.square_name(r['x'])}x{c.square_name(r['y'])}", cap2_s) == ('g7xh6', 'f2xg3')
        if r['min_p'] == 16:
            assert (f"{c.square_name(r['x'])}x{c.square_name(r['y'])}", cap2_s) == ('a7xb6', 'a2xb3')
    print("[5/6] Exact surviving 286 residuals & ALL Section 4 census claims verified: PASS")

    # 5. Independent word-set, TDD rebuild & exact equality, base-2^80 recount, 13p shapes & Table 1 math!
    w_b2_indep = set()
    for r in surv:
        b = c.Board(r['fen'] + ' 0 1')
        w_b2_indep.add(word48(b)); w_b2_indep.add(word48(b.mirror()))
    assert sorted(w_b2_indep) == (T31 / 'words_b2_sa31.txt').read_text().splitlines()
    assert (T31 / 'words_b3_sa31.txt').read_text() == ''

    sys.path.insert(0, str(T07))
    import collect_all_30p_words as cw
    solved_599 = {l.split(' | ')[0] for l in (T07 / 'i_postd_599_s5.cert').read_text().splitlines()}
    ipostd_l2 = set()
    for l in (T07 / 'i_postd_small.txt').read_text().splitlines():
        fk = l.split(' | ')[0]
        if fk not in solved_599:
            b = c.Board(fk + ' 0 1')
            ipostd_l2.add(word48(b)); ipostd_l2.add(word48(b.mirror()))
    ipred_l2 = cw.gen_ipred_words(include_oxp_adv=False, include_oxo=True)
    iiipred_l2 = cw.gen_iiipred_words(exclude_boomerangs=True)

    # Verify 286 residuals contribute 0 new words even beyond III-preD alone!
    assert w_b2_indep.issubset(iiipred_l2), f"Extra beyond III-preD: {len(w_b2_indep - iiipred_l2)}"
    u_zero = ipred_l2 | ipostd_l2 | iiipred_l2
    assert w_b2_indep.issubset(u_zero)
    assert sorted(u_zero) == (T31 / 'bdd_L3_sa31_all.txt').read_text().splitlines()
    assert sorted(iiipred_l2) == (T31 / 'bdd_L3_branchII_III.txt').read_text().splitlines()
    assert sorted(w_b2_indep) == (T31 / 'bdd_L3_b2_rem286_only.txt').read_text().splitlines()

    # Independently rebuild TDD via exact_pawn_bounds into T45 and verify exact byte/count match!
    for name, wset in [
        ('bdd_L3_sa31_all', u_zero),
        ('bdd_L3_branchII_III', iiipred_l2),
        ('bdd_L3_b2_rem286_only', w_b2_indep),
    ]:
        t45_tdd = T45 / f'indep_{name}.tdd'
        res = subprocess.run(
            [str(T07 / 'exact_pawn_bounds'), str(t45_tdd)],
            input='\n'.join(sorted(wset)) + '\n', text=True, capture_output=True, check=True
        )
        assert t45_tdd.read_bytes() == (T31 / f'{name}.tdd').read_bytes(), f"TDD byte mismatch on {name}!"
        nodes, total, hist, children, root = recount_tdd(T31 / f'{name}.tdd')
        # Verify EVERY seed word is accepted by the TDD!
        for w in wset:
            assert tdd_contains(children, root, w), f"Seed word missing from {name}.tdd!"
        print(f"      Indep TDD {name:24s}: byte-identical, all {len(wset)} seeds accepted, total={total:,d}")

    # Verify Table 1 exact numbers, deltas, percentages!
    nodes, total, hist, _, _ = recount_tdd(T31 / 'bdd_L3_sa31_all.tdd')
    assert all(hist[p] == 0 for p in range(13))
    assert hist[13] == 364_500_000
    assert hist[14] == 8_629_031_250
    assert hist[15] == 69_452_437_500
    assert hist[16] == 168_972_328_125
    assert total == 247_418_296_875

    # Compare against SA-7 L2b TDD directly
    _, sa7_tot, sa7_h, _, _ = recount_tdd(T07 / 'bdd_L2b_sa7_full.tdd')
    assert sa7_tot == 267_227_015_625
    assert sa7_h[13] == 455_625_000 and sa7_h[14] == 9_901_406_250 and sa7_h[15] == 75_669_187_500 and sa7_h[16] == 181_200_796_875
    assert hist[13] - sa7_h[13] == -91_125_000
    assert hist[14] - sa7_h[14] == -1_272_375_000
    assert hist[15] - sa7_h[15] == -6_216_750_000
    assert hist[16] - sa7_h[16] == -12_228_468_750
    assert total - sa7_tot == -19_808_718_750

    # Verify exact 13-pawn shapes (12 surviving vs 16 in SA-7 -> 4 eliminated: a:bc, b:ag, b:cd, c:dh)
    def get_13p_shapes(txt_path):
        shapes = set()
        for w in txt_path.read_text().splitlines():
            words = [w[i:i+6].replace('0', '') for i in range(0, 48, 6)]
            locked = [s[s.find('1'):s.rfind('2')+1] if '1' in s and '2' in s else '' for s in words]
            if sum(map(len, locked)) == 13:
                t = next(i for i, s in enumerate(locked) if len(s) == 3)
                holes = tuple(i for i, s in enumerate(locked) if not s)
                shapes.add((t, holes))
        return shapes

    F = 'abcdefgh'
    s_l2b = get_13p_shapes(T07 / 'bdd_L2b_sa7_full.txt')
    s_l3 = get_13p_shapes(T31 / 'bdd_L3_sa31_all.txt')
    s_b2_286 = get_13p_shapes(T31 / 'bdd_L3_b2_rem286_only.txt')
    fmt = lambda ss: sorted(f"{F[t]}:{F[h[0]]}{F[h[1]]}" for t, h in ss)
    assert fmt(s_l3) == ['b:ah', 'c:ab', 'd:ef', 'e:af', 'e:fg', 'e:fh', 'f:gh', 'g:af', 'g:ah', 'g:ef', 'g:fh', 'h:fg'], fmt(s_l3)
    assert fmt(s_l2b - s_l3) == ['a:bc', 'b:ag', 'b:cd', 'c:dh'], fmt(s_l2b - s_l3)
    assert fmt(s_b2_286) == ['h:fg'], fmt(s_b2_286)
    print(f"      13p shapes: L3={len(s_l3)} shapes {fmt(s_l3)}, eliminated vs SA-7={fmt(s_l2b - s_l3)}, rem286={fmt(s_b2_286)}")

    # Verify EVERY percentage printed in t31_14to16_interruptions.md!
    pct_checks = [
        ("13181/13467", 100 * 13181 / 13467, "97.876"),
        ("2790/3076",   100 * 2790 / 3076,   "90.702"),
        ("726/1012",    100 * 726 / 1012,    "71.739"),
        ("2428/2714",   100 * 2428 / 2714,   "89.462"),
        ("404800/406458", 100 * 404800 / 406458, "99.592"),
        ("13p delta vs SA7", 100 * (364500000 - 455625000) / 455625000, "-20.00"),
        ("14p delta vs SA7", 100 * (8629031250 - 9901406250) / 9901406250, "-12.85"),
        ("15p delta vs SA7", 100 * (69452437500 - 75669187500) / 75669187500, "-8.22"),
        ("16p delta vs SA7", 100 * (168972328125 - 181200796875) / 181200796875, "-6.75"),
        ("tot delta vs SA7", 100 * (247418296875 - 267227015625) / 267227015625, "-7.41"),
        ("13p vs pub", 100 * (364500000 - 3509415000) / 3509415000, "-89.61"),
        ("14p vs pub", 100 * (8629031250 - 44116717500) / 44116717500, "-80.44"),
        ("15p vs pub", 100 * (69452437500 - 240644115000) / 240644115000, "-71.14"),
        ("16p vs pub", 100 * (168972328125 - 395454656250) / 395454656250, "-57.27"),
        ("tot vs pub", 100 * (247418296875 - 683804638125) / 683804638125, "-63.82"),
        ("13p vs Wing-Proof", 100 * (364500000 - 1498590000) / 1498590000, "-75.68"),
    ]
    for label, val, exp in pct_checks:
        prec = len(exp.split('.')[1])
        got = f"{val:.{prec}f}"
        assert got == exp, f"Percentage mismatch for {label}: got {got}, report says {exp}"

    print(f"[6/6] Independent word-set, TDD rebuild, base-2^80 recount, 13p shapes & ALL percentages: PASS in {time.time()-t0:.2f}s")
    print("=" * 76)
    print("DEEP CALIBRATION & PROSE AUDIT: ALL 6 GATES PASSED! EXIT 0.")
    print("=" * 76)

if __name__ == '__main__':
    main()
