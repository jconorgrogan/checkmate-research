"""Inspect and solve ALL 1,845 non-(NxN/RxN) remaining I-postD interruptions:
  - s5: 56 NxR, 124 direct PxN, 1,064 forced PxN (total 1,244)
  - w5ucorner: 13 NxP, 4 forced PxN (total 17)
  - w5c3: 208 NxP, 110 direct PxN, 266 forced PxN (total 584)
Grand total: 1,845 branches!

Also dump the exact 43,690 O×N (NxN/RxN) targets so our C++20 3-knight prover verifies 100% of them!
"""
import sys
import ast
import time
from pathlib import Path
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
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
    a = b.copy(stack=False); a.set_piece_at(z, a.remove_piece_at(x)); return a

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
        if not q.is_legal(m): return False
        q.push(m)
    return key(q) == key(target)

def cap_kind(b, m):
    ft = b.piece_type_at(m.from_square)
    tt = 1 if b.is_en_passant(m) else b.piece_type_at(m.to_square)
    return f"{PIECE_NAME[ft]}x{PIECE_NAME[tt]}"

def check_stationary_removal_safety(b, dst, tag):
    p = b.piece_at(dst)
    if p.piece_type == c.BISHOP:
        if dst == c.F1 and (b.castling_rights & c.BB_H1): return False
        if dst == c.F8 and (b.castling_rights & c.BB_H8): return False
    elif p.piece_type == c.PAWN:
        if dst // 8 not in (1, 6): return False
    else:
        return False
    tb = b.copy(stack=False); tb.remove_piece_at(dst)
    for sq in list(bits(tb.knights)): tb.remove_piece_at(sq)
    for col in (c.WHITE, c.BLACK):
        if tb.is_attacked_by(not col, tb.king(col)): return False
    if tag[0] == 'Q' and tag[2] == '0':
        for ksq in (c.E1, c.D1):
            if tb.is_attacked_by(c.BLACK, ksq): return False
    return True

def extract_s5_file(filepath_str):
    f = Path(filepath_str)
    tag, d_str, _ = f.name.split('.')
    d = int(d_str)
    lines = f.read_text().splitlines()
    if not lines: return [], []
    miss = {tuple(map(int, l.split()[2:])) for l in lines}
    mask = banned(tag, d)
    small = []
    oxn = []
    for l in lines:
        b = parse5(l); r = int(l.split()[2]); own = b.turn
        def valid(a):
            return (not (mask & a.knights) and not a.was_into_check() and not a.is_check()
                    and (r, a.occupied_co[0] & a.knights, a.occupied_co[1] & a.knights) not in miss)
        open_caps = {}
        for m in b.generate_legal_captures():
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights: continue
            det = cap_kind(b, m)
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                if any(valid(a := stage(b, m.from_square, z)) and run_seq(a, [c.Move(z, m.to_square)], p)
                       for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask)):
                    continue
            open_caps[m] = (p, det)
        if open_caps:
            for x in b.pieces(c.KNIGHT, own):
                if not open_caps: break
                for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    if not open_caps: break
                    for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                        if z == x: continue
                        a = stage(b, x, z)
                        if not valid(a): continue
                        for m, (p, det) in list(open_caps.items()):
                            if m.from_square == x or not a.is_legal(m): continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if a1.castling_rights != a.castling_rights: continue
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait): continue
                                if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, x)], p):
                                    del open_caps[m]; break
                        if not open_caps: break
        for m, (p, det) in open_caps.items():
            if det in ('NxB', 'NxP') and check_stationary_removal_safety(b, m.to_square, tag):
                continue
            if det in ('NxN', 'RxN'):
                oxn.append(('s5', tag, d, p.fen()))
            else:
                small.append(('s5_dir', tag, d, det, m.uci(), p.fen(), b.fen()))
        # Forced checks
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p_chk = b.copy(stack=False); p_chk.push(m)
            if p_chk.castling_rights != b.castling_rights and not b.is_castling(m): continue
            if not (p_chk.is_check() and not p_chk.is_checkmate()): continue
            if any(not p_chk.is_capture(n) and (lambda q: (q.push(n), q.castling_rights == p_chk.castling_rights)[1])(p_chk.copy(stack=False)) for n in p_chk.legal_moves):
                continue
            open_rep = {}
            for n in p_chk.generate_legal_captures():
                q = p_chk.copy(stack=False); q.push(n)
                if q.castling_rights != p_chk.castling_rights: continue
                det = cap_kind(p_chk, n)
                if b.piece_type_at(m.from_square) == c.KNIGHT and any(
                    valid(a := stage(b, m.from_square, z)) and run_seq(a, [c.Move(z, m.to_square), n], q)
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask)
                ):
                    continue
                open_rep[n] = (q, det)
            if open_rep:
                for x in b.pieces(c.KNIGHT, own):
                    if x == m.from_square or not open_rep: continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                        if not open_rep: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                            if z == x: continue
                            a = stage(b, x, z)
                            if not valid(a) or not a.is_legal(m): continue
                            for n, (q, det) in list(open_rep.items()):
                                a1 = a.copy(stack=False); a1.push(m)
                                if not a1.is_legal(n): continue
                                a1.push(n)
                                mv1 = c.Move(z, w)
                                if not a1.is_legal(mv1): continue
                                a2 = a1.copy(stack=False); a2.push(mv1)
                                for wait in a2.legal_moves:
                                    if a2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a2.is_capture(wait): continue
                                    if run_seq(a, [m, n, mv1, wait, c.Move(w, x), rev(wait)], q):
                                        del open_rep[n]; break
                            if not open_rep: break
            for n, (q, det) in open_rep.items():
                small.append(('s5_fc', tag, d, det, m.uci() + '+' + n.uci(), q.fen(), b.fen()))
    return small, oxn

