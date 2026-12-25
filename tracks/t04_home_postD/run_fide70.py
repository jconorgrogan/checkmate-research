"""Solve the 55 d==g3 targets at Depth-0 FIDE clock==0 using f1-g2-f3-e4-g2-f1 5-cycle,
and inspect the exact remaining targets!"""
import subprocess, time
from pathlib import Path
from collections import Counter
import chess as c
import solve_direct13_v3 as v3

assert __debug__
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

# Create a 4-state slider version of astar_nxp_fide specifically supporting f1(5)-g2(14)-f3(21)-e4(28)!
src = (WORK / 'astar_nxp_fide.cpp').read_text()
# Replace 3-state slider logic with 4-state logic:
# If sl_spec.active == 2: sq[0]=5(f1), sq[1]=14(g2), sq[2]=21(f3), sq[3]=28(e4)
# Legal moves: 0<->1, and among {1,2,3} on the same diagonal (g2-f3-e4): 1<->2, 2<->3, 1<->3 (if 2 empty)!
src4 = src.replace(
    'int sq[3];   // 3 squares on a straight line (0->1->2->0), sq[0] is home square, sq[1] is between 0 and 2!',
    'int sq[4];   // active==1: 3-cycle sq[0..2]; active==2: 5-cycle sq[0]<->sq[1] + triangle sq[1..3]!'
).replace(
    '''        // 4. Reverse optional 3-cycle slider
        if (prob.sl_spec.active && mover == prob.sl_spec.color) {
            for (int prev_sl : {0, 1, 2}) {
                if (prev_sl == cur.sl) continue;
                if (occ & bit(prob.sl_spec.sq[prev_sl])) continue;
                if ((prev_sl == 0 && cur.sl == 2) || (prev_sl == 2 && cur.sl == 0)) {
                    if (occ & bit(prob.sl_spec.sq[1])) continue;
                }
                State nxt = cur; nxt.sl = prev_sl;
                push_prev(nxt, prob.sl_spec.sq[prev_sl], prob.sl_spec.sq[cur.sl]);
            }
        }''',
    '''        // 4. Reverse optional 3-cycle / 5-cycle slider
        if (prob.sl_spec.active == 1 && mover == prob.sl_spec.color) {
            for (int prev_sl : {0, 1, 2}) {
                if (prev_sl == cur.sl) continue;
                if (occ & bit(prob.sl_spec.sq[prev_sl])) continue;
                if ((prev_sl == 0 && cur.sl == 2) || (prev_sl == 2 && cur.sl == 0)) {
                    if (occ & bit(prob.sl_spec.sq[1])) continue;
                }
                State nxt = cur; nxt.sl = prev_sl;
                push_prev(nxt, prob.sl_spec.sq[prev_sl], prob.sl_spec.sq[cur.sl]);
            }
        } else if (prob.sl_spec.active == 2 && mover == prob.sl_spec.color) {
            // 0<->1, and 1,2,3 mutually on diagonal (2 between 1 and 3)
            int cands[3], nc = 0;
            if (cur.sl == 0) { cands[0]=1; nc=1; }
            else if (cur.sl == 1) { cands[0]=0; cands[1]=2; cands[2]=3; nc=3; }
            else if (cur.sl == 2) { cands[0]=1; cands[1]=3; nc=2; }
            else { cands[0]=2; cands[1]=1; nc=2; }
            for (int ci = 0; ci < nc; ci++) {
                int p = cands[ci];
                if (occ & bit(prob.sl_spec.sq[p])) continue;
                if ((cur.sl == 1 && p == 3) || (cur.sl == 3 && p == 1)) {
                    if (occ & bit(prob.sl_spec.sq[2])) continue;
                }
                State nxt = cur; nxt.sl = p;
                push_prev(nxt, prob.sl_spec.sq[p], prob.sl_spec.sq[cur.sl]);
            }
        }'''
).replace(
    '>> p.sl_spec.active >> p.sl_spec.color >> p.sl_spec.sq[0] >> p.sl_spec.sq[1] >> p.sl_spec.sq[2] >> np;',
    '>> p.sl_spec.active >> p.sl_spec.color >> p.sl_spec.sq[0] >> p.sl_spec.sq[1] >> p.sl_spec.sq[2] >> p.sl_spec.sq[3] >> np;'
)
assert src4 != src
(WORK / 'astar_nxp_fide4.cpp').write_text(src4)
subprocess.run([
    'g++', '-std=c++20', '-O3', '-I/Users/computer/checkmate-work/include',
    '-Xpreprocessor', '-fopenmp', '-I/opt/homebrew/opt/libomp/include',
    '-L/opt/homebrew/opt/libomp/lib', '-lomp',
    str(WORK / 'astar_nxp_fide4.cpp'), '-o', str(WORK / 'astar_nxp_fide4')
], check=True)
print("Compiled astar_nxp_fide4")

