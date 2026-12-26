# C11 · Pure no-castling closure and checkmate audit

26 December 2026 · **[T[int]] computer-assisted result** for the legal-position graph with zero castling rights from both roots.

| Quantity | Result |
|---|---:|
| White-start-only positions, \(\lvert U_{0,\mathrm{leg}}\rvert\) | **2,079,173,445** |
| \(\lvert R_{0,\mathrm{leg}}(s_0)\rvert\bmod 2\) | **1** |
| Checkmates in \(U_{0,\mathrm{leg}}\) | **0** |
| White-start first exits | 28,061,184,465 |
| First exits across both starters | 56,122,368,930 |
| Checking White-start exit edges | 790,590,275 |
| White-start exit edges ending in shared checkmate | **26,467,750** |
| Unresolved edges after C11 | **0** |

**The four zero-open shard files do not certify the union.** Their BTM ownership conventions differ. I used the physical-frame full run, reproduced its census locally, verified the locally regenerated anchors and closed the eight misses with literal histories from both starters. The result has no outstanding shard, seed-file or castling-corridor assumption. It is a computational proof with the code and arithmetic checks below, not a formally verified proof. The mate-edge count counts directed edges, not distinct landing positions. No count of all reachable checkmates is inferred.

[Result JSON](../../tracks/closure/c11_cr0_exterior_closure/turn2/result.json) · Closed physical frame ledger (`turn2/closed_frames.tsv`, archived by SHA-256) · Audit totals (`turn2/verified_ledger.json`, archived by SHA-256) · Eight repairs plus one shared mate (`turn2/games.tsv`, archived by SHA-256) · [Reproduction](../../tracks/closure/c11_cr0_exterior_closure/turn2/README.md)

## Shard forensics

Every supplied shard row has a distinct ID in the advertised inclusive interval. The four ID sets form an exact partition of 0–16874. C8 begins at 5400 and ends at 7883 because its output loop filters S4's unsorted reference stream. C9 likewise ends at 12554. Both sequences match that filtered stream exactly. The full ledger, C10 boundary ledger and standalone return ledger each contain every ID exactly once.

| Shard | IDs | Reported reached | Physical reached | Physical exit edges | Physical sealed returns |
|---|---|---:|---:|---:|---:|
| C7 | 0–4218 | 830,156,554 | **830,124,464** | 11,181,695,666 | 15,334 |
| C8 | 4219–8437 | 697,215,651 | 697,215,651 | 9,400,007,718 | 14,277 |
| C9 | 8438–12656 | 549,436,338 | 549,436,338 | 7,447,555,230 | 23,266 |
| C10 | 12657–16874 | 2,396,992 | 2,396,992 | 31,925,851 | 17,623 |
| **Total** | **16,875** | **2,079,205,535** | **2,079,173,445** | **28,061,184,465** | **70,500** |

Let \(M\) reflect ranks and exchange colors, including the corner-knight colors. Let \(T_s(i)\) denote the normalized White-move scan of frame \(i\) for starter \(s\). A White-start physical frame needs \(T_0(i)+T_1(M(i))\). [C7 solve.cpp](../../tracks/closure/c07_cr0_engine_and_shard1/solve.cpp) lines 318–325 and 349–363 select only the normalized ID interval on partial runs and use `second=full?j:i`. The partial ledger explicitly labels its second column `mirror_btm`. It therefore contains \(T_0(i)+T_1(i)\). C8 uses `ledgerId`, C9 `physical`, and C10 `realId` to select physical owners, scanning outside the interval as needed. Their WTM and BTM fields agree exactly with the full physical reference. The engines and underlying constructive header agree byte for byte. The frame headers differ in threading includes. The pairing strategies, caching and seed discovery differ. Pairwise source diffs (`turn2/diffs.patch`, archived by SHA-256) · Diff summary (`turn2/diffs.tsv`, archived by SHA-256)

For C7's interval S, 1,058 IDs lie in both S and M(S). The remaining **3,161 omitted BTM halves** carry 249,273,192 states. The **3,161 duplicated BTM halves** carry 249,305,282. Their difference is **+32,090**. The duplicates fall in C8, C9 and C10 in counts 1,375, 628 and 1,158. For example, BTM 360 (258 states) is omitted and BTM 4770 (288) appears twice. There are 4,189 nonidentity assignments in S, of which 2,490 change the row's reached count. Some reassigned counts coincide or cancel within S.

