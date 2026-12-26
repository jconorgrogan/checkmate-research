# C9 · Pure no-castling cr=0 boundary closure · Shard 3/4

**[T[int]] SHARD 3/4 CLOSED** — **4,219 / 4,219 frames**, **7,447,555,230 / 7,447,555,230 exits closed**, **`open_roots = 0`**.

This result covers physical frame IDs **8,438 through 12,656 inclusive** in the pure no-castling boundary of \(V_{0,\mathrm{leg}}\). Both histories start with zero castling rights. The proof uses the prior P2-12/C0 interior reachability characterization. Shards 1, 2 and 4 lie outside C9. Full-chess histories reaching `cr=0` after starting with castling rights remain a separate obligation.

## Frame and exit reconciliation

The local audit joined `out/frames.tsv` to `reference.tsv` by frame ID. The ledger has 4,220 lines including the header. Its 4,219 distinct IDs equal the requested interval exactly, with no omissions, duplicates or extra rows. The entries follow reference order, so the last row alone does not identify the maximum ID. All first 11 fields matched in every row, including `boards` against `candidates` and `ret` against `return`. Every selected reference residual and every ledger `open` value was zero. `out/open_shard3.tsv` has **0 bytes and 0 lines**.

| Census | White to move | Black to move | Total |
|---|---:|---:|---:|
| Reached positions | 274,731,890 | 274,704,448 | 549,436,338 |
| Exits | 3,724,606,923 | 3,722,948,307 | 7,447,555,230 |
| Double pushes (`dp`) | 1,183,916,820 | 1,282,317,002 | 2,466,233,822 |

The ledger contains 614,867,373 candidate boards. The solver reports `both = 14,895,110,460` by doubling the exit total for the two starters. The closure denominator is the single exit total.

Each frame independently satisfies `exitW + exitB = split + prepay + flood + seeds + open`. The closed portion sums as follows.

| Disjoint closure category | Exits |
|---|---:|
| `split` · double pushes certified by two single pushes with a reversible wait | 2,466,213,823 |
| `prepay` · knight captures of home pawns covered by the prefix construction | 598,848,463 |
| `flood` · previously certified positions reached by Cover propagation, called `propagated` in verified.json | 4,382,348,778 |
| `seeds` · freshly certified starting points for propagation | 144,166 |
| **`exits_closed`** | **7,447,555,230** |

The solver counts `dp`, `merge` and `ret` as move properties before assigning closure categories. Of the 2,466,233,822 double pushes, 19,999 continued past the split shortcut. The 446,149,256 mergeable edge pushes and 23,266 sealed returns already occur in the exit ledger. Adding those counts again would double-count edges.

## Execution and independent checks

The supplied Pod B run record identifies 32 vCPUs, 128 GB RAM, g++ 13.3.0 and exit code 0. `out/compiler.log` is empty, with zero warnings and zero errors. `out/run.log` records **28.0497 s** of solver time with `OMP_NUM_THREADS=6`, 336 jobs and 7,142 / 7,142 normalized scans. It records `commute_calls = 168`, `memo_hits = 8` and `negative_hits = 0`. The timer covers the solver, excluding compilation and Python verification.

`out/status.json`, `out/verified.json` and the final `out/python.log` entry agree on the shard totals. The independent Pod B verifier used **python-chess 2.1.0** and reported **`"closed": true`**.

| Evidence | Observed result |
|---|---|
| `regression.tsv` and `cases.tsv` | 94/94 dual-starter regressions passed, including 84 pure E cases and 10 standard G cases |
| `prefixes.tsv` | 16/16 passed across eight pawn files and two starters |
| `examples.tsv` | 30/30 passed, one for each normalized starter for every tag in `[0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14]` |
| `returns.tsv` | 23,266/23,266 passed, with normalized starter counts `Counter({'1': 12688, '0': 10578})` |
| `seeds.tsv` | 144,166/144,166 source edges and opposite-starter suffixes checked from their certified interior bases |
| Local `out/rules.tsv` and `out/rules.log` | 74/74 full dual-starter rule replays passed in C++ and python-chess 2.0.0, comprising 37 cases and their 37 color mirrors |

The post-sync audit recounted every seed by physical frame and matched each row's `seeds` value. It replayed the 30 examples and all 23,266 distinct returns locally, assigned the returns to physical frames and matched every `ret` value. The returns comprised 6,347 `b3a4` and 16,919 `g3h4` moves. It also rechecked the regressions, prefixes and local rule replays. The full seed replay above is the Pod B verification. The exhaustive edge count comes from enumeration, exact reductions and propagation. Python checked the emitted certificates without expanding billions of individual histories.

## Implementation relevant to closure

- **Pawn takes knight.** For `c2b3` or `f2g3`, a surviving corner knight can guard the square the king needs. The construction delays that knight's arrival, lets the king complete its odd walk and restores the knight and king with legal moves. File reflection supplies the other wing.
- **Knight takes rook.** For `c6b8` or `f6g8`, the alternative history captures the rook on the opposite-colored corner, a8 or h8. The knight routes back to b8 or g8 while Black shuttles. Both rules require a reached opposite-starter base, legal replay and exact equality of piece placement, turn, castling rights and effective en passant. Failed candidates fall through to further search.
- **Commutation and caching.** After moving White's release earlier, `commute()` now replays Black's move and then White's. It requires the exact target. Each OpenMP job owns a bounded memo of up to 16,384 entries keyed by the full source state, move, wanted starter, depth and incoming fuel. The source and move determine the target. Hits restore remaining fuel. A failed bounded search cannot seed Cover or prove nonreachability.
- **Indexing.** `Axis::idx` asserts that the unlocked knight mask is nonzero before each rank lookup. This guards against the index 64 returned by a zero-input trailing-zero count. Assertions remain enabled.
- **Sharding.** The inclusive filter applies to physical ledger IDs. The Black-to-move contribution uses starter 1 in the color-swapped, rank-reflected frame. Moves and positions retain White normalization while certificate IDs identify physical frames. This explains the 7,142 normalized scans for 4,219 physical frames and supplies the color mirrors of both pairing rules.

## Gates 1–4

| Gate | Finding | Evidence and limit |
|---|---|---|
| 1 · Premises | Conditional on P2-12/C0 | The solver uses the existing interior characterization, starter parity and Eden exclusions. This run does not independently establish the interior theorem. |
| 2 · Proof and implementation | Pass for this shard | All 4,219 frame rows reconcile exactly. The four disjoint closure counts exhaust the exits, with no unproved edge credited through a failed search. |
| 3 · Adversarial checks | Pass for the stated checks | Both engines passed the archived cases and prefixes. Python verified the emitted examples, sealed returns and seeds. The 74 local rule replays are separate evidence. |
| 4 · Scope | **[T[int]] Shard 3/4 closed** | Pure no-castling `cr=0` boundary of \(V_{0,\mathrm{leg}}\), frames 8,438–12,656 only. No conclusion follows for the other shards or for full-chess castling histories from the ten standard regressions. |

The [shard directory](../../tracks/closure/c09_cr0_shard3/) contains the [runner](../../tracks/closure/c09_cr0_shard3/run_shard3.sh), [solver](../../tracks/closure/c09_cr0_shard3/solve.cpp), [pairing rules](../../tracks/closure/c09_cr0_shard3/cert.hpp), [Cover implementation](../../tracks/closure/c09_cr0_shard3/cover.hpp), [verifier](../../tracks/closure/c09_cr0_shard3/verify.py) and output files (`out/`, archived by SHA-256).
