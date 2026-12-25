# SA-31 Report: Crushing the 13,467 Remaining 30-Piece Branch II & Branch III-postD Interruptions (100% Branch III-postD, 100% O×O, 100% O×P, and −19.81B TDD Drop)

**Track:** `t31_14to16_interruptions`  
**Workspace:** `/Users/computer/checkmate-work/tracks/t31_14to16_interruptions/`  
**Master Verifier:** [verify_t31.py](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/verify_t31.py) (`Python 3.12`, `chess==2.0.0`, `assert __debug__`, no `-O`, exit 0 in `61.13s`, **`49,677` full `chess.Board()` game replays** with `0` errors)  
**Scope & FIDE Accounting (Gate 4):** Every newly constructed SA-31 closure certificate (`16,559` distinct targets/leaves $\to$ **`33,118` full `chess.Board()` games** for both White-first and Black-first starters, plus **`16,559` explicit $J$-reflected White-first games** = **`49,677` total replays**) is verified directly from `chess.Board()` with **zero blind dual-turn seeds**, zero en passant (`ep_leaves = 0` on all Depth-1/2 continuation leaves too), and full FIDE prefix draw freedom (`max_hm = 45 < 150`, `max_rep = 2 < 5`, `max_len = 58`). As in `Checkmate-31-Equality.md`, `Checkmate-47.md`, and `t07_30p_14to16.md`, the inherited upstream reduction reaching the `13,467` interruptions (as well as splicing our prefixes to arbitrary 30-piece suffixes without automatic 75-move/5-fold draws; FIDE suffix lifting requires the `Splicing.lean` Suffix Loop-Erasure Lemma + clock accounting) holds in the no-auto-draw legal move graph.

---

## 1. Executive Scoreboard & Breakthroughs

Starting from `SA-7`'s cold-audited (`SA-24` PASS) baseline of **`13,467` open 30-piece interruptions** (`2,714` in Branch II + `10,753` in Branch III-postD), `SA-31` closes **`13,181 / 13,467` (`97.876%`)** via explicit, standalone `chess.Board()` games for **both starters** (zero abstract reachability assumptions):

1. **100.000% (`10,753 / 10,753`, `0` surviving residuals!) Closure of ALL Branch III-postD (`wave4/late`) Interruptions — ALL AT DEPTH 0:**
   - Every single remaining `wave4/late` Capture-2 interruption (`8,469 O×O`, `220 NxP`, `2,064 PxN` = `9,815` distinct target FENs) is closed at **Depth 0** directly from `chess.Board()` for both White-first and Black-first starters (`max_hm = 45`, `max_rep = 2`, `0` draws).
   - The final `29` parity-locked `III-dir PxN` targets (`tl = 0`, `f2-f3` pushed, both White knights gone) were cracked at Depth 0 via an **unreserved `Ke1` 7-move King-Triangle odd cycle** (`e1 -> f2 -> e3 -> d3/e4/g3 -> d4/f4/h4 -> e3/g3 -> f2 -> e1`, [solve_king_29.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_king_29.cpp), `0.20s`, `max_hm = 25`).
   - Combined with `Checkmate-47` (`5,923`) and `SA-7` (`92,909`), **all `109,585 / 109,585` (`100.000%`, `0` misses) Branch III-postD (`wave4/late`) 2nd-capture interruptions across ALL pawn counts (`12, 13, 14, 15, 16`) are now completely eliminated.**

2. **100.000% (`10,108 / 10,108`, `0` misses) Closure of ALL `O×O` Interruptions Across BOTH Branch II & Branch III-postD — ALL AT DEPTH 0:**
   - `1,639 / 1,639` Branch II `O×O` (`280 NxN + 1,359 RxN`) + `8,469 / 8,469` Branch III-postD `O×O` (`5,692 NxN + 2,150 NxR + 327 RxN + 180 BxN + 120 NxQ`) = **`10,108 / 10,108` (`100.000%`)** via verified `remove[b1/g1/b8/g8/a1/h1]` + backward A* (`9,602` distinct in `0.03s`) and direct 2-capture A* (`60` distinct `NxQ`).

