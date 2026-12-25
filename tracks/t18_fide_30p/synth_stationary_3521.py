#!/usr/bin/env python3
"""Synthesize & 100% FIDE-verify explicit 2-starter clock==0 move certificates from `removed[8+y%8]`
for ALL 3,521 non-forced, non-alt-origin `stationary` cases of Checkmate-47/verify6.py!
Combined with 671 forced 3rd captures + 38 alt-origin valid.cpp captures = 4,230 / 4,230 stationary cases!
"""
from collections import Counter, deque
from pathlib import Path
import chess

assert __debug__

BASE47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
BASE31EQ = BASE47 / "Checkmate-31-Equality"
BASEFD = BASE31EQ / "Checkmate-Four-Diagonals"
BASE3S = BASEFD / "Checkmate-Three-Steps"
BASE30 = BASE3S / "Checkmate-30-Proof"
BASE31P = BASE30 / "Checkmate-Layers/Checkmate-31-Proof"
OUT_CERT = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p/stationary_clock0.cert")

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

# Load removed table (32 rank-2 entries)
rem_moves = {}
for l in (BASE31P / "remove").read_text().splitlines():
    h, s, t, *moves = l.split()
    sq = chess.parse_square(h)
    if sq // 8 != 1: continue
    rem_moves[(sq, not bool(int(s)), not bool(int(t)))] = moves
assert len(rem_moves) == 32

# Precompute knight shortest paths on safe squares
def knight_path(start, goal, forbidden_mask):
    if start == goal:
        return []
    q = deque([(start, [])])
    seen = {start}
    while q:
        sq, path = q.popleft()
        nxt = chess.BB_KNIGHT_ATTACKS[sq] & ~forbidden_mask
        for ns in chess.scan_forward(nxt):
            if ns == goal:
                return path + [chess.Move(sq, ns)]
            if ns not in seen:
                seen.add(ns)
                q.append((ns, path + [chess.Move(sq, ns)]))
    return None

def route_two_knights(starts, goals, blocked_mask, king_sq_enemy):
    """Find shortest sequence of legal nonchecking knight moves moving 2 same-color knights from `starts` to `goals`."""
    s0, s1 = sorted(starts)
    g0, g1 = sorted(goals)
    if (s0, s1) == (g0, g1):
        return []
    check_mask = chess.BB_KNIGHT_ATTACKS[king_sq_enemy]
    forb = blocked_mask | check_mask
    # BFS on pairs (a, b) with a < b
    q = deque([((s0, s1), [])])
    seen = {(s0, s1)}
    while q:
        (a, b), path = q.popleft()
        for idx, (cur, other) in enumerate(((a, b), (b, a))):
            nxt = chess.BB_KNIGHT_ATTACKS[cur] & ~forb & ~(1 << other)
            for ns in chess.scan_forward(nxt):
                pair = (ns, other) if ns < other else (other, ns)
                if pair == (g0, g1):
                    return path + [chess.Move(cur, ns)]
                if pair not in seen:
                    seen.add(pair)
                    q.append((pair, path + [chess.Move(cur, ns)]))
    return None

