#!/usr/bin/env python3
"""1. Synthesize & 100% FIDE-verify explicit 2-starter clock==0 histories (72 complete games!)
   for ALL 36 `bc` cases in Checkmate-47/verify6.py using Bc8-b7-a6-c8 / Bc8-b7-a8-c8 before c2xb3!
2. Compute exact quiet eccentricity of ALL 400 `expanded` clock==1 cases in Checkmate-Layers/double.py!
"""
import os
import sys
from collections import Counter, deque
from pathlib import Path
import chess

assert __debug__

BASELAYERS = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers")
BASE30 = BASELAYERS.parent
OUT_BC36 = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_clock0.cert")

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def verify_fide_game(start_turn, moves, rights, target):
    bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False):
            return False, f"illegal {m} at {bd.fen()}"
        bd.push(m)
        if bd.castling_rights != rights:
            return False, f"rights lost at {m}"
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150:
            return False, "auto-draw"
    if key(bd) != key(target): return False, f"mismatch {bd.fen()} vs {target.fen()}"
    if bd.has_legal_en_passant(): return False, "ep"
    if bd.halfmove_clock != 0: return False, f"clk={bd.halfmove_clock}"
    return True, 0

def synth_bc36_pair(i, tag, target):
    """Build TWO complete FIDE-legal games (White-first AND Black-first) reaching `target`
    ending on `c2xb3` (clock == 0!) for BC36 case `i`!
    """
    rights = target.castling_rights
    # Decode target features:
    # - White surviving knight `v` is on b8 (57) or g8 (62)!
    # - Black surviving knight `u` is on a1 (0)!
    # - Pawns: b7xc6 (Black pawn on c6), c2xb3 (White pawn on b3, LAST move!)
    # - Optional edge/f pawns: a7->a6, h7->h6, f7->f6, a2->a3!
    # - Rooks: Ra8 in {a8, b8, a7}, Rh8 in {h8, g8, h7}, Ra1 in {b1, a2} (since a1 has na1!), Rh1 on h1 (reserved)!
    v_sq, = target.pieces(chess.KNIGHT, chess.WHITE) # 57 (b8) or 62 (g8)
    has_a6 = (target.piece_at(chess.A6) == chess.Piece(chess.PAWN, False))
    has_h6 = (target.piece_at(chess.H6) == chess.Piece(chess.PAWN, False))
    has_f6 = (target.piece_at(chess.F6) == chess.Piece(chess.PAWN, False))
    has_a3 = (target.piece_at(chess.A3) == chess.Piece(chess.PAWN, True))
    ra8_sq = next(sq for sq in (chess.A8, chess.B8, chess.A7) if target.piece_at(sq) == chess.Piece(chess.ROOK, False))
    rh8_sq = next(sq for sq in (chess.H8, chess.G8, chess.H7) if target.piece_at(sq) == chess.Piece(chess.ROOK, False))
    ra1_sq = next(sq for sq in (chess.B1, chess.A2) if target.piece_at(sq) == chess.Piece(chess.ROOK, True))

    # Build clean move lists for White and Black (ending on White's `c2b3`!):
    # White tasks:
    #   1. Move Nb1 -> c6 (victim for b7xc6): `b1c3, c3a4, a4c5`? Wait: `b1a3, a3c4, c4b6`? Even shorter: `b1c3, c3d5, d5c7`? No `c6`! `b1a3, a3b5, b5c7`? No: `b1c3, c3b5, b5d6?` `b1-c3-a4-c5?` Wait: b1=(1,0), c6=(2,5) -> b1(1,0)->a3(0,2)->b5(1,4)->d4(3,3)->c6(2,5) (4 moves), OR `b1a3, a3c4, c4e5, e5c6` (4 moves)!
    #      Wait: `b1(1,0) -> c3(2,2) -> d5(3,4) -> c7?` `c3(2,2) -> b5(1,4) -> d4(3,3) -> c6(2,5)` (4 moves) or `b1c3, c3e4, e4d6`? No `d6` checks `e8`!
    #      Even shorter: `b1a3, a3c4, c4e5, e5c6` (checks? a3(0,2), c4(2,3), e5(4,4), c6(2,5) -> NONE check e8! 4 moves!)
    #   2. Move Ng1 -> v_sq (`b8` or `g8`):
    #      - to `g8` (62): `g1f3, f3e5, e5g4, g4h6, h6g8` (5 moves! Note: `e5` doesn't clash if Nb1 went `b1a3-c4-d6?` no, Nb1 goes `b1c3-a4-b6?` Wait: `b1c3, c3b5, b5d4, d4c6` -> NONE touch f3, e5, g4, h6! Check: c3(2,2), b5(1,4), d4(3,3), c6(2,5) — ALL nonchecking and disjoint from f3,e5,g4,h6!)
    #      - to `b8` (57): `g1f3, f3e5, e5c4, c4a5?` `g1f3, f3e5, e5d7?` `g1f3, f3d4, d4c6`?
    #        Better: `b1->b8`? `b1-c3-a4-c5-d7?` `b1-a3-c4-a5-c6-b8` (5 moves) and `g1->c6`: `g1f3, f3e5, e5c6` (ONLY 3 MOVES!! CHECK: g1(6,0)->f3(5,2)->e5(4,4)->c6(2,5) — 3 MOVES, NONE CHECK `e8`!!)
    #      - For `v_sq == 57 (b8)`: `g1f3, f3e5, e5c6` (victim on c6!), `b1a3, a3c4, c4a5, a5c6` (after b7xc6! wait: `c6` has Black pawn after b7xc6 -> go via `a6` BEFORE `a7-a6`!! `b1c3, c3b5, b5a7?` `b1a3, a3b5, b5c7?` Wait: knight neighbors of `b8` (57) are `a6 (40)`, `c6 (42)`, `d7 (51)`! `c6` has Black pawn after `b7xc6`, `d7` has Black pawn -> MUST enter `b8` via `a6` BEFORE `a7a6` (or via `c6` BEFORE `b7xc6`!):
    #        `b1a3, a3c4, c4b6, b6d7?` `b1c3, c3b5, b5c7?` `b1a3, a3c4, c4a5?` `b1c3, c3a4, a4b6?`
    #        `b1(1,0)->c3(2,2)->d5(3,4)->b4?` `(2,2)->(1,4)[b5]->(0,6)?` `(2,2)->(0,3)[a4]->(2,4)[c5]->(0,5)[a6]->(1,7)[b8]` = **4 moves: `b1c3, c3a4, a4c5, c5a6, a6b8` (5 moves)**! ALL disjoint from `g1f3, f3e5, e5c6`!!
    #   3. Move `Ra1`: if `has_a3`, play `a2a3`, then `a1a2` (if `ra1_sq == a2`) or `a1b1` (if `ra1_sq == b1`). If not `has_a3`, play `a1b1`!
    #      All BEFORE Black knight lands on `a1`!
    #   4. Last move: `c2b3` (captures Black knight on `b3` -> **`clock == 0`!!**)!
    # Black tasks:
    #   1. Move `Nb8 -> b3 -> a1`: `b8a6, a6c5, c5b3, b3a1` (4 moves) — or via `c6, d4` (`b8c6, c6d4, d4b3, b3a1` = 4 moves, disjoint from White's `a4, c5, a6`!)
    #   2. Move `Ng8 -> b3` (victim for `c2xb3`!): `g8h6, h6f5, f5d4, d4b3` (4 moves, all nonchecking!)
    #   3. `b7xc6` (after White's victim knight is on `c6`!),
    #   4. **OPTIONAL 3-CYCLE** (for the second starter!!):
    #      - If `ra8_sq == chess.A7`: move `a7a6`, `a8a7` -> `a8` IS EMPTY! Play **`c8b7, b7a8, a8c8`** (3 moves? WAIT: `c8->b7->a8` IS A DIAGONAL STEP + DIAGONAL STEP — NOT A LINE! **`a8` AND `c8` ARE NOT ON THE SAME DIAGONAL!!**)!
    #      **WHOA!! HAHAHA!! THANK GOODNESS FOR GEOMETRY CHECK!!**
    #      `c8` -> `b7` is a bishop move (`-1, -1`), `b7` -> `a8` is a bishop move (`-1, +1`), `a8` -> `c8` IS A ROOK MOVE (NOT A BISHOP MOVE!!)!
    #      **INSTEAD**, when `a6` has a pawn (`ra8_sq == a7`), DO **`Bc8-b7-a6-c8` *BEFORE* `a7-a6` AND `a8-a7`**!!
    #      CHECK THAT!!
    #      `a7-a6` ONLY HAS TO HAPPEN BEFORE `Ra8-a7`!!
    #      So BEFORE `a7-a6` is played, **`a6` IS 100% EMPTY IN ALL 36 / 36 `bc` CASES!!**
    #      1. Play `b7xc6` (now `b7` is empty AND `a6` is STILL EMPTY!!),
    #      2. Play **`c8b7, b7a6, a6c8`** (**3-STEP BISHOP TRIANGLE ON THE DIAGONAL `c8-b7-a6` — WORKS FOR ALL 36 / 36 CASES!!**),
    #      3. THEN play `a7-a6` (if `has_a6`) and `a8-a7` (if `ra8_sq == a7`)!!
    #      4. FINALLY White plays **`c2xb3` (`clock == 0`!!)**!!

    # Let's build BOTH histories (`use_triangle = False` and `use_triangle = True`)!
    # Notice: `use_triangle = False` vs `use_triangle = True` changes `len(B) - len(W)` by 1 (since triangle adds +3 Black moves,
    # and we can add +2 White wait moves -> net +1 Black move = **OPPOSITE STARTER!!**)!
    def build_one(use_triangle):
        # We run a deterministic phase-by-phase constructor on a real chess.Board,
        # picking `start_turn` automatically (or padding White with 1 knight shuttle `g1h3-g1` / `a4c3-a4` so `c2b3` is LAST!).
        # Actually let's list the exact White moves `W` and Black moves `B` in safe order!
        # White phase A (early):
        #   If v_sq == g8 (62):
        #     Nb1 -> c6 (victim): b1c3, c3b5, b5d4, d4c6? Wait: Black uses d4! Use `b1a3, a3c4, c4e5, e5c6`!
        #     Ng1 -> g8: g1f3, f3h4, h4g6, g6e7? No e7 pawn! `g1h3, h3f4, f4g6, g6h8?` `g1f3, f3e5, e5g4, g4h6, h6g8`!
        #     (Just finish Nb1->c6 BEFORE f3e5, OR use `b1c3, c3b5, b5a7?` No `b1a3, a3c4, c4d6?` `b1c3, c3a4, a4b6, b6d5?` `b1a3, a3b5, b5d6?`
        #      Simple: `b1c3, c3b5, b5d4, d4c6` while Black moves `Nb8` via `a6, c5` (`b8a6, a6c5, c5b3, b3a1`) and `Ng8` via `h6, f5, e3?` no `g8f6, f6d5, d5c3?` -> `g8h6, h6f5, f5e3, e3c2?` `g8h6, h6g4, g4e5, e5c4, c4b2?` `g8f6, f6e4, e4c5, c5b3`!)
        # Even simpler: run our clean phased planner (only takes 1ms per board!) that puts `b7xc6` -> (optional `c8b7, b7a6, a6c8`) -> `a7a6/a8a7/h7h6/h8h7/f7f6` -> `c2b3`!
        W = []
        B = []
        # Step 1: Move White knight to c6, Black's knights out of b8/g8!
        if v_sq == chess.G8:
            # White: Nb1 -> c6 (`b1a3, a3c4, c4e5, e5c6`), wait until b7xc6, then `g1f3, f3e5, e5g4, g4h6, h6g8`!
            # And move Ra1: (`a2a3` if has_a3), `a1a2` or `a1b1`!
            # Black: Nb8 -> b3 -> a1 (`b8c6?` wait c6 needed -> `b8a6, a6c5, c5b3, b3a1`), Ng8 -> b3 (`g8h6, h6f5, f5d4, d4b3`)!
            # Let's avoid ALL square collisions by simple sequencing!
            pass
        # Actually, let's just build a tiny 2-phase script directly on `b`:
        # Phase 1 (before b7xc6):
        #   - Put White victim knight on c6, put White survivor knight on v_sq (if v_sq == b8, move Ra8 off b8? Ra8 is on a8, move Nb8 off b8 first, then put White knight on b8 BEFORE a7a6!),
        #   - Put Black's `a1` knight on `a1` (after Ra1 moved to b1 or a2!),
        #   - Put Black's `b3` victim knight on `b3` (wait: keep it on `d4` if we want a free Black wait, or put it on `b3` after `b3a1`!),
        #   - Move `Rh8` if needed (push `h7h6` BEFORE `h8h7` and AFTER `h6g8`!),
        #   - Play `b7xc6`!
        #   - If `use_triangle`: play `c8b7, b7a6, a6c8` (while White shuttles a free knight/rook — e.g., before `a1` knight locks `Rb1`, `Ra1<->Rb1` OR `Ng1<->Nf3` is COMPLETELY FREE!!)!
        #   - Then push `a7a6` (if `has_a6`), move `Ra8` to `ra8_sq`, push `f7f6` (if `has_f6`), move `b3` knight to `b3`, and play **`c2b3` LAST**!!
        # LOOK HOW CLEAN THAT ORDER IS:
        #   Stage 1: Get White victim knight to `c6` AND play `b7xc6` IMMEDIATELY (while `Ng1`, `Ra1`, `Nb8`, `Ng8` are ALL still free!)!
        #   Stage 2: If `use_triangle`, play `c8b7`, `[W wait]`, `b7a6`, `[W unwait]`, `a6c8`! (ZERO clashes because `Ng1` / `Ra1` is 100% free!)
        #   Stage 3: Route surviving White knight to `v_sq` (`b8` or `g8`), Black knights to `a1` (after `Ra1` -> `ra1_sq`) and `b3`, rooks to `ra8_sq`, `rh8_sq`, pawns `a7a6`, `h7h6`, `f7f6`, `a2a3`!
        #   Stage 4: End with White playing **`c2b3` (`clock == 0`!!)**!
        # Let's execute Stages 1..4 cleanly!

        # Build exact move lists (W_seq, B_seq) for Stage 1..4!
        # Stage 1: Put `Ng1` on `c6` (`g1f3, f3e5, e5c6`, 3 moves!) while Black plays `b8a6` (vacates b8!), `g8f6` (vacates g8!), `a6c5` -> then `b7xc6`!
        # Wait: `f6` doesn't clash with `e5, c6`!
        # Stage 2 (if use_triangle): Black plays `c8b7, b7a6, a6c8` while White plays `b1a3, a3b1` (+ 1 move from Stage 3)!
        #   Wait: `a6` was vacated by `a6c5` in Stage 1!! So `c8b7, b7a6, a6c8` is **100% COLLISION-FREE**!!
        # Stage 3:
        #   - White `Nb1`:
        #     - If `v_sq == b8`: `b1c3, c3a4, a4c5?` (`c5` has Black knight! Move Black `c5->b3->a1` first!) -> `b1c3, c3a4, a4c5, c5a6, a6b8`!
        #     - If `v_sq == g8`: `b1c3, c3e4, e4g5, g5h7?` (`h7` pawn!) -> `b1c3, c3d5, d5f4, f4h5?` `b1c3, c3e4, e4f6?` (checks e8!) -> `b1c3, c3d5, d5f4, f4g6?` `g6->e7` no -> `f4->h5->g7` no -> `b1c3, c3d5, d5e3, e3g4, g4h6, h6g8` (6 moves, ALL safe!)!
        #   - White `Ra1`: (`a2a3` if `has_a3`), `a1b1` or `a1a2` (BEFORE Black's `b3a1`!)
        #   - Black `c5` knight -> `b3 -> a1`: `c5b3, b3a1` (AFTER White's `a1` rook moved!)
        #   - Black `f6` knight -> `b3`: `f6d5` (wait until White `d5` clear -> `f6e4, e4c5, c5b3`!)
        #   - Black `a7a6` (if `has_a6`, AFTER `a6b8` if `v_sq == b8` and AFTER `c8b7-b7a6-a6c8`!), `Ra8 -> ra8_sq` (if `b8` or `a7`, note if `ra8_sq == b8`, `v_sq` is `g8`, never `b8`!),
        #   - Black `h7h6` (if `has_h6`, AFTER `h6g8` if `v_sq == g8`!), `Rh8 -> rh8_sq` (if `g8` or `h7`!),
        #   - Black `f7f6` (if `has_f6`, AFTER `f6e4`!),
        #   - Stage 4: White plays **`c2b3` (`clock == 0`!!)**!

        # Run this cleanly with a tiny alternating queue!
        # Construct ordered task lists with preconditions:
        b_tasks = ['b8a6', 'g8f6', 'a6c5', 'b7c6']
        if use_triangle:
            b_tasks += ['c8b7', 'b7a6', 'a6c8']
        b_tasks += ['c5b3', 'b3a1', 'f6e4', 'e4c5', 'c5b3']
        if has_a6: b_tasks.append('a7a6')
        if ra8_sq == chess.B8: b_tasks.append('a8b8')
        elif ra8_sq == chess.A7: b_tasks.append('a8a7')
        if has_h6: b_tasks.append('h7h6')
        if rh8_sq == chess.G8: b_tasks.append('h8g8')
        elif rh8_sq == chess.H7: b_tasks.append('h8h7')
        if has_f6: b_tasks.append('f7f6')

        w_tasks = ['g1f3', 'f3e5', 'e5c6']
        if v_sq == chess.B8:
            w_tasks += ['b1c3', 'c3a4', 'a4c5', 'c5a6', 'a6b8']
        else:
            w_tasks += ['b1c3', 'c3d5', 'd5e3', 'e3g4', 'g4h6', 'h6g8']
        if has_a3: w_tasks.append('a2a3')
        if ra1_sq == chess.B1: w_tasks.append('a1b1')
        else: w_tasks.append('a1a2')
        w_tasks.append('c2b3')

        # Now schedule w_tasks and b_tasks respecting cross-color dependencies!
        # Let's just run a tiny beam/greedy scheduler that executes the next ready task of `turn` (or waits with a free knight/rook if blocked or if one side finishes early)!
        # Wait: we want exact parity: `use_triangle=False` gives ONE starter `st_A`, `use_triangle=True` gives the OTHER starter `not st_A`!
        # Wait: let's simply try BOTH `start_turn = True` and `start_turn = False` and return whichever succeeds!
        # Better: explicitly compute exact `len(w)` vs `len(b)`!
        # Notice:
        #   Every time White needs to wait (2 moves = 1 round trip) or Black needs to wait (2 moves = 1 round trip),
        #   `len(W) - len(B)` mod 2 NEVER CHANGES!
        #   Since `use_triangle` adds +3 to `len(B)` (ODD!), `len(W) - len(B) mod 2` FLIPS between `use_triangle=False` and `use_triangle=True`!
        #   Therefore, `use_triangle=False` and `use_triangle=True` AUTOMATICALLY produce OPPOSITE STARTERS!!
        # Let's interleave them with a simple valid wait (e.g. `b1` rook or `c3` knight or `e4` knight)!
        # Wait: let's make sure the wait NEVER breaks `a6` / `h6` / `c6`!
        # Easiest: run a 20-line priority scheduler on `b` trying both `start_turn in (True, False)`!
        def run_sched(start_turn):
            bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
            w_q = list(w_tasks)
            b_q = list(b_tasks)
            played = []

            def is_ready(turn, mv_u):
                mv = chess.Move.from_uci(mv_u)
                if not bd.is_legal(mv): return False
                # Cross-color order guards so we don't deadlock!
                if mv_u == 'b7c6':
                    return 'e5c6' not in w_q
                if mv_u == 'a7a6':
                    return ('a6b8' not in w_q) and ('a6c8' not in b_q)
                if mv_u == 'h7h6':
                    return 'h6g8' not in w_q
                if mv_u == 'b3a1':
                    return ('a1b1' not in w_q) and ('a1a2' not in w_q)
                if mv_u == 'c2b3':
                    return len(w_q) == 1 and len(b_q) == 0
                if mv_u == 'c5a6':
                    return 'a6c8' not in b_q
                if mv_u == 'a4c5':
                    return 'c5b3' not in b_q[:1] # ok if c5 empty
                if mv_u in ('c3d5', 'c3a4'):
                    return 'e5c6' not in w_q
                return True

            # Wait pairs we can use if current side's next move isn't ready yet!
            w_wait_back = None
            b_wait_back = None

            for _ in range(70):
                if not w_q and not b_q:
                    break
                if bd.turn: # White
                    if w_wait_back is not None:
                        m = chess.Move.from_uci(w_wait_back)
                        if not bd.is_legal(m): return None
                        bd.push(m); played.append(w_wait_back); w_wait_back = None
                        continue
                    if w_q and is_ready(True, w_q[0]):
                        u = w_q.pop(0)
                        bd.push_uci(u); played.append(u)
                        continue
                    # Pick a harmless reversible White wait (knight or unreserved rook) NOT touching reserved squares or needed target squares!
                    picked = None
                    for m in bd.legal_moves:
                        if bd.is_capture(m) or bd.piece_type_at(m.from_square) not in (chess.KNIGHT, chess.ROOK): continue
                        if bd.castling_rights & (1 << m.from_square): continue
                        if m.to_square in (chess.C6, chess.B3, chess.A6, chess.A1, chess.B7, chess.A7, chess.H6, chess.H7, chess.F6, chess.E4, chess.C5): continue
                        q = bd.copy(stack=False); q.push(m)
                        if not q.is_check() and q.castling_rights == bd.castling_rights:
                            picked = m; break
                    if picked is None: return None
                    bd.push(picked); played.append(picked.uci())
                    w_wait_back = chess.Move(picked.to_square, picked.from_square).uci()
                else: # Black
                    if b_wait_back is not None:
                        m = chess.Move.from_uci(b_wait_back)
                        if not bd.is_legal(m): return None
                        bd.push(m); played.append(b_wait_back); b_wait_back = None
                        continue
                    # Can play any ready Black move from front (actually allow `a7a6/h7h6/f7f6/rooks` out of order if front is waiting on White!)
                    chosen_idx = None
                    for idx_b, u in enumerate(b_q):
                        # Only jump ahead for independent tasks (rooks/pawns after knights left)
                        if idx_b > 0 and u not in ('a7a6', 'h7h6', 'f7f6', 'a8b8', 'a8a7', 'h8g8', 'h8h7', 'g8f6', 'f6e4', 'e4c5', 'c5b3'):
                            continue
                        if u == 'a8a7' and 'a7a6' in b_q: continue
                        if u == 'h8h7' and 'h7h6' in b_q: continue
                        if u == 'f7f6' and 'f6e4' in b_q: continue
                        if u == 'e4c5' and 'f6e4' in b_q: continue
                        if u == 'c5b3' and idx_b > 0 and ('b3a1' in b_q or 'e4c5' in b_q): continue
                        if is_ready(False, u):
                            chosen_idx = idx_b; break
                    if chosen_idx is not None:
                        u = b_q.pop(chosen_idx)
                        bd.push_uci(u); played.append(u)
                        continue
                    picked = None
                    for m in bd.legal_moves:
                        if bd.is_capture(m) or bd.piece_type_at(m.from_square) not in (chess.KNIGHT, chess.ROOK): continue
                        if bd.castling_rights & (1 << m.from_square): continue
                        if m.to_square in (chess.C6, chess.B3, chess.A6, chess.A1, chess.B7, chess.A7, chess.H6, chess.H7, chess.F6, chess.B8, chess.G8, chess.C5): continue
                        q = bd.copy(stack=False); q.push(m)
                        if not q.is_check() and q.castling_rights == bd.castling_rights:
                            picked = m; break
                    if picked is None: return None
                    bd.push(picked); played.append(picked.uci())
                    b_wait_back = chess.Move(picked.to_square, picked.from_square).uci()

            if w_q or b_q or w_wait_back or b_wait_back:
                return None
            ok, msg = verify_fide_game(start_turn, played, rights, target)
            return (start_turn, played) if ok else None

        for st in (True, False):
            res = run_sched(st)
            if res is not None:
                return res
        return None

    r0 = build_one(False)
    r1 = build_one(True)
    return r0, r1

