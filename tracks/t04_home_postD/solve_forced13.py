from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def decode_late(t, x, y, d, r, u, v):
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
    b.castling_rights = reservation(t)
    assert b.occupied.bit_count() == 31 and b.is_valid() and not b.is_check()
    return b

def step_quiet(b, m):
    if not b.is_legal(m) or b.is_capture(m):
        return None
    q = b.copy(stack=False)
    q.push(m)
    if b.castling_rights == q.castling_rights:
        assert not q.has_legal_en_passant()
        return q
    return None

def code13(b, A, B):
    r = 0
    for j, h in enumerate(H):
        step = (h ^ 8) not in (A, B) and b.piece_type_at(h ^ 8) != 1
        if b.piece_type_at(h ^ 8) == 4:
            k = 4
        else:
            k = 2 * step + (b.piece_type_at(h ^ 1) == 4)
        r += k * 5**j
    for j, h in enumerate([53, 13]):
        if h not in (A, B) and b.piece_type_at(h) != 1:
            r += 625 << j
    return r

def board13(t, X, Y, B, Z, r, turn, u, v):
    a = c.Board()
    a.castling_rights = reservation(t)
    a.turn = bool(turn)
    for i in (1, 6, 57, 62):
        a.remove_piece_at(i)
    def mv(i, j):
        assert not a.piece_at(j)
        p = a.remove_piece_at(i); assert p
        a.set_piece_at(j, p)
    mv(X, Y)
    mv(B, Z)
    for j, h in enumerate(H):
        d = r // 5**j % 5
        if d >= 2: mv(h ^ 8, h ^ 16)
        if d & 1: mv(h, h ^ 1)
        if d == 4: mv(h, h ^ 8)
    for j, h in enumerate([53, 13]):
        if r // 625 >> j & 1: mv(h, h ^ 24)
    for z, s in [(u, 0), (v, 1)]:
        assert not a.piece_at(z)
        a.set_piece_at(z, c.Piece(2, s))
    assert a.is_valid() and not a.is_check()
    return a

cold13 = set((WORK / 'cold13').read_text().splitlines())

def paired13(t, X, Y, B, Z, b):
    r = code13(b, X, B)
    u, = b.pieces(2, False)
    v, = b.pieces(2, True)
    turn = int(b.turn)
    k = f"{t} {X} {Y} {B} {Z} {r} {turn} {u} {v}"
    # Verify exact board match and tag constraints!
    if board13(t, X, Y, B, Z, r, turn, u, v).board_fen() != b.board_fen():
        return False
    assert all(t[i] == '0' or r // 5**(2*i + int(t[i]) - 1) % 5 in (0, 2) for i in (0, 1))
    assert b.castling_rights == reservation(t)
    if any((r // 625 >> j & 1) and t[j] == '0' for j in (0, 1)):
        return False
    return k not in cold13

def run(a, ms, b):
    a = a.copy(stack=False)
    for m in ms:
        if m not in a.legal_moves:
            return False
        a.push(m)
    return key(a) == key(b) and not a.has_legal_en_passant()

def min_blocked_pawns(b):
    blocked = 0
    for f in range(8):
        ws = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f])]
        bs = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f])]
        if ws and bs:
            min_w, max_b = min(ws), max(bs)
            blocked += sum(1 for r in ws if r < max_b) + sum(1 for r in bs if r > min_w)
    return blocked

def main():
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    stats = Counter()
    misses = []
    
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
                        stats['total_13p'] += 1
                        B = n.from_square
                        Z = n.to_square
                        assert not b.turn and d < 32
                        assert (x, y, B, Z) in {(53, 44, 14, 21), (53, 46, 12, 21), (53, 44, 12, 19), (55, 46, 14, 21)}
                        
                        # Try undoing D:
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
                                    stats[('advance', c.square_name(x), c.square_name(y), c.square_name(B), c.square_name(Z))] += 1
                                    closed = True
                                    break
                        if not closed:
                            stats['miss'] += 1
                            misses.append((tag, idx, in_pos, x, y, B, Z, d, m.uci(), n.uci(), a.board_fen()))
                            
    print("Stats:", stats)
    print(f"Total misses: {len(misses)}")
    miss_summary = Counter((c.square_name(x), c.square_name(y), c.square_name(B), c.square_name(Z), c.square_name(d), in_pos) for (_, _, in_pos, x, y, B, Z, d, _, _, _) in misses)
    print("Miss breakdown:", miss_summary)
    for row in misses[:20]:
        print(" ", row)

if __name__ == '__main__':
    main()
