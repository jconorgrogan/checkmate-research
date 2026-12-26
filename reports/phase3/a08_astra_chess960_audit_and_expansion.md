# Chess960 after P2-13 — independent audit and expansion

**Phase 3 · A08 · 26 December 2026**  
**Scope** — Chess960 start indices 0–959, distinct reachable positions, legal moves without history-dependent draws. All counts below are integers. Line references are one-based.

## 1. Executive verdict

**The mate results survive. The unrestricted no-castling expansion remains open.** The audit gives a parity classification for all 960 starts under the stated scope for each row. Of these, 476 have a global pairing proof and 484 have exact counts in a specified restricted graph. Combining the two columns gives **884 even (92.08%) and 76 odd (7.92%)**. Calling that a global census would change the theorem.

| Claim | Verdict | Scope and evidence |
|---|---|---|
| A1 · #65 | [T] | White wins minus Black wins is −16 at 32 men and 16 pawns. All 49,845,260 canonical exits covered. The reflected #891 argument requires separate treatment of castling. |
| A2 · ten listed starts | [T] | Odd mate totals with all four rights retained and effective en passant. All 104 exceptional pairs replayed. Exclusivity among the 960 is [O]. |
| B1 · Class S₀ | [T] | Exactly 476 starts admit the quiet return with opposite turn. Global evenness follows in the zero-rights graph. |
| B2 · PURE-HOME | [C], [T] internally | All 68 searched literally. The 32 even and 36 odd counts survive. The aggregate in P2-13 is [X]. Global maximality [O]. |
| B2 · DEAD-ONLY | [C], [T] internally | All 76 searched literally. The 68 even and 8 odd split survives. Identifying the old frame count with reachable unpaired states fails [X]. |
| Naive fixed-point rule | [X] | Sixteen odd corrections, including two DEAD cases. The corrected identity is [T]. |
| Expansion | [C], [T] for the defined restricted graphs | 238 literal searches plus 246 verified transfers cover all 484 remaining starts. A global inference from those counts is [T[int]] under additional closure and pairing hypotheses. All seven tested cuts remain [O]. |

**Evidence convention.** [T] denotes a proved statement with independent engine checks for its computational premises. [C] denotes an exact computation. [T[int]] marks a conditional implication or an internal argument whose external hypotheses are outstanding. [X] marks a false assertion or a demonstrated defect. [O] means unresolved. C++ enumerated the large graphs. Python checked witnesses, candidate domains and move sets at the coverage stated below. It did not repeat billions of BFS transitions.

## 2. What is being counted

Let τ exchange colors, reflect ranks and reverse the turn, carrying rights and effective en passant along. It conjugates legal play and exchanges the two starters. It has no fixed state because it changes the turn. Let J perform the board exchange **without** changing the turn. J acts on the ambient encodings and need not preserve legality. File reflection is a third, distinct map.

For a symmetric frame predicate D, let S be the positions reached from the White starter by paths **entirely in D**. The other starter reaches τS. Write

- R = |S|, B = |S ∩ τS| and Uᵢₙ = R − B.
- F = |S ∩ Fix(J)|, with states distinguished by turn. The isolated fixed count restricts F to S outside τS.
- M = |S ∖ J(S)|. Missing boards count statically admissible fixed boards reached with neither turn.

The overlap is τ-stable, so B is even. On S ∩ J(S), J is an involution. Removing its two-cycles gives the exact identity

**R ≡ Uᵢₙ ≡ F + M (mod 2).**

This proof works even when J sends legal positions to illegal ones. It requires no conjecture about the reachability of symmetric placements. Equality between S and the unrestricted reachable set intersected with D needs a separate argument excluding gains from re-entry. For global transfer it suffices to prove that all first exits are reachable from both starters and that no returning path changes the internal unilateral count. Backward closure is one sufficient safeguard. A common exit stays common along every legal continuation.

## 3. A1 and A2 — full-material mate audit

At 32 men and 16 pawns no capture or promotion can have occurred. A pawn can only advance on its own file. In the base frames each color has two designated pawns independently at home or one step forward, hence 16 joint frames. The immobile-piece check is made with knights removed, so reinserting either color of knight cannot create a clear slider ray. For #65 the files are a and d. The a1 and d1 bishops remain screened, the e1–h1 block cannot move and both castling paths are blocked. The same holds on rank eight. Monotonicity prevents return after a pawn crosses the frame boundary. This proves rigidity **inside** the #65 base without assuming rights survive later.

