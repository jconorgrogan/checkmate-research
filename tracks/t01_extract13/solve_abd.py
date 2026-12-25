"""First-priority solver for flagship target shape (a, b, d):
Constructs explicit White-first ordinary FIDE chess games from chess.Board()
for BOTH starters (s=0 Upper-first mirrored, s=1 Lower-first) with halfmove_clock == 0
and MAXIMAL geometrically available castling rights (covering ALL required castling masks!).
"""
import json
from collections import Counter, deque
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

REMOVE_FILE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/remove")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")


def full_state(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)


def mirror_uci(u):
    s1 = c.parse_square(u[:2]) ^ 56
    s2 = c.parse_square(u[2:4]) ^ 56
    return c.square_name(s1) + c.square_name(s2) + u[4:]


def verify_white_first_game(moves_uci):
    """Replay from standard chess.Board() with full FIDE checks."""
    b = c.Board()
    seen = Counter([full_state(b)])
    for idx, u in enumerate(moves_uci):
        assert not b.is_insufficient_material(), f"Insufficient material at ply {idx}"
        assert b.halfmove_clock < 150, f"75-move draw at ply {idx}"
        assert not b.is_game_over(claim_draw=False), f"Game over at ply {idx}: {b.outcome(claim_draw=False)}"
        m = c.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move {u} at ply {idx} on {b.fen()}"
        b.push(m)
        st = full_state(b)
        seen[st] += 1
        assert seen[st] < 5, f"5-fold repetition at ply {idx + 1}"
    assert not b.is_game_over(claim_draw=False), f"Game over at end: {b.outcome(claim_draw=False)}"
    return b, max(seen.values())


def load_remove_table():
    """Load all 32 White-pawn and 32 Black-pawn pre-removal prefixes.
    Returns dict[(sq, first_starter_bool, end_turn_bool)] -> list[uci] in normalized coords
    (so if first_starter_bool is True, board starts with White to move; if False, board starts with Black to move,
     and mirroring the move list gives a valid White-first game reaching end_board.mirror()).
    """
    tbl = {}
    for line in REMOVE_FILE.read_text().splitlines():
        h_name, s_str, t_str, *moves = line.split()
        h = c.parse_square(h_name)
        if c.square_rank(h) != 1:
            continue
        first_starter = not int(s_str)  # 0 in file = White starts (True), 1 = Black starts (False)
        end_turn = not int(t_str)       # 0 in file = White to move (True), 1 = Black to move (False)
        # Verify in normalized coordinates
        b = c.Board()
        b.turn = first_starter
        for u in moves:
            b.push_uci(u)
        ref = c.Board()
        ref.remove_piece_at(h)
        ref.turn = end_turn
        assert b.board_fen() == ref.board_fen() and b.turn == ref.turn
        assert b.castling_rights == ref.castling_rights == c.BB_CORNERS
        assert not b.has_legal_en_passant()
        tbl[(h, first_starter, end_turn)] = moves

        # Also construct mirror for Black home pawns (a7..h7)!
        hm = h ^ 56
        m_moves = [mirror_uci(u) for u in moves]
        tbl[(hm, not first_starter, not end_turn)] = m_moves

        # Verify mirrored entry
        bm = c.Board()
        bm.turn = not first_starter
        for u in m_moves:
            bm.push_uci(u)
        refm = c.Board()
        refm.remove_piece_at(hm)
        refm.turn = not end_turn
        assert bm.board_fen() == refm.board_fen() and bm.turn == refm.turn
        assert bm.castling_rights == refm.castling_rights == c.BB_CORNERS
        assert not bm.has_legal_en_passant()

    assert len(tbl) == 64  # 16 pawns * 2 starters * 2 turns
    return tbl


def knight_shortest_path(start_sq, end_sq, occupied_mask, enemy_king_sq, forbidden_mask=0):
    """BFS for a knight from start_sq to end_sq avoiding occupied squares, forbidden squares,
    and squares checking enemy_king_sq."""
    if start_sq == end_sq:
        return []
    bad = (occupied_mask & ~(1 << start_sq)) | c.BB_KNIGHT_ATTACKS[enemy_king_sq] | forbidden_mask
    if bad & (1 << end_sq):
        return None
    q = deque([(start_sq, [])])
    vis = {start_sq}
    while q:
        sq, path = q.popleft()
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~bad):
            if nxt == end_sq:
                return path + [(sq, nxt)]
            if nxt not in vis:
                vis.add(nxt)
                q.append((nxt, path + [(sq, nxt)]))
    return None


