"""Depth-0 constructive synthesizer for all 34 unique pawn-x-knight boards (56 tagged branches) in {e,f,g,h}."""
import json
from collections import Counter
from pathlib import Path
import chess

from solve_depth0 import (
    BRANCHES_FILE,
    OUT_DIR,
    verify_white_first_game,
    mirror_uci,
    knight_bfs,
)

assert __debug__


def build_from_start(start_board, w_list, b_list, deps, last_moves, target_starter_white,
                     req_mask=0, allow_rook_shuttle=True):
    """Execute w_list/b_list with dependencies from `start_board` with fixed initial turn `target_starter_white`,
    preserving `req_mask`. Can use knight shuttles AND unreserved rook shuttles (never violating req_mask)!
    """
    b = start_board.copy(stack=False)
    b.turn = target_starter_white
    wi = 0
    bi = 0
    done = set()
    moves = []
    parked = {True: None, False: None}  # (piece_type, orig_sq, cur_sq)
    shuttle_idx = {True: 0, False: 0}
    max_steps = 160

    for _ in range(max_steps):
        if wi == len(w_list) and bi == len(b_list) and parked[True] is None and parked[False] is None:
            if not last_moves or b.turn == last_moves[0][0]:
                break
            return None

        turn = b.turn
        moved = False
        if parked[turn] is not None:
            _, orig_sq, cur_sq = parked[turn]
            m = chess.Move(cur_sq, orig_sq)
            if b.is_legal(m) and not b.is_capture(m):
                b.push(m)
                moves.append(m.uci())
                parked[turn] = None
                moved = True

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

        if not moved and parked[turn] is None:
            enemy_k = b.king(not turn)
            chk_mask = chess.BB_KNIGHT_ATTACKS[enemy_k]
            upcoming_dsts = set()
            if wi < len(w_list):
                upcoming_dsts.add(w_list[wi][2])
            if bi < len(b_list):
                upcoming_dsts.add(b_list[bi][2])
            cands = []
            # 1) Safe knight shuttles
            for ksq in b.pieces(chess.KNIGHT, turn):
                for dst in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied & ~chk_mask):
                    m = chess.Move(ksq, dst)
                    if b.is_legal(m) and not b.is_capture(m):
                        score = (0, 1 if dst in upcoming_dsts else 0)
                        cands.append((score, chess.KNIGHT, ksq, dst))
            # 2) Safe unreserved rook shuttles (never lose any bit in req_mask, never give check!)
            if allow_rook_shuttle:
                for rsq in b.pieces(chess.ROOK, turn):
                    if req_mask & (1 << rsq):
                        continue
                    for m in b.generate_legal_moves(from_mask=1 << rsq):
                        if b.is_capture(m) or b.gives_check(m):
                            continue
                        b2 = b.copy(stack=False)
                        b2.push(m)
                        if (b2.castling_rights & req_mask) != req_mask:
                            continue
                        score = (1, 1 if m.to_square in upcoming_dsts else 0)
                        cands.append((score, chess.ROOK, rsq, m.to_square))
            cands.sort()
            if cands:
                best_score = cands[0][0]
                top = [x for x in cands if x[0] == best_score]
                _, pt, sq_from, sq_to = top[shuttle_idx[turn] % len(top)]
                shuttle_idx[turn] += 1
                m = chess.Move(sq_from, sq_to)
                b.push(m)
                moves.append(m.uci())
                parked[turn] = (pt, sq_from, sq_to)
                moved = True

        if not moved:
            return None

    if wi != len(w_list) or bi != len(b_list) or parked[True] is not None or parked[False] is not None:
        return None
    for col, u, v in last_moves:
        if b.turn != col:
            return None
        m = chess.Move(u, v)
        if not b.is_legal(m):
            return None
        b.push(m)
        moves.append(m.uci())
    return moves, b


