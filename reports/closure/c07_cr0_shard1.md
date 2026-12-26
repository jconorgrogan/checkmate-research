# C7 · Pure no-castling boundary closure · Shard 1/4

**Verdict — CLOSED for physical frames 0–4218 under the stated interior and propagation premises.** The corrected ledger covers **4219/4219** frames, **11181695666/11181695666** directed exits and **0 open roots**. Local python-chess 2.0.0 replayed all **148371** seed records and **15334** sealed returns. This is a finite boundary result for legal position keys. It does not establish unconditional global parity.

**C11 and C15 should ingest `physical/frames_shard1.tsv` together with its stats (`physical/stats_shard1.json`, archived by SHA-256), seeds (`physical/seeds_shard1.tsv`, archived by SHA-256) and empty open ledger (`physical/open_shard1.tsv`, archived by SHA-256).** All four files use the same frame ownership convention as C8–C10. Use this set once. The original Pod B files remain unchanged in `out/` and describe a different partition. Both open files have zero bytes, zero lines and no header.

```text
Pod B evidence   /Users/computer/checkmate-work/tracks/closure/c07_cr0_engine_and_shard1/out/open_shard1.tsv
C11 physical IDs /Users/computer/checkmate-work/tracks/closure/c07_cr0_engine_and_shard1/physical/open_shard1.tsv
```

## Two complete runs and their denominators

The two ledgers below each have 4,220 lines including one header. Each contains exactly the 4,219 consecutive primary IDs from 0 through 4218, without duplicates or sampling. The physical ledger assigns both turns to the primary frame. Pod B assigns the second turn to the mirror frame. The columns are alternatives and must never be added.

| Field | Pod B, original normalized slice | Local physical slice for aggregation |
|---|---:|---:|
| frames | 4219/4219 | 4219/4219 |
| candidate boards | 929352084 | 929352084 |
| reached | 830156554 | 830124464 |
| exits, single-count denominator | 11177650643 | 11181695666 |
| both, including the symmetry partners | 22355301286 | 22363391332 |
| exits_closed | 11177650643 | 11181695666 |
| open_roots | 0 | 0 |
| dp | 4391261692 | 4215253568 |
| merge | 233459680 | 349917393 |
| split | 4391241268 | 4215234297 |
| prepay | 953761592 | 983071359 |
| cover_hits (flood) | 5832502604 | 5983241639 |
| cover_misses | 145712 | 148715 |
| seeds | 145179 | 148371 |
| returns | 2466 | 15334 |
| pawn_rules | 1367 | 1126 |
| rook_rules | 1639 | 1925 |
| commute_success_hits | 0 | 0 |
| commute_failure_hits | 0 | 0 |
| commute_misses | 444 | 224 |

The original stats (`out/stats_shard1.json`, archived by SHA-256), stdout (`out/shard1_stdout.log`, archived by SHA-256) and verified JSON (`out/verified_shard1.json`, archived by SHA-256) agree. The two `exits_closed` values are derived as exits minus open. The `both` field doubles the directed-edge count by symmetry. It does not count distinct landings or an independent second sweep.

### Why the extra run was necessary

Let M reflect ranks, exchange colors, and interchange the players to move. On frame skeletons, M exchanges the two pairs of wings and the two king/queen configurations, including the colors of sealed knights. Its ordinal permutation is an involution. For normalized White-to-move source frame i, starter 0 contributes to reference WTM at i. Starter 1 contributes to reference BTM at M(i). For a physical ledger at i one therefore needs starter 0 at i and starter 1 at M(i).

The 17-column Pod B ledger (`out/frames_shard1.tsv`, archived by SHA-256) matches the keyed reference under its own convention. Its BTM ownership crosses the shard boundary for **3161** rows. Only 1058 mirrors stay inside. Combining that file with the 16-column C8–C10 files would repeat 1375, 628 and 1158 Black-turn IDs in those shards, respectively. It would omit 3364351328 exits and repeat 3360306305, a net deficit of 4045023. This reproduces the coverage issue in the [C15 snapshot](c15_independent_cleanroom_verifier.md). An empty open ledger cannot detect an omitted source.

I generated a [separate runner](../../tracks/closure/c07_cr0_engine_and_shard1/audit/physical.cpp) from the unchanged C7 source. The diff (`audit/physical.diff`, archived by SHA-256) changes frame selection, output IDs, reference reconciliation and diagnostics. It leaves pairing, move generation, Cover and commute unchanged. The runner scanned the union of the range and its mirrors, **7380 normalized frames**, restricted each starter to its physical owner, and emitted 4219 physical rows. Positions and moves in certificates remain White-normalized. Every physical row equals the first 11 fields of its reference row, keyed by ID. Every open count is zero. This reran the affected searches, without inferring a correction from the numerical deficit.

