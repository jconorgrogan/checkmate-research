# SA-17: 32-Piece (Zero-Capture) Checkmate Lower & Upper Bound Breakthrough

**Writable track directory:** `/Users/computer/checkmate-work/tracks/t17_32p_bounds/`  
**Showcase PGN archive:** `/Users/computer/checkmate-work/tracks/t17_32p_bounds/TrackA_32p_Samples.pgn` (40 FIDE-legal games, 20 White-win + 20 Black-win, 20 Kingside + 20 Queenside)  
**Baseline compared against:** `Wing-Bounds.csv` / `Supply-Bounds.csv` (32-piece zero-capture row)

---

## 1. Executive Scoreboard (Exact Arbitrary-Precision Integers)

| Metric | Old Baseline (`Wing` / `ceiling.py`) | New SA-17 Breakthrough | Improvement Factor | Orders of Magnitude |
|---|---:|---:|---:|---:|
| **Lower Bound (per winner)** | `146,167,087,344` | **`24,051,167,947,811,550,012`** | **`164,545,715.35x`** | **`+8.2163`** |
| **Lower Bound (combined)** | `292,334,174,688` | **`48,102,335,895,623,100,024`** | **`164,545,715.35x`** | **`+8.2163`** |
| **New Track A alone (per winner)** | — | `24,051,167,801,644,462,668` | — | — |
| **New Track A alone (combined)** | — | `48,102,335,603,288,925,336` | — | — |
| **Upper Bound (per winner)** | `135,797,938,796,775,179,932,723,962,116,640` | **`14,320,119,883,886,474,086,356,072,489,380`** | **`9.4830x` (`89.45%` cut)** | **`-0.9769`** |
| **Upper Bound (combined)** | `271,595,877,593,550,359,865,447,924,233,280` | **`28,640,239,767,772,948,172,712,144,978,760`** | **`9.4830x` (`89.45%` cut)** | **`-0.9769`** |
| **Upper / Lower Gap Ratio** | `9.2906 × 10^20` (`10^20.968`) | **`5.9540 × 10^11` (`10^11.775`)** | **`1.5604 × 10^9x` (1.56B-fold!)** | **`-9.1932`** |

*Note on Lower Bound Disjointness:* Every prior 32-piece lower bound (`Prior32`, `Gate`, `Center`, `Wing` = `146,167,087,344` per winner) places at least one king on its starting square (`e1` or `e8`). Every Track A board places both kings in opposite sheltered corners (`{h1, h8}` on the Kingside wing, `{a1, a8}` on the Queenside wing). Hence Track A (`24,051,167,801,644,462,668` per winner) and `Wing` (`146,167,087,344` per winner) are **100% disjoint**, giving the exact additive total `24,051,167,947,811,550,012` per winner (`48,102,335,895,623,100,024` combined).

---

## 2. Track A: 32-Piece Lower Bound — "3-Phase Diamond Super-Highway"

### 2.1 Core Architectural Breakthrough

Why was the prior 32-piece lower bound (`Wing`, `1.46 × 10^11`) stuck at `10^11`?
1. It kept kings on `e1/e8` and froze most pawns in narrow corridors, leaving few free working squares for officer permutation.
2. Without a reversible multi-piece mixing chamber, officers could only reach small independent pockets.

Our **3-Phase Diamond Super-Highway** solves zero-capture high-entropy routing simultaneously across **all 11 non-shelter officers**, **570,240 pawn structures per wing**, and **7 waiting-rook rank-1 stops**, mirrored across **2 disjoint wings** (`Kh1/Kh8` and `Ka1/Ka8`) and **2 winners** (White and Black, both from standard White-first chess):

