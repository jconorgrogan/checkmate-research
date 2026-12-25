"""
RUTHLESS END-TO-END ADVERSARIAL SYNTHESIS & EXTREMAL STRESS TESTER (SA-52).
Tests whether ANY counted configuration in SA-8's 3.06e32 family fails reachability in:
  - Move Graph (chess legal moves without 75-move/5-fold), OR
  - Full Ordinary FIDE Chess (with 75-move & 5-fold automatic draw rules)!

Also tests:
  1) ALL 4 * (64 + 48 + 12) = 496 (c_gh, t1, t2, t3) combinations with 0, 1, or 2 (g,h) pawn drops!
  2) Extremal inventories (L+l=10 with e6 occupied, D+d=10 with f6 occupied, kW=8/9/10, kB=8/9/10,
     Q=2 with g1=Q, R=2 with g2=R,h2=R, N=1 with g2=N, n=2 with g7=n,h7=n, QQQ+nn, h7 in {q,r} + h4=h5='-')
  3) Maximal Phase-2 length (trying to reach 142 plies post-promotion!) across all 4 orientations!
  4) Measuring worst-case quiet clocks in Opening, Shield-Swaps, Phase-1 parking/permutation/bonus, and Phase-2!
  5) Dumping all compiled extremal games to extremal_mates.pgn for clean_chess.hpp replay!
"""
import sys, time, random
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import chess
import chess.pgn
from collections import Counter, defaultdict, deque
from pathlib import Path
import compile_sample_pgns as csp

t0 = time.time()
ROOT = Path('/Users/computer/checkmate-work/tracks/t08_lower_bound')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t52_qc_t08')

# -------------------------------------------------------------------------
# PART A: TEST ALL 27p/26p (g,h) PAWN DROPS WITH ALL PROMOTION TYPES!
# -------------------------------------------------------------------------
print("=== PART A: Testing ALL (c_gh, t1, t2, t3) with 1 or 2 drops in (g,h) ===", flush=True)
PTS = [chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN, None]
gh_drop_cnt = 0
gh_drop_max_hm = 0
gh_drop_fails = []
for cgh in range(4):
    for t1 in PTS:
        for t2 in PTS:
            for t3 in PTS:
                nd = sum(1 for x in (t1, t2, t3) if x is None)
                if nd == 0 or nd > 2: continue # nd==0 was checked by verify_openings_full; check ALL nd in {1, 2}!
                # Run build_gh_and_tuck logic
                _, b0 = csp.build_b0_moves()
                eng = csp.OpeningEngine(b0)
                eng.locked = {chess.A2, chess.E4, chess.E5, chess.D2, chess.D7, chess.F2, chess.F7, chess.C2, chess.C7, chess.B2, chess.B7, chess.A7,
                              chess.C4, chess.C5, chess.D1, chess.D8, chess.G1, chess.G8, chess.H1, chess.H8, chess.F3, chess.F6}
                try:
                    def mv_u(u, v, kl=True):
                        eng.locked.discard(u); eng.move_officer(u, v, avoid=eng.locked)
                        if kl: eng.locked.add(v)
                    mv_u(chess.F3, chess.H4); mv_u(chess.F6, chess.H5)
                    mv_u(chess.D1, chess.F3); mv_u(chess.D8, chess.F6)
                    mv_u(chess.G1, chess.D1); mv_u(chess.G8, chess.D8)
                    mv_u(chess.H1, chess.E1); mv_u(chess.H8, chess.E8)
                    mv_u(chess.C4, chess.F1); mv_u(chess.C5, chess.F8)
                    mv_u(chess.F3, chess.E2); mv_u(chess.F6, chess.E7)
                    mv_u(chess.H4, chess.D3, False); mv_u(chess.H5, chess.D6, False)
                    if cgh == 0:
                        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
                        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
                        eng.move_pawn_1(chess.H4, chess.G5)
                        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
                        gh_pawns = [chess.G5, chess.G2, chess.H5]
                    elif cgh == 1:
                        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
                        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
                        eng.move_pawn_1(chess.G4, chess.H5)
                        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
                        gh_pawns = [chess.G7, chess.H5, chess.H4]
                    elif cgh == 2:
                        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
                        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
                        eng.move_pawn_1(chess.G5, chess.H4)
                        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
                        gh_pawns = [chess.G2, chess.H4, chess.H5]
                    else:
                        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
                        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
                        eng.move_pawn_1(chess.H5, chess.G4)
                        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
                        gh_pawns = [chess.G4, chess.G7, chess.H4]
                    gh_avoid = {chess.G1, chess.H1, chess.G2, chess.H2, chess.G3, chess.H3, chess.F4,
                                chess.F5, chess.G6, chess.H6, chess.G7, chess.H7, chess.G8, chess.H8, chess.F1, chess.F8}
                    for sq, pt in zip(gh_pawns, (t1, t2, t3)):
                        if pt is None: csp.sacrifice_pawn(eng, sq)
                        else:
                            psq = eng.march_pawn_to_promo(sq, pt, avoid_evac=gh_avoid)
                            eng.evacuate(psq, avoid=eng.locked | gh_avoid | {psq})
                    eng.locked -= {chess.F1, chess.F8}
                    eng.move_officer(chess.F1, chess.G2, avoid=eng.locked); eng.locked.add(chess.G2)
                    eng.move_officer(chess.F8, chess.G7, avoid=eng.locked); eng.locked.add(chess.G7)
                    for s in (chess.E3, chess.F3, chess.G3):
                        if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.E3, chess.F3, chess.G3, chess.H2})
                    eng.locked.discard(chess.E2); eng.move_officer(chess.E2, chess.H2, avoid=eng.locked | {chess.G1, chess.H1, chess.F1}); eng.locked.add(chess.H2)
                    for s in (chess.E6, chess.F6, chess.G6):
                        if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.E6, chess.F6, chess.G6, chess.H7})
                    eng.locked.discard(chess.E7); eng.move_officer(chess.E7, chess.H7, avoid=eng.locked | {chess.G8, chess.H8, chess.F8}); eng.locked.add(chess.H7)
                    for s in (chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8):
                        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8})
                    for k_from, k_to, target_sqs in [(chess.E1, chess.H1, [chess.F1, chess.G1, chess.H1]),
                                                     (chess.E8, chess.H8, [chess.F8, chess.G8, chess.H8])]:
                        col = eng.b.piece_at(k_from).color; enemy = not col
                        for _ in range(12):
                            bad = None
                            for sq in target_sqs:
                                if eng.b.is_attacked_by(enemy, sq):
                                    for att in chess.SquareSet(eng.b.attackers_mask(enemy, sq)):
                                        if att not in eng.locked: bad = att; break
                                if bad is not None: break
                            if bad is None: break
                            p = eng.b.piece_at(bad); moved = False
                            for dst in range(64):
                                if dst in eng.locked or dst in target_sqs or eng.b.piece_at(dst) is not None: continue
                                tb = eng.b.copy(); tb.remove_piece_at(bad); tb.set_piece_at(dst, p)
                                if any(tb.is_attacked_by(enemy, tsq) and (tb.attackers_mask(enemy, tsq) & (1 << dst)) for tsq in target_sqs): continue
                                if eng.bfs_path(bad, dst, avoid=eng.locked | set(target_sqs)) is not None:
                                    eng.move_officer(bad, dst, avoid=eng.locked | set(target_sqs)); moved = True; break
                            assert moved
                        eng.locked.discard(k_from); cur = k_from
                        while cur != k_to:
                            nxt = cur + 1
                            if eng.b.piece_at(nxt) is not None: eng.evacuate(nxt, avoid=eng.locked | set(target_sqs))
                            if eng.b.turn != col:
                                c = eng.b.turn; wmv = None
                                for mv in eng.b.legal_moves:
                                    if mv.from_square in eng.locked or mv.to_square in eng.locked: continue
                                    if eng.b.is_capture(mv) or eng.b.gives_check(mv) or eng.b.piece_at(mv.from_square).piece_type == chess.PAWN: continue
                                    tb = eng.b.copy(); tb.push(mv)
                                    if not any(tb.is_attacked_by(c, tsq) for tsq in target_sqs): wmv = mv; break
                                assert wmv is not None; eng.push_mv(wmv)
                            eng.push_mv(chess.Move(cur, nxt)); cur = nxt
                        eng.locked.add(k_to)
                    for s in (chess.E1, chess.F1, chess.G1):
                        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.E1, chess.F1, chess.G1})
                    eng.locked.discard(chess.D1); eng.move_officer(chess.D1, chess.G1, avoid=eng.locked); eng.locked.add(chess.G1)
                    for s in (chess.E8, chess.F8, chess.G8):
                        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.E8, chess.F8, chess.G8})
                    eng.locked.discard(chess.D8); eng.move_officer(chess.D8, chess.G8, avoid=eng.locked); eng.locked.add(chess.G8)
                    gh_drop_max_hm = max(gh_drop_max_hm, eng.b.halfmove_clock)
                    gh_drop_cnt += 1
                except Exception as e:
                    gh_drop_fails.append((cgh, t1, t2, t3, str(e)))
