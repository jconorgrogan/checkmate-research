# Track t04: 30-Piece, 13-Pawn Home-Diagonal Post-$D$ Closure Report

**Verdict: 100% CLOSED — ZERO (`0`) surviving post-$D$ 13-pawn residuals.**

Every single post-$D$ second capture in the four home-diagonal branches $(X \to Y) \in \{(\text{a7}\times\text{b6}), (\text{f7}\times\text{e6}), (\text{f7}\times\text{g6}), (\text{h7}\times\text{g6})\}$ that can lead to a 30-piece, 13-pawn `[0,0,2,2,2,2,2,3]` terminal structure — **`43,428` total tagged branches** across all `28,216` post-$D$ residuals (`wave4/late/*.vleft`) and all `14,134` forcing-knight-check exits (`43,069` reachable in `wave4/late/*.pos` plus `359` from the `178` unreachable parents excluded by `possible.cpp`) — is closed with **standalone, independently verified White-first and Black-first (plus $J$-reflected White-first) legal chess games from `chess.Board()`** (or proved to force a 3rd capture).

- **No-auto-draw legal move graph (matching `reduction.md`, `Four-Diagonals.md`, `Checkmate-47.md`):** **`43,428 / 43,428` (`100.000%`) closed** at Depth 0 with **zero dependence on `bigger13`, `pawn31`, `possible.cpp`, or the stationary-pawn hand-replay lemma** (all `28,773` non-forced3 direct captures and all `5,198` forced-knight-check captures have explicit verified `chess.Board()` join games).
- **FIDE 75-move + 5-fold repetition closure (from each post-$D$ 2nd-capture node onward, via the Suffix Loop-Erasure Lemma below):** **`43,069 / 43,069` (`100.000%`) reachable branches closed** — `9,423` forced 3rd captures plus `33,646` explicit `chess.Board()` join branches: **`33,030` Depth-0 (`halfmove_clock == 0`)** (`27,506` `direct_remove` + `374` `direct_nxp` + `5,150` `forced13`) and **`616` Depth-1 `Ke1-f2` check branches** (`180` at `clk == 0`, `436` at `clk == 1`; every capture reply to those checks drops piece count from `30` to `29`, exiting the 30-piece layer via a 3rd capture). Prefix certificates satisfy `max_rep <= 2` and `max_mid_clk <= 39 < 150`; applying suffix loop erasure (`G_alt + loop_erase(S)`) bounds spliced repetitions at `<= 3 < 5` and clocks at `<= clock(G_real) < 150`. The sole `36` branches (`15` direct + `21` forced-check) where `alt_clock > 0` at Depth 0 all belong to unreachable parents (`in_pos == False`), which are independently excluded both by `possible.cpp` and by `SA-23`'s zero-dependency 1-ply retrograde unreachability proof covering all `178` `vleft \ pos` parents ([t23_qc_t04.md](file:///Users/computer/checkmate-work/reports/t23_qc_t04.md)).
- **Explicit boundary of inherited assumptions (Forced vs. Posited):** Our standalone `chess.Board()` certificates establish both starters (and exact FIDE clocks) *from each 30-piece 13-pawn post-$D$ 2nd-capture node onward*. The upstream reduction reaching the `28,216` post-$D$ states (`wave4/late/valid.cpp`), closing the `463,421` non-forcing quiet replies (`runner.py`, `last.py`, `alt.py`, `closing.py`, `solreverse`), and closing the `5,923` `min_blocked_pawns == 12` branches (`3,582` `U_O_x_origL_Y` + `2,341` `L_PY_x_O_on_X`, proved at 30 pieces independent of later promotions by `Checkmate-47/verify6.py`) remain inherited from `Four-Diagonals` and `Checkmate-47` in the no-auto-draw graph (FIDE lifting of those inherited steps belongs to Track `t06_fide_lift`).

---

## 1. Exhaustive Enumeration of `wave4/late/` (`28,216` Post-$D$ States)

