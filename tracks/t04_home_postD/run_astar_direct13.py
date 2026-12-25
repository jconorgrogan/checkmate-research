"""Export all distinct direct Knight-takes-Pawn 13p targets (non-stationary & stationary),
run astar_remove (14-core OpenMP C++20), and verify EVERY returned path from chess.Board()!"""
import subprocess, time
from pathlib import Path
from collections import Counter
import chess as c
import solve_direct13_v3 as v3

assert __debug__

WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

def encode_problem(pid, target, z_home, x, y):
    rights_mask = sum((1 << j) for j, h in enumerate(H) if (target.castling_rights >> h) & 1)
    r = []
    for j, h in enumerate(H):
        color = c.BLACK if j < 2 else c.WHITE
        rooks = target.rooks & target.occupied_co[color]
        if (rooks >> h) & 1: r.append(0)
        elif (rooks >> (h ^ 1)) & 1: r.append(1)
        elif (rooks >> (h ^ 8)) & 1: r.append(2)
        else: raise AssertionError(f"Bad rook {target.fen()}")
    u1, u2 = sorted(target.pieces(2, c.BLACK))
    v1, = target.pieces(2, c.WHITE)
    
    pawns = []
    for color, skip_x in ((c.WHITE, None), (c.BLACK, x)):
        for pf, pt in v3.get_pawn_steps(target, color, z_home, skip_x=skip_x):
            mid = (pf + pt) // 2 if abs(pt - pf) == 16 else -1
            pawns.append((1 if color == c.WHITE else 0, pf, mid, pt))
    parts = [pid, z_home, x, y, rights_mask, int(target.turn), r[0], r[1], r[2], r[3], u1, u2, v1, len(pawns)]
    for col, home, mid, dst in pawns:
        parts.extend([col, home, mid, dst])
    return ' '.join(map(str, parts))

def run_batch(name, items, rem):
    t0 = time.time()
    in_path = WORK / f'{name}.in'
    out_path = WORK / f'{name}.cert'
    lines = []
    for pid, (fen, turn, rights, z_home, x, y, d) in enumerate(items):
        target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
        target.castling_rights = rights
        lines.append(encode_problem(pid, target, z_home, x, y))
    in_path.write_text('\n'.join(lines) + '\n')
    print(f"[{name}] Wrote {len(items)} problems in {time.time()-t0:.2f}s, running C++ astar_remove...")
    
    t1 = time.time()
    with open(in_path) as fin, open(out_path, 'w') as fout:
        proc = subprocess.run([str(WORK / 'astar_remove')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
    print(f"[{name}] C++ done in {time.time()-t1:.2f}s: {proc.stderr.strip()}")
    
    # Independently verify EVERY SINGLE PATH from chess.Board() for BOTH starters!
    t2 = time.time()
    ok_cnt = 0; fail_cnt = 0
    clks = Counter(); lens = Counter()
    max_full_len = 0
    fide_zero_clk = 0
    fails = []
    
    for line in out_path.read_text().splitlines():
        parts = line.split()
        pid = int(parts[0])
        if parts[1] != 'OK':
            fail_cnt += 1
            fails.append(items[pid])
            continue
        s_turn = bool(int(parts[2]))
        moves = parts[4:]
        fen, turn, rights, z_home, x, y, d = items[pid]
        target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
        target.castling_rights = rights
        # Replay from chess.Board() for BOTH starters first in (False, True)!
        for first in (False, True):
            full_moves = rem[(z_home, first, s_turn)] + moves
            b = c.Board()
            b.turn = first
            for u in full_moves:
                m = c.Move.from_uci(u)
                assert b.is_legal(m) and not b.is_castling(m), (pid, first, u, b.fen())
                b.push(m)
            assert b.board_fen() == target.board_fen(), (pid, b.fen(), target.fen())
            assert b.turn == target.turn
            assert (b.castling_rights & target.castling_rights) == target.castling_rights
            assert not b.has_legal_en_passant()
            if first == True:
                clks[b.halfmove_clock] += 1
                if b.halfmove_clock == 0:
                    fide_zero_clk += 1
                max_full_len = max(max_full_len, len(full_moves))
        ok_cnt += 1
    print(f"[{name}] PYTHON VERIFIED {ok_cnt}/{len(items)} from chess.Board() (both starters!) in {time.time()-t2:.2f}s; fails={fail_cnt}; max_len={max_full_len}; clocks={dict(sorted(clks.items())[:8])}")
    for f in fails[:15]:
        print("  FAIL:", f)
    return ok_cnt, fail_cnt, fails

def main():
    rem = v3.load_removed()
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    tasks_nonstat = {}
    tasks_stat = {}
    for tag in tags:
        for line in (v3.LATE_DIR / f'{tag}.vleft').read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = v3.decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights or v3.min_blocked_pawns(a) != 13 or v3.is_forced3(a):
                    continue
                dst = m.to_square; mover = 'L' if b.turn else 'U'
                is_home = (dst < 16 if mover == 'U' else dst >= 48)
                z_home = (8 if mover == 'U' else 48) + dst % 8
                k = (a.board_fen(), a.turn, a.castling_rights, z_home)
                val = (a.board_fen(), a.turn, a.castling_rights, z_home, x, y, d)
                if is_home:
                    if k not in tasks_stat: tasks_stat[k] = val
                else:
                    if k not in tasks_nonstat: tasks_nonstat[k] = val

    run_batch('nonstat', list(tasks_nonstat.values()), rem)
    run_batch('stat', list(tasks_stat.values()), rem)

if __name__ == '__main__':
    main()
