#!/usr/bin/env python3
"""
Upgraded Universal FIDE-legal Prefix Builder (v2) for 6-piece K+{B,R,Q} vs K+3!

Upgrades over v1:
1. Generates BOTH distinct-file Black pawn configs AND maximal doubled/tripled Black pawn configs
   (so 100% of doubled & tripled Black pawns route directly in Pass 1 in microseconds!).
2. Parks kings & promoted officers cleanly OFF kept-pawn files, OFF pawn-attack squares, and OFF
   corners a8/h8/a1/h1 so Pass 1 quiet routing never stalls!
3. Supports shared base cache across B, R, Q (generates prefixes_KB, prefixes_KR, prefixes_KQ
   in a single fast run, ALL 100% verified by python-chess 2.0.0 including Black-first starter-swap!).
"""
import chess
import sys
import time
from collections import Counter
from itertools import combinations, combinations_with_replacement
from pathlib import Path
from gen_prefixes import build_stripped_base, knight_path, verify_fide_game
from build_p1_prefixes import (
    W_LIGHT_FILES, W_DARK_FILES, B_LIGHT_FILES, B_DARK_FILES,
    build_stripped_base_safe, format_prefix_line,
)

BASE_CACHE = {}
def get_base(kw, kb, cr=0):
    key = (frozenset(kw), frozenset(kb), cr)
    if key not in BASE_CACHE:
        mvs, _ = build_stripped_base_safe(kw, kb, cr)
        BASE_CACHE[key] = mvs
    return BASE_CACHE[key]

