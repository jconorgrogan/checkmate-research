import sys, os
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

def classify_capture(b, x, y, m):
    """Classify a legal capture m from board b (after first capture x->y and ordinary push D)."""
    assert b.is_capture(m)
    assert not b.is_en_passant(m), f"Unexpected EP: {b.fen()} {m}"
    atk_t = b.piece_type_at(m.from_square)
    vic_t = b.piece_type_at(m.to_square)
    mover = 'L' if b.turn else 'U'
    xf, yf = x % 8, y % 8
    af, vf = m.from_square % 8, m.to_square % 8
    
    # Check resulting pawn counts per file and pawn structure
    q = b.copy(stack=False)
    q.push(m)
    assert q.occupied.bit_count() == 30
    
    # Determine whether this capture can lead to 13 pawns at 30 pieces (0 further captures)
    # Count intact opposing pawn pairs (file has 1 W pawn below 1 B pawn, total 2 pawns on file)
    # Wait: let's compute exact file pawn counts and whether 13p is possible!
    file_counts = [0]*8
    for sq in c.scan_forward(q.pawns):
        file_counts[sq % 8] += 1
    
    # Determine capture category
    if atk_t == c.PAWN and vic_t == c.PAWN:
        cat = 'PxP'
    elif atk_t != c.PAWN and vic_t != c.PAWN:
        cat = f'{mover}_OxO'
    elif atk_t != c.PAWN and vic_t == c.PAWN:
        # Officer takes pawn
        if vf == yf:
            # Which pawn on Y?
            if b.turn: # Lower officer takes Upper pawn on Y
                # Wait: original Upper Y pawn vs displaced Upper pawn (which is on y)
                if m.to_square == y:
                    cat = 'L_O_x_displaced_Y'
                else:
                    cat = 'L_O_x_origU_Y'
            else: # Upper officer takes Lower pawn on Y
                cat = 'U_O_x_origL_Y (12p)'
        else:
            cat = f'{mover}_O_x_P_Z (Z!=Y)'
    else:
        # Pawn takes officer
        assert atk_t == c.PAWN and vic_t != c.PAWN
        if af == yf:
            if b.turn: # Lower Y pawn takes Upper officer
                if vf == xf:
                    cat = 'L_PY_x_O_on_X (12p)'
                else:
                    cat = 'L_PY_x_O_on_W (Class B 13p)'
            else: # Upper pawn on Y takes Lower officer
                if m.from_square == y:
                    cat = 'U_displaced_Y_x_O'
                else:
                    cat = 'U_origU_Y_x_O'
        else:
            cat = f'{mover}_PZ_x_O (Class A 13p)'
    return cat, mover, atk_t, vic_t, tuple(sorted(file_counts))