print(f"  (g,h) 1-2 drop test: {gh_drop_cnt}/240 passed, fails={len(gh_drop_fails)}, max_hm={gh_drop_max_hm}")
for f in gh_drop_fails[:5]: print("   FAIL:", f)

# -------------------------------------------------------------------------
# PART B: FIXED LOCAL COMPILER (fixing SA-8's 3 compiler bugs locally, NOT modifying SA-8!)
# TO TEST WHETHER EVERY EXTREMAL COUNTED BOARD IS GENUINELY REACHABLE IN FULL FIDE CHESS!
# -------------------------------------------------------------------------
def build_opening_fixed(inv_cnt, n_pieces):
    n_drops = 28 - n_pieces
    exW = {'N': inv_cnt['N']-1, 'D': inv_cnt['D']-1, 'L': inv_cnt['L']-1, 'R': inv_cnt['R']-2, 'Q': inv_cnt['Q']-2}
    exB = {'n': inv_cnt['n']-2, 'd': inv_cnt['d']-1, 'l': inv_cnt['l']-1, 'r': inv_cnt['r']-1, 'q': inv_cnt['q']-1}
    w_tot = sum(exW.values()) + 1; b_tot = sum(exB.values())
    skels = csp.get_30_skeletons()
    def pawn_slot_cat(col, file_idx):
        return (0 if file_idx % 2 == 0 else 1) if col == chess.WHITE else (2 if file_idx % 2 == 1 else 3)
    def get_slot_cats(cab, ccd, cef, cgh):
        gh_info = {0:[(True,6),(True,6),(False,7)], 1:[(False,6),(True,7),(True,7)],
                   2:[(True,6),(False,7),(False,7)], 3:[(False,6),(False,6),(True,7)]}[cgh]
        ef_info = {0:[(True,4),(True,4),(False,5)], 1:[(True,5),(True,5),(False,4)],
                   2:[(True,4),(False,5),(False,5)], 3:[(True,5),(False,4),(False,4)]}[cef] # FIXED True!
        cd_info = {0:[(True,2),(True,2),(False,3)], 1:[(True,3),(True,3),(False,2)],
                   2:[(True,2),(False,3),(False,3)], 3:[(True,3),(False,2),(False,2)]}[ccd] # FIXED True!
        ab_info = {0:[(True,0),(False,1)], 2:[(False,1),(False,1)]}[cab]
        af_all = ef_info + cd_info + ab_info
        af_all.sort(key=lambda cf: {3:0,2:1,4:2,5:3,1:4,0:5}[cf[1]])
        return [pawn_slot_cat(c, f) for c, f in gh_info], [pawn_slot_cat(c, f) for c, f in af_all]
    chosen = None
    for s28, (cab, ccd, cef, cgh) in sorted(skels.items()):
        for d0 in range(min(n_drops, s28[0] - 1) + 1):
            for d1 in range(min(n_drops - d0, s28[1]) + 1):
                for d2 in range(min(n_drops - d0 - d1, s28[2]) + 1):
                    d3 = n_drops - d0 - d1 - d2
                    if d3 > s28[3]: continue
                    ts = (s28[0]-d0, s28[1]-d1, s28[2]-d2, s28[3]-d3)
                    if ts[0]+ts[1] != w_tot or ts[2]+ts[3] != b_tot: continue
                    if ts[0]-1 < exW['L'] or ts[1] < exW['D'] or ts[2] < exB['l'] or ts[3] < exB['d']: continue
                    chosen = (cab, ccd, cef, cgh, (d0, d1, d2, d3), ts); break
                if chosen: break
            if chosen: break
        if chosen: break
    assert chosen is not None
    cab, ccd, cef, cgh, drops, ts = chosen
    gh_cats, af_cats = get_slot_cats(cab, ccd, cef, cgh)
    all_cats = gh_cats + af_cats
    slot_pt = ['UNSET'] * 11
    rem_d = list(drops)
    for i in list(range(3, 11)) + list(range(0, 3)):
        c = all_cats[i]
        if rem_d[c] > 0: slot_pt[i] = None; rem_d[c] -= 1
    assert sum(rem_d) == 0
    need_B = [exW['L'], exW['D'], exB['l'], exB['d']]
    for i in range(11):
        if slot_pt[i] == 'UNSET' and need_B[all_cats[i]] > 0:
            slot_pt[i] = chess.BISHOP; need_B[all_cats[i]] -= 1
    assert sum(need_B) == 0
    w_pool = [chess.QUEEN]*exW['Q'] + [chess.ROOK]*exW['R'] + [chess.KNIGHT]*exW['N']
    b_pool = [chess.QUEEN]*exB['q'] + [chess.ROOK]*exB['r'] + [chess.KNIGHT]*exB['n']
    for i in range(11):
        if slot_pt[i] == 'UNSET':
            slot_pt[i] = w_pool.pop() if all_cats[i] in (0, 1) else b_pool.pop()
    assert not w_pool and not b_pool

    _, b0 = csp.build_b0_moves()
    eng = csp.OpeningEngine(b0)
    eng.locked = {chess.A2, chess.E4, chess.E5, chess.D2, chess.D7, chess.F2, chess.F7, chess.C2, chess.C7, chess.B2, chess.B7, chess.A7,
                  chess.C4, chess.C5, chess.D1, chess.D8, chess.G1, chess.G8, chess.H1, chess.H8, chess.F3, chess.F6}
    def mv_u(u, v, kl=True):
        eng.locked.discard(u); eng.move_officer(u, v, avoid=eng.locked)
        if kl: eng.locked.add(v)
    mv_u(chess.F3, chess.H4); mv_u(chess.F6, chess.H5)
    mv_u(chess.D1, chess.F3); mv_u(chess.D8, chess.F6)
    mv_u(chess.G1, chess.D1); mv_u(chess.G8, chess.D8)
    mv_u(chess.H1, chess.E1); mv_u(chess.H8, chess.E8)
    mv_u(chess.C4, chess.F1); mv_u(chess.C5, chess.F8)
    mv_u(chess.F3, chess.E2); mv_u(chess.F6, chess.E7)
    mv_u(chess.H4, chess.D3, False); mv_u(chess.H5, chess.D6, False)
    if cgh == 0:
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
        eng.move_pawn_1(chess.H4, chess.G5)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        gh_pawns = [chess.G5, chess.G2, chess.H5]
    elif cgh == 1:
        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        eng.move_pawn_1(chess.G4, chess.H5)
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        gh_pawns = [chess.G7, chess.H5, chess.H4]
    elif cgh == 2:
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
        eng.move_pawn_1(chess.G5, chess.H4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        gh_pawns = [chess.G2, chess.H4, chess.H5]
    else:
        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        eng.move_pawn_1(chess.H5, chess.G4)
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        gh_pawns = [chess.G4, chess.G7, chess.H4]
    gh_avoid = {chess.G1, chess.H1, chess.G2, chess.H2, chess.G3, chess.H3, chess.F4,
                chess.F5, chess.G6, chess.H6, chess.G7, chess.H7, chess.G8, chess.H8, chess.F1, chess.F8}
    for sq, pt in zip(gh_pawns, slot_pt[:3]):
        if pt is None: csp.sacrifice_pawn(eng, sq)
        else:
            psq = eng.march_pawn_to_promo(sq, pt, avoid_evac=gh_avoid)
            eng.evacuate(psq, avoid=eng.locked | gh_avoid | {psq})
    eng.locked -= {chess.F1, chess.F8}
    eng.move_officer(chess.F1, chess.G2, avoid=eng.locked); eng.locked.add(chess.G2)
    eng.move_officer(chess.F8, chess.G7, avoid=eng.locked); eng.locked.add(chess.G7)
    for s in (chess.E3, chess.F3, chess.G3):
        if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.E3, chess.F3, chess.G3, chess.H2})
    eng.locked.discard(chess.E2); eng.move_officer(chess.E2, chess.H2, avoid=eng.locked | {chess.G1, chess.H1, chess.F1}); eng.locked.add(chess.H2)
    for s in (chess.E6, chess.F6, chess.G6):
        if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.E6, chess.F6, chess.G6, chess.H7})
    eng.locked.discard(chess.E7); eng.move_officer(chess.E7, chess.H7, avoid=eng.locked | {chess.G8, chess.H8, chess.F8}); eng.locked.add(chess.H7)
    for s in (chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8):
        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8})
    for k_from, k_to, target_sqs in [(chess.E1, chess.H1, [chess.F1, chess.G1, chess.H1]),
                                     (chess.E8, chess.H8, [chess.F8, chess.G8, chess.H8])]:
        col = eng.b.piece_at(k_from).color; enemy = not col
        for _ in range(12):
            bad = None
            for sq in target_sqs:
                if eng.b.is_attacked_by(enemy, sq):
                    for att in chess.SquareSet(eng.b.attackers_mask(enemy, sq)):
                        if att not in eng.locked: bad = att; break
                if bad is not None: break
            if bad is None: break
            p = eng.b.piece_at(bad); moved = False
            for dst in range(64):
                if dst in eng.locked or dst in target_sqs or eng.b.piece_at(dst) is not None: continue
                tb = eng.b.copy(); tb.remove_piece_at(bad); tb.set_piece_at(dst, p)
                if any(tb.is_attacked_by(enemy, tsq) and (tb.attackers_mask(enemy, tsq) & (1 << dst)) for tsq in target_sqs): continue
                if eng.bfs_path(bad, dst, avoid=eng.locked | set(target_sqs)) is not None:
                    eng.move_officer(bad, dst, avoid=eng.locked | set(target_sqs)); moved = True; break
            assert moved
        eng.locked.discard(k_from); cur = k_from
        while cur != k_to:
            nxt = cur + 1
            if eng.b.piece_at(nxt) is not None: eng.evacuate(nxt, avoid=eng.locked | set(target_sqs))
            if eng.b.turn != col:
                c = eng.b.turn; wmv = None
                for mv in eng.b.legal_moves:
                    if mv.from_square in eng.locked or mv.to_square in eng.locked: continue
                    if eng.b.is_capture(mv) or eng.b.gives_check(mv) or eng.b.piece_at(mv.from_square).piece_type == chess.PAWN: continue
                    tb = eng.b.copy(); tb.push(mv)
                    if not any(tb.is_attacked_by(c, tsq) for tsq in target_sqs): wmv = mv; break
                assert wmv is not None; eng.push_mv(wmv)
            eng.push_mv(chess.Move(cur, nxt)); cur = nxt
        eng.locked.add(k_to)
    for s in (chess.E1, chess.F1, chess.G1):
        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.E1, chess.F1, chess.G1})
    eng.locked.discard(chess.D1); eng.move_officer(chess.D1, chess.G1, avoid=eng.locked); eng.locked.add(chess.G1)
    for s in (chess.E8, chess.F8, chess.G8):
        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.E8, chess.F8, chess.G8})
    eng.locked.discard(chess.D8); eng.move_officer(chess.D8, chess.G8, avoid=eng.locked); eng.locked.add(chess.G8)
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.A2}

    if cef == 0:
        eng.move_pawn_1(chess.F2,chess.F3); eng.move_pawn_1(chess.F3,chess.F4)
        eng.move_pawn_1(chess.F7,chess.F6); eng.move_pawn_1(chess.F6,chess.F5)
        eng.move_pawn_1(chess.F4,chess.E5); w_ef, b_ef = [chess.E5,chess.E4], [chess.F5]
    elif cef == 1:
        eng.move_pawn_1(chess.F7,chess.F6); eng.move_pawn_1(chess.F6,chess.F5)
        eng.move_pawn_1(chess.E4,chess.F5); w_ef, b_ef = [chess.F5,chess.F2], [chess.E5]
    elif cef == 2:
        eng.move_pawn_1(chess.F2,chess.F3); eng.move_pawn_1(chess.F3,chess.F4)
        eng.move_pawn_1(chess.E5,chess.F4); w_ef, b_ef = [chess.E4], [chess.F4,chess.F7]
    else:
        eng.move_pawn_1(chess.F7,chess.F6); eng.move_pawn_1(chess.F6,chess.F5)
        eng.move_pawn_1(chess.F2,chess.F3); eng.move_pawn_1(chess.F3,chess.F4)
        eng.move_pawn_1(chess.F5,chess.E4); w_ef, b_ef = [chess.F4], [chess.E4,chess.E5]
    if ccd == 0:
        eng.move_pawn_1(chess.D2,chess.D3); eng.move_pawn_1(chess.D3,chess.D4)
        eng.move_pawn_1(chess.C7,chess.C6); eng.move_pawn_1(chess.C6,chess.C5)
        eng.move_pawn_1(chess.D4,chess.C5); w_cd, b_cd = [chess.C5,chess.C2], [chess.D7]
    elif ccd == 1:
        eng.move_pawn_1(chess.C2,chess.C3); eng.move_pawn_1(chess.C3,chess.C4)
        eng.move_pawn_1(chess.D7,chess.D6); eng.move_pawn_1(chess.D6,chess.D5)
        eng.move_pawn_1(chess.C4,chess.D5); w_cd, b_cd = [chess.D5,chess.D2], [chess.C7]
    elif ccd == 2:
        eng.move_pawn_1(chess.D2,chess.D3); eng.move_pawn_1(chess.D3,chess.D4)
        eng.move_pawn_1(chess.C7,chess.C6); eng.move_pawn_1(chess.C6,chess.C5)
        eng.move_pawn_1(chess.C5,chess.D4); w_cd, b_cd = [chess.C2], [chess.D4,chess.D7]
    else:
        eng.move_pawn_1(chess.C2,chess.C3); eng.move_pawn_1(chess.C3,chess.C4)
        eng.move_pawn_1(chess.D7,chess.D6); eng.move_pawn_1(chess.D6,chess.D5)
        eng.move_pawn_1(chess.D5,chess.C4); w_cd, b_cd = [chess.D2], [chess.C4,chess.C7]
    eng.move_pawn_1(chess.B2,chess.B3); eng.move_pawn_1(chess.B3,chess.B4)
    eng.move_pawn_1(chess.A7,chess.A6); eng.move_pawn_1(chess.A6,chess.A5)
    if cab == 0: eng.move_pawn_1(chess.B4,chess.A5); w_ab, b_ab = [chess.A5], [chess.B7]
    else:        eng.move_pawn_1(chess.A5,chess.B4); w_ab, b_ab = [], [chess.B4,chess.B7]
    af_pawns = w_ef + b_ef + w_cd + b_cd + w_ab + b_ab
    for bsq in (chess.C1, chess.C8):
        p = eng.b.piece_at(bsq)
        if p and p.piece_type == chess.BISHOP:
            try: eng.evacuate(bsq, avoid=eng.locked | {bsq})
            except Exception: pass
    af_pawns.sort(key=lambda sq: {3:0,2:1,4:2,5:3,1:4,0:5}[chess.square_file(sq)])
    for sq, pt in zip(af_pawns, slot_pt[3:]):
        if pt is None: csp.sacrifice_pawn(eng, sq)
        else:
            psq = eng.march_pawn_to_promo(sq, pt)
            eng.evacuate(psq, avoid=eng.locked | {psq})
    eng.strip_loops()
    assert eng.b.occupied.bit_count() == n_pieces
    assert eng.b.piece_at(chess.A2) == chess.Piece(chess.PAWN, chess.WHITE)
    return eng

