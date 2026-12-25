"""Test Depth-0 FIDE closure on the 70 non-check targets with parity-lock heuristic,
and check reachability (in *.pos) of any surviving targets."""
import subprocess
from pathlib import Path
from collections import Counter
import chess as c
import solve_direct13_v3 as v3

assert __debug__
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

# Patch heuristic in astar_nxp_fide4.cpp so when par_diff==1 and sl_spec.active>0,
# undoing the pawn that occupies sl_spec.sq[1] gets penalized!
src = (WORK / 'astar_nxp_fide4.cpp').read_text()
old_h = '''        if (par_diff) {
            h += (s.sl > 0 ? 1 : (has_dbl ? 1 : 3));
        } else {
            h += (s.sl > 0 ? 1 : 0);
        }'''
new_h = '''        if (par_diff) {
            bool sl_blocked = false;
            if (prob.sl_spec.active > 0) {
                for (int i = 0; i < prob.npawns; i++)
                    if (prob.pawns[i].home == prob.sl_spec.sq[1] && s.p[i] == 0) sl_blocked = true;
            }
            h += (s.sl > 0 ? 1 : (has_dbl ? 1 : (sl_blocked ? 10 : 3)));
        } else {
            h += (s.sl > 0 ? 1 : 0);
        }'''
assert old_h in src
(WORK / 'astar_nxp_fide4.cpp').write_text(src.replace(old_h, new_h).replace('120000', '250000'))
subprocess.run([
    'g++', '-std=c++20', '-O3', '-I/Users/computer/checkmate-work/include',
    '-Xpreprocessor', '-fopenmp', '-I/opt/homebrew/opt/libomp/include',
    '-L/opt/homebrew/opt/libomp/lib', '-lomp',
    str(WORK / 'astar_nxp_fide4.cpp'), '-o', str(WORK / 'astar_nxp_fide4')
], check=True)

with open(WORK / 'direct_fide70.in') as fin, open(WORK / 'direct_fide70.cert', 'w') as fout:
    proc = subprocess.run([str(WORK / 'astar_nxp_fide4')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
print(proc.stderr.strip())

# Check reachability (in *.pos) for ALL direct 13p targets!
in_pos_map = Counter()
for tag in ['01','02','10','11','12','20','21','22']:
    pos_set = set((v3.LATE_DIR / f'{tag}.pos').read_text().splitlines())
    for line in (v3.LATE_DIR / f'{tag}.vleft').read_text().splitlines():
        in_p = line in pos_set
        t, *w = line.split(); t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        b = v3.decode_late(t, x, y, d, r, u, v)
        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights or v3.min_blocked_pawns(a) != 13 or v3.is_forced3(a): continue
            dst = m.to_square; mover = 'L' if b.turn else 'U'
            z_home = (8 if mover == 'U' else 48) + dst % 8
            k = (a.board_fen(), a.turn, a.castling_rights, z_home)
            if in_p: in_pos_map[k] += 1

# Parse results of direct_fide70.cert
in70 = (WORK / 'direct_fide70.in').read_text().splitlines()
per_id = {}
for line in (WORK / 'direct_fide70.cert').read_text().splitlines():
    p = line.split(); per_id.setdefault(int(p[0]), {})[int(p[1])] = (p[2] == 'OK')

both = 0; rem_reach = 0; rem_unreach = 0
for nid, d in sorted(per_id.items()):
    if d.get(0) and d.get(1):
        both += 1; continue
    ip = in70[nid].split()
    cap2_mover, z_home, z_mid, dst, x, y, rmask, turn = map(int, ip[1:9])
    r0, r1, r2, r3, u1, u2, v1 = map(int, ip[9:16])
    np = int(ip[22])
    b = c.Board(); b.remove_piece_at(z_home)
    for sq in (1,6,57,62): b.remove_piece_at(sq)
    b.set_piece_at(y, b.remove_piece_at(x))
    for i in range(np):
        col, home, mid, pdst = map(int, ip[23+4*i:27+4*i])
        b.set_piece_at(pdst, b.remove_piece_at(home))
    for j, rv in enumerate((r0,r1,r2,r3)):
        h = H[j]
        if rv == 1: b.set_piece_at(h^1, b.remove_piece_at(h))
        elif rv == 2: b.set_piece_at(h^8, b.remove_piece_at(h))
    b.set_piece_at(u1, c.Piece(2, False)); b.set_piece_at(u2, c.Piece(2, False)); b.set_piece_at(v1, c.Piece(2, True))
    b.turn = bool(turn)
    rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
    k = (b.board_fen(), b.turn, rights, z_home)
    is_reach = in_pos_map[k] > 0
    if is_reach: rem_reach += 1
    else: rem_unreach += 1
    print(f"  REM nid={nid} reach={is_reach} z={c.square_name(z_home)} dst={c.square_name(dst)} xy={c.square_name(x)}{c.square_name(y)} fen={b.board_fen()}")

print(f"FINAL OF 70: BOTH_clock0={both}, remaining_reachable={rem_reach}, remaining_unreachable={rem_unreach}")
