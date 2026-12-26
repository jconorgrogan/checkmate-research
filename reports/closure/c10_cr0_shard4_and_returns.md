# C10 — Shard 4 and sealed-pawn boundary closure

**26 December 2026 · Closed within scope, conditional on the inherited P2-12 interior characterization.**

## 1. Cross-platform verification

Every numerical field in `verified.json`, `status.json`, `boundary.json`, and `returns.json` was compared across local macOS and RunPod Pod B, both execution logs were reconciled, and the compiler logs and open-root files were checked directly.

| Metric | macOS | Pod B |
|---|---:|---:|
| Compiler | Apple clang++ 16 | g++ 13.3.0 |
| Parallelism | std::thread | OpenMP |
| Shard threads | 6 | 6 |
| python-chess | 2.0.0 | 2.1.0 |
| Compiler warnings/errors | 0/0 | 0/0 |
| Shard jobs | 665 | 665 |
| Shard runtime | 24.8289 s | 4.19201 s |
| Returns runtime | 1.24566 s | 0.265225 s |
| Boundary runtime | 7.82969 s | 1.61666 s |
| Open-root file lines | 0 | 0 |
| Open-root file bytes | 0 | 0 |

All shared counts, ranges, verification classes, and closure flags agree exactly. The synchronized Pod B directory (`out_pod_b/`) contains summary files and logs (`verified.json`, `status.json`, `boundary.json`, `returns.json`, `open_shard4.tsv`, `compiler.log`, `run.log`, `python.log`).

Local verified results (`out/verified.json`, archived by SHA-256) · Pod B verified results (`out_pod_b/verified.json`, archived by SHA-256) · Pod B execution log (`out_pod_b/run.log`, archived by SHA-256)

## 2. Exhaustive Shard 4 census

| Quantity | Both runs |
|---|---:|
| Inclusive frame range | 12,657–16,874 |
| Frames reconciled | **4,218/4,218** |
| Reached source states | 2,396,992 |
| White-start exits | **31,925,851** |
| Both-starter directed edges | **63,851,702** |
| Double pushes | 12,262,446 |
| Sealed-pawn returns | 17,623 |
| Split-push certificates | 12,254,963 |
| Home-pawn prepayments | 1,936,571 |
| Cover-propagated edges | 17,688,254 |
| Explicit proof seeds | 46,063 |
| Open roots | **0** |

The disjoint certificate partition reconciles exactly:

$$
12,254,963 + 1,936,571 + 17,688,254 + 46,063 = 31,925,851.
$$

All 4,218 individual local frame rows have zero open roots.

### Capture bottlenecks

| Normalized move | Shard edges | Explicit local seeds |
|---|---:|---:|
| `c2b3` | 47,048 | 356 |
| `f2g3` | 65,806 | 413 |
| `c6b8` rook capture | 24,824 | 360 |
| `f6g8` rook capture | 8,819 | 199 |

The additional 55 historical Shard 4 failures matched final proof-seed records individually, including source, move, target, frame, and starter:

| Former failure | Repaired |
|---|---:|
| `g5h7` | 15/15 |
| `g6h8` | 25/25 |
| `h6g8` | 15/15 |
| **Total** | **55/55** |

Frame ledger (`out/frames.tsv`, archived by SHA-256) · Proof seeds (`out/seeds.tsv`, archived by SHA-256)

## 3. Methodology and proof audit

### Interior membership and enumeration

`solve.cpp` enumerates the permitted knight placements for each fixed pawn, rook, king, queen, and seal configuration. It excludes collisions, illegal nonmoving-king checks, double checks, and the identified zero-indegree exceptions.

Black moves are normalized through rank reflection, colour exchange, and turn reversal. Frame selection is applied to the original frame ID.

The inherited P2-12 characterization supplies interior reachability. The 930 excluded positions matched the A03 reference set exactly. The A03 frame ledger and A+ reference export matched byte for byte.

### Direct constructions

`routes.hpp` handles the pawn-capture obstruction (`c2b3`/`f2g3`) through reverse search over the released king and surviving corner knight. The rook-capture construction (`c6b8`/`f6g8`) uses an alternative capture square, knight routing, and reversible waits. `delay_box` postpones blocking pawn moves and associated seal or rook movements where required.

`cert.hpp` accepts a proposed construction only after checking the opposite-starter base, replaying every move legally, and matching the exact effective state key. Temporary board manipulation during candidate generation confers no proof credit.

The archived 84 pure regressions supply replayed seeds. The ten standard-chess games remain separate from pure closure.

### Memoization and propagation

Direct and commute searches cache successes and failures using the exact source state, move, desired starter, depth, and fuel. Search misses do not grant coverage.

`cover.hpp` propagates certified landings through legal quiet knight and unit rook moves while enforcing occupancy, fixed-piece constraints, and king safety. Sparse and dense propagation use the same admissibility conditions.

The 46,063 explicit seeds were independently replayed. The 17,688,254 propagated edges depend on the correctness of these transition reductions.

