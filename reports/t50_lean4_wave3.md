# Lean 4 Wave-3 Formalization Report (`SA-50`)

**Project Root:** `/Users/computer/checkmate-work/lean-checkmate`  
**Toolchain:** `leanprover/lean4:v4.37.1` (`Lean 4.37.1`, `Lake 5.0.0`, pure Lean 4 core — zero external/Mathlib dependencies)  
**Build & Axiom Status:** **PASS** — `lake clean && lake build` succeeds cleanly across all **27 jobs** (**0 errors, 0 warnings**); **0 `sorry`**, **0 `admit`**, **0 custom axioms**, **0 `native_decide`**, **0 `unsafe`/`implemented_by`** across all **226 audited theorems** (`70` Wave-1 + `71` Wave-2 + **`85` new Wave-3** theorems) in [AxiomCheck.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/AxiomCheck.lean) (full axiom log saved at [lean4_axioms_wave3.txt](file:///Users/computer/checkmate-work/reports/lean4_axioms_wave3.txt): **29 completely axiom-free** [`12` Wave-1/2 + `17` Wave-3], remaining `197` strictly subsets of `{propext, Classical.choice, Quot.sound}`).  
**Wave-1 & Wave-2 Integrity:** All seven prior library modules (`Symmetry.lean`, `Splicing.lean`, `SingleFile.lean`, `TreeCert.lean`, `HalfClock.lean`, `NoCastleDescent.lean`, `RetrogradeDepth.lean`) left 100% untouched; pristine repo `/Users/computer/checkmate-research/check.py` verified PASS.

---

## 1. File Inventory (Wave 1 + Wave 2 + Wave 3 — 10,532 Lines Total)

| File | Lines | Status | Purpose |
|---|---:|---|---|
| [Checkmate.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate.lean) | 11 | Updated (+4 imports) | Root aggregator importing all 11 library modules |
| [Symmetry.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Symmetry.lean) | 596 | Untouched (Wave 1) | Involution accounting, strict conjecture hierarchy, FPF parity, exclusive cancellation |
| [Splicing.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Splicing.lean) | 1,400 | Untouched (Wave 1) | `ChessRules`, `Walk`, FIDE 75-move + 5-fold + dead-position rules, loop erasure, splicing, exact rights |
| [SingleFile.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/SingleFile.lean) | 1,199 | Untouched (Wave 1) | 8×8 single-file geometry, 6-pawn capture obstruction, exact 172/344 admissible counts |
| [TreeCert.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/TreeCert.lean) | 635 | Untouched (Wave 1) | Finite continuation-tree certificates, meta-soundness, `toyRules` non-vacuity witness |
| [HalfClock.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/HalfClock.lean) | 726 | Untouched (Wave 2) | Quiet-closed (`K ≤ 149` / `≤ 75`), 2-ply check-escape (`K ≤ 148` / `≤ 73`), forced reset, quiet-diameter/eccentricity FIDE splicing |
| [NoCastleDescent.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/NoCastleDescent.lean) | 571 | Untouched (Wave 2) | Well-founded `(queens, freeKnights)` descent, `W_0(n) = B_0(n)`, `W_0(n,p) = B_0(n,p)`, SA-19 9-layer DAG |
| [RetrogradeDepth.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/RetrogradeDepth.lean) | 1,061 | Untouched (Wave 2) | FIDE 75-move switch-counting bound, file pigeonhole, corner obstruction, `D ≤ 17,248`, `D_nofile ≤ 17,249`, `D(m ≤ 5) ≤ 16,349` |
| **[FideLoopErasure.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/FideLoopErasure.lean)** | **1,631** | **NEW (Wave 3)** | **Explicit FIDE 75-move clock traces + ply-150 checkmate precedence, `maxRep` 5-fold equivalence, zero-reset segments & cross-reset disjointness, strict clock-maximum non-increase under `eraseAllLoops`, suffix-only & global splice-plus-loop-erasure theorems, verbatim-splice 5-fold CEX & ply-150 precedence witnesses** |
| **[InvariantDefense.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/InvariantDefense.lean)** | **755** | **NEW (Wave 3)** | **Abstract two-player capture-budget safety games, concrete closed invariants, sound abstract-interpretation & coarsening BFS closure (`t12` 730-state 3-Captures & `t34` 4-Captures backbone), bounded-depth opening tree + abstract BFS composition, mirror both-colors transfer, threshold monotonicity (`4-Cap ⇒ 3-Cap`), non-vacuity witness** |
| **[CastlingNecessity.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CastlingNecessity.lean)** | **757** | **NEW (Wave 3)** | **Path-level castling execution equivalences (`ExecutesCastle ↔ usedRights ≠ empty ↔ 0 < castleCount ↔ HasCastlingSplit`), doubly-stratified `(n, p)` bridge from `NoCastleDescent`, global path-level castling-necessity corollaries, `M = M₀ ⊔ M_forced` asymmetry reduction, SA-19 Theorem 2 obstruction & Gate-4 separation witnesses** |
| **[Partition30p13p.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Partition30p13p.lean)** | **931** | **NEW (Wave 3)** | **Exact 8-file `Shape13` (`168` valid shapes), constructive derivation of the `27 = 23 ⊔ 4` Home shapes, kernel-verified 54-shape catalogue (`25 + 20 = 45` interruption shapes, `9` Home-only, `2,159 + 2,032 = 4,191` branches, `820,125,000 + 482,940,000 + 195,525,000 = 1,498,590,000` layouts), exact `Q1 ⊔ Q2 ⊔ Q3 ⊔ Q4` partition & completeness theorem yielding `W(30, 13) = B(30, 13)`, exact Q3/Q4 ledger identities** |
| [AxiomCheck.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/AxiomCheck.lean) | 259 | Updated (+85 checks) | Exhaustive `#print axioms` audit across all **226** main theorems |

---

## 2. Module-by-Module Exact Theorem Inventory & Gate-2 Prose-to-Theorem Lock

Every English statement below matches the exact Lean theorem signature and hypotheses verbatim (zero dropped assumptions, zero paraphrase inflation).

### Module 8: [Checkmate/FideLoopErasure.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/FideLoopErasure.lean) (`23` audited theorems; `0` axiom-free, all strictly subsets of `{propext, Classical.choice, Quot.sound}`)
Matches [t01_interruption_abcd.md](file:///Users/computer/checkmate-work/reports/t01_interruption_abcd.md), [t02_interruption_efgh.md](file:///Users/computer/checkmate-work/reports/t02_interruption_efgh.md) (§3.3), [t04_home_postD.md](file:///Users/computer/checkmate-work/reports/t04_home_postD.md) (§2), [t23_qc_t04.md](file:///Users/computer/checkmate-work/reports/t23_qc_t04.md) (§2.3), [t39_qc_t02.md](file:///Users/computer/checkmate-work/reports/t39_qc_t02.md) (§2.4), and [t40_qc_t01.md](file:///Users/computer/checkmate-work/reports/t40_qc_t01.md) (§3.2, §5.3), extending `Checkmate.Splicing` (`ChessRules`, `Walk`, `FIDEMateGame`, `eraseAllLoops`).

- **Explicit FIDE 75-Move Rule & Checkmate Precedence at Ply 150:**
  - `ChessRules.Walk.clockBound_iff_clocks` & `clockBound_iff_maxNonFinal_and_end`: Exact equivalence `ClockBound M₁ M₂ c₀ w ↔ (∀ c ∈ w.nonFinalClocks c₀, c ≤ M₁) ∧ w.endClock c₀ ≤ M₂ ↔ w.maxNonFinalClock c₀ ≤ M₁ ∧ w.endClock c₀ ≤ M₂`.
  - `ChessRules.Walk.fide75_iff_explicit`: `ClockBound 149 150 0 w ↔ w.maxNonFinalClock 0 ≤ 149 ∧ w.endClock 0 ≤ 150`.
  - **`ChessRules.Walk.mate_precedence_at_ply_150`**: Any legal walk `w : Walk (startFor starter) s_end` with `R.isMate s_end`, `w.maxNonFinalClock 0 ≤ 149`, exact terminal clock **`w.endClock 0 = 150`**, and `w.FiveFoldOk` constructs a valid `R.FIDEMateGame starter s_end` (checkmate takes precedence at ply 150).
  - `ChessRules.Walk.nonFinal_150_violates_fide75`: Reaching halfmove clock `c ≥ 150` at ANY non-final state (`c ∈ w.nonFinalClocks 0`) strictly violates `ClockBound 149 150 0 w`.
- **Exact 5-Fold Repetition & Zero-Reset Segment Decomposition:**
  - `ChessRules.Walk.repCount_le_maxRep`, **`fiveFoldOk_iff_maxRep_lt_five`** (`w.FiveFoldOk ↔ w.maxRep < 5`), and **`nodup_iff_maxRep_eq_one`** (`w.states.Nodup ↔ w.maxRep = 1`, with `1 ≤ w.maxRep`).
  - `ChessRules.Walk.flatten_resetSegments`: Flattening `w.resetSegments` recovers `w.states` verbatim.
  - **`ChessRules.Walk.disjoint_states_across_reset`**: Across any reset move `m` (`R.isReset m = true`), no full state visited before `m` can ever occur after `m` (derived from `progress_nondec` and `progress_reset_lt`).
  - **`ChessRules.Walk.nodup_iff_all_resetSegments_nodup`**: Global state uniqueness `w.states.Nodup` holds if and only if every maximal zero-reset segment `seg ∈ w.resetSegments` is duplicate-free (`seg.Nodup`).
- **Strengthened Global Loop Erasure (`eraseAllLoops`):**
  - **`ChessRules.Walk.eraseAllLoops_maxNonFinalClock_le`** & **`eraseAllLoops_maxClock_le`**: For EVERY initial clock `c₀`, `(eraseAllLoops w).1` non-increases BOTH `maxNonFinalClock c₀` and `maxClock c₀` (not merely `endClock c₀`), preserving all non-draw and ply-150 checkmate-precedence bounds.
  - **`ChessRules.Walk.eraseAllLoops_maxRep_and_segments`**: `(eraseAllLoops w).1` satisfies `maxRep = 1`, `FiveFoldOk`, and `∀ seg ∈ resetSegments, seg.Nodup`.
  - **`ChessRules.Walk.eraseAllLoops_strictly_shorter_of_dup`**: If `¬ w.states.Nodup`, then `(eraseAllLoops w).1.length < w.length`.
  - **`ChessRules.Walk.eraseAllLoops_fide_mate_game`**: Packages legality, endpoint/checkmate preservation, `Nodup`, segment-`Nodup`, `maxRep = 1`, `length ≤`, and `maxNonFinalClock`/`endClock`/`maxClock ≤` into an explicit `FIDEMateGame`.
- **Suffix-Only & Global Splice-Plus-Loop-Erasure Theorems (`t01`/`t02`/`t04`/`t18`/`t29`):**
  - `ChessRules.Walk.suffixLoopErase_properties` & `suffixLoopErase_fiveFoldOk`: Keeping prefix `p` untouched and erasing loops only inside suffix `q` (`suffixLoopErase p q := p.append (eraseAllLoops q).1`) non-increases `length`, `endClock`, and `maxNonFinalClock`, preserves every `ClockBound M₁ M₂ c₀`, bounds `repCount x ≤ p.repCount x + 1` and **`maxRep ≤ p.maxRep + 1`**, and guarantees `FiveFoldOk` whenever `p.maxRep ≤ 3` (yielding `≤ 3 < 5` for `t02`/`t04`'s `maxRep ≤ 2` certificates, and `≤ 4 < 5` up to `p.maxRep = 3`).
  - **`ChessRules.fide_suffix_loop_erasure_splicing`** & **`fide_suffix_loop_erasure_exactRights_splicing`**: Under `ClockBound 149 150 0 (origPrefix ++ suf)`, `R.isMate s_end`, `ClockBound 149 149 0 altPrefix`, `altPrefix.maxRep ≤ 3`, matching `(placement, turn)`, `suf.EpCompat t`, and `ClockAdequate`: the first (under `suf.usedRights ≤ t.rights`) produces `∃ t_end (G : R.FIDEMateGame starter t_end), t_end.placement = R.mirrorPlacement s_end.placement ∧ G.walk.maxRep ≤ altPrefix.maxRep + 1 ∧ G.walk.length ≤ altPrefix.length + suf.length`, and the second (under exact `t.rights = Rights.union suf.usedRights s_end.rights`) produces `∃ G : R.FIDEMateGame starter (R.mirrorState s_end), G.walk.maxRep ≤ altPrefix.maxRep + 1 ∧ G.walk.length ≤ altPrefix.length + suf.length` (landing at the exact reflected full state `R.mirrorState s_end`).
  - **`ChessRules.fide_global_loop_erasure_splicing_complete`**: Requires ZERO repetition cap on `altPrefix` (compressing arbitrary 3-/4-fold prefixes such as the 134 high-rep prefixes in `t01_games.csv`), producing an explicit `FIDEMateGame` twin with `G.walk.states.Nodup`, `∀ seg ∈ G.walk.resetSegments, seg.Nodup`, `G.walk.maxRep = 1`, `G.walk.maxNonFinalClock 0 ≤ 149`, `G.walk.endClock 0 ≤ 150`, and `G.walk.length ≤ altPrefix.length + suf.length`.
- **Concrete Separation & Precedence Witnesses:**
  - **`Checkmate.verbatim_splice_fivefold_counterexample`**: Concrete inhabited `loopDemoRules` proving all 16 explicit conjuncts: `loopDemoRules.isMate (ds .mateW .black)`, `ClockBound 149 150 0 orig ∧ orig.maxRep = 4 ∧ orig.FiveFoldOk`, `ClockBound 149 149 0 demoAltPrefix ∧ demoAltPrefix.endClock 0 = 1 ∧ demoOrigPrefix.endClock 0 = 1 ∧ demoAltPrefix.maxRep = 1`, verbatim splice failure (`verbatim.repCount (ds .hubB .black) = 5 ∧ ¬ verbatim.FiveFoldOk`), suffix loop-erasure success (`ClockBound 149 150 0 sufErased ∧ sufErased.maxRep = 2 ∧ sufErased.FiveFoldOk`), and global loop-erasure success (`ClockBound 149 150 0 globErased ∧ globErased.maxRep = 1 ∧ globErased.FiveFoldOk`).
  - **`Checkmate.ply150_mate_precedence_witness`**: Concrete inhabited `ply150ChainRules` witnessing `(∃ s_end (G : FIDEMateGame Color.white s_end), G.walk.endClock 0 = 150 ∧ G.walk.maxNonFinalClock 0 = 149 ∧ G.walk.maxRep = 1)` AND `(∃ s_bad w_bad, w_bad.length = 151 ∧ ¬ ply150ChainRules.isMate s_bad ∧ 150 ∈ w_bad.nonFinalClocks 0 ∧ ¬ ClockBound 149 150 0 w_bad)`.

---

### Module 9: [Checkmate/InvariantDefense.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/InvariantDefense.lean) (`19` audited theorems; `11` completely axiom-free, `8` using standard axioms only)
Matches [t12_audit_3cap.md](file:///Users/computer/checkmate-work/reports/t12_audit_3cap.md) (`Verify.py` `1,192,225` opening nodes -> `44` handoff shapes -> `730`-state abstract invariant BFS at `T = 29`) and `t34_four_captures` (`verify4_abstract.cpp` at `T = 28`).

- **Capture-Budget Two-Player Safety Semantics (`SafetyGame`):**
  - `IsDrawExit T s := G.pieces s ≤ T` (immediate draw at capture `N` even if that capture checkmates, matching `Three-Captures.md:5` and `t12_audit_3cap.md` §1.3 verbatim); `IsDefeat T s := T < G.pieces s ∧ G.isDefCheckmated s`.
  - `infiniteHorizonSafeAtt_of_drawExit`, `safeFromAtt_mono_horizon`, **`safeFromAtt_mono_threshold`**, **`infiniteHorizonSafeAtt_mono_threshold`**, and **`infiniteHorizonSafeDef_mono_threshold`**: Monotonicity in horizon and draw threshold (`T₁ ≤ T₂` transfers safety from `T₁` to `T₂`, so Four-Captures `T = 28` strictly implies Three-Captures `T = 29`).
  - **`strategy_sound_imp_safeFromAtt`** & **`strategy_infinite_sound_imp_safe`**: Negating the inductive adversarial win-tree `AttackerWinsAgainst T σ k s` against an explicit concrete Defender policy `σ : CState → Option CState` for all `k : Nat` implies `InfiniteHorizonSafeAtt T s`.
- **Concrete & Abstract-Interpretation Invariant BFS Soundness:**
  - **`concreteInvariant_infinite_horizon`** & **`concretePolicyInvariant_strategy_sound`**: Any closed concrete invariant `I` guarantees defeat avoidance for ALL finite horizons `k : Nat`.
  - `abstract_coarsening_strengthens_adversary`: Formalizes monotonicity of concretization (`γ a ⊆ γ a'`: weakening constraints such as dropping `forbid_black` bits only strengthens the adversary).
  - **`abstractBFS_infinite_horizon`** & **`abstractBFS_stateful_strategy_sound`**: Given ANY finite list `bfs.states : List D.AState` satisfying `ClosedAbstractBFS G D T` (where for every `a ∈ states`, concrete `c` with `D.γ a c`, and legal `AttStep c c₁`, either `IsDrawExit T c₁` or `¬ IsDefeat T c₁` and `policy a c₁ = some c₂` with `DefStep c₁ c₂` reaching either `IsDrawExit T c₂` or some `a_raw` with `D.γ a_raw c₂` and `D.coarsen a_raw ∈ states`), Defender avoids defeat for **ALL finite horizons `k : Nat`** (`G.InfiniteHorizonSafeAtt T c`) AND Attacker can NEVER win against `bfs.policy` at any horizon `k : Nat` (`¬ AttackerWinsAgainstBFS bfs k a c`).
- **Opening Tree Composition & Color-Mirror Transfer:**
  - **`opening_plus_abstractBFS_infinite_horizon_att`** & **`opening_plus_abstractBFS_infinite_horizon_def`**: Composing ANY bounded-depth finite opening tree (`ValidOpeningAtt` / `ValidOpeningDef` of depth `d`, modeling `Verify.py` depth `≤ 16`) whose non-draw leaves hand off to a closed finite abstract invariant BFS yields infinite-horizon defeat avoidance (`∀ k, SafeFromAtt T k s` / `SafeFromDef T k s`).
  - `mirror_transfer_safeFromAtt` & **`both_colors_defense_of_mirror`**: Formalizes `t12_audit_3cap.md` §1.2 — certifying White defense from standard White-first `startW` (`start == '-'`) and from mirrored Black-first `sym.J startB` (`start != '-'`) proves BOTH White and Black avoid defeat for ALL finite horizons `k : Nat` from the standard starting array.
  - **`threeCaptures_both_colors_infinite_horizon`** (`T = 29`), **`fourCaptures_both_colors_and_implies_threeCaptures`** (`T = 28 ⇒ T = 29`), and concrete inhabited non-vacuity witness **`toySafety_infinite_horizon_demo`** (3-state `[m32, m31, m30]` closed abstract BFS).

---

### Module 10: [Checkmate/CastlingNecessity.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CastlingNecessity.lean) (`18` audited theorems; `0` axiom-free, all strictly subsets of `{propext, Classical.choice, Quot.sound}`)
Matches [t19_pairing_29p.md](file:///Users/computer/checkmate-work/reports/t19_pairing_29p.md) (Theorems 1 & 2) and [t22_qc_t19.md](file:///Users/computer/checkmate-work/reports/t22_qc_t19.md), building directly on `Checkmate.NoCastleDescent`, `Checkmate.Splicing`, and `Checkmate.Symmetry`.

- **Path-Level Castling Execution Equivalences (`IsCastlingMove`, `ExecutesCastle`, `castleCount`, `HasCastlingSplit`):**
  - `ChessRules.Walk.isNoCastle_iff_forall_moves`: `w.IsNoCastle ↔ ∀ m ∈ w.moves, R.usedRights m = Rights.empty`.
  - **`ChessRules.Walk.walk_executesCastle_iff_usedRights_ne_empty`**: `w.ExecutesCastle ↔ w.usedRights ≠ Rights.empty` (exercising castling rights iff an explicit castling move `m` appears in `w.moves`).
  - `ChessRules.Walk.walk_not_executesCastle_iff_isNoCastle`: `¬ w.ExecutesCastle ↔ w.IsNoCastle`.
  - **`ChessRules.Walk.walk_executesCastle_iff_castleCount_pos`**: `w.ExecutesCastle ↔ 0 < w.castleCount`.
  - **`ChessRules.Walk.walk_executesCastle_iff_hasCastlingSplit`**: `w.ExecutesCastle ↔ w.HasCastlingSplit` (explicit walk factorization `w₁ ++ (m :: w₂)` at a legal castling transition `m`).
- **Doubly-Stratified `(n, p)` & Path-Level Castling-Necessity Bridges:**
  - **`Checkmate.noCastle_descent_imp_all_n_p_equality`** & **`sa19_imp_all_n_p_equality`**: End-to-end bridge from `NoCastleDescentSpec` / `SA19ClosureSpec` to `M₀.UniversalPairing` AND `∀ n p : Nat, W_0(n, p) = B_0(n, p) ∧ U_0(n, p) = 0 ∧ V_0(n, p) = 0`.
  - **`Checkmate.global_castling_necessity_from_stratified_noCastle`**: Directly from stratified `∀ n p, U_0(n, p) = 0 ∧ V_0(n, p) = 0`, for EVERY legal path `w` from `startWhite` to a checkmate `s_end` whose mirror twin is unreachable in the **legal move graph** (`¬ R.MoveGraphMateReachable Color.white (R.mirrorPlacement s_end.placement)`), proves **`w.ExecutesCastle ∧ 0 < w.castleCount ∧ w.HasCastlingSplit ∧ R.CastlingForcedPlacement Color.white s_end.placement`**.
  - **`Checkmate.noCastle_descent_path_castling_necessity`**, **`sa19_path_castling_necessity`**, and **`fide_path_castling_necessity`**: Under mirror-twin unreachability in the **legal move graph** (`¬ R.MoveGraphMateReachable starter (R.mirrorPlacement s_end.placement)` — note that `fide_path_castling_necessity` requires move-graph twin unreachability, NOT merely FIDE-unmatchedness), all three prove the exact 4-tuple **`w.ExecutesCastle ∧ 0 < w.castleCount ∧ w.HasCastlingSplit ∧ R.CastlingForcedPlacement starter s_end.placement`** (with `w = G.walk` for any ordinary `FIDEMateGame`) directly from `NoCastleDescentSpec` / `SA19ClosureSpec`.
- **Exact `M_full = M_noCastle ⊔ M_forced` Accounting Decomposition & SA-19 Theorem 2 Obstruction Witnesses:**
  - `CoupledMateSystem.full_W_B_decompose`: `W_full = W_0 + W_forced` and `B_full = B_0 + B_forced`.
  - **`CoupledMateSystem.asymmetry_reduces_to_castlingForced`**: Under `W_0 = B_0`, `(W_full : Int) - (B_full : Int) = (W_forced : Int) - (B_forced : Int)` and `fullSystem.ColorEquality ↔ castlingForcedSystem.ColorEquality`.
  - `CoupledMateSystem.unmatched_implies_castlingForced`, **`full_universalPairing_iff_castlingForced_paired`**, and **`stratum_asymmetry_reduces_to_castlingForced`**: Exact `(n, p)`-stratified reduction `W(n, p) - B(n, p) = W_forced(n, p) - B_forced(n, p)`.
  - **`Checkmate.castlingForced_nonempty_compatible_with_universalPairing`** (models SA-19 Theorem 2's 4-piece 0-pawn forced-`O-O#` mate & its `J`-twin: nonempty `M_forced` does not refute `UniversalPairing`) and **`noCastle_pairing_not_sufficient_for_full_colorEquality`** (Gate-4 honesty: `W_0 = B_0` alone does not imply `W = B` without closing `M_forced`).

---

### Module 11: [Checkmate/Partition30p13p.lean](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/Partition30p13p.lean) (`25` audited theorems; `6` completely axiom-free, `19` using standard axioms only; `0` `native_decide`)
Matches `Shapes-13.csv`, `Wing-Checks/Thirteen/{audit13.py,rank13.py}`, [t01_interruption_abcd.md](file:///Users/computer/checkmate-work/reports/t01_interruption_abcd.md), [t02_interruption_efgh.md](file:///Users/computer/checkmate-work/reports/t02_interruption_efgh.md), [t03_home_preD.md](file:///Users/computer/checkmate-work/reports/t03_home_preD.md), [t04_home_postD.md](file:///Users/computer/checkmate-work/reports/t04_home_postD.md), [t23_qc_t04.md](file:///Users/computer/checkmate-work/reports/t23_qc_t04.md), and [t40_qc_t01.md](file:///Users/computer/checkmate-work/reports/t40_qc_t01.md).

- **8-File `Shape13` Geometry & Constructive 27-Home Derivation:**
  - `File.abcd_efgh_partition` & `File.abcd_efgh_disjoint`: Exact partition `{a,b,c,d} ⊔ {e,f,g,h}`.
  - `Shape13.allValid_length` (`168 = 8 * C(7, 2)`), `Shape13.allValid_nodup`, and `Shape13.mem_allValid_iff` (`s ∈ allValid ↔ s.isValid = true`).
  - `homeClassA_count` (`|A| = 23`), `homeClassB_count` (`|B| = 4`), `homeClassA_disjoint_B` (`|A ∩ B| = 0`), and `homeShapes_derived_count` (`|A ∪ B| = 27`), derived constructively from `homeDiags = [(a,b), (f,e), (f,g), (h,g)]`.
- **Kernel-Verified 54-Shape Catalogue, Branch Counts, & Layout Ceilings (Pure Kernel `rfl` / Structural Proofs, Zero `native_decide`):**
  - `all54_valid_and_nodup`: Exact length `54`, `Nodup`, all valid.
  - `all54_entries_consistent`: Full mutual consistency of `source`, `isHomeShape`, `triple.isABCD`/`isEFGH`, and positive branch counts across all 54 rows.
  - `homeShapes54_eq_derived`: Exact element-for-element equality between the 27 Home entries of `all54Entries` and `Shape13.allValid.filter isHomeShape`.
  - **`interruption_shape_partition`**: `abcdShapes.length = 25`, `efghShapes.length = 20`, `intShapes.length = 45`, `intShapes.Nodup`, strict disjointness `∀ s, ¬ (s ∈ abcdShapes ∧ s ∈ efghShapes)`.
  - **`interruption_branch_partition`**: `2,159` (`376` Home∩ABCD + `1,783` ABCD-only) + `2,032` (`1,370` Home∩EFGH + `662` EFGH-only) = **`4,191`** total interruption branches.
  - **`fiftyFour_shape_exact_decompositions`**: Exact 5-way disjoint Venn decomposition `9` Home-only + `6` Home∩ABCD + `12` Home∩EFGH + `19` ABCD-only + `8` EFGH-only = `54`, exact inclusion-exclusion `27 + 45 - 18 = 54`, and exact disjoint covers `45 (Int) ⊔ 9 (Home-only) = 54` and `27 (Home) ⊔ 27 (Int-only) = 54`.
  - **`layout_ceiling_accounting`**: `2 * 20 * 15^5 = 30,375,000`; `27` Home = `820,125,000`; `19` ABCD-only = `482,940,000`; `8` EFGH-only = `195,525,000`; `27` Int-only = `678,465,000`; total all `54` shapes = **`1,498,590,000`**.
  - `flagship_abd_exact`: `(a, b, d)` is strictly in `abcdOnlyShapes` (non-Home, non-EFGH, 20 branches, `18,900,000` layouts).
- **Exact 4-Quadrant History Partition & Closure Completeness (`Q1 ⊔ Q2 ⊔ Q3 ⊔ Q4`):**
  - `quadrant_partition_exhaustive_disjoint`: Under `Upstream30p13pReduction H`, every surviving history `h : H` belongs to a unique quadrant in `{Q1_IntABCD, Q2_IntEFGH, Q3_HomePreD, Q4_HomePostD}`.
  - `every_30p13p_history_in_54_shapes`, `quadrant_shape_membership`, and `exclusive_shape_quadrant_forcing`: Exact coverage of all 54 shapes and forced quadrant routing of the 19 ABCD-only, 8 EFGH-only, and 9 Home-only shapes.
  - **`four_quadrant_closure_imp_full_30p13p_closure`**: Closing `Q1, Q2, Q3, Q4` strictly closes EVERY surviving `30p/13p` history across all 54 shapes.
  - `partial_quadrant_eliminations`: Closing `Q1` eliminates all 19 ABCD-only shapes (`482,940,000` layouts); closing `Q2` eliminates all 8 EFGH-only shapes (`195,525,000` layouts); closing `Q1 + Q2` restricts all remaining histories strictly to `Q3 ⊔ Q4` (the 27 Home shapes).
  - **`four_quadrant_closure_imp_30p13p_colorEquality`**: Given `U : Upstream30p13pReduction H`, `Paired : H → Prop`, the explicit bridge hypothesis `hUpstream : ∀ x : α, M.reachable x = true → M.reachable (M.J x) = true ∨ ∃ h : H, Paired h → M.reachable (M.J x) = true`, and quadrant closures `hQ1..hQ4`, connects directly to `Checkmate.Symmetry.MateSystem` to prove `M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal` (`W(30, 13) = B(30, 13)` and `2 ∣ (W(30, 13) + B(30, 13))`; the nontrivial 54-shape quadrant geometry itself is proved in `every_30p13p_history_in_54_shapes`, `quadrant_shape_membership`, `exclusive_shape_quadrant_forcing`, and `partial_quadrant_eliminations`).
  - `q3_q4_exact_ledger_identities`: Kernel arithmetic cross-check of the Q3 `208`-template (`6,338,624 + 18 = 6,338,642`) and Q4 `43,428` / `43,069` (`9,423 + 33,030 + 616`) audited branch ledgers.

---

## 3. Clean Rebuild, Axiom Whitelist, & Forbidden-Token Audit Log

Executed cleanly from scratch:
```bash
cd /Users/computer/checkmate-work/lean-checkmate
/Users/computer/.elan/bin/lake clean
/Users/computer/.elan/bin/lake build
/Users/computer/.elan/bin/lake env lean Checkmate/AxiomCheck.lean
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-research/check.py
```

- **Build result:** `Build completed successfully (27 jobs).` — **0 errors, 0 warnings**.
- **Axiom whitelist audit ([lean4_axioms_wave3.txt](file:///Users/computer/checkmate-work/reports/lean4_axioms_wave3.txt)):** **226 / 226 theorems PASS** (`29` completely axiom-free [`12` Wave-1/2 + `17` Wave-3]; `197` strictly subsets of `{propext, Classical.choice, Quot.sound}`; **0 `sorryAx`**, **0 `Lean.ofReduceBool`**, **0 `Lean.trustCompiler`**, **0 custom axioms**).
- **Forbidden code-token scan** (`sorry`, `admit`, `axiom`, `native_decide`, `unsafe`, `implemented_by`, `partial`, `opaque`, `Lean.ofReduceBool`, `Lean.trustCompiler`, `sorryAx`, `lcProof`, `@[extern`, `set_option` across all **13** `.lean` files — `11` library modules + `Checkmate.lean` + `AxiomCheck.lean` — after stripping block/line comments): **0 hits**.
- **Pristine repository integrity (`/Users/computer/checkmate-research/check.py`):** **PASS** (`Manifest passed`, `Material rows, overlaps and totals passed`, `54 shapes and rank-aware sum passed`, `Archived tables match distributed CSVs`).

### Explicit Scope Boundary (Gate 4 — Forced Inside Lean 4 vs. External Computational Tracks)
- **Formally proved inside Lean 4 (zero external trust beyond Lean 4.37.1 kernel):**
  1. Full ordinary FIDE 75-move + ply-150 checkmate precedence + 5-fold repetition + zero-reset segment decomposition, pointwise clock-maximum non-increase under `eraseAllLoops`, suffix-only (`maxRep ≤ p.maxRep + 1`) and global (`maxRep = 1`) splice-plus-loop-erasure meta-theorems, plus constructive verbatim-splice 5-fold counterexample and ply-150 precedence witnesses (`FideLoopErasure.lean`).
  2. Abstract two-player capture-budget safety game semantics, concrete/abstract closed invariant BFS infinite-horizon soundness (`∀ k : Nat`), bounded-depth opening-tree composition, mirror both-colors defense transfer, and threshold monotonicity `4-Cap ⇒ 3-Cap` (`InvariantDefense.lean`).
  3. Exact path-level castling-execution equivalences (`ExecutesCastle ↔ usedRights ≠ empty ↔ 0 < castleCount ↔ HasCastlingSplit`), doubly-stratified `(n, p)` bridge from `NoCastleDescent`, global path-level castling necessity (`ExecutesCastle ∧ 0 < castleCount ∧ HasCastlingSplit ∧ CastlingForcedPlacement`) for every checkmate whose mirror twin is unreachable in the legal move graph (including any ordinary `FIDEMateGame` ending at such a placement), `M = M₀ ⊔ M_forced` asymmetry reduction, and SA-19 Theorem 2 obstruction/honesty witnesses (`CastlingNecessity.lean`).
  4. Constructive 27-Home shape derivation (`23 ⊔ 4`), exact kernel-verified 54-shape catalogue (`25 + 20 = 45` interruption shapes, `9` Home-only, `2,159 + 2,032 = 4,191` branches, `1,498,590,000` layout ceilings), exact `Q1 ⊔ Q2 ⊔ Q3 ⊔ Q4` partition & completeness theorem yielding `W(30, 13) = B(30, 13)` under explicit `Upstream30p13pReduction`, bridge hypothesis `hUpstream`, and quadrant closures `hQ1..hQ4`, and Q3/Q4 ledger identities (`Partition30p13p.lean`).
- **Discharged externally by verified computational tracks (and cleanly parameterized as explicit hypotheses in Lean):**
  - Concrete chess transition-system replay & certificate closures in `t01` (`2,159` ABCD branches), `t02` (`2,032` EFGH branches), `t03` (`208` pre-`D` templates), `t04` (`43,428`/`43,069` post-`D` branches), `t18`/`t06`/`t29` (FIDE lifts), `t12` (`1,192,225` opening nodes + `730`-state 3-Captures abstract BFS), `t34` (4-Captures abstract BFS), `t19` (`1,032,428,620` no-castling move-graph targets + 4-piece/6-piece forced-`O-O#` witnesses), and the archived upstream move-graph opening reductions (`Checkmate-30-Proof`, `Checkmate-31-Equality`, `Checkmate-47`, `Four-Diagonals`).
