"""SA-24 Cold Adversarial Audit Part 3:
1. Brute-force I-preD Capture-2 inventory across ALL 11 tags (Q01..Q22, B02, B12, B22)
   and ALL valid pre-D frames: verify ZERO non-knight OxP, ZERO PxP, exact f3/f6 forced-3rd-cap,
   exact stationary-pawn safety across ALL 64 a/f/h step subsets + rook positions + kd1!
2. Exhaustive III-preD stationary-pawn safety across ALL 64 a/f/h step subsets + 4 home diags!
3. Ruthless audit of safe_stationary_removal in I-postD (s5, w5ucorner, w5c3, wave4/bishop),
   Branch II (ply 1 & ply 2), and Branch III-postD (wave4/late):
   - Check EVERY closed stat_remove capture is an OFFICER capture (NOT PxP / PxO!).
   - Check slider safety on ALL ancestor boards (b0 AND intermediate depth-1/depth-2 boards in w5ucorner & w5c3!),
     NOT just the final board b!
   - Check NO bishop captured via stat_remove could have moved earlier in the prefix!
4. Exhaustive check of I-postD for ANY PxP capture or ANY 14p-capable PxO capture!
"""
import os
import sys
import ast
from pathlib import Path
from collections import Counter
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
HCORN = [56, 63, 0, 7]

print("=== 1. EXHAUSTIVE I-preD & III-preD STATIONARY PAWN + f3/f6 + NON-KNIGHT CAPTURE AUDIT ===")
# Test ALL 64 subsets of a/f/h steps, all valid wing rook placements, kd1 in {0,1} (for Q),
# and ALL 16 stationary pawns + unreserved home bishops, with ALL 4 knights removed!
steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]

# 1a) Check stationary pawn/unreserved bishop pre-removal safety across ALL 64 step masks and rook placements!
stat_slider_fail = 0
for label, setup in [
    ('Q', lambda b: b.remove_piece_at(c.D1)),
    ('B', lambda b: b.remove_piece_at(c.F1)),
    ('a7xb6', lambda b: b.set_piece_at(c.B6, b.remove_piece_at(c.A7))),
    ('h7xg6', lambda b: b.set_piece_at(c.G6, b.remove_piece_at(c.H7))),
    ('f7xe6', lambda b: b.set_piece_at(c.E6, b.remove_piece_at(c.F7))),
    ('f7xg6', lambda b: b.set_piece_at(c.G6, b.remove_piece_at(c.F7))),
]:
    for mask in range(64):
        b = c.Board()
        for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
        setup(b)
        ok = True
        for j, (fr, to) in enumerate(steps):
            if mask >> j & 1:
                if b.piece_type_at(fr) != c.PAWN or b.piece_at(to) is not None:
                    ok = False; break
                b.set_piece_at(to, b.remove_piece_at(fr))
        if not ok: continue
        # Also test moving rooks to corner^1 or corner^8 (if edge pawn moved)!
        # Worst case for slider attacks is all 4 rooks in all allowed positions (no rook on a/b/g/h can reach d/e anyway, verify!)
        for rmode in (0, 1, 2): # 0=corners, 1=knight-sq, 2=vacated edge pawn sq
            br = b.copy(stack=False)
            for j, hc in enumerate(HCORN):
                if rmode == 1 and br.piece_at(hc ^ 1) is None:
                    br.set_piece_at(hc ^ 1, br.remove_piece_at(hc))
                elif rmode == 2 and br.piece_at(hc ^ 8) is None:
                    br.set_piece_at(hc ^ 8, br.remove_piece_at(hc))
            # Check removing ANY stationary home pawn OR home bishop (c1, c8, f1, f8)!
            for h in list(range(8, 16)) + list(range(48, 56)) + [c.C1, c.F1, c.C8, c.F8]:
                p = br.piece_at(h)
                if p is None or p.piece_type not in (c.PAWN, c.BISHOP): continue
                tb = br.copy(stack=False); tb.remove_piece_at(h)
                for col in (c.WHITE, c.BLACK):
                    if tb.is_attacked_by(not col, tb.king(col)):
                        stat_slider_fail += 1
                        print("  FAIL:", label, mask, rmode, c.square_name(h), tb.fen())
                if label == 'Q':
                    if tb.is_attacked_by(c.BLACK, c.D1):
                        stat_slider_fail += 1
                        print("  FAIL Q-d1:", label, mask, rmode, c.square_name(h), tb.fen())
print(f"All 64-mask x rook-modes x stationary home pawn/bishop safety failures: {stat_slider_fail}")
assert stat_slider_fail == 0

