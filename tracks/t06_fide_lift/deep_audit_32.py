#!/usr/bin/env python3
"""
Deep audit & clock-repair analysis for Checkmate-32:
1. Exact max clock across all 8 castling tags + tag 00 logs.
2. Inspect the 200 non-zero clock a5/h5 rows in Checkmate-Starting-Order/certificates.csv.
3. Check if any triangle.csv (198) rows can achieve clock 0 (or prove lower bound).
4. Check continuations.csv & next.csv: can quiet-tail joins be upgraded to pawn-ending (clock 0)?
5. Check chess 2.0.0 _transposition_key() exact FIDE repetition behavior.
"""
import csv
import pathlib
from collections import Counter, defaultdict
import chess

assert __debug__

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CSO = BASE / "Checkmate-Starting-Order"
CC = BASE / "Checkmate-Castling"


def check_chess_fide_semantics():
    print("=" * 72)
    print("0. chess==2.0.0 FIDE SEMANTICS CHECK")
    print("=" * 72)
    b = chess.Board()
    print("Initial _transposition_key():", b._transposition_key())
    # Check EP sensitivity: push e2e4 (no legal ep) vs e2e4 a7a6 e4e5 d7d5 (legal ep!)
    b1 = chess.Board()
    b1.push_uci("e2e4")
    print("After 1.e4 (no legal EP): ep_square =", b1.ep_square, "has_legal_ep =", b1.has_legal_en_passant(), "key[3] =", b1._transposition_key()[3])
    b2 = chess.Board()
    for u in ["e2e4", "a7a6", "e4e5", "d7d5"]:
        b2.push_uci(u)
    print("After 1.e4 a6 2.e5 d5 (legal EP): ep_square =", b2.ep_square, "has_legal_ep =", b2.has_legal_en_passant(), "key[3] =", b2._transposition_key()[3])
    # Check 75-move mate precedence on ply 150!
    # Construct a simple Fool's Mate after 148 quiet plies (knight shuffling)!
    # Wait: Fool's mate needs pawn moves, so do pawn moves first, then 149 quiet plies, then Qh4# on ply 150!
    bm = chess.Board()
    for u in ["f2f3", "e7e5", "g2g4"]:
        bm.push_uci(u)
    assert bm.halfmove_clock == 0
    # 74 full cycles of Nb1-a3-b1 / Nb8-a6-b8 would repeat 5-fold, so check halfmove_clock=149 directly via FEN
    bm_fen = bm.fen().split()
    bm_fen[4] = "149"
    bm2 = chess.Board(" ".join(bm_fen))
    assert not bm2.is_seventyfive_moves()
    bm2.push_uci("d8h4")
    assert bm2.halfmove_clock == 150
    assert bm2.is_checkmate()
    assert not bm2.is_seventyfive_moves(), "Mate on ply 150 MUST take precedence over 75-move draw!"
    out = bm2.outcome(claim_draw=False)
    print(f"Ply-150 mate precedence test: clock={bm2.halfmove_clock}, checkmate={bm2.is_checkmate()}, is_75={bm2.is_seventyfive_moves()}, outcome={out}")
    # Now check non-mate on ply 150
    bm3 = chess.Board(" ".join(bm_fen))
    bm3.push_uci("b8a6")
    assert bm3.halfmove_clock == 150
    assert bm3.is_seventyfive_moves()
    print(f"Ply-150 non-mate test: clock={bm3.halfmove_clock}, is_75={bm3.is_seventyfive_moves()}, outcome={bm3.outcome(claim_draw=False)}")


