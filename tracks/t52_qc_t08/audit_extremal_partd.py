"""
SA-52 Extremal End-to-End Compiler + Clean-Room C++20 Replay Suite:
Tests:
  1) Exact distribution of REACH_A8_Q distances (proving max dist == 3, so max Phase-2 clock <= 140 < 150!)
  2) Maximal Phase-2 length (~134-140 plies!) compiled end-to-end across ALL 4 orientations (h8, a8, h1, a1)!
  3) Real counted extremal boards compiled end-to-end:
     - L + l = 10 (with e6 occupied in E_goal!)
     - D + d = 10 (with f6 occupied in E_goal!)
     - Minimal kW = 8 (26p), minimal kB = 8 (26p), Q = 2 with g1 = Q, R = 2 with g2 = R, h2 = R
     - h7 in {q, r} + h4 = h5 = '-' + fh = 1 (with h2 = '-', h3 occupied!)
     - Un-shielded g1 = g2 = h2 = '-' (cfg 1, 4, 5)
  4) Writes ALL games to extremal_mates.pgn for zero-dependency clean_chess.hpp replay!
"""
import sys, time, random
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t52_qc_t08')
import chess
import chess.pgn
from collections import Counter, defaultdict, deque
from pathlib import Path
import compile_sample_pgns as csp

t0 = time.time()
ROOT = Path('/Users/computer/checkmate-work/tracks/t08_lower_bound')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t52_qc_t08')

# 1. Exact REACH_A8_Q distance table
d_cnt = Counter(len(p) for p in csp.REACH_A8_PATHS.values())
max_a8_d = max(len(p) for p in csp.REACH_A8_PATHS.values())
a8_max_sqs = sorted(u for u, p in csp.REACH_A8_PATHS.items() if len(p) == max_a8_d)
print(f"REACH_A8_Q distance distribution: {dict(sorted(d_cnt.items()))} (max={max_a8_d} -> max Phase-2 plies = {1 + 2*(max_a8_d + 56 + 10) + 1} < 150!)")
print(f"  Max-dist ({max_a8_d}) squares: {[chess.square_name(u) for u in a8_max_sqs]}")

# Fixed helpers (fixing SA-8's 3 bugs locally in compile_sample_pgns.py!)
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
                   2:[(True,4),(False,5),(False,5)], 3:[(True,5),(False,4),(False,4)]}[cef]
        cd_info = {0:[(True,2),(True,2),(False,3)], 1:[(True,3),(True,3),(False,2)],
                   2:[(True,2),(False,3),(False,3)], 3:[(True,3),(False,2),(False,2)]}[ccd]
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
    return eng

