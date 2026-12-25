# Counting Checkmates in Chess — Verified Proofs, Exact Censuses, and Tightened Bounds

**Formal Lean 4 proofs, zero-dependency clean-room C++20 verification, exact checkmate censuses, pairing theorems, adversarial defense certificates, and tightened global bounds for counting reachable checkmates in chess.**

All headline numbers in the **Cold-Audited (`FINAL PASS`)** sections below have passed independent cold adversarial red-team auditing (Gates 1–4: no smuggled premises, exact prose-to-theorem lock, clean-room C++20 / Python break-testing, and explicit scope accounting). Two in-progress compute tracks (`t25` and `t49`) were paused cleanly and are documented separately below; their unaudited interim figures are **strictly excluded** from the verified master bounds table.

---

## Headline Scoreboard (Cold-Audited `FINAL PASS` Results Only)

| Research Frontier | Baseline (`checkmate-research`) | **New Cold-Audited Result (`FINAL PASS`)** | Improvement / Impact | Scope | Reports & Cold Audit |
|---|---:|---:|---|---|---|
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` (`5.524e30`) | **`306,259,653,983,189,344,787,576,878,163,933`** (`3.063e32`) *(merged)*; `t08` alone: `306,259,653,983,165,293,619,774,465,479,551` | **`55.44×`** higher (`+3.007e32` / winner) | Ordinary FIDE | [`t08`](reports/t08_lower_bound.md) · [`t52` FINAL PASS](reports/t52_qc_t08.md) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` (`2.875e44`) | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** (`1.550e44`) *(merged)*; `t09` alone: `154,993,024,555,363,863,907,975,678,044,041,602,951,855,503` | **`-46.09%`** (`1.855×` tighter; `men = 6..28, 32`) | Ordinary FIDE & Move Graph | [`t09`](reports/t09_upper_bound.md) · [`t67` FINAL PASS](reports/t67_qc_t09_upper_bound.md) |
| **Global Upper / Lower Gap Ratio** | `5.204 × 10^13` (~52 trillion×) | **`5.061 × 10^11`** (~506 billion×) | **`102.83×`** global gap collapse | Ordinary FIDE | [`verify_master_csv.py`](data/verify_master_csv.py) |
| **32-Piece Lower Bound (per winner)** | `146,167,087,344` (`1.462e11`) | **`24,051,167,947,811,550,012`** (`2.405e19`) | **`164,545,715×`** (`+8.22` orders of mag.) | Ordinary FIDE | [`t17`](reports/t17_32p_bounds.md) · [`t42` FINAL PASS](reports/t42_qc_t17.md) |
| **32-Piece Upper Bound (per winner)** | `135,797,938,796,775,179,932,723,962,116,640` (`1.358e32`) | **`14,320,119,883,886,474,086,356,072,489,380`** (`1.432e31`) | **`9.483×`** (`-89.45%` cut); **1.56B×** 32p gap collapse | Ordinary FIDE & Move Graph | [`t17`](reports/t17_32p_bounds.md) · [`t42` FINAL PASS](reports/t42_qc_t17.md) |
| **30-Piece Total Equality** | `0..12p` (`54` 13p shapes / `1.499B` + `14..16p` open) | **`W(30, p) = B(30, p)` for ALL `p = 0..16`, `W(30) = B(30)`** | **100% CLOSED (`0` residuals across all 30p!)** | Legal Move Graph | [`t64`](reports/t64_30p_total_closure.md) · [`t65` PASS](reports/t65_qc_t64.md) · [`t48`/`t63`](reports/t63_qc_t48.md) |
| **Universal No-Castling Pairing** | `30p` all; `29p 0..13p`; `28p 0..9p`; `27p 0..5p`; `26p 0..1p` | **`W_0(n, p) = B_0(n, p)` for ALL `n = 2..32, p = 0..16`** + sharp `4p 0p` `O-O#` obstruction | **Global Castling-Necessity Theorem** across all `n` | Move Graph (`O-O#`: FIDE) | [`t19`](reports/t19_pairing_29p.md) · [`t22` PASS](reports/t22_qc_t19.md) |
| **29p / 28p / 27p Castling-Allowed Cascade** | `29p 0..7p`; `28p 0..3p`; `27p` restricted | **`W(29, 0..10)=B(29, 0..10)`**, **`W(28, 0..5)=B(28, 0..5)`**, **`W(27, 0..1)=B(27, 0..1)`** | `1,153,083` Cap-3 exits audited; `29p/11p` `-91.4%`, `28p/6p` `-73.2%`, `27p/2p` file `b` paired | Legal Move Graph | [`t38 Stage 3`](reports/t38_stage3_domino.md) · [`t66` FINAL PASS](reports/t66_qc_t38_stage3.md) |
| **Exact `2K + 6P` Census (per winner)** | `42,907,514 .. 81,340,120` (`38,432,606` unresolved) | **`81,340,116` EXACT** (`162,680,232` combined; `0` unresolved) | **100% CLOSED** + **4 infinite-depth Rank-7 Dead-Wall (`dw`)** exclusions proved | Ordinary FIDE | [`t15`](reports/t15_six_pawn.md) · [`t57` PASS](reports/t57_qc_t15.md) |
| **Exact 6-Piece Census (per winner)** | `140` inventories (`16,817,042`, `Guard-Proof`) | **`330` disjoint exact inventories = `746,606,154`** (`1,493,212,308` combined) | **`44.40×`** higher; `100%` of lone-attacker (`175/175`) & minor+pawn (`260/260`) + 2 inf-depth `Rppp` deadlocks + 48 depth-5 exclusions | Ordinary FIDE | [`t16`](reports/t16_six_piece.md) · [`t44` PASS](reports/t44_qc_t16.md) · [`t37`](reports/t37_six_piece_kb2.md) · [`t60` FINAL PASS](reports/t60_qc_t37.md) |
| **Retrograde Depth (`D`, `D_nofile`)** | `11,530 <= D <= 17,698` (gap `6,168`) | **`16,349 <= D <= 17,248`** (gap `899`); **`16,499 <= D_nofile <= 17,249`** (gap `750`) | **`-85.4%` gap cut**; exact sharp `D(m<=5)=16,349`, `D_nofile(m<=5)=16,499`, `D(h>=1)=16,349` | Ordinary FIDE | [`t10`](reports/t10_depth_and_6p.md) · [`t26`](reports/t26_qc_t10.md) · [`t33`](reports/t33_exact_depth.md) · [`t54` FINAL PASS](reports/t54_qc_t33.md) |
| **Adversarial Defense (Bounded Captures)** | Draw at Capture `3` (`>= 30` men, `Three-Captures.md`) | **Draw at Capture `4` (`>= 29` men)** for **both** White and Black | 5-move fortress (`Nh3, d3, Be3, Nc3, Rg1`): `11.89M` Layer-1 DAG + `34,625` Layer-2 states (`71.0M` transitions) | Ordinary FIDE | [`t34`](reports/t34_four_captures.md) · [`t59` PASS](reports/t59_qc_t34.md) |
| **Full FIDE Automatic-Draw Lifts (31p & 30p)** | Only `1.f3` (`L <= 135`) & 33 boards | **31p:** global clock `<= 28` (`L <= 121`), tag `00 <= 19` (`L <= 130`), 5 full families + `87.0%` witnesses $L \le 150$. **30p:** `C47` `7,556/7,556`, Pre-$D$ Target A `6/6`, `double+third` `18,600/18,600` $L \le 150$ | Full `bc36` 8.98B-state BFS (`1+eff <= 63 << 149`); `qq/full` 10.08B & `valid.cpp` 1.39B upgraded to exhaustive `T` | Ordinary FIDE | [`t06`/`t28`](reports/t28_qc_t06.md) · [`t35`/`t53`](reports/t53_qc_t35.md) · [`t18`/`t27`](reports/t27_qc_t18.md) · [`t51`/`t62`](reports/t62_qc_t51.md) |
| **Lean 4 Formalization (Pure Core)** | None | **`11` modules (`10,532` lines), `226` audited theorems, `0 sorry`, `0` custom axioms, `0 native_decide`** | Zero Mathlib dependencies (`Lean 4.37.1`); 29 completely axiom-free theorems | Formal Kernel | [`lean-checkmate/`](lean-checkmate/) · [`t50`](reports/t50_lean4_wave3.md) · [`t56` FINAL PASS](reports/t56_qc_lean3.md) |
| **Clean-Room Engine & Archive Rebuild** | Single Python/C++ codebase (`Open Problem #5`) | **Zero-dependency C++20 `clean_chess.hpp`** (`627.9M` perft, `3.27M` assertions, `16/16` SHA-256 bit-exact rebuilds, `39.91B` targets) | Independent oracle used across all cold red-team audits `t21..t67` | Ordinary FIDE & Move Graph | [`clean-room/`](clean-room/) · [`t20`](reports/t20_cleanroom_qc.md) |

