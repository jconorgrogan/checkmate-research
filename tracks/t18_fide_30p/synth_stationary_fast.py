#!/usr/bin/env python3
"""Fast synthesis & 100% FIDE-verification of explicit 2-starter clock==0 move certificates
from `removed[8+y%8]` for ALL 3,521 non-forced, non-alt-origin `stationary` cases of Checkmate-47!
Uses fast 1-knight 64-square BFS (cached!) + direct phased construction -> finishes in seconds!
"""
import time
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

rem_moves = {}
for l in (BASE31P / "remove").read_text().splitlines():
    h, s, t, *moves = l.split()
    sq = chess.parse_square(h)
    if sq // 8 != 1: continue
    rem_moves[(sq, not bool(int(s)), not bool(int(t)))] = moves
assert len(rem_moves) == 32

KN_ATK = chess.BB_KNIGHT_ATTACKS

def single_kn_step_dist(start, goal, forb_mask):
    """Return (dist, first_move) on shortest knight path from start to goal avoiding forb_mask."""
    if start == goal: return (0, None)
    if forb_mask & (1 << goal): return (999, None)
    seen = 1 << start
    q = deque()
    nxt = KN_ATK[start] & ~forb_mask
    while nxt:
        lsb = nxt & -nxt
        ns = lsb.bit_length() - 1
        nxt ^= lsb
        if ns == goal:
            return (1, chess.Move(start, ns))
        seen |= lsb
        q.append((ns, ns, 1))
    while q:
        sq, first, d = q.popleft()
        nxt = KN_ATK[sq] & ~forb_mask & ~seen
        while nxt:
            lsb = nxt & -nxt
            ns = lsb.bit_length() - 1
            nxt ^= lsb
            if ns == goal:
                return (d + 1, chess.Move(start, first))
            seen |= lsb
            q.append((ns, first, d + 1))
    return (999, None)

def single_kn_step(start, goal, forb_mask):
    return single_kn_step_dist(start, goal, forb_mask)[1]

def two_kn_step_fast(cur_pair, goal_pair, forb_mask):
    """Pick the min-total-distance matching between the 2 knights and 2 goals (strictly monotone, zero ping-pong!)."""
    c0, c1 = sorted(cur_pair)
    g0, g1 = sorted(goal_pair)
    if (c0, c1) == (g0, g1): return None
    best = None # (total_dist, min_pos_dist, move)
    for (a, b, ga, gb) in ((c0, c1, g0, g1), (c0, c1, g1, g0)):
        da, ma = single_kn_step_dist(a, ga, forb_mask | (1 << b))
        db, mb = single_kn_step_dist(b, gb, forb_mask | (1 << a))
        # Also allow moving one knight even if the other's goal is temporarily blocked
        if ma is not None or mb is not None:
            tot = da + db
            # Pick the available move (prefer the closer unfinished knight so it locks in immediately!)
            cands = []
            if ma is not None: cands.append((da, ma))
            if mb is not None: cands.append((db, mb))
            cands.sort(key=lambda x: x[0])
            cand = (tot, cands[0][0], cands[0][1])
            if best is None or cand[:2] < best[:2]:
                best = cand
    if best is not None and best[0] < 999:
        return best[2]
    if best is not None and (forb_mask & ((1 << g0) | (1 << g1))):
        return best[2]
    if forb_mask & ((1 << g0) | (1 << g1)):
        return None
    # Fallback: capped 2-knight BFS (max 250 pairs)
    q = deque([((c0, c1), None)])
    seen = {(c0, c1)}
    while q and len(seen) < 250:
        (a, b), first = q.popleft()
        for cur, other in ((a, b), (b, a)):
            nxt = KN_ATK[cur] & ~forb_mask & ~(1 << other)
            while nxt:
                lsb = nxt & -nxt
                ns = lsb.bit_length() - 1
                nxt ^= lsb
                pair = (ns, other) if ns < other else (other, ns)
                fm = first if first is not None else chess.Move(cur, ns)
                if pair == (g0, g1):
                    return fm
                if pair not in seen:
                    seen.add(pair)
                    q.append((pair, fm))
    return None

