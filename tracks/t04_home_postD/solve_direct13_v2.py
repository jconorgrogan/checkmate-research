"""
Phase-ordered constructive explicit-game solver from chess.Board() (via `remove`)
for ALL direct Knight-takes-Pawn 13p targets in wave4/late.
"""
import time
from pathlib import Path
from collections import Counter, deque
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
REMOVE_PATH = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/remove')
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]
KNIGHT_NEIGH = [list(c.scan_forward(c.BB_KNIGHT_ATTACKS[sq])) for sq in range(64)]

def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def load_removed():
    rem = {}
    for line in REMOVE_PATH.read_text().splitlines():
        h_s, s, t, *moves = line.split()
        h = c.parse_square(h_s)
        if h // 8 != 1:
            continue
        b = c.Board(); b.turn = not int(s)
        for u in moves: b.push_uci(u)
        a = c.Board(); a.remove_piece_at(h); a.turn = not int(t)
        assert key(a) == key(b) and not b.has_legal_en_passant()
        rem[(h, not int(s), not int(t))] = moves
        mh = h ^ 56
        mmoves = [c.Move(c.Move.from_uci(u).from_square ^ 56, c.Move.from_uci(u).to_square ^ 56).uci() for u in moves]
        mb = c.Board(); mb.turn = bool(int(s))
        for u in mmoves: mb.push_uci(u)
        ma = c.Board(); ma.remove_piece_at(mh); ma.turn = bool(int(t))
        assert key(ma) == key(mb) and not mb.has_legal_en_passant()
        rem[(mh, bool(int(s)), bool(int(t)))] = mmoves
    assert len(rem) == 64
    return rem

def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H):
        b.remove_piece_at(h ^ 1)
        a = r // 5**j % 5
        if a >= 2 and (h ^ 8) != s:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if a in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for i, h in enumerate((53, 13)):
        if r // 625 >> i & 1:
            b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(y, b.remove_piece_at(x))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        if r // 5**j % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u):
        b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = reservation(t)
    assert b.occupied.bit_count() == 31 and b.is_valid() and not b.is_check()
    return b

def min_blocked_pawns(b):
    blocked = 0
    for f in range(8):
        ws = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f])]
        bs = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f])]
        if ws and bs:
            min_w, max_b = min(ws), max(bs)
            blocked += sum(1 for r in ws if r < max_b) + sum(1 for r in bs if r > min_w)
    return blocked

def is_forced3(q):
    if not q.is_check() or q.is_checkmate():
        return False
    for n in q.legal_moves:
        qq = q.copy(stack=False); qq.push(n)
        if qq.castling_rights == q.castling_rights and not q.is_capture(n):
            return False
    return True

def get_pawn_steps(target, color, z_home, skip_x=None):
    home_rank = 1 if color == c.WHITE else 6
    pawns = target.pawns & target.occupied_co[color]
    steps = []
    for f in range(8):
        hsq = home_rank * 8 + f
        if hsq == z_home or hsq == skip_x:
            continue
        if (pawns >> hsq) & 1:
            continue
        file_pawns = list(c.scan_forward(pawns & c.BB_FILES[f]))
        assert len(file_pawns) == 1
        steps.append((hsq, file_pawns[0]))
    return steps

def get_rook_moves(target, color):
    rook_home = (0, 7) if color == c.WHITE else (56, 63)
    rooks = target.rooks & target.occupied_co[color]
    moves = []
    for rh in rook_home:
        if (rooks >> rh) & 1:
            continue
        elif (rooks >> (rh ^ 1)) & 1:
            moves.append((rh, rh ^ 1))
        elif (rooks >> (rh ^ 8)) & 1:
            moves.append((rh, rh ^ 8))
        else:
            raise AssertionError("Unexpected rook position")
    return moves

