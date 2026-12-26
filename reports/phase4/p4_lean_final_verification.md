# Phase 4 Final Lean 4 Integration & Verification Report (`P4-Lean`)

> Historical Archive Notice (Dec 26, 2026): This report records the Phase 4 pre-`C13` Lean `4.37.1` verification snapshot (`23` `.lean` files, `21` library modules, `2,738` explicit source declarations, `47` Lake jobs, `1,232` `#print axioms`). It was subsequently expanded by `C13` to the unified `31`-file suite (`28` library modules, `42,762` lines, `2,894` explicit source declarations, `61` Lake jobs, `1,302/1,302` `#print axioms`) verified in [`reports/closure/c13_lean_board_only_master.md`](../closure/c13_lean_board_only_master.md) and [`C15`](../closure/c15_independent_cleanroom_verifier.md) (`PASS`).

**Date:** 26 December 2026  
**Target Directory:** `lean-checkmate/`  
**Remote Build Host:** Isolated Linux cloud build container (`/workspace/lean_builds/p4_final_cold_build/`)  
**Toolchain:** Lean `4.37.1` (`leanprover/lean4:v4.37.1`, commit `6be762c4573d467cf3159beda61a8e74cc269a36`) · Lake `5.0.0-src+6be762c`  
**Local macOS Lean/Lake Usage:** `0` commands (100% of compilation and axiom checks ran remotely on RunPod).  
**Evidence Logs:**
- Cold build & `AxiomCheck.lean` output: `tracks/phase4/p4_lean/runpod_p4_full.log` (archived internally)
- Unwrapped `AxiomCheck.lean` histogram & exhaustive `Lean.collectAxioms`: `tracks/phase4/p4_lean/runpod_p4_audit.log` (archived internally)
- Part 8 post-repair regression proofs, `lake build Checkmate.AxiomCheck`, & comment-stripped token scan: `tracks/phase4/p4_lean/runpod_p4_part8_and_scan.log` (archived internally)

---

## 1. Executive Verification Summary

| Verification Gate | Result | Exact Metric |
|---|---|---|
| Cold Unified Build (`lake clean && lake build`) | **PASS** | `EXIT=0`, **47 jobs**, **52s** wall time, **0 errors**, **0 warnings** |
| Unified Umbrella (`Checkmate.lean`) | **PASS** | **21** library modules imported cleanly with zero name/instance conflicts |
| Exhaustive Driver (`lake env lean Checkmate/AxiomCheck.lean`) | **PASS** | `EXIT=0` (`0s`), **1,232 / 1,232** distinct `#print axioms` checks, **0 errors**, **0 warnings** |
| Explicit Target Build (`lake build Checkmate.AxiomCheck`) | **PASS** | `EXIT=0`, **48 jobs**, **0 errors**, **0 warnings** |
| Full Environment `Lean.collectAxioms` (all 22 modules) | **PASS** | **2,133** kernel theorems (**1,184** zero-axiom), **2,868** other constants, **0** declared custom axioms, **0** non-standard axioms |
| Comment-Stripped Forbidden-Token Scan (all 23 files) | **PASS** | **0** live hits (`sorry`, `admit`, `axiom `, `native_decide`, `unsafe`, `implemented_by`, `extern`, `partial`, `ofReduceBool`, `trustCompiler`, `set_option`) |
| Part 8 Post-Repair Semantic Regression Tests (`_P4Part8Regression.lean`) | **PASS** | `EXIT=0` — confirms defender root tracked in `FideAttackerWinsDef`, no double-counting at entry, exact 3-fold count on A9's 7-ply path |
| Total Codebase Size | **VERIFIED** | **41,531** lines across all 23 `.lean` files (**40,225** lines across the 21 library modules); **1,584** source theorems (**1,197** public) and **2,738** explicit source declarations |

---

## 2. Complete Module Inventory & Per-Module Audit Ledger

