# A06 | Lean 4 kernel and prose audit

26 December 2026 · Lean 4.37.1 · Lake 5.0.0-src+6be762c · Review of local source and supplied RunPod evidence

**Release decision.** The unified library builds and the audited constants have no unapproved axioms. Reject the F4 claim of full-state universal pairing and the Part 8 claim of exact FIDE adjudication. The conditional cutset and abstract fortress safety arguments survive. No kernel unsoundness was found. The most consequential gap is the identification of an encoded state or graph with the intended chess object.

## 1. Executive verdicts

All paths below are relative to the repository root (`checkmate-work/`). In this table prepend `lean-checkmate/Checkmate/` to each file. Source counts are explicit theorem/lemma declarations, **total (public)**, including private helpers in the total. Kernel counts are non-internal `thmInfo` entries, including generated constants. The two populations differ. “Empty” and “Choice” count theorem entries. The exact union covers all audited declarations in the file. QP means `[Quot.sound, propext]` and CQP means `[Classical.choice, Quot.sound, propext]`. An empty set is `[]`. PASS concerns the identified result. CAVEAT requires narrowing the description. FAIL rejects the advertised application or semantics.

| Group and file | Lines | Source (public) | Kernel | Empty | Choice | Union | Cold build | Verdict and finding |
|---|---:|---:|---:|---:|---:|---|---:|---|
| 1 VampireParity.lean | 1957 | 80 (48) | 79 | 58 | 0 | QP | 1.9s | CAVEAT · fixed-point-free hypothesis missing in V15 summaries |
| 2 VampireInvolutionTower.lean | 8359 | 249 (146) | 211 | 98 | 0 | QP | 22s | PASS · odd parity of the explicit model only |
| 3 Chess/Basic.lean | 1880 | 154 (135) | 197 | 126 | 0 | QP | 2.3s | PASS · raw board and finite enumeration |
| 3 Chess/Attacks.lean | 956 | 62 (49) | 58 | 19 | 0 | QP | 619ms | PASS · geometric attacks |
| 3 Chess/Rules.lean | 3673 | 127 (63) | 106 | 57 | 0 | QP | 9.6s | CAVEAT · valid-input move graph, raw states admit king capture |
| 4 FideCutset.lean | 2564 | 65 (50) | 123 | 66 | 46 | CQP | 2.0s | FAIL · F4/B01 correspondence, conditional reduction valid |
| 5 FideValueVacuity.lean | 3900 | 132 (120) | 208 | 110 | 0 | QP | 4.0s | CAVEAT · full claims require nested limits and an untriggered root |
| 6 Chess960Parity.lean | 2944 | 131 (66) | 87 | 45 | 0 | QP | 41s | CAVEAT · real replay, positive mates only, raw EP assumptions |
| 7 InvariantDefense.lean | 1405 | 47 (43) | 107 | 88 | 9 | CQP | 887ms | FAIL · exact FIDE claim. Abstract safety PASS |

Part 8 alone (753–1401) has 21 source theorems, 17 public. All 17 public theorem records have `[]`. The file-level totals in the last row include Parts 1–7. Generated Part 8 `mk.injEq` theorems use `propext`. The Part 8 adapter uses CQP. No evidence supports labeling every Part 8 declaration axiom-free.

## 2. Integration, trust and accounting

Evidence directory `tracks/phase3/a06_lean_audit/`. `runpod_build.log` lines 1–27 identify the toolchain, commit 6be762c4573d467cf3159beda61a8e74cc269a36 and exact 21 imports. Lines 28–54 show a clean build, 47 jobs, umbrella 175ms, exit 0 in 48s, no errors or warnings, and exit 0 for the **existing** audit driver. The timing is concurrent wall time. The trailing grep histogram wraps at line 56 and is unsuitable for exact counts. `runpod_perft_and_part8.log` is a failed earlier diagnostic (`String.containsSubstr`), excluded from positive evidence. The successful evidence is the separate stress, theorem and definition logs. No local Lean, Lake, Elan, compilation or chess search was used.

* Local `lean-checkmate/Checkmate.lean` lines 1–13 still import 13 modules. `lean-checkmate/Checkmate/AxiomCheck.lean` lines 1–10 and 13–329 contain 292 original checks, with the old InvariantDefense block ending at 212. The RunPod umbrella adds eight imports. No duplicate declaration or observed resolution failure. `FideCutset.lean` 77–84 reopens `Checkmate.CageExitCutset.SymGameGraph`. `Rules.lean` 43–50 adds `Checkmate.Color.opp`. `Partition30p13p.lean` 41–97 and `Chess/Basic.lean` 13–24 define distinct qualified File types. Local opens do not merge them. Qualify `File`, `isCheckmate`, `pawnStartRank` and related names if opening both chess namespaces. A successful import does not preclude downstream ambiguous unqualified use. Specialized instances at FideCutset 332–339, tower 2366–2387 and 5678–5683, Chess960 1925–1936 caused no observed failure.
* `forbidden_token_audit.txt` 1–32 and separate comment-stripped source inspection cover 23 files. No live `sorry`, `admit`, `axiom`, `native_decide`, `unsafe`, `implemented_by`, `extern`, direct `Classical.choice` or `Classical.choose`, `Lean.ofReduceBool`, `Lean.trustCompiler`, `partial` or `set_option`. Six explicit `Classical.em` sites. `CageExitCutset.lean` 401, 680, 741, 842 occur in `walk_exit_cutset`, `separator_iff_no_vampires`, `cage_exit_cutset_imp_mateSystem` and `k4_regime_dichotomy`. FideCutset 198 and 1114 are detailed below. Token absence cannot establish transitive axiom freedom.
* `runpod_axioms_exhaustive.log` 1–26 reports 22 modules including the empty umbrella, 2,129 theorem constants, 1,180 empty, 315 with choice by summing module rows, and 2,857 other constants. Zero declared custom and zero non-standard axioms. Scope is non-internal constants. `runpod_audit.sh` 109–131 illustrates the internal-name exclusions. This is a dependency audit, not independent kernel replay of every private constant.
* `runpod_target_theorems_axioms.log` contains **1,176** distinct THM entries plus nine headers, explaining the 1,185 lines. `runpod_defs_classical.log` has 94 nonempty-axiom DECL entries and nine headers. It omits empty rows. All 720 public named target theorems match fully qualified log entries. The appendix gives individual source and log lines. No one of the seven choice-free target files inherits choice merely from importing a module that contains it.
* Proposed `Checkmate.lean` copies the logged umbrella. Proposed `AxiomCheck.lean` contains 1,230 distinct checks covering 1,196 public source theorem names, five remaining original checks and 29 boundary definitions/instances. It includes all 292 originals. The new driver needs its own remote compile. Keep the environment sweep for generated constants. Patches use paths relative to `lean-checkmate/` and change comments only. No patch was applied.

## 3. Gate 2 findings by module

### 3.1 VampireParity

`lean-checkmate/Checkmate/VampireParity.lean` against `reports/vampire_parity/v15_lean4_vampire_parity.md`. V15 15–19 and 77–128 agree with the 48 public results, 28 empty, 19 propext and one QP. The log proves dependency sets, not the claimed exclusive provenance of each dependency.

* Lines 336–469 prove enumeration independence, splitting, invariance and evenness by explicit finite list arguments. V15 27 needs parentheses around `(∀ x, P x ↔ Q x)`. V15 29–33 require the displayed finite enumeration and decidability instances, and the involution laws. `involution_three_way_decomp` counts unpaired elements and **reachable** fixed points separately.
* `Vampire` 510 means reachable from s0 with unreachable mirror. `vampire_iff_unpaired` 518 uses graph equivariance. `no_vampires_of_reach_tau_s0` 551 is forward, `reach_tau_s0_iff_no_vampires` 558 also takes decidable reachability. V15 39 should include it. `SymGameGraph` in `CageExitCutset.lean` 145–154 does not require fixed-point freedom.
* **False without a premise.** V15 40–43 says “for ANY τ-invariant filter” and states reach-to-mirror implies even cardinality. Lines 571, 600, 627, 641, 653, 665 and 832 require `h_fpf`, or supply turn flip via 533, 542, 615. Insert `∀ v, G.tau v ≠ v` together with finite decidable counting assumptions. Lines 1403–1421 and witness 5 at 1940 refute the unrestricted reading with three reachable vertices, zero vampires and one reachable fixed point. V15 66 must count `R ∩ Fix`, not all ambient fixed points.
* Lines 684–848 require predicate preservation for fixed-point reduction, disjointness and coverage for sums, and duplicate-free indices at 785. V15 49–51 must require toggle closure of the removed subset (899–907). `FreeFiberBit` 977 and `HasFreeCastleBit` 1003 require one bit working over **every** rights vector for a base. Containing an edge is insufficient. Three vertices 0000, 1000, 0100 contain edges but have no such bit. The full-state version at 1058 permits a bit indexed by placement, turn and EP.
* V15 55–65 needs `hTauMate` at 1137/1178, mirror-stable BoardLegal and reach containment at 1224/1277/1318/1363, turn flip for turn balances, invariant layer at 1318, and fixed-point freedom at 1363. Predicates at 1089–1106 do not supply a chess legality oracle. The additive identities and balance equivalence are correct. Witnesses 1484, 1569, 1725/1778, 1856, 1940 realize (reachable,vampire) counts (4,0), (3,1), (17,17) with 16 canceled, an asymmetric 1–0 mate split with reversed unreachable split, and (3,0). V15 69–73 describes analogues. Replace “every headline theorem” at source 16 with “selected results.”

### 3.2 VampireInvolutionTower

`lean-checkmate/Checkmate/VampireInvolutionTower.lean` against `reports/phase2/p2_06_lean_involution_tower.md`. The local SHA-256 matches lines 5/17. All 146 public names and the 43 empty, 65 propext, 38 QP distribution agree with lines 18–26 and 148–296.

**Exact master result, lines 8121–8125.** `c0_w1_parity_odd : cardP finiteTypeC0State C0ReachModel % 2 = 1` has no parameters, hypotheses, pending typeclass inputs, BFS certificates or reachability assumptions. Its axioms are QP. It removes an even subset using `c0_goe_even_total` and `c0_legal_parity_odd`. No circular appeal to the answer was found.

1. Lines 258–473 and 495–758 prove finite counting, Pascal/Lucas and one/two-subset results. `aTot00_c2` 809–812 is a binomial formula. `v10_lucas_knight_table_c2` 846–856 derives all nine parities for M=m+4, including (1,1)=0 and (2,2)=1. P2-06 77–97 should distinguish arithmetic from a proved chess-placement bijection. Source 449 should separate `finElems` from `finElems_length` 473 (propext) and `finiteTypeFin` (QP).
2. `Invol`, `towerFix`, `TowerPreserves` 980–1021 require an actual involution and preservation of the preceding survivor set. Lines 1026–1073 derive staged and commuting versions and unique/empty corollaries. Lines 1086–1215 restrict a toggle to pairs still in the current subset, successively wk,wq,bk,bq. The product factorization at 1189 assumes product form. The naive minimum-bit counterexample at 1203 is genuine. These results match P2-06 99–111.
3. P2-06 113–120, 307–309. Seven wing states and three QK states (1223–1338), seal budgets (1351–1385, 1408–1437) and frame count 1588 give 480 valid strata and 16,875 valid frames. `KnightSet` 2032–2056, 2164–2257 encodes zero, one or an ordered distinct pair on 64 squares. `C0State` 2281–2296 uses a frame, two free-knight sets and turn. No rights or EP field. The **raw** product has 7⁴ × 3² × 2081² × 2 = 187,158,185,298 entries. The roughly 2.08B count is a filtered external count. `C0LegalCore` 2317–2324 checks budgets, occupancy and disjointness only. `C0Legal` 2337–2340 adds the XOR turn lock from 1980–1996/2299–2300 and `C0CheckOk` 2326–2335, excluding nonmover and double knight checks via 1945–1956. This uses frame geometry, not general `inCheck`. `tauBoard` 2304–2310 **retains** turn. It is distinct from the full-state chess mirror.
4. P2-06 122–130, 310–312. I3 swaps the checking pair in both sets (2677, 2704, 2762, 2876, 2942–2960). I8 on check-free survivors implies an empty Black-to-move fixed set. I6 eliminates seals on mirror-fixed survivors (2984–3049). Pair counting at 3229, 3732–3742, 4323, 4408 and 4454–4529 proves evenness on every non-(2,2) slice. I4 uses distinct rank-reflection pairs, avoiding check squares (4554–4577, 4637). The four-stage fixed set is `C0Core75` (4743, 4754, 5095, 5216–5254). One branch toggles dead-queen king locations, retaining **queen-alive** frames (5139–5176, 5256), giving 25. Separately I5/I7 (5289–5367, 5372, 5425–5437, 5522, 5559, 5605–5610) give 27 and a unique final survivor. The intermediate three choices follow from the remaining QK coordinate. No separate three-count theorem was found. `c0FullTower` is defined, while the proof composes two reductions. Source 24–27 and P2-06 122 should avoid implying a single verified I1–I8 pipeline on chess. `coreFrame5_v10_collapse` 5617–5660 explicitly labels four constructors as C_ext and pairs them by hand. This small truth table establishes nothing about which chess frames survive.
5. P2-06 132–144, 313–321. `wingReqSqs` 5694–5708, `whiteHasPred` 5759–5774 and `hasPredInC0` 5779–5782 implement local retractions. In single check only the checker retracts to an empty nonchecking neighbor. Otherwise try a wing, knight, king toggle without double check, or knight uncapture of the queen. Black uses reflection. The blocker, check and retraction branches agree on inspection with `tracks/vampire_parity/v6_cr0_vampires/dump_930_goe.cpp` 34–48, 110–175, 203–246. No formal iff with concrete predecessor existence. `C0IsGoE` 5786 is legality and failed test. `C0ReachModel` 5794 is legality and exclusion of that set, equivalently passing the local test. `C0IsGoE_implies_checkFree` 6012, four-branch `whiteGoEInvol` 7390–7405, `goeInvolution` 7956 and its soundness 7973–7978 prove preservation, no fixed points on GoE, and even slices 8035–8063. Lines 8084–8125 subtract these. No exact 930 count follows from evenness.
6. `uStarW1_concrete_verified` 8133–8167 checks one explicit board, mirror, checks, occupancy, knight masks, model membership and local predecessor. No all-frame piece decoder or start walk. `c0_w1_symGameGraph_nonvacuity` 8311–8355 is a separate 12-vertex example, 7 reachable, 5 vampires. Imports 53–54 connect VampireParity and Attacks, with Basic transitively. No M_VAMP theorem or Rules bridge. P2-06 320–321 correctly reserves concrete reach equality, backward closure, absence of deeper unreachable states and C_ext identification for external work. `reports/vampire_parity/v06_cr0_vampire_cage.md` 21–27, 35, 43 distinguishes 2,327,464,500 candidates, 2,082,209,125 before double-check removal, 3,034,750 double checks, 930 further exclusions and 2,079,173,445 reachable. Source 2317 and 5603 misplace or fail to attribute the external 2,079,174,375. A bridge requires a representation map and proof of both inclusions, including real rights and EP history.

### 3.3 Orthodox chess

`lean-checkmate/Checkmate/Chess/{Basic,Attacks,Rules}.lean` against `reports/phase2/p2_07_lean_concrete_fide_rules.md` 27–56, 66–100, 109–148 and 152–216.

