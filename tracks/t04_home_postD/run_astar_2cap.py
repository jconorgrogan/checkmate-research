"""Export all 3,999 distinct forced-knight-check 13p targets, run astar_2cap (14 cores),
and verify EVERY returned White-first AND Black-first game from chess.Board() with FIDE checks!"""
import subprocess, time
from pathlib import Path
from collections import Counter
import chess as c
import solve_forced13 as sf

assert __debug__

WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

def get_extra_pawns(target, x, y, B, Z):
    """Extract straight pawn pushes excluding X->Y and B->Z."""
    pawns_out = []
    # White pawns (excluding B->Z)
    wp = target.pawns & target.occupied_co[c.WHITE]
    for f in range(8):
        hsq = 8 + f
        if hsq == B: continue
        # Check if hsq still has a White pawn
        if (wp >> hsq) & 1:
            continue
        # On file Z%8, Z holds the captured pawn from B! Remove Z when checking file Z%8's own pawn!
        fp = [sq for sq in c.scan_forward(wp & c.BB_FILES[f]) if sq != Z]
        assert len(fp) == 1, f"W file {f} fp={fp} Z={Z} {target.fen()}"
        dst = fp[0]
        mid = (hsq + dst) // 2 if abs(dst - hsq) == 16 else -1
        pawns_out.append((1, hsq, mid, dst))
    # Black pawns (excluding X->Y)
    bp = target.pawns & target.occupied_co[c.BLACK]
    for f in range(8):
        hsq = 48 + f
        if hsq == x: continue
        if (bp >> hsq) & 1:
            continue
        fp = [sq for sq in c.scan_forward(bp & c.BB_FILES[f]) if sq != y]
        assert len(fp) == 1, f"B file {f} fp={fp} y={y} {target.fen()}"
        dst = fp[0]
        mid = (hsq + dst) // 2 if abs(dst - hsq) == 16 else -1
        pawns_out.append((0, hsq, mid, dst))
    return pawns_out

def main():
    t0 = time.time()
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    targets = {}
    for tag in tags:
        for line in (sf.LATE_DIR / f'{tag}.vleft').read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = sf.decode_late(t, x, y, d, r, u, v)
            for m in b.legal_moves:
                p = sf.step_quiet(b, m)
                if p is None: continue
                if p.is_check() and not p.is_checkmate() and all(sf.step_quiet(p, n) is None for n in p.legal_moves):
                    for n in p.legal_moves:
                        a = p.copy(stack=False); a.push(n)
                        if a.castling_rights != p.castling_rights or sf.min_blocked_pawns(a) != 13: continue
                        k = (a.board_fen(), a.turn, a.castling_rights)
                        if k not in targets:
                            targets[k] = (a.board_fen(), a.turn, a.castling_rights, x, y, n.from_square, n.to_square, d)
                            
    items = list(targets.values())
    print(f"Collected {len(items)} distinct forced-knight-check 13p targets in {time.time()-t0:.2f}s")
    
    in_lines = []
    for pid, (fen, turn, rights, x, y, B, Z, d) in enumerate(items):
        a = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
        a.castling_rights = rights
        rmask = sum((1 << j) for j, h in enumerate(H) if (rights >> h) & 1)
        rs = []
        for j, h in enumerate(H):
            col = c.BLACK if j < 2 else c.WHITE
            rk = a.rooks & a.occupied_co[col]
            if (rk >> h) & 1: rs.append(0)
            elif (rk >> (h ^ 1)) & 1: rs.append(1)
            elif (rk >> (h ^ 8)) & 1: rs.append(2)
            else: raise AssertionError(a.fen())
        u1, = a.pieces(2, c.BLACK)
        v1, = a.pieces(2, c.WHITE)
        pawns = get_extra_pawns(a, x, y, B, Z)
        parts = [pid, x, y, B, Z, rmask, int(turn), rs[0], rs[1], rs[2], rs[3], u1, v1, len(pawns)]
        for col, home, mid, dst in pawns:
            parts.extend([col, home, mid, dst])
        in_lines.append(' '.join(map(str, parts)))
        
    in_path = WORK / 'forced13_2cap.in'
    out_path = WORK / 'forced13_2cap.cert'
    in_path.write_text('\n'.join(in_lines) + '\n')
    
    t1 = time.time()
    with open(in_path) as fin, open(out_path, 'w') as fout:
        proc = subprocess.run([str(WORK / 'astar_2cap')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
    print(f"C++ astar_2cap done in {time.time()-t1:.2f}s:\n{proc.stderr.strip()}")
    
    # Independently verify EVERY SINGLE GAME from chess.Board() with FULL FIDE rules!
    t2 = time.time()
    ok_games = 0; fails = []
    clks = Counter(); max_len = 0; max_rep = 0
    for line in out_path.read_text().splitlines():
        parts = line.split()
        pid = int(parts[0]); wt = int(parts[1])
        if parts[2] != 'OK':
            fails.append((pid, wt, items[pid]))
            continue
        moves = parts[5:]
        fen, turn, rights, x, y, B, Z, d = items[pid]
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
            assert reps[full_key(b)] < 5, (pid, wt, '5-fold!')
        assert not b.is_game_over(claim_draw=False)
        assert b.board_fen() == target.board_fen()
        assert b.turn == target.turn
        assert (b.castling_rights & target.castling_rights) == target.castling_rights
        assert not b.has_legal_en_passant()
        clks[b.halfmove_clock] += 1
        max_len = max(max_len, len(moves))
        max_rep = max(max_rep, max(reps.values()))
        ok_games += 1
    print(f"PYTHON FIDE-VERIFIED {ok_games}/{len(items)*2} games in {time.time()-t2:.2f}s; fails={len(fails)}; max_len={max_len}; max_rep={max_rep}; clocks={dict(sorted(clks.items()))}")
    for f in fails[:20]:
        print("  FAIL:", f)

if __name__ == '__main__':
    main()