All 21 library modules plus `Checkmate.lean` and `Checkmate/AxiomCheck.lean` (SHA-256 prefixes verified byte-for-byte identical between local `lean-checkmate/` and the isolated remote Linux build `/workspace/lean_builds/p4_final_cold_build/`).

| # | File | Lines | Source Thms (Public) | Source Decls | Kernel Thms (0-ax / Choice) | Kernel Other | Union Axioms (`collectAxioms`) | Cold Build | SHA-256 (12) |
|---:|---|---:|---:|---:|---:|---:|---|---:|---|
| 1 | `Checkmate/Symmetry.lean` | 596 | 33 (33) | 53 | 47 (19 / 22) | 57 | `[Classical.choice, Quot.sound, propext]` | 1.2s | `54a2d8482b83` |
| 2 | `Checkmate/Splicing.lean` | 1,400 | 92 (87) | 135 | 144 (79 / 20) | 130 | `[Classical.choice, Quot.sound, propext]` | 1.2s | `c096b0159914` |
| 3 | `Checkmate/SingleFile.lean` | 1,199 | 58 (34) | 91 | 63 (19 / 39) | 86 | `[Classical.choice, Quot.sound, propext]` | 4.7s | `d3096fb472d6` |
| 4 | `Checkmate/TreeCert.lean` | 635 | 10 (10) | 22 | 54 (35 / 14) | 97 | `[Classical.choice, Quot.sound, propext]` | 952ms | `fb3b96f94386` |
| 5 | `Checkmate/HalfClock.lean` | 726 | 18 (17) | 25 | 26 (10 / 9) | 35 | `[Classical.choice, Quot.sound, propext]` | 722ms | `e041dd2f9d53` |
| 6 | `Checkmate/NoCastleDescent.lean` | 571 | 28 (28) | 42 | 70 (27 / 34) | 62 | `[Classical.choice, Quot.sound, propext]` | 696ms | `342e98340f9b` |
| 7 | `Checkmate/RetrogradeDepth.lean` | 1,061 | 56 (42) | 70 | 72 (32 / 34) | 43 | `[Classical.choice, Quot.sound, propext]` | 1.6s | `4cf2c3e7453d` |
| 8 | `Checkmate/FideLoopErasure.lean` | 1,631 | 62 (55) | 94 | 128 (76 / 33) | 116 | `[Classical.choice, Quot.sound, propext]` | 1.9s | `418681176dd1` |
| 9 | `Checkmate/InvariantDefense.lean` | 1,423 | 48 (44) | 104 | 113 (94 / 8) | 199 | `[Classical.choice, Quot.sound, propext]`* | 978ms | `7482fdcc3891` |
| 10 | `Checkmate/CastlingNecessity.lean` | 757 | 22 (20) | 38 | 29 (8 / 13) | 26 | `[Classical.choice, Quot.sound, propext]` | 573ms | `294d6605c4fc` |
| 11 | `Checkmate/Partition30p13p.lean` | 931 | 40 (37) | 92 | 76 (45 / 3) | 182 | `[Classical.choice, Quot.sound, propext]` | 2.7s | `c2341a59c62b` |
| 12 | `Checkmate/CageExitCutset.lean` | 1,777 | 66 (62) | 125 | 113 (77 / 25) | 185 | `[Classical.choice, Quot.sound, propext]` | 1.8s | `813a9552e3e8` |
| 13 | `Checkmate/FideEpochVacuity.lean` | 1,274 | 51 (51) | 102 | 131 (86 / 14) | 159 | `[Classical.choice, Quot.sound, propext]` | 1.7s | `742c703e1c5a` |
| 14 | `Checkmate/Chess/Basic.lean` | 1,880 | 154 (135) | 311 | 197 (126 / 0) | 340 | `[Quot.sound, propext]` (0 choice) | 2.3s | `f268952dd6be` |
| 15 | `Checkmate/Chess/Attacks.lean` | 956 | 62 (49) | 76 | 58 (19 / 0) | 14 | `[Quot.sound, propext]` (0 choice) | 646ms | `60c19168afb9` |
| 16 | `Checkmate/Chess/Rules.lean` | 3,673 | 127 (63) | 210 | 104 (55 / 0) | 124 | `[Quot.sound, propext]` (0 choice) | 10s | `5f6bc168a32b` |
| 17 | `Checkmate/FideCutset.lean` | 2,570 | 65 (50) | 122 | 123 (66 / 46) | 146 | `[Classical.choice, Quot.sound, propext]` | 2.2s | `c28939eb6f96` |
| 18 | `Checkmate/FideValueVacuity.lean` | 3,900 | 132 (120) | 194 | 208 (110 / 0) | 219 | `[Quot.sound, propext]` (0 choice) | 4.3s | `156b2fed5452` |
| 19 | `Checkmate/VampireParity.lean` | 1,964 | 80 (48) | 145 | 79 (58 / 0) | 158 | `[Quot.sound, propext]` (0 choice) | 2.1s | `65a73901ebd8` |
| 20 | `Checkmate/VampireInvolutionTower.lean` | 8,358 | 249 (146) | 459 | 211 (98 / 0) | 356 | `[Quot.sound, propext]` (0 choice) | 24s | `de8b34e7c272` |
| 21 | `Checkmate/Chess960Parity.lean` | 2,943 | 131 (66) | 228 | 87 (45 / 0) | 134 | `[Quot.sound, propext]` (0 choice) | 44s | `5ea76792f837` |
| — | `Checkmate.lean` (umbrella) | 21 | 0 (0) | 0 | 0 (0 / 0) | 0 | `[]` | 182ms | `1251c4402780` |
| — | `Checkmate/AxiomCheck.lean` (driver) | 1,285 | 0 (0) | 0 | — | — | 1,232 `#print axioms` checks | 0s | `9cf6e1522d8f` |
| **Total** | **23 files (21 library modules + umbrella + audit)** | **41,531** (**40,225** lib) | **1,584 (1,197)** | **2,738** | **2,133 (1,184 / 314)** | **2,868** | **Standard Lean axioms only (0 non-standard)** | **52s** | — |

