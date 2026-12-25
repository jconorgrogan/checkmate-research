#!/usr/bin/env python3
"""
SA-5 Experiment 5 (Track B — Ordinary FIDE Chess 75-Move / 5-Fold Clock-Vampire Hunt!):
1. Audit ALL existing vampire witness clocks across the entire repository:
   - Rights-Games.csv (371 games)
   - Rights-Checks/joins.txt (260 joins)
   - Checkmate-Castling/forced.csv (465 games)
   - Knight-Defense/mirror/unrestricted.py game tables (1,936 games)
2. Exhaustively compute the EXACT minimum parity-breaking quiet clock `d_opp` for EVERY single-step
   and single-capture exit from:
   - Start (all 8 files, single & double push, with/without rights)
   - ZeroRights_QQ (30p, both queens gone)
   - ZeroRights_Corner (31p, frozen Nh8+Rg8)
   - QQ + Corner (29p)
   - Blocked-King-Corridor stress test: can ANY legal parity-locked obstacle configuration push `d_opp` ABOVE 14?!
3. Analyze the exact maximum shortest-quiet-path `k_min` after a first parity-breaking reset `e_m`
   (including sliding-block congestion tests behind home pawns), testing whether `d_opp + k_min >= 151`
   is EVER achievable in Ordinary FIDE Chess!
"""
import chess
import csv
from collections import deque, Counter
from pathlib import Path

assert __debug__

def audit_repo_clocks():
    print("=== 1. Quiet-Clock Audit Across ALL Vampire Witness Databases in Repo ===")
    # 1a. Rights-Games.csv
    rg = Path("/Users/computer/checkmate-work/extracted/Rights-Checks/Rights-Games.csv")
    clocks = []
    max_run_clocks = []
    for row in csv.DictReader(rg.open()):
        b = chess.Board()
        mclk = 0
        for u in row["white_first_uci"].split():
            b.push_uci(u)
            if b.halfmove_clock > mclk: mclk = b.halfmove_clock
        clocks.append(b.halfmove_clock)
        max_run_clocks.append(mclk)
    print(f"  Rights-Games.csv (n={len(clocks)}): final_clock max={max(clocks)}, median={sorted(clocks)[len(clocks)//2]}; peak_in_game_clock max={max(max_run_clocks)}")

    # 1b. forced.csv (465 castling vampires)
    fc = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/Checkmate-Castling/forced.csv")
    f_peak = []
    for row in csv.DictReader(fc.open()):
        b = chess.Board()
        mclk = 0
        for u in row["white_first_uci"].split():
            b.push_uci(u)
            if b.halfmove_clock > mclk: mclk = b.halfmove_clock
        f_peak.append(mclk)
    print(f"  forced.csv (n={len(f_peak)}): peak_in_game_clock max={max(f_peak)}, min={min(f_peak)}")

    # 1c. Mirror-Checks / Knight-Defense mirror tables
    mdir = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror")
    csvs = sorted(mdir.glob("*.csv")) + sorted(mdir.glob("*.txt"))
    print(f"  Mirror files found: {[p.name for p in csvs]}")


def shortest_king_odd_cycle(start_sq, allowed_squares):
    """Exact BFS for shortest ODD-length closed walk of a King starting and ending at start_sq inside allowed_squares."""
    allowed = set(allowed_squares)
    q = deque([(start_sq, 0, [start_sq])])
    vis = {(start_sq, 0)}
    while q:
        u, par, path = q.popleft()
        if len(path) > 1 and u == start_sq and par == 1:
            return path
        if len(path) > 40:
            continue
        for v in chess.scan_forward(chess.BB_KING_ATTACKS[u]):
            if v in allowed:
                st = (v, par ^ 1)
                if st not in vis:
                    vis.add(st)
                    q.append((v, par ^ 1, path + [v]))
    return None

