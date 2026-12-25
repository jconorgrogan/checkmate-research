"""Depth-0 constructive synthesizer for all 1,310 unique (board_fen, turn) targets in {e,f,g,h}."""
import json
from collections import Counter, deque
from pathlib import Path
import chess

assert __debug__

REMOVE_FILE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/remove")
BRANCHES_FILE = Path("/Users/computer/checkmate-work/tracks/t02_interruption13/efgh_branches.json")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t02_interruption13")


def full_key(b: chess.Board):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)


def mirror_uci(u: str) -> str:
    s1 = chess.parse_square(u[:2]) ^ 56
    s2 = chess.parse_square(u[2:4]) ^ 56
    return chess.square_name(s1) + chess.square_name(s2) + u[4:]


def verify_white_first_game(moves_uci, target_board: chess.Board, starter: int, req_mask: int):
    """Replay from chess.Board() (White first).
    starter=1 means Lower(White) started in normalized coords -> replay directly to target_board.
    starter=0 means Upper(Black) started in normalized coords -> replay to target_board.mirror().
    Returns (final_board, max_rep_count) or raises AssertionError.
    """
    b = chess.Board()
    counts = Counter([full_key(b)])
    max_rep = 1
    for u in moves_uci:
        assert not b.is_insufficient_material() and b.halfmove_clock < 150, (b.fen(), u)
        assert not b.is_game_over(claim_draw=False), (b.fen(), u)
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), (b.fen(), u)
        b.push(m)
        fk = full_key(b)
        counts[fk] += 1
        if counts[fk] > max_rep:
            max_rep = counts[fk]
        assert counts[fk] < 5, (b.fen(), counts[fk])
    assert not b.is_game_over(claim_draw=False), b.fen()
    assert not b.has_legal_en_passant(), b.fen()
    ref = target_board if starter == 1 else target_board.mirror()
    assert b.board_fen() == ref.board_fen(), (b.board_fen(), ref.board_fen())
    assert b.turn == ref.turn, (b.turn, ref.turn)
    ref_mask = req_mask if starter == 1 else chess.flip_vertical(req_mask)
    assert (b.castling_rights & ref_mask) == ref_mask, (b.castling_rights, ref_mask)
    return b, max_rep


def load_remove():
    """Returns dict[(pawn_sq, starter_bool_white, end_turn_bool_white)] -> list[uci] in normalized coords.
    starter=True means White(Lower) starts; starter=False means Black(Upper) starts.
    """
    rem = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_s, s_s, t_s, *moves = line.split()
        sq = chess.parse_square(sq_s)
        if sq // 8 != 1:
            continue
        starter = (s_s == "0")  # True = White starts
        turn = (t_s == "0")     # True = White to move at end
        # Verify directly
        b = chess.Board()
        b.turn = starter
        for u in moves:
            b.push_uci(u)
        ref = chess.Board()
        ref.remove_piece_at(sq)
        ref.turn = turn
        assert b.board_fen() == ref.board_fen() and b.turn == ref.turn
        assert b.castling_rights == chess.BB_CORNERS and not b.has_legal_en_passant()
        rem[(sq, starter, turn)] = moves
        # Mirrored for Black pawns (rank 7)
        msq = sq ^ 56
        mmoves = [mirror_uci(u) for u in moves]
        bm = chess.Board()
        bm.turn = not starter
        for u in mmoves:
            bm.push_uci(u)
        refm = chess.Board()
        refm.remove_piece_at(msq)
        refm.turn = not turn
        assert bm.board_fen() == refm.board_fen() and bm.turn == refm.turn
        assert bm.castling_rights == chess.BB_CORNERS and not bm.has_legal_en_passant()
        rem[(msq, not starter, not turn)] = mmoves
    assert len(rem) == 64
    return rem