For A2 a king move, rook move or castle permanently loses a required bit. The queen and bishops have no quiet move in the 16 frames of each canonical start. The remaining base transitions are knight moves and allowed pawn advances. Checkmate itself is tested against **all** legal replies, including captures, king moves that lose rights, and replies outside the material slice. Castling cannot answer a check.

### 3.1 Independent C++20 enumeration [C]

W and B here count White and Black wins from the White starter in the base. Only their difference transfers unchanged to the full slice. Starvation is the base diagnostic, not a mate count. Exits are canonical White moves over the two starter searches. τ supplies Black moves.

| Start / file mirror | Base per root | W | B | W−B | Starved | Exits | Fiber covered | Dual |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 65 / 891 | 4,872,008 | 45,402 | 45,418 | −16 | 0 | 49,845,260 | 49,845,258 | 2 |
| 64 / 895 | 5,027,830 | 29,892 | 29,915 | −23 | 3 | 52,725,111 | 52,725,095 | 16 |
| 397 / 760 | 5,027,830 | 2,717 | 2,720 | −3 | 5 | 52,725,111 | 52,725,097 | 14 |
| 398 / 756 | 5,027,853 | 2,769 | 2,772 | −3 | 17 | 52,725,101 | 52,725,069 | 32 |
| 448 / 703 | 5,027,829 | 2,769 | 2,772 | −3 | 13 | 52,725,101 | 52,725,081 | 20 |
| 493 / 568 | 5,027,830 | 2,895 | 2,898 | −3 | 3 | 52,725,111 | 52,725,089 | 22 |

The A2 subtotal is 263,625,535 exits, including 104 dual-predecessor targets. The residuals by destination are #65 a4 ×2 (u₁,u₂), #64 d4 ×6 and e4 ×10, #397 d4 ×6 and g4 ×8, #398 c4 ×20 and d4 ×12, #448 d4 ×8 and e4 ×12, #493 d4 ×10 and g4 ×12. See **suite_a/run.log** lines 1–17, 18–34, 35–51, 52–68, 69–85 and 86–102 respectively.

### 3.2 Independent python-chess replay [C]

| Start | Seed games | Trap games | Dual paths | Checked positions, exhaustive | Check-free sample |
|---|---:|---:|---:|---:|---:|
| 65 | 112 | 0 | 4 | 645,040 | 7,062 |
| 64 | 112 | 8 | 32 | 537,958 | 7,500 |
| 397 | 112 | 0 | 28 | 537,958 | 7,500 |
| 398 | 112 | 8 | 64 | 537,982 | 7,500 |
| 448 | 112 | 8 | 40 | 537,958 | 7,500 |
| 493 | 112 | 8 | 44 | 537,958 | 7,500 |

The five A2 runs cover 2,689,814 checked positions, 37,500 check-free samples, 560 seed games, 32 trapped-knight games and 208 dual paths. No evasion discrepancy was reported. For #65 alone the legal replies included 907,640 pawn captures and 150,344 knight captures. The corresponding mate counts agree exactly. See **suite_a/run.log** lines 109–120 and 125.

### 3.3 Why the cut proves the signed result [T]

For each first exit, legal paths from both starters to the same target suffice. The post-exit search propagates starter labels along legal quiet moves with the pawn frame fixed. Explicit trapped-knight witnesses cover the check-moat exceptions. For a dual target one history ends with x2–x4 and the other with x3–x4. No opposing pawn is in position to capture en passant. All 106 pairs across A1 and A2 differ in raw EP and agree in effective EP. Rights, board and turn agree. Every continuation is therefore available from either starter. Outside the base, τ pairs opposite winners. The parity of W+B equals that of W−B.

**Projection and scope.** In the base the rights are unique for a given starting convention and EP is ineffective. Outside, projection commutes with τ. The image of a τ-stable set is τ-stable even with many-to-one fibers. Pawn placement separates base boards from exterior boards, preventing overlap after projection. At full material EP cannot be active and a checked king cannot castle, so these metadata do not change mate status here. Thus #65 gives −16 for board projection, zero rights **at start**, and full legal rights. Filtering full-rights histories for **final mask zero** is a fourth question. The base contributes nothing to that filter and the exterior filter is τ-stable, giving difference **0**. Raw FEN EP identity is outside the dual-path proof.