| Physical census | WTM | BTM | Sum |
|---|---:|---:|---:|
| Reached | 415077946 | 415046518 | 830124464 |
| Exits | 5588826719 | 5592868947 | 11181695666 |
| Double pushes | 2195632102 | 2019621466 | 4215253568 |

The corrected four-shard join (`audit/join.log`, archived by SHA-256) assigns both turns of each ID exactly once. It checks reference columns, the per-row partition, seed multiplicities, and uniqueness of the tuple (starter, source, UCI, landing) across all four files. There are **470826** seed edges, **0** shared, **16875** physical frames, **2079173445** reached, **28061184465** exits, **56122368930** symmetry-expanded exits, **10120119148** double pushes, **70500** returns and **0** open. The C11 collector (`audit/c11_join.json`, archived by SHA-256) returned `complete_ledger = true` and `unresolved = 0` using the physical C7 file and ID-sorted local views of the other shards. This join checks accounting. C7 did not independently replay the other three shards' proof suffixes.

## Execution and verification

Pod B was reported as 32 vCPUs, 128 GB RAM, g++ 13.3.0 with `-O3 -std=c++20 -pthread -fopenmp -Wall -Wextra -UNDEBUG -mpopcnt`. The compiler log (`out/compiler_podb.log`, archived by SHA-256) has zero bytes and no diagnostics. The implementation uses a portable thread pool. The solver timer includes initialization and reference reconciliation through the final timing read. It excludes compilation and Python replay.

| Run | Workers | Frames | Solver seconds | Frames/s |
|---|---:|---:|---:|---:|
| Pod B original, 244 jobs | 6 | 4219 | 25.135947484 | 167.847263473 |
| Local physical audit, 432 jobs | 12 | 4219 | 56.680012917 | 74.435409995 |
| MacBook Phase 1 median, 14-thread limit | 9 | 100 | 5.1600995 | 19.379471 |
| MacBook Phase 1 fastest, 14-thread limit | 9 | 100 | 3.176725125 | 31.478959 |
| S4 historical cutoff | 4 | 567 reported | 257.282 | about 2.21 |

Pod B scan time was **25.085405222 s**. Its observed throughput was 75.95× the rounded S4 rate, 8.66× the MacBook median and 5.33× the MacBook fastest run. These ratios span hardware, thread counts and frame mixes. S4's progress counter was incomplete at cutoff. The Phase 1 report (`c07_cr0_engine_phase1.md`, working-tree archive) documents the same-machine comparison. The synced `out/stats_bench.json` belongs to a six-thread Pod B benchmark. The MacBook values come from the earlier local record.

| Check | Pod B 2.1.0 and local 2.0.0 on original files | Local 2.0.0 on physical files |
|---|---:|---:|
| Dual-starter regressions | 94/94, 84 pure and 10 standard | 94/94 |
| Home-pawn prefixes | 16/16 | 16/16 |
| Examples, tags 0–14 | 30/30 | 30/30 |
| Seed source moves and opposite suffixes | 145179/145179 | 148371/148371 |
| Distinct sealed returns | 2466/2466 | 15334/15334 |
| Returns by normalized starter 0 / 1 | 1234 / 1232 | 1234 / 14100 |

The Pod B verifier log (`out/verify_shard1.log`, archived by SHA-256) and local replay (`audit/verify_local.log`, archived by SHA-256) agree. Their JSON documents match after removing only the chess version. Local output went to a separate directory to preserve Pod B evidence. The independent recount (`audit/recount.log`, archived by SHA-256) and physical checks (`physical/check.log`, archived by SHA-256) additionally reconstruct membership, frame ownership, parity and per-frame multiplicities.

## Strict Gates 1–4

### Gate 1 · Premises — conditional pass

The claim concerns the legal position graph from the orthodox array with **zero castling rights at both roots**, with starter 0 White to move and starter 1 Black to move. Rights cannot reappear. The key includes every piece, turn, castling mask and EP square only when a legal en passant capture exists. Move counters, repetition and automatic draw termination are outside this graph. Two histories to an equal key admit the same legal continuation. The ten standard-rights regressions test particular histories only.

The C0 interior reachability implication is imported from the prior directed BFS described in [A3 §4.1](../phase3/a03_astra_hostile_audit_cr0_odd_parity.md). The code tests the cage body, starter parity, fewer than two checkers and absence from the 930 supplied zero-indegree states and their mirrors. It checks the input list against the C0 predecessor generator. Local positive indegree by itself would not establish reachability. C7 did not rerun that full BFS or reprove the ancestor restriction. For the original seeds, 35364 opposite bases were initial arrays. Other suffixes rely on the interior result. The source side relies on it as well, except where a full game was separately replayed.

### Gate 2 · State and implementation agreement — pass for the stated domains