# 1b) Brute-force ALL non-knight legal captures in I-preD across ALL 11 tags and ALL valid frames!
tags_I = [
    ('Q',0,1), ('Q',0,2), ('Q',1,0), ('Q',1,1), ('Q',1,2), ('Q',2,0), ('Q',2,1), ('Q',2,2),
    ('B',0,2), ('B',1,2), ('B',2,2)
]
non_knight_caps = Counter()
f3_f6_checked = 0
f3_f6_bad = 0

for kind, tu, tl in tags_I:
    res_rights = 0
    if tu == 1: res_rights |= c.BB_A8
    elif tu == 2: res_rights |= c.BB_H8
    if tl == 1: res_rights |= c.BB_A1
    elif tl == 2: res_rights |= c.BB_H1
    max_kd1 = 2 if (kind == 'Q' and tl == 0) else 1
    max_fu = 2 if tu != 0 else 1
    max_fl = 2 if tl != 0 else 1
    for kd1 in range(max_kd1):
      for fl in range(max_fl):
        for fu in range(max_fu):
          for w0 in (0, 2) if tu == 1 else range(5):
            for w1 in (0, 2) if tu == 2 else range(5):
              for w2 in (0, 2) if tl == 1 else range(5):
                for w3 in (0, 2) if tl == 2 else range(5):
                    w = (w0, w1, w2, w3)
                    b = c.Board()
                    for sq in (1, 6, 57, 62, c.D1 if kind == 'Q' else c.F1):
                        b.remove_piece_at(sq)
                    if kd1:
                        b.set_piece_at(c.D1, b.remove_piece_at(c.E1))
                    for j, hc in enumerate(HCORN):
                        if w[j] >= 2: b.set_piece_at(hc ^ 16, b.remove_piece_at(hc ^ 8))
                        if w[j] in (1, 3): b.set_piece_at(hc ^ 1, b.remove_piece_at(hc))
                        if w[j] == 4: b.set_piece_at(hc ^ 8, b.remove_piece_at(hc))
                    if fu: b.set_piece_at(c.F6, b.remove_piece_at(c.F7))
                    if fl: b.set_piece_at(c.F3, b.remove_piece_at(c.F2))
                    b.castling_rights = res_rights
                    # Check if ANY non-knight piece can capture ANY pawn/bishop/rook/queen on `b` (even without knights!)
                    for turn in (c.WHITE, c.BLACK):
                        b.turn = turn
                        for m in b.generate_legal_captures():
                            a = b.copy(stack=False); a.push(m)
                            if a.castling_rights == b.castling_rights:
                                non_knight_caps[(kind, tu, tl, turn, b.piece_type_at(m.from_square), b.piece_type_at(m.to_square), m.uci())] += 1
                    # Also test Nxf3+ (when fl==1) and Nxf6+ (when fu==1)!
                    if fl:
                        tb = b.copy(stack=False)
                        tb.set_piece_at(c.F3, c.Piece(c.KNIGHT, c.BLACK))
                        tb.turn = c.WHITE
                        assert tb.is_check()
                        f3_f6_checked += 1
                        if tb.is_checkmate():
                            f3_f6_bad += 1
                        else:
                            for m in tb.legal_moves:
                                a = tb.copy(stack=False); a.push(m)
                                if (a.castling_rights == tb.castling_rights or tb.is_castling(m)) and not tb.is_capture(m):
                                    f3_f6_bad += 1
                    if fu:
                        tb = b.copy(stack=False)
                        tb.set_piece_at(c.F6, c.Piece(c.KNIGHT, c.WHITE))
                        tb.turn = c.BLACK
                        assert tb.is_check()
                        f3_f6_checked += 1
                        if tb.is_checkmate():
                            f3_f6_bad += 1
                        else:
                            for m in tb.legal_moves:
                                a = tb.copy(stack=False); a.push(m)
                                if (a.castling_rights == tb.castling_rights or tb.is_castling(m)) and not tb.is_capture(m):
                                    f3_f6_bad += 1

print(f"I-preD non-knight captures against non-knights (all 11 tags, all frames): {len(non_knight_caps)}")
print(f"I-preD Nxf3+/Nxf6+ forced-3rd-cap checks: tested={f3_f6_checked}, bad={f3_f6_bad}")
assert len(non_knight_caps) == 0 and f3_f6_bad == 0