\*In `Checkmate/InvariantDefense.lean`, all `8` classical theorems and `3` classical defs (`toyDomain`, `toyBFS`, `toySafetyGame`) belong strictly to Parts 1–7. **Zero** authored Part 8 declarations or theorems depend on `Classical.choice` (every authored Part 8 declaration, including `SafetyGame.toDefeatFortressGame`, `SeededFortress`, and `miniKQvsKRP_bad_policy_loses`, depends on `[]` — zero axioms; compiler-generated `mk.injEq` theorems use `propext`).

---

## 3. Exact `#print axioms` Distribution (`Checkmate/AxiomCheck.lean`)

Executed on RunPod via `lake env lean Checkmate/AxiomCheck.lean` (`EXIT=0`, `1,232` distinct checks = all `1,197` public source theorems + `5` legacy non-theorem checks + `30` boundary definitions/instances/structures):

| Axiom Footprint | Count | Notes |
|---|---:|---|
| `[]` (zero axioms) | **404** | Includes all 18 public Part 8 theorems, `SafetyGame.not_isDefeat_of_drawExit`, `SafetyGame.toDefeatFortressGame`, `SeededFortress`, `verifyFinFortressCert`, `verifyFinFortressCert_sound`, `miniKQvsKRP`, `miniKQvsKRP_cert`, `miniKQvsKRP_bad_policy_loses`, `FideAttackerWins`, `FideAttackerWinsDef`, `kFoldTriggered` |
| `[propext]` | **388** | Standard constructive propositional extensionality |
| `[propext, Classical.choice, Quot.sound]` | **244** | Wave 1–5 classical theorems & `FideCutset` arbitrary-cage classical proofs (down from 246 after A9 §7.1 eliminated `Classical.choice` from `not_isDefeat_of_drawExit` and `toDefeatFortressGame`) |
| `[propext, Quot.sound]` | **183** | Standard constructive quotient/funext theorems (all 7 choice-free modules stay strictly within `[]`, `[propext]`, `[propext, Quot.sound]`) |
| `[propext, Classical.choice]` | **11** | Wave 1–5 classical theorems |
| `[Classical.choice]` | **2** | Wave 1–5 classical theorems |
| Non-standard (`sorryAx`, `Lean.ofReduceBool`, `Lean.trustCompiler`, custom axioms) | **0** | Confirmed zero by both `#print axioms` and `Lean.collectAxioms` |
| **Total Distinct Checks** | **1,232** | **0 errors, 0 warnings, 0 extra lines** |

