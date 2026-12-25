"""Generate exact, conservative (superset!) 2-capture pawn-word sets (48-char strings + mirrors)
for ALL FIVE 30-piece buckets (I-preD, I-postD, II, III-preD, III-postD) at TWO levels:
  - Level 1 (Baseline after Checkmate-31-Equality + Checkmate-47 + Mirror-Proof):
      Exact sharpening of Four-Diagonals model4 (which used stale C(Q(A)) and R(Q(B))!).
  - Level 2 (After SA-7 closures):
      Removes everything machine-verified closed by SA-7!
      (Separately outputs with/without I-preD O×P depending on prove_ipred_nxr_oxp result!)

Also verifies with python-chess (assert __debug__) that stationary home pawn removal in
I-preD and III-preD creates ZERO slider checks for all 4 home diagonals and Q/B!
"""
import sys
import ast
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
S5_DIR = EQ31 / 's5'
TRACK = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')

sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def add_sym(s, b):
    s.add(word48(b))
    s.add(word48(b.mirror()))

def is_8_intact(b):
    for f in range(8):
        ws = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]): return False
    return True

# 1) Verify stationary home pawn removal safety across I-preD and III-preD (ALL 64 step masks)!
def verify_pred_stationary_pawn_safety():
    # For Q (d1 gone), B (f1 gone), and 4 home diagonals (a7xb6, h7xg6, f7xe6, f7xg6):
    # With all knights removed, for EVERY subset (all 64 masks) of permitted a/f/h single steps
    # and EVERY remaining stationary home pawn h:
    # removing h NEVER creates a slider attack on e8, e1, or (for Q) d1!
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]
    checked = 0
    for label, setup in [
        ('Q', lambda b: b.remove_piece_at(c.D1)),
        ('B', lambda b: b.remove_piece_at(c.F1)),
        ('a7xb6', lambda b: b.set_piece_at(c.B6, b.remove_piece_at(c.A7))),
        ('h7xg6', lambda b: b.set_piece_at(c.G6, b.remove_piece_at(c.H7))),
        ('f7xe6', lambda b: b.set_piece_at(c.E6, b.remove_piece_at(c.F7))),
        ('f7xg6', lambda b: b.set_piece_at(c.G6, b.remove_piece_at(c.F7))),
    ]:
        for mask in range(64):
            base = c.Board()
            for ksq in (1, 6, 57, 62): base.remove_piece_at(ksq)
            setup(base)
            ok = True
            for j, (fr, to) in enumerate(steps):
                if (mask >> j) & 1:
                    if base.piece_type_at(fr) != c.PAWN or base.piece_at(to) is not None:
                        ok = False; break
                    base.set_piece_at(to, base.remove_piece_at(fr))
            if not ok: continue
            for h in list(range(8, 16)) + list(range(48, 56)):
                if base.piece_type_at(h) != c.PAWN: continue
                b = base.copy(stack=False)
                b.remove_piece_at(h)
                for col in (c.WHITE, c.BLACK):
                    assert not b.is_attacked_by(not col, b.king(col)), (label, mask, c.square_name(h))
                if label == 'Q':
                    assert not b.is_attacked_by(c.BLACK, c.D1), (label, mask, c.square_name(h))
                checked += 1
    print(f"VERIFIED ({checked} cases across all 64 step masks): Stationary home pawn pre-removal in ALL I-preD (Q, B) and III-preD (4 home diags) creates ZERO slider checks!")

# 2) Generate I-preD 2-capture pawn words!
def gen_ipred_words(include_oxp_adv=True, include_oxo=True):
    words = set()
    # All 64 subsets of opening single steps (a2a3, f2f3, h2h3, a7a6, f7f6, h7h6)
    steps = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]
    for mask in range(64):
        b = c.Board()
        for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
        for j, (fr, to) in enumerate(steps):
            if mask >> j & 1:
                b.set_piece_at(to, b.remove_piece_at(fr))
        # (a) O×O (pawns unchanged)
        if include_oxo:
            add_sym(words, b)
        # (b) O×P on advanced edge pawns ONLY (a3, h3, a6, h6; f3/f6 forces 3rd capture on reserved king; home pawns closed by remove!)
        if include_oxp_adv:
            for sq in (16, 23, 40, 47):
                if b.piece_type_at(sq) == c.PAWN:
                    a = b.copy(stack=False); a.remove_piece_at(sq)
                    add_sym(words, a)
        # (c) P×O: ANY pawn takes an officer diagonally onto an EMPTY square (no PxP!)
        for sq in list(c.scan_forward(b.pawns)):
            col = b.color_at(sq)
            dr = 1 if col == c.WHITE else -1
            r, f = sq // 8, sq % 8
            nr = r + dr
            if not (1 <= nr <= 6): continue
            for df in (-1, 1):
                nf = f + df
                if not (0 <= nf <= 7): continue
                dst = nr * 8 + nf
                if b.piece_at(dst) is None:
                    a = b.copy(stack=False)
                    a.set_piece_at(dst, a.remove_piece_at(sq))
                    add_sym(words, a)
    return words