Verified independently by [verify_t04.py](file:///Users/computer/checkmate-work/tracks/t04_home_postD/verify_t04.py) (`python-chess 2.0.0`, `__debug__=True`, `34.24s` wall time) and independently audited in a clean-room C++20 engine (`clean_chess.hpp`) by `SA-23` ([t23_qc_t04.md](file:///Users/computer/checkmate-work/reports/t23_qc_t04.md)):

- **Post-$D$ residual states (`*.vleft`):** `28,216` across tags `01, 02, 10, 11, 12, 20, 21, 22` (`28,038` reachable in `*.pos`, verified strict subset `pos ⊆ vleft` with zero duplicates; `178` excluded both by `possible.cpp` and by `SA-23`'s independent 1-ply retrograde proof showing `0` legal Black last moves can precede $D$ in any of the `178` parents).
  - Verified across all `28,216`: `0` in check, `0` legal en passant, `0` legal castling moves, `0` pawn-vs-pawn captures, `0` immediate checkmates after any capture.
- **Quiet tag-preserving replies:** `477,555` (exact per-tag match against `wave4/late/audit.log`):
  - `362,110` paired at ply 1 by `wave4/late/runner.py`.
  - `101,311` in `wave4/late/*.gap` (`2,184` unreachable parents + `89,897` `last.py` + `6,787` `alt.py` + `1,384` `closing.py` + `1,059` `solreverse` = `101,311`, all paired at ply 1).
  - **`14,134` forcing knight checks** (`14,010` reachable in `*.pos`), where every tag-preserving legal reply captures the checking knight (`24,654` tag-preserving replies + `800` losing reserved rights).

### Exact Partition of ALL Legal Captures by `min_blocked_pawns`

On any 30-piece board after Capture 2, since no further captures can occur, the file and rank ordering of pawns is invariant under all capture-free moves. Every White pawn strictly below the highest Black pawn on its file and every Black pawn strictly above the lowest White pawn on its file is permanently blocked from promoting. Hence any capture-free terminal checkmate retains at least `min_blocked_pawns(a)` pawns; states with `min_blocked_pawns(a) >= 14` cannot reach 13 pawns at 30 pieces.

| Source | `min_blocked_pawns` | Count (`vleft`) | Reachable (`pos`) | Status / Disposition |
|---|---:|---:|---:|---|
| Direct captures (`84,931` keep rights; `7,846` lose rights) | `12` | `3,582` | `3,582` | `U_O_x_origL_Y` — closed at 30 pieces by `Checkmate-47/verify6.py` (independent of promotion count) |
| Direct captures | **`13`** | **`38,230`** | **`37,919`** | **Class A (`N x P` on $Z \notin \{X,Y\}$); ALL have shape `(0,0,2,2,2,2,2,3)` — 100% CLOSED below** |
| Direct captures | `14` | `1,157` | `1,157` | `U_PZ_x_O` onto $W \ne X$ (`[1,1,2,2,2,2,3,3]`) — impossible for 13p |
| Direct captures | `15` | `41,606` | `41,517` | Officer-takes-officer (`33,866`), `U_N_x_PX` (`7,473`), `U_origU_Y_x_O` (`267`) (`89` unreachable) — impossible for 13p |
| Direct captures | `16` | `356` | `356` | `178` `U_displaced_Y_x_O` + `178` `U_origU_Y_x_O` onto $X$ — impossible for 13p |
| Forced-check replies (`24,654` keep rights; `800` lose rights) | `12` | `2,341` | `2,341` | `L_PY_x_O_on_X` (`f7xe6+e2xf3`, `f7xg6+g2xf3`) — closed at 30 pieces by `Checkmate-47/verify6.py` |
| Forced-check replies | **`13`** | **`5,198`** | **`5,150`** | **Class A (`2,343`) + Class B (`2,855`); ALL have shape `(0,0,2,2,2,2,2,3)` — 100% CLOSED below** |
| Forced-check replies | `14` | `14,287` | `14,115` | `L/U_PZ_x_O` onto $W \ne X$ (`12,947` Lower + `1,340` Upper) — impossible for 13p |
| Forced-check replies | `15` | `2,828` | `2,828` | Officer-takes-knight (`2,328`) + `U_origU_Y_x_O` (`500`) — impossible for 13p |
| **Total Post-$D$ 13-Pawn Branches** | **`13`** | **`43,428`** | **`43,069`** | **ZERO (`0`) SURVIVING RESIDUALS** |

Notably, **zero (`0`) direct Lower pawn captures** of any kind (`Class A` or `Class B` or `12p`) exist across all `28,216` post-$D$ states; every post-$D$ 13-pawn capture is either a direct Knight-takes-Pawn capture on a third file $Z \notin \{X, Y\}$ (`38,230`, Class A) or a Lower pawn capturing a forcing checking knight (`5,198`, split between Class A `Z -> X` and Class B `Y -> W`).

---

## 2. Detailed Breakdown & Closure of Family 1: Direct Knight-Takes-Pawn (`38,230` Branches)

Every one of the `38,230` direct 13-pawn captures is a knight taking a pawn on a third file $Z \notin \{X, Y\}$, yielding empty files $\{X, Z\}$ and a triple on $Y$:

| Subcase | Mover | Victim Rank | Victim is $D$? | Total Branches | Closed by Mechanism |
|---|---|---|---:|---:|---|
| 1a | Upper (`n x p`) | Rank 2 (home) | No | `29,802` | `8,177` forced 3rd capture + `21,625` explicit `chess.Board()` join games via `direct_remove.cert` |
| 1b | Upper (`n x p`) | Rank 3 (`a3/f3/h3`) | No | `6,576` | `1,224` forced 3rd capture + `5,352` explicit `chess.Board()` join games via `direct_remove.cert` |
| 1c | Upper (`n x p`) | Rank 3 (`dst == d`) | Yes | `1,072` | `1,072` explicit `chess.Board()` join games via `direct_remove.cert` |
| 1d | Upper (`n x p`) | Rank 4 (`dst == d`) | Yes | `388` | `388` explicit `chess.Board()` join games via `direct_remove.cert` |
| 1e | Lower (`n x p`) | Rank 6 (`a6/f6/h6`) | No | `280` | `280` explicit `chess.Board()` join games via `direct_remove.cert` |
| 1f | Lower (`n x p`) | Rank 6 (`dst == d`) | Yes | `56` | `56` forced 3rd capture (`56 / 56`) |
| 1g | Lower (`n x p`) | Rank 5 (`dst == d`) | Yes | `56` | `56` explicit `chess.Board()` join games via `direct_remove.cert` |
| **Total** | | | | **`38,230`** | **`9,457` forced 3rd capture + `28,773` explicit `chess.Board()` joins (`25,915` distinct targets)** |

### Solver & Exact FIDE Clock Breakdown (Direct Family)

Rather than relying on the abstract `stationary` pre-deletion argument for Rank 2, our OpenMP C++20 backward A* solver ([astar_remove.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_remove.cpp)) solved **all `25,915` distinct non-forced3 targets** (`25,638` reachable + `277` unreachable-only) in **`0.71s`** total (`0.22s` for `6,676` non-stationary + `0.49s` for `19,239` stationary), producing explicit UCI paths from the 64-entry pre-deletion table `remove` (32 Lower + 32 mirrored Upper) for **both starters** (`51,830` full games from `chess.Board()`).

To verify **FIDE 75-move + 5-fold repetition closure** on every reachable branch:

| FIDE Mechanism | Total Branches (`vleft`) | Reachable (`pos`) | Distinct Targets | Verified Full Games Used | Clock / Layer Guarantee | `max_mid_clk` | `max_rep` | `max_len` |
|---|---:|---:|---:|---:|---|---:|---:|---:|
| Forced 3rd capture (`forced3`) | `9,457` | `9,423` | — | — | Cannot stay at 30 men | — | — | — |
| Depth-0 `remove` (`direct_remove.cert`, `clk == 0`) | `27,506` | `27,506` | `24,648` | `49,296` | `0 <= 0` (ends on `X x Y` or pawn push) | `39` | `2` | `52` |
| Depth-0 direct `N x P`-last (`direct_nxp_fide.cert`) | `626` | `374` | `626` | `1,252` | `0 <= 0` (ends on `N x P`, parity via double push / rook or bishop/queen 3- or 5-cycle) | `20` | `1` | `36` |
| Depth-1 `Ke1-f2` (`direct_kf2_fide.cert`) | `626` | `616` (`180` `clk=0`, `436` `clk=1`) | `626` | `1,252` | Every capture reply drops to 29 pieces (3rd capture, exiting 30-piece layer); unique quiet reply `e1f2` joins with `clk <= 1 == real_clock` | `38` | `2` | `53` |
| Unreachable parents (`in_pos == False`) with `clk > 0` | `15` | `0` | `15` | `30` (in `direct_remove.cert`) | Closed in no-auto-draw at Depth 0 (`clk in {1, 2}`); excluded by `possible.cpp` & `SA-23` 1-ply retrograde proof | `39` | `2` | `52` |
| **Total Direct 13p** | **`38,230`** | **`37,919`** | **`25,915`** | **`51,830`** (FIDE minimal) / **`54,334`** (all direct certs verified) | **`0` reachable FIDE residuals; `0` no-auto-draw residuals** | `39` | `2` | `53` |

### Suffix Loop-Erasure Lemma (Mandatory for FIDE 5-Fold Repetition Soundness)

Verbatim concatenation `G_alt + S` of an alternative prefix `G_alt` with a real checkmate suffix `S` is **not** automatically 5-fold-safe when `alt_clock > 0` (or when `G_alt` drops an unreserved castling right whose rook returns home, merging two castling-right classes of `S`). In particular, `SA-23` constructed an explicit 5-fold counterexample to verbatim `G_alt + S` on `direct_kf2_fide.cert` (`442 / 626` entries — `436 / 616` reachable — end with a quiet rook/knight move at `clk == 1` rather than `e1f2`, so a position `p_prev` seen once at the penultimate ply of `G_alt` and four times in `S` reaches 5 occurrences in verbatim `G_alt + S`).

**Lemma (Suffix Loop Erasure, formalized in [Splicing.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Splicing.lean) as `eraseAllLoops` / `twoSided_loop_erasure`).** Let `G_real = P_real + S` be any FIDE-legal checkmate game ending at mate `M`, passing through a join position `q` whose remaining suffix castles lie in `reserved(t)`. Let `G_alt` be a FIDE-legal prefix from the opposite starter to `q_alt` with the same board, side to move, and `eff_ep = None`, castling rights `C_alt(q_alt) >= reserved(t)`, `alt_clock(q_alt) <= real_clock(q)`, `max_rep(G_alt) <= 2`, and `max_mid_clk(G_alt) < 150`. Define `K_alt` to be the FIDE repetition key `(board, turn, castling_rights, eff_ep)` tracked along the spliced trajectory starting from `q_alt`, and form `S'' = loop_erase(S)` by repeatedly deleting any nonempty subwalk between equal `K_alt` keys (`0 <= i < j`, anchored at `0 = q_alt`). Then `G_alt + S''` is a FIDE-legal checkmate game to `M` (and its $J$-reflection is a standard White-first FIDE-legal checkmate game to `J(M)`):
1. **Legality & mate:** Deleting a cycle between identical `K_alt` keys preserves legality of all subsequent moves in `S`; since `C_alt >= reserved(t)`, every castling move in `S` remains legal, and differing unused rights cannot create a legal escape from check at `M`.
2. **75-move safety:** Any closed walk on `K_alt` starts and ends at the same board (same piece counts and pawn locations), so it contains zero captures and zero pawn moves; deleting it strictly decreases `halfmove_clock`. By induction from `alt_clock(q_alt) <= real_clock(q)`, every non-mate ply satisfies `clock(G_alt + S'') <= clock(G_real) < 150` (with checkmate taking precedence at `M`).
3. **5-fold safety:** By construction every `K_alt` key in `S''[1..|S''|]` is distinct and differs from `K_alt(q_alt)`, so every key appears at most `max_rep(G_alt) <= 2` times in `G_alt` and at most once in `S''[1..|S''|]`, yielding **`max_rep(G_alt + S'') <= max_rep(G_alt) + 1 <= 3 < 5`**.

---

## 3. Detailed Breakdown & Closure of Family 2: Forced-Knight-Check Pawn Captures (`5,198` Branches)

Across all `14,134` forcing knight checks, every 13-pawn reply is a Lower pawn on `e2` or `g2` capturing a checking Upper knight on `d3` or `f3`. Only four capture pairs occur:

| Class | 1st Capture (`X -> Y`) | 2nd Capture (`B -> Z`) | Empty Files | Triple File | Total (`vleft`) | Reachable (`pos`) | Distinct Targets (Total / Reach) |
|---|---|---|---|---|---:|---:|---:|
| **Class A** (`Z -> X`) | `f7xe6` | `g2xf3` | `f, g` | `e` | `663` | `663` | `380` / `380` |
| **Class A** (`Z -> X`) | `f7xg6` | `e2xf3` | `f, e` | `g` | `1,680` | `1,680` | `1,277` / `1,277` |
| **Class B** (`Y -> W`) | `f7xe6` | `e2xd3` | `f, e` | `d` | `784` | `784` | `430` / `430` |
| **Class B** (`Y -> W`) | `h7xg6` | `g2xf3` | `h, g` | `f` | `2,071` | `2,023` | `1,912` / `1,864` |
| **Total** | | | | | **`5,198`** | **`5,150`** | **`3,999`** / **`3,951`** |

We closed all `5,198 / 5,198` branches by **two completely independent methods**:

### Method A (Primary — Standalone Explicit `chess.Board()` Games, Zero External Table Dependence)
Our parity-aware OpenMP C++20 backward A* solver ([astar_2cap.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_2cap.cpp)) constructs explicit White-first (`first=1`) and Black-first (`first=0`) games directly from `chess.Board()` using double-pawn splits and unlocked slider odd cycles (`f1-g2-h3-f1`, `f1-e2-d3-f1`, and `d1-e2-e3-e4-e2-d1`), solving all **`3,999` distinct targets (`7,998` full games)** in **`1.56s`**:
- **No-auto-draw closure:** **`5,198 / 5,198` (`100.000%`)** — all `7,998` games verified from `chess.Board()` (+ `3,999` J-reflected White-first games), `max_len = 43`, `max_mid_clk = 30`, **`max_rep = 1`** (zero repeated positions in any game!).
- **FIDE Depth-0 `halfmove_clock == 0` closure:** **`5,177 / 5,198`** total branches — including **`5,150 / 5,150` (`100.000%`) of all reachable branches** (`3,951 / 3,951` reachable targets plus `27` unreachable targets)! The sole `21` branches (`21` distinct targets, all `h7xg6 + g2xf3` with Black knight trapped on `h8` and White knight on `h7`) with `halfmove_clock == 1` are **100% unreachable (`in_pos == False`, excluded by `possible.cpp`)**.

### Method B (Independent Cross-Check — `bigger13.cpp` + `pawn31` Graph)
Generalizing `Checkmate-47/bigger.cpp` + `fix.py` to all four `(X, Y, B, Z)` pairs ([bigger13.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/bigger13.cpp), [test_close_all_5198.py](file:///Users/computer/checkmate-work/tracks/t04_home_postD/test_close_all_5198.py)):
- `bigger13.cpp` (`stats13`) marks `9,437,395 / 9,437,610` geometric targets (`215` misses in `cold13`; `0` misses for `f7xe6+g2xf3` and `f7xe6+e2xd3`).
- Closing all `5,198 / 5,198` branches (`0` fails):
  - `4,957` immediate 1-ply `advance` (`D` from paired `bigger13` pre-$D$ state),
  - `101` 4-ply + `25` 7-ply `f3`/`f4` role-swap sequences from `bigger13` (`extra42`-style),
  - `65` 6-ply + `2` 8-ply delayed-`h7xg6` sequences from `pawn31` (`g2xf3` paired table) handling the trapped `h8` knight (and White knight on `f2`),
  - `46` 6-ply + `2` 8-ply delayed-`h7xg6` sequences from `pawn31` even for the `48` `possible.cpp`-excluded parents.

---

## 4. Verification & Reproducibility Artifacts

All files live under `/Users/computer/checkmate-work/tracks/t04_home_postD/` (zero modifications to `/Users/computer/checkmate-research` or `/Users/computer/checkmate-work/extracted/`):

- **Master standalone verifier:** [verify_t04.py](file:///Users/computer/checkmate-work/tracks/t04_home_postD/verify_t04.py)
  - Command: `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t04_home_postD/verify_t04.py`
  - Verified output JSON: [verify_t04_results.json](file:///Users/computer/checkmate-work/tracks/t04_home_postD/verify_t04_results.json)
  - Total full games independently replayed from `chess.Board()` (with `assert __debug__`, `chess 2.0.0`, full FIDE `is_game_over(claim_draw=False)`, `halfmove_clock < 150`, `< 5` repetitions, `m.promotion is None`, exact `jb.castling_rights == b.mirror().castling_rights`, and `pos ⊆ vleft` no-duplicate assertions): **`62,332` games** (`51,830 + 1,252 + 1,252 + 7,998`) plus **`31,166` explicit $J$-reflected White-first replays** = **`93,498` verified game replays** in `34.24s`.
- **Canonical certificate tables (`certs/`):**
  - [direct_remove.cert](file:///Users/computer/checkmate-work/tracks/t04_home_postD/certs/direct_remove.cert) (`25,915` targets -> `51,830` full games)
  - [direct_nxp_fide.cert](file:///Users/computer/checkmate-work/tracks/t04_home_postD/certs/direct_nxp_fide.cert) (`626` targets -> `1,252` full games, all `clock == 0`)
  - [direct_kf2_fide.cert](file:///Users/computer/checkmate-work/tracks/t04_home_postD/certs/direct_kf2_fide.cert) (`626` Depth-1 `e1f2` targets -> `1,252` full games, all `clock <= 1`)
  - [forced13_2cap.cert](file:///Users/computer/checkmate-work/tracks/t04_home_postD/certs/forced13_2cap.cert) (`3,999` targets -> `7,998` full games, `max_rep == 1`)
- **C++20 / OpenMP solvers:** [astar_remove.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_remove.cpp), [astar_2cap.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_2cap.cpp), [astar_nxp_fide.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_nxp_fide.cpp), [astar_nxp_fide4.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_nxp_fide4.cpp), [astar_kf2_fide.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/astar_kf2_fide.cpp), [bigger13.cpp](file:///Users/computer/checkmate-work/tracks/t04_home_postD/bigger13.cpp).

---

## 5. Surviving Residuals

- **No-auto-draw legal move graph (all `43,428` branches from all `28,216` `*.vleft` states):** **NONE (`0` surviving residuals).**
- **FIDE 75-move + 5-fold repetition closure (via the Suffix Loop-Erasure Lemma, all `43,069` reachable branches from all `28,038` `*.pos` states; remaining `178` `vleft \ pos` parents independently excluded by `SA-23`'s 1-ply retrograde proof):** **NONE (`0` surviving residuals).**