> **Full technical synthesis:** See **[MASTER_EXECUTIVE_REPORT.md](MASTER_EXECUTIVE_REPORT.md)** for verbatim theorem statements, audit chains, and per-layer tables.

---

## Gate-4 Scope Accounting: Legal Move Graph vs. Full Ordinary FIDE Chess

We strictly separate results proved under the **Legal Move Graph** (all piece movement, checks, castling, promotion, and en passant enforced; automatic 75-move and 5-fold repetition draws omitted) from results proved under **Full Ordinary FIDE Chess** (automatic 75-move draw with checkmate precedence on ply 150, automatic 5-fold repetition draw, and FIDE Art. 5.2.2 dead-position rules all active):

| Theorem / Result | Legal Move Graph (No Auto-Draws) | Full Ordinary FIDE Chess (75-Move + 5-Fold + Dead Pos.) | Remaining Honest Boundary / Open Window |
|---|---|---|---|
| **Global Lower & Upper Bounds (`data/Updated-Supply-Bounds-Master.csv`)** | Valid (`FIDE ⊆ Move Graph` for lower; conditions necessary in both for upper) | **100% PROVED** (every lower-bound family verified with loop erasure & `halfmove_clock < 150`; every upper-bound condition necessary in FIDE) | Exact counts open for `men >= 6`; `t49` (`157/164` `K+{R,Q}`) paused & excluded |
| **Exact Censuses (`2K+6P` `t15`, 6-piece `t16`+`t37`)** | Valid | **100% PROVED** (`W = B` via verified 4-ply starter-swap prefixes; `max_hm < 150`, zero cross-stage reps) | `244` of `574` 6-piece inventories remain open/in-progress (`t49` has 157/164 pawnless `K+{R,Q}` paused) |
| **Retrograde Depth (`t10`/`t26`/`t33`) & Four-Captures Defense (`t34`)** | N/A (`D` is defined via 75-move rule; 4-Cap is capture-budget safety) | **100% PROVED** (dual-verified in `python-chess` + `clean_chess.hpp`) | `D in [16,349, 17,248]`, `D_nofile in [16,499, 17,249]`; 5-Captures defense open |
| **30-Piece Total Equality `W(30, p) = B(30, p)` (`p = 0..16`, `t64`/`t65`)** | **100% PROVED (`0` residuals)** | Partial (see `t51`/`t62` below) | Full FIDE lifting of all open-slider `L -> 150` windows remains open |
| **Universal No-Castling Pairing `W_0(n,p) = B_0(n,p)` (`t19`/`t22`)** | **100% PROVED (`n = 2..32`)** | Partial (`t06`/`t35`/`t51` lift 32p/31p/30p pieces); `4p`/`6p` forced-`O-O#` witnesses are **Full FIDE** | FIDE lifting of `Q+Q+C` / `Q+Q+C+C` (`n <= 29`) not yet done |
| **29p/28p/27p Castling-Allowed Cascade (`t38 Stage 3`/`t66`)** | **100% PROVED** (`29p 0..10p`, `28p 0..5p`, `27p 0..1p`) | Not yet lifted (the `122/122` Stage-3 Depth-0 games themselves are FIDE draw-free, `max_hm = 51`) | Upstream `W(30)=B(30)` reduction is move-graph; `29p/11p` (`48.6M`), `28p/6p` (`50,625`), `27p/2p` (`105`) remain open |
| **31-Piece FIDE Automatic-Draw Lift (`t06`/`t28`, `t35`/`t53`)** | **100% PROVED** (`Checkmate-31-Equality`) | **Unconditional $L \le 150$** on `threeall`, `rook`, `24/36 front`, `4/16 step`, `36/290 s5`, and `12,080/13,879` witnesses; **Global $L \le 121$** (`<= 124` non-edge, tag `00 <= 130`) | Open-slider post-boundary quiet runs `L in [122, 150]` (tag `00`: `[131, 150]`) remain open |
| **30-Piece FIDE Automatic-Draw Lift (`t18`/`t27`, `t51`/`t62`)** | **100% PROVED** (`t64`/`t65`) | **Unconditional $L \le 150$** on `Checkmate-47` (`7,556/7,556`), Pre-$D$ Target A (`6/6`), `double+third` (`18,600/18,600`), `Four-Diagonals` finite certs (`117,566`); exhaustive `T` windows on `qq/full` (`L<=128`), `wide` (`L<=134`), `valid` (`L<=105`), `closing` (`L<=145`) | Open-slider post-boundary quiet runs approaching `L -> 150` remain open |
| **32-Piece FIDE Automatic-Draw Lift (`t06`/`t28`, paused `t25`)** | **100% PROVED** (`Checkmate-32`) | **Cold-Audited (`t06`/`t28`):** `408/408` bridges unconditional $L \le 150$; global **$L \le 107$** (`f6`, `<= 113` non-`f6`, `<= 123`/`135` `a5/h5`). *(Paused `t25` targets $L \le 150$ — not yet signed off!)* | `L in [108, 150]` pending `t25` Round-4 completion & `SA-61` sign-off |