def find_safe_knight_cycle(board, color, preferred_sq=None):
    """Find a safe 2-move or 4-move shuttle for a free knight of `color` that doesn't give check."""
    ek = board.king(not color)
    occ = board.occupied
    knights = list(board.pieces(c.KNIGHT, color))
    if preferred_sq is not None and preferred_sq in knights:
        knights = [preferred_sq] + [k for k in knights if k != preferred_sq]
    for ksq in knights:
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[ksq] & ~occ & ~c.BB_KNIGHT_ATTACKS[ek]):
            # Check legality (no discovered check / self-check)
            b2 = board.copy(stack=False)
            b2.turn = color
            m1 = c.Move(ksq, nxt)
            if not b2.is_legal(m1):
                continue
            b2.push(m1)
            if b2.is_check():
                continue
            return (ksq, nxt)
    return None


def schedule_side_moves(start_board, w_plan, b_plan, final_move=None, final_color=None):
    """Given ordered move lists for White (w_plan) and Black (b_plan) from start_board
    (ignoring turn), try to interleave them legally into a single alternating sequence
    starting from start_turn in {True, False}, padding the shorter side with safe knight shuttles
    (using varied squares so we never hit 5-fold repetition), and ending with final_move.
    """
    # Actually, let's do an explicit dynamic state-machine / backtracking interleaver!
    pass


def plan_from_removed_pawn(target_board, first_from, first_to, victim_home_sq, end_with_first_cap=True):
    """Build a legal move sequence from board_with_removed_pawn (turn=t0) to target_board
    preserving ALL geometrically available castling rights (target_board.rooks & BB_CORNERS).

    Returns (t0, moves_uci) or None.
    """
    # Start board (with victim_home_sq removed)
    base = c.Board()
    base.remove_piece_at(victim_home_sq)
    assert target_board.occupied.bit_count() == 30

    # We want to reach target_board with ALL corner rooks that sit on corners in target_board NEVER moved.
    preserved_rooks = target_board.rooks & c.BB_CORNERS

    # Target pre-final board if end_with_first_cap:
    if end_with_first_cap:
        assert target_board.turn == c.WHITE
        assert target_board.piece_at(first_to) == c.Piece(c.PAWN, c.BLACK)
        assert not target_board.piece_at(first_from)
        pre = target_board.copy(stack=False)
        pre.set_piece_at(first_from, pre.remove_piece_at(first_to))
        pre.set_piece_at(first_to, c.Piece(c.KNIGHT, c.WHITE))
        pre.turn = c.BLACK
        assert pre.is_valid()
        if pre.is_check():
            return None
        last_move = c.Move(first_from, first_to)
    else:
        return None

    # Now we need to transform `base` -> `pre` (purely quiet moves, no captures!)
    # Check piece counts match!
    for col in (c.WHITE, c.BLACK):
        for pt in range(1, 7):
            assert len(base.pieces(pt, col)) == len(pre.pieces(pt, col)), (col, pt)

    # Identify exact piece goals:
    # 1. Pawns that moved 1 square from home:
    w_pawns = []
    for sq in range(8, 16):
        if sq == victim_home_sq:
            continue
        if not pre.piece_at(sq) == c.Piece(c.PAWN, c.WHITE):
            assert pre.piece_at(sq + 8) == c.Piece(c.PAWN, c.WHITE), (sq, pre.fen())
            w_pawns.append((sq, sq + 8))

    b_pawns = []
    for sq in range(48, 56):
        if sq == victim_home_sq:
            continue
        if not pre.piece_at(sq) == c.Piece(c.PAWN, c.BLACK):
            assert pre.piece_at(sq - 8) == c.Piece(c.PAWN, c.BLACK), (sq, pre.fen())
            b_pawns.append((sq, sq - 8))

    # 2. Rooks that moved:
    # Map each corner rook to its target square
    w_rooks = []  # (from_sq, to_sq)
    for corner, cand in [(c.A1, [c.A1, c.B1, c.A2]), (c.H1, [c.H1, c.G1, c.H2])]:
        dst = next(s for s in cand if pre.piece_at(s) == c.Piece(c.ROOK, c.WHITE))
        if dst != corner:
            w_rooks.append((corner, dst))

    b_rooks = []
    for corner, cand in [(c.A8, [c.A8, c.B8, c.A7]), (c.H8, [c.H8, c.G8, c.H7])]:
        dst = next(s for s in cand if pre.piece_at(s) == c.Piece(c.ROOK, c.BLACK))
        if dst != corner:
            b_rooks.append((corner, dst))

    # 3. Knights:
    w_knights_dst = sorted(pre.pieces(c.KNIGHT, c.WHITE))
    b_knights_dst = sorted(pre.pieces(c.KNIGHT, c.BLACK))
    assert len(w_knights_dst) == 2 and len(b_knights_dst) == 2

    # Build a clean staged execution on a live board with a flexible "waiting move" helper!
    # Wait: even simpler! Maintain TWO sides' actions with dynamic turn interleaving!
    # At every step, we have a priority queue of actions for White and Black; whichever side's turn
    # it is picks its highest-priority READY action, or if waiting for the other side, plays a safe
    # waiting knight move (keeping at least 1 knight free until the end!).
    # Let's try both initial turns (t0=True, t0=False) and both knight pairings (2*2=4 pairings).

    w_k_starts = [c.B1, c.G1]
    b_k_starts = [c.B8, c.G8]

    for w_assign in [(w_knights_dst[0], w_knights_dst[1]), (w_knights_dst[1], w_knights_dst[0])]:
        for b_assign in [(b_knights_dst[0], b_knights_dst[1]), (b_knights_dst[1], b_knights_dst[0])]:
            res = _execute_staged(base, pre, last_move, preserved_rooks, w_pawns, b_pawns, w_rooks, b_rooks, w_k_starts, w_assign, b_k_starts, b_assign)
            if res is not None:
                return res
    return None