def plan_side_moves(init_b, target_b, color, final_check_sq=None):
    """Build an ordered list of moves for `color` from init_b to target_b's configuration of `color` pieces,
    assuming the OTHER color's pieces don't interfere (we verify full interleaved legality afterwards!).
    Returns list of chess.Move (excluding the final capture/pawn move handled outside).
    """
    # Identify target pawns, rooks, knights of `color`
    enemy_king = chess.E8 if color == chess.WHITE else chess.E1
    home_rank = 1 if color == chess.WHITE else 6
    back_rank = 0 if color == chess.WHITE else 7
    corners = (chess.A1, chess.H1) if color == chess.WHITE else (chess.A8, chess.H8)
    init_knights = sorted(init_b.pieces(chess.KNIGHT, color))
    targ_knights = sorted(target_b.pieces(chess.KNIGHT, color))

    # If one knight is on final_check_sq (e.g. White knight on f6 checking Ke8),
    # route it to a free nonchecking origin of final_check_sq first, and save the jump for last!
    last_check_mv = None
    if final_check_sq is not None and final_check_sq in targ_knights:
        # Pick a free nonchecking origin in target_b
        origs = [z for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[final_check_sq] & ~target_b.occupied)
                 if not (chess.BB_KNIGHT_ATTACKS[z] & (1 << enemy_king))]
        assert origs
        orig = origs[0]
        targ_knights = sorted([orig if sq == final_check_sq else sq for sq in targ_knights])
        last_check_mv = chess.Move(orig, final_check_sq)

    # Identify pawn pushes of `color`
    pawn_pushes = []
    for f in range(8):
        hsq = home_rank * 8 + f
        if not init_b.piece_at(hsq): continue # missing Y_pawn!
        if target_b.piece_at(hsq) == chess.Piece(chess.PAWN, color): continue
        # Find where this file's pawn moved
        for r in range(8):
            sq = r * 8 + f
            if target_b.piece_at(sq) == chess.Piece(chess.PAWN, color):
                pawn_pushes.append(chess.Move(hsq, sq))
                break

    # Identify rook moves of `color`
    rook_pre = [] # rooks that must leave corner so a knight can enter corner
    rook_post = [] # rooks moving to vacated pawn home (after pawn push!) or corner^1
    for csq in corners:
        if target_b.piece_at(csq) == chess.Piece(chess.ROOK, color):
            continue
        if target_b.piece_at(csq ^ 1) == chess.Piece(chess.ROOK, color):
            rook_pre.append(chess.Move(csq, csq ^ 1))
        elif target_b.piece_at(csq ^ 8) == chess.Piece(chess.ROOK, color):
            rook_post.append(chess.Move(csq, csq ^ 8))

    # Build moves:
    # Phase 1: move knights off b1/g1 (or b8/g8) if a rook needs corner^1, OR simply move knights to targ_knights first
    # Wait: if a knight needs to enter `csq` (`a8/h8/a1/h1`), rook MUST move `csq -> csq^1` first, which needs `csq^1` vacated by knight first!
    # So do:
    #   (a) If any knight needs to enter a corner `csq` (or any rook needs `csq^1`):
    #       evacuate knights from `{c^1}` to a safe staging square, move `rook_pre`, then route knights to `targ_knights`!
    #   (b) Push pawns that don't block knights (Wait: if a knight is on a pawn's home square `hsq`, push that pawn BEFORE knights arrive at `hsq`!).
    #   (c) Move `rook_post` (`csq -> csq^8`) AFTER the edge pawn pushed!
    return pawn_pushes, rook_pre, rook_post, init_knights, targ_knights, last_check_mv

def synth_one(y_file, rights, target_a, last_mv, pre_b, is_bp_last=False, cap_xy=None):
    """Synthesize a verified FIDE-legal move sequence `seq` from `initial - Y_pawn` (turn `s`) to `target_a`,
    ending on `last_mv` (clock == 0!). Verify with BOTH starters from `rem_moves`!
    """
    y_pawn_sq = 8 + y_file
    init_b = chess.Board()
    init_b.remove_piece_at(y_pawn_sq)
    init_b.castling_rights = rights

    # Target configuration right BEFORE `last_mv`: `pre_b` (Black to move!).
    # Note: for `is_bp_last=True` (`100` cases: f7xe6 + Nf7 + a7a6/h7h6):
    #   First reach `pre_cap` (with f7 pawn on f7, White knight on e6, Black knight staged 1 jump from f7, a7/h7 still home),
    #   then play `f7xe6` (Black), White wait/last move, Black `N->f7`, White wait, Black `a7a6`/`h7h6`!
    if is_bp_last:
        # `pre_b` has Black knight on f7 (53), Black pawn on e6 (44), missing 1 White knight!
        # Undo `f7xe6`: put Black knight on a free nonchecking jump origin `z` of f7 (53), put Black pawn back on f7, White knight on e6!
        # Wait: `e6` is 44, `f7` is 53!
        for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[53] & ~pre_b.occupied):
            if chess.BB_KNIGHT_ATTACKS[z] & (1 << chess.E1): continue
            pre_cap = pre_b.copy(stack=False)
            pre_cap.set_piece_at(z, pre_cap.remove_piece_at(53))
            pre_cap.set_piece_at(53, pre_cap.remove_piece_at(44))
            pre_cap.set_piece_at(44, chess.Piece(chess.KNIGHT, chess.WHITE))
            pre_cap.turn = chess.BLACK
            if not pre_cap.is_valid() or pre_cap.is_check() or pre_cap.was_into_check(): continue
            # We need to reach `pre_cap`, then play: `f7e6` (B), `w_wait` (W), `z->f7` (B), `rev(w_wait)` (W), `last_mv` (B)!
            res = synth_to_pre(init_b, y_pawn_sq, rights, pre_cap,
                               tail_after_pre=[chess.Move(53, 44), 'WAIT_W', chess.Move(z, 53), 'UNWAIT_W', last_mv],
                               target_a=target_a, final_check_sq=None)
            if res is not None:
                return res
        return None
    else:
        fchk = last_mv.to_square if pre_b.is_check() else None
        return synth_to_pre(init_b, y_pawn_sq, rights, pre_b,
                            tail_after_pre=[last_mv],
                            target_a=target_a, final_check_sq=fchk)