---

## Paused In-Progress Tracks (NOT Merged Into Verified Bounds)

Both active compute tracks below were paused cleanly with zero running local processes and zero active cloud sessions. Their interim results are **strictly excluded** from `data/Updated-Supply-Bounds-Master.csv` until finished and cold-audited:

1. **`tracks/t25_fide32_diam/` — 32-Piece Unconditional FIDE Quiet-Diameter Closer (Paused at Round-4 Patch):**
   - **Checkpoint:** [`tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md`](tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md) · **Prior Audits:** [`reports/t25_fide32_diam.md`](reports/t25_fide32_diam.md), [`reports/t61_qc_t25.md`](reports/t61_qc_t25.md)
   - **Verified So Far (`t61` PASS components):** Pillar 1 (`4,720` boundary geometry / traps), Pillar 2 (`18,808` hub games + `727` direct 2-pawn zero-excess repairs + `tri 0` retrograde impossibility), Pillar 3A (untrapped pure `E = 0` Stage-2 BFS), and `exact_stage1_step12_airtight.cpp`. Round-4 surgical fixes (`R3-1`, `R3-2`, `eval_exit`) are compiled and passed on `exact_ah5_complete` (`70/70`, `CSO 8/8`, `tot_unr = 0`).
   - **To Resume (~4 min local):** Run `OMP_NUM_THREADS=4 ./exact_stage13_14_airtight all` (~35s), re-run `python3 verify_t25_all.py` (no `-O`, ~165s), update `reports/t25_fide32_diam.md`, and complete `SA-61` Round-4 cold audit.