1. **Corner Shelters & Waiting Rooks (Zero Accidental Check, Arbitrary Tempo Control):**
   - On the Kingside reference wing (White wins): White shelters `Kh1` behind pawns `g2, h2` (with `h2` optionally pushed to `h3, h4, h5` at the end) and a waiting rook `WR_wait` oscillating on `f1 <-> g1` (sliding left across any empty prefix `{f1, e1, d1, c1, b1, a1}` or landing on `g1` right before mate). Black shelters `Kh8` behind pawns `g7, h7` and waiting rook `BR_wait` oscillating on `f8 <-> g8`.
   - White's mating knight `Nh6` stays parked on `h6` throughout Phases 1–3, delivering the airtight smothered-style zero-capture checkmate `...Rf8-g8, Nh6-f7#` (while `a4, a5` pawns stay fixed on the `a`-file, preventing any accidental check or king escape).
   - **Queenside Disjoint Wing:** Exact file reflection (`a <-> h`) gives `Ka1/Ka8` shelters, `Na6-c7#` mate, `WR_wait` on `b1..h1`, `BR_wait` on `b8/c8`, and `h4, h5` fixed pawns. Disjoint from Kingside because king squares `{h1, h8}` and `{a1, a8}` are disjoint.
   - **Black-Win Color Twins (Standard White-First FIDE Chess):** Every Kingside/Queenside White-win game is mirrored via rank-reflection + color-exchange into a Black-first game, then converted into a standard **White-first** game using the 4-ply exact parity-inversion prefix:
     - Kingside Black-win: `1. Nc3 a6 2. Nb1 a5` followed by the mirrored Kingside sequence (verified 51 plies to exact mirrored Phase-0 state in `chess==2.0.0`).
     - Queenside Black-win: `1. Nf3 h6 2. Ng1 h5` followed by the mirrored Queenside sequence (verified 55 plies to exact mirrored Phase-0 state in `chess==2.0.0`).
   - **Phase-0 Opening Templates (Verified in `chess==2.0.0`):**
     - `KINGSIDE_P0`: 48 plies (clock 44), castles `O-O`/`O-O`, parks `Kh1, Kh8, Nh6, a4, a5, e3, e6`, leaves `b2,c2,d2,f2` and `b7,c7,d7,f7` unmoved (with `Bc1` on `c1`, `Bc8` on `c8`), and places all other 9 mobile officers inside `U_11`.
     - `QUEENSIDE_P0`: 52 plies (clock 48), exact file-reflection target of `KINGSIDE_P0` (castling `O-O-O`/`O-O-O` plus 2-move king tuck `Kc1-b1-a1` / `Kc8-b8-a8`).
     - All `4` waiting-rook phase flips `(w_flip, b_flip) in {0, 1}^2` verified via 3-move neutral loops (`f1-g1-f1-g1` vs `e4-c4-d4-e4`, `f8-g8-f8-g8` vs `e5-c5-d5-e5`), allowing exact landing on `BR_wait@f8` (for `...Rf8-g8`) and any desired `WR_wait in {g1, f1, e1, d1, c1, b1, a1}` with Black to move right before mate!

