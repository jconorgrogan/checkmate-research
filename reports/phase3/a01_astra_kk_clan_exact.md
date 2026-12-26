# A01 · Exact enumeration of Buchanan’s symmetric Kk clan

**Phase 3 | Castling mask 5 | Clockless legal chess | Runs 4 and 5**

## 1. Result and scope

**[T[int]] The Kk clan contains 3,123,456,446 White-start-only states. Both turn counts are odd. Their sum is even, and the White-start reachable set in this clan has parity 0.** The exhaustive search left **zero unresolved states**. No Kk vampire is checkmate.

| Disjoint contributions and subtotals | White to move | Black to move | Total | Total mod 2 |
|---|---:|---:|---:|---:|
| V4, Regime I | 1,557,713,536 | 1,557,709,040 | 3,115,422,576 | 0 |
| H4/H5 increment | 2,336,336 | 2,336,304 | 4,672,640 | 0 |
| **Repaired core** | **1,560,049,872** | **1,560,045,344** | **3,120,095,216** | **0** |
| **Exterior** | **1,680,807** | **1,680,423** | **3,361,230** | **0** |
| **All Kk vampires** | **1,561,730,679** | **1,561,725,767** | **3,123,456,446** | **0** |

[C] The controlling records are [final_total.tsv](../../tracks/phase3/a01_kk_clan/out/final_total.tsv) and [close_open_status.tsv](../../tracks/phase3/a01_kk_clan/out/close_open_status.tsv). The earlier `summary.tsv`, `status.tsv` and `result.json` preserve Run 4’s incomplete checkpoint. Its `closed=false` and 580 outstanding edge occurrences are correct for that checkpoint. Run 5 discharged them separately.

**Evidence convention.** [T] denotes a mathematical deduction. [C] denotes a computed observation or replay. [T[int]] denotes a conclusion depending on the internal exhaustive computation and its implementation. [O] denotes a question left open. The result is unconditional with respect to earlier universal-tree conjectures. Independent clean-room replication of the computational proof remains desirable.

### Definitions and parity

[T] Let $R_W$ and $R_B$ be reachability from the ordinary initial array with all rights and respectively White or Black to start. Restrict endpoints to `Kk`, with WK and BK set and WQ and BQ clear. The key is piece placement, side to move, exact rights and the en passant square only when a legal EP capture exists. This is $V_{\rm leg}$, called legal-EP $V_{\rm FEN}$ here. The graph permits orthodox legal moves without clocks, repetition history or automatic draw stopping rules. WTM and BTM describe the endpoint turn. The starter is a separate variable.

[T] Define $U=(R_W\setminus R_B)_{Kk}$ and $P=(R_W\cap R_B)_{Kk}$. Rank reflection with colour exchange **and turn reversal** maps the starters into each other, reflects EP, and preserves mask 5. This involution $\tau$ is free on the symmetric legal domain $L_{Kk}$ and on $P$, since no turn equals its opposite. Thus

$$
|R(s_0)|_{Kk}=|P|+|U|\equiv |U|\equiv 0\pmod 2.
$$

[T] Every member of $U$ reflects into $R_B\setminus R_W$. There are zero internal $\tau$ pairs in $U$. The paired states whose parity cancels belong to $P$. A White-start game to the reflection of a proposed vampire would disprove its membership. The count gives no exact cardinality for $P$ or $R_W$.

### EP and history conventions

