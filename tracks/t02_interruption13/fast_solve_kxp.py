"""Ultra-fast bitboard A* solver for all 369 root prefixes + ALL 1,276 unique knight-x-pawn boards.
Produces explicit White-first games from chess.Board() for BOTH starters with maxR castling rights,
and actively seeks halfmove_clock == 0 (full FIDE depth-0 closure) whenever geometrically possible!"""
import heapq
import json
import time
from collections import Counter, deque
from pathlib import Path
import chess

from solve_depth0 import (
    BRANCHES_FILE,
    OUT_DIR,
    load_remove,
    verify_white_first_game,
    mirror_uci,
)

assert __debug__

# Precompute knight moves and exact knight distances on 64 squares
KNIGHT_MOVES = [tuple(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[s])) for s in range(64)]
CHK_W_KING = int(chess.BB_KNIGHT_ATTACKS[chess.E1])  # squares from which a Black knight checks e1
CHK_B_KING = int(chess.BB_KNIGHT_ATTACKS[chess.E8])  # squares from which a White knight checks e8

NDIST = [[99] * 64 for _ in range(64)]
for s in range(64):
    NDIST[s][s] = 0
    q = deque([s])
    while q:
        u = q.popleft()
        for v in KNIGHT_MOVES[u]:
            if NDIST[s][v] == 99:
                NDIST[s][v] = NDIST[s][u] + 1
                q.append(v)

# Fixed static mask of kings, queens, bishops (never move in restricted opening!)
FIXED_KQB = int(chess.Board().kings | chess.Board().queens | chess.Board().bishops)

W_PAWN_REV = [(chess.A3, chess.A2), (chess.H3, chess.H2), (chess.F3, chess.F2)]
B_PAWN_REV = [(chess.A6, chess.A7), (chess.H6, chess.H7), (chess.F6, chess.F7)]
W_ROOK_CORNERS = [(chess.A1, (chess.B1, chess.A2)), (chess.H1, (chess.G1, chess.H2))]
B_ROOK_CORNERS = [(chess.A8, (chess.B8, chess.A7)), (chess.H8, (chess.G8, chess.H7))]


def fast_knight_pair_h(k1, k2, t1, t2):
    return min(NDIST[k1][t1] + NDIST[k2][t2], NDIST[k1][t2] + NDIST[k2][t1])


def board_to_tuple(b: chess.Board):
    wk = tuple(sorted(b.pieces(chess.KNIGHT, True)))
    bk = tuple(sorted(b.pieces(chess.KNIGHT, False)))
    wr = tuple(sorted(b.pieces(chess.ROOK, True)))
    br = tuple(sorted(b.pieces(chess.ROOK, False)))
    pawns = int(b.pawns)
    return (wk, bk, wr, br, pawns, b.turn)


def occ_of(wk, bk, wr, br, pawns):
    m = FIXED_KQB | pawns
    for s in wk: m |= 1 << s
    for s in bk: m |= 1 << s
    for s in wr: m |= 1 << s
    for s in br: m |= 1 << s
    return m