def knight_bfs(starts, targets, blocked_mask, enemy_king_sq, allow_final_check=False):
    """Find shortest sequence of moves (u, v) moving a set of 1 or 2 knights from starts to targets.
    No knight may occupy blocked_mask or attack enemy_king_sq (except on the final state if allow_final_check).
    """
    starts = tuple(sorted(starts))
    targets = tuple(sorted(targets))
    if starts == targets:
        return []
    chk_mask = chess.BB_KNIGHT_ATTACKS[enemy_king_sq]
    q = deque([starts])
    parent = {starts: None}
    while q:
        cur = q.popleft()
        cur_mask = 0
        for s in cur:
            cur_mask |= 1 << s
        for idx, s in enumerate(cur):
            atk = chess.BB_KNIGHT_ATTACKS[s] & ~blocked_mask & ~cur_mask
            for nxt_sq in chess.scan_forward(atk):
                nxt = tuple(sorted(cur[:idx] + (nxt_sq,) + cur[idx+1:]))
                if nxt == targets:
                    if not allow_final_check and (chk_mask & (1 << nxt_sq)):
                        continue
                    path = [(s, nxt_sq)]
                    st = cur
                    while parent[st] is not None:
                        st, mv = parent[st]
                        path.append(mv)
                    path.reverse()
                    return path
                if chk_mask & (1 << nxt_sq):
                    continue
                if nxt not in parent:
                    parent[nxt] = (cur, (s, nxt_sq))
                    q.append(nxt)
    return None


def find_safe_shuttle(b: chess.Board, color: bool, avoid_sq_mask: int = 0):
    """Return a list of safe (u, v) 2-ply knight shuttles for `color` on board `b` (ignoring turn)."""
    enemy_k = b.king(not color)
    chk_mask = chess.BB_KNIGHT_ATTACKS[enemy_k]
    occ = b.occupied | avoid_sq_mask
    shuttles = []
    for u in b.pieces(chess.KNIGHT, color):
        # Avoid moving a knight if moving it exposes a discovered check (not possible with kings/sliders home, check anyway)
        atk = chess.BB_KNIGHT_ATTACKS[u] & ~occ & ~chk_mask
        for v in chess.scan_forward(atk):
            shuttles.append((u, v))
    return shuttles


def interleave_plans(start_board: chess.Board, w_moves, b_moves, end_turn: bool, tail_moves=()):
    """Execute w_moves (list of (u,v)) and b_moves (list of (u,v)) starting from start_board (with flexible initial turn),
    ending with tail_moves (played strictly in order at the very end).
    Wait: simpler! Let's execute a sequential step-by-step script with automatic waiting shuttles!
    """
    raise NotImplementedError


def execute_script(base_board_fn, actions, target: chess.Board, req_mask: int):
    """Execute a list of ordered actions [(color, u, v), ...].
    Between consecutive actions of the same color, insert a safe waiting move by the other color
    (or better: absorb the next ready action of the other color if possible!).
    Even simpler: just maintain a live board and whenever the next action's color != board.turn,
    insert a single shuttle-out (and later shuttle-back!) on an idle knight of board.turn!
    WAIT: even simpler than parking a knight:
    We can collect pending actions in an ordered DAG or just run a tiny scheduler:
    - Maintain `board` (starts with `base_board_fn(init_turn)` where `init_turn = actions[0][0]`).
    - Actually if we insert a waiting move, a single move changes a knight's square; we need an EVEN
      number of waiting moves (u->v, v->u) so that knight returns!
    - So wait: if we have two queues `W` and `B` with dependency tags `(color, u, v, dep_id)`,
      each step:
      - If the current side's queue head has all dependencies satisfied AND is legal on `board`: play it!
      - Else: play a safe knight shuttle-out `k -> mid` (and record `mid -> k` as highest-priority return move for that knight once `mid` isn't needed!).
    Let's write this clean stateful scheduler!
    """
    pass


