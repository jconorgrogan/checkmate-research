from pathlib import Path
from collections import Counter, defaultdict
import chess as c

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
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

def step_quiet(b, m):
    if not b.is_legal(m) or b.is_capture(m):
        return None
    q = b.copy(stack=False)
    q.push(m)
    if b.castling_rights == q.castling_rights:
        assert not q.has_legal_en_passant()
        return q
    return None

def min_blocked_pawns(b):
    """Exact minimum number of pawns remaining after any capture-free continuation."""
    blocked = 0
    shape = []
    for f in range(8):
        ws = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f])]
        bs = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f])]
        file_blocked = 0
        if ws and bs:
            min_w = min(ws)
            max_b = max(bs)
            for r in ws:
                if r < max_b:
                    file_blocked += 1
            for r in bs:
                if r > min_w:
                    file_blocked += 1
        blocked += file_blocked
        shape.append(file_blocked)
    return blocked, tuple(shape)

def main():
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    turn_counts = Counter()
    castling_moves = 0
    
    direct_by_minp = Counter()
    direct_13p = Counter()
    direct_13p_pos = Counter()
    direct_13p_victim_is_d = Counter()
    direct_13p_check = Counter()
    direct_13p_forced3 = Counter()
    
    forced_by_minp = Counter()
    forced_13p = Counter()
    forced_13p_pos = Counter()
    
    for tag in tags:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        pos_set = set((LATE_DIR / f'{tag}.pos').read_text().splitlines())
        for line in vleft_lines:
            in_pos = (line in pos_set)
            t, *w = line.split()
            t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode(t, x, y, d, r, u, v)
            turn_counts[(b.turn, c.square_name(x), c.square_name(y))] += 1
            for m in b.legal_moves:
                if b.is_castling(m):
                    castling_moves += 1
                    
            # Direct captures
            for m in b.generate_legal_captures():
                q = b.copy(stack=False)
                q.push(m)
                if q.castling_rights != b.castling_rights:
                    continue
                mp, shape = min_blocked_pawns(q)
                atk = c.piece_symbol(b.piece_type_at(m.from_square))
                vic = c.piece_symbol(b.piece_type_at(m.to_square))
                mover = 'L' if b.turn else 'U'
                direct_by_minp[(mp, mover, atk, vic)] += 1
                if mp == 13:
                    to_rank = m.to_square // 8 + 1
                    is_d = (m.to_square == d)
                    if atk == 'p':
                        key = ('Direct_P_x_N', mover, c.square_name(x), c.square_name(y), c.square_name(m.from_square), c.square_name(m.to_square), is_d)
                    else:
                        key = ('Direct_N_x_P', mover, c.square_name(x), c.square_name(y), f'rank{to_rank}', is_d, m.to_square % 8 == y % 8)
                    direct_13p[key] += 1
                    if in_pos:
                        direct_13p_pos[key] += 1
                    direct_13p_victim_is_d[(mover, atk, to_rank, is_d)] += 1
                    if q.is_check():
                        direct_13p_check[(mover, atk, to_rank, is_d)] += 1
                        if not q.is_checkmate() and all(q.is_capture(n) or q.copy(stack=False).push(n) or False for n in []):
                            pass
                        # Check forced 3rd capture
                        all_forced = True
                        for n in q.legal_moves:
                            qq = q.copy(stack=False); qq.push(n)
                            if qq.castling_rights == q.castling_rights and not q.is_capture(n):
                                all_forced = False
                                break
                        if all_forced and not q.is_checkmate():
                            direct_13p_forced3[(mover, atk, to_rank, is_d)] += 1
                        elif q.is_checkmate():
                            direct_13p_forced3[('CHECKMATE', mover, atk, to_rank, is_d)] += 1
                            
            # Forcing knight checks
            for m in b.legal_moves:
                p = step_quiet(b, m)
                if p is None:
                    continue
                if p.is_check() and not p.is_checkmate() and all(step_quiet(p, n) is None for n in p.legal_moves):
                    for n in p.legal_moves:
                        q = p.copy(stack=False); q.push(n)
                        if q.castling_rights != p.castling_rights:
                            continue
                        mp, shape = min_blocked_pawns(q)
                        atk = c.piece_symbol(p.piece_type_at(n.from_square))
                        vic = c.piece_symbol(p.piece_type_at(n.to_square))
                        mover = 'L' if p.turn else 'U'
                        forced_by_minp[(mp, mover, atk, vic)] += 1
                        if mp == 13:
                            is_class_b = (n.from_square % 8 == y % 8)
                            cls = 'ClassB_Y->W' if is_class_b else 'ClassA_Z->X'
                            key = (cls, mover, c.square_name(x), c.square_name(y), c.square_name(n.from_square), c.square_name(n.to_square))
                            forced_13p[key] += 1
                            if in_pos:
                                forced_13p_pos[key] += 1

    print(f"Castling moves legal in vleft: {castling_moves}")
    print("\n=== VLEFT BREAKDOWN BY (b.turn, x, y) ===")
    for k, v in sorted(turn_counts.items()):
        print(f"  {k}: {v}")
        
    print("\n=== DIRECT CAPTURES BY (min_blocked_pawns, mover, atk, vic) ===")
    for k, v in sorted(direct_by_minp.items()):
        print(f"  {k}: {v}")
        
    print("\n=== DIRECT 13p SUMMARY (mover, atk, to_rank, victim_is_d) ===")
    for k, v in sorted(direct_13p_victim_is_d.items()):
        print(f"  {k}: {v}  (in_check: {direct_13p_check[k]}, forced3: {direct_13p_forced3[k]})")
    for k, v in sorted(direct_13p_forced3.items()):
        if k[0] == 'CHECKMATE':
            print(f"  *** {k}: {v}")
            
    print("\n=== DIRECT 13p DETAIL ===")
    for k, v in sorted(direct_13p.items()):
        print(f"  {k}: {v} (in_pos: {direct_13p_pos[k]})")
        
    print("\n=== FORCED KNIGHT CHECK REPLIES BY (min_blocked_pawns, mover, atk, vic) ===")
    for k, v in sorted(forced_by_minp.items()):
        print(f"  {k}: {v}")
        
    print("\n=== FORCED KNIGHT CHECK 13p DETAIL ===")
    for k, v in sorted(forced_13p.items()):
        print(f"  {k}: {v} (in_pos: {forced_13p_pos[k]})")
    print(f"Total forced 13p: {sum(forced_13p.values())} (in_pos: {sum(forced_13p_pos.values())})")
    print(f"Total direct 13p: {sum(direct_13p.values())} (in_pos: {sum(direct_13p_pos.values())})")

if __name__ == '__main__':
    main()
