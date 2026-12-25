"""Phase 1 Reconnaissance: Exact census of ALL 30-piece Capture-2 interruptions
across Branch I-postD (Checkmate-31-Equality + wave4/bishop),
Branch II (1,075 pawn31 residuals / model4/newseeds),
and Branch III-postD (wave4/late 28,216 residuals).

Runs with assert __debug__ and verifies every position from python-chess.
"""
import os
import sys
import ast
from pathlib import Path
from collections import Counter, defaultdict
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
    fcat = 'P' if ft == 1 else 'O'
    tcat = 'P' if tt == 1 else 'O'
    return f'{fcat}x{tcat}', f'{PIECE_NAME[ft]}x{PIECE_NAME[tt]}'

def tag_preserving_captures(b):
    """Yield (move, child) for all legal captures that preserve reserved castling rights."""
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
    """Compute (cur_pawns, min_locked_pawns, n_intact_pairs, is_8_pairs) after 2 captures (no more captures allowed!).
    With 0 captures remaining, on each file any pawn between the lowest White pawn and highest Black pawn
    (inclusive) is permanently blocked and cannot promote. Wait: even more generally,
    on a file with BOTH colors present:
      - lowest White pawn (rank w_min) blocks every Black pawn above it, wait:
        White pawns move UP (increasing rank), Black pawns move DOWN (decreasing rank).
      - A White pawn on rank r can promote iff there is NO Black pawn on rank > r on the same file.
      - A Black pawn on rank r can promote iff there is NO White pawn on rank < r on the same file.
      - Note: with no more captures, pawns NEVER change files!
      - So a pawn is LOCKED (cannot promote) iff an opposing pawn blocks it ahead on the SAME file!
      - Wait: check if a pawn of the same color can block it? No, the front same-color pawn can promote first,
        clearing the way! ONLY an opposing pawn ahead on the same file permanently locks a pawn!
      - Wait: let's double check! Suppose file has W on rank 2, W on rank 3, B on rank 6.
        Both W pawns have B on rank 6 ahead -> BOTH W are locked!
        B on rank 6 has W below -> B is locked!
        So ALL pawns in [lowest_W .. highest_B] are locked!
        Wait: what if W is on rank 5, B is on rank 3 (passed each other)?
        W has NO B above it -> W CAN promote!
        B has NO W below it -> B CAN promote!
        That's why the exact locked condition is:
          W pawn at rank r is locked iff exists B pawn at rank > r on same file.
          B pawn at rank r is locked iff exists W pawn at rank < r on same file.
    """
    cur = 0
    locked = 0
    intact_pairs = 0
    file_counts = []
    for f in range(8):
        ws = []
        bs = []
        for r in range(1, 7):
            sq = r * 8 + f
            p = b.piece_at(sq)
            if p and p.piece_type == c.PAWN:
                if p.color == c.WHITE:
                    ws.append(r)
                else:
                    bs.append(r)
        cur += len(ws) + len(bs)
        file_counts.append((len(ws), len(bs)))
        max_b = max(bs) if bs else -1
        min_w = min(ws) if ws else 99
        for r in ws:
            if r < max_b:
                locked += 1
        for r in bs:
            if r > min_w:
                locked += 1
        if len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]:
            intact_pairs += 1
    return cur, locked, intact_pairs, (intact_pairs == 8)