# 3) Generate III-preD 2-capture pawn words!
def gen_iiipred_words(exclude_boomerangs=False):
    words = set()
    diags = [(48, 41), (55, 46), (53, 44), (53, 46)] # a7xb6, h7xg6, f7xe6, f7xg6
    steps = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]
    for x, y in diags:
        for mask in range(64):
            b = c.Board()
            for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
            b.set_piece_at(y, b.remove_piece_at(x))
            ok = True
            for j, (fr, to) in enumerate(steps):
                if mask >> j & 1:
                    if fr == x or b.piece_at(to) is not None: ok = False; break
                    b.set_piece_at(to, b.remove_piece_at(fr))
            if not ok: continue
            # (a) O×O (pawns unchanged)
            add_sym(words, b)
            # (b) O×P:
            #   - stationary home pawns closed by remove (and Lower Y-pawn closed by C47!)
            #   - f3/f6 forces 3rd capture on reserved king
            #   - advanced a3, h3, a6, h6 pawns AND displaced pawn on y (retake) -> INCLUDE!
            for sq in (16, 23, 40, 47, y):
                if b.piece_type_at(sq) == c.PAWN:
                    a = b.copy(stack=False); a.remove_piece_at(sq)
                    add_sym(words, a)
            # (c) P×O: ANY pawn takes an officer diagonally onto an EMPTY square (no PxP!)
            #   - Exclude Lower Y-pawn taking on file X (closed by Checkmate-47 + Mirror-Proof!)
            #   - Optionally exclude 8-intact boomerangs (closed by prove_boomerang16_pred.cpp!)
            for sq in list(c.scan_forward(b.pawns)):
                col = b.color_at(sq)
                dr = 1 if col == c.WHITE else -1
                r, f = sq // 8, sq % 8
                nr = r + dr
                if not (1 <= nr <= 6): continue
                for df in (-1, 1):
                    nf = f + df
                    if not (0 <= nf <= 7): continue
                    dst = nr * 8 + nf
                    if b.piece_at(dst) is not None: continue
                    # Skip Lower Y-pawn taking onto file X (closed by C47 + Mirror-Proof)
                    if col == c.WHITE and f == y % 8 and nf == x % 8: continue
                    a = b.copy(stack=False)
                    a.set_piece_at(dst, a.remove_piece_at(sq))
                    if exclude_boomerangs and is_8_intact(a):
                        continue
                    add_sym(words, a)
    return words

# 4) Collect I-postD Level 1 (ALL 292,706 from s5 + w5ucorner + w5c3 + wave4/bishop) vs Level 2 (open PxN!)
def gen_ipostd_words():
    # Level 2: ONLY the remaining open PxN from close_599_via_s5_bfs.py!
    solved_599 = set()
    for l in (TRACK / 'i_postd_599_s5.cert').read_text().splitlines():
        solved_599.add(l.split(' | ')[0])
    w_l2 = set()
    open_l2_count = 0
    for l in (TRACK / 'i_postd_small.txt').read_text().splitlines():
        fk = l.split(' | ')[0]
        if fk not in solved_599:
            open_l2_count += 1
            b = c.Board(fk + ' 0 1')
            add_sym(w_l2, b)

    # Level 1: ALL captures (direct + forced-check) from s5 + w5ucorner + w5c3 + wave4/bishop!
    w_l1 = set()
    # (a) s5 (60,683 parents: 251,053 direct + 38,493 forced)
    for f in sorted(S5_DIR.glob('*.out')):
        for line in f.read_text().splitlines():
            b = parse5(line)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights == b.castling_rights: add_sym(w_l1, a)
            for m in b.legal_moves:
                if b.is_capture(m): continue
                p = b.copy(stack=False); p.push(m)
                if p.castling_rights != b.castling_rights and not b.is_castling(m): continue
                if p.is_check() and not p.is_checkmate():
                    if not any(not p.is_capture(n) and (lambda q: (q.push(n), q.castling_rights == p.castling_rights)[1])(p.copy(stack=False)) for n in p.legal_moves):
                        for n in p.generate_legal_captures():
                            q = p.copy(stack=False); q.push(n)
                            if q.castling_rights == p.castling_rights: add_sym(w_l1, q)

    # (b) w5ucorner (1,043 direct + 4 forced)
    for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
        prefix = revf.name[:-len('.reverse.cert')]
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
                if a.castling_rights == b.castling_rights: add_sym(w_l1, a)
            tkey = tuple(line.split()[:5])
            for m in b.legal_moves:
                if b.is_capture(m): continue
                p = b.copy(stack=False); p.push(m)
                if p.castling_rights != b.castling_rights and not b.is_castling(m): continue
                if (tkey, first, m.uci()) in witnesses: continue
                for n in p.generate_legal_captures():
                    q = p.copy(stack=False); q.push(n)
                    if q.castling_rights == p.castling_rights: add_sym(w_l1, q)

    # (c) w5c3 (922 direct + 266 forced)
    paired_c3 = {(p, path) for p, path, *_ in map(ast.literal_eval, (EQ31 / 'w5c3/joins.cert').read_text().splitlines())}
    def walk_c3(parent, b, path):
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights == b.castling_rights: add_sym(w_l1, a)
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
                        if q.castling_rights == a.castling_rights: add_sym(w_l1, q)
                    continue
            walk_c3(parent, a, child)
    for tag in ('Q02', 'Q12', 'Q22'):
        for l in (S5_DIR / f'{tag}.18.out.gap').read_text().splitlines():
            w = l.split(); p = ' '.join(w[:5]); path = (w[5],)
            if (p, path) in paired_c3: continue
            a = parse5(l); a.push_uci(w[5])
            walk_c3(p, a, path)

    # (d) wave4/bishop (355 open bishop-absent parents, 925 captures)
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
    for l in (wb_dir / 'export_59.err').read_text().splitlines():
        toks = l.split()
        if not toks or toks[0] != 'miss': continue
        ns = tuple(map(int, toks[1:]))
        if ns[2] != 1 or ns in fixed_set: continue
        b = wb_board(*ns[:-1])
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights == b.castling_rights: add_sym(w_l1, a)

    return w_l1, w_l2, open_l2_count