def fast_astar_to_base(start_board: chess.Board, goal_board: chess.Board, forbid_rook_mask: int,
                       x_sq: int, y_sq: int, need_undo_cap: bool, victim_home: int = -1,
                       force_last_cap: bool = False, max_expands: int = 120000, weight: int = 2):
    """Ultra-fast bitboard weighted A* reversing moves from `start_board` to `goal_board` (either turn!).
    If `need_undo_cap` is True, must undo Black's capture `x_sq -> y_sq` (restoring Black pawn on x_sq, White knight on y_sq)
    exactly once along the path.
    If `force_last_cap` is True, the VERY FIRST reverse move (last forward move) MUST be undoing `x_sq -> y_sq`!
    Returns (init_turn, moves_uci) or None.
    """
    g_wk, g_bk, g_wr, g_br, g_pawns, _ = board_to_tuple(goal_board)
    s_wk, s_bk, s_wr, s_br, s_pawns, s_turn = board_to_tuple(start_board)
    g_wr_set = set(g_wr)
    g_br_set = set(g_br)

    # Check if start_board is in check!
    start_in_check = start_board.is_check()
    start_chk_sq = -1
    if start_in_check:
        side = not s_turn
        ek = chess.E8 if side else chess.E1
        atks = start_board.attackers_mask(side, ek)
        if atks.bit_count() != 1:
            return None
        start_chk_sq = atks.bit_length() - 1
        if start_board.piece_type_at(start_chk_sq) != chess.KNIGHT:
            return None

    def h_fn(wk, bk, wr, br, pawns, cap_undone):
        h = 0 if cap_undone else 2
        if len(wk) == 2:
            h += fast_knight_pair_h(wk[0], wk[1], g_wk[0], g_wk[1])
        else:
            h += min(NDIST[wk[0]][g_wk[0]], NDIST[wk[0]][g_wk[1]]) + 2
        h += fast_knight_pair_h(bk[0], bk[1], g_bk[0], g_bk[1])
        h += 2 * ((pawns ^ g_pawns).bit_count() // 2)
        h += 2 * (sum(1 for r in wr if r not in g_wr_set) + sum(1 for r in br if r not in g_br_set))
        return h

    init_cap_undone = not need_undo_cap
    start_state = (s_wk, s_bk, s_wr, s_br, s_pawns, s_turn, init_cap_undone)
    if init_cap_undone and (s_wk, s_bk, s_wr, s_br, s_pawns) == (g_wk, g_bk, g_wr, g_br, g_pawns):
        return (s_turn, [])

    pq = [(weight * h_fn(s_wk, s_bk, s_wr, s_br, s_pawns, init_cap_undone), 0, start_state)]
    parent = {start_state: None}
    best_g = {start_state: 0}
    expands = 0

    while pq and expands < max_expands:
        _, g, st = heapq.heappop(pq)
        if g > best_g.get(st, 999999):
            continue
        expands += 1
        wk, bk, wr, br, pawns, turn, cap_undone = st
        side = not turn  # side that made the forward move into `st`
        occ = occ_of(wk, bk, wr, br, pawns)
        in_chk = (g == 0 and start_in_check)

        # Generate successor reverse states: (next_state, fwd_uci)
        succs = []

        # 0. Undo x_sq -> y_sq capture (Black pawn takes White knight on y_sq)
        if (not cap_undone) and (not side) and (not in_chk):
            # Must have Black pawn on y_sq (i.e. y_sq in pawns, and since y_sq is Black pawn, check x_sq empty)
            if (pawns & (1 << y_sq)) and not (occ & (1 << x_sq)):
                # Restoring White knight on y_sq must not check Black king on e8!
                # WAIT: What if y_sq == f6 (45)? White knight on f6 DOES attack e8!!
                # AHA!! In g7xf6, BEFORE g7xf6 Black WAS in check from Nf6+, and g7xf6 CAPTURED the checking knight!
                # So when undoing g7xf6 (Black's move!), White knight on f6 IS ALLOWED because it is Black's turn in `nb`!!
                # (In `nb`, Black is to move, so Black's king e8 CAN be in check from White's knight on f6!)
                # Let's verify: in `nb`, turn=False (Black to move). White's king e1 cannot be in check.
                # Restoring White knight on y_sq NEVER checks White's king e1!
                nwk = tuple(sorted(wk + (y_sq,)))
                npawns = (pawns ^ (1 << y_sq)) | (1 << x_sq)
                nst = (nwk, bk, wr, br, npawns, False, True)
                succs.append((nst, chess.square_name(x_sq) + chess.square_name(y_sq)))

        if force_last_cap and g == 0:
            pass  # Only allow the capture undo at g == 0!
        elif in_chk:
            # Only the checking knight can move back!
            chk_mask = CHK_B_KING if side else CHK_W_KING
            klist = wk if side else bk
            idx = klist.index(start_chk_sq)
            for prev in KNIGHT_MOVES[start_chk_sq]:
                if (occ & (1 << prev)) or (chk_mask & (1 << prev)):
                    continue
                nk = tuple(sorted(klist[:idx] + (prev,) + klist[idx+1:]))
                nst = (nk, bk, wr, br, pawns, side, cap_undone) if side else (wk, nk, wr, br, pawns, side, cap_undone)
                succs.append((nst, chess.square_name(prev) + chess.square_name(start_chk_sq)))
        else:
            # 1. Reverse single pawn steps (note: never undo if it would leave opponent in check — pawns on rank 2/7/3/6 never check e1/e8!)
            # Also if a knight currently checks `side`'s king (possible only right after undoing g7xf6 where Nf6+ checked e8!),
            # wait: if `not side` is checking `side`? No, we are reversing `side`'s move INTO `st`.
            # In `st`, `turn = not side` is to move, so `side` is NOT checking `not side`, AND `not side` could be checking `side`?
            # Wait: `st` itself is a legal state where `turn` is to move! If `not cap_undone` wasn't just triggered, `st` has NO check on `side`
            # (wait: if `cap_undone` just restored Nf6+ on `st` with turn=False, then `side=True` (White) moved into `st`, and Nf6+ WAS the move White just made!!).
            # CHECK THAT!! If `st` has `turn=False` (Black to move) AND a White knight is on `f6` (checking Black's king `e8`!),
            # THEN THE PREVIOUS WHITE MOVE INTO `st` **MUST** HAVE BEEN THAT WHITE KNIGHT MOVING ONTO `f6`!!
            # Let's check for that exact case!
            forced_knight = -1
            if not turn:  # Black to move in st -> check if any White knight in wk attacks e8!
                for ksq in wk:
                    if CHK_B_KING & (1 << ksq):
                        forced_knight = ksq
                        break
            else:  # White to move in st -> check if any Black knight in bk attacks e1!
                for ksq in bk:
                    if CHK_W_KING & (1 << ksq):
                        forced_knight = ksq
                        break

            if forced_knight != -1:
                chk_mask = CHK_B_KING if side else CHK_W_KING
                klist = wk if side else bk
                idx = klist.index(forced_knight)
                for prev in KNIGHT_MOVES[forced_knight]:
                    if (occ & (1 << prev)) or (chk_mask & (1 << prev)):
                        continue
                    nk = tuple(sorted(klist[:idx] + (prev,) + klist[idx+1:]))
                    nst = (nk, bk, wr, br, pawns, side, cap_undone) if side else (wk, nk, wr, br, pawns, side, cap_undone)
                    succs.append((nst, chess.square_name(prev) + chess.square_name(forced_knight)))
            else:
                # Normal non-check reverse moves for `side`!
                # 1. Pawn steps
                plist = W_PAWN_REV if side else B_PAWN_REV
                for cur, home in plist:
                    if home == victim_home:
                        continue
                    # Don't undo `y_sq` if it's the displaced Black pawn before cap_undone!
                    if (not cap_undone) and (not side) and cur == y_sq:
                        continue
                    if (pawns & (1 << cur)) and not (occ & (1 << home)):
                        npawns = (pawns ^ (1 << cur)) | (1 << home)
                        nst = (wk, bk, wr, br, npawns, side, cap_undone)
                        succs.append((nst, chess.square_name(home) + chess.square_name(cur)))

                # 2. Rook unit steps (respecting forbid_rook_mask!)
                rcorners = W_ROOK_CORNERS if side else B_ROOK_CORNERS
                rlist = wr if side else br
                for c_sq, adjs in rcorners:
                    if forbid_rook_mask & (1 << c_sq):
                        continue
                    if c_sq in rlist:
                        idx = rlist.index(c_sq)
                        for adj in adjs:
                            if not (occ & (1 << adj)):
                                nr = tuple(sorted(rlist[:idx] + (adj,) + rlist[idx+1:]))
                                nst = (wk, bk, nr, br, pawns, side, cap_undone) if side else (wk, bk, wr, nr, pawns, side, cap_undone)
                                succs.append((nst, chess.square_name(adj) + chess.square_name(c_sq)))
                    for adj in adjs:
                        if adj in rlist and not (occ & (1 << c_sq)):
                            idx = rlist.index(adj)
                            nr = tuple(sorted(rlist[:idx] + (c_sq,) + rlist[idx+1:]))
                            nst = (wk, bk, nr, br, pawns, side, cap_undone) if side else (wk, bk, wr, nr, pawns, side, cap_undone)
                            succs.append((nst, chess.square_name(c_sq) + chess.square_name(adj)))

                # 3. Knight jumps
                chk_mask = CHK_B_KING if side else CHK_W_KING
                klist = wk if side else bk
                for idx, cur in enumerate(klist):
                    for prev in KNIGHT_MOVES[cur]:
                        if (occ & (1 << prev)) or (chk_mask & (1 << prev)):
                            continue
                        nk = tuple(sorted(klist[:idx] + (prev,) + klist[idx+1:]))
                        nst = (nk, bk, wr, br, pawns, side, cap_undone) if side else (wk, nk, wr, br, pawns, side, cap_undone)
                        succs.append((nst, chess.square_name(prev) + chess.square_name(cur)))

        ng = g + 1
        for nst, mv_uci in succs:
            nwk, nbk, nwr, nbr, npawns, nturn, ncap = nst
            if ncap and (nwk, nbk, nwr, nbr, npawns) == (g_wk, g_bk, g_wr, g_br, g_pawns):
                # Reconstruct forward move list!
                moves = [mv_uci]
                cur_s = st
                while parent[cur_s] is not None:
                    ps, pmv = parent[cur_s]
                    moves.append(pmv)
                    cur_s = ps
                return (nturn, moves)
            if ng < best_g.get(nst, 999999):
                best_g[nst] = ng
                parent[nst] = (st, mv_uci)
                heapq.heappush(pq, (ng + weight * h_fn(nwk, nbk, nwr, nbr, npawns, ncap), ng, nst))
    return None


def main():
    t0 = time.time()
    rem = load_remove()
    data = json.load(open(BRANCHES_FILE))

    # Step 1: Solve ALL 369 unique root boards!
    roots = {}
    for r in data:
        k = (r["first_from"], r["first_to"], r["root_fen"])
        roots[k] = roots.get(k, 0) | r["castling_mask"]

    init_b = chess.Board()
    root_prefixes = {}
    root_fails = []
    for (ff, ft, rfen), union_mask in sorted(roots.items()):
        rb = chess.Board(rfen + " w - - 0 1")
        max_mask = int(rb.rooks & chess.BB_CORNERS)
        x_sq = chess.parse_square(ff)
        y_sq = chess.parse_square(ft)
        solved_r = None
        for fmask in ([max_mask, union_mask] if max_mask != union_mask else [max_mask]):
            res = fast_astar_to_base(rb, init_b, fmask, x_sq, y_sq, need_undo_cap=True, force_last_cap=True)
            if res is not None:
                st_w, moves = res
                # Verify replay!
                tb = chess.Board()
                tb.turn = st_w
                for u in moves:
                    tb.push_uci(u)
                assert tb.board_fen() == rfen and tb.turn == chess.WHITE
                assert (tb.castling_rights & fmask) == fmask
                solved_r = (st_w, moves, int(tb.castling_rights))
                break
        if solved_r is not None:
            root_prefixes[(ff, ft, rfen)] = solved_r
        else:
            root_fails.append((ff, ft, rfen))

    t1 = time.time()
    print(f"Step 1 DONE in {t1-t0:.2f}s: Root prefixes solved = {len(root_prefixes)} / {len(roots)} (fails: {len(root_fails)})")
    for rf in root_fails[:5]:
        print("  ROOT FAIL:", rf)

    # Step 2: Solve ALL 1,276 unique knight-x-pawn boards!
    by_bt = {}
    for r in data:
        if r["cap_piece"] == "knight":
            by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    solved = {}
    failed = []
    stats = Counter()

    for (bf, turn), recs in sorted(by_bt.items()):
        rec = recs[0]
        target = chess.Board(bf + " " + turn + " - - 0 1")
        max_mask = int(target.rooks & chess.BB_CORNERS)
        target.castling_rights = max_mask

        cap_to = chess.parse_square(rec["cap_move"][2:4])
        victim_color = (rec["ply_depth"] == 2)
        victim_home = (8 if victim_color else 48) + (cap_to % 8)
        x_sq = chess.parse_square(rec["first_from"])
        y_sq = chess.parse_square(rec["first_to"])

        goal_b = chess.Board()
        goal_b.remove_piece_at(victim_home)

        best_sol = None

        # Strategy A (BEST FOR FIDE!): If target.turn == True (White to move) and not in check,
        # try `force_last_cap=True` (x->y IS THE VERY LAST MOVE -> halfmove_clock == 0!!)!
        if target.turn and not target.is_check():
            res = fast_astar_to_base(target, goal_b, max_mask, x_sq, y_sq,
                                     need_undo_cap=True, victim_home=victim_home,
                                     force_last_cap=True, max_expands=40000)
            if res is not None:
                init_turn, moves = res
                games = {}
                ok_both = True
                for s in (0, 1):
                    full_norm = rem[(victim_home, bool(s), init_turn)] + moves
                    wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                    try:
                        fb, mrep = verify_white_first_game(wf, target, s, max_mask)
                        games[s] = (wf, fb.halfmove_clock, mrep)
                    except AssertionError:
                        ok_both = False
                        break
                if ok_both:
                    best_sol = {
                        "method": "remove_astar_clock0",
                        "mask": max_mask,
                        "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                        "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                    }

        # Strategy B: If target.turn == False (j=1, Black to move) and not in check and White has an advanced pawn (a3/f3/h3),
        # try forcing that White pawn push to be the very last move -> halfmove_clock == 0!
        if best_sol is None and (not target.turn) and not target.is_check():
            for cur, home in W_PAWN_REV:
                if home == victim_home:
                    continue
                if target.piece_at(cur) == chess.Piece(chess.PAWN, chess.WHITE) and not target.piece_at(home):
                    # Undo `home -> cur` first, then run A* from that pre-push board!
                    pre_p = target.copy(stack=False)
                    pre_p.set_piece_at(home, pre_p.remove_piece_at(cur))
                    pre_p.turn = chess.WHITE
                    res = fast_astar_to_base(pre_p, goal_b, max_mask, x_sq, y_sq,
                                             need_undo_cap=True, victim_home=victim_home,
                                             force_last_cap=False, max_expands=30000)
                    if res is not None:
                        init_turn, moves = res
                        moves = moves + [chess.square_name(home) + chess.square_name(cur)]
                        games = {}
                        ok_both = True
                        for s in (0, 1):
                            full_norm = rem[(victim_home, bool(s), init_turn)] + moves
                            wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                            try:
                                fb, mrep = verify_white_first_game(wf, target, s, max_mask)
                                games[s] = (wf, fb.halfmove_clock, mrep)
                            except AssertionError:
                                ok_both = False
                                break
                        if ok_both:
                            best_sol = {
                                "method": "remove_astar_wpawn_clock0",
                                "mask": max_mask,
                                "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                                "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                            }
                            break

        # Strategy C: Direct remove + root_prefix replay (for home-pawn victims)!
        if best_sol is None and cap_to == victim_home:
            rk = (rec["first_from"], rec["first_to"], rec["root_fen"])
            if rk in root_prefixes:
                st_w, g_root, _ = root_prefixes[rk]
                orig_seq = list(g_root)
                if rec["quiet_move"]:
                    orig_seq.append(rec["quiet_move"])
                orig_seq.append(rec["cap_move"])
                games = {}
                ok_both = True
                for s in (0, 1):
                    full_norm = rem[(victim_home, bool(s), st_w)] + orig_seq
                    wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                    try:
                        fb, mrep = verify_white_first_game(wf, target, s, max_mask)
                        games[s] = (wf, fb.halfmove_clock, mrep)
                    except AssertionError:
                        ok_both = False
                        break
                if ok_both:
                    best_sol = {
                        "method": "direct_remove_replay",
                        "mask": max_mask,
                        "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                        "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                    }

        # Strategy D: General bitboard A* from `target` to `Board - victim_home` (handles all advanced victims h6/f6/f3 + any fallback!)
        if best_sol is None:
            res = fast_astar_to_base(target, goal_b, max_mask, x_sq, y_sq,
                                     need_undo_cap=True, victim_home=victim_home,
                                     force_last_cap=False, max_expands=120000)
            if res is not None:
                init_turn, moves = res
                games = {}
                ok_both = True
                for s in (0, 1):
                    full_norm = rem[(victim_home, bool(s), init_turn)] + moves
                    wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                    try:
                        fb, mrep = verify_white_first_game(wf, target, s, max_mask)
                        games[s] = (wf, fb.halfmove_clock, mrep)
                    except AssertionError:
                        ok_both = False
                        break
                if ok_both:
                    best_sol = {
                        "method": "remove_astar_general",
                        "mask": max_mask,
                        "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                        "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                    }

        # Strategy E: If max_mask failed (only when BOTH K and Q are in max_mask and White has no quiet move between x->y and N->f3+),
        # solve every maximal game-realizable mask (at most 1 right per color, e.g., Q+kq and K+kq, covering ALL required tags and ALL legal castling plans!).
        if best_sol is None:
            w_opts = [0] + [b for b in (chess.BB_A1, chess.BB_H1) if max_mask & b]
            b_opts = [0] + [b for b in (chess.BB_A8, chess.BB_H8) if max_mask & b]
            realizable = [w | bk for w in w_opts for bk in b_opts]
            max_real = [m for m in realizable if not any((m2 != m and (m2 & m) == m) for m2 in realizable)]
            by_mask = {}
            ok_real = True
            for rm in max_real:
                res = fast_astar_to_base(target, goal_b, rm, x_sq, y_sq,
                                         need_undo_cap=True, victim_home=victim_home,
                                         force_last_cap=False, max_expands=120000)
                if res is None:
                    ok_real = False
                    break
                init_turn, moves = res
                games = {}
                for s in (0, 1):
                    full_norm = rem[(victim_home, bool(s), init_turn)] + moves
                    wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                    try:
                        fb, mrep = verify_white_first_game(wf, target, s, rm)
                        games[s] = (wf, fb.halfmove_clock, mrep)
                    except AssertionError:
                        ok_real = False
                        break
                if not ok_real:
                    break
                by_mask[str(rm)] = {
                    "mask": rm,
                    "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                    "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                }
            if ok_real:
                best_sol = {
                    "method": "remove_astar_realizable_masks",
                    "mask": max_mask,
                    "by_mask": by_mask,
                    "s0_clock": max(v["s0_clock"] for v in by_mask.values()),
                    "s1_clock": max(v["s1_clock"] for v in by_mask.values()),
                }

        if best_sol is not None:
            solved[(bf, turn)] = best_sol
            stats[(best_sol["method"], rec["ply_depth"], rec["in_check"], best_sol["s0_clock"], best_sol["s1_clock"])] += 1
        else:
            failed.append(rec)

    t2 = time.time()
    print(f"\nStep 2 DONE in {t2-t1:.2f}s (total {t2-t0:.2f}s)!")
    print(f"SOLVED {len(solved)} / {len(by_bt)} unique knight-x-pawn boards (BOTH starters, FULL maxR)!!")
    print("Breakdown (method, ply, in_check, s0_clk, s1_clk):")
    for k, v in sorted(stats.items()):
        print(" ", k, v)
    print(f"Failed: {len(failed)}")
    for r in failed[:15]:
        print("  FAIL:", r["row_idx"], r["tag"], r["first_from"]+r["first_to"], r["quiet_move"], r["cap_move"], r["fen"])

    out_path = OUT_DIR / "kxp_depth0_all.json"
    out_path.write_text(json.dumps({f"{k[0]}|{k[1]}": v for k, v in solved.items()}))
    (OUT_DIR / "root_prefixes.json").write_text(
        json.dumps({f"{k[0]}|{k[1]}|{k[2]}": {"starter_w": v[0], "moves": v[1], "rights": v[2]}
                    for k, v in root_prefixes.items()})
    )
    print(f"Saved {len(solved)} kxp depth-0 certificates to {out_path}")


if __name__ == "__main__":
    main()