* **[T[int]] Effective EP and erased EP give the same vampire count.** All core histories retain all pawns, with no opposing pawn in position for EP after a core double push. Run 4 recorded `activeEP=0` and no data rows in `twins.tsv`. Run 5 recorded `newEP=0`, with the checked roots having no adjacent opposing pawns on the necessary rank. Thus no vampire has a reachable EP sibling that supplies the other starter. Projection cannot create a White-only key without a White-only preimage. It neither merges nor destroys any counted vampire. The reachable parity also transfers by the same involution. This is equality of the vampire censuses under projection, not an identification of the entire state graphs.
* **[C] V8 raw EP** retains every skipped square. The verified core raw double-push contributions in `core.tsv` are `raw_V4` = 7,303,509,928 WTM + 7,303,528,608 BTM = **14,607,038,536**, and `raw_H4_H5` = 11,819,920 + 11,819,888 = **23,639,808**. These count raw nonempty fields generated from the respective core sources.
* **[O] Exact raw-EP clan total.** Run 4 withheld `rawAudit` while 580 occurrences were unresolved. Run 5 did not repeat it. Empty-field arrivals still require separate accounting. **[O]** The 75-move and repetition-aware $V_{\rm full}$ model lies outside this proof.

## 2. Why the search covers the whole clan

### 2.1 Exact reduction of incoming rights

[T] From the full-rights White start play

```text
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8
```

The array and turn return to their initial values, EP is empty and precisely Kk remains. The reflected eight plies give the Black-start version. Conversely, rights only decrease. Any history ending at 5 stays in masks 15, 7, 13 or 5. Both kings and the original h-rooks must remain home throughout, and neither side can castle. Erasing Q and q from every intermediate node preserves every move and check in that history. Prefixing the eight plies realizes any reduced history from its full-rights start. This proves equality of both endpoint reach sets with the fixed-mask searches. The prefix changes clocks and repetition history, explaining the clockless restriction.

[T] This handles a rook returning to a1 or a8, a restored rook on uncapture, and even a single move deleting both queenside rights. Project the entire path, including any unknown higher-clan component. A projected paired ancestor pairs the suffix. Otherwise the projected path to a vampire remains White-only throughout. No classification of the higher clans is required.

### 2.2 Repaired core and its invariant

[T] Fix b, c, d, e and g home pawns for each colour. In White-relative coordinates the other endpoint lists are `a2 a3 b3 c4`, `f2 f3 e3 g3 d4 h4` and `h2 h3 g3 f4`. Apply distinct occupancy, at most two diagonal steps per side, the rook restrictions below and reflection for Black. An intact home pawn has never moved. Rank advancement and the distinct origins force the diagonal routes. The missing V4 paths are `f2–g3–h4` and `f7–g6–h5`, the two-capture endpoints {H4,2} and {H5,2}. Their union is counted once by the endpoint bitboards, even when both occur. V4 excludes both.

[T] All sixteen pawns survive. Hence no promotion, pawn loss or EP capture can precede such an endpoint. The c-bishops stay boxed, as do the queens and f-bishops until possible capture. Pawn victims on these routes are knights. The surviving knight multiplicities and original rooks exhaust the remaining material budget, leaving only home queen and f-bishop losses to knights. The a-rook can use a1 and b1, also a2 after a3. After axb3 the permitted seal requires Rb1 and a knight on a1. The knight must have entered before b3 and c2 both became blocked. A c4 endpoint with both enemy knights spent cannot supply the required seal in this reduced core. The reflected restrictions apply on the other wing. These constraints force every reachable prefix of a core endpoint to remain in the core.

[T] Quiet knight and allowed rook steps toggle square colour. Pawn rank advances count the pawn plies modulo two because these core histories have no double pushes. Include the colours of captured knights at their forced pawn landing squares. Consecutive diagonal captures have equal square colour and cancel. In `Core::expected` the turn, surviving knight colours, rook offsets and pawn corrections therefore allow at most one starter. This is a ceiling. Existence requires an actual reached predecessor.

[T[int]] The core pass enumerates the two sides’ unordered knight placements and rook squares, rejects overlaps and tests checking geometry. Irreversible entries come from earlier capture and pawn-advance layers. Quiet predecessor propagation repeats to a fixed point. The two initial turns seed separate bits. Missing bits are exact inside the core. Run 4 covered 30,976 core frames and 4,377,646,960 products. Run 5 rebuilt the same two core subtotals.

