# Master Executive Technical Report — Counting Checkmates in Chess

**Date:** December 25–26, 2026  
**Repository:** `jconorgrogan/checkmate-research`  
**Verification Standard:** Every pillar listed in Sections 1–16 below passed independent cold adversarial red-team auditing (Gates 1–4: no smuggled premises, exact prose-to-theorem lock, clean-room C++20 `clean_chess.hpp` & no-`-O` `python-chess==2.0.0` verification, and explicit Move-Graph vs. Ordinary-FIDE scope separation). Two paused earlier compute tracks (`t25` and `t49`) are strictly segregated in Section 18 and excluded from all verified totals.

> **Companion Synthesis:** See **[UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)** for the dedicated end-to-end presentation of the **All-of-Chess `W = B` Cage-Exit Cutset + Full-FIDE No-Castling Tie + Stage-4 Domino + Chess960 + Lean 4 Wave-4** campaign (`P1–P6`, `M8`, `Q1–Q5`, `SA-56`, `R2`).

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

## Part I — Universal `W = B` Campaign (Cold-Audited `FINAL PASS`, Sections 1–5)

### Pillar 1 — All-of-Chess Cage-Exit Cutset Proof (`P1`, `P2`, `P3`, `P6` + `SA-19`)
- **Dedicated Synthesis:** **[UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)**.
- **Scope & Strict Gate-4 Split:** Legal chess move graph (`n = 2..32, p = 0..16`, castling/promotion/EP enforced, automatic draws omitted). Combines **`[T]`** Lean 4 Cutset Spine (`P6` / `SA-56` FINAL PASS: `CageExitCutset.lean`), **`[T]`** Extended Parity-Locked Cage (`P1` / `Q1` FINAL PASS: `2,064` outer-pawn configs + `G3-Seal`, **`22,520,604`** legal edges, `0` internal checkmates, `0` re-entries, exact **`30`**-bucket exit contract, all `4` zig-zag underpromotion gates closed at rank 4), **`[T]`/`[T[int]]`** Non-Starved Exit Splicing (`P2` / `Q2` FINAL PASS: **`30 / 30`** Non-Starved + **`11 / 30`** unconditional even when starved, `68/68` C++20 + `43/43` Python pairs, `251/251` congestion BFS, `0` warnings `-Werror`), and **`[T]`/`[C]` + `[T[int]]`** Starved Door-6 & 7-Axis Formal Lifting (`P3` / `Q3` FINAL PASS: **`26,434`** primary pairs [`26,770` incl. `336` `v_{starve-X5b}`], **`357,168`** exact `P1` Part-1C configs proving `0` mutual 2-Black-knight traps, **`240,640`** Guard-G2-clean pocket states with `0` mates, **`132/132`** `BQ=0/BK=0` Reg-II = **`2,392`** exits incl. `16/16` `X8a`, `2,452/2,452` Python dual-verified `Q3` pairs, + 7-Axis Formal Lifting Theorem 4.1). Explicitly marks full simultaneous multi-parameter Cartesian cross-product table enumeration as **`[O]`**.

