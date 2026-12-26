# C2 · Buchanan Q / q mirror pair and queenside castling exits

**26 December 2026 · Gates 1–4 PASS for fixed-mask closure**

Pod B completed **1,264 / 1,264 frames** with **0 open cases, 0 unpaired checkmates, 0 legal O-O-O exits and 0 unresolved P₀ landings**. The Mac and Pod B final counts agree digit for digit. The no-prior-castle mirror pair has even cardinality under effective EP and odd cardinality under raw FEN. Applying those results to the full clans requires C5 and C6 as specified in Gate 4.

The evidence directory is `tracks/closure/c02_q_pair_exact/`. Paths below are relative to that directory. The authoritative results are in `pod_b_results/`. The Mac comparison uses `release/results/`, `release/run.log` and `release/compatibility.log`.

## What was counted

Let U⁰_Q and U⁰_q denote White-start-only positions in the **no-prior-castle** domain with Q (cr = 2) or q (cr = 8). A White-start-only key is reachable from a White start and unreachable from a Black start in that domain. P denotes keys reachable from both starters. P₀ is the paired set with cr = 0. The key includes piece placement, side to move, rights and the specified EP field. Move counters are excluded. All counts below refer to the fixed-mask domain unless explicitly qualified.

The engine stores canonical Q. The Core indices are family, starter and turn. Family 0 is I and family 1 is H4. Zero means White for starter and turn. Rank reflection with color exchange flips both starter and turn. Thus canonical starter 1, turn 1 contributes to q WTM and starter 1, turn 0 to q BTM.

### A7 Core lock

| Verbatim run line | Physical column |
|---|---|
| `core 0 0 0 592626757` | Q WTM |
| `core 0 0 1 611153286` | Q BTM |
| `core 0 1 0 592624264` | q BTM |
| `core 0 1 1 611155528` | q WTM |
| `core 1 0 0 450949` | Q WTM |
| `core 1 0 1 503799` | Q BTM |
| `core 1 1 0 450971` | q BTM |
| `core 1 1 1 503801` | q WTM |

| Component | WTM | BTM | Total | Parity |
|---|---:|---:|---:|---:|
| Q Core | 593,077,706 | 611,657,085 | 1,204,734,791 | 1 |
| q Core | 611,659,329 | 593,075,235 | 1,204,734,564 | 0 |
| Q exterior | 1,068 | 5,981 | 7,049 | 1 |
| q exterior | 5,970 | 1,082 | 7,052 | 0 |

The Core contains 2,409,469,355 positions. The exterior adds 14,101 distinct positions. The 10,643 direct roots split into 5,325 Q and 5,318 q. Subsequent frontiers added 2,973, 250 and 235 positions before exhaustion.

### Effective EP

| Fixed-mask set | WTM | BTM | Total | Parity |
|---|---:|---:|---:|---:|
| U⁰_Q | 593,078,774 | 611,663,066 | 1,204,741,840 | 0 |
| U⁰_q | 611,665,299 | 593,076,317 | 1,204,741,616 | 0 |
| Disjoint sum | 1,204,744,073 | 1,204,739,383 | 2,409,483,456 | 0 |

### Raw FEN

| Fixed-mask set | WTM | BTM | Total | Parity |
|---|---:|---:|---:|---:|
| U⁰_Q | 3,586,706,714 | 3,351,457,627 | 6,938,164,341 | 1 |
| U⁰_q | 3,351,449,003 | 3,586,717,041 | 6,938,166,044 | 0 |
| Disjoint sum | 6,938,155,717 | 6,938,174,668 | 13,876,330,385 | 1 |

## Cross-platform verification

Pod B used Ubuntu g++ 13.3.0, Python 3.12.3, python-chess (imported as `chess`) 2.1.0, 16 OpenMP threads and passive waiting on the reported 32-vCPU host. The build used C++20 with `-march=native -O3 -UNDEBUG -fopenmp -Wall -Wextra`. The invocation was `bash run_on_runpod.sh`. The final state and status were recorded verbatim.

```text
Fixed-mask checks passed --raw in 90s
1 1264 1264 0 77.9948
```

