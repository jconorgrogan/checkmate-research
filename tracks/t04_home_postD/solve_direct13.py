"""
Constructive explicit-game solver from chess.Board() (via pre-deletion table `remove`)
for ALL direct Knight-takes-Pawn 13p targets in wave4/late.
"""
import os, sys, time
from pathlib import Path
from collections import Counter, deque
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
REMOVE_PATH = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/remove')
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def load_removed():
    """Load all 32 Lower-pawn removal sequences and reflect them for all 32 Upper-pawn removals."""
    rem = {}
    for line in REMOVE_PATH.read_text().splitlines():
        h_s, s, t, *moves = line.split()
        h = c.parse_square(h_s)
        if h // 8 != 1:
            continue
        b = c.Board()
        b.turn = not int(s)
        for u in moves:
            b.push_uci(u)
        a = c.Board()
        a.remove_piece_at(h)
        a.turn = not int(t)
        assert key(a) == key(b) and not b.has_legal_en_passant()
        rem[(h, not int(s), not int(t))] = moves
        # Mirror for Upper pawn (h ^ 56)!
        # Mirroring a board reverses ranks, swaps colors, and flips turn!
        # So starter (not int(s)) becomes (bool(int(s))), end turn (not int(t)) becomes (bool(int(t))).
        mh = h ^ 56
        mmoves = []
        for u in moves:
            m = c.Move.from_uci(u)
            mmoves.append(c.Move(m.from_square ^ 56, m.to_square ^ 56).uci())
        mb = c.Board()
        mb.turn = bool(int(s))
        for u in mmoves:
            mb.push_uci(u)
        ma = c.Board()
        ma.remove_piece_at(mh)
        ma.turn = bool(int(t))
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

# Knight shortest path avoiding forbidden squares and enemy-king-check squares
KNIGHT_NEIGH = [list(c.scan_forward(c.BB_KNIGHT_ATTACKS[sq])) for sq in range(64)]

def knight_path(start, goal, forbidden_mask, enemy_king_sq):
    if start == goal:
        return []
    check_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    q = deque([(start, [])])
    seen = {start}
    while q:
        sq, path = q.popleft()
        for nxt in KNIGHT_NEIGH[sq]:
            if nxt in seen:
                continue
            if (forbidden_mask >> nxt) & 1:
                continue
            if nxt != goal and ((check_mask >> nxt) & 1):
                continue
            if nxt == goal and ((check_mask >> nxt) & 1):
                continue # Never give check during setup
            npath = path + [(sq, nxt)]
            if nxt == goal:
                return npath
            seen.add(nxt)
            q.append((nxt, npath))
    return None

def route_two_knights(s1, s2, g1, g2, static_occ, enemy_king_sq, final_check_ok=False):
    """Find a short collision-free move list routing 2 knights from {s1,s2} to {g1,g2}
    without entering static_occ or giving check (except possibly on the very last move if final_check_ok)."""
    if {s1, s2} == {g1, g2}:
        return []
    check_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    goal = (min(g1, g2), max(g1, g2))
    init = (min(s1, s2), max(s1, s2))
    # BFS over unordered pairs of knight squares (at most ~600 states!)
    q = deque([init])
    parent = {init: None}
    while q:
        a, b = q.popleft()
        for idx, (src, other) in enumerate(((a, b), (b, a))):
            for nxt in KNIGHT_NEIGH[src]:
                if nxt == other or ((static_occ >> nxt) & 1):
                    continue
                st = (nxt, other) if nxt < other else (other, nxt)
                if st in parent:
                    continue
                if ((check_mask >> nxt) & 1):
                    if not (final_check_ok and st == goal):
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

def find_safe_knight_loop(k_sq, other_occ, enemy_king_sq):
    """Find a 2-ply reversible hop k_sq -> mid -> k_sq avoiding other_occ and checks."""
    check_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    for mid in KNIGHT_NEIGH[k_sq]:
        if not ((other_occ >> mid) & 1) and not ((check_mask >> mid) & 1):
            return [(k_sq, mid), (mid, k_sq)]
    return None

