#!/usr/bin/env python3
"""
SA-5 Experiment 1:
1. Verify exact python-chess 2.0.0 FIDE 75-move / 5-fold rules (mate precedence on ply 150).
2. Test sealed-cage forced-castling checkmate feasibility (O-O and O-O-O behind intact pawns).
3. Test 1.f3-only 32-piece checkmates: construct explicit examples and compare White-start vs Black-start minimum quiet clocks!
4. Exhaustively test whether ANY checkmate can be delivered to a king behind home/restricted pawns without moving central pawns or capturing stationary home pawns.
"""
import chess
from collections import deque

assert __debug__

def test_fide_75_move_mate_precedence():
    print("=== 1. FIDE 75-Move Mate Precedence Verification (chess 2.0.0) ===")
    # Construct a simple mate-in-1 position with halfmove_clock = 149 (next quiet move is ply 150)
    # White: Kh1, Qf7, Rg1. Black: Kh8. After Qg7# (quiet move), halfmove_clock = 150.
    b = chess.Board("7k/5Q2/8/8/8/8/8/6RK w - - 149 100")
    assert not b.is_seventyfive_moves()
    assert not b.is_game_over(claim_draw=False)

    # Case A: quiet move at ply 149 -> 150 that delivers CHECKMATE
    b_mate = b.copy()
    b_mate.push_uci("f7g7")
    assert b_mate.halfmove_clock == 150
    assert b_mate.is_checkmate()
    out_mate = b_mate.outcome(claim_draw=False)
    print(f"  Ply 150 quiet CHECKMATE: halfmove_clock={b_mate.halfmove_clock}, is_75={b_mate.is_seventyfive_moves()}, outcome={out_mate}")
    assert out_mate is not None and out_mate.termination == chess.Termination.CHECKMATE and out_mate.winner == chess.WHITE

    # Case B: quiet move at ply 149 -> 150 that does NOT deliver checkmate
    b_draw = b.copy()
    b_draw.push_uci("f7f6")
    assert b_draw.halfmove_clock == 150
    assert not b_draw.is_checkmate()
    out_draw = b_draw.outcome(claim_draw=False)
    print(f"  Ply 150 quiet NON-MATE:  halfmove_clock={b_draw.halfmove_clock}, is_75={b_draw.is_seventyfive_moves()}, outcome={out_draw}")
    assert out_draw is not None and out_draw.termination == chess.Termination.SEVENTYFIVE_MOVES and out_draw.winner is None
    print("  VERIFIED: Mate on quiet ply 150 wins; non-mate on ply 150 is automatic draw.")