| Elapsed seconds from C++ start | Pod B, 16 threads | Mac, Apple clang 16 and libomp, 14 threads |
|---|---:|---:|
| Core complete | 2.47481 | 3.65164 |
| Boundary scan complete | 58.661 | 147.927 |
| Exterior starts after review | 59.0619 | 148.221 |
| C++ through witness export | 77.9948 | 176.014 |

Pod B's 90 seconds include compilation and Python. The Mac comparison uses C++ elapsed time. A separate four-thread Mac sample took 6.15643 seconds for Core and 65.223 seconds for 12 selected frames, about 5.44 seconds/frame against S1's 99.232 seconds after Core for 12 frames. The approximate speedup was 1.52×. S1 omitted frame IDs, so the sample was inferred from all twelve cumulative root pairs through 567 / 567. All 44 archived moves replayed without a remaining sample gap.

- All 14 SHA-256 entries from `environment.txt` matched the archive, working sources and Mac release copies. Pod B's `python.txt` matched `early.txt` followed by `summary.json`. The Mac compatibility replay used cached chess 2.0.0. The pinned 2.1.0 pass is from Pod B. The numeric results agreed in the local cold replay of the synced data.
- All 57 rows of `counts.tsv` and 34 rows each of `boundary_counts.tsv` and `pre_counts.tsv` matched byte for byte. The 1,264 fixed boards, product sizes and state counts matched as a multiset. Sorting the six-field rows gave identical boundary, exterior, plus, minus, pre_roots, pre_plus and pre_minus ledgers, including predecessors and moves. Both runs had empty final open and castle ledgers.
- Output order, timings, sampled controls, representative games and temporary retry records differed. Each run exported 40 controls and 22 games. The Mac first review had 94 rows in 25 groups. Pod B had 99 in 26 groups. The differences did not change the final ledgers.

### GCC warning in doors.hpp

`compiler.txt` contains three instances of `-Wstringop-overflow` at `doors.hpp:73`, reporting a byte at offset 140 in a 120-byte array. The audited call sites of `cycles` bound the length. `childDoor` at lines 229–230 and `localDoor` at 310–314 iterate over {3, 5}. `afterCapture` at `knight.hpp:119` passes literal 3.

The DFS starts at d = 0 and writes `loop[d]`. At d = len − 2 it closes with `loop[d+1]={to,i,t}`. Only the other branch recurses with d + 1. Rejection by the callback continues at the same depth or unwinds. Consequently d is at most 1 or 3, and the closing index at most 2 or 4, respectively. Both writes fit `Move loop[5]`. **The warning is a false positive for these callers.** The function accepts an integer length, so a future caller must preserve the bound.

## Gate 1 · No smuggled premises — PASS

### Core obstruction

`space.hpp::catalogue` starts with `shape(start())` and includes the inner pawn mask `0x5e00` from `board.hpp`, including b2 and d2. `Space::make` varies knights, rooks, kings and turn while retaining the fixed bishops and pawns. `inside` recognizes this geometry. Both diagonals out of c1 stop immediately. The specialized Core scan sends wall-breaking pushes and captures through the boundary audit.

`audit.cpp:305,362` asserts Bc1 per frame and charges the reached strata to `blocked_by_c_bishop`. The four cells equal the Core totals. This counter records a frame invariant. Independently, `verify.py:164–186` checks all frame indices, totals and c1/c8 bishop bits. The cold audit also checked the two blocking pawns in every fixed profile board.

### Exterior move generation

`audit.cpp:409–452` calls general `moves` for every frontier key. In `board.hpp:33,38,134–153` the Q-retention mask protects a1 and e1. It leaves c1, b2 and d2 available. The piece loop includes bishops with diagonal sliding attacks and pawns with pushes, doubles and captures. It tests king safety after play. Children are counted before the known-key shortcut. New children enter the pairing audit.

`walls.hpp:72–107,163` constrains reverse feasibility through `retro.hpp::feasible`. The original-bishop test is conditional on the relevant home pawns and material. For example, it charges a missing trapped bishop as a loss. It does not suppress forward moves.

Independent regeneration with the local chess library from every Pod exterior FEN produced **302,129** legal Q-retaining noncastle children. The four turn columns were **142,117 / 8,896 / 9,078 / 142,038**, exactly matching C++.

