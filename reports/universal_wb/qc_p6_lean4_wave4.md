> Historical Archive Notice (Dec 25, 2026): This referee log predates the Dec 26 Phase 3 refutations of full-state E_3 / Psi and the Dec 26 C1-C15 hybrid board-only closure. See README.md, MASTER_EXECUTIVE_REPORT.md, and reports/closure/c15_independent_cleanroom_verifier.md for authoritative current status.

# Cold Adversarial Lean 4 Audit — Wave 4 (`P6`: `CageExitCutset.lean` & `FideEpochVacuity.lean`)

**Auditor:** `SA-56` (Cold Adversarial Lean 4 Auditor — Gates 1–4 QC)  
**Target:** `P6` Wave-4 formalization in `/Users/computer/checkmate-work/lean-checkmate/` (`Checkmate/CageExitCutset.lean`, `Checkmate/FideEpochVacuity.lean`, `Checkmate.lean`, `Checkmate/AxiomCheck.lean`) and report [p6_lean4_wave4.md](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md)  
**Scratch Verification Artifacts:** `/Users/computer/checkmate-work/tracks/t56_qc_lean4/` (`audit_w4.py`, `axiom_check_w4.txt`, `AuditExtraW4.lean`, `axiom_check_w4_r2.txt`, `AuditExtraW4R2.lean`)  
**ROUND-1 VERDICT:** `FAIL` (2 Blocking Gate-1/Gate-2 Defects + 2 Minor Gate-2 Prose Items)  
**ROUND-2 VERDICT:** **FINAL PASS** (All 4 items resolved cleanly via Lean theorem strengthening + verbatim Gate-2 lock; 0 defects remaining)

---

## Executive Summary (Round-2 Sign-Off)

`P6` implemented the full surgical strengthening recommended in Round 1 rather than mere prose workarounds:

1. **Defect #1 Closed (Non-Vacuous Subtype `MateSystem` Bridge):** Deleted the contradictory `hAllMate : ∀ v : V, G.isMate v` hypothesis from `SymGameGraph.cage_exit_cutset_imp_mateSystem` ([CageExitCutset.lean:718-780](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L718-L780)), constructed `finiteSubtype` / `card_finiteSubtype` (`[propext]`, [L114-136](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L114-L136)) and `SymGameGraph.mateSystemOf` (`[propext]`, [L691-712](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L691-L712)) on `{ v : V // G.isMate v }` with **zero** extra hypotheses on non-checkmates, proved exact `M.W`/`M.B` cardinality agreement with `cardP`, and added the kernel-checked concrete instantiation `toy_cage_cutset_mateSystem_nonvacuity` ([L1645-1692](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1645-L1692)) certifying `M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧ M.W = 1 ∧ M.B = 1` on `toySymGraph`.
2. **Defect #2 Closed (Smuggle-Free `SplitMateSystem`):** Deleted `admitsNoCastleHistory_J` completely from `SplitMateSystem` ([CageExitCutset.lean:1168-1170](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1168-L1170)), proved `W_decompose`, `B_decompose`, and `vampire_conservation_and_mod2` ([L1315-1330](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1315-L1330)) unconditionally (zero `hJ`, zero `SA-19`), separated `vampire_conservation_indexed_by_castling_requirement` ([L1344-1424](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1344-L1424)) taking explicit `hSA19 : S.sys0.UniversalPairing` and indexing true `S.base` castling-essential vampires (`castVampW`, `castVampB`) without `admitsNoCastleHistory_J`, and parameterized `U_decompose` / `V_decompose` ([L1225-1264](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1225-L1264)) explicitly by `hJ`.
3. **Defect #3 Closed (`chessPsi_m8_lemma31` Gate-2 Lock):** [p6_lean4_wave4.md:19, 70, 72, 109, 111](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L72) now explicitly scopes `chessPsi_m8_lemma31` as a pure arithmetic tuple-order lemma on `Int × Int × Int` under explicit numeric preconditions `p₂ < p₁`, `w₂ < w₁`, `rw₁ - rb₁ < rw₂ - rb₂` plus reflexivity, explicitly noting it is not linked to an 8×8 chess move generator.
4. **Defect #4 Closed (`k4_sigma_parity_and_mod4` Gate-2 Lock):** [p6_lean4_wave4.md:60](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L60) now explicitly states both `h_win : ∀ x, M.winner (σ x) = M.winner x` (winner-preserving) and `h_comm : ∀ x, M.J (σ x) = σ (M.J x)` (commuting with `J`), and [p6_lean4_wave4.md:5, 35](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L5) cleanly notes `tauBijectionOfNoVampires` as the 1 constructive `def` among the 66 audited Wave-4 declarations.