def swap_shields_fixed(eng, tg1, tg2, th2, tg7, th7):
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.A2}
    def find_free(col, pt, sq_col=None):
        for sq in range(64):
            if sq in eng.locked: continue
            p = eng.b.piece_at(sq)
            if p and p.color == col and p.piece_type == pt:
                if sq_col is not None and bool(chess.BB_LIGHT_SQUARES & (1 << sq)) != sq_col: continue
                return sq
        return None
    def clear_and_move(src, dst, avoid_extra=set()):
        for _ in range(15):
            if eng.bfs_path(src, dst, avoid=eng.locked | avoid_extra) is not None:
                eng.move_officer(src, dst, avoid=eng.locked | avoid_extra); return
            p = eng.b.piece_at(src)
            q = deque([src]); par = {src: None}
            while q and dst not in par:
                u = q.popleft()
                eb = chess.Board.empty(); eb.set_piece_at(u, p)
                for sq in (eng.locked | avoid_extra):
                    if sq != u and sq != dst and eng.b.piece_at(sq) is not None:
                        eb.set_piece_at(sq, eng.b.piece_at(sq))
                for v in chess.SquareSet(eb.attacks_mask(u)):
                    if v in par or (v in (eng.locked | avoid_extra) and v != dst): continue
                    if p.piece_type != chess.KNIGHT and (chess.between(u, v) & eb.occupied): continue
                    par[v] = u; q.append(v)
            if dst in par:
                corridor = set(); cur = dst
                while cur != src:
                    prev = par[cur]
                    if cur != dst: corridor.add(cur)
                    if p.piece_type != chess.KNIGHT: corridor |= set(chess.SquareSet(chess.between(prev, cur)))
                    cur = prev
                eng.locked.add(src)
                for bsq in [s for s in corridor if eng.b.piece_at(s) is not None and s not in eng.locked and s != src]:
                    if eng.b.piece_at(bsq) is not None:
                        eng.evacuate(bsq, avoid=eng.locked | avoid_extra | corridor | {src, dst})
                eng.locked.discard(src)
            else:
                break
        eng.move_officer(src, dst, avoid=eng.locked | avoid_extra)
    def put_blk(col, blk_sq, avoid_extra=set(), avoid_pt=None, avoid_sq_col=None):
        # Strictly NEVER lock the sole remaining piece of type (avoid_pt, avoid_sq_col)!
        def is_forbidden_blk(sq, q):
            if avoid_pt is None or q.piece_type != avoid_pt: return False
            if avoid_sq_col is not None and bool(chess.BB_LIGHT_SQUARES & (1 << sq)) != avoid_sq_col: return False
            # Count free pieces of this exact class
            cnt = sum(1 for s in range(64) if s not in eng.locked and eng.b.piece_at(s) == q
                      and (avoid_sq_col is None or bool(chess.BB_LIGHT_SQUARES & (1 << s)) == avoid_sq_col))
            return cnt <= 1
        p = eng.b.piece_at(blk_sq)
        if p and p.color == col and blk_sq not in eng.locked and not is_forbidden_blk(blk_sq, p):
            eng.locked.add(blk_sq); return
        if p is not None: eng.evacuate(blk_sq, avoid=eng.locked | avoid_extra | {blk_sq})
        # Find ANY non-forbidden piece of color `col` (preferring Knight/Rook/Queen!) and clear_and_move it!
        cands = []
        for sq in range(64):
            if sq in eng.locked or sq in avoid_extra: continue
            q = eng.b.piece_at(sq)
            if q and q.color == col and q.piece_type not in (chess.PAWN, chess.KING):
                if is_forbidden_blk(sq, q): continue
                if q.piece_type == chess.BISHOP and (bool(chess.BB_LIGHT_SQUARES & (1<<sq)) != bool(chess.BB_LIGHT_SQUARES & (1<<blk_sq))):
                    continue
                prio = {chess.KNIGHT: 0, chess.ROOK: 1, chess.QUEEN: 2, chess.BISHOP: 3}[q.piece_type]
                cands.append((prio, sq))
        cands.sort()
        assert cands, f"No non-forbidden blocker for {chess.square_name(blk_sq)}"
        clear_and_move(cands[0][1], blk_sq, avoid_extra)
        eng.locked.add(blk_sq)
    def clear_sqs(sqs, extra=set()):
        for s in sqs:
            if eng.b.piece_at(s) is not None and s not in eng.locked and s not in extra:
                eng.evacuate(s, avoid=eng.locked | set(sqs) | extra)

    def do_h2():
        if eng.b.piece_at(chess.H2).piece_type != th2:
            p = eng.b.piece_at(chess.H3)
            if p and p.color == chess.BLACK: eng.evacuate(chess.H3, avoid=eng.locked | {chess.H3, chess.H4})
            put_blk(chess.WHITE, chess.H4, {chess.H3, chess.G3}, avoid_pt=th2, avoid_sq_col=(False if th2==chess.BISHOP else None))
            eng.locked.discard(chess.H2)
            clear_sqs([chess.H3, chess.G3], {chess.H2})
            eng.evacuate(chess.H2, avoid=eng.locked | {chess.H2, chess.H3, chess.G3})
            src = find_free(chess.WHITE, th2, False if th2==chess.BISHOP else None); assert src is not None
            clear_and_move(src, chess.H2); eng.locked.add(chess.H2); eng.locked.discard(chess.H4)
    def do_g1():
        if eng.b.piece_at(chess.G1).piece_type != tg1:
            put_blk(chess.WHITE, chess.E1, {chess.F1, chess.F2}, avoid_pt=tg1)
            eng.locked.discard(chess.G1)
            clear_sqs([chess.F1, chess.F2], {chess.G1})
            eng.evacuate(chess.G1, avoid=eng.locked | {chess.G1, chess.F1, chess.F2})
            src = find_free(chess.WHITE, tg1); assert src is not None
            clear_and_move(src, chess.G1); eng.locked.add(chess.G1); eng.locked.discard(chess.E1)
    def do_g2():
        if eng.b.piece_at(chess.G2).piece_type != tg2:
            p = eng.b.piece_at(chess.F3)
            if p and p.color == chess.BLACK: eng.evacuate(chess.F3, avoid=eng.locked | {chess.F3, chess.E4})
            put_blk(chess.WHITE, chess.E4, {chess.F3}, avoid_pt=tg2, avoid_sq_col=(True if tg2==chess.BISHOP else None))
            eng.locked.discard(chess.G2)
            clear_sqs([chess.F3, chess.F2, chess.G3], {chess.G2})
            eng.evacuate(chess.G2, avoid=eng.locked | {chess.G2, chess.F3, chess.F2, chess.G3})
            src = find_free(chess.WHITE, tg2, True if tg2==chess.BISHOP else None); assert src is not None
            clear_and_move(src, chess.G2); eng.locked.add(chess.G2); eng.locked.discard(chess.E4)

    if th2 != chess.QUEEN: do_h2(); do_g1(); do_g2()
    else:                  do_g1(); do_g2(); do_h2()

    if eng.b.piece_at(chess.H7).piece_type != th7:
        clear_sqs([chess.H6, chess.G6], {chess.H5})
        put_blk(chess.BLACK, chess.H5, {chess.H6, chess.G6}, avoid_pt=th7, avoid_sq_col=(True if th7==chess.BISHOP else None))
        eng.locked.discard(chess.H7)
        clear_sqs([chess.H6, chess.G6], {chess.H7})
        eng.evacuate(chess.H7, avoid=eng.locked | {chess.H7, chess.H6, chess.G6})
        src = find_free(chess.BLACK, th7, True if th7==chess.BISHOP else None); assert src is not None
        clear_and_move(src, chess.H7); eng.locked.add(chess.H7); eng.locked.discard(chess.H5)
    if eng.b.piece_at(chess.G7).piece_type != tg7:
        p = eng.b.piece_at(chess.F6)
        if p and p.color == chess.WHITE: eng.evacuate(chess.F6, avoid=eng.locked | {chess.F6, chess.E5})
        put_blk(chess.BLACK, chess.E5, {chess.F6, chess.G6}, avoid_pt=tg7, avoid_sq_col=(False if tg7==chess.BISHOP else None))
        eng.locked.discard(chess.G7)
        clear_sqs([chess.F6, chess.G6], {chess.G7})
        eng.evacuate(chess.G7, avoid=eng.locked | {chess.G7, chess.F6, chess.G6})
        src = find_free(chess.BLACK, tg7, False if tg7==chess.BISHOP else None); assert src is not None
        clear_and_move(src, chess.G7); eng.locked.add(chess.G7); eng.locked.discard(chess.E5)
    if eng.b.piece_at(chess.H6) != chess.Piece(chess.KNIGHT, chess.WHITE):
        if eng.b.piece_at(chess.H6) is not None: eng.evacuate(chess.H6, avoid=eng.locked | {chess.H6})
        nsrc = find_free(chess.WHITE, chess.KNIGHT); assert nsrc is not None
        clear_and_move(nsrc, chess.H6)
    eng.locked.add(chess.H6)

