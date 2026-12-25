# Master Executive Technical Report — Counting Checkmates in Chess

**Date:** December 25, 2026  
**Repository:** `jconorgrogan/checkmate-research`  
**Verification Standard:** Every pillar listed in Sections 1–11 below passed independent cold adversarial red-team auditing (Gates 1–4: no smuggled premises, exact prose-to-theorem lock, clean-room C++20 `clean_chess.hpp` & no-`-O` `python-chess==2.0.0` verification, and explicit Move-Graph vs. Ordinary-FIDE scope separation). Two in-progress tracks paused cleanly (`t25` and `t49`) are segregated in Section 13 and excluded from all verified totals.

---

## 0. Master Merged Global Checkmate Bounds (`data/Updated-Supply-Bounds-Master.csv`)

Verified programmatically to the exact integer by [`data/verify_master_csv.py`](data/verify_master_csv.py) (strictly without `-O`, cross-checking `Baseline-Supply-Bounds.csv`, `t08`, `t09`, `t15`, `t16`, `t17`, and `t37` — **strictly excluding** paused track `t49`):

| Metric | Baseline (`Supply-Bounds.csv`) | **Cold-Audited Master Merged** | Exact Improvement |
|---|---:|---:|---|
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` | **`306,259,653,983,189,344,787,576,878,163,933`** | **`55.4377×`** (`+3.007353 × 10^32`) |
| **Global Lower Bound (both winners)** | `11,048,787,818,295,446,832,406,208,709,452` | **`612,519,307,966,378,689,575,153,756,327,866`** | **`55.4377×`** (`+6.014705 × 10^32`) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** | **`-46.0879%`** (`1.8549×` tighter) |
| **Global Upper Bound (both winners)** | `574,984,222,790,590,065,581,222,875,084,887,830,543,594,464` | **`309,986,049,110,484,772,178,125,578,676,390,470,124,456,486`** | **`-46.0879%`** (`1.8549×` tighter) |
| **Global Upper / Lower Gap Ratio** | `5.2040 × 10^13` | **`5.0608 × 10^11`** | **`102.83×`** global gap collapse |

*Exact Standalone Track Totals (Reconciled to the Last Digit):*
- Standalone `t08` (`men = 26, 27, 28` only): `306,259,653,983,165,293,619,774,465,479,551` per winner (`612,519,307,966,330,587,239,548,930,959,102` combined). Merging cold-audited disjoint improvements at `men = 6` (`+729,789,112`), `men = 8` (`+38,432,602`), and `men = 32` (`+24,051,167,801,644,462,668`) yields the exact master lower bound above.
- Standalone `t09` (`men = 6..28` only): `154,993,024,555,363,863,907,975,678,044,041,602,951,855,503` per winner (`309,986,049,110,727,727,815,951,356,088,083,205,903,711,006` combined). Merging cold-audited `t17` Track B at `men = 32` (`-121,477,818,912,888,705,846,367,889,627,260`) yields the exact master upper bound above.

### Improved Individual Material Layers (Per Winner, Exact Integers)

| Men | Old `lower_each` | **New `lower_each`** | Old `upper_each` | **New `upper_each`** | Audit Sign-Off |
|---:|---:|---:|---:|---:|---|
| **6** | `16,817,042` | **`746,606,154`** (`44.40×`) | `108,488,089,388` | **`86,709,202,152`** (`-20.07%`) | `t44`, `t60`, `t67` |
| **8** | `3,532,150,148` | **`3,570,582,750`** (`+38.43M`) | `2,661,900,223,601,514` | **`1,858,413,392,929,282`** (`-30.18%`) | `t57`, `t67` |
| **7, 9..25** | *(unchanged)* | *(unchanged)* | `Supply-Bounds` | **Tightened `-25.48%` to `-66.70%`** (`Super-Pin ord1/ord3`) | `t67` FINAL PASS |
| **26** | `80,456,737` | **`1,996,976,793,445,546,329,578,573,947,538`** (`2.48e22×`) | `9.598074e42` | **`2,803,069,690,645,884,600,735,348,281,686,141,848,741,919`** (`-70.80%`) | `t52`, `t67` |
| **27** | `23,592,182` | **`25,665,721,492,124,440,113,066,566,508,610`** (`1.09e24×`) | `8.786283e43` | **`32,440,262,649,081,436,082,403,975,891,994,939,813,713,485`** (`-63.08%`) | `t52`, `t67` |
| **28** | `5.612211e28` | **`273,128,683,898,530,475,924,147,297,674,670`** (`4,866.69×`) | `1.823172e44` | **`112,504,720,918,735,719,885,029,146,876,936,620,925,561,423`** (`-38.29%`) | `t52`, `t67` |
| **32** | `146,167,087,344` | **`24,051,167,947,811,550,012`** (`1.645e8×`) | `1.357979e32` | **`14,320,119,883,886,474,086,356,072,489,380`** (`-89.45%`) | `t42` FINAL PASS |

---

## The 11 Signed-Off Breakthrough Pillars

### Pillar 1 — Total 30-Piece Checkmate Equality Across ALL Pawn Counts (`W(30, p) = B(30, p)` for `p = 0..16`, `W(30) = B(30)`)
- **Scope:** Legal chess move graph (castling, promotion, and en passant enforced; automatic 75-move and 5-fold draws omitted — matching `Checkmate-30.md`, `Checkmate-31-Equality.md`, `Checkmate-47.md`, and `Four-Diagonals.md`).
- **Reports:** [`t01`](reports/t01_interruption_abcd.md), [`t02`](reports/t02_interruption_efgh.md), [`t03`](reports/t03_home_preD.md), [`t04`](reports/t04_home_postD.md), [`t07`](reports/t07_30p_14to16.md), [`t29`](reports/t29_16p_intact.md), [`t30`](reports/t30_branchI_close.md), [`t31`](reports/t31_14to16_interruptions.md), [`t32`](reports/t32_III_preD_14to16.md), [`t48`](reports/t48_30p_15_16_closer.md), [`t64`](reports/t64_30p_total_closure.md).
- **Cold Audits (`100% PASS` / `FINAL PASS`):** [`t40`](reports/t40_qc_t01.md), [`t39`](reports/t39_qc_t02.md), [`t21`](reports/t21_qc_t03.md), [`t23`](reports/t23_qc_t04.md), [`t24`](reports/t24_qc_t07.md), [`t43`](reports/t43_qc_t29.md), [`t58`](reports/t58_qc_t30.md), [`t45`](reports/t45_qc_t31.md), [`t41`](reports/t41_qc_t32.md), [`t63`](reports/t63_qc_t48.md), [`t65`](reports/t65_qc_t64.md).
- **Key Verified Milestones:**
  - **13-Pawn Frontier (`54` shapes, `1,498,590,000` layouts -> `0`):** Closed `2,159/2,159` `{a,b,c,d}` interruptions (`t01`), `2,032/2,032` `{e,f,g,h}` interruptions (`t02`), `100%` of pre-$D$ home-diagonal branches (`t03`, `0` residuals), and `43,428/43,428` post-$D$ home-diagonal branches (`t04`, `0` residuals).
  - **16-Pawn 8-Intact-Pair (`15^8 = 2,562,890,625` layouts -> `0`):** Closed all double-slider pre-$D$ `O-O` (`855,413,000`) and post-$D$ (`46,707,910,260`) jobs plus `83/83` trapped-waiter `O×N` states (`67,386` FIDE games) in `t29`.
  - **Universal Branch I (`t30`):** Closed `292,706/292,706` `I-postD`, `386/386` `I-preD P×N` sweeps, `3,098/3,098` sinks, `4,886,272,362` post-$D$ `locked_castling` states, and all `14,609/14,609` legal `B*2 O-O` moves (`0` skipped `O-O`).
  - **Branches II, III-postD, & III-preD (`t31`, `t32`, `t48`):** Closed `109,585/109,585` `III-postD`, `10,483/10,483` Branch II (incl. `286/286` trapped `b2_286` in `t48`), `64/64` `III-preD O×P`, `612/612` `III-preD N×R` (`33,068` FIDE games), and all `3b`/`3c_UU`/`3e_UL` (`145.5M` targets), driving `0..14p = 0` globally.
  - **Final Pre-$D$ Corner-Unlock Gap & Global Seam Audit (`t64`/`t65`):** Discovered and closed the genuine `Q/B + C` pre-$D$ `Nh8-f7`/`Nh1-f2` corner-unlock gap (`14/14` cases, **`572,900 / 572,900`** witness paths replayed inside `clean_chess::Position`, `MISS = 0`), closing `s_iiipred_qb_home` (`12,757,500,000` layouts -> `0`) and all `SA-63` counterexamples `CX1–CX5 + CX4b` plus `5` novel `CX6` stress tests.

### Pillar 2 — Universal No-Castling Checkmate Pairing (`W_0(n, p) = B_0(n, p)` for ALL `2 <= n <= 32`) & Sharp `4p` `O-O#` Obstruction
- **Scope:** Theorem 1 (`W_0(n,p) = B_0(n,p)`) holds in the **Legal Move Graph**; Theorem 2 (`4p` and `6p` forced-`O-O#` mates) holds in **Full Ordinary FIDE Chess**.
- **Reports & Audit:** [`t19_pairing_29p.md`](reports/t19_pairing_29p.md) · [`t22_qc_t19.md`](reports/t22_qc_t19.md) (**PASS**).
- **Key Results:**
  - Well-founded descent on `(queens, free knights)` from `(2, 4)` down to `Q+Q+C+C` at `(0, 0)` (`2,000` states, `31,600` moves, `0` misses), verifying **`1,032,428,620`** new target states with `0` misses.
  - **Global Castling-Necessity Corollary:** Any unmatched checkmate placement in the entire chess move graph at any piece count `2 <= n <= 32` must execute castling in *every* legal history reaching it.
  - **Sharp Obstruction:** `8/8/8/8/8/8/5R2/k4RK1 b - -` (4 pieces, 0 pawns) and `8/8/8/8/2N5/N7/5R2/2k2RK1 b - -` (6 pieces, 0 pawns) have verified FIDE-legal proof games (`71`/`74` plies) and **0** non-castling retractions (`O-O#` is strictly forced even at `n = 4, p = 0`).