---

## 1. Round-2 Build, Prior-Wave Integrity, Forbidden Tokens, & Axiom Verification — **PASS**

| Check | Command / Scope | Independent Round-2 Result | Status |
|---|---|---|---|
| **Prior 11 Modules Untouched** | `ls -laT` & `wc -l` across Waves 1–3 (`10,262` lines) | Exact line counts & pre-Wave-4 timestamps (`09:16–13:46`); 0 modifications | **PASS** |
| **Total Line & File Count** | `wc -l Checkmate.lean Checkmate/*.lean` | **15** `.lean` files, **13,655** lines (`Checkmate.lean` 13, W1–3 10,262, `CageExitCutset` 1,777, `FideEpochVacuity` 1,274, `AxiomCheck` 329) — matches `p6_lean4_wave4.md` verbatim | **PASS** |
| **Fresh Clean Build** | `lake clean && lake build` (`leanprover/lean4:v4.37.1`) | `Build completed successfully (31 jobs).` (`BUILD_EXIT=0`, **0 errors, 0 warnings**) | **PASS** |
| **Forbidden-Token Scan** | Comment-stripped scan across all **15** `.lean` files (`13,655` lines) for `sorry`, `admit`, `axiom`, `native_decide`, `unsafe`, `implemented_by`, `partial`, `opaque`, `Lean.ofReduceBool`, `Lean.trustCompiler`, `sorryAx`, `lcProof`, `@[extern`, `set_option` | **0 hits** across all 15 files | **PASS** |
| **Axiom Audit (292 Audited)** | `lake env lean Checkmate/AxiomCheck.lean` vs `lean4_axioms_wave4.txt` | **0-byte diff** (`DIFF_EXIT=0`); **292/292** strictly subsets of `{propext, Classical.choice, Quot.sound}`; exact counts verified: **46** axiom-free (`29` W1–3 + `17` W4 [`12` Cage + `5` Fide]), **105** `Classical.choice`-free (`72` W1–3 + `33` of `66` W4 [`12` Cage + `21` Fide]), **246** with axioms strictly in `{propext, Classical.choice, Quot.sound}` | **PASS** |
| **Axiom Audit (All Helpers & New Defs)** | `#print axioms` on `finiteSubtype`, `card_finiteSubtype`, `mateSystemOf` (`AuditExtraW4R2.lean`, `EXIT=0`) + all 47 prior helper lemmas (`AuditExtraW4.lean`) | **100%** strictly subsets of `{propext, Classical.choice, Quot.sound}` (`finiteSubtype`, `card_finiteSubtype`, `mateSystemOf` are `[propext]`-only / `Classical.choice`-free); **0** main Wave-4 theorems omitted from `AxiomCheck.lean` | **PASS** |
| **Pristine `check.py`** | `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-research/check.py` | **PASS** (`CHECKPY_EXIT=0`: Manifest, Material rows/overlaps/totals, 54 shapes, Archived tables) | **PASS** |

---

## 2. Round-2 Kernel `#check` vs. Prose Verification (All Patched Items) — **PASS**

Verified via `lake env lean /Users/computer/checkmate-work/tracks/t56_qc_lean4/AuditExtraW4R2.lean` (`LEAN_R2_EXIT=0`):