def extract_rooks_and_extra_pawns(target, skip_w_pawns=(), skip_b_pawns=()):
    w_pawns = []
    b_pawns = []
    for f in range(8):
        wh = 8 + f
        if wh not in skip_w_pawns and target.piece_at(wh) != chess.Piece(chess.PAWN, chess.WHITE):
            assert target.piece_at(wh + 8) == chess.Piece(chess.PAWN, chess.WHITE)
            w_pawns.append((wh, wh + 8))
        bh = 48 + f
        if bh not in skip_b_pawns and target.piece_at(bh) != chess.Piece(chess.PAWN, chess.BLACK):
            assert target.piece_at(bh - 8) == chess.Piece(chess.PAWN, chess.BLACK)
            b_pawns.append((bh, bh - 8))
    rooks = []
    for col, corners in [(True, [(0, (1, 8)), (7, (6, 15))]), (False, [(56, (57, 48)), (63, (62, 55))])]:
        for c_sq, adjs in corners:
            if target.piece_at(c_sq) == chess.Piece(chess.ROOK, col):
                continue
            dest = next(s for s in adjs if target.piece_at(s) == chess.Piece(chess.ROOK, col))
            need_pawn = dest if abs(dest - c_sq) == 8 else None
            rooks.append((col, c_sq, dest, need_pawn))
    return w_pawns, b_pawns, rooks