* Basic 20–129, 225–257, 346, 736–752 and 949–987 give bounded offsets, exhaustive squares and independent board updates. Promotions at 453–465 have exactly N/B/R/Q. Start ranks 1080–1097 and checks 1872–1878 match orthodox setup. `hasSingleKing` 1510 exists but is not an input condition. Attacks 22–100 queries from target to source, so `pawnAttackDr` is White −1 and Black +1. Eight knight and king offsets, first occupied ray square within seven steps and correct rook/bishop/queen tests. Pinned attackers still attack. `inCheck_eq_true_iff` 234 is existential over matching kings. With no king, check is false (also 942–946). Start checks 948–954.
* Rules 57–86 uses `FullState Board Sq`. `Splicing.lean` 215–229 derives structural equality including raw EP and rights. No clock or history. P2-07 27–28 and source 11–13, 59–62 should say effective EP is a transition invariant on valid play. `canonicalizeEp` 504–507 can only remove a supplied target. Neither it nor `applyMove` 511–521 validates history. Different raw EP fields compare unequal even on identical boards. The supplied FEN reader (`tracks/phase2/p2_07/DiffTester.lean` 119–133) canonicalizes first, masking raw-input cases.
* `isEpPseudoLegal` 386–393 checks ranks, diagonal, mover, vacancy and opposing pawn. The EP arm at 785–813 also requires the stored target. `applyBoard` 348–365 removes both pawns then places the capturer before `inCheck` at 395 and 866. This covers horizontal and diagonal discoveries. Both reverse offsets are tested by 432–442, with an existential equivalence at 468–501. Double pushes store the crossed square for the opponent only with a legal reply (275–300, 511–521). Other moves clear it. No discovered-check bug found.
* `castlePseudoLegal` 688–714 checks mover, bit, home king/rook, empty paths including b1/b8, no current check and transit/landing attacks. An attacked b-square or rook is allowed. Final king safety is rechecked after moving both pieces. A horizontal slider newly exposed by vacating e1/e8 would already attack the starting king. Masks 193–210 intersect source and destination, including promotion captures on corner rooks. Castling clears both own bits. Double pushes and EP cannot touch these home squares on valid moves. `isReset` 151–156 resets on pawn moves and captures only. `isResetMove` 264 trusts the move tag.
* Normal geometry 548–554, 572–583, 616–638, 769–813 checks direction, occupancy, blockers, promotion rank and start rank with both double-push squares vacant. Generation 907–1020 enumerates offsets/rays until first blocker, promotions on both quiet and capture, both EP directions and castles. `mem_legalMoves_iff` 1780 and `legalMoves_nodup` 2372 give exact agreement with **the encoded predicate** and uniqueness. `isCheckmate` and `isStalemate` 1024–1029 use check and empty move list, reflected at 1827/1836.
* **Reproducer.** `4k3/8/8/8/8/8/4R3/4K3 w - - 0 1` admits `e2e8` in the raw model. `targetOk` 554 and generators 907–924 only require opposing color. The rook overwrites the king and White remains safe. This is an invalid turn position, not evidence of a legal trajectory from start. Missing kings and incoherent rights likewise pass through the carrier. For a hardened API require a validated state or reject king targets consistently in the predicate, step, ray and pawn generators and reprove equivalence. Prove king uniqueness, prior-mover safety, rights and EP invariants from start. A dead K-v-K position still has moves. Dead-position and automatic draw termination are outside this generator. A walk to mate itself excludes dead prefixes by `Splicing.lean` 1002–1009.
* `fideChessRules` 2933–2963 discharges the actual fields of `Splicing.lean` 234–285, including rights transfer 2428–2463, mate transfer 2474–2508 and progress 2632–2635 using Basic 1521. P2-07 49 lists several mirror facts as fields. Replace that list with the actual record fields. `isEpCapture_mirror`, `usedRights_mirror`, `keepMask_mirror` at 169/183/243 are helpers. `fideSymEpochGraph`, `fideSymGameGraph` 2967–3009 are concrete. `fide_chess_mateSystem` 3012 requires decidable FideReachW. Lines 3027, 3247, 3272 concern existence of walks, not minimax. Line 3332 preserves clock traces, endpoint 150, resets, repetition, and mate correspondence. It constructs no 150-ply mating example. Line 3388 requires decidable C, start membership, no cage mate, closed and paired Z and all exits discharged. P2-07 51/148 checks specialization, not discharge.
* Lines 3621–3628 prove start 20/400 and no mate/stalemate by rfl, all `[]`. Lines 3633–3671 prove Fool’s Mate and mirrored opposite-starter fivefold-bounded reach (QP). `runpod_perft_stress.log` 2–8 reports PASS for start 20/400/8902, Kiwipete 48/2039, P3 14/191/2812, P4 6/264/9467, mirrored P4 6/264, P5 44/1486 and P6 46/2079. These are positions 1–6, **not depth six**. Lines 11–17 pass horizontal pin, legal EP, no neighbor, five queenside path cases, four promotion captures, missing rook and absent EP victim. P2-07 156–216 separately reports 21 divides, 58 inputs, 850 transitions. Fixture 09 at `tracks/phase2/p2_07/verify_diff_perft.py` 91 uses f3 with black f4 and white g4. Change to **g3** to exercise f4xg3 EP. The original already fails geometry. The mirror of case 08 still provides black coverage.

### 3.4 FideCutset and P2-11 B01

`lean-checkmate/Checkmate/FideCutset.lean` against `reports/fide_75_universal/f4_m11_fide_universal_castling.md` (F4) and `reports/phase2/p2_11_r5_cold_referee_f4_m11.md` (R5). **Reject “100% Gate-2 lock” at 12.** F4 14–20, 75–90, 211–213, 241–242, 256 and 454 do not establish the actual hypotheses.

* `FideReach` 376–378 means some walk to this exact state with `ClockBound 149 150 0` and `maxRep < k` (296, 397). The fivefold FIDEMateGame equivalence at 411 requires mate. The generic erasure result at 423 allows all endpoints and k≥2. `Splicing.lean` 215–229, 293–313 and 428–433 show the full mirror flips turn, placement, rights and optional EP. The clock limit permits a final 150 even for an arbitrary endpoint. Only the mate application identifies this with mate precedence.
* `fide_cage_exit_cutset_pairing` 1146–1165 requires R, k≥2, predicates C,Z, start membership, no mate in C, forward closure and opposite-start reach for reachable mates in Z, and a direct or bounded-pocket certificate on **every** first exit after a wholly internal 149/149 prefix. There is no simplicity, repetition, eventual mate or future suffix premise to hExit. F4 76 asks only about simple mating games. Lines 1166–1198 use the hypothesis and duality. `fide_cage_exit_cutset_implies_wb_eq` 1234–1267 adds finite enumeration, decision instances and mirror-invariant layer. Arbitrary color-sensitive signatures need justification. `fide_cage_exit_cutset_imp_mateSystem` 1348–1372 needs finite enumeration and decidability of mate and White reach. `toyFideCutset_all_channels_nonvacuity` 2047–2068 gives toy W=B=1 only.
* **B01-a** (R5 20,45,64–65,87). Exact endpoint equivalence and full-state mirror pairing follow conditionally. No existential quotient by rights. R5 reports the 29/28-ply counterexamples, with reverse exclusion resting on external V1 evidence. Chess960 proves positive reach and a different-rights 38-ply pairing only. A pointwise counterexample defeats this bijection, not numerical W=B by every possible argument. A board theorem must count distinct projected endpoints and prove paired existential fibers.
* **B01-b,d** (R5 66–74,78–79). `ChannelB4EpochEnd` 676–684 quantifies over all quiet walks without an original clock/length bound, including nil at a reset-ready nonmate. `IsResetReady` 595 requires a reset edge. The alternative must reach exact Q under 149/149, or exact mate under 149/150. Only `fide_channel_B4_epochEnd_sound` 690–706 assumes the actual concatenation is clock bounded. An overlong original does not itself disprove B4, but replay of that walk cannot establish the general condition. A nonmate vampire blocks the nil clause **if reset-ready**. R5 79 should retain this qualification.
* **B01-c** (R5 75–77,142). F4 241 assumes empty rights at Q, which does not imply empty rights at exit v. `ChannelB2NoCastle` 851–856 requires the entire prefix castle-free, empty rights at v, and opposite reach for every no-castle 75-valid mate, without the extra final-empty restriction in F4 78. F4 80/256 relies on later rights usage. `DirectExitDischarged` 908–914 has no such suffix. B1a 603–606 always requires 149/149, unlike F4 77's terminal exception. B1b 740–755 implies B4, so B4 is weaker as a premise, more general as a method. B3 945–962 descends on every eligible continuation of the current prefix. F4 79 considers one game's exit. F4 88 assumes the alternative to Q even though 80 admits other escapes. Line 398 needs an already legal clock-bounded concatenation. Erasure preserves that bound.
* **Choice.** Line 66 says “zero custom axioms”, accurate. Lines 103, 137/164 and 174/198 use classical reasoning or upstream `walk_exit_cutset`. `walk_first_exit_chess` 1105/1114 feeds 1170 then 1268 and 1371. All three masters use CQP. There are 33 choice-dependent public theorems, 13 further theorem records and seven non-theorems (ToyStep, toyB3SymGraph, ToyMove.mirror/isReset/keepMask, toyFideFinite, toyFideCutsetRules). Even `fide_reach_generic_kfold_eq_75only` and B4 soundness use CQP. `walk_first_exit_chess_dec` 1080 uses only propext, contradicting “axiom-free” at 1078. Rules 3537 uses this version and the concrete master is QP. F4 448 must withdraw its blanket “Axiom-free” and update the obsolete Wave-5 status. The B01 patch corrects documentation only. A new game-level bounded interface and quotient proof remain open.

### 3.5 FideValueVacuity

`lean-checkmate/Checkmate/FideValueVacuity.lean` against `reports/phase2/p2_08_lean_fide_value_vacuity.md`. The main contraction chain is genuine. P2-08 15 collapses three different domains into “any empty-history state”. Retain the narrower signatures at 144–168, 180–216 and 269–284.

* **Inputs.** `EpochGame` 487–512 assumes decidable equality on V, finite move lists of reset flags and successors, alternating turns, a bounded natural rank preserved on quiet moves and strictly increasing on resets, disjoint mate flags with no moves at mate, and a supplied draw flag. No proof that flags, equality, rank or reset match chess. Finite V is unnecessary for finite caps. No symmetry or determinacy oracle enters minimax. Empty lists yield draw (275–289). `measure` 563 and descent 572 use `(maxRank - rank v) * (K + 1) + (K - hm)`. Fuel stability at 660/717 prevents cutoff artifacts on live paths.
* **Precedence and claims.** `hitRep` 615 counts the arrival plus prior occurrences. `RepStricter` 622 orders smaller finite thresholds first with `none` unbounded. `valDrawFuel`, `valK`, `valKEpochFuel`, `valClaimRespFuel` and `valClaimFullFuel` at 639, 883, 1021, 1152 and 1296 put mate before draws. A mate at 150 or a supplied fifth occurrence returns the winner. A terminal mate cannot actually be visited five times during continuing legal play. At 1296–1324 the outer clock and repetition terminate automatically. Lines 1312–16 give the mover the better of draw and play for a qualifying successor excluding mate and positional draw. Lines 1317–20 give the current player a claim on arrival. This is an option-value model of intended and completed moves. It does not encode arbiter procedure.
* **Exact equality.** `fide_2player_kfold_value_vacuity` 1819 proves mandatory full history, mandatory epoch and responder-only repetition at every finite k ≥ 2 equal mandatory clock K without repetition for every hm with empty history. `fide_2player_kfold_vacuity_2_3_5_inf` 1852 explicitly chains mandatory 2,3,5,none at reset. `fide_2player_fullClaim_kfold_vacuity` 1838 requires hm=0, empty history, 1 ≤ Kclaim ≤ Kmand, kclaim ≥ 2 finite and `RepStricter (some kclaim) kmand`. Its RHS is at **Kclaim**. At 1417 `valClaimFull_eq_valK_of_not_triggered` works on arbitrary histories with nested thresholds and a false root trigger. It covers none/none, not a disabled inner repetition with a finite outer limit. The latter does not follow by direct specialization. Do not print a single unrestricted claimable equality.
* **Counterexample already in the file.** `witness5_claimable_triggered_root_foil` 3886–3895 gives White win under optional 2 inside 4 versus draw at mandatory 2 with hm=2 and [] (both repetition options none). This refutes unrestricted optional-to-mandatory substitution. It does not by itself refute every possible optional-to-optional equivalence. `witness2_ghi_mid_epoch_counterexample` 3548 also blocks arbitrary history erasure. Replace P2-08 15–16 with the three quantified statements above.
* **Ordering.** `GameVal.ContractLe x y` 217 means x is draw or x=y. `valDraw_contract_mono` 817 needs nested draw triggers and ordered clocks. `valDraw_sign_invariance` 866 bars opposite decisive results even for incomparable truncations of the same game. `universal_contraction_toward_zero` 2764 and `fide_50_75_inf_master_chain` 2796–2814 give the P2-08 20–25 chain at (s,0,[]) for an explicit finite V. The inequalities use mandatory (100,3), mandatory (150,5), then unbounded. The first equals optional (100,3) inside mandatory (150,5) by 1819 and 1838. Thus the 50 claim is included, the 75 limit is compulsory, and an unbounded draw forces both draws. No claim that a player must claim at 100.
* **Infinity and strategies.** `WinInW`/`WinInB` 2035–52, stabilization 2245/2293 and `valInf` 2299 compute finite reachability attractors with draw outside both. Lines 2465, 2577, 2630, 2722 and `valInfKFold_eq_valInf` 2730 concern mandatory repetition at infinity. No full-claim coinductive game-tree theorem. `phiW` 1642, `winStratW` 1868, `ForcesSimpleMateW` 1878 and `winStratW_forces_nodup_mate` 1918 start with a White win and hm ≤ K. Replace “pure-board” in P2-08 17 by “positional on V, independent of the separate clock and history”. Distinct V may share a placement.
* **Symmetry.** Lines 2843 and 2852–67 separate a generic fixed-point result from `SymEpochGame` with turn flip and therefore no fixed vertex. Lines 2906/3040 transport finite histories and infinite values. Lines 3075, 3146, 3193, 3206, 3268 require a pass, unique move or forced target with the respective clock hypotheses. Mere cooperative reach gives no sign, illustrated at 3842. `parity_cage_blocks_tau_reach` 3342 assumes the backward-closed cage, preserved bit and opposite target bit. P2-08 31 should say “conditional on these cage data”. It supplies no standard-chess instance.
* P2-08 12, 55–63 quotes “497 public declarations”. The current non-internal filter gives 208 theorem and 219 other records. Reconcile filters before reusing 497. Lines 66–103 give 38 rows, not 37. Zero choice is supported. Correct stale source names at 20/43 and qualify 1290–95, 1817–18, 1837, 1865, 1872, 3068.

### 3.6 Chess960Parity

`lean-checkmate/Checkmate/Chess960Parity.lean` against `reports/phase2/p2_09_lean_chess960_and_mvamp30.md` 16–19, 28–55, 72–103, 120–125. The 108 checks and both mate witnesses perform real kernel computation. Restrict “Exact Concrete 8×8 FIDE” to valid states of this separate engine (imports 46–48).

* `BackRank` 122–154 generates mirrored home rows and castling configuration, with start construction 158–162. `updateRights` 390 uses configured origins. `stepCastle?` 501–539 checks bit, distinct origins and actual friendly king and rook, both inclusive paths empty except those origins, every king path square unattacked on the original board, then deletes both sources before writing c/d or g/f and checking final safety. This accommodates overlap, stationary pieces and swaps. `stepCastle?_mirror` 547 proves equivariance. No equivalence theorem with an independent ruleset.
* `stepNormal?` 670–795 implements piece geometry, promotion, capture, EP removal and final check. Double pushes 444–453, 703–706 use legal EP in true mode. False stores every crossed target, even without adjacent pawns. Replace “pseudo-legal” at 9/669 by “raw FEN”. Lines 718 and 737 trust the EP rank. On malformed `7k/8/8/8/3pP3/8/8/K7 w - d5 0 1`, White e4xd5 EP can remove d4. Require White rank 5 or Black rank 4 at both branches, or restrict inputs. Enemy king targets are also accepted on corrupt positions. Neither defect demonstrates a bad witness from start.
* `stepNormal?_mirror` 964 and `stepMove?_mirror` 1109 transport steps. Search 1119–1208 and `hasLegalMove_eq_true_iff` 1574, `no_legal_move_of_hasLegalMove_false` 1627, `isCheckmate_iff` 1666 and `isCheckmate_mirror` 1687 connect Boolean rejection to all moves. `chess960Graph` 1699, `standardGraph` 1723 and 1889–1936 give finite reach decidability for that relation. Lines 1941–49 link successful replay to Reach. Decidability alone supplies no executed negative reach search.
* `mvamp30_legal_reach_and_checkmate` 2161–2180 and `mbvamp30_legal_reach_and_checkmate` 2201–2219 verify the supplied 29-ply Kkq and 28-ply KQk lines, exact boards, 30 pieces, 16 pawns, check and no reply under both modes. `tau_mvamp30_board_only_paired_38ply` 2240–2259 matches reflected placement and turn with k instead of KQk. Hardcoded proposed moves and boards are checked inputs. No proof of shortest play, unique checking piece or opposite-starter unreachability. P2-09 44 should say “candidate vampires”. Keep 120–122 and its external V1 exclusion.
* `scharnagl` 2329, recovery 2365, validity 2397 and enumeration 2416–34, `allChess960_length` 2446, index 518 at 2450, `allChess960_nodup` 2631 and `allChess960_all_valid` 2641 establish 960 distinct valid outputs. Avoid reading the forward checks as an inverse theorem for arbitrary valid inputs. The contiguous QNN pattern and filter at 2648–64, 2684–95 yield 108 and 852 with standard outside S.
* `classSWitness13` 2710–37 supplies actual moves. The checker at 2761 runs non-pawn normal steps with raw EP, checks rights, EP and absence of check. Lines 2739/2781 transfer replay to both modes. There is no separate no-capture guard. Restoration of the full initial material after these non-pawn moves excludes captures by material reasoning. Lines 2826–46 bypass non-S only and reduce ten slices by `decide`. `all_108_classS_13ply_kernel_check` 2850 and `classS_reach_tau_s0_13ply` 2874 then feed 2003/2027, `classS_chess960_zero_vampires_and_even_parity` 2902 and `all_108_classS_chess960_even_parity` 2922. Conclusion for **members of S** under both modes is reach-to-mirror, zero vampires, total and invariant-layer evenness and equal mate counts. P2-09 55 must retain the S restriction. Lines 123–125 correctly exclude termination rules, the other 852 and bare diagrams. Replace “All 28 Public Theorems” at 72/103 with “27 selected theorems and one instance” (85). There are 66 public source theorems.

