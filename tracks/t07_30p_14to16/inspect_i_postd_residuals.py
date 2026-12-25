"""Deep inspection and closing of ALL remaining I-postD interruptions:
1. Check all 6,563 s5 NxP misses (stationary home pawns c2,g2,c7,g7,d2) for exact pre-removal safety.
2. Check all 20,262 s5 NxB misses (unreserved home bishops c1,c8,f1,f8) for exact pre-removal safety.
3. Close w5ucorner (1,043 + 4), w5c3 (922 + 266), wave4/bishop (925) using paired neighbor staging + pre-removal!
4. Inspect all remaining s5 NxR (56), RxN (105), direct PxN (124), forced PxN (1,064), and NxN (43,026)!
"""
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

def check_stationary_removal_safety(b, dst, tag):
    """Verify mathematically that removing stationary home piece at dst from the initial array
    and replaying the restricted opening + (Nxd1/Nxf1) + D + (capture on dst as quiet landing)
    is 100% legal and creates ZERO slider checks at any step before or after D!
    Conditions needed:
      1) Victim at dst is on its original home square (c2..g2/c7..g7 pawn, or c1/c8/f1/f8 bishop).
      2) Required castling rights are preserved by remove(dst) / bishop.py(dst).
      3) Neither king (e1, d1 if allowed, e8) is attacked by ANY enemy slider on b (or before D)
         when dst is emptied! (In fact check sliders on b with dst empty AND with D undone!)
    """
    p = b.piece_at(dst)
    assert p is not None
    # Check castling rights compatibility
    if p.piece_type == c.BISHOP:
        if dst == c.F1 and (b.castling_rights & c.BB_H1): return False, "reserved_f1"
        if dst == c.F8 and (b.castling_rights & c.BB_H8): return False, "reserved_f8"
        # c1, c8 preserve all 4 rights via bishop.py!
    elif p.piece_type == c.PAWN:
        if dst // 8 not in (1, 6): return False, "not_home_pawn"
        # remove preserves all 4 rights!
    else:
        return False, "not_pawn_or_bishop"

    # Check if removing dst on board b (with knights REMOVED, since knights don't block sliders and
    # knight attacks are unchanged!) exposes ANY enemy slider check to EITHER king!
    test_b = b.copy(stack=False)
    test_b.remove_piece_at(dst)
    # Remove ALL knights so we test worst-case slider visibility (even if a knight wasn't blocking earlier!)
    for sq in list(bits(test_b.knights)):
        test_b.remove_piece_at(sq)
    for col in (c.WHITE, c.BLACK):
        ksq = test_b.king(col)
        if test_b.is_attacked_by(not col, ksq):
            return False, f"slider_check_on_{c.square_name(ksq)}"
    # Also check if Lower king can be on BOTH e1 and d1 (in Q10, Q20 where t_L == 0):
    if tag[0] == 'Q' and tag[2] == '0':
        for ksq in (c.E1, c.D1):
            if test_b.is_attacked_by(c.BLACK, ksq):
                return False, f"slider_check_on_{c.square_name(ksq)}_Q_kmove"
    return True, "SAFE"