### Pillar 3 — Grand Domino Cascade: Full Castling-Allowed Closures at 29, 28, and 27 Pieces
- **Scope:** Legal Move Graph (with the `122/122` Stage-3 Depth-0 games additionally verified strictly FIDE draw-free, `max_hm = 51`).
- **Reports & Audits:** [`t38_domino_29_27.md`](reports/t38_domino_29_27.md) ([`t55`](reports/t55_qc_t38.md) PASS) + [`t38_stage3_domino.md`](reports/t38_stage3_domino.md) ([`t66`](reports/t66_qc_t38_stage3.md) **FINAL PASS**).
- **Key Results:**
  - Exhaustive Gate-1 audit of all **`1,153,083`** 30p -> 29p Capture-3 exits across all `21` exit groups of `W(30) = B(30)`: `0` `lose_castles`, **`0` exits with `nb <= 4`** (`min_nb = 5`), and exactly `122` exits at `(nb = 5, lp = 10)`.
  - Closed all **`122 / 122`** `(5, 10)` exits at Depth 0 (`488` `clean_chess.hpp` + `244` `python-chess` replays, `0` failures), proving:
    - **`W(29, p) = B(29, p)` for all `p = 0..10`** (`29p/8p`, `29p/9p`, `29p/10p` 100% closed),
    - **`W(28, p) = B(28, p)` for all `p = 0..5`** (`28p/4p`, `28p/5p` 100% closed),
    - **`W(27, p) = B(27, p)` for all `p = 0, 1`** (`27p/0–1p` `3/94 -> 0/94` closed).
  - Collapsed deeper castling-allowed ceilings: `29p/11p` to `20/56` empty-3 sets (`48` shapes, **`48,600,000`** layouts, `-91.43%`), `28p/6p` to `15/56` intact-3 sets (**`50,625`** layouts, `-73.21%`), `27p/2p` to `7/8` files (**`105`** layouts; **file `b` proved 100% paired**), and `26p/0p` to `252` `nb=5` + `166` `nb=6` signatures (`10/28` empty-2 masks).