* **Body.** `in_C0_W1_body` requires clean rights zero and no effective EP. All audited source and base records have literal rights zero. Each side has eight pawns, b–g home pawns, home bishops, two wing rooks, one king and at most its original queen. A live queen stays on d with the king on e. With the queen absent the king may be on d or e. Wing pawns are home, advanced once or sealed on b/g with a rook adjacent and a knight in the corner. A home pawn allows a corner or adjacent rook, an advanced pawn also allows its vacated home square. Each enemy seal removes one knight. The nonmoving king must be safe. `reached` adds the exclusions in Gate 1.
* **Parity.** XOR the Black-to-move bit, both king-on-d bits, all surviving knights' square colors (a1 = 0), the a1 and h8 seal bits and one bit per wing for home pawn with adjacent rook or advanced pawn with corner rook. This is the code's Φ after the two constant ones cancel. Rank reflection toggles each surviving knight's color. The seal corrections change by the parity of the total seals, matching the surviving knight count modulo two. The turn flip therefore complements Φ. A same-turn board flip is never used as a legal history. Resetting the frame template's turn only finds its ordinal.
* **Legal EP.** `state_key()` uses stored rights and effective EP. `fen4()` defaults to legal EP and Python uses `fen(en_passant='legal')`. Raw double-push tags may differ between paths. Both original tag-0 examples have raw a3 after a2a4 and effective EP absent. The audit found 12626 such ineffective double pushes among original seeds. A separate active-EP test retained d6 and distinguished the key from EP absent. Sealed returns, including a pawn recapturing onto its original file, are checked as legal captures. No raw-FEN parity conclusion follows.
* **Independent enumeration.** The local Python audit constructs all 16875 skeletons and their mirror permutation. It counts free knight assignments by square color, whether a White knight would check the nonmoving king, and whether a Black knight would give check. Binomial coefficients count disjoint assignments by parity and check count. Conditioning on origins, targets and empty path squares counts directed exits, including captures of the sole checker and king moves onto safe squares. The audit subtracts the supplied missing states. This reproduced reached, exits, double pushes, prepayment, merge and return counts for every selected row. The standard partial verifier skips raw merge/return reference pairs in the 17-column layout. The recount checked those pairs using both mirrors. Frame coverage and the count comparison are exhaustive. Literal move-list comparisons in the solver are spot checks.

### Gate 3 · Adversarial checks — pass on the tested cases

All new direct rules require the specified mover, victim and destination, a reached source of the original starter, legal capture, exact child, an exit from the body and a nonchecking landing. `Proof::test` requires the opposite starter's reached base, every ply legal and final state equality. A proposed detour, a search hit or an unblocked square alone cannot seed Cover.

| Original seed move | Replayed, plus the same number of mirrors | Direct matches on those sources |
|---|---:|---:|
| c2b3 / c7b6 | 922 | 677 |
| f2g3 / f7g6 | 840 | 570 |
| c6b8 / c3b1 | 1169 | 1089 |
| f6g8 / f3g1 | 582 | 550 |

For P×N, a surviving corner knight can control the vacated gate. The construction can shift the king, take the knight three hops away, complete an odd walk and undo all waits. In frame 3045 a premature h1f2 checks Kd1. In frame 3114 a1c2 checks Ke1. The audit found 299 direct matches with a hostile corner knight, including 180 early king crossings. For N×R the alternative capture is on a8 or h8, using b6 or g6. Occupied staging squares reject that route. A same-color corner knight can substitute for the capturer. An enemy corner knight can be restored during the last two waits. Eight additional occupied-corner cases including mirrors passed C++ and Python.

The adversarial run (`audit/adversarial.log`, archived by SHA-256) checked all 3513 targeted sources with their mirrors, incorrect starters, changed turns, inconsistent rights and missing victims. Ten constructed in-cage positions rejected an ignored knight check. Both engines rejected eight pinned pseudo-legal captures (`audit/pin_tests.log`, archived by SHA-256) on synthetic boards outside C0. Those tests exercise legality and domain rejection. They do not imply such slider pins occur inside the cage.

Cover uses per-job tables keyed by the fixed configuration and release class, with two exact army indices and side-to-move bitsets. The code's `pins` are immobile masks for locked knights and certain landing knights. They are distinct from chess pins. Occupancy masks exclude overlaps, unit rook steps stay on the wing, and the knight and check masks restrict legal propagation. A literal legal-move BFS on three components matched normal and forced-dense Cover bitsets for **243797** exact keys, including a checking singleton. This differential test shares the C++ legal-move engine. It does not independently expand every Cover hit.