def build_sequence_with_scheduler(init_board: chess.Board, w_list, b_list, deps, last_moves=()):
    """
    w_list: list of (id, u, v) for White
    b_list: list of (id, u, v) for Black
    deps: dict[id -> set of prerequisite ids that must already be executed]
    last_moves: list of (color, u, v) executed strictly in order at the very end (after all w_list and b_list).
    Returns (start_turn, uci_moves) or None.
    """
    # Try both start turns (True, False), pick shortest valid!
    best = None
    for init_turn in (True, False):
        b = init_board.copy(stack=False)
        b.turn = init_turn
        wi = 0
        bi = 0
        done = set()
        moves = []
        # Parked knights: dict[color -> (orig_sq, cur_sq)] if a knight is temporarily out on a waiting step
        parked = {True: None, False: None}
        # Track recent shuttle squares to avoid repetition
        shuttle_idx = {True: 0, False: 0}
        ok_run = True
        max_steps = 120
        for _ in range(max_steps):
            if wi == len(w_list) and bi == len(b_list) and parked[True] is None and parked[False] is None:
                # Check if turn matches last_moves[0][0] (if last_moves nonempty)
                if not last_moves or b.turn == last_moves[0][0]:
                    break
                # Otherwise we need 1 ply by b.turn? Impossible without flipping parity!
                ok_run = False
                break

            turn = b.turn
            # Priority 1: If this side has a parked knight, try returning it (unless returning is blocked)
            moved = False
            if parked[turn] is not None:
                orig_sq, cur_sq = parked[turn]
                m = chess.Move(cur_sq, orig_sq)
                if b.is_legal(m) and not b.is_capture(m):
                    b.push(m)
                    moves.append(m.uci())
                    parked[turn] = None
                    moved = True

            # Priority 2: Execute next planned move for `turn` if dependencies satisfied and no parked knight blocks it
            if not moved and parked[turn] is None:
                lst = w_list if turn else b_list
                idx = wi if turn else bi
                if idx < len(lst):
                    aid, u, v = lst[idx]
                    if deps.get(aid, set()).issubset(done):
                        m = chess.Move(u, v)
                        if b.is_legal(m):
                            b.push(m)
                            moves.append(m.uci())
                            done.add(aid)
                            if turn:
                                wi += 1
                            else:
                                bi += 1
                            moved = True

            # Priority 3: Park a safe knight (start a 2-ply shuttle)
            if not moved and parked[turn] is None:
                # Find knights not currently on a square needed immediately by the other side if possible
                enemy_k = b.king(not turn)
                chk_mask = chess.BB_KNIGHT_ATTACKS[enemy_k]
                # Avoid landing on squares used as destinations by upcoming moves if possible
                upcoming_dsts = set()
                if wi < len(w_list):
                    upcoming_dsts.add(w_list[wi][2])
                if bi < len(b_list):
                    upcoming_dsts.add(b_list[bi][2])
                cands = []
                for ksq in b.pieces(chess.KNIGHT, turn):
                    for dst in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied & ~chk_mask):
                        m = chess.Move(ksq, dst)
                        if b.is_legal(m) and not b.is_capture(m):
                            score = (1 if dst in upcoming_dsts else 0)
                            cands.append((score, ksq, dst))
                cands.sort()
                if cands:
                    # Rotate slightly among best-score candidates to prevent repetition
                    best_score = cands[0][0]
                    top = [x for x in cands if x[0] == best_score]
                    _, ksq, dst = top[shuttle_idx[turn] % len(top)]
                    shuttle_idx[turn] += 1
                    m = chess.Move(ksq, dst)
                    b.push(m)
                    moves.append(m.uci())
                    parked[turn] = (ksq, dst)
                    moved = True

            if not moved:
                ok_run = False
                break

        if not ok_run:
            continue
        if wi != len(w_list) or bi != len(b_list) or parked[True] is not None or parked[False] is not None:
            continue
        # Now play last_moves strictly
        for col, u, v in last_moves:
            if b.turn != col:
                ok_run = False
                break
            m = chess.Move(u, v)
            if not b.is_legal(m):
                ok_run = False
                break
            b.push(m)
            moves.append(m.uci())
        if not ok_run:
            continue
        if best is None or len(moves) < len(best[1]):
            best = (init_turn, moves, b)
    return best