All 3,161 crossing pairs (`turn2/crossings.tsv`, archived by SHA-256) · All 16,875 row assignments and deltas (`turn2/ownership.tsv`, archived by SHA-256)

| Metric | Naive shard sum | Physical full run | Naive minus physical |
|---|---:|---:|---:|
| First exits | 28,057,139,442 | 28,061,184,465 | −4,045,023 |
| Double pushes | 10,296,127,272 | 10,120,119,148 | +176,008,124 |
| Merge candidates | 1,052,211,315 | 1,168,669,028 | −116,457,713 |
| Sealed returns | 57,632 | 70,500 | −12,868 |

I rebuilt the involution independently from the wing, queen, rook and king loops. The rescan stores each normalized starter separately. Recombining those halves reproduces the reported and physical rows through split and prepayment counts. C10's boundary rows match the physical double pushes, merges and returns for every ID. Standalone return rows have only return and cycle counts populated, and agree for every ID. Each boundary partition balances with zero leaks. That raw-EP audit is distinct from the argument for legal-key backward closure.

### Why eight misses survived the C7 full run

| Move | Normalized ID → physical ID, starter 0 | Normalized ID → physical ID, starter 1 |
|---|---|---|
| f2g3 | 10383 → 10383, 11031 → 11031 | 10382 → 13181, 11030 → 16556 |
| c2b3 | 10404 → 10404, 11052 → 11052 | 10405 → 13190, 11053 → 16565 |

These are four C9 and four C10 physical edges, separate from the C7 ownership error. In each position one black knight guards the released king square from the near corner. The other is the pawn's victim. C7’s trapped-knight branch requires a noncapturing White knight wait after the black rook returns. White’s sole knight is on a8 or h8 and both its destinations hold black pawns. It has captures but no quiet move. A quiet wait with the guard still in place leaves the king blocked. C9 postpones placing the guard, C10 searches backward with the king and guard, and C11 finds a legal sequence before returning that knight to the corner. The direct source probes (`turn2/probe.log`, archived by SHA-256) reproduced eight C7 direct and commutation misses. C9 and C10 each solved all eight directly. Python verified both sets and C11's eight certificates (`proofs_full.tsv`, archived by SHA-256). C11 found two walks and reused six paths after replay. All eight have zero landing mates. The saved games append both root-to-base paths to the source, move, landing and opposite suffix.

The C10 commutation fallback and S4's original routine try the mover's restoration before the opponent's. After a White exit Black must move first. C7–C9 have the correct order. I fixed that inherited order in C11 and obtained identical eight repairs. This defect can lose a search opportunity. Legal replay prevents an illegal tail from proving closure.

## Gate 1 · Ancestors and the interior

Use exact piece placement, side to move, zero rights and only a legally capturable EP square. Denote the two reach sets by W and B, their intersection by P and the difference W minus B by U. The initial boards differ only in turn. Clocks, repetition and automatic draws are outside the graph.

**Ancestor restriction.** At a cage endpoint all sixteen pawns remain, so no pawn was captured or promoted. The twelve inner home pawns never moved. The bishops survive boxed and the queen and king cannot move while the queen survives. Once the queen is captured the king can only toggle d/e. An edge pawn can only be home, one step ahead or one capture inward on its third rank. On an unsealed wing the rook is confined to the corner and its two possible neighbors. For a sealed a1 wing the knight at a1 could only have entered via b3, since c2 is permanently occupied. The rook therefore went to b1 before the seal. After a2xb3 neither can leave. Reflection gives the other wings. Every seal must have captured a knight since no other opposing man could reach the capture square. The final knight counts exhaust exactly those losses. Thus no additional knight capture or temporary departure from the geometry occurred. Returning a sealed pawn to its original file on rank four cannot restore this geometry. This argument concerns histories from the two roots.