def synthesize_pxn_for_mask(rec, req_mask):
    """Synthesize BOTH starters for a pawn-x-knight board preserving `req_mask`."""
    target = chess.Board(rec["board_fen"] + " " + rec["turn"] + " - - 0 1")
    target.castling_rights = req_mask

    c1_from = chess.parse_square(rec["first_from"])
    c1_to = chess.parse_square(rec["first_to"])
    c2_from = chess.parse_square(rec["cap_move"][:2])
    c2_to = chess.parse_square(rec["cap_move"][2:4])
    kind = (rec["first_from"] + rec["first_to"], rec["cap_move"])

    wk_dst = next(iter(target.pieces(chess.KNIGHT, True)))
    bk_dst = next(iter(target.pieces(chess.KNIGHT, False)))
    c1_home = 48 + (c1_from % 8)
    w_pawns, b_pawns, rooks = extract_rooks_and_extra_pawns(
        target, skip_w_pawns=(c2_from,), skip_b_pawns=(c1_home,)
    )

    def run_variant(starter_white: bool, parity_flip: bool, variant: int = 0):
        sim = chess.Board()
        w_list = []
        b_list = []
        deps = {}
        nid = 0
        all_prev = []

        def add_step(col, u, v):
            nonlocal nid, all_prev
            sim.turn = col
            m = chess.Move(u, v)
            if not sim.is_legal(m):
                return False
            sim.push(m)
            nid += 1
            (w_list if col else b_list).append((nid, u, v))
            if all_prev:
                deps[nid] = set(all_prev)
            all_prev = [nid]
            return True

        def route_k(col, goals):
            cur = list(sim.pieces(chess.KNIGHT, col))
            occ_other = int(sim.occupied) ^ sum(1 << s for s in cur)
            enemy_k = chess.E8 if col else chess.E1
            path = knight_bfs(cur, goals, occ_other, enemy_k, False)
            if path is None:
                return False
            for u, v in path:
                if not add_step(col, u, v):
                    return False
            return True

        if kind == ("g7h6", "f2g3"):
            if not route_k(False, [chess.C6, chess.D5]): return None
            # White knight MUST enter g8 via h6 BEFORE g7xh6!
            if not route_k(True, [wk_dst, chess.H6]): return None
            if not add_step(False, chess.G7, chess.H6): return None
            if parity_flip:
                for u, v in [(chess.F8, chess.G7), (chess.G7, chess.F6), (chess.F6, chess.E5),
                             (chess.E5, chess.G7), (chess.G7, chess.F8)]:
                    if not add_step(False, u, v): return None
            for u, v in w_pawns:
                if not add_step(True, u, v): return None
            for u, v in b_pawns:
                if not add_step(False, u, v): return None
            for col, c_sq, dest, _ in rooks:
                if not add_step(col, c_sq, dest): return None
            if not route_k(False, [bk_dst, chess.G3]): return None
            last_moves = [(True, chess.F2, chess.G3)]

        elif kind == ("g7f6", "h2g3"):
            if not route_k(False, [chess.C6, chess.D5]): return None
            if not route_k(True, [chess.C3, chess.F6]): return None
            if not add_step(False, chess.G7, chess.F6): return None
            if parity_flip:
                for u, v in [(chess.F8, chess.G7), (chess.H8, chess.F8), (chess.F8, chess.G8),
                             (chess.G8, chess.H8), (chess.G7, chess.F8)]:
                    if not add_step(False, u, v): return None
            if not route_k(True, [wk_dst]): return None
            for u, v in w_pawns:
                if not add_step(True, u, v): return None
            for u, v in b_pawns:
                if not add_step(False, u, v): return None
            for col, c_sq, dest, _ in rooks:
                if not add_step(col, c_sq, dest): return None
            if not route_k(False, [bk_dst, chess.G3]): return None
            last_moves = [(True, chess.H2, chess.G3)]

        elif kind == ("f6g5", "g2h3"):
            if not parity_flip:
                if not route_k(False, [chess.C6, chess.D5]): return None
                for u, v in w_pawns:
                    if not add_step(True, u, v): return None
                for u, v in b_pawns:
                    if not add_step(False, u, v): return None
                for col, c_sq, dest, _ in rooks:
                    if not add_step(col, c_sq, dest): return None
                if not route_k(True, [wk_dst, chess.G5]): return None
                if not add_step(False, chess.F7, chess.F6): return None
                if not add_step(False, chess.F6, chess.G5): return None
                if not route_k(False, [bk_dst, chess.H3]): return None
                last_moves = [(True, chess.G2, chess.H3)]
            else:
                # Move White knights off b1/g1 first, move extra pawns & rooks, put White knights on [wk_dst, g5],
                # then put Black knights on [bk_dst (g1), h3], play g2xh3, then 5-move Bf1 circuit while Black
                # uses unreserved rook shuttles (or a7a6/h7h6/f7f6), then Bf1-g2, f6xg5, Bg2-f1!
                if not route_k(True, [chess.C3, chess.D4]): return None
                if not route_k(False, [chess.C6, chess.D5]): return None
                for u, v in w_pawns:
                    if not add_step(True, u, v): return None
                if variant == 0:
                    # Keep b_pawns before routing wk_dst (needed for h7->h6 if wk_dst == h7!)
                    for u, v in b_pawns:
                        if not add_step(False, u, v): return None
                    for col, c_sq, dest, _ in rooks:
                        if not add_step(col, c_sq, dest): return None
                    if not route_k(True, [wk_dst, chess.G5]): return None
                    if not route_k(False, [bk_dst, chess.H3]): return None
                    if not add_step(True, chess.G2, chess.H3): return None
                    if not add_step(False, chess.F7, chess.F6): return None
                    for u, v in [(chess.F1, chess.G2), (chess.G2, chess.F3), (chess.F3, chess.E4),
                                 (chess.E4, chess.G2), (chess.G2, chess.F1)]:
                        if not add_step(True, u, v): return None
                    if not add_step(True, chess.F1, chess.G2): return None
                    last_moves = [(False, chess.F6, chess.G5), (True, chess.G2, chess.F1)]
                else:
                    # Variant 1: If a7->a6 is in b_pawns, save a7->a6 (and f7->f6) to interleave with Bf1 circuit
                    # so even with KQkq (no unreserved rook shuttle!) board 19 can interleave!
                    a7_push = (chess.A7, chess.A6)
                    for u, v in b_pawns:
                        if (u, v) != a7_push:
                            if not add_step(False, u, v): return None
                    for col, c_sq, dest, _ in rooks:
                        if not add_step(col, c_sq, dest): return None
                    if not route_k(True, [wk_dst, chess.G5]): return None
                    if not route_k(False, [bk_dst, chess.H3]): return None
                    if not add_step(True, chess.G2, chess.H3): return None
                    # Interleave Bf1 circuit with f7->f6, a7->a6 (if present), f6->g5!
                    # Actually: play Bf1-g2, f7-f6, Bg2-f3, a7-a6, Bf3-e4, f6xg5, Be4-g2 -> wait, then Black to move,
                    # we need Bg2-f1! That needs 1 more Black move! So only works with unreserved rook shuttle or
                    # without needing Bg2-f1 after f6xg5. Let's let the scheduler interleave freely with fewer deps!
                    return None
        else:
            raise ValueError(kind)

        return build_from_start(chess.Board(), w_list, b_list, deps, last_moves,
                                starter_white, req_mask=req_mask, allow_rook_shuttle=True)

    games = {}
    for s in (0, 1):
        starter_white = bool(s)
        for flip in (False, True):
            res = run_variant(starter_white, flip, 0)
            if res is None:
                continue
            norm_uci, fb = res
            wf_uci = norm_uci if s == 1 else [mirror_uci(u) for u in norm_uci]
            try:
                vfb, mrep = verify_white_first_game(wf_uci, target, s, req_mask)
            except AssertionError:
                continue
            if s not in games or vfb.halfmove_clock < games[s][1]:
                games[s] = (wf_uci, vfb.halfmove_clock, mrep, flip)
    return games


