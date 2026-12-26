# Lean 4 Formalization Report (`SA-13`)

> Historical Archive Notice (Dec 26, 2026): This report documents the early Wave 1/2 Lean 4 formalization (`4` modules, `70` audited theorems). It has been superseded by the unified pure-core Lean `4.37.1` suite in [`lean-checkmate/`](../lean-checkmate/) (`31` `.lean` files, `28` library modules, `42,762` lines, `2,894` explicit source declarations, `61` Lake jobs, `1,302/1,302` `#print axioms`) documented in [`reports/closure/c13_lean_board_only_master.md`](closure/c13_lean_board_only_master.md) and audited by [`C15`](closure/c15_independent_cleanroom_verifier.md) (`PASS`).

**Project Root:** [`lean-checkmate/`](../lean-checkmate/)
**Toolchain:** `leanprover/lean4:v4.37.1` (`Lean 4.37.1`, `Lake 5.0.0`, pure Lean 4 core — zero external/Mathlib dependencies)
**Build & Axiom Status:** **PASS** — `lake clean && lake build` succeeds cleanly (0 errors, 0 warnings); **0 `sorry`**, **0 custom axioms**, **0 `native_decide`** across all 70 audited theorems in `Checkmate/AxiomCheck.lean` (standard Lean axioms `[propext, Classical.choice, Quot.sound]` only).

---

## 1. File Inventory

| File | Purpose |
|---|---|
| [lean-toolchain](../lean-checkmate/lean-toolchain) | Pins `leanprover/lean4:v4.37.1` |
| [lakefile.toml](../lean-checkmate/lakefile.toml) | Pure-core `Checkmate` library target |
| [Checkmate.lean](../lean-checkmate/Checkmate.lean) | Root aggregator importing all four modules |
| [Checkmate/Symmetry.lean](../lean-checkmate/Checkmate/Symmetry.lean) | Involution accounting, strict conjecture hierarchy & counterexamples, fixed-point-free involution parity criterion, exclusive-class cancellation, placement-vs-full-state distinction |
| [Checkmate/Splicing.lean](../lean-checkmate/Checkmate/Splicing.lean) | Abstract chess transition system `ChessRules`, move-graph prefix replacement, full FIDE rules (75-move quiet clock with mate precedence on ply 150, 5-fold repetition ban, FIDE Art. 5.2.2 dead-position exclusion), single-cycle & global/two-sided loop erasure, clock-and-repetition-aware splicing, `1.f3` 135/136 timing corollary, exact terminal-rights transfer & downward closure |
| [Checkmate/SingleFile.lean](../lean-checkmate/Checkmate/SingleFile.lean) | Explicit 8×8 single-file checkmate geometry, edge-file & two-shape classification (`Corner` + `BelowCorner`), exact local count `4·C(5, k−1) + 6·C(3, k−2)` (total 176), six-pawn capture-budget obstruction (`15 > 14`), exact admissible count `N(k)` summing to `172` per winner (`344` combined) |
| [Checkmate/TreeCert.lean](../lean-checkmate/Checkmate/TreeCert.lean) | Inductive finite continuation-tree certificates (`joined`, `captureExit`, `alreadyPaired`, `branch`), full FIDE Meta-Soundness Theorems (`certTree_sound`, `root_family_sound`, `certTree_exactRights_sound`), and concrete non-vacuity witness `toyRules` |
| [Checkmate/AxiomCheck.lean](../lean-checkmate/Checkmate/AxiomCheck.lean) | Exhaustive `#print axioms` audit script covering all 70 main theorems |

---

## 2. Module-by-Module Exact Theorem Summary & Prose-to-Theorem Lock (Gate 2)

### Module 1: `Checkmate/Symmetry.lean`
Matches `guide/01-Goal.md` (lines 13–29), `guide/04-Open.md` (§3, lines 15–18), and `proofs/F3.md` (lines 9–21).

- **Fixed-Point-Free Involution Criterion:**
  - `Checkmate.FiniteType.card_involution`: Any involution `J` (`J (J x) = x`) preserves cardinalities of decidable subsets of a finite type `FiniteType α`.
  - `Checkmate.FiniteType.even_card_of_fpf_involution`: Any `J`-invariant subset `S` of a finite type under a fixed-point-free involution `J` (`∀ x, J x ≠ x`) satisfies `2 ∣ F.card S`.
