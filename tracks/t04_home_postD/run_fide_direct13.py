"""Test exact FIDE halfmove_clock==0 closure on the 1,267 remaining direct N x P targets
using astar_nxp_fide.cpp (N x P as last move!), and inspect any residual for depth-1 continuation closure."""
import subprocess, time
from pathlib import Path
from collections import Counter
import chess as c
import solve_direct13_v3 as v3

assert __debug__
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

# Candidate 3-cycle sliders unlocked by a vacated home pawn square
SLIDERS_BY_PAWN = {
    9:  (1, 2, 9, 16),    # b2 -> c1-b2-a3
    10: (1, 3, 10, 17),   # c2 -> d1-c2-b3
    11: (1, 2, 11, 20),   # d2 -> c1-d2-e3
    12: (1, 5, 12, 19),   # e2 -> f1-e2-d3
    14: (1, 5, 14, 23),   # g2 -> f1-g2-h3
    49: (0, 58, 49, 40),  # b7 -> c8-b7-a6
    50: (0, 59, 50, 41),  # c7 -> d8-c7-b6
    51: (0, 58, 51, 44),  # d7 -> c8-d7-e6
    52: (0, 61, 52, 43),  # e7 -> f8-e7-d6
    54: (0, 61, 54, 47),  # g7 -> f8-g7-h6
}

def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