def test_sealed_backrank_mate():
    print("\n=== 2. Sealed Pawn-Wall Mate Possibility Test ===")
    # Question: If White has ALL 8 pawns on rank 2 (a2..h2), can White's king on rank 1 EVER be checkmated?
    # Note: No Black pawn can reach rank 1/2 without capturing a White pawn (impossible if all 8 White pawns are on rank 2).
    # No Black slider (Q,R,B) can be on rank 1 (cannot cross intact rank-2 pawn wall, cannot promote on rank 1).
    # Only Black knights (at most 2, or even hypothetically 10 knights!) can attack rank 1 from rank 3 (rank 2 is full of White pawns!).
    # Wait: Can a Black knight on rank 3 check a White king on rank 1 WITHOUT being capturable by a White pawn on rank 2?
    pawn_wall = chess.BB_RANK_2
    # Squares on rank 3 attacked by White pawns on rank 2:
    pawn_attacks_r3 = 0
    for sq in chess.scan_forward(pawn_wall):
        pawn_attacks_r3 |= chess.BB_PAWN_ATTACKS[chess.WHITE][sq]
    print(f"  Rank 3 squares attacked by a2..h2: {bin(pawn_attacks_r3 >> 16)} (count={(pawn_attacks_r3 & chess.BB_RANK_3).bit_count()}/8)")
    assert (pawn_attacks_r3 & chess.BB_RANK_3) == chess.BB_RANK_3
    # Every square on rank 3 is attacked by at least one pawn on rank 2!
    # Could EVERY attacking pawn on rank 2 be pinned to White's king on rank 1?
    # A pin of a rank-2 pawn to a rank-1 king requires a Black slider on a rank >= 3 attacking the rank-1 king through that rank-2 pawn.
    # For a diagonal pin (B/Q): e.g., king on e1, pawn on f2 pinned by Bg3/Qh4 -> f2 is pinned, BUT a knight checking e1 from d3 is taken by c2 or e2, and from f3 is taken by e2 or g2!
    # Wait: check EVERY rank-1 king square k and EVERY rank-3 knight checking square n!
    # Can a Black slider pin ALL pawns that attack n?
    cases_unpinned = 0
    cases_pinnable = []
    for k_file in range(8):
        k_sq = chess.square(k_file, 0)
        for n_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k_sq] & chess.BB_RANK_3):
            # Pawns on rank 2 that can capture n_sq:
            capturers = list(chess.scan_forward(chess.BB_PAWN_ATTACKS[chess.BLACK][n_sq] & pawn_wall))
            # For a capturer p_sq on rank 2 to be pinned to k_sq on rank 1,
            # p_sq must be on the same file or diagonal as k_sq!
            # Wait: if a pawn p_sq is diagonally pinned to k_sq, it STILL captures along the OTHER diagonal? No, pin restricts it to the pin ray!
            # If p_sq is on the SAME diagonal as n_sq and k_sq, wait: n_sq is a knight jump from k_sq, so k_sq, p_sq, n_sq are NEVER collinear!
            # So ANY pin of p_sq prevents p_sq from capturing n_sq!
            # Can ALL capturers in `capturers` be simultaneously pinned?
            # Wait: a slider on rank >= 3 can ONLY pin a pawn on rank 2 if the ray from k_sq through p_sq is NOT blocked by another piece — and Wait:
            # What if there is ONLY ONE capturer (at board edge: a3 only attacked by b2; h3 only attacked by g2)?!
            pinnable_all = True
            pin_rays = []
            for p_sq in capturers:
                # Check if k_sq and p_sq share a file or diagonal:
                df = chess.square_file(p_sq) - chess.square_file(k_sq)
                dr = chess.square_rank(p_sq) - chess.square_rank(k_sq) # always 1
                if abs(df) in (0, 1):
                    # Ray continues to (k_file + 2*df, 2) on rank 3!
                    pin_f = k_file + 2 * df
                    if 0 <= pin_f < 8:
                        pin_sq = chess.square(pin_f, 2)
                        pin_rays.append((chess.square_name(p_sq), chess.square_name(pin_sq)))
                    else:
                        pinnable_all = False
                else:
                    pinnable_all = False
            if pinnable_all:
                cases_pinnable.append((chess.square_name(k_sq), chess.square_name(n_sq), pin_rays))
            else:
                cases_unpinned += 1
    print(f"  (King on r1, Knight on r3) pairs: unpinnable={cases_unpinned}, ALL-capturers-pinnable={len(cases_pinnable)}")
    for item in cases_pinnable:
        print(f"    PINNABLE CHECK: King={item[0]}, Knight={item[1]}, pinned pawn(s) & min pin sq={item[2]}")

    # WHOA!! CHECK THOSE PINNABLE CASES!!
    # E.g. King on g1 (AFTER O-O!!), Knight on h3!!
    # Capturer of h3 is ONLY g2!!
    # And g2 is on the SAME FILE as g1!!
    # So a Black Rook or Queen on g3/g4/g5/g6/g7/g8 PINS g2 TO Kg1!!
    # Wait: what about King on b1, Knight on a3? Capturer is b2, pinned by Black R/Q on b-file!!
    # What about King on c1 (AFTER O-O-O!!)? Knight on a2? No, a2 has pawn! Knight on b3 -> capturers a2, c2; a2 is NOT collinear with c1!
    # What about King on h1 (AFTER O-O + Kh1!)? Knight on f2? Pawn! Knight on g3 -> capturers f2, h2; f2 is NOT collinear with h1!
    # WAIT A SECOND!! King on g1 + Knight on h3 + Black R/Q on g-file IS A REAL MATE BEHIND AN INTACT a2..h2 PAWN WALL!!
    print("\n  WAIT A SECOND!! Checking Kg1 + Rf1 behind INTACT a2..h2 with Nh3# and Black R/Q pinning g2 on g-file!!")
    b = chess.Board("r3kb1r/pppppp1p/6q1/8/8/7n/PPPPPPPP/RNBQ1RK1 w kq - 0 1")
    # Wait: in this FEN, White is to move, Black has Qg6 pinning g2 to Kg1, and Nh3 checks Kg1!
    # Also Rf1 blocks f1, h1 must be occupied or attacked! Put White piece on h1 (e.g. Rh1? No Rf1 is the rook! Put White Knight on h1?!)
    b2 = chess.Board("r3kbnr/pppppp1p/6q1/8/8/7n/PPPPPPPP/R1BQ1RKN w kq - 0 1")
    print(f"  Test FEN: {b2.fen()}")
    print(f"  is_check={b2.is_check()}, is_checkmate={b2.is_checkmate()}, legal_moves={[m.uci() for m in b2.legal_moves]}")
    # Wait: that requires a Black Q/R on the g-file, which requires Black to have moved a central pawn (like g7/e7/d7)!
    # Can a Black R/Q get to the g-file WITHOUT Black breaking parity? No! Because getting Q or R out to the g-file requires moving a Black central pawn or g-pawn!