### 3.7 InvariantDefense Part 8

`lean-checkmate/Checkmate/InvariantDefense.lean` 753–1401 against `reports/phase2/p2_15_machine_synthesized_8piece_fortress.md` 16, 22, 28, 42–45, 92–104, 152–163 and 173–198. **Accept the abstract safety theorem. Reject “exact FIDE” and “connecting directly” at 28 and 157–159.** Source 49 imports Symmetry. Part 8 at 773 is a section. There is no `FideFortressCertificate` or link to P2-08.

* `FortressGame` 778–788 assumes relations, defender mate, a Boolean reset flag and safe exits excluding defender mate and closed under both relations. Defender moves cannot originate at a defender mate. No legality, turn or board representation law. `ClosedFortressCert` 812–820 requires two predicates excluding defeat, closure under every attacker step and one legal policy step from each defended state to a safe exit or attacker set. Root membership is separate. The predicates may be empty. P2-15 42–45's seed inclusion and FEN validity need independent proofs.
* Lines 827–844 express safety at all finite horizons. Lines 849–889 give wins against a fixed policy, counting absent or illegal responses as failures. Lines 892, 919, 937, 954, 963 and 976 prove strategy erasure, no finite defeat from either certified side, including arbitrary history-dependent attacker strategies from attacker roots, and safety without a policy argument. This is sufficient for infinite safety where defeat has a finite witness. The policy-free conclusion does not assert every defense works. There is no proof that the value is exactly draw.
* `fideNextClock`, `countKey`, `kFoldTriggered` 992–1004 accept arbitrary reset, key and comparison. `FideAttackerWins` 1013–1031 assumes a live attacker root with history already including that root, makes no initial cutoff test, prioritizes defender mate after attack, then imposes clock and repetition guards on arrivals. No optional claim. `closedFortress_master_fide_safety` 1116–1126 gives universal non-winning for mandatory (100,3) and (150,5), all histories and clocks. It does not model a joint optional 50/3 inside mandatory 75/5 protocol.
* **History bug.** `FideAttackerWinsDef` 1034–1048 evaluates `repTrig hist s` as a new arrival, then tests the next arrival with the same hist and recurses with `s₂ :: hist`. Under prior-history semantics d → a → d starting at defender d with [] misses the second d. Preloading d double-counts the initial arrival. Use `let hist₁ := s :: hist`, test `repTrig hist₁ s₂` and pass `s₂ :: hist₁` to the attacker recursion. Provide a live-root wrapper for 1013 with prior history and initial draw checks. Reprove 1076 after the correction. These are semantic changes excluded from the documentation patch. `fideAttackerWins_imp_inf` 1055 and its defender version 1076 erase guards, so the safety consequence 1100–1126 survives as stated for these encoded predicates. A one-way implication alone does not prove strictness or exact draw semantics.
* `FinFortressGame` 1133 and `verifyFinFortressCert` 1230 concern supplied Fin n tables. `verifyFinFortressCert_sound` 1254 is a **definition** building a certificate from success. `miniKQvsKRP` 1312–1399 has seven vertices, attacker roots 0/1, policy 2→1, 3→0, 4→5 and safe absorbing 5. Vertex 6 is mate-labeled via an unused defender edge 2→6. No attacker step mates there and reaching it by defense does not trigger the immediate post-attack mate test. Replace “concrete ... KQ vs KRP” at 162 with “seven-vertex abstract graph”. `miniKQvsKRP_cert_valid` 1370 is checked by decide. `miniKQvsKRP_master_safety` 1382 applies the theorem to the toy.
* P2-15 22 and 92–103 report four 8-piece seeds, 15,990 + 43,184 = 59,174 states and 286,030 attacker + 43,184 policy = 329,214 checks externally. No JSON ingestion or proof of complete legal moves, key fidelity or safe-exit semantics in Lean. Retain the external classification at 198. Replace “every single legal move” at 16 by “all White moves and one verified Black policy reply per defended state”. To upgrade, prove the FEN mapping, legal successor coverage, selected policy legality, atomic exit closure or absorbing abstraction, and seed inclusion.
* P2-15 173–186 has 14 entries including the soundness definition. All 14 are empty. Four public helper theorems at 1167, 1185, 1205 and 1224 were omitted. Correct 28, 189 and 197 to 17 public Part 8 theorems with empty dependencies plus the soundness definition. `SafetyGame.toDefeatFortressGame` 793–803 depends on CQP through earlier results including `not_isDefeat_of_drawExit` 91 at line 800. This does not contaminate the generic master.

## 4. Release checks for a remote scratch copy

1. Use the supplied unified umbrella as `Checkmate.lean` and the proposed driver as `Checkmate/AxiomCheck.lean`. Run `lake clean && lake build` and separately `lake env lean Checkmate/AxiomCheck.lean`. Require exit 0, 1,230 distinct successful answers, all 292 previous names, all 720 target theorem sets as in the appendix (compare as sets), the adapter CQP, the tower master QP and the 17 Part 8 public theorems empty. Re-run `Lean.collectAxioms` for all non-internal constants. Archive source hashes with logs. Check both diffs with `git apply --check` in the scratch root. After applying only there, rebuild and compare dependencies. Documentation changes must leave code unchanged.
2. Orthodox EP. Correct fixture 09 to `7K/8/8/8/R4pPk/8/8/8 b - g3 0 1`. Require geometric opportunity, then no legal f4g3 and no effective EP. On `6kb/8/8/3pP3/8/8/1K6/8 w - d6 0 1` e5d6 exposes h8–b2 and must fail. On `1b5k/8/8/3pP3/8/8/7K/8 w - d6 0 1` it blocks b8–h2 and must succeed. Also test `4r2k/8/8/2PpP3/8/8/8/4K3 w - d6 0 1` with c5d6 legal, e5d6 pinned, effective d6 retained. Run raw and canonical inputs separately and compare successor rights, EP, check, reset and move sets. Record malformed examples in §§3.3 and 3.6 as expected input-domain failures.
3. Chess960. Use configured origins with all other paths empty, correct rights and a remote safe Black king. Test Kg1/Rh1 stationary king, Ke1/Rf1 stationary rook and Kf1/Rg1 swap, all ending Kg1/Rf1. For Kc1/Rb1 with enemy Ra1, queenside castling must fail because the rook vacates the shield. Mirror colors. Exercise every generated array in both modes, compare full successor sets with an independent engine after translating castle notation, and independently count captures and checks in all 108 replays.
4. Values. At hm=149 test a quiet mate, quiet nonmate and reset under 150, plus a synthetic fifth-key mate. Expect win, draw, reset clock zero and win respectively with suitable terminal flags. At hm=99/100 test intended move and arrival options for both sides including a winning refusal. Recheck the triggered-root foil. For Part 8 test d→a→d with r=2 and a missing policy response on revisit, and a root already at K before an immediate attack. Compare the current and corrected guards.

## Appendix A. Public target theorem ledger

Each row identifies the source line in the indicated module, exact Lean name, line in `runpod_target_theorems_axioms.log` and transitive axiom set. Module paths are `lean-checkmate/` plus the dotted name with dots replaced by slashes and `.lean` appended. Generated records are included in section 1 totals only.

### Checkmate.VampireParity

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 336 | `Checkmate.VampireParity.cardP_congr_iff` | 72 | `[]` |
| 346 | `Checkmate.VampireParity.cardP_finiteType_independent` | 73 | `[]` |
| 363 | `Checkmate.VampireParity.cardP_split` | 79 | `[]` |
| 391 | `Checkmate.VampireParity.cardP_eq_zero_of_forall_not` | 19 | `[]` |
| 399 | `Checkmate.VampireParity.cardP_involution_dec` | 55 | `[]` |
| 436 | `Checkmate.VampireParity.cardP_even_of_involution_no_fix` | 59 | `[]` |
| 469 | `Checkmate.VampireParity.involution_three_way_decomp` | 46 | `[]` |
| 518 | `Checkmate.VampireParity.vampire_iff_unpaired` | 71 | `[]` |
| 533 | `Checkmate.VampireParity.tau_fpf_of_turn_flip` | 29 | `[]` |
| 542 | `Checkmate.VampireParity.fullState_mirror_fpf` | 53 | `[]` |
| 551 | `Checkmate.VampireParity.no_vampires_of_reach_tau_s0` | 14 | `[]` |
| 558 | `Checkmate.VampireParity.reach_tau_s0_iff_no_vampires` | 43 | `[]` |
| 571 | `Checkmate.VampireParity.card_reachable_filter_mod2_eq_vampires_filter_mod2` | 37 | `[propext]` |
| 600 | `Checkmate.VampireParity.card_reachable_mod2_eq_vampires_mod2` | 34 | `[propext]` |
| 615 | `Checkmate.VampireParity.card_reachable_mod2_eq_vampires_mod2_of_turn` | 8 | `[propext]` |
| 627 | `Checkmate.VampireParity.card_reachable_layer_mod2_eq_vampires_layer_mod2` | 17 | `[propext]` |
| 641 | `Checkmate.VampireParity.card_reachable_even_of_no_vampires` | 4 | `[propext]` |
| 653 | `Checkmate.VampireParity.card_reachable_layer_even_of_no_vampires` | 32 | `[propext]` |
| 665 | `Checkmate.VampireParity.card_reachable_even_of_forall_not_vampire` | 30 | `[propext]` |
| 684 | `Checkmate.VampireParity.cardP_mod2_eq_fixedPoints_mod2` | 36 | `[propext]` |
| 695 | `Checkmate.VampireParity.cardP_disjoint_union_two` | 26 | `[]` |
| 724 | `Checkmate.VampireParity.cardP_disjoint_union_fin` | 56 | `[]` |
| 776 | `Checkmate.VampireParity.cardP_vampire_mod2_disjoint_union` | 41 | `[]` |
| 785 | `Checkmate.VampireParity.cardP_disjoint_union_list` | 5 | `[]` |
| 832 | `Checkmate.VampireParity.card_reachable_mod2_eq_vampire_disjoint_union` | 76 | `[propext]` |
| 861 | `Checkmate.VampireParity.toggleCastleBit_invol` | 66 | `[]` |
| 867 | `Checkmate.VampireParity.toggleCastleBit_ne` | 63 | `[]` |
| 880 | `Checkmate.VampireParity.toggleRightsMap_invol` | 15 | `[]` |
| 887 | `Checkmate.VampireParity.toggleRightsMap_fpf` | 13 | `[]` |
| 899 | `Checkmate.VampireParity.castling_hypercube_mod2_cancellation` | 69 | `[propext]` |
| 942 | `Checkmate.VampireParity.mem_allRights` | 45 | `[]` |
| 1018 | `Checkmate.VampireParity.freeFiberBit_pickFreeBit` | 11 | `[]` |
| 1038 | `Checkmate.VampireParity.castling_hypercube_auto_cancellation` | 3 | `[propext]` |
| 1058 | `Checkmate.VampireParity.fullState_castling_hypercube_mod2_cancellation` | 61 | `[propext]` |
| 1137 | `Checkmate.VampireParity.unreachable_mate_balance_iff_reachable_mate_balance` | 33 | `[]` |
| 1178 | `Checkmate.VampireParity.unreachable_mate_vampire_duality` | 20 | `[]` |
| 1224 | `Checkmate.VampireParity.unreachable_graph_mate_balance_iff_reachable_mate_balance` | 6 | `[]` |
| 1277 | `Checkmate.VampireParity.unreachable_turn_asymmetry_eq_vampire_turn_asymmetry` | 42 | `[]` |
| 1318 | `Checkmate.VampireParity.unreachable_turn_asymmetry_layer` | 18 | `[]` |
| 1363 | `Checkmate.VampireParity.unreachable_boardLegal_parity_eq_vampires_parity` | 24 | `[propext]` |
| 1403 | `Checkmate.VampireParity.board_only_fixed_point_parity` | 67 | `[propext]` |
| 1414 | `Checkmate.VampireParity.graph_fixed_point_parity` | 57 | `[propext]` |
| 1484 | `Checkmate.VampireParity.witness1_zero_vampires_even_reach` | 64 | `[propext]` |
| 1569 | `Checkmate.VampireParity.witness2_one_vampire_odd_reach` | 65 | `[propext]` |
| 1725 | `Checkmate.VampireParity.witness3_castling_hypercube_cancellation` | 51 | `[propext]` |
| 1778 | `Checkmate.VampireParity.witness3_matches_chess_finiteTypeRights` | 31 | `[Quot.sound, propext]` |
| 1856 | `Checkmate.VampireParity.witness4_asymmetric_unreachable_mate_duality` | 48 | `[]` |
| 1940 | `Checkmate.VampireParity.witness5_board_only_fixed_point_parity` | 52 | `[propext]` |