**File reflection.** Chess960 castling destinations c/d and g/f do not commute with file reflection. For #891 (RQKRBNNB), the b1 queen blocks the a-rook castle and the e1 bishop blocks the d-rook castle in the reflected base. Reflect the noncastling base paths, pawn exits and rights-preserving certificates only. After reaching a common target, continue in the actual destination graph, including its own castles. Checked evasions reflect because castling is unavailable. The same restricted reflection works for A2 with KQkq retained. No claim of a full castling-graph isomorphism is needed.

## 4. B1 — the quiet return criterion [T]

Delete both knights from the home rank and split it at the bishops. The criterion is that a single interval contains **both knight vacancies and a rook or queen**. With no captures or pawn moves the pawn walls persist. Bishops cannot move and the other officers remain on their home rank. Removing all knights relaxes blocking, including blocking by enemy knights on that rank. A returning set of knights takes an even total number of knight moves because every jump flips square color. Exchanging indistinguishable knights leaves this argument intact.

In a failing interval with at most one vacancy, only adjacent slides can occur, alternating vacancy color. With both vacancies and no rook or queen, only a king can move and each move changes file parity. Thus every closed officer walk is even. In a qualifying interval, bring the two holes alongside a slider by adjacent slides, traverse the three-square cycle and undo the setup. The replay supplies legal interleaving and knight restoration for each passing start. An odd return connects opposite starters in both directions by τ, making the reachable set τ-stable.

| Quiet return audit | Counts |
|---|---|
| Passing / failing | 476 / 484 |
| Witness strips neither / K / Q / both | 108 / 108 / 108 / 152 |
| Witness length 13 / 17 / 21 / 25 plies | 296 / 116 / 52 / 12 |
| Remaining PH / DEAD / seal / P1 / P2 / P3 | 68 / 76 / 40 / 238 / 58 / 4 |

Source: **suite_a/run.log** line 126. The witness lengths are not a shortest-path claim. Transplanting a history after stripping rights requires that it never use the lost permission. In particular a noncastling history suffices. A missing final bit alone does not establish this, since castling itself removes rights.

## 5. Exact restricted reachability [C] and its consequences [T]

D is the explicit frame predicate produced by **expand_beyond_620.py**. A half-frame records nonknights on the first three relative ranks, the number of opposing knights consumed by diagonal pawn moves, and any forced knight occupancy. Eligible events include deletion of a dead officer, a one-step pawn push and a diagonal pawn capture. The generator checks event subsets, distinct pawn sources and destinations, assignment ambiguity, mobility, confinement and odd cycles of the joint officer component. DEAD retains disputed mobile-deletion layers as an envelope. The orthodox pair uses the explicit V6 corner predicate. A rejected extension is not a pairing certificate. In particular #65 has 18 unresolved rook-identity tests (log line 137).

The product of two half-frames fixes the nonknights. The remaining state consists of unordered knight squares by color and the turn. Literal search inserts only legal successors satisfying the predicate, including permitted knight captures of officers and pawn captures of knights. No double push belongs to D and the internal pawn ranks preclude active EP. A symmetric diagonal seal needs matching events on both sides. One unilateral seal cannot itself yield a fixed board. Python enumerates static fixed candidates independently, including zero-reach entries, and replays stratified move lists. Static availability never substitutes for a path.

For transfer, preserve bishop locations and the order of nonknights in each bishop interval. Adjacent knight/officer exchanges can be realized by a knight excursion with reflected replies. The #17 → #1 example is b1c3 b8c6 c1b1 c8b8 c3e4 c6e5 e4c5 e5c4 c5d3 c4d6 d3c1 d6c8. Replay checks both directions and the final board and turn. The route stays in the home component. Transfer additionally requires matching frame predicates, reflected where necessary. Zero rights remove the castling obstruction. The solver column identifies each actual source. A shared family label alone is insufficient.

### 5.1 Complete family census

| Family | Starts | Literal | Transferred | Even | Odd | Overlap cases | Odd M | Missing fixed boards |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| PH | 68 | 68 | 0 | 32 | 36 | 0 | 0 | 5,504 |
| DEAD | 76 | 76 | 0 | 68 | 8 | 12 | 2 | 4,664 |
| seal | 40 | 40 | 0 | 40 | 0 | 0 | 0 | 1,360 |
| P1 | 238 | 33 | 205 | 220 | 18 | 0 | 8 | 149,606 |
| P2 | 58 | 19 | 39 | 48 | 10 | 0 | 2 | 103,988 |
| P3 | 4 | 2 | 2 | 0 | 4 | 0 | 4 | 26,690 |
| **Total** | **484** | **238** | **246** | **408** | **76** | **12** | **16** | **291,812** |