def synthesize_knight_x_pawn(rec, rem_table):
    """Synthesize BOTH starters for a knight-x-pawn target board using `remove` pre-deletion.
    Tries clock-0 ordering first (playing x->y or a pawn push LAST), then falls back to clock-1 ordering.
    Returns dict with keys 's0', 's1' (white_first_uci lists) and metadata, or None.
    """
    target = chess.Board(rec["board_fen"] + " " + rec["turn"] + " - - 0 1")
    max_mask = target.rooks & chess.BB_CORNERS
    target.castling_rights = max_mask

    # Identify the victim pawn's original home square!
    # rec['cap_move'] is u->v where v is the captured pawn square, color of victim = not cap_color.
    # For j=1 (Lower captures Black pawn): victim is Black pawn (rank 7 -> file + 48).
    # For j=2 (Upper captures White pawn): victim is White pawn (rank 2 -> file + 8).
    cap_to = chess.parse_square(rec["cap_move"][2:4])
    victim_color = (rec["ply_depth"] == 2)  # True if White pawn captured, False if Black pawn captured
    victim_home = (8 if victim_color else 48) + (cap_to % 8)

    # First capture x -> y (Black pawn x -> y taking White knight)
    x_sq = chess.parse_square(rec["first_from"])
    y_sq = chess.parse_square(rec["first_to"])
    x_home = 48 + (x_sq % 8)

    # Start board after pre-deleting victim_home
    base = chess.Board()
    base.remove_piece_at(victim_home)

    # Identify all pawn pushes (excluding victim_home and x_home)
    w_pawns_push = []  # (from_sq, to_sq)
    b_pawns_push = []
    for f in range(8):
        wh = 8 + f
        if wh != victim_home and not target.piece_at(wh):
            # Must have stepped to wh+8
            assert target.piece_at(wh + 8) == chess.Piece(chess.PAWN, chess.WHITE), (rec, f)
            w_pawns_push.append((wh, wh + 8))
        bh = 48 + f
        if bh != victim_home and bh != x_home and not target.piece_at(bh):
            assert target.piece_at(bh - 8) == chess.Piece(chess.PAWN, chess.BLACK), (rec, f)
            b_pawns_push.append((bh, bh - 8))

    # If x_sq != x_home, Black pawn x_home first stepped to x_sq before capturing x_sq -> y_sq
    x_pre_step = (x_home, x_sq) if x_sq != x_home else None

    # Identify rook moves (from corner to final rook square)
    # White rooks: a1(0)->a1/b1/a2, h1(7)->h1/g1/h2
    # Black rooks: a8(56)->a8/b8/a7, h8(63)->h8/g8/h7
    rook_moves = []  # (color, from_sq, to_sq, need_pawn_step_sq_or_None)
    for col, corners in [(True, [(0, (1, 8)), (7, (6, 15))]), (False, [(56, (57, 48)), (63, (62, 55))])]:
        for c_sq, adjs in corners:
            if target.piece_at(c_sq) == chess.Piece(chess.ROOK, col):
                continue
            dest = next(s for s in adjs if target.piece_at(s) == chess.Piece(chess.ROOK, col))
            need_pawn = dest if abs(dest - c_sq) == 8 else None
            rook_moves.append((col, c_sq, dest, need_pawn))

    w_knight_targets = list(target.pieces(chess.KNIGHT, True))
    b_knight_targets = list(target.pieces(chess.KNIGHT, False))
    assert len(w_knight_targets) == 1 and len(b_knight_targets) == 2

    # Candidate strategies to try in order of preference (clock-0 first, then clock-1!):
    # A strategy specifies `last_move_mode`:
    #   'x_to_y': last move is Black capture x_sq -> y_sq (requires target.turn == True and not target.is_check())
    #   'w_pawn_last': last move is one of w_pawns_push (requires target.turn == False and not needed by rook)
    #   'knight_last': last move is a knight move onto a target knight square (works for check AND j=1!)
    strategies = []
    if target.turn and not target.is_check():
        strategies.append(("x_to_y", None))
    if not target.turn and not target.is_check():
        # Try saving any White pawn push not needed by a rook for the very last move!
        rook_needed = {np for (_, _, _, np) in rook_moves if np is not None}
        for wp in w_pawns_push:
            if wp[0] not in rook_needed:
                strategies.append(("w_pawn_last", wp))
    # Fallback: knight lands last (clock=1)
    strategies.append(("knight_last", None))

    for mode, extra in strategies:
        # Build move sequence!
        # Let's try ordering:
        #   Step A: White knights move from {b1, g1} to safe intermediate squares (off b1/g1 if rooks need them!)
        #           Black knights move from {b8, g8} to safe intermediate squares
        #   Step B: Pawn pushes (except any saved for last, and except x_sq->y_sq)
        #   Step C: Rook moves from corners to final squares
        #   Step D: Route White knights to {w_dst, y_sq} (or {pre_w, y_sq} if knight_last & White moved last)
        #           Route Black knights to {b_dst1, b_dst2} (or {pre_b, other} if knight_last & Black moved last)
        #   Step E: Final moves (e.g. x->y, then optional last move)
        # Notice: To keep it super clean and handle blocked squares (like knight going to a1/h1/a8/h8 BEFORE
        #         x->y closes b6/g6, or knight going to a2/h2/a7/h7 AFTER rook/pawn moves), we compute the exact
        #         static occupancy after Step B+C (BEFORE x->y)!
        res = try_build_kxp(base, target, max_mask, x_home, x_sq, y_sq, x_pre_step,
                            w_pawns_push, b_pawns_push, rook_moves,
                            w_knight_targets, b_knight_targets, mode, extra)
        if res is not None:
            init_turn, suffix_uci, final_b = res
            # Prepend remove for BOTH starters!
            games = {}
            ok_both = True
            for s in (0, 1):
                starter_white = bool(s)
                pre = rem_table[(victim_home, starter_white, init_turn)]
                full_norm = pre + suffix_uci
                wf_uci = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                try:
                    fb, mrep = verify_white_first_game(wf_uci, target, s, max_mask)
                except AssertionError:
                    ok_both = False
                    break
                games[s] = (wf_uci, fb.halfmove_clock, mrep)
            if ok_both:
                return {
                    "mode": mode,
                    "mask": int(max_mask),
                    "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                    "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                }
    return None


