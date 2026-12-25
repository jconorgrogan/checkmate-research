"""Fast targeted test of v3 ONLY on the 781 non-stationary targets missed by v2."""
import time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import solve_direct13_v2 as v2
import solve_direct13_v3 as v3
import chess as c

def solve_fast(args):
    # Try v2 first (takes ~0.5ms on 88% of targets!)
    r = v2.solve_one(args)
    if r[0] != 'FAIL':
        return r
    # Otherwise try v3 with capped attempts per strategy!
    fen, turn, rights, z_home, x, y, d = args
    target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
    target.castling_rights = rights
    u_knights = list(c.scan_forward(target.knights & target.occupied_co[c.BLACK]))
    v_knights = list(c.scan_forward(target.knights & target.occupied_co[c.WHITE]))
    v_sq = v_knights[0]
    w_pawns = v3.get_pawn_steps(target, c.WHITE, z_home)
    b_pawns = v3.get_pawn_steps(target, c.BLACK, z_home, skip_x=x)
    w_rooks = v3.get_rook_moves(target, c.WHITE)
    b_rooks = v3.get_rook_moves(target, c.BLACK)
    w_end_nk = target.occupied_co[c.WHITE] & ~target.knights
    b_end_nk = (target.occupied_co[c.BLACK] & ~target.knights) | (1 << x)
    all_end_nk = w_end_nk | b_end_nk

    # Try v3 Strategy 1 (X x Y last)
    if target.turn == True and not target.piece_at(x) and not target.is_check():
        res = v3.build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                              (v_sq, y), u_knights, [(x, y)], True)
        if res is not None: return ('v3_strat1', res)

    # Try v3 Strategy 4 (turn == False, L_N_x_P)
    if target.turn == False:
        if not target.is_check() and not target.piece_at(x):
            for pf, pt in w_pawns:
                wp_pre = [p for p in w_pawns if p != (pf, pt)]
                res = v3.build_staged(z_home, target, x, y, wp_pre, b_pawns, w_rooks, b_rooks,
                                      (v_sq, y), u_knights, [(x, y), (pf, pt)], False)
                if res is not None: return ('v3_strat4_pawn', res)
        if not target.piece_at(x) or v_sq == x:
            for v_prev in v3.KNIGHT_NEIGH[v_sq]:
                if v_prev in (u_knights[0], u_knights[1], y, x) or ((all_end_nk >> v_prev) & 1): continue
                if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
                res = v3.build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                      (v_prev, y), u_knights, [(x, y), (v_prev, v_sq)], False)
                if res is not None: return ('v3_strat4_knight', res)
        if not target.is_check() and not target.piece_at(x):
            for rf, rt in w_rooks:
                wr_pre = [r for r in w_rooks if r != (rf, rt)]
                res = v3.build_staged(z_home, target, x, y, w_pawns, b_pawns, wr_pre, b_rooks,
                                      (v_sq, y), u_knights, [(x, y), (rf, rt)], False)
                if res is not None: return ('v3_strat4_rook', res)

    # Try v3 Strategy 2 (capped cleanly)
    if target.turn == True and v_sq != x:
        chk_knights = [sq for sq in u_knights if (c.BB_KNIGHT_ATTACKS[c.E1] >> sq) & 1]
        x_knights = [sq for sq in u_knights if sq == x]
        cand_last_u = chk_knights if chk_knights else (x_knights if x_knights else u_knights)
        for u_last in cand_last_u:
            u_other = u_knights[0] if u_knights[1] == u_last else u_knights[1]
            if u_other == x: continue
            u_prevs = [p for p in v3.KNIGHT_NEIGH[u_last]
                       if p not in (u_other, v_sq, y, x) and not ((all_end_nk >> p) & 1)
                       and not ((c.BB_KNIGHT_ATTACKS[c.E1] >> p) & 1)]
            for u_prev in u_prevs[:3]:
                for pf, pt in w_pawns:
                    wp_pre = [p for p in w_pawns if p != (pf, pt)]
                    res = v3.build_staged(z_home, target, x, y, wp_pre, b_pawns, w_rooks, b_rooks,
                                          (v_sq, y), (u_other, u_prev), [(x, y), (pf, pt), (u_prev, u_last)], True)
                    if res is not None: return ('v3_strat2_pawn', res)
                for rf, rt in w_rooks:
                    wr_pre = [r for r in w_rooks if r != (rf, rt)]
                    res = v3.build_staged(z_home, target, x, y, w_pawns, b_pawns, wr_pre, b_rooks,
                                          (v_sq, y), (u_other, u_prev), [(x, y), (rf, rt), (u_prev, u_last)], True)
                    if res is not None: return ('v3_strat2_rook', res)
                for v_prev in v3.KNIGHT_NEIGH[v_sq]:
                    if v_prev in (u_other, u_prev, y, x) or ((all_end_nk >> v_prev) & 1): continue
                    if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
                    res = v3.build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                          (v_prev, y), (u_other, u_prev), [(x, y), (v_prev, v_sq), (u_prev, u_last)], True)
                    if res is not None: return ('v3_strat2_knight', res)
                    break
                for rh in (0, 7):
                    if not ((target.castling_rights >> rh) & 1) and (target.rooks & target.occupied_co[c.WHITE] & (1 << rh)):
                        for alt in (rh ^ 1, rh ^ 8):
                            if not ((target.occupied >> alt) & 1):
                                res = v3.build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks + [(rh, alt)], b_rooks,
                                                      (v_sq, y), (u_other, u_prev), [(x, y), (alt, rh), (u_prev, u_last)], True)
                                if res is not None: return ('v3_strat2_urook', res)

    return ('FAIL', args)

def main():
    t0 = time.time()
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    tasks = {}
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
                if (dst < 16 if mover == 'U' else dst >= 48): continue
                z_home = (8 if mover == 'U' else 48) + dst % 8
                k = (a.board_fen(), a.turn, a.castling_rights, z_home)
                if k not in tasks:
                    tasks[k] = (a.board_fen(), a.turn, a.castling_rights, z_home, x, y, d)

    with ProcessPoolExecutor(max_workers=12) as pool:
        results = list(pool.map(solve_fast, tasks.values(), chunksize=64))
    st = Counter(); clks = Counter(); fails = []
    for tag_res, payload in results:
        st[tag_res] += 1
        if tag_res == 'FAIL': fails.append(payload)
        else: clks[payload[2]] += 1
    print(f"DONE ({len(tasks)}) in {time.time()-t0:.2f}s: {st}")
    print(f"Clocks: {clks}, Fails: {len(fails)}")
    for f in fails[:25]:
        print("  FAIL:", f)

if __name__ == '__main__':
    main()
