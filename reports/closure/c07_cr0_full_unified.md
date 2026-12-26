# C7 · Unified pure no-castling sweep · 16,875 frames

**All 28,061,184,465 directed first exits are accounted for under the stated interior and propagation premises.** The single Pod B sweep left **8** open edges. Separate, independently replayed [two-starter witnesses](../../tracks/closure/c07_cr0_engine_and_shard1/out/open_full_witnesses.tsv) close **8/8** distinct landings. **0 remain.** The original [open file](../../tracks/closure/c07_cr0_engine_and_shard1/out/open_full.tsv) is preserved at 8 lines, 1,000 bytes. The [reconciled result](../../tracks/closure/c07_cr0_engine_and_shard1/unified/reconciled.json) records both stages.

## Unified run and exact census

Pod B ran the C++20 solver once with `--frame-start 0 --frame-end 16874 --threads 16 --out-dir out --shard-tag full`. The run log (`out/full_stdout.log`, archived by SHA-256) and [stats](../../tracks/closure/c07_cr0_engine_and_shard1/out/stats_full.json) agree on 1,080 jobs, 16 workers, 36.879714582 seconds scanning, 36.947405959 seconds of solver time and 456.7303052 frames/s. Timing excludes Python verification and the later repairs.

| Field | Exact count |
|---|---:|
| Frames, inclusive IDs 0–16874 | 16875/16875 |
| Candidate boards | 2327464500 |
| Reached, White to move | 1039588159 |
| Reached, Black to move | 1039585286 |
| Reached | 2079173445 |
| White moves exiting | 14030626907 |
| Black moves exiting | 14030557558 |
| Exits, single-count denominator | 28061184465 |
| Both starters by symmetry | 56122368930 |
| Double pushes | 10120119148 |
| Merge geometry | 1168669028 |
| Sealed returns | 70500 |
| Split | 10120054822 |
| Prepay | 2387651540 |
| Cover hits | 15553009642 |
| Cover misses | 469972 |
| Seeds | 468453 |
| Closed in sweep | 28061184457 |
| Open in sweep | 8 |
| Closed after witnesses | 28061184465 |
| Remaining | 0 |

The frame ledger (`out/frames_full.tsv`, archived by SHA-256) contains 16,875 consecutive data rows, without sampling, duplicates or omissions. The local reference (`reference.tsv`, archived by SHA-256) is byte-identical to A3’s original frame table (`a03_audit_cr0_odd/logs/frames.tsv`, archived by SHA-256). Their SHA-256 is `a59ddf6b7cbf1c62092c5a223cd688d52c355ab2e8120b0e74f5f02b10dde6d5`. Joining by explicit ID, all 11 shared fields agree digit for digit in every row. All A3 reference residuals are zero. A3's residual concerns its raw-field scan and differs in meaning from C7's bounded pairing misses.

The [recount](../../tracks/closure/c07_cr0_engine_and_shard1/unified/reconcile.log) also matched A3's census log (`a03_audit_cr0_odd/logs/census.log`, archived by SHA-256) overall and by seal count. A separate Python calculation counted free-knight placements by square color, check constraints and occupancy, then conditioned on each possible move. It matched the per-frame reached, exit, double-push, merge, return and prepayment counts.

| Seals | Frames | Reached | Directed exits | Sweep misses |
|---:|---:|---:|---:|---:|
| 0 | 5625 | 2070979965 | 27953119215 | 0 |
| 1 | 9000 | 8191230 | 108035550 | 8 |
| 2 | 2250 | 2250 | 29700 | 0 |

**A3 prose caveat.** The [A3 report, §4.1](../phase3/a03_astra_hostile_audit_cr0_odd_parity.md) labels the zero- and one-seal static legal counts 2074013125 and 8193750 as reached. The source increments legal before excluding double checks and zero-indegree states. Subtracting 3032500 and 660 from the first, and 2250 and 270 from the second, gives the reached values above. A3’s overall reached total and frame data agree exactly.

Every frame satisfies `exitW + exitB = split + prepay + flood + seeds + open`. Globally,

```text
10120054822 + 2387651540 + 15553009642 + 468453 + 8 = 28061184465
```

The unified and [corrected four-shard](c07_cr0_shard1.md) ledgers agree on every census row, split total and prepayment total. The unified run has 2,365 more Cover hits, 2,373 fewer seeds and eight more initial misses. These differences cancel. Seed selection and propagation depend on which positions share a job and their order. Seed counts are engine diagnostics, outside A3's census. The unified counters also record 3,596 pawn-rule successes, 5,160 rook-rule successes, and 10 successful hits, zero failed hits and 1,208 misses in the commute cache.

## Verification before repair

The Pod B log (`out/verify_full.log`, archived by SHA-256) and [verified JSON](../../tracks/closure/c07_cr0_engine_and_shard1/out/verified_full.json) show that python-chess **2.1.0** completed **16875/16875** frame checks, **468453/468453** seed source moves and opposite-base suffix replays, **70500/70500** returns, 94 dual-starter regressions and 16 prefixes. All example tags 0–14 were covered. The verifier wrote `closed: false` and then failed its final zero-open assertion with `AssertionError: unresolved edges`. The original run did not pass that assertion.

