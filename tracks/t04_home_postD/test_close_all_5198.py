from pathlib import Path
from collections import Counter
import chess as c
from test_all_forced13 import (
    LATE_DIR, decode_late, step_quiet, paired13, run, min_blocked_pawns,
    is_pawn31_paired, extra_f4_all
)

assert __debug__

def extra_f4_v2(t, x, y, B, Z, a):
    res = extra_f4_all(t, x, y, B, Z, a)
    if res:
        return res
    # Case where Lower knight sits on f2 (13) and Upper knight sits on h8 (63)
    orig, = a.pieces(2, False)
    v_sq, = a.pieces(2, True)
    if v_sq == 13 and (c.BB_KNIGHT_ATTACKS[orig] & (1 << y)):
        # 8-ply from pawn31: [z0->z1, f3-f4, z1->y, f2-f3, y->orig, z2->y, x->y, v0->13]
        base = a.copy(stack=False)
        base.remove_piece_at(13) # remove v_sq knight
        base.set_piece_at(13, base.remove_piece_at(29)) # f4 back to f2
        base.set_piece_at(x, base.remove_piece_at(y))   # y pawn back to x
        base.remove_piece_at(orig)
        for v0 in c.scan_forward(c.BB_KNIGHT_ATTACKS[13] & ~base.occupied):
            if v0 in (B, 29, y): continue
            for z1 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                if z1 in (B, 29, v0): continue
                for z0 in c.scan_forward(c.BB_KNIGHT_ATTACKS[z1] & ~base.occupied):
                    if z0 in (B, 29, v0, y): continue
                    for z2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                        if z2 in (B, 29, v0, z0, z1): continue
                        m_board = base.copy(stack=False)
                        m_board.set_piece_at(z0, c.Piece(2, False))
                        m_board.set_piece_at(z2, c.Piece(2, True))
                        m_board.set_piece_at(v0, c.Piece(2, True))
                        m_board.turn = False
                        if not is_pawn31_paired(t, B, Z, m_board):
                            continue
                        seq = [
                            c.Move(z0, z1), c.Move(21, 29), c.Move(z1, y), c.Move(13, 21),
                            c.Move(y, orig), c.Move(z2, y), c.Move(x, y), c.Move(v0, 13)
                        ]
                        if run(m_board, seq, a):
                            return ('pawn31_8', m_board, seq)
    return None