### Pillar 4 — Global Checkmate Lower Bound World Record (`55.44×` Boost)
- **Scope:** Full Ordinary FIDE Chess (75-move, 5-fold, dead positions enforced).
- **Reports & Audit:** [`t08_lower_bound.md`](reports/t08_lower_bound.md) · [`t52_qc_t08.md`](reports/t52_qc_t08.md) (**FINAL PASS**).
- **Key Results:** Strictly injective zero-pawn 56-square un-shielded checkmate families (`A56`) at `28p` (`273,072,561,788,447,583,760,926,324,717,596` new + disjoint `old_28` = `273,128,683,898,530,475,924,147,297,674,670`), `27p` (`25,665,721,492,124,440,113,066,566,508,610`), and `26p` (`1,996,976,793,445,546,329,578,573,947,538`) per winner. Matched to the exact 33rd digit across 3 independent counters; factored zero-retry opening verified across `5,360` isolated 4-box superset cases + `11,107` Step-2 + `7,702` Step-2.5 torture runs + `200/200` clean-room PGN replays (`max_hm = 128 < 150`, `max_rep = 1`).

### Pillar 5 — Global Checkmate Upper Bound World Record (`-46.09%` / `1.855×` Tightening)
- **Scope:** Full Ordinary FIDE Chess & Legal Move Graph (all conditions necessary in both).
- **Reports & Audit:** [`t09_upper_bound.md`](reports/t09_upper_bound.md) · [`t67_qc_t09_upper_bound.md`](reports/t67_qc_t09_upper_bound.md) (**FINAL PASS**).
- **Key Results:** 100% self-contained two-stage exact proof combining `Super-Pin` (single/double-check last-move discovery + 3-state `K`-ray pin automaton + `auto_cov` escape inclusion-exclusion) and `Hybrid-3Table-Pin` ($\sigma$-folded 3-table greedy-knapsack duality coupling 72-state officer deficits and opposing same-file pawn pairs `P_pairs >= r_72`). Tightens **23 consecutive layers (`men = 6..28`)**, cutting the global ceiling from `2.874921e44` to `1.549930e44` per winner (`-46.0879%`; `-70.80%` at `26p`, `-63.08%` at `27p`, `-38.29%` at `28p`). `24,000/24,000` 7-prime CRT integers (`0` mismatches), `0 / 16,906` false rejections across adversarial torture/fuzz/PGN/3–4p mates.

