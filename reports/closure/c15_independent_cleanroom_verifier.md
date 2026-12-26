# FINAL AUTHORITATIVE GATE 1–4 CLOSURE VERDICT

**26 December 2026 · C15 · PASS under the Hybrid Computer-Assisted Proof trust model.**

For clockless orthodox chess from the standard array with full starting rights, **W(n,p) = B(n,p)** for every piece count n and pawn count p when distinct checkmates are counted by placement and side to move. The zero-rights legal graph and the standard board-plus-turn graph both have **odd** White-start reachable cardinality. The exact number **2,079,173,445** counts White-start-only keys in each of those two domains. The total reachable cardinalities include an additional even paired part of unknown size.

The all-complete trigger supersedes the earlier holds. C4 is closed. This verdict accepts the kernel-checked Lean 4.37.1 reduction, the mathematical arguments connecting the domains, the producers’ exhaustive C++20 computations and the independent clean-room python-chess checks together. The Lean theorem remains conditional when considered alone. The automatic-draw and full-state extensions below remain open.

## Gate decisions

| Gate | Verdict | Basis |
|---|---|---|
| 1 · Premises and model | **PASS** | Orthodox legal moves, two exact starting turns, monotone rights, legal effective EP and clockless reachability. The interior lock, forward reachability and prior-castle exclusions supply the count arguments. |
| 2 · Exhaustiveness and implementation | **PASS under hybrid trust** | All 16,875 physical frames reconcile. The unified sweep has eight explicit repairs and zero remaining edges. The eight nonempty simple clans have zero open castle exits. Exhaustiveness relies on the native enumeration, negative classifications and positive propagation. |
| 3 · Hostile verification | **PASS** | All 45 tests and all 380 native checksum entries matched. Fresh C4, frame, historical-castle, C12 and C14 runs reproduced the prior C15 logs byte for byte. The independent replays cover the evidence specified below. |
| 4 · Formal statement and scope | **PASS under hybrid trust** | The integrated build, 1,302 axiom queries and 70 C13 signatures agree. The computations supply HA_exit, HB1 and HB2 externally. The count argument additionally uses the cage lock and absence of prior-castle intersections. |

## Master scorecard

Unless marked raw, counts use legal effective EP. A source count refers to White-start-only keys. Exit counts refer to directed edges from those sources before adding their reflected partners. A paired child has both starting histories at the same exact legal key.

| Track | Verified result | Disposition |
|---|---|---|
| [C1](c01_kq_qk_exact.md) | Kq + Qk **2,954,156,374** effective, **16,744,202,326** raw. 638,906 sparse records, including 1,280 active EP keys. Final 136-record delta reconciled with C6. | 0 open, 0 unpaired mates |
| [C2](c02_q_pair_exact.md) | Q + q **2,409,483,456** effective, **13,876,330,385** raw. 1,264/1,264 frames, 31,478,993,704 boundary edges and 14,101 exterior keys. Mac and Pod B final counts agree. | 0 open, 0 unpaired mates, 0 O-O-O |
| [C3](c03_k_pair_exact.md) | K + k **5,102,377,174**. All 1,182,855 exterior records and 79,804 O-O rows checked. 2,950 historical candidates matched. | 0 open, hard, unpaired checkmates, EP twins or active EP |
| [C4](c04_k_pair_castle_exits.md) | **821,441,947/821,441,947** paired. 821,358,705 previously paired Core + 3,438 residual + 79,804 exterior. K 410,720,387 and k 410,721,560. | 0 open, 21/21 hashes |
| [C5](c05_kk_qq_castle_exits.md) | Kk 1,030,310,351 + Qq 20 = **1,030,310,371** paired. 943,187 explicit events, 1,886,374 composed games and 111,711,699 plies. | 0 survivors, 0 open |
| [C6](c06_kq_qk_castle_exits.md) | **484,353,995** effective exits paired, including 104 long castles. 75,259 sparse witnesses include 320 active EP parents. Raw exits 2,879,311,458. | 0 open, 0 unpaired mates |
| [C7 physical](c07_cr0_shard1.md) / [unified](c07_cr0_full_unified.md) | IDs 0–4,218. 830,124,464 reached, 11,181,695,666 exits. Separately, 16,875 unified frames and 28,061,184,465 exits. | Physical 0 open. Unified 8/8 repaired |
| [C8](c08_cr0_shard2.md) | IDs 4,219–8,437. 697,215,651 reached, 9,400,007,718 exits, 14,277 returns. | 0 open |
| [C9](c09_cr0_shard3.md) | IDs 8,438–12,656. 549,436,338 reached, 7,447,555,230 exits, 23,266 returns. | 0 open |
| [C10](c10_cr0_shard4_and_returns.md) | IDs 12,657–16,874. 2,396,992 reached, 31,925,851 exits. Across all shards 10,120,119,148 doubles, 1,168,669,028 merges and 70,500 sealed returns. | 0 open, 0 live first-exit EP, 0 leaks |
| [C11](c11_cr0_exterior_closure.md) | **2,079,173,445** reached. **28,061,184,465** exits, **56,122,368,930** with reflections. 215,664,500 checked parents, 790,590,275 checking exits, 26,467,750 paired mating exits. | 0 unpaired mates, 0 remaining |
| [C12](c12_hostile_board_only_hunter.md) | 53,986 witness pairs, 50,533 mating rows, **45,025** distinct mating board-turn keys. | All supplied mates paired. Finite hostile check |
| [C13](c13_lean_board_only_master.md) | BoardOnlyMasterReduction, 70/70 signatures and 70/70 choice-free axiom reports. Master uses propext and Quot.sound. | Conditional kernel theorem |
| [C14](c14_fide75_clock_safe_attack.md) | Conditional clock-safe transport. 5,762 A05 histories include 30 fivefold stops and 13 interrupted intended mates. | Partial. Global automatic-draw equality **OPEN** |
| [Integrated Lean](../../lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean) | Clean isolated 4.37.1 build, 61/61 jobs, 1,302/1,302 named declarations. Zero sorryAx, Lean.ofReduceBool, Lean.trustCompiler or custom dependencies. 257 use Classical.choice outside C13. | **PASS** |
| [C15](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_tests.log) | 45/45 tests, 586/586 foundation pins, 380/380 native manifest rows, 88/88 Turn 4 evidence pins, 34/34 integrated source and project hashes. | **PASS** |

## Exact Buchanan ledger · 9 of 16 masks

For each mask c, U_c is the White-start reachable set minus the Black-start reachable set at the **same** placement, turn, rights and legal EP. The parities here are those of U_c. The empty mask is the zero-rights slice of standard chess. Its exclusive set agrees with the pure-start exclusive set by the argument below.

| Clan | Mask | Exact U_c | mod 2 | Unpaired mates | Legal castles out | Open |
|---|---:|---:|---:|---:|---:|---:|
| – | 0 | 2,079,173,445 | 1 | 0 | 0 | 0 |
| K | 1 | 2,551,188,222 | 0 | 0 | 410,720,387 | 0 |
| Q | 2 | 1,204,741,840 | 0 | 0 | 0 | 0 |
| k | 4 | 2,551,188,952 | 0 | 0 | 410,721,560 | 0 |
| q | 8 | 1,204,741,616 | 0 | 0 | 0 | 0 |
| Kk | 5 | 3,123,456,446 | 0 | 0 | 1,030,310,351 | 0 |
| Qq | 10 | 698,438,642 | 0 | 0 | 20 | 0 |
| Kq | 9 | 1,477,078,276 | 0 | 0 | 242,176,734 | 0 |
| Qk | 6 | 1,477,078,098 | 0 | 0 | 242,177,261 | 0 |
| **Disjoint sum** | | **16,367,085,537** | **1** | **0** | **2,336,106,313** | **0** |

The nine-mask sum is a subtotal in V_leg. Projection can merge many rights masks. For reachable-set parity the paired part cancels on a reflection-stable domain, including the empty mask, Kk, Qq and each mirror union. Individual K, k, Q, q, Kq and Qk masks are exchanged in pairs. Their individual U parities alone do not determine their individual total reachable parities.

## Why the hybrid proof closes the clockless conclusions

