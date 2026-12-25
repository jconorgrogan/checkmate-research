from pathlib import Path
from collections import Counter
import chess as c
from solve_forced13 import (
    LATE_DIR, WORK, decode_late, step_quiet, paired13, run, min_blocked_pawns, reservation, key
)

assert __debug__

FILTER_LOG = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31/filter.log')
FULL_LOG = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31/full.log')

# Exact 1,075 residuals of pawn31 (not even conservative, exact key!)
# Actually let's check BOTH exact 1,075 AND conservative holes!
pawn31_families = {tuple(l.split()[:3]) for l in FULL_LOG.read_text().splitlines()}
assert len(pawn31_families) == 138
pawn31_bad = set()
for line in FILTER_LOG.read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = c.Board(fen + ' w - - 0 1')
    b.castling_rights = reservation(t)
    pawn31_bad.add((t, c.parse_square(x), c.parse_square(y), b.board_fen(), b.turn, b.castling_rights))
assert len(pawn31_bad) == 1075

def is_pawn31_paired(t, B, Z, m_board):
    """Check if m_board (Upper to move, immediately after Lower B x Z, BEFORE Upper X x Y)
    is paired in the mirrored pawn31 table (tag[::-1], B^56, Z^56)."""
    assert not m_board.turn
    if not m_board.is_valid() or m_board.is_check():
        return False
    if m_board.piece_at(B):
        return False
    # Check all non-pawn, non-knight, non-rook pieces are home
    if m_board.kings != (c.BB_E1 | c.BB_E8): return False
    if m_board.queens != (c.BB_D1 | c.BB_D8): return False
    if m_board.bishops != (c.BB_C1 | c.BB_F1 | c.BB_C8 | c.BB_F8): return False
    # Check mirrored board against pawn31
    mb = m_board.mirror()
    rt = t[::-1]
    bx = B ^ 56
    bz = Z ^ 56
    assert (rt, str(bx % 8), str(bz)) in pawn31_families
    assert mb.turn == True
    assert mb.castling_rights == reservation(rt)
    # Check rook/pawn geometry matches pawn31 domain (restricted opening after bx -> bz)
    # Specifically: pawns only on home, or a/h single step, or reserved f single step, plus bx -> bz
    for j, h in enumerate([56, 63, 0, 7]):
        # Rook must be on h, h^1, or (if pawn stepped and not reserved) h^8
        has_r_h = bool(mb.rooks & (1 << h))
        has_r_n = bool(mb.rooks & (1 << (h ^ 1)))
        has_r_p = bool(mb.rooks & (1 << (h ^ 8)))
        if (has_r_h + has_r_n + has_r_p) != 1:
            return False
        if int(rt[j // 2]) == 1 + j % 2 and not has_r_h:
            return False
        if has_r_p and not (mb.pawns & (1 << (h ^ 16))):
            return False
    # Verify exact pawn set in mb matches pawn31
    p_expect = c.BB_RANK_2 | c.BB_RANK_7
    p_expect ^= (1 << bx)
    p_expect |= (1 << bz)
    for sq in [48, 55, 8, 15]:
        if sq != bx and not (mb.pawns & (1 << sq)):
            if not (mb.pawns & (1 << (sq ^ 24))):
                return False
            p_expect ^= (1 << sq) | (1 << (sq ^ 24))
    for j, sq in enumerate([53, 13]):
        if sq != bx and not (mb.pawns & (1 << sq)):
            if rt[j] == '0' or not (mb.pawns & (1 << (sq ^ 24))):
                return False
            p_expect ^= (1 << sq) | (1 << (sq ^ 24))
    if mb.pawns != p_expect:
        return False
    return (rt, bx, bz, mb.board_fen(), mb.turn, mb.castling_rights) not in pawn31_bad

def rev(m):
    return c.Move(m.to_square, m.from_square)

def extra_f4_all(t, x, y, B, Z, a):
    """Try 4-ply, 7-ply (from bigger13), and 6-ply h8-escape (from pawn31)."""
    orig, = a.pieces(2, False)
    # 1. Try 4-ply and 7-ply from bigger13
    for p in c.scan_forward(c.BB_KNIGHT_ATTACKS[orig] & ~a.occupied):
        if p == 13: continue
        for q in c.scan_forward(c.BB_KNIGHT_ATTACKS[p] & ~a.occupied):
            if q == 13: continue
            pre = a.copy(stack=False)
            pre.set_piece_at(q, pre.remove_piece_at(orig))
            pre.set_piece_at(13, pre.remove_piece_at(29))
            if pre.is_valid() and not pre.is_check() and paired13(t, x, y, B, Z, pre):
                seq = [c.Move(q, p), c.Move(21, 29), c.Move(p, orig), c.Move(13, 21)]
                if run(pre, seq, a):
                    return ('bigger13_4', pre, seq)
    for p in c.scan_forward(c.BB_KNIGHT_ATTACKS[orig] & ~a.occupied):
        if p == 13: continue
        for q in c.scan_forward(c.BB_KNIGHT_ATTACKS[p] & ~a.occupied):
            if q == 13: continue
            pre = a.copy(stack=False)
            pre.set_piece_at(q, pre.remove_piece_at(orig))
            pre.set_piece_at(13, pre.remove_piece_at(29))
            pre.turn = True
            for wait in list(pre.legal_moves):
                if pre.is_capture(wait) or pre.piece_type_at(wait.from_square) not in (2, 3, 4, 5):
                    continue
                for h in c.scan_forward(c.BB_KNIGHT_ATTACKS[q] & ~pre.occupied):
                    s = pre.copy(stack=False)
                    s.set_piece_at(h, s.remove_piece_at(q))
                    if not (s.is_valid() and not s.is_check() and paired13(t, x, y, B, Z, s)):
                        continue
                    seq = [wait, c.Move(h, q), c.Move(21, 29), c.Move(q, p), c.Move(13, 21), c.Move(p, orig), rev(wait)]
                    if run(s, seq, a):
                        return ('bigger13_7', s, seq)
    # 2. Try 6-ply from pawn31 (h7xg6 delayed until after Ng6-h8 and f3-f4!)
    # [N(z1)->y, f3-f4, N(y)->orig, N(z2)->y, x->y, f2-f3]
    if c.BB_KNIGHT_ATTACKS[orig] & (1 << y):
        # Undo f2-f3 and f3-f4 (so f4->f2, f3 stays on f3), undo x->y (y->x),
        # remove orig knight to z1 (jump from y), add victim Lower knight at z2 (jump from y)
        base = a.copy(stack=False)
        base.set_piece_at(13, base.remove_piece_at(29)) # f4 back to f2
        base.set_piece_at(x, base.remove_piece_at(y))   # y pawn back to x
        base.remove_piece_at(orig)
        for z1 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
            if z1 == B or z1 == 29: continue
            for z2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                if z2 == z1 or z2 == B or z2 == 29: continue
                m_board = base.copy(stack=False)
                m_board.set_piece_at(z1, c.Piece(2, False))
                m_board.set_piece_at(z2, c.Piece(2, True))
                m_board.turn = False
                if not is_pawn31_paired(t, B, Z, m_board):
                    continue
                seq = [c.Move(z1, y), c.Move(21, 29), c.Move(y, orig), c.Move(z2, y), c.Move(x, y), c.Move(13, 21)]
                if run(m_board, seq, a):
                    return ('pawn31_6', m_board, seq)
    return None

def try_unreachable_pawn31(t, x, y, B, Z, d, a):
    """For the 46 non-f4 unreachable h8-knight cases, can pawn31 + 4-ply close even them?
    [N(z1)->y, D, N(y)->orig? Wait: D is 1 ply, N(y)->orig, N(z2)->y, x->y = 5 plies? No:
    M (Upper to move): [N(z1)->y, wait/D?, ...] -> 4 plies: [N(y)->orig, N(z2)->y, x->y, D]?!"""
    orig, = a.pieces(2, False)
    if not (c.BB_KNIGHT_ATTACKS[orig] & (1 << y)):
        return None
    for dest in (8 + d % 8, 16 + d % 8):
        if dest == d or a.piece_at(dest): continue
        if dest >= 16 and (d % 8 not in (0, 7) and not (d % 8 == 5 and t[1] != '0')): continue
        base = a.copy(stack=False)
        base.set_piece_at(dest, base.remove_piece_at(d))
        base.set_piece_at(x, base.remove_piece_at(y))
        base.remove_piece_at(orig)
        if base.piece_at(y): continue
        # 4-ply from M (Upper to move, Upper knight on y, Lower knight on z2):
        # [N(y)->orig, N(z2)->y, x->y, dest->d]
        for z2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
            if z2 == B or z2 == d: continue
            m_board = base.copy(stack=False)
            m_board.set_piece_at(y, c.Piece(2, False))
            m_board.set_piece_at(z2, c.Piece(2, True))
            m_board.turn = False
            if not is_pawn31_paired(t, B, Z, m_board):
                continue
            seq = [c.Move(y, orig), c.Move(z2, y), c.Move(x, y), c.Move(dest, d)]
            if run(m_board, seq, a):
                return ('pawn31_4', m_board, seq)
    return None

def main():
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    stats = Counter()
    still_open = []
    
    for tag in tags:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        pos_set = set((LATE_DIR / f'{tag}.pos').read_text().splitlines())
        for idx, line in enumerate(vleft_lines):
            in_pos = (line in pos_set)
            t, *w = line.split()
            t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            for m in b.legal_moves:
                p_chk = step_quiet(b, m)
                if p_chk is None: continue
                if p_chk.is_check() and not p_chk.is_checkmate() and all(step_quiet(p_chk, n) is None for n in p_chk.legal_moves):
                    for n in p_chk.legal_moves:
                        a = p_chk.copy(stack=False)
                        a.push(n)
                        if a.castling_rights != p_chk.castling_rights: continue
                        if min_blocked_pawns(a) != 13: continue
                        B, Z = n.from_square, n.to_square
                        closed = False
                        for dest in (8 + d % 8, 16 + d % 8):
                            if dest == d or a.piece_at(dest): continue
                            if dest >= 16 and (d % 8 not in (0, 7) and not (d % 8 == 5 and t[1] != '0')): continue
                            pre = a.copy(stack=False)
                            pre.turn = True
                            pre.set_piece_at(dest, pre.remove_piece_at(d))
                            if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(dest, d)):
                                if paired13(t, x, y, B, Z, pre) and run(pre, [c.Move(dest, d)], a):
                                    stats['advance'] += 1
                                    closed = True
                                    break
                        if closed: continue
                        if d == 29 and Z == 21:
                            res = extra_f4_all(t, x, y, B, Z, a)
                            if res:
                                stats[(res[0], in_pos)] += 1
                                continue
                        res2 = try_unreachable_pawn31(t, x, y, B, Z, d, a)
                        if res2:
                            stats[(res2[0], in_pos)] += 1
                            continue
                        stats[('FAIL', in_pos)] += 1
                        still_open.append((tag, idx, in_pos, x, y, B, Z, d, a.board_fen()))
    print("Stats:", stats)
    print(f"Still open: {len(still_open)}")
    for row in still_open[:20]:
        print(" ", row)

if __name__ == '__main__':
    main()