- **Pairing Partition & Identities (`MateSystem`):**
  - `Checkmate.MateSystem.J_fpf`: Color-swapping (`winner (J x) = (winner x).flip`) forces `∀ x, J x ≠ x`.
  - `W_eq_P_add_U`: `M.W = M.P + M.U`
  - `B_eq_P_add_V`: `M.B = M.P + M.V`
  - `total_eq`: `M.W + M.B = 2 * M.P + M.U + M.V`
  - `diff_eq`: `(M.W : Int) - (M.B : Int) = (M.U : Int) - (M.V : Int)`
- **Exact Characterizations & Strict Hierarchy:**
  - `universalPairing_iff`: `M.UniversalPairing ↔ M.U = 0 ∧ M.V = 0`
  - `colorEquality_iff`: `M.ColorEquality ↔ M.U = M.V`
  - `evenTotal_iff`: `M.EvenTotal ↔ 2 ∣ (M.U + M.V)`
  - `universalPairing_imp_colorEquality`: `UniversalPairing → ColorEquality`
  - `colorEquality_imp_evenTotal`: `ColorEquality → EvenTotal`
  - `colorEquality_of_exclusive_involution`: An involution `K` swapping White-exclusive and Black-exclusive mates forces `W = B` even if `U > 0` (`04-Open.md` §3).
- **Explicit Separation Counterexamples:**
  - `sep_colorEquality_not_universalPairing`: Concrete `Fin 4` model (`P = 0, U = 1, V = 1`, `W = B = 1`).
  - `sep_evenTotal_not_colorEquality`: Concrete `Fin 4` model (`P = 0, U = 2, V = 0`, `W + B = 2`, `W ≠ B`).
  - `sep_not_evenTotal`: Concrete `Fin 2` model (`P = 0, U = 1, V = 0`, `W + B = 1`).
- **Full-State vs Placement-Only Distinction (`F3.md` line 20):**
  - `no_placement_twin_imp_no_full_twin` and counterexample `no_full_twin_not_imp_no_placement_twin`.

---

### Module 2: `Checkmate/Splicing.lean`
Matches `guide/01-Goal.md` (lines 9–11, 30–35), `guide/04-Open.md` (§2), `proofs/F3.md` (lines 41–48), `proofs/Mirror-Proof.md` (lines 27–47), and `proofs/Knight-Defense.md` (lines 70–79).

- **Abstract Transition System (`ChessRules`):**
  - Full state `FullState Placement EP` tracks `(placement, turn, rights, ep)` with 4-bit castling mask `Rights` (`wk, wq, bk, bq`).
  - Explicit chess laws (checked non-vacuous via `toyRules` in `TreeCert.lean`): mirror involution `J` commuting with `LegalStep`, `isReset`, `isMate`; castling-rights transition `usedRights m ≤ s.rights ∧ s'.rights = s.rights ∩ keepMask m` and `usedRights m ∩ keepMask m = ∅`; step transfer across matching `(placement, turn)` with sufficient rights and immediate ep compatibility; no legal move from checkmate and castling-rights invariance of checkmate; irreversibility measure `progress` (`progress_nondec`, `progress_reset_lt`).
  - FIDE Article 5.2.2 dead positions are *defined* (`isDead s := ¬ ∃ s_end, Nonempty (Walk s s_end) ∧ isMate s_end`), yielding `not_isDead_of_walk_to_mate` and `FIDEMateGame.no_dead_state` as theorems.
  - FIDE 75-move rule with mate precedence on ply 150 is formalized via `Walk.ClockBound 149 150 0 w` (every non-final ply `≤ 149`, final mating ply `≤ 150`); 5-fold repetition ban via `Walk.FiveFoldOk` (`∀ x, w.repCount x < 5`); proved `mate_occurs_once` (`w.repCount s_end = 1`).
- **Loop Erasure Lemmas:**
  - `Walk.no_reset_in_cycle`: Every closed walk `cyc : Walk R s s` returning to the exact same `FullState` is reset-free (`cyc.allQuiet`), derived directly from `progress` irreversibility.
  - `Walk.cycle_endClock`: `cyc.endClock c₀ = c₀ + cyc.length`.
  - `Walk.erase_cycle`: Deleting a nonempty cycle `cyc` from `p ++ cyc ++ q` yields `p ++ q` with identical start/end `FullState`, strictly shorter length (`erased.length < orig.length`), strictly smaller quiet clock after the cycle (`p.endClock c₀ < (p ++ cyc).endClock c₀`), non-increasing final quiet clock, preserved `ClockBound`, non-increasing `repCount` everywhere, and strictly smaller `repCount` at `s`.
  - `Walk.eraseAllLoops`: Constructively reduces any walk to a duplicate-free (`Nodup`, hence `repCount ≤ 1 < 5`) walk with `≤` length, `≤` end clock, and preserved `ClockBound`.
  - `Walk.twoSided_loop_erasure`: Erasing loops separately on each side of a join preserves the join state `s`, preserves `ClockBound 149 150 0`, and bounds every state's multiplicity by `≤ 2 < 5` (`Knight-Defense.md` line 78).