**HA_exit.** C11’s 480-stratum directed traversal gives 2,082,209,125 legal phase-zero candidates less 3,034,750 unreachable double checks and 930 zero-indegree positions. The result is 1,039,588,159 White-to-move plus 1,039,585,286 Black-to-move keys. C15 checked the following identity separately on every closed frame. The unified cover partitions 28,061,184,465 exits into 10,120,054,822 split doubles, 2,387,651,540 home-pawn prepayments, 15,553,009,642 propagated edges, 468,453 local anchors and eight replayed repairs. No sample supplies a missing edge. C7’s corrected physical first band plus C8–10 gives the same totals with no gaps or overlaps. Adding the old normalized first band would misassign 3,161 Black-turn halves. These are alternative checks of one boundary. The two pure histories of a landing lift to full-rights starts by the verified stripping walks. A legal suffix from the identical key remains shared.

**HB1 and HB2.** Lean’s Two comprises Kk, Qq, Kq and Qk. Each retains one right of each color, excluding any earlier castle. Their zero unpaired mates and **1,514,664,366** paired castle exits discharge HB1. For each singleton the formal U_nc requires a no-castle White witness and excludes *all* Black witnesses. It is contained in the two-sided no-castle difference U⁰_c. Checking that larger set for mates and **821,441,947** paired exits suffices for HB2. This reasoning avoids circular dependence on exact full singleton counts.

For the counts, the incoming pairing and common suffix argument gives U_c ⊆ U⁰_c. To prove the reverse inclusion, the Core bishop barriers and the Turn 4 historical search exclude loss to a castled opposite history. The rerun exhausted all 4,725 exterior candidates, 18,943 positions and 20,723 retained reverse edges with zero castled layouts. Thus U_c = U⁰_c for these four effective censuses. Lean’s separate U = U_nc identity alone would not establish this.

**Empty mask and parity.** C11’s ancestor restriction and move-parity invariant make the reached cage exclusive in the pure graph. Shared first exits exclude any exterior exclusive keys. C13’s full_to_pure supplies one inclusion for the full zero-rights slice. For the converse, a reached cage placement retains all 16 pawns, both sides’ b–g home pawns and all four home bishops. Those pawns never moved, no promotion could replace a bishop and neither castling path could ever have cleared. Any opposite full-start history reaching this placement therefore strips to a pure opposite history, contradicting the cage lock. The White pure witness lifts by stripping prefixes. This excludes the opposite-starter injection and gives **exactly 2,079,173,445** full zero-rights exclusive keys.

C13’s vampire_count identifies the board-plus-turn exclusive count with that full zero-rights count. On the shared part the color swap, rank reflection and turn flip form a fixed-point-free involution. Therefore **|R₀,leg(s₀)| mod 2 = 1** and **|R_board+stm(s₀)| mod 2 = 1**. This parity applies to the pure graph and also to the standard empty-rights slice. The projection result uses the first-exit proof and EP uniqueness. It does not come from summing the nine clans.

**Checkmates.** The cage has no reachable mate. The reduction pairs every reachable mating placement and turn with its color-and-rank reflection. This bijection exchanges winners and preserves total pieces and pawns. It proves W(n,p) = B(n,p) for all n,p, counting distinct board-turn keys with a legal checkmate witness. The result allows earlier castles. Zero unpaired mates at cr = 0 is compatible with millions of shared mating exits.

## Trust and scope boundaries

* **Software trust.** The exhaustive C++20 source enumerations, dense tables, negative reachability cuts, legal generators, propagation, compilers and execution logs are part of the proof. C15 did not independently regenerate the billion-state searches in Python or Lean. In particular, 821,358,705 C4 Core exits, 1,029,367,184 C5 direct post-table hits, 484,246,952 C6 direct hits and the bulk C7/C11 cover rely on native computations. The A1/A2 source classifications, C1–3 negative searches and C11 interior proof remain necessary. Zero sampling refers to the coverage required of the exhaustive engines. Python diagnostic samples are corroboration only. No C15 universal per-edge history manifest or Lean proof of the numerical ledgers is claimed.
* **EP and projection.** Lean Rules.effectiveEp? requires a legal capture. The separate C15 pseudo-legal convention can retain a pinned capture. All audited exact joins agree at the required legal key. C1/C6 preserve active parent EP until the castle clears it. There were 42,720 raw-field differences in the unified C7 seed replay, with no effective mismatch. Raw FEN, pseudo-legal EP and legal EP are distinct conventions. Rights and EP are retained through legal play and mate testing, then omitted in the board-plus-turn count.
* **Automatic draws remain OPEN.** C14 covers specific reset classes and bounded quiet runs. Single pawn pushes and additional capture classes remain unresolved under the full 75-move and fivefold rules. Exact legal-key matching alone does not certify the remaining clock or repetition history.
* **Full-state W = B remains OPEN.** This verdict gives zero unpaired mates in the nine listed clans. It does not settle winner counts over all 16 exact-rights masks or over raw-FEN keys. A mating board can pair after projection even when one exact full-state witness lacks its opposite starter. No full V_leg global parity or total reachable count is inferred.

## Frozen evidence and audit trail

All 21 C4 entries matched. The C4 report changed from Turn 3 to Turn 4. The report, reconcile.log, exterior_replay.log and manifest are unchanged since Turn 4.

| C4 file | Final SHA-256 |
|---|---|
| c04_k_pair_castle_exits.md | `51ade9570c79a53f69558b969c8746d28e57256466c3ef72b55a045cde881066` |
| reconcile.log | `06fd722a2b075e540a032cc6844ff316e83f9f895455c12d711e73617110308d` |
| exterior_replay.log | `6de41c1b75f32422bfa06250596bba3836de4ebd0a565ffbf2250bd0c507ec64` |
| SHA256SUMS | `f4ac41083df640a648773f298b47b646ca7a9ff39e432ae309c994766903c6a4` |

**No unexpected drift on prior pins.** 118/119 Turn 3 entries match directly. The only change is the superseded C4 report, whose final digest matches the Turn 4 pin. All 88 Turn 4 evidence files and 34 Lean project inputs match. The new 2,179-file inventory reproduced identically across reads. It covers C1–14 track files, their reports and Lean project files outside .lake and .git. Files without older pins have a current baseline only. The 11 native SHA-256 lists contributed 380 matching entries, including C2’s earlier local results, with the final C2 runs separately pinned. The 586 earlier foundation hashes also matched. No files were transmitted externally.

[Freeze comparison](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_freeze.log) · [Inventory](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_freeze.json) · [Manifest entries](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_checks.json) · [Score arithmetic](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_score.log) · [C4 replay](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_duals.log) · [Frames](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_frames.log) · [Prior castles](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_prior.log) · [C12](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_mates.log) · [C14](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_clocks.log) · [Lean](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_lean.log)

The following four turns are reproduced in reverse chronological order with minor terminology clarifications for publication. Their interim statuses are historical. The original byte-exact publication digests are preserved in the Turn 5 publication log.

---

# C15 independent clean-room verifier · Turn 4

**INTERIM AUDIT — AWAITING C4 EXTERIOR 79,804 EXITS & FINAL ALL-COMPLETE TRIGGER**

26 December 2026. **Hold final closure.** C4’s exterior files and a producer-labelled final report were present at inspection. I checked all 79,804 exterior certificates and all 3,438 Core residuals. The requested status line is retained pending the completion trigger. This section supersedes the earlier C2, C3, C4 and Lean integration flags. Prior turns follow as a historical record.

**Main finding.** No effective-EP singleton in the supplied K/k or Q/q censuses admits a prior opponent castle under the stated Core invariants. This goes beyond testing the visible king and rook squares. I exhausted a reverse search on every exterior key left by the two bishop barriers. This resolves the possible loss of a counted singleton through an opposite-starter castled history. Excluding *new* full-game singletons still uses the two-right landing result. The integrated Lean theorem remains conditional.

I ran locally with the workspace Python, chess 2.0.0 and pinned Lean 4.37.1. Pod B refers to the synchronized files. No external execution or data transfer was used. I wrote only here and in C15. [88 input hashes](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_inputs.json) · [Lean hashes and dependencies](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_lean.json) · [45/45 hostile tests](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_tests.log)

## Gate 1 · Census and handoff integrity