### Checkmate.VampireInvolutionTower

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 258 | `Checkmate.VampireInvolutionTower.pigeonhole_list` | 196 | `[]` |
| 274 | `Checkmate.VampireInvolutionTower.cardP_sub_even_mod2` | 180 | `[propext]` |
| 343 | `Checkmate.VampireInvolutionTower.cardP_prod` | 250 | `[Quot.sound, propext]` |
| 374 | `Checkmate.VampireInvolutionTower.cardP_ofEquiv` | 125 | `[Quot.sound, propext]` |
| 402 | `Checkmate.VampireInvolutionTower.cardP_eq_one_of_unique` | 114 | `[]` |
| 439 | `Checkmate.VampireInvolutionTower.cardP_true_eq_length` | 202 | `[]` |
| 473 | `Checkmate.VampireInvolutionTower.finElems_length` | 87 | `[propext]` |
| 495 | `Checkmate.VampireInvolutionTower.choose_zero_right` | 158 | `[]` |
| 498 | `Checkmate.VampireInvolutionTower.choose_zero_succ` | 84 | `[]` |
| 500 | `Checkmate.VampireInvolutionTower.choose_succ_succ` | 168 | `[]` |
| 502 | `Checkmate.VampireInvolutionTower.choose_one_right` | 151 | `[]` |
| 507 | `Checkmate.VampireInvolutionTower.choose_two_succ` | 257 | `[]` |
| 510 | `Checkmate.VampireInvolutionTower.choose_two_double` | 95 | `[propext]` |
| 524 | `Checkmate.VampireInvolutionTower.choose_two_eq` | 220 | `[propext]` |
| 530 | `Checkmate.VampireInvolutionTower.card_subsets_1_even` | 201 | `[propext]` |
| 537 | `Checkmate.VampireInvolutionTower.card_subsets_2_parity` | 82 | `[propext]` |
| 556 | `Checkmate.VampireInvolutionTower.choose_concrete_parities` | 272 | `[]` |
| 564 | `Checkmate.VampireInvolutionTower.cardP_subsets_1_eq` | 89 | `[Quot.sound, propext]` |
| 570 | `Checkmate.VampireInvolutionTower.cardP_subsets_1_even` | 211 | `[Quot.sound, propext]` |
| 677 | `Checkmate.VampireInvolutionTower.cardP_subsets_2_eq` | 143 | `[Quot.sound, propext]` |
| 712 | `Checkmate.VampireInvolutionTower.cardP_subsets_2_parity` | 122 | `[Quot.sound, propext]` |
| 720 | `Checkmate.VampireInvolutionTower.choose_mod2_0` | 120 | `[]` |
| 723 | `Checkmate.VampireInvolutionTower.choose_mod2_1` | 169 | `[]` |
| 726 | `Checkmate.VampireInvolutionTower.choose_mod2_2` | 176 | `[propext]` |
| 741 | `Checkmate.VampireInvolutionTower.choose_add_two_mod2` | 277 | `[propext]` |
| 758 | `Checkmate.VampireInvolutionTower.lucas_step_mod2` | 134 | `[propext]` |
| 846 | `Checkmate.VampireInvolutionTower.v10_lucas_knight_table_c2` | 101 | `[propext]` |
| 1001 | `Checkmate.VampireInvolutionTower.towerFix_iff` | 285 | `[propext]` |
| 1026 | `Checkmate.VampireInvolutionTower.cardP_mod2_involutionTower` | 147 | `[propext]` |
| 1038 | `Checkmate.VampireInvolutionTower.towerPreserves_of_commuting` | 94 | `[]` |
| 1056 | `Checkmate.VampireInvolutionTower.cardP_mod2_commutingTower` | 189 | `[propext]` |
| 1064 | `Checkmate.VampireInvolutionTower.cardP_mod2_eq_one_of_unique_towerFix` | 106 | `[propext]` |
| 1073 | `Checkmate.VampireInvolutionTower.cardP_mod2_eq_zero_of_empty_towerFix` | 222 | `[propext]` |
| 1090 | `Checkmate.VampireInvolutionTower.restrictedCastleToggle_invol` | 283 | `[]` |
| 1108 | `Checkmate.VampireInvolutionTower.restrictedCastleToggle_preserves` | 162 | `[]` |
| 1116 | `Checkmate.VampireInvolutionTower.restrictedCastleToggle_fix_iff` | 166 | `[]` |
| 1162 | `Checkmate.VampireInvolutionTower.seq_castle_hypercube_mod2` | 233 | `[propext]` |
| 1189 | `Checkmate.VampireInvolutionTower.seq_castle_product_fiber_parity` | 185 | `[Quot.sound, propext]` |
| 1203 | `Checkmate.VampireInvolutionTower.naive_min_toggle_not_invol` | 174 | `[]` |
| 1251 | `Checkmate.VampireInvolutionTower.WingState.mirror_invol` | 244 | `[]` |
| 1264 | `Checkmate.VampireInvolutionTower.WingState.parity_mirror` | 230 | `[]` |
| 1303 | `Checkmate.VampireInvolutionTower.WingState.all_nodup` | 228 | `[]` |
| 1305 | `Checkmate.VampireInvolutionTower.WingState.mem_all` | 219 | `[propext]` |
| 1336 | `Checkmate.VampireInvolutionTower.QKState.all_nodup` | 238 | `[]` |
| 1338 | `Checkmate.VampireInvolutionTower.QKState.mem_all` | 221 | `[propext]` |
| 1385 | `Checkmate.VampireInvolutionTower.c0Stratum_valid_count` | 225 | `[Quot.sound, propext]` |
| 1447 | `Checkmate.VampireInvolutionTower.C0Frame.mirror_invol` | 138 | `[propext]` |
| 1450 | `Checkmate.VampireInvolutionTower.C0Frame.cW_mirror` | 144 | `[]` |
| 1454 | `Checkmate.VampireInvolutionTower.C0Frame.cB_mirror` | 197 | `[]` |
| 1458 | `Checkmate.VampireInvolutionTower.C0Frame.tW_mirror` | 278 | `[]` |
| 1467 | `Checkmate.VampireInvolutionTower.C0Frame.tB_mirror` | 145 | `[propext]` |
| 1472 | `Checkmate.VampireInvolutionTower.C0Frame.valid_mirror` | 96 | `[propext]` |
| 1483 | `Checkmate.VampireInvolutionTower.C0Frame.fW_mirror` | 209 | `[]` |
| 1487 | `Checkmate.VampireInvolutionTower.C0Frame.fB_mirror` | 243 | `[propext]` |
| 1491 | `Checkmate.VampireInvolutionTower.C0Frame.seals_eq_tW_add_tB` | 289 | `[]` |
| 1511 | `Checkmate.VampireInvolutionTower.C0Frame.fW_add_fB_of_valid` | 229 | `[propext]` |
| 1588 | `Checkmate.VampireInvolutionTower.c0Frame_valid_count` | 292 | `[Quot.sound, propext]` |
| 1746 | `Checkmate.VampireInvolutionTower.sqIdx_inj` | 116 | `[propext]` |
| 1756 | `Checkmate.VampireInvolutionTower.sqColor_flipRank` | 258 | `[]` |
| 1760 | `Checkmate.VampireInvolutionTower.flipRank_ne_self` | 139 | `[]` |
| 1772 | `Checkmate.VampireInvolutionTower.pairKey_flipRank` | 281 | `[]` |
| 1776 | `Checkmate.VampireInvolutionTower.pairKey_eq_iff` | 165 | `[propext]` |
| 1872 | `Checkmate.VampireInvolutionTower.isAlwaysFixedSq_flipRank` | 255 | `[]` |
| 1916 | `Checkmate.VampireInvolutionTower.frameOcc_mirror` | 123 | `[propext]` |
| 1958 | `Checkmate.VampireInvolutionTower.isWkChk_mirror` | 191 | `[propext]` |
| 1972 | `Checkmate.VampireInvolutionTower.isBkChk_mirror` | 105 | `[propext]` |
| 1997 | `Checkmate.VampireInvolutionTower.baseMW_mirror` | 248 | `[]` |
| 2022 | `Checkmate.VampireInvolutionTower.baseMB_mirror` | 159 | `[propext]` |
| 2065 | `Checkmate.VampireInvolutionTower.KnightSet.mkTwo_comm` | 223 | `[propext]` |
| 2074 | `Checkmate.VampireInvolutionTower.KnightSet.mem_mkTwo` | 103 | `[propext]` |
| 2082 | `Checkmate.VampireInvolutionTower.KnightSet.card_mkTwo` | 183 | `[propext]` |
| 2085 | `Checkmate.VampireInvolutionTower.KnightSet.colorParity_mkTwo` | 167 | `[propext]` |
| 2093 | `Checkmate.VampireInvolutionTower.KnightSet.ext_two` | 216 | `[propext]` |
| 2100 | `Checkmate.VampireInvolutionTower.KnightSet.two_eq_mkTwo` | 215 | `[propext]` |
| 2112 | `Checkmate.VampireInvolutionTower.KnightSet.flipRank_mkTwo` | 109 | `[propext]` |
| 2119 | `Checkmate.VampireInvolutionTower.KnightSet.flipRank_invol` | 236 | `[propext]` |
| 2130 | `Checkmate.VampireInvolutionTower.KnightSet.card_flipRank` | 240 | `[propext]` |
| 2138 | `Checkmate.VampireInvolutionTower.KnightSet.mem_flipRank` | 205 | `[propext]` |
| 2148 | `Checkmate.VampireInvolutionTower.KnightSet.colorParity_flipRank` | 146 | `[propext]` |
| 2239 | `Checkmate.VampireInvolutionTower.KnightSet.allElems_nodup` | 152 | `[Quot.sound, propext]` |
| 2257 | `Checkmate.VampireInvolutionTower.KnightSet.mem_allElems` | 135 | `[Quot.sound, propext]` |
| 2310 | `Checkmate.VampireInvolutionTower.tauBoard_invol` | 163 | `[propext]` |
| 2390 | `Checkmate.VampireInvolutionTower.mW_tauBoard` | 157 | `[propext]` |
| 2396 | `Checkmate.VampireInvolutionTower.mB_tauBoard` | 91 | `[propext]` |
| 2402 | `Checkmate.VampireInvolutionTower.C0LegalCore_tauBoard` | 224 | `[Quot.sound, propext]` |
| 2456 | `Checkmate.VampireInvolutionTower.KnightSet.mapInj_mkTwo` | 254 | `[propext]` |
| 2465 | `Checkmate.VampireInvolutionTower.KnightSet.mapInj_invol` | 129 | `[propext]` |
| 2481 | `Checkmate.VampireInvolutionTower.KnightSet.card_mapInj` | 188 | `[propext]` |
| 2489 | `Checkmate.VampireInvolutionTower.KnightSet.mem_mapInj_invol` | 137 | `[propext]` |
| 2507 | `Checkmate.VampireInvolutionTower.KnightSet.colorParity_mapInj_of_pres` | 242 | `[propext]` |
| 2534 | `Checkmate.VampireInvolutionTower.C0CheckFree_tauBoard` | 170 | `[propext]` |
| 2543 | `Checkmate.VampireInvolutionTower.C0Legal_checkFree_tauBoard` | 161 | `[Quot.sound, propext]` |
| 2567 | `Checkmate.VampireInvolutionTower.swapTwoSqs_invol` | 99 | `[]` |
| 2580 | `Checkmate.VampireInvolutionTower.swapTwoSqs_inj` | 115 | `[]` |
| 2606 | `Checkmate.VampireInvolutionTower.wkCheckSqs_props` | 192 | `[]` |
| 2630 | `Checkmate.VampireInvolutionTower.bkCheckSqs_props` | 270 | `[]` |
| 2704 | `Checkmate.VampireInvolutionTower.invI3_chkSwap_invol` | 98 | `[propext]` |
| 2762 | `Checkmate.VampireInvolutionTower.invI3_preserves_C0Legal` | 148 | `[Quot.sound, propext]` |
| 2876 | `Checkmate.VampireInvolutionTower.invI3_fix_iff` | 286 | `[propext]` |
| 2942 | `Checkmate.VampireInvolutionTower.invI3_preserves_stm` | 107 | `[propext]` |
| 2946 | `Checkmate.VampireInvolutionTower.invI3_preserves_card` | 291 | `[propext]` |
| 2960 | `Checkmate.VampireInvolutionTower.c0_legal_btm_even` | 276 | `[Quot.sound, propext]` |
| 2990 | `Checkmate.VampireInvolutionTower.invI6_sealFlip_invol` | 251 | `[propext]` |
| 3006 | `Checkmate.VampireInvolutionTower.invI6_preserves_tauFix` | 126 | `[propext]` |
| 3044 | `Checkmate.VampireInvolutionTower.tauFix_and_I6Fix_forces_zeroSeals_22` | 217 | `[propext]` |
| 3229 | `Checkmate.VampireInvolutionTower.cardP_pairInList_exact` | 287 | `[Quot.sound, propext]` |
| 4323 | `Checkmate.VampireInvolutionTower.c0_legal_20_stm_even` | 279 | `[Quot.sound, propext]` |
| 4408 | `Checkmate.VampireInvolutionTower.c0_legal_02_stm_even` | 260 | `[Quot.sound, propext]` |
| 4454 | `Checkmate.VampireInvolutionTower.c0_legal_stm_ne_22_even` | 239 | `[Quot.sound, propext]` |
| 4516 | `Checkmate.VampireInvolutionTower.c0_legal_wtm_ne_22_even` | 108 | `[Quot.sound, propext]` |
| 4522 | `Checkmate.VampireInvolutionTower.c0_legal_ne_22_even` | 117 | `[Quot.sound, propext]` |
| 4637 | `Checkmate.VampireInvolutionTower.invI4_pairSwap_invol` | 198 | `[propext]` |
| 4733 | `Checkmate.VampireInvolutionTower.wkCheckSet_flipRank` | 235 | `[propext]` |
| 4754 | `Checkmate.VampireInvolutionTower.C0Core75_sound` | 280 | `[propext]` |
| 5095 | `Checkmate.VampireInvolutionTower.c0_core75_card` | 173 | `[Quot.sound, propext]` |
| 5151 | `Checkmate.VampireInvolutionTower.invV6_kingToggle_invol` | 83 | `[propext]` |
| 5176 | `Checkmate.VampireInvolutionTower.c0_v6_core_card_25` | 204 | `[Quot.sound, propext]` |
| 5216 | `Checkmate.VampireInvolutionTower.c0_legal_mod2_eq_core75` | 203 | `[Quot.sound, propext]` |
| 5256 | `Checkmate.VampireInvolutionTower.c0_legal_mod2_eq_v6_25` | 142 | `[Quot.sound, propext]` |
| 5298 | `Checkmate.VampireInvolutionTower.swapP3Wing_invol` | 182 | `[]` |
| 5311 | `Checkmate.VampireInvolutionTower.swapK2Wing_invol` | 264 | `[]` |
| 5320 | `Checkmate.VampireInvolutionTower.swapQAlive_invol` | 237 | `[]` |
| 5372 | `Checkmate.VampireInvolutionTower.c0_core27_card` | 128 | `[Quot.sound, propext]` |
| 5522 | `Checkmate.VampireInvolutionTower.c0_core75_unique_uStarW1` | 187 | `[propext]` |
| 5559 | `Checkmate.VampireInvolutionTower.c0_legal_mod2_eq_core27` | 136 | `[Quot.sound, propext]` |
| 5605 | `Checkmate.VampireInvolutionTower.c0_legal_parity_odd` | 246 | `[Quot.sound, propext]` |
| 5645 | `Checkmate.VampireInvolutionTower.coreFrame5_v10_collapse` | 263 | `[propext]` |
| 5715 | `Checkmate.VampireInvolutionTower.KnightSet.toList_length` | 231 | `[]` |
| 5718 | `Checkmate.VampireInvolutionTower.KnightSet.mem_toList_iff` | 97 | `[propext]` |
| 5741 | `Checkmate.VampireInvolutionTower.KnightSet.toList_nodup` | 171 | `[]` |
| 6012 | `Checkmate.VampireInvolutionTower.C0IsGoE_implies_checkFree` | 273 | `[Quot.sound, propext]` |
| 7368 | `Checkmate.VampireInvolutionTower.flipHomePush_invol` | 252 | `[]` |
| 7380 | `Checkmate.VampireInvolutionTower.flipPushCornerHome_invol` | 179 | `[]` |
| 7405 | `Checkmate.VampireInvolutionTower.whiteGoEInvol_invol` | 100 | `[]` |
| 7434 | `Checkmate.VampireInvolutionTower.whiteGoEInvol_preserves_meta` | 268 | `[]` |
| 7961 | `Checkmate.VampireInvolutionTower.goeInvolution_invol` | 140 | `[propext]` |
| 7973 | `Checkmate.VampireInvolutionTower.goeInvolution_sound` | 119 | `[Quot.sound, propext]` |
| 8035 | `Checkmate.VampireInvolutionTower.c0_goe_btm_even` | 269 | `[Quot.sound, propext]` |
| 8045 | `Checkmate.VampireInvolutionTower.c0_goe_wtm_even` | 199 | `[Quot.sound, propext]` |
| 8055 | `Checkmate.VampireInvolutionTower.c0_goe_even_total` | 212 | `[Quot.sound, propext]` |
| 8063 | `Checkmate.VampireInvolutionTower.c0_goe_stm_card_even` | 274 | `[Quot.sound, propext]` |
| 8084 | `Checkmate.VampireInvolutionTower.c0_reach_btm_even` | 113 | `[Quot.sound, propext]` |
| 8098 | `Checkmate.VampireInvolutionTower.c0_reach_wtm_ne_22_even` | 208 | `[Quot.sound, propext]` |
| 8121 | `Checkmate.VampireInvolutionTower.c0_w1_parity_odd` | 110 | `[Quot.sound, propext]` |
| 8148 | `Checkmate.VampireInvolutionTower.uStarW1_concrete_verified` | 226 | `[Quot.sound, propext]` |
| 8311 | `Checkmate.VampireInvolutionTower.c0_w1_symGameGraph_nonvacuity` | 214 | `[propext]` |