---

## 4. Confirmation of All A6 & A9 Fixes Applied

1. **Unified 21-Module Umbrella & Expanded Axiom Driver (A6):**
   - Replaced `Checkmate.lean` with A6's 21-module umbrella importing all Wave 1–5 and Phase-2 modules.
   - Replaced `Checkmate/AxiomCheck.lean` with A6's expanded driver and added `#print axioms` checks for the two new Part 8 declarations (`Checkmate.InvariantDefense.miniKQvsKRP_bad_policy_loses` and `Checkmate.InvariantDefense.SeededFortress`), bringing coverage to **1,232** distinct checks (including all 1,197 public source theorems).
2. **`FideCutset_B01.patch` Applied Cleanly (`Checkmate/FideCutset.lean`):**
   - Removed the rejected "100% Gate-2 lock with F4" claim; explicitly scoped `FideCutset` as a conditional full-state reduction noting `P2-11` B01's obstruction, that arbitrary-cage extraction uses classical excluded middle, that `(F-B4)` quantifies over arbitrary all-quiet walks to exact full endpoints, that `(B2)` requires all three conditions, and that `walk_first_exit_chess_dec` is choice-free (`propext`) rather than axiom-free.
3. **`Gate2_docstrings.patch` + Complete A6 Module Docstring Alignment Applied Cleanly:**
   - `Checkmate/VampireParity.lean`: Applied A6 patch ("Finite non-vacuity and separation witnesses for selected results") and explicitly documented in the module header and theorem docstrings (`card_reachable_layer_mod2_eq_vampires_layer_mod2`, `card_reachable_even_of_no_vampires`, `card_reachable_layer_even_of_no_vampires`) that `SymGameGraph` does not bake in fixed-point-freeness and these theorems explicitly require `h_fpf : ∀ v, G.tau v ≠ v` (or turn-flipping) plus finite decidable counting, while fixed-point involutions are handled by `board_only_fixed_point_parity` / `graph_fixed_point_parity` over `Reach ∩ Fix`.
   - `Checkmate/VampireInvolutionTower.lean`: Applied all 8 A6 docstring hunks separating the V6 25-state queen-alive core and V10 staged I5/I7 reduction, attributing external V6 counts (`2,079,174,375` and `930`), clarifying `C0LegalCore` vs `C0Legal`, `finElems_length` (`propext`), `c0FullTower`, and `whiteHasPred` / `hasPredInC0` / `C0IsGoE` scope.
   - `Checkmate/Chess/Rules.lean`: Applied all 4 A6 docstring hunks scoping `FidePos` as a raw carrier (effective EP maintained by legal play from `startPos`, structural equality, unchecked `applyMove`, `canonicalizeEp` not reconstructing prior history) and explicitly noted that raw invalid-turn inputs can admit enemy-king captures and dead-position termination is external to the move generator.
   - `Checkmate/Chess960Parity.lean`: Applied all 4 A6 docstring hunks (well-formed inputs, raw FEN double-push mode, positive reach/mate witnesses for V1 with opposite-start exclusion external, `scharnaglIndex` on generated arrays, `replayNonPawnQuiet?` scope).
   - `Checkmate/FideValueVacuity.lean`: Applied all 8 A6 docstring hunks plus fixed header line 40 (`val^{K, k, respClaim}` vs separate `fide_2player_fullClaim_kfold_vacuity` with nested limits and `1 ≤ K_claim`) and stale header names (`SymEpochGame.valK_tau`, `SymEpochGame.valInf_tau`).