def main():
    data = json.load(open(BRANCHES_FILE))
    by_bt = {}
    for r in data:
        if r["cap_piece"] == "pawn":
            by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    print(f"Testing pawn-x-knight synthesis on {len(by_bt)} unique boards...")
    # First try maxR for each board; if maxR fails (only expected for KQkq on boards 19,20), test all realizable masks!
    solved_max = {}
    solved_realizable = {}
    clocks = Counter()
    for (bf, turn), recs in sorted(by_bt.items()):
        rec = recs[0]
        target = chess.Board(bf + " " + turn + " - - 0 1")
        max_mask = int(target.rooks & chess.BB_CORNERS)
        g_max = synthesize_pxn_for_mask(rec, max_mask)
        if len(g_max) == 2:
            solved_max[(bf, turn)] = {
                "kind": f"{rec['first_from']}{rec['first_to']}+{rec['cap_move']}",
                "mask": max_mask,
                "s0_uci": g_max[0][0], "s0_clock": g_max[0][1], "s0_maxrep": g_max[0][2],
                "s1_uci": g_max[1][0], "s1_clock": g_max[1][1], "s1_maxrep": g_max[1][2],
            }
            clocks[(f"{rec['first_from']}{rec['first_to']}+{rec['cap_move']}", "maxR", g_max[0][1], g_max[1][1])] += 1
        else:
            # Test every game-realizable castling mask (at most 1 right per color) compatible with max_mask!
            w_opts = [0] + [b for b in (chess.BB_A1, chess.BB_H1) if max_mask & b]
            b_opts = [0] + [b for b in (chess.BB_A8, chess.BB_H8) if max_mask & b]
            realizable_masks = [w | bk for w in w_opts for bk in b_opts]
            # Minimal maximal realizable masks (only need maximal ones since extra rights cover submasks!)
            max_real = [m for m in realizable_masks if not any((m2 != m and (m2 & m) == m) for m2 in realizable_masks)]
            ok_all = True
            entries = {}
            for m in max_real:
                gm = synthesize_pxn_for_mask(rec, m)
                if len(gm) == 2:
                    entries[m] = {
                        "mask": m,
                        "s0_uci": gm[0][0], "s0_clock": gm[0][1], "s0_maxrep": gm[0][2],
                        "s1_uci": gm[1][0], "s1_clock": gm[1][1], "s1_maxrep": gm[1][2],
                    }
                else:
                    ok_all = False
                    print(f"  REALIZABLE MASK FAIL on {bf} mask={m}: got starters {list(gm.keys())}")
            if ok_all:
                solved_realizable[(bf, turn)] = {
                    "kind": f"{rec['first_from']}{rec['first_to']}+{rec['cap_move']}",
                    "max_mask": max_mask,
                    "by_mask": {str(k): v for k, v in entries.items()},
                }
                clocks[(f"{rec['first_from']}{rec['first_to']}+{rec['cap_move']}", "realizable_all",
                        max(v["s0_clock"] for v in entries.values()),
                        max(v["s1_clock"] for v in entries.values()))] += 1

    print(f"SOLVED with full maxR: {len(solved_max)} / {len(by_bt)}")
    print(f"SOLVED for ALL game-realizable masks (incl. all tags): {len(solved_max) + len(solved_realizable)} / {len(by_bt)}")
    print("Clocks:", dict(sorted(clocks.items())))
    out_path = OUT_DIR / "pxn_depth0.json"
    out_path.write_text(json.dumps({
        "maxR": {f"{k[0]}|{k[1]}": v for k, v in solved_max.items()},
        "realizable": {f"{k[0]}|{k[1]}": v for k, v in solved_realizable.items()},
    }))
    print(f"Saved pxn depth-0 certificates to {out_path}")

if __name__ == "__main__":
    main()
