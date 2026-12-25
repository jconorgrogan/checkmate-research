from pathlib import Path
from collections import Counter
import chess as c
from solve_forced13 import (
    LATE_DIR, WORK, decode_late, step_quiet, paired13, run, min_blocked_pawns, reservation, key
)

assert __debug__

def rev(m):
    return c.Move(m.to_square, m.from_square)

def extra_f4(t, x, y, B, Z, b):
    """Generalization of Checkmate-47/fix.py extra42 for d == f4 (29) and Z == f3 (21)."""
    orig, = b.pieces(2, False)
    for p in c.scan_forward(c.BB_KNIGHT_ATTACKS[orig] & ~b.occupied):
        if p == 13: continue
        for q in c.scan_forward(c.BB_KNIGHT_ATTACKS[p] & ~b.occupied):
            if q == 13: continue
            a = b.copy(stack=False)
            a.set_piece_at(q, a.remove_piece_at(orig))
            a.set_piece_at(13, a.remove_piece_at(29))
            if a.is_valid() and not a.is_check() and paired13(t, x, y, B, Z, a):
                seq = [c.Move(q, p), c.Move(21, 29), c.Move(p, orig), c.Move(13, 21)]
                if run(a, seq, b):
                    return a, seq
            if orig != 13: continue
            a.turn = True
            if not (a.is_valid() and not a.is_check() and paired13(t, x, y, B, Z, a)):
                continue
            for wait in a.legal_moves:
                if a.is_capture(wait) or a.piece_type_at(wait.from_square) not in (3, 4, 5):
                    continue
                for h in c.scan_forward(c.BB_KNIGHT_ATTACKS[q] & ~a.occupied):
                    s = a.copy(stack=False)
                    s.set_piece_at(h, s.remove_piece_at(q))
                    if not (s.is_valid() and not s.is_check() and paired13(t, x, y, B, Z, s)):
                        continue
                    seq = [wait, c.Move(h, q), c.Move(21, 29), c.Move(q, p), c.Move(13, 21), c.Move(p, orig), rev(wait)]
                    if run(s, seq, b):
                        return s, seq
    # Also try when orig is NOT 13 but needs a 3-hop or wait!
    # Or try Lower knight wait instead of slider wait!
    v_orig, = b.pieces(2, True)
    for p in c.scan_forward(c.BB_KNIGHT_ATTACKS[orig] & ~b.occupied):
        if p == 13: continue
        for q in c.scan_forward(c.BB_KNIGHT_ATTACKS[p] & ~b.occupied):
            if q == 13: continue
            a = b.copy(stack=False)
            a.set_piece_at(q, a.remove_piece_at(orig))
            a.set_piece_at(13, a.remove_piece_at(29))
            a.turn = True
            for wait in list(a.legal_moves):
                if a.is_capture(wait) or a.piece_type_at(wait.from_square) not in (2, 3, 4, 5):
                    continue
                for h in c.scan_forward(c.BB_KNIGHT_ATTACKS[q] & ~a.occupied):
                    s = a.copy(stack=False)
                    s.set_piece_at(h, s.remove_piece_at(q))
                    if not (s.is_valid() and not s.is_check() and paired13(t, x, y, B, Z, s)):
                        continue
                    seq = [wait, c.Move(h, q), c.Move(21, 29), c.Move(q, p), c.Move(13, 21), c.Move(p, orig), rev(wait)]
                    if run(s, seq, b):
                        return s, seq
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
                if p_chk is None:
                    continue
                if p_chk.is_check() and not p_chk.is_checkmate() and all(step_quiet(p_chk, n) is None for n in p_chk.legal_moves):
                    for n in p_chk.legal_moves:
                        a = p_chk.copy(stack=False)
                        a.push(n)
                        if a.castling_rights != p_chk.castling_rights:
                            continue
                        if min_blocked_pawns(a) != 13:
                            continue
                        B, Z = n.from_square, n.to_square
                        # Check advance first
                        closed = False
                        for dest in (8 + d % 8, 16 + d % 8):
                            if dest == d or a.piece_at(dest):
                                continue
                            if dest >= 16 and (d % 8 not in (0, 7) and not (d % 8 == 5 and t[1] != '0')):
                                continue
                            pre = a.copy(stack=False)
                            pre.turn = True
                            pre.set_piece_at(dest, pre.remove_piece_at(d))
                            if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(dest, d)):
                                if paired13(t, x, y, B, Z, pre) and run(pre, [c.Move(dest, d)], a):
                                    stats['advance'] += 1
                                    closed = True
                                    break
                        if closed:
                            continue
                        if not in_pos:
                            stats['unreachable_parent'] += 1
                            continue
                        assert d == 29 and Z == 21
                        res = extra_f4(t, x, y, B, Z, a)
                        if res:
                            stats[f'extra_len{len(res[1])}'] += 1
                        else:
                            stats['FAIL'] += 1
                            still_open.append((tag, idx, x, y, B, Z, d, a.board_fen()))
    print("Stats:", stats)
    print(f"Still open (reachable): {len(still_open)}")
    for row in still_open[:20]:
        print(" ", row)

if __name__ == '__main__':
    main()