| Fixed-mask clan | Core | Exterior | Effective EP | Parity | Raw FEN | Raw parity |
|---|---:|---:|---:|---|---:|---|
| K | 2,550,596,723 | 591,499 | 2,551,188,222 | Even | Unresolved | — |
| k | 2,550,597,596 | 591,356 | 2,551,188,952 | Even | Unresolved | — |
| K + k | 5,101,194,319 | 1,182,855 | 5,102,377,174 | Even | Unresolved | — |
| Q | 1,204,734,791 | 7,049 | 1,204,741,840 | Even | 6,938,164,341 | Odd |
| q | 1,204,734,564 | 7,052 | 1,204,741,616 | Even | 6,938,166,044 | Even |
| Q + q | 2,409,469,355 | 14,101 | 2,409,483,456 | Even | 13,876,330,385 | Odd |

**C3.** All seven SHA256SUMS entries match. The separate incoming index has SHA-256 `8bef618e9ae139729217159a07ce19b06ebd5a9755cf0d457643abb2f3b47616`. I compared the Core table bytewise to S2, checked the A7 v4, patch and Core cells and parity by turn, matched all 44 Core and 66 fringe checkpoints, and reconciled summary, status, result JSON and the JSON in verify.log. Open, hard, mates, twins and active EP are zero. The mates and open ledgers are empty. The 70 game rows, 1,299 local walks, 18 local castling certificates and four castling controls replay. Local walks establish legal suffixes from their supplied bases.

I decoded all 1,182,855 40-byte records and tested unique keys, placement validity, exact retained rights, EP, mate and O-O eligibility. There were no EP fields set and no adjacent-pawn EP twin geometries. Depths 0–4 contain 549,896, 509,612, 91,064, 30,507 and 1,776 keys. The legal generator counted 23,659,569 preserving moves. The accounting gives 1,921,732 direct entries plus those moves = 25,581,301 = 776,007 filtered + 6,445,607 duplicates + 18,359,687 queries. Queries split into 17,176,832 paired and 1,182,855 expanded. I matched every exterior castle to its binary index, actual mask, legal UCI, parent and exact child. The split is 39,902 K and 39,902 k. No excess or missing rows. [Binary scan](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_k.log) · [Counts and replay](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_counts.log)

**C2.** Both runs finished 1,264/1,264 frames with zero final opens, mates, O-O-O exits or unresolved P₀ landings. Counts, boundary counts and pre-counts are byte-identical across machines, covering 57, 34 and 34 rows respectively. Sorted with multiplicity, every boundary, exterior, plus, minus, pre-root and pre-correction row agrees, including witness fields. All frame tuples of size, states, Q, q and placement match after removing scheduling details. The per-index profile comparison differs at 614 IDs. Mac had 94 initial retries and zero pre-open cases. Pod B had 99 and three. I replayed both sets of retry edges and both 22-game selections. Timings, order, controls and selected histories differ. A bytewise comparison of the whole directories would misstate the result.

The four boundary totals are 8,208,365,751 + 7,531,125,183 + 7,531,095,516 + 8,208,407,254 = **31,478,993,704**. These are aggregated edge counts. The export contains 10,643 distinct direct roots, then 2,973, 250 and 235 deeper keys. All 14,101 exterior arrivals replay. Of these, 1,320 are in check, none mated. All retain the c1 bishop behind b2/d2 after normalization. I checked both orientations and regenerated 72,016 exterior double pushes with zero live EP arrivals. All 24,522 positive corrections have non-double arrivals and exactly one geometrically legal alternative double. They retain both opponent bishop barriers. The negative ledger is empty. The four raw columns equal effective + doubles − live EP + positive − negative. Geometry alone does not prove opposite-starter membership of a double precursor. [Q/q replay](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_q_replay.log) · [Supplement](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_supplement.log)

## Gates 2 and 4 · Can a prior opponent castle erase a fixed-mask singleton?

Normalize the holder of the surviving right to White by swapping colors, flipping ranks and reversing the turn when necessary. Test the opposing king and rook on g8/f8 or c8/d8, equivalently g1/f1 or c1/d1 after reflection. **Zero exact arrangements** occurred among 1,196,956 effective exterior keys. In Core the opposing bishops survive at f8 and c8 behind e7/g7 and b7/d7. The pawns cannot return home and all eight survive, excluding a promoted replacement bishop. Both corridors were always blocked. I verified both barriers on all 1,264 C2 frame descriptions on each machine. For C3 this uses the documented S2/C3 Core definition and its indexed counts.

| Exterior | Both wings ruled out by bishops | Short still possible | Long still possible | Prior castle after reverse search |
|---|---:|---:|---:|---:|
| K/k | 1,179,905 | 1,150 | 1,800 | 0 |
| Q/q | 12,326 | 725 | 1,050 | 0 |

**Why the historical test works.** An earlier castle could be followed by a king move, rook move or capture. The 2,950 C3 cases match incoming_review.tsv exactly, including projected rights and move. I combined them with all 1,775 remaining C2 cases. The following argument applies to those 4,725 normalized seeds.

1. All eight Black pawns survive on ranks 6–7. In 4,500 seeds the eight White pawns survive on ranks 2–3. In the other 225, seven White pawns survive there. Black has either lost nothing or lost one man already required by a doubled b-file with b2 intact. In the latter case the b3 pawn must have captured from a2 or c2. The surviving files and this capture budget force the missing pawn to be the h-pawn with no captures. Black g7 is still home and the h6 pawn must come from h7. The missing White pawn could have reached h6 before being taken, but could never pass the Black h-pawn. Thus neither side could have promoted. There is no EP capture on any such history. Only the missing h-pawn could have doubled, with no Black pawn on rank 4.
2. After the opponent castle, strip surplus rights. The retained king and rook never move. No further castle is possible. Retract every ordinary move of the last mover, including possible uncaptures, pawn advances and h2–h4. Test the candidate predecessor and forward move in python-chess. Merge by placement, turn and retained rights. Every potential post-castle position must show the exact castled pair immediately after that move, regardless of whether the pieces later separate.
3. Stop a route with both bishop barriers intact. For material feasibility use only necessary conditions. Match pawns to distinct starting files within the available capture count. Let each officer move freely around permanent home pawns, trapped surviving bishops and the fixed king and rook, ignoring all temporary blockers and attacks. This permits the king and rook paths of either possible castle. Match surviving men to their original officers. A Black pawn on rank 6 with its same-file rank-7 pawn intact had to capture there. Assign distinct missing White officers able to reach those capture squares. In the seven-pawn case the missing h-pawn cannot supply that victim since g7 is home and h7–h6 was straight. The search never requires a predecessor to belong to a producer’s singleton table.
4. The successive new frontiers were 4,725, 7,908, 3,820 and 2,490. The next was empty. **18,943 distinct positions, 20,723 retained reverse edges, zero castled arrangements.** No depth cutoff or sample was used in the completed run. Positive controls recovered legal short and long castles followed by later king moves under both retained rights, and a knight capture restoring a pawn at h6. [Reverse search](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_prior.py) · [Run log](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_prior.log)

**Implication for equality.** Write U⁰_c for the difference of the two no-castle reachability sets and I for endpoints with some prior opposing castle from either starter. The audit gives U⁰_c ∩ I = ∅ for the supplied effective censuses under the Core invariants. Hence U⁰_c ⊆ U_c. With paired incoming landings and their common suffixes from C5/C6, U_c ⊆ U⁰_c as well. **Under those census and incoming premises the four effective sets agree individually**, with the counts above. A visible-geometry test alone would not have established this. This is a computational argument for fixed-mask counts, separate from the Lean identity. No K/k raw total follows.

**Implication for W(n,p) = B(n,p).** For any subset U_c ⊆ U⁰_c, the mate count satisfies 0 ≤ mates(U_c) ≤ mates(U⁰_c) = 0 independently of equality or parity. The subset for full U_c uses incoming pairing. For HB2 the inclusion U_nc c ⊆ U⁰_c is immediate even without that pairing. Lean defines U_nc as full U with a no-castle positive witness and an unrestricted opposite-start exclusion. Thus checking the larger fixed-mask sets suffices for both HB2 clauses. Corollary 3 proves U = U_nc under HB1 and HB2. It does not identify the two-sided fixed-mask subtraction by definition. The universal W/B conclusion still has the three premises below.