Source: **schedule_final.txt** lines 1–20. The 340 starts beyond the previous 620 contribute 308 even and 32 odd internally. The 476 S₀ starts have zero global unilateral states. Their full reachable cardinalities were not enumerated. The 484-row ledger plus B1 covers every start without assigning an invented integer R to S₀.

### 5.2 Individual results

| Start | R | Overlap | Uᵢₙ | F | Missing | M | Parity | summary.tsv line |
|---|---:|---:|---:|---:|---:|---:|---|---|
| 1, 5 | 19,537,040 | 0 | 19,537,040 | 4,296 | 64 | 2,115,272 | even | 2–3 |
| 105, 121 | 24,489,585 | 0 | 24,489,585 | 4,809 | 96 | 2,658,078 | odd | 47, 55 |
| 20 | 38,802,210 | 0 | 38,802,210 | 6,062 | 68 | 3,982,424 | even | 8 |
| 406, 742 | 203,652,845 | 102,454,900 | 101,197,945 | 14,378 | 0 | 16,627,173 | odd | 232, 392 |
| 390 | 278,533,927 | 0 | 278,533,927 | 16,398 | 0 | 22,718,401 | odd | 228 |
| 53 | 1,739,509,146 | 0 | 1,739,509,146 | 40,821 | 353 | 156,177,657 | even | 23 |
| 54 | 2,291,135,767 | 0 | 2,291,135,767 | 46,900 | 142 | 196,288,783 | odd | 24 |
| 65 | 1,505,821,714 | 0 | 1,505,821,714 | 37,578 | 22,556 | 161,111,606 | even | 28 |
| 518, 534 | 2,079,173,445 | 0 | 2,079,173,445 | 44,335 | 0 | 215,665,430 | odd | 275, 285 |
| 55, 898 | 2,379,145,487 | 0 | 2,379,145,487 | 47,084 | 13,345 | 269,602,047 | odd | 25, 460 |
| 71, 882 | 3,889,406,483 | 0 | 3,889,406,483 | 60,210 | 0 | 440,115,177 | odd | 32, 453 |

The #518 V6 replication agrees exactly in R and F. Its even M explains parity agreement despite extensive failure of J-closure. #390 and #71 show why even reaching every candidate fixed board does not settle parity.

### 5.3 Two distinct failures in DEAD

| Starts | R | Overlap | Uᵢₙ | Legacy R |
|---|---:|---:|---:|---:|
| 24, 40, 925, 941 | 259,634,474 | 184,251,032 | 75,383,442 | 75,383,442 |
| 120, 216, 312, 365, 653, 845 | 166,171,019 | 83,903,794 | 82,267,225 | 82,267,225 |
| 406, 742 | 203,652,845 | 102,454,900 | 101,197,945 | 169,945,743 |

See **schedule_final.txt** lines 3–15. The latter two rows give all eight odd cases. For #406/#742, the old deletion rule and counting proxy conflate three quantities. The legacy frame selection contains 169,945,743 reached states, exceeding Uᵢₙ by 68,747,798. The legacy noncorner count is 11 (odd), but the legacy reachable fixed count is 13,008 (even). The full and isolated fixed counts are also even, 14,378 and 9,886. The odd unmatched term restores odd parity. Thus two parity errors cancel, while the cardinality error persists. Overlap itself is even and cannot explain the parity flip.

### 5.4 Complete refutation of the uncorrected J rule [X]

The exact odd-M list is **DEAD** 406, 742 · **P1** 37, 38, 53, 390, 758, 906, 918, 922 · **P2** 54, 902 · **P3** 55, 71, 882, 898. These are all 16 exceptions in this census. The other 468 have even M, which does not imply M = 0.

A direct legality failure already occurs at #1 after c1b3 c8b6 b3d4 b6c8 d4f5 c8b6 f5h6. Black is checked. J leaves Black to move while White is in check, impossible after a legal White move. The two encodings in **suite_a/run.log** line 138 are

```text
bq1bnrkr/pppppppp/1n5N/8/8/8/PPPPPPPP/BQ1BNRKR b - - 7 4
bq1bnrkr/pppppppp/8/8/8/1N5n/PPPPPPPP/BQ1BNRKR b - - 7 4
```

This example disproves closure. The 16 odd counts separately disprove the parity formula.

## 6. Gate 4 — boundary certification [O]

