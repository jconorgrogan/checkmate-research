"""Find exact restricted-opening prefixes from chess.Board() to all 369 unique filter.log roots
used by {e,f,g,h} 13-pawn branches, then close ALL 1,276 unique knight-x-pawn boards via `remove`!"""
import json
from collections import Counter, deque
from pathlib import Path
import chess

from solve_depth0 import (
    BRANCHES_FILE,
    OUT_DIR,
    load_remove,
    verify_white_first_game,
    mirror_uci,
    knight_bfs,
)

assert __debug__


def restricted_reverse_moves(b: chess.Board):
    """Generate legal reverse moves in the 32-piece restricted opening (before x->y).
    Allowed forward moves were:
      - quiet knight jumps (not checking)
      - quiet unit rook moves between corner and adjacent knight/pawn square (a1<->b1/a2, h1<->g1/h2, etc.)
      - single opening pawn steps a2->a3, h2->h3, f2->f3, a7->a6, h7->h6, f7->f6
    We undo moves by moving `side = not b.turn` backwards!
    Note: Since we only need ONE legal forward path from chess.Board() (with either starter!),
    we can ignore turn during backward search to reach the initial placement (where all 32 pieces are home)
    and then verify/fix parity! Actually even better: track exact turn in backward search so every
    found path is 100% legal with alternating turns AND immediately tells us the exact starter!
    """
    side = not b.turn
    enemy_k = b.king(not side)
    # In forward play, side made a move `from_sq -> to_sq` leaving `b` (where `not side` is to move, not in check).
    # In reverse, `to_sq` is currently occupied by `side`, `from_sq` must be empty.
    # Also after undoing `from_sq -> to_sq`, `side` is to move, so `not side` must NOT be in check!
    # Since sliders are home behind pawns, only enemy knights can check `side` or `not side`.
    enemy_knights = b.pieces_mask(chess.KNIGHT, not side)
    # Wait: if `side` moves a piece back to `from_sq`, `not side` cannot have been checking `side`?
    # No! Before `side`'s move, `side` is to move, so `not side` MAY be checking `side` ONLY if `side`'s move answered it?
    # No, in restricted opening, we never give check at all! So require neither king is attacked by enemy knights.
    my_k = b.king(side)

    # 1. Reverse pawn steps (high priority: strictly reduces distance to start!)
    pawns = [(chess.A3, chess.A2), (chess.H3, chess.H2), (chess.F3, chess.F2)] if side else [
             (chess.A6, chess.A7), (chess.H6, chess.H7), (chess.F6, chess.F7)]
    for cur, home in pawns:
        if b.piece_at(cur) == chess.Piece(chess.PAWN, side) and not b.piece_at(home):
            yield (home, cur)  # forward move was home -> cur

    # 2. Reverse rook unit steps
    corners = [(chess.A1, (chess.B1, chess.A2)), (chess.H1, (chess.G1, chess.H2))] if side else [
               (chess.A8, (chess.B8, chess.A7)), (chess.H8, (chess.G8, chess.H7))]
    for c_sq, adjs in corners:
        if b.piece_at(c_sq) == chess.Piece(chess.ROOK, side):
            for adj in adjs:
                if not b.piece_at(adj):
                    yield (adj, c_sq)
        for adj in adjs:
            if b.piece_at(adj) == chess.Piece(chess.ROOK, side) and not b.piece_at(c_sq):
                yield (c_sq, adj)

    # 3. Reverse knight jumps
    for cur in b.pieces(chess.KNIGHT, side):
        for prev in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[cur] & ~b.occupied):
            if chess.BB_KNIGHT_ATTACKS[enemy_k] & (1 << prev):
                continue  # prev couldn't have been checking enemy_k on side's turn!
            yield (prev, cur)