### Checkmate.Chess.Basic

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 47 | `Checkmate.Chess.File.toNat_lt` | 452 | `[]` |
| 50 | `Checkmate.Chess.File.ofNat?_toNat` | 475 | `[]` |
| 53 | `Checkmate.Chess.File.ofInt?_toNat` | 367 | `[]` |
| 56 | `Checkmate.Chess.File.toNat_ofNat?` | 353 | `[]` |
| 68 | `Checkmate.Chess.File.ofNat?_eq_some_iff` | 426 | `[]` |
| 72 | `Checkmate.Chess.File.ofInt?_eq_some_iff` | 379 | `[propext]` |
| 81 | `Checkmate.Chess.File.toNat_inj` | 487 | `[propext]` |
| 86 | `Checkmate.Chess.File.mirror_mirror` | 400 | `[]` |
| 89 | `Checkmate.Chess.File.toNat_mirror` | 334 | `[]` |
| 92 | `Checkmate.Chess.File.all_nodup` | 339 | `[]` |
| 94 | `Checkmate.Chess.File.mem_all` | 350 | `[propext]` |
| 132 | `Checkmate.Chess.Rank.toNat_lt` | 421 | `[]` |
| 135 | `Checkmate.Chess.Rank.ofNat?_toNat` | 393 | `[]` |
| 138 | `Checkmate.Chess.Rank.ofInt?_toNat` | 410 | `[]` |
| 141 | `Checkmate.Chess.Rank.toNat_ofNat?` | 433 | `[]` |
| 153 | `Checkmate.Chess.Rank.ofNat?_eq_some_iff` | 326 | `[]` |
| 157 | `Checkmate.Chess.Rank.ofInt?_eq_some_iff` | 460 | `[propext]` |
| 166 | `Checkmate.Chess.Rank.toNat_inj` | 448 | `[propext]` |
| 171 | `Checkmate.Chess.Rank.flip_flip` | 390 | `[]` |
| 174 | `Checkmate.Chess.Rank.flip_inj` | 431 | `[]` |
| 178 | `Checkmate.Chess.Rank.toNat_flip` | 377 | `[]` |
| 181 | `Checkmate.Chess.Rank.toNat_flip_int` | 469 | `[]` |
| 192 | `Checkmate.Chess.Rank.ofInt?_seven_sub` | 300 | `[propext]` |
| 212 | `Checkmate.Chess.Rank.all_nodup` | 413 | `[]` |
| 214 | `Checkmate.Chess.Rank.mem_all` | 302 | `[propext]` |
| 240 | `Checkmate.Chess.Sq.flipRank_invol` | 440 | `[propext]` |
| 243 | `Checkmate.Chess.Sq.flipRank_inj` | 314 | `[propext]` |
| 247 | `Checkmate.Chess.Sq.mirrorFile_invol` | 394 | `[propext]` |
| 260 | `Checkmate.Chess.Sq.offset?_eq_some_iff` | 336 | `[propext]` |
| 300 | `Checkmate.Chess.Sq.offset?_zero` | 327 | `[propext]` |
| 303 | `Checkmate.Chess.Sq.offset?_flipRank` | 468 | `[propext]` |
| 313 | `Checkmate.Chess.Sq.offset?_add` | 332 | `[propext]` |
| 320 | `Checkmate.Chess.Sq.offset?_rev` | 396 | `[propext]` |
| 328 | `Checkmate.Chess.Sq.offset?_ne_self` | 311 | `[propext]` |
| 349 | `Checkmate.Chess.Sq.all_length` | 351 | `[]` |
| 351 | `Checkmate.Chess.Sq.all_nodup` | 395 | `[]` |
| 353 | `Checkmate.Chess.Sq.mem_all` | 405 | `[Quot.sound, propext]` |
| 440 | `Checkmate.Chess.PieceKind.all_nodup` | 424 | `[]` |
| 442 | `Checkmate.Chess.PieceKind.mem_all` | 439 | `[propext]` |
| 468 | `Checkmate.Chess.PromoKind.toPieceKind_ne_pawn` | 404 | `[]` |
| 471 | `Checkmate.Chess.PromoKind.toPieceKind_ne_king` | 486 | `[]` |
| 474 | `Checkmate.Chess.PromoKind.all_nodup` | 366 | `[]` |
| 476 | `Checkmate.Chess.PromoKind.mem_all` | 354 | `[propext]` |
| 499 | `Checkmate.Chess.Piece.flip_flip` | 484 | `[propext]` |
| 502 | `Checkmate.Chess.Piece.flip_inj` | 343 | `[propext]` |
| 509 | `Checkmate.Chess.Piece.all_nodup` | 321 | `[]` |
| 511 | `Checkmate.Chess.Piece.mem_all` | 397 | `[propext]` |
| 535 | `Checkmate.Chess.optPiece_map_flip_flip` | 328 | `[propext]` |
| 541 | `Checkmate.Chess.optPiece_map_flip_beq_some` | 308 | `[propext]` |
| 762 | `Checkmate.Chess.Row.get_empty` | 346 | `[]` |
| 765 | `Checkmate.Chess.Row.get_set_same` | 466 | `[]` |
| 769 | `Checkmate.Chess.Row.get_set_ne` | 406 | `[]` |
| 773 | `Checkmate.Chess.Row.ext` | 465 | `[]` |
| 781 | `Checkmate.Chess.Row.set_get` | 385 | `[]` |
| 784 | `Checkmate.Chess.Row.set_set_same` | 298 | `[]` |
| 788 | `Checkmate.Chess.Row.set_set_comm` | 463 | `[]` |
| 792 | `Checkmate.Chess.Row.mirror_invol` | 436 | `[propext]` |
| 796 | `Checkmate.Chess.Row.get_mirror` | 416 | `[]` |
| 800 | `Checkmate.Chess.Row.set_mirror` | 371 | `[]` |
| 809 | `Checkmate.Chess.Row.sumCells_set` | 320 | `[]` |
| 821 | `Checkmate.Chess.Row.get_weight_le_sumCells` | 427 | `[]` |
| 833 | `Checkmate.Chess.Row.sumCells_mirror` | 445 | `[propext]` |
| 839 | `Checkmate.Chess.Row.sumCells_le` | 374 | `[propext]` |
| 857 | `Checkmate.Chess.Row.findFile_some` | 342 | `[]` |
| 878 | `Checkmate.Chess.Row.findFile_none_iff` | 392 | `[propext]` |
| 997 | `Checkmate.Chess.Board.get_eq_getRow_get` | 380 | `[]` |
| 1000 | `Checkmate.Chess.Board.get_empty` | 398 | `[propext]` |
| 1003 | `Checkmate.Chess.Board.get_set_same` | 409 | `[propext]` |
| 1007 | `Checkmate.Chess.Board.get_set_ne` | 472 | `[]` |
| 1017 | `Checkmate.Chess.Board.ext` | 458 | `[]` |
| 1030 | `Checkmate.Chess.Board.set_get` | 446 | `[propext]` |
| 1037 | `Checkmate.Chess.Board.set_set_same` | 488 | `[propext]` |
| 1045 | `Checkmate.Chess.Board.set_set_comm` | 461 | `[propext]` |
| 1057 | `Checkmate.Chess.Board.mirror_invol` | 307 | `[propext]` |
| 1061 | `Checkmate.Chess.Board.mirror_inj` | 425 | `[propext]` |
| 1065 | `Checkmate.Chess.Board.get_mirror` | 420 | `[propext]` |
| 1070 | `Checkmate.Chess.Board.set_mirror` | 365 | `[propext]` |
| 1099 | `Checkmate.Chess.startBoard_mirror` | 477 | `[]` |
| 1116 | `Checkmate.Chess.anyFile_eq_true_iff` | 408 | `[propext]` |
| 1134 | `Checkmate.Chess.anyFile_eq_false_iff` | 335 | `[propext]` |
| 1150 | `Checkmate.Chess.anySq_eq_true_iff` | 467 | `[propext]` |
| 1176 | `Checkmate.Chess.anySq_eq_false_iff` | 434 | `[propext]` |
| 1192 | `Checkmate.Chess.anySq_congr` | 476 | `[propext]` |
| 1202 | `Checkmate.Chess.anySq_flipRank` | 357 | `[propext]` |
| 1251 | `Checkmate.Chess.boolNat_le` | 402 | `[]` |
| 1254 | `Checkmate.Chess.pieceWeight_flip` | 345 | `[]` |
| 1258 | `Checkmate.Chess.pawnWeight_flip` | 331 | `[]` |
| 1264 | `Checkmate.Chess.colorWeight_flip` | 315 | `[]` |
| 1270 | `Checkmate.Chess.kingWeight_flip` | 372 | `[]` |
| 1276 | `Checkmate.Chess.pawnAdvWeight_flip` | 349 | `[]` |
| 1284 | `Checkmate.Chess.pieceWeight_le` | 297 | `[]` |
| 1287 | `Checkmate.Chess.pawnWeight_le` | 360 | `[]` |
| 1290 | `Checkmate.Chess.colorWeight_le` | 399 | `[]` |
| 1293 | `Checkmate.Chess.pawnAdvWeight_le` | 407 | `[]` |
| 1309 | `Checkmate.Chess.Board.sumCells_set` | 333 | `[]` |
| 1322 | `Checkmate.Chess.Board.get_weight_le_sumCells` | 305 | `[]` |
| 1343 | `Checkmate.Chess.Board.sumCells_mirror` | 388 | `[propext]` |
| 1358 | `Checkmate.Chess.Board.sumCells_le` | 316 | `[propext]` |
| 1397 | `Checkmate.Chess.Board.findSq_some` | 482 | `[]` |
| 1432 | `Checkmate.Chess.Board.findSq_none_iff` | 473 | `[propext]` |
| 1528 | `Checkmate.Chess.Board.pieceCount_le` | 361 | `[propext]` |
| 1531 | `Checkmate.Chess.Board.pawnCount_le` | 317 | `[propext]` |
| 1534 | `Checkmate.Chess.Board.pieceCountColor_le` | 370 | `[propext]` |
| 1537 | `Checkmate.Chess.Board.pawnAdvance_le` | 376 | `[propext]` |
| 1540 | `Checkmate.Chess.Board.pieceCount_mirror` | 391 | `[propext]` |
| 1543 | `Checkmate.Chess.Board.pawnCount_mirror` | 441 | `[propext]` |
| 1546 | `Checkmate.Chess.Board.pieceCountColor_mirror` | 401 | `[propext]` |
| 1550 | `Checkmate.Chess.Board.kingCount_mirror` | 417 | `[propext]` |
| 1554 | `Checkmate.Chess.Board.hasSingleKing_mirror` | 451 | `[propext]` |
| 1559 | `Checkmate.Chess.Board.pawnAdvance_mirror` | 478 | `[propext]` |
| 1562 | `Checkmate.Chess.Board.progressNat_mirror` | 324 | `[propext]` |
| 1566 | `Checkmate.Chess.Board.pieceCount_set` | 306 | `[]` |
| 1570 | `Checkmate.Chess.Board.pawnCount_set` | 419 | `[]` |
| 1574 | `Checkmate.Chess.Board.pieceCountColor_set` | 319 | `[]` |
| 1579 | `Checkmate.Chess.Board.kingCount_set` | 459 | `[]` |
| 1583 | `Checkmate.Chess.Board.pawnAdvance_set` | 384 | `[]` |
| 1594 | `Checkmate.Chess.Board.pieceCount_move` | 344 | `[]` |
| 1605 | `Checkmate.Chess.Board.pawnCount_move` | 411 | `[]` |
| 1616 | `Checkmate.Chess.Board.pawnAdvance_move` | 481 | `[]` |
| 1648 | `Checkmate.Chess.Board.progressNat_lt_of_pieceCount_lt` | 435 | `[propext]` |
| 1671 | `Checkmate.Chess.Board.progressNat_lt_of_pawnCount_lt` | 304 | `[propext]` |
| 1696 | `Checkmate.Chess.Board.progressNat_lt_of_pawnAdvance_lt` | 489 | `[propext]` |
| 1709 | `Checkmate.Chess.Board.progressNat_le` | 432 | `[propext]` |
| 1725 | `Checkmate.Chess.Board.isKingOf_eq_true_iff` | 470 | `[propext]` |
| 1764 | `Checkmate.Chess.Board.kingSq?_some_get` | 449 | `[propext]` |
| 1768 | `Checkmate.Chess.Board.kingSq?_eq_some_of_unique` | 312 | `[propext]` |
| 1783 | `Checkmate.Chess.Board.hasSingleKing_iff` | 325 | `[propext]` |
| 1835 | `Checkmate.Chess.Board.kingSq?_some_of_hasSingleKing` | 480 | `[propext]` |
| 1843 | `Checkmate.Chess.Board.kingSq?_mirror_of_hasSingleKing` | 375 | `[propext]` |
| 1872 | `Checkmate.Chess.startBoard_pieceCount` | 450 | `[]` |
| 1873 | `Checkmate.Chess.startBoard_pawnCount` | 479 | `[]` |
| 1874 | `Checkmate.Chess.startBoard_pawnAdvance` | 464 | `[]` |
| 1875 | `Checkmate.Chess.startBoard_kingSq?_white` | 443 | `[]` |
| 1876 | `Checkmate.Chess.startBoard_kingSq?_black` | 457 | `[]` |
| 1877 | `Checkmate.Chess.startBoard_hasSingleKing` | 378 | `[]` |

### Checkmate.Chess.Attacks

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 106 | `Checkmate.Chess.hasPieceAt_mirror` | 546 | `[propext]` |
| 116 | `Checkmate.Chess.pawnAttackDr_flip` | 540 | `[]` |
| 120 | `Checkmate.Chess.pawnAttackedBy_mirror` | 545 | `[propext]` |
| 137 | `Checkmate.Chess.knightAttackedBy_mirror` | 496 | `[propext]` |
| 148 | `Checkmate.Chess.kingAttackedBy_mirror` | 543 | `[propext]` |
| 162 | `Checkmate.Chess.isSliderAttacker_flip` | 537 | `[]` |
| 166 | `Checkmate.Chess.rayAttackedByAux_mirror` | 524 | `[propext]` |
| 183 | `Checkmate.Chess.rayAttackedBy_mirror` | 542 | `[propext]` |
| 199 | `Checkmate.Chess.sliderAttackedBy_mirror` | 548 | `[propext]` |
| 210 | `Checkmate.Chess.sqAttackedBy_mirror` | 519 | `[propext]` |
| 216 | `Checkmate.Chess.inCheck_mirror` | 549 | `[propext]` |
| 234 | `Checkmate.Chess.inCheck_eq_true_iff` | 500 | `[propext]` |
| 246 | `Checkmate.Chess.inCheck_eq_false_iff` | 494 | `[propext]` |
| 263 | `Checkmate.Chess.inCheck_eq_sqAttackedBy_of_unique_king` | 523 | `[propext]` |
| 278 | `Checkmate.Chess.inCheck_eq_kingSq?_of_hasSingleKing` | 533 | `[propext]` |
| 292 | `Checkmate.Chess.hasPieceAt_eq_true_iff` | 516 | `[Quot.sound, propext]` |
| 304 | `Checkmate.Chess.hasPieceAt_eq_false_iff` | 498 | `[Quot.sound, propext]` |
| 319 | `Checkmate.Chess.rayAttackedBy_offboard_step1` | 529 | `[]` |
| 328 | `Checkmate.Chess.rayAttackedBy_blocked_step1` | 530 | `[propext]` |
| 338 | `Checkmate.Chess.rayAttackedBy_step1_attacker` | 528 | `[propext]` |
| 348 | `Checkmate.Chess.rayAttackedBy_step1_empty` | 517 | `[propext]` |
| 363 | `Checkmate.Chess.rayAttackedByAux_eq_true_iff` | 539 | `[propext]` |
| 467 | `Checkmate.Chess.rayAttackedBy_eq_true_iff` | 536 | `[propext]` |
| 480 | `Checkmate.Chess.rayAttackedBy_false_of_blocker` | 532 | `[propext]` |
| 505 | `Checkmate.Chess.pawnAttackedBy_eq_true_iff` | 531 | `[Quot.sound, propext]` |
| 514 | `Checkmate.Chess.not_pawnAttackedBy_of_squares` | 534 | `[Quot.sound, propext]` |
| 523 | `Checkmate.Chess.pawnAttackedBy_white_r1` | 515 | `[Quot.sound, propext]` |
| 535 | `Checkmate.Chess.pawnAttackedBy_black_r8` | 522 | `[Quot.sound, propext]` |
| 571 | `Checkmate.Chess.chebyshevDist_comm` | 513 | `[propext]` |
| 577 | `Checkmate.Chess.chebyshevDist_flipRank` | 518 | `[propext]` |
| 633 | `Checkmate.Chess.kingAttackedBy_eq_true_iff` | 505 | `[Quot.sound, propext]` |
| 668 | `Checkmate.Chess.not_kingAttackedBy_of_far` | 512 | `[Quot.sound, propext]` |
| 685 | `Checkmate.Chess.knightAttackedBy_eq_true_iff` | 538 | `[Quot.sound, propext]` |
| 716 | `Checkmate.Chess.not_knightAttackedBy_of_squares` | 514 | `[Quot.sound, propext]` |
| 739 | `Checkmate.Chess.not_inAttackZone_self` | 520 | `[]` |
| 742 | `Checkmate.Chess.hasPieceAt_local_eq` | 507 | `[]` |
| 750 | `Checkmate.Chess.rayAttackedByAux_local_eq` | 527 | `[propext]` |
| 775 | `Checkmate.Chess.rayAttackedBy_local_eq` | 499 | `[propext]` |
| 838 | `Checkmate.Chess.sqAttackedBy_local_eq` | 510 | `[propext]` |
| 903 | `Checkmate.Chess.sqAttackedBy_set_outside` | 525 | `[propext]` |
| 912 | `Checkmate.Chess.sqAttackedBy_set_self` | 497 | `[propext]` |
| 920 | `Checkmate.Chess.rayAttackedByAux_empty` | 511 | `[propext]` |
| 933 | `Checkmate.Chess.sqAttackedBy_empty` | 502 | `[Quot.sound, propext]` |
| 942 | `Checkmate.Chess.inCheck_empty` | 541 | `[propext]` |
| 948 | `Checkmate.Chess.startBoard_not_inCheck` | 506 | `[]` |
| 951 | `Checkmate.Chess.startBoard_e3_attacked_white` | 504 | `[]` |
| 952 | `Checkmate.Chess.startBoard_e6_attacked_black` | 509 | `[]` |
| 953 | `Checkmate.Chess.startBoard_e4_not_attacked_white` | 495 | `[]` |
| 954 | `Checkmate.Chess.startBoard_e5_not_attacked_black` | 521 | `[]` |