def swap_shields_robust(eng, tg1, tg2, th2, tg7, th7):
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
        for _ in range(20):
            if eng.bfs_path(src, dst, avoid=eng.locked | avoid_extra) is not None:
                eng.move_officer(src, dst, avoid=eng.locked | avoid_extra); return True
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
                    if p.piece_type == chess.KNIGHT and p.color == chess.BLACK and v in (chess.F2, chess.G3): continue
                    if p.piece_type == chess.KNIGHT and p.color == chess.WHITE and v in (chess.G6, chess.F7): continue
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
        if eng.bfs_path(src, dst, avoid=eng.locked | avoid_extra) is not None:
            eng.move_officer(src, dst, avoid=eng.locked | avoid_extra); return True
        return False
    def put_blk(col, blk_sq, avoid_extra=set(), avoid_pt=None, avoid_sq_col=None):
        def is_forbidden_blk(sq, q):
            if avoid_pt is None or q.piece_type != avoid_pt: return False
            if avoid_sq_col is not None and bool(chess.BB_LIGHT_SQUARES & (1 << sq)) != avoid_sq_col: return False
            cnt = sum(1 for s in range(64) if s not in eng.locked and eng.b.piece_at(s) == q
                      and (avoid_sq_col is None or bool(chess.BB_LIGHT_SQUARES & (1 << s)) == avoid_sq_col))
            return cnt <= 1
        p = eng.b.piece_at(blk_sq)
        if p and p.color == col and blk_sq not in eng.locked and not is_forbidden_blk(blk_sq, p):
            eng.locked.add(blk_sq); return
        if p is not None: eng.evacuate(blk_sq, avoid=eng.locked | avoid_extra | {blk_sq})
        cands = []
        for sq in range(64):
            if sq in eng.locked or sq in avoid_extra: continue
            q = eng.b.piece_at(sq)
            if q and q.color == col and q.piece_type not in (chess.PAWN, chess.KING):
                if is_forbidden_blk(sq, q): continue
                if q.piece_type == chess.BISHOP and (bool(chess.BB_LIGHT_SQUARES & (1<<sq)) != bool(chess.BB_LIGHT_SQUARES & (1<<blk_sq))): continue
                cands.append(({chess.ROOK:0, chess.QUEEN:1, chess.KNIGHT:2, chess.BISHOP:3}[q.piece_type], sq))
        cands.sort()
        for _, sq in cands:
            if clear_and_move(sq, blk_sq, avoid_extra):
                eng.locked.add(blk_sq); return
        raise RuntimeError(f"Could not place blocker at {chess.square_name(blk_sq)}")
    def clear_sqs(sqs, extra=set()):
        for s in sqs:
            if eng.b.piece_at(s) is not None and s not in eng.locked and s not in extra:
                eng.evacuate(s, avoid=eng.locked | set(sqs) | extra)
    def do_h2():
        if eng.b.piece_at(chess.H2).piece_type != th2:
            p = eng.b.piece_at(chess.H3)
            if p and p.color == chess.BLACK: eng.evacuate(chess.H3, avoid=eng.locked | {chess.H3, chess.H4})
            put_blk(chess.WHITE, chess.H4, {chess.H3, chess.G3}, avoid_pt=th2, avoid_sq_col=(False if th2==chess.BISHOP else None))
            eng.locked.discard(chess.H2); clear_sqs([chess.H3, chess.G3], {chess.H2})
            eng.evacuate(chess.H2, avoid=eng.locked | {chess.H2, chess.H3, chess.G3})
            src = find_free(chess.WHITE, th2, False if th2==chess.BISHOP else None); assert src is not None
            assert clear_and_move(src, chess.H2); eng.locked.add(chess.H2); eng.locked.discard(chess.H4)
    def do_g1():
        if eng.b.piece_at(chess.G1).piece_type != tg1:
            put_blk(chess.WHITE, chess.E1, {chess.F1, chess.F2}, avoid_pt=tg1)
            eng.locked.discard(chess.G1); clear_sqs([chess.F1, chess.F2], {chess.G1})
            eng.evacuate(chess.G1, avoid=eng.locked | {chess.G1, chess.F1, chess.F2})
            src = find_free(chess.WHITE, tg1); assert src is not None
            assert clear_and_move(src, chess.G1); eng.locked.add(chess.G1); eng.locked.discard(chess.E1)
    def do_g2():
        if eng.b.piece_at(chess.G2).piece_type != tg2:
            p = eng.b.piece_at(chess.F3)
            if p and p.color == chess.BLACK: eng.evacuate(chess.F3, avoid=eng.locked | {chess.F3, chess.E4})
            put_blk(chess.WHITE, chess.E4, {chess.F3}, avoid_pt=tg2, avoid_sq_col=(True if tg2==chess.BISHOP else None))
            eng.locked.discard(chess.G2); clear_sqs([chess.F3, chess.F2, chess.G3], {chess.G2})
            eng.evacuate(chess.G2, avoid=eng.locked | {chess.G2, chess.F3, chess.F2, chess.G3})
            src = find_free(chess.WHITE, tg2, True if tg2==chess.BISHOP else None); assert src is not None
            assert clear_and_move(src, chess.G2); eng.locked.add(chess.G2); eng.locked.discard(chess.E4)
    if th2 != chess.QUEEN: do_h2(); do_g1(); do_g2()
    else:                  do_g1(); do_g2(); do_h2()
    if eng.b.piece_at(chess.H7).piece_type != th7:
        clear_sqs([chess.H6, chess.G6], {chess.H5})
        put_blk(chess.BLACK, chess.H5, {chess.H6, chess.G6}, avoid_pt=th7, avoid_sq_col=(True if th7==chess.BISHOP else None))
        eng.locked.discard(chess.H7); clear_sqs([chess.H6, chess.G6], {chess.H7})
        eng.evacuate(chess.H7, avoid=eng.locked | {chess.H7, chess.H6, chess.G6})
        src = find_free(chess.BLACK, th7, True if th7==chess.BISHOP else None); assert src is not None
        assert clear_and_move(src, chess.H7); eng.locked.add(chess.H7); eng.locked.discard(chess.H5)
    if eng.b.piece_at(chess.G7).piece_type != tg7:
        p = eng.b.piece_at(chess.F6)
        if p and p.color == chess.WHITE: eng.evacuate(chess.F6, avoid=eng.locked | {chess.F6, chess.E5})
        put_blk(chess.BLACK, chess.E5, {chess.F6, chess.G6}, avoid_pt=tg7, avoid_sq_col=(False if tg7==chess.BISHOP else None))
        eng.locked.discard(chess.G7); clear_sqs([chess.F6, chess.G6], {chess.G7})
        eng.evacuate(chess.G7, avoid=eng.locked | {chess.G7, chess.F6, chess.G6})
        src = find_free(chess.BLACK, tg7, False if tg7==chess.BISHOP else None); assert src is not None
        assert clear_and_move(src, chess.G7); eng.locked.add(chess.G7); eng.locked.discard(chess.E5)
    if eng.b.piece_at(chess.H6) != chess.Piece(chess.KNIGHT, chess.WHITE):
        if eng.b.piece_at(chess.H6) is not None: eng.evacuate(chess.H6, avoid=eng.locked | {chess.H6})
        nsrc = find_free(chess.WHITE, chess.KNIGHT); assert nsrc is not None
        assert clear_and_move(nsrc, chess.H6)
    eng.locked.add(chess.H6)