### Pillar 6 — 32-Piece (Zero-Capture) Lower & Upper Bound Breakthrough (`1.56B×` Gap Collapse)
- **Scope:** Full Ordinary FIDE Chess (`Track A`: verified loop-erased, `halfmove_clock <= 148 < 150`; `Track B`: valid in both FIDE and Move Graph).
- **Reports & Audit:** [`t17_32p_bounds.md`](reports/t17_32p_bounds.md) · [`t42_qc_t17.md`](reports/t42_qc_t17.md) (**FINAL PASS**).
- **Key Results:**
  - **Track A (3-Phase Diamond Super-Highway):** `24,051,167,801,644,462,668` new + disjoint `146,167,087,344` `Wing` = **`24,051,167,947,811,550,012`** per winner (`48,102,335,895,623,100,024` combined; **`164,545,715.35×`** increase; exact 20-digit match between Python DP and C++20/GMP counter; `134/134` `U_11` multisets, `228/228` Phase-1 layouts, `<= 289` quiet plies with floating `f7-f6` reset -> `max_hm <= 148 < 150`).
  - **Track B (`track_b_v6`):** Exact 1-ply zero-capture checker/escape/trapped-corner-rook (with diagonal-door fix) engine cuts upper bound from `1.3580e32` to **`14,320,119,883,886,474,086,356,072,489,380`** per winner (`9.4830×` / `-89.45%` cut; `0 / 2,197` false exclusions).
  - **32-Piece Gap:** Collapsed from `9.2906 × 10^20` to **`5.9540 × 10^11`** (`1.5604 × 10^9×`).

### Pillar 7 — Complete Exact `2K + 6P` Checkmate Census (`81,340,116` / Winner)
- **Scope:** Full Ordinary FIDE Chess.
- **Reports & Audit:** [`t15_six_pawn.md`](reports/t15_six_pawn.md) · [`t57_qc_t15.md`](reports/t57_qc_t15.md) (**PASS**).
- **Key Results:** Closed all `38,432,606` previously unresolved positions across all 6 splits (`1v5`: `700,752`; `2v4`: `6,422,912`; `3v3`: `19,535,198`; `4v2`: `28,446,026`; `5v1`: `20,453,670`; `6v0`: `5,781,558` = **`81,340,116`** per winner / **`162,680,232`** combined, `0` unresolved), discovering and proving **4 infinite-depth Rank-7 Dead-Wall (`dw`) unreachable checkmates** in `2v4` where `{b7, c7, f7, g7}` permanently seal all 8 squares of Rank 6 from ply 0. Clean-room verified across `287,860` base games, `16` 15-cap games, `52` PGNs, and `4,880` spliced full games (`0` errors).