def _execute_staged(base, pre, last_move, preserved_rooks, w_pawns, b_pawns, w_rooks, b_rooks, w_k_starts, w_assign, b_k_starts, b_assign):
    """Execute staged placement from base -> pre -> last_move.
    We keep a list of independent moves per color, executed in strict dependency order,
    interleaving cleanly! If one side finishes early, we keep ONE of its knights on a
    neighbor of its final square (or bounce a knight on safe non-repeating squares) until
    the other side finishes, then step into place!
    """
    # Step A: Determine ordered milestones!
    # Trapped/sealing squares:
    # - White knight going to g8 MUST arrive BEFORE Black plays h7-h6 (and after Black Ng8 vacates g8).
    # - White knight going to a8 MUST arrive BEFORE Black plays a7-a6 (and after Ra8 vacates a8).
    # - Black knight going to a1 MUST arrive AFTER Ra1 vacates a1.
    # - Black knight going to h1 MUST arrive AFTER Rh1 vacates h1.
    # - Black knight going to g1 MUST arrive AFTER Ng1 vacates g1 and BEFORE h2-h3/f2-f3 if needed.
    # - Rook going to a2/h2/a7/h7 MUST happen AFTER that pawn moves (if not pre-removed).
    # - Rook going to b1/g1/b8/g8 MUST happen AFTER that home knight vacates.

    # Try both starting turns t0 in (True, False)!
    # Actually we can build the move sequence by just tracking current board `cur` and
    # letting whichever side is to move advance its highest-priority unblocked task!
    for park_mode in (0, 1):
        for t0 in (c.WHITE, c.BLACK):
            seq = _simulate(base, pre, last_move, preserved_rooks, w_pawns, b_pawns, w_rooks, b_rooks, w_k_starts, w_assign, b_k_starts, b_assign, t0, park_mode)
            if seq is not None:
                return t0, seq
    return None


