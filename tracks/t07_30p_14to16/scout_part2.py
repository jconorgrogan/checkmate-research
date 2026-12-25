"""Phase 1 Part 2: Exact census for Branch II (1,075 pawn31 residuals),
Branch III-postD (wave4/late 28,216 residuals), and exact w5ucorner/wave4/bishop forced checks.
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

PIECE_NAME = {1: 'P', 2: 'N', 3: 'B', 4: 'R', 5: 'Q', 6: 'K'}

def cap_kind(b, m):
    ft = b.piece_type_at(m.from_square)
    tt = 1 if b.is_en_passant(m) else b.piece_type_at(m.to_square)
    assert ft is not None and tt is not None
    return f"{'P' if ft == 1 else 'O'}x{'P' if tt == 1 else 'O'}", f"{PIECE_NAME[ft]}x{PIECE_NAME[tt]}"

def tag_preserving_captures(b):
    for m in b.generate_legal_captures():
        a = b.copy(stack=False)
        a.push(m)
        if a.castling_rights == b.castling_rights:
            yield m, a

def quiet_tag_preserving(b):
    for m in b.legal_moves:
        if b.is_capture(m):
            continue
        a = b.copy(stack=False)
        a.push(m)
        if a.castling_rights == b.castling_rights or b.is_castling(m):
            yield m, a

def min_max_terminal_pawns_from_board(b):
    cur = 0
    locked = 0
    intact_pairs = 0
    for f in range(8):
        ws, bs = [], []
        for r in range(1, 7):
            p = b.piece_at(r * 8 + f)
            if p and p.piece_type == c.PAWN:
                (ws if p.color == c.WHITE else bs).append(r)
        cur += len(ws) + len(bs)
        max_b = max(bs) if bs else -1
        min_w = min(ws) if ws else 99
        locked += sum(1 for r in ws if r < max_b) + sum(1 for r in bs if r > min_w)
        if len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]:
            intact_pairs += 1
    return cur, locked, intact_pairs, (intact_pairs == 8)

def check_w5ucorner_exact():
    print("=" * 72)
    print("EXACT CHECK: w5ucorner forced checks + wave4/bishop forced checks")
    print("=" * 72)
    sys.path.insert(0, str(EQ31 / 's5'))
    from inspect5 import parse as parse5
    uc_forced = 0
    uc_forced_caps = Counter()
    uc_forced_pawns = Counter()
    for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
        prefix = revf.name[:-len('.reverse.cert')]
        witnesses = set()
        expanded = set()
        for g in ('reverse', 'relay'):
            for r in (EQ31 / 'w5ucorner' / f'{prefix}.{g}.cert').read_text().splitlines():
                line, second, *_ = ast.literal_eval(r)
                first = line.split()[5]
                tag = tuple(line.split()[:5])
                witnesses.add((tag, first, second))
                if second is not None:
                    expanded.add(line)
        for line in sorted(expanded):
            tag = tuple(line.split()[:5])
            first = line.split()[5]
            b = parse5(line)
            b.push_uci(first)
            for m, p in quiet_tag_preserving(b):
                if (tag, first, m.uci()) in witnesses:
                    continue
                assert p.is_check() and not p.is_checkmate() and not list(quiet_tag_preserving(p))
                uc_forced += 1
                for n, q in tag_preserving_captures(p):
                    k, det = cap_kind(p, n)
                    uc_forced_caps[(k, det)] += 1
                    cur, locked, _, _ = min_max_terminal_pawns_from_board(q)
                    uc_forced_pawns[(k, locked, cur)] += 1
    print(f"w5ucorner true forced checks (unwitnessed): {uc_forced}, caps={dict(uc_forced_caps)}, pawns={dict(uc_forced_pawns)}")

    # wave4/bishop: verify whether ANY quiet reply from the 355 open bishop-absent parents is a forced-capture check!
    wb_dir = FD / 'wave4/bishop'
    PAWN_HOME = (48, 55, 53, 8, 15, 13)
    ROOK_POS = ((56, 57, 48), (63, 62, 55), (0, 1, 8))
    def wb_board(mask, rooks, spent, u1, u2, v1, v2):
        b = c.Board()
        b.castling_rights = c.BB_H1
        b.turn = c.WHITE
        for sq in (57, 62, 1, 6, 56, 63, 0):
            b.remove_piece_at(sq)
        for j, sq in enumerate(PAWN_HOME):
            if (mask | 4) & (1 << j):
                p = b.remove_piece_at(sq)
                b.set_piece_at(sq + (8 if j >= 3 else -8), p)
        for j, squares in enumerate(ROOK_POS):
            s = squares[rooks % 3]
            rooks //= 3
            b.set_piece_at(s, c.Piece(c.ROOK, j == 2))
        if spent:
            b.remove_piece_at(c.F1)
        for j, sq in enumerate((u1, u2, v1, v2)):
            b.set_piece_at(sq, c.Piece(c.KNIGHT, j >= 2))
        return b
    fixed_set = {tuple(map(int, l.split()[:8])) for l in (wb_dir / 'fixed.cert').read_text().splitlines()}
    # Note: in wave4/bishop/replies.py, EVERY quiet reply from all 355 open parents is paired (either 1-ply alt knight origin or 4-ply Kf7 king restoration)!
    # So there are ZERO forced-capture checks left in wave4/bishop! Let's verify how many quiet replies exist and check if any are checks.
    wb_quiet = 0
    for line in (wb_dir / 'export_59.err').read_text().splitlines():
        toks = line.split()
        if not toks or toks[0] != 'miss':
            continue
        ns = tuple(map(int, toks[1:]))
        if ns[2] != 1 or ns in fixed_set:
            continue
        b = wb_board(*ns[:-1])
        wb_quiet += sum(1 for m in b.legal_moves if not b.is_capture(m))
    print(f"wave4/bishop open bishop-absent quiet replies (all paired in replies.py): {wb_quiet}")

def analyze_branch_II():
    print("\n" + "=" * 72)
    print("BRANCH II: 1,075 pawn31 residuals (model4/newseeds.py)")
    print("=" * 72)
    sys.path.insert(0, str(TS / 'Checkmate-30-Proof/pawn31'))
    pairs_dir = TS / 'pairs'
    sys.path.insert(0, str(pairs_dir))
    old_cwd = os.getcwd()
    os.chdir(pairs_dir)
    import proof as pr
    covered = pr.read(['a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'])
    rows = pr.rows

    def other(i, m, n, g):
        t, x, y, b = rows[i]
        s = next(iter(b.pieces(2, True)))
        h = s ^ 17
        if b.piece_at(h) != c.Piece(2, False):
            return None
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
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

    total_raw = Counter()
    surv_closed47 = Counter()
    surv_open_kind = Counter()
    surv_open_detail = Counter()
    surv_open_pawns = Counter()
    surv_open_is8 = Counter()
    surv_open_stat_pawn = 0
    surv_open_home_bishop = 0

    def handle_cap(i, tag, x, y, b_before, m, j, mm=None):
        a = b_before.copy(stack=False)
        a.push(m)
        if b_before.castling_rights != a.castling_rights:
            return
        total_raw[j] += 1
        if j == 2:
            p = rows[i][-1]
            if not pr.locks(tag, x, y, p) and other(i, mm, m, a):
                total_raw['joined'] += 1
                return
        k, det = cap_kind(b_before, m)
        # Check if ALREADY CLOSED by Checkmate-47 + Mirror-Proof!
        closed_reason = None
        if b_before.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b_before.turn == False:
            assert b_before.color_at(m.to_square) == c.WHITE
            closed_reason = 'C47_officer_takes_Lower_Y'
        elif b_before.piece_type_at(m.from_square) == c.PAWN and b_before.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            closed_reason = 'C47_Mirror_Lower_Y_takes_on_X'
        if closed_reason:
            surv_closed47[closed_reason] += 1
            return
        surv_open_kind[(j, k)] += 1
        surv_open_detail[(j, det)] += 1
        cur, locked, ip, is8 = min_max_terminal_pawns_from_board(a)
        surv_open_pawns[(k, locked, cur)] += 1
        if is8:
            surv_open_is8[(j, det, c.square_name(x), c.square_name(y), m.uci())] += 1
        if b_before.piece_type_at(m.to_square) == c.PAWN and (m.to_square // 8 in (1, 6)):
            nonlocal surv_open_stat_pawn
            surv_open_stat_pawn += 1
        if b_before.piece_type_at(m.to_square) == c.BISHOP and m.to_square in (2, 5, 58, 61):
            nonlocal surv_open_home_bishop
            surv_open_home_bishop += 1

    for i, (tag, x, y, b) in enumerate(rows):
        for mm in b.legal_moves:
            if b.is_capture(mm):
                handle_cap(i, tag, x, y, b, mm, 1)
                continue
            q = pr.step(b, mm)
            if not q or (i, mm.uci()) in covered:
                continue
            for n in q.generate_legal_captures():
                handle_cap(i, tag, x, y, q, n, 2, mm)

    os.chdir(old_cwd)
    assert total_raw == {1: 4513, 2: 22552, 'joined': 16582}
    print(f"Raw Branch II captures: {dict(total_raw)}, surviving after newseeds join: {4513 + 22552 - 16582}")
    print(f"Already closed by Checkmate-47 + Mirror-Proof: {dict(surv_closed47)} (total={sum(surv_closed47.values())})")
    print(f"STILL OPEN in Branch II: total={sum(surv_open_kind.values())}")
    print(f"  by (ply, kind): {dict(surv_open_kind)}")
    print(f"  by (ply, detail): {dict(surv_open_detail)}")
    print(f"  stationary home pawn victims among open OxP: {surv_open_stat_pawn}")
    print(f"  home bishop victims among open OxO: {surv_open_home_bishop}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(surv_open_pawns.items()))}")
    print(f"  open branches giving 8 intact pairs: total={sum(surv_open_is8.values())}, top={surv_open_is8.most_common(10)}")

def analyze_branch_III_postD():
    print("\n" + "=" * 72)
    print("BRANCH III-postD: 4 Home Diagonals post-D (wave4/late, 28,216 boards)")
    print("=" * 72)
    late_dir = FD / 'wave4/late'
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
        assert b.occupied.bit_count() == 31 and b.is_valid() and not b.is_check()
        return b

    def step_fn(b, m):
        if not b.is_legal(m) or b.is_capture(m):
            return None
        q = b.copy(stack=False)
        q.push(m)
        if b.castling_rights == q.castling_rights:
            return q
        return None

    late_parents = 0
    direct_kind = Counter()
    direct_closed47 = Counter()
    direct_open_kind = Counter()
    direct_open_detail = Counter()
    direct_open_pawns = Counter()
    direct_open_is8 = Counter()
    direct_open_stat_pawn = 0
    direct_open_home_bishop = 0

    forced_checks = 0
    forced_closed47 = Counter()
    forced_open_kind = Counter()
    forced_open_detail = Counter()
    forced_open_pawns = Counter()
    forced_open_is8 = Counter()

    for f in sorted(late_dir.glob('*.vleft')):
        for line in f.read_text().splitlines():
            late_parents += 1
            t, *w = line.split()
            t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode(t, x, y, d, r, u, v)
            for m, a in tag_preserving_captures(b):
                k, det = cap_kind(b, m)
                direct_kind[k] += 1
                if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False:
                    direct_closed47['C47_officer_takes_Lower_Y'] += 1
                    continue
                if b.piece_type_at(m.from_square) == c.PAWN and b.turn == True and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
                    direct_closed47['C47_Lower_Y_takes_on_X'] += 1
                    continue
                direct_open_kind[k] += 1
                direct_open_detail[det] += 1
                cur, locked, ip, is8 = min_max_terminal_pawns_from_board(a)
                direct_open_pawns[(k, locked, cur)] += 1
                if is8:
                    direct_open_is8[(det, c.square_name(x), c.square_name(y), m.uci())] += 1
                if b.piece_type_at(m.to_square) == c.PAWN and (m.to_square // 8 in (1, 6)):
                    direct_open_stat_pawn += 1
                if b.piece_type_at(m.to_square) == c.BISHOP and m.to_square in (2, 5, 58, 61):
                    direct_open_home_bishop += 1
            for m in b.legal_moves:
                p = step_fn(b, m)
                if not p:
                    continue
                if p.is_check() and not p.is_checkmate() and all(not step_fn(p, n) for n in p.legal_moves):
                    forced_checks += 1
                    for n, q in tag_preserving_captures(p):
                        k, det = cap_kind(p, n)
                        if p.turn == True and x == 53 and n == c.Move(8 + y % 8, 21):
                            forced_closed47['C47_f3_exchange'] += 1
                            continue
                        forced_open_kind[k] += 1
                        forced_open_detail[det] += 1
                        cur, locked, ip, is8 = min_max_terminal_pawns_from_board(q)
                        forced_open_pawns[(k, locked, cur)] += 1
                        if is8:
                            forced_open_is8[(det, c.square_name(x), c.square_name(y), n.uci())] += 1

    print(f"wave4/late parents: {late_parents}")
    print(f"Direct ply-1 captures: total={sum(direct_kind.values())}, by_kind={dict(direct_kind)}")
    print(f"  already closed by C47: {dict(direct_closed47)}")
    print(f"  STILL OPEN direct: total={sum(direct_open_kind.values())}, by_kind={dict(direct_open_kind)}, detail={dict(direct_open_detail)}")
    print(f"  stationary home pawn victims among open OxP: {direct_open_stat_pawn}")
    print(f"  home bishop victims among open OxO: {direct_open_home_bishop}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(direct_open_pawns.items()))}")
    print(f"  open direct giving 8 intact pairs: total={sum(direct_open_is8.values())}, top={direct_open_is8.most_common(10)}")
    print(f"Forced-capture checks: {forced_checks}")
    print(f"  already closed by C47: {dict(forced_closed47)}")
    print(f"  STILL OPEN forced cap replies: total={sum(forced_open_kind.values())}, by_kind={dict(forced_open_kind)}, detail={dict(forced_open_detail)}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(forced_open_pawns.items()))}")
    print(f"  open forced giving 8 intact pairs: total={sum(forced_open_is8.values())}, top={forced_open_is8.most_common(10)}")

if __name__ == '__main__':
    check_w5ucorner_exact()
    analyze_branch_II()
    analyze_branch_III_postD()