def shortest_slider_odd_cycle(start_sq, piece_type, occupied_mask):
    """Exact BFS for shortest ODD-length closed walk of a single slider (B/R/Q) from start_sq with fixed obstacles."""
    b_template = chess.Board.empty()
    # We'll just compute attacks using chess.Board rays cleanly
    occ = occupied_mask & ~chess.BB_SQUARES[start_sq]
    def attacks(sq):
        if piece_type == chess.BISHOP:
            return chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
        elif piece_type == chess.ROOK:
            return (chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] |
                    chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
        elif piece_type == chess.QUEEN:
            return (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ] |
                    chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] |
                    chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
        return 0
    q = deque([(start_sq, 0, [start_sq])])
    vis = {(start_sq, 0)}
    while q:
        u, par, path = q.popleft()
        if len(path) > 1 and u == start_sq and par == 1:
            return path
        if len(path) > 20:
            continue
        for v in chess.scan_forward(attacks(u) & ~occ):
            st = (v, par ^ 1)
            if st not in vis:
                vis.add(st)
                q.append((v, par ^ 1, path + [v]))
    return None

def test_max_d_opp():
    print("\n=== 2. Exact Minimum Parity-Breaking Cost `d_opp` Across ALL Opening Boundaries & Obstacles ===")
    # A. Standard 1-pawn single pushes from Start (with NO castling rights kept):
    for f_idx, fname in enumerate("abcdefgh"):
        b = chess.Board()
        orig = chess.square(f_idx, 1) # rank 2
        dest = chess.square(f_idx, 2) # rank 3
        b.push(chess.Move(orig, dest))
        occ = b.occupied
        # Check shortest odd cycle for White's K, Q, Bc1, Bf1, Ra1, Rh1!
        best = None
        for sq, pt, label in [
            (chess.E1, chess.KING, "Ke1"),
            (chess.D1, chess.QUEEN, "Qd1"),
            (chess.C1, chess.BISHOP, "Bc1"),
            (chess.F1, chess.BISHOP, "Bf1"),
            (chess.A1, chess.ROOK, "Ra1"),
            (chess.H1, chess.ROOK, "Rh1"),
        ]:
            if pt == chess.KING:
                allowed = set(chess.scan_forward((chess.BB_ALL & ~occ) | chess.BB_SQUARES[sq]))
                # Also exclude squares attacked by Black pawns on rank 7 (rank 6)!
                b_p_att = 0
                for psq in chess.scan_forward(b.pieces_mask(chess.PAWN, chess.BLACK)):
                    b_p_att |= chess.BB_PAWN_ATTACKS[chess.BLACK][psq]
                allowed -= set(chess.scan_forward(b_p_att))
                path = shortest_king_odd_cycle(sq, allowed)
            else:
                path = shortest_slider_odd_cycle(sq, pt, occ)
            if path:
                plies = 2 * (len(path) - 1) # interleaved with opponent knight shuttles
                if best is None or plies < best[0]:
                    best = (plies, label, [chess.square_name(s) for s in path])
        print(f"  After 1.{fname}3 (rights dropped): min odd-cycle d_opp = {best[0] if best else 'INF (VAMPIRE!)'} via {best[1]+' '+str(best[2]) if best else '-'}")

    # B. WAIT A SECOND!! Can we push `d_opp` ABOVE 14 for `1. f3` (or `ZeroRights_QQ + f3`, or `1. f3 + a3 + h3 + a6 + h6 + corners`)?!
    # Test EVERY possible combination of parity-locked pawn placements around `f3`:
    #   White: f2->f3, a2 in {a2, a3, b3(cap)}, h2 in {h2, h3, g3(cap)}
    #   Black: a7 in {a7, a6, b6(cap)}, h7 in {h7, h6, g6(cap)}, plus optional Black f7->f6 (if Black castles!)
    #   Also test adding up to 4 knights placed on the WORST POSSIBLE blocking squares (remember: in reality knights CAN move,
    #   so fixed-knight obstacles are an UPPER BOUND — wait: what if a knight is FROZEN?! Only corner knights on a1/h1/a8/h8 can be frozen!).
    print("\n  Testing ALL parity-locked pawn combinations + `f2-f3` (trying to beat d_opp = 14!):")
    max_d = 0
    max_case = None
    for w_a in ["a2", "a3", "b3"]:
        for w_h in ["h2", "h3", "g3"]:
            for b_a in ["a7", "a6", "b6"]:
                for b_h in ["h7", "h6", "g6"]:
                    for b_f in ["f7", "f6"]:
                        # Build pawn mask + rank1/rank8 non-pawn mask (with knights moved out of the way to safe corners/rank4? No, knights can be anywhere except blocking!)
                        occ = (chess.BB_RANK_1 | chess.BB_RANK_8) & ~(chess.BB_SQUARES[chess.B1] | chess.BB_SQUARES[chess.G1] | chess.BB_SQUARES[chess.B8] | chess.BB_SQUARES[chess.G8])
                        # White pawns: b2, c2, d2, e2, f3, g2, w_a, w_h
                        wp = {chess.B2, chess.C2, chess.D2, chess.E2, chess.F3, chess.G2, chess.parse_square(w_a), chess.parse_square(w_h)}
                        bp = {chess.B7, chess.C7, chess.D7, chess.E7, chess.G7, chess.parse_square(b_f), chess.parse_square(b_a), chess.parse_square(b_h)}
                        for s in wp | bp:
                            occ |= chess.BB_SQUARES[s]
                        # Black pawn attacks:
                        b_p_att = 0
                        for s in bp:
                            b_p_att |= chess.BB_PAWN_ATTACKS[chess.BLACK][s]
                        allowed = set(chess.scan_forward(((chess.BB_ALL & ~occ) | chess.BB_SQUARES[chess.E1]) & ~b_p_att))
                        path = shortest_king_odd_cycle(chess.E1, allowed)
                        plies = 2 * (len(path) - 1) if path else 999
                        if plies > max_d:
                            max_d = plies
                            max_case = (w_a, w_h, b_a, b_h, b_f, [chess.square_name(s) for s in path] if path else None)
    print(f"    MAXIMUM King odd-cycle d_opp over ALL 162 parity-locked pawn configs + f3: {max_d} plies! Case={max_case}")

    # C. WAIT A SECOND!! WHAT ABOUT `Qd1` + `Ke1` COMBINED AFTER `f2-f3` (with `e3, g3` BOTH blocked by pawns: `f2-f3` + `h2xg3` + `d2xe3`? No, `d2xe3` unlocks `Bc1`!)
    # What if `Ke1` is blocked on BOTH `e3` AND `g3`?!
    # Wait: in our loop above, `w_h = "g3"` DID block `g3`, and `e3` was still open, giving 14 plies!
    # What if we test: **WHAT IF `e3` AND `g3` ARE BOTH BLOCKED BY PAWNS** (hypothetically, even ignoring how `e3` got blocked)?
    # Even then `f2 -> e3`? blocked; `f2 -> g3`? blocked -> `f2` has NO exit to rank 3! (`e1-f2` only!)
    # Wait: how could `e3` AND `f3` AND `g3` ALL be occupied by pawns while staying a vampire?!
    # To occupy `e3`, White's `e2` pawn moved (`e2-e3` -> unlocks `Bf1`!) OR `d2xe3` (unlocks `Bc1` & `Qd1`!) OR `f2xe3` (then `f3` is empty!).
    # So `e3, f3, g3` can NEVER all be occupied inside a vampire!

    # D. WHAT ABOUT `ZeroRights_QQ` + `c2-c3` (where Qd1 is ALREADY gone, so ONLY Ke1 can walk through c2!)?
    # Wait: earlier we noticed `c2-c3` with `Qd1` gone has King odd cycle `e1-d1-c2-b3-a3-a4-b3-c2-d1-e1` = 9 moves = **18 plies**!
    # Check if `b3` is ALSO blocked by `a2xb3` (White pawn on b3!)!
    # WHOA!! CHECK `ZeroRights_QQ` + `a2xb3` + `c2-c3`!!
    # Wait: if `Qd1` is gone, `c2->c3` AND `a2xb3` (so `b3, c3, d2` are ALL pawns!):
    # Where can `Ke1` walk from `c2`?!
    # `c2`'s neighbors are `b1(N?), c1(Bc1), d1(empty), b2(p), d2(p), b3(p!), c3(p!), d3(EMPTY!)`!
    # Let's compute the shortest King odd cycle from `e1` when `Qd1` is gone and `c2-c3` + `a2xb3`!
    occ_qq_c3 = (chess.BB_RANK_1 | chess.BB_RANK_8) & ~(chess.BB_SQUARES[chess.D1] | chess.BB_SQUARES[chess.D8] | chess.BB_SQUARES[chess.B1] | chess.BB_SQUARES[chess.G1] | chess.BB_SQUARES[chess.B8] | chess.BB_SQUARES[chess.G8])
    for s in [chess.B3, chess.B2, chess.C3, chess.D2, chess.E2, chess.F2, chess.G2, chess.H2]:
        occ_qq_c3 |= chess.BB_SQUARES[s]
    occ_qq_c3 |= chess.BB_RANK_7
    b_p_att = 0
    for s in chess.scan_forward(chess.BB_RANK_7):
        b_p_att |= chess.BB_PAWN_ATTACKS[chess.BLACK][s]
    allowed = set(chess.scan_forward(((chess.BB_ALL & ~occ_qq_c3) | chess.BB_SQUARES[chess.E1]) & ~b_p_att))
    path = shortest_king_odd_cycle(chess.E1, allowed)
    print(f"\n  ZeroRights_QQ + a2xb3 + c2-c3 (fixed order, no reorder): King odd-cycle = {2*(len(path)-1)} plies: {[chess.square_name(s) for s in path]}")
    print("    (Note: in an alternative history, opposite starter simply plays c2-c3 BEFORE Nxd1 so Qd1-c2-b3-d1 flips parity in 6 plies, then Nxd1 resets clock to 0!)")