**Lock.** XOR the dark/light square bits of all surviving knights (a1 is zero), both king-on-d bits, four wing bits, the a1 and h8 seal flags and the Black-turn bit. A wing contributes one for home pawn with adjacent rook or once-pushed pawn with corner rook. Each legal internal move toggles the board sum and the turn. For a seal the wing bit drops and the captured knight's square color cancels the corresponding seal correction. A stationary-queen capture is a knight hop. The roots therefore have different invariant values. The rank-and-color involution also exchanges turns. It maps the two reachable sets onto each other and has no fixed key.

**Reachability.** I reran the separate P2-12 directed BFS locally across 480 strata from the White root, using Clang relaxed atomic builtins in place of unavailable `std::atomic_ref` and initialized scratch slots. It ranks free White knight combinations, removes those slots and ranks Black combinations in the remainder. Reversible moves stay inside a stratum. Pawn progress, seals and queen losses seed later strata. The BFS log (`turn2/interior.log`, archived by SHA-256) records 2,327,464,500 candidate boards and 2,082,209,125 legal Phi-zero states. Subtracting 3,034,750 unreachable double checks and 930 zero-indegree states leaves **2,079,173,445**. The directed traversal found exactly that set, with no other misses, 1,039,588,159 WTM and 1,039,585,286 BTM. The excluded FEN set agrees exactly with S4. Thus the base test used for the proofs is justified by forward reachability, not just local retraction.

## Gate 2 · Complete boundary cover

The local instrumented rescan (`turn2/rescan.log`, archived by SHA-256) ran C7 on six CPU threads with assertions enabled in 449.05 seconds. It checked the inverse knight and rook coordinates on every cover query. For each original frame, the placement enumeration chooses disjoint free knights from the empty squares, with fixed corner knights included. Nonmoving-king checks, moving-king double checks and excluded positions are rejected. The surviving mover is determined by the invariant. The second orientation comes from the legitimate color, rank **and turn** involution.

Only pawns and captures exit. Quiet knight hops, wing rook steps and safe king toggles stay inside. A knight taking a stationary queen stays inside. A home edge single stays inside, as does a diagonal edge capture that seals the corner with the rook adjacent and a knight in the corner. Other captures break material or geometry. Under single check nonking moves must take the checking knight. The king can capture on its alternate square only when safe. No opposing pawn is on the necessary rank for effective EP on the first double push. These facts justify the masks for both ordinary and checked parents. The four certificate classes below and the repairs partition the exits.

| Certificate class | Directed edges | Justification |
|---|---:|---|
| Double push split | 10,120,054,822 | Displace a nonchecking black knight or wing rook, then single, undo, single. |
| Home pawn prepayment | 2,387,651,540 | Begin with one of 16 verified prefixes, then replay the original cage path with one home pawn absent. |
| Propagated cover | 15,553,009,642 | Legal paths from shared seeds. |
| Replayed local anchors | 468,453 | Exact source and opposite-base tests, legal move and suffix, identical legal key. |
| C11 repairs | 8 | Both histories replayed from the initial boards. |
| **Total** | **28,061,184,465** | **No remainder** |

For a split the parent is check-free. Change turn, displace the black man to an empty square away from the intermediate and final pawn squares, and return to White to move. This base has the opposite parity. The actual displacement supplies a cage predecessor and the resulting position is check-free, so the BFS criterion applies. The two single pushes and reverse move preserve king safety. For prepayment the victim must have stayed home throughout the original history. The prefix reaches the initial placement minus that pawn with the required turn. Deleting it from the subsequent history cannot create an attack on either king. Neither bishop has a diagonal to the far king, opposite central pawns still block a queen file, wing rooks cannot bear on the far king, and no other man gains a line attack. The cage path never uses the occupied home square. The final knight capture becomes a quiet hop to precisely the same key. These arguments also cover moves giving check or mate.

Within a cover job the pawn configuration, queens, kings and seals are fixed. The release index distinguishes displaced pawns, king changes, knight captures of fixed men and any changed corner locks. Ordinary knight loss can share a table because both complete rook and knight sets are coordinates. A fixed captured man's square occupied by the arriving knight is locked where required. The axis build checks exact rank inversion and adjacency. Fixed pieces and locked knights are excluded from free placements. Castle rights are zero and the propagated moves create no EP. Only quiet knight hops and single orthogonal rook steps are used. Each successor must avoid both armies' occupied squares and leave the mover safe. Slider rays to the far king are checked without optional blockers. Black knights checking White are excluded from the free axis, and Black cannot propagate through a surviving White knight check. These conservative restrictions can reduce the cover. They cannot add an illegal witness. Sparse expansion and dense bitset propagation use the same adjacency and occupancy constraints. A seed reaches the identical key from both starters, so every legal suffix remains shared.