2. **`tracks/t49_six_piece_rq/` — 6-Piece Pawnless `K+{R,Q}` Exact Census (Paused at `157 / 164` = `95.7%`):**
   - **Checkpoint:** [`tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md`](tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md) · **Data:** [`six_piece_rq_exact_157_checkpoint.csv`](tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv), [`pawnless_fail5_fens_checkpoint.tsv`](tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv)
   - **Interim Unaudited Checkpoint Totals:** `157 / 164` pawnless `K+{R,Q}` inventories solved to `0` unresolved (**`31,568,230,384`** per winner / `63,136,460,768` combined — completing `100%` of `w = 2`, `100%` of `w = 3`, and `100%` of pawnless Rook-only), discovering **16 first-ever pawnless (`m=6, p=0`) depth-5 retrograde exclusions** (`NNQQ`: 4, `NBQQ`: 12, dual-verified in `python-chess` & `clean_chess.hpp`) and **22 genuinely odd castling-forced inventories**.
   - **To Resume (~35–45 min):** Complete the final **7** `w = 4` Queen inventories (`A2b1`: `NQQQ, NRRQ, BQQQ, NBRQ, BRRQ`; `A2b2b`: `NRQQ, BRQQ`), dual-verify all new depth-5 exclusions, write `t49_six_piece_rq.md`, and pass a full cold adversarial audit before merging into `data/Updated-Supply-Bounds-Master.csv` (which will also close `R = 114` for `t33`!).

---

## Prior-Art & Literature Credits

Full literature, arXiv, OEIS, and repository audit through December 25, 2026 is documented in [`reports/prior_art.md`](reports/prior_art.md):