### Pillar 8 — Exact 6-Piece Checkmate Census Expansion (`330` Exact Inventories = `746,606,154` / Winner)
- **Scope:** Full Ordinary FIDE Chess (placement-only convention; retained Black castling-right variants separately certified where enumerated).
- **Reports & Audits:** [`t16_six_piece.md`](reports/t16_six_piece.md) ([`t44`](reports/t44_qc_t16.md) PASS) + [`t37_six_piece_kb2.md`](reports/t37_six_piece_kb2.md) ([`t60`](reports/t60_qc_t37.md) **FINAL PASS**).
- **Key Results:**
  - `SA-16` (`154` new disjoint inventories = **`667,446,772`** / winner): completed all `105` `K+{B,R,Q} vs K+3` (`528,171,534`, finishing `175/175` lone-attacker = `529,407,016`) + all `49` pawnless multi-piece Bishop inventories (`139,275,238`, finishing `84/84` pawnless Bishop = `141,625,600`), discovering **2 infinite-depth topological deadlocks** in `Rppp` (`5KRk/5p1p/6p1/8/8/8/8/8 b` & mirror) and **48 depth-5 exclusions** in Bishop+Pawn.
  - `SA-37` (`36` new disjoint `K+P+B+...` inventories = **`62,342,340`** / winner, `0` exclusions beyond depth 5): completed **`120 / 120` Bishop-no-R/Q** (`203,967,940` / winner) and **`260 / 260` minor+pawn-winner** (`220,784,982` / winner).
  - Combined Cold-Audited 6-Piece Lower Bound (`Guard-Proof` `140` + `SA-16` `154` + `SA-37` `36` = **`330`** disjoint exact inventories): **`746,606,154`** per winner (**`1,493,212,308`** combined, **`44.40×`** over `Guard-Proof`).

### Pillar 9 — Retrograde Depth Interval Shattered (`16,349 <= D <= 17,248` & `16,499 <= D_nofile <= 17,249`)
- **Scope:** Full Ordinary FIDE Chess (local backward test of `Retrograde-Depth.md`).
- **Reports & Audits:** [`t10_depth_and_6p.md`](reports/t10_depth_and_6p.md) ([`t26`](reports/t26_qc_t10.md) PASS on LB/UB & `+1`-ply constructive lift to `16,349`) + [`t33_exact_depth.md`](reports/t33_exact_depth.md) ([`t54`](reports/t54_qc_t33.md) **FINAL PASS**).
- **Key Results:**
  - Slashed baseline `[11,530, 17,698]` (gap `6,168`) to **`16,349 <= D <= 17,248`** (gap `899`, `-85.4%`) and **`16,499 <= D_nofile <= 17,249`** (gap `750`, via dual-verified `16,498`-ply witness `sequence_nofile_16498.uci` / `Impossible-History-NoFile-16498.pgn`).
  - Exact sharp values proved: **`D(m <= 5) = 16,349`**, **`D_nofile(m <= 5) = 16,499`**, **`D(h_hom >= 1) = 16,349`** across ALL `m = 3..32`, **`D(m + p_fin >= 12) <= 16,349`**, and `SA-16` `Rppp` deadlocks `L <= 14,697` (`14,698` nofile).
  - Entire open gap narrowed strictly to tail anchors with `6 <= m_Q <= 11`, `m_Q + p_Q <= 11`, `h_Q = 0`, `eff_ep(Q) = None`; closing the `164` `m = 6, p = 0` `K+{R,Q}` inventories (`t49`) immediately drops the upper bound by another `-149`/`-150` plies (`L <= 17,098`).
  - Explicitly cites **Labelle (2015/2020)**, **Murphy VII (2020)**, and **Junyeop Yim (Aug 14, 2026, `arXiv:2608.14762`)** for the `17,697`-ply maximum legal chess game length.

### Pillar 10 — Four-Captures Adversarial Defense Theorem (Both Colors Guaranteed Safe at `>= 29` Men)
- **Scope:** Full Ordinary FIDE Chess (capture-budget safety game: immediate draw on Capture 4).
- **Reports & Audits:** [`t12_audit_3cap.md`](reports/t12_audit_3cap.md) (3-Captures audit) + [`t34_four_captures.md`](reports/t34_four_captures.md) ([`t59`](reports/t59_qc_t34.md) **PASS**).
- **Key Results:** Explicit deterministic 5-move fortress (`1. Nh3, 2. d3, 3. Be3, 4. Nc3, 5. Rg1`, zero White double pawn pushes) certified across all `21` both-color opening branches (**`11,891,086`** lossless DAG states, `0` cycles, `426` handoff seeds) and **`34,625`** closed abstract invariant states (**`71,013,793`** worst-case transitions, `41,047,591` Capture-4 exits, `0` failures). Clean-room verified against `clean_chess.hpp` (`103,785` concrete boards, `5,947,313` moves, `20,520` games, `62` Stockfish 18 d12–14 games, `0` mates).