def check_all_bfs_bounds():
    print("\n" + "=" * 72)
    print("1. EXACT PER-(TAG, DEST) MAX CLOCK BOUNDS ACROSS ALL 9 TAGS")
    print("=" * 72)
    # Seed clocks from starts(z) in Checkmate-Starting-Order / Checkmate-Castling:
    # Note: in full.cpp / rights.cpp, BOTH turns (0 and 1) are seeded at clock 0 in the BFS!
    # So the TRUE initial clock of a seed with turn t is:
    #   z < 40 (double push a5..h5): turn=1 -> 0, turn=0 -> 1
    #   z in {41,42,43,44,46} (b6,c6,d6,e6,g6): turn=1 -> 6, turn=0 -> 7
    #   z == 45 (f6): turn=1 -> 14, turn=0 -> 15
    # What about extra anchors in full.cpp / rights.cpp?
    #   dest=38 (g5): pre[m] (both turns!) + split g7-g6 / w / g6-g5 -> ends with pawn move g6-g5 -> clock=0!
    #   dest=41 (b6), 46 (g6):
    #     anchor 1 (line 114/137): pre[m] + b7-b6 + bishop triangle -> clock=6 (turn=1)
    #     anchor 2 (line 120/143): edge pawn step a7-a6/h7-h6 + rook transfer via b7/g7 to a7/h7 (2 Upper moves = 4 plies after edge pawn step!) -> wait: check exact moves!
    #       In README: "makes the edge pawn step, then transfers the rook via b7/g7 to a7/h7, interleaved with four lower waiting moves" -> wait: 2 rook moves (b8-b7, b7-a7) = 3 or 4 quiet plies after a7-a6 -> clock <= 4!
    seed_max = {}
    for z in range(32, 40):
        seed_max[z] = 1  # turn=0 seed has clock 1, turn=1 has clock 0
    for z in (41, 42, 43, 44, 46):
        seed_max[z] = 7  # turn=0 seed has clock 7, turn=1 has clock 6
    seed_max[45] = 15    # turn=0 seed has clock 15, turn=1 has clock 14

    # Check tag 00
    worst_00 = (0, None)
    print("Tag 00 (Checkmate-Starting-Order):")
    for row in (CSO / "expected.log").read_text().splitlines()[1:]:
        z, anc, allst, depth, tot, miss, _ = map(int, row.split())
        # Note: target always has turn=1! If BFS path has odd length from turn=0 seed, seed clock = seed_max[z] and depth <= depth.
        # Wait: parity of BFS path: from turn=0 seed to turn=1 target, path length is odd (so <= depth if depth odd, else depth-1);
        # from turn=1 seed to turn=1 target, path length is even (so seed clock = seed_max[z]-1, len <= depth).
        # Conservative exact upper bound:
        ub_from_t1 = (seed_max[z] - 1) + (depth if depth % 2 == 0 else depth - 1)
        ub_from_t0 = seed_max[z] + (depth if depth % 2 == 1 else depth - 1)
        ub = max(ub_from_t1, ub_from_t0)
        if ub > worst_00[0]:
            worst_00 = (ub, (chess.square_name(z), seed_max[z], depth))
        print(f"  {chess.square_name(z)} (z={z}): depth={depth}, seed_max={seed_max[z]}, exact_BFS_clock_UB={ub}")
    print(f"  => Tag 00 worst BFS clock UB = {worst_00[0]} at {worst_00[1]}")

    # Check 8 castling tags
    worst_cast = (0, None)
    by_dest_worst = defaultdict(int)
    fast_dests = set()
    for tag_dir in sorted((CC / "results").iterdir()):
        if not tag_dir.is_dir():
            continue
        tag = tag_dir.name
        for logf in sorted(tag_dir.glob("*.log")):
            if logf.name == "0.log":
                continue
            vals = list(map(int, logf.read_text().split()))
            if not vals:
                continue
            z, anc, allst, depth, tot, miss, _ = vals
            if depth == 0:
                fast_dests.add((tag, chess.square_name(z)))
                # fast.cpp! Check exact bound:
                # double push z<40: once=0, upperback(1)=+2 -> clock <= 2!
                # single push z in {43,44} (d6,e6): once=6, retract(1,1) or upperback(1) -> clock <= 10!
                ub = 2 if z < 40 else 10
            else:
                ub_from_t1 = (seed_max[z] - 1) + (depth if depth % 2 == 0 else depth - 1)
                ub_from_t0 = seed_max[z] + (depth if depth % 2 == 1 else depth - 1)
                ub = max(ub_from_t1, ub_from_t0)
            by_dest_worst[chess.square_name(z)] = max(by_dest_worst[chess.square_name(z)], ub)
            if ub > worst_cast[0]:
                worst_cast = (ub, (tag, chess.square_name(z), depth))
    print(f"Castling 8 tags worst BFS/fast clock UB = {worst_cast[0]} at {worst_cast[1]}")
    print("  Worst clock UB by dest across 8 castling tags:", dict(sorted(by_dest_worst.items())))
    print(f"  Number of (tag, dest) handled by fast.cpp (much tighter clock!): {len(fast_dests)}")