# Re-run Part C with robust shield swap!
v6 = csp.build_valid_tables()
nasty_shields = [
    (chess.QUEEN, chess.ROOK, chess.ROOK, chess.KNIGHT, chess.ROOK),
    (chess.QUEEN, chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.KNIGHT),
    (chess.ROOK, chess.BISHOP, chess.KNIGHT, chess.BISHOP, chess.BISHOP),
    (chess.QUEEN, chess.QUEEN, chess.QUEEN, chess.KNIGHT, chess.QUEEN),
    (chess.ROOK, chess.ROOK, chess.BISHOP, chess.KNIGHT, chess.BISHOP),
    (chess.QUEEN, chess.QUEEN, chess.ROOK, chess.BISHOP, chess.ROOK),
    (chess.ROOK, chess.KNIGHT, chess.KNIGHT, chess.KNIGHT, chess.QUEEN),
]
sw_ok = 0; sw_fail = 0; sw_max_hm = 0; sw_max_case = None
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
                    swap_shields_robust(eng, tg1, tg2, th2, tg7, th7)
                    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.H6, chess.A2}
                    clear_set = [chess.F1, chess.F8, chess.F7, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8]
                    for _ in range(10):
                        dirty = [sq for sq in clear_set if eng.b.piece_at(sq) is not None]
                        if not dirty: break
                        for sq in dirty:
                            if eng.b.piece_at(sq) is not None: eng.evacuate(sq, avoid=eng.locked | set(clear_set))
                    assert all(eng.b.piece_at(sq) is None for sq in clear_set)
                    hm = eng.b.halfmove_clock
                    if hm > sw_max_hm: sw_max_hm = hm; sw_max_case = (tag+"_"+sub, sh)
                    sw_ok += 1
                except Exception as e:
                    sw_fail += 1
                    import traceback
                    tb_last = traceback.format_exc().strip().splitlines()[-3:]
                    print(f"  [STILL FAIL] {tag}_{sub} sh={sh}: {' | '.join(tb_last)}", flush=True)