## Gate 3 · Integrated Lean audit

The Turn 1 integration flag is resolved for the inspected snapshot. I copied the integrated sources and project files into a fresh directory inside C15, checked hashes before and after, and ran Lake with the local 4.37.1 toolchain and no imported build cache. All 61 build jobs succeeded. BoardOnlyMasterReduction and seven supporting files match C13 bytewise. They are V9Strippers, Trajectory, Reach, Branches, Cage, CageDefense and AxiomCheckC13. I ran both `lake env lean Checkmate/AxiomCheck.lean` and the C13-only query, matching every output by name and requiring the exact expected inventory. All 70 printed types agree verbatim with the C13 report.

| Scope | Unique queries | propext | Quot.sound | Classical.choice | Forbidden or custom |
|---|---:|---:|---:|---:|---:|
| Integrated | 1,302/1,302 | 883 | 474 | 257 | 0 |
| C13 | 70/70 | 57 | 47 | 0 | 0 |

Dependency columns overlap. Zero sorryAx, Lean.ofReduceBool, Lean.trustCompiler or unlisted axioms occurred. The master depends only on propext and Quot.sound. The statement uses HA_exit, HB1 and HB2 as hypotheses. It proves no numeric ledger internally. Rules.effectiveEp? tests **legal** EP. The replay preserves exact rights and EP until endpoint projection, with clocks and automatic draw stops excluded. The integrated check covers the enumerated declarations. [Build](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_lake_build.log) · [Axiom audit](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_lean.log) · [All outputs](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_axioms.log) · [C13 outputs](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_c13_axioms.log) · [Signatures](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_types.log)

## Gate 4 · C4 evidence found during this turn

All 21 C4 manifest entries match. C3 and S2 Core residuals agree with multiplicity. The exterior certificate SHA-256 is `990a7858a7f781cec35fa7a69f5a8c82f2a8a8b16735e5f719ea9599c2586197`. The exterior metadata uses literal colors but move strings are normalized to K. For k the normalized Black-start line supplies the direct parent. Reflection restores the literal White-start witness. I matched every row in order, replayed both full-rights starters and their reflections, checked the direct castle from the named parent and demanded identical raw four-field destinations with no rights, no EP and no mate.

| Replayed set | K | k | Paired | Remaining |
|---|---:|---:|---:|---:|
| Core residual | 1,718 | 1,720 | 3,438 | 0 |
| Exterior | 39,902 | 39,902 | 79,804 | 0 |
| Total | 41,620 | 41,622 | 83,242 | 0 |

All 83,242 literal parents and children are distinct within their respective sets. Exterior histories cover 159,608 games and 13,102,928 plies before reflection. Reusing already verified identical prefixes took 3,354,287 fresh transitions plus mirrors. There was no row sampling. Another 456,118 normalized plies cover Core residuals. Including the 821,358,705 previously paired Core exits gives **821,441,947** outgoing O-O obligations. [Dual replay](../../tracks/closure/c15_independent_cleanroom_verifier/turn4_duals.log)

**Verification limit.** I checked the emitted records, witnesses and arithmetic. I did not independently regenerate the billions of Core cells, the full negative starter searches, all boundary edges or the 821,358,705 compact Core pairings. Those remain computational premises, as do the previously identified dense C5/C6 obligations. The overlap search above concerns prior castling on the exported effective sets. It does not replace those proofs or establish a draw-adjudicated theorem. No final gate decision is issued.

[Reproduction instructions](../../tracks/closure/c15_independent_cleanroom_verifier/README.md)

---

# C15 independent clean-room verifier · Turn 3

**INTERIM AUDIT — AWAITING C2/C3/C4/C6 FINAL & ALL-COMPLETE TRIGGER**

**Hold closure.** C6 ingested C1’s final sparse ledger. All 75,259 sparse castles match explicit certificates. C7 and C11 reconcile on every physical frame and all eight repairs. C2’s fixed-mask report and a producer-labelled final C6 report arrived during this audit. The requested interim status stays in force. C3 still describes an incomplete K/k exterior. C4’s S2 Core certificates alone cannot settle the remaining exterior.

The 26 December 2026 checks ran locally in the workspace venv with chess 2.0.0, standard-library Python and the installed Lean 4.37.1 toolchain. Pod B comparisons use synchronized data. No live Pod or external service was used. I wrote only in C15 and this report. The [reproduction notes](../../tracks/closure/c15_independent_cleanroom_verifier/README.md), [119-file snapshot](../../tracks/closure/c15_independent_cleanroom_verifier/turn3_snapshot.json) and [45/45 test log](../../tracks/closure/c15_independent_cleanroom_verifier/turn3_tests.log) accompany this report. The earlier in-memory Turn 2 scripts did not survive the resume. I reconstructed the checks inside C15, reran them, and retained the earlier findings below. The Turn 3 findings take precedence over historical status and file locations.

## Gate 1 · Source identity and membership

| C1 domain | Kq | Qk | Union | Parity |
|---|---:|---:|---:|---|
| Effective EP | 1,477,078,276 | 1,477,078,098 | 2,954,156,374 | Even |
| Raw FEN | 8,372,102,351 | 8,372,099,975 | 16,744,202,326 | Even |

I checked all 22 C1 and 167 C6 manifest entries, 30 A7 core cells, 12,800 meeting keys with reflected starter masks, and 10,240 positive meeting histories with full-rights prefixes and mirrored replays. The meeting file’s open flag is set on 7,680 paired rows. Each has mask 3 and positive evidence for both starters by reflection. The final C1 open file is empty. [C1 replay](../../tracks/closure/c15_independent_cleanroom_verifier/mixed_closure.log) · [Handoff](../../tracks/closure/c15_independent_cleanroom_verifier/handoff.log)

Every literal parent move lands at its stated key. Re-encoding those keys matches the literal binaries and normalized mixed stream, including depth, starter, turn, mask and EP. All 638,906 keys are unique. Kq has 319,520 and Qk 319,386. All 1,280 active EP keys survive exactly, 640 per mask. The historical family overlaps Core and must enter the census once. The fixed-rights move recount gives 12,168,541, including 37,888 from V5. I found zero sparse mates. The 304,316 raw dash additions are distinct, valid, nonmating and present in the candidate set. The subtraction file is empty. I reproduced RAW = LEGAL + D − active + A+ − A− by literal turn.

The 33 historical S3 arrivals all replay. The 32 depth-two singles lead to 104 retained children. The other root has a paired depth-six arrival through g2g1n. I regenerated all 2,944 preserving moves out of those 136 sources and separately counted 888 rights-losing moves. Of the preserving edges, 2,840 carry pairing suffixes, with 272 extra routes to 136 targets. I checked the 760 walk rows. These are local paths where the supplied starting board is a table entry. The proof still depends on the dense saturation, reverse exclusions, and the claimed starter membership of the bases. The zero-mate and zero-open census over billions of keys inherits those computations.

## Gate 2 · C1 to C6, including the final delta

**The final C1 handoff is present.** The S3 baseline has 638,770 records. The disjoint 136-record delta restores the exact C1 set byte for byte at record level, including depth and the low EP byte. It equals the C1 branch source set. No historical row was removed, relabelled or silently replaced. I checked both the earlier ingestion and the later refreshed files. Their delta and ingestion-log hashes stayed fixed. Times below are local EST, with UTC timestamps in the snapshot.

| File | Time | SHA-256 |
|---|---|---|
| C1 mixed.bin | 08:17:19 | `1eaab507ce5fd0568a5800f9062f6f7d9182fad0ec5a0a6f101bb423fc186d86` |
| C6 delta.bin | 08:33:55 | `2e481bd334f2f1b5cfde9252d02dae06a639ee3b19273f9ae492ece4bd8481c2` |
| C6 delta.final.tsv | 08:33:56 | `983bcd878015ec5314cfd9de888d26e01ce9d1efbaab09e12cb12e574c36e93f` |
| C6 ingest.final.log | 08:33:56 | `700138352a841bc25f834e105cc8aeecca508ebfd23e9138c7f4842012942a4c` |