### Pillar 11 — Full Ordinary FIDE Automatic-Draw Lifts (`31p`/`30p`), Pure-Core Lean 4 Formalization (`226` Theorems), & Clean-Room C++20 Rebuild
- **31-Piece & 30-Piece FIDE Automatic-Draw Lifts:**
  - `t06` ([`t28`](reports/t28_qc_t06.md) PASS) + `t35` ([`t53`](reports/t53_qc_t35.md) **FINAL PASS**): Global 31p worst quiet clock slashed **`46 -> 28`** (`L <= 121`, non-edge `<= 25` / `L <= 124`, tag `00`: `46 -> 19` / `L <= 130`); 5 full-board families (`threeall`, `rook`, `24/36 front`, `4/16 step` `554.7M` states, `36/290 s5` `3.29B` targets) + `12,080/13,879` (`87.04%`) residual witnesses unconditionally closed ($L \le 150$).
  - `t18` ([`t27`](reports/t27_qc_t18.md) FINAL PASS) + `t51` ([`t62`](reports/t62_qc_t51.md) **FINAL PASS**): **`Checkmate-47` `7,556/7,556` (`100%`)**, **Pre-$D$ Target A `6/6` (`100%`)**, **`double + third` `18,600/18,600` (`100%`)**, and `Four-Diagonals` finite certs (`117,566`) unconditionally FIDE-closed ($L \le 150$), including full `8.98B`-state exact BFS across all `36/36` `bc36` boards (`1 + eff <= 63 << 149`, including `tag=12` quiet `O-O-O` and `a3=1` `B1`), plus exhaustive `T` bulk upgrades (`qq/full` `10.08B`, `wave4/late/valid` `8/8` tags `1.39B`, `wide` `59.1M`, `closing` `1,384`).
- **Pure-Core Lean 4 Formalization (`lean-checkmate/`):**
  - Waves 1–3 ([`lean4_formalization.md`](reports/lean4_formalization.md), [`t36_lean4_wave2.md`](reports/t36_lean4_wave2.md), [`t50_lean4_wave3.md`](reports/t50_lean4_wave3.md); cold-audited [`t56_qc_lean3.md`](reports/t56_qc_lean3.md) **FINAL PASS**): **11 pure Lean 4.37.1 library modules (`10,532` lines, zero Mathlib)**, **226 audited theorems** in `Checkmate/AxiomCheck.lean` (`29` completely axiom-free, remaining `197` strictly subsets of `{propext, Classical.choice, Quot.sound}`), **0 `sorry`, 0 `admit`, 0 custom axioms, 0 `native_decide`**. Covers symmetry/involution accounting, FIDE 75-move/5-fold splicing & loop erasure, single-file `172/344` geometry, tree-certificate soundness, half-clock diameter lemmas, no-castling well-founded descent & path-level castling necessity, retrograde depth bounds, abstract-interpretation invariant defense (`3-Cap` & `4-Cap`), and the exact 54-shape 30p/13p partition.
- **Clean-Room C++20 Engine & Inherited-Table Rebuild (`clean-room/`):**
  - [`t20_cleanroom_qc.md`](reports/t20_cleanroom_qc.md) (**PASS**): Built zero-dependency single-header `clean_chess.hpp` (`627,940,761` perft nodes, `89/89` calibration checks, `3,274,058` assertions, `16/16` SHA-256 bit-exact rebuilds of inherited opening tables from `startpos`, and `290/290` `Checkmate-47` groups = `39,912,246,850` targets).
- **Supporting Audits & Negative Results:**
  - [`t05_vampire_hunt.md`](reports/t05_vampire_hunt.md): Adversarial hunt for placement-only checkmate vampires found `0` counterexamples and proved 5 structural no-go obstructions.
  - [`t11_audit_pairing.md`](reports/t11_audit_pairing.md): Cold audit of the upstream pairing chain (`pairs/proof.py`, `model4/newseeds.py`, `reduction.md`).
  - [`prior_art.md`](reports/prior_art.md): Full literature, OEIS, arXiv, and AI-math-repo freshness check through Dec 25, 2026 (`0` overlap on placement-only checkmate pairing, 4–6p censuses, global bounds, and bounded-capture defense; explicit prior-art credit to Yim 2026 / Labelle / Murphy on `17,697`).

