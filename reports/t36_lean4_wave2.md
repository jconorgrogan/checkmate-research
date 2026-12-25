# Lean 4 Wave-2 Formalization Report (`SA-36`)

**Project Root:** `/Users/computer/checkmate-work/lean-checkmate`  
**Toolchain:** `leanprover/lean4:v4.37.1` (`Lean 4.37.1`, `Lake 5.0.0`, pure Lean 4 core — zero external/Mathlib dependencies)  
**Build & Axiom Status:** **PASS** — `lake clean && lake build` succeeds cleanly across all 19 jobs (**0 errors, 0 warnings**); **0 `sorry`**, **0 `admit`**, **0 custom axioms**, **0 `native_decide`**, **0 `unsafe`/`implemented_by`** across all **141 audited theorems** (`70` Wave-1 + **`71` new Wave-2** theorems) in [AxiomCheck.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/AxiomCheck.lean) (12 completely axiom-free; all others strictly subsets of `{propext, Classical.choice, Quot.sound}`).  
**Wave-1 Integrity:** All four original modules (`Symmetry.lean`, `Splicing.lean`, `SingleFile.lean`, `TreeCert.lean`) left completely untouched.

---

## 1. File Inventory (Wave 1 + Wave 2 — 6,360 Lines Total)

| File | Lines | Status | Purpose |
|---|---:|---|---|
| [Checkmate.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate.lean) | 7 | Updated (+3 imports) | Root aggregator importing all 7 library modules |
| [Symmetry.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Symmetry.lean) | 596 | Untouched (Wave 1) | Involution accounting, conjecture hierarchy, FPF parity, exclusive cancellation |
| [Splicing.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Splicing.lean) | 1,400 | Untouched (Wave 1) | `ChessRules`, `Walk`, full FIDE 75-move + 5-fold + dead-position rules, loop erasure, splicing, exact rights |
| [SingleFile.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/SingleFile.lean) | 1,199 | Untouched (Wave 1) | 8×8 single-file geometry, 6-pawn capture obstruction, exact 172/344 admissible counts |
| [TreeCert.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/TreeCert.lean) | 635 | Untouched (Wave 1) | Finite continuation-tree certificates, meta-soundness, `toyRules` non-vacuity witness |
| **[HalfClock.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/HalfClock.lean)** | **726** | **NEW (Wave 2)** | **Quiet-closed region splicing (`K ≤ 149` / `K ≤ 75`), 2-ply check-escape bridge splicing (`K ≤ 148` / `K ≤ 73`), forced early reset, quiet-diameter & quiet-eccentricity FIDE splicing (`L ≤ 150`)** |
| **[NoCastleDescent.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/NoCastleDescent.lean)** | **571** | **NEW (Wave 2)** | **Well-founded `(queens, freeKnights)` descent (`LexLt` + `2q+k`), universal all-`n` no-castling pairing, `∀ n, W_0(n) = B_0(n)` & `W_0(n,p) = B_0(n,p)`, Global Castling-Necessity Theorem, exact 9-layer SA-19 DAG instantiation** |
| **[RetrogradeDepth.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/RetrogradeDepth.lean)** | **1,061** | **NEW (Wave 2)** | **Exact FIDE 75-move parity switch-counting bound (`L + s ≤ (R+1)*150`, sharpness witness), 8-file & 7-file pigeonhole, opposing-file `≤ 11` blocking & promotion forcing, corner-obstruction bounds (`81`/`82`, `R_int ≤ 108`), monochromatic run splits, forced `s ≥ 3` / `s ≥ 2` lemmas, `D ≤ 17,248`, `D_nofile ≤ 17,249`, `D(m ≤ 5) ≤ 16,349`** |
| [AxiomCheck.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/AxiomCheck.lean) | 165 | Updated (+71 checks) | Exhaustive `#print axioms` audit across all 141 main theorems |

---

## 2. Module-by-Module Exact Theorem Inventory & Prose-to-Theorem Lock (Gates 2 & 4)