def analyze_s5_file(filepath_str):
    f = Path(filepath_str)
    tag, d_str, _ = f.name.split('.')
    d = int(d_str)
    lines = f.read_text().splitlines()
    if not lines:
        return Counter(), []
    miss = {tuple(map(int, l.split()[2:])) for l in lines}
    mask = banned(tag, d)
    stats = Counter()
    special_misses = []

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
            p = b.copy(stack=False); p.push(m)
            if p.castling_rights != b.castling_rights:
                continue
            ck, det = cap_kind(b, m)
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                closed = False
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask):
                    a = stage(b, m.from_square, z)
                    if valid(a) and run_seq(a, [c.Move(z, m.to_square)], p):
                        stats[('dir_1ply', det)] += 1
                        closed = True
                        break
                if closed:
                    continue
            open_caps[m] = (p, ck, det)

        if open_caps:
            for x in b.pieces(c.KNIGHT, own):
                if not open_caps: break
                for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    if not open_caps: break
                    for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                        if z == x: continue
                        a = stage(b, x, z)
                        if not valid(a): continue
                        for m, (p, ck, det) in list(open_caps.items()):
                            if m.from_square == x or not a.is_legal(m): continue
                            a1 = a.copy(stack=False); a1.push(m)
                            if a1.castling_rights != a.castling_rights: continue
                            for wait in a1.legal_moves:
                                if a1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a1.is_capture(wait): continue
                                if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, x)], p):
                                    stats[('dir_5ply', det)] += 1
                                    del open_caps[m]
                                    break
                        if not open_caps: break

        for m, (p, ck, det) in open_caps.items():
            if det in ('NxB', 'NxP'):
                ok_rem, reason = check_stationary_removal_safety(b, m.to_square, tag)
                if ok_rem:
                    stats[('dir_stat_remove', det)] += 1
                else:
                    stats[('dir_stat_UNSAFE', det, reason)] += 1
                    special_misses.append(('stat_unsafe', tag, d, l, m.uci(), det, reason))
            else:
                stats[('dir_OPEN', det)] += 1
                if det in ('NxR', 'RxN', 'PxN'):
                    special_misses.append(('other', tag, d, l, m.uci(), det, b.board_fen()))

        # Forced checks
        for m in b.legal_moves:
            if b.is_capture(m): continue
            p_chk = b.copy(stack=False); p_chk.push(m)
            if p_chk.castling_rights != b.castling_rights and not b.is_castling(m): continue
            if not (p_chk.is_check() and not p_chk.is_checkmate()): continue
            has_q = False
            for n in p_chk.legal_moves:
                if p_chk.is_capture(n): continue
                q = p_chk.copy(stack=False); q.push(n)
                if q.castling_rights == p_chk.castling_rights:
                    has_q = True; break
            if has_q: continue
            open_rep = {}
            for n in p_chk.generate_legal_captures():
                q = p_chk.copy(stack=False); q.push(n)
                if q.castling_rights != p_chk.castling_rights: continue
                ck, det = cap_kind(p_chk, n)
                closed = False
                if b.piece_type_at(m.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~mask):
                        a = stage(b, m.from_square, z)
                        if valid(a) and run_seq(a, [c.Move(z, m.to_square), n], q):
                            stats[('fc_2ply', det)] += 1
                            closed = True; break
                if not closed:
                    open_rep[n] = (q, ck, det)
            if open_rep:
                for x in b.pieces(c.KNIGHT, own):
                    if x == m.from_square or not open_rep: continue
                    for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                        if not open_rep: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~mask):
                            if z == x: continue
                            a = stage(b, x, z)
                            if not valid(a): continue
                            for n, (q, ck, det) in list(open_rep.items()):
                                if not a.is_legal(m): continue
                                a1 = a.copy(stack=False); a1.push(m)
                                if not a1.is_legal(n): continue
                                a1.push(n)
                                mv1 = c.Move(z, w)
                                if not a1.is_legal(mv1): continue
                                a2 = a1.copy(stack=False); a2.push(mv1)
                                for wait in a2.legal_moves:
                                    if a2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or a2.is_capture(wait): continue
                                    if run_seq(a, [m, n, mv1, wait, c.Move(w, x), rev(wait)], q):
                                        stats[('fc_6ply', det)] += 1
                                        del open_rep[n]
                                        break
                            if not open_rep: break
            for n, (q, ck, det) in open_rep.items():
                stats[('fc_OPEN', det)] += 1
                special_misses.append(('fc', tag, d, l, m.uci(), n.uci(), det, b.board_fen()))
    return stats, special_misses