---

## 12. Complete Cold Adversarial Audit Verdict Ledger (`t20..t67`)

| Audit Track | Audited Target | Final Verdict | Clean-Room Highlights |
|---|---|---|---|
| [`t20`](reports/t20_cleanroom_qc.md) | Baseline archive (`Open Problem #5`) | **PASS** | `627.9M` perft, `3.27M` assertions, `16/16` SHA-256 exact rebuilds |
| [`t21`](reports/t21_qc_t03.md) | `t03` (30p/13p pre-$D$ home) | **PASS** (R2) | All Subcase 1b `turn=0` seeds patched & verified |
| [`t22`](reports/t22_qc_t19.md) | `t19` (`W_0(n)=B_0(n)` all `n`) | **PASS** (R2) | `1.032B` targets reproduced; Thm 3 `3+3` shapes patched |
| [`t23`](reports/t23_qc_t04.md) | `t04` (30p/13p post-$D$ home) | **FINAL PASS** (R2) | `43,428` branches + `178` retrograde proofs verified in `clean_chess.hpp` |
| [`t24`](reports/t24_qc_t07.md) | `t07` (30p 14–16p architecture) | **PASS** (R2) | `s5/plus.cpp:56` domain bug patched & re-verified |
| [`t26`](reports/t26_qc_t10.md) | `t10` (`D` bounds & `6v0`) | **PASS** *(+1 LB)* | `D <= 17,248` PASS; disproved `16,348` sharp via `16,348`-ply witness (`D >= 16,349`) |
| [`t27`](reports/t27_qc_t18.md) | `t18` (30p FIDE lift) | **FINAL PASS** (R2) | `12,812/12,812` TRUE-`KQkq` games in `clean_chess.hpp`; all 5 R1 blockers resolved |
| [`t28`](reports/t28_qc_t06.md) | `t06` (32p/31p FIDE lift) | **PASS** (R2) | All 9 R1 defects cleared & re-verified |
| [`t39`](reports/t39_qc_t02.md) | `t02` (13p `{e,f,g,h}` interr.) | **FINAL PASS** (R2) | `2,032/2,032` branches + Suffix/Global Loop-Erasure locked |
| [`t40`](reports/t40_qc_t01.md) | `t01` (13p `{a,b,c,d}` interr.) | **PASS** | `2,159/2,159` branches + `9,119` raw games verified |
| [`t41`](reports/t41_qc_t32.md) | `t32` (`III-preD` 14–16p) | **PASS** | `0` residuals on `retake`, `O×P`, `O×N`, `unres B`, `44` Upper `PxN` |
| [`t42`](reports/t42_qc_t17.md) | `t17` (32p Lower & Upper) | **FINAL PASS** (R2) | Track A 20-digit exact; Track B `v6` diagonal-door fix verified (`0/2,197` false excl.) |
| [`t43`](reports/t43_qc_t29.md) | `t29` (30p 16p 8-intact) | **PASS** | `47.56B` states + `67,386` FIDE games verified |
| [`t44`](reports/t44_qc_t16.md) | `t16` (6p `154` invs) | **PASS** | `667,446,772` exact, 2 `Rppp` inf-depth deadlocks & 48 `fail5` verified |
| [`t45`](reports/t45_qc_t31.md) | `t31` (`13,467` 30p interr.) | **PASS** | `49,677` full game replays, `13,181/13,467` closed (`286` exact residuals) |
| [`t52`](reports/t52_qc_t08.md) | `t08` (Global Lower `55.44×`) | **FINAL PASS** (R2) | `5,360` 4-box + `11,107` Step-2 + `7,702` Step-2.5 + `200/200` PGNs in `clean_chess.hpp` |
| [`t53`](reports/t53_qc_t35.md) | `t35` (31p FIDE closer) | **FINAL PASS** (R2) | `0`-byte diffs on 4/4 patched C++ verifiers; all 6 R1 findings cleared |
| [`t54`](reports/t54_qc_t33.md) | `t33` (Exact Retrograde Depth) | **FINAL PASS** (R2) | `16,498`-ply witness dual-verified; all 4 R1 Gate-2/verifier defects patched |
| [`t55`](reports/t55_qc_t38.md) | `t38` Stage 2 (`29p/8p` domino) | **PASS** | `22,818` full games + `930` proof trees in `clean_chess.hpp` |
| [`t56`](reports/t56_qc_lean3.md) | `t50` (Lean 4 Waves 1–3) | **FINAL PASS** (R2) | `27/27` Lake jobs, `226/226` axiom checks, `0` forbidden tokens, 5/5 Gate-2 fixes |
| [`t57`](reports/t57_qc_t15.md) | `t15` (`2K + 6P` exact census) | **PASS** | `287,860` base + `4,880` spliced games + `4` `dw` barriers in `clean_chess.hpp` |
| [`t58`](reports/t58_qc_t30.md) | `t30` (30p Branch I universal) | **FINAL PASS** (R2) | All `14,609/14,609` `B*2 O-O` moves clean-room verified |
| [`t59`](reports/t59_qc_t34.md) | `t34` (Four-Captures defense) | **PASS** | `11.89M` L1 + `34,625` L2 states (`71.0M` trans.) + `103,785` concrete boards |
| [`t60`](reports/t60_qc_t37.md) | `t37` (6p `K+P+B+...` `36` invs) | **FINAL PASS** (R2) | `62,342,340` exact; `PPBr`/`PNBr`/`PBBr` retained-rights Option A remediation verified |
| [`t61`](reports/t61_qc_t25.md) | `t25` (32p FIDE closer) | **PAUSED (R4)** | R1–R3 caught Stage-1 bugs; R4 patched & paused (see §13) |
| [`t62`](reports/t62_qc_t51.md) | `t51` (30p FIDE closer) | **FINAL PASS** (R2) | `bc36` `tag=12 O-O-O` + `a3=1 B1` + `second.cpp` all clean-room verified (`0` mismatches) |
| [`t63`](reports/t63_qc_t48.md) | `t48` (30p 14–16p closer) | **FINAL PASS** (R2) | `44/44 SHA256SUMS`, `51,477` FIDE games, `0..14p = 0`, `s_iiipred_qb_home` handed to `t64` |
| [`t65`](reports/t65_qc_t64.md) | `t64` (30p total closure) | **PASS** | `572,900/572,900` full `generate_legal_moves()` replays; `0` `CX6`; `W(30)=B(30)` closed |
| [`t66`](reports/t66_qc_t38_stage3.md) | `t38` Stage 3 (Grand Domino) | **FINAL PASS** | `1,153,083` Cap-3 exits + `976` dual-engine replays of `122/122` certs |
| [`t67`](reports/t67_qc_t09_upper_bound.md) | `t09` (Global Upper `-46.09%`) | **FINAL PASS** (R2) | `0/16,906` false excl., `24,000/24,000` CRT, $\sigma$-folding Gate-2 lock |