# Extract the 70 non-check ONE-starter targets from direct_fide1267!
in_l = (WORK / 'direct_fide1267.in').read_text().splitlines()
ct_l = (WORK / 'direct_fide1267.cert').read_text().splitlines()
res = {}
for line in ct_l:
    p = line.split(); res.setdefault(int(p[0]), {})[int(p[1])] = (p[2] == 'OK')

out_in = []
items = []
for pid, d in sorted(res.items()):
    if d.get(0) and d.get(1): continue
    ip = in_l[pid].split()
    cap2_mover, z_home, z_mid, dst, x, y, rmask, turn = map(int, ip[1:9])
    r0, r1, r2, r3, u1, u2, v1 = map(int, ip[9:16])
    np = int(ip[21])
    b = c.Board(); b.remove_piece_at(z_home)
    for sq in (1,6,57,62): b.remove_piece_at(sq)
    b.set_piece_at(y, b.remove_piece_at(x))
    pawns = []
    for i in range(np):
        col, home, mid, pdst = map(int, ip[22+4*i:26+4*i])
        b.set_piece_at(pdst, b.remove_piece_at(home))
        pawns.append((col, home, mid, pdst))
    for j, rv in enumerate((r0,r1,r2,r3)):
        h = H[j]
        if rv == 1: b.set_piece_at(h^1, b.remove_piece_at(h))
        elif rv == 2: b.set_piece_at(h^8, b.remove_piece_at(h))
    b.set_piece_at(u1, c.Piece(2, False)); b.set_piece_at(u2, c.Piece(2, False)); b.set_piece_at(v1, c.Piece(2, True))
    b.turn = bool(turn)
    b.castling_rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
    if b.is_check(): continue
    
    # Use 5-cycle f1(5)-g2(14)-f3(21)-e4(28) if g2 (14) is vacated!
    vac = [home for _, home, _, _ in pawns]
    if 14 in vac:
        sl_act, sl_col, sl0, sl1, sl2, sl3 = 2, 1, 5, 14, 21, 28
    else:
        sl_act, sl_col, sl0, sl1, sl2, sl3 = 0, 0, 0, 0, 0, 0
    nid = len(items)
    items.append((pid, b.board_fen(), b.turn, b.castling_rights, z_home, dst, x, y, rmask, pawns))
    parts = [nid, cap2_mover, z_home, z_mid, dst, x, y, rmask, turn, r0, r1, r2, r3, u1, u2, v1,
             sl_act, sl_col, sl0, sl1, sl2, sl3, np]
    for col, home, mid, pdst in pawns: parts.extend([col, home, mid, pdst])
    out_in.append(' '.join(map(str, parts)))

(WORK / 'direct_fide70.in').write_text('\n'.join(out_in) + '\n')
with open(WORK / 'direct_fide70.in') as fin, open(WORK / 'direct_fide70.cert', 'w') as fout:
    proc = subprocess.run([str(WORK / 'astar_nxp_fide4')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
print(proc.stderr.strip())

# Verify!
def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

per_id = {}
for line in (WORK / 'direct_fide70.cert').read_text().splitlines():
    p = line.split(); nid, wt = int(p[0]), int(p[1])
    if p[2] != 'OK':
        per_id.setdefault(nid, {})[wt] = False
        continue
    moves = p[4:]
    pid, fen, turn, rights, z_home, dst, x, y, rmask, pawns = items[nid]
    target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
    target.castling_rights = rights
    b = c.Board(); b.turn = bool(wt)
    reps = Counter([full_key(b)])
    for u in moves:
        assert not b.is_game_over(claim_draw=False) and b.halfmove_clock < 150
        m = c.Move.from_uci(u)
        assert b.is_legal(m) and not b.is_castling(m), (nid, wt, u, b.fen())
        b.push(m)
        reps[full_key(b)] += 1; assert reps[full_key(b)] < 5
    assert b.board_fen() == target.board_fen() and b.turn == target.turn
    assert (b.castling_rights & target.castling_rights) == target.castling_rights
    assert not b.has_legal_en_passant() and b.halfmove_clock == 0
    per_id.setdefault(nid, {})[wt] = True

both = sum(1 for v in per_id.values() if v.get(0) and v.get(1))
rem15 = [items[nid] for nid, v in sorted(per_id.items()) if not (v.get(0) and v.get(1))]
print(f"Of 70 non-check targets: BOTH_clock0={both}, remaining={len(rem15)}")
for row in rem15:
    print("  REM:", row[0], c.square_name(row[4]), c.square_name(row[5]), c.square_name(row[6]), c.square_name(row[7]), row[8], row[1])