[Source scan](../../tracks/closure/c15_independent_cleanroom_verifier/mixed_sources.log) · [Certificate replay](../../tracks/closure/c15_independent_cleanroom_verifier/mixed_castles.log) · [Raw audit](../../tracks/closure/c15_independent_cleanroom_verifier/mixed_raw.log)

| Parent and move | Sparse, including live EP | Added in delta | Effective total | Raw total |
|---|---:|---:|---:|---:|
| Kq e1g1 → q | 37,582 | 8 | 242,176,682 | 1,439,656,822 |
| Kq e8c8 → K | 52 | 52 | 52 | 140 |
| Qk e8g8 → Q | 37,573 | 8 | 242,177,209 | 1,439,654,356 |
| Qk e1c1 → k | 52 | 52 | 52 | 140 |
| **Total** | **75,259** | **120** | **484,353,995** | **2,879,311,458** |

The delta is included in the sparse column. The earlier 16 frontier probes are a subset of the delta. I regenerated every sparse castle and consumed the corresponding literal export and normalized proof exactly once. All 320 live EP parents preserve their fields until castling clears them. All explicit final edges, opposite suffixes and mirrors replay with exact rights and empty raw EP at the join. There are no unmatched sparse edges, dropped EP fields, unresolved proof rows or sampled substitutions in that comparison.

The remaining effective count comprises 640 V5 exits, 31,144 dense residuals and 484,246,952 direct table hits. I checked all explicit residual and V5 certificates, replayed all 734 diagnostic samples, compared the repeat-run core, residual and seed records, and constructed [16 full starter histories for eight post roots](../../tracks/closure/c15_independent_cleanroom_verifier/post_root_games.tsv). The direct table accounts for most exits. Its positive propagation and completeness have **not** been independently regenerated. Neither diagnostic samples nor dual root histories certify every descendant by themselves. The 512 long-target and 4,724 short-target probes were checked separately and excluded from the sum.

For raw accounting I generated 3,168,712 nondense double pushes. Excluding the 8,320 arrivals from EP-ambiguous sources under C1’s fibre rule leaves 3,160,392. Their legal castle replies include 353,644 and 353,431 short castles and 88 long per side. The dash additions supply another 25,986 and 25,902 short castles. The total uses C6’s dense double-push census. I have not independently proved the raw exclusion theorem.

## Gate 3 · Branch A and the old crossing defect

| Physical evidence | Verified value |
|---|---:|
| Frames, gaps, overlaps | 16,875 / 0 / 0 |
| Reached | 2,079,173,445 |
| White-start / two-starter exits | 28,061,184,465 / 56,122,368,930 |
| Checked parents | 215,664,500 |
| Checking / mating exit edges | 790,590,275 / 26,467,750 |
| Sealed returns | 70,500 |
| Unified open before / after repairs | 8 / 0 |

I compared all 33,750 normalized cells, 16,875 closed rows, 16,875 ownership rows and all 3,161 crossing pairs to A3 and the C7 physical and historical runs. The original C7 slice omitted 3,161 Black-turn halves representing 249,273,192 states and 3,364,351,328 exits. It duplicated 3,161 halves representing 249,305,282 states and 3,360,306,305 exits. The duplicate counts split 1,375 / 628 / 1,158 across C8–10. This explains +32,090 reached and −4,045,023 exits. Use C7 physical/frames_shard1.tsv with C8–10. C11’s original shard_sum is historical. The corrected C7 audit/c11_join.json records zero replayed pairs because the physical shards have zero open edges. The unified-run repairs are a separate proof obligation.

C7 and C11 cover exactly the same eight source/move/landing obligations. All eight use different alternate bases and suffixes across the two ledgers. The C11 proofs_full rows match the first eight fields of their corresponding games. All repaired landings are nonmates. The separate frame 9910 e5f7 control is a shared mate. I replayed 12,750 mate examples spanning 8,250 frames. The larger mate count is a sum over directed edges in the census. The examples do not independently establish the full census.

**Starting-rights caveat.** The 16 C7 lines are pure-root witnesses. Played verbatim from the full-rights array, 12 lose all rights, two retain q and two retain k. A checked 16-ply rights-clearing prefix restores the correct array and starter, and all 16 then work from full rights. All C11 games run directly under both root conventions. A placement-only comparison would hide this difference. [Frame audit](../../tracks/closure/c15_independent_cleanroom_verifier/branch_a.log) · [Game audit](../../tracks/closure/c15_independent_cleanroom_verifier/branch_games.log)

## Gate 4 · C2, Lean and remaining scope

C2 landed. I compared all 1,264 fixed-board, product-size and state-count tuples as a multiset across the Mac and synchronized Pod B runs. The profile ordering and retry sets differ. The 94 Mac and 99 Pod first-review edges replay, as do 22 representative games on each platform. The final boundary, exterior, plus, minus and count ledgers agree including incoming witnesses. The 10,643 roots expand through 2,973, 250 and 235 additional keys. I replayed all 14,101 exterior arrivals and all 24,522 raw corrections, checked 72,016 exterior doubles and found zero live arrivals, mates or legal queenside castles on the audited exterior and raw rows. Both final open and castle files are empty. The core counts reconcile to the c-bishop blocking row. Core enumeration and the negative uncastle search remain producer dependencies. [C2 audit](../../tracks/closure/c15_independent_cleanroom_verifier/queenside.log)

| Fixed mask | Effective EP | Raw FEN |
|---|---:|---:|
| Q | 1,204,741,840 | 6,938,164,341 |
| q | 1,204,741,616 | 6,938,166,044 |
| **Union** | **2,409,483,456 even** | **13,876,330,385 odd** |

For the handoff called Branch B2 in the task, C13 formally assigns two-right castle exits to HB1. HB2 concerns the receiving singleton domain and its eventual zero-right exits. A paired incoming history can supply a missing starter to a fixed-mask singleton. Full-clan counts therefore require the prior-castle exclusion or an explicit overlap correction as well as the incoming pairing argument.

The [fresh isolated Lean rebuild](../../tracks/closure/c15_independent_cleanroom_verifier/turn3_lean.log) now uses lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean, byte-identical to the standalone C13 master. All 21 modules rebuilt and all 70 signatures and 70 axiom outputs matched. The master uses propext and Quot.sound only. HA_exit, HB1 and HB2 remain hypotheses. Lean uses legally capturable EP and no automatic clock stops. The Python pseudo-legal convention is checked separately where fields matter. No unrestricted parity, clock-aware conclusion or final gate verdict follows from this interim audit.

---

# Historical Turn 2 findings

## 1. C7–C11 frame reconciliation

The corrected physical shard partition reproduces A3 exactly.

| Shard | Frames | White-start exits | Open |
|---|---:|---:|---:|
| C7 physical | 4,219 | 11,181,695,666 | 0 |
| C8 | 4,219 | 9,400,007,718 | 0 |
| C9 | 4,219 | 7,447,555,230 | 0 |
| C10 | 4,218 | 31,925,851 | 0 |
| **Total** | **16,875** | **28,061,184,465** | **0** |

Both turn domains have zero gaps and zero overlaps. All physical frame rows reconcile with A3.

The separate C7 unified run also reproduces every requested total.

| Metric | Independently checked |
|---|---:|
| Reached | 2,079,173,445 |
| White-start exits | 28,061,184,465 |
| Both starters | 56,122,368,930 |
| Double pushes | 10,120,119,148 |
| Returns | 70,500 |
| Seeds | 468,453 |
| Initial open edges | 8 |
| Remaining after literal repairs | 0 |

**Turn 1 ownership defect resolved in the corrected physical ledger.** Use C7 `physical/frames_shard1.tsv` for aggregation. The original normalized shard selection understates the White-start denominator by 4,045,023.

Additional checks completed:

- Replayed all 468,453 unified seeds and 17,098,298 suffix plies.
- Verified the physical shard and C11 seed collections, reusing identical previously checked witness tuples.
- Independently checked cage geometry, starter parity and excluded positions across all three collections.
- Confirmed that literal seed attribution fails on 13,050 frames. Applying the mirror mapping to starter flag 1 eliminates all discrepancies.
- Confirmed all 70,500 shard returns match the unified return multiset.

## 2. C10 sealed returns and double pushes