def analyze_branch_I_postD():
    print("=" * 72)
    print("BRANCH I-postD: Checkmate-31-Equality (s5 + w5c3 + w5ucorner) + wave4/bishop")
    print("=" * 72)
    sys.path.insert(0, str(EQ31 / 's5'))
    from inspect5 import parse as parse5

    # 1) s5/*.out (60,683 positions)
    s5_dir = EQ31 / 's5'
    s5_direct = Counter()
    s5_direct_detail = Counter()
    s5_direct_pawns = Counter()
    s5_forced_checks = 0
    s5_forced_cap_replies = Counter()
    s5_forced_detail = Counter()
    s5_forced_pawns = Counter()
    s5_total_parents = 0
    s5_direct_stationary_pawn = 0
    s5_direct_home_bishop = 0
    s5_direct_by_tag = Counter()

    for f in sorted(s5_dir.glob('*.out')):
        tag = f.name.split('.')[0]
        d = int(f.name.split('.')[1])
        for line in f.read_text().splitlines():
            s5_total_parents += 1
            b = parse5(line)
            # Direct captures at ply 1
            for m, a in tag_preserving_captures(b):
                k, det = cap_kind(b, m)
                s5_direct[k] += 1
                s5_direct_detail[det] += 1
                s5_direct_by_tag[(tag[0], k)] += 1
                cur, locked, ip, is8 = min_max_terminal_pawns_from_board(a)
                s5_direct_pawns[(k, locked, cur)] += 1
                # Check if victim is stationary home pawn
                tt = b.piece_type_at(m.to_square)
                if tt == c.PAWN and (m.to_square // 8 in (1, 6)):
                    # Check if this pawn is NOT the D-pushed pawn (it's on home rank so it can't be D!)
                    s5_direct_stationary_pawn += 1
                if tt == c.BISHOP and m.to_square in (2, 5, 58, 61):
                    s5_direct_home_bishop += 1
            # Forced-capture quiet checks from b (same condition as routes.py lines 26-35)
            for m, p in quiet_tag_preserving(b):
                if p.is_check() and not p.is_checkmate():
                    # Check if ANY quiet tag-preserving reply exists
                    has_quiet = False
                    for n in p.legal_moves:
                        if p.is_capture(n):
                            continue
                        q = p.copy(stack=False)
                        q.push(n)
                        if q.castling_rights == p.castling_rights:
                            has_quiet = True
                            break
                    if not has_quiet:
                        s5_forced_checks += 1
                        for n, q in tag_preserving_captures(p):
                            k, det = cap_kind(p, n)
                            s5_forced_cap_replies[k] += 1
                            s5_forced_detail[det] += 1
                            cur, locked, ip, is8 = min_max_terminal_pawns_from_board(q)
                            s5_forced_pawns[(k, locked, cur)] += 1

    print(f"s5 parents: {s5_total_parents}")
    print(f"s5 ply-1 direct captures: total={sum(s5_direct.values())}, by_kind={dict(s5_direct)}")
    print(f"  detail={dict(s5_direct_detail)}")
    print(f"  by (Q/B, kind)={dict(s5_direct_by_tag)}")
    print(f"  stationary home pawn victims among OxP: {s5_direct_stationary_pawn}")
    print(f"  home bishop victims among OxO: {s5_direct_home_bishop}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(s5_direct_pawns.items()))}")
    print(f"s5 forced-capture checks: {s5_forced_checks}, capture replies={sum(s5_forced_cap_replies.values())}")
    print(f"  by_kind={dict(s5_forced_cap_replies)}, detail={dict(s5_forced_detail)}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(s5_forced_pawns.items()))}")

    # 2) w5ucorner depth-2 nodes (288 expanded first-ply quiet nodes) + forced second checks
    uc_nodes = 0
    uc_caps = Counter()
    uc_detail = Counter()
    uc_pawns = Counter()
    uc_forced = 0
    uc_forced_caps = Counter()
    for revf in sorted((EQ31 / 'w5ucorner').glob('*.reverse.cert')):
        prefix = revf.name[:-len('.reverse.cert')]
        lines = []
        for g in ('reverse', 'relay'):
            lines.extend(ast.literal_eval(r) for r in (EQ31 / 'w5ucorner' / f'{prefix}.{g}.cert').read_text().splitlines())
        expanded = sorted(set(l for l, second, *_ in lines if second is not None))
        for l in expanded:
            uc_nodes += 1
            b = parse5(l)
            b.push_uci(l.split()[5])
            for m, a in tag_preserving_captures(b):
                k, det = cap_kind(b, m)
                uc_caps[k] += 1
                uc_detail[det] += 1
                cur, locked, _, _ = min_max_terminal_pawns_from_board(a)
                uc_pawns[(k, locked, cur)] += 1
            for m, p in quiet_tag_preserving(b):
                if p.is_check() and not p.is_checkmate() and not list(quiet_tag_preserving(p)):
                    uc_forced += 1
                    for n, q in tag_preserving_captures(p):
                        k, det = cap_kind(p, n)
                        uc_forced_caps[k] += 1
    print(f"w5ucorner depth-2 nodes: {uc_nodes}, captures={sum(uc_caps.values())}, by_kind={dict(uc_caps)}, detail={dict(uc_detail)}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(uc_pawns.items()))}")
    print(f"  forced checks at depth-2: {uc_forced}, cap replies={dict(uc_forced_caps)}")

    # 3) w5c3 depth-2 (115) & depth-3 (230) nodes + forced checks (90 + 316)
    paired_c3 = {(p, path) for p, path, *_ in map(ast.literal_eval, (EQ31 / 'w5c3/joins.cert').read_text().splitlines())}
    c3_nodes = Counter()
    c3_caps = Counter()
    c3_detail = Counter()
    c3_pawns = Counter()
    c3_forced = Counter()
    c3_forced_caps = Counter()
    def walk_c3(parent, b, path):
        c3_nodes[len(path)] += 1
        for m, a in tag_preserving_captures(b):
            k, det = cap_kind(b, m)
            c3_caps[(len(path), k)] += 1
            c3_detail[det] += 1
            cur, locked, _, _ = min_max_terminal_pawns_from_board(a)
            c3_pawns[(k, locked, cur)] += 1
        for m, a in quiet_tag_preserving(b):
            child = path + (m.uci(),)
            if (parent, child) in paired_c3:
                continue
            if a.is_check() and not a.is_checkmate() and not list(quiet_tag_preserving(a)):
                c3_forced[len(path)] += 1
                for n, q in tag_preserving_captures(a):
                    k, det = cap_kind(a, n)
                    c3_forced_caps[(len(path), k)] += 1
                continue
            assert len(child) <= 2
            walk_c3(parent, a, child)
    for tag in ('Q02', 'Q12', 'Q22'):
        for l in (s5_dir / f'{tag}.18.out.gap').read_text().splitlines():
            w = l.split()
            p = ' '.join(w[:5])
            path = (w[5],)
            if (p, path) in paired_c3:
                continue
            a = parse5(l)
            a.push_uci(w[5])
            walk_c3(p, a, path)
    print(f"w5c3 expanded nodes by depth: {dict(c3_nodes)}")
    print(f"  captures by (depth, kind): {dict(c3_caps)}, total={sum(c3_caps.values())}, detail={dict(c3_detail)}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(c3_pawns.items()))}")
    print(f"  forced checks by depth: {dict(c3_forced)}, cap replies={dict(c3_forced_caps)}")

    # 4) wave4/bishop export_59.err (B02 f7-f6, 370 bishop-absent residuals)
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
        assert b.is_valid()
        return b
    fixed_set = set()
    for line in (wb_dir / 'fixed.cert').read_text().splitlines():
        fixed_set.add(tuple(map(int, line.split()[:8])))
    wb_parents = Counter()
    wb_caps = Counter()
    wb_detail = Counter()
    wb_pawns = Counter()
    for line in (wb_dir / 'export_59.err').read_text().splitlines():
        toks = line.split()
        if not toks or toks[0] != 'miss':
            continue
        ns = tuple(map(int, toks[1:]))
        spent = ns[2]
        if ns in fixed_set:
            wb_parents[('fixed', spent)] += 1
            continue
        wb_parents[('open', spent)] += 1
        if spent != 1:
            continue # spent==1 is bishop absent (31 pieces); spent==0 is 32 pieces (covered by 32-man straight boundary!)
        b = wb_board(*ns[:-1])
        for m, a in tag_preserving_captures(b):
            k, det = cap_kind(b, m)
            wb_caps[k] += 1
            wb_detail[det] += 1
            cur, locked, _, _ = min_max_terminal_pawns_from_board(a)
            wb_pawns[(k, locked, cur)] += 1
    print(f"wave4/bishop parents: {dict(wb_parents)}")
    print(f"  bishop-absent (31-man) direct captures: total={sum(wb_caps.values())}, by_kind={dict(wb_caps)}, detail={dict(wb_detail)}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(wb_pawns.items()))}")

def analyze_branch_II():
    print("\n" + "=" * 72)
    print("BRANCH II: 1,075 pawn31 residuals (model4/newseeds.py)")
    print("=" * 72)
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
    surv_kind = Counter()
    surv_detail = Counter()
    surv_closed47 = Counter()
    surv_open_kind = Counter()
    surv_open_detail = Counter()
    surv_open_pawns = Counter()
    surv_open_is8 = Counter()
    surv_open_stationary_pawn = 0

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
        surv_kind[(j, k)] += 1
        surv_detail[(j, det)] += 1
        # Check if ALREADY CLOSED by Checkmate-47 + Mirror-Proof!
        # In Checkmate-47 (scan.py types()):
        #   1) b_before.turn == False (Upper) and victim is pawn on file y (i.e. Lower Y-pawn!)
        #      Wait: verify whether victim is Lower Y-pawn (white pawn on file y)!
        #   2) b_before.turn == True (Lower) and capturer is pawn on file y capturing onto file x!
        closed_reason = None
        if b_before.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b_before.turn == False:
            # Verify it's actually a WHITE pawn (Lower Y-pawn)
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
            surv_open_is8[(j, det)] += 1
        if b_before.piece_type_at(m.to_square) == c.PAWN and (m.to_square // 8 in (1, 6)):
            nonlocal surv_open_stationary_pawn
            surv_open_stationary_pawn += 1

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
    print(f"  stationary home pawn victims among open OxP: {surv_open_stationary_pawn}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(surv_open_pawns.items()))}")
    print(f"  open branches giving 8 intact pairs (16p on original files): {dict(surv_open_is8)}")

def analyze_branch_III_postD():
    print("\n" + "=" * 72)
    print("BRANCH III-postD: 4 Home Diagonals post-D (wave4/late, 28,216 boards)")
    print("=" * 72)
    late_dir = FD / 'wave4/late'
    sys.path.insert(0, str(late_dir))
    ns = {}
    exec((late_dir / 'runner.py').read_text().split('def key')[0], ns)
    dcd = ns['decode']
    step_fn = ns['step']

    late_parents = 0
    direct_kind = Counter()
    direct_detail = Counter()
    direct_closed47 = Counter()
    direct_open_kind = Counter()
    direct_open_detail = Counter()
    direct_open_pawns = Counter()
    direct_open_is8 = Counter()
    direct_open_stat_pawn = 0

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
            b = dcd(t, x, y, d, r, u, v)
            assert not b.is_check()
            # Direct ply-1 captures
            for m, a in tag_preserving_captures(b):
                k, det = cap_kind(b, m)
                direct_kind[k] += 1
                direct_detail[det] += 1
                # Already closed by Checkmate-47?
                # Upper taking Lower Y-pawn (note verify6.py checks ALL captures with types=='officer'!)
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
                    direct_open_is8[det] += 1
                if b.piece_type_at(m.to_square) == c.PAWN and (m.to_square // 8 in (1, 6)):
                    direct_open_stat_pawn += 1
            # Forced-capture knight checks (exact logic from wave4/late/audit.py)
            for m in b.legal_moves:
                p = step_fn(b, m)
                if not p:
                    continue
                if p.is_check() and not p.is_checkmate() and all(not step_fn(p, n) for n in p.legal_moves):
                    forced_checks += 1
                    for n, q in tag_preserving_captures(p):
                        k, det = cap_kind(p, n)
                        # Check if C47 already closed this (Lower Y takes checking knight on f3 when x==53, verify6.py lines 78-94!)
                        if p.turn == True and x == 53 and n == c.Move(8 + y % 8, 21):
                            forced_closed47['C47_f3_exchange'] += 1
                            continue
                        forced_open_kind[k] += 1
                        forced_open_detail[det] += 1
                        cur, locked, ip, is8 = min_max_terminal_pawns_from_board(q)
                        forced_open_pawns[(k, locked, cur)] += 1
                        if is8:
                            forced_open_is8[det] += 1

    print(f"wave4/late parents: {late_parents}")
    print(f"Direct ply-1 captures: total={sum(direct_kind.values())}, by_kind={dict(direct_kind)}, detail={dict(direct_detail)}")
    print(f"  already closed by C47: {dict(direct_closed47)}")
    print(f"  STILL OPEN direct: total={sum(direct_open_kind.values())}, by_kind={dict(direct_open_kind)}, detail={dict(direct_open_detail)}")
    print(f"  stationary home pawn victims among open OxP: {direct_open_stat_pawn}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(direct_open_pawns.items()))}")
    print(f"  open direct giving 8 intact pairs: {dict(direct_open_is8)}")
    print(f"Forced-capture checks: {forced_checks}")
    print(f"  already closed by C47: {dict(forced_closed47)}")
    print(f"  STILL OPEN forced cap replies: total={sum(forced_open_kind.values())}, by_kind={dict(forced_open_kind)}, detail={dict(forced_open_detail)}")
    print(f"  (kind, min_pawns, max_pawns): {dict(sorted(forced_open_pawns.items()))}")
    print(f"  open forced giving 8 intact pairs: {dict(forced_open_is8)}")

if __name__ == '__main__':
    analyze_branch_I_postD()
    analyze_branch_II()
    analyze_branch_III_postD()