[T] The four named V5 meeting families require a missing or displaced a-pawn on a side with no knight available to seal its corner, forcing a queenside right. [C] `v5_check.py` enumerated 128 layouts and zero eligible cases. [T] V7 Fam1 needs the meeting. The named non-EP Fam2–6 generators retain both rights of one side, impossible at mask 5. See the generator guards in `tracks/phase2/p2_05/p2_05_v7_by_cr.cpp` and the [P2-05 taxonomy](../phase2/p2_05_16_clan_taxonomy_and_parities.md). This exclusion is limited to those named families.

### 2.3 First exits, reverse search and closure

[T] A core move retaining both kingside rights can use only a pawn, knight or mobile a-rook. Quiet knight and rook moves stay inside. Knight captures of home queens or f-bishops also stay inside. Cover every pawn advance and capture of a knight, every knight loss, and every knight capture of a pawn, c-bishop or a-rook. No pawn of the opposite colour can be captured by a core pawn here. The most advanced possible files on both sides are d, f and h, with no adjacent opposing endpoints on those ranks. A double push from the core offers no legal EP reply. A checked side must still answer the check.

[T[int]] `build` generates a superset of the corresponding signatures. `coverTemplates` removes optional blockers while retaining mandatory seals and checks target coverage for every source signature. The target-side pass enumerates actual placements and incoming core edges, with occupancy, turn and check tests. A positive starter bit requires an arrival, a legal quiet path or a constructive walk. Slider triangles, longer excursions and bridges transfer only demonstrated reachability. A missing exterior bit alone proves nothing. Distinct reflected frames exchange both turn and starter bits.

| Run 4 census [C] | Exact count |
|---|---:|
| Universal source templates | 30,976 |
| Push / pawn-capture geometries | 758,784 / 416,768 |
| Knight destinations / rook captures | 6,188,800 / 76,032 |
| Exterior frames / products | 665,844 / 91,050,362,852 |
| Single-starter keys | 5,252,260 |
| Direct / indirect keys | 2,509,172 / 2,743,088 |
| Direct certified / unresolved | 1,633,476 / 0 |
| Subsequent rights-preserving forward edges | 63,619,144 |

[T[int]] For each residual White arrival, `reverseEdges` undoes ordinary moves, captures with each possible restored nonking type, promotions and EP. An EP capture is coupled to the immediately preceding double push. Forward replay checks the endpoint, including its required EP mode. A checking knight must have arrived on the last move. Two simultaneous checking knights cannot both have arrived. General retrograde search stops at exact core membership or established reachability facts. An exhaustive reverse search lacking the Black bit excludes Black at every unrestricted visited node, since a Black history there would extend to the query. Cache equality uses the complete diagram and turn. Constrained roots cannot write unrestricted exclusions. A timeout creates no exclusion.

[T] The material tests are necessary conditions. Assign surviving pawns distinct origins within their rank budgets. Charge absolute file displacement and distinct deaths of confined officers that could not be pawn victims. Account for promotions by officer type and bishop square colour. An opposing pawn present on a file today need not always have blocked it. A same-origin survivor that left and returned costs at least two captures. The solver allows such detours when the budget permits. Run 5’s additional test is detailed below.

[T] **Completeness lemma.** $P$ is forward-closed because the same legal suffix works from either starter. Every White path to a vampire therefore consists entirely of vampires. It starts in the repaired core. Its first exit must be among the exhaustively covered targets. Breadth-first expansion of every certified exterior key through every legal mask-5 move either reaches a counted state, proves pairing, or records an unresolved key. If an omitted vampire existed, the first unaccounted vertex on its path would contradict this trichotomy once the unresolved set is empty. This also rules out an isolated extra reachable component. No depth bound is needed.

[T[int]] This directly addresses [A3’s audit](a03_astra_hostile_audit_cr0_odd_parity.md). The separate sample of 26,944 boards and 459,080 projected edges is a regression check. The universal template check and exhaustive target pass carry the boundary proof. There is no P1 universal-tree premise, P2-03 sampled completeness or castling corridor, or V6 section 4.4 same-turn reflection. Check, blockade and pins must pass the actual move tests.
## 3. Closing the Run 4 boundary