**All 70,500 EX_IV_SEAL_BREAKER witnesses replayed successfully**, including both pre-seal routes, capture sequences, exact raw endpoints and clearing cycles.

| Boundary category | Verified count |
|---|---:|
| White double pushes | 5,060,070,182 |
| Black double pushes | 5,060,048,966 |
| Effective EP | 0 |
| Ordinary merges | 1,168,669,028 |
| Fast | 1,168,659,692 |
| Cycles | 77,632 |
| Delay | 1,424 |
| A+ | 780 |
| Leaks | 0 |

The independent combinatorial recount reproduced the double-push and ordinary-merge totals across all 16,875 skeletons.

\[
1,168,669,028+70,500
=1,168,739,528
=1,168,659,692+77,632+1,424+780.
\]

I also replayed 31,500 double-push samples, all 9,336 explicit ordinary boundary records and the specified A+ predecessors. The 780 A+ landings admit 20,278 immediate legal replies.

Local and synchronized Pod B summaries agree after accounting for timing and chess-version differences.

**Prose correction:** C10’s byte-for-byte claim requires qualification. The supplied A+ reference matches A3 bytewise. Comparing `raw.tsv` requires column alignment and reflection of 392 flag-one rows. After normalization, the tuple symmetric difference is zero.

The billion-scale fast class was reconciled arithmetically and combinatorially, without individual Python replay.

## 3. C11 exterior closure

All eight unified-run misses have legal dual-starter histories. Their physical IDs are:

`10383, 10404, 11031, 11052, 13181, 13190, 16556, 16565`

All eight are nonmating landings. The additional frame 9910 `e5f7` control is checkmate. The nine C11 pairs work from both pure and standard starts with the required reflection.

I reconciled all 33,750 C11 census cells against the closed physical ledger.

| Metric | Reconciled |
|---|---:|
| Checked parents | 215,664,500 |
| Checking exits | 790,590,275 |
| Mating exit edges | 26,467,750 |
| Mate examples replayed | 12,750 |
| Remaining repairs | 0 |

The local and unified runs differ in seed attribution across 278 frames. Every difference is exactly offset by propagated coverage.

C11’s reported exhaustive BFS and propagation remain computational dependencies. I did not independently rerun either billion-state traversal. The historical S4 inventory of 123,921 roots also remains without an occurrence-level identity reconciliation in this audit.

## 4. C5 Kk and Qq castling exits

The census arithmetic reconciles exactly.

| Kk component | Exits |
|---|---:|
| Direct post table | 1,029,367,184 |
| Core residual | 61,508 |
| Exterior | 881,659 |
| **Total** | **1,030,310,351** |

All 20 Qq events matched S3.

I independently checked all 32 Kk seed games, 608,029 stems and 943,167 joins using shared-prefix composition. The exterior event set matched A1’s class-tagged binary records exactly.

The repair queues decrease through 104,989, 16,122, 3,074, 268 and zero.

**Turn 1 castling concern resolved for the explicit games.**

| Replay finding | Count |
|---|---:|
| Kk composed histories | 1,886,334 |
| Kk histories castling earlier | 1,886,334 |
| Kk histories castling on final ply | 0 |
| Qq histories | 40 |
| Total histories | 1,886,374 |
| Composed plies | 111,711,699 |

Earlier castling establishes paired reachability of the exact child. Parent membership in the one-starter source set still requires separate evidence.

I also verified the structural integrity of all 15,488 `post.bin` frame headers and 5,644,692 ordered gaps.

**Residual dependency:** The direct billion-event forest and inherited negative reachability classifications were not independently rebuilt. Zero open events is supported for the explicit repair set. The complete C5 conclusion remains conditional on those additional inputs.

## 5. C12 hostile mating-board hunter

All nine witness ledgers were checked using dual-starter replay and reflected Black-start histories.

| Metric | Verified |
|---|---:|
| Total witness pairs | 53,986 |
| Mating rows | 50,533 |
| Distinct mating placement-turn keys | 45,025 |
| S2 castle landings | 3,438 |
| EP discrepancies at paired endpoints | 0 |
| Mating endpoints with retained rights | 0 |

The reverse-frontier ledgers cover the same 45,025 keys and sum to 10,020,284 reported arcs. All 24 single-arc mating keys have positive pairing witnesses.

C12 supplies substantial finite positive evidence. Its unrestricted search conclusion remains open.

## 6. C13 Lean lock

All 21 source hashes and the report hash match the previous isolated Lake rebuild. I re-elaborated the master using Lean 4.37.1 through stdin and reproduced all 70 signatures and 70 axiom queries.

The master depends only on `propext` and `Quot.sound`.

No `sorryAx`, `Lean.ofReduceBool`, `Lean.trustCompiler` or custom axiom appeared.

| Hypothesis | Audit finding |
|---|---|
| `HA_exit` | Empty-rights White-start interior prefixes, followed by every legal first exit. The target requires exact paired zero-rights reachability from full-rights starts. Pure pairing suffices through `pure_exits_suffice`. |
| `HB1` | Requires nonmate and paired exact remaining-rights children for Kk, Qq, Kq and Qk sources in U. |
| `HB2` | Requires singleton-rights `U_nc`, unrestricted opposite-starter exclusion, nonmate and paired zero-rights children. |
| `LegalMoveStep` | Contains no 75-move or fivefold stopping rule. |
| `effectiveEp?` | Requires a legally available EP capture. |

**Gate-2 distinction remains material.** Lean uses legal EP, while the original C15 contract also audits pseudo-legal EP. These conventions can differ on pinned captures. No effective-field conflict was found at the audited C7, C10 and C12 joins.

At the Turn 2 snapshot only the standalone master was present. The integrated Turn 3 check above supersedes this location finding.

## 7. C14 automatic draws

C14’s conditional scope is supported by the inspected evidence.

- All 5,762 A05 histories reproduced the audited clock, repetition and loop-erasure fields.
- Thirty histories encounter fivefold repetition, including 13 intended mating histories.
- Maximum halfmove clock decreases from 92 to 60 after erasure.
- All 6,876 C04 histories matched, with maximum clock 64, maximum repetition two and maximum erased terminal clock 14.
- Replayed 35 stress histories, 704 Ra2 mates and 3,072 forced joins.

The 135-quiet-ply allowance, or 136 through mate, follows under C14’s stated conditions.

I found no Gate-2 drift into C13’s unclocked transition model. The unrestricted automatic-draw pairing claim remains open.

## Gate disposition

| Gate | Interim disposition |
|---|---|
| 1 — Premises | Interior characterization, source classification and compressed propagation dependencies remain explicit. |
| 2 — Exhaustiveness and implementation | Physical frame reconciliation exact. Remaining dependencies include the direct Kk forest and complete castling-source coverage. |
| 3 — Hostile replay | All reported finite witness checks succeeded. Turn 1 recorded 45/45 tests. Turn 2 completed 43 tests, with two filesystem-blocked fixtures passing equivalent in-memory checks. |
| 4 — Formal scope | Lean signatures and axioms reproduced. The computational hypotheses and all-complete trigger remain outstanding. |

---

# Historical Turn 1 foundation audit

**Hold closure.** I reconciled the frame counts by selecting literal IDs 0–4218 from C07’s separate full run and retaining C08–C10. This produces zero ID gaps or overlaps and both exact A3 totals. The original four-shard selection has a material Black-turn coverage defect. Neither count reconciliation nor the finite replays establish the universal pairing hypotheses.

All file references below use the 26 December 2026 local snapshot. The [C15 directory](../../tracks/closure/c15_independent_cleanroom_verifier/) contains the verifier, adapters, logs and [reproduction instructions](../../tracks/closure/c15_independent_cleanroom_verifier/README.md). Other tracks were active during inspection. Results attach to the recorded file versions.

## Reconciled selection · C07 full first band plus C08–C10

The [selected ledger](../../tracks/closure/c15_independent_cleanroom_verifier/literal_partition.tsv) and [run log](../../tracks/closure/c15_independent_cleanroom_verifier/literal.log) use the first 4,219 **literal** rows by ID from C07’s separate frames_full.tsv. The remaining three tables are unchanged. This selects 11,181,695,666 exits in the first band. Both turn domains cover 0–16,874 exactly once. All 16,875 rows agree with the A3 frame counters and have zero reported open edges. Totals are **28,061,184,465 White-start and 56,122,368,930 by reflection**.