### Pillar 2 — Full-FIDE No-Castling Universal Tie (`M8` / `R2` `FINAL PASS`, 5 Rounds)
- **Scope:** **Full Official FIDE Chess** (75-move quiet clock with checkmate precedence on ply 150, 5-fold repetition, dead positions).
- **Reports & Audit:** [`m08_fide_draws_parity.md`](reports/math_pincer/m08_fide_draws_parity.md) · [`r02_referee_m08_m02_m10.md`](reports/math_pincer/r02_referee_m08_m02_m10.md) (**FINAL PASS** after 5 rounds of pure hand-refereeing) + Lean 4 [`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean) (`P6` / `SA-56` FINAL PASS).
- **Key Results:** Proves **`W_0^{FIDE}(n, p) = B_0^{FIDE}(n, p)` for all `n = 2..32, p = 0..16`** (`<= 105 << 149` quiet plies via Early Prefix+Epoch Replacement), complete **$k$-fold repetition vacuity** for all $k \ge 2$ across all chess worlds (`[T]` in Lean 4), exact $\tau$-symmetry of post-reset ply-150 precedence (`[T]` in Lean 4), and 5 necessary conditions pinning any hypothetical castling-allowed FIDE-only vampire to the `[143, 150]` congestion window.

### Pillar 3 — Stage-4 Castling-Allowed Domino Closure (`P5` / `Q5` `FINAL PASS`)
- **Scope:** Legal Move Graph (all newly built Stage-4 startpos proof games additionally verified FIDE draw-free, `max_hm = 54`, `0` draws).
- **Reports & Audit:** [`p5_domino_stage4.md`](reports/universal_wb/p5_domino_stage4.md) · [`qc_p5_domino_stage4.md`](reports/universal_wb/qc_p5_domino_stage4.md) (**FINAL PASS**).
- **Key Results:** Eliminated **100.000% of all remaining `nb = 5` Capture-3 exits** (`25,802` raw / `19,227` unique post-$D$ + `5,840` pre-$D$ frame-captures spanning `54,870,758` concrete 29p states + `3,282` retrograde-impossible + `89,098` audited Depth-1 `C4` captures), closing **5 MORE full castling-allowed layers unconditionally (`[T]`)**: **`W(29, 11) = B(29, 11)`** (Pure Depth 0!), **`W(28, 6..7) = B(28, 6..7)`**, and **`W(27, 2..3) = B(27, 2..3)`**. Verified by **`158,176 / 158,176`** independent dual-engine replays (`79,088` C++20 `clean_chess.hpp` + `79,088` `python-chess 2.0.0`), `26/26 SHA256SUMS`, `9/9` `-DNDEBUG` rejections.

### Pillar 4 — Complete `960 / 960` Chess960 Phase Map & Standard-Chess Red-Team Hunt (`P4` / `Q4` `FINAL PASS`)
- **Scope:** Legal Move Graph (`960/960` Chess960 & standard chess `#518`).
- **Reports & Audit:** [`p4_vampire_and_960.md`](reports/universal_wb/p4_vampire_and_960.md) · [`qc_p4_vampire_and_960.md`](reports/universal_wb/qc_p4_vampire_and_960.md) (**FINAL PASS**).
- **Key Results:**
  - Exact `960/960` partition: **`108` Class S** (universal tie via 13-ply $S_0 \to S_0'$), **`394` Class V** (bipartite `{K,Q,k,q}` checkmate vampires, of which **`58 / 960` = `6.04%`** unconditionally break pointwise mirror pairing $\neg\mathcal{E}_3$ even at `cr = ∅`, shortest 5 plies in `#65 BNNBRKQR` — strictly distinguishing $\neg\mathcal{E}_3$ from $W_0 \neq B_0$), and **`458` Class I** (immune; **`#518 RNBQKBNR` lies strictly in Class I**); `899/899` dual-engine witnesses PASS.
  - Standard chess `#518`: **`1,040 / 1,040`** distinct adversarial `cr != 0` choke-point checkmates defeated across all `22 / 22` seeds and all `15 / 15` castling masks (`0` vampires), plus Proposition 1.1 (`[T]`: `O-O#`/`O-O-O#` impossible with `cr != 0`).

### Pillar 5 — Pure-Core Lean 4 Formalization (Waves 1–4 Complete, `292` Declarations, `0 sorry`)
- **Scope:** Pure Lean 4.37.1 core (`Lake 5.0.0`, zero Mathlib or external dependencies).
- **Reports & Audits:** [`lean4_formalization.md`](reports/lean4_formalization.md), [`t36_lean4_wave2.md`](reports/t36_lean4_wave2.md), [`t50_lean4_wave3.md`](reports/t50_lean4_wave3.md) ([`t56_qc_lean3.md`](reports/t56_qc_lean3.md) FINAL PASS), and **[`p6_lean4_wave4.md`](reports/universal_wb/p6_lean4_wave4.md)** ([`qc_p6_lean4_wave4.md`](reports/universal_wb/qc_p6_lean4_wave4.md) **FINAL PASS**).
- **Key Metrics:** **`15` `.lean` files (`13,655` lines)**, **`292` audited declarations** (`226` Waves 1–3 + `66` Wave 4: `CageExitCutset.lean` `1,777` lines + `FideEpochVacuity.lean` `1,274` lines), `31/31` Lake jobs, **`0` errors, `0` warnings, `0` `sorry`, `0` custom axioms, `0` `native_decide`** (`46` completely axiom-free, `105` `Classical.choice`-free; full log at [`lean4_axioms_wave4.txt`](reports/universal_wb/lean4_axioms_wave4.txt)).

---

## Part II — Foundational Breakthrough Pillars (Cold-Audited `FINAL PASS`, Sections 6–16)

### Pillar 6 — Total 30-Piece Checkmate Equality Across ALL Pawn Counts (`W(30, p) = B(30, p)` for `p = 0..16`, `W(30) = B(30)`)
- **Scope:** Legal Move Graph (`0` residual layouts across all `p = 0..16`).
- **Reports & Audits (`100% PASS` / `FINAL PASS`):** [`t01`/`t40`](reports/t40_qc_t01.md), [`t02`/`t39`](reports/t39_qc_t02.md), [`t03`/`t21`](reports/t21_qc_t03.md), [`t04`/`t23`](reports/t23_qc_t04.md), [`t07`/`t24`](reports/t24_qc_t07.md), [`t29`/`t43`](reports/t43_qc_t29.md), [`t30`/`t58`](reports/t58_qc_t30.md), [`t31`/`t45`](reports/t45_qc_t31.md), [`t32`/`t41`](reports/t41_qc_t32.md), [`t48`/`t63`](reports/t63_qc_t48.md), [`t64`/`t65`](reports/t65_qc_t64.md).
- **Highlights:** Closed `13p` (`54` shapes / `1,498,590,000` layouts -> `0`), `16p` 8-intact (`2.56B` -> `0`, `47.56B` states), Universal Branch I (`t30`: `4.89B` locked + `14,609/14,609` `B*2 O-O`), `t48` (`0..14p = 0` globally), and `t64`'s final `Q/B + C` pre-$D$ corner-unlock gap (`572,900/572,900` full `generate_legal_moves()` replays, closing `12,757,500,000` `s_iiipred_qb_home` layouts -> `0`).

### Pillar 7 — Universal No-Castling Checkmate Pairing (`W_0(n, p) = B_0(n, p)` for ALL `2 <= n <= 32`) & Sharp `4p` `O-O#` Obstruction
- **Scope:** Theorem 1 in Legal Move Graph; Theorem 2 (`4p` & `6p` forced-`O-O#`) in Full Ordinary FIDE Chess.
- **Reports & Audit:** [`t19_pairing_29p.md`](reports/t19_pairing_29p.md) · [`t22_qc_t19.md`](reports/t22_qc_t19.md) (**PASS**).
- **Highlights:** Well-founded `(queens, free knights)` descent terminating at `Q+Q+C+C` (`1,032,428,620` target states, `0` misses); Global Castling-Necessity Theorem; sharp 4-piece 0-pawn forced-`O-O#` mate `8/8/8/8/8/8/5R2/k4RK1 b - -` (`71`/`74`-ply FIDE twins, `0` non-castling retractions).

### Pillar 8 — Stage-3 Grand Domino Cascade (`W(29, 0..10)=B`, `W(28, 0..5)=B`, `W(27, 0..1)=B`)
- **Scope:** Legal Move Graph (foundation for Stage 4 `P5` above).
- **Reports & Audits:** [`t38_domino_29_27.md`](reports/t38_domino_29_27.md) ([`t55`](reports/t55_qc_t38.md) PASS) + [`t38_stage3_domino.md`](reports/t38_stage3_domino.md) ([`t66`](reports/t66_qc_t38_stage3.md) **FINAL PASS**).
- **Highlights:** Exhaustive audit of `1,153,083` 30p -> 29p Capture-3 exits (`0` exits with `nb <= 4`), Depth-0 closure of all `122/122` `(5,10)` exits (`976` dual-engine replays), slashing `29p/11p` to `48,600,000`, `28p/6p` to `50,625`, and `27p/2p` to `105` (all subsequently closed to `0` in Stage 4 `P5`!).

### Pillar 9 — Global Checkmate Lower Bound World Record (`55.44×` Boost)
- **Scope:** Full Ordinary FIDE Chess.
- **Reports & Audit:** [`t08_lower_bound.md`](reports/t08_lower_bound.md) · [`t52_qc_t08.md`](reports/t52_qc_t08.md) (**FINAL PASS**).
- **Highlights:** Strictly injective zero-pawn `A56` families at `28p` (`273,128,683,898,530,475,924,147,297,674,670`), `27p` (`25,665,721,492,124,440,113,066,566,508,610`), and `26p` (`1,996,976,793,445,546,329,578,573,947,538`) per winner; exact 33-digit match across 3 counters; `5,360` isolated 4-box superset cases + `11,107` Step-2 + `7,702` Step-2.5 + `200/200` PGN replays (`max_hm = 128 < 150`, `max_rep = 1`).

### Pillar 10 — Global Checkmate Upper Bound World Record (`-46.09%` / `1.855×` Tightening)
- **Scope:** Full Ordinary FIDE Chess & Legal Move Graph.
- **Reports & Audit:** [`t09_upper_bound.md`](reports/t09_upper_bound.md) · [`t67_qc_t09_upper_bound.md`](reports/t67_qc_t09_upper_bound.md) (**FINAL PASS**).
- **Highlights:** Self-contained `Super-Pin` + `Hybrid-3Table-Pin` ($\sigma$-folded 3-table greedy-knapsack duality) improving `23` consecutive layers (`men = 6..28`), cutting global UB from `2.874921e44` to `1.549930e44` per winner (`-46.0879%`); `24,000/24,000` 7-prime CRT integers (`0` mismatches), `0 / 16,906` false rejections.

### Pillar 11 — 32-Piece Lower & Upper Bound Breakthrough (`1.56B×` Gap Collapse)
- **Scope:** Full Ordinary FIDE Chess (`Track B` valid in both FIDE & Move Graph).
- **Reports & Audit:** [`t17_32p_bounds.md`](reports/t17_32p_bounds.md) · [`t42_qc_t17.md`](reports/t42_qc_t17.md) (**FINAL PASS**).
- **Highlights:** Track A raises 32p LB `164,545,715.35×` (`146,167,087,344 -> 24,051,167,947,811,550,012`/winner, `max_hm <= 148 < 150`); Track B (`track_b_v6`) cuts 32p UB `9.4830×` (`1.3580e32 -> 14,320,119,883,886,474,086,356,072,489,380`/winner, `0/2,197` false exclusions); 32p gap collapsed `1.5604 × 10^9×`.

### Pillar 12 — Complete Exact `2K + 6P` Checkmate Census (`81,340,116` / Winner)
- **Scope:** Full Ordinary FIDE Chess.
- **Reports & Audit:** [`t15_six_pawn.md`](reports/t15_six_pawn.md) · [`t57_qc_t15.md`](reports/t57_qc_t15.md) (**PASS**).
- **Highlights:** Closed all `38,432,606` previously unresolved positions (`81,340,116` / winner, `162,680,232` combined, `0` unresolved), discovering **4 infinite-depth Rank-7 Dead-Wall (`dw`)** unreachable checkmates in `2v4`; `287,860` base + `4,880` spliced games verified in `clean_chess.hpp`.

### Pillar 13 — Exact 6-Piece Checkmate Census Expansion (`330` Exact Inventories = `746,606,154` / Winner)
- **Scope:** Full Ordinary FIDE Chess (placement-only).
- **Reports & Audits:** [`t16_six_piece.md`](reports/t16_six_piece.md) ([`t44`](reports/t44_qc_t16.md) PASS) + [`t37_six_piece_kb2.md`](reports/t37_six_piece_kb2.md) ([`t60`](reports/t60_qc_t37.md) **FINAL PASS**).
- **Highlights:** `SA-16` (`154` invs = `667,446,772`/winner, finishing `175/175` lone-attacker = `529,407,016` + 2 inf-depth `Rppp` deadlocks + 48 depth-5 exclusions) + `SA-37` (`36` `K+P+B+...` invs = `62,342,340`/winner, finishing `120/120` Bishop-no-R/Q = `203,967,940` and `260/260` minor+pawn = `220,784,982`) + `Guard-Proof` (`140` invs) = **`746,606,154`** / winner (**`1,493,212,308`** combined, `44.40×`).

### Pillar 14 — Retrograde Depth Interval Shattered (`16,349 <= D <= 17,248` & `16,499 <= D_nofile <= 17,249`)
- **Scope:** Full Ordinary FIDE Chess.
- **Reports & Audits:** [`t10_depth_and_6p.md`](reports/t10_depth_and_6p.md) ([`t26`](reports/t26_qc_t10.md) PASS + `+1` LB lift) + [`t33_exact_depth.md`](reports/t33_exact_depth.md) ([`t54`](reports/t54_qc_t33.md) **FINAL PASS**).
- **Highlights:** Cut `[11,530, 17,698]` gap by `-85.4%` to `[16,349, 17,248]` (and `[16,499, 17,249]` without file condition via literal `16,498`-ply witness); exact sharp `D(m<=5)=16,349`, `D_nofile(m<=5)=16,499`, `D(h_hom>=1)=16,349` across all `m=3..32`; explicitly cites Labelle (2015/2020), Murphy VII (2020), and **Junyeop Yim (Aug 14, 2026, `arXiv:2608.14762`)**.

### Pillar 15 — Four-Captures Adversarial Defense Theorem (Both Colors Safe at `>= 29` Men)
- **Scope:** Full Ordinary FIDE Chess (capture-budget safety game).
- **Reports & Audits:** [`t12_audit_3cap.md`](reports/t12_audit_3cap.md) + [`t34_four_captures.md`](reports/t34_four_captures.md) ([`t59`](reports/t59_qc_t34.md) **PASS**).
- **Highlights:** Deterministic 5-move fortress (`1. Nh3, 2. d3, 3. Be3, 4. Nc3, 5. Rg1`): `11,891,086` Layer-1 DAG states + `34,625` closed Layer-2 states (`71,013,793` transitions, `0` failures; `103,785` concrete boards + `62` Stockfish 18 games).

### Pillar 16 — Full FIDE Automatic-Draw Lifts (`31p`/`30p`) & Clean-Room C++20 Rebuild
- **31p & 30p FIDE Lifts:** [`t06`/`t28`](reports/t28_qc_t06.md) + [`t35`/`t53`](reports/t53_qc_t35.md) (**FINAL PASS**: 31p global clock `46 -> 28`, tag `00` `46 -> 19`, 5 full families + `12,080/13,879` witnesses unconditionally $L \le 150$) and [`t18`/`t27`](reports/t27_qc_t18.md) + [`t51`/`t62`](reports/t62_qc_t51.md) (**FINAL PASS**: 30p `C47` `7,556/7,556`, Pre-$D$ Target A `6/6`, `double+third` `18,600/18,600` $L \le 150$; `bc36` `8.98B`-state BFS `1+eff <= 63 << 149`).
- **Clean-Room Engine (`clean-room/`):** [`t20_cleanroom_qc.md`](reports/t20_cleanroom_qc.md) (**PASS**: zero-dependency `clean_chess.hpp`, `627,940,761` perft nodes, `3,274,058` assertions, `16/16` SHA-256 bit-exact rebuilds, `39,912,246,850` targets).
- **Supporting Corpus:** [`t05_vampire_hunt.md`](reports/t05_vampire_hunt.md), [`t11_audit_pairing.md`](reports/t11_audit_pairing.md), [`prior_art.md`](reports/prior_art.md), plus all 10 pure-math papers (`M1–M10`) and 4 referee reports (`R1–R4`) in [`reports/math_pincer/`](reports/math_pincer/).

---

## 17. Complete Cold Adversarial Audit Verdict Ledger

### Wave 4 / Universal `W = B` Campaign (`Q1–Q5`, `SA-56`, `R1–R4`)
| Audit | Target | Final Verdict | Clean-Room / Referee Highlights |
|---|---|---|---|
| [`qc_p1`](reports/universal_wb/qc_p1_extended_cage.md) | `P1` (Extended Cage `C_ext`) | **FINAL PASS** (R2) | `22.52M` edges, `0` internal mates, `0` re-entries, exact `30` buckets |
| [`qc_p2`](reports/universal_wb/qc_p2_exit_splicing.md) | `P2` (Non-Starved Splicing) | **FINAL PASS** (R3) | `30/30` Non-Starved + `11/30` starved, `68` C++20 + `43` Py pairs, `0` `-Werror` warnings |
| [`qc_p3`](reports/universal_wb/qc_p3_starved_door6.md) | `P3` (Starved Door-6 & Lifting) | **FINAL PASS** (R3) | `26,434` primary pairs, `357,168` Part-1C `0` mutual traps, `240,640` sweep `0` mates, `132` Reg-II (`2,392` exits) |
| [`qc_p4`](reports/universal_wb/qc_p4_vampire_and_960.md) | `P4` (`#518` Hunt & `960/960`) | **FINAL PASS** (R2) | `1,040/1,040` defeats (`22/22` seeds, `15/15` CR), `960/960` (`108/394/458`, `58` $\neg\mathcal{E}_3$), `899/899` witnesses |
| [`qc_p5`](reports/universal_wb/qc_p5_domino_stage4.md) | `P5` (Stage-4 Domino) | **FINAL PASS** | 5 new layers (`29p/11p`, `28p/6..7p`, `27p/2..3p`), `158,176` replays, `26/26 SHA256SUMS` |
| [`qc_p6`](reports/universal_wb/qc_p6_lean4_wave4.md) | `P6` (Lean 4 Wave 4) | **FINAL PASS** (R2) | `15` files (`13,655` lines), `292/292` axiom checks, `31/31` Lake jobs, `0` forbidden tokens |
| [`r02`](reports/math_pincer/r02_referee_m08_m02_m10.md) | `M8` (`W_0^{FIDE}=B_0^{FIDE}`), `M2`, `M10` | **FINAL PASS (`M8` R5)** | 5-round pure-math referee certification of `M8` (`<= 105 << 149` plies) & `k`-fold vacuity |
| [`r01`](reports/math_pincer/r01_referee_m09_m04_m03.md), [`r03`](reports/math_pincer/r03_referee_m06_m05_m07.md), [`r04`](reports/math_pincer/r04_referee_m01.md) | `M1, M3–M7, M9` | **Complete Referees** | Surfaced `P_kill`, `noCastlingUsed` sink, & `RKNNBBQR` — all resolved in `P1–P6` |

### Waves 1–3 (`t20..t67`)
| Audit Track | Audited Target | Final Verdict | Clean-Room Highlights |
|---|---|---|---|
| [`t20`](reports/t20_cleanroom_qc.md) | Baseline archive (`Open Problem #5`) | **PASS** | `627.9M` perft, `3.27M` assertions, `16/16` SHA-256 exact rebuilds |
| [`t21`](reports/t21_qc_t03.md) · [`t23`](reports/t23_qc_t04.md) · [`t39`](reports/t39_qc_t02.md) · [`t40`](reports/t40_qc_t01.md) | `t01–t04` (`30p/13p` closure) | **PASS / FINAL PASS** | `4,191` interruptions + pre/post-$D$ home (`43,428`) -> `0` residuals |
| [`t22`](reports/t22_qc_t19.md) | `t19` (`W_0(n)=B_0(n)` all `n`) | **PASS** (R2) | `1.032B` targets reproduced; sharp `4p` `O-O#` verified |
| [`t24`](reports/t24_qc_t07.md) · [`t41`](reports/t41_qc_t32.md) · [`t43`](reports/t43_qc_t29.md) · [`t45`](reports/t45_qc_t31.md) · [`t58`](reports/t58_qc_t30.md) · [`t63`](reports/t63_qc_t48.md) · [`t65`](reports/t65_qc_t64.md) | `t07, t29–t32, t48, t64` (`W(30)=B(30)`) | **100% PASS / FINAL PASS** | All 30-piece branches (`0..16p`) closed to `0` residuals; `572,900/572,900` unlock replays |
| [`t26`](reports/t26_qc_t10.md) · [`t54`](reports/t54_qc_t33.md) | `t10, t33` (Retrograde Depth `D`) | **FINAL PASS** (R2) | `16,349 <= D <= 17,248`, `16,499 <= D_nofile <= 17,249` dual-verified |
| [`t27`](reports/t27_qc_t18.md) · [`t28`](reports/t28_qc_t06.md) · [`t53`](reports/t53_qc_t35.md) · [`t62`](reports/t62_qc_t51.md) | `t06, t18, t35, t51` (`31p`/`30p` FIDE lifts) | **FINAL PASS** (R2) | 31p `<= 28`, tag `00 <= 19`; 30p `C47` `7,556/7,556`, Target A `6/6`, `double+third` `18,600/18,600` |
| [`t42`](reports/t42_qc_t17.md) | `t17` (32p Lower & Upper) | **FINAL PASS** (R2) | Track A `164.5M×`, Track B `v6` `-89.45%` (`0/2,197` false excl.) |
| [`t44`](reports/t44_qc_t16.md) · [`t57`](reports/t57_qc_t15.md) · [`t60`](reports/t60_qc_t37.md) | `t15, t16, t37` (Exact `2K+6P` & 6p Censuses) | **PASS / FINAL PASS** | `2K+6P = 81,340,116`; 6p `330` invs = `746,606,154` / winner |
| [`t52`](reports/t52_qc_t08.md) · [`t67`](reports/t67_qc_t09_upper_bound.md) | `t08` (Global LB) & `t09` (Global UB) | **FINAL PASS** (R2) | `55.44×` LB + `-46.09%` UB (`24,000/24,000` CRT, `0/16,906` false excl.) |
| [`t55`](reports/t55_qc_t38.md) · [`t66`](reports/t66_qc_t38_stage3.md) | `t38` Stages 2 & 3 (Domino) | **FINAL PASS** | `1,153,083` Cap-3 exits + `976` dual-engine replays |
| [`t56`](reports/t56_qc_lean3.md) | `t50` (Lean 4 Waves 1–3) | **FINAL PASS** (R2) | `226/226` audited theorems, `0` forbidden tokens *(extended to `292` in Wave 4)* |
| [`t59`](reports/t59_qc_t34.md) | `t34` (Four-Captures defense) | **PASS** | `11.89M` L1 + `34,625` L2 states (`71.0M` trans.) |
| [`t61`](reports/t61_qc_t25.md) | `t25` (32p FIDE closer) | **PAUSED (R4)** | R4 patched & paused cleanly (see §18) |

---

## 18. Paused In-Progress Checkpoints (Strictly Segregated from Signed-Off Totals)

1. **`t25_fide32_diam` (`SA-25`, 32-Piece Unconditional FIDE Quiet-Diameter Closer):** [`tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md`](tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md). Round-4 fixes compiled & passed on `exact_ah5_complete` (`70/70`, `CSO 8/8`, `tot_unr = 0`). Pending on resume (~4 min): `exact_stage13_14_airtight all`, `verify_t25_all.py`, report sync, and `SA-61` Round-4 sign-off.
2. **`t49_six_piece_rq` (`SA-49`, 6-Piece Pawnless `K+{R,Q}` Exact Census):** [`tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md`](tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md), [`six_piece_rq_exact_157_checkpoint.csv`](tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv), [`pawnless_fail5_fens_checkpoint.tsv`](tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv). Paused at **`157 / 164` (`95.7%`) = `31,568,230,384` / winner** (`63,136,460,768` combined, `16` dual-verified pawnless depth-5 exclusions, `22` odd inventories). Pending on resume (~35–45 min): final `7` `A2` Queen inventories + cold audit before merging into `data/Updated-Supply-Bounds-Master.csv`.