| Independent exterior check in canonical Q | Count |
|---|---:|
| Sources with Bc1, b2 and d2 all home | 14,101 |
| White-to-move sources | 2,150 |
| Legal Bc1 moves | 0 |
| b2b3 | 830 |
| b2b4 | 830 |
| d2d3 | 830 |
| d2d4 | 830 |
| Captures of Bc1 | 840 |

None of those pawn moves or captures of Bc1 produced a surviving unpaired exterior key. Thus the blocking configuration persists in the audited set even though wall-breaking moves are generated. Reflection gives Bc8 with b7 and d7 for q.

### Castling and checkmate

| Mask | Move | core_castles | castling_ready | castle_paired | castle_open |
|---|---|---:|---:|---:|---:|
| Q | e1c1 | 0 | 0 | 0 | 0 |
| q | e8c8 | 0 | 0 | 0 | 0 |

`audit.cpp:164–169` tests turn, b1/c1/d1 occupancy, initial check, transit through d1 and the final king and rook arrangement. `verify.py::castle_endpoint` queries e1c1 and e8c8 independently and tests checkmate in both orientations. For a legal source the verifier requires a matching source history, castle, rights-free endpoint and second-starter history. It rejects unused sources.

The legal source set is empty in both clans. There are **zero actual exits and zero unresolved P₀ landings**. The outgoing obligation holds vacuously. The positive controls are separate from the empty actual ledger. Pod B recorded the following in `early.txt`.

```text
Dual P0 landing control passed
White and Black O-O-O transit, destination and blocker controls passed
Both starters, all 16 masks, castle projection control and free-corner promotions passed
```

Under the Core walls, checks come from knights. A legal capture while in check establishes an evasion. Otherwise `mateTest` considers unrestricted legal replies, including those losing Q. The exterior calls it on every source. Castling cannot evade check. The independent replay found 1,320 checked exterior positions, zero unpaired checkmates and zero castles. The final C++ mate count is zero.

## Gate 2 · Prose and code agree — PASS

Rights can only disappear. A history ending with Q cannot contain a White castle. With no Black castle, projecting unused rights away throughout the history preserves every played move. Conversely, `verify.py::strip` uses reversible knight and rook excursions to restore the starting board and turn with just the selected mask for either starter. The smoke test also includes an actual castle that becomes illegal if its required right is removed prematurely.

For a history containing a Black castle, retain Q and the used Black wing until that move. For q reverse the colors. This gives the direct incoming cases after projection.

| Incoming audit | Parent | Castle | Remaining right |
|---|---|---|---|
| C5, same wing | Qq | e8c8 | Q |
| C5, same wing | Qq | e1c1 | q |
| C6, opposite wings | Qk | e8g8 | Q |
| C6, opposite wings | Kq | e1g1 | q |

Kk belongs to the same-wing family but lacks either queenside right and cannot directly leave Q or q. Larger original masks project to the two required rights. The incoming certificates were outside the C2 input scope.

## Gate 3 · Adversarial checks — PASS

- **Foreign corner knight.** `corners.hpp::foreignPlug` requires an enemy corner knight, adjacent rook and suitable release. It starts from a reached shifted position. `doors.hpp::validates` checks the starter, raw last-move restriction, each ply and full endpoint equality. Failed proposals fall back to search. The local C++ probe accepted 1,601 / 1,601 distinct archived X8c f7f6 cases. The independent replay reconstructed the suffix in both orientations and checked the opposite phase. Substituting a wrong ninth-ply rook move failed in all 1,601 cases.
- **Promotion.** `promotion.hpp::offerPromotion` reconstructs a reached base and submits all 17 plies to the general move generator. White promotes on a8 to a rook, returns it to a3 and loses it to the black rook. The last move is a capture, satisfying the no-double query. Endpoint equality is mandatory. `replay_promotion.py` checked all six stored controls and their mirrors from the reconstructed opposite-phase bases, including the competing direct Rxa3 edges.
- **Mobile paired seeds.** `audit.cpp:116–152` proposes mobile knights after a knight captures a pawn with check. Both `certify(0)` and `certify(1)` must succeed for the identical position with a non-double ending before filling. The transit path is replayed. `cover.hpp` retains turn and placement bits, excludes collisions and king danger, and propagates restricted quiet edges. A missed proposal establishes no negative result. The instrumented S1 and optimized scans agreed on 444,552,833 positions and 931 / 933 roots across the first twelve product IDs. Solver calls fell from 30,887,019 to 1,369,650. Those IDs differ from the inferred S1 timing sample.
- **Retries.** A 2,048-node limit schedules further work. `revisit` rechecks after local fills. `retry.hpp` shares covers by shape while retaining each source, starter, move and target. The 8,192 and 64,000 node passes left three a8c7 cases on Pod B. The 1,600,000-node retry ran before exterior closure. Replay covered all 99 initial edges and all three final retry edges. None of their endpoints survived in the unpaired ledger. `retro.hpp::solve` treats a cap or unresolved feasible uncastle as open. It memoizes negatives only after exhaustion. Boundary joins start after pending roots clear and cannot establish a no-double result at the root. The final `open.tsv` is empty.

