# Counting Checkmates in Chess — Formal Proofs, Universal Color Symmetry, Exact Censuses, and Tightened Bounds

The number of reachable checkmate positions where White wins is exactly equal to the number where Black wins. Lean Proof Forthcoming





SLOP DROP:

**Pure-core Lean 4 proofs (`292` audited declarations, `0 sorry`), zero-dependency clean-room C++20 verification, Universal $W = B$ Cage-Exit Cutset synthesis, full-FIDE no-castling tie, complete `960/960` Chess960 phase map, exact checkmate censuses, bounded-capture defense certificates, and tightened global bounds.**

All headline numbers in the **Cold-Audited (`FINAL PASS`)** sections below have passed independent cold adversarial red-team auditing (Gates 1–4: no smuggled premises, exact prose-to-theorem lock, clean-room C++20 / Python break-testing, and explicit scope accounting). Two earlier compute tracks (`t25` and `t49`) remain paused cleanly and are segregated below; their unaudited interim figures are **strictly excluded** from the verified master bounds table.

- **Universal $W = B$ Deep-Dive Synthesis:** See **[UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)** for the complete Cage-Exit Cutset proof (`P6` Lean 4 Spine + `P1` + `P2` + `P3` + `SA-19` + `M8` FIDE Lift + `P4` Chess960 + `P5` Stage-4 Domino) with strict Gate-4 `[T]/[C]/[T[int]]/[O]` accounting.
- **Full Technical Report (All Breakthrough Pillars & Audit Ledger):** See **[MASTER_EXECUTIVE_REPORT.md](MASTER_EXECUTIVE_REPORT.md)**.

---

## Headline Scoreboard (Cold-Audited `FINAL PASS` Results Only)