- **`SymGameGraph.cage_exit_cutset_imp_mateSystem`** ([CageExitCutset.lean:718-780](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L718-L780)): Kernel signature takes ONLY `(F : FiniteType V)`, `[DecidablePred (G.Reach G.s0)]`, `[DecidablePred G.isMateW]`, `[DecidablePred G.isMateB]`, `(C Z : V → Prop)`, `hs0`, `hNoMate`, `hZ_closed`, `hZ_vampFree`, `hExit` — zero `hAllMate`, zero vacuity — and proves `M.UniversalPairing ∧ M.ColorEquality ∧ M.EvenTotal ∧ M.W = cardP F (isMateW ∧ Reach) ∧ M.B = cardP F (isMateB ∧ Reach)` for `M := G.mateSystemOf F : MateSystem { v : V // G.isMate v }`. Matches [p6_lean4_wave4.md:42](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L42) verbatim.
- **`toy_cage_cutset_mateSystem_nonvacuity`** ([CageExitCutset.lean:1645-1692](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1645-L1692)): Concrete non-vacuity proof on `toySymGraph` invoking `cage_exit_cutset_imp_mateSystem` directly and proving `M.W = 1 ∧ M.B = 1`. Matches [p6_lean4_wave4.md:43](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L43) verbatim.
- **`SplitMateSystem.{W_decompose, B_decompose, U_decompose, V_decompose, vampire_conservation_and_mod2, vampire_conservation_indexed_by_castling_requirement}`** ([CageExitCutset.lean:1168-1426](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1168-L1426)): `SplitMateSystem` has zero `J`-invariance axiom; `W_decompose`, `B_decompose`, and `vampire_conservation_and_mod2` hold unconditionally; `U_decompose` and `V_decompose` explicitly take `hJ`; `vampire_conservation_indexed_by_castling_requirement` takes explicit `hWB`, explicit `hSA19 : S.sys0.UniversalPairing`, `hnd`, `hcov`, and proves all 6 conclusions on true `S.base` castling-essential vampires (`castVampW`, `castVampB`). Matches [p6_lean4_wave4.md:52-59](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L52-L59) verbatim.
- **`k4_sigma_parity_and_mod4`** ([CageExitCutset.lean:1467-1510](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/CageExitCutset.lean#L1467-L1510)) & **`chessPsi_m8_lemma31`** ([FideEpochVacuity.lean:978-992](file:///Users/computer/checkmate-work/lean-checkmate/Checkmate/FideEpochVacuity.lean#L978-L992)): Exact Gate-2 lock with [p6_lean4_wave4.md:60, 72, 109, 111](file:///Users/computer/checkmate-work/reports/universal_wb/p6_lean4_wave4.md#L60).

---

## 3. Core Wave-4 Headline Theorems (Verified Airtight in Round 1 & Re-Verified Clean in Round 2) — **PASS**

- **`cage_exit_cutset_implies_wb_eq`**, **`cage_exit_cutset_noCastle_sink`** (path-level `Walk.NoCastle isCastle` across cage prefix, non-castling exit edge, and forward `crZero` sink; kernel-verified non-vacuous), **`terminal_crZero_not_sufficient_without_noCastlingUsed`** (4-vertex `R3` counterexample), **`k4_shadow_collapse`**, **`k4_sym_hub_collapse`**, **`k4_regime_dichotomy`**, **`k4_shuttle_lift`**, **`bipartite_parity_cage_sound`**: **PASS**.
- **`chess960_rknnbbqr_P1_unpaired`**: **PASS** — faithfully scoped in `p6_lean4_wave4.md:50, 107, 111` to the `{K,Q,k,q}`-intact, zero-capture, 15-fixed-pawn parity-cage model `RKNNStep` (explicitly noting full Chess960 move-generator connection remains external); all 5-ply coordinates and all 4 identical-knight permutations verified exact.
- **`FideEpochVacuity.lean` (`clockBound_iff_epochClockOk`, `cycle_hasReset_false`, `disjoint_across_reset`, `simple_path_compression`, `fide_kfold_vacuity`, `fide_kfold_vacuity_card`, `chessRules_fide_kfold_vacuity`, `post_reset_150_tau_symmetry`, `demo_fivefold_compression_and_tau_witness`, `demo_ply150_tau_symmetry_witness`)**: **PASS** — zero off-by-one bugs at ply-150 checkmate precedence (`EpochClockOk 149 150`), structurally terminating & `Classical.choice`-free (`[propext, Quot.sound]`), exact 12-conjunct `τ`-symmetry and 151-ply post-reset witness.

---

## Final Verdict

**VERDICT: FINAL PASS (Round 2).**  
All 4 Round-1 defects are completely resolved, all 11 prior Wave 1–3 modules and `/Users/computer/checkmate-research/check.py` remain untouched and passing, and all **292/292** audited declarations across **15** `.lean` files (**13,655** lines) build cleanly with `0` errors, `0` warnings, `0` forbidden tokens, and strictly whitelisted Lean 4 core axioms (`{propext, Classical.choice, Quot.sound}`).