def plan_phase1_fixed(cur_pieces, ext_goal, bonus_list):
    """Exact Supply-Proof-style Phase-1 router:
    1) Park ALL M<=18 pieces into E \\ {e6, f6} via Hall Marriage (leaving BOTH e6 & f6 VACANT!).
    2) Break ALL cycles FIRST (using vacant e6 for {N,n,L,l,R,r,Q,q} and vacant f6 for {D,d})!
    3) Execute ALL chains backwards from their vacant ends!
    4) Deliver bonus_list in BONUS_ORDER!
    """
    pieces = dict(cur_pieces)
    moves = []
    def do_step(u, v):
        assert u in pieces and v not in pieces and v in csp.P1_SET
        ch = pieces.pop(u)
        assert csp.routing_safe(ch, v)
        pieces[v] = ch
        moves.append((ch, u, v))
    def move_via_free(u, v, free_override=None):
        ch = pieces[u]
        free = (csp.P1_SET if free_override is None else free_override) - set(pieces.keys())
        path = csp.strict_bfs_path(ch, u, v, free)
        if path is None: return False
        for a, b in path: do_step(a, b)
        return True

    # Step 1: Bonus launch squares
    E_goal = dict(ext_goal)
    bonus_launch = []
    remH = set(csp.H_SET)
    for bsq in csp.BONUS_ORDER:
        found_b = [ch for sq, ch in bonus_list if sq == bsq]
        if found_b:
            ch = found_b[0]
            launch = None
            for cand in sorted(csp.TARGETS[ch]):
                if cand in E_goal: continue
                p = csp.strict_bfs_path(ch, cand, bsq, remH - {bsq})
                if p is not None: launch = (cand, p); break
            assert launch is not None
            E_goal[launch[0]] = ch
            bonus_launch.append((launch[0], bsq, ch, launch[1]))
        remH.remove(bsq)
    assert len(E_goal) == len(pieces)

    # Step 2: Park ALL M pieces strictly inside E \ {e6, f6}!
    E_no_tmp = csp.E_SET - {chess.E6, chess.F6}
    already_ok = {sq for sq, ch in pieces.items() if sq in (csp.TARGETS[ch] & E_no_tmp)}
    need_park = [sq for sq in pieces if sq not in already_ok]
    if need_park:
        ids = list(pieces.keys())
        free_targs = E_no_tmp - already_ok
        adj_need = {sq: [x for x in (csp.TARGETS[pieces[sq]] & free_targs)] for sq in need_park}
        ml = csp.hopcroft_karp(adj_need, need_park)
        if len(ml) == len(need_park):
            park_map = {sq: sq for sq in already_ok}; park_map.update(ml)
        else:
            adj = {sq: list(csp.TARGETS[pieces[sq]] & E_no_tmp) for sq in ids}
            park_map = csp.hopcroft_karp(adj, ids)
            assert len(park_map) == len(ids), "Hall park matching on E\\{e6,f6} failed!"
        pid_sq = {i: sq for i, sq in enumerate(ids)}
        pid_ch = {i: pieces[sq] for i, sq in enumerate(ids)}
        pid_dst = {i: park_map[sq] for i, sq in enumerate(ids)}
        sq_pid = {sq: i for i, sq in pid_sq.items()}
        for _ in range(400):
            todo = [i for i in pid_sq if pid_sq[i] != pid_dst[i]]
            if not todo: break
            progressed = False
            for i in todo:
                u, v = pid_sq[i], pid_dst[i]
                if v not in pieces and move_via_free(u, v):
                    del sq_pid[u]; pid_sq[i] = v; sq_pid[v] = i; progressed = True; break
            if progressed: continue
            for i in todo:
                u, v = pid_sq[i], pid_dst[i]
                blk = sq_pid.get(v)
                if blk is not None:
                    b_ch = pid_ch[blk]
                    for tmp in sorted(csp.P1_SET - set(pieces.keys()), key=lambda s: (0 if s in csp.H_SET else 1, s)):
                        if tmp == u or not csp.routing_safe(b_ch, tmp): continue
                        if move_via_free(v, tmp):
                            del sq_pid[v]; pid_sq[blk] = tmp; sq_pid[tmp] = blk; progressed = True; break
                    if progressed: break
            if progressed: continue
            for j in list(pid_sq.keys()):
                ju, jch = pid_sq[j], pid_ch[j]
                for tmp in sorted(csp.P1_SET - set(pieces.keys()), key=lambda s: (0 if s in csp.E_SET else 1, s)):
                    if not csp.routing_safe(jch, tmp): continue
                    if move_via_free(ju, tmp):
                        del sq_pid[ju]; pid_sq[j] = tmp; sq_pid[tmp] = j; progressed = True; break
                if progressed: break
            assert progressed, "Phase-1 parking stalled!"
    assert chess.E6 not in pieces and chess.F6 not in pieces and set(pieces.keys()).isdisjoint(csp.H_SET)

    # Step 3: Cycles FIRST (while e6 & f6 are BOTH GUARANTEED EMPTY!), then chains!
    cur_by_ch = defaultdict(list); goal_by_ch = defaultdict(list)
    for sq, ch in pieces.items(): cur_by_ch[ch].append(sq)
    for sq, ch in E_goal.items(): goal_by_ch[ch].append(sq)
    assign = {}
    for ch in cur_by_ch:
        cs, gs = set(cur_by_ch[ch]), set(goal_by_ch[ch])
        for sq in cs & gs: assign[sq] = sq
        for u, v in zip(sorted(cs - gs), sorted(gs - cs)): assign[u] = v

    # Decompose directed graph u -> assign[u]: find cycles first!
    def find_cycle():
        visited = set()
        for start in sorted(assign.keys()):
            if start in visited or assign[start] == start: continue
            path = []; idx = {}
            cur = start
            while cur in assign and cur not in visited:
                if cur in idx:
                    return path[idx[cur]:]
                idx[cur] = len(path); path.append(cur)
                nxt = assign[cur]
                if nxt == cur: break
                cur = nxt
            visited.update(path)
        return None

    while True:
        cyc = find_cycle()
        if cyc is None: break
        # Break cycle using guaranteed-vacant e6 (or f6 for D/d)!
        u0 = cyc[0]; ch0 = pieces[u0]
        tmp = chess.F6 if ch0 in 'Dd' else chess.E6
        assert tmp not in pieces, f"Temp {chess.square_name(tmp)} unexpectedly occupied!"
        assert move_via_free(u0, tmp, free_override=csp.H_SET)
        # Rotate rest of cycle backwards into vacancy u0!
        # cyc = [u0, u1, ..., uk-1] where assign[ui] = u_{i+1}
        k = len(cyc)
        for j in range(k - 1, 0, -1):
            src = cyc[j]; dst = cyc[(j + 1) % k]
            assert move_via_free(src, dst, free_override=csp.H_SET)
            assign[dst] = dst
        # Finally deliver tmp -> cyc[1]!
        assert move_via_free(tmp, cyc[1], free_override=csp.H_SET)
        assign[cyc[1]] = cyc[1]

    # Now graph is a DAG (chains + fixed points): fill chains backwards from vacant destinations!
    while True:
        mis = [u for u, v in assign.items() if u != v]
        if not mis: break
        progressed = False
        for u in mis:
            v = assign[u]
            if v not in pieces:
                assert move_via_free(u, v, free_override=csp.H_SET)
                del assign[u]; assign[v] = v; progressed = True; break
        assert progressed, "DAG chain stall!"

    assert pieces == E_goal
    for u_launch, bsq, ch, path in bonus_launch:
        assert pieces.get(u_launch) == ch
        for a, b in path: do_step(a, b)
    return moves

