# Track 32 (`SA-32`): Massive Closure of Branch `III-preD` at 14, 15, and 16 Pawns (and Complete Elimination of All `retake`, `N×P`, `O×N`, and Non-Double-Home `P×N` Templates)

**Track:** `t32_III_preD_14to16`  
**Workspace:** `/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/`  
**Verification Standard:** Python 3.12 (`chess==2.0.0`, `assert __debug__`, no `-O`), all 8 C++20/OpenMP sources enforce `#ifdef NDEBUG #error`, zero blind dual-turn seed injection (every seed explicitly replayed from `chess.Board()` at its exact `end_turn`, `halfmove_clock`, castling rights, zero EP, and zero FIDE automatic draws), exact `1,075/1,075` bitmask `pawn31/filter.log` lookup, and independent Python base-$2^{80}$ TDD polynomial recounts.  
**Scope / FIDE Clock Accounting:** All reachability-graph closures hold in the **legal chess move graph omitting automatic 75-move and fivefold-repetition draws** (exact convention of `Checkmate-31-Equality.md`, `Checkmate-47.md`, `t03`, and `t07`). All newly constructed full-game seed certificates (`12` `retake` double-removal games, `104` `2c_adv_LX` games, and `336` `N×R` games = **`452` full `chess.Board()` games**) additionally pass `is_seventyfive_moves() == False` and `is_fivefold_repetition() == False` at every ply (`max_hm = 31`).

---

## 1. Executive Summary of Breakthroughs

### 1.1 Headline Theorems (Machine-Verified, Zero Unverified Shortcuts)

1. **Theorem 1 — Complete Elimination of ALL `III-preD` `retake` (`N × U_{Y6}`) and ALL `III-preD` `N × P` Captures (`0` Residuals Across ALL Pawn Counts 12–16):**
   - **Priority 1 (`2a_retake` — `192` `(0,2,2,2,2,2,2,2)` 14-pawn seeds):** Lifting `Checkmate-30-Proof/erasure/retake.cpp` to all **4 home diagonals** `(a7xb6, h7xg6, f7xe6, f7xg6)` and all **8 nonzero castling tags** (`01..22`, with `t_U != 0` for `f7`) via **`12` explicitly `chess.Board()`-verified `A_{-Ng1, -X7}` double-removal histories** (`a7, h7, f7` $\times$ both starters $\times$ both turns, preserving **all 4 castling rights `KQkq`**, `max_hm = 18`) closes **`3,813,780 / 3,813,780` superset targets (`2,757,060 / 2,757,060` exact pre-$D$ targets) across all `28` `(diag, tag)` groups with `MISS = 0`** (`prove_retake_t32.cpp`, `0.27s`).
   - **Global 14-pawn consequence:** Every single one of the **`192` `(0,2,2,2,2,2,2,2)`** 14-pawn seed words in `SA-7`'s frontier (`1` empty file + `7` intact opposing pairs) is **100.000% ELIMINATED (`192 -> 0`) across ALL 5 buckets of the entire 30-piece problem!**
   - **Remaining `N × P` templates (`2b` stationary `U_{Y7}` and `2c` `N × L_X`):**
     - All `4` `2b` templates (`N × b7/e7/g7`) and stationary `2c` (`N × a2/f2/h2`) close by verified `remove` pre-deletion (`2,112` checks across all 4 home diagonals $\times$ 64 step masks, `0` slider checks).
     - `f7xe6 + Nxf3+` and `f7xg6 + Nxf3+` (`8/8` cases with `t_L != 0`) are never mate and force a 3rd capture (`29` men).
     - Stepped `a7xb6 + N×a3` and `h7xg6 + N×h3` (`16` groups, `52 × 2 = 104` verified full games in `seeds_2c.txt`) close **`885,742 / 885,742` targets (`miss_jump = 0, miss_nojump = 0`)** (`prove_2c_adv_lx.cpp`).
   - Combined with `SA-3` (`Subcases 1a + 1b`), **100.000% of ALL `64 / 64` `III-preD` `O × P` templates across all 4 home diagonals, all 8 castling tags, and all pawn counts (`12–16`) have `0` residuals!**