2. **Phase-1 to Phase-3 Pawn Expansion (`228` Phase-1 -> `570,240` Final Pawn Structures per Wing):**
   - Let the **17-square mixing highway** be `U_17 = {b4..h4, b5..h5, g3, h3, g6}`.
   - During Phases 1–2, pawns on files `b, c, d, e, f` take any of `228` canonical Phase-1 layouts avoiding `U_17`, with `e`-pawns fixed at `(e3, e6)`, `f`-pawns at `(f2/f3, f7)` (**holding Black's `f7` pawn back as a guaranteed legal floating FIDE 75-move clock reset `f7-f6`!**), and at least one of `{b2, d2}` advanced (freeing `Bc1`) and at least one of `{b7, d7}` advanced (freeing `Bc8`).
   - After Phase-2 officer routing finishes, Phase 3 pushes pawns forward into empty squares of ranks 4–5 (strictly preserving `w_f < b_f`, avoiding any occupied officer square, never opening a check on `Kh1/Kh8` or defense of `f7`), plus optionally advances White's `h2` pawn to `h2, h3, h4, h5` (when the cleared path above `h2` is unoccupied by officers — note `h3, h4, h5` belong to `U_11`, and advancing `h2 -> h_end` only requires `h3..h_end` empty of officers!).
   - Across the 228 Phase-1 layouts, this expands canonically and injectively to `142,560 × 4 = 570,240` reachable pawn structures per wing.

3. **Phase-2 Reversible 11-Officer Routing (`S_U -> E_bot -> S_U_flip -> E_top -> U_11 -> U_left`):**
   - **11 mobile officers:** `WQ, WR, WBl, WBd, WN, BQ, BR, BBl, BBd, BN1, BN2`.
   - **Stage 1 -> `S_U`:** Starting from `KINGSIDE_P0`, frees `Bc1` and `Bc8`, pushes Phase-1 pawns, and interleaves the 11 officers into the canonical staging configuration `S_U ⊂ U_17` (`BQ@b5, WR@c5, BR@d5, WQ@e5, WBl@f5, BBd@g5, BBl@h5, BN1@h4, WBd@g3, WN@h3, BN2@g6`). Verified exhaustively across **all `228/228` Phase-1 layouts** in `chess==2.0.0` with exact maximum arrival halfmove clock **`35`**!
   - **Stage 2.1 (`E_bot` peeling):** Static bottom-up peeling order on exterior ranks `1–3` (`E_bot`). Each officer exits `S_U` to its launch portal on `L_bot = {b4..g4}` via a precomputed subset-safe `U_17` export plan (verified across all `2^10 = 1,024` remaining-officer subsets!) and travels via shortest collision-free path into `E_bot`.
   - **Stage 2.2 (`S_U -> S_U_flip` & `E_top` peeling):** Flips the 6 rank-5 officers to rank 4 (`S_U_flip`, `<= 7` plies across all `2^6` subsets), then peels exterior ranks `6–8` (`E_top`) via `L_top = {b5..g5}` using verified subset-safe `U_17` export plans.
   - **Stage 2.3 (`U_11` evacuation & `U_left` peeling):** Any remaining `k_U <= 5` officers evacuate rightmost-first from `{b4, c4, d4}` into the **11-square right chamber** `U_11 = {e4..h5, g3, h3, g6}` (`EVAC_U11`: all 11 distinct valid squares; `<= 8` plies interleaved, or `<= 10` plies uninterleaved in `track_a_witness.py` when all 3 of `{BR, WR, BQ}` remain). From `U_11`, officers destined for `U_left = {b4, b5, c4, c5, d4, d5}` are peeled leftmost-first via `U_11` launch squares.
   - **Stage 2.4 (`U_11` universal reconfiguration):** Exhaustive BFS (`track_a_verify_core.py`) verified that with `WN ∉ {g6, e5, g4, h4}` and `BN ∉ {g3, g4}` (eliminating a unique 5-piece mutual deadlock `Bl@h3, Bd@e5, WN@f4, BN@g4, BN@h5`, and weakening Queens to Rooks inside `U_11` for safety), **all `134/134` distinct officer multisets of size `1..5` (721,666 labeled states total)** form a **single 100%-connected component** (worst BFS radius `24`, worst launch distance `18`)!

4. **Checkmate Safety Guards (100% Zero-Escape, Zero-Accidental-Check):**
   - No Black officer may guard `f7` (forbidding Black knights on `{d6, d8, e5, g5, h6}`, Black queens/rooks on rank 7 or `f`-file above `f6`, Black queens/bishops on `B_DIAG_F7_ALWAYS = {e8, g6, h5}` [with `g8` occupied by `BR_wait` and `e6` occupied by Black's Phase-1 `e`-pawn] and `{d5, c4, b3, a2}` when `e6` is open—i.e. whenever Phase 3 advances `e6 -> e5/e4`, enforced explicitly via `B_DIAG_F7_EOPEN`!).
   - No Black officer may check `Kh1` (blocked by `g2, h2`, forbidding Black knights on `f2, g3` and Black `Q/R` on rank 1 to the right of `WR_wait`, while `WR_wait` slides only across empty squares from `f1` leftward!).
   - No White officer may check `Kh8` before `Nh6-f7#` (forbidding `WN` on `g6` and White sliders on `g7/h7`-blocked rays).
   - No unintended en passant escape (no Black pawn can be captured en passant on the mating ply since `Nh6-f7#` is a knight move!).

### 2.2 Exact FIDE 75-Move & 5-Fold Legality Proof (Zero Slack, Gate 2 Lock)

Every single one of the `48,102,335,603,288,925,336` counted Track A games satisfies **both** FIDE automatic draw rules (Article 9.6.1 fivefold repetition and Article 9.6.2 seventy-five-move rule):

1. **5-Fold Repetition:** Applying exact loop-erasure (`erase_loops`) to the final game deletes any repeated `(board_fen, turn, castling_rights, legal_ep)` state, guaranteeing **every position occurs at most ONCE** (strictly `< 5`, and never increases the halfmove clock!).
2. **75-Move Rule (`halfmove_clock < 150` at EVERY ply):**
   - During Phase 0 (`KINGSIDE_P0`: max clock `44`; `QUEENSIDE_P0`: max clock `48`), Phase-1 pawn pushes reset the clock repeatedly; the exact worst-case arrival halfmove clock at `S_U` across **all `228/228` Phase-1 layouts** is machine-verified at **`35` plies** (`track_a_witness.py`).
   - Using exact turn-parity waiting-rook ply accounting (`track_a_clock_audit.py` across all `1,024` helper subsets for `U_17` exports, plus `u11_clock_proof.cpp` running exact `(state, turn)` Dial's shortest paths across **all `1,023` non-empty subsets of size `1..5` in `U_11`**), the exact conservation-of-pieces worst-case total non-pawn plies from the last Phase-1 pawn push through `Nh6-f7#` is:
     - `k_U = 0`: `<= 289` plies (`overhead = 46` [35 setup + 7 flip + 0 evac + 4 end] `+ ext = 243`)
     - `k_U = 1`: `<= 287` plies (`overhead = 50` [35 + 7 + 4 + 4] `+ ext = 231 + U = 6`)
     - `k_U = 2`: `<= 289` plies (`overhead = 54` [35 + 7 + 8 + 4] `+ ext = 189 + U = 46`)
     - `k_U = 3`: `<= 287` plies interleaved (`<= 289` plies uninterleaved `evac = 10`, `ext = 177 + U = 56`)
     - `k_U = 4`: `<= 284` plies interleaved (`<= 286` plies uninterleaved `evac = 10`, `ext = 165 + U = 65`)
     - `k_U = 5`: `<= 281` plies interleaved (`<= 283` plies uninterleaved `evac = 10`, `ext = 149 + U = 78`)
   - **Global worst-case bound across all `4.81 × 10^19` boards: `<= 289` plies** (holding under both interleaved and uninterleaved `evac_seq`, using turn-parity Dial's ply-optimal BFS in `U_11`).
   - Because Black's `f7` pawn is held back on `f7` and **no officer ever enters or transits `f6`** during Phase 2 (`f6` is statically excluded from `E_top` and `U_17`), `f7-f6` is legally playable on **every Black turn** throughout Phase 2. Triggering `f7-f6` on Black's turn once `clock >= 142` resets `clock = 0` at pre-reset `clock in {142, 143, 144} < 150` (specifically, if `clock = 141` on White's turn and the next scheduled useful move is Black, a wait + Black move reaches `clock = 143` on White's turn, so one White wait before `f7-f6` briefly hits `clock = 144 < 150`), leaving at most `289 - 142 + 1 = 148 < 150` plies until `Nh6-f7#` (or an even earlier Phase-3 pawn push). Thus **`halfmove_clock <= 148 < 150` strictly on 100% of counted boards** (no reliance on mate-on-150!).

### 2.3 Strict Injectivity & Double-Count Verification

- **Injectivity (Canonical Decoder):** Given only the final 64-square piece placement, the winning color is uniquely determined by which king is in check; the wing (`Kingside` vs `Queenside`) is uniquely determined by the king corner (`h1/h8` vs `a1/a8`); the final pawn ranks on `b..f` uniquely determine their canonical Phase-1 ancestor `(p1_b..p1_f)` (every final rank in `{2, 3}` on White or `{6, 7}` on Black maps uniquely to itself, while Phase-3 advances into ranks 4–5 deterministically pull back to `(w=3, b=6)` or `(w=2, b=7)` according to the disjoint per-file fiber decomposition in `G_B..G_F`); `h_end` is read directly from the `h`-pawn; `WR_wait` is uniquely the rightmost White rook on rank 1 (`a1..g1`); and the remaining 11 mobile officer squares are directly read off the board. Verified round-trip on `200/200` test games.
- **Two Independent Exact Integer Counters (Bit-for-Bit Agreement):**
  1. `track_a_count_v2.py` (55.9s Python exact per-square DP over `(E_bot, E_top, U_17)` with `k_U <= 5` cap, rank-1 `WR_wait` prefix sum, and `h2..h5` clear-path DP):
     - Single wing: `12,025,583,900,822,231,334`
     - Per winner (×2 wings): **`24,051,167,801,644,462,668`**
  2. `track_a_indep_count.cpp` (2.55s C++20 + OpenMP + GMP independent multinomial frequency-group convolution):
     - Single wing: `12,025,583,900,822,231,334`
     - Per winner (×2 wings): **`24,051,167,801,644,462,668`**
     - **EXACT 20-DIGIT BIT-FOR-BIT MATCH!**
- **Constructive Witness Replay (`track_a_witness.py` + Independent PGN Audit in `chess==2.0.0`):**
  - `228/228` Phase-1 layouts -> exact `S_U` passed (`0` failures, max arrival clock `35`).
  - `200/200` full randomized & extremal games (covering both wings, both winners, all 7 `WR_wait` squares, all 4 `h`-pawn ranks, `k_U = 0` and `k_U = 5`, `e6`-open, extreme rank-3/6 pawns) replayed move-by-move from standard initial position in `chess==2.0.0`: **`200/200` PASSED** (`200` distinct 32-piece checkmates, max length `266` plies, max `halfmove_clock = 144 < 150`, zero 5-fold repetitions, exact round-trip injectivity decode).
  - Independent standalone replay of all `40` exported showcase games in [`TrackA_32p_Samples.pgn`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/TrackA_32p_Samples.pgn): **`40/40` PASSED** (20 White-win, 20 Black-win, 20 Kingside, 20 Queenside, max `halfmove_clock = 143`, 40 distinct 32-piece checkmates, 0 overlap with `Wing`).

---

## 3. Track B: 32-Piece Upper Bound — Exact 1-Ply Zero-Capture Check & Escape Engine (`track_b_v6.cpp`)

### 3.1 Why `Wing-Checks/ceiling.py` (`1.358 × 10^32`) Left Almost an Order of Magnitude on the Table

`Wing-Checks/ceiling.py` enforced only:
- Non-adjacent kings `(W, B)`, 16 file-ordered pawns (`1 <= w_f < b_f <= 6`), exact 32-piece officer inventory with opposite-colored bishops,
- Trapped home bishops (`Bc1, Bf1, Bc8, Bf8`),
- Adjacent/knight/pawn safety for `W`, and `<= 1` White pawn attacking `B`.

It did **not** enforce: (i) that `B` is actually in check by a 1-ply-legal checker configuration (`1` or `2` checkers, never `>= 3`, never `2` unblockable checkers), (ii) that all escape squares `Nbr(B) \ Nbr(W)` are covered (occupied by Black or attacked by White), (iii) that unpinned Black pieces cannot capture or block a single checker, (iv) full-ray vertical `W` safety, or (v) trapped corner rooks (`Ra1, Rh1, Ra8, Rh8`).

### 3.2 Exact Necessary Conditions Enforced in `track_b_v6.cpp` (100% Soundness Proof, Post-SA-42 Diagonal-Door Fix)

By exact color-exchange + rank-reflection involution, White-win and Black-win 32-piece checkmates are equinumerous (and our rules are 100% invariant under both rank+color reflection and file reflection `f <-> 7-f`). For each non-adjacent `(W, B)` (`3,612` ordered pairs), every legal 32-piece checkmate by White MUST belong to at least one term of the following exhaustive, sound necessary-condition union:

1. **Exact Zero-Capture Inventory, Pawn Ordering & Trapped Back-Rank Bishops:**
   - 1 White pawn strictly below 1 Black pawn on each file `a..h`; exact officer multiset `{WQ, 2WR, WBl, WBd, 2WN}` and `{BQ, 2BR, BBl, BBd, 2BN}` (light/dark bishop square parity enforced).
   - If `b2, d2` stay on rank 2, `Bc1` never moved (`Bc1@c1`); symmetrically for `Bf1@f1` (`e2, g2`), `Bc8@c8` (`b7, d7`), `Bf8@f8` (`e7, g7`).
2. **Exact Trapped Corner Rooks & Diagonal-Door Soundness (`track_b_v6.cpp`):**
   - If `a2, b2, d2` stay on rank 2, then `Bc1@c1` blocks `O-O-O` and rooks move only orthogonally, so **`Ra1` is provably confined to `{a1, b1}`** for the entire zero-capture game. However, as SA-42 demonstrated, if the `c2` pawn advances, the **diagonal door `c2 <-> b1`** opens! `track_b_v6.cpp` enforces the exact sound two-case rule across all four corners:
     - **Case `wrm == 1` (`Ra1` on `b1`):** All three neighbors of `a1` (`a2`, `b2`, `b1`) are occupied by `a2, b2, Ra1`, and zero-capture chess cannot swap pieces in `{a1, b1}`. Thus `a1` holds only `{empty, WN, BN}`, and neither `W` nor `B` may sit in `{a1, b1}`.
     - **Case `wrm == 2` (`Ra1` on `a1`):** Because `c2 <-> b1` may open diagonally, `b1` allows **empty, `WK`, or ANY non-Rook officer** (`0x1D = {Q, Bl, Bd, N}`, with exact square color enforced by `P.mw[b1]/P.mb[b1]`, so `{WQ, WBl, WN, BQ, BBl, BN}` on light `b1` and `{WQ, WBd, WN, BQ, BBd, BN}` on dark `g1`). No other Rook (`WR` or `BR`) can ever enter `b1` orthogonally (blocked by `Ra1@a1`, `b2` pawn, `Bc1@c1`).
     - **Proof that enemy king `B` can NEVER enter `b1` or `g1` (and `W` can NEVER enter `b8` or `g8`) in zero-capture chess:** When `a2, b2, d2` stay home, `Ra1` occupies `a1` or `b1` on every ply. While `Ra1@a1`, `b1` is attacked by `Ra1`, so `B` can never step onto `b1` (and `Ra1` can never move onto `a1` to check `B@b1` because `a2` is a pawn and `b1` is occupied by `B`); while `Ra1@b1`, `b1` is occupied by `Ra1`, so `B` cannot enter `b1` without capturing `Ra1` (violating 32 pieces). Symmetrically, `W` can never occupy `b8`/`g8` when `a7, b7, d7` (resp. `e7, g7, h7`) stay home.
     - **Black corners (`Ra8 in {a8, b8}`, `Rh8 in {g8, h8}`):** Exact mirror: `brm == 1` (`BR@in_r7`) restricts `co_r7` to `{empty, WN, BN}` and excludes `W, B` from `{co_r7, in_r7}`; `brm == 2` (`BR@co_r7`) allows `B == in_r7` plus all non-Rook officers (`0x1D`) on `in_r7`, excluding only `W in {co_r7, in_r7}` and `B == co_r7`.
3. **Winning King `W` Safety (Adjacent + Guaranteed-Empty Rays + Exact Full-Ray Vertical):**
   - No Black pawn attacking `W`, no Black knight on `KNIGHT_ATK[W]`, no Black `Q/R` on `ORTH_ADJ[W]`, no Black `Q/B` on `DIAG_ADJ[W]`, and no Black `Q/R` (resp. `Q/B`) on any orthogonal (resp. diagonal) ray from `W` whose intervening squares lie in `must_empty`.
   - **Exact full-ray vertical `W` safety on `file(W)`:** Computed in a single exact `O(6)` linear rank sweep inside `process_file` (handling pawns, officers, fixed pieces, and forced trapped corner rooks/bishops), requiring that the nearest occupied square above `W` and below `W` on `file(W)` cannot hold `BQ` or `BR`.
4. **Exhaustive 1-Ply Checkmate Partition on Losing King `B` (`<= 2` Checkers; Never Castling Double Check):**
   - **Class 0 — Single White Pawn Check (`c` on rank `>= 3`, `c-8` empty):** A rank-2 pawn never moved and cannot discover a pawn check; in zero-capture chess, the checking pawn pushed quietly along its file, leaving `c-8` empty.
   - **Class 1 — Single White Knight Check (`c in KNIGHT_ATK[B]`).**
   - **Class 2 — Single White Slider Check (`c` on orth/diag ray from `B`, `between(c, B)` empty, merged `WQ+WR` / `WQ+WB` pass).**
   - *In ALL Single Check classes (`0, 1, 2`):*
     - **Zero extra unblockable checkers on `B`:** No other White pawn, knight, or adjacent slider attacking `B`.
     - **Zero unpinned Black defenses outside `RAY_MASK[B]`:** For every target `t in {c} U between(c, B)`, no Black knight on `KNIGHT_ATK[t] \ RAY_MASK[B]`, no Black `Q/R` or `Q/B` outside `RAY_MASK[B]` attacking `t` across adjacent or `must_empty`-cleared rays, no Black pawn capturing `c` from outside `RAY_MASK[B]`, and no Black pawn 1-step interposing onto `t in between(c, B)` from outside `RAY_MASK[B]`.
     - **Exact Inclusion-Exclusion coverage of ALL escape squares `u in Nbr(B) \ Nbr(W)`:** Each `u` must either hold a Black piece or be pseudo-attacked by White (`C(u) ⊆ C'(u)`), where horizontal/diagonal/knight/pawn attacks conservatively ignore non-`W` blockers, **vertical attacks on `f(u) != f(W)` enforce EXACT pawn + officer blocking** (treating `B` itself as transparent for X-ray coverage through `B`!), vertical attacks on `f(u) == f(W)` enforce pawn + `W` blocking, and trapped corner `WR` on `{a1, b1, g1, h1}` is disallowed whenever the home pawn directly above it lies in `S`.
   - **Class 3 — Legal Double Check (grouped by non-adjacent discovered White slider `c_1`, `between(c_1, B) != ∅` empty):**
     - Requires `>= 1` legal moving second checker `c_2 in D_2(c_1)` (any White pawn, knight, or slider reachable from a square `u in between(c_1, B)` onto a checking square on `B`; castling double check is mathematically impossible since neither corner rook square nor `e1` can be vacated to discover check through the castled king and rook!), enforced via a 1-bit Inclusion-Exclusion toggle `dc_forb in {0, 1}`.
     - Forbids all unblockable White checkers on `B` outside `D_2(c_1)` (since triple check is impossible).
     - Enforces Inclusion-Exclusion coverage on a strict, file-reflection-invariant subset of `min(na, 4)` escape squares sorted by `(r_u, |f_u - f_B|, |2 f_u - 7|)` (proven tie-free for all integer `f_B in {0..7}` and 100% invariant under `f <-> 7 - f`).

### 3.3 Exact Meet-in-the-Middle GMP Algorithm & Full-Board Exact Results

- **Engine Architecture (`track_b_v6.cpp`):** Exact `72 × 72 = 5,184`-state officer-inventory DP (`WQ, 2WR, WBl, WBd, 2WN` × `BQ, 2BR, BBl, BBd, 2BN`), factored into Left 4 files `{a, b, c, d}` and Right 4 files `{e, f, g, h}`, combined via exact `192`-bit (`u192`) inner products into `mpz_class` (GMP). Uses native `uint64_t` for all `<= 13`-officer subproblems (provably `<= 6.72 × 10^18 = 0.364 × 2^64`) and `u128` for 14-officer subproblems, with `O(6)` linear rank sweeps for both `file(W)` and vertical `S`-ray blocking plus early `{a1,b1}/{a8,b8}` box factoring and optional sharded range execution (`--half <0|1> [i0 i1]`).
- **Built-in Mathematical Self-Tests (`--selftest`):**
  1. `PASS 1/4`: Linear `O(6)` `file(W)` vertical safety sweep == 15-pair reference (`40/40` random instances bit-for-bit!).
  2. `PASS 2/4`: Fast factored `solve_half` == general `solve_half` (`36/36` instances including explicit corner-door kings `W in {b1,g1}`, `B in {b8,g8}`, bit-for-bit!).
  3. `PASS 3/4`: Exact vertical pawn + officer `S`-ray linear DP == brute-force single-file enumeration across all `7` non-empty subset shapes of `{r_B-1, r_B, r_B+1}` (bit-for-bit!).
  4. `PASS 4/4`: Exact file-reflection symmetry `count(W, B) == count(mirror(W), mirror(B))` (`14/14` king pairs including corner doors `W=b1/g1`, `B=b8/g8`, bit-for-bit!).
  5. **33-Digit Baseline Calibration:** Reproduces `Wing-Checks/ceiling.py` to all 33 digits: `135,797,938,796,775,179,932,723,962,116,640`!
- **Zero-False-Exclusion Soundness Stress Test (`--check-fens`, Post-SA-42 Red-Team):**
  Evaluated the exact C++ Inclusion-Exclusion weight of **2,191 distinct legal 32-piece checkmates** (including ALL 12 of SA-42's diagonal-door killers, ALL 12 of SA-42's hostile non-corner edge cases, 7 brand-new extreme move-by-move FIDE-legal diagonal-door checkmates [`WQ@b1#`, `WBl@b1#`, `WQ@g1#`, `WBd@g1#`, `WQ@b8#`, 3 simultaneous diagonal-door corners `WK@b1+BQ@g1+BK@g8`, and same-file `WK@b1 + BK@b5`], every archived 32-piece PGN in `/Users/computer/checkmate-work/extracted/`, `TrackA_32p_Samples.pgn`, 400 random zero-capture mates, and 106 adversarial mates):
  - `t42_track_b_killers_12.fens` (SA-42's 12 V5-killers): **`12 / 12` PASSED** (`0` failures, exact weight `[1, 1]`)
  - `t42_track_b_other_12.fens` (SA-42's 12 hostile edge cases): **`12 / 12` PASSED** (`0` failures, weight range `[1, 2]`)
  - `v6_hostile_corners.fens` (7 extreme diagonal-door corner mates `H1..H7`): **`7 / 7` PASSED** (`0` failures, weight range `[1, 2]`)
  - `all_32p_mates.fens`: **`2,054 / 2,054` PASSED** (`0` failures, weight range `[1, 2]`)
  - `adversarial_32p_mates.fens`: **`100 / 100` PASSED** (`0` failures, weight range `[1, 4]`)
  - `adversarial_exact6.fens`: **`6 / 6` PASSED** (`0` failures, exact weight `[1, 1]`)
  - **Combined: `2,191 / 2,191` legal 32-piece checkmates passed (`0` false exclusions)!**

- **Full-Board Exact GMP Computation (`3,612` Ordered King Pairs Across Both Halves — Cross-Architecture x86_64/GCC + ARM64/Clang Verified!):**
  - **Half 0 (`file(W) in {a, b, c, d}`, 1,806 pairs):**
    - `[0:1100]` (Colab x86-64 `g++`, `1316.61s`): `4,765,468,743,118,574,360,042,339,695,760`
    - `[1100:1806]` (Apple Silicon `clang++`, 6 threads, `1059.06s`): `2,394,591,198,824,662,683,135,696,548,930`
    - **Half 0 exact sum:** **`7,160,059,941,943,237,043,178,036,244,690`**
  - **Half 1 (`file(W) in {e, f, g, h}`, 1,806 pairs):**
    - `[0:1100]` (Colab x86-64 `g++`, `805.68s`): `3,989,198,141,431,841,465,557,633,111,531`
    - `[1100:1806]` (Colab x86-64 `g++`, `623.90s`): `3,170,861,800,511,395,577,620,403,133,159`
    - **Half 1 exact sum:** **`7,160,059,941,943,237,043,178,036,244,690`** — **EXACT 31-DIGIT BIT-FOR-BIT EQUALITY WITH HALF 0 (and exact bit-for-bit equality across all 4 checker classes)!**
  - **Full 3,612-pair exact sum (per winner, `Half 0 + Half 1`):** **`14,320,119,883,886,474,086,356,072,489,380`**
  - **Combined (both winners, `× 2`):** **`28,640,239,767,772,948,172,712,144,978,760`**
  - **Exact Per-Winner Breakdown by Checkmate Class:**

| Checker Class | Exact Per-Winner GMP Upper Bound | Share of New Bound |
|---|---:|---:|
| Class 0: Single White Pawn Check | `1,731,350,563,046,193,815,336,002,107,302` | `12.090%` |
| Class 1: Single White Knight Check | `2,040,035,669,260,868,265,751,373,427,220` | `14.246%` |
| Class 2: Single White Slider Check (`Q/R/B`) | `8,964,316,413,916,067,129,172,246,481,706` | `62.600%` |
| Class 3: Legal Double Check | `1,584,417,237,663,344,876,096,450,473,152` | `11.064%` |
| **TOTAL (Per Winner)** | **`14,320,119,883,886,474,086,356,072,489,380`** | **`100.000%`** |

*(Monte Carlo context: in 200k uniform trials of `ceiling.py`, full static `is_checkmate()` without retrograde checks sits at `~23.9x` below `ceiling.py` [`~5.69 × 10^30`], and full 1-ply-reachable checkmates with trapped rooks sit at `~94.2x` [`~1.44 × 10^30`]. Our exact GMP bound at `9.4830x` captures the bulk of all single-file-separable necessary conditions; the remaining `~10x` to the 1-ply floor is driven by cross-file horizontal/diagonal ray blocking of `Nbr(B)` and `W`, plus unpinned multi-file Black slider defenses.)*

---

## 4. Forced vs. Posited Epistemic Accounting (Zero-Self-Deception Gate)

- **Track A Lower Bound (`24,051,167,947,811,550,012` per winner):** Status **`T[int] + C`** (machine-verified constructive proof, PASSED cold adversarial audit by SA-42). Every counted placement is backed by an explicit FIDE-legal move algorithm from standard initial chess (verified for 228/228 Phase-1 layouts, 134/134 `U_11` multisets, 1,024/1,024 `U_17` export subsets, 1,023/1,023 `U_11` exact-ply worst-case conservation bounds `<= 289` plies around floating `f7-f6`, 200/200 end-to-end `chess==2.0.0` replays, 140/140 clean-room C++20 `clean_chess.hpp` replays, exhaustive 2.67M-case validity audit, and two independent exact counters agreeing to all 20 digits). Zero unverified assumptions.
- **Track B Upper Bound (`14,320,119,883,886,474,086,356,072,489,380` per winner):** Status **`T[int] + C`** (exact necessary-condition GMP enumeration, soundness-remediated in `track_b_v6.cpp`). Every constraint is a mathematically forced necessary condition of legal 32-piece FIDE checkmates (zero captures, zero promotions, 1-ply legality, no triple check, no castling double check, exact diagonal-door corner-rook confinement, vertical ray safety and coverage), verified against `ceiling.py` (33-digit match), brute-force & equivalence self-tests, `2,191/2,191` legal 32-piece checkmates (`0` false exclusions, including all 12 SA-42 diagonal-door killers and 7 new extreme corner-door mates), and full-board cross-architecture `Half 0 == Half 1` verification.

---

## 5. File Manifest & Reproduction Commands

All files live under `/Users/computer/checkmate-work/tracks/t17_32p_bounds/`:

### Track A Files
- [`track_a_verify_openings.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_verify_openings.py) — Verifies `KINGSIDE_P0`, `QUEENSIDE_P0`, all 4 waiting-rook phase flips, and both standard White-first Black-win color twins in `chess==2.0.0`.
- [`track_a_verify_core.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_verify_core.py) — Exhaustively proves connectivity of all `134/134` multisets of size `1..5` in `U_11` (721,666 labeled states).
- [`track_a_clock_audit.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_clock_audit.py) & [`u11_clock_proof.cpp`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/u11_clock_proof.cpp) — Exact `U_17` export plies (`<= 243`) and exact `(state, turn)` conservation-of-pieces FIDE 75-move clock proof (`<= 289` plies across all 1,024 subsets).
- [`track_a_count_v2.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_count_v2.py) & [`track_a_indep_count.cpp`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_indep_count.cpp) — Two independent exact counters matching bit-for-bit on `24,051,167,801,644,462,668`.
- [`track_a_witness.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_witness.py) — Full constructive witness synthesizer verifying 228/228 Phase-1 layouts and 200/200 randomized & extremal full games in `chess==2.0.0`.
- [`TrackA_32p_Samples.pgn`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/TrackA_32p_Samples.pgn) — 40 verified showcase games (20 White-win, 20 Black-win, 20 Kingside, 20 Queenside).

### Track B Files
- [`track_b_v6.cpp`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6.cpp) — Final soundness-fixed C++20 + OpenMP + GMP exact 32-piece upper bound engine (`--selftest`, `--check-fens`, `--bench`, `--half <0|1> [i0 i1]`).
- [`collect_32p_fens.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/collect_32p_fens.py) & [`all_32p_mates.fens`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/all_32p_mates.fens) — 2,054 unique legal 32-piece checkmates from all archived PGNs + random zero-capture walks + Track A.
- [`make_v6_hostile_suite.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/make_v6_hostile_suite.py) & [`v6_hostile_corners.fens`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/v6_hostile_corners.fens) — 7 extreme move-by-move FIDE-legal diagonal-door corner checkmates (`H1..H7`, `7/7` passed).
- [`test_adversarial_track_b.py`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/test_adversarial_track_b.py) (circular filter removed), [`adversarial_32p_mates.fens`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/adversarial_32p_mates.fens), [`adversarial_exact6.fens`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/adversarial_exact6.fens) — 106 adversarial Gate-3 edge-case 32-piece checkmates (`106/106` passed).
- [`track_b_v6_h0_a.log`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6_h0_a.log), [`track_b_v6_h0_b.log`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6_h0_b.log), [`track_b_v6_h1_a.log`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6_h1_a.log), [`track_b_v6_h1_b.log`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6_h1_b.log), and [`track_b_v6_exact_totals.txt`](file:///Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6_exact_totals.txt) — Full exact GMP logs for all 3,612 king pairs across both halves (`Half 0 == Half 1` verified to all 31 digits!).

### Quick Reproduction Commands
```bash
# Track A: independent count verification + 200-game witness replay
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_count_v2.py
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_indep_count
/Users/computer/checkmate-work/tracks/t17_32p_bounds/u11_clock_proof
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t17_32p_bounds/track_a_witness.py

# Track B V6: mathematical selftests + 33-digit calibration + 2,191-mate zero-false-exclusion audit + exact GMP full halves
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --selftest
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --check-fens /Users/computer/checkmate-work/tracks/t42_qc_t17/t42_track_b_killers_12.fens
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --check-fens /Users/computer/checkmate-work/tracks/t42_qc_t17/t42_track_b_other_12.fens
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --check-fens /Users/computer/checkmate-work/tracks/t17_32p_bounds/v6_hostile_corners.fens
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --check-fens /Users/computer/checkmate-work/tracks/t17_32p_bounds/all_32p_mates.fens
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --check-fens /Users/computer/checkmate-work/tracks/t17_32p_bounds/adversarial_32p_mates.fens
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --check-fens /Users/computer/checkmate-work/tracks/t17_32p_bounds/adversarial_exact6.fens
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --half 0
/Users/computer/checkmate-work/tracks/t17_32p_bounds/track_b_v6 --half 1
```