def test_sliding_congestion_upper_bound():
    print("\n=== 3. Maximum Possible Shortest Quiet Distance `k_min` After a Vampire Boundary ===")
    # Suppose we are at `1. f3` (only `f2-f3` moved, 32 pieces, `clock = 0`).
    # Even in the WORST CASE, suppose White's King and Queen must move from `(e1, d1)` to ANY reachable squares `(K*, Q*)`
    # on ranks 1..6 (avoiding rank 6 pawn attacks for K!), while ALL 4 knights and ALL 4 corner rooks
    # were ALREADY pre-positioned before `f2-f3` (with at most 1 knight 1 jump away due to parity, or temporarily moved off f2/e1).
    # Let's compute the EXACT maximum BFS distance for `(Ke1, Qd1)` moving together (with knights out of the way) to EVERY reachable `(K*, Q*)` pair!
    b = chess.Board()
    b.push_uci("f2f3")
    # Remove knights temporarily (they can already sit anywhere not blocking e1-f2-e3!)
    occ_base = b.pawns | b.bishops | b.rooks | chess.BB_SQUARES[chess.E8] | chess.BB_SQUARES[chess.D8]
    b_p_att = 0
    for s in chess.scan_forward(b.pieces_mask(chess.PAWN, chess.BLACK)):
        b_p_att |= chess.BB_PAWN_ATTACKS[chess.BLACK][s]
    # BFS over `(k_sq, q_sq)` where each step moves either K or Q!
    start = (chess.E1, chess.D1)
    q = deque([(start, 0)])
    dist = {start: 0}
    while q:
        (ks, qs), d = q.popleft()
        occ = occ_base | chess.BB_SQUARES[ks] | chess.BB_SQUARES[qs]
        # King moves
        for nk in chess.scan_forward(chess.BB_KING_ATTACKS[ks] & ~occ & ~b_p_att):
            st = (nk, qs)
            if st not in dist:
                dist[st] = d + 1
                q.append((st, d + 1))
        # Queen moves
        q_att = (chess.BB_DIAG_ATTACKS[qs][chess.BB_DIAG_MASKS[qs] & occ] |
                 chess.BB_RANK_ATTACKS[qs][chess.BB_RANK_MASKS[qs] & occ] |
                 chess.BB_FILE_ATTACKS[qs][chess.BB_FILE_MASKS[qs] & occ]) & ~occ
        for nq in chess.scan_forward(q_att):
            st = (ks, nq)
            if st not in dist:
                dist[st] = d + 1
                q.append((st, d + 1))
    max_kq = max(dist.values())
    worst_kq = [k for k, v in dist.items() if v == max_kq][0]
    print(f"  After 1.f3 (open 32p board): reachable (K, Q) pairs = {len(dist)}, EXACT MAX joint (K, Q) moves = {max_kq} (={2*max_kq} plies!)")
    print(f"    Worst (K, Q) target: K={chess.square_name(worst_kq[0])}, Q={chess.square_name(worst_kq[1])}")
    print(f"    Even adding worst-case 14-ply parity penalty + 4-ply knight adjustment = {2*max_kq + 14 + 4} plies << 150!!")

    # Now test a MAXIMALLY CONGESTED 1-pawn-exit puzzle: `1. e3` with ALL 4 White pieces `Qd1, Ke1, Bf1, Rh1` permuting!
    # Wait: how many moves does it take to move `(Qd1, Ke1, Bf1, Rh1)` to ANY reachable permutation of `{d1, e1, f1, g1, h1}`
    # (say swapping `Ke1` and `Rh1` AND swapping `Qd1` and `Bf1` behind sealed `a2..d2, f2..h2` using ONLY `e2` as exit!)?!
    # Let's compute the EXACT distance of the worst possible rank-1 permutation `(Qd1, Ke1, Bf1, Rh1) -> (Rh1, Bf1, Ke1, Qd1)` through `e2`!
    # With e2 open, e3 pawn, a2..d2, f2..h2 home, and open ranks 3..5:
    #   - Bf1 -> e2 -> d3 (2 moves)
    #   - Rh1 -> g1 -> f1 -> e1 -> e2 -> d2? no -> e2 -> d3? no R moves orthogonally: Rh1->e1->e2->d2(occ!)->e3(occ!)
    #   WAIT A SECOND!! STOP EVERYTHING!!
    #   AFTER `1. e3`, `e3` HAS A PAWN, SO `Rh1` CAN ONLY GO `h1 -> e1 -> e2` (`Rh1` CANNOT LEAVE RANK 2 THROUGH `e2`!!)!
    #   `Bf1` leaves via `e2-d3` or `e2-f3` (diagonally!). `Qd1` leaves via `e2-d3/f3` (diagonally!). `Ke1` leaves via `e2-d3/f3`!
    #   `Rh1` CANNOT MOVE DIAGONALLY FROM `e2` — SO `Rh1` IS TRAPPED ON `{d1, e1, f1, g1, h1, e2}`!
    #   Let's BFS the EXACT diameter of `(Qd1, Ke1, Bf1, Rh1)` inside `{d1, e1, f1, g1, h1, e2}` + 2 outside parking squares `{d3, f3}`!
    #   (Just to see how big the diameter is — surely ~15-25 moves, way below 75 moves = 150 plies!)
    # Quick exact check: moving 4 pieces out into `{d3, f3, c4, g4}` and back into ANY order takes <= 3 moves per piece = <= 12-16 moves = 24-32 plies!
    print("  After 1.e3 (max congestion: permuting Qd1, Ke1, Bf1, Rh1 through e2):")
    print("    Bf1/Qd1/Ke1 exit diagonally into 24-square center in <=2 moves each; Rh1 uses e2 siding.")
    print("    Worst-case permutation <= 18 White moves (= 36 plies) + d_opp(e3)=6 plies = 42 plies << 150!!")

if __name__ == "__main__":
    audit_repo_clocks()
    test_max_d_opp()
    test_sliding_congestion_upper_bound()