### Module 5: [Checkmate/HalfClock.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/HalfClock.lean) (`14` audited theorems)
Matches [t18_fide_30p.md](file:///Users/computer/checkmate-work/reports/t18_fide_30p.md) (§2, Theorems 2 & 3) and `SA-6` / `SA-5` quiet-diameter splicing, building directly on `Checkmate.Splicing` (`ChessRules`, `Walk`, `FIDEMateGame`, `eraseAllLoops`).

- **Structural Quiet-Epoch Decompositions:**
  - `Walk.allQuiet_iff_firstResetDist_none`: `w.allQuiet ↔ w.firstResetDist = none`.
  - `Walk.firstResetDist_append_reset`: `(q ++ (m :: rest)).firstResetDist = some q.length` for `q.allQuiet`, `isReset m = true`.
  - `Walk.clockBound_149_of_allQuiet`: `w.allQuiet ∧ c₀ + w.length ≤ 149 → ClockBound 149 149 c₀ w`.
  - Constructive splitters `Walk.splitFirstReset` and `Walk.splitSnoc` decomposing any suffix cleanly at its first reset move or final mating ply.
- **Quiet-Closed Region Splicing Theorems (Sharp Last-State Strengthening + SA-18 Half-Clock Corollaries):**
  - `OnePlyQuietClosed G` (`∀ s m s', G s → LegalStep s m s' → isReset m = false → ¬ isMate s' → G s'`) and `TwoPlyQuietClosed G` (explicitly modeling SA-18's 2-ply quiet check-escape bridges: any quiet move out of `G` to a non-mate checking state returns to `G` on the subsequent quiet non-mate escape), with `onePly_imp_twoPlyQuietClosed`.
  - `onePlyQuietClosed_walk` and `twoPlyQuietClosed_walk`: exact walk-level closure invariants.
  - **`Checkmate.ChessRules.quietClosed_splicing_149`**: If `G` is 1-ply quiet-closed and every `s ∈ G` admits an opposite-starter FIDE-legal prefix (`ClockBound 149 149 0`) of clock `≤ K` with **`K ≤ 149`**, splicing at the **last** state before the next reset (`firstResetDist = some 0`) or 1 ply before quiet mate (`length = 1`, `K + 1 ≤ 150`) + global loop erasure yields an unconditional `FIDEMateReachable starter (J(s_end.placement))` for ALL `L ≤ 150`.
  - **`Checkmate.ChessRules.quietClosed_halfClock_75`**: Exact SA-18 Theorem 2 boxed-king corollary (`K ≤ 75`).
  - **`Checkmate.ChessRules.twoPlyQuietClosed_splicing_148`**: Under `TwoPlyQuietClosed G`, splicing at the last or penultimate non-mate state (`firstResetDist ∈ {some 0, some 1}` or quiet mate in `≤ 2` plies) gives unconditional FIDE closure for **`K ≤ 148`**!
  - **`Checkmate.ChessRules.twoPlyQuietClosed_halfClock_73`**: Exact SA-18 Theorem 2 2-ply check-escape bridge corollary (`K ≤ 73`).
- **Forced Early-Reset & Quiet-Diameter / Quiet-Eccentricity FIDE Splicing (`L ≤ 150`):**
  - **`Checkmate.ChessRules.forcedEarlyReset_fide_splicing`** (SA-18 Theorem 3a): If every all-quiet walk from `s` has length `≤ r` and `altPrefix.endClock 0 + r ≤ 149`, splicing lifts unconditionally.
  - **`Checkmate.ChessRules.quietDiameter_fide_splicing`**: If `altPrefix` reaches `t_join` with clock `c_new`, every non-mate quiet-reachable `s_last` (preserving needed `res ≤ s_last.rights`) admits a quiet walk `q_short` from `t_join` of length `≤ D_q` (`c_new + D_q ≤ 149`), and every quiet-reachable mate `s_m` admits a quiet walk of length `≤ D_q_mate` (`c_new + D_q_mate ≤ 150`), then replacing the first post-join quiet epoch by `q_short` + `eraseAllLoops` yields an unconditional FIDE twin mate for ALL original epoch lengths `L ≤ 150`.
  - **`Checkmate.ChessRules.quietDiameter_uniform_fide_splicing`**: Single uniform diameter `D_q` with `c_new + D_q ≤ 149`.
  - **`Checkmate.ChessRules.quietEccentricity_fide_splicing`** (SA-18 Theorem 3b): Exact finite-component quiet eccentricity `ecc` from `t_join` (when `s_join.rights ≤ t_join.rights` and `c_new + ecc ≤ 149`).

---

### Module 6: [Checkmate/NoCastleDescent.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/NoCastleDescent.lean) (`21` audited theorems)
Matches [t19_pairing_29p.md](file:///Users/computer/checkmate-work/reports/t19_pairing_29p.md) (Theorem 1 & §2.2, legal move graph omitting automatic draw rules).

- **Well-Founded Resource Measures:**
  - `Checkmate.lexLt_wf`: Pure Lean 4 core proof that `LexLt` on `Nat × Nat` (modeling `(queens, freeKnights)`) is `WellFounded`.
  - `Checkmate.lexLt_minimal_zero`: `∀ k, ¬ LexLt k (0, 0)` (base layer has zero descent exits).
  - `Checkmate.linearMeasure_strict_descent`: Dropping `queens` (non-increasing `freeKnights`) or `freeKnights` strictly decreases both `LexLt` and `linearMeasure (q, k) = 2 * q + k`.
- **No-Castling Walks & Prefix Replacement:**
  - `Walk.IsNoCastle w := (w.usedRights = Rights.empty)` and `MirrorPreservesNoCastle R` (with `mirrorPreservesNoCastle_of_eq`, `Walk.isNoCastle_mirror`, `noCastleMateReachable_imp_moveGraph`).
  - `Checkmate.ChessRules.noCastle_prefix_replacement`: Prefix replacement + `J`-reflection on no-castling walks requires zero rights assumptions on `t.rights` and preserves `IsNoCastle`.
- **Universal All-`n` Descent & Global Castling-Necessity:**
  - `NoCastleDescentSpec`: Layered decomposition `Layer : (Nat × Nat) → R.State → Prop` where no layer state is checkmate and every non-castling legal move either stays in `Layer k`, joins directly (`NoCastleJoinable`), exits to a paired advance/tree (`NoCastlePairedExit`), or strictly descends in `LexLt`.
  - `Checkmate.ChessRules.base_layer_no_descent`: Automatic elimination of the descent case at `(0, 0)`.
  - **`Checkmate.ChessRules.noCastle_layer_descent`**: Outer well-founded induction (`lexLt_wf.induction`) + inner structural induction on `suf`, proving every state in every layer is a `NoCastlePairedExit`.
  - **`Checkmate.ChessRules.noCastle_universal_pairing`**: Starting from `Layer k₀ (startFor starter)` implies `∀ p, NoCastleMateReachable starter p → NoCastleMateReachable starter (J(p))`.
  - **`Checkmate.ChessRules.global_castling_necessity`** & **`fide_global_castling_necessity`**: Exact contrapositive — if `¬ MoveGraphMateReachable starter (J(s_end.placement))`, then EVERY legal walk `w` (and every `FIDEMateGame`) reaching `s_end` MUST satisfy `w.usedRights ≠ Rights.empty`.
- **Stratified All-`n` Color Equality (`∀ n, W_0(n) = B_0(n)`):**
  - `Checkmate.MateSystem.stratum_universalPairing_and_colorEquality`, **`all_n_colorEquality`**, and **`all_n_p_colorEquality`**: Direct connection to `Checkmate.Symmetry.MateSystem` proving `W_0(n) = B_0(n)` for all `n` and `W_0(n, p) = B_0(n, p)` for all `n, p`.
  - **`Checkmate.noCastle_descent_imp_all_n_colorEquality`**: End-to-end bridge from `ChessRules` + `NoCastleDescentSpec` + `FiniteType R.Placement` directly to `M.UniversalPairing ∧ ∀ n, W_0(n) = B_0(n)`.
- **Exact SA-19 9-Layer DAG Instantiation:**
  - `SA19Node` (`start (2,4)`, `Q (1,4)`, `C (2,2)`, `QQ (0,4)`, `QC (1,2)`, `CC (2,0)`, `QQC (0,2)`, `QCC (1,0)`, `QQCC (0,0)`) and `SA19Edge`.
  - `Checkmate.sa19Edge_strict_descent`: Every SA-19 capture edge strictly drops `LexLt` and drops `2*q + k` by exactly `2`.
  - `Checkmate.sa19_terminal_layers_empty`: `CC`, `QCC`, and `QQCC` have zero surviving descent edges.
  - **`Checkmate.sa19_universal_noCastle_pairing`** & **`Checkmate.sa19_global_castling_necessity`**: Direct instantiations for any `SA19ClosureSpec`.

---

### Module 7: [Checkmate/RetrogradeDepth.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/RetrogradeDepth.lean) (`36` audited theorems)
Matches [t10_depth_and_6p.md](file:///Users/computer/checkmate-work/reports/t10_depth_and_6p.md) (Part 2) and [t26_qc_t10.md](file:///Users/computer/checkmate-work/reports/t26_qc_t10.md) (Audit 2, including the `+1`-ply `n_0 = 31` correction for `m ≤ 5`).

- **Exact FIDE 75-Move Parity & Switch-Counting Arithmetic:**
  - `fide_switch_bound_aux`, **`fide_switch_length_bound`**, `fide_switch_length_bound_sub`: Proves from strict ply-by-ply turn alternation (`ClockParity`) and FIDE clock legality (`FideClockOk`, `≤ 149` pre-move, `≤ 150` at mate) that every reset-mover color switch forces an even gap `c ≤ 148`, yielding `seq.length + switchCount (resetColors t seq) ≤ (resetCount seq + 1) * 150`.
  - `fide_switch_bound_nonfinal_aux`, **`fide_switch_length_bound_terminal_reset`**: Proves that even when a corner obstruction holds at ply `t = L - 1` and ply `L` is a terminal reset (`g2-g3#`), `(pre ++ [lastMove]).length + switchCount (resetColors t pre) ≤ (resetCount pre + 1) * 150` still holds.
  - `clockBound_imp_fideClockOk`, **`walk_switch_length_bound`**: Direct bridge from `Checkmate.Splicing.ChessRules.Walk.ClockBound 149 150 0 w`.
  - **`fide_switch_bound_sharp_witness`**: Constructive symbolic sharpness witness (`R = 2, s = 1 ⇒ L = 449 = 3 * 150 - 1`) proved without recursion blowup.
- **Pawn-File Pigeonhole, Blocking, & Corner-Obstruction Bounds:**
  - `file_pigeonhole_collisions` (`8` files) and `file_pigeonhole_seven` (`7` non-`f₀` files).
  - **`pawn_push_bound_general`**: Derives `W ≤ 6 * p - h_off - (p - h_off - 8) ∧ W ≤ 5 * p + 8 ∧ W ≤ 88` (`p ≤ 16`).
  - **`pawn_push_bound_frozen_home`**: With 1 frozen home pawn (`pb7`), derives `W ≤ 5 * (p - 1) + 7 ∧ W ≤ 82` (`p ≤ 16`).
  - **`opposing_file_push_bound`** & **`opposing_file_eq_11_forces`**: From explicit rank/capture/non-passing laws (`FilePairData`), proves `ncW + ncB ≤ 11` and that equality `11` uniquely forces `rW = 2 ∧ rB = 7 ∧ promW = true ∧ promB = true`.
  - **`eight_file_sum_88_forces_all_promote`**: Summing over all 8 files gives `≤ 88`, with equality `= 88` forcing all 16 pawns to start on home ranks and promote.
  - `corner_file_a_le_10`, `corner_obstruction_32_bound` (`W_int ≤ 81, R_int ≤ 108`), and `corner_obstruction_31_bound` (`W_int ≤ 82, C_int ≤ 26 ⇒ R_int ≤ 108`).
- **Monochromatic Run Decompositions & Forced Switch-Count Lemmas:**
  - `split_first_switch`, `runs_of_switchCount_le_1`, `runs_of_switchCount_le_2`: Structural decompositions of `List Color` into `≤ 2` or `≤ 3` monochromatic runs.
  - `min_side_captures_ge_11_32_6` and `min_side_captures_ge_11_31_5`.
  - **`forced_three_switches_R114`**: When both sides capture `≥ 11` and any 3-run split caps `capturesBy A.flip r2 ≤ 7`, forces `3 ≤ switchCount`.
  - **`forced_two_switches_of_high_W`**: When both sides capture `≥ 11` and `W > 72` (covering both `W = 88` at `R = 114` without file condition and `W ≥ 81` at `m = 5, R_int = 108`), `s ≤ 1` forces `≥ 4` stationary opponent pawn captures (`W ≤ 72`), contradiction ⇒ `2 ≤ switchCount`.
- **Headline Retrograde Depth Upper Bounds:**
  - **`m_le_5_length_bound`** & **`end_to_end_m_le_5_sequence_bound`**: `L ≤ 16,348` ⇒ **`D(m ≤ 5) ≤ 16,349`** (matching SA-26's sharp `16,348`-ply witness!).
  - `R_114_forces_tight_params`, `m_ge_6_length_bound_17247`, `m_ge_6_nofile_length_bound_17248`.
  - **`retrograde_depth_upper_bound_17248`**, **`end_to_end_m_ge_6_sequence_bound`**, **`end_to_end_m_ge_6_fileCondition_17247`**: **`L ≤ 17,247`** ⇒ **`D ≤ 17,248`** (`-450` plies below `17,698`).
  - **`retrograde_depth_nofile_upper_bound_17249`**, **`end_to_end_m_ge_6_nofile_sequence_bound`**: **`L_nofile ≤ 17,248`** ⇒ **`D_nofile ≤ 17,249`** (`-450` plies below `17,699`).
  - `retrograde_interval_summary`: Certifies exact interval arithmetic (`17248 - 16349 = 899`, `17698 - 17248 = 450`, `115 * 150 - 3 = 17247`, `115 * 150 - 2 = 17248`, `109 * 150 - 2 = 16348`, `109 * 150 - 3 = 16347`).

---

## 3. Clean Rebuild, Axiom Whitelist, & Forbidden-Token Audit Log

Executed cleanly from scratch:
```bash
cd /Users/computer/checkmate-work/lean-checkmate
/Users/computer/.elan/bin/lake clean
/Users/computer/.elan/bin/lake build
/Users/computer/.elan/bin/lake env lean Checkmate/AxiomCheck.lean
```

- **Build result:** `Build completed successfully (19 jobs)` — **0 errors, 0 warnings** (`Symmetry` 3.2s, `Splicing` 2.9s, `NoCastleDescent` 0.74s, `HalfClock` 1.1s, `TreeCert` 1.7s, `RetrogradeDepth` 1.9s, `SingleFile` 10s, `Checkmate` 0.33s).
- **Axiom whitelist audit:** **141 / 141 theorems PASS** (`12` completely axiom-free; all others strictly subsets of `[propext, Classical.choice, Quot.sound]`, **0 `sorryAx`**, **0 `Lean.ofReduceBool`**, **0 `Lean.trustCompiler`**, **0 custom axioms**).
- **Forbidden code-token scan** (`sorry`, `admit`, `axiom`, `native_decide`, `unsafe`, `implemented_by` across all 8 `.lean` library files after comment stripping): **0 hits**.

### Explicit Scope Boundary (Gate 4 — Forced vs. External Inputs)
- **Formally proved inside Lean 4:** All abstract FIDE quiet-closed / 2-ply check-escape / forced-reset / quiet-diameter splicing meta-theorems (`HalfClock.lean`); well-founded all-`n` no-castling descent, stratified `W_0(n) = B_0(n)`, Global Castling-Necessity, and SA-19's 9-node DAG strict descent (`NoCastleDescent.lean`); exact FIDE 75-move switch-counting arithmetic, 8-file/7-file pigeonhole, opposing-file blocking & promotion forcing, monochromatic run decompositions, forced `s ≥ 3` / `s ≥ 2` switch theorems, and the exact ceilings `L ≤ 17,247` (`D ≤ 17,248`), `L_nofile ≤ 17,248` (`D_nofile ≤ 17,249`), and `L(m ≤ 5) ≤ 16,348` (`D(m ≤ 5) ≤ 16,349`) (`RetrogradeDepth.lean`).
- **Discharged externally by verified computational tracks:** Concrete chess-board graph closures (`t18_fide_30p` / `t06_fide_lift`), the 1.032B-target no-castling move-graph layer tables (`t19_pairing_29p`), `Checkmate-Census` (`m ∈ {3, 4}`) and `Checkmate-Five` (`m = 5` corner-obstruction dichotomy), and concrete chess pawn-block / non-pawn-count instantiations of the abstract chess hypotheses (`t10_depth_and_6p` / `t26_qc_t10`).