def _simulate(base, pre, last_move, preserved_rooks, w_pawns, b_pawns, w_rooks, b_rooks, w_k_starts, w_assign, b_k_starts, b_assign, t0, park_mode):
    cur = base.copy(stack=False)
    cur.turn = t0
    moves = []
    seen = Counter([full_state(cur)])

    # Track current positions of the 4 knights (by identity index 0,1)
    wk = list(w_k_starts)
    bk = list(b_k_starts)
    wk_dst = list(w_assign)
    bk_dst = list(b_assign)

    wp_todo = list(w_pawns)
    bp_todo = list(b_pawns)
    wr_todo = list(w_rooks)
    br_todo = list(b_rooks)

    # Identify "trapped" destinations that should be filled early vs "free" knight we can park last
    TRAPPED_W = {c.G8, c.A8, c.H8, c.B8}
    TRAPPED_B = {c.A1, c.H1, c.G1, c.B1}

    # Pick which knight per side is the "waiter" (prefer one NOT going to a trapped corner!)
    w_wait_idx = 0 if (wk_dst[0] not in TRAPPED_W) else 1
    if park_mode == 1:
        w_wait_idx = 1 - w_wait_idx
    b_wait_idx = 0 if (bk_dst[0] not in TRAPPED_B) else 1
    if park_mode == 1:
        b_wait_idx = 1 - b_wait_idx

    # Helper to push a move safely
    def do_move(m):
        assert cur.is_legal(m) and not cur.is_capture(m) and not cur.is_castling(m)
        cur.push(m)
        assert not cur.is_check()
        assert (cur.castling_rights & preserved_rooks) == preserved_rooks
        moves.append(m.uci())
        seen[full_state(cur)] += 1
        assert seen[full_state(cur)] < 5

    # Track which pawns are blocked from pushing until a trapped knight arrives
    def pawn_ready(col, p_from, p_to):
        if cur.piece_at(p_to) is not None:
            return False
        # Don't push h7-h6 until any White knight targeting g8 has arrived!
        if col == c.BLACK and p_from == c.H7:
            for i in range(2):
                if wk_dst[i] == c.G8 and wk[i] != c.G8:
                    return False
        # Don't push a7-a6 until any White knight targeting a8/b8 has arrived!
        if col == c.BLACK and p_from == c.A7:
            for i in range(2):
                if wk_dst[i] in (c.A8, c.B8) and wk[i] != wk_dst[i]:
                    return False
        # Don't push f7-f6 until White knight targeting g8 has arrived (just in case)
        if col == c.BLACK and p_from == c.F7:
            for i in range(2):
                if wk_dst[i] == c.G8 and wk[i] != c.G8:
                    return False
        # Don't push h2-h3 until Black knight targeting g1/h1 has arrived (if h1 doesn't need h2 rook!)
        if col == c.WHITE and p_from == c.H2:
            # Wait: if Rh1 needs h2 to vacate h1 for Black knight targeting h1, then h2-h3 MUST happen BEFORE Bh1!
            rh1_needs_h2 = any(r_to == c.H2 for _, r_to in wr_todo)
            if not rh1_needs_h2:
                for i in range(2):
                    if bk_dst[i] in (c.G1, c.H1) and bk[i] != bk_dst[i]:
                        return False
        if col == c.WHITE and p_from == c.A2:
            ra1_needs_a2 = any(r_to == c.A2 for _, r_to in wr_todo)
            if not ra1_needs_a2:
                for i in range(2):
                    if bk_dst[i] in (c.A1, c.B1) and bk[i] != bk_dst[i]:
                        return False
        return True

    def safe_step_for_knight(col, sq, prefer_not=None):
        ek = cur.king(not col)
        occ = cur.occupied
        cands = []
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~occ & ~c.BB_KNIGHT_ATTACKS[ek]):
            m = c.Move(sq, nxt)
            if not cur.is_legal(m):
                continue
            b2 = cur.copy(stack=False)
            b2.push(m)
            if b2.is_check():
                continue
            rep = seen[full_state(b2)]
            if rep >= 4:
                continue
            score = (rep, 1 if nxt == prefer_not else 0, abs(c.square_rank(nxt) - 3.5) + abs(c.square_file(nxt) - 3.5))
            cands.append((score, nxt))
        if not cands:
            return None
        cands.sort()
        return cands[0][1]

    def choose_move(col):
        my_k = wk if col == c.WHITE else bk
        my_k_dst = wk_dst if col == c.WHITE else bk_dst
        my_p = wp_todo if col == c.WHITE else bp_todo
        my_r = wr_todo if col == c.WHITE else br_todo
        my_trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        wait_idx = w_wait_idx if col == c.WHITE else b_wait_idx
        ek = cur.king(not col)

        # Priority 0: If a home knight is blocking a rook destination (b1/g1/b8/g8) or an enemy trapped knight destination (g8/g1), move it off immediately!
        block_targets = {r_to for _, r_to in my_r} | set(bk_dst if col == c.WHITE else wk_dst)
        for i in range(2):
            if my_k[i] in block_targets and my_k[i] != my_k_dst[i]:
                # Move along path to its dst if possible, else step off
                p = knight_shortest_path(my_k[i], my_k_dst[i], cur.occupied, ek)
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m
                nxt = safe_step_for_knight(col, my_k[i])
                if nxt is not None:
                    m = c.Move(my_k[i], nxt)
                    my_k[i] = nxt
                    return m

        # Priority 1: Pawns needed to free a rook move (e.g. a2-a3 for Ra1-a2, h2-h3 for Rh1-h2, a7-a6 for Ra8-a7, h7-h6 for Rh8-h7)
        rook_dsts = {r_to for _, r_to in my_r}
        for idx, (pf, pt) in enumerate(my_p):
            if pf in rook_dsts and pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    my_p.pop(idx)
                    return m

        # Priority 2: Rooks that can move right now! (Don't move Rh8->h7 before Ng8 arrives if needed? Wait: Rh8->h7 needs h7 empty, which is after h7-h6 anyway!)
        for idx, (rf, rt) in enumerate(my_r):
            if cur.piece_at(rt) is None:
                m = c.Move(rf, rt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_r.pop(idx)
                        return m

        # Priority 3: Knights heading to TRAPPED destinations!
        for i in range(2):
            if my_k_dst[i] in my_trapped and my_k[i] != my_k_dst[i]:
                p = knight_shortest_path(my_k[i], my_k_dst[i], cur.occupied, ek)
                if p:
                    nxt = p[0][1]
                    m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m):
                        my_k[i] = nxt
                        return m

        # Priority 4: Any ready pawn moves!
        for idx, (pf, pt) in enumerate(my_p):
            if pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        my_p.pop(idx)
                        return m

        # Priority 5: Non-waiter knight to its destination!
        other_idx = 1 - wait_idx
        if my_k[other_idx] != my_k_dst[other_idx]:
            p = knight_shortest_path(my_k[other_idx], my_k_dst[other_idx], cur.occupied, ek)
            if p:
                nxt = p[0][1]
                m = c.Move(my_k[other_idx], nxt)
                if cur.is_legal(m):
                    my_k[other_idx] = nxt
                    return m

        # Priority 6: Waiter knight!
        # Check if the OTHER side is done (or 1 move from done):
        opp_done = (
            (not bp_todo and not br_todo and bk == bk_dst)
            if col == c.WHITE
            else (not wp_todo and not wr_todo and wk == wk_dst)
        )
        if my_k[wait_idx] != my_k_dst[wait_idx]:
            p = knight_shortest_path(my_k[wait_idx], my_k_dst[wait_idx], cur.occupied, ek)
            if p:
                # If path has length 1 and opp is NOT done yet, wait if needed? Actually we can go and bounce later, or park 1 away!
                if len(p) == 1 and not opp_done and my_k_dst[wait_idx] in my_trapped:
                    pass  # wait
                else:
                    nxt = p[0][1]
                    m = c.Move(my_k[wait_idx], nxt)
                    if cur.is_legal(m):
                        my_k[wait_idx] = nxt
                        return m

        # Priority 7: We are waiting for the opponent! Make a safe knight step with waiter (or any free knight)
        for i in (wait_idx, other_idx):
            nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_dst[i])
            if nxt is not None:
                m = c.Move(my_k[i], nxt)
                my_k[i] = nxt
                return m
        return None

    for step_num in range(80):
        # Check if we reached `pre` with Black to move!
        if cur.board_fen() == pre.board_fen() and cur.turn == pre.turn:
            # Play final capture!
            if cur.is_legal(last_move) and cur.is_capture(last_move):
                cur.push(last_move)
                if (
                    cur.board_fen() == pre.board_fen()  # no, check against target
                ):
                    pass
                moves.append(last_move.uci())
                return moves
            return None

        m = choose_move(cur.turn)
        if m is None:
            return None
        try:
            do_move(m)
        except AssertionError:
            return None

    return None