def main():
    t0 = time.time()
    s5_files = sorted(str(f) for f in S5_DIR.glob('*.out'))
    small, oxn = [], []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for sm, on in ex.map(extract_s5_file, s5_files):
            small.extend(sm); oxn.extend(on)

    # Also collect w5ucorner & w5c3 & wave4/bishop remaining!
    # w5ucorner
    for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
        prefix = revf.name[:-len('.reverse.cert')]
        tag, d_str = prefix.split('.'); d = int(d_str)
        witnesses, expanded = set(), set()
        for g in ('reverse', 'relay'):
            for r in (EQ31 / 'w5ucorner' / f'{prefix}.{g}.cert').read_text().splitlines():
                line, second, *_ = ast.literal_eval(r)
                witnesses.add((tuple(line.split()[:5]), line.split()[5], second))
                if second is not None: expanded.add(line)
        for line in sorted(expanded):
            b0 = parse5(line); first = line.split()[5]
            b = b0.copy(stack=False); b.push_uci(first)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights: continue
                det = cap_kind(b, m)
                if det in ('NxB', 'NxP') and check_stationary_removal_safety(b, m.to_square, tag): continue
                if det in ('NxN', 'RxN'): oxn.append(('w5uc', tag, d, a.fen()))
                else: small.append(('w5uc_dir', tag, d, det, first + ',' + m.uci(), a.fen(), b.fen()))
            tkey = tuple(line.split()[:5])
            for m in b.legal_moves:
                if b.is_capture(m): continue
                p = b.copy(stack=False); p.push(m)
                if p.castling_rights != b.castling_rights and not b.is_castling(m): continue
                if (tkey, first, m.uci()) in witnesses: continue
                for n in p.generate_legal_captures():
                    q = p.copy(stack=False); q.push(n)
                    if q.castling_rights != p.castling_rights: continue
                    small.append(('w5uc_fc', tag, d, cap_kind(p, n), first + ',' + m.uci() + '+' + n.uci(), q.fen(), b.fen()))

    # w5c3
    paired_c3 = {(p, path) for p, path, *_ in map(ast.literal_eval, (EQ31 / 'w5c3/joins.cert').read_text().splitlines())}
    def walk_c3(tag, parent, b, path):
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            det = cap_kind(b, m)
            if det in ('NxB', 'NxP') and check_stationary_removal_safety(b, m.to_square, tag): continue
            if det in ('NxN', 'RxN'): oxn.append(('w5c3', tag, 18, a.fen()))
            else: small.append(('w5c3_dir', tag, 18, det, ','.join(path) + ',' + m.uci(), a.fen(), b.fen()))
        for m in b.legal_moves:
            if b.is_capture(m): continue
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights and not b.is_castling(m): continue
            child = path + (m.uci(),)
            if (parent, child) in paired_c3: continue
            if a.is_check() and not a.is_checkmate():
                has_q = any(not a.is_capture(n) and (lambda q: (q.push(n), q.castling_rights == a.castling_rights)[1])(a.copy(stack=False)) for n in a.legal_moves)
                if not has_q:
                    for n in a.generate_legal_captures():
                        q = a.copy(stack=False); q.push(n)
                        if q.castling_rights != a.castling_rights: continue
                        small.append(('w5c3_fc', tag, 18, cap_kind(a, n), ','.join(child) + '+' + n.uci(), q.fen(), a.fen()))
                    continue
            walk_c3(tag, parent, a, child)
    for tag in ('Q02', 'Q12', 'Q22'):
        for l in (S5_DIR / f'{tag}.18.out.gap').read_text().splitlines():
            w = l.split(); p = ' '.join(w[:5]); path = (w[5],)
            if (p, path) in paired_c3: continue
            a = parse5(l); a.push_uci(w[5])
            walk_c3(tag, p, a, path)

    # wave4/bishop 180 open NxN
    wb_dir = FD / 'wave4/bishop'
    PAWN_HOME = (48, 55, 53, 8, 15, 13)
    ROOK_POS = ((56, 57, 48), (63, 62, 55), (0, 1, 8))
    def wb_board(mask, rooks, spent, u1, u2, v1, v2):
        b = c.Board(); b.castling_rights = c.BB_H1; b.turn = c.WHITE
        for sq in (57, 62, 1, 6, 56, 63, 0): b.remove_piece_at(sq)
        for j, sq in enumerate(PAWN_HOME):
            if (mask | 4) & (1 << j):
                p = b.remove_piece_at(sq); b.set_piece_at(sq + (8 if j >= 3 else -8), p)
        for j, squares in enumerate(ROOK_POS):
            b.set_piece_at(squares[rooks % 3], c.Piece(c.ROOK, j == 2)); rooks //= 3
        if spent: b.remove_piece_at(c.F1)
        for j, sq in enumerate((u1, u2, v1, v2)): b.set_piece_at(sq, c.Piece(c.KNIGHT, j >= 2))
        return b
    fixed_set = {tuple(map(int, l.split()[:8])) for l in (wb_dir / 'fixed.cert').read_text().splitlines()}
    inputs = []
    for l in (wb_dir / 'export_59.err').read_text().splitlines():
        toks = l.split()
        if not toks: continue
        if toks[0] == 'miss': inputs.append((tuple(map(int, toks[1:])), []))
        else: inputs[-1][1].append(list(map(int, toks[1:])))
    for ns, neighbors in inputs:
        if ns[2] != 1 or ns in fixed_set: continue
        b = wb_board(*ns[:-1])
        configured = []
        for x, z, flags in neighbors:
            cand = b.copy(stack=False); cand.set_piece_at(z, cand.remove_piece_at(x))
            for turn in (c.WHITE, c.BLACK):
                if flags & (2 if turn else 1):
                    case = cand.copy(stack=False); case.turn = turn
                    configured.append((case, x, z))
        for m in b.generate_legal_captures():
            target = b.copy(stack=False); target.push(m)
            if target.castling_rights != b.castling_rights: continue
            det = cap_kind(b, m)
            closed = False
            for cand, x, z in configured:
                if cand.turn == c.WHITE:
                    if m.from_square == x and run_seq(cand, [c.Move(z, m.to_square)], target):
                        closed = True; break
                elif run_seq(cand, [c.Move(c.E8, c.F7), m, c.Move(c.F7, c.E8), c.Move(z, x)], target):
                    closed = True; break
            if not closed:
                assert det == 'NxN'
                oxn.append(('w4b', 'B02', 45, target.fen()))

    print(f"Extracted in {time.time()-t0:.1f}s: small={len(small)}, oxn={len(oxn)}")
    # Deduplicate by exact (fen[:4 fields])!
    small_uniq = {}
    for row in small:
        src, tag, d, det, mv, fen, bfen = row
        fk = ' '.join(fen.split()[:4])
        small_uniq.setdefault(fk, []).append((src, tag, d, det, mv))
    oxn_uniq = {}
    for src, tag, d, fen in oxn:
        fk = ' '.join(fen.split()[:4])
        oxn_uniq.setdefault(fk, []).append((src, tag, d))
    print(f"Distinct 30-piece states (board+turn+rights+ep): small_uniq={len(small_uniq)}, oxn_uniq={len(oxn_uniq)}")
    by_src_det = Counter((r[0], r[3]) for r in small)
    print("small breakdown:", dict(sorted(by_src_det.items())))
    # Breakdown of small_uniq by (pawn_count, det_set, tag_pattern)
    uniq_by_det = Counter()
    for fk, lst in small_uniq.items():
        dets = tuple(sorted(set(x[3] for x in lst)))
        srcs = tuple(sorted(set(x[0] for x in lst)))
        uniq_by_det[(srcs, dets)] += 1
    print("small_uniq breakdown:", dict(sorted(uniq_by_det.items())))

    # Save both to track dir for solvers!
    out_dir = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
    with (out_dir / 'i_postd_small.txt').open('w') as f:
        for fk, lst in sorted(small_uniq.items()):
            f.write(f"{fk} | {lst[0][0]} {lst[0][1]} {lst[0][2]} {lst[0][3]} {lst[0][4]} | n={len(lst)}\n")
    with (out_dir / 'i_postd_oxn.txt').open('w') as f:
        for fk, lst in sorted(oxn_uniq.items()):
            f.write(f"{fk} | {lst[0][0]} {lst[0][1]} {lst[0][2]} | n={len(lst)}\n")
    print("Saved i_postd_small.txt and i_postd_oxn.txt")
    # Print a few of each category in small_uniq
    seen_c = Counter()
    for fk, lst in sorted(small_uniq.items()):
        cat = (lst[0][0], lst[0][3])
        if seen_c[cat] < 3:
            seen_c[cat] += 1
            print(f"  SAMPLE {cat}: {fk} ({lst[0][1]} d={lst[0][2]} {lst[0][4]})")

if __name__ == '__main__':
    main()