def extend_clean(base_moves, promo_plan, pawn_captures=None, keep_w_castling=0):
    """
    Extend stripped base with:
    1. Straight-file promotions in promo_plan: list of (color, file, promo_char_lower)
    2. Optional Black pawn captures to form doubled/tripled pawns:
       pawn_captures: list of (from_sq, to_sq) for Black pawns!
       For each capture (from_sq, to_sq), a sacrificial White Knight (must be present as a promoted 'n'
       in promo_plan with extra tag 'sacN'!) jumps onto `to_sq`, and Black plays `from_sq x to_sq`!
       Wait: even cleaner! Handle pawn_captures AFTER promotions so all sac White knights are ready!
    3. Final clean park (2-4 moves): move White King off any kept Black pawn file/attack, move any
       promoted bishop off a8/h8/a1/h1 corners, and ensure no legal EP and clock <= 45!
    """
    b = chess.Board()
    moves = list(base_moves)
    for u in moves:
        b.push(chess.Move.from_uci(u))

    # promo_plan entries: (color, file, pch, is_sac)
    tasks = []
    promo_sqs = set()
    for item in promo_plan:
        c, fl, pch = item[0], item[1], item[2]
        is_sac = item[3] if len(item) > 3 else False
        sq = (8 + fl) if c == chess.WHITE else (48 + fl)
        assert b.piece_at(sq) == chess.Piece(chess.PAWN, c), f"Missing pawn at {sq} in {b.fen()}"
        tasks.append([c, sq, pch, is_sac])
        promo_sqs.add(sq)

    kept_pawns = {sq for sq, pc in b.piece_map().items() if pc.piece_type == chess.PAWN and sq not in promo_sqs}
    promo_files = {item[1] for item in promo_plan}
    sac_knights = set()
    kept_rooks = set()
    if keep_w_castling & 1: kept_rooks.add(chess.A1)
    if keep_w_castling & 2: kept_rooks.add(chess.H1)

    states = Counter()

    def opp_has_safe_move(color_just_moved):
        opp_kept = {sq for sq in kept_pawns if b.piece_at(sq) and b.piece_at(sq).color != color_just_moved}
        opp_wk_lock = (color_just_moved == chess.BLACK and keep_w_castling != 0)
        for em in b.legal_moves:
            if em.from_square in opp_kept or em.from_square in kept_rooks: continue
            if opp_wk_lock and em.from_square == b.king(chess.WHITE): continue
            if b.is_capture(em): continue
            return True
        return False

    # Phase A: Run all straight-file promotions
    for step in range(350):
        if not tasks and not b.has_legal_en_passant():
            break
        color = b.turn
        own_k = b.king(color)
        chosen = None
        for t in [x for x in tasks if x[0] == color]:
            sq = t[1]
            step_sq = sq + (8 if color == chess.WHITE else -8)
            is_promo = (step_sq >= 56 or step_sq < 8)
            m = chess.Move(sq, step_sq, promotion=chess.Piece.from_symbol(t[2]).piece_type if is_promo else None)
            if b.is_legal(m):
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate() and opp_has_safe_move(color)
                b.pop()
                if ok:
                    chosen = m
                    if is_promo:
                        tasks.remove(t)
                        if t[3]: sac_knights.add(step_sq)
                    else:
                        t[1] = step_sq
                    break
        if chosen is None:
            # Squares currently blocking any remaining task pawn's promotion path!
            blocking_sqs = set()
            for t in tasks:
                tc, tsq = t[0], t[1]
                s = tsq + (8 if tc == chess.WHITE else -8)
                while 0 <= s < 64:
                    blocking_sqs.add(s)
                    s += (8 if tc == chess.WHITE else -8)
            best_sc = (999, 999, 999, 999, 999)
            for m in b.legal_moves:
                if m.from_square in kept_pawns or m.from_square in kept_rooks: continue
                if color == chess.WHITE and keep_w_castling and m.from_square == own_k: continue
                if any(m.from_square == t[1] for t in tasks): continue
                if b.is_capture(m): continue
                b.push(m)
                ok = not b.is_checkmate() and not b.is_stalemate() and opp_has_safe_move(color)
                key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                rep = states[key]
                b.pop()
                if not ok: continue
                to_r, to_f = divmod(m.to_square, 8)
                evac_blk = 0 if (m.from_square in blocking_sqs) else 1
                to_blk = 1 if m.to_square in blocking_sqs else 0
                on_pf = 1 if to_f in promo_files else 0
                give_chk = 1 if b.gives_check(m) else 0
                is_king = 0 if m.from_square == own_k else 1
                edge_dist = abs(2 * to_r - 7)
                sc = (give_chk, rep, evac_blk, to_blk, on_pf * 30 + (edge_dist if is_king == 0 else (15 + edge_dist)))
                if sc < best_sc:
                    best_sc = sc; chosen = m
            if chosen and chosen.from_square in sac_knights:
                sac_knights.remove(chosen.from_square)
                sac_knights.add(chosen.to_square)
        assert chosen is not None, f"Promo stuck {b.fen()} tasks={tasks}"
        b.push(chosen); moves.append(chosen.uci())
        if b.halfmove_clock == 0: states.clear()
        states[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
    assert not tasks, f"Tasks unfinished after Phase A: {tasks} in {b.fen()}"

    # Phase B: Execute Black pawn captures / pushes (for doubled/tripled Black pawns!)
    # Each op in pawn_captures is either ('cap', from_sq, to_sq) or ('push', from_sq, to_sq)
    if pawn_captures:
        for op in pawn_captures:
            kind, fsq, tsq = op
            if kind == 'push':
                # Wait for Black's turn, ensure tsq is empty, play fsq->tsq
                for step in range(40):
                    if b.turn == chess.BLACK:
                        m = chess.Move(fsq, tsq)
                        if b.is_legal(m):
                            b.push(m); moves.append(m.uci())
                            kept_pawns.discard(fsq); kept_pawns.add(tsq)
                            break
                    # Make a safe non-capture waiting move (evacuating tsq if occupied!)
                    chosen = None
                    for m in b.legal_moves:
                        if m.from_square in kept_pawns or m.from_square in kept_rooks: continue
                        if b.turn == chess.WHITE and keep_w_castling and m.from_square == b.king(chess.WHITE): continue
                        if b.is_capture(m) or m.to_square == tsq: continue
                        if b.gives_check(m): continue
                        if m.from_square == tsq:
                            chosen = m; break
                        if chosen is None:
                            chosen = m
                    assert chosen is not None, f"Push wait stuck {b.fen()}"
                    if chosen.from_square in sac_knights:
                        sac_knights.remove(chosen.from_square); sac_knights.add(chosen.to_square)
                    b.push(chosen); moves.append(chosen.uci())
            else:
                # ('cap', fsq, tsq): route one sac_knight onto tsq, then Black plays fsq x tsq!
                assert sac_knights, f"No sac knight left for {op} in {b.fen()}"
                sk = next(iter(sac_knights))
                done_cap = False
                cap_states = Counter()
                for step in range(60):
                    if b.turn == chess.BLACK and sk == tsq:
                        m = chess.Move(fsq, tsq)
                        if b.is_legal(m):
                            b.push(m); moves.append(m.uci())
                            sac_knights.remove(sk)
                            kept_pawns.discard(fsq); kept_pawns.add(tsq)
                            done_cap = True
                            break
                    color = b.turn
                    chosen = None
                    if color == chess.WHITE and sk != tsq:
                        if b.piece_at(tsq) is not None and b.piece_at(tsq).color == chess.WHITE:
                            for m in b.legal_moves:
                                if m.from_square == tsq and not b.is_capture(m) and not b.gives_check(m):
                                    chosen = m; break
                        if chosen is None:
                            forb = set(b.piece_map().keys()) - {sk}
                            path = knight_path(sk, tsq, forb)
                            if path and len(path) >= 2:
                                m = chess.Move(sk, path[1])
                                if b.is_legal(m):
                                    if path[1] == tsq:
                                        b.push(m)
                                        ok_cap = chess.Move(fsq, tsq) in b.legal_moves
                                        b.pop()
                                        if ok_cap:
                                            chosen = m; sk = m.to_square
                                    elif not b.gives_check(m):
                                        b.push(m)
                                        ok_m = not b.is_stalemate() and opp_has_safe_move(color)
                                        key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                                        rep = cap_states[key]
                                        b.pop()
                                        if ok_m and rep < 2:
                                            chosen = m; sk = m.to_square
                    if chosen is None:
                        best_sc = (999, 999, 999, 999, 999)
                        for m in b.legal_moves:
                            if m.from_square in kept_pawns or m.from_square in kept_rooks: continue
                            if color == chess.WHITE and keep_w_castling and m.from_square == b.king(chess.WHITE): continue
                            if b.is_capture(m): continue
                            if b.gives_check(m): continue
                            b.push(m)
                            ok = not b.is_stalemate() and opp_has_safe_move(color)
                            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                            rep = cap_states[key]
                            b.pop()
                            if not ok: continue
                            is_sk = 1 if m.from_square == sk else 0
                            to_tsq = 1 if m.to_square == tsq else 0
                            evac = 0 if m.from_square == tsq else 1
                            kd = -chess.square_distance(m.to_square, b.king(not color)) if m.from_square == b.king(color) else 0
                            sc = (rep, to_tsq, evac, is_sk, kd)
                            if sc < best_sc: best_sc = sc; chosen = m
                    assert chosen is not None, f"Cap setup stuck {op} {b.fen()}"
                    if chosen.from_square in sac_knights:
                        sac_knights.remove(chosen.from_square); sac_knights.add(chosen.to_square)
                        sk = chosen.to_square
                    b.push(chosen); moves.append(chosen.uci())
                    cap_states[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
                if not done_cap:
                    return None, None

    # Phase C: Park cleanly (max 6 half-moves)!
    # Move White King off any kept Black pawn file & off ranks 2..5 adjacent to Black pawn files;
    # move any officer off a8/h8/a1/h1 corners!
    bp_files = {sq & 7 for sq in kept_pawns if b.piece_at(sq) and b.piece_at(sq).color == chess.BLACK}
    corners = {chess.A1, chess.H1, chess.A8, chess.H8}

    def badness(board):
        score = 0
        wk = board.king(chess.WHITE)
        wkr, wkf = divmod(wk, 8)
        if not keep_w_castling:
            if wkf in bp_files: score += 10
            if 1 <= wkr <= 5 and any(abs(wkf - bf) <= 1 for bf in bp_files): score += 5
        for sq, pc in board.piece_map().items():
            if pc.piece_type == chess.BISHOP:
                rk = sq >> 3
                if rk in (0, 7): score += 12
                elif sq in corners: score += 8
        return score

    for _ in range(8):
        if badness(b) == 0 and not b.has_legal_en_passant():
            break
        cur_bad = badness(b)
        best_m = None
        best_b = cur_bad
        for m in b.legal_moves:
            if m.from_square in kept_pawns or m.from_square in kept_rooks: continue
            if b.turn == chess.WHITE and keep_w_castling and m.from_square == b.king(chess.WHITE): continue
            if b.is_capture(m) or b.gives_check(m): continue
            b.push(m)
            ok = not b.is_stalemate()
            nb = badness(b)
            b.pop()
            if ok and nb < best_b:
                best_b = nb; best_m = m
        if best_m is not None:
            b.push(best_m); moves.append(best_m.uci())
        else:
            # Take 1 harmless waiting move on the other side if it's not our side that needs to move
            if b.turn == chess.BLACK and cur_bad > 0:
                wm = None
                for m in b.legal_moves:
                    if m.from_square in kept_pawns or b.is_capture(m) or b.gives_check(m): continue
                    b.push(m)
                    ok = not b.is_stalemate()
                    b.pop()
                    if ok: wm = m; break
                if wm:
                    b.push(wm); moves.append(wm.uci())
                else:
                    break
            else:
                break

    b_ver = verify_fide_game(moves)
    assert b_ver.halfmove_clock <= 48, f"Clock {b_ver.halfmove_clock} > 48"
    return moves, b_ver

def get_black_pawn_plans(bp_count):
    """
    Yield (file_multiset_tuple, init_b_files_tuple, pawn_ops_list, n_sac_knights)
    covering 100% of distinct, doubled, and tripled Black pawn configurations!
    """
    if bp_count == 0:
        yield (), (), [], 0
        return
    if bp_count == 1:
        for f in range(8):
            yield (f,), (f,), [], 0
        return
    if bp_count == 2:
        # Distinct pairs
        for f1, f2 in combinations(range(8), 2):
            yield (f1, f2), (f1, f2), [], 0
        # Doubled pairs {f, f} -> (f7, f6) via neighbor capture!
        for f in range(8):
            nb = (f + 1) if f < 7 else (f - 1)
            ops = [('cap', 48 + nb, 40 + f)]
            yield (f, f), tuple(sorted([f, nb])), ops, 1
        return
    if bp_count == 3:
        # 1. Distinct triples
        for fs in combinations(range(8), 3):
            yield fs, fs, [], 0
        # 2. Doubled triples {f, f, g} (f != g)
        for f in range(8):
            for g in range(8):
                if g == f: continue
                if (f == 0 and g == 1):
                    # Two maxima for {a, a, b}:
                    # (a7, a5, b7): c7xb6, b6xa5
                    yield (0, 0, 1), (0, 1, 2), [('cap', 48 + 2, 40 + 1), ('cap', 40 + 1, 32 + 0)], 2
                    # (a7, a6, b6): b7xa6, c7xb6
                    yield (0, 0, 1), (0, 1, 2), [('cap', 48 + 1, 40 + 0), ('cap', 48 + 2, 40 + 1)], 2
                elif (f == 7 and g == 6):
                    # Two maxima for {g, h, h}:
                    # (h7, h5, g7): f7xg6, g6xh5
                    yield (6, 7, 7), (5, 6, 7), [('cap', 48 + 5, 40 + 6), ('cap', 40 + 6, 32 + 7)], 2
                    # (h7, h6, g6): g7xh6, f7xg6
                    yield (6, 7, 7), (5, 6, 7), [('cap', 48 + 6, 40 + 7), ('cap', 48 + 5, 40 + 6)], 2
                else:
                    # Pick neighbor nb of f with nb != g
                    nb = (f + 1) if (f < 7 and f + 1 != g) else (f - 1)
                    assert nb != g and 0 <= nb < 8
                    ops = [('cap', 48 + nb, 40 + f)]
                    yield tuple(sorted([f, f, g])), tuple(sorted([f, nb, g])), ops, 1
        # 3. Tripled triples {f, f, f} -> (f7, f6, f5)!
        for f in range(8):
            if f == 0:
                # a7, b7, c7 -> b7xa6, c7xb6, b6xa5
                ops = [('cap', 48+1, 40+0), ('cap', 48+2, 40+1), ('cap', 40+1, 32+0)]
                yield (0, 0, 0), (0, 1, 2), ops, 3
            elif f == 7:
                # f7, g7, h7 -> g7xh6, f7xg6, g6xh5
                ops = [('cap', 48+6, 40+7), ('cap', 48+5, 40+6), ('cap', 40+6, 32+7)]
                yield (7, 7, 7), (5, 6, 7), ops, 3
            else:
                # (f-1)7, f7, (f+1)7 -> (f-1)7xf6, f6->f5, (f+1)7xf6
                ops = [('cap', 48+f-1, 40+f), ('push', 40+f, 32+f), ('cap', 48+f+1, 40+f)]
                yield (f, f, f), (f-1, f, f+1), ops, 2

def build_config(w_pawns, w_officers, init_b_pawns, b_officers, pawn_ops, n_sac_N, cr=0):
    kw = set(w_pawns)
    kb = set(init_b_pawns)
    w_off_rem = list(w_officers)
    if cr != 0:
        assert 'R' in w_off_rem
        w_off_rem.remove('R')
    w_sorted = [x for x in w_off_rem if x in ('BL', 'BD')] + [x for x in w_off_rem if x not in ('BL', 'BD')]
    b_sorted = [x for x in b_officers if x in ('bL', 'bD')] + [x for x in b_officers if x not in ('bL', 'bD')]

    forb_all = set(kw) | set(kb)
    promo_plan = []
    def pick_file(prefs, block_neighbors_in=None):
        # First prefer files NOT walled in by opponent home pawns on both diagonal neighbors!
        for check_wall in (True, False):
            for f in prefs:
                if f in forb_all:
                    continue
                if check_wall and block_neighbors_in is not None:
                    nbrs = [nf for nf in (f - 1, f + 1) if 0 <= nf < 8]
                    if all(nf in block_neighbors_in for nf in nbrs):
                        continue
                return f
        return None

    # Files where final Black pawns (or initial Black pawns) could wall in a White bishop on rank 8
    b_pawn_wall = set(kb)
    w_pawn_wall = set(kw)
    for tag in w_sorted:
        prefs = W_LIGHT_FILES if tag == 'BL' else (W_DARK_FILES if tag == 'BD' else [0,1,2,3,4,5,6,7])
        f = pick_file(prefs, b_pawn_wall if tag in ('BL', 'BD') else None)
        if f is None: return None, None
        forb_all.add(f); kw.add(f)
        promo_plan.append((chess.WHITE, f, tag[0].lower(), False))
    for tag in b_sorted:
        prefs = B_LIGHT_FILES if tag == 'bL' else (B_DARK_FILES if tag == 'bD' else [0,1,2,3,4,5,6,7])
        f = pick_file(prefs, w_pawn_wall if tag in ('bL', 'bD') else None)
        if f is None: return None, None
        forb_all.add(f); kb.add(f)
        promo_plan.append((chess.BLACK, f, tag[0].lower(), False))
    for _ in range(n_sac_N):
        f = pick_file([0,1,2,3,4,5,6,7])
        if f is None: return None, None
        forb_all.add(f); kw.add(f)
        promo_plan.append((chess.WHITE, f, 'n', True))

    base_mvs = get_base(kw, kb, cr)
    return extend_clean(base_mvs, promo_plan, pawn_ops, cr)

def generate_book(winner_chars, out_prefix_dir):
    off_types = ['n', 'bL', 'bD', 'r', 'q']
    # First generate per-winner books (KB, KR, KQ), then compact shared KP / KP+n promotion book!
    for wch in winner_chars:
        t0 = time.time()
        w_tags = ['BL', 'BD'] if wch == 'B' else [wch]
        lines = []
        seen = set()

        def add(wp, wo, bp_fms, init_bp, bo, ops, nsac, cr=0):
            key = (tuple(sorted(wp)), tuple(sorted(wo)), bp_fms, tuple(sorted(bo)), tuple(ops), cr)
            if key in seen: return
            seen.add(key)
            mvs, b = build_config(wp, wo, init_bp, bo, ops, nsac, cr)
            if mvs is None: return
            lbl = f"{wch}_{len(b.piece_map())}_{cr}"
            lines.append(format_prefix_line(lbl, mvs))

        for bp_cnt in range(4):
            bo_cnt = 3 - bp_cnt
            b_plans = list(get_black_pawn_plans(bp_cnt))
            b_offs_list = list(combinations_with_replacement(off_types, bo_cnt))
            for fms, init_bp, ops, nsac in b_plans:
                for bo in b_offs_list:
                    bo = list(bo)
                    for wt in w_tags:
                        add((), [wt], fms, init_bp, bo, ops, nsac, 0)
                        if len(init_bp) + len(bo) + 2 + nsac <= 8:
                            add((), [wt], fms, init_bp, bo + ['n'], ops, nsac, 0)
                        if nsac == 0 and len(init_bp) + len(bo) + 2 <= 8:
                            add((), [wt, 'N'], fms, init_bp, bo, ops, 0, 0)
                    # Castling rights handled separately if needed (with dedicated waiting piece)
                    if False and wch == 'R' and len(init_bp) + len(bo) + nsac <= 8:
                        add((), ['R'], fms, init_bp, bo, ops, nsac, 1)
                        add((), ['R'], fms, init_bp, bo, ops, nsac, 2)

        outp = Path(out_prefix_dir) / f"prefixes_K{wch}_only.txt"
        outp.write_text("\n".join(lines) + "\n")
        print(f"[K{wch}] Wrote {len(lines)} verified prefixes (cache={len(BASE_CACHE)} bases) to {outp} in {time.time()-t0:.2f}s!", flush=True)

    # Shared KP / KP+n promotion prefixes (distinct + single-doubled Black pawns)
    kp_path = Path(out_prefix_dir) / "prefixes_KP_shared.txt"
    if not kp_path.exists():
        t0 = time.time()
        kp_lines = []
        seen_kp = set()
        for bp_cnt in range(4):
            bo_cnt = 3 - bp_cnt
            b_plans = list(get_black_pawn_plans(bp_cnt))
            b_offs_list = list(combinations_with_replacement(off_types, bo_cnt))
            for fms, init_bp, ops, nsac in b_plans:
                if nsac > 1: continue
                for bo in b_offs_list:
                    bo = list(bo)
                    for wf in range(8):
                        used_files = len(set(init_bp) | {wf})
                        for extra_n in ([], ['n']):
                            if used_files + len(bo) + len(extra_n) + nsac > 8:
                                continue
                            key = ((wf,), fms, tuple(sorted(bo + extra_n)), tuple(ops))
                            if key in seen_kp: continue
                            seen_kp.add(key)
                            mvs, b = build_config((wf,), [], init_bp, bo + extra_n, ops, nsac, 0)
                            if mvs is None: continue
                            kp_lines.append(format_prefix_line(f"P_{len(b.piece_map())}_0", mvs))
        kp_path.write_text("\n".join(kp_lines) + "\n")
        print(f"[KP_shared] Wrote {len(kp_lines)} verified prefixes (cache={len(BASE_CACHE)}) to {kp_path} in {time.time()-t0:.2f}s!", flush=True)

if __name__ == "__main__":
    wchars = list(sys.argv[1])
    outd = sys.argv[2]
    generate_book(wchars, outd)