def route_two_knights(s1, s2, g1, g2, static_occ, enemy_king_sq):
    if {s1, s2} == {g1, g2}:
        return []
    check_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    goal = (min(g1, g2), max(g1, g2))
    init = (min(s1, s2), max(s1, s2))
    q = deque([init])
    parent = {init: None}
    while q:
        a, b = q.popleft()
        for src, other in ((a, b), (b, a)):
            for nxt in KNIGHT_NEIGH[src]:
                if nxt == other or ((static_occ >> nxt) & 1) or ((check_mask >> nxt) & 1):
                    continue
                st = (nxt, other) if nxt < other else (other, nxt)
                if st in parent:
                    continue
                parent[st] = ((a, b), (src, nxt))
                if st == goal:
                    path = []
                    cur = st
                    while parent[cur] is not None:
                        prev, mv = parent[cur]
                        path.append(mv)
                        cur = prev
                    path.reverse()
                    return path
                q.append(st)
    return None

def find_reversible_wait(board_occ, knights, rooks_info, enemy_king_sq):
    """Find a 2-ply reversible move (a->b, b->a) for one of `knights` or unreserved `rooks_info`."""
    check_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    for k in knights:
        for nxt in KNIGHT_NEIGH[k]:
            if not ((board_occ >> nxt) & 1) and not ((check_mask >> nxt) & 1):
                return [(k, nxt), (nxt, k)]
    # Try unreserved rook slide of 1 square on corner/neighbor/edge-pawn
    for r_sq, alt_sqs in rooks_info:
        for alt in alt_sqs:
            if not ((board_occ >> alt) & 1):
                return [(r_sq, alt), (alt, r_sq)]
    return None