def try_build_kxp(base, target, max_mask, x_home, x_sq, y_sq, x_pre_step,
                  w_pawns_push, b_pawns_push, rook_moves,
                  w_knight_targets, b_knight_targets, mode, extra):
    """Build suffix move list from `base` (initial board minus victim_home) to `target`."""
    # Determine which moves go into `last_moves`
    last_moves = []
    saved_w_pawn = None
    w_k_final = list(w_knight_targets) + [y_sq]
    b_k_final = list(b_knight_targets)

    # Figure out static board at the moment knights route to their destinations (BEFORE x->y and BEFORE saved_w_pawn)
    b_mid = base.copy(stack=False)
    for s in (1, 6, 57, 62):
        b_mid.remove_piece_at(s)

    w_pre_pawns = list(w_pawns_push)
    if mode == "w_pawn_last":
        saved_w_pawn = extra
        w_pre_pawns.remove(saved_w_pawn)

    for u, v in w_pre_pawns:
        b_mid.set_piece_at(v, b_mid.remove_piece_at(u))
    for u, v in b_pawns_push:
        b_mid.set_piece_at(v, b_mid.remove_piece_at(u))
    if x_pre_step is not None:
        b_mid.set_piece_at(x_pre_step[1], b_mid.remove_piece_at(x_pre_step[0]))
    for col, c_sq, dest, _ in rook_moves:
        b_mid.set_piece_at(dest, b_mid.remove_piece_at(c_sq))

    # Static occupancy mask at mid-stage (all non-knights placed except x->y and saved_w_pawn)
    static_occ = int(b_mid.occupied)

    # Check if any target knight square is currently occupied in b_mid (e.g. a knight ends on x_sq or saved_w_pawn[0]!)
    # If so, that knight MUST land AFTER x->y (or saved_w_pawn)!
    if mode == "x_to_y":
        if any(static_occ & (1 << s) for s in w_k_final + b_k_final):
            return None
        # Also x->y cannot leave White in check (checked by target) and before x->y no knight attacks enemy king
        if any(chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << s) for s in w_k_final):
            return None
        if any(chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << s) for s in b_k_final):
            return None
        last_moves = [(False, x_sq, y_sq)]
        return route_and_schedule(base, target, b_mid, w_pre_pawns, b_pawns_push, x_pre_step,
                                  rook_moves, w_k_final, b_k_final, last_moves)

    elif mode == "w_pawn_last":
        if any(static_occ & (1 << s) for s in w_k_final + b_k_final):
            return None
        if any(chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << s) for s in w_k_final):
            return None
        if any(chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << s) for s in b_k_final):
            return None
        last_moves = [(False, x_sq, y_sq), (True, saved_w_pawn[0], saved_w_pawn[1])]
        return route_and_schedule(base, target, b_mid, w_pre_pawns, b_pawns_push, x_pre_step,
                                  rook_moves, w_k_final, b_k_final, last_moves)

    elif mode == "knight_last":
        # Last mover is `not target.turn`. Pick one of that side's knights to land on its target square LAST (after x->y)!
        last_col = not target.turn
        # Candidate target knight squares for last_col
        cands = list(w_knight_targets) if last_col else list(b_knight_targets)
        # Sort so any square that is checking OR occupied in static_occ is tried first!
        enemy_k = chess.E8 if last_col else chess.E1
        cands.sort(key=lambda s: (0 if (chess.BB_KNIGHT_ATTACKS[enemy_k] & (1 << s)) or (static_occ & (1 << s)) else 1))

        for fin_sq in cands:
            # Find a legal pre-square `pre_sq` one knight jump from `fin_sq` that is empty in b_mid and not checking enemy_k
            # and not colliding with other final knights!
            other_knights = set(w_k_final + b_k_final) - {fin_sq}
            if any(static_occ & (1 << s) for s in other_knights):
                continue
            # Also check other knights don't check enemy kings
            other_w = [s for s in w_k_final if not (last_col and s == fin_sq)]
            other_b = [s for s in b_k_final if not (not last_col and s == fin_sq)]
            if any(chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << s) for s in other_w):
                continue
            if any(chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << s) for s in other_b):
                continue

            for pre_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[fin_sq] & ~static_occ):
                if pre_sq in other_knights:
                    continue
                if chess.BB_KNIGHT_ATTACKS[enemy_k] & (1 << pre_sq):
                    continue
                wk = [pre_sq if s == fin_sq else s for s in w_k_final] if last_col else list(w_k_final)
                bk = [pre_sq if s == fin_sq else s for s in b_k_final] if not last_col else list(b_k_final)
                # Wait: after x->y (Black's move), it is White's turn!
                if last_col:  # White moves last: x->y (Black), then pre_sq->fin_sq (White)!
                    lm = [(False, x_sq, y_sq), (True, pre_sq, fin_sq)]
                    res = route_and_schedule(base, target, b_mid, w_pre_pawns, b_pawns_push, x_pre_step,
                                             rook_moves, wk, bk, lm)
                    if res is not None:
                        return res
                else:  # Black moves last! After x->y (Black), White must make 1 move before Black's pre_sq->fin_sq!
                    # Option A: Use a White pawn push between x->y and pre_sq->fin_sq!
                    # Option B: Move the surviving White knight 1 jump (pre_w -> w_dst) between x->y and pre_sq->fin_sq!
                    w_dst = w_knight_targets[0]
                    for pre_w in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[w_dst] & ~static_occ):
                        if pre_w in set(bk) or pre_w == y_sq or pre_w == fin_sq:
                            continue
                        if chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << pre_w):
                            continue
                        wk2 = [pre_w, y_sq]
                        lm = [(False, x_sq, y_sq), (True, pre_w, w_dst), (False, pre_sq, fin_sq)]
                        res = route_and_schedule(base, target, b_mid, w_pre_pawns, b_pawns_push, x_pre_step,
                                                 rook_moves, wk2, bk, lm)
                        if res is not None:
                            return res
    return None