[C] Run 4 certified 1,680,747 WTM and 1,680,367 BTM exterior states, 3,361,114 in all. Including the core its lower bound was 1,561,730,619 + 1,561,725,711 = 3,123,456,330. The 580 rows of `open.tsv` were five arrivals at each of 116 distinct depth-two keys. No direct exit remained unresolved.

[T] Let $D$ be the core plus that certified ledger. By the completeness lemma the first vertex outside $D$ on any missing vampire path must belong to those 116 keys. It suffices to classify that set and exhaust its new White-only descendants. Repeating the exterior saturation is unnecessary.

[T] In the normalized knight-restoration branch of `Nxf3+`, restoring a second White knight leaves the f-pawn missing. The opposing c-pawn has captured on b6. After reserving boxed deaths the missing pawn cannot reach the b-file. A promoted replacement could invalidate a simple file argument, so the test also bounds all possible seventh-rank files. With at most one spare capture these are contained in e, f and g. The e7 and g7 pawns never moved. A white pawn on f7 would check the immobile e8 king and must be captured immediately. Such a pawn cannot promote. In general the test applies with one unused origin, expands its possible files by the spare capture budget and requires all resulting seventh-rank files to be barred. When the opposing spare budget is zero, surviving opposing pawn paths are monotone. Unless a mandatory capture lands within the missing pawn’s range, there is no victim assignment. EP also removes its victim on the landing file. The reflected proof applies to `Nxf6+`.

[C] All 116 restoration controls passed. Positive controls include a knight victim on b6, a pawn changing files before death, a same-file pawn victim and a legal promotion. Run 5 validated every Run 4 binary key and class/depth/turn subtotal, required empty EP tags and used that ledger for deduplication and White witness reconstruction. It imported no unrestricted negative cache facts.

[T[int]] All 116 roots were White-only. Their 232 legal Kk children were distinct and all 232 paired. In normalized coordinates the alternative route ends with `f2f3` after `c7b6`. Reverse the latter to restore a knight on b6, walk it back via d5 and f4 to e2 or g2, undo the knight exchange and restore the pawn. The other knight shuttles. The shortcut requires a Black-start core bit and a full legal forward replay. No depth-three addition followed. The continuation tested 348 keys, added 60 WTM and 56 BTM, and ended with **open = 0**.

## 4. Complete disjoint census

[T[int]] The following table merges `summary.tsv` with `close_open_summary.tsv`. The core split is by pawn endpoints. Exterior keys are deduplicated by placement, turn, rights and effective EP. Depth zero means a direct exit from any reached core state. Later depths use the first breadth-first assignment. Labels record the generating exit, with the cxb3 corner pattern given Mech-E priority. They describe the enumeration and need not identify a unique historical mechanism.

| Bucket | WTM | BTM | Total | Total mod 2 |
|---|---:|---:|---:|---:|
| V4 | 1,557,713,536 | 1,557,709,040 | 3,115,422,576 | 0 |
| H4_H5 | 2,336,336 | 2,336,304 | 4,672,640 | 0 |
| L1.d0 | 4,736 | 4,736 | 9,472 | 0 |
| L3.d0 | 232 | 232 | 464 | 0 |
| L3.d1 | 836 | 836 | 1,672 | 0 |
| L3.d2 | 56 | 56 | 112 | 0 |
| Mech-E.d0 | 152,816 | 152,848 | 305,664 | 0 |
| Mech-E.d1 | 154,756 | 154,756 | 309,512 | 0 |
| Mech-E.d2 | 22,304 | 22,304 | 44,608 | 0 |
| Mech-E.d3 | 8,768 | 8,768 | 17,536 | 0 |
| Mech-E.d4 | 512 | 512 | 1,024 | 0 |
| Mech-E.d5 | 512 | 512 | 1,024 | 0 |
| X10a+.d0 | 2,560 | 2,560 | 5,120 | 0 |
| X10a+.d1 | 1,760 | 1,760 | 3,520 | 0 |
| X10b.d0 | 816 | 816 | 1,632 | 0 |
| X10b.d1 | 3,468 | 3,468 | 6,936 | 0 |
| X10c.d0 | 1,552 | 1,600 | 3,152 | 0 |
| X3a-dead.d0 | 99,760 | 99,316 | 199,076 | 0 |
| X3c-dead.d0 | 554,120 | 554,136 | 1,108,256 | 0 |
| X3c-dead.d1 | 555,471 | 555,435 | 1,110,906 | 0 |
| X3c-dead.d2 | 80,576 | 80,576 | 161,152 | 0 |
| X3c-dead.d3 | 31,984 | 31,984 | 63,968 | 0 |
| X3c-dead.d4 | 1,696 | 1,696 | 3,392 | 0 |
| X3c-dead.d5 | 1,196 | 1,196 | 2,392 | 0 |
| X6a.d0 | 320 | 320 | 640 | 0 |
| **Total** | **1,561,730,679** | **1,561,725,767** | **3,123,456,446** | **0** |