### Checkmate.Chess.Rules

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 89 | `Checkmate.Chess.tau_involutive` | 590 | `[propext]` |
| 98 | `Checkmate.Chess.tau_inj` | 583 | `[propext]` |
| 102 | `Checkmate.Chess.tau_flips_stm` | 591 | `[]` |
| 105 | `Checkmate.Chess.fide_chess_startpos_not_tau_fixed` | 589 | `[]` |
| 143 | `Checkmate.Chess.RichMove.mirror_invol` | 561 | `[propext]` |
| 146 | `Checkmate.Chess.RichMove.mirror_inj` | 577 | `[propext]` |
| 158 | `Checkmate.Chess.RichMove.isReset_mirror` | 637 | `[]` |
| 169 | `Checkmate.Chess.RichMove.isEpCapture_mirror` | 604 | `[]` |
| 183 | `Checkmate.Chess.RichMove.usedRights_mirror` | 602 | `[]` |
| 212 | `Checkmate.Chess.RichMove.rights_mirror_inter` | 585 | `[]` |
| 216 | `Checkmate.Chess.RichMove.sq_flipRank_beq` | 551 | `[propext]` |
| 222 | `Checkmate.Chess.RichMove.sqKeepMask_mirror` | 648 | `[propext]` |
| 238 | `Checkmate.Chess.RichMove.touchKeepMask_mirror` | 553 | `[propext]` |
| 243 | `Checkmate.Chess.RichMove.keepMask_mirror` | 622 | `[propext]` |
| 252 | `Checkmate.Chess.RichMove.used_cleared` | 605 | `[]` |
| 266 | `Checkmate.Chess.isResetMove_mirror` | 610 | `[]` |
| 303 | `Checkmate.Chess.pawnStepDr_flip` | 570 | `[]` |
| 306 | `Checkmate.Chess.pawnStartRank_flip` | 625 | `[]` |
| 309 | `Checkmate.Chess.pawnPromoRank_flip` | 651 | `[]` |
| 312 | `Checkmate.Chess.epFromRank_flip` | 612 | `[]` |
| 315 | `Checkmate.Chess.epTargetRank_flip` | 575 | `[]` |
| 318 | `Checkmate.Chess.doublePushEpSq_flip` | 640 | `[]` |
| 322 | `Checkmate.Chess.pawnAttackDr_eq_neg_pawnStepDr` | 555 | `[]` |
| 367 | `Checkmate.Chess.applyBoard_mirror` | 568 | `[propext]` |
| 398 | `Checkmate.Chess.isEpPseudoLegal_mirror` | 595 | `[propext]` |
| 425 | `Checkmate.Chess.isEpCaptureLegal_mirror` | 576 | `[propext]` |
| 445 | `Checkmate.Chess.checkEpFrom_mirror` | 635 | `[propext]` |
| 455 | `Checkmate.Chess.hasLegalEpCapture_mirror` | 579 | `[propext]` |
| 460 | `Checkmate.Chess.effectiveEp?_mirror` | 586 | `[propext]` |
| 468 | `Checkmate.Chess.hasLegalEpCapture_eq_true_iff` | 643 | `[propext]` |
| 523 | `Checkmate.Chess.applyMove_mirror` | 558 | `[propext]` |
| 556 | `Checkmate.Chess.targetOk_mirror` | 560 | `[propext]` |
| 597 | `Checkmate.Chess.knightStep_mirror` | 616 | `[propext]` |
| 604 | `Checkmate.Chess.kingStep_mirror` | 573 | `[propext]` |
| 639 | `Checkmate.Chess.rayReachesAux_mirror` | 617 | `[propext]` |
| 659 | `Checkmate.Chess.rayReaches_mirror` | 588 | `[propext]` |
| 672 | `Checkmate.Chess.orthoReaches_mirror` | 638 | `[propext]` |
| 680 | `Checkmate.Chess.diagReaches_mirror` | 652 | `[propext]` |
| 716 | `Checkmate.Chess.castlePseudoLegal_mirror` | 621 | `[propext]` |
| 774 | `Checkmate.Chess.pawnMoveGeom_mirror` | 653 | `[propext]` |
| 815 | `Checkmate.Chess.isPseudoLegal_mirror` | 552 | `[propext]` |
| 870 | `Checkmate.Chess.isLegalMove_mirror` | 614 | `[propext]` |
| 888 | `Checkmate.Chess.tau_legalMoveStep` | 572 | `[propext]` |
| 892 | `Checkmate.Chess.tau_legalStep` | 566 | `[propext]` |
| 897 | `Checkmate.Chess.tau_isReset` | 654 | `[propext]` |
| 1406 | `Checkmate.Chess.mem_pseudoLegalMoves_iff` | 627 | `[Quot.sound, propext]` |
| 1780 | `Checkmate.Chess.mem_legalMoves_iff` | 584 | `[Quot.sound, propext]` |
| 1786 | `Checkmate.Chess.legalMoves_isEmpty_iff` | 581 | `[Quot.sound, propext]` |
| 1805 | `Checkmate.Chess.legalMoves_isEmpty_mirror` | 596 | `[Quot.sound, propext]` |
| 1827 | `Checkmate.Chess.tau_isCheckmate` | 641 | `[Quot.sound, propext]` |
| 1836 | `Checkmate.Chess.tau_isStalemate` | 607 | `[Quot.sound, propext]` |
| 1853 | `Checkmate.Chess.rayReachesAux_offset_exists` | 620 | `[propext]` |
| 2372 | `Checkmate.Chess.legalMoves_nodup` | 644 | `[Quot.sound, propext]` |
| 3027 | `Checkmate.Chess.fide_chess_kfold_vacuity` | 633 | `[Quot.sound, propext]` |
| 3247 | `Checkmate.Chess.fide_chess_erase_loops_constructive` | 628 | `[Quot.sound, propext]` |
| 3272 | `Checkmate.Chess.fide_chess_fideReach_kfold_eq_75only` | 599 | `[Quot.sound, propext]` |
| 3332 | `Checkmate.Chess.fide_chess_post_reset_150_tau_symmetry` | 562 | `[Quot.sound, propext]` |
| 3388 | `Checkmate.Chess.fide_chess_cage_exit_cutset_pairing` | 603 | `[Quot.sound, propext]` |
| 3621 | `Checkmate.Chess.perft1_startPos` | 619 | `[]` |
| 3624 | `Checkmate.Chess.perft2_startPos` | 656 | `[]` |
| 3626 | `Checkmate.Chess.startPos_not_checkmate` | 574 | `[]` |
| 3628 | `Checkmate.Chess.startPos_not_stalemate` | 601 | `[]` |
| 3650 | `Checkmate.Chess.foolsMate_fide_witness` | 559 | `[Quot.sound, propext]` |

### Checkmate.FideCutset

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 103 | `Checkmate.CageExitCutset.SymGameGraph.pocket_mate_paired` | 721 | `[Classical.choice]` |
| 137 | `Checkmate.CageExitCutset.SymGameGraph.cage_exit_cutset_B3_implies_wb_eq` | 741 | `[Classical.choice, Quot.sound, propext]` |
| 174 | `Checkmate.CageExitCutset.SymGameGraph.cage_exit_cutset_B3_imp_mateSystem` | 723 | `[Classical.choice, Quot.sound, propext]` |
| 255 | `Checkmate.FideCutset.walk_append_assoc` | 671 | `[propext]` |
| 264 | `Checkmate.FideCutset.walk_append_cons_eq_snoc` | 764 | `[propext]` |
| 274 | `Checkmate.FideCutset.clockBound_prefix_of_append_cons` | 730 | `[]` |
| 286 | `Checkmate.FideCutset.clockBound_mono_final` | 748 | `[]` |
| 301 | `Checkmate.FideCutset.kFoldOk_iff_forall_repCount` | 749 | `[Classical.choice, Quot.sound, propext]` |
| 320 | `Checkmate.FideCutset.kFoldOk_five_iff_fiveFoldOk` | 736 | `[Classical.choice, Quot.sound, propext]` |
| 340 | `Checkmate.FideCutset.isMateW_disjoint_isMateB` | 778 | `[]` |
| 346 | `Checkmate.FideCutset.isMate_iff_isMateW_or_isMateB` | 673 | `[]` |
| 355 | `Checkmate.FideCutset.mirror_isMateW` | 693 | `[propext]` |
| 362 | `Checkmate.FideCutset.mirror_isMateB` | 666 | `[propext]` |
| 397 | `Checkmate.FideCutset.fideReach_iff_explicit` | 659 | `[Quot.sound, propext]` |
| 411 | `Checkmate.FideCutset.fideReach_five_iff_fideFullMateReachable` | 751 | `[Classical.choice, Quot.sound, propext]` |
| 423 | `Checkmate.FideCutset.fide_reach_generic_kfold_eq_75only` | 691 | `[Classical.choice, Quot.sound, propext]` |
| 438 | `Checkmate.FideCutset.fide_reach_kfold_eq_75only` | 677 | `[Classical.choice, Quot.sound, propext]` |
| 444 | `Checkmate.FideCutset.fide_reachB_kfold_eq_75only` | 697 | `[Classical.choice, Quot.sound, propext]` |
| 509 | `Checkmate.FideCutset.fideReach_iff_epochGraph_reach` | 742 | `[Classical.choice, Quot.sound, propext]` |
| 533 | `Checkmate.FideCutset.fideReach75_flip_iff_mirror` | 731 | `[propext]` |
| 552 | `Checkmate.FideCutset.fideReach_flip_iff_mirror` | 662 | `[Classical.choice, Quot.sound, propext]` |
| 581 | `Checkmate.FideCutset.fideReachB_iff_fideReachW_mirror` | 681 | `[Classical.choice, Quot.sound, propext]` |
| 585 | `Checkmate.FideCutset.fideReachB_75only_iff_fideReachW_75only_mirror` | 686 | `[propext]` |
| 615 | `Checkmate.FideCutset.channelB1aZero_imp_channelB1a` | 737 | `[Classical.choice, Quot.sound, propext]` |
| 624 | `Checkmate.FideCutset.channelB1aZero_of_reset_end` | 733 | `[Quot.sound, propext]` |
| 645 | `Checkmate.FideCutset.fide_channel_B1a_sound` | 772 | `[Classical.choice, Quot.sound, propext]` |
| 690 | `Checkmate.FideCutset.fide_channel_B4_epochEnd_sound` | 726 | `[Classical.choice, Quot.sound, propext]` |
| 754 | `Checkmate.FideCutset.channelB1b_imp_channelB4EpochEnd` | 695 | `[Classical.choice, Quot.sound, propext]` |
| 774 | `Checkmate.FideCutset.channelB1b_of_uniform_ecc` | 760 | `[Classical.choice, Quot.sound, propext]` |
| 789 | `Checkmate.FideCutset.channelB1b_of_forced_early_reset` | 769 | `[Classical.choice, Quot.sound, propext]` |
| 802 | `Checkmate.FideCutset.fide_channel_B1b_sound` | 770 | `[Classical.choice, Quot.sound, propext]` |
| 821 | `Checkmate.FideCutset.walk_isNoCastle_of_rights_empty` | 685 | `[propext]` |
| 832 | `Checkmate.FideCutset.walk_isNoCastle_of_inside_cage` | 718 | `[propext]` |
| 861 | `Checkmate.FideCutset.fide_channel_B2_noCastle_sound` | 734 | `[Classical.choice, Quot.sound, propext]` |
| 880 | `Checkmate.FideCutset.forward_closed_walk` | 777 | `[]` |
| 888 | `Checkmate.FideCutset.fide_channel_B2_sink_sound` | 773 | `[Classical.choice, Quot.sound, propext]` |
| 917 | `Checkmate.FideCutset.fide_direct_exit_sound` | 738 | `[Classical.choice, Quot.sound, propext]` |
| 967 | `Checkmate.FideCutset.channelB3_of_state_pocket` | 724 | `[Classical.choice, Quot.sound, propext]` |
| 994 | `Checkmate.FideCutset.channelB3_of_noCastle_state_pocket` | 683 | `[Classical.choice, Quot.sound, propext]` |
| 1036 | `Checkmate.FideCutset.fide_channel_B3_pocket_sound` | 750 | `[Classical.choice, Quot.sound, propext]` |
| 1080 | `Checkmate.FideCutset.walk_first_exit_chess_dec` | 761 | `[propext]` |
| 1105 | `Checkmate.FideCutset.walk_first_exit_chess` | 692 | `[Classical.choice, Quot.sound, propext]` |
| 1146 | `Checkmate.FideCutset.fide_cage_exit_cutset_pairing` | 672 | `[Classical.choice, Quot.sound, propext]` |
| 1234 | `Checkmate.FideCutset.fide_cage_exit_cutset_implies_wb_eq` | 674 | `[Classical.choice, Quot.sound, propext]` |
| 1348 | `Checkmate.FideCutset.fide_cage_exit_cutset_imp_mateSystem` | 680 | `[Classical.choice, Quot.sound, propext]` |
| 1455 | `Checkmate.FideCutset.ToyPlace.mirror_invol` | 753 | `[]` |
| 1488 | `Checkmate.FideCutset.ToyMove.mirror_invol` | 720 | `[Classical.choice, propext]` |
| 2047 | `Checkmate.FideCutset.toyFideCutset_all_channels_nonvacuity` | 665 | `[Classical.choice, Quot.sound, propext]` |
| 2340 | `Checkmate.FideCutset.toy_b1b_strictly_fails_B1a` | 755 | `[Classical.choice, Quot.sound, propext]` |
| 2496 | `Checkmate.FideCutset.toy_symGraph_B3_nonvacuity` | 706 | `[Classical.choice, Quot.sound, propext]` |