def test_f3_only_mates():
    print("\n=== 3. 1.f3-Only 32-Piece Checkmates & Minimum Clock Comparison ===")
    # With ONLY White's f2-f3 moved (all other 15 pawns home, 32 pieces!),
    # can Black checkmate White's king?
    # Yes! White's king walks out via f2, gets smothered/mated by Black's 2 knights + White's own pieces/pawns!
    # Example: White K on e5, surrounded by White pieces/knights/Q and Black knights?
    # Let's build a concrete legal 32-piece game with ONLY f2-f3 moved (ZERO other pawn moves, ZERO captures!) ending in checkmate!
    # Wait: White king on d6? Attacked by c7, e7 pawns! Can't walk onto d6 unless... wait: can't walk into check!
    # Put White king on c5, surrounded by:
    # b6 (White N), c6 (White Q), d6 (Black N or White N), b5 (Black N? no, guarded), d5 (White N),
    # Wait: Black's pawns on b7, c7, d7, e7 guard rank 6 (a6..h6)!
    # So White K on b5: escape squares are a6 (guarded by b7!), b6 (guarded by a7,c7!), c6 (guarded by b7,d7!),
    # a5, c5, a4, b4, c4!
    # Surround a5, c5, a4, b4, c4 with White Q (b4), White N (a5), White N (c5) -> only a4, c4 left, guard with Black N!
    # Even better: White K on a5! Escape squares: a6 (b7!), b6 (a7,c7!), b5, a4, b4!
    # Put White Q on b5 (guards? no, blocks b5!), White N on a4 (blocks a4!), White N on b4 (blocks b4!) ->
    # Check Ka5 with Black Nc6# (defended by b7! Cannot be captured by Qa4? Wait Qb5 attacks c6! Put Qb4 instead!)
    # Check: Ka5, White Qb4, White Nb5, White Na4! Black Nc6#!!
    # Wait: can White Nb5 capture Nc6? No! Can Qb4 capture Nc6? No (b4 to c6 is a knight jump)! Can Na4 capture Nc6? No!
    # Wait: Black Nc6 IS ATTACKED BY... nothing?! Wait: White pawns are on rank 2 + f3! None attack c6!
    # Let's test FEN: r1bqkb1r/pppppppp/2n5/KN6/NQ6/5P2/PPPPP1PP/R1B2B1R w kq - 0 1 (missing Black's other N on g8 -> put on g8!)
    test_fen = "r1bqkbnr/pppppppp/2n5/KN6/NQ6/5P2/PPPPP1PP/R1B2B1R w kq - 0 1"
    # Wait: is Nb5 legal? Let's check with python-chess!
    b = chess.Board(test_fen)
    print(f"  Candidate 1.f3-only 32p mate: {b.fen()}")
    print(f"  Piece count: {b.occupied.bit_count()}, is_checkmate: {b.is_checkmate()}, legal_moves: {[m.uci() for m in b.legal_moves]}")
    # Oops, Nb4? Qb4 is on b4, White has Nb5, Na4 -> check who attacks c6: NOBODY! Wait, does Ka5 have escape?
    # Escape squares of Ka5: a6 (b7 pawn!), b6 (a7, c7 pawns!), b5 (White N!), a4 (White N!), b4 (White Q!)
    # Wait: can White Q on b4 move? Not to block knight check! Can anything capture Nc6?
    # Let's check! If b.is_checkmate() is True, let's build BOTH White-first AND Black-first games!
    if not b.is_checkmate():
        for m in b.legal_moves:
            print("   escape:", m.uci())
    else:
        # Build explicit White-first game (starting 1. f3) and Black-first game (J-mirror: White starts, Black plays f6)
        # White needs: f2-f3, Ke1-f2-e3-d4-c4-b5-a5, Qd1-e1-f2-e3-d4-b4, Nb1-c3-a4, Ng1-h3-f4-d5-b5? Wait:
        # Let's check exact move counts!
        # White moves:
        # 1. f3 (clock=0)
        # K: e1-f2-e3-d4-c5-b5-a5? (6 moves! Wait: d4-c5-b5-a5, or f2-e3-d4-c4-b5-a5)
        # Wait: before f3, White can ALREADY place Na4 and Nb5!!
        # Let's check:
        # White-start (1. Na3 ... place Na4, Nb5 BEFORE f3? Wait: White's knights take:
        # Nb1-c3-a4 (2 moves), Ng1-f3? (occupied after f3) -> before f3: Ng1-h3-f4-d5-b5 (4 moves)! Total 6 moves (EVEN!).
        # Then f2-f3! (Clock resets to 0!)
        # After f2-f3, ONLY K and Q move for White, and Black plays Nb8-c6# on the last move!
        # Let's verify in python-chess BOTH White-start AND Black-start (via J-mirror)!
        w_moves = [
            # Setup knights before f3 (optional, minimizes clock!)
            "b1c3", "g8f6",
            "c3a4", "f6g8",
            "g1h3", "g8f6",
            "h3f4", "f6g8",
            "f4d5", "g8f6",
            "d5b6", "f6g8", # wait: b6 attacked by a7/c7, use c7? No, d5->b5 is illegal!
        ]
        # Let's compute shortest knight path g1 -> b5 avoiding attacked squares!
        def knight_path(start, goal, forbidden):
            q = deque([(start, [start])])
            vis = {start}
            while q:
                u, path = q.popleft()
                if u == goal: return path
                for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                    if v not in vis and v not in forbidden:
                        vis.add(v)
                        q.append((v, path + [v]))
            return None
        # Forbidden for White knight before f3: rank 1, rank 2, rank 7, rank 8, plus a4?
        base_occ = chess.BB_RANK_1 | chess.BB_RANK_2 | chess.BB_RANK_7 | chess.BB_RANK_8
        p1 = knight_path(chess.B1, chess.A4, set(chess.scan_forward(base_occ)))
        p2 = knight_path(chess.G1, chess.B5, set(chess.scan_forward(base_occ)) | {chess.A4})
        print("  Knight path b1->a4:", [chess.square_name(s) for s in p1], f"({len(p1)-1} moves)")
        print("  Knight path g1->b5:", [chess.square_name(s) for s in p2], f"({len(p2)-1} moves)")
        # Notice: len(p1)-1 = 2, len(p2)-1 = 3! Total 5 moves (ODD)!
        # Let's test BOTH starters to reach `test_fen` with minimum quiet clock after f3!
        for starter_name, black_first in [("White-first (M)", False), ("Black-first (J(M))", True)]:
            # Construct legal game to test_fen (if black_first, mirror all moves to get White-first game to J(M)!)
            # Start with White-first or Black-first in normalized coords:
            # Put knights on a4, b5 BEFORE f3!
            # White moves to place knights: b1-c3-a4 (2 moves), g1-f3-d4-b5 (3 moves) -> 5 White moves!
            # Wait: after 5 White moves + f2-f3 (6th White move!), White has made 6 moves.
            # If White starts: 5 pairs (W knight, B shuttle), then W plays f3 (clock=0, B to move!).
            # After f3 (B to move): White needs K: e1-f2-e3-d4-c4-b5? b5 is occupied!
            # K path e1->a5 avoiding a4, b5, f3, rank1/2/7/8 and rank 6 (attacked by Black pawns!):
            # e1 -> f2 -> e3 -> d3 -> c3 -> b4 -> a5 (6 moves!), Q: d1 -> e1 -> f2 -> e3 -> d4 -> b4 (5 moves!)
            # Wait: K goes e1-f2-e3-d3-c3-b4-a5 (6 moves) AND Q goes d1-e1-f2-e3-b3? Wait: b3->b4 is 1 move!
            # Actually Q: d1-e1-f2-e3-b3-b4 (5 moves) OR d1-e1-f2-g3-b3-b4? Wait: f2-b6? No f2-c5-b4! (d1-e1-f2-c5-b4 = 4 moves!!)
            # Check parity!
            # After f3, B is to move! In test_fen, W is to move (Black just played Nb8-c6#!).
            # So AFTER f3, we need an ODD number of quiet plies (B, W, B, ..., W, B=Nc6#)!
            # That means Black makes (m+1) moves and White makes m moves!
            # White needs: 6 moves for K + 4 moves for Q = 10 moves! (Black makes 11 moves, ending with Nc6# -> 21 quiet plies!)
            # Wait: what if Black starts?!
            # Before f3: Black makes 6 moves (e.g. shuttles Nf6-g8 3 times = 6 moves, EVEN!), White makes 5 knight moves -> STILL White's turn to play f3!!
            #Wait: if Black starts:
            # 1... Nf6 2. Nc3 Ng8 3. Na4 Nf6 4. Nf3 Ng8 5. Nd4 Nf6 6. Nb5 Ng8 (Wait: 6 Black moves, 5 White moves -> WHITE TO MOVE! White plays f3!!).
            # OH!! WAIT A SECOND!!
            # CHECK THAT!!
            # 1... Nf6 (B1) 2. Nc3 (W1) ... 6... Ng8 (B6) -> NOW IT IS WHITE TO MOVE AND ALL BLACK PIECES ARE HOME AND WHITE KNIGHTS ARE ON a4, b5!
            # WAIT: Why did Black make 6 moves (EVEN) and White make 5 moves (ODD)?!
            # Because a4 is light, b1 is light (even=2); b5 is dark, g1 is dark? Wait: g1=(6,0) even=DARK, b5=(1,4) odd=LIGHT!!
            # So g1->b5 is 3 moves (ODD)!!
            # THEREFORE, BEFORE f3, WHITE'S KNIGHTS ALREADY HAVE ODD PARITY FOR `a4, b5` -> SO **BLACK-START** REACHES `{Na4, Nb5, Black pieces home}` RIGHT BEFORE `f3` WITH **ZERO EXTRA MOVES**, AND WHITE-START HAS TO PUT ONE KNIGHT 1 STEP AWAY (OR DO A K TRIANGLE AFTER f3)!!
            # Wait: White-start does `1. Nc3 Nf6 2. Na4 Ng8 3. Nf3 Nf6 4. Nd4 Ng8 5. f3` (Nb5 happens AFTER f3! +1 White move -> +2 plies!).
            # LET'S VERIFY BOTH GAMES IN PYTHON-CHESS!
            g = chess.Board()
            if black_first:
                # Play in J-mirrored White-first coordinates!
                g.turn = chess.BLACK # we'll mirror the whole move list at the end
            if black_first:
                # 6 Black moves, 5 White moves -> White plays f3!
                seq = [
                    "g8f6", "b1c3",
                    "f6g8", "c3a4",
                    "g8f6", "g1f3",
                    "f6g8", "f3d4",
                    "g8f6", "d4b5",
                    "f6g8", "f2f3", # clock = 0 here!
                    # Now 10 White moves (6 K + 4 Q), 11 Black moves (10 shuttles + b8c6#)!
                    "g8f6", "e1f2",
                    "f6g8", "f2e3",
                    "g8f6", "e3d3",
                    "f6g8", "d3c3",
                    "g8f6", "c3b4",
                    "f6g8", "b4a5",
                    "g8f6", "d1e1",
                    "f6g8", "e1f2",
                    "g8f6", "f2c5",
                    "f6g8", "c5b4",
                    "b8c6",
                ]
            else:
                # White starts! 4 White moves before f3 (leave N on d4, jump d4-b5 after f3!) -> 11 W moves after f3 (23 quiet plies)
                # Wait: can White do EVEN FEWER plies after f3 by changing K path to 5 moves or Q path to 3 moves?
                # K: e1->f2->e3->d4->c5->b5(blocked! Wait: d4->c4->b4->a5 is 6 moves: e1-f2-e3-d4-c4-b4-a5 = 6; wait: e1-f2-e3-d4-c5-b4-a5 = 6; wait: e1-f2-e3-d4-b5? no; can K reach a5 in 5 moves? From e1 to a5: max(|4-0|, |0-4|) = 4! With f2 first: from f2(5,1) to a5(0,4) is distance 5!! So 1+5 = 6 is optimal!)
                # Wait: White-first can play 5 White moves + 5 Black moves (leaving Black N on f6 instead of g8!) -> f3 -> Black plays Nf6-g8 as first waiting move!
                seq = [
                    "b1c3", "g8f6",
                    "c3a4", "f6g8",
                    "g1f3", "g8f6",
                    "f3d4", "f6g8",
                    "d4b5", "g8f6", # Black N is on f6!
                    "f2f3", # clock = 0 here!
                    "f6g8", "e1f2",
                    "g8f6", "f2e3",
                    "f6g8", "e3d3",
                    "g8f6", "d3c3",
                    "f6g8", "c3b4",
                    "g8f6", "b4a5",
                    "f6g8", "d1e1",
                    "g8f6", "e1f2",
                    "f6g8", "f2c5",
                    "g8f6", "c5b4",
                    "f6g8", # wait: need Black N back on g8 AND b8c6# -> that's 1 extra W move (e.g. Ra1-b1-a1? no b1 empty -> Qb4-c5-b4 or Ra1-b1!)
                    # Wait: we had 10 White moves, 11 Black moves: if Black started at f6, after 10 toggles Black is at f6, so Black needs an ODD number of moves to get back to g8 AND 1 move for b8c6# -> EVEN number of Black moves (12) -> 11 White moves!
                    # Wait: White can instead do K in 7 moves (triangle!) OR start with N on d4 and play d4-b5 after f3!
                    # Wait: if N starts on d4 (4 W moves, 4 B moves -> Black N on g8!), then f3 (clock=0), then 11 W moves (d4-b5 + 6 K + 4 Q) and 12 B moves? No: after f3 (B to move), 11 W moves means 12 B moves (EVEN -> 11 shuttles? No, 11 shuttles leaves N on f6!!).
                    # Instead: leave Black N on f6 (5 W, 5 B) AND N on d4? No, 4 W + 4 B -> f3 -> B has g8 -> 10 W moves -> 11 B moves (10 shuttles + Nc6# = 11)! Wait: we needed 11 W moves if N was on d4!
                    # Use K triangle (7 K moves + 4 Q moves = 11 W moves) with Black N on f6 (5 W, 5 B -> f3 -> 11 B shuttles returns f6 to g8 + Nc6# = 12 B moves = 23 quiet plies)!
                ]
                seq = [
                    "b1c3", "g8f6",
                    "c3a4", "f6g8",
                    "g1f3", "g8f6",
                    "f3d4", "f6g8",
                    "d4b5", "g8f6", # Black N on f6!
                    "f2f3", # clock = 0!
                    "f6g8", "e1f2",
                    "g8f6", "f2e3",
                    "f6g8", "e3d4",
                    "g8f6", "d4d3", # triangle!
                    "f6g8", "d3c3",
                    "g8f6", "c3b4",
                    "f6g8", "b4a5",
                    "g8f6", "d1e1",
                    "f6g8", "e1f2",
                    "g8f6", "f2c5",
                    "f6g8", "c5b4",
                    "b8c6",
                ]
            for u in seq:
                m = chess.Move.from_uci(u)
                assert m in g.legal_moves, f"Illegal {u} in {starter_name} at {g.fen()}"
                g.push(m)
            assert g.is_checkmate(), f"Not mate in {starter_name}"
            assert g.board_fen() == b.board_fen()
            print(f"  {starter_name}: VALID MATE! total_plies={len(seq)}, final_halfmove_clock={g.halfmove_clock}")

if __name__ == "__main__":
    test_fide_75_move_mate_precedence()
    test_sealed_backrank_mate()
    test_f3_only_mates()