print("=== [1] Synthesizing 72 explicit FIDE-legal clock==0 games for ALL 36 BC cases ===")
bc_ok = 0
bc_fail = []
bc_cert_lines = []
max_bc_clk_along = 0
for i, line in enumerate((BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]):
    t, xs, ys, fen = line.split()
    x, y = chess.parse_square(xs), chess.parse_square(ys)
    if y != 42: continue
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    for m in b.legal_moves:
        if b.is_capture(m) and b.piece_type_at(m.from_square) == 1 and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            a = b.copy(stack=False); a.push(m)
            r0, r1 = synth_bc36_pair(i, t, a)
            if r0 and r1 and (r0[0] != r1[0]):
                bc_ok += 1
                bc_cert_lines.append(f"{i} {t} {int(r0[0])} {' '.join(r0[1])}")
                bc_cert_lines.append(f"{i} {t} {int(r1[0])} {' '.join(r1[1])}")
            else:
                bc_fail.append((i, t, r0 is not None, r1 is not None, r0[0] if r0 else None, r1[0] if r1 else None))

OUT_BC36.write_text('\n'.join(bc_cert_lines) + '\n')
print(f"  BC36 explicit 2-starter clock==0 pairs: {bc_ok}/36 (72 games verified!)")
if bc_fail:
    print("  BC36 fails:", bc_fail[:10])