The split-push and prepayment categories likewise use constructive reductions. Python verifies their representative applications and all sixteen prepayment prefixes.

## 4. Global sealed returns and raw-EP boundary

| Quantity | Both runs |
|---|---:|
| Sealed-pawn return witnesses | **70,500/70,500** |
| Standalone return cycles | 70,500 |
| Standalone return leaks | **0** |
| Double pushes by White | 5,060,070,182 |
| Double pushes by Black | 5,060,048,966 |
| Total double pushes | **10,120,119,148** |
| Effective EP opportunities | **0** |
| Ordinary merge candidates | 1,168,669,028 |
| Fast reversible shuttles | 1,168,659,692 |
| Explicit clearing cycles | 77,632 |
| Delayed-push repairs | **1,424** |
| A₊(R3) | **780** |
| Raw-EP leaks outside A₊ | **0** |

The candidate partition reconciles exactly:

$$
1,168,669,028 + 70,500 = 1,168,659,692 + 77,632 + 1,424 + 780 = 1,168,739,528.
$$

### A03-06 sealed-pawn returns

`boundary.hpp` records both histories beginning before the first pawn capture (`a2xb3, b3xa4` & mirrors). Each witness contains the two captures, intervening legal moves, and a clearing cycle.

| Original return move | Verified edges |
|---|---:|
| `b3a4` | 17,623 |
| `g3h4` | 17,629 |
| `b6a5` | 17,627 |
| `g6h5` | 17,621 |
| **Total** | **70,500** |

All witnesses reach the same empty-field landing from the two certified bases.

### Independent double-push recount

An additional independent Python combinatorial audit was performed across all 16,875 frames. The calculation grouped available squares by colour and knight eligibility, counted disjoint placements with parity constraints, reserved required clear squares, and forced the appropriate captured knight for sealed returns.

It reproduced **every frame's** White double pushes, Black double pushes, ordinary merges, and sealed returns exactly. Across 224,100 frame, side, and home-pawn combinations, no opposing pawn could attack the skipped square, independently supporting the effective-EP invariant underlying the C++ output (`effective_ep = 0`).

### Independent A+ predecessor audit

All 780 complete reference tuples in `a_plus_r3_cleanroom.tsv` matched byte for byte against `out/raw.tsv`, and candidate last moves were enumerated using `python-chess`. Every position admitted its specified single-push and double-push predecessor. The only additional locally legal candidates were:

- 100 `b3a4` queen uncaptures.
- 100 `g3h4` queen uncaptures.

Each reconstructed parent still contained all sixteen opposing pieces, although its displaced pawn necessarily required an earlier capture, so all 200 candidates are unreachable. The 780 reference cases comprise 388 White moves and 392 Black moves.

Boundary results (`out_pod_b/boundary.json`, archived by SHA-256) · Return results (`out_pod_b/returns.json`, archived by SHA-256) · Return witnesses (`out/returns.tsv`, archived by SHA-256)

## 5. Independent python-chess verification

The Pod B verifier completed under `python-chess 2.1.0`, and the local verifier completed under `python-chess 2.0.0`, with identical verified counts:

| Verification | Passed |
|---|---:|
| Pure A3 regressions | 84/84 |
| Standard-game regressions | 10/10 |
| Combined regressions | **94/94** |
| Prepayment prefixes | **16/16** |
| Exit classes and special tags | 15/15 |
| Explicit shard seeds | 46,063 |
| Unique sealed-return witnesses | 70,500 |
| Double-push samples | 31,500 |
| Explicit ordinary boundary records | 9,336 |
| A+ pairs | 780 |
| Immediate legal replies | 20,278 |

The double-push census is exhaustive through C++ masks and the independent combinatorial recount. `python-chess` supplied representative double-push replay and complete verification of the explicit records.

Pod B Python log (`out_pod_b/python.log`, archived by SHA-256)

## 6. Gate 1–4 decisions

| Gate | Verdict | Qualification |
|---|---|---|
| **1 — No smuggled premises** | **PASS, conditional** | Legal seed and return replay confirmed. Interior reachability explicitly depends on P2-12. |
| **2 — Prose-to-code lock** | **PASS** | Exact ledger reconciliation, mutually exclusive certificate counts, and independently reproduced boundary counts. |
| **3 — Adversarial verification** | **PASS** | All 55 previous `g5h7`/`g6h8`/`h6g8` failures repaired, all 780 predecessor cases audited, both platform summaries matched. |
| **4 — Forced versus posited scope** | **PASS** | Shard 4 and the specified global boundary checks close within their stated premises. |

### Scope exclusion

C10 does not independently establish:

- General exit closure for Shards 1–3 (frames 0–12,656).
- The inherited P2-12 interior reachability characterization.
- Full-chess castling-history closure.
- The global board-plus-turn parity theorem.

The global raw-field classification has zero residual outside the specified A+ set. Applying its clearing cycles to establish opposite raw reachability elsewhere still requires legal pairing of the corresponding bases.

**Final disposition — C10 CLOSED within scope (conditional on inherited P2-12 interior reachability).**