def inspect_cso_a5_h5():
    print("\n" + "=" * 72)
    print("2. INSPECTING a5/h5 NON-ZERO CLOCK ROWS IN certificates.csv")
    print("=" * 72)
    with open(CSO / "certificates.csv") as f:
        rows = list(csv.reader(f))[1:]
    a5_nonzero = []
    for row in rows:
        z = int(row[0])
        if z not in (32, 39):
            continue
        clocks = []
        for t in (0, 1):
            b = chess.Board()
            for u in row[4 + t].split():
                mv = chess.Move.from_uci(u)
                if t == 0:
                    mv = chess.Move(mv.from_square ^ 56, mv.to_square ^ 56)
                b.push(mv)
            clocks.append(b.halfmove_clock)
        if max(clocks) > 0:
            a5_nonzero.append((z, int(row[1]), clocks, row[4], row[5]))
    print(f"Total a5/h5 rows with max(clock_0, clock_1) > 0: {len(a5_nonzero)}")
    by_conf = Counter((z, conf // 1 % 5 if z == 32 else conf // 5 % 5, tuple(cl)) for z, conf, cl, _, _ in a5_nonzero)
    print("  Breakdown by (dest, rook_digit_on_that_wing, (c0, c1)):")
    for k, v in sorted(by_conf.items()):
        print(f"    {k}: {v}")
    # Print one example of clock=1 and one example of clock=8
    for target_c in (1, 8):
        for z, conf, cl, p0, p1 in a5_nonzero:
            if max(cl) == target_c:
                print(f"  Sample clock={target_c} (z={chess.square_name(z)}, conf={conf}, clocks={cl}):")
                print(f"    upper_first: {p0}")
                print(f"    lower_first: {p1}")
                break


def inspect_triangle_and_continuations():
    print("\n" + "=" * 72)
    print("3. INSPECTING triangle.csv (198) & continuations.csv / next.csv")
    print("=" * 72)
    with open(CC / "forced.csv") as f:
        forced = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f:
        tri = list(csv.reader(f))
    # Check what boundary move z and reply m appear in triangle.csv!
    tri_pairs = Counter()
    for case_s, mv_s, seq_s in tri:
        i = int(case_s)
        tag = forced[i][0]
        z = int(forced[i][1])
        tri_pairs[(tag, chess.square_name(z), mv_s)] += 1
    print("triangle.csv (198 rows) by (tag, boundary_dest, lower_reply):")
    for k, v in sorted(tri_pairs.items()):
        print(f"  {k}: {v}")

    # Wait: in triangle.csv, can the 7-move sequence be reordered so that EITHER b or m is LAST (clock=0)?
    # Check: at pre-root, it is Lower's turn (opposite starter!).
    # After [m, b], it is Upper's turn! Wait: in forced root, Upper played b (clock=0), then Lower played m (clock=0) -> Upper to move!
    # In triangle.csv, sequence length is 7 (ODD): starts with Lower to move -> ends with Upper to move!
    # The moves are: Lower m (pawn), Upper b (pawn), Lower slider1, Upper wait, Lower slider2, Upper wait^-1, Lower slider3 (5 quiet plies after b)!
    # Can Lower play m LAST? If Lower plays m last, then BEFORE m it is Lower to move, and AFTER m it is Upper to move!
    # Wait: to play m LAST, Upper MUST break parity BEFORE m using Upper's own slider after b!
    # Let's check for EVERY ONE of the 198 triangle.csv rows whether Upper can do a 3-move or 5-move slider circuit AFTER b and BEFORE m!
    def rights_mask(p):
        return sum(chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)] for a, q in enumerate(p) if q != "0")

    repaired_tri = 0
    for case_s, mv_s, seq_s in tri:
        i = int(case_s)
        p = forced[i][0]
        z = int(forced[i][1])
        root_b = chess.Board(forced[i][6] + " w - - 0 1")
        root_b.castling_rights = rights_mask(p)
        target_b = root_b.copy(stack=False)
        target_b.push_uci(mv_s)

        # Pre-root board with Lower (White) to move (opposite starter!)
        pre = root_b.copy(stack=False)
        pre.set_piece_at(z + 8, pre.remove_piece_at(z))
        pre.turn = chess.WHITE
        # Try: Lower reversible wait w, Upper b, Lower w^-1, Upper slider circuit (3 or 5 moves) interleaved with w/w^-1, ..., Lower mv_s!
        # Wait: if Lower plays w (1), Upper b (2), Lower w^-1 (3), Upper s1 (4), Lower w (5), Upper s2 (6), Lower w^-1 (7), Upper s3 (8), Lower mv_s (9) -> 9 plies (ODD!), ends with Upper to move AND clock == 0!!
        # Let's test ALL possible legal reversible waits w for Lower and slider triangles/5-circuits for Upper!
        b_mv = chess.Move(z + 8, z)
        circuits = {
            41: [["c8b7", "b7a6", "a6c8"], ["c8a6", "a6b7", "b7c8"], ["c8b7", "b7c6", "c6d5", "d5b7", "b7c8"], ["c8b7", "b7d5", "d5c6", "c6b7", "b7c8"]],
            42: [["d8c7", "c7b6", "b6d8"], ["d8b6", "b6c7", "c7d8"]],
            46: [["f8g7", "g7h6", "h6f8"], ["f8h6", "h6g7", "g7f8"], ["f8g7", "g7f6", "f6e5", "e5g7", "g7f8"], ["f8g7", "g7e5", "e5f6", "f6g7", "g7f8"]],
            32: [], 37: [], 39: [],
        }
        found = False
        # Also if z < 40 (double push a5/f5/h5), wait: z+8->z was a SINGLE step from a6/f6/h6, can't split!
        for circ in circuits.get(z, []):
            # Try all legal quiet reversible waits of Lower from pre
            for w in pre.legal_moves:
                if pre.is_capture(w) or pre.is_castling(w) or pre.piece_type_at(w.from_square) == chess.PAWN:
                    continue
                if pre.castling_rights & chess.BB_SQUARES[w.from_square]:
                    continue
                if pre.piece_type_at(w.from_square) == chess.KING and pre.has_castling_rights(chess.WHITE):
                    continue
                w_rev = chess.Move(w.to_square, w.from_square)
                # Build sequence: w, b_mv, w_rev, c[0], w, c[1], w_rev, c[2], ..., mv_s
                seq = [w, b_mv]
                for idx_c, cm in enumerate(circ):
                    seq.append(w_rev if idx_c % 2 == 0 else w)
                    seq.append(chess.Move.from_uci(cm))
                # After odd number of circuit moves (3 or 5), last Lower move was w_rev (idx_c=0->w_rev, 1->w, 2->w_rev), so Lower pieces are BACK!
                seq.append(chess.Move.from_uci(mv_s))
                tmp = pre.copy(stack=False)
                ok = True
                for mv in seq:
                    if not tmp.is_legal(mv) or tmp.is_capture(mv):
                        ok = False
                        break
                    tmp.push(mv)
                if ok and tmp.board_fen() == target_b.board_fen() and tmp.turn == target_b.turn and tmp.castling_rights == target_b.castling_rights and tmp.halfmove_clock == 0:
                    found = True
                    break
            if found:
                break
        if found:
            repaired_tri += 1
    print(f"triangle.csv clock-0 repair test: {repaired_tri} / {len(tri)} repaired to clock == 0 (simple wait + Upper slider circuit)")


if __name__ == "__main__":
    check_chess_fide_semantics()
    check_all_bfs_bounds()
    inspect_cso_a5_h5()
    inspect_triangle_and_continuations()
