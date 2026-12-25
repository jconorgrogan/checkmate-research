# Track 10 (`SA-10`): Retrograde Depth Interval Breaker & Six-Pawn `6v0` Breakthrough

## Executive Scoreboard

### Primary Target: Retrograde Depth Interval `D` (`Retrograde-Depth.md`)

| Metric | Previous (`Retrograde-Depth.md`) | New (`SA-10` + `SA-26` Cold Audit, Verified) | Delta |
|---|---:|---:|---:|
| **Lower bound on `D`** | `11,530` (`11,529`-ply `sequence.uci`) | **`16,349`** (`16,348`-ply `sequence_16348.uci` by `SA-26` at `n_0=31`; `16,347`-ply `sequence_new.uci` by `SA-10` at `n_0=32`) | **`+4,819` plies** (`+4,818` at `n_0=32`) |
| **Upper bound on `D`** (with 32-man file condition) | `17,698` (`17,697` max plies) | **`17,248`** (`17,247` max plies) | **`-450` plies** |
| **Upper bound on `D`** (without file condition) | `17,699` | **`17,249`** | **`-450` plies** |
| **Uncertainty interval width** | `6,168` plies (`[11,530, 17,698]`) | **`899` plies (`[16,349, 17,248]`)** | **`-85.4%` width collapse** |
| **Exact value for `m <= 5` men** | Open | **`16,349` (SHARP!)** (`16,348` sharp if restricted to `n_0 = 32`) | Closed completely |

### Secondary Target (Bonus): Six-Pawn `6v0` Split (`Six-Pawn-Proof.md`)

| Metric | Previous (`Six-Pawn-Proof.md`) | New (`SA-10`, Replay-Verified) | Delta |
|---|---:|---:|---:|
| **`6v0` proved reachable (per winner)** | `397,284` (`6.9%` of UB) | **`1,988,601`** (`34.4%` of UB) | **`+1,591,317` (5.01×)** |
| **`6v0` proved reachable (both colors)** | `794,568` | **`3,977,202`** | **`+3,182,634`** |
| **`6v0` unresolved gap (per winner)** | `5,384,274` | **`<= 3,792,957`** | **`-29.6%` gap** |
| **All 6-pawn proved lower bound (per winner)** | `42,907,514` | **`>= 44,498,831`** | **`+1,591,317`** |
| **Global 8-man lower bound (`Six-Pawn-Bounds.csv`)** | `3,532,150,148` | **`>= 3,533,741,465`** | **`+1,591,317` / winner** |
| **`6v0` depth-4 + strict capture-budget audit** | 3-ply + origins (`5,781,558`) | Confirmed `0` new exclusions at ply 4 + exact capture supply (`<= 15`) | Exact 7-column match on `5v0` & `6v0` |

---

## Part 1: Shattering the Lower Bound (`D >= 11,530` -> `D >= 16,348` [`n_0=32`] -> `D >= 16,349` [`n_0=31`])

### Diagnosis of `sequence.uci` (`11,529` plies)
The existing counterexample in `extracted/Retrograde-Depth/sequence.uci` achieved only `76` clock resets (`55` non-capturing pawn moves + `21` captures), `15` reset-mover switches (`16` gaps of `148` and `2` gaps of `147`), and final clock `149` because:
1. Its impossibility trap (`rkb5/pppp4/...`) froze **four** Black pawns on `a7..d7` (sacrificing `24+` non-capturing pawn moves directly and stranding `4` White pawns unpromoted).
2. Its final mate kept **11 men** on the board, leaving `8` captures on the table relative to a `3`-man mate (`6` relative to a `5`-man mate).
3. It paid `15` reset-mover switches (plus two `147`-ply gaps and a `149` final clock) instead of the minimum `3` switches and clock-`150` checkmate under FIDE Art. 9.6.2.