def build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                        w_k_goals, b_k_goals, tail_moves, end_turn):
    """
    Phase-ordered construction from removed[z_home] to pre-tail state
    (with w_pawns, b_pawns, w_rooks, b_rooks done, White knights at w_k_goals, Black knights at b_k_goals),
    then execute tail_moves!
    """
    # Step 1: Phase 1 (Setup pawns & rooks for BOTH sides!)
    # Move knights out of home/pawn-dest/rook-dest squares onto safe parking squares on ranks 3/4/5/6!
    w_dest = 0
    for pf, pt in w_pawns:
        w_dest |= (1 << pt)
        if abs(pt - pf) == 16: w_dest |= (1 << ((pf + pt) // 2))
    for rf, rt in w_rooks: w_dest |= (1 << rt)
    b_dest = 0
    for pf, pt in b_pawns:
        b_dest |= (1 << pt)
        if abs(pt - pf) == 16: b_dest |= (1 << ((pf + pt) // 2))
    for rf, rt in b_rooks: b_dest |= (1 << rt)
    all_dest = w_dest | b_dest
    
    # Compute initial non-knight occupancy (excluding z_home)
    w_start_nk = (c.BB_RANK_1 ^ (1 << 1) ^ (1 << 6)) | (c.BB_RANK_2 & ~(1 << z_home))
    b_start_nk = (c.BB_RANK_8 ^ (1 << 57) ^ (1 << 62)) | (c.BB_RANK_7 & ~(1 << z_home))
    
    # Compute final (post-Phase-1) non-knight occupancy
    w_mid_nk = w_start_nk
    for pf, pt in w_pawns: w_mid_nk ^= (1 << pf) | (1 << pt)
    for rf, rt in w_rooks: w_mid_nk ^= (1 << rf) | (1 << rt)
    b_mid_nk = b_start_nk
    for pf, pt in b_pawns: b_mid_nk ^= (1 << pf) | (1 << pt)
    for rf, rt in b_rooks: b_mid_nk ^= (1 << rf) | (1 << rt)
    mid_nk = w_mid_nk | b_mid_nk
    
    # Phase 1 moves for White: move b1/g1 knights ONLY if needed by w_dest (or always park cleanly!)
    # Actually: move White knights off all_dest into safe parking squares not in all_dest | start_nk | mid_nk
    avoid_p1 = w_start_nk | b_start_nk | w_mid_nk | b_mid_nk | all_dest
    
    def park_knights(starts, enemy_king, extra_avoid):
        cur = list(starts)
        mvs = []
        check_mask = c.BB_KNIGHT_ATTACKS[enemy_king]
        for i in (0, 1):
            if ((all_dest >> cur[i]) & 1):
                other = cur[1 - i]
                # BFS from cur[i] avoiding start_nk|mid_nk and landing outside avoid_p1|extra_avoid
                q = deque([(cur[i], [])])
                seen = {cur[i]}
                found = None
                while q:
                    sq, p = q.popleft()
                    for nxt in KNIGHT_NEIGH[sq]:
                        if nxt in seen or nxt == other or ((w_start_nk | b_start_nk | extra_avoid) & (1 << nxt)) or ((check_mask >> nxt) & 1):
                            continue
                        np = p + [(sq, nxt)]
                        if not ((avoid_p1 | extra_avoid) & (1 << nxt)):
                            found = np
                            break
                        seen.add(nxt)
                        q.append((nxt, np))
                    if found: break
                if found is None:
                    return None, None
                mvs.extend(found)
                cur[i] = found[-1][1]
        return mvs, cur

    w_p1_k, w_park = park_knights((1, 6), c.E8, (1 << 57) | (1 << 62))
    if w_p1_k is None: return None
    b_p1_k, b_park = park_knights((57, 62), c.E1, (1 << w_park[0]) | (1 << w_park[1]))
    if b_p1_k is None: return None
    
    # Complete Phase 1 move lists: park knights, then pawns, then rooks!
    w_p1 = w_p1_k + list(w_pawns) + list(w_rooks)
    b_p1 = b_p1_k + list(b_pawns) + list(b_rooks)
    
    # Unreserved rook alternates on post-Phase-1 board (for reversible waits if both knights trapped!)
    def unres_rooks(color, r_moves):
        homes = (0, 7) if color == c.WHITE else (56, 63)
        res = []
        for rh in homes:
            if (target.castling_rights >> rh) & 1:
                continue
            cur_r = rh
            for rf, rt in r_moves:
                if rf == rh: cur_r = rt
            if cur_r == rh:
                alts = [rh ^ 1, rh ^ 8]
            elif cur_r == (rh ^ 1):
                alts = [rh]
            else:
                alts = [rh]
            res.append((cur_r, alts))
        return res
    w_urooks = unres_rooks(c.WHITE, w_rooks)
    b_urooks = unres_rooks(c.BLACK, b_rooks)

    # Step 2: Phase 2 (Route knights on FIXED mid_nk board!)
    # Try BOTH orders: (A) Route W first (avoiding b_park), then B (avoiding w_k_goals);
    #                  (B) Route B first (avoiding w_park), then W (avoiding b_k_goals)!
    for order in ('WB', 'BW'):
        if order == 'WB':
            w_p2 = route_two_knights(w_park[0], w_park[1], w_k_goals[0], w_k_goals[1],
                                     mid_nk | (1 << b_park[0]) | (1 << b_park[1]), c.E8)
            if w_p2 is None: continue
            b_p2 = route_two_knights(b_park[0], b_park[1], b_k_goals[0], b_k_goals[1],
                                     mid_nk | (1 << w_k_goals[0]) | (1 << w_k_goals[1]), c.E1)
            if b_p2 is None: continue
        else:
            b_p2 = route_two_knights(b_park[0], b_park[1], b_k_goals[0], b_k_goals[1],
                                     mid_nk | (1 << w_park[0]) | (1 << w_park[1]), c.E1)
            if b_p2 is None: continue
            w_p2 = route_two_knights(w_park[0], w_park[1], w_k_goals[0], w_k_goals[1],
                                     mid_nk | (1 << b_k_goals[0]) | (1 << b_k_goals[1]), c.E8)
            if w_p2 is None: continue
            
        # Now assemble sequential phases with exact 2-ply waits so phases NEVER overlap!
        # Phase 1: run w_p1 and b_p1 (pad shorter at start of Phase 1 using home knight hops!)
        # Wait: even simpler! Build (w_seq, b_seq) per phase so that at end of Phase 1 BOTH are done,
        # then Phase 2a runs one side while the other waits with reversible 2-ply hops,
        # then Phase 2b runs the other side while the first waits with reversible 2-ply hops!
        w_pad0 = [[(1, 16), (16, 1)], [(1, 18), (18, 1)], [(6, 23), (23, 6)], [(6, 21), (21, 6)]]
        b_pad0 = [[(57, 40), (40, 57)], [(57, 42), (42, 57)], [(62, 47), (47, 62)], [(62, 45), (45, 62)]]
        
        # Try both starting turns s_turn in (True, False)!
        tail_first = (end_turn if len(tail_moves) % 2 == 0 else not end_turn)
        
        for s_turn in (True, False):
            # Simulate/build interleaved sequence phase by phase!
            seq = []
            turn = s_turn
            # --- Phase 1 ---
            wp1 = list(w_p1)
            bp1 = list(b_p1)
            # We want Phase 1 to finish with `turn` ready for Phase 2a (or either turn)
            # Just interleave wp1 and bp1; pad whichever finishes early with waits at the START of Phase 1!
            # Wait: let's pad at START of Phase 1 so len(wp1) and len(bp1) match!
            idx_w = 0
            idx_b = 0
            # Target: if s_turn==True, want len(wp1) in {len(bp1), len(bp1)+1}.
            # If s_turn==False, want len(bp1) in {len(wp1), len(wp1)+1}.
            if s_turn:
                while len(wp1) < len(bp1): wp1 = w_pad0[idx_w % 4] + wp1; idx_w += 1
                while len(wp1) > len(bp1) + 1: bp1 = b_pad0[idx_b % 4] + bp1; idx_b += 1
            else:
                while len(bp1) < len(wp1): bp1 = b_pad0[idx_b % 4] + bp1; idx_b += 1
                while len(bp1) > len(wp1) + 1: wp1 = w_pad0[idx_w % 4] + wp1; idx_w += 1
            wi, bi = 0, 0
            while wi < len(wp1) or bi < len(bp1):
                if turn: seq.append(wp1[wi]); wi += 1
                else: seq.append(bp1[bi]); bi += 1
                turn = not turn
                
            # --- Phase 2a & Phase 2b ---
            def run_solo(mover_color, mvs, waiter_k, waiter_urooks, other_occ, waiter_eking):
                nonlocal turn
                if not mvs:
                    return True
                wait_loop = find_reversible_wait(other_occ, waiter_k, waiter_urooks, waiter_eking)
                # If turn != mover_color, waiter must take 1 move first, wait_loop is 2 plies!
                # Actually, we need waiter to finish at its ORIGINAL position!
                # Waiter takes an EVEN number of moves!
                # Let n = len(mvs).
                # If turn == mover_color: mover, waiter, mover, waiter, ... -> waiter moves n-1 or n times.
                # To make waiter move an EVEN number of times:
                #   - If turn == mover_color: waiter moves (n-1) times if we end on waiter's turn, or n times if we end on mover's turn!
                #   - If turn != mover_color: waiter moves n times (ending on mover's turn) or n+1 times!
                # Since we can pick whether to end on mover's turn or waiter's turn, one of {n-1, n} (or {n, n+1}) is ALWAYS EVEN!
                # Wait: what if wait_loop is None (waiter completely frozen!)? Then only works if waiter needs 0 moves (n <= 1 and turn == mover_color)!
                if turn == mover_color:
                    need_w = (len(mvs) - 1) if ((len(mvs) - 1) % 2 == 0) else len(mvs)
                    if need_w > 0 and wait_loop is None:
                        return False
                    w_i = 0
                    for idx_m, mv in enumerate(mvs):
                        seq.append(mv); turn = not turn
                        if w_i < need_w:
                            seq.append(wait_loop[w_i % 2]); w_i += 1; turn = not turn
                    assert w_i == need_w
                    return True
                else:
                    need_w = len(mvs) if (len(mvs) % 2 == 0) else (len(mvs) + 1)
                    if need_w > 0 and wait_loop is None:
                        return False
                    w_i = 0
                    for idx_m, mv in enumerate(mvs):
                        seq.append(wait_loop[w_i % 2]); w_i += 1; turn = not turn
                        seq.append(mv); turn = not turn
                    if w_i < need_w:
                        seq.append(wait_loop[w_i % 2]); w_i += 1; turn = not turn
                    assert w_i == need_w
                    return True

            if order == 'WB':
                occ_2a = mid_nk | (1 << b_park[0]) | (1 << b_park[1]) | (1 << w_park[0]) | (1 << w_park[1])
                # Wait: during W's routing, W knights move! Make sure B's wait square isn't hit by W's path!
                w_used = 0
                for f, t in w_p2: w_used |= (1 << f) | (1 << t)
                if not run_solo(c.WHITE, w_p2, b_park, b_urooks, mid_nk | (1 << b_park[0]) | (1 << b_park[1]) | (1 << w_park[0]) | (1 << w_park[1]) | w_used, c.E1):
                    continue
                b_used = 0
                for f, t in b_p2: b_used |= (1 << f) | (1 << t)
                if not run_solo(c.BLACK, b_p2, w_k_goals, w_urooks, mid_nk | (1 << w_k_goals[0]) | (1 << w_k_goals[1]) | (1 << b_park[0]) | (1 << b_park[1]) | b_used, c.E8):
                    continue
            else:
                b_used = 0
                for f, t in b_p2: b_used |= (1 << f) | (1 << t)
                if not run_solo(c.BLACK, b_p2, w_park, w_urooks, mid_nk | (1 << w_park[0]) | (1 << w_park[1]) | (1 << b_park[0]) | (1 << b_park[1]) | b_used, c.E8):
                    continue
                w_used = 0
                for f, t in w_p2: w_used |= (1 << f) | (1 << t)
                if not run_solo(c.WHITE, w_p2, b_k_goals, b_urooks, mid_nk | (1 << b_k_goals[0]) | (1 << b_k_goals[1]) | (1 << w_park[0]) | (1 << w_park[1]) | w_used, c.E1):
                    continue
                    
            if turn != tail_first:
                continue
            full_seq = [c.Move(f, t).uci() for f, t in seq + list(tail_moves)]
            # Replay verify!
            b = c.Board()
            b.remove_piece_at(z_home)
            b.turn = s_turn
            ok = True
            for u in full_seq:
                m = c.Move.from_uci(u)
                if not b.is_legal(m):
                    ok = False; break
                b.push(m)
            if ok and (b.board_fen() == target.board_fen() and b.turn == target.turn
                       and (b.castling_rights & target.castling_rights) == target.castling_rights
                       and not b.has_legal_en_passant()):
                return s_turn, full_seq, b.halfmove_clock
    return None

def solve_one(args):
    fen, turn, rights, z_home, x, y, d = args
    target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
    target.castling_rights = rights
    u_knights = list(c.scan_forward(target.knights & target.occupied_co[c.BLACK]))
    v_knights = list(c.scan_forward(target.knights & target.occupied_co[c.WHITE]))
    assert len(u_knights) == 2 and len(v_knights) == 1
    v_sq = v_knights[0]
    w_pawns = get_pawn_steps(target, c.WHITE, z_home)
    b_pawns = get_pawn_steps(target, c.BLACK, z_home, skip_x=x)
    w_rooks = get_rook_moves(target, c.WHITE)
    b_rooks = get_rook_moves(target, c.BLACK)
    
    w_end_nk = target.occupied_co[c.WHITE] & ~target.knights
    b_end_nk = (target.occupied_co[c.BLACK] & ~target.knights) | (1 << x)
    all_end_nk = w_end_nk | b_end_nk

    # Strategy 1: X x Y LAST (clock = 0!)
    if target.turn == True and not target.piece_at(x) and not target.is_check():
        res = build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                  (v_sq, y), u_knights, [(x, y)], True)
        if res is not None:
            return ('strat1_XxY_last', res)
            
    # Strategy 2: Tail = [(x, y), w_mv, (u_prev, u_last)] (when target.turn == True)
    if target.turn == True and v_sq != x:
        chk_knights = [sq for sq in u_knights if (c.BB_KNIGHT_ATTACKS[c.E1] >> sq) & 1]
        x_knights = [sq for sq in u_knights if sq == x]
        cand_last_u = chk_knights if chk_knights else (x_knights if x_knights else u_knights)
        for u_last in cand_last_u:
            u_other = u_knights[0] if u_knights[1] == u_last else u_knights[1]
            if u_other == x: continue
            for u_prev in KNIGHT_NEIGH[u_last]:
                if u_prev in (u_other, v_sq, y, x) or ((all_end_nk >> u_prev) & 1): continue
                if (c.BB_KNIGHT_ATTACKS[c.E1] >> u_prev) & 1: continue
                # 2a: White pawn move in tail
                for pf, pt in w_pawns:
                    wp_pre = [p for p in w_pawns if p != (pf, pt)]
                    res = build_from_pre_tail(z_home, target, x, y, wp_pre, b_pawns, w_rooks, b_rooks,
                                              (v_sq, y), (u_other, u_prev), [(x, y), (pf, pt), (u_prev, u_last)], True)
                    if res is not None:
                        return ('strat2_pawn', res)
                # 2b: White knight move in tail
                for v_prev in KNIGHT_NEIGH[v_sq]:
                    if v_prev in (u_other, u_prev, y, x) or ((all_end_nk >> v_prev) & 1): continue
                    if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
                    res = build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                              (v_prev, y), (u_other, u_prev), [(x, y), (v_prev, v_sq), (u_prev, u_last)], True)
                    if res is not None:
                        return ('strat2_knight', res)
                # 2c: White rook move in tail! (e.g. a1->b1 or h1->g1/h2!)
                for rf, rt in w_rooks:
                    wr_pre = [r for r in w_rooks if r != (rf, rt)]
                    res = build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, wr_pre, b_rooks,
                                              (v_sq, y), (u_other, u_prev), [(x, y), (rf, rt), (u_prev, u_last)], True)
                    if res is not None:
                        return ('strat2_rook', res)
                # 2d: White unreserved rook 1-sq back-and-forth (5-ply tail with u_other moving too!)
                # Wait: what if White knight is trapped on a1/h1 by u_other on b3/g3?!
                # 5-ply tail: [(x, y), (v_prev, v_sq), (u_other_prev, u_other), w_wait, (u_prev, u_last)]!
                if v_sq in (0, 7) and u_other in KNIGHT_NEIGH[v_sq]:
                    for uo_prev in KNIGHT_NEIGH[u_other]:
                        if uo_prev in (u_prev, v_sq, y, x) or ((all_end_nk >> uo_prev) & 1): continue
                        if (c.BB_KNIGHT_ATTACKS[c.E1] >> uo_prev) & 1: continue
                        # Find a White rook move or pawn move for ply 4!
                        w4_opts = []
                        for pf, pt in w_pawns:
                            w4_opts.append(([p for p in w_pawns if p != (pf, pt)], w_rooks, (pf, pt)))
                        for rf, rt in w_rooks:
                            w4_opts.append((w_pawns, [r for r in w_rooks if r != (rf, rt)], (rf, rt)))
                        # Also unreserved rook step from alt->home!
                        for rh in (0, 7):
                            if not ((target.castling_rights >> rh) & 1) and (target.rooks & target.occupied_co[c.WHITE] & (1 << rh)):
                                for alt in (rh ^ 1, rh ^ 8):
                                    if not ((target.occupied >> alt) & 1):
                                        # Add fake rook move (rh, alt) in setup, then (alt, rh) on ply 4!
                                        w4_opts.append((w_pawns, w_rooks + [(rh, alt)], (alt, rh)))
                        for wp_pre, wr_pre, w4_mv in w4_opts:
                            res = build_from_pre_tail(z_home, target, x, y, wp_pre, b_pawns, wr_pre, b_rooks,
                                                      (u_other, y), (uo_prev, u_prev),
                                                      [(x, y), (u_other, v_sq), (uo_prev, u_other), w4_mv, (u_prev, u_last)], True)
                            if res is not None:
                                return ('strat2_5ply_trap', res)

    # Strategy 3: v_sq == x (White knight sits on X)
    if target.turn == True and v_sq == x:
        for v_prev in KNIGHT_NEIGH[x]:
            if v_prev in (u_knights[0], u_knights[1], y) or ((all_end_nk >> v_prev) & 1): continue
            if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
            chk_knights = [sq for sq in u_knights if (c.BB_KNIGHT_ATTACKS[c.E1] >> sq) & 1]
            cand_last_u = chk_knights if chk_knights else u_knights
            for u_last in cand_last_u:
                u_other = u_knights[0] if u_knights[1] == u_last else u_knights[1]
                for u_prev in KNIGHT_NEIGH[u_last]:
                    if u_prev in (u_other, v_prev, y, x) or ((all_end_nk >> u_prev) & 1): continue
                    if (c.BB_KNIGHT_ATTACKS[c.E1] >> u_prev) & 1: continue
                    res = build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                              (v_prev, y), (u_other, u_prev), [(x, y), (v_prev, x), (u_prev, u_last)], True)
                    if res is not None:
                        return ('strat3_v_on_X', res)

    # Strategy 4: target.turn == False (L_N_x_P)
    if target.turn == False:
        # 4a: White pawn push LAST (clock = 0!)
        if not target.is_check() and not target.piece_at(x):
            for pf, pt in w_pawns:
                wp_pre = [p for p in w_pawns if p != (pf, pt)]
                res = build_from_pre_tail(z_home, target, x, y, wp_pre, b_pawns, w_rooks, b_rooks,
                                          (v_sq, y), u_knights, [(x, y), (pf, pt)], False)
                if res is not None:
                    return ('strat4_pawn', res)
        # 4b: White knight jump LAST
        if not target.piece_at(x) or v_sq == x:
            for v_prev in KNIGHT_NEIGH[v_sq]:
                if v_prev in (u_knights[0], u_knights[1], y, x) or ((all_end_nk >> v_prev) & 1): continue
                if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
                res = build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                          (v_prev, y), u_knights, [(x, y), (v_prev, v_sq)], False)
                if res is not None:
                    return ('strat4_knight', res)
        # 4c: White rook move LAST
        if not target.is_check() and not target.piece_at(x):
            for rf, rt in w_rooks:
                wr_pre = [r for r in w_rooks if r != (rf, rt)]
                res = build_from_pre_tail(z_home, target, x, y, w_pawns, b_pawns, wr_pre, b_rooks,
                                          (v_sq, y), u_knights, [(x, y), (rf, rt)], False)
                if res is not None:
                    return ('strat4_rook', res)

    return ('FAIL', args)

