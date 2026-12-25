# Complete Exact 2-King + 6-Pawn Checkmate Census (`2K + 6P`)

**Status:** **100.000000% CLOSED (`0` unresolved positions)** — verified across all 6 pawn splits (`1v5`, `2v4`, `3v3`, `4v2`, `5v1`, `6v0`), both winning colors (White-wins and Black-wins under standard White-first chess), and full FIDE legality (`chess==2.0.0`, no `-O`).

---

## 1. Executive Headline & Exact Census Table

Under the standard exact-checkmate census conventions of `/Users/computer/checkmate-research/proofs/Six-Pawn-Proof.md` (standard White-first starting position, exact final colored placement of two kings and six pawns on the 64 labeled squares, cooperation permitted, optional draws declined, FIDE automatic draws enforced — 75-move rule with checkmate precedence on the mating ply, 5-fold repetition, and dead position — with promotions and other pieces permitted earlier in play):

- **Exact reachable `2K + 6P` checkmates per winner:** **`81,340,116`**
- **Exact reachable `2K + 6P` checkmates across both winners (`W + B`):** **`162,680,232`**
- **Unresolved positions remaining:** **`0`** (closed from `38,432,606` unresolved in `Six-Pawn-Proof.md`!)
- **New theoretical discovery:** Among the `81,340,120` positions surviving 3-ply retrograde legality and pawn-origin matching, **exactly `4` per winner (`8` across both winners) in split `2v4` are mathematically unreachable from the standard starting position at infinite retrograde depth**, because four unmoved Rank-7 Black pawns `{b7, c7, f7, g7}` permanently attack all 8 squares `{a6..h6}` of Rank 6 from Move 1, forming an uncrossable barrier that `wK` (starting on `e1`) can never cross to reach Rank 7 or Rank 8.

### Complete Exact `2K + 6P` Split-by-Split Census (Per Winner)

| Split (`W`v`B`) | Local Mate Candidates | `f1` (no 1-ply) | `f2` (no 2-ply) | `f3` (no 3-ply) | `om` (mate origin) | `op` (pre-mate origin) | `dw` (Rank-7 Dead Wall) | **EXACT Reachable** | Unresolved |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `1v5` | `728,618` | `26,374` | `0` | `0` | `1,492` | `0` | `0` | **`700,752`** | **`0`** |
| `2v4` | `6,583,946` | `157,762` | `2` | `52` | `3,214` | `0` | **`4`** | **`6,422,912`** | **`0`** |
| `3v3` | `19,950,104` | `412,142` | `102` | `1,076` | `1,432` | `154` | `0` | **`19,535,198`** | **`0`** |
| `4v2` | `29,172,990` | `707,522` | `1,256` | `8,876` | `8,504` | `806` | `0` | **`28,446,026`** | **`0`** |
| `5v1` | `21,186,740` | `664,592` | `3,538` | `38,420` | `25,784` | `736` | `0` | **`20,453,670`** | **`0`** |
| `6v0` | `6,107,550` | `237,484` | `0` | `69,832` | `18,604` | `72` | `0` | **`5,781,558`** | **`0`** |
| **TOTAL (per winner)** | **`83,729,948`** | **`2,205,876`** | **`4,898`** | **`118,256`** | **`59,030`** | **`1,768`** | **`4`** | **`81,340,116`** | **`0`** |
| **BOTH WINNERS (`W + B`)** | **`167,459,896`** | `4,411,752` | `9,796` | `236,512` | `118,060` | `3,536` | **`8`** | **`162,680,232`** | **`0`** |

Check identity: `83,729,948 - (2,205,876 + 4,898 + 118,256 + 59,030 + 1,768 + 4) = 83,729,948 - 2,389,832 = 81,340,116`.

### Zero-Bug Calibration Against Published `4P`, `5P`, and `6P-1v5` Benchmarks

Before running any 6-pawn classification, our C++20 enumerator (`calibrate.cpp`) reproduced every published benchmark to the exact integer:

| Census | Published Exact Total | Our Enumerator | Diff |
|---|---:|---:|---:|
| `2K + 4P` (per winner) | `118,590` | `118,590` | **`0`** |
| `2K + 5P` (per winner) | `3,607,788` | `3,607,788` | **`0`** |
| `2K + 6P`, `1v5` split (per winner) | `700,752` | `700,752` | **`0`** |
| `2K + 6P`, 3-ply+origin bound (per winner) | `81,340,120` | `81,340,120` | **`0`** |