def plan_side_moves(init_b, target_b, color, final_check_sq=None):
    enemy_king = chess.E8 if color == chess.WHITE else chess.E1
    home_rank = 1 if color == chess.WHITE else 6
    corners = (chess.A1, chess.H1) if color == chess.WHITE else (chess.A8, chess.H8)
    targ_knights = sorted(target_b.pieces(chess.KNIGHT, color))

    last_check_mv = None
    if final_check_sq is not None and final_check_sq in targ_knights:
        origs = [z for z in chess.scan_forward(KN_ATK[final_check_sq] & ~target_b.occupied)
                 if not (KN_ATK[z] & (1 << enemy_king))]
        assert origs
        orig = origs[0]
        targ_knights = sorted([orig if sq == final_check_sq else sq for sq in targ_knights])
        last_check_mv = chess.Move(orig, final_check_sq)

    pawn_pushes = []
    for f in range(8):
        hsq = home_rank * 8 + f
        if not init_b.piece_at(hsq): continue
        if target_b.piece_at(hsq) == chess.Piece(chess.PAWN, color): continue
        for r in range(8):
            sq = r * 8 + f
            if target_b.piece_at(sq) == chess.Piece(chess.PAWN, color):
                pawn_pushes.append(chess.Move(hsq, sq))
                break

    rook_pre = []
    rook_post = []
    for csq in corners:
        if target_b.piece_at(csq) == chess.Piece(chess.ROOK, color):
            continue
        if target_b.piece_at(csq ^ 1) == chess.Piece(chess.ROOK, color):
            rook_pre.append(chess.Move(csq, csq ^ 1))
        elif target_b.piece_at(csq ^ 8) == chess.Piece(chess.ROOK, color):
            rook_post.append(chess.Move(csq, csq ^ 8))

    return pawn_pushes, rook_pre, rook_post, targ_knights, last_check_mv