A local C++ replay (`unified/replay.log`, archived by SHA-256) checked all 468,453 seeds, including 17,098,298 suffix plies, opposite bases, starter parity, mirror parity and physical-frame multiplicities. Of the suffixes, 121,487 began on an initial array. Local python-chess **2.0.0** independently checked all 70,500 unique sealed returns, comprising 35,250 each of `b3a4` and `g3h4`, with 35,252 normalized starter-0 and 35,248 starter-1 records.

## The eight edges and their repair

The original rows use White-mover scan IDs. For starter 0 the physical frame is the scan ID. For starter 1 it is the rank-reflected, color-exchanged frame. Applying this involution reproduces exactly the eight nonzero physical `open` entries. All source and target positions are valid. Each release is a legal pawn capture of a Black knight, outside the cage at the landing, with neither king in check there.

| Scan ID | Starter | Physical ID | Release | White-start plies | Black-start plies |
|---:|---:|---:|---|---:|---:|
| 10383 | 0 | 10383 | f2g3 | 73 | 84 |
| 10405 | 1 | 13190 | c2b3 | 97 | 68 |
| 10404 | 0 | 10404 | c2b3 | 71 | 86 |
| 10382 | 1 | 13181 | f2g3 | 87 | 62 |
| 11031 | 0 | 11031 | f2g3 | 77 | 88 |
| 11030 | 1 | 16556 | f2g3 | 91 | 66 |
| 11053 | 1 | 16565 | c2b3 | 101 | 72 |
| 11052 | 0 | 11052 | c2b3 | 75 | 90 |

**Why the search missed them.** The surviving Black corner knight guards the vacated square. On the actual landing, `h1f2` checks the king on d1 or `a1c2` checks the king on e1. White's only knight is sealed at a8 or h8. Its two jump destinations are occupied by enemy pawns. The special detour in `captureRule` requires a quiet White knight wait, so it has no candidate. The ordinary king walk cannot enter the guarded square. The diagnostic replay (`unified/witness.log`, archived by SHA-256) reproduced failure of the complete `direct()` fallback and depth-3 `commute()` on each row. All eight exhausted the 20-unit fuel budget. A bounded miss conveys no negative reachability result.

**Construction.** Both queens are gone. Place the White king on the other central back-rank square in the opposite-starter base. This toggles Φ and lets the surviving Black knight leave its corner without checking. Make the same pawn capture. Use the free White rook to wait while the knight travels three hops away. The White king makes a five-move circuit through the released square while the free Black rook waits. Reverse the knight route with White rook waits, then move the White king to its target square. The 21-ply suffix for scan 10383 is

```text
f2g3 h1f2 a1b1 f2e4 b1a1 e4f6 e1f2 a8b8 f2e3 b8a8 e3f3
a8b8 f3f2 b8a8 f2e1 f6e4 a1b1 e4f2 b1a1 f2h1 e1d1
```

The [witness TSV](../../tracks/closure/c07_cr0_engine_and_shard1/out/open_full_witnesses.tsv) retains the original five fields in order, then the physical ID, opposite base, repair suffix and **both complete UCI games**. Each begins on the orthodox array with zero castling rights and the indicated starting turn. The original starter's game reaches the recorded source and makes its exit. The other game legally reaches the alternate base before the suffix. The independent Python replay (`unified/witness_replay.log`, archived by SHA-256) checked all 16 games, 1,288 plies, and all 16 reflected games, another 1,288 plies. It verified every move, cage membership through the designated source or base, turn, rights, and identical final placement and EP. No raw EP field survives at any of these eight landings.

## Scope and reproduction

The eight pairs stand on complete legal histories. The remaining bulk result still uses the prior directed interior reachability characterization, the split and prepayment reductions and correctness of Cover propagation. The graph starts with no castling rights. Its key retains legal en passant and omits move counters and history-dependent draw rules. Neither a raw-FEN theorem nor a result for unrestricted castling histories or board-only parity follows from this check.

From the [C7 workspace](../../tracks/closure/c07_cr0_engine_and_shard1/), the following commands replay the evidence without rerunning the unified sweep or modifying its raw files. The [manifest](../../tracks/closure/c07_cr0_engine_and_shard1/unified/manifest.sha256) records the inputs and witnesses.

```sh
P=/Users/computer/checkmate-work/.venv/bin/python
clang++ -I. -std=c++20 -O2 -Wall -Wextra -UNDEBUG unified/witness.cpp -o unified/witness
unified/witness > unified/witness.log
"$P" -B unified/check_witnesses.py --publish > unified/witness_replay.log
"$P" -B unified/check_witnesses.py
clang++ -I. -std=c++20 -O3 -Wall -Wextra -UNDEBUG unified/replay.cpp -o unified/replay
unified/replay > unified/replay.log
"$P" -B unified/reconcile.py > unified/reconcile.log
LC_ALL=C shasum -a 256 -c unified/manifest.sha256
```