def build_side_moves(color, target, z_home, x, y, rook_home, pawn_steps_before, knight_starts, knight_goals,
                     other_reserved_mask, final_check_ok=False):
    """Build a valid single-side sequence of moves for `color` from pre-deleted start to
    its target rooks, pawns (given in pawn_steps_before), and knights at knight_goals."""
    enemy_king = c.E8 if color == c.WHITE else c.E1
    # Determine rook target moves
    rook_moves = [] # list of (from, to)
    for rh in rook_home:
        if target.rooks & target.occupied_co[color] & (1 << rh):
            continue
        elif target.rooks & target.occupied_co[color] & (1 << (rh ^ 1)):
            rook_moves.append((rh, rh ^ 1))
        elif target.rooks & target.occupied_co[color] & (1 << (rh ^ 8)):
            rook_moves.append((rh, rh ^ 8))
        else:
            return None
            
    # Start squares of this color's non-knight pieces (excluding z_home if same color)
    # Track occupancy of this side's own non-knight pieces + other_reserved_mask
    # Simpler: move knights OUT of any square needed by our pawns/rooks, do pawn steps & rook moves,
    # then route knights to knight_goals!
    own_pawns_start = (c.BB_RANK_2 if color == c.WHITE else c.BB_RANK_7)
    if (own_pawns_start >> z_home) & 1:
        own_pawns_start ^= (1 << z_home)
    own_static = (c.BB_RANK_1 if color == c.WHITE else c.BB_RANK_8) ^ (1 << knight_starts[0]) ^ (1 << knight_starts[1])
    own_static |= own_pawns_start
    
    # Squares that our pawns/rooks will move INTO
    dest_squares = 0
    for pf, pt in pawn_steps_before:
        dest_squares |= (1 << pt)
        if abs(pt - pf) == 16:
            dest_squares |= (1 << ((pf + pt) // 2))
    for rf, rt in rook_moves:
        dest_squares |= (1 << rt)
        
    moves = []
    cur_k = list(knight_starts)
    occ = own_static | other_reserved_mask
    
    # Step 1: If either knight is on dest_squares, hop it out to a safe vacant square not in dest_squares
    for i in (0, 1):
        if (dest_squares >> cur_k[i]) & 1:
            other_k = cur_k[1 - i]
            # Try 1-hop first, else 2-hop
            check_mask = c.BB_KNIGHT_ATTACKS[enemy_king]
            found = None
            for nxt in KNIGHT_NEIGH[cur_k[i]]:
                if nxt != other_k and not ((occ | dest_squares) & (1 << nxt)) and not ((check_mask >> nxt) & 1):
                    found = [(cur_k[i], nxt)]
                    break
            if found is None:
                # BFS to any square outside dest_squares
                q = deque([(cur_k[i], [])])
                seen = {cur_k[i]}
                while q:
                    sq, p = q.popleft()
                    for nxt in KNIGHT_NEIGH[sq]:
                        if nxt in seen or nxt == other_k or ((occ >> nxt) & 1) or ((check_mask >> nxt) & 1):
                            continue
                        np = p + [(sq, nxt)]
                        if not ((dest_squares >> nxt) & 1):
                            found = np
                            break
                        seen.add(nxt)
                        q.append((nxt, np))
                    if found: break
            if found is None:
                return None
            moves.extend(found)
            cur_k[i] = found[-1][1]
            
    # Step 2: Execute pawn steps (before rook moves, so rook can move to a2/h2/a7/h7!)
    for pf, pt in pawn_steps_before:
        if (occ & (1 << pt)) or (pt in cur_k):
            return None
        if abs(pt - pf) == 16:
            mid = (pf + pt) // 2
            if (occ & (1 << mid)) or (mid in cur_k):
                return None
        moves.append((pf, pt))
        occ ^= (1 << pf) | (1 << pt)
        
    # Step 3: Execute rook moves
    for rf, rt in rook_moves:
        if (occ & (1 << rt)) or (rt in cur_k):
            return None
        moves.append((rf, rt))
        occ ^= (1 << rf) | (1 << rt)
        
    # Step 4: Route knights from cur_k to knight_goals
    kpath = route_two_knights(cur_k[0], cur_k[1], knight_goals[0], knight_goals[1], occ, enemy_king, final_check_ok=final_check_ok)
    if kpath is None:
        return None
    moves.extend(kpath)
    return moves

def replay_check(z_home, s_turn, uci_seq, target):
    """Verify uci_seq starting from removed[z_home] with turn s_turn reaches exact target."""
    b = c.Board()
    b.remove_piece_at(z_home)
    b.turn = s_turn
    for u in uci_seq:
        m = c.Move.from_uci(u)
        if not b.is_legal(m):
            return None
        b.push(m)
    if (b.board_fen() == target.board_fen() and b.turn == target.turn
            and (b.castling_rights & target.castling_rights) == target.castling_rights
            and not b.has_legal_en_passant()):
        return b.halfmove_clock
    return None

def interleave_and_verify(z_home, w_moves, b_moves, tail_moves, target, end_turn):
    """
    Interleave w_moves (White) and b_moves (Black), padding the shorter side with
    2-ply reversible knight hops at the start (before moves) or any safe point,
    followed by tail_moves (alternating!).
    Returns (s_turn, uci_seq, halfmove_clock) or None.
    """
    # tail_moves starts with color `tail_first_color`:
    # If tail_moves is non-empty, its last move ends with `end_turn`, so
    # tail_first_color = end_turn if len(tail_moves)%2 == 0 else (not end_turn).
    # Wait: if tail_moves is [B_move], len=1, end_turn=True -> tail_first_color = False (Black)!
    # Right before tail_moves, it must be tail_first_color's turn!
    # So the last move of the interleaved prefix must be by (not tail_first_color)!
    tail_first = (end_turn if len(tail_moves) % 2 == 0 else not end_turn)
    
    # Suppose interleaved prefix has W White moves and B Black moves, ending with (not tail_first) moving last:
    # - If tail_first == False (Black moves first in tail, so White moves last in prefix):
    #   Need W == B (Black starts prefix) OR W == B + 1 (White starts prefix).
    # - If tail_first == True (White moves first in tail, so Black moves last in prefix):
    #   Need B == W (White starts prefix) OR B == W + 1 (Black starts prefix).
    
    # Try padding at the VERY START (using home knights b1-a3-b1 or g1-h3-g1 / b8-a6-b8 or g8-h6-g8)!
    # Check which home knight hops are valid at start:
    # From starting board minus z_home:
    # White can always do (1, 16) b1a3/a3b1 or (6, 23) g1h3/h3g1 or (1, 18) b1c3/c3b1!
    # Black can always do (57, 40) b8a6/a6b8 or (62, 47) g8h6/h6g8 or (57, 42) b8c6/c6b8!
    # Even better: avoid colliding with the first move or repeating 5 times by alternating 2 hops if needed!
    w_pad_opts = [[(1, 16), (16, 1)], [(1, 18), (18, 1)], [(6, 23), (23, 6)], [(6, 21), (21, 6)]]
    b_pad_opts = [[(57, 40), (40, 57)], [(57, 42), (42, 57)], [(62, 47), (47, 62)], [(62, 45), (45, 62)]]
    
    wm = list(w_moves)
    bm = list(b_moves)
    
    if tail_first == False: # Need W - B in {0, 1}
        idx = 0
        while len(wm) < len(bm):
            wm = w_pad_opts[idx % len(w_pad_opts)] + wm
            idx += 1
        idx = 0
        while len(wm) > len(bm) + 1:
            bm = b_pad_opts[idx % len(b_pad_opts)] + bm
            idx += 1
        s_turn = (len(wm) == len(bm) + 1)
    else: # tail_first == True, need B - W in {0, 1}
        idx = 0
        while len(bm) < len(wm):
            bm = b_pad_opts[idx % len(b_pad_opts)] + bm
            idx += 1
        idx = 0
        while len(bm) > len(wm) + 1:
            wm = w_pad_opts[idx % len(w_pad_opts)] + wm
            idx += 1
        s_turn = (len(bm) == len(wm))
        
    seq = []
    wi, bi = 0, 0
    turn = s_turn
    while wi < len(wm) or bi < len(bm):
        if turn:
            seq.append(c.Move(*wm[wi]).uci()); wi += 1
        else:
            seq.append(c.Move(*bm[bi]).uci()); bi += 1
        turn = not turn
    assert turn == tail_first
    for f, t in tail_moves:
        seq.append(c.Move(f, t).uci())
    clk = replay_check(z_home, s_turn, seq, target)
    if clk is not None:
        return s_turn, seq, clk
    return None

def get_pawn_steps(target, color, z_home, skip_x=None):
    """Extract straight pawn pushes for `color` from home rank (excluding z_home and skip_x)."""
    home_rank = 1 if color == c.WHITE else 6
    pawns = target.pawns & target.occupied_co[color]
    steps = []
    for f in range(8):
        hsq = home_rank * 8 + f
        if hsq == z_home or hsq == skip_x:
            continue
        if (pawns >> hsq) & 1:
            continue
        # Find where this file's pawn of `color` went!
        file_pawns = list(c.scan_forward(pawns & c.BB_FILES[f]))
        # Exclude y if it's the displaced Upper pawn!
        if color == c.BLACK and skip_x is not None:
            # Wait: skip_x is X, displaced pawn is on Y (rank 5) while original Y pawn is on rank 6 (or stepped?)
            # Actually original Y pawn never moved! Only file Y has 2 Black pawns (Y6 and Y7), both on Y!
            # Since hsq == Y7 IS occupied by Black pawn, we wouldn't be here unless Y7 stepped (impossible!).
            pass
        assert len(file_pawns) == 1, f"Unexpected file pawns on file {f}: {file_pawns} {target.fen()}"
        dst = file_pawns[0]
        # Can be single step (abs==8) or double step (abs==16)
        steps.append((hsq, dst))
    return steps

def solve_one_target(args):
    """Construct an explicit legal move sequence from removed[z_home] to target."""
    fen, turn, rights, z_home, x, y, d = args
    target = c.Board(fen + (' w' if turn else ' b') + ' - - 0 1')
    target.castling_rights = rights
    
    u_knights = list(c.scan_forward(target.knights & target.occupied_co[c.BLACK]))
    v_knights = list(c.scan_forward(target.knights & target.occupied_co[c.WHITE]))
    assert len(u_knights) == 2 and len(v_knights) == 1
    v_sq = v_knights[0]
    
    w_pawns = get_pawn_steps(target, c.WHITE, z_home)
    b_pawns = get_pawn_steps(target, c.BLACK, z_home, skip_x=x)
    
    # Occupied mask of the OTHER side's pieces (conservative: union of start & end non-knight squares)
    # Compute exact start & end non-knight masks for White and Black
    w_start_nk = (c.BB_RANK_1 ^ (1 << 1) ^ (1 << 6)) | (c.BB_RANK_2 & ~(1 << z_home))
    w_end_nk = (target.occupied_co[c.WHITE] & ~target.knights)
    b_start_nk = (c.BB_RANK_8 ^ (1 << 57) ^ (1 << 62)) | (c.BB_RANK_7 & ~(1 << z_home))
    b_end_nk = (target.occupied_co[c.BLACK] & ~target.knights) | (1 << x) # X holds pawn before XxY
    
    # STRATEGY 1 (when target.turn == True and no knight on X and target not in check? Wait: target CAN be in check!):
    # Play X x Y as the VERY LAST MOVE! (Gives halfmove_clock == 0!!)
    if target.turn == True and not target.piece_at(x):
        # Before X x Y: White knights at {v_sq, y}, Black knights at u_knights!
        # Check if target is in check from one of u_knights? Wait: if target.is_check(), X x Y can't give check
        # to White king on e1, so a Black knight must ALREADY be giving check -> illegal before White's last move!
        # So Strategy 1 only works when `not target.is_check()`!
        if not target.is_check():
            w_res = b_start_nk | b_end_nk | (1 << u_knights[0]) | (1 << u_knights[1])
            # Wait: u_knights shouldn't block White's path unless needed; actually White moves first or interleaved!
            # Better: try both orderings of static reservation:
            # Since we interleave W and B, keep W knights out of B's non-knight squares & u_knights, and vice versa!
            for extra_avoid in (
                (b_start_nk | b_end_nk | (1 << u_knights[0]) | (1 << u_knights[1]),
                 w_start_nk | w_end_nk | (1 << v_sq) | (1 << y)),
                (b_start_nk | b_end_nk, w_start_nk | w_end_nk | (1 << v_sq) | (1 << y)),
                (b_start_nk | b_end_nk | (1 << u_knights[0]) | (1 << u_knights[1]), w_start_nk | w_end_nk),
                (b_start_nk | b_end_nk, w_start_nk | w_end_nk),
            ):
                b_for_w, w_for_b = extra_avoid
                # White's knights go to {v_sq, y}, so don't forbid y in b_for_w!
                b_for_w = b_for_w & ~(1 << y) & ~(1 << v_sq)
                w_for_b = w_for_b & ~(1 << u_knights[0]) & ~(1 << u_knights[1])
                wm = build_side_moves(c.WHITE, target, z_home, x, y, (0, 7), w_pawns, (1, 6), (v_sq, y), b_for_w)
                if wm is None: continue
                bm = build_side_moves(c.BLACK, target, z_home, x, y, (56, 63), b_pawns, (57, 62), u_knights, w_for_b)
                if bm is None: continue
                res = interleave_and_verify(z_home, wm, bm, [(x, y)], target, True)
                if res is not None:
                    return ('strat1_XxY_last', res)
                    
    # STRATEGY 2 (when target.turn == True AND target IS in check, OR a Black knight sits on X!):
    # Play X x Y BEFORE the final Black knight move (u_last_prev -> u_last)!
    # Tail = [(x, y), (w_wait_from, w_wait_to), (u_prev, u_last)]? No, 3 plies: Black(XxY), White(last move), Black(u_prev->u_last)!
    if target.turn == True:
        # Pick which Black knight moves last (if one is giving check or on X, MUST be that one!)
        chk_knights = [sq for sq in u_knights if (c.BB_KNIGHT_ATTACKS[c.E1] >> sq) & 1]
        x_knights = [sq for sq in u_knights if sq == x]
        cand_last_u = chk_knights if chk_knights else (x_knights if x_knights else u_knights)
        # Try 1-ply tail (u_prev -> u_last) after X x Y is already done inside prefix?
        # Even cleaner: 3-ply tail: Black (x, y), White (v_prev, v_sq) [or White pawn step!], Black (u_prev, u_last)!
        for u_last in cand_last_u:
            u_other = u_knights[0] if u_knights[1] == u_last else u_knights[1]
            # Wait: what if White knight is on X? Handle in Strategy 3!
            if v_sq == x: continue
            if u_other == x: continue
            for u_prev in KNIGHT_NEIGH[u_last]:
                if u_prev in (u_other, v_sq, y, x) or ((w_end_nk | b_end_nk) & (1 << u_prev)):
                    continue
                if (c.BB_KNIGHT_ATTACKS[c.E1] >> u_prev) & 1:
                    continue
                # Option 2a: White's move in tail is a White pawn push (from w_pawns)!
                # Wait: if w_pawns is non-empty, use a White pawn push as White's move in tail!
                w_tail_opts = []
                for pf, pt in w_pawns:
                    w_tail_opts.append(('pawn', (pf, pt), [p for p in w_pawns if p != (pf, pt)], v_sq))
                # Option 2b: White's move in tail is a knight jump v_prev -> v_sq!
                for v_prev in KNIGHT_NEIGH[v_sq]:
                    if v_prev in (u_other, u_prev, y, x) or ((w_end_nk | b_end_nk) & (1 << v_prev)):
                        continue
                    if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1:
                        continue
                    w_tail_opts.append(('knight', (v_prev, v_sq), w_pawns, v_prev))
                for kind, w_mv, wp_pre, v_goal in w_tail_opts:
                    b_for_w = (b_start_nk | b_end_nk) & ~(1 << y) & ~(1 << v_goal)
                    w_for_b = (w_start_nk | w_end_nk) & ~(1 << u_other) & ~(1 << u_prev)
                    wm = build_side_moves(c.WHITE, target, z_home, x, y, (0, 7), wp_pre, (1, 6), (v_goal, y), b_for_w)
                    if wm is None: continue
                    bm = build_side_moves(c.BLACK, target, z_home, x, y, (56, 63), b_pawns, (57, 62), (u_other, u_prev), w_for_b)
                    if bm is None: continue
                    res = interleave_and_verify(z_home, wm, bm, [(x, y), w_mv, (u_prev, u_last)], target, True)
                    if res is not None:
                        return (f'strat2_{kind}', res)
                        
    # STRATEGY 3 (when target.turn == True AND White knight sits on X!):
    # Tail = [(x, y), (v_prev, x), (u_prev, u_last)] (Wait: 3 plies -> ends with White to move!)
    if target.turn == True and v_sq == x:
        for v_prev in KNIGHT_NEIGH[x]:
            if v_prev in (u_knights[0], u_knights[1], y) or ((w_end_nk | b_end_nk) & (1 << v_prev)):
                continue
            if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1:
                continue
            for u_last in u_knights:
                u_other = u_knights[0] if u_knights[1] == u_last else u_knights[1]
                for u_prev in KNIGHT_NEIGH[u_last]:
                    if u_prev in (u_other, v_prev, y, x) or ((w_end_nk | b_end_nk) & (1 << u_prev)):
                        continue
                    if (c.BB_KNIGHT_ATTACKS[c.E1] >> u_prev) & 1:
                        continue
                    b_for_w = (b_start_nk | b_end_nk) & ~(1 << y) & ~(1 << v_prev)
                    w_for_b = (w_start_nk | w_end_nk) & ~(1 << u_other) & ~(1 << u_prev)
                    wm = build_side_moves(c.WHITE, target, z_home, x, y, (0, 7), w_pawns, (1, 6), (v_prev, y), b_for_w)
                    if wm is None: continue
                    bm = build_side_moves(c.BLACK, target, z_home, x, y, (56, 63), b_pawns, (57, 62), (u_other, u_prev), w_for_b)
                    if bm is None: continue
                    res = interleave_and_verify(z_home, wm, bm, [(x, y), (v_prev, x), (u_prev, u_last)], target, True)
                    if res is not None:
                        return ('strat3_v_on_X', res)
                        
    # STRATEGY 4 (when target.turn == False, i.e., L_N_x_P!):
    # Tail = [(x, y), w_last_move] (2 plies -> Black plays X x Y, White plays w_last_move -> ends with Black to move!)
    if target.turn == False:
        # Option 4a: White's last move is a White pawn push (gives clock = 0!)
        w_tail_opts = []
        if not target.is_check():
            for pf, pt in w_pawns:
                w_tail_opts.append(('pawn', (pf, pt), [p for p in w_pawns if p != (pf, pt)], v_sq))
        # Option 4b: White's last move is v_prev -> v_sq
        for v_prev in KNIGHT_NEIGH[v_sq]:
            if v_prev in (u_knights[0], u_knights[1], y, x) or ((w_end_nk | b_end_nk) & (1 << v_prev)):
                continue
            if (c.BB_KNIGHT_ATTACKS[c.E8] >> v_prev) & 1:
                continue
            w_tail_opts.append(('knight', (v_prev, v_sq), w_pawns, v_prev))
        for kind, w_mv, wp_pre, v_goal in w_tail_opts:
            if not target.piece_at(x) or v_sq == x:
                b_for_w = (b_start_nk | b_end_nk) & ~(1 << y) & ~(1 << v_goal)
                w_for_b = (w_start_nk | w_end_nk) & ~(1 << u_knights[0]) & ~(1 << u_knights[1])
                wm = build_side_moves(c.WHITE, target, z_home, x, y, (0, 7), wp_pre, (1, 6), (v_goal, y), b_for_w)
                if wm is None: continue
                bm = build_side_moves(c.BLACK, target, z_home, x, y, (56, 63), b_pawns, (57, 62), u_knights, w_for_b)
                if bm is None: continue
                res = interleave_and_verify(z_home, wm, bm, [(x, y), w_mv], target, False)
                if res is not None:
                    return (f'strat4_{kind}', res)

    return ('FAIL', args)

def main():
    t0 = time.time()
    rem = load_removed()
    print(f"Loaded and verified {len(rem)} remove sequences in {time.time()-t0:.2f}s")
    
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
                        
    print(f"Collected {len(tasks_nonstat)} distinct non-stationary and {len(tasks_stat)} distinct stationary targets in {time.time()-t0:.2f}s")
    
    # Solve non-stationary first in parallel!
    with ProcessPoolExecutor(max_workers=12) as pool:
        results = list(pool.map(solve_one_target, tasks_nonstat.values(), chunksize=64))
        
    st = Counter()
    clks = Counter()
    fails = []
    for tag_res, payload in results:
        st[tag_res] += 1
        if tag_res == 'FAIL':
            fails.append(payload)
        else:
            clks[payload[2]] += 1
    print(f"NON-STATIONARY ({len(tasks_nonstat)}) solved in {time.time()-t0:.2f}s: {st}")
    print(f"Halfmove clocks: {clks}")
    print(f"Fails: {len(fails)}")
    for f in fails[:20]:
        print("  FAIL:", f)

if __name__ == '__main__':
    main()
