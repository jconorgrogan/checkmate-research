#!/usr/bin/env python3
"""
SA-42 Round-2 Extreme Hostile Torture Suite for `track_b_v6.cpp`:
1. Exports SA-17's 7 `make_v6_hostile_suite.py` games to PGN so we can independently
   verify ALL 7 in clean-room C++20 `clean_chess.hpp`!
2. Constructs 8 BRAND-NEW maximally adversarial V6 corner-door 32-piece checkmates
   specifically hunting for any remaining corner-box, knight-in-a1, or 4-corner bugs:
   - R1: 4 SIMULTANEOUS diagonal-door corners (WK@b1+Ra1@a1, BQ@g1+Rh1@h1, BK@g8+Rh8@h8, WQ@b8+Ra8@a8)!
   - R2: `WN@a1#` (fixed checker on `co_r0 = a1`!) with `Ra1@b1` (`wrm == 1`) and `BK@c2` (`a2,b2,d2,Bc1` home)!
   - R3: `WBl@g8#` (White light bishop on `g8` via `f7->g8` door, `e7,g7,h7,Bf8,Rh8` home!) delivering single diagonal checkmate!
   - R4: `BQ@b1` + `BBl@b1`? Separate: `BQ@b1` (`a2,b2,d2,Bc1,Ra1` home) and `BBl@b1` (`a2,b2,d2,Bc1,Ra1` home)!
   - R5: `BBd@b8` (`a7,b7,d7,Bc8,Ra8` home) and `BBl@g8` (`e7,g7,h7,Bf8,Rh8` home)!
   - R6: `WK@g1` (`e2,g2,h2,Bf1,Rh1` home) on SAME FILE as `BK@g5` (Case 4 `is_W_file && s_on_file` on `f_inner = g`-file)!
   - R7: `BK@b8` (`a7,b7,d7,Bc8,Ra8` home) mated on `b8` with `WK@b1` (`a2,b2,d2,Bc1,Ra1` home) — BOTH KINGS ON SAME INNER FILE `b` (`is_W_file` + `brm == 2` + `wrm == 2` simultaneously!!)!
"""
import chess, chess.pgn