4. **A9 §7 Repairs Applied Cleanly (`Checkmate/InvariantDefense.lean`):**
   - **§7.1 Constructive Elimination of `Classical.choice` from `SafetyGame.not_isDefeat_of_drawExit` & `SafetyGame.toDefeatFortressGame`:** Replaced `omega` in `SafetyGame.not_isDefeat_of_drawExit` with `Nat.not_lt_of_ge h hgt`. Verified via `#print axioms` and `Lean.collectAxioms` that BOTH `SafetyGame.not_isDefeat_of_drawExit` and `SafetyGame.toDefeatFortressGame` now have **zero axioms (`[]`)** — reducing `InvariantDefense`'s classical theorem count from 9 to 8 (all in Parts 1–7) and leaving **0** classical dependencies anywhere in Part 8.
   - **§7.2 Unified Strictly-Prior History Convention in `FideAttackerWins` & `FideAttackerWinsDef`:** Fixed both predicates (and proof call sites in `fideAttackerWins_imp_inf` and `fideAttackerWinsDef_imp_infDef`) so `hist` always holds newest-first strictly prior states excluding the current state `s` (`let hist₁ := s :: hist`, `let hist₂ := s₁ :: hist₁` in `FideAttackerWins`; `let hist₂ := s :: hist` in `FideAttackerWinsDef`). Verified via RunPod kernel regression proofs (`_P4Part8Regression.lean`) that defender root `0` is tracked on `0 → 1 → 2` (blocking `r = 2`), not double-counted at entry (`hist = []`), permitted under `r = 3`, and produces exact count `3` on A9 §6.2's 7-ply path.
   - **§7.3 Non-Vacuous 2-Ply Blunder Witness in `miniKQvsKRP`:** Updated `miniKQvsKRP` per A9 §7.3 (`attMoves`: `0,1 ↦ [2,4]`, `3 ↦ [6]`, `5 ↦ [5]`; `defMoves`: `2 ↦ [1,3]`, `4 ↦ [5]`, `5 ↦ [5]`; `sDef := 2 || 4`; `policy`: `2 ↦ some 1`, `4 ↦ some 5`), retained `miniKQvsKRP_cert_valid` (`by decide`, `[]`) and `miniKQvsKRP_master_safety` (`[]`), and added zero-axiom positive control theorem `miniKQvsKRP_bad_policy_loses` (`[]`) proving `2 → 3` is a legal defender reply and playing `3` loses in 2 rounds (`0 → 2 → 3 → 6`).
   - **§7.4 Honest Part 8 Scope & `SeededFortress`:** Added `SeededFortress` structure (`[]`) for explicit non-empty seed coverage and aligned all Part 8 section headers and docstrings (`Part 8`, `ClosedFortressCert`, `Part 8B`, `FideAttackerWins`, `FideAttackerWinsDef`, `fideAttackerWins_imp_inf`, `closedFortress_no_attacker_win_fide`, `closedFortress_master_fide_safety`, `verifyFinFortressCert`, `verifyFinFortressCert_sound`, `miniKQvsKRP`, `miniKQvsKRP_master_safety`) 100% verbatim with the exact repaired formal statements.

---

## 5. Boundary Integrity Confirmation

- Modified ONLY `lean-checkmate/` (9 files: `Checkmate.lean`, `Checkmate/AxiomCheck.lean`, `Checkmate/FideCutset.lean`, `Checkmate/InvariantDefense.lean`, `Checkmate/VampireParity.lean`, `Checkmate/VampireInvolutionTower.lean`, `Checkmate/Chess/Rules.lean`, `Checkmate/Chess960Parity.lean`, `Checkmate/FideValueVacuity.lean`), plus logs in `tracks/phase4/p4_lean/` and this report in `reports/phase4/p4_lean_final_verification.md`.
- Zero edits to the pristine archive (`checkmate-research/`) or extracted upstream files.
- Ready for `P4-GitHub` to sync cleanly from `lean-checkmate/`.