[C] Mech-E.d2 gained 48 WTM and 40 BTM, correcting 22,256 / 22,264 to 22,304 / 22,304. X3c-dead.d2 gained 12 and 16, correcting 80,564 / 80,560 to 80,576 / 80,576. Only X3c-dead.d1 has odd counts on both turns. Equality of the two depth-two rows by turn is an observed equality, not a consequence of pairing within $U$.

**[T[int]] Correction to P2-05.** Its V4 count survives. The asserted restriction to L1, L3 and depth-zero Mech-E, and the exclusion of depth at least two, fail for Kk. The H4/H5 repair adds 4,672,640 core states. The 23 exterior rows give nine families through depth five. Their totals are X3c-dead 2,450,066, Mech-E 679,368, X3a-dead 199,076, L1 9,472, X10a+ 8,640, X10b 8,568, X10c 3,152, L3 2,248 and X6a 640. No further disjoint exit bucket is needed.

[C/T] The first X3c-dead.d0 game in `games.tsv` ends at

```text
NrbqkbNr/pppppppp/8/8/8/7P/PPPPPP1P/R1BQK1nR b Kk -
```

Here the g-pawn took the last free black knight on h3. The other knight stands on g1. In the sealed regression example `1rbqkb1r/pppppppp/1N6/8/N7/5P1P/PPPPP2P/R1BQK1nR b Kk -`, f3 and h3 are both occupied and e2 remains home. The CE-5a schedule that would delay the bishop death until a knight can take it on g2 has no free black knight left after gxh3. In the recorded first game the bishop actually died on f1 before the pawn capture. Reflection gives the g8 obstruction. Failure of a proposed schedule alone cannot certify a vampire. The exhaustive predecessor test supplies the exclusion.

## 5. Rook locks, dual seals and mates

### A4

[C] The [A4](a04_astra_psi_and_vleg_checkmate_audit.md) projected mate `N1b1kb1r/rp1ppppp/pp3n1n/8/8/5PqP/PPPPP1P1/R1BQKB1R w Kk -` is paired. Append the following tails to the corresponding reduced-start prefixes in section 2.1. Both full games are in `a4.tsv`.

```text
W  b1a3 a7a6 a3c4 a8a7 c4b6 b8c6 b6a8 c6e5 g1h3 e5g4 h3f4 g4h6 f4d5 g8f6 d5b6 c7b6 f2f3 d8c7 h2h3 c7g3
B  g8f6 b1a3 f6g8 a1b1 a7a6 a3c4 a8a7 c4b6 b8c6 b6a8 c6e5 g1h3 e5g4 h3f4 g4h6 f4d5 g8f6 d5b6 c7b6 f2f3 d8c7 h2h3 c7d6 b1a1 d6g3
```

[C] The `corner` predicate requires Ra2, a white pawn on a3 and a black knight on a1, or the reflected configuration on a7. It measures occupancy. It does not by itself prohibit Rxa1. The `quiet` refinement adds a home b-pawn and has identical counts here. The disjoint final partition combines `locks.tsv` with the continuation’s 16 BTM Ra2-only, 12 WTM Ra7-only and 88 neither.