### Checkmate.FideValueVacuity

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 166 | `Checkmate.FideValueVacuity.GameVal.neg_neg` | 835 | `[]` |
| 169 | `Checkmate.FideValueVacuity.GameVal.neg_draw` | 961 | `[]` |
| 170 | `Checkmate.FideValueVacuity.GameVal.neg_whiteWin` | 851 | `[]` |
| 171 | `Checkmate.FideValueVacuity.GameVal.neg_blackWin` | 909 | `[]` |
| 173 | `Checkmate.FideValueVacuity.GameVal.neg_eq_whiteWin_iff` | 859 | `[propext]` |
| 176 | `Checkmate.FideValueVacuity.GameVal.neg_eq_blackWin_iff` | 927 | `[propext]` |
| 179 | `Checkmate.FideValueVacuity.GameVal.neg_eq_draw_iff` | 966 | `[propext]` |
| 182 | `Checkmate.FideValueVacuity.GameVal.neg_max` | 905 | `[]` |
| 185 | `Checkmate.FideValueVacuity.GameVal.neg_min` | 853 | `[]` |
| 188 | `Checkmate.FideValueVacuity.GameVal.bestFor_neg` | 920 | `[]` |
| 195 | `Checkmate.FideValueVacuity.GameVal.bestFor_draw_flip_draw` | 858 | `[]` |
| 199 | `Checkmate.FideValueVacuity.GameVal.max_eq_whiteWin_iff` | 883 | `[propext]` |
| 203 | `Checkmate.FideValueVacuity.GameVal.max_eq_blackWin_iff` | 986 | `[propext]` |
| 207 | `Checkmate.FideValueVacuity.GameVal.min_eq_blackWin_iff` | 882 | `[propext]` |
| 211 | `Checkmate.FideValueVacuity.GameVal.min_eq_whiteWin_iff` | 971 | `[propext]` |
| 223 | `Checkmate.FideValueVacuity.GameVal.ContractLe.refl` | 875 | `[]` |
| 226 | `Checkmate.FideValueVacuity.GameVal.ContractLe.draw_left` | 928 | `[]` |
| 229 | `Checkmate.FideValueVacuity.GameVal.ContractLe.trans` | 808 | `[]` |
| 235 | `Checkmate.FideValueVacuity.GameVal.ContractLe.antisymm` | 967 | `[propext]` |
| 239 | `Checkmate.FideValueVacuity.GameVal.ContractLe.neg` | 901 | `[]` |
| 244 | `Checkmate.FideValueVacuity.GameVal.contractLe_iff_wins` | 847 | `[propext]` |
| 250 | `Checkmate.FideValueVacuity.GameVal.contractLe_iff_abs_and_eq` | 981 | `[]` |
| 262 | `Checkmate.FideValueVacuity.GameVal.contractLe_whiteWin` | 830 | `[propext]` |
| 266 | `Checkmate.FideValueVacuity.GameVal.contractLe_blackWin` | 816 | `[propext]` |
| 270 | `Checkmate.FideValueVacuity.GameVal.contractLe_eq_draw_of_right_draw` | 947 | `[propext]` |
| 291 | `Checkmate.FideValueVacuity.GameVal.bestWhite_eq_whiteWin_iff` | 965 | `[propext]` |
| 307 | `Checkmate.FideValueVacuity.GameVal.bestWhite_eq_blackWin_iff` | 919 | `[Quot.sound, propext]` |
| 323 | `Checkmate.FideValueVacuity.GameVal.bestWhite_map_neg` | 982 | `[]` |
| 333 | `Checkmate.FideValueVacuity.GameVal.bestBlack_map_neg` | 925 | `[propext]` |
| 345 | `Checkmate.FideValueVacuity.GameVal.bestList_flip_map_neg` | 932 | `[propext]` |
| 351 | `Checkmate.FideValueVacuity.GameVal.bestBlack_eq_blackWin_iff` | 793 | `[Quot.sound, propext]` |
| 364 | `Checkmate.FideValueVacuity.GameVal.bestBlack_eq_whiteWin_iff` | 782 | `[Quot.sound, propext]` |
| 378 | `Checkmate.FideValueVacuity.GameVal.bestWhite_mem_congr` | 921 | `[Quot.sound, propext]` |
| 415 | `Checkmate.FideValueVacuity.GameVal.bestBlack_mem_congr` | 910 | `[Quot.sound, propext]` |
| 431 | `Checkmate.FideValueVacuity.GameVal.bestList_mem_congr` | 979 | `[Quot.sound, propext]` |
| 438 | `Checkmate.FideValueVacuity.GameVal.bestList_contractLe` | 915 | `[Quot.sound, propext]` |
| 566 | `Checkmate.FideValueVacuity.EpochGame.measure_pos_of_lt` | 872 | `[propext]` |
| 572 | `Checkmate.FideValueVacuity.EpochGame.measure_step_lt` | 983 | `[propext]` |
| 589 | `Checkmate.FideValueVacuity.EpochGame.measure_mono_clock` | 855 | `[propext]` |
| 594 | `Checkmate.FideValueVacuity.EpochGame.measure_mono_cap` | 828 | `[]` |
| 631 | `Checkmate.FideValueVacuity.EpochGame.hitRep_mono` | 791 | `[propext]` |
| 660 | `Checkmate.FideValueVacuity.EpochGame.valDrawFuel_eq_of_ge` | 837 | `[Quot.sound, propext]` |
| 699 | `Checkmate.FideValueVacuity.EpochGame.valDrawFuel_def` | 885 | `[]` |
| 717 | `Checkmate.FideValueVacuity.EpochGame.valDraw_unfold` | 935 | `[Quot.sound, propext]` |
| 756 | `Checkmate.FideValueVacuity.EpochGame.valDrawFuel_flipColor` | 873 | `[Quot.sound, propext]` |
| 807 | `Checkmate.FideValueVacuity.EpochGame.valDraw_flipColor` | 854 | `[Quot.sound, propext]` |
| 817 | `Checkmate.FideValueVacuity.EpochGame.valDraw_contract_mono` | 969 | `[Quot.sound, propext]` |
| 866 | `Checkmate.FideValueVacuity.EpochGame.valDraw_sign_invariance` | 803 | `[Quot.sound, propext]` |
| 890 | `Checkmate.FideValueVacuity.EpochGame.valK_flipColor` | 936 | `[Quot.sound, propext]` |
| 894 | `Checkmate.FideValueVacuity.EpochGame.valNoRep_flipColor` | 918 | `[Quot.sound, propext]` |
| 899 | `Checkmate.FideValueVacuity.EpochGame.valK_none_hist_irrel` | 942 | `[Quot.sound, propext]` |
| 929 | `Checkmate.FideValueVacuity.EpochGame.valNoRep_unfold` | 817 | `[Quot.sound, propext]` |
| 955 | `Checkmate.FideValueVacuity.EpochGame.valK_clock_cap_mono` | 819 | `[Quot.sound, propext]` |
| 961 | `Checkmate.FideValueVacuity.EpochGame.valK_rep_mono` | 970 | `[Quot.sound, propext]` |
| 969 | `Checkmate.FideValueVacuity.EpochGame.valNoRep_clock_mono` | 833 | `[Quot.sound, propext]` |
| 1066 | `Checkmate.FideValueVacuity.EpochGame.valK_eq_valKEpoch_of_rank_le` | 944 | `[Quot.sound, propext]` |
| 1141 | `Checkmate.FideValueVacuity.EpochGame.valK_eq_valKEpoch_emptyHist` | 839 | `[Quot.sound, propext]` |
| 1174 | `Checkmate.FideValueVacuity.EpochGame.valClaimRespFuel_eq_of_ge` | 879 | `[Quot.sound, propext]` |
| 1218 | `Checkmate.FideValueVacuity.EpochGame.valK_le_valClaimResp_le_valNoRep` | 788 | `[Quot.sound, propext]` |
| 1326 | `Checkmate.FideValueVacuity.EpochGame.valClaimFullFuel_eq_of_ge` | 876 | `[Quot.sound, propext]` |
| 1384 | `Checkmate.FideValueVacuity.EpochGame.valClaimFullFuel_def` | 862 | `[]` |
| 1417 | `Checkmate.FideValueVacuity.EpochGame.valClaimFull_eq_valK_of_not_triggered` | 943 | `[Quot.sound, propext]` |
| 1562 | `Checkmate.FideValueVacuity.EpochGame.maxWinClockAux_le` | 917 | `[]` |
| 1572 | `Checkmate.FideValueVacuity.EpochGame.maxWinClockW_le_K` | 870 | `[]` |
| 1575 | `Checkmate.FideValueVacuity.EpochGame.le_maxWinClockAux` | 975 | `[]` |
| 1593 | `Checkmate.FideValueVacuity.EpochGame.valNoRep_at_maxWinClockAux` | 987 | `[]` |
| 1611 | `Checkmate.FideValueVacuity.EpochGame.hm_lt_K_of_valNoRep_whiteWin` | 939 | `[Quot.sound, propext]` |
| 1624 | `Checkmate.FideValueVacuity.EpochGame.le_maxWinClockW` | 895 | `[Quot.sound, propext]` |
| 1629 | `Checkmate.FideValueVacuity.EpochGame.valNoRep_at_maxWinClockW` | 914 | `[Quot.sound, propext]` |
| 1634 | `Checkmate.FideValueVacuity.EpochGame.maxWinClockW_lt_K` | 974 | `[Quot.sound, propext]` |
| 1647 | `Checkmate.FideValueVacuity.EpochGame.phiW_strict_ascent` | 886 | `[Quot.sound, propext]` |
| 1673 | `Checkmate.FideValueVacuity.EpochGame.valK_twoFold_whiteWin_of_phiW` | 989 | `[Quot.sound, propext]` |
| 1793 | `Checkmate.FideValueVacuity.EpochGame.valK_twoFold_eq_valNoRep_emptyHist` | 929 | `[Quot.sound, propext]` |
| 1819 | `Checkmate.FideValueVacuity.EpochGame.fide_2player_kfold_value_vacuity` | 949 | `[Quot.sound, propext]` |
| 1838 | `Checkmate.FideValueVacuity.EpochGame.fide_2player_fullClaim_kfold_vacuity` | 963 | `[Quot.sound, propext]` |
| 1852 | `Checkmate.FideValueVacuity.EpochGame.fide_2player_kfold_vacuity_2_3_5_inf` | 823 | `[Quot.sound, propext]` |
| 1918 | `Checkmate.FideValueVacuity.EpochGame.winStratW_forces_nodup_mate` | 976 | `[Quot.sound, propext]` |
| 2052 | `Checkmate.FideValueVacuity.EpochGame.winStepW_mono` | 988 | `[Quot.sound, propext]` |
| 2069 | `Checkmate.FideValueVacuity.EpochGame.winInW_succ` | 964 | `[Quot.sound, propext]` |
| 2079 | `Checkmate.FideValueVacuity.EpochGame.winInW_mono` | 856 | `[Quot.sound, propext]` |
| 2085 | `Checkmate.FideValueVacuity.EpochGame.winInW_disjoint_winInB` | 796 | `[Quot.sound, propext]` |
| 2245 | `Checkmate.FideValueVacuity.EpochGame.winInW_stabilizes_of_finiteType` | 818 | `[Quot.sound, propext]` |
| 2293 | `Checkmate.FideValueVacuity.EpochGame.winInB_stabilizes_of_finiteType` | 787 | `[Quot.sound, propext]` |
| 2304 | `Checkmate.FideValueVacuity.EpochGame.valInf_eq_whiteWin_iff` | 958 | `[Quot.sound, propext]` |
| 2318 | `Checkmate.FideValueVacuity.EpochGame.valInf_eq_blackWin_iff` | 790 | `[Quot.sound, propext]` |
| 2339 | `Checkmate.FideValueVacuity.EpochGame.valInf_flipColor` | 881 | `[Quot.sound, propext]` |
| 2372 | `Checkmate.FideValueVacuity.EpochGame.valDraw_whiteWin_imp_winInW` | 836 | `[Quot.sound, propext]` |
| 2442 | `Checkmate.FideValueVacuity.EpochGame.valDraw_contractLe_valInf` | 863 | `[Quot.sound, propext]` |
| 2455 | `Checkmate.FideValueVacuity.EpochGame.valK_contractLe_valInf` | 789 | `[Quot.sound, propext]` |
| 2478 | `Checkmate.FideValueVacuity.EpochGame.winInWKFold_imp_winInW` | 871 | `[Quot.sound, propext]` |
| 2508 | `Checkmate.FideValueVacuity.EpochGame.winInWKFold_mono_k` | 924 | `[Quot.sound, propext]` |
| 2541 | `Checkmate.FideValueVacuity.EpochGame.winInWKFold_mono_n` | 874 | `[Quot.sound, propext]` |
| 2585 | `Checkmate.FideValueVacuity.EpochGame.dtmW_spec` | 797 | `[Quot.sound, propext]` |
| 2630 | `Checkmate.FideValueVacuity.EpochGame.winInW_imp_winInWKFold_two` | 908 | `[Quot.sound, propext]` |
| 2730 | `Checkmate.FideValueVacuity.EpochGame.valInfKFold_eq_valInf` | 784 | `[Quot.sound, propext]` |
| 2764 | `Checkmate.FideValueVacuity.EpochGame.universal_contraction_toward_zero` | 811 | `[Quot.sound, propext]` |
| 2796 | `Checkmate.FideValueVacuity.EpochGame.fide_50_75_inf_master_chain` | 923 | `[Quot.sound, propext]` |
| 2843 | `Checkmate.FideValueVacuity.abstract_tau_fixed_point_draw` | 798 | `[]` |
| 2867 | `Checkmate.FideValueVacuity.SymEpochGame.tau_fpf` | 953 | `[]` |
| 2873 | `Checkmate.FideValueVacuity.SymEpochGame.tau_isMateB` | 973 | `[]` |
| 2878 | `Checkmate.FideValueVacuity.SymEpochGame.tau_inj` | 957 | `[]` |
| 2882 | `Checkmate.FideValueVacuity.SymEpochGame.count_map_tau` | 955 | `[propext]` |
| 2893 | `Checkmate.FideValueVacuity.SymEpochGame.hitRep_tau` | 889 | `[propext]` |
| 2899 | `Checkmate.FideValueVacuity.SymEpochGame.measure_tau` | 848 | `[]` |
| 2906 | `Checkmate.FideValueVacuity.SymEpochGame.valK_tau` | 841 | `[Quot.sound, propext]` |
| 2977 | `Checkmate.FideValueVacuity.SymEpochGame.winInW_tau` | 894 | `[Quot.sound, propext]` |
| 3040 | `Checkmate.FideValueVacuity.SymEpochGame.valInf_tau` | 822 | `[Quot.sound, propext]` |
| 3075 | `Checkmate.FideValueVacuity.SymEpochGame.strategy_stealing_onePly_pass` | 940 | `[Quot.sound, propext]` |
| 3146 | `Checkmate.FideValueVacuity.SymEpochGame.sole_pass_move_draw` | 809 | `[Quot.sound, propext]` |
| 3206 | `Checkmate.FideValueVacuity.SymEpochGame.strategy_stealing_forced_tau` | 815 | `[Quot.sound, propext]` |
| 3268 | `Checkmate.FideValueVacuity.SymEpochGame.strategy_stealing_forced_tau_clock` | 864 | `[Quot.sound, propext]` |
| 3342 | `Checkmate.FideValueVacuity.SymEpochGame.parity_cage_blocks_tau_reach` | 946 | `[]` |
| 3474 | `Checkmate.FideValueVacuity.witness1_cyclic_kfold_vacuity` | 805 | `[propext]` |
| 3495 | `Checkmate.FideValueVacuity.witness1_winStratW_simple_mate` | 849 | `[Quot.sound, propext]` |
| 3548 | `Checkmate.FideValueVacuity.witness2_ghi_mid_epoch_counterexample` | 832 | `[propext]` |
| 3622 | `Checkmate.FideValueVacuity.witness3_strict_contraction` | 933 | `[propext]` |
| 3758 | `Checkmate.FideValueVacuity.classSFoil_cooperative_reach_tau` | 825 | `[propext]` |
| 3830 | `Checkmate.FideValueVacuity.classSWhiteWinFoil_cooperative_reach_tau` | 865 | `[propext]` |
| 3842 | `Checkmate.FideValueVacuity.witness4_tau_and_classS_foil` | 954 | `[propext]` |
| 3886 | `Checkmate.FideValueVacuity.witness5_claimable_triggered_root_foil` | 826 | `[propext]` |