### Raw-EP reconciliation

| Component | Q WTM | Q BTM | q WTM | q BTM |
|---|---:|---:|---:|---:|
| Core-source doubles | 2,993,593,970 | 2,739,780,254 | 2,739,769,349 | 2,993,606,818 |
| Exterior-source doubles | 33,182 | 2,824 | 2,884 | 33,126 |
| All doubles | 2,993,627,152 | 2,739,783,078 | 2,739,772,233 | 2,993,639,944 |
| Live EP to subtract | 0 | 0 | 0 | 0 |
| Plus | 788 | 11,483 | 11,471 | 780 |
| Minus | 0 | 0 | 0 | 0 |

For each column, **raw = effective + all doubles − live EP + plus − minus**. A live arrival already has its own effective key. A phantom double adds a raw field. The empty-field correction adds a singleton hidden by effective pairing and subtracts an effective singleton lacking an empty-field history. The code tests no-double histories separately and fails the raw gate on an ambiguous exterior source.

The verifier counted **72,016 exterior doubles, 0 live arrivals, 24,522 positive corrections and 0 negative corrections**. Each plus row has a non-double arrival, is absent from the effective exterior and admits one geometrically legal alternative double from an opposite-phase candidate. Phase alone cannot establish reachability. The solver supplies that test. The verifier checks exterior double children and plus keys for mate and castling in both orientations. Core doubles leave Bc1 in place. They cannot check a boxed opposing king with a fourth-rank pawn or clear both d-file walls.

## Gate 4 · Forced and conditional conclusions — PASS with an incoming dependency

**Established by C2.** The no-prior-castle counts, raw corrections, zero unpaired checkmates and zero outgoing queenside castles follow from the fixed-mask audit. Combined parity is **0 effective and 1 raw**. C2 also checks whether a prior castle could erase a counted singleton by providing the other starter. In Core all pawns and bishops survive and the opposing b/d/e/g home pawns have never moved. Neither opposing bishop could have cleared its castling path.

In exterior negative searches, `retro.hpp::uncastle` checks both Black wings in canonical Q. A feasible unresolved parent would block negative certification. The search can stop at Core predecessors covered by the same obstruction or at previously certified facts. This protection also applies to the raw empty-field query. Raw double keys inherit the source exclusion through the forced last move and the EP-source check.

**Required from C5/C6.** A paired two-right parent permits the same legal castle and suffix from either starter. For a one-starter parent the incoming audits must establish a paired landing in the remaining one-right mask for both starters and reflections. For raw keys the landing must itself be paired with the cleared EP field when the suffix is empty. A shared legal suffix preserves pairing. These certificates exclude additional singletons arising only through prior castles.

Once those obligations hold, U_Q = U⁰_Q and U_q = U⁰_q in the corresponding convention. The masks are disjoint, so **(|U_Q| + |U_q|) mod 2 is then 0 for effective EP and 1 for raw FEN**. If the White-start reachable union includes paired keys, reflection exchanges the masks and flips turn, so the paired part contributes even cardinality. C2 makes no independent claim that C5 and C6 have discharged these obligations.