def main():
    t0 = time.time()
    rem = load_removed()
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    tasks_nonstat = {}
    tasks_stat = {}
    for tag in tags:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        for idx, line in enumerate(vleft_lines):
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights or min_blocked_pawns(a) != 13:
                    continue
                if is_forced3(a):
                    continue
                dst = m.to_square
                mover = 'L' if b.turn else 'U'
                is_home = (dst < 16 if mover == 'U' else dst >= 48)
                z_home = (8 if mover == 'U' else 48) + dst % 8
                k = (a.board_fen(), a.turn, a.castling_rights, z_home)
                if is_home:
                    if k not in tasks_stat:
                        tasks_stat[k] = (a.board_fen(), a.turn, a.castling_rights, z_home, x, y, d)
                else:
                    if k not in tasks_nonstat:
                        tasks_nonstat[k] = (a.board_fen(), a.turn, a.castling_rights, z_home, x, y, d)

    print(f"Collected {len(tasks_nonstat)} non-stat, {len(tasks_stat)} stat in {time.time()-t0:.2f}s")
    with ProcessPoolExecutor(max_workers=12) as pool:
        results = list(pool.map(solve_one, tasks_nonstat.values(), chunksize=64))
    st = Counter(); clks = Counter(); fails = []
    for tag_res, payload in results:
        st[tag_res] += 1
        if tag_res == 'FAIL': fails.append(payload)
        else: clks[payload[2]] += 1
    print(f"NON-STATIONARY ({len(tasks_nonstat)}) in {time.time()-t0:.2f}s: {st}")
    print(f"Clocks: {clks}, Fails: {len(fails)}")
    for f in fails[:25]:
        print("  FAIL:", f)

if __name__ == '__main__':
    main()