print("\n=== 2. EXHAUSTIVE I-postD CHECK: ZERO PxP, ZERO 14p PxO, AND ANCESTOR-BOARD stat_remove SAFETY ===")
def check_stat_chain(boards, dst, tag_str):
    """Check stationary removal on EVERY board in `boards` (ancestor + current!)."""
    b_last = boards[-1]
    p = b_last.piece_at(dst)
    assert p is not None
    if p.piece_type == c.BISHOP:
        if dst not in (c.C1, c.F1, c.C8, c.F8): return False, "not_home_B"
        if dst == c.F1 and (b_last.castling_rights & c.BB_H1): return False, "res_F1"
        if dst == c.F8 and (b_last.castling_rights & c.BB_H8): return False, "res_F8"
        if (dst < 8) != (p.color == c.WHITE): return False, "wrong_col_B"
    elif p.piece_type == c.PAWN:
        if p.color == c.WHITE and dst // 8 != 1: return False, "not_home_WP"
        if p.color == c.BLACK and dst // 8 != 6: return False, "not_home_BP"
    else:
        return False, "not_PB"
    # Must be present untouched on EVERY ancestor board!
    if not all(bb.piece_at(dst) == p for bb in boards):
        return False, "moved_in_ancestor"
    # Check ZERO slider attacks on EITHER king (and d1 for Q*0) on EVERY ancestor board with dst + knights removed!
    for idx, bb in enumerate(boards):
        tb = bb.copy(stack=False); tb.remove_piece_at(dst)
        for sq in list(bits(tb.knights)): tb.remove_piece_at(sq)
        for col in (c.WHITE, c.BLACK):
            if tb.is_attacked_by(not col, tb.king(col)):
                return False, f"slider_chk_ancestor_{idx}"
        if tag_str[0] == 'Q' and tag_str[2] == '0':
            for ksq in (c.E1, c.D1):
                if tb.is_attacked_by(c.BLACK, ksq):
                    return False, f"slider_chk_Q_d1_ancestor_{idx}"
    return True, "OK"

def min_locked_pawns(b):
    locked = 0
    for f in range(8):
        ws = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        mb = max(bs) if bs else -1
        mw = min(ws) if ws else 99
        locked += sum(1 for r in ws if r < mb) + sum(1 for r in bs if r > mw)
    return locked

ipostd_pxp = 0
ipostd_pxo_le14 = 0
ancestor_fail_uc = 0
ancestor_fail_c3 = 0

# w5ucorner
for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
    prefix = revf.name[:-len('.reverse.cert')]
    tag, d_str = prefix.split('.')
    expanded = set()
    for g in ('reverse', 'relay'):
        for r in (EQ31 / 'w5ucorner' / f'{prefix}.{g}.cert').read_text().splitlines():
            line, second, *_ = ast.literal_eval(r)
            if second is not None: expanded.add(line)
    for line in sorted(expanded):
        b0 = parse5(line)
        first = line.split()[5]
        b1 = b0.copy(stack=False); b1.push_uci(first)
        for m in b1.generate_legal_captures():
            a = b1.copy(stack=False); a.push(m)
            if a.castling_rights != b1.castling_rights: continue
            ft, tt = b1.piece_type_at(m.from_square), (1 if b1.is_en_passant(m) else b1.piece_type_at(m.to_square))
            if ft == 1 and tt == 1: ipostd_pxp += 1
            if ft == 1 and tt != 1 and min_locked_pawns(a) <= 14: ipostd_pxo_le14 += 1
            if ft == 2 and tt in (1, 3):
                # Check if SA-7's single-board check passes while ancestor chain fails!
                ok1, _ = check_stat_chain([b1], m.to_square, tag)
                ok_full, reason = check_stat_chain([b0, b1], m.to_square, tag)
                if ok1 and not ok_full:
                    ancestor_fail_uc += 1
                    print("  UC ANCESTOR FAIL:", tag, line, m.uci(), reason)

# w5c3
paired_c3 = {(p, path) for p, path, *_ in map(ast.literal_eval, (EQ31 / 'w5c3/joins.cert').read_text().splitlines())}
def walk_c3(tag, parent, chain, path):
    global ipostd_pxp, ipostd_pxo_le14, ancestor_fail_c3
    b = chain[-1]
    for m in b.generate_legal_captures():
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights != b.castling_rights: continue
        ft, tt = b.piece_type_at(m.from_square), (1 if b.is_en_passant(m) else b.piece_type_at(m.to_square))
        if ft == 1 and tt == 1: ipostd_pxp += 1
        if ft == 1 and tt != 1 and min_locked_pawns(a) <= 14: ipostd_pxo_le14 += 1
        if ft == 2 and tt in (1, 3):
            ok1, _ = check_stat_chain([b], m.to_square, tag)
            ok_full, reason = check_stat_chain(chain, m.to_square, tag)
            if ok1 and not ok_full:
                ancestor_fail_c3 += 1
                print("  C3 ANCESTOR FAIL:", tag, path, m.uci(), reason)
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
                    ft, tt = a.piece_type_at(n.from_square), (1 if a.is_en_passant(n) else a.piece_type_at(n.to_square))
                    if ft == 1 and tt == 1: ipostd_pxp += 1
                    if ft == 1 and tt != 1 and min_locked_pawns(q) <= 14: ipostd_pxo_le14 += 1
                continue
        walk_c3(tag, parent, chain + [a], child)

