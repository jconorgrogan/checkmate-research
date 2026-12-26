# C8 · Pure no-castling boundary, Shard 2 of 4

**PASS for the Shard 2 sweep, conditional on the inherited C0 interior reachability criterion.** All 4,219 selected frame rows match the reference. Every counted exit has a discharge in the solver. Independent python-chess replay passed every recorded seed. This report supersedes the two-slice benchmark for the full Shard 2 result.

```text
frames = 4219/4219
frame_start = 4219
frame_end = 8437
exits_closed = 9400007718
open_roots = 0
python-chess PASS
```

The claim concerns the immediate landing of a legal move leaving the C0 interior. In this model the initial board has zero castling rights for either starter. The solver supplies reachability of the landing from both starters, using a common legal continuation when it propagates a pairing. Equality includes placement, side to move, castling rights and **legally effective** en passant. Clocks and repetition history are outside this claim.

## Pod B evidence · 26 December 2026

The supplied invocation corresponds to the following command in a fresh working copy. The runner overwrites ledgers in `out/`.

```sh
OMP_NUM_THREADS=6 bash run_on_runpod.sh --frame-start 4219 --frame-end 8437 --jobs 6 --open-out out/open_shard2.tsv
```

- `run_on_runpod.sh` sets `OMP_DYNAMIC=FALSE`, uses `set -euo pipefail` and builds with `g++ -O3 -std=c++20 -fopenmp -Wall -Wextra -UNDEBUG -mpopcnt solve.cpp -o out/solve`. The headers reject disabled assertions. `out/compiler.log` is empty, and the runner proceeded through both stages to the final timestamp. No compiler diagnostic or recurrence of S04's array-bounds warning appears.
- `out/run.log` spans 12:59:21–12:59:56 UTC. It reports 469 grouped jobs, six threads, 7,610 normalized scans, 24.0887 solver seconds and 24.163 s shell wall time (142.847 s user, 1.596 s system). Python took 4.059 s wall time. The solver processed about 390.2 million counted exits/s. The six-thread setting controls worker count, not the number of job groups.
- `out/status.json` agrees on every shared field with `out/verified.json`. The final log line for the solver agrees with the ledger. Additional solver diagnostics are `goe=303` and `checked=72498838`. These two counters are absent from the frame columns.
- `out/python.log` and `out/verified.json` report chess 2.1.0, `closed=true` and `all_seeds_replayed=false`. Pod B ran the default verifier with the custom open path. That mode counts every seed and replays the named rules. The separate full replay below fills the coverage gap.
- All 12 source and input files in `out/c08-podb.tar.gz` matched the workspace byte for byte. The present `out/solve` is a macOS arm64 binary. Linux observations come from the supplied logs and ledgers. The archive comparison establishes source consistency, without independently authenticating the remote executable.

## Independent census reconciliation

I parsed both TSVs as integer rows, checked widths and nonnegativity, checked uniqueness before indexing, and joined on numeric frame ID. File order differs from numeric order. The reference contains 16,875 unique IDs, 0–16,874. The shard contains exactly the set 4,219–8,437 inclusive, since 8,437 − 4,219 + 1 = 4,219. **Missing 0, duplicates 0, unexpected 0, census mismatches 0, nonzero reference residuals 0.** IDs 4,218 and 8,438 are excluded. The first included ID has 14,206 exits and the last has 4,780,283.

For each ID, all 11 shared fields agree through `ret`, including both side-specific exit and double-push columns. The solver copies the seals field from the reference. I separately regenerated seal counts from the frame definitions and verified them for each row. There are 1,904 unsealed frames, 1,901 with one seal and 414 with two.

| Census quantity | White to move | Black to move | Total |
|---|---:|---:|---:|
| Candidate boards | | | 780,708,450 |
| Reached | 348,608,966 | 348,606,685 | 697,215,651 |
| Exits | 4,702,319,480 | 4,697,688,238 | 9,400,007,718 |
| Double pushes (`dp`) | 1,675,132,282 | 1,751,237,030 | 3,426,369,312 |
| Merge | | | 371,341,633 |
| Sealed returns | | | 14,277 |
| `both = 2 × exits` | | | 18,800,015,436 |

`both` is the symmetry-derived two-starter count. Exit counts measure edges and can repeat a landing. Double pushes, merges and returns describe subsets of the census. Only the following five terms partition exits.

| Discharge | Exact count |
|---|---:|
| Split | 3,426,351,739 |
| Prepay | 803,795,147 |
| Cover propagation (`flood`) | 5,169,728,606 |
| Proof seeds | 132,226 |
| Open | 0 |
| **Total** | **9,400,007,718** |