### Optimal 5-Man Corner-Obstruction Construction (`16,347` plies)
We replace the 4-pawn/11-man pocket with the minimal impossible checkmate topology: a **5-man corner obstruction** (`b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8174`):
- **Final placement (5 men):** Black light-squared bishop on `a8`, Black pawn on `b7`, Black king on `h8`, White king on `f7`, White queen on `g7` (`Qg1-g7#` on ply `16,347`, halfmove clock `150`).
- **Impossibility proof (4 lines):** A Black pawn on rank 7 (`b7`) can never have moved since ply 0 (Black pawns only advance downward from rank 7). Thus `b7` was occupied by that Black pawn at every ply from the standard initial array, where `a8` holds a Black rook. Because `a8`'s sole diagonal neighbor is `b7` and Black pawns cannot promote on rank 8, no Black bishop can ever enter `a8`. Therefore the final placement is unreachable from the standard starting array. (It is also one of the 1,954 final-board corner exclusions certified in `Checkmate-Five.md`.)
- **Starting position (100% exact standard 32-piece army!):**
  ```
  b7/pppppppp/3qr3/r1n1bn1k/1RBB2N1/1N2Q1RK/PPPPPPPP/8 w - - 0 1
  ```
  - Exact standard piece inventory for both colors: `K, Q, 2R, 1 light-squared B, 1 dark-squared B, 2N, 8P` (`a8` is light, `e5` is dark; `c4` is light, `d4` is dark).
  - All 16 pawns start on home ranks (`a2..h2`, `a7..h7`), zero castling rights, no en passant, clock `0`, neither king in check.
  - Strictly satisfies `chess.Board.is_valid()` (`_is_standard_material` passes!) and the 32-man file condition on all 150 plies where 32 men remain.
- **Exact 4-run, 3-switch, 108-reset schedule:**
  - **Initial gap (150 plies):** White to move at ply 0; plies `1..4` execute an explicit repeatable 4-ply knight cycle (`g4h6 c5a6 h6g4 a6c5`, proving no finite depth suffices if automatic draws are disabled); `149` quiet plies lead to Black's `R01` at ply `150`.
  - **Run 1 — Black (24 resets, 0 switches, plies `1..3,600`):** Black makes `4` pawn captures (`a7xb6, d7xc6, f7xe6, h7xg6` on 4 sacrificial White pieces), `18` non-capturing pushes (`c6->c3, c7->c4, e6->e3, e7->e4, g6->g3, g7->g4`), and `2` piece captures (leaving White with `K, Q, 8P` and leaving files `a, d, f, h` clear of Black pawns).
  - **Switch 1 (`B -> W`, `-1` ply) + Run 2 — White (49 resets, plies `3,601..10,949`):** White promotes 7 pawns to knights (`c2xd3->d8=N`, `d2->d8=N`, `e2xf3->f8=N`, `f2->f8=N`, `g2xh3->h8=N`, `h2->h8=N`, `b2->b5xc6->c8=N`), advances `a2->a7` (`5` pushes, stops on `a7`), and captures Black's remaining `2` non-trapped original pieces (`4` pawn caps + `2` piece caps + `43` non-cap pushes = `49` resets).
  - **Switch 2 (`W -> B`, `-1` ply) + Run 3 — Black (28 resets, plies `10,950..15,148`):** Black promotes all `7` mobile pawns to knights (`20` non-cap pushes: `c3->c1=N`, `c4->c1=N`, `e3->e1=N`, `e4->e1=N`, `g3->g1=N`, `g4->g1=N`, `b6->b1=N`) and captures White's `a7`-pawn + all `7` promoted White knights (`8` captures; leaving White with `K, Q`).
  - **Switch 3 (`B -> W`, `-1` ply) + Run 4 — White (7 resets, plies `15,149..16,197`):** White's queen captures all `7` promoted Black knights (`7` captures; leaving exactly the 5 men `ba8, pb7, k, K, Q`).
  - **Final quiet block (150 plies, plies `16,198..16,347`):** Black plays `149`th quiet ply `h7-h8` (clock `149`); White plays `Qg1-g7#` on ply `16,347` (clock `150`, mate takes precedence over 75-move draw under FIDE Art. 9.6.2).
  - **Total:** `109 × 150 − 3 = 16,347` plies (`81` non-capturing pawn moves + `27` captures = `108` resets, `3` switches).

