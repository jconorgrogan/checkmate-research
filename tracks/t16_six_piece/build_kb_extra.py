#!/usr/bin/env python3
"""
Generate exact verified passed-P7 & tripled-KP promotion prefixes (plus multi-rook/queen scattered prefixes!)
1. Passed-P7 prefixes: White pawn on rank 7 (a7, b7, g7, h7) ABOVE a Black pawn on rank 6 on the same file
   (formed by Black pushing p7->p6, then White pawn capturing a Black sac knight onto rank 7!),
   plus optional Black knight `n` for capture-promotion (g7xh8=B#, b7xa8=B#, etc.)!
2. Tripled-pawn KP prefixes for a-file / h-file tripled Black pawns + White P on h7/a7!
3. Scattered-slider 2nd prefixes for KR and KQ (rooks/queens parked on DIFFERENT ranks & files,
   never blocking each other on rank 1!).
"""
import chess
import time
from collections import Counter
from pathlib import Path
from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes import (
    W_LIGHT_FILES, W_DARK_FILES, B_LIGHT_FILES, B_DARK_FILES, format_prefix_line
)
from build_p1_prefixes_v2 import get_base, extend_clean, get_black_pawn_plans

def build_passed_p7_prefix(wf, bp_fms, init_bp, bo, ops, nsac_w, extra_n=False):
    """
    Build a verified prefix where:
    - White has a pawn on (wf, rank 7) (i.e. square 48 + wf)
    - Black has pawns matching `bp_fms` (with any pawn on file `wf` pushed to rank <= 6 FIRST!)
    - Black has officers `bo` (+ optional 'n' if extra_n=True)
    How?
    1. Start with White pawn on an adjacent file `wf_src` (wf-1 or wf+1, avoiding collisions)
       + Black sac knight `sac_bn` (1 extra Black pawn promoted to 'n'!)
       + all other pieces!
    2. First run promotions & Black pawn ops (`extend_clean`), PLUS push any Black pawn on `wf7` -> `wf6`!
    3. Jump Black sac knight `sac_bn` onto `(wf, 7)` (square 48+wf), march White pawn `wf_src` to `(wf_src, 6)`,
       and play `wf_src6 x wf7`!
    """
    # Actually: if wf is NOT in init_bp, we don't even need a capture — normal straight-file KP works!
    # We ONLY need this when wf IS in bp_fms (so a Black pawn is on file wf!).
    kw = set()
    kb = set(init_bp)
    # Pick wf_src adjacent to wf and not in kb
    wf_src = None
    for cand in ([wf - 1, wf + 1] if wf > 0 else [1]):
        if 0 <= cand < 8 and cand not in kb:
            wf_src = cand; break
    if wf_src is None:
        # Try any file if we do 2 captures? Wait: for our 218 cases, wf is 0,1,6,7 and we only have 1..3 black pawns!
        for cand in [wf - 1, wf + 1]:
            if 0 <= cand < 8:
                wf_src = cand; break
    assert wf_src is not None
    # Note: wf_src is a KEPT White pawn (does not promote in Phase A), so it's fine if wf_src is in kb!
    kw.add(wf_src)
    forb_all = set(kw) | set(kb)
    promo_plan = []
    b_offs = list(bo) + (['n'] if extra_n else [])
    b_sorted = [x for x in b_offs if x in ('bL', 'bD')] + [x for x in b_offs if x not in ('bL', 'bD')]
    def pick(prefs):
        for f in prefs:
            if f not in forb_all: return f
        return None
    for tag in b_sorted:
        prefs = B_LIGHT_FILES if tag == 'bL' else (B_DARK_FILES if tag == 'bD' else [0,1,2,3,4,5,6,7])
        f = pick(prefs)
        if f is None: return None, None
        forb_all.add(f); kb.add(f)
        promo_plan.append((chess.BLACK, f, tag[0].lower(), False))
    # Add 1 Black sac knight to be captured by White pawn on (wf, 7) (if wf_src != wf)!
    f_bsac = pick([0,1,2,3,4,5,6,7])
    if f_bsac is None: return None, None
    forb_all.add(f_bsac); kb.add(f_bsac)
    promo_plan.append((chess.BLACK, f_bsac, 'n', False))
    for _ in range(nsac_w):
        f = pick([0,1,2,3,4,5,6,7])
        if f is None: return None, None
        forb_all.add(f); kw.add(f)
        promo_plan.append((chess.WHITE, f, 'n', True))

    base_mvs = get_base(kw, kb, 0)
    # Run Phase A + B (promotions + Black pawn ops)
    mvs, b = extend_clean(base_mvs, promo_plan, ops, 0)
    if mvs is None: return None, None

    # Now b has: White pawn on (wf_src, 2), Black pawn on (wf, 7) (maybe already <=6), and >=1 Black knight!
    b = chess.Board()
    moves = list(mvs)
    for u in moves: b.push(chess.Move.from_uci(u))

    wp_sq = 8 + wf_src
    assert b.piece_at(wp_sq) == chess.Piece(chess.PAWN, chess.WHITE)
    # Identify a Black knight to sacrifice on target_sq = 48 + wf!
    target_sq = 48 + wf
    b_knights = [sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.KNIGHT, chess.BLACK)]
    assert b_knights
    sac_bn = b_knights[-1]
    bp_sqs = {sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.PAWN, chess.BLACK)}

    # Step 1: If a Black pawn sits on target_sq (wf7), push it to wf6 (40 + wf)!
    # Step 2: March White pawn wp_sq straight up wf_src to rank 6 (40 + wf_src)!
    # Step 3: Route sac_bn to target_sq (48 + wf), then White plays (40 + wf_src) x (48 + wf)!
    wp_goal_pre = 40 + wf_src
    st = Counter()
    done = False
    for step in range(160):
        color = b.turn
        # Ready to capture?
        if color == chess.WHITE and wp_sq == wp_goal_pre and sac_bn == target_sq:
            m = chess.Move(wp_sq, target_sq)
            if b.is_legal(m):
                b.push(m); moves.append(m.uci())
                done = True; break
        chosen = None
        if color == chess.BLACK:
            # Push bp off target_sq if present!
            if target_sq in bp_sqs:
                m = chess.Move(target_sq, target_sq - 8)
                if b.is_legal(m):
                    b.push(m); moves.append(m.uci())
                    bp_sqs.remove(target_sq); bp_sqs.add(target_sq - 8)
                    st.clear(); continue
            # Also if a Black pawn sits on wp's path (wf_src, rank 3..7), push it down? (Wait: shouldn't happen unless wf_src == bp file)
            if sac_bn != target_sq and target_sq not in bp_sqs:
                # Route sac_bn to target_sq!
                forb = set(b.piece_map().keys()) - {sac_bn}
                path = knight_path(sac_bn, target_sq, forb)
                if path and len(path) >= 2:
                    m = chess.Move(sac_bn, path[1])
                    if b.is_legal(m):
                        if path[1] == target_sq and wp_sq == wp_goal_pre:
                            b.push(m)
                            ok = chess.Move(wp_sq, target_sq) in b.legal_moves
                            b.pop()
                            if ok: chosen = m; sac_bn = m.to_square
                        elif not b.gives_check(m):
                            b.push(m); ok = not b.is_stalemate(); b.pop()
                            if ok: chosen = m; sac_bn = m.to_square
        else:
            # White: march wp_sq up to wp_goal_pre!
            if wp_sq != wp_goal_pre:
                m = chess.Move(wp_sq, wp_sq + 8)
                if b.is_legal(m):
                    b.push(m); ok = not b.is_stalemate() and not b.is_checkmate(); b.pop()
                    if ok: chosen = m; wp_sq += 8
        if chosen is None:
            # Waiting move (evacuate wp_sq+8 or target_sq if blocking!)
            blk = set()
            if wp_sq != wp_goal_pre: blk.add(wp_sq + 8)
            blk.add(target_sq)
            best_sc = (999, 999, 999, 999)
            for m in b.legal_moves:
                if m.from_square in bp_sqs or m.from_square == wp_sq: continue
                if b.is_capture(m) or b.gives_check(m): continue
                if color == chess.BLACK and m.from_square == sac_bn and sac_bn == target_sq: continue
                b.push(m)
                ok = not b.is_stalemate()
                # Also verify opponent isn't boxed in with zero non-kept, non-capture moves!
                if ok:
                    ok = any(
                        em.from_square not in bp_sqs and em.from_square != wp_sq and not b.is_capture(em)
                        for em in b.legal_moves
                    )
                rep = st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                b.pop()
                if not ok: continue
                evac = 0 if m.from_square in blk else 1
                to_b = 1 if m.to_square in blk else 0
                to_r, to_f = divmod(m.to_square, 8)
                center = abs(2 * to_r - 7) + abs(2 * to_f - 7)
                sc = (rep, to_b, evac, center)
                if sc < best_sc: best_sc = sc; chosen = m
            if chosen and chosen.from_square == sac_bn: sac_bn = chosen.to_square
        assert chosen is not None, f"Passed P7 stuck {b.fen()}"
        b.push(chosen); moves.append(chosen.uci())
        if b.halfmove_clock == 0: st.clear()
        st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
    if not done:
        return None, None
    b_ver = verify_fide_game(moves)
    if b_ver.halfmove_clock > 48:
        return None, None
    return moves, b_ver