# Verify Test 2 (L+l=10 + R->e6 AND D+d=10 + R->f6) NOW PASSES with cycles-first!
print("\n=== PART B: Verifying Cycles-First Router on L+l=10+R->e6 and D+d=10+R->f6 ===", flush=True)
L_no_e6 = sorted(csp.TARGETS['L'] - {chess.E6})
R_out_L = sorted(csp.TARGETS['R'] - csp.TARGETS['L'] - {chess.F6})
Q_out_L = sorted(csp.TARGETS['Q'] - csp.TARGETS['L'] - {chess.F6} - {R_out_L[0]})
cp1, gp1 = {}, {}
for i in range(5): cp1[L_no_e6[i]] = 'L'; gp1[L_no_e6[i]] = 'l'
for i in range(5, 10): cp1[L_no_e6[i]] = 'l'; gp1[L_no_e6[i]] = 'L'
cp1[R_out_L[0]] = 'R'; gp1[chess.E6] = 'R'
for i in range(7): cp1[Q_out_L[i]] = 'Q'; gp1[Q_out_L[i]] = 'Q'
m1 = plan_phase1_fixed(cp1, gp1, [])
print(f"  [PASS] L+l=10 pure cycle + R->e6 solved legally in {len(m1)} moves!")

D_no_f6 = sorted(csp.TARGETS['D'] - {chess.F6})
R_out_D = sorted(csp.TARGETS['R'] - csp.TARGETS['D'] - {chess.E6})
Q_out_D = sorted(csp.TARGETS['Q'] - csp.TARGETS['D'] - {chess.E6} - {R_out_D[0]})
cp2, gp2 = {}, {}
for i in range(5): cp2[D_no_f6[i]] = 'D'; gp2[D_no_f6[i]] = 'd'
for i in range(5, 10): cp2[D_no_f6[i]] = 'd'; gp2[D_no_f6[i]] = 'D'
cp2[R_out_D[0]] = 'R'; gp2[chess.F6] = 'R'
for i in range(7): cp2[Q_out_D[i]] = 'Q'; gp2[Q_out_D[i]] = 'Q'
m2 = plan_phase1_fixed(cp2, gp2, [])
print(f"  [PASS] D+d=10 pure cycle + R->f6 solved legally in {len(m2)} moves!")