| Corner pattern | Core total | Run 4 exterior | Run 5 | Final WTM | Final BTM | Final total |
|---|---:|---:|---:|---:|---:|---:|
| Ra2 only | 31,616,544 | 210,333 | 16 | 15,581,136 | 16,245,757 | 31,826,893 |
| Ra7 only | 31,616,464 | 210,577 | 12 | 16,246,057 | 15,580,996 | 31,827,053 |
| Both | 336,896 | 500 | 0 | 168,700 | 168,696 | 337,396 |
| Neither | 3,056,525,312 | 2,939,704 | 88 | 1,529,734,786 | 1,529,730,318 | 3,059,465,104 |

[C] Two overlapping refinements of `quiet` are tracked separately. `switches` requires occupancy of f2, f3, h2 and h3, reflected for Black. Its final single-side totals are 124,256 each, with zero double. `gate` requires an own pawn on b3 and no own pawn on c2. Its final Ra2-only, Ra7-only and double totals are 169,996, 170,028 and 36. The new nonzero masks 69 and 138 contribute to gate and quiet, not switches.

### A5

[C] The [A5 dual seal](a05_astra_board_only_wb_audit.md) `Nrbqk2r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk -` occurs in the Run 4 index as **Mech-E.d0**, explicitly logged in `solve.log`. A5’s particular history continues two plies after its first exit. An alternative direct entrance gives the smaller core-relative depth. The state is a nonmate.

[T[int]] The engine tested checked core cells and every certified exterior state for ordinary chess checkmate, allowing all legal replies including those losing a right. All four pattern rows in `mate-locks.tsv` are zero for both turns and Run 5 added zero mates. **No member of $U$ is checkmate.** Reflection excludes Black-only Kk mates as well. Consequently any Kk mate reached from either starter is paired.

[T[int]] This resolves the 32 exact-Kk residual A5 mate targets by implication. In A5 section 8.3 use the Kk prefixes and the deletion and corner-entry blocks through the required-turn root. Those moves preserve both h-rooks and kings. Keep the history already on the correct turn, omit the rights-spending h-rook detour and append the recorded exact-Kk mating line. Reflect for the opposite direction. This supplies one starter for each target, which is essential because a static mate alone could lie outside both reach sets. The zero-mate theorem supplies the other. This deduction adds no individual games to A5’s original machine ledger and says nothing about its other masks.

## 6. Verification and reproducibility

[C] The supervisor reported clean final builds with assertions enabled and no compiler warnings. The earlier redeclaration error was corrected before Run 4. Both final verification scripts passed their respective checks under python-chess 2.1.0. The Run 4 verifier correctly reported a lower bound. Only the continuation verifier required zero open queries.

| Stage | Evidence and limits |
|---|---|
| Run 1 | Core counts reproduced. The interrupted exterior pass exposed missing constructive paths. All eight retained examples subsequently reached mask 3. |
| Run 2 | Full exterior saturation completed. Later regression classified all 39 X10c and two X10b fixtures White-only. |
| Run 3 | All 2,899 saved roots subsequently closed as White-only, comprising 2,212 X3c-dead, 569 X10c and 118 X10b. These are regression subsets, never additions to the census. |
| Run 4 | Python checked 621 projected plies from 27 controls, 13 budget cases, the A4 pair, three core games, 100 exterior games, the Run 2 witness games and 425 sampled walks (159 bridges, 121 excursions, 127 triangles, 18 entries). It checked uniqueness and accounting of all 3,361,114 binary records, with 3,307 stratified full board-validity checks. |
| Run 5 | The solver independently rebuilt the core, loaded the exact ledger and checked every remaining root. Python replayed four positive controls and 580 game rows covering 348 White-start histories and 232 Black-start shortcuts, with reflections. It regenerated all new Kk children, checked every new lock mask, mate and EP flag, compared binary keys, and recomputed the totals and parity. The solver logged 114.412 seconds and 524,136 KiB peak. |