2. **Theorem 2 — Complete Closure of `III-preD` `O × N` (`N×N` + `R×N`), `N × unreserved B`, and `99.9928%` of `N × R`:**
   - **Unreserved bishops (`Bc1, Bc8`, unreserved `Bf1, Bf8`):** **100.000% CLOSED** via `bishop.py`/`remove` pre-deletion (`0` slider checks).
   - **Officer takes knight (`N×N` + `R×N`, `prove_oxn_cornerknights.cpp`):** Castling-tag lift of `cornerknights` across all **56 `(diag, tag, mixed)` jobs** from verified `remove(Nb1)` / `remove(Nb8)` (`KQkq`, both starters, both turns) tests **`7,760,780` targets**: **`7,759,592`** closed directly in BFS, **`720 / 720`** checking misses proved **forced 3rd captures** (`0` mates, `0` quiet tag replies), and **`468 / 468`** non-checking misses proved **geometrically unreachable** (`0` legal `N×N` origins AND `0` legal `R×N` origins) $\Longrightarrow$ **`0` residuals!**
   - **Knight takes unreserved rook (`N×R`, `prove_nxr_iiipred.cpp` + `close_nxr_20286.py`):** Across all **68 `(diag, tag, R)` jobs** (`8,486,560` targets, `168 × 2 = 336` verified full games in `seeds_nxr.txt`), `8,461,261` close directly in 37-slot BFS, `5,013` have no legal incoming jump, and **`19,674 / 20,286`** remaining misses (`19,632 L_2ply_emptyX + 42 U_2ply_emptyX`) close via `python-chess`-verified 2-ply `Checkmate-31-Proof/front.cpp` reordering $\Longrightarrow$ **`8,485,948 / 8,486,560` (`99.9928%`) closed**, leaving **only `612`** explicit trapped-waiter states (all with `v ∈ {a8, h8, g8}` trapped, an Upper knight on `X7`, and White's only unreserved rook captured).
   - **Sole remaining `III-preD O×O` obstruction:** `N×Q` (`Qd1/Qd8`) and `N × reserved B` (`Bf1` at `t_L=2`, `Bf8` at `t_U=2`) — the exact `Q/B + C` family (`locked.cpp` castling lift) — plus those `612` `N×R` trapped-waiter states.

3. **Theorem 3 — 100.000% Closure of ALL `90` Non-Double-Home `III-preD` `P × N` Templates (All `44` Upper + All `46` Lower) + All `10` Unreserved-Corner `3b` Jobs:**
   - **All `44` non-double-home Upper `P×N` templates (`3cd_rev_Upper_PxN`, `prove_rev_upper_pxn.cpp`):** Across **`327` `(diag, Z×W, tag)` jobs** (`18,817,400` pre-$D$ `turn = 1` targets, seeded by 2-ply `pawn31` staging `1. L: N q->Y6, 2. U: X7×Y6` using the exact `1,075/1,075` bitmask exclusion set `holes_bitmasks.txt`), **`0` non-double-home misses survive** (`14,780` misses occur exclusively on double-home corner `z_corner` states!).
   - **All `46` non-double-home Lower `P×N` templates (`3ef_rev_Lower_PxN`, `prove_rev_lower_pxn.cpp` + `close_lpxn_1715.py`):** Across **`360` `(diag, Z×W, tag)` jobs** (`40,599,535` pre-$D$ `turn = 0` targets), `40,535,626` close directly in BFS, `62,194` occur exclusively on double-home `z_corner`, and **all `1,715 / 1,715` remaining non-double-home misses (`25,667 / 25,667` quiet tag-preserving Black replies)** close 100% in `python-chess` via exact 3-ply `pawn31` reply-reversal (`23,708` general 3-ply `1. B: m, 2. W: N q->Y6, 3. B: X7×Y6` + `1,715` `Y6->Y5` 3-ply `1. B: X7->X6, 2. W: N q->Y5, 3. B: X6×Y5` + `244` `Ng1-f3+`/`Nh2-f3+` forced 3rd captures) $\Longrightarrow$ **`0` non-double-home residuals!**
   - **Unreserved-corner same-pawn `3b` (`prove_3b_unres.cpp`):** All **`10` unreserved-corner jobs** (`a7xb6+b6xc5` at `t_U != 1` and `h7xg6+g6xf5` at `t_U != 2`) close **`29,800 / 29,800` targets (`MISS = 0`)** via 6-ply `pawn31` corner-knight staging (`Checkmate-Layers` castling lift).
   - **Exact Bipartite Obstruction (Gate 4 — Why the Remaining `32 / 208` Templates Hand Off to $D$):** For the remaining `3b` reserved-wing (`18/28` jobs), `3c_dbl_home_UU` (`8` ordered templates = `4` unordered pairs), and `3e_dbl_home_UL` (`16` templates, corner/reserved tags), every piece mobile before $D$ moves on a strictly bipartite graph (knights on the chessboard, rooks on star graphs $K_{1,2}$, fixed capture square colors) with zero odd slider triangles (`Ra8-a7-a6-a8` / `Ke8-f7-e6` blocked by reservations or trapped corners), so closing them requires the first ordinary advance $D$ (castling-tag lift of `double.py` / `locked.cpp`).

### 1.2 Exact Reduction in `III-preD` and Global 30-Piece Pawn Layouts (Independent Base-$2^{80}$ TDD Verified)

#### Table A: `III-preD` Bucket Alone (SA-7 $\to$ SA-3 $\to$ SA-32)

| Metric | `III-preD` at `SA-7 L2b` | `III-preD` after `SA-3` (`13p`) | **`III-preD` after `SA-32` (`t32`)** | Reduction vs `SA-7` | Reduction vs `Post-SA-3` |
|---|---:|---:|---:|---:|---:|
| **Pawn Words (with mirrors)** | `6,112` | `5,472` | **`896`** | **`-85.34%`** | **`-83.63%`** |
| **13 pawns** | `364,500,000` | `0` | **`0`** | **-100.00%** | CLOSED |
| **14 pawns** | `8,629,031,250` | `3,161,531,250` | **`335,390,625`** | **`-96.11%`** | **`-89.39%`** |
| **15 pawns** | `64,896,187,500` | `42,479,437,500` | **`7,441,875,000`** | **`-88.53%`** | **`-82.48%`** |
| **16 pawns** | `139,071,937,500` | `122,669,437,500` | **`33,458,062,500`** | **`-75.94%`** | **`-72.73%`** |
| **TOTAL `III-preD` Layouts** | **`212,961,656,250`** | **`168,310,406,250`** | **`41,235,328,125`** | **`-80.64%`** | **`-75.50%`** |

#### Table B: Global 5-Bucket 30-Piece Scoreboard (`I-preD` + `I-postD` + `II` + `III-preD` + `III-postD`)

| Surviving Pawns | Published `Four-Diagonals` | True Baseline `L1` | `SA-7 L2b` | `SA-7 + SA-3` | **`SA-7 + SA-3 + SA-32` (`t32`)** | Reduction vs Published | Reduction vs `SA-7` |
|---|---:|---:|---:|---:|---:|---:|---:|
| **0–12** | `79,734,375` | `0` | `0` | `0` | **`0`** | **-100.00%** | CLOSED |
| **13** | `3,509,415,000` | `1,498,590,000` | `455,625,000` | `285,862,500` | **`285,862,500`** | **`-91.85%`** | **`-37.26%`** |
| **14** | `44,116,717,500` | `26,977,843,336` | `9,901,406,250` | `6,730,256,250` | **`4,914,056,250`** | **`-88.86%`** | **`-50.37%`** |
| **15** | `240,644,115,000` | `145,345,689,600` | `75,669,187,500` | `61,741,237,500` | **`38,578,575,000`** | **`-83.97%`** | **`-49.02%`** |
| **16** | `395,454,656,250` | `181,200,796,875` | `181,200,796,875` | `174,518,296,875` | **`119,787,921,875`** | **`-69.71%`** | **`-33.89%`** |
| **TOTAL (30p)** | **`683,804,638,125`** | **`355,022,919,811`** | **`267,227,015,625`** | **`243,275,653,125`** | **`163,566,415,625`** | **`-76.08%`** | **`-38.79%`** |

*Note on 16 pawns:* For the first time since `L1` (`181.20B`), `SA-32` cuts **global 16-pawn candidate layouts by `-61.41 BILLION` (`-33.89%`)** (all displaced 16p; 16-intact was already reduced to `I-preD` double-sliders + `83` `O×N` by `SA-7`), cuts **global 15-pawn layouts nearly in half (`-49.02%`)**, and cuts **global 14-pawn layouts by `-50.37%`** (eliminating 100% of `(0,2,2,2,2,2,2,2)` retake seeds across all 5 buckets)!

---

## 2. Exact Exhaustive 208-Template Partition of `III-preD`

Independently verified in [verify_t32.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/verify_t32.py) (`step2_208_template_partition`):

| Category | Mechanism | Templates | Min Blocked Pawns | Status & Method | Remaining Pre-$D$ Residuals |
|---|---|---:|---:|---|---:|
| Closed (`SA-3` + `C47`) | $\le 13$-pawn `N×P` (`52`: `4` `Y2` + `48` third-file) & `P×N` (`10`: `4` `Y2×X3` + `2` `1c` + `4` `Case 2`) | **62** | `12–13` | Pawn-count-agnostic closures (`SA-3` + `Checkmate-47`) | **0** |
| **Closed (`SA-32`, Priority 1)** | **`2a_retake`: `N × U_{Y6}` (`b6, e6, g6`)** | **4** | `14` | `prove_retake_t32.cpp` (`28` groups, `12` verified `A_{-Ng1,-X7}` seeds, `3,813,780` targets) | **0** |
| **Closed (`SA-32`)** | **`2b`: `N ×` stationary `U_{Y7}` (`b7, e7, g7`)** | **4** | `14` | Stationary pre-deletion (`remove`, `0` slider checks across 64 masks) | **0** |
| **Closed (`SA-32`)** | **`2c`: `N × L_X` (`a2/a3, f2/f3, h2/h3`)** | **4** | `15` | `remove` + `8/8` `Nxf3+` forced 3rd-cap + `prove_2c_adv_lx.cpp` (`16` groups, `885,742` targets) | **0** |
| Closed (`SA-7`) | `3a`: Boomerang `P×N` (`8` intact opposing pairs) | **8** | `16` | `prove_boomerang16_pred.cpp` (`50` sweeps, `6,884,660` targets) | **0** |
| **Impossible (`SA-32`)** | Upper `Z7 × Y6` (`c7xb6, d7xe6, h7xg6, f7xg6` onto own displaced pawn `Y6`) | **4** | `14` | Geometrically impossible before $D$ (`W == Y6` occupied by Upper's own pawn!) | **0** |
| **Closed (`SA-32`)** | **`3cd_rev_Upper_PxN`: ALL non-double-home Upper `Z×W` (home & stepped `a6/f6/h6`)** | **44** | `14–15` | `prove_rev_upper_pxn.cpp` (`327` jobs, `18,817,400` targets, 2-ply `pawn31` staging) | **0** |
| **Closed (`SA-32`)** | **`3ef_rev_Lower_PxN`: ALL non-double-home Lower `Z×W` (home & stepped `a3/f3/h3`)** | **46** | `14, 16` | `prove_rev_lower_pxn.cpp` (`360` jobs, `40,599,535` targets) + `close_lpxn_1715.py` (`1,715/1,715` 3-ply reply-reversal) | **0** |
| **Partially Closed (`SA-32`)** | **`1_OxO` (`O×N`, `N×R`, `N×B`, `N×Q`)** | **4** | `15` | `O×N` (`7,760,780`) & unres-`B` **100% closed (`0`)**; `N×R` **`99.9928%` closed (`612` left)**; `N×Q`/`res-B` open (`Q/B+C`) | `N×Q`/`res-B` + `612 N×R` |
| **Partially Closed (`SA-32`)** | **`3b`: Same displaced pawn non-boomerang (`b6xc5, e6xd5, g6xh5, g6xf5`)** | **4** | `15` | **`10/28` unreserved-corner jobs 100% closed** (`prove_3b_unres.cpp`, `29,800` targets); `18/28` reserved-wing jobs bipartite-blocked before $D$ | `18/28` reserved jobs |
| **Partially Closed (`SA-32`)** | **`3c_dbl_home_UU`: Double Upper home diagonals (`4` unordered pairs)** | **8** | `14` | Non-corner tags of `a7xb6`/`h7xg6` closed by `prove_rev_upper_pxn`; corner/reserved pairs (`14,780` `z_corner` + `33` reserved jobs) hand off to $D$ | Double-home corner/res |
| **Partially Closed (`SA-32`)** | **`3e_dbl_home_UL`: Upper home diag + Lower home diag** | **16** | `14, 16` | `t_L=0` (`f2xe3/f2xg3`) & non-corner `a2xb3`/`h2xg3` closed by `prove_rev_lower_pxn`; corner/reserved pairs (`62,194` `z_corner` + `60` reserved jobs) hand off to $D$ | Double-home corner/res |
| **TOTAL** | **All `III-preD` Capture-2 templates** | **208** | — | **`176 / 208` (`84.6%`) 100% closed or impossible; `32 / 208` reduced to `Q/B+C`, `18` `3b` reserved, & double-home-diagonals** | — |

---

## 3. Exact Seed & Prover Ledger (Gates 1–4)

### 3.1 Verified Full-Game Seeds Replayed From `chess.Board()` (Zero Unverified Dual-Turn Injection)
- **`seeds_retake.txt` (`12` full games):** `A_{-Ng1, -X7}` for `X7 ∈ {a7, h7, f7}` $\times$ 2 starters $\times$ 2 turns, built from `Checkmate-32-Proof/remove(Ng1)` + `Nb1` round-trips (`b1-c3-b5-a7`, `b1-c3-e4-g5-h7`, `b1-c3-e4-g5-f7`) while `Ng8` shuttles `g8-h6-g8`. Preserves **all 4 castling rights `KQkq`**, `0` EP, `0` checks, `max_len = 37`, `max_hm = 18`, `0` FIDE draws.
- **`seeds_2c.txt` (`52` seeds = `104` full games):** `26` `end_turn = 1` (`hmc = 0`) + `26` `end_turn = 0` (`hmc = 1`) across all `16` `(tag, X, Y, p_home)` groups (`a7xb6 + a2`, `h7xg6 + h2`), covering `none`, `upper`, and `lower` corner placements; exact `board_fen` verified against decoded tuples, `max_len = 39`, `max_hm = 29`, `0` FIDE draws.
- **`seeds_nxr.txt` (`168` seeds = `336` full games):** Built from `remove(Ra8/Rh8/Ra1/Rh1)` (all 3 other rights intact) across all `68` `(diag, tag, R)` jobs, covering both bipartite parity components (using the `t1 -> t2` zero-White-rook parity flip for `cm = "lower"`!), exact `board_fen`, `max_len = 43`, `max_hm = 31`, `0` FIDE draws.
- **`remove(Nb1)` / `remove(Nb8)` (`8` full games):** Independently re-verified preserving all 4 rights `KQkq` (seeds `prove_oxn_cornerknights.cpp`).

### 3.2 Exact 14-Pawn Seed Shape Elimination Ledger
Across **ALL 5 buckets** (`tdd_all30p_sa7_repro` $\to$ `tdd_all30p_t32`):
- `(0, 2, 2, 2, 2, 2, 2, 2)` (`retake`, `1` empty file + `7` intact pairs): **`192 -> 0`** (**100.00% EXTINCT across ALL of 30 pieces!**)
- `(0, 0, 2, 2, 2, 2, 2, 3)` (`13p`-inheriting): **`752 -> 144`** (**`-80.85%`**; `0` in `III-preD`, down from `640`!)
- `(0, 0, 2, 2, 2, 2, 2, 4)` (quadruple file): **`264 -> 80`** (**`-69.70%`**; `32` in `III-preD`, down from `256`!)
- `(0, 0, 2, 2, 2, 2, 3, 3)` (two triple files): **`4,908 -> 1,594`** (**`-67.52%`**; `256` in `III-preD`, down from `3,840`!)
- **Total 14p-capable seed words:** `6,116 -> 1,818` (**`-70.27%`** globally); inside `III-preD`: `4,928 -> 288` (**`-94.16%`**, surviving ONLY in double-home-diagonal pairs `3c_dbl_home_UU` + `3e_dbl_home_UL`!).

### 3.3 Exact Inherited Upstream Dependencies (Gate 4)
1. `Checkmate-32-Proof` (`remove`: `Ng1, Nb1, Nb8, Ra1, Rh1, Ra8, Rh8, Bf1, Bf8`, all 16 pawns) + `Checkmate-Layers` (`bishop.py` for `c1/c8` keeping `KQkq`).
2. `Checkmate-31-Proof/front.cpp` (`front.log`: `bad = 0` for all 9 tags `00..22` on unreserved rook loss `0, 7` and $J$-reflections — used in `close_nxr_20286.py` to close `19,674` misses).
3. `Checkmate-30-Proof` ($W_0(30) = B_0(30)$ eliminating tag `00` at 30 men) + `pawn31` (`step.cpp`, `full.log` `138` families, `filter.log` exact `1,075` residuals — verified `1,075/1,075` bitmask bijection in `holes_bitmasks.txt`).
4. `SA-3` (`t03_home_preD`, signed off by `SA-21`) & `SA-7` (`t07_30p_14to16`, signed off by `SA-24`) for the `62` $\le 13$-pawn templates, `8` 16-intact boomerang templates, and the other 4 buckets (`bdd_branchI_L2b`, `words_b2_sa7`, `words_b3_sa7`) used in Table B.

---

## 4. Artifacts & Reproducibility Index (`/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/`)

- [verify_t32.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/verify_t32.py) — Master standalone verifier (`assert __debug__`, no `-O`, exit 0). Re-checks pristine repo, 208-template partition, `-DNDEBUG` rejection & `-UNDEBUG` rebuild of all 8 C++20 files, all 460 full `chess.Board()` seed replays, all 56 slider shuttles, concrete 2-ply & 6-ply witness replays, all 7 provers + Python closers, and all 6 base-$2^{80}$ TDD polynomial recounts.
- [gen_seeds_retake_and_2c.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/gen_seeds_retake_and_2c.py), [seeds_retake.txt](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/seeds_retake.txt), [prove_retake_t32.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_retake_t32.cpp) — Priority 1 `retake` closure (`28` groups, `3,813,780` superset / `2,757,060` pre-$D$, `MISS = 0`).
- [seeds_2c.txt](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/seeds_2c.txt), [prove_2c_adv_lx.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_2c_adv_lx.cpp) — `2c_adv_LX` closure (`16` groups, `885,742` targets, `0` misses).
- [prove_oxn_cornerknights.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_oxn_cornerknights.cpp), [audit_oxn_misses.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/audit_oxn_misses.py), [check_oxn_468.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/check_oxn_468.py) — `III-preD O×N` closure (`56` jobs, `7,760,780` targets, `720/720` chk forced 3rd-cap, `468/468` nc unreachable, `0` residuals).
- [gen_seeds_nxr.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/gen_seeds_nxr.py), [seeds_nxr.txt](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/seeds_nxr.txt), [prove_nxr_iiipred.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_nxr_iiipred.cpp), [close_nxr_20286.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/close_nxr_20286.py) — `III-preD N×R` closure (`68` jobs, `8,485,948 / 8,486,560` [`99.9928%`] closed, `612` trapped-waiter left).
- [export_holes_bitmasks.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/export_holes_bitmasks.py), [holes_bitmasks.txt](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/holes_bitmasks.txt), [pawn31_families.txt](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/pawn31_families.txt) — Exact `1,075/1,075` bitmask exclusion table & `138/138` family list.
- [prove_rev_upper_pxn.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_rev_upper_pxn.cpp), [prove_rev_lower_pxn.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_rev_lower_pxn.cpp), [close_lpxn_1715.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/close_lpxn_1715.py) — Complete closure of all `90` non-double-home `III-preD P×N` templates (`59,416,935` targets across `687` jobs, `0` non-double-home residuals).
- [prove_3b_unres.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/prove_3b_unres.cpp) — Complete closure of all `10` unreserved-corner `3b` jobs (`29,800` targets, `MISS = 0`).
- [compute_t32_bounds.py](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/compute_t32_bounds.py), [exact_pawn_bounds.cpp](file:///Users/computer/checkmate-work/tracks/t32_III_preD_14to16/exact_pawn_bounds.cpp), and `.tdd` files — Exact TDD quiet-closure builders & independent base-$2^{80}$ polynomial recounts.

Reproduction command:
```bash
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t32_III_preD_14to16/verify_t32.py
```