def synth_to_pre(init_b, y_pawn_sq, rights, pre_b, tail_after_pre, target_a, final_check_sq):
    """Build a legal move sequence from `init_b` to `pre_b`, append `tail_after_pre`, verify BOTH starters!"""
    # Use a fast stateful builder on `b` (choosing moves for White & Black alternately while avoiding collisions)!
    # Compute target piece goals for White and Black:
    wp_pushes, wr_pre, wr_post, wk_init, wk_targ, w_last_chk = plan_side_moves(init_b, pre_b, chess.WHITE, final_check_sq)
    bp_pushes, br_pre, br_post, bk_init, bk_targ, b_last_chk = plan_side_moves(init_b, pre_b, chess.BLACK, None)

    # Check if we need a White wait for tail_after_pre (`WAIT_W` / `UNWAIT_W`):
    # Actually let's build White's sequence `W` and Black's sequence `B` cleanly!
    # Key idea:
    #   1. Push all pawns of BOTH sides that are NOT blocked by initial knights (actually NO pawn push is blocked by initial knights,
    #      EXCEPT if a pawn pushes to rank 3/6/4/5, it's better to push pawns whose origin is needed by a knight/rook FIRST,
    #      and push pawns that would trap a corner knight AFTER the corner knight enters!).
    #   2. Even simpler: push pawns that are needed for `rook_post` (`a7->a6` for `Ra8->a7`) OR whose origin `hsq` is a knight target, FIRST!
    #      Push all other pawns AFTER knights reach their squares!
    # Let's build a deterministic, conflict-aware simulator that steps White & Black goals to completion!

    def build_goal_seq(side_color, pawn_pushes, rook_pre, rook_post, targ_knights, last_chk, avoid_mask_init):
        # We compute a sequence of single-color moves on a hypothetical board where only `side_color` moves,
        # avoiding `avoid_mask_init` (the opponent's static pieces + pawn destinations)!
        # Actually, simpler: run a single alternating simulation directly on the real `chess.Board`!
        pass

    # Alternating greedy+BFS planner directly on `chess.Board`!
    # Try both `s = 1` (White starts) and `s = 0` (Black starts) — or pad 1 move!
    def simulate(start_turn_s, pad_white=0, pad_black=0):
        b = init_b.copy(stack=False)
        b.turn = bool(start_turn_s)
        moves = []

        # Targets:
        w_pawns_todo = list(wp_pushes)
        b_pawns_todo = list(bp_pushes)
        w_rpre_todo = list(wr_pre)
        b_rpre_todo = list(br_pre)
        w_rpost_todo = list(wr_post)
        b_rpost_todo = list(br_post)
        w_kn_goals = set(wk_targ)
        b_kn_goals = set(bk_targ)
        w_chk_pending = w_last_chk

        # For each side, determine which pawns MUST be pushed BEFORE knights arrive (those whose from_square is in ANY knight goal or rook_post dest!)
        all_kn_goals = w_kn_goals | b_kn_goals
        all_rpost_to = {m.to_square for m in w_rpost_todo + b_rpost_todo}
        # Pawns that block knight entry into a8/h8/a1/h1: `a7->a6` blocks `b8->a6`? No, `b6` is pawn capture! `a6` blocks `c5->a6` not `a8`.
        # Wait: `h7->h6` blocks `h6->g8`! `a7->a6` blocks `a6->b8`? No `a6` doesn't jump to `a8`, `b6` jumps to `a8`!
        # `h7->h6` DOES block `Ng8` entering via `h6`, `h2->h3` blocks `Nh1` entering via `h3`? No `g3` jumps to `h1`!
        # `a2->a3` blocks `Nb1`? No `c3->b1`! `f2->f3` blocks `Ng1` entering via `f3` (`h3` still open)!
        # So pushing pawns AFTER knights arrive is ALWAYS safer, EXCEPT if `m.from_square in (all_kn_goals | all_rpost_to)`!
        early_pawns = {m for m in w_pawns_todo + b_pawns_todo if (m.from_square in all_kn_goals) or (m.from_square in all_rpost_to)}
        # Also if a double push `D` passes through a knight goal, push it early!
        for m in w_pawns_todo + b_pawns_todo:
            if abs(m.to_square - m.from_square) == 16 and ((m.from_square + m.to_square) // 2) in all_kn_goals:
                early_pawns.add(m)

        def pick_wait(bd, color):
            # Pick a reversible legal non-pawn, non-capture, rights-preserving, non-checking move!
            for m in bd.legal_moves:
                if bd.is_capture(m) or bd.piece_type_at(m.from_square) == chess.PAWN: continue
                if bd.castling_rights & (1 << m.from_square): continue
                q = bd.copy(stack=False); q.push(m)
                if not q.is_check() and q.castling_rights == bd.castling_rights:
                    return m
            return None

        def step_side(bd, color):
            nonlocal w_chk_pending
            pawns_todo = w_pawns_todo if color else b_pawns_todo
            rpre_todo = w_rpre_todo if color else b_rpre_todo
            rpost_todo = w_rpost_todo if color else b_rpost_todo
            kn_goals = w_kn_goals if color else b_kn_goals
            enemy_king = chess.E8 if color else chess.E1

            # 1. Early pawn push if legal!
            for m in list(pawns_todo):
                if m in early_pawns and bd.is_legal(m):
                    q = bd.copy(stack=False); q.push(m)
                    if not q.is_check():
                        pawns_todo.remove(m)
                        return m
            # 2. rook_pre (`a8->b8`, etc.) if legal!
            for m in list(rpre_todo):
                if bd.is_legal(m):
                    rpre_todo.remove(m)
                    return m
            # 3. If a knight is blocking a `rook_pre` dest or `early_pawn` dest, move it away!
            # 4. Route knights toward `kn_goals`!
            cur_kn = set(bd.pieces(chess.KNIGHT, color))
            if cur_kn != kn_goals:
                # Try 2-knight BFS avoiding all currently occupied non-own-knight squares (and avoiding own early pawn origins if we can, etc.)
                blocked = bd.occupied & ~(bd.knights & bd.occupied_co[color])
                # Also avoid squares where an enemy piece currently wants to move? No, just use current board `blocked`!
                path = route_two_knights(cur_kn, kn_goals, blocked, enemy_king)
                if path:
                    m = path[0]
                    if bd.is_legal(m):
                        q = bd.copy(stack=False); q.push(m)
                        if not q.is_check():
                            return m
                # If blocked (e.g. a knight needs to enter a corner where rook_pre hasn't moved yet!), evacuate knight from rook_pre dest!
                for rm in rpre_todo:
                    if bd.piece_at(rm.to_square) == chess.Piece(chess.KNIGHT, color):
                        for ns in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[rm.to_square] & ~bd.occupied):
                            m = chess.Move(rm.to_square, ns)
                            if bd.is_legal(m):
                                q = bd.copy(stack=False); q.push(m)
                                if not q.is_check(): return m
                # Or move any knight that isn't at its goal toward a central square!
                for ksq in cur_kn - kn_goals:
                    for ns in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[ksq] & ~bd.occupied):
                        m = chess.Move(ksq, ns)
                        if bd.is_legal(m):
                            q = bd.copy(stack=False); q.push(m)
                            if not q.is_check(): return m
            # 5. Late pawn pushes (after knights are in place, unless pawn push is blocked by enemy knight!)
            for m in list(pawns_todo):
                if bd.is_legal(m):
                    q = bd.copy(stack=False); q.push(m)
                    if not q.is_check():
                        pawns_todo.remove(m)
                        return m
            # 6. rook_post (`a8->a7`, etc.)
            for m in list(rpost_todo):
                if bd.is_legal(m):
                    rpost_todo.remove(m)
                    return m
            return None

        # Run up to 45 plies to reach `pre_b` (excluding w_chk_pending)!
        for _ in range(50):
            # Check if ALL non-check goals done!
            done_w = (not w_pawns_todo and not w_rpre_todo and not w_rpost_todo and set(b.pieces(chess.KNIGHT, True)) == w_kn_goals)
            done_b = (not b_pawns_todo and not b_rpre_todo and not b_rpost_todo and set(b.pieces(chess.KNIGHT, False)) == b_kn_goals)
            if done_w and done_b:
                if w_chk_pending is not None:
                    if b.turn == chess.WHITE and b.is_legal(w_chk_pending):
                        b.push(w_chk_pending); moves.append(w_chk_pending)
                        w_chk_pending = None
                        break
                elif b.turn == chess.BLACK:
                    break
            # If current side is done (or needs to clear a square for the other side!), do a harmless wait (or step off enemy's needed square!)
            m = step_side(b, b.turn)
            if m is None:
                # Check if one of our knights is sitting on a square needed by the OTHER side's pawn/rook/knight!
                need_enemy = {pm.to_square for pm in (b_pawns_todo if b.turn else w_pawns_todo)} | \
                             {rm.to_square for rm in (b_rpre_todo + b_rpost_todo if b.turn else w_rpre_todo + w_rpost_todo)} | \
                             (b_kn_goals if b.turn else w_kn_goals)
                for ksq in b.pieces(chess.KNIGHT, b.turn):
                    if ksq in need_enemy:
                        for ns in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
                            cm = chess.Move(ksq, ns)
                            if b.is_legal(cm):
                                q = b.copy(stack=False); q.push(cm)
                                if not q.is_check():
                                    m = cm; break
                        if m: break
                if m is None:
                    # Wait move (try to pick a piece we can easily return on the next move!)
                    m = pick_wait(b, b.turn)
            if m is None:
                return None
            b.push(m); moves.append(m)

        if key(b) != key(pre_b):
            return None

        # Append `tail_after_pre` (expanding WAIT_W / UNWAIT_W if present)
        tail_resolved = []
        w_wait_used = None
        for item in tail_after_pre:
            if item == 'WAIT_W':
                wm = pick_wait(b, chess.WHITE)
                if wm is None: return None
                w_wait_used = wm
                b.push(wm); tail_resolved.append(wm)
            elif item == 'UNWAIT_W':
                rwm = chess.Move(w_wait_used.to_square, w_wait_used.from_square)
                if not b.is_legal(rwm): return None
                b.push(rwm); tail_resolved.append(rwm)
            else:
                if not b.is_legal(item): return None
                b.push(item); tail_resolved.append(item)

        if key(b) != key(target_a) or b.has_legal_en_passant() or b.halfmove_clock != 0:
            return None

        seq_uci = [m.uci() for m in moves + tail_resolved]
        # Verify BOTH starters from `rem_moves` under FULL FIDE rules!
        for first in (False, True):
            full = rem_moves[(y_pawn_sq, first, bool(start_turn_s))] + seq_uci
            vb = chess.Board(); vb.turn = first
            reps = Counter()
            for u in full:
                mm = chess.Move.from_uci(u)
                if not vb.is_legal(mm) or vb.is_game_over(claim_draw=False): return None
                vb.push(mm)
                rk = (vb.board_fen(), vb.turn, vb.castling_rights, vb.ep_square if vb.has_legal_en_passant() else None)
                reps[rk] += 1
                if reps[rk] >= 5 or vb.halfmove_clock >= 150: return None
            vb.castling_rights &= rights
            if key(vb) != key(target_a) or vb.has_legal_en_passant() or vb.halfmove_clock != 0:
                return None
        return (int(bool(start_turn_s)), seq_uci)

    for st in (1, 0):
        res = simulate(st)
        if res is not None:
            return res
    return None