In addition, our constructive solver solved **`118,590 / 118,590` (`100.000%`, `0` failed)** of `2K + 4P` (building `1,635 / 1,635` L&R bases and verifying 100% of `3,270` prefix twins + `788` full end-to-end `4P` games in `chess==2.0.0`), and `build_bases` built `12,525 / 12,525` (`100.000%`) of `2K + 5P` bases in both L and R orientations.

---

## 2. Exact Impossibility Proof of the 4 New Rank-7 Dead-Wall Checkmates (`dw`)

### Theorem (Rank-7 Unmoved-Pawn Barrier)
No legal chess game starting from the standard initial array (`rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1`) can reach any of the following **4** `2v4` checkmate positions (2 horizontal mirror pairs for White winning; and symmetrically their 4 rank-flipped, color-swapped counterparts for Black winning):

1. `5k2/1ppKPppP/8/8/8/8/8/8 b - - 0 1`
2. `2k5/PppPKpp1/8/8/8/8/8/8 b - - 0 1` (horizontal mirror of #1)
3. `3K1k2/1pp1PppP/8/8/8/8/8/8 b - - 0 1`
4. `2k1K3/PppP1pp1/8/8/8/8/8/8 b - - 0 1` (horizontal mirror of #3)

### Proof
1. **Unmoved pawns:** In every position above, four Black pawns occupy `{b7, c7, f7, g7}`. Under FIDE chess rules, Black pawns start on Rank 7, can only move strictly downward (decreasing rank), and cannot be created by promotion. Therefore these four pawns can never have moved at any ply of any legal game reaching the target position: they occupy `{b7, c7, f7, g7}` from ply 0 onward.
2. **Permanent Rank-6 barrier:** From `{b7, c7, f7, g7}`, the union of their diagonal attacks on Rank 6 is
   `{a6, c6} U {b6, d6} U {e6, g6} U {f6, h6} = {a6, b6, c6, d6, e6, f6, g6, h6}` — all 8 squares of Rank 6.
   Pawn attacks are contact attacks and cannot be interposed or blocked by any piece.
3. **Uncrossable separator:** The White King starts on `e1` (Rank 1) and changes rank by at most 1 per move (castling keeps `wK` on Rank 1). Any path of legal king squares from Rank 1 to Rank 7 (`d7`/`e7`) or Rank 8 (`d8`/`e8`) must land on some square of Rank 6. Since every square of Rank 6 is permanently attacked by an unmoved Black pawn from ply 0 onward, no legal move can ever place `wK` on Rank 6. Hence `wK` can never reach Rank 7 or Rank 8. Q.E.D.

### Why Fixed-Depth Retrograde Analysis Misses `dw`
Our deep retrograde audit (`deep_audit.cpp`) proved across all `83,729,948` `2K + 6P` candidates that:
- `fail_d4 = 0`, `fail_d5 = 0`, `fail_d6 = 0` (every 3-ply+origin survivor also survives depths 4, 5, and 6),
- `fail_budget3 = 0` and `pass_sep - pass_joint3 = 0` (the 3-ply pawn-capture budget adds zero exclusions beyond `f1, f2, f3, om, op`).
Indeed, all 4 `dw` positions admit arbitrary-length retrograde continuations (e.g., oscillating `wK` on Ranks 7–8 while Black's officers shuffle), so **no finite-depth retrograde search can detect them**. Our constructive solver isolated these exact 4 positions as the sole unsolvable residual of `2v4`, immediately exposing the global topological obstruction.

---

## 3. Complete Constructive Reachability Proof Architecture

To prove that **all `81,340,116`** surviving checkmates per winner (`162,680,232` combined) are legally reachable from the standard starting position without triggering FIDE's 75-move rule, 5-fold repetition, or dead-position rules, we split the `81,340,116` positions into two disjoint, exhaustive sets:

1. **`81,340,108` positions (`99.999990%`)** — proved via our **Decoupled 2-Stage Constructive Architecture (`start -> BASE -> checkmate`)** using **only mathematically valid, non-sealed `BaseSpec`s** (`71,965` unique `BaseSpec`s, every single one built and independently verified in both `L` and `R` horizontal mirrors and both `W`-first and `B`-first starter twins).
2. **`8` positions (`4` horizontal mirror pairs in `6v0`, `0.000010%`)** — the unique `2K + 6P` checkmates that exhaust **all 15 of Black's non-king pieces** (`14` captures to form the pre-mate stack plus `1` mating diagonal capture `a6xb7#` or `h6xg7#`, leaving zero spare Black pieces). These 8 positions (16 full games across White & Black winners) are proved directly from the standard starting position (`solve_6v0_15cap.cpp`) and verified end-to-end in `chess==2.0.0`.

### 3.1 Decoupling Theorem (`start -> BASE -> checkmate`, `W/B` x `L/R` Symmetry)
Each `BaseSpec` encodes a clean intermediate position `BASE` with:
- `wK` on `e1`, `bK` on `e8`,
- White home pawns `hw | extra_wp` untouched on Rank 2 (`wp != 0xFF`),
- Black home pawns `hb | extra_bp` untouched on Rank 7 (`bp != 0xFF`),
- Subset of White officers `offW` on Rank 1 and Black officers `offB` on Rank 8,
- `stm = White`, `castling_rights = 0`, `ep = None`, **`halfmove_clock = 0`**,
- **Non-sealed guarantee (`is_valid_base`):** `wp != 0xFF`, `bp != 0xFF`, and neither side simultaneously retains `{Q, Bc, Bf}` behind all four pawns `{b, d, e, g}` (which guarantees that `mirror(BASE)`, where `Q` and `K` swap `d <-> e`, is legally reachable from the standard starting array).

Because every prefix `start -> BASE` (and `start -> mirror(BASE)`) satisfies:
1. Move 1 is a White double pawn push `f0:2 -> f0:4` (`f0` not in `wp`),
2. The final move of the prefix is a capture resetting `halfmove_clock = 0` with `castling_rights = 0`, `ep = None`, and `stm = White`,
3. Every continuation `BASE -> M` uses zero castling, resets repetition tables on every capture/pawn move, keeps `max_quiet <= 96 < 150` across all `81,340,108` positions, and strictly ends in `is_checkmate()`,

the concatenation `(start -> BASE) + (BASE -> M)` is automatically a legal FIDE game from the standard starting position with zero cross-stage repetition (since `BASE` ends with an irreversible capture, no earlier position can ever repeat during the continuation) and zero 75-move-rule violation (since `halfmove_clock = 0` at `BASE` and `< 150` inside both stages).

Moreover, **all four symmetry images** follow automatically from a single canonical L-half continuation `BASE -> M`:
- **White wins `M`:** `prefix(BASE, mir=0) + cont`
- **White wins `mirror(M)`:** `prefix(BASE, mir=1) + mir(cont)`
- **Black wins `J(M)`** (180-degree rank-flip + color-swap, from standard White-first chess!):
  `[g1f3, f0:7->f0:6, f3g1, f0:6->f0:5] + flip_rank(prefix(BASE, mir=0)[1:]) + flip_rank(cont)`
  (The 4-ply opening twin reaches the exact rank-flipped, color-swapped position after Move 1 with Black to move, zero legal en passant, and identical castling rights.)
- **Black wins `J(mirror(M))`:** exact same 4-ply twin applied to `prefix(BASE, mir=1)` and `mir(cont)`.

### 3.2 Key Constructive Mechanisms Enabling 100% Closure
1. **Multi-stage rescue hierarchy:** Pass 1 (`solve_census.cpp`, fast quiet-push + 2-ply Knight-capture + shallow retro) closed `78,270,584 / 81,340,116` (`96.23%`) in minutes at up to `326,000` verified mates/sec; Pass 2 (`rescue_residuals.cpp` + `solve_final_boss.cpp`) closed the remaining `3,069,532` (`3.77%`) down to **`0` unresolved**.
2. **Exact 8,192-state 2-King Joint BFS `(wk_sq, bk_sq, stm)`** (both early before pawn march and late after pawn march, plus `Method 4b` parking an extra officer aside during tunnel swaps such as `k7/pPKpppp1/8/8/8/8/8/8`).
3. **Monochrome Bishop-Color Parity Replacement:** When all forced diagonal pawn captures fall on a single square color (e.g., `8/8/1P6/8/kPK5/1P6/PP2P3/8`), replacing unrequired Bishop(s) in `BaseSpec` with doomed enemy pawns promoted to universal Knights eliminates stranded opposite-color bishops.
4. **3-Ply Double-Knight-Meet Tail (`1. WN->chkp 1... BN x chkp 2. a x chkp#`):** Gives both sides a movable Knight all the way to ply `-3` while never checking `bK`, resolving frozen 0-move king cages.
5. **Check-Step-Into-Pocket & 4-Ply Unfreeze / Rook-Sacrifice Tails:** Solved the hardest corner cages, including the 4-ply stalemate-unfreeze `5v1` mates (`2K5/kP6/pPP5/P1P5/8/8/8/8`, tail `111. Kc8 a6 112. b7+ Ka7 113. b6#`) and the final `3v3` boss (`1k6/PP6/1Kp5/ppP5/8/8/8/8`, tail `114. Rc6 Nc5 115. dxc5 dxc6 116. a7#`).
6. **Balanced Disjoint Home-File Partition (`planner_fast.h`):** When White and Black pawns invert on overlapping files (e.g., `k7/PP6/1PK5/8/p7/p7/p7/8`), splitting home files cleanly between the two sides (`hw = {a, e, f}`, `hb = {b, c, d}`) keeps both sides strictly at `<= 14 - opp_cnt` captures, eliminating every single unnecessary `all8p` base.
7. **Universal Step-4 Base Builder (`build_bases.cpp`):** Generalizes the final `halfmove = 0` capture to ANY kept Black piece (`bK` or kept Rank-8 officer), prioritizes free Knights and early pawn-for-pawn diagonal promotion, prevents doorway plugging and kept-pawn stalemates, and builds **100.000000%** (`143,930 / 143,930`, `0` failures) of all valid `BaseSpec`s.

### 3.3 Elimination of All 58 Legacy `all8p` Bases & Closure of the 8 Extreme `15`-Capture `6v0` Checkmates
During our Gate-3 adversarial audit, we discovered that `58` out of the initial `71,772` `BaseSpec`s had `wp == 0xFF` or `bp == 0xFF` (`all8p`, which cannot use a Move-1 double push or mirror `Q<->K` swap). We hardened `planner_fast.h` with `is_valid_base(bs)` + balanced disjoint file partitioning, and ran an exhaustive re-verification (`reverify_sealed.cpp` + `rescue_residuals`) over all `81,340,116` mates and all `1,534,768` residuals using the exact mathematical upper bound $\sum (r_W - 1) \ge c_W + \text{detour}_W$ and $\sum (6 - r_B) \ge c_B + \text{detour}_B$:
- **Every single position** in `1v5`, `2v4`, `3v3`, `4v2`, `5v1`, and all non-15-capture `6v0` positions re-verified with **`0` failures** using strictly valid non-sealed `BaseSpec`s (`71,965` total valid `BaseSpec`s).
- **Exactly `8` positions (`4` horizontal mirror pairs in `6v0`)** mathematically require all `15` Black non-king pieces to be captured by White's 6 pawns (`cW_pre = 14` plus the forced diagonal capture `a6xb7#` or `h6xg7#`):
  1. `k7/PP6/1PK5/8/P7/P7/P7/8 b - - 0 1` & mirror `7k/6PP/5KP1/8/7P/7P/7P/8 b - - 0 1`
  2. `k7/PP6/1PK5/P7/8/P7/P7/8 b - - 0 1` & mirror `7k/6PP/5KP1/7P/8/7P/7P/8 b - - 0 1`
  3. `k7/PP6/1PK5/P7/P7/8/P7/8 b - - 0 1` & mirror `7k/6PP/5KP1/7P/7P/8/7P/8 b - - 0 1`
  4. `k7/PP6/1PK5/P7/P7/P7/8/8 b - - 0 1` & mirror `7k/6PP/5KP1/7P/7P/7P/8/8 b - - 0 1`
- All **8** (all **16** across White-wins and Black-wins via the 4-ply opening twin) were solved directly from standard start by `solve_6v0_15cap.cpp` (`games_6v0_15cap.txt`, `max_hm <= 27`) and verified end-to-end in `chess==2.0.0`.

### 3.4 Constructive Breakdown by Pass (`81,340,116` Per Winner)

| Split | Pass-1 Verified (`solve_census`) | Pass-2 Rescued (`rescue_residuals` + `solve_final_boss`) | Direct 15-Cap (`solve_6v0_15cap`) | Total Verified Reachable | `dw` Excluded | Unresolved |
|---|---:|---:|---:|---:|---:|---:|
| `1v5` | `696,082` | `4,670` | `0` | **`700,752`** | `0` | **`0`** |
| `2v4` | `6,262,092` | `160,820` | `0` | **`6,422,912`** | `4` | **`0`** |
| `3v3` | `18,860,916` | `674,282` | `0` | **`19,535,198`** | `0` | **`0`** |
| `4v2` | `27,269,152` | `1,176,874` | `0` | **`28,446,026`** | `0` | **`0`** |
| `5v1` | `19,682,954` | `770,716` | `0` | **`20,453,670`** | `0` | **`0`** |
| `6v0` | `5,499,380`* | `282,170` | `8` | **`5,781,558`** | `0` | **`0`** |
| **TOTAL** | **`78,270,576`** | **`3,069,532`** | **`8`** | **`81,340,116`** | **`4`** | **`0`** |

*\*Note: In `6v0`, `solve_census` initially solved `5,499,388` including the 8 extreme 15-cap mates via an `all8p` base; after eliminating all 58 `all8p` bases, `5,499,380 + 282,170 = 5,781,550` use strictly valid non-sealed `BaseSpec`s and the remaining `8` are verified directly from standard start in `games_6v0_15cap.txt`.*

---

## 4. Clean-Room Verification Gates (All 5 Passed 100%)

| Gate | Description | Independent Tool / Code | Exact Result |
|---|---|---|---|
| **Gate 0 — Zero-Bug Calibration** | Reproduce published `4P`, `5P`, `6P-1v5`, and `6P` 3-ply+origin counts | `calibrate.cpp` | `4P=118,590`, `5P=3,607,788`, `6P-1v5=700,752`, `6P-3ply=81,340,120` (**exact `0` diff**) |
| **Gate A — 100% Valid Base Book** | Build & verify `start -> BASE` AND `start -> mirror(BASE)` for every used `BaseSpec` | `build_bases.cpp` + `reverify_sealed.cpp` | **`71,965 / 71,965` L** and **`71,965 / 71,965` R** (`143,930 / 143,930`, **`0` failures**, `0` sealed bases) |
| **Gate B — Independent `chess==2.0.0` Replay (NO `-O`)** | Replay 100% of base prefixes (W-first & B-first twins) + 1,228 sample/rescue/boundary/15-cap records (`W/B x L/R`) | `verify_pychess.py` + `export_witnesses.py` (`chess==2.0.0`) | **`287,860 / 287,860`** base prefix games (`max_hm=149`) + **`4,896 / 4,896`** full end-to-end checkmate games (`max_hm=148`) + **`52`** full PGNs (**`0` errors**) |
| **Gate C — Clean-Room Full-Board Second Enumerator** | Zero shared code/headers, NO half-board symmetry shortcut (all 64x64 king placements), Kuhn's bipartite matching, explicit forward mate check + `dw` | `independent_enum.cpp` (`38.56s`) | Exact integer match on **all 6 splits & all 8 columns** (`cands=83,729,948`, `dw=4`, `exact=81,340,116`) |
| **Gate D — Independent `chess==2.0.0` Exclusion Audit** | Verify excluded positions have NO valid forward retrograde move/origin or are Rank-7 dead walls | `audit_exclusions_pychess.py` (`exclusions_audit.txt`) | **`3,607 / 3,607` verified (`0` false exclusions)**: `100%` of `f2` left-half (`2,449`), `100%` of `op` left-half (`884`), `100%` of `dw` (`4`), plus stratified `f1/f3/om` |

---

## 5. Selected Verified Full PGN Witnesses

All 52 exported games (covering all 6 splits in both White-wins and Black-wins orientations, the 4-ply `3v3` final boss, the 4-ply `5v1` stalemate-unfreeze mates, and all 16 extreme 15-capture `6v0` games) are stored in `/Users/computer/checkmate-work/tracks/t15_six_pawn/Six-Pawn-Witnesses.pgn` and independently verified ply-by-ply in `chess==2.0.0` without `-O`.

### 5.1 Extreme 15-Capture `6v0` Stack (Left: `k7/PP6/1PK5/P7/P7/P7/8/8`, White wins in 87 moves, `max_hm = 15`)
```pgn
[Event "2K+6P 6v0 15-cap extreme White wins (k7/PP6/1PK5/P7/P7/P7/8/8)"]
[Site "2K+6P Exact Checkmate Census Proof"]
[Result "1-0"]
[PlyCount "173"]
[MaxHalfmoveClock "15"]
[FinalFEN "k7/PP6/1PK5/P7/P7/P7/8/8 b - - 0 87"]

1. g4 e5 2. h4 Qxh4 3. Rh3 Qxg4 4. Rg3 Qxg3 5. Nf3 Qxf3 6. Bh3 Qxh3 7. Nc3 Qh4
8. Nb1 Qh5 9. Kf1 Qh4 10. Kg2 Qh5 11. Kg3 Qh1 12. Kg4 Qxd1 13. Kh3 Qxc1
14. Kg3 Qxb1 15. Kh3 Qxa1 16. Kg2 e4 17. Kh2 e3 18. fxe3 d6 19. Kg2 d5
20. Kf2 d4 21. exd4 c6 22. Kg2 c5 23. dxc5 b6 24. cxb6 Bb4 25. Kf2 Bc3
26. dxc3 Qd1 27. Kg2 Qd6 28. Kf1 Qb4 29. cxb4 a6 30. Ke1 a5 31. bxa5 Ra6
32. Kd1 Kd7 33. Kc1 Kc6 34. Kb1 Kb7 35. Ka1 Ka8 36. Kb1 Ra7 37. bxa7 Nc6
38. a6 Nb4 39. e3 Nh6 40. Ka1 Nf5 41. Kb1 Nd4 42. exd4 Rd8 43. Ka1 Rd5
44. Kb1 Rc5 45. dxc5 f6 46. Ka1 f5 47. Kb1 f4 48. Ka1 f3 49. Kb1 f2
50. Ka1 f1=N 51. Kb1 Nd2+ 52. Ka1 Nc4 53. Kb1 Nb6 54. cxb6 Be6 55. Ka1 Bb3
56. cxb3 Nd3 57. b4 g6 58. Kb1 g5 59. Ka1 g4 60. Kb1 g3 61. Ka1 g2
62. Kb1 g1=N 63. Ka1 Ne2 64. Kb1 Nec1 65. Ka1 Nb3+ 66. Kb1 Na5 67. bxa5 Nc1
68. b3 h6 69. Ka1 h5 70. Kb1 h4 71. Ka1 h3 72. Kb1 h2 73. Ka1 h1=N 74. Kb1 Nf2
75. Ka1 Nd1 76. Kb1 Nb2 77. Ka1 Na4 78. bxa4 Ne2 79. a3 Nc1 80. Kb2 Na2
81. Kb3 Nc3 82. Kc4 Nb1 83. Kb5 Nd2 84. Kc6 Nb3 85. Kb5 Nc5 86. Kc6 Nb7
87. axb7# 1-0
```

### 5.2 4-Ply Rook-Sacrifice `3v3` Final Boss (`1k6/PP6/1Kp5/ppP5/8/8/8/8`, White wins in 116 moves, `max_hm = 59`)
```pgn
[Event "2K+6P 3v3 White wins (samples_rescue_6p_3v3_finalboss.txt)"]
[Site "2K+6P Exact Checkmate Census Proof"]
[Result "1-0"]
[PlyCount "231"]
[MaxHalfmoveClock "59"]
[FinalFEN "1k6/PP6/1Kp5/ppP5/8/8/8/8 b - - 0 116"]

1. h4 Na6 2. Nc3 Nb4 3. Nd5 Na6 4. Nxe7 Nb4 5. Nf3 Nd5 6. Ne5 Nc3 7. Nxf7 Nb1
8. Ng5 Na3 9. Nxh7 c6 10. Nxc6 Nb1 11. Rg1 Nxd2 12. Rh1 Nb1 13. Bd2 Nc3
14. Qb1 Nxa2 15. Qc1 Nc3 16. Qb1 Nd1 17. Qc1 Nxb2 18. g3 Nf6 19. Qb1 Ne4
20. Qc1 Nxg3 21. Qb1 Nf5 22. Qc1 Nxh4 23. Bg2 Nd1 24. Rf1 Nc3 25. Rg1 Na2
26. Rf1 Nxc1 27. Bc3 Nf5 28. Bh1 Ne3 29. Bg2 Nxf1 30. Bb2 Qg5 31. Ba3 Qxg2
32. Nb4 Nd2 33. Nd3 Nb1 34. Nb4 Nxa3 35. Nd3 Qh2 36. Nb4 Qxh7 37. Kd1 Ke7
38. Rb1 Na2 39. Rb3 Nc1 40. Rc3 Na2 41. Rc5 Nc1 42. Ra5 Na2 43. Ra4 Nc1
44. Kd2 Na2 45. Ke3 Nc1 46. Kd4 Qh2 47. Ra5 Qc7 48. Nd3 Qd8 49. Nb4 Na2
50. Nd3 Nb4 51. Nf4 Na6 52. Nd3 Nb8 53. Nb4 Nb1 54. Nd3 Nd2 55. Nb4 Ne4
56. Nd3 Nf6 57. Nb4 Ng8 58. Nd3 Kf7 59. Kc3 Ke8 60. Kd2 Ke7 61. Ke1 Ke8
62. Ra1 Ke7 63. Nb2 Kd6 64. Nc4+ Ke6 65. Nd6 Ke7 66. Ne8 Kxe8 67. Rb1 Na6
68. Kd1 Ke7 69. Kc1 Kd6 70. Kd1 Kc7 71. Kc1 Kb8 72. Ra1 b6 73. f3 Nb4
74. c3 Bb7 75. Rb1 Be4 76. fxe4 Nc2 77. c4 Rh5 78. Ra1 Rd5 79. exd5 Qf6
80. Rb1 Qc6 81. dxc6 Na1 82. e3 Nf6 83. Rb2 Ne4 84. Rb1 Nc3 85. Rb2 Nb5
86. cxb5 a6 87. Rb1 a5 88. Rb2 Ra6 89. bxa6 b5 90. Rb1 Bc5 91. Rb2 Bd4
92. exd4 g6 93. Rb1 g5 94. Rb2 g4 95. Rb1 g3 96. Rb2 g2 97. Rb1 g1=N
98. Rb2 Nf3 99. Rb1 Nd2 100. Rb2 Nc4 101. Rb1 Nd6 102. Rb2 Nb7 103. cxb7 Nc2
104. Kd2 Na1 105. Kd3 Nc2 106. Ke4 Na1 107. Kd5 Nc2 108. Kc5 Na1 109. Kb6 Nb3
110. Rc2 Na1 111. Rc6 Nb3 112. Rc1 Na1 113. Rc2 Nb3 114. Rc6 Nc5 115. dxc5 dxc6
116. a7# 1-0
```

### 5.3 4-Ply Stalemate-Unfreeze `5v1` Mate (`2K5/kP6/pPP5/P1P5/8/8/8/8`, White wins in 113 moves, `max_hm = 38`)
```pgn
[Event "2K+6P 5v1 White wins (samples_rescue_6p_5v1_e.txt)"]
[Site "2K+6P Exact Checkmate Census Proof"]
[Result "1-0"]
[PlyCount "225"]
[MaxHalfmoveClock "38"]
[FinalFEN "2K5/kP6/pPP5/P1P5/8/8/8/8 b - - 0 113"]

1. g4 Na6 2. Nc3 Nb4 3. Nd5 Na6 4. Nxe7 Nb4 5. Nf3 Nd5 6. Ne5 Nc3 7. Nxd7 Nb1
8. Ne5 Na3 9. Nxf7 Nb1 10. Nc6 Na3 11. Na5 Nb1 12. Nxb7 Na3 13. Ng5 Nb1
14. Nxh7 c6 15. Na5 Na3 16. Nxc6 g6 17. Ne5 Nb1 18. Nxg6 Nc3 19. Rb1 Ne4
20. Ra1 Nxf2 21. Rb1 Bd6 22. Ra1 Bxh2 23. Rb1 Nxg4 24. Bg2 Nf2 25. Rf1 Ne4
26. Rg1 Nc3 27. Rf1 Nxb1 28. Rg1 Na3 29. Rf1 Nc4 30. Rg1 Na5 31. Rf1 Nb3
32. Rg1 Nxc1 33. Rf1 Nf6 34. Rg1 Ne4 35. Rf1 Nf2 36. Rg1 Nxd1 37. Bf1 Nf2
38. Bg2 Nh3 39. Bf1 Nxg1 40. Nf4 Nb3 41. Nd3 Nd4 42. Nb4 Nf5 43. Nd3 Ne3
44. Nb4 Nxf1 45. Nd3 Nh3 46. Nb4 Ng5 47. Nd3 Nxh7 48. Nf2 Ne3 49. Ng4 Nd1
50. Nxh2 Nf2 51. Nf1 Nd1 52. Ne3 Nf2 53. Nc4 Nd1 54. Nb6 Nf2 55. Nxc8 Nd1
56. Ne7 Nf2 57. Ng6 Nd1 58. Nxh8 Kd7 59. Ng6 Nf2 60. Ne7 Nd1 61. Nc6 Nf2
62. Na5 Qh4 63. Nb3 Qa4 64. Nd4 Qa5 65. Nb3 Qd8 66. Nd4 Ne4 67. Nb3 Nc5
68. Nd4 Na6 69. Nb3 Nb8 70. Nd4 Nf6 71. Nb3 Ng8 72. Nd4 Ke7 73. Nb3 Kf8
74. Nd4 Ke7 75. Nb5 Ke6 76. Nd6 Kd7 77. Ne8 Kxe8 78. c3 Na6 79. e3 Nb4
80. a3 Na2 81. b3 Nc1 82. d3 Na2 83. c4 Nc1 84. e4 Na2 85. a4 Nc1 86. b4 Na2
87. d4 Nc1 88. c5 Rb8 89. Kd1 Rb6 90. Ke1 Rd6 91. Kd1 Rd5 92. exd5 Kd7
93. Ke1 Kc7 94. Kd1 Kb7 95. Ke1 Ka8 96. Kd1 Qb6 97. cxb6 Na2 98. a5 Nc1
99. b5 Nb3 100. Ke1 Nc5 101. dxc5 Ne7 102. Kd1 Nc6 103. dxc6 Kb8 104. Kc2 Ka8
105. Kb3 Kb8 106. Kc4 Ka8 107. Kd5 Kb8 108. Kd6 Ka8 109. Kd7 Kb8 110. Kd8 Ka8
111. Kc8 a6 112. b7+ Ka7 113. b6# 1-0
```

---

## 6. Artifact & Code Inventory (`/Users/computer/checkmate-work/tracks/t15_six_pawn/`)

- **Core Engine & Planner:**
  - `chess_engine.h` — Bitboard FIDE chess rules engine (zero-copy `try_move`, incremental Zobrist hashing, 5-fold repetition, 75-move clock, strict `verify_continuation`).
  - `planner_fast.h` — Decoupled constructive planner with `is_valid_base`, balanced disjoint home-file partitioning, monochrome Bishop replacement, 2-King Joint BFS, and multi-ply retro tails.
- **Enumerators, Audits & Solvers:**
  - `calibrate.cpp` — Zero-bug calibration (`4P=118,590`, `5P=3,607,788`, `6P-1v5=700,752`, `6P-3ply=81,340,120`).
  - `deep_audit.cpp` — Exhaustive depths 4–6 and joint 3-ply capture-budget audit (`0` extra exclusions).
  - `independent_enum.cpp` — Clean-room full-board (all 64x64 king squares, no half-symmetry shortcut) Kuhn bipartite-matching enumerator (`38.56s`, exact match on all columns + `exclusions_audit.txt`).
  - `solve_census.cpp` — OpenMP Pass-1 constructive census solver (`78,270,584` solved).
  - `rescue_residuals.cpp` & `solve_final_boss.cpp` — OpenMP Pass-2 heavy rescue solver (`3,069,532` solved, `0` remaining).
  - `reverify_sealed.cpp` — Exhaustive re-verifier proving 100% elimination of all 58 legacy `all8p` bases across all `81,340,116` mates and `1,534,768` residuals.
  - `solve_6v0_15cap.cpp` — Direct standard-start solver for all 8 extreme 15-capture `6v0` checkmates (`games_6v0_15cap.txt`).
  - `build_bases.cpp` — Complete standard-start base book builder (`71,965 / 71,965` L & R = `143,930 / 143,930`, `0` failures).
- **Independent Python Verification (`chess==2.0.0`, NO `-O`) & Witness Data:**
  - `verify_pychess.py` — Independent full-game FIDE verifier (`287,860` base prefix games + `4,896` full end-to-end checkmate games, `0` failures).
  - `audit_exclusions_pychess.py` — Independent exclusion verifier (`3,607 / 3,607` verified, `0` false exclusions).
  - `export_witnesses.py` — Full PGN witness exporter (`Six-Pawn-Witnesses.pgn`, 52 verified full games).
  - `bases_6p_all_valid.txt` (`71,965` valid `BaseSpec`s), `base_games_6p_all.txt` (`143,930` verified L/R prefix games), `games_6v0_15cap.txt` (`8` direct 15-cap games), `exclusions_audit.txt` (`3,607` audited exclusions), `Six-Pawn-Witnesses.pgn` (`52` full PGNs).