def route_and_schedule(base, target, b_mid, w_pre_pawns, b_pawns_push, x_pre_step,
                       rook_moves, w_k_goal, b_k_goal, last_moves):
    """Route White and Black knights cleanly avoiding collisions, then schedule all moves with dependencies."""
    # Ensure no target knight overlaps
    if set(w_k_goal) & set(b_k_goal):
        return None
    static_occ = int(b_mid.occupied)

    # First: move home knights off b1/g1/b8/g8 if rooks need those squares (or always route knights safely!)
    # Actually: let's route in 2 clean waves!
    # Wait: could a rook be on b1/g1/b8/g8 in b_mid? YES! If rook moved a1->b1, then b1 is in static_occ!
    # So we must move Nb1 OFF b1 BEFORE Ra1->b1, while b1 is still open and a1 is still occupied!
    # Let's compute:
    #   1) Early knight exits (only for knights sitting on a rook's destination b1/g1/b8/g8!)
    #   2) Pawn steps + rook shifts -> reaches static_occ!
    #   3) Route knights from post-step positions to w_k_goal and b_k_goal on `static_occ`!
    w_start = [1, 6]
    b_start = [57, 62]
    rook_dsts = {dest for (_, _, dest, _) in rook_moves}

    # Build move lists with IDs and dependencies!
    w_list = []
    b_list = []
    deps = {}
    nid = 0

    def add_mv(col, u, v, req=()):
        nonlocal nid
        nid += 1
        if col:
            w_list.append((nid, u, v))
        else:
            b_list.append((nid, u, v))
        if req:
            deps[nid] = set(req)
        return nid

    # Step 1: Pawn pushes
    pawn_id_by_from = {}
    for u, v in w_pre_pawns:
        pawn_id_by_from[u] = add_mv(True, u, v)
    for u, v in b_pawns_push:
        pawn_id_by_from[u] = add_mv(False, u, v)
    if x_pre_step is not None:
        pawn_id_by_from[x_pre_step[0]] = add_mv(False, x_pre_step[0], x_pre_step[1])

    # Occupied squares right after pawn pushes (before rook moves and before early knight exits)
    occ_after_pawns = int(base.occupied)
    for u, v in w_pre_pawns + b_pawns_push + ([x_pre_step] if x_pre_step else []):
        occ_after_pawns ^= (1 << u)
        occ_after_pawns |= (1 << v)

    # Step 2: Early knight exits off any square in rook_dsts (b1, g1, b8, g8)
    early_occ = occ_after_pawns
    exit_id = {}
    for side, klist in [(True, w_start), (False, b_start)]:
        enemy_k = chess.E8 if side else chess.E1
        for idx, sq in enumerate(klist):
            if sq in rook_dsts:
                # Jump to a safe vacant square (prefer rank 3/6 not blocking anything)
                opts = list(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq] & ~early_occ & ~chess.BB_KNIGHT_ATTACKS[enemy_k]))
                if not opts:
                    return None
                # Prefer non-edge or central safe square not in w_k_goal/b_k_goal if possible
                opts.sort(key=lambda s: (1 if s in (w_k_goal + b_k_goal) else 0, s))
                dst = opts[0]
                req = [pawn_id_by_from[dst]] if dst in pawn_id_by_from else []
                # Also wait if dst was vacated by a pawn push
                # Actually require all pawn pushes done before knight exits to avoid any conflict!
                req = list(pawn_id_by_from.values())
                exit_id[sq] = add_mv(side, sq, dst, req)
                early_occ ^= (1 << sq)
                early_occ |= (1 << dst)
                klist[idx] = dst

    # Step 3: Rook moves (each depends on its pawn step if moving to rank 2/7, and on exit_id[dest] if moving to b1/g1/b8/g8)
    rook_ids = []
    for col, c_sq, dest, need_pawn in rook_moves:
        req = []
        if need_pawn is not None and need_pawn in pawn_id_by_from:
            req.append(pawn_id_by_from[need_pawn])
        if dest in exit_id:
            req.append(exit_id[dest])
        rook_ids.append(add_mv(col, c_sq, dest, req))

    all_setup_ids = list(pawn_id_by_from.values()) + list(exit_id.values()) + rook_ids

    # Step 4: Route knights on `static_occ`!
    # Try routing White first (avoiding b_start) then Black (avoiding w_k_goal),
    # and if that fails, try Black first (avoiding w_start) then White (avoiding b_k_goal)!
    for order in ("WB", "BW"):
        if order == "WB":
            b_block = sum(1 << s for s in b_start)
            w_path = knight_bfs(w_start, w_k_goal, static_occ | b_block, chess.E8, False)
            if w_path is None:
                continue
            w_block = sum(1 << s for s in w_k_goal)
            b_path = knight_bfs(b_start, b_k_goal, static_occ | w_block, chess.E1, False)
            if b_path is None:
                continue
            wl = list(w_list)
            bl = list(b_list)
            dp = {k: set(v) for k, v in deps.items()}
            cur_id = nid
            w_path_ids = []
            prev_req = set(all_setup_ids)
            for u, v in w_path:
                cur_id += 1
                wl.append((cur_id, u, v))
                dp[cur_id] = set(prev_req)
                prev_req = {cur_id}
                w_path_ids.append(cur_id)
            b_prev = set(all_setup_ids) | set(w_path_ids)
            for u, v in b_path:
                cur_id += 1
                bl.append((cur_id, u, v))
                dp[cur_id] = set(b_prev)
                b_prev = {cur_id}
        else:
            w_block = sum(1 << s for s in w_start)
            b_path = knight_bfs(b_start, b_k_goal, static_occ | w_block, chess.E1, False)
            if b_path is None:
                continue
            b_block = sum(1 << s for s in b_k_goal)
            w_path = knight_bfs(w_start, w_k_goal, static_occ | b_block, chess.E8, False)
            if w_path is None:
                continue
            wl = list(w_list)
            bl = list(b_list)
            dp = {k: set(v) for k, v in deps.items()}
            cur_id = nid
            b_path_ids = []
            prev_req = set(all_setup_ids)
            for u, v in b_path:
                cur_id += 1
                bl.append((cur_id, u, v))
                dp[cur_id] = set(prev_req)
                prev_req = {cur_id}
                b_path_ids.append(cur_id)
            w_prev = set(all_setup_ids) | set(b_path_ids)
            for u, v in w_path:
                cur_id += 1
                wl.append((cur_id, u, v))
                dp[cur_id] = set(w_prev)
                w_prev = {cur_id}

        res = build_sequence_with_scheduler(base, wl, bl, dp, last_moves)
        if res is not None:
            init_turn, moves_uci, fb = res
            if fb.board_fen() == target.board_fen() and fb.turn == target.turn and (fb.castling_rights & target.castling_rights) == target.castling_rights:
                return res
    return None