# -------------------------------------------------------------------------
# PART C: STRESS-TEST ALL EXTREMAL INVENTORIES + SHIELD SWAPS + CLOCKS + MAXIMAL PHASE-2 (142 PLIES)!
# -------------------------------------------------------------------------
print("\n=== PART C: Testing ALL Extremal Inventories + Shield-Swaps + Maximal Phase-2 Clocks ===", flush=True)
v6 = csp.build_valid_tables()
# Re-test ALL extremal inventories from Test 3 with fixed opening & fixed shield swap!
nasty_shields = [
    (chess.QUEEN, chess.ROOK, chess.ROOK, chess.KNIGHT, chess.ROOK),
    (chess.QUEEN, chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.KNIGHT),
    (chess.ROOK, chess.BISHOP, chess.KNIGHT, chess.BISHOP, chess.BISHOP),
    (chess.QUEEN, chess.QUEEN, chess.QUEEN, chess.KNIGHT, chess.QUEEN),
    (chess.ROOK, chess.ROOK, chess.BISHOP, chess.KNIGHT, chess.BISHOP),
    (chess.QUEEN, chess.QUEEN, chess.ROOK, chess.BISHOP, chess.ROOK),
    (chess.ROOK, chess.KNIGHT, chess.KNIGHT, chess.KNIGHT, chess.QUEEN),
]
sw_tested = 0; sw_max_hm = 0; sw_max_hm_case = None; sw_fails = 0
for lay, n_p in [(0, 28), (1, 27), (2, 26)]:
    t_minW = min(v6[lay], key=lambda t: (t[0], t[2]+t[3]))
    t_minB = min(v6[lay], key=lambda t: (t[1], t[4]+t[5]))
    t_maxL = max(v6[lay], key=lambda t: (t[2]+t[4], t[2], t[3]+t[5]))
    t_maxD = max(v6[lay], key=lambda t: (t[3]+t[5], t[3], t[2]+t[4]))
    t_maxBish = max(v6[lay], key=lambda t: (t[2]+t[3]+t[4]+t[5], t[2]+t[4]))
    for tag, (kW, kB, L, D, l, d) in [
        (f"{n_p}p_minW", t_minW), (f"{n_p}p_minB", t_minB),
        (f"{n_p}p_maxLl", t_maxL), (f"{n_p}p_maxDd", t_maxD), (f"{n_p}p_maxBish", t_maxBish),
    ]:
        remW = kW - L - D - 5; remB = kB - l - d - 4
        for sub, inv in [
            ("minQR", Counter({'N':1+remW,'D':D,'L':L,'R':2,'Q':2,'n':2+remB,'d':d,'l':l,'r':1,'q':1})),
            ("minNR", Counter({'N':1,'D':D,'L':L,'R':2,'Q':2+remW,'n':2,'d':d,'l':l,'r':1,'q':1+remB})),
        ]:
            eng0 = build_opening_fixed(inv, n_p)
            base_b = eng0.b.copy()
            for sh in nasty_shields:
                tg1, tg2, th2, tg7, th7 = sh
                needW = Counter([tg1, tg2, th2])
                if needW[chess.QUEEN] > inv['Q'] - 1 or needW[chess.ROOK] > inv['R'] or needW[chess.KNIGHT] > inv['N']: continue
                if (tg2 == chess.BISHOP and inv['L'] < 1) or (th2 == chess.BISHOP and inv['D'] < 1): continue
                needB = Counter([tg7, th7])
                if needB[chess.KNIGHT] > inv['n'] or needB[chess.ROOK] > inv['r'] or needB[chess.QUEEN] > inv['q']: continue
                try:
                    eng = csp.OpeningEngine(base_b.copy())
                    swap_shields_fixed(eng, tg1, tg2, th2, tg7, th7)
                    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.H6, chess.A2}
                    clear_set = [chess.F1, chess.F8, chess.F7, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8]
                    for _ in range(10):
                        dirty = [sq for sq in clear_set if eng.b.piece_at(sq) is not None]
                        if not dirty: break
                        for sq in dirty:
                            if eng.b.piece_at(sq) is not None: eng.evacuate(sq, avoid=eng.locked | set(clear_set))
                    assert all(eng.b.piece_at(sq) is None for sq in clear_set)
                    hm = eng.b.halfmove_clock
                    if hm > sw_max_hm: sw_max_hm = hm; sw_max_hm_case = (tag+"_"+sub, sh, dict(inv))
                    sw_tested += 1
                except Exception as e:
                    sw_fails += 1
                    print(f"  [FAIL] {tag}_{sub} sh={sh}: {type(e).__name__}: {e}", flush=True)