The original Pod seeds were unavailable and the short Pod verify_full.log alone gives no completed seed audit. The local run reproduced all eight open rows and all 70,500 return rows as multisets. It matched **every** full-ledger field through prepayment and every open count. In 278 frames (`turn2/attribution.tsv`, archived by SHA-256) the allocation of anchors versus propagated hits differed by at most three, offsetting exactly within each frame. For example, frame 17 has 52 Pod seeds and 54 local seeds. The total anchor count is identical. The local cover-miss counter was 470,026 versus 469,972 and pawn-rule counter 3,640 versus 3,596. These are search statistics. The order of equally ranked placements is not specified by the sort comparator. No byte-identical claim is made for unavailable Pod witnesses.

## Gate 3 · Checkmate and independent replay

A search of the C7–C10, S4 and A03 census sources found no exhaustive checkmate call over all reached positions or exits. An engine method definition and the hostile sample checks do not establish such a pass. I added the following exhaustive test locally.

* **Inside U.** Only a knight can give check. Against Ke1 the only possible origins are d3 and f3, both capturable by e2. Against Kd1 they are c3 and e3, both capturable by d2. Home pawns occupy the other possible origins. No slider can pin the responding pawn against the king. Reflection gives the other side. The BFS excludes double checks. In the rescan every one of the 215,664,500 checked parents was materialized and passed the explicit nonmate assertion. The other 1,863,508,945 are check-free.
* **On exit.** A first checking exit can only be a knight capture onto a square attacking the far king. The other legal releases cannot give direct check across the board or expose a line through the intact walls. The local scan materialized every such capture before any split, prepayment or cover shortcut. It required a legal move and check and called `is_checkmate()` on the landing. The exact count is 26,467,750 mating edges among 790,590,275 checking exits. They are shared. One example is **frame 9910, e5f7#**, whose two initial-position histories appear in the last row of games.tsv. Python independently replayed one mating example for every nonempty normalized frame/starter cell, 12,750 examples across 8,250 frames.
* **On returns.** Python independently verified both pre-seal paths, the return, the raw-field clearing cycle and zero landing mates on all 70,500 C10 clear-return records. The exact source/move/landing multiset agrees with the C7 full run. Each shard's return subset agrees under its own ownership convention. Other moves by previously sealed pawns are covered by the ordinary exit masks.

Local python-chess 2.0.0 verified all **468,453 locally generated seed rows** with the independent cage predicate, both starter labels, source move and opposite legal suffix. It also checked 94 archived dual replays, 16 prepayment prefixes, 168 supplied example rows including the benchmark, 5,616 C8 rule rows (1,101 pawn captures and 4,515 knight captures), 31,500 double-push samples and 9,336 explicit raw-merge records. These Python checks supplement the exhaustive C++ enumeration. Replay details (`turn2/replay.json`, archived by SHA-256) · Rescan data (`turn2/census/`, archived by SHA-256) · Mate examples (`turn2/census/mateExamples.tsv`, archived by SHA-256)

## Gate 4 · Exact conclusion and scope

The invariant makes the reached cage White-only for White-start histories. Every White-start history leaving the cage has a first exit, all of whose landings are shared. Exact legal-key equality gives the same legal continuations from both histories, including terminal positions. Thus no additional White-only position exists outside the cage. In particular the checkmates on exits never contribute to U. No negative search or vampire enumeration is needed.

The intersection P is stable under the turn-flipping involution, with no fixed point. Its size is even. Consequently \(|R_{0,\mathrm{leg}}(s_0)|\equiv |U_{0,\mathrm{leg}}|\equiv1\pmod2\). This settles the specified pure no-castling graph. It does not establish the parity of standard chess after past castling, raw-FEN parity, board-plus-turn projection, or a graph with draw clocks. No further Pod B run is needed for this audit.

Prior 729-frame checkpoint (`turn1_report.md`, working-tree archive) · [Source and rerun scripts](../../tracks/closure/c11_cr0_exterior_closure/)