def close_v_on_x(t, x, y, B, Z, d, a):
    """Even for the 48 unreachable parents where v is on x=h7 and u is on h8!
    Can we reach a from pawn31 in 6 plies?
    [z1->y, D, y->orig, z2->y, x->y, v0->x] (or for d==f4: 8 plies [z0->z1, f3-f4, z1->y, f2-f3, y->orig, z2->y, x->y, v0->x])!"""
    orig, = a.pieces(2, False)
    v_sq, = a.pieces(2, True)
    if v_sq != x or not (c.BB_KNIGHT_ATTACKS[orig] & (1 << y)):
        return None
    if d == 29 and Z == 21:
        base = a.copy(stack=False)
        base.remove_piece_at(v_sq)
        base.set_piece_at(13, base.remove_piece_at(29))
        base.set_piece_at(x, base.remove_piece_at(y))
        base.remove_piece_at(orig)
        for v0 in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~base.occupied):
            if v0 in (B, 29, y): continue
            for z1 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                if z1 in (B, 29, v0): continue
                for z0 in c.scan_forward(c.BB_KNIGHT_ATTACKS[z1] & ~base.occupied):
                    if z0 in (B, 29, v0, y): continue
                    for z2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                        if z2 in (B, 29, v0, z0, z1): continue
                        m_board = base.copy(stack=False)
                        m_board.set_piece_at(z0, c.Piece(2, False))
                        m_board.set_piece_at(z2, c.Piece(2, True))
                        m_board.set_piece_at(v0, c.Piece(2, True))
                        m_board.turn = False
                        if not is_pawn31_paired(t, B, Z, m_board): continue
                        seq = [
                            c.Move(z0, z1), c.Move(21, 29), c.Move(z1, y), c.Move(13, 21),
                            c.Move(y, orig), c.Move(z2, y), c.Move(x, y), c.Move(v0, x)
                        ]
                        if run(m_board, seq, a):
                            return ('unreach_pawn31_8', m_board, seq)
        return None
    for dest in (8 + d % 8, 16 + d % 8):
        if dest == d or a.piece_at(dest): continue
        if dest >= 16 and (d % 8 not in (0, 7) and not (d % 8 == 5 and t[1] != '0')): continue
        base = a.copy(stack=False)
        base.remove_piece_at(v_sq)
        base.set_piece_at(dest, base.remove_piece_at(d))
        base.set_piece_at(x, base.remove_piece_at(y))
        base.remove_piece_at(orig)
        for v0 in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~base.occupied):
            if v0 in (B, d, y): continue
            for z1 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                if z1 in (B, d, v0): continue
                for z2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~base.occupied):
                    if z2 in (B, d, v0, z1): continue
                    m_board = base.copy(stack=False)
                    m_board.set_piece_at(z1, c.Piece(2, False))
                    m_board.set_piece_at(z2, c.Piece(2, True))
                    m_board.set_piece_at(v0, c.Piece(2, True))
                    m_board.turn = False
                    if not is_pawn31_paired(t, B, Z, m_board): continue
                    seq = [c.Move(z1, y), c.Move(dest, d), c.Move(y, orig), c.Move(z2, y), c.Move(x, y), c.Move(v0, x)]
                    if run(m_board, seq, a):
                        return ('unreach_pawn31_6', m_board, seq)
    return None

def main():
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    stats = Counter()
    fails = 0
    for tag in tags:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        pos_set = set((LATE_DIR / f'{tag}.pos').read_text().splitlines())
        for idx, line in enumerate(vleft_lines):
            in_pos = (line in pos_set)
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            for m in b.legal_moves:
                p_chk = step_quiet(b, m)
                if p_chk is None: continue
                if p_chk.is_check() and not p_chk.is_checkmate() and all(step_quiet(p_chk, n) is None for n in p_chk.legal_moves):
                    for n in p_chk.legal_moves:
                        a = p_chk.copy(stack=False); a.push(n)
                        if a.castling_rights != p_chk.castling_rights or min_blocked_pawns(a) != 13: continue
                        B, Z = n.from_square, n.to_square
                        closed = False
                        for dest in (8 + d % 8, 16 + d % 8):
                            if dest == d or a.piece_at(dest): continue
                            if dest >= 16 and (d % 8 not in (0, 7) and not (d % 8 == 5 and t[1] != '0')): continue
                            pre = a.copy(stack=False); pre.turn = True
                            pre.set_piece_at(dest, pre.remove_piece_at(d))
                            if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(dest, d)):
                                if paired13(t, x, y, B, Z, pre) and run(pre, [c.Move(dest, d)], a):
                                    stats['advance'] += 1; closed = True; break
                        if closed: continue
                        if d == 29 and Z == 21:
                            res = extra_f4_v2(t, x, y, B, Z, a)
                            if res:
                                stats[(res[0], in_pos)] += 1; continue
                        res2 = close_v_on_x(t, x, y, B, Z, d, a)
                        if res2:
                            stats[(res2[0], in_pos)] += 1; continue
                        fails += 1
                        print("FAIL:", tag, idx, in_pos, x, y, B, Z, d, a.board_fen())
    print("FINAL FORCED-KNIGHT-CHECK 13p STATS:", stats)
    print(f"TOTAL CLOSED: {sum(stats.values())} / {sum(stats.values()) + fails}, FAILS: {fails}")

if __name__ == '__main__':
    main()