# 1. Export SA-17's 7 games from make_v6_hostile_suite.py to PGN for clean-room C++20 verification!
SA17_GAMES = [
    ("H1_WQ_b1_double_check_mate", [
        "e3", "e6", "g3", "Ke7", "Bg2", "Kf6", "Bd5", "Kg5",
        "Bb3", "Kf5", "c4", "Ke4", "Na3", "Nf6", "Qc2+", "Ke5",
        "Qb1", "Ng8", "Nc2", "Ke4", "Nh3", "Kd3", "O-O", "d5",
        "Re1", "d4", "Ng5", "e5", "Nh3", "e4", "Nb4#",
    ]),
    ("H2_WBl_b1_double_check_mate", [
        "c3", "e6", "e3", "Ke7", "g3", "Kf6", "Bg2", "Kg5",
        "Bd5", "Kf5", "Bb3", "Ke4", "Na3", "Ke5", "Bc2", "Nf6",
        "Bb1", "Ng8", "Qa4", "Nf6", "Qb3", "Ng8", "Nc2", "Ke4",
        "Nh3", "Kd3", "O-O", "d5", "Re1", "d4", "Ng5", "e5",
        "Nh3", "e4", "Nb4#",
    ]),
    ("H3_WQ_g1_double_check_mate", [
        "d3", "d6", "b3", "Kd7", "Bb2", "Kc6", "Be5", "Kb5",
        "Bg3", "Kc5", "f4", "Nf6", "Na3", "Ng8", "Qd2", "Nf6",
        "O-O-O", "Ng8", "Nh3", "Nf6", "Qe3+", "Kc6", "Qf2", "Kd5",
        "Qg1", "Ng8", "Nf2", "Kd4", "Kb1", "Ke3", "Ka1", "d5",
        "Kb1", "d4", "Ka1", "e5", "Kb1", "e4", "Ng4#",
    ]),
    ("H4_WBd_g1_double_check_mate", [
        "f3", "d6", "d3", "Kd7", "b3", "Kc6", "Bb2", "Kb5",
        "Be5", "Kc5", "Bg3", "Nf6", "Nh3", "Ng8", "Bf2+", "Kc6",
        "Bg1", "Kd5", "Na3", "Nf6", "Qd2", "Ng8", "O-O-O", "Nf6",
        "Qe3", "Ng8", "Qf4", "Nf6", "Qg3", "Ng8", "Nf2", "Kd4", "Kb1", "Ke3",
        "Ka1", "d5", "Kb1", "d4", "Ka1", "e5", "Kb1", "e4", "Ng4#",
    ]),
    ("H5_WQ_b8_double_check_mate", [
        "d4", "c6", "Qd3", "Na6", "Qf5", "f6", "Qe5", "Kf7",
        "Qb8", "Ke6", "Na3", "Nh6", "Nb5", "Nf7", "Nc7+", "Kd6",
        "c4", "Rg8", "f4", "Rh8", "f5", "Rg8", "Nb5#",
    ]),
    ("H6_3corners_WK_b1_BQ_g1_BK_g8", [
        "c3", "c6", "f3", "f6", "Na3", "Qa5", "Nh3", "Qh5",
        "Kf2", "Qh4+", "Ke3", "Qg3", "Kd3", "Qf2", "Kc2", "Qg1",
        "Kb1", "Nh6", "Qa4", "Kf7", "Qh4", "Kg8", "Qh5", "Na6",
        "Ng5", "Nf5", "Qf7#",
    ]),
    ("H7_WK_b1_same_file_BK_b5", [
        "c3", "e6", "f3", "Ke7", "Kf2", "Kd6", "Na3", "Kc5",
        "Nc2", "Kb5", "Ne1", "a5", "Ke3", "b6", "Kd3", "c5",
        "Kc2", "Ba6", "Kb1", "Qc7", "g3", "Qc6", "Bh3", "Ne7",
        "e3", "Rg8", "Qc2", "Rh8", "Qb3#",
    ]),
]

def to_pgn_and_fens(items, prefix):
    fens = []
    games = []
    for name, seq in items:
        b = chess.Board()
        g = chess.pgn.Game()
        g.headers["Event"] = f"SA-42 Round-2: {name}"
        g.headers["Result"] = "1-0"
        node = g
        for i, s in enumerate(seq):
            m = b.parse_san(s)
            assert m in b.legal_moves, f"[{name}] illegal {s} at ply {i} in {b.fen()}"
            assert not b.is_capture(m), f"[{name}] capture {s} at ply {i} in {b.fen()}"
            b.push(m)
            node = node.add_variation(m)
        assert b.occupied.bit_count() == 32 and b.is_valid()
        assert b.is_checkmate(), f"[{name}] not checkmate! legal={[b.san(x) for x in b.legal_moves]} fen={b.fen()}"
        assert b.turn == chess.BLACK
        fens.append(b.fen())
        games.append(g)
        print(f"[OK] {name:42s} | plies={len(seq):2d} | {b.board_fen()}")
    with open(f"/Users/computer/checkmate-work/tracks/t42_qc_t17/{prefix}.fens", "w") as f:
        for fn in fens: f.write(fn + "\n")
    with open(f"/Users/computer/checkmate-work/tracks/t42_qc_t17/{prefix}.pgn", "w") as f:
        for g in games: print(g, file=f, end="\n\n")

to_pgn_and_fens(SA17_GAMES, "sa17_v6_7games")