**schedule_final.txt** lines 21–29 report White first-exit edges by starter and distinct target positions after deduplication. A target may have many predecessors. Adding the edge columns does not give the target count.

| Start | Family | White-root edges | Black-root edges | Paired targets | Unresolved targets | Verdict |
|---|---|---:|---:|---:|---:|---|
| 1 | PH-8 | 146,930,040 | 146,924,038 | 134,202,257 | 130,221,099 | OPEN |
| 5 | PH-8 | 146,867,338 | 146,861,484 | 133,960,002 | 130,508,340 | OPEN |
| 105 | PH-9 | 183,939,393 | 183,905,058 | 167,815,414 | 163,453,115 | OPEN |
| 121 | PH-9 | 183,939,393 | 183,905,058 | 168,010,898 | 163,257,631 | OPEN |
| 20 | seal | 287,819,043 | 287,636,510 | 248,413,586 | 273,702,165 | OPEN |
| 248 | P1 | 381,738,099 | 381,716,237 | 343,618,139 | 338,235,343 | OPEN |
| 28 | DEAD | 170,421,660 | 170,372,591 | 155,568,325 | 152,337,701 | OPEN |

The cut enumerates first exits, including single and double pushes, diagonal captures, officer moves and captures, knight captures of pawns, officers and knights, and check evasions. No enemy pawn in an internal frame can make an active EP reply to a first double push. Black exits follow by τ. Exhaustive boundary generation and exhaustive **external reachability** are different tasks. The auxiliary search propagates within available target frames, with restricted quiet links and bounded detour and predecessor searches. A miss proves only failure to obtain a certificate there.

**miss1.buckets.txt** lines 1–12 show 131,825 misses apiece in leading single-push buckets with two knights per side. Opening a second-rank square can allow a king triangle. Searching intermediate officer frames absent from the direct target set is a plausible way to exploit it. The bucket counts alone establish neither the cause of every miss nor the existence of a legal bridge. No cut had zero misses, so no additional global result transfers. P2 and P3 had no completed cuts in this table.

## 7. Defect and scope register

P2-13 source names refer to `tracks/phase2/p2_13/` and its companion report `reports/phase2/p2_13_chess960_global_asymmetry_and_parity.md`. The exact line references below point to the archived evidence. The compact summaries do not contain original source line numbers. Those locations are identified by file and claim rather than assigning unverifiable line numbers.

| Original locus | Finding and disposition | Evidence |
|---|---|---|
| A1 prose and `p2_13_audit_prize_a.cpp` | [X] Losing rights need not await an e–h push. After c2–c3 the d1 bishop can clear and the c1 knight can leave, allowing the e-rook castle. Base rigidity survives. | suite_a/run.log 108, FEN below |
| A1 mirror and state-space discussion | [X] Unrestricted file reflection fails for castling. The repaired proof is in §3.3. Initial zero rights, projected boards and a final zero mask must be distinguished. | suite_a/run.log 1–17, 108–110 |
| `p2_13_verify_prize_a_65.py` and A2 EP convention | [X] Raw EP equality would fail for every dual pair. Effective EP suffices. | suite_a/run.log 109–120 |
| `p2_13_audit_64_332_all10.cpp`, `p2_13_verify_prize_a_397.py`, `p2_13_verify_all10_odd_seeds.py` | Only 14 of 104 E1 pairs had the earlier independent replay. The 90-pair gap is closed. Seed verification alone could not certify those endpoints. No exclusion of further odd starts follows. | suite_a/run.log 29–30, 46–49, 62–63, 80–81, 97–100, 111–120 |
| B1 clans and `p2_13_prize_b_exits_and_clans.py` | A final rights mask does not certify a castle-free history. Restrict the replay argument as in §4. | suite_a/run.log 126 and rights monotonicity |
| `p2_13_prize_b_exact_c0.cpp`, `p2_13_diagnose_c0_other.cpp`, `p2_13_audit_ph_starvation.cpp` and PH prose | [X] The reported roughly 877 million aggregate is wrong. 32 × 19,537,040 + 36 × 24,489,585 = **1,506,810,340**. Starvation checks do not settle first-exit pairing. | schedule_final.txt 1–2, 21–24 and summary.tsv 2–3, 47, 55 |
| `p2_13_dead_only_76.py` | [X] Counting combinatorial subframes does not establish legal capture ordering, fixed-board reachability or disjoint starter sets. Twelve overlaps and 4,664 missing boards are measured. The two exceptional cancellations are quantified in §5.3. | schedule_final.txt 3–15, summary.tsv 232, 392 |
| Generalized fixed-point and maximality arguments | [X] τ-symmetry of D does not imply J-closure of S. [O] A global conclusion still needs boundary and re-entry proofs. | suite_a/run.log 138, schedule_final.txt 3, 17–19, 21–29 |