def main():
    t0 = time.time()
    # Map (fen, turn, rights, z_home) -> (t, x, y, d, dst)
    meta = {}
    for tag in ['01','02','10','11','12','20','21','22']:
        for line in (v3.LATE_DIR / f'{tag}.vleft').read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = v3.decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights or v3.min_blocked_pawns(a) != 13 or v3.is_forced3(a):
                    continue
                dst = m.to_square; mover = 'L' if b.turn else 'U'
                z_home = (8 if mover == 'U' else 48) + dst % 8
                k = (a.board_fen(), a.turn, a.castling_rights, z_home)
                if k not in meta:
                    meta[k] = (t, x, y, d, dst, 0 if mover == 'U' else 1)

    # Collect the 1,267 clock>0 direct targets from nonstat.cert + stat.cert
    items = []
    in_lines = []
    for name in ('nonstat', 'stat'):
        in_l = (WORK / f'{name}.in').read_text().splitlines()
        ct_l = (WORK / f'{name}.cert').read_text().splitlines()
        for il, cl in zip(in_l, ct_l):
            p = cl.split(); ip = il.split()
            z_home = int(ip[1]); s_turn = bool(int(p[2])); moves = p[4:]
            b = c.Board(); b.remove_piece_at(z_home); b.turn = s_turn
            for u in moves: b.push_uci(u)
            if b.halfmove_clock == 0: continue
            rmask = int(ip[4])
            rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
            k = (b.board_fen(), b.turn, rights, z_home)
            t, x, y, d, dst, cap2_mover = meta[k]
            z_mid = (z_home + dst) // 2 if abs(dst - z_home) == 16 else -1
            # Extract other pawn steps
            pawns = []
            for color, skip_x in ((c.WHITE, None), (c.BLACK, x)):
                for pf, pt in v3.get_pawn_steps(b, color, z_home, skip_x=skip_x):
                    mid = (pf + pt) // 2 if abs(pt - pf) == 16 else -1
                    pawns.append((1 if color == c.WHITE else 0, pf, mid, pt))
            # Pick an unlocked 3-cycle slider if any pawn (in pawns or z_home if dst!=z_home) unlocks one!
            sl_act, sl_col, sl0, sl1, sl2 = 0, 0, 0, 0, 0
            vacated = [pf for _, pf, _, _ in pawns]
            if dst != z_home: vacated.append(z_home)
            for vp in vacated:
                if vp in SLIDERS_BY_PAWN:
                    sl_act = 1
                    sl_col, sl0, sl1, sl2 = SLIDERS_BY_PAWN[vp]
                    break
            rs = []
            for j, h in enumerate(H):
                col = c.BLACK if j < 2 else c.WHITE
                rk = b.rooks & b.occupied_co[col]
                if (rk >> h) & 1: rs.append(0)
                elif (rk >> (h ^ 1)) & 1: rs.append(1)
                elif (rk >> (h ^ 8)) & 1: rs.append(2)
                else: raise AssertionError(b.fen())
            u1, u2 = sorted(b.pieces(2, c.BLACK))
            v1, = b.pieces(2, c.WHITE)
            pid = len(items)
            items.append((name, t, x, y, d, z_home, dst, b.board_fen(), b.turn, rights, b.halfmove_clock))
            parts = [pid, cap2_mover, z_home, z_mid, dst, x, y, rmask, int(b.turn),
                     rs[0], rs[1], rs[2], rs[3], u1, u2, v1,
                     sl_act, sl_col, sl0, sl1, sl2, len(pawns)]
            for col, home, mid, pdst in pawns:
                parts.extend([col, home, mid, pdst])
            in_lines.append(' '.join(map(str, parts)))

    print(f"Collected {len(items)} clock>0 direct targets in {time.time()-t0:.2f}s")
    in_path = WORK / 'direct_fide1267.in'
    out_path = WORK / 'direct_fide1267.cert'
    in_path.write_text('\n'.join(in_lines) + '\n')

    t1 = time.time()
    with open(in_path) as fin, open(out_path, 'w') as fout:
        proc = subprocess.run([str(WORK / 'astar_nxp_fide')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
    print(f"C++ astar_nxp_fide done in {time.time()-t1:.2f}s: {proc.stderr.strip()}")

    # Verify all returned games from chess.Board() with FULL FIDE rules!
    solved_both = 0; solved_one = 0; solved_none = 0
    per_pid = {}
    max_rep = 0; max_len = 0
    for line in out_path.read_text().splitlines():
        parts = line.split()
        pid, wt = int(parts[0]), int(parts[1])
        if parts[2] != 'OK':
            per_pid.setdefault(pid, {})[wt] = False
            continue
        moves = parts[4:]
        name, t, x, y, d, z_home, dst, fen, turn, rights, old_clk = items[pid]
        target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
        target.castling_rights = rights
        b = c.Board(); b.turn = bool(wt)
        reps = Counter([full_key(b)])
        for u in moves:
            assert not b.is_game_over(claim_draw=False)
            assert b.halfmove_clock < 150
            m = c.Move.from_uci(u)
            assert b.is_legal(m) and not b.is_castling(m), (pid, wt, u, b.fen())
            b.push(m)
            reps[full_key(b)] += 1
            assert reps[full_key(b)] < 5
        assert not b.is_game_over(claim_draw=False)
        assert b.board_fen() == target.board_fen()
        assert b.turn == target.turn
        assert (b.castling_rights & target.castling_rights) == target.castling_rights
        assert not b.has_legal_en_passant()
        assert b.halfmove_clock == 0, (pid, wt, b.halfmove_clock)
        max_rep = max(max_rep, max(reps.values()))
        max_len = max(max_len, len(moves))
        per_pid.setdefault(pid, {})[wt] = True

    rem_cats = Counter()
    for pid, res in per_pid.items():
        if res.get(0) and res.get(1):
            solved_both += 1
        elif res.get(0) or res.get(1):
            solved_one += 1
            name, t, x, y, d, z_home, dst, fen, turn, rights, old_clk = items[pid]
            tb = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
            rem_cats[(name, t, tb.is_check(), c.square_name(x), c.square_name(y), c.square_name(d), c.square_name(dst), old_clk)] += 1
        else:
            solved_none += 1
            print("NONE:", items[pid])

    print(f"FIDE Depth-0 N x P results (of {len(items)}): BOTH={solved_both}, ONE={solved_one}, NONE={solved_none}, max_rep={max_rep}, max_len={max_len}")
    print("Remaining ONE-starter clock>0 breakdown:")
    for k, v in rem_cats.most_common(30):
        print(' ', k, v)

if __name__ == '__main__':
    main()