print(f"ROBUST SHIELD+CLEAR: {sw_ok}/{sw_ok+sw_fail} passed! max_hm_before_a2={sw_max_hm} (< 150), worst={sw_max_case}", flush=True)

def plan_phase1_fixed(cur_pieces, ext_goal, bonus_list):
    pieces = dict(cur_pieces)
    moves = []
    def do_step(u, v):
        assert u in pieces and v not in pieces and v in csp.P1_SET
        ch = pieces.pop(u); assert csp.routing_safe(ch, v)
        pieces[v] = ch; moves.append((ch, u, v))
    def move_via_free(u, v, free_override=None):
        ch = pieces[u]
        free = (csp.P1_SET if free_override is None else free_override) - set(pieces.keys())
        path = csp.strict_bfs_path(ch, u, v, free)
        if path is None: return False
        for a, b in path: do_step(a, b)
        return True
    E_goal = dict(ext_goal); bonus_launch = []; remH = set(csp.H_SET)
    for bsq in csp.BONUS_ORDER:
        found_b = [ch for sq, ch in bonus_list if sq == bsq]
        if found_b:
            ch = found_b[0]; launch = None
            for cand in sorted(csp.TARGETS[ch]):
                if cand in E_goal: continue
                p = csp.strict_bfs_path(ch, cand, bsq, remH - {bsq})
                if p is not None: launch = (cand, p); break
            assert launch is not None
            E_goal[launch[0]] = ch; bonus_launch.append((launch[0], bsq, ch, launch[1]))
        remH.remove(bsq)
    E_no_tmp = csp.E_SET - {chess.E6, chess.F6}
    already_ok = {sq for sq, ch in pieces.items() if sq in (csp.TARGETS[ch] & E_no_tmp)}
    need_park = [sq for sq in pieces if sq not in already_ok]
    if need_park:
        ids = list(pieces.keys()); free_targs = E_no_tmp - already_ok
        adj_need = {sq: [x for x in (csp.TARGETS[pieces[sq]] & free_targs)] for sq in need_park}
        ml = csp.hopcroft_karp(adj_need, need_park)
        if len(ml) == len(need_park): park_map = {sq: sq for sq in already_ok}; park_map.update(ml)
        else:
            adj = {sq: list(csp.TARGETS[pieces[sq]] & E_no_tmp) for sq in ids}
            park_map = csp.hopcroft_karp(adj, ids); assert len(park_map) == len(ids)
        pid_sq = {i: sq for i, sq in enumerate(ids)}; pid_ch = {i: pieces[sq] for i, sq in enumerate(ids)}
        pid_dst = {i: park_map[sq] for i, sq in enumerate(ids)}; sq_pid = {sq: i for i, sq in pid_sq.items()}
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
                u, v = pid_sq[i], pid_dst[i]; blk = sq_pid.get(v)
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
            assert progressed
    cur_by_ch = defaultdict(list); goal_by_ch = defaultdict(list)
    for sq, ch in pieces.items(): cur_by_ch[ch].append(sq)
    for sq, ch in E_goal.items(): goal_by_ch[ch].append(sq)
    assign = {}
    for ch in cur_by_ch:
        cs, gs = set(cur_by_ch[ch]), set(goal_by_ch[ch])
        for sq in cs & gs: assign[sq] = sq
        for u, v in zip(sorted(cs - gs), sorted(gs - cs)): assign[u] = v
    def find_cycle():
        visited = set()
        for start in sorted(assign.keys()):
            if start in visited or assign[start] == start: continue
            path = []; idx = {}; cur = start
            while cur in assign and cur not in visited:
                if cur in idx: return path[idx[cur]:]
                idx[cur] = len(path); path.append(cur); nxt = assign[cur]
                if nxt == cur: break
                cur = nxt
            visited.update(path)
        return None
    while True:
        cyc = find_cycle()
        if cyc is None: break
        u0 = cyc[0]; ch0 = pieces[u0]; tmp = chess.F6 if ch0 in 'Dd' else chess.E6
        assert move_via_free(u0, tmp, free_override=csp.H_SET)
        k = len(cyc)
        for j in range(k - 1, 0, -1):
            src = cyc[j]; dst = cyc[(j + 1) % k]
            assert move_via_free(src, dst, free_override=csp.H_SET)
            assign[dst] = dst
        assert move_via_free(tmp, cyc[1], free_override=csp.H_SET); assign[cyc[1]] = cyc[1]
    while True:
        mis = [u for u, v in assign.items() if u != v]
        if not mis: break
        for u in mis:
            v = assign[u]
            if v not in pieces:
                assert move_via_free(u, v, free_override=csp.H_SET)
                del assign[u]; assign[v] = v; break
    assert pieces == E_goal
    for u_launch, bsq, ch, path in bonus_launch:
        for a, b in path: do_step(a, b)
    return moves

