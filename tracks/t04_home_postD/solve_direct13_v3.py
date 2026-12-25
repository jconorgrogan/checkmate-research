"""
4-stage explicit-game solver from chess.Board() (via `remove`)
for ALL direct Knight-takes-Pawn 13p targets in wave4/late.

Stages:
  Stage 0: Park knights that need to vacate b1/g1/b8/g8 or early-pawn/rook squares.
  Stage 1 (Pre-pawn pocket entry): Route any knight whose goal is in {b1, g1, b8, g8}
           (so it can enter via a3/h3/a6/h6 BEFORE edge pawns push!).
  Stage 2 (Early pawns + rooks): Push edge pawns needed by rook-to-edge-pawn moves,
           then move all rooks to their final squares (vacating corners a1/h1/a8/h8!).
  Stage 3 (Main knight routing): Route remaining knights to pre-tail goals
           (while non-rook-blocking pawns like b2-b3, g2-g3, h7-h6, etc. are still home!).
  Stage 4 (Late pawns + Tail): Push remaining pawns, then run the 1/2/3/5-ply tail!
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
        if h // 8 != 1: continue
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
        if hsq == z_home or hsq == skip_x: continue
        if (pawns >> hsq) & 1: continue
        file_pawns = list(c.scan_forward(pawns & c.BB_FILES[f]))
        assert len(file_pawns) == 1
        steps.append((hsq, file_pawns[0]))
    return steps

def get_rook_moves(target, color):
    rook_home = (0, 7) if color == c.WHITE else (56, 63)
    rooks = target.rooks & target.occupied_co[color]
    moves = []
    for rh in rook_home:
        if (rooks >> rh) & 1: continue
        elif (rooks >> (rh ^ 1)) & 1: moves.append((rh, rh ^ 1))
        elif (rooks >> (rh ^ 8)) & 1: moves.append((rh, rh ^ 8))
        else: raise AssertionError("Unexpected rook position")
    return moves

def bfs_two_knights(s1, s2, g1, g2, static_occ, enemy_king_sq):
    if {s1, s2} == {g1, g2}: return []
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
                if st in parent: continue
                parent[st] = ((a, b), (src, nxt))
                if st == goal:
                    path = []; cur = st
                    while parent[cur] is not None:
                        prev, mv = parent[cur]; path.append(mv); cur = prev
                    path.reverse()
                    return path
                q.append(st)
    return None

def bfs_one_knight(start, goal, static_occ, enemy_king_sq):
    if start == goal: return []
    check_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    q = deque([(start, [])])
    seen = {start}
    while q:
        sq, p = q.popleft()
        for nxt in KNIGHT_NEIGH[sq]:
            if nxt in seen or ((static_occ >> nxt) & 1) or ((check_mask >> nxt) & 1):
                continue
            np = p + [(sq, nxt)]
            if nxt == goal: return np
            seen.add(nxt)
            q.append((nxt, np))
    return None

class SimBuilder:
    """Stateful legal-move simulator starting from removed[z_home] that executes
    side-by-side tasks while automatically inserting safe 2-ply waits for the opposite side!"""
    def __init__(self, z_home, rights, s_turn):
        self.b = c.Board()
        self.b.remove_piece_at(z_home)
        self.b.turn = s_turn
        self.rights = rights
        self.seq = []
        
    def find_wait(self, color, forbid_mask=0):
        """Find a reversible 2-ply wait (m1, m2) for `color` avoiding forbid_mask and preserving rights."""
        # Prefer knight waits, then unreserved rook waits!
        enemy_king = c.E8 if color == c.WHITE else c.E1
        check_mask = c.BB_KNIGHT_ATTACKS[enemy_king]
        occ = self.b.occupied | forbid_mask
        # Knights
        for k in c.scan_forward(self.b.knights & self.b.occupied_co[color]):
            if (forbid_mask >> k) & 1: continue
            for nxt in KNIGHT_NEIGH[k]:
                if not ((occ >> nxt) & 1) and not ((check_mask >> nxt) & 1):
                    # Verify legal (no pins possible here, all sliders home)
                    return [(k, nxt), (nxt, k)]
        # Unreserved rooks
        homes = (0, 7) if color == c.WHITE else (56, 63)
        rooks = self.b.rooks & self.b.occupied_co[color]
        for rh in homes:
            if (self.rights >> rh) & 1: continue
            for cur, alts in ((rh, (rh^1, rh^8)), (rh^1, (rh,)), (rh^8, (rh,))):
                if (rooks >> cur) & 1 and not ((forbid_mask >> cur) & 1):
                    for alt in alts:
                        if not ((occ >> alt) & 1):
                            return [(cur, alt), (alt, cur)]
        return None
        
    def run_moves(self, color, mvs, forbid_wait_mask=0, desired_end_turn=None):
        """Execute `mvs` for `color`, interleaving 2-ply waits for `not color`."""
        if not mvs:
            return True
        other = not color
        # Squares touched by mvs must not be touched by waiter!
        used = forbid_wait_mask
        for f, t in mvs:
            used |= (1 << f) | (1 << t)
        wait_loop = self.find_wait(other, used)
        n = len(mvs)
        if self.b.turn == color:
            if desired_end_turn is None:
                need_w = (n - 1) if ((n - 1) % 2 == 0) else n
            else:
                # If desired_end_turn == other, we end right after mvs[-1], so need_w = n-1
                # If desired_end_turn == color, we add one wait after mvs[-1], so need_w = n
                need_w = (n - 1) if desired_end_turn == other else n
                if need_w % 2 != 0:
                    return False
            if need_w > 0 and wait_loop is None:
                return False
            wi = 0
            for mv in mvs:
                m = c.Move(mv[0], mv[1])
                if not self.b.is_legal(m) or self.b.is_capture(m): return False
                self.b.push(m); self.seq.append(m.uci())
                if wi < need_w:
                    wm = c.Move(*wait_loop[wi % 2])
                    if not self.b.is_legal(wm) or self.b.is_capture(wm): return False
                    self.b.push(wm); self.seq.append(wm.uci()); wi += 1
            return True
        else:
            if desired_end_turn is None:
                need_w = n if (n % 2 == 0) else (n + 1)
            else:
                need_w = n if desired_end_turn == other else (n + 1)
                if need_w % 2 != 0:
                    return False
            if need_w > 0 and wait_loop is None:
                return False
            wi = 0
            for mv in mvs:
                wm = c.Move(*wait_loop[wi % 2])
                if not self.b.is_legal(wm) or self.b.is_capture(wm): return False
                self.b.push(wm); self.seq.append(wm.uci()); wi += 1
                m = c.Move(mv[0], mv[1])
                if not self.b.is_legal(m) or self.b.is_capture(m): return False
                self.b.push(m); self.seq.append(m.uci())
            if wi < need_w:
                wm = c.Move(*wait_loop[wi % 2])
                if not self.b.is_legal(wm) or self.b.is_capture(wm): return False
                self.b.push(wm); self.seq.append(wm.uci()); wi += 1
            return True

    def push_tail(self, tail_moves):
        for f, t in tail_moves:
            m = c.Move(f, t)
            if not self.b.is_legal(m): return False
            self.b.push(m); self.seq.append(m.uci())
        return True

def build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                 w_k_goals, b_k_goals, tail_moves, end_turn):
    tail_first = (end_turn if len(tail_moves) % 2 == 0 else not end_turn)
    
    # Split pawns into early (needed so a rook can move to h^8) vs late!
    w_rook_dests = {rt for _, rt in w_rooks}
    b_rook_dests = {rt for _, rt in b_rooks}
    w_p_early = [(pf, pt) for pf, pt in w_pawns if pf in w_rook_dests]
    w_p_late  = [(pf, pt) for pf, pt in w_pawns if pf not in w_rook_dests]
    b_p_early = [(pf, pt) for pf, pt in b_pawns if pf in b_rook_dests]
    b_p_late  = [(pf, pt) for pf, pt in b_pawns if pf not in b_rook_dests]
    
    # Knights whose goal is a back-rank knight-square pocket {1, 6, 57, 62}
    # that gets cut off by edge pawn pushes (a3, h3, a6, h6):
    # Note: a White knight going to g8 (62) needs Black's g8 knight out FIRST;
    # a Black knight going to g1 (6) needs White's g1 knight out FIRST!
    pocket_sqs = {1, 6, 57, 62}
    
    # Try both starting turns AND both routing orders ('WB', 'BW')!
    for s_turn in (True, False):
        for order in ('WB', 'BW'):
            sim = SimBuilder(z_home, target.castling_rights, s_turn)
            
            # Helper to evacuate a side's knights off a forbidden square set
            def evac(color, forbid_sqs):
                ks = sorted(sim.b.pieces(2, color))
                enemy_k = c.E8 if color == c.WHITE else c.E1
                chk = c.BB_KNIGHT_ATTACKS[enemy_k]
                mvs = []
                for k in ks:
                    if k in forbid_sqs:
                        occ = sim.b.occupied | forbid_sqs_mask(forbid_sqs)
                        # BFS to a safe square not in forbid_sqs
                        q = deque([(k, [])])
                        seen = {k}
                        found = None
                        base_occ = sim.b.occupied ^ (1 << k)
                        while q:
                            sq, p = q.popleft()
                            for nxt in KNIGHT_NEIGH[sq]:
                                if nxt in seen or ((base_occ >> nxt) & 1) or ((chk >> nxt) & 1):
                                    continue
                                np = p + [(sq, nxt)]
                                if nxt not in forbid_sqs:
                                    found = np; break
                                seen.add(nxt); q.append((nxt, np))
                            if found: break
                        if found is None: return False
                        if not sim.run_moves(color, found): return False
                return True

            def forbid_sqs_mask(s):
                m = 0
                for sq in s: m |= (1 << sq)
                return m

            # Stage 0: Move knights off squares needed by pockets, early pawns, or rooks!
            need_clear = set(w_rook_dests) | set(b_rook_dests)
            for pf, pt in w_p_early + b_p_early:
                need_clear.add(pt)
                if abs(pt - pf) == 16: need_clear.add((pf + pt) // 2)
            for g in list(w_k_goals) + list(b_k_goals):
                if g in pocket_sqs: need_clear.add(g)
            # Also clear enemy pockets that our knights want to enter!
            if not evac(c.WHITE, need_clear): continue
            if not evac(c.BLACK, need_clear): continue
            
            # Stage 1: Pre-pawn pocket entry for any knight targeting {1, 6, 57, 62}
            # (only if that pocket is NOT its own color's start or if its entry square will be blocked by a pawn!)
            # Actually, simply route ANY knight targeting {1, 6, 57, 62} NOW (before ANY pawns move)!
            def enter_pockets(color, goals):
                p_goals = [g for g in goals if g in pocket_sqs]
                if not p_goals: return True, set()
                ks = sorted(sim.b.pieces(2, color))
                enemy_k = c.E8 if color == c.WHITE else c.E1
                locked = set()
                for pg in p_goals:
                    if pg in ks:
                        locked.add(pg); continue
                    # Pick a non-locked knight to send to pg
                    cands = [k for k in ks if k not in locked]
                    sent = False
                    for k in cands:
                        occ = sim.b.occupied ^ (1 << k)
                        path = bfs_one_knight(k, pg, occ, enemy_k)
                        if path is not None:
                            if sim.run_moves(color, path, forbid_wait_mask=forbid_sqs_mask(locked)):
                                ks = sorted(sim.b.pieces(2, color))
                                locked.add(pg)
                                sent = True; break
                    if not sent: return False, set()
                return True, locked

            ok1, w_locked = enter_pockets(c.WHITE, w_k_goals)
            if not ok1: continue
            ok2, b_locked = enter_pockets(c.BLACK, b_k_goals)
            if not ok2: continue
            
            # Stage 2: Early pawns + rooks!
            # Make sure knights aren't sitting on early pawn / rook dests (re-evacuate non-locked knights if needed)
            evac_s2 = set(w_rook_dests) | set(b_rook_dests)
            for pf, pt in w_p_early + b_p_early:
                evac_s2.add(pt)
                if abs(pt - pf) == 16: evac_s2.add((pf + pt) // 2)
            # Evacuate non-locked knights if any landed on evac_s2
            if not sim.run_moves(c.WHITE, w_p_early + w_rooks, forbid_wait_mask=forbid_sqs_mask(b_locked)): continue
            if not sim.run_moves(c.BLACK, b_p_early + b_rooks, forbid_wait_mask=forbid_sqs_mask(w_locked)): continue
            
            # Stage 3: Route remaining knights to final pre-tail goals!
            # NOTE: late_pawns are STILL UNPUSHED here, so b3, g3, h6, h3, a6, a3, c3, f3 are OPEN!
            # Wait: what if a knight is CURRENTLY sitting on a late_pawn destination? That's fine if its goal isn't there!
            def route_side_final(color, goals, other_locked):
                ks = sorted(sim.b.pieces(2, color))
                enemy_k = c.E8 if color == c.WHITE else c.E1
                static_occ = sim.b.occupied ^ (1 << ks[0]) ^ (1 << ks[1])
                path = bfs_two_knights(ks[0], ks[1], goals[0], goals[1], static_occ, enemy_k)
                if path is None: return False
                return sim.run_moves(color, path, forbid_wait_mask=forbid_sqs_mask(other_locked))
                
            if order == 'WB':
                if not route_side_final(c.WHITE, w_k_goals, b_locked): continue
                if not route_side_final(c.BLACK, b_k_goals, set(w_k_goals)): continue
            else:
                if not route_side_final(c.BLACK, b_k_goals, w_locked): continue
                if not route_side_final(c.WHITE, w_k_goals, set(b_k_goals)): continue
                
            # Stage 4: Push late pawns!
            if not sim.run_moves(c.WHITE, w_p_late, forbid_wait_mask=forbid_sqs_mask(set(b_k_goals))): continue
            if not sim.run_moves(c.BLACK, b_p_late, forbid_wait_mask=forbid_sqs_mask(set(w_k_goals))): continue
            
            # Check turn matches tail_first! If not, try the other s_turn (already in outer loop)!
            if sim.b.turn != tail_first:
                continue
            if not sim.push_tail(tail_moves):
                continue
            if (sim.b.board_fen() == target.board_fen() and sim.b.turn == target.turn
                    and (sim.b.castling_rights & target.castling_rights) == target.castling_rights
                    and not sim.b.has_legal_en_passant()):
                return s_turn, sim.seq, sim.b.halfmove_clock
    return None

def solve_one(args):
    fen, turn, rights, z_home, x, y, d = args
    target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
    target.castling_rights = rights
    u_knights = list(c.scan_forward(target.knights & target.occupied_co[c.BLACK]))
    v_knights = list(c.scan_forward(target.knights & target.occupied_co[c.WHITE]))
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
        res = build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                           (v_sq, y), u_knights, [(x, y)], True)
        if res is not None:
            return ('strat1_XxY_last', res)
            
    # Strategy 2: Tail = [(x, y), w_mv, (u_prev, u_last)]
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
                for pf, pt in w_pawns:
                    wp_pre = [p for p in w_pawns if p != (pf, pt)]
                    res = build_staged(z_home, target, x, y, wp_pre, b_pawns, w_rooks, b_rooks,
                                       (v_sq, y), (u_other, u_prev), [(x, y), (pf, pt), (u_prev, u_last)], True)
                    if res is not None: return ('strat2_pawn', res)
                for v_prev in KNIGHT_NEIGH[v_sq]:
                    if v_prev in (u_other, u_prev, y, x) or ((all_end_nk >> v_prev) & 1): continue
                    if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
                    res = build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                       (v_prev, y), (u_other, u_prev), [(x, y), (v_prev, v_sq), (u_prev, u_last)], True)
                    if res is not None: return ('strat2_knight', res)
                for rf, rt in w_rooks:
                    wr_pre = [r for r in w_rooks if r != (rf, rt)]
                    res = build_staged(z_home, target, x, y, w_pawns, b_pawns, wr_pre, b_rooks,
                                       (v_sq, y), (u_other, u_prev), [(x, y), (rf, rt), (u_prev, u_last)], True)
                    if res is not None: return ('strat2_rook', res)
                # 2d: White unreserved rook back-and-forth (alt->rh on ply 2 of tail!)
                for rh in (0, 7):
                    if not ((target.castling_rights >> rh) & 1) and (target.rooks & target.occupied_co[c.WHITE] & (1 << rh)):
                        for alt in (rh ^ 1, rh ^ 8):
                            if not ((target.occupied >> alt) & 1):
                                res = build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks + [(rh, alt)], b_rooks,
                                                   (v_sq, y), (u_other, u_prev), [(x, y), (alt, rh), (u_prev, u_last)], True)
                                if res is not None: return ('strat2_urook', res)
                # 2e: 5-ply trap tail when v_sq in {0, 7} trapped by u_other
                if v_sq in (0, 7) and u_other in KNIGHT_NEIGH[v_sq]:
                    for uo_prev in KNIGHT_NEIGH[u_other]:
                        if uo_prev in (u_prev, v_sq, y, x) or ((all_end_nk >> uo_prev) & 1): continue
                        if (c.BB_KNIGHT_ATTACKS[c.E1] >> uo_prev) & 1: continue
                        w4_opts = []
                        for pf, pt in w_pawns:
                            w4_opts.append(([p for p in w_pawns if p != (pf, pt)], w_rooks, (pf, pt)))
                        for rf, rt in w_rooks:
                            w4_opts.append((w_pawns, [r for r in w_rooks if r != (rf, rt)], (rf, rt)))
                        for rh in (0, 7):
                            if not ((target.castling_rights >> rh) & 1) and (target.rooks & target.occupied_co[c.WHITE] & (1 << rh)):
                                for alt in (rh ^ 1, rh ^ 8):
                                    if not ((target.occupied >> alt) & 1):
                                        w4_opts.append((w_pawns, w_rooks + [(rh, alt)], (alt, rh)))
                        for wp_pre, wr_pre, w4_mv in w4_opts:
                            res = build_staged(z_home, target, x, y, wp_pre, b_pawns, wr_pre, b_rooks,
                                               (u_other, y), (uo_prev, u_prev),
                                               [(x, y), (u_other, v_sq), (uo_prev, u_other), w4_mv, (u_prev, u_last)], True)
                            if res is not None: return ('strat2_5ply_trap', res)

    # Strategy 3: v_sq == x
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
                    res = build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                       (v_prev, y), (u_other, u_prev), [(x, y), (v_prev, x), (u_prev, u_last)], True)
                    if res is not None: return ('strat3_v_on_X', res)

    # Strategy 4: target.turn == False (L_N_x_P)
    if target.turn == False:
        if not target.is_check() and not target.piece_at(x):
            for pf, pt in w_pawns:
                wp_pre = [p for p in w_pawns if p != (pf, pt)]
                res = build_staged(z_home, target, x, y, wp_pre, b_pawns, w_rooks, b_rooks,
                                   (v_sq, y), u_knights, [(x, y), (pf, pt)], False)
                if res is not None: return ('strat4_pawn', res)
        if not target.piece_at(x) or v_sq == x:
            for v_prev in KNIGHT_NEIGH[v_sq]:
                if v_prev in (u_knights[0], u_knights[1], y, x) or ((all_end_nk >> v_prev) & 1): continue
                if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1: continue
                res = build_staged(z_home, target, x, y, w_pawns, b_pawns, w_rooks, b_rooks,
                                   (v_prev, y), u_knights, [(x, y), (v_prev, v_sq)], False)
                if res is not None: return ('strat4_knight', res)
        if not target.is_check() and not target.piece_at(x):
            for rf, rt in w_rooks:
                wr_pre = [r for r in w_rooks if r != (rf, rt)]
                res = build_staged(z_home, target, x, y, w_pawns, b_pawns, wr_pre, b_rooks,
                                   (v_sq, y), u_knights, [(x, y), (rf, rt)], False)
                if res is not None: return ('strat4_rook', res)

    return ('FAIL', args)

def main():
    t0 = time.time()
    rem = load_removed()
    tags = ['01', '02', '10', '11', '12', '20', '21', '22']
    tasks_nonstat = {}
    for tag in tags:
        for line in (LATE_DIR / f'{tag}.vleft').read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights or min_blocked_pawns(a) != 13 or is_forced3(a):
                    continue
                dst = m.to_square; mover = 'L' if b.turn else 'U'
                if (dst < 16 if mover == 'U' else dst >= 48): continue
                z_home = (8 if mover == 'U' else 48) + dst % 8
                k = (a.board_fen(), a.turn, a.castling_rights, z_home)
                if k not in tasks_nonstat:
                    tasks_nonstat[k] = (a.board_fen(), a.turn, a.castling_rights, z_home, x, y, d)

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
