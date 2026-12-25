"""Step 1 (SA-31): Faithfully reproduce SA-7's exact 2,714 Branch II and 10,753 Branch III-postD
open branches, and dump full structured metadata + detailed diagnostic breakdown of all 13,467!

NEVER modifies checkmate-research, extracted/, or tracks/t07_30p_14to16/.
"""
import os
import sys
import json
import time
from pathlib import Path
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
TS = FD / 'Checkmate-Three-Steps'
OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')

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
    b_last = b_list[-1]
    p = b_last.piece_at(dst)
    if p is None: return False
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
        for ksq in list(bits(tb.knights)): tb.remove_piece_at(ksq)
        for col in (c.WHITE, c.BLACK):
            if tb.is_attacked_by(not col, tb.king(col)):
                return False
    return True

def key_full(b):
    return (b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns, b.rooks, b.kings,
            b.bishops, b.queens, b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

def fen4(b):
    # Canonical 4-field FEN (no EP unless legal EP exists)
    parts = b.fen().split()[:4]
    if not b.has_legal_en_passant():
        parts[3] = '-'
    return ' '.join(parts)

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

def check_status(a):
    """Classify target board `a` check/mate/forced3 status."""
    if not a.is_check():
        return 'ok'
    if a.is_checkmate():
        return 'mate'
    has_quiet = False
    has_cap = False
    for m in a.legal_moves:
        q = a.copy(stack=False); q.push(m)
        if q.castling_rights != a.castling_rights and not a.is_castling(m):
            continue
        if a.is_capture(m):
            has_cap = True
        else:
            has_quiet = True
    if not has_quiet and has_cap:
        return 'forced3'
    if not has_quiet and not has_cap:
        return 'no_tag_reply'
    return 'check_has_quiet'

def extract_branch_II():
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

    open_records = []
    for i, (tag, x, y, b0) in enumerate(rows):
        for mm in b0.legal_moves:
            if b0.is_capture(mm):
                a = b0.copy(stack=False); a.push(mm)
                if a.castling_rights != b0.castling_rights: continue
                if b0.piece_type_at(mm.to_square) == c.PAWN and mm.to_square % 8 == y % 8 and b0.turn == False:
                    continue
                if b0.piece_type_at(mm.from_square) == c.PAWN and b0.turn == True and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8:
                    continue
                ck, det = cap_kind(b0, mm)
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
                    cur, lck, ip = min_max_pawns(a)
                    open_records.append({
                        'branch': 'II', 'sub': 'ply1', 'row_i': i, 'tag': tag,
                        'x': x, 'y': y, 'moves': [mm.uci()],
                        'ck': ck, 'det': det,
                        'cap_from': mm.from_square, 'cap_to': mm.to_square,
                        'cap_mover': int(b0.turn),
                        'vic_type': b0.piece_type_at(mm.to_square),
                        'vic_color': int(b0.color_at(mm.to_square)),
                        'fen': fen4(a), 'p0_fen': fen4(b0),
                        'chk': check_status(a), 'min_p': lck, 'max_p': cur, 'ip': ip,
                        'has_ep': a.has_legal_en_passant(),
                    })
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
                ck, det = cap_kind(q, n)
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
                    cur, lck, ip = min_max_pawns(a)
                    open_records.append({
                        'branch': 'II', 'sub': 'ply2', 'row_i': i, 'tag': tag,
                        'x': x, 'y': y, 'moves': [mm.uci(), n.uci()],
                        'ck': ck, 'det': det,
                        'cap_from': n.from_square, 'cap_to': n.to_square,
                        'cap_mover': int(q.turn),
                        'vic_type': q.piece_type_at(n.to_square),
                        'vic_color': int(q.color_at(n.to_square)),
                        'fen': fen4(a), 'p0_fen': fen4(b0),
                        'chk': check_status(a), 'min_p': lck, 'max_p': cur, 'ip': ip,
                        'has_ep': a.has_legal_en_passant(),
                    })
    os.chdir(old_cwd)
    return open_records

def process_late_file(filepath_str):
    f = Path(filepath_str)
    pos_f = f.with_suffix('.pos')
    pos_lines = set(pos_f.read_text().splitlines()) if pos_f.exists() else set()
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
        rows.append((t, x, y, d, r, u, v, line in pos_lines, b))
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

    recs = []
    for t, x, y, d, r_code, u_bits, v_sq, in_pos, b in rows:
        own = b.turn
        for m in b.generate_legal_captures():
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False: continue
            if b.piece_type_at(m.from_square) == c.PAWN and b.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8: continue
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
            if not closed:
                cur, lck, ip = min_max_pawns(p)
                recs.append({
                    'branch': 'III', 'sub': 'dir', 'tag': t,
                    'x': x, 'y': y, 'd': d, 'r': r_code, 'u': u_bits, 'v': v_sq,
                    'in_pos': in_pos, 'moves': [m.uci()],
                    'ck': ck, 'det': det,
                    'cap_from': m.from_square, 'cap_to': m.to_square,
                    'cap_mover': int(b.turn),
                    'vic_type': b.piece_type_at(m.to_square),
                    'vic_color': int(b.color_at(m.to_square)),
                    'fen': fen4(p), 'p0_fen': fen4(b),
                    'chk': check_status(p), 'min_p': lck, 'max_p': cur, 'ip': ip,
                    'has_ep': p.has_legal_en_passant(),
                })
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
                if not closed:
                    cur, lck, ip = min_max_pawns(q)
                    recs.append({
                        'branch': 'III', 'sub': 'fc', 'tag': t,
                        'x': x, 'y': y, 'd': d, 'r': r_code, 'u': u_bits, 'v': v_sq,
                        'in_pos': in_pos, 'moves': [m.uci(), n.uci()],
                        'ck': ck, 'det': det,
                        'cap_from': n.from_square, 'cap_to': n.to_square,
                        'cap_mover': int(p.turn),
                        'vic_type': p.piece_type_at(n.to_square),
                        'vic_color': int(p.color_at(n.to_square)),
                        'fen': fen4(q), 'p0_fen': fen4(b),
                        'chk': check_status(q), 'min_p': lck, 'max_p': cur, 'ip': ip,
                        'has_ep': q.has_legal_en_passant(),
                    })
    return recs

def main():
    t0 = time.time()
    b2 = extract_branch_II()
    late_files = sorted(str(f) for f in (FD / 'wave4/late').glob('*.vleft'))
    b3 = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for recs in ex.map(process_late_file, late_files):
            b3.extend(recs)

    print(f"Extraction finished in {time.time()-t0:.2f}s")
    print(f"CALIBRATION CHECK: Branch II = {len(b2)} (expected 2714), Branch III-postD = {len(b3)} (expected 10753), TOTAL = {len(b2)+len(b3)} (expected 13467)")
    assert len(b2) == 2714, len(b2)
    assert len(b3) == 10753, len(b3)

    # Save raw JSONL
    all_recs = b2 + b3
    with (OUT / 'open_13467.jsonl').open('w') as f:
        for rec in all_recs:
            f.write(json.dumps(rec) + '\n')

    # Rich diagnostics!
    for label, recs in [('Branch II', b2), ('Branch III-postD', b3), ('COMBINED', all_recs)]:
        print("\n" + "=" * 72)
        print(f"DIAGNOSTIC SUMMARY: {label} ({len(recs)} raw branches)")
        print("=" * 72)
        by_sub_det = Counter((r['branch'], r['sub'], r['ck'], r['det'], r['cap_mover']) for r in recs)
        print("By (branch, sub, ck, det, cap_mover):")
        for k, v in sorted(by_sub_det.items()):
            print(f"  {k}: {v}")
        by_chk = Counter((r['ck'], r['chk']) for r in recs)
        print("By (ck, check_status):", dict(sorted(by_chk.items())))
        by_ep = Counter(r['has_ep'] for r in recs)
        print("Has legal EP:", dict(by_ep))
        if label != 'Branch II':
            by_pos = Counter((r['branch'], r.get('in_pos', True)) for r in recs)
            print("in_pos:", dict(sorted(by_pos.items())))

        # Distinct target FENs per ck!
        fens_all = set(r['fen'] for r in recs)
        fens_by_ck = defaultdict(set)
        for r in recs:
            fens_by_ck[r['ck']].add(r['fen'])
        print(f"Distinct target FENs: total={len(fens_all)}, by ck={ {k: len(v) for k, v in sorted(fens_by_ck.items())} }")

    # Inspect moved pieces / exact details of each ck!
    print("\n" + "=" * 72)
    print("STRUCTURAL INSPECTION BY FAMILY (DISTINCT TARGET FENS)")
    print("=" * 72)
    by_fen = {}
    for r in all_recs:
        by_fen.setdefault(r['fen'], []).append(r)

    init_b = c.Board()
    # Check what non-pawn, non-knight, non-corner-rook pieces ever moved!
    weird_pieces = Counter()
    oxo_subtypes = Counter()
    oxp_subtypes = Counter()
    pxn_subtypes = Counter()
    for fen, rlist in by_fen.items():
        r0 = rlist[0]
        b = c.Board(fen + ' 0 1')
        # Check kings, queens, bishops
        for sq, sym in [(c.E1,'K'),(c.D1,'Q'),(c.C1,'B'),(c.F1,'B'),(c.E8,'k'),(c.D8,'q'),(c.C8,'b'),(c.F8,'b')]:
            p = b.piece_at(sq)
            if p is None or p.symbol() != sym:
                weird_pieces[(r0['branch'], r0['ck'], r0['det'], c.square_name(sq), sym, p.symbol() if p else '.')] += 1
        # Check knights & piece counts
        wn = len(b.pieces(c.KNIGHT, c.WHITE))
        bn = len(b.pieces(c.KNIGHT, c.BLACK))
        wr = len(b.pieces(c.ROOK, c.WHITE))
        br = len(b.pieces(c.ROOK, c.BLACK))
        wq = len(b.pieces(c.QUEEN, c.WHITE))
        bq = len(b.pieces(c.QUEEN, c.BLACK))
        wb = len(b.pieces(c.BISHOP, c.WHITE))
        bb = len(b.pieces(c.BISHOP, c.BLACK))
        wp = len(b.pieces(c.PAWN, c.WHITE))
        bp = len(b.pieces(c.PAWN, c.BLACK))
        sig = (wn, bn, wr, br, wq, bq, wb, bb, wp, bp)
        if r0['ck'] == 'OxO':
            oxo_subtypes[(r0['branch'], r0['det'], sig, r0['chk'])] += 1
        elif r0['ck'] == 'OxP':
            # Which pawn was captured?
            oxp_subtypes[(r0['branch'], r0['det'], c.square_name(r0['cap_to']), r0['min_p'], r0['chk'])] += 1
        elif r0['ck'] == 'PxO':
            pxn_subtypes[(r0['branch'], r0['sub'], c.square_name(r0['x'])+'x'+c.square_name(r0['y']),
                          c.square_name(r0['cap_from'])+'x'+c.square_name(r0['cap_to']), r0['min_p'], r0['chk'])] += 1

    print("Non-home K/Q/B squares across ALL distinct targets:")
    for k, v in sorted(weird_pieces.items()):
        print(f"  {k}: {v}")
    print("\nOxO distinct targets by (branch, det, (wn,bn,wr,br,wq,bq,wb,bb,wp,bp), chk):")
    for k, v in sorted(oxo_subtypes.items()):
        print(f"  {k}: {v}")
    print("\nOxP distinct targets by (branch, det, cap_to, min_p, chk):")
    for k, v in sorted(oxp_subtypes.items()):
        print(f"  {k}: {v}")
    print(f"\nPxO distinct targets total={sum(pxn_subtypes.values())}, top 30 (branch, sub, cap1, cap2, min_p, chk):")
    for k, v in pxn_subtypes.most_common(30):
        print(f"  {k}: {v}")

if __name__ == '__main__':
    main()