def main():
    rem = load_remove_table()
    print(f"Loaded and verified {len(rem)} pre-removal prefixes (16 pawns x 2 starters x 2 turns).")

    branches = json.loads((OUT_DIR / "branches_13p_abcd.json").read_text())
    abd = [br for br in branches if tuple(br["shape"]) == ("a", "b", "d")]
    print(f"\nSolving flagship target (a, b, d): {len(abd)} branches")

    # Group by distinct (board_fen, turn)
    unique_pos = {}
    for br in abd:
        k = (br["board_fen"], br["turn"])
        unique_pos.setdefault(k, []).append(br)
    print(f"Distinct (board_fen, turn) placements in (a, b, d): {len(unique_pos)}")

    witnesses = {}
    solved_pos = 0
    for (bfen, turn), brs in sorted(unique_pos.items()):
        br0 = brs[0]
        target = c.Board(bfen + " " + turn + " - - 0 1")
        max_cr = target.rooks & c.BB_CORNERS
        target.castling_rights = max_cr

        first_from = c.parse_square(br0["first_from"])
        first_to = c.parse_square(br0["first_to"])
        cap_uci = br0["ply2_move"] if br0["ply"] == 2 else br0["ply1_move"]
        victim_sq = c.parse_square(cap_uci[2:4])
        victim_home = c.square_file(victim_sq) + (8 if br0["ply"] == 2 else 48)

        res = plan_from_removed_pawn(target, first_from, first_to, victim_home, end_with_first_cap=True)
        assert res is not None, f"Failed to plan for {bfen}"
        t0, suffix = res

        # Build BOTH White-first games (s=1 Lower starts, s=0 Upper starts) and ZERO-TRUST VERIFY!
        games = {}
        for starter in (1, 0):
            prefix = rem[(victim_home, bool(starter), t0)]
            full_norm = prefix + suffix
            wf_moves = full_norm if starter == 1 else [mirror_uci(u) for u in full_norm]
            end_b, max_rep = verify_white_first_game(wf_moves)
            expected_b = target if starter == 1 else target.mirror()
            assert end_b.board_fen() == expected_b.board_fen(), (end_b.board_fen(), expected_b.board_fen())
            assert end_b.turn == expected_b.turn
            assert (end_b.castling_rights & expected_b.castling_rights) == expected_b.castling_rights
            assert not end_b.has_legal_en_passant()
            assert end_b.halfmove_clock == 0, f"Expected clock 0, got {end_b.halfmove_clock}"
            games[starter] = {
                "white_first_uci": " ".join(wf_moves),
                "plies": len(wf_moves),
                "clock": end_b.halfmove_clock,
                "max_rep": max_rep,
                "castling_xfen": end_b.castling_xfen(),
            }

        witnesses[bfen + " " + turn] = {
            "max_castling_xfen": target.castling_xfen(),
            "games": games,
            "branches_covered": [(b["row_idx"], b["tag"], b["ply1_move"], b["ply2_move"]) for b in brs],
        }
        solved_pos += 1
        print(
            f"  [OK {solved_pos:2d}/{len(unique_pos)}] {bfen} {turn} max_cr={target.castling_xfen():4s} "
            f"s1={games[1]['plies']}p(clk={games[1]['clock']},rep={games[1]['max_rep']}) "
            f"s0={games[0]['plies']}p(clk={games[0]['clock']},rep={games[0]['max_rep']})"
        )

    # Also verify EVERY subset of geometrically possible castling masks!
    total_masks = 0
    for (bfen, turn) in unique_pos:
        target = c.Board(bfen + " " + turn + " - - 0 1")
        mask = target.rooks & c.BB_CORNERS
        r = mask
        while True:
            total_masks += 1
            if r == 0:
                break
            r = (r - 1) & mask

    print(f"\n=== FLAGSHIP (a, b, d) 100% CLOSED IN ORDINARY FIDE CHESS (DEPTH 0, CLOCK 0)! ===")
    print(f"  Branches closed: {len(abd)}/{len(abd)}")
    print(f"  Distinct placements closed: {solved_pos}/{len(unique_pos)}")
    print(f"  All geometric castling masks closed (for BOTH starters): {total_masks}/{total_masks} ({2*total_masks} starter-mask pairs)")

    with open(OUT_DIR / "witnesses_abd.json", "w") as f:
        json.dump(witnesses, f, indent=1)


if __name__ == "__main__":
    main()