def synth_to_pre(init_b, y_pawn_sq, rights, pre_b, tail_after_pre, target_a, final_check_sq):
    wp_pushes, wr_pre, wr_post, wk_targ, w_last_chk = plan_side_moves(init_b, pre_b, chess.WHITE, final_check_sq)
    bp_pushes, br_pre, br_post, bk_targ, _ = plan_side_moves(init_b, pre_b, chess.BLACK, None)

    w_kn_goals = set(wk_targ)
    b_kn_goals = set(bk_targ)
    all_kn_goals = w_kn_goals | b_kn_goals
    all_rpost_to = {m.to_square for m in wr_post + br_post}
    early_pawns = {m for m in wp_pushes + bp_pushes if (m.from_square in all_kn_goals) or (m.from_square in all_rpost_to)}
    for m in wp_pushes + bp_pushes:
        if abs(m.to_square - m.from_square) == 16 and ((m.from_square + m.to_square) // 2) in all_kn_goals:
            early_pawns.add(m)

    # Gate ALL pawn pushes that land on the ONLY entry square of a corner/knight-home goal!
    #   b8 <- a6, c6 (d7 always pawn)
    #   g8 <- h6, f6 (e7 always pawn)
    #   a8 <- b6 (c7 always pawn)
    #   h8 <- g6 (f7/e7)
    #   b1 <- a3, c3 (d2 always pawn)
    #   g1 <- h3, f3 (e2 always pawn)
    #   a1 <- b3 (c2 always pawn)
    #   h1 <- g3 (f2 always pawn)
    pawn_gate = {}
    for dest_sq, target_kn_sq in (
        (chess.H6, chess.G8), (chess.F6, chess.G8),
        (chess.A6, chess.B8), (chess.C6, chess.B8),
        (chess.B6, chess.A8), (chess.G6, chess.H8),
        (chess.H3, chess.G1), (chess.F3, chess.G1),
        (chess.A3, chess.B1), (chess.C3, chess.B1),
        (chess.B3, chess.A1), (chess.G3, chess.H1),
    ):
        if target_kn_sq in all_kn_goals:
            for pm in wp_pushes + bp_pushes:
                if pm.to_square == dest_sq:
                    pawn_gate.setdefault(pm, []).append(target_kn_sq)
    # Corner-exit knight gates: never occupy b6 before a8 is filled, g6 before h8, b3 before a1, g3 before h1!
    kn_gate = {}
    for corner_sq, exit_sq in ((chess.A8, chess.B6), (chess.H8, chess.G6), (chess.A1, chess.B3), (chess.H1, chess.G3)):
        if corner_sq in all_kn_goals and exit_sq in all_kn_goals:
            kn_gate[exit_sq] = corner_sq
    def pawn_ok(bd, pm):
        for gsq in pawn_gate.get(pm, ()):
            if bd.piece_at(gsq) != pre_b.piece_at(gsq):
                return False
        return True

    def pick_wait(bd, avoid_sq=0):
        for m in bd.legal_moves:
            if bd.is_capture(m) or bd.piece_type_at(m.from_square) == chess.PAWN: continue
            if bd.castling_rights & (1 << m.from_square): continue
            if avoid_sq & (1 << m.to_square): continue
            q = bd.copy(stack=False); q.push(m)
            if not q.is_check() and q.castling_rights == bd.castling_rights:
                return m
        for m in bd.legal_moves:
            if bd.is_capture(m) or bd.piece_type_at(m.from_square) == chess.PAWN: continue
            if bd.castling_rights & (1 << m.from_square): continue
            q = bd.copy(stack=False); q.push(m)
            if not q.is_check() and q.castling_rights == bd.castling_rights:
                return m
        return None

    def simulate(start_turn_s, retry_idx=0):
        b = init_b.copy(stack=False)
        b.turn = bool(start_turn_s)
        moves = []
        w_p = list(wp_pushes); b_p = list(bp_pushes)
        w_rp = list(wr_pre); b_rp = list(br_pre)
        w_rpo = list(wr_post); b_rpo = list(br_post)
        w_chk = w_last_chk

        # Optional timing perturbation on retries to break rare cross-color collisions!
        if retry_idx > 0:
            import random
            rng = random.Random(1000 + retry_idx)
            k_inits = [m for m in b.legal_moves if b.piece_type_at(m.from_square) == chess.KNIGHT and not b.is_capture(m)]
            if retry_idx - 1 < len(k_inits):
                m0 = k_inits[retry_idx - 1]
                q0 = b.copy(stack=False); q0.push(m0)
                if not q0.is_check():
                    b.push(m0); moves.append(m0)
            else:
                # Play 2-4 random safe knight/rook moves at start to randomize timing!
                for _ in range(2 + (retry_idx % 3)):
                    cands = [m for m in b.legal_moves if b.piece_type_at(m.from_square) in (chess.KNIGHT, chess.ROOK)
                             and not b.is_capture(m) and not (b.castling_rights & (1 << m.from_square))]
                    safe_c = []
                    for cm in cands:
                        qc = b.copy(stack=False); qc.push(cm)
                        if not qc.is_check() and qc.castling_rights == b.castling_rights: safe_c.append(cm)
                    if not safe_c: break
                    mp = rng.choice(safe_c)
                    b.push(mp); moves.append(mp)

        for _ in range(76):
            done_w = (not w_p and not w_rp and not w_rpo and
                      (b.rooks & b.occupied_co[True]) == (pre_b.rooks & pre_b.occupied_co[True]) and
                      set(b.pieces(chess.KNIGHT, True)) == w_kn_goals)
            done_b = (not b_p and not b_rp and not b_rpo and
                      (b.rooks & b.occupied_co[False]) == (pre_b.rooks & pre_b.occupied_co[False]) and
                      set(b.pieces(chess.KNIGHT, False)) == b_kn_goals)
            if done_w and done_b:
                if w_chk is not None:
                    if b.turn and b.is_legal(w_chk):
                        b.push(w_chk); moves.append(w_chk); w_chk = None
                        break
                elif not b.turn:
                    break

            color = b.turn
            pawns_todo = w_p if color else b_p
            rpre_todo = w_rp if color else b_rp
            rpost_todo = w_rpo if color else b_rpo
            kn_goals = w_kn_goals if color else b_kn_goals
            enemy_king = chess.E8 if color else chess.E1
            chk_mask = KN_ATK[enemy_king]

            chosen = None
            # 1. Early pawns (respecting pawn_gate!)
            for m in list(pawns_todo):
                if m in early_pawns and pawn_ok(b, m) and b.is_legal(m):
                    q = b.copy(stack=False); q.push(m)
                    if not q.is_check():
                        pawns_todo.remove(m); chosen = m; break
            # 2. rook_pre
            if chosen is None:
                for m in list(rpre_todo):
                    if b.is_legal(m) and not b.is_capture(m):
                        rpre_todo.remove(m); chosen = m; break
            # 3. rook_post (if edge pawn already pushed!)
            if chosen is None:
                for m in list(rpost_todo):
                    if b.is_legal(m) and not b.is_capture(m):
                        rpost_todo.remove(m); chosen = m; break
            # 4. Knights toward goals (respecting kn_gate so we never lock a corner knight out!)
            if chosen is None:
                # Active forbidden exit squares whose paired corner isn't filled yet!
                gated_exits = {esq: csq for esq, csq in kn_gate.items() if b.piece_at(csq) != pre_b.piece_at(csq)}
                # First: if ANY of our own knights is sitting on a gated_exit, ONLY evacuate it if it's NOT the color that needs to jump into `csq` (or if `csq` is blocked)!
                for ksq in b.pieces(chess.KNIGHT, color):
                    if ksq in gated_exits:
                        csq = gated_exits[ksq]
                        if pre_b.piece_at(csq) == chess.Piece(chess.KNIGHT, color):
                            jm = chess.Move(ksq, csq)
                            if b.is_legal(jm) and not b.is_capture(jm):
                                chosen = jm; break
                            continue # wait for corner rook to vacate, or let two_kn_step route!
                        nxt = KN_ATK[ksq] & ~b.occupied & ~chk_mask
                        while nxt:
                            lsb = nxt & -nxt; ns = lsb.bit_length() - 1; nxt ^= lsb
                            if ns in gated_exits: continue
                            cm = chess.Move(ksq, ns)
                            if b.is_legal(cm): chosen = cm; break
                        if chosen: break
            if chosen is None:
                cur_kn = set(b.pieces(chess.KNIGHT, color))
                # Don't aim for a gated exit yet!
                active_goals = {g for g in kn_goals if g not in gated_exits}
                if cur_kn != kn_goals and active_goals:
                    blocked = (b.occupied & ~(b.knights & b.occupied_co[color])) | chk_mask
                    if len(active_goals) == 2:
                        m = two_kn_step_fast(cur_kn, active_goals, blocked)
                    else:
                        g_only = next(iter(active_goals))
                        if g_only in cur_kn:
                            m = None
                        else:
                            m = None
                            for ksq in sorted(cur_kn):
                                m = single_kn_step(ksq, g_only, blocked | (b.knights & b.occupied_co[color] & ~(1 << ksq)))
                                if m: break
                    if m and b.is_legal(m):
                        chosen = m
                    else:
                        # Evacuate knight blocking rook_pre
                        for rm in rpre_todo:
                            if b.piece_at(rm.to_square) == chess.Piece(chess.KNIGHT, color):
                                nxt = KN_ATK[rm.to_square] & ~b.occupied & ~chk_mask
                                if nxt:
                                    ns = (nxt & -nxt).bit_length() - 1
                                    cm = chess.Move(rm.to_square, ns)
                                    if b.is_legal(cm): chosen = cm; break
                        if chosen is None:
                            for ksq in cur_kn - active_goals:
                                nxt = KN_ATK[ksq] & ~b.occupied & ~chk_mask
                                while nxt:
                                    lsb = nxt & -nxt; ns = lsb.bit_length() - 1; nxt ^= lsb
                                    if ns in gated_exits: continue
                                    cm = chess.Move(ksq, ns)
                                    if b.is_legal(cm): chosen = cm; break
                                if chosen: break
            # 5. Late pawns (respecting pawn_gate!)
            if chosen is None:
                for m in list(pawns_todo):
                    if pawn_ok(b, m) and b.is_legal(m):
                        q = b.copy(stack=False); q.push(m)
                        if not q.is_check():
                            pawns_todo.remove(m); chosen = m; break
            # 6. Clear enemy-needed square (knight OR rook!) or wait safely!
            if chosen is None:
                need_enemy = ({pm.to_square for pm in (b_p if color else w_p)} |
                              {rm.to_square for rm in (b_rp + b_rpo if color else w_rp + w_rpo)} |
                              (b_kn_goals if color else w_kn_goals))
                # Clear ANY own knight OR unreserved rook sitting on a square needed by enemy (or a rook out of place!)
                for sq in list(b.pieces(chess.KNIGHT, color)) + list(b.pieces(chess.ROOK, color)):
                    if sq in need_enemy or (b.piece_type_at(sq) == chess.ROOK and pre_b.piece_at(sq) != chess.Piece(chess.ROOK, color)):
                        for cm in b.legal_moves:
                            if cm.from_square != sq or b.is_capture(cm): continue
                            if b.castling_rights & (1 << cm.from_square): continue
                            if cm.to_square in need_enemy: continue
                            q = b.copy(stack=False); q.push(cm)
                            if not q.is_check() and q.castling_rights == b.castling_rights:
                                chosen = cm; break
                        if chosen: break
                if chosen is None:
                    # Wait WITHOUT undoing a gated knight goal OR stepping onto `need_enemy`!
                    avoid_from = {sq for sq in (chess.B8, chess.G8, chess.B1, chess.G1, chess.A8, chess.H8, chess.A1, chess.H1) if sq in kn_goals}
                    # Prefer waiting with a piece NOT landing on need_enemy, and NOT moving a rook out of its target corner if possible!
                    cands_w = []
                    for wm in b.legal_moves:
                        if b.is_capture(wm) or b.piece_type_at(wm.from_square) == chess.PAWN: continue
                        if b.castling_rights & (1 << wm.from_square): continue
                        if wm.from_square in avoid_from or wm.to_square in need_enemy: continue
                        q = b.copy(stack=False); q.push(wm)
                        if not q.is_check() and q.castling_rights == b.castling_rights:
                            # Score: prefer moving a piece that is NOT already at its final goal, and prefer knights over rooks
                            at_goal = (pre_b.piece_at(wm.from_square) == b.piece_at(wm.from_square))
                            is_rk = (b.piece_type_at(wm.from_square) == chess.ROOK)
                            cands_w.append((at_goal, is_rk, wm))
                    if cands_w:
                        cands_w.sort(key=lambda x: (x[0], x[1]))
                        chosen = cands_w[0][2]
                    else:
                        chosen = pick_wait(b)
            if chosen is None:
                return None
            b.push(chosen); moves.append(chosen)

        if key(b) != key(pre_b):
            return None

        tail_resolved = []
        w_wait_used = None
        for item in tail_after_pre:
            if item == 'WAIT_W':
                wm = pick_wait(b)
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

    for retry_idx in range(30):
        for st in (1, 0):
            res = simulate(st, retry_idx)
            if res is not None:
                return res
    return None

def synth_one(y_file, rights, target_a, last_mv, pre_b, is_bp_last=False):
    y_pawn_sq = 8 + y_file
    init_b = chess.Board()
    init_b.remove_piece_at(y_pawn_sq)
    init_b.castling_rights = rights
    if is_bp_last:
        for z in chess.scan_forward(KN_ATK[53] & ~pre_b.occupied):
            if KN_ATK[z] & (1 << chess.E1): continue
            pre_cap = pre_b.copy(stack=False)
            pre_cap.set_piece_at(z, pre_cap.remove_piece_at(53))
            pre_cap.set_piece_at(53, pre_cap.remove_piece_at(44))
            pre_cap.set_piece_at(44, chess.Piece(chess.KNIGHT, chess.WHITE))
            pre_cap.turn = chess.BLACK
            if not pre_cap.is_valid() or pre_cap.is_check() or pre_cap.was_into_check(): continue
            res = synth_to_pre(init_b, y_pawn_sq, rights, pre_cap,
                               [chess.Move(53, 44), 'WAIT_W', chess.Move(z, 53), 'UNWAIT_W', last_mv],
                               target_a, None)
            if res is not None:
                return res
        return None
    else:
        fchk = last_mv.to_square if pre_b.is_check() else None
        return synth_to_pre(init_b, y_pawn_sq, rights, pre_b, [last_mv], target_a, fchk)

t0 = time.time()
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
print(f"Loaded {len(stat_all)} stationary cases in {time.time()-t0:.2f}s", flush=True)

stats = Counter()
fails = []
cert_lines = []
for idx, (src_kind, i, t, x, y, d, q, m) in enumerate(stat_all):
    a = q.copy(stack=False); a.push(m)
    if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
        stats['forced_3rd_cap'] += 1
        continue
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
                if len(fails) < 20: fails.append(('xy', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))
    if handled:
        if (idx + 1) % 1000 == 0: print(f"  progress {idx+1}/4230 ({time.time()-t0:.1f}s): {dict(stats)}", flush=True)
        continue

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
                        if len(fails) < 20: fails.append(('bp', i, t, chess.square_name(x), chess.square_name(y), m.uci(), a.fen()))
                    break
        if handled: break
    if not handled:
        stats['alt_origin_38'] += 1
    if (idx + 1) % 1000 == 0: print(f"  progress {idx+1}/4230 ({time.time()-t0:.1f}s): {dict(stats)}", flush=True)

OUT_CERT.write_text('\n'.join(cert_lines) + '\n')
print(f"DONE in {time.time()-t0:.1f}s! STATIONARY 4230:", dict(sorted(stats.items())))
for f in fails:
    print("  FAIL:", f)