Commute replays the opponent first after an earlier release, then the releasing side. The bounded cache uses both canonical states, move, requested starter, depth and incoming fuel with equality checks, locked buckets and preserved remaining fuel. Failure is search-budget-specific and never closes an edge. Pod B tests (`out/rules_podb.log`, archived by SHA-256) and local tests (`audit/test_rules.log`, archived by SHA-256) each exercised 800 successful and 800 failed hits across eight threads and distinct budget keys. The actual shard runs recorded no memo hits. No speed gain is attributed to memo reuse.

### Gate 4 · Forced versus assumed — pass with explicit limits

Every row satisfies `exitW + exitB = split + prepay + flood + seeds + open`. On Pod B the four closed terms sum to `4391241268 + 953761592 + 5832502604 + 145179 = 11177650643`. On physical IDs they sum to `4215234297 + 983071359 + 5983241639 + 148371 = 11181695666`. The zero-byte files agree with every row. Double pushes, merge and return geometry overlap the partition. There were 20424 and 19271 double pushes outside split, respectively. Cover misses count probes, including deferred retries. Rule counters include calls inside examples or recursive search and are not counts of exclusive seed types.

The solver's split argument displaces a nonchecking opponent knight or wing rook to an empty square outside both pawn steps. The displaced parent has the opposite parity and an interior predecessor. Its reachability uses Gate 1. The pawn steps around the reverse wait and reaches the same legal key. Prepayment removes the captured home pawn before the original interior history and flips the starting turn. A surviving home pawn never moved in that history. Its removal must preserve the allowed moves and king safety, using the fixed pawn walls, confined sliders and back-rank kings. The final knight move then lands on the vacated square. The 16 prefixes check the initial transformation. The exhaustive prepay count does not constitute a separate replay of each transformed history.

The evidence forces the ledger identities and successful recorded replays. The extension to every counted edge relies on the interior characterization, correct bulk reductions, correct indexing and legal Cover propagation. No complete per-hit predecessor trace is exported. The result concerns the pure zero-rights boundary. Starting with rights and later losing them, raw EP fibers, projected board-plus-turn sets and any unconditional full-chess parity theorem require separate arguments.

## Reproduction and evidence

Work from [the C7 directory](../../tracks/closure/c07_cr0_engine_and_shard1/). The [hash manifest](../../tracks/closure/c07_cr0_engine_and_shard1/audit/sha256.txt) records the Pod B evidence and local source. The local `audit/` directory links the original inputs while keeping its own verifier output. Run with assertions enabled.

```sh
P=/Users/computer/checkmate-work/.venv/bin/python
"$P" verify_shard.py --out-dir audit --shard-tag shard1
"$P" audit_shard1.py
"$P" audit_pins.py
clang++ -std=c++20 -O1 -Wall -Wextra -UNDEBUG audit_negative.cpp -o audit/negative
audit/negative
clang++ -std=c++20 -O2 -Wall -Wextra -UNDEBUG audit_adversarial.cpp -o audit/adversarial
audit/adversarial
./test_rules
"$P" verify_corners.py
"$P" verify_shard.py --out-dir physical --shard-tag shard1
sh audit/check_physical.sh
"$P" audit/join.py
"$P" audit/c11_check.py
```

The original Pod B solver arguments were `--frame-start 0 --frame-end 4218 --threads 6 --out-dir out --shard-tag shard1`. To regenerate the physical ledger separately, use the following commands. The existing evidence stays in place.

```sh
python3 audit/physical_build.py
clang++ -I. -O3 -std=c++20 -Wall -Wextra -UNDEBUG audit/physical.cpp -o audit/physical_runner
audit/physical_runner --threads 12 --frame-start 0 --frame-end 4218 --out-dir physical_recheck --shard-tag shard1
"$P" verify_shard.py --out-dir physical_recheck --shard-tag shard1
```

## Unified 16,875-frame reconciliation

The [single-binary Pod B sweep](c07_cr0_full_unified.md) covered **16875/16875** physical frames, IDs 0–16874, in **36.947405959 s** with 16 workers. All 11 common fields matched A3 by ID on every frame. The totals are **2079173445 reached**, **28061184465 directed exits**, **56122368930 across both starters**, **10120119148 double pushes** and **70500 sealed returns**. The unified run and the corrected four-shard join agree on the census.

Pod B python-chess 2.1.0 checked all **16875 frames, 468453 seeds and 70500 returns** before the final zero-open assertion failed. The preserved [raw ledger](../../tracks/closure/c07_cr0_engine_and_shard1/out/open_full.tsv) contains **8** misses. Local C++ and python-chess 2.0.0 verified [complete histories from both starters](../../tracks/closure/c07_cr0_engine_and_shard1/out/open_full_witnesses.tsv) for **8/8** distinct landings. The sweep covered 28061184457 exits directly or by reduction. The eight supplementary pairs bring coverage to **28061184465/28061184465**, **0 remaining**, subject to the interior and propagation premises above. This is a separate full-run cross-check and adds no edges to the shard totals.