### Checkmate.Chess960Parity

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 68 | `Checkmate.Chess960Parity.mirrorState_invol` | 1075 | `[propext]` |
| 77 | `Checkmate.Chess960Parity.mirrorState_fpf` | 1036 | `[]` |
| 117 | `Checkmate.Chess960Parity.BackRank.toRow_mirror` | 1026 | `[]` |
| 126 | `Checkmate.Chess960Parity.BackRank.startBoard_mirror` | 1051 | `[]` |
| 133 | `Checkmate.Chess960Parity.BackRank.mirrorState_startState` | 1019 | `[]` |
| 161 | `Checkmate.Chess960Parity.standardBackRank_startBoard` | 1068 | `[]` |
| 162 | `Checkmate.Chess960Parity.standardBackRank_castleConfig` | 1074 | `[]` |
| 180 | `Checkmate.Chess960Parity.Move.mirror_invol` | 1031 | `[propext]` |
| 196 | `Checkmate.Chess960Parity.Move.mem_allPromos` | 1018 | `[Quot.sound, propext]` |
| 202 | `Checkmate.Chess960Parity.Move.mem_all` | 991 | `[Quot.sound, propext]` |
| 232 | `Checkmate.Chess960Parity.pawnDir_flip` | 1065 | `[]` |
| 235 | `Checkmate.Chess960Parity.pawnStartRank_flip` | 1016 | `[]` |
| 238 | `Checkmate.Chess960Parity.pawnPromoRank_flip` | 992 | `[]` |
| 241 | `Checkmate.Chess960Parity.homeRank_flip` | 1059 | `[]` |
| 258 | `Checkmate.Chess960Parity.clearRayAux_mirror` | 996 | `[propext]` |
| 343 | `Checkmate.Chess960Parity.isKnightStep_mirror` | 1066 | `[propext]` |
| 351 | `Checkmate.Chess960Parity.isKingStep_mirror` | 1048 | `[propext]` |
| 371 | `Checkmate.Chess960Parity.isOrthoClear_mirror` | 1001 | `[propext]` |
| 379 | `Checkmate.Chess960Parity.isDiagClear_mirror` | 1022 | `[propext]` |
| 384 | `Checkmate.Chess960Parity.isQueenClear_mirror` | 1050 | `[propext]` |
| 417 | `Checkmate.Chess960Parity.updateRights_mirror` | 1055 | `[propext]` |
| 438 | `Checkmate.Chess960Parity.clearSideRights_mirror` | 1054 | `[]` |
| 456 | `Checkmate.Chess960Parity.canCaptureEpFrom_mirror` | 1056 | `[propext]` |
| 479 | `Checkmate.Chess960Parity.canCaptureEp_mirror` | 1063 | `[propext]` |
| 489 | `Checkmate.Chess960Parity.allFiles_congr` | 997 | `[]` |
| 547 | `Checkmate.Chess960Parity.stepCastle?_mirror` | 993 | `[propext]` |
| 964 | `Checkmate.Chess960Parity.stepNormal?_mirror` | 1029 | `[Quot.sound, propext]` |
| 1109 | `Checkmate.Chess960Parity.stepMove?_mirror` | 1030 | `[Quot.sound, propext]` |
| 1574 | `Checkmate.Chess960Parity.hasLegalMove_eq_true_iff` | 1067 | `[propext]` |
| 1627 | `Checkmate.Chess960Parity.no_legal_move_of_hasLegalMove_false` | 1047 | `[propext]` |
| 1639 | `Checkmate.Chess960Parity.hasLegalMove_mirror` | 1062 | `[Quot.sound, propext]` |
| 1666 | `Checkmate.Chess960Parity.isCheckmate_iff` | 1002 | `[propext]` |
| 1687 | `Checkmate.Chess960Parity.isCheckmate_mirror` | 1006 | `[Quot.sound, propext]` |
| 1913 | `Checkmate.Chess960Parity.chess960EdgeBool_iff` | 1025 | `[Quot.sound, propext]` |
| 1949 | `Checkmate.Chess960Parity.replayMoves?_sound` | 1044 | `[Quot.sound, propext]` |
| 1982 | `Checkmate.Chess960Parity.replayQuietPreserving?_imp_replayMoves?` | 1021 | `[]` |
| 2003 | `Checkmate.Chess960Parity.mate_wb_eq_of_reach_tau_s0` | 1070 | `[propext]` |
| 2027 | `Checkmate.Chess960Parity.bridge_reach_tau_s0_to_zero_vampires_and_even_parity` | 1058 | `[Quot.sound, propext]` |
| 2161 | `Checkmate.Chess960Parity.mvamp30_replay_true` | 1061 | `[]` |
| 2165 | `Checkmate.Chess960Parity.mvamp30_replay_false` | 1039 | `[]` |
| 2169 | `Checkmate.Chess960Parity.mvamp30_checkmate_true` | 1007 | `[]` |
| 2172 | `Checkmate.Chess960Parity.mvamp30_checkmate_false` | 1011 | `[]` |
| 2180 | `Checkmate.Chess960Parity.mvamp30_legal_reach_and_checkmate` | 1069 | `[Quot.sound, propext]` |
| 2201 | `Checkmate.Chess960Parity.mbvamp30_replay_true` | 1033 | `[]` |
| 2205 | `Checkmate.Chess960Parity.mbvamp30_replay_false` | 1004 | `[]` |
| 2209 | `Checkmate.Chess960Parity.mbvamp30_checkmate_true` | 1017 | `[]` |
| 2212 | `Checkmate.Chess960Parity.mbvamp30_checkmate_false` | 1073 | `[]` |
| 2219 | `Checkmate.Chess960Parity.mbvamp30_legal_reach_and_checkmate` | 1046 | `[Quot.sound, propext]` |
| 2240 | `Checkmate.Chess960Parity.tau_mvamp30_board_pair_replay_true` | 1049 | `[]` |
| 2244 | `Checkmate.Chess960Parity.tau_mvamp30_board_pair_replay_false` | 1024 | `[]` |
| 2248 | `Checkmate.Chess960Parity.tau_mvamp30_board_pair_checkmate_true` | 1040 | `[]` |
| 2251 | `Checkmate.Chess960Parity.tau_mvamp30_board_pair_checkmate_false` | 1045 | `[]` |
| 2259 | `Checkmate.Chess960Parity.tau_mvamp30_board_only_paired_38ply` | 1028 | `[Quot.sound, propext]` |
| 2446 | `Checkmate.Chess960Parity.allChess960_length` | 1038 | `[propext]` |
| 2450 | `Checkmate.Chess960Parity.scharnagl_518_eq_standard` | 1014 | `[]` |
| 2631 | `Checkmate.Chess960Parity.allChess960_nodup` | 1064 | `[Quot.sound, propext]` |
| 2641 | `Checkmate.Chess960Parity.allChess960_all_valid` | 1076 | `[Quot.sound, propext]` |
| 2684 | `Checkmate.Chess960Parity.classSBackRanks_length` | 1023 | `[propext]` |
| 2688 | `Checkmate.Chess960Parity.nonClassSBackRanks_length` | 1043 | `[propext]` |
| 2693 | `Checkmate.Chess960Parity.standardBackRank_not_classS` | 1009 | `[]` |
| 2695 | `Checkmate.Chess960Parity.mem_classSBackRanks_iff` | 1071 | `[propext]` |
| 2781 | `Checkmate.Chess960Parity.replayNonPawnQuiet?_sound` | 1000 | `[]` |
| 2850 | `Checkmate.Chess960Parity.all_108_classS_13ply_kernel_check` | 1072 | `[Quot.sound, propext]` |
| 2874 | `Checkmate.Chess960Parity.classS_reach_tau_s0_13ply` | 1042 | `[Quot.sound, propext]` |
| 2902 | `Checkmate.Chess960Parity.classS_chess960_zero_vampires_and_even_parity` | 1052 | `[Quot.sound, propext]` |
| 2922 | `Checkmate.Chess960Parity.all_108_classS_chess960_even_parity` | 1032 | `[Quot.sound, propext]` |

### Checkmate.InvariantDefense

| Source | Name | Log | Axioms |
|---:|---|---:|---|
| 91 | `Checkmate.InvariantDefense.SafetyGame.not_isDefeat_of_drawExit` | 1131 | `[Classical.choice, Quot.sound, propext]` |
| 97 | `Checkmate.InvariantDefense.SafetyGame.not_isDefeat_of_defStep` | 1079 | `[]` |
| 101 | `Checkmate.InvariantDefense.SafetyGame.drawExit_att_closed` | 1130 | `[]` |
| 105 | `Checkmate.InvariantDefense.SafetyGame.drawExit_def_closed` | 1143 | `[]` |
| 109 | `Checkmate.InvariantDefense.SafetyGame.drawExit_mono` | 1151 | `[]` |
| 113 | `Checkmate.InvariantDefense.SafetyGame.isDefeat_anti` | 1095 | `[]` |
| 151 | `Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeAtt_of_drawExit` | 1138 | `[]` |
| 160 | `Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeDef_of_drawExit` | 1141 | `[]` |
| 165 | `Checkmate.InvariantDefense.SafetyGame.safeFromAtt_mono_horizon` | 1113 | `[Classical.choice, Quot.sound, propext]` |
| 181 | `Checkmate.InvariantDefense.SafetyGame.safeFromAtt_mono_threshold` | 1182 | `[]` |
| 193 | `Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeAtt_mono_threshold` | 1087 | `[]` |
| 198 | `Checkmate.InvariantDefense.SafetyGame.infiniteHorizonSafeDef_mono_threshold` | 1153 | `[]` |
| 233 | `Checkmate.InvariantDefense.SafetyGame.strategy_sound_imp_safeFromAtt` | 1178 | `[Classical.choice, Quot.sound, propext]` |
| 262 | `Checkmate.InvariantDefense.SafetyGame.strategy_infinite_sound_imp_safe` | 1163 | `[Classical.choice, Quot.sound, propext]` |
| 285 | `Checkmate.InvariantDefense.SafetyGame.concreteInvariant_infinite_horizon` | 1117 | `[]` |
| 308 | `Checkmate.InvariantDefense.SafetyGame.concretePolicyInvariant_strategy_sound` | 1110 | `[]` |
| 345 | `Checkmate.InvariantDefense.abstract_coarsening_strengthens_adversary` | 1080 | `[]` |
| 397 | `Checkmate.InvariantDefense.abstractBFS_infinite_horizon` | 1102 | `[]` |
| 428 | `Checkmate.InvariantDefense.abstractBFS_stateful_strategy_sound` | 1180 | `[]` |
| 486 | `Checkmate.InvariantDefense.opening_plus_abstractBFS_infinite_horizon_att` | 1149 | `[]` |
| 511 | `Checkmate.InvariantDefense.opening_plus_abstractBFS_infinite_horizon_def` | 1128 | `[]` |
| 545 | `Checkmate.InvariantDefense.mirror_transfer_safeFromAtt` | 1093 | `[Classical.choice, Quot.sound, propext]` |
| 582 | `Checkmate.InvariantDefense.both_colors_defense_of_mirror` | 1184 | `[Classical.choice, Quot.sound, propext]` |
| 598 | `Checkmate.InvariantDefense.threeCaptures_both_colors_infinite_horizon` | 1125 | `[Classical.choice, Quot.sound, propext]` |
| 612 | `Checkmate.InvariantDefense.fourCaptures_both_colors_and_implies_threeCaptures` | 1135 | `[Classical.choice, Quot.sound, propext]` |
| 742 | `Checkmate.InvariantDefense.toySafety_infinite_horizon_demo` | 1155 | `[Classical.choice, Quot.sound, propext]` |
| 892 | `Checkmate.InvariantDefense.attackerStrategyWinsInf_imp_winsInf` | 1109 | `[]` |
| 919 | `Checkmate.InvariantDefense.closedFortress_no_attacker_win_inf` | 1100 | `[]` |
| 937 | `Checkmate.InvariantDefense.closedFortress_no_attacker_win_inf_def` | 1144 | `[]` |
| 954 | `Checkmate.InvariantDefense.closedFortress_no_attacker_strategy_inf` | 1121 | `[]` |
| 963 | `Checkmate.InvariantDefense.closedFortress_infinite_horizon_safe_att` | 1136 | `[]` |
| 976 | `Checkmate.InvariantDefense.closedFortress_infinite_horizon_safe_def` | 1132 | `[]` |
| 1055 | `Checkmate.InvariantDefense.fideAttackerWins_imp_inf` | 1167 | `[]` |
| 1076 | `Checkmate.InvariantDefense.fideAttackerWinsDef_imp_infDef` | 1140 | `[]` |
| 1100 | `Checkmate.InvariantDefense.closedFortress_no_attacker_win_fide` | 1185 | `[]` |
| 1106 | `Checkmate.InvariantDefense.closedFortress_no_attacker_win_fide_def` | 1108 | `[]` |
| 1116 | `Checkmate.InvariantDefense.closedFortress_master_fide_safety` | 1160 | `[]` |
| 1167 | `Checkmate.InvariantDefense.listAllBool_mem` | 1091 | `[]` |
| 1185 | `Checkmate.InvariantDefense.finListMem_imp_mem` | 1169 | `[]` |
| 1205 | `Checkmate.InvariantDefense.finAllAux_spec` | 1094 | `[]` |
| 1224 | `Checkmate.InvariantDefense.finAllBool_spec` | 1154 | `[]` |
| 1370 | `Checkmate.InvariantDefense.miniKQvsKRP_cert_valid` | 1173 | `[]` |
| 1382 | `Checkmate.InvariantDefense.miniKQvsKRP_master_safety` | 1168 | `[]` |

## 5. Executed Remote Release-Check Addendum (RunPod Lean 4.37.1)

All four remote verification checks requested in Section 4 were executed on RunPod (`/workspace/lean_builds/a06_full_audit/`, Lean `4.37.1` / Lake `5.0.0`, zero local Mac builds; logs archived under `tracks/phase3/a06_lean_audit/runpod_turn3_verify.log`, `runpod_turn3_reproducers.log`, and `runpod_check4_part8_bug.log`):

1. **Check 1A — Unified `Checkmate.lean` + 1,283-line `AxiomCheck.lean` (`runpod_turn3_verify.log`):**
   - `lake env lean Checkmate/AxiomCheck.lean` exited **`0`** with **`1,230` distinct successful `#print axioms` checks**, **`0` non-standard axioms**, and **`0` errors/warnings** (`400` `[]`, `388` `[propext]`, `183` `[propext, Quot.sound]`, `246` `[propext, Classical.choice, Quot.sound]`, `11` `[propext, Classical.choice]`, `2` `[Classical.choice]`).
2. **Check 1B — Patch Dry-Run & Patched Scratch Rebuild (`runpod_turn3_verify.log`):**
   - `FideCutset_B01.patch` (`Checkmate/FideCutset.lean`): `patch -p1 --dry-run` exited **`0`** (zero fuzz).
   - `Gate2_docstrings.patch` (6 other target modules): `patch -p1` applied cleanly (`EXIT=0`) in isolated remote scratch copy `/workspace/lean_builds/a06_patch_test/`, and `lake build` succeeded (**`47` jobs, `EXIT=0`**). Scratch copy deleted after test.
3. **Check 2 — Orthodox Chess EP & Malformed Raw-Input Reproducer (`runpod_turn3_reproducers.log`):**
   - Corrected fixture 09 (`7K/8/8/8/R4pPk/8/8/8 b - g3 0 1`): `hasEp = false`, `canonicalizeEp.ep = none` (**PASS**).
   - Diagonal EP pin exposing check (`6kb/8/8/3pP3/8/8/1K6/8 w - d6 0 1`): `hasEp = false`, `canonicalizeEp.ep = none` (**PASS**).
   - Diagonal EP blocking check (`1b5k/8/8/3pP3/8/8/7K/8 w - d6 0 1`): `hasEp = true`, `canonicalizeEp.ep = some d6` (**PASS**).
   - Mixed legal + pinned EP (`4r2k/8/8/2PpP3/8/8/8/4K3 w - d6 0 1`): `c5d6 = true`, `e5d6 = false`, `canonicalizeEp.ep = some d6` (**PASS**).
   - Malformed raw king-capture reproducer (`4k3/8/8/8/8/8/4R3/4K3 w - - 0 1`): `e2xe8` admitted (`true`) — **CONFIRMS §3.3 CAVEAT**.
4. **Check 3 — Chess960 Castling Edge Cases & Malformed EP Reproducer (`runpod_turn3_reproducers.log`):**
   - Stationary king (`Kg1/Rh1 O-O -> Kg1/Rf1`): **`true`** (**PASS**).
   - Stationary rook (`Ke1/Rf1 O-O -> Kg1/Rf1`): **`true`** (**PASS**).
   - King-rook swap (`Kf1/Rg1 O-O -> Kg1/Rf1`): **`true`** (**PASS**).
   - Rook-vacation discovered attack (`Kc1/Rb1` vs Black `Ra1 O-O-O`): rejected (`true`) (**PASS**).
   - Malformed EP rank reproducer (`7k/8/8/8/3pP3/8/8/K7 w - d5 0 1`, `e4xd5` removes `d4`): admitted (`true`) — **CONFIRMS §3.6 CAVEAT**.
5. **Check 4 — Part 8 `FideAttackerWinsDef` Defender-Root History Bug Kernel Proof (`runpod_check4_part8_bug.log`):**
   - Formally kernel-proved in Lean 4.37.1 (`[propext]` only, zero `sorryAx`) on a 3-state game `0(key 0) → 1(key 1) → 2(key 0)` with threshold `r = 2`:
     - `part8_bug_empty_hist_misses_root`: starting at defender root `0` with `hist = []`, `FideAttackerWinsDef` evaluates to **`True`** (omitting `0` from `hist`, so the 2nd visit to key `0` does not draw!).
     - `part8_bug_preloaded_hist_double_counts`: preloading `hist = [0]` triggers `kFoldTriggered` immediately at ply `0`.
   - **CONFIRMS §3.7 FAIL** on the exact FIDE defender-root history semantics (while abstract safety / monotonicity `closedFortress_master_fide_safety` remains valid for the encoded predicates).
6. **Cross-Audit Convergence with A9 (`a09_astra_fortress_third_party_audit.md` §7):** All three Part 8 findings reported by A9—(i) `FideAttackerWinsDef` dropping root `s` from `hist` (§3.7, kernel-proved in Check 4 above), (ii) `miniKQvsKRP` unused/vacuous defender blunder edge `2 → 6` (§3.7 line 116), and (iii) `def SafetyGame.toDefeatFortressGame` pulling `[Classical.choice, Quot.sound, propext]` while all 17 public / 21 source Part 8 theorems are `[]` (§1, §3.7 line 118, `runpod_defs_classical.log`)—were independently caught and confirmed by A6.
