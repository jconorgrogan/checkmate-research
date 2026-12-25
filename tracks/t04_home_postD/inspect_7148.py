from pathlib import Path
from collections import Counter, defaultdict
import chess as c
from solve_forced13 import LATE_DIR, decode_late, min_blocked_pawns, reservation

def is_forced3(q):
    if not q.is_check() or q.is_checkmate():
        return False
    for n in q.legal_moves:
        qq = q.copy(stack=False)
        qq.push(n)
        if qq.castling_rights == q.castling_rights and not q.is_capture(n):
            return False
    return True

def main():
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    counts = Counter()
    distinct_nonstat = {}
    distinct_stat = {}
    distinct_nonstat_pos = {}
    
    by_sub = Counter()
    knights_on_x = Counter()
    trapped_corner = Counter()
    
    for tag in tags:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        pos_set = set((LATE_DIR / f'{tag}.pos').read_text().splitlines())
        for idx, line in enumerate(vleft_lines):
            in_pos = (line in pos_set)
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights:
                    continue
                if min_blocked_pawns(a) != 13:
                    continue
                assert b.piece_type_at(m.from_square) == c.KNIGHT
                assert b.piece_type_at(m.to_square) == c.PAWN
                
                counts['total_direct_13p'] += 1
                if in_pos:
                    counts['total_direct_13p_pos'] += 1
                if is_forced3(a):
                    counts['forced3'] += 1
                    if in_pos: counts['forced3_pos'] += 1
                    continue
                
                dst = m.to_square
                mover = 'L' if b.turn else 'U'
                is_home = (dst < 16 if mover == 'U' else dst >= 48)
                z_home = (8 if mover == 'U' else 48) + dst % 8
                is_d = (dst == d)
                
                k = (a.board_fen(), a.turn, a.castling_rights, z_home)
                if is_home:
                    counts['stationary'] += 1
                    distinct_stat[k] = (tag, idx, x, y, d, dst, m.uci(), in_pos)
                else:
                    counts['nonstat'] += 1
                    by_sub[(mover, dst // 8 + 1, is_d, c.square_name(z_home))] += 1
                    if k not in distinct_nonstat or (in_pos and not distinct_nonstat[k][-1]):
                        distinct_nonstat[k] = (tag, idx, x, y, d, dst, m.uci(), in_pos)
                    if in_pos:
                        counts['nonstat_pos'] += 1
                        distinct_nonstat_pos[k] = (tag, idx, x, y, d, dst, m.uci())
                    if a.piece_at(x):
                        knights_on_x[(mover, is_d, c.square_name(x))] += 1
                    if a.piece_type_at(63) == c.KNIGHT or a.piece_type_at(56) == c.KNIGHT:
                        trapped_corner[(mover, is_d, c.square_name(x))] += 1

    print("Counts:", counts)
    print(f"Distinct stationary boards (fen,turn,rights,z_home): {len(distinct_stat)}")
    print(f"Distinct non-stationary boards (ALL vleft): {len(distinct_nonstat)}")
    print(f"Distinct non-stationary boards (in pos): {len(distinct_nonstat_pos)}")
    print("\nNon-stationary breakdown (mover, dst_rank, is_d, z_home):")
    for k, v in sorted(by_sub.items()):
        print(f"  {k}: {v}")
    print("\nKnights sitting on X in non-stationary:")
    for k, v in sorted(knights_on_x.items()):
        print(f"  {k}: {v}")
    print("\nKnights on a8/h8 in non-stationary:")
    for k, v in sorted(trapped_corner.items()):
        print(f"  {k}: {v}")

if __name__ == '__main__':
    main()