[C] Python provides independent move legality, replay and accounting checks. It does not independently enumerate the entire negative reachability graph. The whole-ledger checks and the smaller validity sample serve distinct purposes.

### Artifact manifest

Paths are relative to [the A01 track](../../tracks/phase3/a01_kk_clan/). Generated files are under `out/`.

| Purpose | Files |
|---|---|
| Method and engine | `METHOD.md`, `frames.hpp`, `retro.hpp`, `coverage.hpp`, `tests.hpp`, `solve.cpp`, external project header `tracks/t20_cleanroom_qc/clean_chess.hpp` |
| Main runner and controls | `run_on_runpod.sh`, `verify.py`, `v5_check.py`, `controls.tsv`, `run2-open.tsv`, `run3-open.tsv`, `run3-nine.tsv` |
| Continuation | `close_open.cpp`, `run_close_open.sh`, `verify_close_open.py` |
| Main run records | `build.log`, `preflight.log`, `run.log`, `solve.log`, `verify.log`, earlier `solve_core.log` and `solve_full.log` |
| Counts and boundary | `core.tsv`, `frames.tsv`, `signatures.tsv`, `singles.tsv`, `pending.tsv`, `candidates.tsv`, `summary.tsv`, `status.tsv`, `result.json`, `open.tsv` |
| Main ledger and diagnostics | `leaks.tsv` (preview), `leaks.bin.gz` (complete), `classes.tsv`, `locks.tsv`, `mate-locks.tsv`, `ep.tsv`, `twins.tsv`, `raw-roots.txt`, `raw.tsv`, `raw-open.tsv` |
| Replay and controls | `games.tsv`, `core-games.tsv`, `a4.tsv`, `walks.tsv`, `boundaries.tsv`, `shadows.tsv`, `shadows-final.tsv`, `budgets.tsv`, `victims.tsv`, `regression.tsv`, `run2.tsv`, `run3.tsv` |
| Final continuation evidence | `close_open.log`, `close_open_core.tsv`, `close_open_frames.tsv`, `close_open_tests.tsv`, `close_open_checks.tsv`, `close_open_games.tsv`, `close_open_leaks.tsv`, `close_open_open.tsv`, `close_open_summary.tsv`, `close_open_status.tsv`, `final_total.tsv` |

[C] Preserve the original Run 4 checkpoint before rerunning anything. The continuation requires its matching `open.tsv`, `summary.tsv`, `classes.tsv` and `leaks.bin.gz`. The compressed ledger, original `frames.tsv` and `raw-roots.txt` were absent from the local output directory at report time. The successful ledger reads are recorded in the verification logs. Recover the original ledger from the execution archive for an exact checkpoint replay. The current main solver deduplicates open keys and includes the later pruning rule. A fresh main run can therefore produce a different checkpoint. The continuation specifically checks the historical 580 occurrences.

## 7. Epistemic audit

| Gate | Finding | Status |
|---|---|---|
| 1. Premises | Clockless projection, starter involution, core invariant and first-departure argument. No imported exterior completeness theorem. | [T] |
| 2. Statement matches implementation | Exact effective-EP and erased-EP vampire census and corresponding reachable parity. No count of the entire reachable set. | [T[int]] |
| 3. Adversarial checks | Higher rights, H4/H5 paths, pin and check legality, promotions, victim files, EP siblings, mate replies, sealed corners and all prior unresolved fixtures were addressed. Replay and numerical checks have the stated coverage. | [C] |
| 4. Forced versus posited | Exhaustion of the first-exit envelope and both forward stages leaves no open key. This is an internal computational proof subject to independent replication. | [T[int]] |
| Remaining scope | Exact V8 raw-field total, history-sensitive clocks and repetition, and conclusions for other clans remain outside the result. | [O] |

**[T[int]] Final result.** $|U_{Kk}|=3,123,456,446$ and $|R(s_0)|_{Kk}\equiv 0\pmod 2$.