Every row satisfies `exitW + exitB = split + prepay + flood + seeds + open`, with `split ≤ dp` and `open = 0`. The 17,573 double pushes outside split went through general certification. Recomputed totals agree exactly with both JSON files. Seed multiplicities match each frame, including zero-seed rows. The designated **`out/open_shard2.tsv` has 0 bytes and 0 lines**. The older default `open.tsv` and benchmark gap files were excluded.

## Gates 1–4

### Gate 1 · Premises and enumeration

**Pass within the stated premises.** `cert.hpp:24–27` requires the C0 body, starter parity, fewer than two checkers and exclusion from the Eden set. The solver checks that the listed positions lack C0 predecessors and loads 1,860 keys including reflections. The optimized scan uses a possible reverse quiet move to skip unnecessary Eden lookups. It rejects attacks on the nonmoving king and double checks. A knight check constrains non-king responses to captures of the checker. King captures have their own destination safety mask. Interior queens are boxed and a knight capture of a stationary queen stays inside. The seal and edge-pawn masks separate internal moves from exits. Pawn ranks rule out a legal EP capture on the first exit.

This relies on the inherited identification of the eligible C0 interior with reachable states, including completeness of the exclusion list and the parity assignment. The sweep does not reconstruct every interior history or reprove backward closure. Its literal legal-move cross-check samples the first applicable position per starter/check category per scan (`solve.cpp:217–226`). Full census agreement tests the counts, not every edge identity independently.

### Gate 2 · Proof rules and implementation

**No acceptance or accounting gap found in the reviewed paths.**

- **Ownership.** `solve.cpp:85–88,349–396` selects endpoints inclusively. For frame `i` the ledger combines `rows[i].t[0]` with `rows[reflected[i]].t[1]`. Starter 1 proof positions are White-to-move normalizations of Black-to-move edges. Rank reflection and color exchange recover the original orientation. I rebuilt the reflection map, checked its involution, reproduced the 7,610 scans and 469 groups, and recovered the owner of every seed, example and return from its source. The per-frame return counts match even though `returns.tsv` omits IDs.
- **Split and prepay.** Split replaces a double push with two singles around the undo of a nonchecking enemy knight or unit rook displacement. The displaced base changes parity and has an internal predecessor. The wait avoids both pawn squares, and the final raw EP difference is ineffective. Prepay uses a verified prefix ending with the opposite turn and one Black home pawn removed. That pawn is stationary throughout the original interior history. Its deletion cannot expose a distant slider check in the boxed geometry. The history can be replayed without it and the final knight lands on the vacated square. These are general reductions, not individually stored paths for billions of edges.
- **PxN and NxR.** `cert.hpp:84–246` treats each construction as a candidate. PxN uses the opened c2/f2 gate, an odd king or queen walk and, when needed, a corner-knight restoration. NxR shifts the rook capture to another wing square, routes the knight back and can defer the opposite seal. `Proof::test` requires a reached opposite-starter base, legality at every ply and exact target state. This also guards against pins, checks and incompatible waits. Mirrored constructions are tested again. Only a successful proof seeds Cover.
- **Cover.** A job fixes pawn/seal and king/queen configuration. `keyFor` further separates pawn moves, king changes, fixed victims and moving or captured locked knights. Ordinary free-knight losses can share a table because the remaining rooks and knights are indexed explicitly. Each seed is already reachable from both starters, so the common suffix needs no starter-specific table. Pins and static men remain fixed. The axes encode rook wings and zero, one or two free knights. `Axis::idx` guards each required nonzero bit scan, and construction checks index round trips and adjacency. The fast hit path relies on this table partition and indexing invariant.
- **Propagation.** Only empty-square knight hops and unit wing-rook steps are allowed. Fixed-occupancy attack assertions exclude slider lines to the far king even with optional blockers removed. Black knights cannot attack the White king in this restricted graph. A White knight check blocks further Black quiet propagation. Both sparse and dense paths enforce nonoverlap, alternate the mover and track turn-specific hits. A checked terminal landing can still be paired. The dense transpose has a startup self-test. This is a sound restricted continuation argument. Completeness of the restricted move generator is unnecessary when no gaps remain.
- **Commute.** `cert.hpp:308–368` tests an earlier legal release and the reordered tail `a.move, b.move`, then retests the composed proof. Per-table memo keys include exact source and destination, move, wanted starter, depth and incoming fuel. Entries restore remaining fuel. Each fill increments the generation and a changed generation clears entries on synchronization. Cached success is replay-asserted. A bounded miss contributes no proof. The solver retries pending cases at depth 3 and fuel 20 and checks earlier misses against the final table before logging opens.

### Gate 3 · Independent replay and adversarial checks

**PASS.** I ran the workspace Python environment with chess 2.0.0 and assertions enabled in an isolated directory using `verify.py --all-seeds --open-out out/open_shard2.tsv`. The full check took 181.714 s locally. It finished with `all_seeds_replayed=true` and `closed=true`. Original Pod B outputs were preserved. Temporary helpers and generated binaries were removed.