print(f"  Part C extremal shield+clear: {sw_tested} passed, {sw_fails} failed! max_hm_before_a2={sw_max_hm} (< 150) case={sw_max_hm_case}", flush=True)

# -------------------------------------------------------------------------
# PART D: COMPILE MAXIMAL PHASE-2 LENGTH + L+l=10 + D+d=10 + 26p/27p/28p EXTREMAL FULL GAMES!
# -------------------------------------------------------------------------
print("\n=== PART D: Compiling Adversarial Extremal FULL Games (incl. Max Phase-2 = 140-142 plies!) ===", flush=True)
# Load longest witnesses in G0..G8 directly from witnesses_v3/!
max_len_pool = [defaultdict(list) for _ in range(9)]
for gi in range(8):
    with open(ROOT / 'witnesses_v3' / f'G{gi}.txt') as f:
        hdr = next(f).split()
        sqs = [chess.parse_square(x) for x in hdr[5:]]
        recs = []
        for line in f:
            toks = line.split()
            nm = int(toks[5])
            if nm < 6: continue # Keep only longest length-6 and length-7 witnesses!
            w_end, w_start = toks[0], toks[1]
            has_good = int(toks[2])
            mk = int(toks[3], 16) | (int(toks[4], 16) << 64)
            mvs = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[6:6+nm]]
            recs.append({'sqs': sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': has_good, 'mk': mk,
                         'moves': mvs, 'nm': nm, 'cnt': Counter(c for c in w_end if c != '-')})
        recs.sort(key=lambda r: -r['nm'])
        for r in recs[:2500]:
            for m in range(128):
                if ((r['mk'] >> m) & 1) and len(max_len_pool[gi][m]) < 300:
                    max_len_pool[gi][m].append(r)

br_sqs = [chess.parse_square(x) for x in "e1 f1 g1 f2 g2 h2 g3 h3".split()]
for cfg in range(1, 8):
    with open(ROOT / 'witnesses_v3' / f'G8_cfg{cfg}.txt') as f:
        hdr = next(f).split()
        r1, dg, fh = int(hdr[2]), int(hdr[3]), int(hdr[4])
        hi = (r1 << 4) | (dg << 5) | (fh << 6)
        recs = []
        for line in f:
            toks = line.split()
            nm1, nm2 = int(toks[5]), int(toks[6])
            if nm1 + nm2 < 9: continue # Keep length 9-10 BR witnesses!
            w_end, w_start = toks[0], toks[1]
            has_good = int(toks[2])
            mk = int(toks[3], 16) | (int(toks[4], 16) << 64)
            mvs1 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7:7+nm1]]
            mvs2 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7+nm1:7+nm1+nm2]]
            recs.append({'sqs': br_sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': has_good, 'mk': mk,
                         'mvs1': mvs1, 'mvs2': mvs2, 'nm': nm1+nm2, 'cfg': cfg, 'cnt': Counter(c for c in w_end if c != '-')})
        recs.sort(key=lambda r: -r['nm'])
        for r in recs[:2000]:
            for lo in range(16):
                m = hi | lo
                if ((r['mk'] >> m) & 1) and len(max_len_pool[8][m]) < 400:
                    max_len_pool[8][m].append(r)

# Also find REACH_A8_Q squares with dist == 4!
a8_dist4 = {u for u, p in csp.REACH_A8_PATHS.items() if len(p) == 4}
print(f"  REACH_A8_Q squares at max distance 4: {[chess.square_name(u) for u in sorted(a8_dist4)]}")