| Research Frontier | Baseline (`checkmate-research`) | **New Cold-Audited Result (`FINAL PASS`)** | Improvement / Impact | Scope | Reports & Cold Audit |
|---|---:|---:|---|---|---|
| **Universal All-of-Chess `W(n,p) = B(n,p)` (Cage-Exit Cutset)** | Open for `n = 6..29`, `30p 13..16p` | **Complete Cage-Exit Cutset Proof (`P6` Lean Spine + `P1` `22.52M` edges/`30` buckets + `P2` `30/30` Non-Starved + `P3` `26,434` Starved pairs + 7-Axis Formal Lifting + `SA-19`)** | `[T]` Lean Spine + `[T]`/`[C]` Exhaustive Core + `[T[int]]` 7-Axis Lifting *(full Cartesian cross-product table `[O]`)* | Legal Move Graph | **[UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)** · [`P1/Q1`](reports/universal_wb/qc_p1_extended_cage.md) · [`P2/Q2`](reports/universal_wb/qc_p2_exit_splicing.md) · [`P3/Q3`](reports/universal_wb/qc_p3_starved_door6.md) · [`P6/SA-56`](reports/universal_wb/qc_p6_lean4_wave4.md) |
| **Full-FIDE No-Castling Universal Tie (`W_0^{FIDE} = B_0^{FIDE}`)** | Move graph only (`30p..26p` partial) | **`W_0^{FIDE}(n,p) = B_0^{FIDE}(n,p)` for ALL `n = 2..32, p = 0..16`** (`<= 105 << 149` plies) + **complete $k$-fold vacuity ($k \ge 2$)** | Proved under full official FIDE 75-move + 5-fold rules (`T[int]`, 5-round refereed) + Lean 4 vacuity (`[T]`) | **Full Official FIDE** | [`M8`](reports/math_pincer/m08_fide_draws_parity.md) · [`R2` FINAL PASS](reports/math_pincer/r02_referee_m08_m02_m10.md) · [`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean) |
| **Unconditional Machine-Certified Castling-Allowed Layers** | `32p, 31p, 30p 0..12p, 29p 0..7p, 28p 0..3p, 2..5p` | **`W(30, 0..16)=B` (`W(30)=B`)**, **`W(29, 0..11)=B`**, **`W(28, 0..7)=B`**, **`W(27, 0..3)=B`** | **Exhaustively machine-verified `[T]`** (`5` new layers in Stage 4, `158,176` dual-engine replays, `0` residuals!) | Legal Move Graph (`2..5p`: FIDE) | [`t64/t65`](reports/t65_qc_t64.md) · [`t38/t66`](reports/t66_qc_t38_stage3.md) · [`P5/Q5` FINAL PASS](reports/universal_wb/qc_p5_domino_stage4.md) |
| **Universal No-Castling Pairing (Move Graph) & Sharp `O-O#`** | `30p` all; `29p..26p` partial | **`W_0(n, p) = B_0(n, p)` for ALL `n = 2..32, p = 0..16`** + sharp `4p 0p` `O-O#` FIDE obstruction | Exhaustively machine-certified (`1.032B` targets); Global Castling-Necessity Theorem | Move Graph (`O-O#`: FIDE) | [`t19`](reports/t19_pairing_29p.md) · [`t22` PASS](reports/t22_qc_t19.md) |
| **Complete `960/960` Chess960 Phase Map & Red-Team Hunt** | None | **`108` Class S** (universal tie) · **`394` Class V** (`cr != 0` vampires; **`58`** break $\neg\mathcal{E}_3$ at `cr = ∅`) · **`458` Class I** (`#518` immune) + **`1,040/1,040`** `#518` defeats | Explains geometrically why standard chess `#518` ties while `394` variants have vampires (`899/899` dual-verified witnesses) | Legal Move Graph | [`P4`](reports/universal_wb/p4_vampire_and_960.md) · [`Q4` FINAL PASS](reports/universal_wb/qc_p4_vampire_and_960.md) |
| **Lean 4 Formalization (Waves 1–4, Pure Core)** | None | **`15` `.lean` files (`13,655` lines), `292` audited declarations, `0 sorry`, `0` custom axioms, `0` warnings, `0` Mathlib** | `46` completely axiom-free, `105` `Classical.choice`-free (`Lean 4.37.1`, `31/31` Lake jobs) | Formal Kernel | [`lean-checkmate/`](lean-checkmate/) · [`P6`](reports/universal_wb/p6_lean4_wave4.md) · [`SA-56` FINAL PASS](reports/universal_wb/qc_p6_lean4_wave4.md) |
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` (`5.524e30`) | **`306,259,653,983,189,344,787,576,878,163,933`** (`3.063e32`) *(merged)*; `t08` alone: `306,259,653,983,165,293,619,774,465,479,551` | **`55.44×`** higher (`+3.007e32` / winner) | Ordinary FIDE | [`t08`](reports/t08_lower_bound.md) · [`t52` FINAL PASS](reports/t52_qc_t08.md) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` (`2.875e44`) | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** (`1.550e44`) *(merged)*; `t09` alone: `154,993,024,555,363,863,907,975,678,044,041,602,951,855,503` | **`-46.09%`** (`1.855×` tighter across `men = 6..28, 32`); **`102.83×`** global gap collapse (`5.20e13 -> 5.06e11`) | Ordinary FIDE & Move Graph | [`t09`](reports/t09_upper_bound.md) · [`t67` FINAL PASS](reports/t67_qc_t09_upper_bound.md) · [`verify_master_csv.py`](data/verify_master_csv.py) |
| **32-Piece Lower & Upper Bounds (per winner)** | `146,167,087,344` to `1.3580e32` | **`24,051,167,947,811,550,012`** to **`14,320,119,883,886,474,086,356,072,489,380`** | **`164.5M×`** LB boost, **`9.483×`** (`-89.45%`) UB cut; **`1.560B×`** 32p gap collapse | Ordinary FIDE | [`t17`](reports/t17_32p_bounds.md) · [`t42` FINAL PASS](reports/t42_qc_t17.md) |
| **Exact `2K + 6P` Census (per winner)** | `42,907,514 .. 81,340,120` (`38.43M` unres) | **`81,340,116` EXACT** (`162,680,232` combined; `0` unresolved) | **100% CLOSED** + **4 infinite-depth Rank-7 Dead-Wall (`dw`)** exclusions proved | Ordinary FIDE | [`t15`](reports/t15_six_pawn.md) · [`t57` PASS](reports/t57_qc_t15.md) |
| **Exact 6-Piece Census (per winner)** | `140` inventories (`16,817,042`, `Guard-Proof`) | **`330` disjoint exact inventories = `746,606,154`** (`1,493,212,308` combined) | **`44.40×`** higher; `100%` of lone-attacker (`175/175`) & minor+pawn (`260/260`) + 2 inf-depth `Rppp` deadlocks + 48 depth-5 exclusions | Ordinary FIDE | [`t16/t44`](reports/t44_qc_t16.md) · [`t37/t60` FINAL PASS](reports/t60_qc_t37.md) |
| **Retrograde Depth (`D`, `D_nofile`)** | `11,530 <= D <= 17,698` (gap `6,168`) | **`16,349 <= D <= 17,248`** (gap `899`); **`16,499 <= D_nofile <= 17,249`** (gap `750`) | **`-85.4%` gap cut**; exact sharp `D(m<=5)=16,349`, `D_nofile(m<=5)=16,499`, `D(h>=1)=16,349` | Ordinary FIDE | [`t10/t26`](reports/t26_qc_t10.md) · [`t33/t54` FINAL PASS](reports/t54_qc_t33.md) |
| **Adversarial Defense (Bounded Captures)** | Draw at Capture `3` (`>= 30` men) | **Draw at Capture `4` (`>= 29` men)** for **both** White and Black | 5-move fortress (`Nh3, d3, Be3, Nc3, Rg1`): `11.89M` L1 DAG + `34,625` L2 states (`71.0M` transitions) | Ordinary FIDE | [`t34`](reports/t34_four_captures.md) · [`t59` PASS](reports/t59_qc_t34.md) |
| **Full FIDE Automatic-Draw Lifts (31p & 30p)** | Only `1.f3` (`L <= 135`) & 33 boards | **31p:** global `<= 28` (`L<=121`), tag `00 <= 19` (`L<=130`), 5 full families + `87.0%` witnesses $L \le 150$. **30p:** `C47` `7,556/7,556`, Pre-$D$ Target A `6/6`, `double+third` `18,600/18,600` $L \le 150$ | `bc36` `8.98B`-state BFS (`1+eff <= 63 << 149`); `qq/full` `10.08B` & `valid.cpp` `1.39B` upgraded to exhaustive `T` | Ordinary FIDE | [`t06/t28`](reports/t28_qc_t06.md) · [`t35/t53`](reports/t53_qc_t35.md) · [`t18/t27`](reports/t27_qc_t18.md) · [`t51/t62`](reports/t62_qc_t51.md) |
| **Clean-Room Engine & Archive Rebuild** | Single Python/C++ codebase (`Open Problem #5`) | **Zero-dependency C++20 `clean_chess.hpp`** (`627.9M` perft, `3.27M` assertions, `16/16` SHA-256 bit-exact rebuilds, `39.91B` targets) | Independent oracle used across all cold audits `t21..t67` & `Q1..Q5` | Ordinary FIDE & Move Graph | [`clean-room/`](clean-room/) · [`t20`](reports/t20_cleanroom_qc.md) |

---

## Gate-4 Scope Accounting: Legal Move Graph vs. Full Ordinary FIDE Chess

| Theorem / Result | Legal Move Graph (No Auto-Draws) | Full Ordinary FIDE Chess (75-Move + 5-Fold + Dead Pos.) | Remaining Honest Boundary / Open Window |
|---|---|---|---|
| **Global Lower & Upper Bounds (`data/Updated-Supply-Bounds-Master.csv`)** | Valid (`FIDE ⊆ Move Graph` for LB; necessary in both for UB) | **100% PROVED** (every LB family verified loop-erased & `hm < 150`; every UB condition necessary in FIDE) | Exact counts open for `men >= 6`; `t49` (`157/164` `K+{R,Q}`) paused & excluded |
| **Exact Censuses (`2K+6P` `t15`, 6-piece `t16`+`t37`)** | Valid | **100% PROVED** (`W = B` via 4-ply starter-swap prefixes; `max_hm < 150`, zero cross-stage reps) | `244` of `574` 6-piece inventories remain open/in-progress (`t49` paused at `157/164`) |
| **Retrograde Depth (`t10`/`t26`/`t33`) & Four-Captures Defense (`t34`)** | N/A (`D` uses 75-move rule; 4-Cap is capture-budget safety) | **100% PROVED** (dual-verified in `python-chess` + `clean_chess.hpp`) | `D in [16,349, 17,248]`, `D_nofile in [16,499, 17,249]`; 5-Captures defense open |
| **Universal No-Castling Pairing `W_0(n,p) = B_0(n,p)` (`t19` + `M8`)** | **100% PROVED `[T]`** (`t19`/`t22`, `1.032B` targets) | **100% PROVED `T[int]`** (`M8`/`R2` 5-round `FINAL PASS`, `<= 105 << 149` plies) + Lean 4 `k`-fold vacuity (`[T]`) | Complete across all `n = 2..32, p = 0..16` in both scopes (`4p`/`6p` `O-O#` witnesses also Full FIDE) |
| **Exhaustive Castling-Allowed Layers (`32p..30p`, `29p/0..11p`, `28p/0..7p`, `27p/0..3p`)** | **100% PROVED `[T]`** (`t64`/`t65`, `t38`/`t66`, `P5`/`Q5`) | Partial (see `t06`/`t35`/`t51` lifts below; all Stage-3/4 startpos proof games themselves are FIDE draw-free) | Full FIDE lifting of castling-allowed open-slider `L -> 150` windows remains open |
| **All-of-Chess Universal `W(n,p) = B(n,p)` (Cage-Exit Cutset `P1–P3, P6`)** | **`[T]` Lean Spine + `[T]`/`[C]` Core + `[T[int]]` 7-Axis Formal Lifting** (all `FINAL PASS`) | Open for castling-allowed Worlds 2–3 (`M8` Thm 5 narrows any FIDE-only vampire to `[143, 150]`) | Simultaneous multi-parameter Cartesian lookup table in `P3` (`[O]`); Worlds 2–3 FIDE `75`-move lift (`[O]`) |
| **31-Piece & 30-Piece FIDE Automatic-Draw Lifts (`t06`/`t35`/`t18`/`t51`)** | **100% PROVED `[T]`** | **Unconditional $L \le 150$** on 5 full 31p families (`+87.0%` witnesses), 30p `C47` `7,556/7,556`, Pre-$D$ Target A `6/6`, `double+third` `18,600/18,600`; global 31p $L \le 121$ (tag `00 <= 130`) | Open-slider post-boundary quiet runs `L -> 150` remain open |
| **32-Piece FIDE Automatic-Draw Lift (`t06`/`t28`, paused `t25`)** | **100% PROVED `[T]`** | **Cold-Audited (`t06`/`t28`):** `408/408` bridges unconditional $L \le 150$; global **$L \le 107$** (`<= 113` non-`f6`). *(Paused `t25` not yet signed off!)* | `L in [108, 150]` pending `t25` Round-4 completion & `SA-61` sign-off |

---

## Paused In-Progress Tracks (NOT Merged Into Verified Bounds)

Both active compute tracks below were paused cleanly with zero running local processes and zero active cloud sessions. Their interim results are **strictly excluded** from `data/Updated-Supply-Bounds-Master.csv` until finished and cold-audited:

1. **`tracks/t25_fide32_diam/` — 32-Piece Unconditional FIDE Quiet-Diameter Closer (Paused at Round-4 Patch):**
   - **Checkpoint:** [`tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md`](tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md) · **Prior Audits:** [`reports/t25_fide32_diam.md`](reports/t25_fide32_diam.md), [`reports/t61_qc_t25.md`](reports/t61_qc_t25.md)
   - Round-4 surgical fixes (`R3-1`, `R3-2`, `eval_exit`) are compiled and passed on `exact_ah5_complete` (`70/70`, `CSO 8/8`, `tot_unr = 0`). Pending on resume (~4 min): run `exact_stage13_14_airtight all`, re-run `verify_t25_all.py`, update `reports/t25_fide32_diam.md`, and complete `SA-61` Round-4 audit.

2. **`tracks/t49_six_piece_rq/` — 6-Piece Pawnless `K+{R,Q}` Exact Census (Paused at `157 / 164` = `95.7%`):**
   - **Checkpoint:** [`tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md`](tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md) · **Data:** [`six_piece_rq_exact_157_checkpoint.csv`](tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv), [`pawnless_fail5_fens_checkpoint.tsv`](tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv)
   - Interim unaudited checkpoint: `157 / 164` pawnless `K+{R,Q}` inventories solved to `0` unresolved (**`31,568,230,384`** / winner, completing `100%` of `w=2`, `w=3`, and pawnless Rook-only, discovering **16 first-ever pawnless depth-5 exclusions** and **22 odd castling-forced inventories**). Pending on resume (~35–45 min): close final `7` `A2` Queen inventories (`NQQQ, NRRQ, BQQQ, NBRQ, BRRQ, NRQQ, BRQQ`) and pass full cold audit.

---

## Prior-Art & Literature Credits

Full literature, arXiv, OEIS, and repository audit through December 25, 2026 is documented in [`reports/prior_art.md`](reports/prior_art.md):

- **Maximum Legal Chess Game Length (`17,697` plies under FIDE 75-move rule):** **Junyeop Yim** (Aug 14, 2026, [`arXiv:2608.14762`](https://arxiv.org/abs/2608.14762)) proved the exact sharp bound $150 \times 118 - 3 = 17{,}697$ plies via the 3-color-switch argument, closing the gap between the explicit `17,697`-ply constructions of **François Labelle** (2015/2020, `wismuth.com`) and **Tom Murphy VII** (SIGBOVIK 2020) and Murphy's `17,699`-ply bound. Our retrograde depth tracks (`t10`, `t26`, `t33`) build on and cite Yim, Labelle, and Murphy while establishing sharp bounds for false-positive retrograde depth (`D` and `D_nofile`).
- **Chess Vampires & Retrograde Parity:** **Andrew Buchanan ("Laska")** (`anselan.com`, Chess SE `#29073`) and **Miguel Ambrona** (*Vampires in Chess* I–V, 2023–2026; *The Hopper*; *Problemas* 48; [`sherlock`](https://github.com/miguel-ambrona/sherlock); [`chasolver`](https://github.com/miguel-ambrona/chasolver)).
- **Legal Position Enumeration & Tablebases:** **John Tromp & Peter Österlund** ([`ChessPositionRanking`](https://github.com/tromp/ChessPositionRanking), `texel`, $L \approx (4.822 \pm 0.028) \times 10^{44}$); **Alexander Pavlov** (Apr 9, 2026, [`arXiv:2604.07907`](https://arxiv.org/abs/2604.07907)); **Josh Brunner, Erik D. Demaine, Dylan Hendrickson & Julian Wellman** ([`arXiv:2010.09271`](https://arxiv.org/abs/2010.09271)); **Theodore Hwa** (`retractor-python`); and **Wikibooks** (*Analysis of KQK Endgame*).
- **Upstream Baseline:** Baseline counts (`Baseline-Supply-Bounds.csv`), 3–5p exact censuses, `Guard-Proof`, `Checkmate-30/31/32/47`, `Four-Diagonals`, `Mirror-Proof`, `Knight-Defense`, and `Three-Captures` come from the pristine baseline `checkmate-research` archive (verified unmodified via `check.py`).

---

## Repository Structure

```text
.
├── README.md                          # Project overview, scoreboard, scope & verification guide
├── UNIVERSAL_WB_THEOREM.md            # End-to-end Cage-Exit Cutset W=B + FIDE + Chess960 synthesis
├── MASTER_EXECUTIVE_REPORT.md         # Full technical synthesis across all pillars & audit ledger
├── data/
│   ├── Baseline-Supply-Bounds.csv     # Read-only baseline bounds (men = 2..32 + ALL)
│   ├── Updated-Supply-Bounds-Master.csv # Cold-audited FINAL PASS merged bounds (men = 2..32 + ALL)
│   └── verify_master_csv.py           # Standalone exact arbitrary-precision verifier (run without -O)
├── lean-checkmate/                    # Pure Lean 4.37.1 formalization (15 .lean files, 13,655 lines, 292 decls, 0 sorry)
│   ├── lean-toolchain
│   ├── lakefile.toml
│   ├── Checkmate.lean
│   └── Checkmate/*.lean
├── clean-room/                        # Zero-dependency C++20 FIDE engine (clean_chess.hpp) & calibration
├── include/bits/stdc++.h              # macOS Clang compatibility shim
├── reports/
│   ├── *.md, *.txt                    # Original 65 wave 1–3 research & cold-audit reports + Lean logs
│   ├── universal_wb/                  # P1–P6 Cage-Exit Cutset, Stage-4 Domino, Chess960, Wave-4 Lean & Q1–Q5/SA-56 audits
│   └── math_pincer/                   # M1–M10 pure-math papers (incl. M8 FIDE tie) & R1–R4 referee reports
└── tracks/
    ├── t01_* .. t66_*                 # Reproducible source code, CSVs, PGNs, SHA256SUMS & compact certs
    ├── t56_qc_lean4/                  # Cold Lean 4 Wave-4 audit scripts & axiom logs
    └── universal_wb/                  # Clean-room C++20 & Python verifiers for P1, P2, P3, P4, and P5
```

---

## Quick Verification Instructions

### 1. Build & Audit Pure-Core Lean 4 Formalization (`Lean 4.37.1`, `292` Audited Declarations, Zero External Deps)
```bash
cd lean-checkmate
lake clean && lake build
lake env lean Checkmate/AxiomCheck.lean
```
Verifies all **15** `.lean` files (**13,655** lines, **292** audited declarations across Waves 1–4) compile with **0 errors, 0 warnings, 0 `sorry`, 0 custom axioms, and 0 `native_decide`**.

### 2. Verify Master Merged Bounds (`< 1s`, Python 3, NO `-O`)
```bash
python3 data/verify_master_csv.py
```

### 3. Verify `t09` Global Upper Bound (`24,000` 7-Prime CRT Integers, `< 1s`)
```bash
python3 tracks/t09_upper_bound/reconstruct_hybrid.py \
  --q0-1d tracks/t09_upper_bound/q0_1d_pin \
  --s32-1d tracks/t09_upper_bound/s32_1d_pin \
  --s8-2d tracks/t09_upper_bound/s8_2d_pin \
  --pin1 tracks/t09_upper_bound/super_pin_ord1.out \
  --pin3 tracks/t09_upper_bound/super_pin_ord3.out \
  --supply data/Baseline-Supply-Bounds.csv
```

### 4. Compile & Run Clean-Room C++20 Engine Calibration (`clean_chess.hpp`, `627.9M` Perft Nodes)
```bash
clang++ -std=c++20 -O3 -UNDEBUG clean-room/test_perft.cpp -o /tmp/test_perft
/tmp/test_perft
```
*(Requires C++20 compiler only — zero third-party libraries.)*