| Evidence | Verified scope |
|---|---|
| `regression.tsv` and `cases.tsv` | 94/94 cases from both starters, 188 histories. 84 pure E and 10 full-rights G cases. |
| `prefixes.tsv` | 16/16, all eight files and both starters, matching the specified missing-pawn state and turn. |
| `examples.tsv` | 30/30, one per tag 0–14 and starter. Source histories, release moves and opposite-base proofs agree on the exact landing. Tags 12–14 are explicit return, king and rook samples. |
| `returns.tsv` | 14,277/14,277 distinct edges. Starter 0 has 5,817 g3h4. Starter 1 has 4,231 b3a4 and 4,229 g3h4. Additional python-chess checks passed for all mirrors, sealed corner knights, adjacent rooks and landing states. |
| `rules.tsv` | 5,616/5,616 exact seed records, also replayed mirrored. PxN 1,101/1,101 and NxR 4,515/4,515. |
| `seeds.tsv` | **132,226/132,226**, including all six commutations. 65,347 starter 0 and 66,879 starter 1. 4,431,116 proof plies plus all source edges. 132,201 distinct normalized landing keys. |

The Python seed check independently applies the interior/parity predicate to source and opposite base, tests each move with python-chess and compares effective four-field states. A seed can begin at a reached interior base. The file need not contain its entire opening history. Returns certify the recorded source-to-target move and geometry. Their pairing is accounted for in the exit partition.

I also rebuilt the C++ mirror and cache tests, which passed all 5,616 rule mirrors plus success, bounded-miss, fuel and generation checks. A separate local C++ harness regenerated the exact saved base and line for 132,220 direct seeds and six depth-bounded commutations. The temporary harness renamed the solver's `main` for inclusion, producing a local return-type warning on the unused renamed entry point. Pod B's compiler log is empty.

The six commutations are identifiable by these one-based data lines in the supplied headerless seed file. All have starter 0. I separately verified both move orders and their mirrors in python-chess, restoring the captured knight when undoing the four diagonal sealing moves.

| Seed row | Frame | Release | Reordered tail |
|---:|---:|---|---|
| 103902 | 7193 | c6a7 | h7g6 a2a1 |
| 103910 | 7211 | c6a7 | h7g6 a1a2 |
| 111030 | 7723 | g6h8 | h7h6 a2a1 |
| 111120 | 7727 | g5h7 | a7b6 a2a1 |
| 111125 | 7753 | g6h8 | h7h6 a1a2 |
| 111241 | 7757 | g5h7 | a7b6 a1a2 |

### Gate 4 · Scope and outstanding work

**Shard 2 passes. Global closure remains unestablished by C8 alone.** The other shards require separate verification and a disjoint union check. Their reference targets are shown below. No completion status is inferred for them.

| Shard | Inclusive IDs | Frames | Reference exits | Reference returns |
|---|---|---:|---:|---:|
| 1 | 0–4,218 | 4,219 | 11,181,695,666 | 15,334 |
| **2** | **4,219–8,437** | **4,219** | **9,400,007,718** | **14,277** |
| 3 | 8,438–12,656 | 4,219 | 7,447,555,230 | 23,266 |
| 4 | 12,657–16,874 | 4,218 | 31,925,851 | 17,623 |
| All | 0–16,874 | 16,875 | 28,061,184,465 | 70,500 |

Pure no-castling starts with rights absent and needs no castling corridor. The global pure count of 2,079,173,445 reached states and its proposed parity consequence require the remaining shards and inherited interior and exterior arguments. Full chess can enter zero rights after earlier castling. Extending to standard-chess zero-rights reachability or board-plus-turn parity requires independent integration of the S1–S3 Tier-1 castling exits, bypassing the failed P2-03 Obligation-3 corridor. The ten G regressions establish only those histories. No FIDE clock, full-chess or global parity theorem follows from this shard alone.

## Speedup diagnostics

PxN fired on c2b3 (664) and f2g3 (437). NxR fired on c6b8 (983), f6g8 (552), b6a8 (1,111), g6h8 (1,135), a6b8 (144) and h6g8 (590). These are seed counts. Cover discharged 54.997% of all exits. The six commutations are separate from the named direct-rule counts. Both `commute_hits` and `commute_miss_hits` were zero. No measured speedup can be attributed to memo reuse.

The earlier four-thread local measurements in `BENCHMARK.md` show 1,315 opens falling to zero on 5,400–5,435 and solver time falling from 13.3699 to 7.09141 s (1.89×). On 4,219–4,250, eight opens fell to zero while time rose from 0.682619 to 1.10151 s. The Pod B ledger reproduces the final slice totals, including 995 and 985 seeds respectively. These single-run comparisons support a density-dependent benefit. There was no matched full-shard baseline on Pod B. The earlier local projection and the interrupted S04 run do not provide a controlled Pod B speedup ratio.
