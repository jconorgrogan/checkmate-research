"""Test Depth-1 FIDE closure (clock <= 1) for ALL 626 check targets after Ke1-f2!"""
import subprocess, time
from pathlib import Path
from collections import Counter
import chess as c
import solve_direct13_v3 as v3

assert __debug__
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

def main():
    rem = v3.load_removed()
    in_l = (WORK / 'direct_fide1267.in').read_text().splitlines()
    ct_l = (WORK / 'direct_fide1267.cert').read_text().splitlines()
    res = {}
    for line in ct_l:
        p = line.split(); res.setdefault(int(p[0]), {})[int(p[1])] = (p[2] == 'OK')
        
    kf2_items = []
    kf2_in = []
    for pid, d in sorted(res.items()):
        if d.get(0) and d.get(1): continue
        ip = in_l[pid].split()
        cap2_mover, z_home, z_mid, dst, x, y, rmask, turn = map(int, ip[1:9])
        r0, r1, r2, r3, u1, u2, v1 = map(int, ip[9:16])
        np = int(ip[21])
        b = c.Board()
        b.remove_piece_at(z_home)
        for sq in (1,6,57,62): b.remove_piece_at(sq)
        b.set_piece_at(y, b.remove_piece_at(x))
        for i in range(np):
            col, home, mid, pdst = map(int, ip[22+4*i:26+4*i])
            b.set_piece_at(pdst, b.remove_piece_at(home))
        for j, rv in enumerate((r0,r1,r2,r3)):
            h = H[j]
            if rv == 1: b.set_piece_at(h^1, b.remove_piece_at(h))
            elif rv == 2: b.set_piece_at(h^8, b.remove_piece_at(h))
        b.set_piece_at(u1, c.Piece(2, False))
        b.set_piece_at(u2, c.Piece(2, False))
        b.set_piece_at(v1, c.Piece(2, True))
        b.turn = bool(turn)
        b.castling_rights = sum(1 << H[j] for j in range(4) if (rmask >> j) & 1)
        if not b.is_check():
            continue
        # Verify EVERY legal reply preserving rights is either a capture or e1f2!
        quiet_replies = []
        for m in b.legal_moves:
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights == b.castling_rights and not b.is_capture(m):
                quiet_replies.append(m.uci())
        assert quiet_replies == ['e1f2'], (pid, quiet_replies)
        q = b.copy(stack=False); q.push_uci('e1f2')
        assert not q.is_check()
        kpid = len(kf2_items)
        kf2_items.append((pid, z_home, q.board_fen(), q.turn, q.castling_rights))
        parts = [kpid, z_home, x, y, rmask, int(q.turn), r0, r1, r2, r3, u1, u2, v1, np] + ip[22:]
        kf2_in.append(' '.join(map(str, parts)))

    print(f"Exported {len(kf2_items)} Ke1-f2 Depth-1 FIDE targets")
    (WORK / 'kf2_626.in').write_text('\n'.join(kf2_in) + '\n')
    with open(WORK / 'kf2_626.in') as fin, open(WORK / 'kf2_626.cert', 'w') as fout:
        proc = subprocess.run([str(WORK / 'astar_kf2_fide')], stdin=fin, stdout=fout, stderr=subprocess.PIPE, text=True, check=True)
    print(proc.stderr.strip())
    
    # Verify ALL 626 * 2 = 1,252 games from chess.Board() with FULL FIDE rules!
    ok = 0; fails = []
    clks = Counter(); max_rep = 0; max_len = 0
    for line in (WORK / 'kf2_626.cert').read_text().splitlines():
        p = line.split(); kpid = int(p[0])
        if p[1] != 'OK': fails.append(kf2_items[kpid]); continue
        s_turn = bool(int(p[2])); moves = p[4:]
        pid, z_home, fen, turn, rights = kf2_items[kpid]
        target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
        target.castling_rights = rights
        for first in (False, True):
            full_m = rem[(z_home, first, s_turn)] + moves
            b = c.Board(); b.turn = first
            reps = Counter([full_key(b)])
            for u in full_m:
                assert not b.is_game_over(claim_draw=False) and b.halfmove_clock < 150
                m = c.Move.from_uci(u)
                assert b.is_legal(m) and not b.is_castling(m)
                b.push(m)
                reps[full_key(b)] += 1
                assert reps[full_key(b)] < 5
            assert not b.is_game_over(claim_draw=False)
            assert b.board_fen() == target.board_fen() and b.turn == target.turn
            assert (b.castling_rights & target.castling_rights) == target.castling_rights
            assert not b.has_legal_en_passant()
            assert b.halfmove_clock <= 1, (kpid, b.halfmove_clock)
            clks[b.halfmove_clock] += 1
            max_rep = max(max_rep, max(reps.values()))
            max_len = max(max_len, len(full_m))
        ok += 1
    print(f"VERIFIED Ke1-f2 Depth-1 FIDE: {ok}/{len(kf2_items)} (fails={len(fails)}), clocks={dict(clks)}, max_rep={max_rep}, max_len={max_len}")
    for f in fails[:10]: print("  FAIL:", f)

if __name__ == '__main__':
    main()