3. **100.000% (`283 / 283`, `0` misses) Closure of ALL `O×P` Interruptions Across BOTH Branch II & Branch III-postD:**
   - `220 / 220` Branch III-postD `NxP` (`100` distinct) + `24 / 63` Branch II `O×P` (`22` distinct) closed at **Depth 0** via `remove[a2/g2/h2]`.
   - The sole `39` raw (`35` distinct: `27 II BxP c8xh3` + `8 II RxP a8xa3`) trapped-knight Branch II `O×P` targets (provably Depth-0 parity-locked because White has zero legal backward moves once `h2`/`a2` is pre-removed) are **100.000% closed** via a complete **Depth-1/2 continuation tree** ([oxp35_tree.cert](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/oxp35_tree.cert): `2,195 / 2,195` distinct quiet leaves verified from `remove[h2/a2]`, `0` misses, `0` EP leaves, `495` 3rd captures, `29` forced-3rd-capture checks, `189` lost rights).

4. **90.702% (`2,790 / 3,076`) Closure of ALL `PxN` Interruptions & Exact `286` Trapped-Knight Pre-$D$ Residual Set:**
   - Branch III-postD `PxN`: **`2,064 / 2,064` (`100.000%`)** closed at Depth 0.
   - Branch II `PxN`: **`726 / 1,012` (`71.739%`)** closed — `561` at **Depth 0** (including all `112` `h6xg5` via the opposite-parity rank-6 alternative capture route `h7xg6 + g6-g5`, and **all `9 / 9` TDD-critical `c2xb3/g2xh3` targets** in `0.00s` via a **Dual-Slider `Qd1/Bf1 + Qd8/Bf8` 5-cycle** in [solve_sub9_dual.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_sub9_dual.cpp)) + `165` via complete **Depth-1 continuation trees** ([b2_pxn165_d1.cert](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/b2_pxn165_d1.cert): `2,435` distinct leaves, `0` EP leaves, `271` 3rd captures, `202` lost rights).
   - **Sole surviving residuals across ALL `13,467` branches:** **`286`** trapped-knight pre-$D$ parity-locked `Branch II ply1 PxN` targets ([surviving_286_residuals.txt](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/surviving_286_residuals.txt)), all with `cap2 ∈ {a2xb3, f2xg3, h2xg3}` and `tl ∈ {1, 2}`. They contribute **ZERO (`0`)** unique pawn words outside `I-preD ∪ I-postD ∪ III-preD`.

5. **Combined Global 30-Piece Post-$D$ + Branch II Frontier (`406,458` Baseline):**
   - `SA-7`: `391,619 / 406,458` (`96.35%`, `14,839` open = `1,372 I-postD` + `2,714 II` + `10,753 III-postD`).
   - **`SA-31`: `404,800 / 406,458` (`99.592%`) closed**, leaving only **`1,658`** raw interruptions (`1,372 I-postD PxN` + **`286` Branch II `PxN`** + **`0` Branch III-postD**) — **ZERO `O×O` and ZERO `O×P` remain anywhere across all `406,458` post-$D$ + Branch II interruptions!**

6. **Exact Updated 30-Piece TDD Pawn-Layout Scoreboard (`−19.81 BILLION` vs `SA-7`, Exact `B2 = B3 = 0` Global Floor Achieved!):**
   Independently recounted via exact base-$2^{80}$ polynomials in [verify_t31.py](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/verify_t31.py):

| Surviving Pawns | Published `Four-Diagonals` (`model4`) | True Archive Baseline (`L1`) | `SA-7` (`L2b`) | **`SA-31` (`L3`, Exact `B2=B3=0` Floor)** | Delta vs `SA-7` | Reduction vs Published |
|---:|---:|---:|---:|---:|---:|---:|
| **0–11** | `0` | `0` | `0` | **`0`** | `0` | CLOSED |
| **12** | `79,734,375` | `0` | `0` | **`0`** | `0` | **-100.00%** |
| **13** | `3,509,415,000` | `1,498,590,000` | `455,625,000` *(16 shapes)* | **`364,500,000`** *(12 shapes)* | **`-91,125,000` (`-20.00%`)** | **-89.61%** |
| **14** | `44,116,717,500` | `26,977,843,336` | `9,901,406,250` | **`8,629,031,250`** | **`-1,272,375,000` (`-12.85%`)** | **-80.44%** |
| **15** | `240,644,115,000` | `145,345,689,600` | `75,669,187,500` | **`69,452,437,500`** | **`-6,216,750,000` (`-8.22%`)** | **-71.14%** |
| **16** | `395,454,656,250` | `181,200,796,875` | `181,200,796,875` | **`168,972,328,125`** | **`-12,228,468,750` (`-6.75%`)** | **-57.27%** |
| **TOTAL (30p)** | **`683,804,638,125`** | **`355,022,919,811`** | **`267,227,015,625`** | **`247,418,296,875`** | **`-19,808,718,750` (`-7.41%`)** | **-63.82%** |