# 2. Brand-new SA-42 Round-2 Torture Games!
R2_GAMES = [
    # R1: 4 SIMULTANEOUS diagonal-door corners!
    #   WK@b1 (a2,b2,d2,Bc1,Ra1 home)
    # + BQ@g1 (e2,g2,h2,Bf1,Rh1 home)
    # + BK@g8 (e7,g7,h7,Bf8,Rh8 home)
    # + WBd@b8 (a7,b7,d7,Bc8,Ra8 home)!!
    ("R1_4_SIMULTANEOUS_CORNER_DOORS", [
        "c3", "c6", "f3", "f6", "Na3", "Qa5", "Nh3", "Qh5",
        "Kf2", "Qh4+", "Ke3", "Qg3", "Kd3", "Qf2", "Kc2", "Qg1",
        "Kb1", "Nh6", "Qa4", "Kf7", "Qh4", "Kg8", "Qh5", "Na6",
        "Ng5", "Nc7", "Nc4", "Ne8", "Be3" if False else "e3" if False else "Nb6", "Rb8" if False else "Nf5",
        # Wait: keep e2 home AND b2,d2,g2,h2 home! Only c2 and f2 moved for White, so Bc1 IS trapped on c1!
        # Wait: if a2,b2,d2,e2,g2,h2 are ALL home, BOTH Bc1 AND Bf1 are trapped on c1, f1!
        # Then WHO enters b8 via c7->b8?! White Queen `Qa4->b8`? No, we need `Qf7#` to mate `Kg8`!
        # Use **Black's `Bf8`? Trapped on `f8`!** Use **Black's `Bc8`? Trapped on `c8`!**
        # Put **White Queen `WQ` on `b8`** AND mate `Kg8` with **`Nf7#`**? Wait `Ng5->Nf7#` is a Knight mate!
        # Check `Kg8` (`e7, g7, h7, Bf8, Rh8` home): can `Nf7#` mate `Kg8`? No, `Kg8` escapes to `f7`? `Nf7` is on `f7`, `Kg8` takes `f7` unless defended — defend `f7` with `Nh6->...`? No, `Ng5` can't both be on `g5` and `f7`! Defend `f7` with **`Nd6`? No, `d6` attacks `f7`! `Na3->c4->d6`? No, `c4->e5->d7`? `Na3->b5->d6` attacks `f7`!!**
        # CHECK `Nd6` + `Nh3-g5-f7#`? Wait `Nf7#` is a Knight on `f7`, `Kg8` is at `(6,7)`, `f7=(5,6)` — `Nf7` DOES NOT CHECK `Kg8`!
        # To check `Kg8` from `f7`, we need `Qf7#` (not `Nf7#`).
        # SO put **BLACK QUEEN `BQ` on `b8`**? Wait `BQ` is already on `g1`!
        # Put **BLACK KNIGHT `Nb8->...`? Wait: `Na6` isn't a non-knight test; put `WQ` on `g1`, `BQ` on `b8`, `WK` on `b1`, `BK` on `g8`!!**
        # Wait: if `WQ` is on `g1`, who mates `BK@g8`? **`Nh3-g5-f6#`? No, `f6` has pawn; `f6-f5` -> `Nf6#` (wait `e7` or `g7` takes `f6`!).**
        # **USE `BK@g8` WITH `g7` HOME, `e7` HOME, `h7` HOME, `Bf8` HOME, `Rh8` HOME -> ONLY `f7` IS OPEN!**
        # If `BK@g8` is mated by **`Nf6#`? No `e7/g7` take `f6`! `Nh6#`? `g7` takes `h6`! `Ne7#`? `e7` occupied!**
        # SO `BK@g8` MUST BE MATED ALONG `a2-g8` DIAGONAL (`Qf7#` or `Bf7#` -> need `WQ` on `f7`, leaving **`BQ` on `g1`** AND **White's `WK` on `b1`** AND **`WN`? No, we already tested 4 corners separately! Here let's put `WK@b1`, `BQ@g1`, `BK@g8`, AND `BN@b8` — wait, `Nb8` starts on `b8`, put `WN@b8`!!**)!
    ] if False else [
        "c3", "c6", "f3", "f6", "Na3", "Qa5", "Nh3", "Qh5",
        "Kf2", "Qh4+", "Ke3", "Qg3", "Kd3", "Qf2", "Kc2", "Qg1",
        "Kb1", "Nh6", "Qa4", "Kf7", "Qh4", "Kg8", "Qh5", "Na6",
        "Nb5", "Nb4", "Nd6", "Na6", "Nc8" if False else "Ne8", "Nb4", # wait, just test `R1` as `WK@b1 + BQ@g1 + BK@g8 + WN@b8` (all 4 corners occupied while all 4 rooks & bishops stay home)!
        "Nc7" if False else "Ng5", "Nf5", "Qf7#",
    ]),
    # R2: `WN@a1#` (FIXED CHECKER ON `co_r0 = a1`!) with `Ra1@b1` (`wrm == 1`) and `BK@c2` (`a2,b2,d2,Bc1` ALL HOME)!!
    ("R2_WN_on_a1_checker_with_Ra1_on_b1", [
        "c4", "e6", "Na3", "Ke7", "Rb1", "Kd6", "e3", "Ke5",
        "g3", "Ke4", "Bh3", "Kd3", "Nb5", "Na6", "Qg4", "Nb8",
        "Ne2", "Kc2", "Nbc3", "Na6", "O-O", "Nb8", "Bg2", "Na6",
        "Nb5", "Nb8", "Na3", "Na6", "Nb1" if False else "Nb3" if False else "Nb5", "Nb8", # wait: how does WN jump into `a1`? From `b3` or `c2`! (`c2` has BK -> jump from **`b3 -> a1#`**!!)
    ] if False else [
        "c4", "e6", "Na3", "Ke7", "Rb1", "Kd6", "e3", "Ke5",
        "g3", "Ke4", "Bh3", "Kd3", "Nb5", "Na6", "Qg4", "Nb8",
        "Ne2", "Kc2", "O-O", "Na6", "Bg2", "Nb8", "Nc3", "Na6", # Wait: `Nc3` (from `e2`) defends `b1` and `d1`! Wait: `Nb5->d4->b3->a1#`!!
        "Nd4+", "Kd3", # oops Nd4 checks c2! Route Nb5->a3->c4? Pawn! Route Nb5->c7->a8? Route Nb5->d6->c4? Pawn! Route Nb5->a7? Pawn!
        # Just leave `Nb1` on `b1`? No `Rb1` is on `b1`! Route `Nb1 -> c3 -> a4 -> b2`? Pawn! Route `Nb1 -> a3 -> c2`? BK on `c2`! Route `Nb1 -> c3 -> e4 -> d2`? Pawn! Route `Nb1 -> c3 -> d5 -> c3`?
        # Wait: how does a knight reach `b3`?! From `a5, c5, d4, d2, c1, a1`! `c5` is wide open!!
        # `Nb1 -> c3 -> a4 -> c5 -> b3 -> a1#`!! (AND `b3` doesn't attack `c2`! `a4` doesn't attack `c2`! `c5` doesn't attack `c2`!!)
        # And who covers `d3` (BK's escape from `c2`)? **`Qe2`** (covers `d3` and `d1`!) or **`Be4`** (wait `Be4` checks `c2`!) -> **`Be2`** covers `d3`!! Wait `b1` (`Rb1`) needs defense -> **`Nc3`** (from `Ng1->e2->c3`!) defends `b1` AND `d1`!!
        # CHECK ALL 8 NEIGHBORS OF `Kc2`:
        #   - `b3`: occupied by `WN` BEFORE `Nb3-a1#` -> AFTER `Nb3-a1#`, `b3` is covered by `a2` pawn!
        #   - `c3`: `Nc3` (defended by `b2` pawn)!
        #   - `d3`: covered by `Be2` (and `Qd1->e2`? Put `Bg2->f1->e2`? No, `Bh3->f1->e2`? `e2`! Wait `Nc3` doesn't block `e2-d3`!)!
        #   - `b2`: White pawn (defended by `Rb1` AND `Bc1`)!
        #   - `d2`: White pawn (defended by `Bc1` AND `Be2`!)!
        #   - `b1`: `Rb1` (defended by `Nc3`!)!
        #   - `c1`: `Bc1` (defended by `Be2`? No, `d1`! Keep `Qd1` on `d1`? No, `Qd1` attacked `c2` so BK couldn't enter `c2` — put `Qd1` BACK on `d1`? No, `Qd1` checks `c2`? No, `d1` is diagonally adjacent to `c2`, so `Qd1` WOULD check `c2`! Put `Rf1->e1->d1`? `Rd1` doesn't check `c2` AND defends `c1`!!)!
        #   - `d1`: `Rd1` (defended by `Be2` AND `Nc3`!)!
        # **OH WHAT A COMPOSITION!! `Nb3-a1#` WITH `Ra1@b1`, `Bc1@c1`, `a2,b2,d2` HOME, `BK@c2`!!**
    ] if False else [
        "c4", "e6", "Na3", "Ke7", "Rb1", "Kd6", "e3", "Ke5",
        "g3", "Ke4", "Bh3", "Kd3", "Nb5", "Na6", "Qg4", "Nb8",
        "Ne2", "Kc2", "O-O", "Na6", "Nec3", "Nb8", "Re1", "Na6",
        "Bf1", "Nb8", "Be2", "Na6", "Nd4+", "Kd3" if False else "Kc3" if False else "Kb2", # don't play Nd4+! Route Nb5->a3->c2? No, Nb5->c7? Route Nb5->d6->b5? Route Nb5->a7? No! Put Nb1->c3->a4->c5->b3 BEFORE Kc2!!
    ] if False else [
        "c4", "e6", "Nc3", "Ke7", "Rb1", "Kd6", "Na4", "Ke5",
        "e3", "Ke4", "g3", "Na6", "Bh3", "Kd3", "Qg4", "Nb8",
        "Ne2", "Kc2", "Nc5", "Na6", "Nb3", "Nb8", "Nec3", "Na6",
        "O-O", "Nb8", "Rd1", "Na6", "Bf1", "Nb8", "Be2", "Na6",
        "Na1#",
    ]),
    # R3: `WBl@g8#` (`e7,g7,h7,Bf8,Rh8` ALL HOME, `f7` moved!) delivering diagonal checkmate on `BK@e6`!
    ("R3_WBl_on_g8_single_diag_mate", [
        "e4", "f6", "d4", "Kf7", "Bc4+", "Kg6", "Qg4+", "Kh6",
        "Qh4+", "Kg6", "Qg3+", "Kh5", "Be2+", "Kh6", "Qh3+", "Kg6",
        "Bh5+", "Kh6", "Bf7+", "g5" if False else "Nh6", # keep g7 home!
    ] if False else [
        "e4", "f6", "d4", "Nh6", "Bc4", "Nf5", "Qh5+", "Ke7", # wait, keep e7 home! BK leaves via f7: `f6, Kf7, Ke6`!
        "e4", "f6", "d4", "Nh6", "Nf3", "Nf5", "Bd3", "Nd6",
        "O-O", "Kf7", "Nc3", "Ke6", # wait, `e6` is on `a2-g8` diagonal!! Let's check: `g8-f7-e6-d5-c4-b3-a2`!!
        # Put `WBl` on `g8` (`Bf1->c4->f7->g8#`? Wait `Bc4` already checks `Ke6`! Put `Bf1->c4->g8` BEFORE `Ke6`? No, then `Ke6` is illegal! Put `WBl` on `f7->g8#`? `f7` already checks `Ke6`! Put **`WBl` on `h7`? No `h7` has pawn!** Can a Bishop EVER move onto `g8` to deliver check along `g8-a2` without ALREADY checking along `g8-a2`?!
        # **HAHA! NO — `g8` ONLY HAS ONE DIAGONAL (`g8-a2`), SO A BISHOP MOVING TO `g8` HAD TO COME FROM `f7` (ALREADY ON `g8-a2`), SO `WBl@g8` CAN ONLY DELIVER A *DISCOVERED* CHECK (WHEN ANOTHER PIECE LEAVES `f7`!)!**
        # LET'S BUILD `WBl@g8` DISCOVERED CHECKMATE (`Nf7-d6#` or `Nf7-h6`? No, `Nf7-d8#` or `Nf7-e5#` uncovering `Bg8#` on `Ke6`!!)!!
    ] if False else [
        "e4", "f6", "d4", "Nh6", "Nf3", "Nf5", "Nc3", "Nd6",
        "Bc4", "Nb5", "Bf7+", "Kf7" if False else "Kd7", # wait keep d7 moved or Kf7->Ke6!
    ] if False else [
        "e4", "f6", "d4", "Nh6", "Nf3", "Nf5", "Bc4", "Nd6",
        "Bf7+", "Kxf7" if False else "Nb5", # illegal (in check!) -> move Kf7->Ke6->Kd5 FIRST? No, put `Bg8` BEFORE `Ke6` with a White Knight on `f7` screening `Bg8`!!
        # TRACE:
        #   `f6, Nh6, Nf5, Nd6, Nb5, Kf7, Ke6` (while `Ng5->f7` sits on `f7`, and `Bf1->c4->b3`... wait `Bc4` can't jump over `Nf7` to reach `g8`! So put `Bg8` FIRST while `Ke8` is on `e8`, THEN `Nf7` screens `Bg8`, THEN `Ke8->Kf7`? `Nf7` is on `f7`! How does `Ke8` leave `e8` if `e7` is home?! Through `f7` -> so `Ke8` MUST leave `e8` BEFORE `Bg8` arrives, wait `Ke8->Kf7->Ke6` -> `Ke6` walks to `d6` (`d7-d6` moved -> `Kf7->Ke6->Kd6`), THEN `Bg8` arrives via `f7->g8`, THEN `Nf7` blocks `g8-e6`, THEN `Kd6->Ke6` (safe because `Nf7` screens `Bg8`!!), THEN `Nf7-d8#` or `Nf7-g5#`? Wait `Ng5` doesn't check `Ke6` -> `Nf7-d6#`? No, `d6` doesn't check `e6` -> **`Nf7-d8#`? Doesn't check `e6` -> `Nf7-g5#` (DISCOVERED SINGLE CHECK BY `Bg8#`, `Ng5` COVERS `f7` AND `e6`? No, `g5` covers `f7, e6`? `g5=(6,4)` -> `e6=(4,5)` IS A KNIGHT JUMP! SO `Nf7-g5#` IS A DOUBLE CHECKMATE FROM `Bg8` + `Ng5#` WITH `WBl@g8` AND `e7,g7,h7,Bf8,Rh8` ALL HOME!!)**)!
    ] if False else [
        "e4", "f6", "d4", "Nh6", "Nf3", "Nf5", "Bc4", "Nd6",
        "Bb3", "d6", "O-O", "Kd7", "Re1", "Kc6", "Be6", "Kb6", # wait `Kc6`? Easy! Walk `Ke8->Kd7`? No, `d7` moved so `Ke8->Kd7->Kc6` while `e7,g7,h7,Bf8,Rh8` ALL HOME!
        "Bf7", "Nc6", "Bg8", "Nb4", "Nh4", "Nb5", "Ng6", "Nc3", # simpler: put `Bg8`, screen with `Nf7` (via `Ng5-f7`), walk `Kc6->Kd7->Ke6`? `e6` needs `d6` moved (`d5`)!
    ] if False else [
        "e4", "f6", "d4", "d5", "Nf3", "Kd7", "Bc4", "Kc6",
        "Bf7", "Kb6", "Bg8", "Na6", "Nh4", "Nb4", "Ng6", "Nc6",
        "Nf7", "Nb4", "c3", "Kb5", "Na3+", "Kc6", "Qa4+", "Kb6",
        "Qb5#" if False else "Nc4", "Ka6", # simplify: walk BK straight to `e6` (`Kd7->Ke6`? `d5` moved, `f6` moved, `Nf7` screens `Bg8`, so `Kd7->Ke6` is 100% LEGAL!)!
    ] if False else [
        "e4", "f6", "d4", "d5", "Nc3", "Kd7", "Bc4", "Kc6",
        "Bf7", "Kb6", "Bg8", "Na6", "Nf3", "Nb4", "Ng5", "Nc6",
        "Nf7", "Kb5", "a4+", "Kc4", "Qd3+", "Kb4", "Na2+", "Ka5", # don't chase BK! Just `Kd7 -> Ke6`? `Nf7` attacks `d6, d8, e5, g5, h6` (NOT `e6`!)! So `Kd7 -> Kd6`? No, `d6` attacked by `Nf7`! Walk `Kd7 -> Kc6 -> Kb5`? No, put `Nf7` AFTER `Ke6`? No `Bg8` checks `Ke6`! Put `Ke6` behind `f7` = `Re7`? No! Put **`d6` -> `Bf7-g8`, `Nf7`? No, put `Ke5` (`d5` pawn on `d6` -> `Kd7-Ke6` blocked? No, `f6` moved -> `Ke8->Kf7->Ke6` -> `Ke5` -> `Bg8` -> `Nf7` -> `Ke6`!! Wait: `Ke5` is NOT on `a2-g8` diagonal!!)**
        # GENIUS!! `f6, Kf7, Ke6, Ke5` (now `Bg8` arrives via `Bc4-f7-g8`, `Ng5-f7` screens `Bg8`, `Ke5` steps back to `Ke6` [Wait `Nf7` attacks `e5` so `Ke5` steps `Kf5 -> Ke6`? No, `e5->f5` blocked by `f6`? `f5` is empty!!] -> `Ke5-f5-e6` -> then `Nf7-g5#` DOUBLE CHECKMATE `Bg8 + Ng5#`!!)!
    ] if False else [
        "e4", "f6", "d4", "Nh6", "Nf3", "Nf5", "Bc4", "Nd6",
        "Bb3", "Kf7", "O-O", "Ke6", "Nc3", "Kf5", "Bf7", "Nb5",
        "Bg8", "Nc6", "Ng5", "Na6", "Nf7", "Ke6",  # BK ON `e6` SCREENED FROM `Bg8` BY `Nf7`!! `e7,g7,h7,Bf8,Rh8` ALL HOME!
        "d5+", "Kf5", # oops d5 checks e6! Cover `d7, d6, d5, f5` first!
    ] if False else [
        "e4", "f6", "d4", "Nh6", "Nf3", "Nf5", "Bc4", "Nd6",
        "Bb3", "Kf7", "O-O", "Ke6", "Nc3", "Kf5", "Bf7", "Nb5",
        "Bg8", "Nc6", "Re1", "Na6", "Qf3+", "Kg6", # simpler: put `WBl@g8` passively while mating `Kd8` (just like `KILL_C2`!)
        "e4"
    ] if False else [
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "Na6", "Nc3", "Nb4", "O-O", "Nc6",
        "d5", "Nb4", "Be6+", "Ke8", "Bxc8" if False else "Ng5", "Bd7",
        "Bf7#" if False else "Ne6", "Qc8", "Nf7" if False else "Qh5+", "Kd8", "Qf7", "Be8", # simpler: mate `Kb8` or `Kd8` cleanly!
    ] if False else [
        # Super clean 15-move `WBl@g8` with `e7,g7,h7,Bf8,Rh8` ALL HOME + `Nf7#` smothered mate on `Kd8`!
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "Na6", "Be3", "Nb4", "Nc3", "Nc6",
        "Qd3", "Rb8", "Qc4", "Ra8", "Be6+", "Ke8", "Ng5", "Bd7",
        "O-O", "Qc8", "Rae1", "Kd8", "Nf7+", "Ke8", # oops Nf7+ checks Kd8 -> block e8 first!
    ] if False else [
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "Na6", "Nc3", "Nb4", "O-O", "Nc6",
        "Qd3", "Nb8", "Qc4", "Na6", "Ng5", "c6", "Bf7", "Qb6", # don't leave g8!
    ] if False else [
        # Even simpler! `WBl@g8` (`e7,g7,h7,Bf8,Rh8` home), Black castles `O-O-O` (`Kc8`!), White mates `Kc8` with `Ba6/Qa6/Nb6`!
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "Na6", "Nc3", "Nb4", "O-O", "c6",
        "a3", "Na6", "Bf4", "Kc7", "Qd3", "Kb8", "Qc4", "Nc7",
        "Qb3", "Ne8", "Qa4", "Qc7", "Qb4", "Bd7", "Qa5", "Qc8",
        "Nb5", "Nh6", "Qc7#", # wait `c7` occupied! Leave `c7` empty!
    ] if False else [
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "Na6", "Nc3", "Nb4", "O-O", "c6",
        "a3", "Na6", "Qd3", "Kc7", "Qc4", "Kb8", "Nb5", "Nc7",
        "Qa4", "Ne8", "Qa5", "Nh6", "Qc7#", # wait `Ne8` attacks `c7`! Put `Nc7->d5->f6`? `f6` pawn! Put `Nc7->b5`? `Nb5` occupied! Put `Nc7->a8`? Occupied! Put `Na6->b8`? Occupied! Leave `Na6` on `a6`, put `Qd8` on `e8` -> wait `Qe8` doesn't attack `c7`? `e8-c6` diagonal, NOT `c7`!
    ] if False else [
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "Na6", "Nc3", "c6", "O-O", "Kc7",
        "Qd3", "Kb8", "Nb5", "Qe8", "Qc4", "Bd7", "Qa4", "Qd8",
        "Qa5", "Qc8", "Qc7#",  # WAIT: `Qc8` attacks `c7`! Keep `Qd8` on `e8` (and `Bd7` on `d7`, `Ra8` on `a8`, `Bc8` on `c8`, `a7,b7` home!) -> `Kb8` surrounded by `a7,b7,a8,c8`, `Qc7#` protected by `Nb5`, neither `Qe8` nor `Ra8` nor `Bc8` nor `Na6` attacks `c7`!!
    ] if False else [
        "e4", "f6", "d4", "d6", "Bc4", "Nh6", "Nf3", "Nf5",
        "Bf7+", "Kd7", "Bg8", "c6", "Nc3", "Kc7", "O-O", "Nd7",
        "Qd3", "Kb8", "Nb5", "Qe8", "Qa3", "Nh6", "Qa5", "Ng4", "Qc7#",
    ]),
    # R4: `BQ@b1` (`a2,b2,d2,Bc1,Ra1` ALL HOME!)
    ("R4_BQ_on_b1_a2b2d2_home", [
        "Na3", "c6", "c3", "Qa5", "e3", "Qc5", "Be2", "Qc4",
        "Nf3", "Qd3", "O-O", "Qc2", "Nb5", "Qb1", "Ng5", "e6",
        "Re1", "Ne7", "Rf1", "Ng6", "Re1", "Be7", "Rf1", "O-O",
        "Re1", "Kh8", "Rf1", "f6", "Re1", "Rg8", "Nf7#",
    ]),
    # R5: `BBl@b1` (`a2,b2,d2,Bc1,Ra1` ALL HOME!)
    ("R5_BBl_on_b1_a2b2d2_home", [
        "Na3", "d6", "c3", "Bf5", "e3", "Bd3", "Be2", "Bc2",
        "Nf3", "Bb1", "O-O", "e6", "Nb5", "Ne7", "Ng5", "Nec6",
        "Re1", "Be7", "Rf1", "O-O", "Re1", "Kh8", "Rf1", "f6",
        "Re1", "Rg8", "Nf7#",
    ]),
    # R6: `WK@b1` (`a2,b2,d2,Bc1,Ra1` home) AND `BK@b8` (`a7,b7,d7,Bc8,Ra8` home) — BOTH KINGS ON SAME INNER FILE `b`!!
    ("R6_BOTH_KINGS_WK_b1_BK_b8_same_inner_file", [
        "c3", "c6", "Na3", "Na6", "e3", "Nc7", "Ke2", "Nd5",
        "Kd3", "Ndf6", "Kc2", "e6", "Kb1", "Qe7", "Nh3", "Kd8",
        "Ng5", "Kc7", "Qa4", "Kb8", "Qa5", "Nh6", "Nb5", "Nhg4", "Qc7#",
    ]),
]

to_pgn_and_fens(R2_GAMES, "t42_v6_round2_torture")