The verified early-loss position is

```text
b1nbrkqr/pppppppp/n7/8/8/1BPN4/PP1PPPPP/BNKR2QR b kq - 6 4
```

**Audit-tool errata.** The first A08 connector restricted knight travel to ranks 1–4 and failed on #17 → #1. The archived A log retains that later traceback at lines 139 onward, after A completed at line 125. The replacement uses the rank-five excursion in §5. The initial A08 boundary collector also skipped knight-on-knight check evasions. At #1 play e1f3 c8d6 f3h4 d6e4 c1b3 e4g5 b3c1 g5f3, then h4f3 captures the checker. The correction subjects these captures to post-move king safety. These are audit implementation defects, distinct from P2-13 findings. The completed B results come from the final scheduler output, not from the interrupted first log.

## 8. Reproducibility and evidence index

All paths below are relative to [the A08 workspace](../../tracks/phase3/a08_chess960_audit/). The compact archive is sufficient to inspect the reported totals. Full position streams and certificates require the retained run directories or regeneration.

| Artifact | Role |
|---|---|
| [A log](../../tracks/phase3/a08_chess960_audit/run_results/suite_a/run.log) | Per-root populations, exit destinations, all witness and evasion totals, B1 split, first-run diagnostic |
| [Final scheduler output](../../tracks/phase3/a08_chess960_audit/run_results/schedule_final.txt) | Family census, baseline comparisons, DEAD exceptions, seven cuts |
| [Array ledger](../../tracks/phase3/a08_chess960_audit/run_results/summary.tsv) | Whitespace-delimited header and 484 rows. Solver, guard, R, overlap, F, isolated F, missing boards, M, legacy counts and global field. A question mark means uncertified. |
| [#1 residual buckets](../../tracks/phase3/a08_chess960_audit/run_results/miss1.buckets.txt) | Aggregated unresolved placements and knight counts |
| `run_all_runpod.sh`, `schedule.py` | Linux orchestration, job selection, transfer checks and collation |
| `chess.hpp`, `audit_a1_cleanroom.cpp`, `audit_a1_a2_pychess.py` | Attack tables, base graphs, fiber coverage, independent legal replay |
| `audit_b1_b2_pychess.py`, `expand_beyond_620.py` | Quiet-return witnesses, classification, joint-event components, frame construction |
| `cage.hpp`, `audit_dead_only_76.cpp`, `audit_b_replay.py` | Indexed literal BFS, τ overlap, J accounting, candidate and move-set replay, mutual routes |
| `audit_ph_leaks.cpp` | First-exit enumeration, auxiliary floods, detour and recovery witnesses |
| `baseline_65.json`, `baseline_397.json`, `baseline_home.csv`, `baseline_dead.json` | Imported comparison fixtures. These do not establish reachability. |
| Generated `games*.json`, `b.json`, `frames*`, `plan.json`, `routes.json`, `groups.json`, `small.list`, `large.list`, `cut.list` | Witnesses, frame predicates, equivalence certificates and work manifests |
| Generated `result*`, `fixed*.tsv`, `strata*.tsv`, `bcheck*`, `boundary*`, `bridges*`, `recover*`, `miss*`, `cut<ID>` | Per-solver integers, fixed masks, legacy membership, move checks and boundary certificates |

The supervisor reported Linux, g++ 13.3.0 with `-std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror`, Python 3.12.3, python-chess 2.1.0, Chess960 enabled, Python assertions active, and `OMP_NUM_THREADS=2`. On a provisioned compute host, run `bash run_all_runpod.sh` from the audit directory for the full sequence. Retain the tool versions, generated manifests and logs. Compare A totals with §3, require successful bidirectional replay before equivalence transfer, and compare the final ledger and cut totals with §§5–6. A successful process exit does not turn an OPEN cut into a proof.

**Publication conclusion.** The ten odd mate examples and the −16 signed mate imbalance withstand independent audit. The 960-start classification is complete at its stated mixed scope. The decisive new obstruction is the odd unmatched term in 16 cages. The decisive remaining question is whether the unresolved exits can be paired in the unrestricted graph.