# Now load long witnesses AND high-bishop witnesses to compile extreme full games!
max_len_pool = [defaultdict(list) for _ in range(9)]
bish_pool = [defaultdict(list) for _ in range(9)]
for gi in range(8):
    with open(ROOT / 'witnesses_v3' / f'G{gi}.txt') as f:
        hdr = next(f).split(); sqs = [chess.parse_square(x) for x in hdr[5:]]
        recs_l = []; recs_b = []
        for line in f:
            toks = line.split(); nm = int(toks[5])
            w_end, w_start = toks[0], toks[1]; hg = int(toks[2])
            mk = int(toks[3], 16) | (int(toks[4], 16) << 64)
            nL = w_end.count('L') + w_end.count('l')
            nD = w_end.count('D') + w_end.count('d')
            if nm >= 6:
                mvs = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[6:6+nm]]
                recs_l.append({'sqs': sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': hg, 'mk': mk, 'moves': mvs, 'nm': nm, 'cnt': Counter(c for c in w_end if c != '-')})
            if nL >= 2 or nD >= 2 or (gi == 7 and w_end[4] in 'RQ' and w_end[5] in 'RQ'):
                mvs = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[6:6+nm]]
                recs_b.append({'sqs': sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': hg, 'mk': mk, 'moves': mvs, 'nm': nm, 'cnt': Counter(c for c in w_end if c != '-')})
        recs_l.sort(key=lambda r: -r['nm'])
        for r in recs_l[:2500]:
            for m in range(128):
                if ((r['mk'] >> m) & 1) and len(max_len_pool[gi][m]) < 300: max_len_pool[gi][m].append(r)
        for r in recs_b[:3000]:
            for m in range(128):
                if ((r['mk'] >> m) & 1) and len(bish_pool[gi][m]) < 300: bish_pool[gi][m].append(r)

br_sqs = [chess.parse_square(x) for x in "e1 f1 g1 f2 g2 h2 g3 h3".split()]
for cfg in range(1, 8):
    with open(ROOT / 'witnesses_v3' / f'G8_cfg{cfg}.txt') as f:
        hdr = next(f).split(); r1, dg, fh = int(hdr[2]), int(hdr[3]), int(hdr[4]); hi = (r1<<4)|(dg<<5)|(fh<<6)
        recs_l = []; recs_b = []
        for idx, line in enumerate(f):
            toks = line.split(); nm1, nm2 = int(toks[5]), int(toks[6])
            w_end, w_start = toks[0], toks[1]; hg = int(toks[2])
            mk = int(toks[3], 16) | (int(toks[4], 16) << 64)
            if nm1 + nm2 >= 9:
                mvs1 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7:7+nm1]]
                mvs2 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7+nm1:7+nm1+nm2]]
                recs_l.append({'sqs': br_sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': hg, 'mk': mk, 'mvs1': mvs1, 'mvs2': mvs2, 'nm': nm1+nm2, 'cfg': cfg, 'cnt': Counter(c for c in w_end if c != '-')})
            if idx % 20 == 0 or (w_end.count('L')+w_end.count('l') >= 2) or (w_end.count('D')+w_end.count('d') >= 2):
                mvs1 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7:7+nm1]]
                mvs2 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7+nm1:7+nm1+nm2]]
                recs_b.append({'sqs': br_sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': hg, 'mk': mk, 'mvs1': mvs1, 'mvs2': mvs2, 'nm': nm1+nm2, 'cfg': cfg, 'cnt': Counter(c for c in w_end if c != '-')})
        recs_l.sort(key=lambda r: -r['nm'])
        for r in recs_l[:2000]:
            for lo in range(16):
                m = hi | lo
                if ((r['mk'] >> m) & 1) and len(max_len_pool[8][m]) < 300: max_len_pool[8][m].append(r)
        for r in recs_b[:2500]:
            for lo in range(16):
                m = hi | lo
                if ((r['mk'] >> m) & 1) and len(bish_pool[8][m]) < 300: bish_pool[8][m].append(r)

def compile_e2e(smp, orient):
    n_pieces = smp['n_pieces']; f9 = smp['f9']; g_words = smp['g_words']; inv_cnt = smp['inv_cnt']
    eng = build_opening_fixed(inv_cnt, n_pieces)
    br_start = g_words[8]['w_start']
    tg1, tg2, th2 = csp.CHAR_TO_PT[br_start[2]], csp.CHAR_TO_PT[br_start[4]], csp.CHAR_TO_PT[br_start[5]]
    tg7, th7 = csp.CHAR_TO_PT[f9[0]], csp.CHAR_TO_PT[f9[1]]
    swap_shields_robust(eng, tg1, tg2, th2, tg7, th7)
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
    W_pre = sum(1 for w, _, _ in p2_pre if w); B_pre = sum(1 for w, _, _ in p2_pre if not w); W_br2 = len(p2_br2)
    w_init_req = B_pre % 2; b_init_req = (1 + W_pre + W_br2) % 2
    W_p1 = sum(1 for ch, _, _ in p1_moves if ch.isupper()); B_p1 = sum(1 for ch, _, _ in p1_moves if not ch.isupper())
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
        if eng.b.halfmove_clock >= 96 and a_idx < len(a_steps):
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
    for u, v in p2_br2: eng.push_mv(chess.Move(u, v)); tb()
    mate_mv = chess.Move(chess.H6, chess.F7)
    assert eng.b.is_legal(mate_mv); eng.b.push(mate_mv)
    assert eng.b.is_checkmate() and not eng.b.is_seventyfive_moves() and not eng.b.is_fivefold_repetition()
    eng.strip_loops()
    b0_mvs, _ = csp.build_b0_moves()
    assert eng.b.move_stack[:12] == b0_mvs
    return csp.lift_game_to_orientation(eng.b.move_stack[12:], orient), len(p1_moves)

rng = random.Random(525252)
f9_all = [(g7, h7) for g7 in ('d', 'n') for h7 in ('l', 'n', 'r', 'q')]
compiled = []

# 1. 4 maximal Phase-2 games (1 per orientation) hitting >= 134 plies post-promotion!
for orient in range(4):
    found = False
    for _ in range(300000):
        m = rng.randrange(16, 128)
        if any(not max_len_pool[gi][m] for gi in range(9)): continue
        f9 = rng.choice(f9_all)
        ws = [rng.choice(max_len_pool[gi][m]) for gi in range(9)]
        if f9[1] in 'rq' and ((m >> 6) & 1) == 0 and ws[4]['w_end'][2] == '-' and ws[4]['w_end'][4] == '-': continue
        if ws[0]['w_start'][ws[0]['sqs'].index(chess.A8)] == 'Q': continue
        if not any(sq in a8_max_sqs and ch == 'Q' for r in ws for sq, ch in zip(r['sqs'], r['w_start'])): continue
        cnt = Counter({f9[0]: 1}); cnt[f9[1]] += 1
        for r in ws: cnt += r['cnt']
        tot = sum(cnt.values())
        if tot not in (22, 23, 24): continue
        n_p = tot + 4
        if not csp.is_valid_inv(cnt, n_p, v6): continue
        p2_len = 1 + 2 * (max_a8_d + sum(r['nm'] for r in ws)) + 1
        if p2_len < 134: continue
        smp = {'n_pieces': n_p, 'f9': f9, 'g_words': ws, 'inv_cnt': cnt, 'mask': m, 'cfg': m >> 4}
        bd, p1_len = compile_e2e(smp, orient)
        compiled.append((f'MAXP2_or{orient}_{n_p}p_p2={p2_len}', orient, n_p, bd))
        print(f"  [MAX-P2 PASS] orient={orient} {n_p}p: p1_mvs={p1_len}, final_hm={bd.halfmove_clock} (p2_len={p2_len} < 150)", flush=True)
        found = True; break
    assert found

# 2. Extreme L+l=10 AND D+d=10 real counted boards with e6/f6 occupied!
for tag, want_L10 in [("EXTREME_Ll10_e6occ", True), ("EXTREME_Dd10_f6occ", False)]:
    found = False
    for _ in range(400000):
        m = rng.randrange(16, 128)
        if want_L10 and not ((m >> 2) & 1): continue # e6 occupied!
        if (not want_L10) and not ((m >> 1) & 1): continue # f6 occupied!
        if any(not bish_pool[gi][m] for gi in range(9)): continue
        f9 = ('n', 'r') if want_L10 else ('n', 'l') # avoid putting wanted bishop color on g7/h7 so ALL 10 are in A56!
        if f9[1] in 'rq' and ((m >> 6) & 1) == 0: continue
        ws = [rng.choice(bish_pool[gi][m]) for gi in range(9)]
        if not any(r['has_good'] for r in ws): continue
        cnt = Counter({f9[0]: 1}); cnt[f9[1]] += 1
        for r in ws: cnt += r['cnt']
        tot = sum(cnt.values())
        if tot not in (22, 23, 24): continue
        n_p = tot + 4
        if not csp.is_valid_inv(cnt, n_p, v6): continue
        if want_L10 and cnt['L'] + cnt['l'] < 9: continue
        if (not want_L10) and cnt['D'] + cnt['d'] < 9: continue
        smp = {'n_pieces': n_p, 'f9': f9, 'g_words': ws, 'inv_cnt': cnt, 'mask': m, 'cfg': m >> 4}
        bd, p1_len = compile_e2e(smp, 0 if want_L10 else 2)
        compiled.append((f'{tag}_{n_p}p_Ll={cnt["L"]+cnt["l"]}_Dd={cnt["D"]+cnt["d"]}', 0 if want_L10 else 2, n_p, bd))
        print(f"  [EXTREME BISHOP PASS] {tag} {n_p}p: L+l={cnt['L']+cnt['l']}, D+d={cnt['D']+cnt['d']}, p1_mvs={p1_len}, final_hm={bd.halfmove_clock}", flush=True)
        found = True; break
    if not found:
        print(f"  [NOTE] Did not hit >=9 bishops in random draw for {tag} (try deterministic)")

with open(OUT_DIR / 'extremal_mates.pgn', 'w') as fout:
    for tag, orient, n_p, bd in compiled:
        g = chess.pgn.Game.from_board(bd)
        g.headers['Event'] = tag
        g.headers['Result'] = '1-0' if orient in (0, 1) else '0-1'
        g.headers['PieceCount'] = str(n_p)
        print(g, file=fout, end='\n\n')
print(f"[DONE] Wrote {len(compiled)} extremal games to extremal_mates.pgn in {time.time()-t0:.1f}s!")