- **Bonus 13-Pawn Breakthrough:** Closing Branch II & Branch III-postD eliminates **4 additional 13-pawn shapes** (`triple=a holes=bc`, `triple=b holes=ag`, `triple=b holes=cd`, `triple=c holes=dh` — including all 3 two-thirds `20,250,000` shapes!). The **12 surviving 13-pawn shapes** (`b:ah, c:ab, d:ef, e:af, e:fg, e:fh, f:gh, g:af, g:ah, g:ef, g:fh, h:fg`) are all full `30,375,000` shapes from `III-preD` (`12 × 30,375,000 = 364,500,000`, `-75.68%` below `Wing-Proof`'s `1,498,590,000`).
- **First-Ever 16-Pawn Reduction Below `L1`:** `16p` drops by **`-12.23 BILLION`** (`181.20B -> 168.97B`, `-6.75%`), driven by eliminating Branch II's non-home-diagonal `c7xb6/g7xh6 + c2xb3/g2xh3` and Branch III-postD's post-$D$ displaced 16-pawn words.

---

## 2. Exact Calibration & Partition Ledger of All `13,467` Branches

Independent re-extraction ([extract_13467.py](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/extract_13467.py)) reproduced `SA-7`'s exact counts to the unit (`2,714` Branch II + `10,753` Branch III-postD = `13,467` raw branches = `12,415` distinct 4-field FENs, `100%` non-check, `100%` zero EP, `100%` `in_pos == True`).

| Branch & Family | Raw Open (`SA-7`) | Distinct Target FENs | Closed Depth 0 (`remove` A*) | Closed Depth 0 (Direct 2-Cap A*) | Closed Depth 1 / 1–2 Tree | **Remaining Open (`SA-31`)** | Closure Rate |
|---|---:|---:|---:|---:|---:|---:|---:|
| **Branch II `O×O`** (`NxN`, `RxN`) | `1,639` | `1,531` | `1,639` | `0` | `0` | **`0`** | **100.000%** |
| **Branch II `O×P`** (`BxP`, `RxP`) | `63` | `57` | `24` (`22` uniq) | `0` | `39` (`35` uniq, D1–2) | **`0`** | **100.000%** |
| **Branch II `PxO`** (`PxN`) | `1,012` | `1,012` | `0` | `561` *(incl. 9 dual-sl)* | `165` *(D1 tree)* | **`286`** | **71.739%** |
| **Branch II Subtotal** | **`2,714`** | **`2,600`** | **`1,663`** | **`561`** | **`204`** | **`286`** | **89.462%** |
| **Branch III-postD `O×O`** (`NxN/NxR/RxN/BxN/NxQ`) | `8,469` | `8,131` | `8,349` (`8,071` uniq) | `120` (`60` uniq `NxQ`) | `0` | **`0`** | **100.000%** |
| **Branch III-postD `O×P`** (`NxP`) | `220` | `100` | `220` (`100` uniq) | `0` | `0` | **`0`** | **100.000%** |
| **Branch III-postD `PxO`** (`dir` + `fc` `PxN`) | `2,064` | `1,584` | `0` | `2,064` *(incl. 29 King-Tri)* | `0` | **`0`** | **100.000%** |
| **Branch III-postD Subtotal** | **`10,753`** | **`9,815`** | **`8,569`** | **`2,184`** | **`0`** | **`0`** | **100.000%** |
| **COMBINED `SA-31`** | **`13,467`** | **`12,415`** | **`10,232`** | **`2,745`** | **`204`** | **`286`** | **97.876%** |

---

## 3. Solver Mechanisms & New Mathematical Tricks

All six C++20/OpenMP solvers enforce `#ifdef NDEBUG #error` and output explicit UCI move lists verified independently from `chess.Board()` in `python-chess`:

1. **Universal `remove[v]` Backward A* ([solve_remove_astar.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_remove_astar.cpp), `0.03s` for `9,724` targets):**
   - Pre-removes the single non-`x->y` victim `v ∈ {b8, g8, b1, g1, a1, h1, a2, g2, h2}` using the verified `112`-game `Checkmate-32/remove` table (which already provides both starters AND both ending turns from `chess.Board()` while preserving all required castling rights).
   - Handles check-capture undoing when `y ∈ {d6, f6}` (`c7xd6`, `g7xf6` attacking `Ke8`), moving bishops (`Bc8` on `c8-h3`, `Bf1` on `f1-g2`), extended rook rays (`Ra8` on `a`-file, `Rh1` on `{h1,g1,h2,g2}`), and dead-end guards preventing `cap1` restoration before `Bc8`/`Ra8` return home.
   - Closed **100% (`9,602/9,602`)** of non-`NxQ` `O×O` + **100% (`100/100`)** of Branch III-postD `NxP` + `22/57` Branch II `O×P`.

2. **Parity-Aware 2-Capture Backward A* ([solve_2cap_astar.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_2cap_astar.cpp)):**
   - Searches directly back to `chess.Board()` for **both** White-first (`want_turn=1`) and Black-first (`want_turn=0`) starters across `NxQ` (`60`), White-mover `PxN`, independent Black-mover `PxN`, and chained Black-mover `PxN` (`a7xb6+b6xc5`, `h7xg6+g6xf5`).
   - Combines four exact parity-flipping mechanisms with exact dead-end parity pruning (`can_still_flip` requiring unblocked `H[j]^8 | H[j]^16` for rook 3-cycles):
     - Straight 3-square Bishop/Queen rays (`3`-move odd cycle) and 4-square elbow Bishop/Queen rays (`5`-move odd cycle, e.g., `f1-g2-f3-e4-g2-f1`, `d1-c2-c3-c4-c2-d1`),
     - Unreserved corner rook 3-cycles (`H[j] <-> H[j]^16 <-> H[j]^8 <-> H[j]`),
     - Double-pawn-push splitting (`2` vs `1+1`),
     - **Rank-6 Alternative Capture Parity Route:** For rank-6 captures `h7-h6 + h6xg5` (and `a6xb5, f6xe5, f6xg5`), replacing the capture square by `h7xg6 + g6-g5` flips square color (`g5` vs `g6`) and thus flips starter parity with zero sliders (`112/112` `h6xg5` closed at Depth 0, including all 6 slider-free `II PxN` targets!).

3. **Unreserved King-Triangle 7-Move Odd Cycle ([solve_king_29.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_king_29.cpp), `0.20s`):**
   - The final `29` Branch III-postD `PxN` targets all have `tl = 0` (`Ke1` unreserved) and `f2-f3` pushed (opening `f2`), allowing `Ke1` to traverse a 3-cycle triangle (`e1-f2-e3-d3-d4-e3-f2-e1` or `e1-f2-g3-h4-g4-g3-f2-e1`, 7 moves = odd!) to flip starter parity at **Depth 0**, closing **`29 / 29`** (`100.000%` of Branch III-postD!).

4. **Dual-Slider Simultaneous 5-Cycle ([solve_sub9_dual.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_sub9_dual.cpp), `0.00s`):**
   - On the `9` TDD-critical `c7xb6/g7xh6 + c2xb3/g2xh3` Branch II targets, both knights are corner-trapped (`Na8/Ng8` and `Na1/Ng1`), so neither side can shuttle a knight while the other side flips parity. Running a White slider (`Qd1` or `Bf1`, 5 moves) simultaneously against a Black slider (`Qd8` or `Bf8`, 4 shuttle moves) closes **all `9 / 9` at Depth 0** in `0.00s` (`max_hm = 28`, `max_len = 39`), locking in the exact global TDD floor `247,418,296,875`.

5. **Exhaustive Depth-1 & Depth-1/2 Continuation Trees ([solve_oxp35_d12.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_oxp35_d12.cpp), [solve_b2_d1.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_b2_d1.cpp)):**
   - **OxP-35 (`27 BxP + 8 RxP`):** All `35` targets are Depth-0 parity-locked (`remove[h2/a2]` leaves White with 0 backward moves). Expanding Depth 1 (and Depth 2 on the `5` non-slider single pushes `a2a3, f2f3, h2h3, a3a4, h3h4`) yields `2,195 / 2,195` distinct quiet leaves solved in `0.02s` (`0` misses, `0` EP leaves).
   - **Branch II `PxN-165`:** Expanding Depth 1 on the remaining `451` Depth-0 parity-locked targets (`0.01s` `pq_empty` proof in `solve_2cap_astar`) completely closes `165 / 451` parents (`2,435` distinct quiet leaves, `0` EP leaves, `271` 3rd captures, `202` lost rights).

---

## 4. Exact Surviving Residual Census (`286` Branch II `PxN`, `0` Branch III-postD)

All **`286`** surviving residuals ([surviving_286_residuals.txt](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/surviving_286_residuals.txt)) are `Branch II ply1 PxN` positions with corner-trapped knights, `tl ∈ {1, 2}` (`Ke1` reserved), and `cap2 ∈ {a2xb3, f2xg3, h2xg3}` (zero White sliders unlocked):

- **By `min_pawns`:** `min_p = 13`: `38` (all `g7xh6 + f2xg3`, 1 shape `h:fg`), `min_p = 14`: `247`, `min_p = 16`: `1` (`a7xb6 + a2xb3`).
- **By castling tag:** `01`: `106`, `02`: `36`, `11`: `50`, `12`: `16`, `21`: `56`, `22`: `22`.
- **By `(cap1, cap2)`:** `c7xb6 + f2xg3` (`72`), `g7xh6 + f2xg3` (`38`), `c7xb6 + a2xb3` (`36`), `c7xb6 + h2xg3` (`36`), `g7xh6 + a2xb3` (`19`), `d7xc6 + f2xg3` (`18`), `d7xe6 + f2xg3` (`18`), `d7xc6 + a2xb3` (`9`), `d7xc6 + h2xg3` (`9`), `d7xe6 + a2xb3` (`9`), `d7xe6 + h2xg3` (`9`), `b7xa6 + f2xg3` (`8`), `b7xa6 + h2xg3` (`4`), `a7xb6 + a2xb3` (`1`).
- **Why they resist finite fixed-depth trees:** On these `286` pre-$D$ positions, White has zero slider/knight/rook moves before `cap1` is undone, while Black can play an arbitrary sequence of non-slider `a/f/h` pawn steps and corner-rook shuttles (`Rh8 <-> g8`) before an ordinary push `D` occurs. Closing them cleanly belongs to a full pre-$D$ / post-$D$ `D`-push reduction (exact castling-tag analog of `Checkmate-31-Equality`), alongside `I-preD` and `III-preD`. Crucially, they add **zero (`0`)** pawn words to the global 30-piece TDD (`bdd_L3_sa31_all` already equals the exact `B2 = B3 = 0` union `I-preD ∪ I-postD ∪ III-preD`).

---

## 5. Verification & Reproducibility Index (`/Users/computer/checkmate-work/tracks/t31_14to16_interruptions/`)

- **Master Verifier:** [verify_t31.py](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/verify_t31.py) — exits `0` in `61.13s` without `-O`:
  - `[1/7]` `/Users/computer/checkmate-research/check.py`: **PASS**
  - `[2/7]` All `6 / 6` C++20 solvers reject `-DNDEBUG`: **PASS**
  - `[3/7]` All `112` single-removal seeds verified from `chess.Board()`: **PASS**
  - `[4/7]` **`33,118` full games + `16,559` $J$-reflected White-first = `49,677` full `chess.Board()` replays** (`max_hm = 45`, `max_rep = 2`, `max_len = 58`, `0` errors): **PASS**
  - `[5/7]` Exhaustive `python-chess` walk of all `35` `OxP` Depth-1/2 trees + `165` `PxN` Depth-1 trees (`0` EP leaves): **PASS**
  - `[6/7]` Exact `13,467` partition (`13,181` closed = `97.876%`, `286` surviving matching `surviving_286_residuals.txt`): **PASS**
  - `[7/7]` Independent base-$2^{80}$ TDD recount (`bdd_L3_sa31_all = 247,418,296,875`, `13p = 364,500,000 = 12 × 30,375,000`): **PASS**
- **Canonical Certificates (`certs/`):**
  - [depth0_remove.cert](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/depth0_remove.cert) (`9,724` targets $\to$ `19,448` games)
  - [depth0_2cap.cert](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/depth0_2cap.cert) (`2,205` targets $\to$ `4,410` games)
  - [oxp35_tree.cert](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/oxp35_tree.cert) (`2,195` leaves for `35` `OxP` parents $\to$ `4,390` games)
  - [b2_pxn165_d1.cert](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/b2_pxn165_d1.cert) (`2,435` leaves for `165` `PxN` parents $\to$ `4,870` games)
- **Exact Residual & TDD Artifacts:**
  - [surviving_286_residuals.txt](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/surviving_286_residuals.txt), [words_b2_sa31.txt](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/words_b2_sa31.txt), [words_b3_sa31.txt](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/words_b3_sa31.txt), [bdd_L3_sa31_all.tdd](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/bdd_L3_sa31_all.tdd), [bdd_L3_branchII_III.tdd](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/bdd_L3_branchII_III.tdd).
- **C++20/OpenMP Solvers (`#ifdef NDEBUG #error`):** [solve_remove_astar.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_remove_astar.cpp), [solve_2cap_astar.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_2cap_astar.cpp), [solve_oxp35_d12.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_oxp35_d12.cpp), [solve_king_29.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_king_29.cpp), [solve_sub9_dual.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_sub9_dual.cpp), [solve_b2_d1.cpp](file:///Users/computer/checkmate-work/tracks/t31_14to16_interruptions/solve_b2_d1.cpp).