def main():
    verify_pred_stationary_pawn_safety()
    ipred_l1 = gen_ipred_words(include_oxp_adv=True, include_oxo=True)
    ipred_l2_no_oxp = gen_ipred_words(include_oxp_adv=False, include_oxo=True)
    iiipred_l1 = gen_iiipred_words(exclude_boomerangs=False)
    iiipred_l2 = gen_iiipred_words(exclude_boomerangs=True)
    ipostd_l1, ipostd_l2, open_l2_count = gen_ipostd_words()
    b2_l1 = set((TRACK / 'words_b2_post47.txt').read_text().splitlines())
    b2_l2 = set((TRACK / 'words_b2_sa7.txt').read_text().splitlines())
    b3_l1 = set((TRACK / 'words_b3_post47.txt').read_text().splitlines())
    b3_l2 = set((TRACK / 'words_b3_sa7.txt').read_text().splitlines())

    print(f"Word counts (with mirrors):")
    print(f"  I-preD:    L1={len(ipred_l1)}, L2(no OxP)={len(ipred_l2_no_oxp)}")
    print(f"  I-postD:   L1={len(ipostd_l1)}, L2({open_l2_count} PxN)={len(ipostd_l2)}")
    print(f"  II:        L1={len(b2_l1)}, L2={len(b2_l2)}")
    print(f"  III-preD:  L1={len(iiipred_l1)}, L2(no boom)={len(iiipred_l2)}")
    print(f"  III-postD: L1={len(b3_l1)}, L2={len(b3_l2)}")

    # Write combined seed files for exact_pawn_bounds.cpp!
    # 1) Level 1 (All 5 buckets post-Checkmate-31-Equality + Checkmate-47 + Mirror-Proof)
    u_l1 = ipred_l1 | ipostd_l1 | b2_l1 | iiipred_l1 | b3_l1
    # 2) Level 2a (SA-7 closures, keeping I-preD OxP conservative)
    u_l2a = ipred_l1 | ipostd_l2 | b2_l2 | iiipred_l2 | b3_l2
    # 3) Level 2b (SA-7 closures WITH I-preD OxP closed -> Branch I ZERO at 14p!)
    u_l2b = ipred_l2_no_oxp | ipostd_l2 | b2_l2 | iiipred_l2 | b3_l2
    # 4) Branch I ONLY (L1 vs L2b)
    # 5) Branch II + III ONLY (L1 vs L2)
    for name, wset in [
        ('bdd_L1_all.txt', u_l1),
        ('bdd_L2a_sa7_cons.txt', u_l2a),
        ('bdd_L2b_sa7_full.txt', u_l2b),
        ('bdd_branchI_L1.txt', ipred_l1 | ipostd_l1),
        ('bdd_branchI_L2b.txt', ipred_l2_no_oxp | ipostd_l2),
        ('bdd_branchII_III_L2.txt', b2_l2 | iiipred_l2 | b3_l2),
    ]:
        (TRACK / name).write_text('\n'.join(sorted(wset)) + '\n')
        print(f"  Wrote {name}: {len(wset)} words")

if __name__ == '__main__':
    main()