- **Maximum Legal Chess Game Length (`17,697` plies under FIDE 75-move rule):** **Junyeop Yim** (Aug 14, 2026, [`arXiv:2608.14762`](https://arxiv.org/abs/2608.14762)) proved the exact sharp bound $150 \times 118 - 3 = 17{,}697$ plies via the 3-color-switch argument, closing the gap between the explicit `17,697`-ply constructions of **François Labelle** (2015/2020, `wismuth.com`) and **Tom Murphy VII** (SIGBOVIK 2020) and Murphy's `17,699`-ply bound. Our retrograde depth tracks (`t10`, `t26`, `t33`) build on and cite Yim, Labelle, and Murphy while establishing sharp bounds for false-positive retrograde depth (`D` and `D_nofile`).
- **Chess Vampires & Retrograde Parity:** **Andrew Buchanan ("Laska")** (`anselan.com`, Chess SE `#29073`) and **Miguel Ambrona** (*Vampires in Chess* I–V, 2023–2026; *The Hopper*; *Problemas* 48; [`sherlock`](https://github.com/miguel-ambrona/sherlock); [`chasolver`](https://github.com/miguel-ambrona/chasolver)) pioneered intermediate full-state chess vampires; placement-only checkmate pairing theorems and checkmate-vampire obstructions here are net-new.
- **Legal Position Enumeration & Tablebases:** **John Tromp & Peter Österlund** ([`ChessPositionRanking`](https://github.com/tromp/ChessPositionRanking), `texel`, estimating $L \approx (4.822 \pm 0.028) \times 10^{44}$ legal positions); **Alexander Pavlov** (Apr 9, 2026, [`arXiv:2604.07907`](https://arxiv.org/abs/2604.07907)); **Josh Brunner, Erik D. Demaine, Dylan Hendrickson & Julian Wellman** ([`arXiv:2010.09271`](https://arxiv.org/abs/2010.09271)); **Theodore Hwa** (`retractor-python`); and **Wikibooks** (*Analysis of KQK Endgame*, 364 KQK mates).
- **Upstream Baseline:** All baseline counts (`Baseline-Supply-Bounds.csv`), 3–5p exact censuses, `Guard-Proof`, `Checkmate-30/31/32/47`, `Four-Diagonals`, `Mirror-Proof`, `Knight-Defense`, and `Three-Captures` come from the pristine baseline `checkmate-research` archive (verified unmodified via `check.py`).

---

## Repository Structure

```text
.
├── README.md                          # Project overview, scoreboard, scope & verification guide
├── MASTER_EXECUTIVE_REPORT.md         # Full technical synthesis of all 11 pillars & audit ledger
├── data/
│   ├── Baseline-Supply-Bounds.csv     # Read-only baseline bounds (men = 2..32 + ALL)
│   ├── Updated-Supply-Bounds-Master.csv # Cold-audited FINAL PASS merged bounds (men = 2..32 + ALL)
│   └── verify_master_csv.py           # Standalone exact arbitrary-precision verifier (run without -O)
├── lean-checkmate/                    # Pure Lean 4.37.1 formalization (11 modules, 226 theorems, 0 sorry)
│   ├── lean-toolchain
│   ├── lakefile.toml
│   ├── Checkmate.lean
│   └── Checkmate/*.lean
├── clean-room/                        # Zero-dependency C++20 FIDE engine (clean_chess.hpp) & calibration
├── include/bits/stdc++.h              # macOS Clang compatibility shim
├── reports/                           # All 65 research reports, cold-audit reports & Lean axiom logs
└── tracks/                            # Reproducible source code, CSVs, PGNs, SHA256SUMS & compact certs
```

---

## Quick Verification Instructions

### 1. Verify Master Merged Bounds (`< 1s`, Python 3, NO `-O`)
```bash
python3 data/verify_master_csv.py
```

### 2. Verify `t09` Global Upper Bound (`24,000` 7-Prime CRT Integers, `< 1s`)
```bash
python3 tracks/t09_upper_bound/reconstruct_hybrid.py \
  --q0-1d tracks/t09_upper_bound/q0_1d_pin \
  --s32-1d tracks/t09_upper_bound/s32_1d_pin \
  --s8-2d tracks/t09_upper_bound/s8_2d_pin \
  --pin1 tracks/t09_upper_bound/super_pin_ord1.out \
  --pin3 tracks/t09_upper_bound/super_pin_ord3.out \
  --supply data/Baseline-Supply-Bounds.csv
```

### 3. Build & Audit Pure-Core Lean 4 Formalization (`Lean 4.37.1`, Zero External Dependencies)
```bash
cd lean-checkmate
lake clean && lake build
lake env lean Checkmate/AxiomCheck.lean
```
Verifies all **226** audited theorems compile with **0 errors, 0 warnings, 0 `sorry`, 0 custom axioms, and 0 `native_decide`** (strictly subsets of `{propext, Classical.choice, Quot.sound}`).

### 4. Compile & Run Clean-Room C++20 Engine Calibration (`clean_chess.hpp`, `627.9M` Perft Nodes)
```bash
clang++ -std=c++20 -O3 -UNDEBUG clean-room/test_perft.cpp -o /tmp/test_perft
/tmp/test_perft
```
*(Requires C++20 compiler only — zero third-party libraries.)*