def find_root_prefix(root_fen: str, first_from: str, first_to: str, req_mask: int):
    """Find a legal restricted-opening game from chess.Board() (either starter) to `root_fen w - -`
    ending with the capture `first_from -> first_to` (taking a White knight), preserving `req_mask`
    (in fact preserving ALL corners where rooks sit on `root_fen` if possible!).
    Uses A* / best-first backward search from the 32-piece pre-capture board to chess.Board()!
    """
    import heapq

    root = chess.Board(root_fen + " w - - 0 1")
    x_sq = chess.parse_square(first_from)
    y_sq = chess.parse_square(first_to)
    # Undo Black's capture x_sq -> y_sq: restore Black pawn on x_sq, White knight on y_sq, turn = Black!
    pre = root.copy(stack=False)
    assert pre.piece_at(y_sq) == chess.Piece(chess.PAWN, chess.BLACK) and not pre.piece_at(x_sq)
    pre.set_piece_at(x_sq, chess.Piece(chess.PAWN, chess.BLACK))
    pre.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    pre.turn = chess.BLACK

    init_fen = chess.Board().board_fen()

    # Allowed rook moves: never move a rook sitting on a square in `forbid_rook_mask`!
    def search_with_forbid(forbid_mask: int, max_expands: int = 80000):
        # Heuristic: count displaced pawns (x4), displaced rooks (x3), displaced knights (x2)
        init_b = chess.Board()
        home_wk = {chess.B1, chess.G1}
        home_bk = {chess.B8, chess.G8}
        home_wr = {chess.A1, chess.H1}
        home_br = {chess.A8, chess.H8}

        def h_fn(b: chess.Board):
            d = 0
            # Displaced pawns
            d += 4 * ((b.pawns ^ init_b.pawns).bit_count() // 2)
            # Displaced rooks
            d += 3 * ((b.rooks ^ init_b.rooks).bit_count() // 2)
            # Displaced knights
            d += 2 * ((b.knights ^ init_b.knights).bit_count() // 2)
            return d

        start_key = (pre.board_fen(), pre.turn)
        if pre.board_fen() == init_fen:
            return (pre.turn, [first_from + first_to])

        pq = [(h_fn(pre), 0, 0, pre)]
        parent = {start_key: None}
        best_g = {start_key: 0}
        tie = 0
        expands = 0

        while pq and expands < max_expands:
            _, g, _, b = heapq.heappop(pq)
            bk = (b.board_fen(), b.turn)
            if g > best_g.get(bk, 999999):
                continue
            expands += 1
            for fwd_from, fwd_to in restricted_reverse_moves(b):
                # Check forbid_mask: if moving a rook in reverse from corner (fwd_to==corner) or to corner (fwd_from==corner)
                if b.piece_type_at(fwd_to) == chess.ROOK:
                    if forbid_mask & ((1 << fwd_from) | (1 << fwd_to)):
                        continue
                nb = b.copy(stack=False)
                nb.set_piece_at(fwd_from, nb.remove_piece_at(fwd_to))
                nb.turn = not b.turn
                # Note: check that forward move `fwd_from -> fwd_to` is legal on nb!
                # (In particular nb cannot leave enemy king in check, which we already checked for knights.)
                nk = (nb.board_fen(), nb.turn)
                ng = g + 1
                if nk == (init_fen, True) or nk == (init_fen, False):
                    # Reconstruct forward moves!
                    moves = [chess.Move(fwd_from, fwd_to).uci()]
                    cur_k = bk
                    while parent[cur_k] is not None:
                        prev_k, mv_uci = parent[cur_k]
                        moves.append(mv_uci)
                        cur_k = prev_k
                    moves.append(first_from + first_to)
                    return (nb.turn, moves)
                if ng < best_g.get(nk, 999999):
                    best_g[nk] = ng
                    parent[nk] = (bk, chess.Move(fwd_from, fwd_to).uci())
                    tie += 1
                    heapq.heappush(pq, (ng + h_fn(nb), ng, tie, nb))
        return None

    # First try preserving ALL corner rooks present on `root` (maxR!), then fall back to `req_mask`
    max_mask = int(root.rooks & chess.BB_CORNERS)
    for fmask in ([max_mask, req_mask] if max_mask != req_mask else [max_mask]):
        res = search_with_forbid(fmask)
        if res is not None:
            starter_w, moves = res
            # Strictly verify replay!
            tb = chess.Board()
            tb.turn = starter_w
            for u in moves:
                m = chess.Move.from_uci(u)
                assert tb.is_legal(m), (root_fen, moves, u)
                tb.push(m)
            assert tb.board_fen() == root_fen and tb.turn == chess.WHITE
            assert (tb.castling_rights & fmask) == fmask
            return starter_w, moves, int(tb.castling_rights)
    return None


def main():
    rem = load_remove()
    data = json.load(open(BRANCHES_FILE))

    # Unique roots: (first_from, first_to, root_fen)
    roots = {}
    for r in data:
        k = (r["first_from"], r["first_to"], r["root_fen"])
        if k not in roots:
            roots[k] = r["castling_mask"]
        else:
            roots[k] |= r["castling_mask"]

    print(f"Finding exact restricted-opening prefixes for {len(roots)} unique root boards...")
    root_prefixes = {}
    root_fails = []
    for idx, ((ff, ft, rfen), union_mask) in enumerate(sorted(roots.items())):
        res = find_root_prefix(rfen, ff, ft, union_mask)
        if res is not None:
            root_prefixes[(ff, ft, rfen)] = res
        else:
            root_fails.append((ff, ft, rfen, union_mask))
    print(f"Found verified root prefixes: {len(root_prefixes)} / {len(roots)} (fails: {len(root_fails)})")
    for rf in root_fails[:10]:
        print("  ROOT FAIL:", rf)

    # Now test remove + replay on ALL 1,276 unique knight-x-pawn boards!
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

        rk = (rec["first_from"], rec["first_to"], rec["root_fen"])
        if rk not in root_prefixes:
            failed.append((rec, "no_root"))
            continue
        starter_w, g_root, root_rights = root_prefixes[rk]
        # Full original move sequence from chess.Board() with turn=starter_w:
        orig_seq = list(g_root)
        if rec["quiet_move"]:
            orig_seq.append(rec["quiet_move"])
        orig_seq.append(rec["cap_move"])

        # Identify victim pawn home square!
        cap_to = chess.parse_square(rec["cap_move"][2:4])
        victim_color = (rec["ply_depth"] == 2)  # True if White pawn captured, False if Black pawn
        victim_home = (8 if victim_color else 48) + (cap_to % 8)

        # Case 1: Victim pawn NEVER moved (cap_to == victim_home)!
        # Just prepend remove[victim_home, s, starter_w] + orig_seq!
        if cap_to == victim_home:
            games = {}
            ok_both = True
            for s in (0, 1):
                pre = rem[(victim_home, bool(s), starter_w)]
                full_norm = pre + orig_seq
                wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                try:
                    fb, mrep = verify_white_first_game(wf, target, s, max_mask)
                    games[s] = (wf, fb.halfmove_clock, mrep)
                except AssertionError as e:
                    ok_both = False
                    break
            if ok_both:
                solved[(bf, turn)] = {
                    "method": "direct_remove_replay",
                    "mask": max_mask,
                    "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                    "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                }
                stats[("home", rec["ply_depth"], rec["in_check"], games[0][1], games[1][1])] += 1
                continue
            else:
                failed.append((rec, "home_replay_failed"))
                continue

        # Case 2: Victim pawn stepped once before capture! (h7->h6, f7->f6, or f2->f3!)
        # Find the pawn push `victim_home -> cap_to` in `orig_seq`!
        push_uci = chess.square_name(victim_home) + chess.square_name(cap_to)
        assert push_uci in orig_seq, (rec, orig_seq, push_uci)
        pidx = orig_seq.index(push_uci)

        # Strategy 2A: If pidx == 0, simply DROP orig_seq[0] and flip start turn to `not starter_w`!
        # Strategy 2B: Move `push_uci` earlier to index 0 (if legal in chess.Board() with removed pawn, wait:
        #   removing push_uci at pidx changes turn after pidx by 1! So if we remove push_uci at pidx,
        #   we either drop 1 earlier move of the SAME side? No! Insert a 1-move wait? No, just find a
        #   valid prefix directly from `base = Board - victim_home` to `root` without `push_uci`, OR
        #   run our backward A* from `target` directly to `base` (Board - victim_home)!)
        # WAIT A SECOND!!
        # BACKWARD A* FROM `target` (pre-last-move or pre-x->y) DIRECTLY TO `Board - victim_home`!!
        # Let's check: first try dropping `push_uci` if pidx == 0, else try shifting `push_uci` to index 0!
        # Actually, since `h7h6`, `f7f6`, `f2f3` are single pawn pushes, can we just run backward A* on `pre`
        # WITH `victim_home` ALREADY REMOVED?!
        # YES!! That finds a direct path from `Board - victim_home` (with EITHER turn!) to `target` in < 5ms!!
        res_adv = solve_advanced_victim(target, rec, victim_home, max_mask, rem)
        if res_adv is not None:
            solved[(bf, turn)] = res_adv
            stats[("adv", rec["ply_depth"], rec["in_check"], res_adv["s0_clock"], res_adv["s1_clock"])] += 1
        else:
            failed.append((rec, f"adv_failed_{push_uci}"))

    print(f"\nSOLVED {len(solved)} / {len(by_bt)} unique knight-x-pawn boards (BOTH starters, maxR)!")
    print("Stats (kind, ply, in_check, s0_clk, s1_clk):")
    for k, v in sorted(stats.items()):
        print(" ", k, v)
    print(f"Failed: {len(failed)}")
    for r, reason in failed[:15]:
        print("  FAIL:", reason, r["row_idx"], r["tag"], r["first_from"]+r["first_to"], r["quiet_move"], r["cap_move"], r["fen"])

    out_path = OUT_DIR / "kxp_depth0_all.json"
    out_path.write_text(json.dumps({f"{k[0]}|{k[1]}": v for k, v in solved.items()}))
    (OUT_DIR / "root_prefixes.json").write_text(
        json.dumps({f"{k[0]}|{k[1]}|{k[2]}": {"starter_w": v[0], "moves": v[1], "rights": v[2]}
                    for k, v in root_prefixes.items()})
    )
    print(f"Saved {len(solved)} kxp certificates to {out_path}")


def solve_advanced_victim(target: chess.Board, rec, victim_home: int, max_mask: int, rem):
    """Find a direct path from `Board() - victim_home` (either initial turn!) to `target` using backward A*!
    Works for ALL advanced-pawn victims (h6, f6, f3) with zero guesswork!
    """
    import heapq

    # Note: In `target`, if `target.is_check()`, the last move MUST be a knight move landing on the checking square.
    # For `j=1` (h6, f6): last move was White knight landing on h6/f6.
    # For `j=2` (f3): last move was Black knight landing on f3.
    # Even simpler: run backward A* directly from `target` (which has 30 pieces, with victim_home already absent!)
    # allowing reverse moves:
    #   - undo capture `x -> y` ONCE (when pawns still have 15 and x->y hasn't been undone yet; restores White knight on y and Black pawn on x!)
    #   - undo single pawn steps (except victim_home which is absent!)
    #   - undo rook unit steps (not violating max_mask!)
    #   - undo quiet knight jumps (never landing on a square that attacks enemy king on mover's turn!)
    # Goal: reach `goal_fen = (Board() - victim_home).board_fen()` with ANY turn!
    goal_b = chess.Board()
    goal_b.remove_piece_at(victim_home)
    goal_fen = goal_b.board_fen()

    x_sq = chess.parse_square(rec["first_from"])
    y_sq = chess.parse_square(rec["first_to"])

    def h_fn(b: chess.Board, cap_undone: bool):
        d = 0 if cap_undone else 5
        d += 4 * ((b.pawns ^ goal_b.pawns).bit_count() // 2)
        d += 3 * ((b.rooks ^ goal_b.rooks).bit_count() // 2)
        d += 2 * ((b.knights ^ goal_b.knights).bit_count() // 2)
        return d

    start_k = (target.board_fen(), target.turn, False)
    pq = [(h_fn(target, False), 0, 0, target, False)]
    parent = {start_k: None}
    best_g = {start_k: 0}
    tie = 0
    expands = 0

    while pq and expands < 100000:
        _, g, _, b, cap_undone = heapq.heappop(pq)
        bk = (b.board_fen(), b.turn, cap_undone)
        if g > best_g.get(bk, 999999):
            continue
        expands += 1
        side = not b.turn  # color that made the forward move into `b`
        enemy_k = b.king(not side)

        # Generate reverse moves!
        rev_moves = []
        # 0. Undo x->y capture (Black pawn x_sq -> y_sq taking White knight)!
        # Only legal if side == False (Black moved into b), not cap_undone, b has Black pawn on y_sq, x_sq empty,
        # and b is NOT in check (wait: could x->y give check? No, pawns on y_sq in {e5,e6,f6,g5,h6} never check Ke1!)
        if not cap_undone and (not side) and not b.is_check():
            if b.piece_at(y_sq) == chess.Piece(chess.PAWN, chess.BLACK) and not b.piece_at(x_sq):
                # Check restoring White knight on y_sq doesn't check Ke8 (impossible? check!)
                if not (chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << y_sq)):
                    rev_moves.append(("cap", x_sq, y_sq))

        # If b is currently in check, ONLY the checking knight can move back!
        if b.is_check():
            attackers = b.attackers_mask(side, enemy_k)
            # Must be a single knight checking enemy_k
            if attackers.bit_count() == 1:
                chk_sq = attackers.bit_length() - 1
                if b.piece_type_at(chk_sq) == chess.KNIGHT:
                    for prev in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chk_sq] & ~b.occupied):
                        if chess.BB_KNIGHT_ATTACKS[enemy_k] & (1 << prev):
                            continue
                        rev_moves.append(("quiet", prev, chk_sq))
        else:
            # 1. Reverse pawn steps
            pawns = [(chess.A3, chess.A2), (chess.H3, chess.H2), (chess.F3, chess.F2)] if side else [
                     (chess.A6, chess.A7), (chess.H6, chess.H7), (chess.F6, chess.F7)]
            for cur, home in pawns:
                if home == victim_home:
                    continue
                if b.piece_at(cur) == chess.Piece(chess.PAWN, side) and not b.piece_at(home):
                    rev_moves.append(("quiet", home, cur))
            # 2. Reverse rook steps (not touching max_mask!)
            corners = [(chess.A1, (chess.B1, chess.A2)), (chess.H1, (chess.G1, chess.H2))] if side else [
                       (chess.A8, (chess.B8, chess.A7)), (chess.H8, (chess.G8, chess.H7))]
            for c_sq, adjs in corners:
                if max_mask & (1 << c_sq):
                    continue
                if b.piece_at(c_sq) == chess.Piece(chess.ROOK, side):
                    for adj in adjs:
                        if not b.piece_at(adj):
                            rev_moves.append(("quiet", adj, c_sq))
                for adj in adjs:
                    if b.piece_at(adj) == chess.Piece(chess.ROOK, side) and not b.piece_at(c_sq):
                        rev_moves.append(("quiet", c_sq, adj))
            # 3. Reverse knight jumps
            for cur in b.pieces(chess.KNIGHT, side):
                for prev in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[cur] & ~b.occupied):
                    if chess.BB_KNIGHT_ATTACKS[enemy_k] & (1 << prev):
                        continue
                    rev_moves.append(("quiet", prev, cur))

        for kind, fwd_from, fwd_to in rev_moves:
            nb = b.copy(stack=False)
            ncap = cap_undone
            if kind == "cap":
                nb.set_piece_at(fwd_from, nb.remove_piece_at(fwd_to))
                nb.set_piece_at(fwd_to, chess.Piece(chess.KNIGHT, chess.WHITE))
                ncap = True
            else:
                nb.set_piece_at(fwd_from, nb.remove_piece_at(fwd_to))
            nb.turn = side
            # Ensure nb doesn't have side-to-move's opponent in check (already ensured for knights; check sliders!)
            if nb.is_valid() and not nb.was_into_check():
                nk = (nb.board_fen(), nb.turn, ncap)
                ng = g + 1
                if ncap and nb.board_fen() == goal_fen:
                    # Reconstruct!
                    moves = [chess.Move(fwd_from, fwd_to).uci()]
                    cur_k = bk
                    while parent[cur_k] is not None:
                        prev_k, mv_uci = parent[cur_k]
                        moves.append(mv_uci)
                        cur_k = prev_k
                    init_turn = nb.turn
                    games = {}
                    ok_both = True
                    for s in (0, 1):
                        pre = rem[(victim_home, bool(s), init_turn)]
                        full_norm = pre + moves
                        wf = full_norm if s == 1 else [mirror_uci(u) for u in full_norm]
                        try:
                            fb, mrep = verify_white_first_game(wf, target, s, max_mask)
                            games[s] = (wf, fb.halfmove_clock, mrep)
                        except AssertionError:
                            ok_both = False
                            break
                    if ok_both:
                        return {
                            "method": "adv_remove_astar",
                            "mask": max_mask,
                            "s0_uci": games[0][0], "s0_clock": games[0][1], "s0_maxrep": games[0][2],
                            "s1_uci": games[1][0], "s1_clock": games[1][1], "s1_maxrep": games[1][2],
                        }
                if ng < best_g.get(nk, 999999):
                    best_g[nk] = ng
                    parent[nk] = (bk, chess.Move(fwd_from, fwd_to).uci())
                    tie += 1
                    heapq.heappush(pq, (ng + h_fn(nb, ncap), ng, tie, nb, ncap))
    return None


if __name__ == "__main__":
    main()