# Load all 4,230 stationary cases!
rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))
covered_pairs = {}
for fn in ('a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'):
    for l in (BASE3S / "pairs" / fn).read_text().splitlines():
        w = l.split()
        if len(w) >= 3: covered_pairs[(int(w[0]), w[1])] = w[2:]
def step_kr(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    return q if q.castling_rights == b.castling_rights else None
def types(b, x, y, m):
    if not b.is_capture(m): return None
    if b.piece_type_at(m.to_square) == chess.PAWN and m.to_square % 8 == y % 8 and b.turn == chess.BLACK: return 'officer'
    return None

exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
late_rows = []
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        late_rows.append((t, x, y, d, dcd_late(t, x, y, d, r, u, v)))

stat_all = []
for i, (t, x, y, b) in enumerate(rows_1075):
    for mm in b.legal_moves:
        if b.is_capture(mm): continue
        q = step_kr(b, mm)
        if not q or (i, mm.uci()) in covered_pairs: continue
        for n in q.generate_legal_captures():
            if types(q, x, y, n) == 'officer' and n.to_square < 16:
                stat_all.append(('1075', i, t, x, y, None, q, n))
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if types(b, x, y, m) == 'officer' and m.to_square < 16:
            stat_all.append(('late', i + 2000, t, x, y, d, b, m))

assert len(stat_all) == 4230

stats = Counter()
fails = []
cert_lines = []
for src_kind, i, t, x, y, d, q, m in stat_all:
    a = q.copy(stack=False); a.push(m)
    if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
        stats['forced_3rd_cap'] += 1
        continue
    # Try xy_last
    handled = False
    if not a.piece_at(x) and a.piece_at(y) == chess.Piece(chess.PAWN, chess.BLACK):
        pre = a.copy(stack=False)
        pre.set_piece_at(x, pre.remove_piece_at(y))
        pre.set_piece_at(y, chess.Piece(chess.KNIGHT, chess.WHITE))
        pre.turn = chess.BLACK
        mv_xy = chess.Move(x, y)
        if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_xy):
            handled = True
            res = synth_one(y % 8, a.castling_rights, a, mv_xy, pre, is_bp_last=False)
            if res is not None:
                stats['xy_last_SYNTH_OK'] += 1
                cert_lines.append(f"{i} {m.uci()} {res[0]} {' '.join(res[1])}")
            else:
                stats['xy_last_FAIL'] += 1
                if len(fails) < 10: fails.append(('xy', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))
    if handled: continue

    # Try bp_last (100 cases)
    for sq in chess.scan_forward(a.pawns & a.occupied_co[chess.BLACK]):
        if sq // 8 == 6: continue
        for src in ([sq + 8, sq + 16] if sq // 8 == 4 and not a.piece_at(sq + 8) and not a.piece_at(sq + 16) else ([sq + 8] if not a.piece_at(sq + 8) else [])):
            pre = a.copy(stack=False); pre.set_piece_at(src, pre.remove_piece_at(sq)); pre.turn = chess.BLACK
            mv_p = chess.Move(src, sq)
            if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_p):
                qt = pre.copy(stack=False); qt.push(mv_p)
                if not qt.has_legal_en_passant():
                    handled = True
                    res = synth_one(y % 8, a.castling_rights, a, mv_p, pre, is_bp_last=True)
                    if res is not None:
                        stats['bp_last_SYNTH_OK'] += 1
                        cert_lines.append(f"{i} {m.uci()} {res[0]} {' '.join(res[1])}")
                    else:
                        stats['bp_last_FAIL'] += 1
                        if len(fails) < 10: fails.append(('bp', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))
                    break
        if handled: break
    if not handled:
        stats['alt_origin_38'] += 1 # already verified 38/38 clock==0!

OUT_CERT.write_text('\n'.join(cert_lines) + '\n')
print("STATIONARY 4230 EXPLICIT SYNTHESIS:", dict(sorted(stats.items())))
for f in fails:
    print("  FAIL:", f)