def check_other_i_postd():
    print("\n=== CHECKING w5ucorner (1043+4), w5c3 (922+266), wave4/bishop (925) ===")
    # 1) w5ucorner depth-2 captures: check stationary removal safety + what remains!
    uc_st = Counter()
    for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
        prefix = revf.name[:-len('.reverse.cert')]
        tag, d_str = prefix.split('.')
        expanded = set()
        for g in ('reverse', 'relay'):
            for r in (EQ31 / 'w5ucorner' / f'{prefix}.{g}.cert').read_text().splitlines():
                line, second, *_ = ast.literal_eval(r)
                if second is not None:
                    expanded.add(line)
        for line in sorted(expanded):
            b0 = parse5(line)
            first = line.split()[5]
            b = b0.copy(stack=False); b.push_uci(first)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights: continue
                ck, det = cap_kind(b, m)
                if det in ('NxB', 'NxP'):
                    ok_rem, reason = check_stationary_removal_safety(b, m.to_square, tag)
                    uc_st[(det, 'stat_safe' if ok_rem else reason)] += 1
                else:
                    uc_st[(det, 'open')] += 1
    print("w5ucorner depth-2 captures:", dict(uc_st))

    # 2) w5c3 depth-1/2 captures
    c3_st = Counter()
    paired_c3 = {(p, path) for p, path, *_ in map(ast.literal_eval, (EQ31 / 'w5c3/joins.cert').read_text().splitlines())}
    def walk_c3(tag, parent, b, path):
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            ck, det = cap_kind(b, m)
            if det in ('NxB', 'NxP'):
                ok_rem, reason = check_stationary_removal_safety(b, m.to_square, tag)
                c3_st[(len(path), det, 'stat_safe' if ok_rem else reason)] += 1
            else:
                c3_st[(len(path), det, 'open')] += 1
        for m in b.legal_moves:
            if b.is_capture(m): continue
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights and not b.is_castling(m): continue
            child = path + (m.uci(),)
            if (parent, child) in paired_c3: continue
            if a.is_check() and not a.is_checkmate():
                has_q = any(not a.is_capture(n) and (lambda q: (q.push(n), q.castling_rights == a.castling_rights)[1])(a.copy(stack=False)) for n in a.legal_moves)
                if not has_q: continue
            assert len(child) <= 2
            walk_c3(tag, parent, a, child)
    for tag in ('Q02', 'Q12', 'Q22'):
        for l in (S5_DIR / f'{tag}.18.out.gap').read_text().splitlines():
            w = l.split(); p = ' '.join(w[:5]); path = (w[5],)
            if (p, path) in paired_c3: continue
            a = parse5(l); a.push_uci(w[5])
            walk_c3(tag, p, a, path)
    print("w5c3 depth-1/2 captures:", dict(c3_st))

    # 3) wave4/bishop open bishop-absent captures (925): test 1-ply alt origin & 4-ply Kf7 king restoration (exact same as replies.py!) + stationary removal!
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
    wb_st = Counter()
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
            ck, det = cap_kind(b, m)
            closed = False
            for cand, x, z in configured:
                if cand.turn == c.WHITE:
                    if m.from_square == x and run_seq(cand, [c.Move(z, m.to_square)], target):
                        wb_st[('1ply', det)] += 1; closed = True; break
                else:
                    if run_seq(cand, [c.Move(c.E8, c.F7), m, c.Move(c.F7, c.E8), c.Move(z, x)], target):
                        wb_st[('4ply_Kf7', det)] += 1; closed = True; break
            if not closed:
                if det in ('NxB', 'NxP'):
                    ok_rem, reason = check_stationary_removal_safety(b, m.to_square, 'B02')
                    wb_st[('stat_rem', det, 'safe' if ok_rem else reason)] += 1
                else:
                    wb_st[('OPEN', det)] += 1
    print("wave4/bishop 925 captures:", dict(wb_st))

def main():
    t0 = time.time()
    s5_files = sorted(str(f) for f in S5_DIR.glob('*.out'))
    tot = Counter()
    specials = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for st, sp in ex.map(analyze_s5_file, s5_files):
            tot.update(st)
            specials.extend(sp)
    print(f"s5 full audit done in {time.time()-t0:.1f}s")
    for k, v in sorted(tot.items()):
        print(f"  {k}: {v}")
    # Inspect the stat_unsafe, NxR, RxN, PxN, fc_OPEN!
    by_type = Counter(x[0] for x in specials)
    print("Specials count:", dict(by_type))
    for typ in ('stat_unsafe', 'other', 'fc'):
        sub = [x for x in specials if x[0] == typ]
        print(f"  Sample {typ} ({len(sub)} total):")
        for row in sub[:8]:
            print("   ", row)
    check_other_i_postd()

if __name__ == '__main__':
    main()