### Independent Verification (`verify_new.py` — `chess==2.0.0`, assertions enabled)
```
PASS 16347 plies | 108 resets (81 non-cap pawn + 27 caps; 8 pawn caps, 14 promos)
Switches: 3 | Gap dist before resets: {148: 3, 149: 105} | Final clock: 150
Peak repetition count: 2 | Peak halfmove clock: 150 | 32-man plies checked: 150
Cycle between ply numbers: 0 4
Start FEN: b7/pppppppp/3qr3/r1n1bn1k/1RBB2N1/1N2Q1RK/PPPPPPPP/8 w - - 0 1
Final FEN: b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8174
SHA256(sequence_new.uci): a3f32627b4b51c079c21d3de26074e0411e1f471f5bb8bcaf8d23781619650b4
PGN round-trip PASS: /Users/computer/checkmate-work/tracks/t10_depth_and_6p/Impossible-History-New.pgn
```
(Note: because `Peak repetition count = 2`, the sequence never even triggers a threefold repetition after ply 4. Independently dual-engine verified by `SA-26` in both `chess==2.0.0` and clean-room `clean_chess.hpp`.)

### Cold-Audit `+1`-Ply Upgrade (`D >= 16,349` via `n_0 = 31`, `2` switches — `SA-26`)
During the independent cold audit ([t26_qc_t10.md](file:///Users/computer/checkmate-work/reports/t26_qc_t10.md)), `SA-26` observed that the 32-man file condition in `Retrograde-Depth.md` line 16 applies **only** *"Whenever 32 men remain"*. Starting at **`n_0 = 31`** (`16` White men, `15` Black men, missing 1 Black knight) lets White stack its 8 pawns on files `e..h` (ranks 2–3) and Black stack its 8 pawns (including frozen `pb7`) on files `a..d` (ranks 6–7), achieving `W = 82`, `C = 26`, `R = 108` with only **`2` switches** (`W -> B -> W`, Black to move at ply `0`) and ending at the exact same 5-man corner obstruction `b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8175`. `SA-26` constructively built and dual-engine verified **`sequence_16348.uci`** (`16,348` plies, `SHA256: d785ff8bedb634da01ffc94de626e77178c4c5a93bc629af646dadd167245b70`, saved under `/Users/computer/checkmate-work/tracks/t26_qc_t10/`), sharpening the verified lower bound by `+1` ply to **`D >= 16,349`** and closing `D(m <= 5) = 16,349` (while `16,347` / `D = 16,348` remains exact sharp when starting from a full `n_0 = 32` army).

---

## Part 2: Shattering the Upper Bound (`D <= 17,698` -> `D <= 17,248`)

### Prior Art & Why `17,697` Is Sharp Without Using Impossibility
In `Retrograde-Depth.md`, the bound `D <= 17,698` was obtained by bounding **any** locally legal sequence ending in checkmate (`117` resets, `3` switches -> `150 × 118 − 3 = 17,697` plies). Crucially, as established in the longest-chess-game literature — **François Labelle (2015/2020)** and **Tom Murphy VII (2020)** (`17,697`-ply legal FIDE game constructions) and **Junyeop Yim (Aug 14, 2026, `arXiv:2608.14762`)**, who proved the exact maximum legal FIDE game length is `150 × 118 − 3 = 17,697` plies using the same 3-color-switch argument — the `17,697` upper bound is **mathematically sharp** for arbitrary (reachable) checkmates.

Therefore, any tightening of `D <= 17,698` **must** exploit the defining requirement that a false positive at depth `d` ends in an **unreachable (impossible)** checkmate placement `M`.

### Airtight Proof of `D <= 17,248` (and Sharpness `L <= 16,348` for `m <= 5`)
Let `S` be any locally legal sequence of length `L >= 5` (under the exact test of `Retrograde-Depth.md` lines 11–18) ending in an **unreachable** checkmate placement `M` with `m` surviving men, starting from `n_0 <= 32` men and `p <= 16` pawns.

1. **Case `m in {3, 4}` (Eliminated completely):**
   Since `L >= 1`, `M` admits a locally legal last move. By the **Sharp One-Ply Criterion** proved in `Checkmate-Census.md` (covering all 3- and 4-man placements for both winning colors under the exact same FIDE automatic-draw rules, with explicit real proof games of length `<= 136 << 17,248`), `M` is reachable from the standard starting array. Contradiction.

2. **Case `m = 5` (Sharp ceiling `L <= 16,348`, proving `D(m <= 5) = 16,349`):**
   Since `M` is an unreachable 5-man piece placement, its zero-castling-rights version `M_0` is unreachable. By the **Five-Piece Reachability Theorem** proved in `Checkmate-Five.md` (exact for both winning colors under identical FIDE rules; every reachable zero-rights placement has a real game well below `500 << 17,248` plies), `M_0` must fail at least one of:
   - (i) 4 consecutive retractions,
   - (ii) no corner obstruction on `M_0`, or
   - (iii) at least one immediate predecessor of `M_0` has no corner obstruction.

   Because the retraction test in `Checkmate-Five.md` (`state.h`) is strictly more permissive than `Retrograde-Depth.md`'s local legality (allowing arbitrary restored enemy non-kings, ignoring repetition/clock/file-condition, and zero castling rights only relaxes move restrictions) and **`L >= 5`** (ensuring that even a ply-0 initial en passant square cannot allow an unbacked ply-1 en passant capture inside the last 4 plies!), the last 4 plies of `S` strictly witness (i). Hence `M_0` must fail (ii) or (iii): the position in `S` at ply `t` (`t = L` or `t = L - 1`) contains a **corner obstruction** (WLOG Black `ba8` + Black `pb7`).

   Because `pb7` is on Black's home rank at ply `t`, it stood motionless on `b7` throughout plies `0..t`. Because `b7` is `a8`'s sole diagonal exit and Black cannot promote on `a8`, `ba8` also stood motionless on `a8` throughout plies `0..t`. Let `W_int` and `C_int` be the non-capturing pawn moves and captures in plies `1..t` (for `t = L - 1`, ply `L` itself is at most the terminal reset, adding at most `1` ply after `<= 149` quiet plies; if ply `L` is a capture removing the obstruction or capturing a 6th man, there are `6` men at ply `L - 1`, giving even fewer captures):
   - **Subcase `n_0 = 32`:** By the 32-man file condition, ply `0` has one pawn per file per side.
     - *File `b`:* `pb7` makes `0` moves. White's `b`-pawn either starts on `b2` (blocked by `pb7`, must capture off `b`-file or stop on `b6`, so `<= 5` non-caps) or starts off-home (`<= 5` non-caps). File `b` contributes `<= 5`.
     - *File `a`:* White's `a`-pawn cannot promote on `a8` (`ba8` is fixed). If it stays on the `a`-file it makes `<= 5` non-caps (`a2..a7`). If it captures onto the `b`-file, `pb7` still blocks promotion on `b8`, forcing either a stop on `b6` or a second capture onto the `c`-file (`<= 4` non-caps). Thus `W_a <= 5` always, and `W_a <= 4` whenever White's `a`-pawn captures off the `a`-file. If Black's `a`-pawn makes `6` non-caps (`a7..a1=Q`), White's `a`-pawn must vacate the `a`-file before Black passes it — either by capturing onto `b` (`W_a <= 4`) or by being captured on rank `<= 6` (`W_a <= 4`). Hence `W_a + B_a <= 10`.
     - *Files `c..h` (6 files):* At most `11` non-caps each (`6 × 11 = 66`).
     - Total `W_int <= 5 + 10 + 66 = 81`, and `C_int <= 32 − 5 = 27`, so `R_int = W_int + C_int <= 108`.
   - **Subcase `n_0 <= 31`:** `C_int <= 31 − 5 = 26`. With `pb7` frozen (`0` moves), let `w_b in {0,1}` indicate a White pawn on `b2`, `w_other <= 7` White home pawns on other files, and `b_0 <= 7` other Black home pawns. Even without the file condition, `W_int <= 96 − 6 − (8 − w_b − w_other) − (7 − b_0) − w_b − max(0, w_other + b_0 − 7) = 90 − max(8, 15 − w_other − b_0) <= 82` (verified exhaustively in `verify_upper_bound.py`). Thus `R_int <= 82 + 26 = 108`.

   Therefore, for **every** unreachable 5-man mate passing depth `>= 5`, `R_int <= 108`. At `R_int = 108`, `1` switch is impossible (capturing `>= 11 - 7 = 4` stationary opponent pawns wastes `>= 24` pawn steps, contradicting `W >= 81`). At `n_0 = 32`, the file condition forces `>= 3` switches (`L <= 108 × 150 + 150 − 3 = 16,347`, attained by `sequence_new.uci`). At `n_0 = 31`, the file condition does not apply, permitting `2` switches (`L <= 108 × 150 + 150 − 2 = 16,348`, attained by `SA-26`'s `sequence_16348.uci`). Thus **`D(m <= 5) = 16,349` (SHARP!)**, and in all cases `L <= 16,348 < 17,247`.

3. **Case `m >= 6` (Yields `L <= 17,247`, hence `D <= 17,248`):**
   - Captures satisfy `C <= n_0 − m <= 32 − 6 = 26`.
   - Non-capturing pawn moves satisfy `W <= 6p − h − max(0, p − h − 8) <= 88`.
   - Total resets `R = W + C <= 88 + 26 = 114`.
   - If `R <= 113`: `L <= 113 × 150 + 150 = 17,100 < 17,247`.
   - If `R = 114`: We must have `n_0 = 32`, `m = 6`, `p = 16`, `C = 26`, and `W = 88`. By the 32-man file condition, every file `f` contributes at most `(8 − r_W) + (r_B − 1) − 1 <= 11` if `r_W < r_B` (with equality iff `r_W = 2, r_B = 7`) and `<= 6` if `r_W > r_B`. Thus `W = 88` forces `h = 0` (all 16 pawns start on home ranks) and every file contributes `11`, which forces **all 16 pawns to promote** (if a pawn stops on rank 7/2 after `5` non-caps, its opposing file pawn must already have left its home rank diagonally, capping the file at `5 + 5 = 10 < 11`).
   - Because both kings survive and `w + b = m = 6` (`w, b >= 1`), we have `w <= 5` and `b <= 5`, so White captures `c_W = 16 − b >= 11` Black men and Black captures `c_B = 16 − w >= 11` White men.
   - Suppose the reset movers have `<= 2` switches (`Run 1 (A), Run 2 (B), [Run 3 (A)]`). During `Run 1 (A)`, all 8 `B` pawns stay frozen on `B`'s home rank (none can be captured, since all 16 pawns promote), blocking every square of `B`'s home rank so **0 `A` pawns can promote** in `Run 1`. During `Run 2 (B)` (`B`'s sole run), all 8 `A` pawns remain unpromoted and cannot be captured, restricting `B` to at most `A`'s `7` original non-pawn non-king pieces — contradicting `min(c_W, c_B) >= 11 > 7`.
   - Hence `>= 3` reset-mover switches are forced, each costing `1` ply (`149` instead of `150`), giving:
     ```
     L <= 114 × 150 + 150 − 3 = 17,247  ==>  D <= 17,248.
     ```
   - *(Without the 32-man file condition:* `1` switch still contradicts `c_A >= 11` since `B` has only `7` non-pawns and capturing `4` stationary `B` pawns loses `>= 20 > 8` steps; `2` switches is combinatorially feasible when `4` `B`-files are empty (`E = 4`, stacking `8` `B` pawns on ranks 6–7 of `4` files and `8` `A` pawns on ranks 2–3 of the other `4` files, total loss `4 + 4 = 8`), giving `>= 2` switches and `D_nofile <= 17,249`, still `-450` below `17,699`.)

### What Remains Between `16,349` and `17,248`? (Explicit Forced-vs-Open Boundary)
Every step of `16,349 <= D <= 17,248` is completely proved and dual-engine audited. Notice that at `R = 114` (`L = 17,247`), `W = 88` forces **all 16 pawns to promote**, so the final `6`-man checkmate must have **zero pawns** (2 kings + 4 officers). More generally, closing the remaining `899`-ply gap down toward `16,349` reduces to determining whether any unreachable `6`-to-`11`-man checkmate without a home-rank pawn can admit a locally legal history longer than `16,348` plies (which remains open until a 6-man+ reachability criterion analogous to `Checkmate-Five.md` is proved).

---

## Part 3: Six-Pawn `6v0` Analysis & 5× Lower-Bound Breakthrough

### 1. Exact Reproduction & Depth-4 / Capture-Supply Audit (`six_pawn_6v0.cpp`, `six_pawn_6v0_strict.cpp`)
Using C++20 + OpenMP across 14 Apple Silicon cores:
- **Sanity check (`5v0`, 0.24s):** Reproduced all 7 columns of `Five-Pawn-Proof.md` line 13 to the exact digit: `477,746` geometric -> `11,792` fail ply 1 -> `0` fail ply 2 -> `4,564` fail ply 3 -> `536` fail mate origins -> `2` fail pre-mate origins -> **`460,852`** survivors.
- **`6v0` upper-bound audit (3.14s):** Reproduced `Six-Pawn-Proof.md`'s exact `6v0` upper bound **`5,781,558`** (`6,107,550` geometric -> `237,484` ply 1 -> `0` ply 2 -> `69,832` ply 3 -> `18,604` mate origins -> `72` pre-mate origins -> `5,781,558`).
- **Deeper upper-bound tests:** Testing **ply-4 retraction**, **joint origin+retraction**, and **exact Black-capture supply (`min_white_pawn_captures(prev.wp) + black_nonkings <= 15` at every ply)** excluded **`0`** additional `6v0` diagrams (in fact `0` `6v0` survivors even achieve `min_caps == 15`, since 6 pawns stacked on `a2..a7` cannot simultaneously defend the checker and seal the bare Black king). This strongly indicates the `6v0` gap is purely a constructive lower-bound gap.

### 2. Why `Six-Pawn-Proof.md` Only Proved `397,284` of `6v0` — and Our Constructive Breakthrough
A histogram of `min_caps` over all `6v0` geometric mates explains why the original search stalled at `397,284`:
- Only `434,160` `6v0` mates have `<= 1` pawn per file (`min_caps = 0`), while `> 5.3M` require doubled/tripled White pawns (`1..14` sideways pawn captures).
- Moreover, in **every** `6v0` checkmate, the checking pawn attacks no escape squares of the bare Black king (its other attacked square is 2 files away), so on a quiet last move the Black king is already boxed in by `WK` + the other 5 pawns.
- **Key constructive mechanism ("Trick B"):** Across `5,275,168` (`91.2%`) of `6v0` survivors, the checking pawn has a valid diagonal capture origin `origc`. Retaining **1 Black knight** after sculpting `wp_pre` allows Black to jump that knight onto `chk` on the penultimate move (`n0 -> chk`), avoiding Black-king stalemate completely, followed immediately by `origc x chk#`!

### 3. Verified Constructive Proof-Game Solver (`make_openings_6v0.py` + `solve_6v0.cpp`)
- **56 verified arena openings (`openings_A.txt`, `openings_B.txt`):** For every unused White file pair `0 <= u1 < u2 < 8` (`28` pairs), generated and verified with `chess==2.0.0` both a Tier-A opening (`W: K, Q, 6 rank-2 pawns` vs `B: k, q, 2r, 2b, 2n`, max 213 plies) and a pawn-free Tier-B opening (`B: k, q, 2r, 2b, 4n` via straight promotions on `u1, u2`, max 219 plies). Every opening starts with `1. (u1)2-(u1)4`, and we explicitly verified in `chess==2.0.0` that the 4-ply Black-first starter swap (`Ng8-f6`, `(u1)2-(u1)3`, `Nf6-g8`, `(u1)3-(u1)4`) reaches the identical placement, turn, castling rights, zero effective en passant, and zero halfmove clock — automatically certifying **both** White-winning and rank-reversed Black-winning games!
- **14-core OpenMP solver + full replay verification (`solve_6v0.cpp`, 143.27s):**
  - Grouped all `5,275,168` Trick-B targets (all 8 files for `bk`, no mirror assumptions) into `2,227,086` distinct `wp_pre` groups.
  - Sculpted pawns via non-colliding trajectory planner, liquidated to 9 men (`WK, BK, BN, wp_pre`) with knight-color-parity-targeted 2-King BFS (ensuring `WK` steps onto `twk` last so `BK` is never forced to move into stalemate), plus a two-sided pre-parked `BK` fallback for targets separated by high-rank pawn walls.
  - Every counted board passed loop-stripped replay verification (`Verify fail: 0`, `halfmove < 150`, zero repetitions).
  - **Result:** **`1,988,601` unique exact `6v0` boards proved per winner** (`3,977,202` combined across both colors!) — **5.01×** the `397,284` published in `Six-Pawn-Proof.md`, guaranteeing at least **`+1,591,317`** net new proved boards per winner without any overlap assumption!
- **Independent `python-chess 2.0.0` & clean-room C++20 cross-audit (Gate 3):** All **`808 / 808`** exported full games in `sample_6v0_games.txt` (spanning `cap_sum = 0..7`, max length `337` plies, max halfmove clock `46 << 150`, max repetition count `1`) passed 100% independent dual-engine replay in both `chess==2.0.0` and `SA-26`'s clean-room `clean_chess.hpp` for **both** White-winning and rank-reversed Black-winning orientations. (An earlier castling-validation bug in `Board::apply_move` where `f8d8` triggered `abs(f2-f1)==2` was caught immediately by this exact cross-audit, fixed, and re-run to `0` failures.)
- **Reproducibility & Archival QC Notes (from `SA-26` audit):**
  - *Deterministic tie-breaking:* In `solve_6v0.cpp` line 1377, `std::sort` orders `all_entries` by `wp_pre` alone without tie-breaking `tg = (wk, bk, origc, chk)`, causing minor OpenMP scheduling variance in which target seeds the lazy `b9_alt` sculpt (`1,988,601` in `SA-10`'s run vs `1,988,665` in `SA-26`'s independent re-run, both with `Verify fail: 0`). Adding a full lexicographic tie-breaker on `(wp_pre, wk, bk, origc, chk)` makes the exact board count 100% deterministic across thread schedules.
  - *Archival witness persistence:* Currently `808` sampled full games are persisted to `sample_6v0_games.txt` while the full `1.988M`-board count relies on in-memory `verify_segment_fast`; full archival publication parity with `Six-Pawn-Proof.md` can persist compact compressed move streams or embed an independent second verifier (`clean_chess.hpp`) inline.

---

## Artifacts Produced (All in `/Users/computer/checkmate-work/tracks/t10_depth_and_6p/`)

- **Retrograde Depth Lower Bound (`D >= 16,349` globally; `D >= 16,348` at `n_0 = 32`):**
  - [gen_16347.py](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/gen_16347.py) — deterministic generator for the `16,347`-ply `n_0 = 32` counterexample
  - [sequence_new.uci](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/sequence_new.uci) — verified `16,347`-ply UCI move list (`SHA256: a3f32627b4b51c079c21d3de26074e0411e1f471f5bb8bcaf8d23781619650b4`)
  - [Impossible-History-New.pgn](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/Impossible-History-New.pgn) — round-tripped PGN certificate
  - [verify_new.py](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/verify_new.py) & [verify_new.log](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/verify_new.log) — strict verifier (`chess==2.0.0`, assertions enabled)
  - Companion `SA-26` `+1`-ply upgrade (`n_0 = 31`, `2` switches): [sequence_16348.uci](file:///Users/computer/checkmate-work/tracks/t26_qc_t10/sequence_16348.uci) (`SHA256: d785ff8bedb634da01ffc94de626e77178c4c5a93bc629af646dadd167245b70`) and cold-audit report [t26_qc_t10.md](file:///Users/computer/checkmate-work/reports/t26_qc_t10.md)
- **Retrograde Depth Upper Bound (`D <= 17,248`):**
  - [verify_upper_bound.py](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/verify_upper_bound.py) & [verify_upper_bound.log](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/verify_upper_bound.log) — exhaustive combinatorial verification of Lemmas 1–4
- **Six-Pawn `6v0` Audit & Constructive Solver (`1,988,601` proved per winner):**
  - [six_pawn_6v0.cpp](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/six_pawn_6v0.cpp) & [six_pawn_6v0_strict.cpp](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/six_pawn_6v0_strict.cpp) — 14-core `5v0` + `6v0` enumerator and depth-4/capture-supply auditor
  - [make_openings_6v0.py](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/make_openings_6v0.py), [openings_A.txt](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/openings_A.txt), [openings_B.txt](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/openings_B.txt) — 56 `chess==2.0.0`-verified arena openings (both White-first and Black-first swap)
  - [solve_6v0.cpp](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/solve_6v0.cpp) & [sample_6v0_games.txt](file:///Users/computer/checkmate-work/tracks/t10_depth_and_6p/sample_6v0_games.txt) — 14-core constructive solver (`1,988,601` unique boards/winner, `0` verify failures) + `808` full sample games cross-audited `100% PASS` in `chess==2.0.0`.
- **Pristine Repository Check:** `/Users/computer/checkmate-research/check.py` re-verified (`Manifest passed`, zero modifications).