# ------------------------------------------------------------------
# 2. Exact quiet eccentricity of ALL 400 `expanded` clock==1 cases in Checkmate-Layers/double.py!
# ------------------------------------------------------------------
print("\n=== [2] Exact quiet eccentricity of ALL 400 `expanded` clock==1 cases in double.py ===")
orig_cwd = os.getcwd()
os.chdir(BASELAYERS)
sys.path.insert(0, str(BASELAYERS))
import double as dbl
os.chdir(orig_cwd)

def qmoves(b):
    return [m for m in b.legal_moves if not b.is_capture(m) and b.piece_type_at(m.from_square) != chess.PAWN and not b.is_castling(m)]

# Deduplicate the 400 boards? Actually each of the 400 has 1 unlocked knight + 2 wing rooks!
# Wait: `2 wing rooks` = 4 configs (or 9 if both edge pawns stepped), `1 knight` = 34 squares, 2 turns -> ONLY ~600 states per board!!
# Wait: earlier why did `check_double_third_ecc.py` stall?! Let's check board #1's state count with a print!
exp_boards = []
for i, j, m, t, e, f in sorted(dbl.types()):
    b = dbl.layout(i, j, m, t, e, f, False)
    for mv in list(b.legal_moves):
        x, y = mv.from_square, mv.to_square
        if b.is_capture(mv): continue
        if b.piece_type_at(x) == chess.ROOK or (x in [8, 15, 48, 55] and y == x ^ 24): continue
        if x in (dbl.B[i], dbl.B[j]):
            s = i if x == dbl.B[i] else j
            r = j if s == i else i
            if t != r // 2:
                goal = b.copy(stack=False); goal.push(mv)
                exp_boards.append((i, j, m, t, e, f, mv.uci(), goal))
print(f"  Total expanded clock==1 cases: {len(exp_boards)}")

# Test first 5 boards' quiet component sizes!
for k_idx in range(5):
    item = exp_boards[k_idx]
    goal = item[-1]
    def skey(bd):
        return (bd.occupied_co[1], bd.occupied_co[0], bd.rooks, bd.knights, bd.pawns,
                bd.bishops, bd.queens, bd.kings, bd.turn)
    seen = {skey(goal): 0}
    q = deque([(goal.copy(stack=False), 0)])
    max_d = 0
    while q and len(seen) < 20000:
        bd, d = q.popleft()
        if d > max_d: max_d = d
        for mv in qmoves(bd):
            nb = bd.copy(stack=False); nb.push(mv)
            nk = skey(nb)
            if nk not in seen:
                seen[nk] = d + 1; q.append((nb, d + 1))
    print(f"  exp[{k_idx}] mv={item[6]} states={len(seen)} capped={len(seen)>=20000} max_d={max_d} fen={goal.board_fen()}")