C07's full seed list uses normalized IDs. For starter 1 I inverted the first shard's recorded mirror map to select the corresponding literal first band. All per-frame seed counts reconciled. The selected seed inventory has 470,392 distinct (starter, source, move, destination) records. Rerun with [reconcile_full.py](../../tracks/closure/c15_independent_cleanroom_verifier/reconcile_full.py). This is a C15 selection and does not modify any producer table.

C07’s full run by itself reports eight open edges. None belongs to the selected band. I checked the legal edge and matched an exact seed and a legal suffix for each, four from C09 and four from C10. For example, normalized 10405 corresponds to physical 13190. This check establishes legality from the stated bases. It leaves independent verification of those bases, propagation, first-exit semantics and the other seed histories outstanding. There are zero unaccounted frame IDs in this selection. No claim of zero unverified mathematical obligations is made.

## Original shard selection · C07–C10

The [snapshot log](../../tracks/closure/c15_independent_cleanroom_verifier/shard_snapshot.log) pins the eight frame and seed files by SHA-256 and records both turn owners for every ID. The [reconciliation TSV](../../tracks/closure/c15_independent_cleanroom_verifier/black_turn_reconciliation.tsv) isolates every missing or repeated Black-turn ID, its A3 exit count and observed owners.

| Track | Primary IDs | Rows | Reported exits | A3 exits for literal range | Seed rows |
|---|---|---:|---:|---:|---:|
| C07 | 0–4218 | 4,219 | 11,177,650,643 | 11,181,695,666 | 145,179 |
| C08 | 4219–8437 | 4,219 | 9,400,007,718 | 9,400,007,718 | 132,226 |
| C09 | 8438–12656 | 4,219 | 7,447,555,230 | 7,447,555,230 | 144,166 |
| C10 | 12657–16874 | 4,218 | 31,925,851 | 31,925,851 | 46,063 |
| **Sum** | | **16,875** | **28,057,139,442** | **28,061,184,465** | **467,634** |

All four report zero open rows. The computed double is 56,114,278,884, short of 56,122,368,930 by 8,090,046. The White-start shortfall of 4,045,023 is the **net** effect of 3,364,351,328 missing Black-turn exits offset by 3,360,306,305 repeated exits. A count-only top-up would leave the defect intact.

C07’s 17-column `frames_shard1.tsv` uses `id` for WTM and `mirror_id` for BTM. Its WTM/BTM, exit and double-push columns match A3 under those respective IDs. C08–C10 use 16 columns with the literal ID for both. Each table satisfies split + prepay + flood + seeds + open = exitW + exitB. C07 merge and return counters are not literal-ID subtotals. The master compares those globally in a mixed-format partition and requires literal per-row equality on standard rows.

| Pair | Repeated BTM IDs | Exact shared seed edges |
|---|---:|---:|
| C07/C08 | 1,375 | 31,412 |
| C07/C09 | 628 | 11,491 |
| C07/C10 | 1,158 | 5,164 |
| Each other pair | 0 | 0 |

The independent intersection used starter bit, complete source, UCI and complete destination. All 48,067 matches have bit 1. In every match the C07 mirror ID equals the other shard's primary ID. For example, C07 row ID 1032 and C08 ID 8172 both supply `b2b3` from `1Nb1kb1r/rpppppp1/p1n4p/8/8/8/PPPPPPPP/NRB1KBRn w - -`. One example per nonempty intersection was legally replayed. All seed identities and per-frame row counts were compared. This does not entail full suffix replay.

**Rule for a reproducible repair.** Assign both endpoint turns by literal A3 ID across all shards, or use a single verified global mirror permutation. Retain occurrence-level evidence. For this snapshot the missing BTM obligations begin at IDs 360–369. Recheck all affected exits and remove repeated coverage from the union. Reconcile both per-turn domains, exact totals, raw counters, suffix bases, propagation and all remaining open roots before crediting closure.

## Gates

| Gate | Preliminary finding |
|---|---|
| 1 · Premises and state model | Hold. The requested pseudo-legal EP convention differs from Lean and historical legal EP. Full-rights and pure no-rights starts require explicit separation. A legal position or a reverse move alone cannot establish starter reachability. |
| 2 · Exhaustiveness and implementation | The reconciled selection fixes frame accounting. Blocked by incomplete historical frontiers, missing S4 occurrence inventory and outstanding proof of castling and compressed propagation coverage. |
| 3 · Hostile checks and replay | 45/45 tests succeeded. All injected defects were rejected. The finite replays below establish only the indicated histories and local edges. |
| 4 · Formal statement and scope | C13 standalone signatures and axioms reproduced. The hypotheses, designated project integration, complete C01–C14 evidence and trigger remain outstanding. No full-chess zero-rights, pure boundary, raw EP, board-plus-turn or clock-aware parity conclusion follows here. |

## Verifier and tests

Built locally from scratch with the workspace `.venv/bin/python`, Python standard library and chess 2.0.0. No producer helper code, chess solvers or verification scripts were imported or run. Lean theorem sources were treated as audit inputs. [Evidence inventory](../../tracks/closure/c15_independent_cleanroom_verifier/evidence.json) records size and SHA-256 for 586 foundation files including the six reports. Hashing establishes identity. The semantic checks below concern the named data and claims. I did not reproduce the billion-state saturations, retrograde exclusions or every historical experiment.

The [master](../../tracks/closure/c15_independent_cleanroom_verifier/verify_closure_master.py) starts both histories from the orthodox array, full rights and no EP, changing only the starting turn. It rejects null moves, illegal or noncanonical UCI, invalid boards, missing fields, wrong rights, wrong endpoints and false mates. It replays a second board for each line, reflecting squares by XOR 56 and preserving promotion kind. It checks placement, colors, turn, rights, raw EP and both EP predicates at each ply. Two independent histories must reach the same key. Reflecting one history generally reaches a different key. No clock or repetition stop is imposed.

The working key is placement, turn, exact rights and pseudo-legal EP. Clocks are excluded. The legal and raw variants are separately available for historical checks. Lean's [Rules.lean](../../lean-checkmate/Checkmate/Chess/Rules.lean#L442) uses `hasLegalEpCapture`. In A3 games 487 and 488 both starters retain c6 and f6 respectively under pseudo-legal semantics. Legal EP erases both. These are concrete counterexamples to treating the two definitions as identical. Both endpoints remain paired in those examples. Any projection erasing rights or EP requires its own argument.

Strict manifest mode checks pinned inventories and file counts, exact frame arithmetic, consecutive graph and proof occurrences, A/B1/B2 counts, full dual histories, exact source edges, all S2/S3 anchors, the 123,921-row S4 inventory and explicit full boundary evidence. It rejects incomplete streams and unknown proof fields. Completeness of the supplied castling universe, the meaning of branch classifications and any compressed flood or negative proof still require independent justification. No assumption, summary, duplicate endpoint, sample or bounded miss is credited as a proof. The explicit boundary checker is linear in supplied plies and has not been run on 28 billion exits. New native formats require checked adapters. Discovery is an inventory and missing-input diagnostic.

[Tests](../../tracks/closure/c15_independent_cleanroom_verifier/test_verify_closure_master.py) and [results](../../tracks/closure/c15_independent_cleanroom_verifier/tests.log) cover illegal/null plies, pinned and phantom EP, dropped fields, wrong starts and rights, missing or corrupted dual/tau witnesses, promotion, mate, duplicate and missing frames, reflected overlap, offsetting per-frame drift, both one-off totals, missing roots, wrong parents, incomplete streams, sampling, assumption fields, branch errors, checkpoint omissions, malformed records and signature/prose drift. Local Lean accepted a clean synthetic theorem and exposed a custom axiom in a dependent theorem. The axiom parser permits only propext, Classical.choice and Quot.sound. It rejects sorryAx, Lean.ofReduceBool, Lean.trustCompiler and unknown axioms.

### C13 standalone theorem and prose lock