def main():
    rem = load_remove()
    print("Loaded and verified all 64 remove sequences!")
    data = json.load(open(BRANCHES_FILE))
    by_bt = {}
    for r in data:
        by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    kxp_items = [(k, v[0]) for k, v in by_bt.items() if v[0]["cap_piece"] == "knight"]
    print(f"Testing knight-x-pawn synthesis on {len(kxp_items)} unique boards...")
    solved = {}
    failed = []
    modes = Counter()
    clocks = Counter()
    for (bf, turn), rec in kxp_items:
        res = synthesize_knight_x_pawn(rec, rem)
        if res is not None:
            solved[(bf, turn)] = res
            modes[res["mode"]] += 1
            clocks[(rec["ply_depth"], rec["in_check"], res["s0_clock"], res["s1_clock"])] += 1
        else:
            failed.append(rec)

    print(f"SOLVED {len(solved)} / {len(kxp_items)} unique knight-x-pawn boards (BOTH starters, maxR)!")
    print("Modes:", dict(modes))
    print("Clocks (ply, in_check, s0_clk, s1_clk):", dict(sorted(clocks.items())))
    print(f"Failed: {len(failed)}")
    for r in failed[:15]:
        print("  FAIL:", r["row_idx"], r["tag"], r["first_from"]+r["first_to"], r["quiet_move"], r["cap_move"], r["fen"])

    out_path = OUT_DIR / "kxp_depth0.json"
    out_path.write_text(json.dumps({f"{k[0]}|{k[1]}": v for k, v in solved.items()}))
    print(f"Wrote {len(solved)} solved kxp boards to {out_path}")

if __name__ == "__main__":
    main()