- **Prefix Replacement & Splicing Theorems:**
  - `moveGraph_prefix_replacement`: Move-graph splicing + reflection via `J` (`01-Goal.md` lines 11, 32), requiring `suf.usedRights ≤ t.rights` and `suf.EpCompat t` (note: empty suffix requires `t.ep = s.ep` to exclude spurious en passant escapes at mate; nonempty suffix only requires `t.ep = s.ep` if the first move is an en passant capture, matching `F3.md` line 43).
  - `fide_direct_splicing`: Direct FIDE splicing *without* modifying the walk, under explicit `ClockAdequate` (`c_new ≤ c_orig`, OR `firstResetDist = some d ∧ c_new + d ≤ 149`, OR `firstResetDist = none ∧ c_new + suf.length ≤ 150`) AND the explicit repetition-safety hypothesis `∀ x, altPrefix.repCount x + suf'.states.tail.count x < 5`.
  - `fide_splicing_with_loop_erasure`: Full FIDE splicing using `eraseAllLoops`, discharging repetition safety unconditionally (`repCount ≤ 1 < 5`) under `ClockAdequate` (`F3.md` line 45, `Mirror-Proof.md` line 46).
  - `f3_clock_corollary`: Exact `1.f3` timing bound (`altPrefix.endClock 0 = 14`, with first reset after `d ≤ 135` quiet plies OR quiet mate within `≤ 136` plies, `F3.md` line 47).
- **Castling-Rights Exact Transfer & Downward Closure (`Knight-Defense.md` lines 70–79):**
  - `exact_terminal_rights_eq` & `fide_exact_rights_splicing`: Reserving `suf.usedRights ∪ s_end.rights` produces a FIDE twin matching the exact reflected full state `R.mirrorState s_end` (including surviving terminal castling rights).
  - `downward_closure_terminal_rights` & `downward_closure_terminal_mate_rights`: Under opening drop-excursion capability, reachable terminal castling masks are downward closed in the move graph.
  - `fide_downward_closure_terminal_rights`: Explicit FIDE-aware downward closure requiring `ClockBound 149 149 0 excursion` and `ClockAdequate 0 (excursion.endClock 0) G.walk` (matching the explicit replay check in `rights.py`, `Knight-Defense.md` line 78).

---

### Module 3: `Checkmate/SingleFile.lean`
Matches `proofs/Single-File-Proof.md` (lines 1–45).

- **Explicit 8×8 Local Checkmate Geometry (`IsSingleFileMateGeom`):**
  - Distinct squares, checking White pawn on reachable checking rank `3..7` (`2 ≤ wp.rank ≤ 6`), non-adjacent kings, White pawn checks Black king, every neighbor of Black king either holds a Black pawn on file `pf` or is attacked by White (`wk` or `wp`), no Black pawn captures `wp`.
- **Derived Geometric Theorems (pure proofs, no brute-force over all 64³×8×64 states):**
  - `wp_attacks_no_bk_neighbor`: Checking pawn attacks none of the 8 neighbors of `bk`.
  - `wk_defends_wp`: `kingAdj wk wp = true`.
  - `bk_on_edge_file`: `bk.file = 0 ∨ bk.file = 7`.
  - `aFile_classification`: Exact partition of a-file solutions into `IsCornerA` (2 king positions × 32 masks) and `IsBelowCornerA` (3 ranks × 8 masks), with h-file deduced by horizontal reflection `isSingleFileMateGeom_flip`.
  - `mem_allGeomMates_iff`, `allGeomMates_nodup`, `allGeomMates_length`: Exact bijection between `IsSingleFileMateGeom` and the 176-element duplicate-free enumeration `allGeomMates`.
  - `geom_count_pos`: Every local geometry has `≥ 1` Black pawn (so `pf` is canonical, zero overcounting of 0-pawn boards).
  - `wk_not_checked_by_bp`: White's king is always two files away from `pf`, hence never in check from a Black pawn.
  - `geomCount_eq_formula`: Exact local-geometry count `4·C(5, k−1) + 6·C(3, k−2)` for all `k : Nat` (sums to `176`, with `4` blocked corner diagrams at `k = 6`).