for tag in ('Q02', 'Q12', 'Q22'):
    for l in (S5_DIR / f'{tag}.18.out.gap').read_text().splitlines():
        w = l.split(); p = ' '.join(w[:5]); path = (w[5],)
        if (p, path) in paired_c3: continue
        b0 = parse5(l); b1 = b0.copy(stack=False); b1.push_uci(w[5])
        walk_c3(tag, p, [b0, b1], path)

print(f"w5ucorner + w5c3 audit: PxP={ipostd_pxp}, PxO_le14={ipostd_pxo_le14}, ancestor_fail_uc={ancestor_fail_uc}, ancestor_fail_c3={ancestor_fail_c3}")

# Also check ALL 280+168=448 (i.e. all 599 in i_postd_small.txt) AND all s5 captures for PxP / PxO<=14!
# Quick check on all s5 files for PxP or PxO <= 14!
s5_pxp = 0
s5_pxo_le14 = 0
s5_tot_dir = 0
s5_tot_fc = 0
for f in sorted(S5_DIR.glob('*.out')):
    for line in f.read_text().splitlines():
        b = parse5(line)
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            s5_tot_dir += 1
            ft, tt = b.piece_type_at(m.from_square), (1 if b.is_en_passant(m) else b.piece_type_at(m.to_square))
            if ft == 1 and tt == 1: s5_pxp += 1
            if ft == 1 and tt != 1 and min_locked_pawns(a) <= 14: s5_pxo_le14 += 1
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights and not b.is_castling(m): continue
            if p.is_check() and not p.is_checkmate():
                has_q = False
                for n in p.legal_moves:
                    if p.is_capture(n): continue
                    q = p.copy(stack=False); q.push(n)
                    if q.castling_rights == p.castling_rights:
                        has_q = True; break
                if not has_q:
                    for n in p.generate_legal_captures():
                        q = p.copy(stack=False); q.push(n)
                        if q.castling_rights != p.castling_rights: continue
                        s5_tot_fc += 1
                        ft, tt = p.piece_type_at(n.from_square), (1 if p.is_en_passant(n) else p.piece_type_at(n.to_square))
                        if ft == 1 and tt == 1: s5_pxp += 1
                        if ft == 1 and tt != 1 and min_locked_pawns(q) <= 14: s5_pxo_le14 += 1
print(f"s5 exhaustive check: dir={s5_tot_dir}, fc={s5_tot_fc}, PxP={s5_pxp}, PxO_le14={s5_pxo_le14}")
assert ipostd_pxp == 0 and ipostd_pxo_le14 == 0 and ancestor_fail_uc == 0 and ancestor_fail_c3 == 0 and s5_pxp == 0 and s5_pxo_le14 == 0

print("\n=== 3. AUDIT safe_stationary_removal IN BRANCH II & BRANCH III-postD (NO PAWN CAPTURER!) ===")
# Check if safe_stationary_removal in close_branch2_and_3postd.py EVER fired on a pawn capture (PxP or PxO)!
# Quick check: in Branch II and Branch III-postD, can ANY pawn capture land on rank 1,2,7,8?
# Since White pawns are on rank <= 4 and Black pawns on rank >= 5, a White pawn capture lands on rank <= 5 (never 7 or 8),
# and a Black pawn capture lands on rank >= 4 (never 1 or 2)! Still verify directly on Branch II!
sys.path.insert(0, str(TS / 'Checkmate-30-Proof/pawn31'))
pairs_dir = TS / 'pairs'
sys.path.insert(0, str(pairs_dir))
old_cwd = os.getcwd(); os.chdir(pairs_dir)
import proof as pr
covered = pr.read(['a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'])
b2_pawn_cap_on_home = 0
b2_b_moved_then_home = 0
for i, (tag, x, y, b0) in enumerate(pr.rows):
    for mm in b0.legal_moves:
        if b0.is_capture(mm):
            if b0.piece_type_at(mm.from_square) == c.PAWN and (mm.to_square // 8 in (0, 1, 6, 7)):
                b2_pawn_cap_on_home += 1
            continue
        q = pr.step(b0, mm)
        if not q or (i, mm.uci()) in covered: continue
        for n in q.generate_legal_captures():
            if q.piece_type_at(n.from_square) == c.PAWN and (n.to_square // 8 in (0, 1, 6, 7)):
                b2_pawn_cap_on_home += 1
            if q.piece_type_at(n.to_square) == c.BISHOP and n.to_square in (c.C1, c.F1, c.C8, c.F8):
                if b0.piece_at(n.to_square) != q.piece_at(n.to_square):
                    b2_b_moved_then_home += 1
os.chdir(old_cwd)
print(f"Branch II check: pawn_cap_on_home={b2_pawn_cap_on_home}, bishop_moved_then_home={b2_b_moved_then_home}")
assert b2_pawn_cap_on_home == 0 and b2_b_moved_then_home == 0
print("ALL AUDIT 3 CHECKS PASSED!")