def main():
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    total_vleft = 0
    total_pos = 0
    
    direct_caps = Counter()
    direct_caps_pos = Counter()
    direct_caps_detail = Counter()
    direct_caps_13p_by_tag_xy = Counter()
    direct_caps_13p_victims = Counter()
    direct_caps_13p_rights_lost = Counter()
    
    forced_checks = 0
    forced_checks_pos = 0
    forced_replies = Counter()
    forced_replies_pos = Counter()
    forced_replies_detail = Counter()
    forced_replies_piece_types = Counter()
    
    ep_count = 0
    check_count = 0
    
    for tag in tags:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        pos_set = set((LATE_DIR / f'{tag}.pos').read_text().splitlines())
        total_vleft += len(vleft_lines)
        total_pos += len(pos_set)
        
        for idx, line in enumerate(vleft_lines):
            in_pos = (line in pos_set)
            t, *w = line.split()
            t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode(t, x, y, d, r, u, v)
            if b.has_legal_en_passant():
                ep_count += 1
            if b.is_check():
                check_count += 1
                
            # 1. Direct legal captures from b
            for m in b.generate_legal_captures():
                q = b.copy(stack=False)
                q.push(m)
                keeps_rights = (q.castling_rights == b.castling_rights)
                cat, mover, atk_t, vic_t, fc = classify_capture(b, x, y, m)
                direct_caps[(cat, keeps_rights)] += 1
                if in_pos:
                    direct_caps_pos[(cat, keeps_rights)] += 1
                if keeps_rights and cat not in ('U_OxO', 'L_OxO', 'U_O_x_origL_Y (12p)', 'L_PY_x_O_on_X (12p)'):
                    direct_caps_detail[(cat, c.square_name(x), c.square_name(y), c.piece_symbol(atk_t), c.piece_symbol(vic_t), c.square_name(m.from_square), c.square_name(m.to_square), fc)] += 1
                    direct_caps_13p_by_tag_xy[(cat, tag, c.square_name(x), c.square_name(y))] += 1
                    direct_caps_13p_victims[(cat, c.piece_symbol(atk_t), c.piece_symbol(vic_t), m.to_square // 8)] += 1
                elif not keeps_rights:
                    direct_caps_13p_rights_lost[cat] += 1
                    
            # 2. Forcing knight checks (quiet reply m from b where all tag-preserving replies n are captures)
            for m in b.legal_moves:
                p = step_quiet(b, m)
                if p is None:
                    continue
                if p.is_check() and not p.is_checkmate() and all(step_quiet(p, n) is None for n in p.legal_moves):
                    forced_checks += 1
                    if in_pos:
                        forced_checks_pos += 1
                    assert b.piece_type_at(m.from_square) == c.KNIGHT
                    for n in p.legal_moves:
                        q = p.copy(stack=False)
                        q.push(n)
                        if q.castling_rights != p.castling_rights:
                            continue
                        assert p.is_capture(n) and n.to_square == m.to_square
                        cat, mover, atk_t, vic_t, fc = classify_capture(p, x, y, n)
                        forced_replies[cat] += 1
                        if in_pos:
                            forced_replies_pos[cat] += 1
                        forced_replies_piece_types[(cat, c.piece_symbol(atk_t), c.square_name(n.from_square), c.square_name(n.to_square), c.square_name(x), c.square_name(y), fc)] += 1
                        
    print(f"Total vleft: {total_vleft}, Total pos: {total_pos}, EP: {ep_count}, InCheck: {check_count}")
    print("\n=== DIRECT CAPTURES FROM 28,216 (cat, keeps_rights) ===")
    for k, v in sorted(direct_caps.items(), key=lambda kv: (-kv[1], kv[0])):
        print(f"  {k}: {v} (in_pos: {direct_caps_pos[k]})")
    
    print("\n=== DIRECT CAPTURES NON-OxO NON-12p (by atk, vic, to_rank) ===")
    for k, v in sorted(direct_caps_13p_victims.items(), key=lambda kv: (-kv[1], kv[0])):
        print(f"  {k}: {v}")
        
    print("\n=== TOP 40 DIRECT CAPTURES DETAIL (keeps_rights) ===")
    for k, v in direct_caps_detail.most_common(40):
        print(f"  {k}: {v}")
    print(f"Total distinct detail buckets: {len(direct_caps_detail)}")
    
    print(f"\n=== FORCING KNIGHT CHECKS: {forced_checks} (in_pos: {forced_checks_pos}) ===")
    print("=== FORCED REPLIES BY CATEGORY ===")
    for k, v in sorted(forced_replies.items(), key=lambda kv: (-kv[1], kv[0])):
        print(f"  {k}: {v} (in_pos: {forced_replies_pos[k]})")
        
    print("\n=== FORCED REPLIES PAWN CAPTURES DETAIL ===")
    for k, v in sorted(forced_replies_piece_types.items(), key=lambda kv: (-kv[1], kv[0])):
        if k[1] == 'p':
            print(f"  {k}: {v}")

if __name__ == '__main__':
    main()