---

## 13. Paused In-Progress Checkpoints (Strictly Segregated from Signed-Off Totals)

1. **`t25_fide32_diam` (`SA-25`, 32-Piece Unconditional FIDE Quiet-Diameter Closer):**
   - Full checkpoint: [`tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md`](tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md).
   - Round-4 surgical fixes (`R3-1`, `R3-2`, `eval_exit`) are compiled and passed on `exact_ah5_complete` (`OK=70/70`, `CSO=8/8`, `tot_unr=0`, `WORST GRAND=89 <= 149`). Pending on resume: run `exact_stage13_14_airtight all` (~35s), run full `verify_t25_all.py` (~165s), update `reports/t25_fide32_diam.md`, and complete `SA-61` Round-4 sign-off.
2. **`t49_six_piece_rq` (`SA-49`, 6-Piece Pawnless `K+{R,Q}` Exact Census):**
   - Full checkpoint: [`tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md`](tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md), [`six_piece_rq_exact_157_checkpoint.csv`](tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv), [`pawnless_fail5_fens_checkpoint.tsv`](tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv).
   - Paused cleanly at **`157 / 164` (`95.7%`) exact inventories = `31,568,230,384` per winner** (`63,136,460,768` both colors, `0` unresolved), completing `100%` of `w = 2` (`70/70`), `100%` of `w = 3` (`64/64`), and `100%` of pawnless Rook-only (`64/64`), discovering **16 dual-verified pawnless depth-5 exclusions** (`NNQQ`: 4, `NBQQ`: 12) and **22 odd castling-forced inventories**.
   - Pending on resume (~35–45 min): close final `7` `A2` Queen inventories (`NQQQ, NRRQ, BQQQ, NBRQ, BRRQ, NRQQ, BRQQ`), dual-verify all new depth-5 exclusions, write `reports/t49_six_piece_rq.md`, and complete cold adversarial audit before merging into `data/Updated-Supply-Bounds-Master.csv`.