if __name__ == "__main__":
    t0 = time.time()
    lines = []
    # 1. Generate passed-P7 prefixes for ALL 218 KB residual patterns!
    # Patterns:
    # (a) Bpbb: P on g7 (wf=6) + p on g6 + bL/bD + bL/bD + n; and P on b7 (wf=1) + p on b6 + bL/bD + bL/bD + n
    for wf in (0, 1, 6, 7):
        for b1 in ('bL', 'bD'):
            for b2 in ('bL', 'bD'):
                if b1 > b2: continue
                for exn in (False, True):
                    mvs, b = build_passed_p7_prefix(wf, (wf,), (wf,), [b1, b2], [], 0, exn)
                    if mvs: lines.append(format_prefix_line(f"P7_{len(b.piece_map())}_0", mvs))
    # (b) Bppb: P on h7/g7/a7/b7 + 2 black pawns (1 on wf or adj) + bL/bD (+ optional n)
    for wf in (0, 1, 6, 7):
        for f2 in range(8):
            if f2 == wf:
                fms = (wf, wf)
                nb = wf + 1 if wf < 7 else wf - 1
                init_bp = tuple(sorted([wf, nb]))
                ops = [('cap', 48 + nb, 40 + wf)]
                nsac = 1
            else:
                fms = tuple(sorted([wf, f2]))
                init_bp = fms
                ops = []
                nsac = 0
            for b1 in ('bL', 'bD'):
                for exn in (False, True):
                    mvs, b = build_passed_p7_prefix(wf, fms, init_bp, [b1], ops, nsac, exn)
                    if mvs: lines.append(format_prefix_line(f"P7_{len(b.piece_map())}_0", mvs))
    # (c) Bppp: P on h7/g7/a7/b7 + 3 black pawns (distinct, doubled, tripled!) (+ optional n)
    plans3 = list(get_black_pawn_plans(3))
    for wf in (0, 1, 6, 7):
        for fms, init_bp, ops, nsac in plans3:
            if wf in fms:
                for exn in (False, True):
                    mvs, b = build_passed_p7_prefix(wf, fms, init_bp, [], ops, nsac, exn)
                    if mvs: lines.append(format_prefix_line(f"P7_{len(b.piece_map())}_0", mvs))
            elif nsac >= 2:
                # Tripled/double-cap KP without wf collision (e.g. tripled a-pawns + Ph7!)
                from build_p1_prefixes_v2 import build_config
                for exn in (False, True):
                    mvs, b = build_config((wf,), [], init_bp, ['n'] if exn else [], ops, nsac, 0)
                    if mvs: lines.append(format_prefix_line(f"P3_{len(b.piece_map())}_0", mvs))

    outp = Path("/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KB_extra.txt")
    outp.write_text("\n".join(lines) + "\n")
    print(f"Wrote {len(lines)} verified extra passed-P7/tripled-KP prefixes in {time.time()-t0:.2f}s!", flush=True)