- **Six-Pawn Capture-Budget Obstruction (`Single-File-Proof.md` lines 35–37):**
  - `edgeFileCaptures_lower_bound`: Moving `k` pawns from `k` distinct starting files onto file `0` or `7` requires at least `k(k−1)/2` captures (`k * (k - 1) ≤ 2 * edgeFileCaptures target origFiles`).
  - `six_pawn_capture_obstruction` & `six_pawn_exceeds_budget`: At `k = 6`, at least `15` captures are required, exceeding the `16 - 2 = 14` lost attacker pieces (promotion preserves piece count).
- **Exact Admissible Formula & Totals:**
  - `admissibleCount_eq_N`: Exact admissible count equals `N(k) = 4·C(5, k−1) + 6·C(3, k−2)` for `1 ≤ k ≤ 5` and `0` otherwise (`k = 0` and `k ≥ 6`).
  - `N_values`: `N 0 = 0, N 1 = 4, N 2 = 26, N 3 = 58, N 4 = 58, N 5 = 26, N 6 = 0`.
  - `N_total_172` & `allAdmissibleMates_length`: `N(1)+...+N(6) = 172` per winner.
  - `bothWinners_admissible_total`: `344` combined across both winners.
- **Explicit Scope Boundary (Gate 2 & Gate 4):**
  - The Lean proof certifies the exact upper count (local 8×8 geometry + capture-budget feasibility = 172 per winner / 344 combined). Attainability of all 344 placements by legal ordinary White-first games is certified externally by `Single-File-Mates.pgn` / `verify_stacks.py`.

---

### Module 4: `Checkmate/TreeCert.lean`
Matches `guide/04-Open.md` (lines 7, 34), `proofs/Mirror-Proof.md` (lines 27–47), and `proofs/Knight-Defense.md` (lines 76–78).

- **Finite Certificate Tree (`CertTree` & `ValidTree`):**
  - Nodes keyed by `(placement, turn, reserved, ep, starterNeeded, minClock)`.
  - Leaves: `joined altMoves`, `captureExit`, `alreadyPaired`.
  - Internal node `branch children`: forbids premature mate (`¬ R.isMate s`) and requires coverage of every legal step `m` satisfying `MoveCompatWithReserved key.reserved m` (`usedRights m ≤ reserved ∧ reserved ≤ usedRights m ∪ keepMask m`), updating child `reserved := key.reserved ∩ keepMask m` and `minClock := stepClock m key.minClock`.
  - `step_reserved_invariant`: Proves that for *every* legal step (castling or non-castling), exact future used rights update cleanly via `∩ keepMask m` without needing castling to be absent at expanded nodes.
- **Meta-Soundness Theorems:**
  - `certTree_sound`: If `ValidTree` holds for root `key` (`starterNeeded = starter.flip`), then every FIDE-clock-valid game from `startFor starter` reaching `s` (matching `placement, turn, ep`, `minClock ≤ origClock`) and continuing via `suf` (`suf.usedRights = key.reserved`) to mate `s_end` either visits a `CaptureExit`/`AlreadyPaired` state or yields a full FIDE twin mate reaching `J(s_end.placement)`.
  - `root_family_sound`: Quantifying over all `res ≤ possibleRights` at `minClock = 0` with empty escape classes yields unconditional FIDE twin reachability for every mating continuation through the root (`Mirror-Proof.md` lines 27–47).
  - `certTree_exactRights_sound`: Refined `ValidExactTree` reserving `suf.usedRights ∪ s_end.rights` yields a FIDE twin reaching the exact reflected full state `R.mirrorState s_end` (`Knight-Defense.md` lines 76–78).
- **Non-Vacuity / Consistency Witness:**
  - `toyRules`, `toyRules_inhabited_fide_mate`, `toyRules_certTree_demo`, `toyRules_certTree_sound_demo`: Concrete finite instance of `ChessRules` with an actual `FIDEMateGame`, valid `CertTree.branch`, and end-to-end instantiation of `certTree_sound`.

---

## 3. Clean Build & Axiom Audit Log

Verified via clean rebuild:
```bash
(cd lean-checkmate && lake clean && lake build && lake env lean Checkmate/AxiomCheck.lean)
```

- **Build result:** `Build completed successfully` (0 errors, 0 warnings).
- **Forbidden token audit (`sorry`, `admit`, `axiom`, `native_decide`, `unsafe`, `implemented_by`):** 0 matches across all library files.
- **Axioms reported across all 70 main theorems:** exclusively subsets of `{propext, Classical.choice, Quot.sound}` (with several core theorems axiom-free or `[propext]`-only).