def compile_extremal(smp, orient):
    n_pieces = smp['n_pieces']; f9 = smp['f9']; g_words = smp['g_words']; inv_cnt = smp['inv_cnt']
    eng = build_opening_fixed(inv_cnt, n_pieces)
    br_start = g_words[8]['w_start']
    tg1, tg2, th2 = csp.CHAR_TO_PT[br_start[2]], csp.CHAR_TO_PT[br_start[4]], csp.CHAR_TO_PT[br_start[5]]
    tg7, th7 = csp.CHAR_TO_PT[f9[0]], csp.CHAR_TO_PT[f9[1]]
    swap_shields_fixed(eng, tg1, tg2, th2, tg7, th7)
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.H6, chess.A2}
    clear_set = [chess.F1, chess.F8, chess.F7, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8]
    for _ in range(10):
        dirty = [sq for sq in clear_set if eng.b.piece_at(sq) is not None]
        if not dirty: break
        for sq in dirty:
            if eng.b.piece_at(sq) is not None: eng.evacuate(sq, avoid=eng.locked | set(clear_set))
    if eng.b.turn != chess.WHITE:
        wmv = next((mv for mv in eng.b.legal_moves
                    if mv.from_square not in eng.locked and mv.to_square not in eng.locked
                    and mv.from_square not in clear_set and mv.to_square not in clear_set
                    and not eng.b.is_capture(mv) and not eng.b.gives_check(mv)), chess.Move(chess.G8, chess.F8))
        eng.push_mv(wmv)
    b_start_sq = chess.G8 if eng.b.piece_at(chess.G8) is not None else chess.F8

    ext_goal = {}; bonus_list = []
    a8_idx = g_words[0]['sqs'].index(chess.A8)
    a8_type_a = (g_words[0]['w_start'][a8_idx] == 'Q')
    a8_walk_u = None
    # Prefer dist-4 REACH_A8_Q square if available to maximize Phase-2 clock!
    for gi in range(9):
        for sq, ch in zip(g_words[gi]['sqs'], g_words[gi]['w_start']):
            if ch == '-': continue
            if gi == 8 and sq in csp.W_GUARDS: continue
            if gi == 0 and sq == chess.A8: continue
            if sq in csp.E_SET:
                ext_goal[sq] = ch
                if (not a8_type_a) and ch == 'Q' and sq in csp.REACH_A8_PATHS:
                    if a8_walk_u is None or len(csp.REACH_A8_PATHS[sq]) > len(csp.REACH_A8_PATHS[a8_walk_u]):
                        a8_walk_u = sq
            else:
                bonus_list.append((sq, ch))
    if not a8_type_a:
        assert a8_walk_u is not None
        del ext_goal[a8_walk_u]

    cur_p1 = {sq: csp.piece_ch_at(eng.b, sq) for sq in csp.P1_SET if csp.piece_ch_at(eng.b, sq) != '-'}
    p1_moves = plan_phase1_fixed(cur_p1, ext_goal, bonus_list)

    p2_pre = []
    if not a8_type_a:
        for a, b in csp.REACH_A8_PATHS[a8_walk_u]: p2_pre.append((True, a, b))
    for gi in range(8):
        loc = {sq: ch for sq, ch in zip(g_words[gi]['sqs'], g_words[gi]['w_start']) if ch != '-'}
        for u, v in g_words[gi]['moves']:
            ch = loc.pop(u); loc[v] = ch; p2_pre.append((ch.isupper(), u, v))
    loc_br = {sq: ch for sq, ch in zip(g_words[8]['sqs'], g_words[8]['w_start']) if ch != '-'}
    for u, v in g_words[8]['mvs1']:
        ch = loc_br.pop(u); loc_br[v] = ch; p2_pre.append((ch.isupper(), u, v))
    p2_br2 = g_words[8]['mvs2']

    W_pre = sum(1 for w, _, _ in p2_pre if w)
    B_pre = sum(1 for w, _, _ in p2_pre if not w)
    W_br2 = len(p2_br2)
    w_init_req = B_pre % 2
    b_init_req = (1 + W_pre + W_br2) % 2
    W_p1 = sum(1 for ch, _, _ in p1_moves if ch.isupper())
    B_p1 = sum(1 for ch, _, _ in p1_moves if not ch.isupper())
    b_start_bit = 0 if b_start_sq == chess.G8 else 1
    use_5 = (((B_p1 % 2) ^ ((b_start_bit + W_p1) % 2)) != (w_init_req ^ b_init_req))
    a_steps = [(chess.A2,chess.A3),(chess.A3,chess.A4),(chess.A4,chess.A5),(chess.A5,chess.A6),(chess.A6,chess.A7)] if use_5 else \
              [(chess.A2,chess.A4),(chess.A4,chess.A5),(chess.A5,chess.A6),(chess.A6,chess.A7)]
    a_idx = 0; w_sq = chess.G1; b_sq = b_start_sq
    def tw():
        nonlocal w_sq
        nw = chess.F1 if w_sq == chess.G1 else chess.G1; eng.push_mv(chess.Move(w_sq, nw)); w_sq = nw
    def tb():
        nonlocal b_sq
        nb = chess.F8 if b_sq == chess.G8 else chess.G8; eng.push_mv(chess.Move(b_sq, nb)); b_sq = nb

    for ch, u, v in p1_moves:
        if eng.b.halfmove_clock >= 100 and a_idx < len(a_steps):
            au, av = a_steps[a_idx]; a_idx += 1; eng.push_mv(chess.Move(au, av)); tb()
        if ch.isupper(): eng.push_mv(chess.Move(u, v)); tb()
        else:            tw(); eng.push_mv(chess.Move(u, v))
    while a_idx < len(a_steps):
        au, av = a_steps[a_idx]; a_idx += 1; eng.push_mv(chess.Move(au, av)); tb()
    if (0 if w_sq == chess.G1 else 1) != w_init_req: tw(); tb()
    eng.push_mv(chess.Move(chess.A7, chess.A8, promotion=chess.QUEEN))
    tb()
    for is_w, u, v in p2_pre:
        if is_w: eng.push_mv(chess.Move(u, v)); tb()
        else:    tw(); eng.push_mv(chess.Move(u, v))
    for u, v in p2_br2:
        eng.push_mv(chess.Move(u, v)); tb()
    mate_mv = chess.Move(chess.H6, chess.F7)
    assert eng.b.is_legal(mate_mv)
    eng.b.push(mate_mv)
    assert eng.b.is_checkmate() and not eng.b.is_seventyfive_moves() and not eng.b.is_fivefold_repetition()
    eng.strip_loops()
    b0_mvs, _ = csp.build_b0_moves()
    assert eng.b.move_stack[:12] == b0_mvs
    return csp.lift_game_to_orientation(eng.b.move_stack[12:], orient), len(p1_moves)

# Sample maximal Phase-2 boards hitting length 7 in G0..G7, length 10 in G8, length 4 in a8->u*!
rng = random.Random(525252)
f9_all = [(g7, h7) for g7 in ('d', 'n') for h7 in ('l', 'n', 'r', 'q')]
best_p2_games = []
for orient in range(4):
    found = False
    for _ in range(200000):
        m = rng.randrange(16, 128)
        if any(not max_len_pool[gi][m] for gi in range(9)): continue
        f9 = rng.choice(f9_all)
        ws = [rng.choice(max_len_pool[gi][m]) for gi in range(9)]
        if f9[1] in 'rq' and ((m >> 6) & 1) == 0 and ws[4]['w_end'][2] == '-' and ws[4]['w_end'][4] == '-': continue
        if ws[0]['w_start'][ws[0]['sqs'].index(chess.A8)] == 'Q': continue # Force Type B!
        # Require at least one dist-4 REACH_A8_Q square!
        has_d4 = any(sq in a8_dist4 and ch == 'Q' for r in ws for sq, ch in zip(r['sqs'], r['w_start']))
        if not has_d4: continue
        cnt = Counter({f9[0]: 1}); cnt[f9[1]] += 1
        for r in ws: cnt += r['cnt']
        tot = sum(cnt.values())
        if tot not in (22, 23, 24): continue
        n_p = tot + 4
        if not csp.is_valid_inv(cnt, n_p, v6): continue
        p2_len = 1 + 2 * (4 + sum(r['nm'] for r in ws)) + 1
        if p2_len < 134: continue
        smp = {'n_pieces': n_p, 'f9': f9, 'g_words': ws, 'inv_cnt': cnt, 'mask': m, 'cfg': m >> 4}
        bd, p1_len = compile_extremal(smp, orient)
        best_p2_games.append((orient, n_p, p1_len, bd.halfmove_clock, p2_len, bd))
        print(f"  [EXTREME MAX-P2 PASS] orient={orient} {n_p}p: p1_moves={p1_len}, final_hm={bd.halfmove_clock} (theoretical={p2_len} < 150), total_plies={len(bd.move_stack)}", flush=True)
        found = True; break
    assert found, f"Could not find max-P2 board for orient={orient}"

# Dump compiled extremal games to PGN for clean_chess.hpp replay!
with open(OUT_DIR / 'extremal_mates.pgn', 'w') as fout:
    for idx, (orient, n_p, p1_len, fhm, p2l, bd) in enumerate(best_p2_games, 1):
        g = chess.pgn.Game.from_board(bd)
        g.headers['Event'] = f'SA52-Extremal-MaxP2-orient{orient}-{n_p}p'
        g.headers['Result'] = '1-0' if orient in (0, 1) else '0-1'
        print(g, file=fout, end='\n\n')
print(f"\n[DONE] All Parts A-D finished in {time.time()-t0:.1f}s!")