The requested `lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean` was absent. The [C13 report](c13_lean_board_only_master.md) instead identifies a standalone project. I used [an independent probe](../../tracks/closure/c15_independent_cleanroom_verifier/c13_probe.py) to run the installed Lake and Lean 4.37.1 against that theorem package as read-only inputs. I rebuilt 21 modules in a disposable C15 directory, taking existing dependencies from lean-checkmate and checking their identity against the standalone copies. I used no producer build caches or audit scripts. [Lean output and hashes](../../tracks/closure/c15_independent_cleanroom_verifier/lean.log) show all 70 printed signatures matching the reported block verbatim at width 110. All 70 axiom reports match and use subsets of `propext` and `Quot.sound`. Both occur for `Checkmate.Chess.C13.board_only_master`. No forbidden dependency was observed in these declarations.

The prose correctly describes a conditional result. The signature consumes HA_exit, HB1 and HB2. Its four conjuncts are projected mate reflection, equality of W and B for every piece/pawn count, projected R parity equal to full-graph U0leg parity, and equality of U and U_nc for each singleton. The one-bit equality is included alongside the three headline consequences. The endpoint projection forgets rights and EP. Exact pairing earlier in the proof uses legal EP. The theorem supplies neither the numerical census nor equality of the pure and full zero-rights counts.

HA_exit needs the entire in-cage prefix and the first outside step from the pure start, with an exact paired destination. HB1 needs mate exclusion in each two-bit U and pairing at the retained opposing right. HB2 needs mate exclusion and pairing for singleton U_nc with a no-prior-castle positive history. Opposite-starter exclusion still ranges over all histories. A table of castle edges alone cannot certify the absence of mates among noncastling sources. The current [discovery snapshot](../../tracks/closure/c15_independent_cleanroom_verifier/discovery.json) and strict missing-manifest check return nonzero as intended.

## Foundation records

### A1 · Kk

The [binary scan](../../tracks/closure/c15_independent_cleanroom_verifier/kk_scan.txt) decoded all 3,361,114 restored 40-byte records using three piece planes, color with turn at e1 and a class word with low EP byte. It reconciled class/depth/turn counts, checked preview membership by key, then checked 116 additions for disjointness. All 3,361,230 keys were unique and valid, with zero unpaired checkmates and zero EP. The complete exterior yielded 440,913 White and 440,746 Black castles. S3's 943,167 events equal 881,659 exterior castles plus the preceding 61,508 residuals. Do not use the event count as the exterior count.

I summed 136,336 continuation frames and reconciled V4, H4/H5 and raw core rows. Core 3,120,095,216 plus exterior 3,361,230 gives 3,123,456,446, split 1,561,730,679 / 1,561,725,767. The old Run 4 checkpoint has 580 occurrences mapping to the 116 added positions. Regeneration found 232 distinct same-mask children. The 580 continuation game rows cover 348 White and 232 Black destinations, including both starters for every child. Three core games, 100 further games and 425 walks also replayed. Use final_total.tsv and close_open_status.tsv. The old result.json is a checkpoint. Original frames.tsv is missing. Exact raw clan parity remains outside this check.

### A2 · Qq

All census row sums and parity fields reconcile. Subtract 960 paired core keys from the uncorrected core rows. Core 698,406,900 plus exterior 31,742 gives 698,438,642, split 349,219,846 / 349,218,796. The raw differential is 3,244,987,314, producing 3,943,425,956. I checked all 31,742 distinct exterior parent moves, the 24 class/depth strata, 1,120 active EP states and zero unpaired mates. Legal castle generation produced precisely S3's 10 e1c1 and 10 e8c8 edges, including destinations. The 132 replay and six dual-witness rows use reduced rights. I supplied and replayed an independent eight-ply Qq stripping prefix from each applicable full start.

### A3 · No-rights baseline

All 16,875 unsorted IDs occur once. I summed every row, checked seal groups against census.log and compared the S4 reference byte-for-byte. The 2,327,464,500 candidates yield recorded interior totals of 1,039,588,159 WTM and 1,039,585,286 BTM. The directed exit columns sum to 14,030,626,907 and 14,030,557,558. This gives 28,061,184,465 White-start occurrences and 56,122,368,930 by reflection. The 10,120,119,148 doubles, 70,500 seal returns, 930 GoE keys and 780 A+ rows reconcile. Zero raw residual is specific to the raw boundary accounting.

Both alternatives to E4360 replayed from the later repair record. The 119 cases reconcile to 94 dual legal, 13 dual raw-none and 12 known A+. All 810 archived successful game pairs and 780 A+ pairs replayed, including seven mate endpoints and 20,278 immediate A+ replies with equal raw successors. The original 84 exit and ten game failures match S4's 94 case IDs. These observations do not establish the exterior theorem.

### S2 and S3 · Castling

S2 core strata match the reference. K has 2,550,596,723 and k has 2,550,597,596, totaling 5,101,194,319 with zero reported mates. The reported eligible counts are 410,680,485 and 410,681,658. I replayed 68 games covering 32 mask/starter combinations, 18 local certificates split 6/6/6 wait/knight/retro, and all 3,438 legal normalized castles. Column one is starter bit 0 or 1, with 1,718 and 1,720 occurrences. S2 stops at fringe 4, 3,445,658,892 products and 239,298,290 single keys. Empty output files cannot establish exterior closure.

S3 checkpoint and output summary/open files match byte-for-byte. The mixed core totals are 1,476,759,396 and 1,476,759,352. The bounds are 1,477,078,208 and 1,477,078,030. All 33 checkpoint nodes are valid, 16 with mask bit 1 and 17 with bit 2. They are node obligations distinct from the 20 Qq castle edges. I verified the A1/A2 handoff copies, 769 walks and 1,301 complete sample paths. Line 1,302 in castle_paths.tsv is truncated to five fields. Empty residual.tsv and seeds.tsv cannot override these findings.

Two later adapters ran during this audit. [C04](../../tracks/closure/c15_independent_cleanroom_verifier/c04.log) matched every original S2 occurrence and direct pre-castle source, replaying both starters for 3,438 distinct children over 456,118 plies plus reflections. [C05](../../tracks/closure/c15_independent_cleanroom_verifier/c05.log) matched all 20 S3 Qq rows and their complete dual histories, plus 32 Kk game rows and four example destination pairs. Kk examples may castle earlier in the game. A paired destination does not establish the displayed parent history. These replays leave the full castling graph, including all 33 mixed checkpoint dispositions, for the completion audit.

### S4 and C08 · Boundary evidence

S4 run.log records a kill after progress 567. The compiler warns of subscript 64 against a 64-element array. The local open.tsv, seeds.tsv and frames.tsv are absent. returns.tsv, status.json and verified.json are zero bytes. The move summary sums to 123,921 occurrences, comprising 63,663 f2g3, 60,172 c2b3, 62 c6b8 and 24 f6g8. Unique roots and their identities cannot be recovered from these totals. C11 subsequently supplied a separate 729-frame slice. The [C11 inventory check](../../tracks/closure/c15_independent_cleanroom_verifier/c11.log) matched all 1,458 turn rows against A3 and compared two differently ordered inventories as multisets. I verified 178,268 legal edges with distinct, nonmate targets, split 89,100 / 89,100 / 44 / 24 in the move order above. Those checks do not independently pair them or recover the identities of S4's 123,921 occurrences.

I replayed 84 pure and ten full game pairs and 16 prepayment prefixes. All 18 complete nine-column examples passed their parent and suffix checks. The interrupted nineteenth row has seven fields and was rejected. The actual complete tag set includes 5, 7 and 9 beyond the S4 report's list. A suffix from an arbitrary base still needs a reachability proof.

The [later C08 check](../../tracks/closure/c15_independent_cleanroom_verifier/c08.log) covers all 4,219 frame rows and 132,226 seed schemas/counts. It legally replayed 14,277 return edges, 1,101 pawn-takes-knight and 4,515 knight-takes-rook rule segments, and 30 example rows. Full C08 seed suffixes have not all been replayed. The [earlier audit log](../../tracks/closure/c15_independent_cleanroom_verifier/audit.log) includes a separate 32-frame C08 trial with 985 replayed seed segments. The two snapshots must not be combined.

**Disposition remains preliminary.** Recheck pinned final artifacts, the repaired frame partition, all castling branches and mixed-node dispositions, the exact S4 occurrence correspondence, compressed evidence and the Lean-to-prose scope at the completion trigger.
