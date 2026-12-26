# A03 · Hostile audit of the three zero-castling-rights parity claims

**Final report · Phase 3 · Turns 1–4**  
**Decision for publication — BROKEN-WITH-COUNTEREXAMPLE for the submitted proof package.** The three proposed equalities remain **unrefuted and globally unproved**. The interior and several precisely enumerated boundaries have strong independent support. The tests found **zero new vampires**. All **119 of 119** flagged records have a disposition.

## 1. Decision and scope

| Subject | Verdict | What the evidence establishes |
|---|---|---|
| P2-03, its constructive header, V6 §4.4 and V8 Theorem 3 as a proof package | **BROKEN-WITH-COUNTEREXAMPLE** | Legal histories contradict specific intermediate assertions. The constructor returns false on 84 reachable first exits and ten castling histories. V8's general converse additionally has a quantifier gap. |
| Cage enumeration and the specified finite replay sets | **CONFIRMED-PASS** | The directed enumeration reproduces the cage total. Every flagged constructor target has an independently replayed alternative. The listed FEN exceptions survive their specified checks. |
| Proposed headline integers as numerical conjectures | **PASS-WITH-CAVEATS** | No refutation in the audited domain. This verdict confers no theorem status. The exterior still needs a covering proof. |

| Proposed White-only count | Integer | Parity | Missing implication |
|---|---:|---|---|
| \(\lvert U_{0,\mathrm{leg}}\rvert\) | 2,079,173,445 | Odd | Every reachable first-exit landing in no-castling chess is reachable from both starters. |
| \(\lvert U_{0,\mathrm{FEN}}\rvert\) | 12,199,293,373 | Odd | Legal exterior completeness and a complete raw-field boundary argument, including returns by sealed pawns. |
| \(\lvert U_{\mathrm{board+stm}}\rvert\) | 2,079,173,445 | Odd | After projection, every exterior board and turn is shared, including those reached through castling. |

These are counts of the **one-starter difference**, not counts of all reachable positions. If the last equality holds, the total number of reachable standard-chess board/turn pairs is odd. Neither that global parity nor an exact total for standard chess follows from this audit. An additional even number of exceptions could invalidate an exact equality while preserving parity. No priority claim was assessed.

**Reading guide.** Sections 2–4 give the model, gate decisions and numerical ledger. Section 5 assigns findings A03-01 through A03-16. Section 6 specifies sufficient closure obligations. Section 7 identifies evidence and replay conventions. The appendices include the full 94-case failure register with exact traces and UCI witnesses, all 25 phantom records, and all 22 unsuccessful fixed-corridor tests.

## 2. Mathematical model and the valid reductions

### 2.1 Which sets are being counted

Use orthodox legal moves in the position graph. Histories, repetition counts, automatic draw clocks and FEN move counters are outside the key. A legal-position key records piece placement, side to move, castling rights and an EP square only when an en passant capture is legal. A raw-FEN key records the square after every double pawn push. A phantom square is raw but ineffective. The board/turn key discards rights and EP. Checkmate and stalemate are reachable endpoints when the moves allow them.

Write \(R_W,R_B\) for the reachable sets from the initial array with White or Black to move, in the convention under discussion. In no-castling chess both roots have zero rights. In standard chess both start with all four rights. The Black root is a mathematical comparison root. Define \(P=R_W\cap R_B\) and \(U=R_W\setminus R_B\). A *vampire* here is a member of \(U\). A state with zero rights at the end of a standard game can already have used castling. That is a different reachability question from starting without rights.

The symmetry \(\tau\) reflects ranks, exchanges piece colors, flips the turn and transforms rights and EP accordingly. It sends legal histories to legal histories and exchanges the two roots. Thus \(\tau(R_W)=R_B\). On the common part \(P\), it is an involution without fixed points because the turn flips. This also holds after projection to board plus turn, which commutes with \(\tau\). Consequently

\[
 |R_W|=|P|+|U|\equiv |U|\pmod 2.
\]

One cannot assume that \(\tau\) acts on \(R_W\) alone. A board without a turn has a different fixed-point problem. V6's separate same-turn reflection fails in A03-08.

### 2.2 The cage and the first-exit cut

Let \(C=\mathcal C_0^{W1}\) and \(C_W=C\cap R_W\). The cage has zero rights and empty effective EP. All 16 pawns survive, all twelve b–g pawns and all four bishops remain home, both rooks of each color survive, and a surviving queen stays home. The king stays on e or can use d after the queen is lost. For the a1 wing a home pawn permits the rook on a1 or b1. A pawn on a3 also permits a2. A seal has the pawn on b3, rook on b1 and a knight on a1. Reflect these rules across the board for the other wings. Each seal costs an opposing knight and immobilizes a distinct surviving knight. Other knights occupy available squares subject to legality.

The cage lock uses a move-parity bit per side. Give each wing bit 1 for a home pawn with adjacent rook or a pushed pawn with corner rook, and 0 otherwise. For each side XOR its two wing bits, its king-on-d bit, the square colors of its surviving knights (a1 is 0), and 1. White also XORs the h8-sealed bit and Black the a1-sealed bit, accounting for removed knights. XOR both side totals with the Black-to-move bit to obtain \(\Phi\). Knight hops toggle square color. Rook steps, pawn steps and king toggles change the corresponding local bit. A seal accounts for the lost knight at its capture square. The turn toggle cancels each move's change. The two roots have opposite \(\Phi\).

The lock depends on backward closure of this geometry, including before rights are stripped. Pawn survival excludes promotions and pawn losses. The interior pawns cannot return home, so the bishops stay boxed, blocking both castles. The edge pawns can only have made the displayed single steps or captures. With the inside walls intact, a sealed corner knight must have entered before the seal, and its capture victim must be accounted for. This is the structural argument of V6 §2, distinct from §4.4. The interior count uses that characterization and the implemented frame generator. An internal BFS alone would not exclude a bypass through an omitted ancestor.

Inside the cage, a quiet non-pawn move stays in the geometry. All first exits are pawn moves or captures. Before a first double push no opposing pawn is on the adjacent capturing rank. Effective EP is therefore absent at every first exit. This does **not** exclude active EP later.

In the zero-rights graph, if a landing \(z\) has two exact legal-key histories, every legal continuation from \(z\) works from both starters. This includes checks, pins, promotions, active EP, mates and stalemates. Rights cannot reappear. Thus it suffices to cover every first-exit landing. One certificate per **distinct landing key** suffices if every directed edge is mapped to it. A bounded search failure supplies no nonreachability proof.

## 3. Gate assessment

| Gate | Package verdict | Decisive evidence | What survives |
|---|---|---|---|
| 1 · Smuggled premises | **BROKEN-WITH-COUNTEREXAMPLE** | Same-turn reflection can leave an illegal nonmoving king in check. Corridor safety does not follow from emptiness. One relocation need not free b1. A sealed pawn can return to its file. Local retraction and global reachability differ. | The turn-flipping symmetry, exact-key suffix argument and stripping of surviving rights. |
| 2 · Prose-to-code and proof agreement | **BROKEN-WITH-COUNTEREXAMPLE** | Program 1 samples placements and chooses one exit. The bounded routines actually fail on 94 inputs. A successful method label can include fallback search. The two rook flags differ. | Successful histories are positive certificates when independently replayed. |
| 3 · Cold adversarial break-test | **BROKEN-WITH-COUNTEREXAMPLE** for the implementation and specified lemmas | 84 exit misses, ten game misses and explicit geometric counterexamples. All 94 ultimately paired. All 25 phantom flags explained. | **CONFIRMED-PASS** for the enumerated replay sets and final triage. Zero additional mathematical exceptions found. |
| 4 · Forced versus assumed | **PASS-WITH-CAVEATS** for the revised evidence ledger | Exact arithmetic, finite search results, structural deductions and conjectural exterior claims are separated here. The original unconditional certification is unsupported. | The integer calculations are reproducible under the stated decomposition. Global coverage is an open obligation. |

## 4. Numerical and experimental ledger

### 4.1 Interior replication and exit census

The full directed P2-12 rerun visited 480 strata over 16,875 non-knight frames. The 2,327,464,500 candidate placements include illegal configurations. The static legal \(\Phi=0\) total is the correct starting point for the subtraction below. WTM and BTM denote the turn in the state, independently of the starter.

| P2-12 forward calculation | WTM | BTM | Total |
|---|---:|---:|---:|
| Static legal, \(\Phi=0\) | 1,041,105,977 | 1,041,103,148 | 2,082,209,125 |
| Excluded double checks | 1,517,352 | 1,517,398 | 3,034,750 |
| Other zero-indegree states, GoE | 466 | 464 | 930 |
| Further unreachable states, depth ≥2 | 0 | 0 | 0 |
| **Reached** | **1,039,588,159** | **1,039,585,286** | **2,079,173,445** |
| Reached, check-free | 931,756,381 | 931,752,564 | 1,863,508,945 |
| Reached, single check | 107,831,778 | 107,832,722 | 215,664,500 |

The check is \(2,082,209,125-3,034,750-930=2,079,173,445\). WTM minus BTM is +2,873. The rerun had zero closed-form mismatches in 480 × 6 comparisons. The GoE set and the keyed A+ records matched the archived data. This is equality of the compared records and counts. The comparison did not hash every internal BFS bit vector.

| White-start census by seals | Candidates | Reached | Exit edges by White | Exit edges by Black | Double pushes | Seal returns |
|---|---:|---:|---:|---:|---:|---:|
| 0 | 2,318,793,750 | 2,074,013,125 | 13,976,591,382 | 13,976,527,833 | 10,077,892,906 | 0 |
| 1 | 8,668,500 | 8,193,750 | 54,020,609 | 54,014,941 | 42,214,092 | 70,500 |
| 2 | 2,250 | 2,250 | 14,916 | 14,784 | 12,150 | 0 |
| **Total** | **2,327,464,500** | **2,079,173,445** | **14,030,626,907** | **14,030,557,558** | **10,120,119,148** | **70,500** |

The directed edge total is **28,061,184,465** from the White root and **56,122,368,930** for both starters by symmetry. These are edge counts with multiplicity. The census used bitboard geometry, the P2-03 frame builder and the V6/P2-12 reachability characterization. It compared selected positions with literal move generation (37,378, 9,000 and 2,250 by seal count). It did not construct 56 billion alternative histories. The separate directed BFS checks the premise about missing parents.

### 4.2 Raw EP accounting

| White-start boundary classification | 0 seals | 1 seal | 2 seals |
|---|---:|---:|---:|
| Ordinary merge candidates | 1,164,557,936 | 4,110,192 | 900 |
| Additional seal returns | 0 | 70,500 | 0 |
| Fast reversible-shuttle test | 1,164,552,326 | 4,106,646 | 720 |
| Explicit replay cycle | 4,392 | 73,120 | 120 |
| Delayed double push | 618 | 746 | 60 |
| Listed A+ | 600 | 180 | 0 |
| Residual | **0** | **0** | **0** |

The last five rows partition the first two rows combined within each column. The counts of explicitly replayed cycles and delayed pushes are 77,632 and 1,424. The 70,500 returns were included in the one-seal calculation. The log pools the repair methods for that column. The zero residual concerns this raw-field candidate scan, not the entire exterior. In particular, clearing a phantom tag by a cycle presupposes a way to reach the relevant base from the required starter.

| Component of the proposed raw count | WTM | BTM | Total |
|---|---:|---:|---:|
| Cage | 1,039,588,159 | 1,039,585,286 | 2,079,173,445 |
| Raw double-push fringe | 5,060,048,966 | 5,060,070,182 | 10,120,119,148 |
| Empty-field A+ correction | 392 | 388 | 780 |
| **Conditional sum** | **6,099,637,517** | **6,099,655,856** | **12,199,293,373** |

The difference is −18,339. Scan A found 388 White-moved and 392 Black-moved cases. Scan B reported 392 and 388 respectively for the reflected phantom subset. The two cardinality checks agree. The BFS reported A− = 0 in R3, 3,735 interior candidates in its scan, 2,240 Scan B uncapture flags, 200 Scan A flags and zero Scan A double-push parents missing from the opposite reachable set. The broader guard included zero-indegree candidates and tested 4,335, with a minimum of three local opponent retractions.

### 4.3 Run ledger and failures retained in the archive

The Linux runs used two OpenMP threads. Independent path replay used `python-chess 2.1.0`. Timings below are recorded stage seconds. Parallel stages overlap.

| Run and stage | Recorded result |
|---|---|
| Turn 1 · build_guard, build_extract, build_exit_census, build_witness | All compiled successfully in 2, 3, 6 and 6 seconds respectively. |
| Turn 1 · local, guard, r3 | Success in 0, 0 and 2 s. All 19 archived flagship pairs replayed. Local EP double-check geometry checked separately. 930 GoEs, 780 A+ predecessor audits, 200 impossible uncaptures excluded and 24 full-game examples checked. |
| Turn 1 · census | Success in 13 s. All frames tallied as above. |
| Turn 1 · extract, v7 | Success in 35 and 23 s. 48,973 unique targets, archived symmetric difference zero, 48,973 dual replays passed. |
| Turn 1 · fen | Success in 2 s. 780/780 pairs, all 20,278 immediate legal replies checked for equal raw successors. One sampled continuation per case through depth six. |
| Turn 1 · exits | **rc 1**, 26 s. 47,650 distinct selected edges over 12 classes and all frames, 47,566 legal-key passes and 84 misses. The 25 phantom flags are included in the passes. |
| Turn 1 · games | **rc 1**, 1 s. 820 histories, 810 passes, ten misses. Passing examples include seven mates, one stalemate, two double checks, three active EP and two pseudo-legal-only EP cases. Categories can overlap. |
| Turn 1 · corridor | **rc 1**, 0 s. Among 480 castle-ending histories the fixed script returned 458 true, 20 false and two invalid checkpoints. A later mirror test dropped the promotion suffix from `a2b1` and aborted. |
| Turn 2 · instrument, build_worker, build_forward | Success in 0, 7 and 3 s. The instrumented copy records branch returns without editing the original header. |
| Turn 2 · bfs, compare | Success in 121 and 0 s. BFS propagation 90.08 s, full audit 121.74 s by internal timer. Counts and records reproduced. |
| Turn 2 · cage, fibers, f2 | Success in 1, 2 and 0 s. Both orientations of the 930 and 780 sets checked. All frame sums agreed. Promotion reflection fixed for Q/R/B/N. 820 distinct histories and 4,386 submask replays. Separate depth-four search reached 990 keys per starter with zero projected overlap. Simultaneous H4/H5 paired. |
| Turn 2 · triage | **rc 1**, 2 s. 93/94 legal pairs, 13/13 raw-none repairs and 12/12 known exceptions. The final assertion failed solely on E4360. |
| Turn 3 · verify_e4360 | **rc 0**. Three full histories verified, including two distinct Black-start paths. All ten archived castling traces passed the additional consistency check. |

Turn 1 and Turn 2 elapsed times were reported as 67 s and 124 s. The original nonzero return codes are evidence. The Turn 3 result supersedes only the E4360 disposition. No failed log has been rewritten.

| Final disposition | Count | Meaning |
|---|---:|---|
| DUAL_LEGAL | 94 | All 84 missed exits and ten missed games have exact dual legal-key histories. E4360 also matches raw none. |
| DUAL_RAW_NONE | 13 | The unlisted phantom targets have two raw-none histories. Seven used the planned delayed push, six a different one. |
| KNOWN_A_PLUS | 12 | Listed asymmetric raw fibers. Both starters reach the legal base, with the expected different raw fields. |
| **Total resolved** | **119** | **Zero open records, zero refuted listed exceptions, zero new vampires found.** |

## 5. Findings A03-01 through A03-16

All unqualified header line numbers refer to the audited [P2-03 constructor](../../tracks/phase2/p2_03/cr0_constructive_pairer.hpp). The [instrumentation map](../../tracks/phase3/a03_audit_cr0_odd/logs2/source_lines.tsv) identifies the exact observed return sites. Trace numbers establish where a branch failed. They do not prove that every possible strategy must fail.

### A03-01 · Critical · Program 1 does not cover all exits

[Program 1](../../tracks/phase2/p2_03/p2_03_audit_c0w1_exits.cpp#L310) skips the already treated zero-free-knight frames, shuffles squares and tries two placements per remaining frame. Invalid, double-checked or predecessor-free placements are rejected. Lines 362–383 order the exits and select `exits[0]`. The commented additional random exit is absent. The [program log](../../tracks/phase2/p2_03/p2_03_prog1.log) records 59,400 two-seal edges across both starters, 15,180 opposite-GoE tests and 26,977 prioritized tests, totaling 101,557 invocations. The ten named regressions are separate. Part 5's double-push count is **zero**. Other parts do test some double pushes.

The two-seal count agrees with twice 29,700 in the new census. No corresponding all-edge certificate exists for the other frames. Neither 101,557 nor 26,977 is a count of all distinct boundary targets. Subtracting either from the directed census would require deduplication and matching orientation first.

### A03-02 · Critical · The first-exit constructor fails on 84 reachable edges

`witness.cpp` lines 60–65 distinguish parent assembly from the opposite construction. The archived requests all produced `opposite_miss`. The White history exists in every record. Exact opposite-starter histories for the same legal keys now exist too. The counterexamples are to the constructor's promised totality. They supply positive instances of the mathematical pairing proposition.

| Class and selected population | Misses | Instrumented failure | Verified alternative |
|---|---:|---|---|
| I, double push, 2,831 | 34 | 28 fail trapped-knight placement at 2075 in both schedules. The other six include 2097, 2108 or routing failures. All reach 2286. Black-mover normalization propagates through 1949. | Insert the first single push before one retracted ply and the second after it, 34/34. |
| III, checking knight capture, 3,663 | 23 | All fail `place_push_trapped_knights` at 2731, before the final routing search. | Remove the c7 pawn early in 13 cases and the f7 pawn early in ten, restore the other pieces and replay the White history. The last check is then a quiet knight move. |
| IV, occupied-home `a3a4`, 3,957 | 26 | One waiting move, then two early-unlock variants. Eleven fail at 3399/3407, fifteen at 3401/3409. Both variants exhaust at 3422 and the routine returns at 3432. | Retract Nb1 to c3 and the black Na2 to b4, restore a2, assemble the opposite parent, then `a2a4 b4a2 c3b1`. |
| IV, f-pawn, 9,781 | 1 | E4360 takes `BFS5000_b8a8`, `victim`, 3216 twice, 3223, `alt`, 3138, 3432. | Complete the king cycle before placing the black knight on h1. See A03-16. |

The other eight classes yielded zero misses in this selection. Of the 34 double pushes, eight were White moves and 26 Black. The six atypical traces have late/early failures 2108/2097 three times, 2097/2108 once, 2097/2097 once and 2252 then 2243 then 2281 / 2108 once. Lines 2097 and 2108 execute wing pawn and rook plans. Lines 3399 and 3407 move a single knight, while 3401 and 3409 route a set. The first Class IV waiting moves were `a2c3` (11), `g1h3` (8) and `h1g3` (7).

The routine's bounds matter. Cage assembly at 1575–1610 limits predecessor depth to four and attempts to twelve per level. Line 2880 stops after the first qualifying Class IV waiting move. Searches at 2276, 2799–2808 and 2872 have finite budgets. A proof must justify any restriction relied on for coverage. Another prose defect is the dead-queen king walk through d3 after `c2d3`. The capturing pawn would occupy d3. That specific walk needs rescheduling or replacement.

### A03-03 · Critical · Empty castling squares do not guarantee the five-move cycle

The kingside script uses `g1h1 f1e1 e1g1 g1f1 h1g1` on the castling side's turns. The queenside script uses `c1b1 d1c1 c1e1 e1d1 b1c1`. Castling tests e, the king's transit square and its landing square for attacks. It does not test h1 or b1 for the later king step. At the immediate checkpoint the vacancy conditions of a legal castle rule out an extra occupying blocker. Attacks and the turn at the checkpoint remain decisive.

A legal pawn-blockade game is

~~~text
d2d3 b7b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1
rnbqkbnr/p1pppppp/8/8/8/2NPB3/pPPQPPPP/2KR1BNR b kq -
~~~

The a2 pawn attacks b1. No reversible exact-return cycle can move or capture the pawn and put it back. The reflected a7 case is in Appendix C. Surviving rights can be stripped in advance. The two check examples end in `O-O+` and `O-O#`. Flipping just the turn there leaves the nonmoving king in check, invalidating the suggested checkpoint. They establish limits of the script in general. They include earlier pawn play and do not by themselves refute a fallback expressly restricted to no double push and no earlier opening. A03-04 supplies the more restrictive test.

### A03-04 · Critical · A single defender move need not free the corridor

G19 ends after queenside castling at

~~~text
r1bqkb1r/pppppppp/8/8/7N/n7/PPPnPPPP/2KR1BNR b - -
~~~

All pawns remain home. Black knights on a3 and d2 both attack b1. Knight attacks cannot be interposed against. A single quiet Black move leaves at least one attack. The game uses no double push, and the White queen and c1 bishop were removed before castling. This directly defeats the single-relocation argument in P2-03 §4.1. The trace shows six attempted final-castle preparations, each reaching 3635. An earlier castle followed by `a5c4 f3h4 c4d2 h4f3 c6a5 f3h4 a5c4 h4f3 c4a3 f3h4` succeeds. Appendix A includes the full alternative game.

### A03-05 · Critical · The castling relay lacks a coverage invariant

The original whole-game constructor failed on ten legal games. The B3 branch at 3714–3764 tests a swapped pair. At 3720 the board comparison gates cycle attempts. Line 3761 continues after two legal swapped moves even if their board differs. Therefore `B3_stop` can be late or absent. This is a control-flow defect. Endpoint verification protects successful certificates from a silent change of board.

| Game | First obstruction in independent pair swap, zero-based ply | Header observation |
|---|---|---|
| G19 | All complete pairs commute, then b1 has two attackers | Six 3635 failures after 3780 |
| G28 | 24, `f7d6 f5d6` changes surviving color | Stops later at 26, `c3b5 d6b5` |
| G150 | 26, `h5f4 g3h5` removes the departing knight | Stops at 26 |
| G152 | 26, `b5d6 f5d6` changes surviving color | No `B3_stop` |
| G157 | 26, `d3e5 c6e5` changes surviving color | No `B3_stop` |
| G159 | 28, `a3b5 f4d3` leaves a check unanswered | Stops at 28 |
| G161 | 30, `f4d5 e6f4` removes the departing knight | Stops at 30 |
| G177 | 24, `h3g1 d4f3` leaves a check unanswered | Stops at 24 |
| G190 | 24, `d5e7 c6e7` makes the reversed Black move illegal | Stops at 24 |
| G196 | 30, `f2e4 d6e4` changes surviving color | No `B3_stop` |

All ten traces include B4 closure failure at 3865, four initial choices at 3908, four end markers at 3965 and the final false return at 3970. The 48-swap cap at 3920 is a general limitation. The observed traces end below it. The nine kingside repairs swap the initial six pairs, move the h8 rook to g8, preserve the dependent disturbance in order, restore the rook and use a legal cycle. No argument guarantees this option for every history. A universal relay would need a legal waiting move, preservation of all later required rights, a legal handoff through checks and captures, and guaranteed eventual restoration.

### A03-06 · High · A sealed pawn can return to its original file

P2-03 §3.3 line 179 limits empty-field exits admitting a double-push geometry to `EX_I_MERGE_EDGE2`. The additional possibility is `EX_IV_SEAL_BREAKER`. With zero initial rights the following game gives the counterexample. For a standard start prepend the stripping sequence in §7.

~~~text
b1a3 g8f6 a1b1 f6e4 a3c4 e4c5 c4a5 c5a4 a5b3 a4c5 b3a1 c5b3
a2b3 b8c6 g1f3 c6b4 f3g1 b4d5 g1f3 d5b6 f3g1 b6a4 b3a4
r1bqkb1r/pppppppp/8/8/P7/8/1PPPPPPP/NRBQKBNR b - -
~~~

The pawn goes a2–b3–a4 by two captures. Both a2 and a3 are empty. Mirrors give `g3h4`, `b6a5` and `g6h5`. The four-ply return `a8b8 a1b3 b8a8 b3a1` clears a hypothetical raw tag. This example is independently paired in [game 485](../../tracks/phase3/a03_audit_cr0_odd/logs/games.0.tsv). The count of 70,500 is a count of omitted **edges**, not of additional A+ states. The expanded scan has zero residual.

### A03-07 · High · A legal retraction does not certify a reachable parent

For a raw-none target \(z\), an opposite-start repair needs some \(w\in R_B^{\mathrm{leg}}\) with a legal non-double-push move to \(z\). Finding a locally valid predecessor alone leaves the membership condition open. The 930 GoEs illustrate why this distinction matters. The broader 4,335-case guard is a mobility check. The stronger census uses sufficient shuttle tests, exact reversible replay or a delayed push from a cage parent with parity, check and GoE tests. Its shortcuts still require justification as part of a formal certificate.

The 25 `1_phantom` labels arose after effective-key success. [Program 4](../../tracks/phase2/p2_03/p2_03_verify_v0fen_and_export.cpp#L112) lines 112–144 try only a four-ply reversible shuttle and reject intermediate checks. [witness.cpp](../../tracks/phase3/a03_audit_cr0_odd/witness.cpp#L68) lines 68–71 further try a specialized two-seal repair. Neither amounts to general delayed-push reconstruction. Matching exact four-field targets identifies twelve known exceptions. The other thirteen have new opposite histories ending with two plies after the double push. Appendix B records what actually worked.

### A03-08 · High · V6 §4.4 fails on a legal single check

Play `b1c3 b8c6 c3b5 c6b8 b5d6` from the zero-rights initial array. The same sequence follows the standard stripping prefix. The two four-field keys below are the actual cage state and its board reflection with **Black still to move**.

~~~text
rnbqkbnr/pppppppp/3N4/8/8/8/PPPPPPPP/R1BQKBNR b - -
r1bqkbnr/pppppppp/8/8/8/3n4/PPPPPPPP/RNBQKBNR b - -
~~~

First Nd6 checks e8. After reflection the black knight on d3 checks e1, the nonmoving king. The local replay recorded opposite-check status 64 with rights still present. Removing the rights does not affect this check. The proposed same-turn map is not a self-map of the legal cage. Fixed-board counting alone cannot establish §4.4. The directed enumeration and the turn-flipping argument of §2 remain available.

### A03-09 · High · V8 Theorem 3 needs a converse hypothesis

V8 Theorem 2's fiber identity survives. A+ counts paired legal bases where the empty raw form is White-only and Black reaches a phantom form. A− counts White-only legal bases whose White histories all need phantom EP. Denote White-only raw phantom states by \(U^{ph}\). Partitioning by legal base gives

\[
 |U_{\mathrm{FEN}}|-|U_{\mathrm{leg}}|=|U^{ph}|+|A_+|-|A_-|.
\]

V8 Theorem 3 assumes uniqueness of a Black-only phantom square **for each A+ base**. The reverse proof starts with an arbitrary White-only phantom over a paired base \(y\) with no White empty form. It infers a Black empty form because that phantom is unavailable to Black. The hypothesis has not yet been shown to apply to this \(y\). A different Black phantom square would defeat the inference.

For a logical countermodel allow a fiber whose White forms are \(\{e_1\}\), Black forms \(\{e_2\}\), \(e_1\ne e_2\), with no empty form. Include its reflected fiber. The stated domain condition holds vacuously on these fibers and the proposed codomain still contains elements. This is a countermodel to the inference, **not a constructed chess position**. A sufficient repair is uniqueness of the possible phantom square on every relevant codomain base as well, or direct proof of Black empty-form reachability there. A first exit with just one advanced pawn has a special uniqueness argument unavailable from the general hypothesis alone. R3's numerical checks do not require the global bijection.

### A03-10 · Medium · V7 input checks were incomplete and the audited handoffs passed

The original [handoff program](../../tracks/phase2/p2_03/p2_03_pair_v7_handoffs.cpp#L488) checks target properties, calls `verify_dual_games` and asserts 48,973 loaded rows and zero failures. I found no branch crediting an ordinary failed witness. Row count alone does not establish uniqueness, legality of the advertised parent edge or independence from the construction engine.

The hostile extraction regenerated 9,520 family-4, 8,488 family-5 and 30,965 family-6 targets. The set of normalized family, label, parent key, move and target key records had symmetric difference zero against the archive. Distinct target count was 48,973, including 7,918 castles. For every record, independent replay checked the positive-rights parent move, loss of the remaining rights, exact target and two complete histories, including raw fields. This closes the supplied list. It does not independently classify all possible positive-rights parents or prove V7's families exhaustive.

### A03-11 · Medium · The two rook counts measure different properties

Among the 780, the exported `rook_blocked` flag tests the opponent's rook on a pawn-home square and gives 456 absent, 324 present. The previous mover's rook gives 450 absent, 330 present. Either rook gives 516 present and neither gives 264. The counts are consistent once the predicate is fixed. The 780 total survives. Calling the two original breakdowns identical would be inaccurate.

### A03-12 · Medium · Stress-suite coverage is narrower than the proof claim

The [archived stress log](../../tracks/phase2/p2_03/p2_03_prog3.log) reports 26 named tests and 50,000 generated non-mates. These include 5,000 active EP, 5,000 in check (35 double checks), 8,000 castling, 5,000 promotions and 27,000 broad material cases. [Source lines 276 and 401](../../tracks/phase2/p2_03/p2_03_stress_pairer_50k.cpp#L276) exclude checkmates from the generated pool. Only four calls in the reported method breakdown used `B3_FINAL_CASTLE_CORRIDOR`, which itself permits BFS. The 8,000 are not 8,000 proofs of the specific five-move script. Program 4's separate 1,800 two-seal raw-none tests and 19 flagship pairs are finite positive evidence.

Additional hostile tests covered dead queens, boxed bishops, back-rank locks, pins, check evasions, discovered checks, promotions and terminal positions. A three-seal cage is impossible because each seal consumes one knight and traps a different survivor, requiring six knights for three seals. Outside the cage the game `three_locks` reaches `nr1qkb1r/1pp1pppp/1p1p4/8/8/1P1P2P1/1PPQPPP1/NR2KBRN b - -` using bishop sacrifices and is paired. The local EP discovered-double-check geometry in `local.log` alone is a move-law check. The full-game suite separately tests reachable EP examples.

The simultaneous F2 displacement uses White `f2g3 g3h4` and Black `f7g6 g6h5` on their respective turns. Both reachability histories appear in Appendix D. The original constructor also passed. This directly covers one simultaneous example after stripping rights. It says nothing universal about the positive-rights H4/H5 families.

### A03-13 · Survives · Downward closure and cage projection injectivity

Let \(G\) end with castling mask \(M\), and choose \(M'\subseteq M\). Prepend a loop for each bit in \(M\setminus M'\) that returns the pieces, turn and empty EP to their initial values while moving just the corresponding rook among kings and rooks. For the White queenside bit one such loop is `b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8`. Use the corresponding other rook and knight for each wing and reflect for the other starter. Each stripped bit survived the original game. Its owner therefore never castled, since castling destroys both rights. Replaying \(G\) is legal and preserves the terminal EP field.

For the board/turn projection \(p\), this proves
\[
 p(R_s^{\mathrm{standard}})=p(R_s^{\mathrm{standard}}\cap\{cr=0\})
\]
for each starter. It allows castles that actually occurred in \(G\). It does not eliminate them. The 4,386 replays exercise this lemma. The 990 versus 990 search restricted to noncapturing cage-compatible histories through ply four separately found zero intersection. Neither experiment is used as an exhaustive proof.

The projection is injective on the zero-rights cage because both omitted fields are fixed. No cage placement supports even a raw last double push. An opposite-starter collision at positive rights could be stripped to the identical zero-rights cage key, contradicting the cage lock. The argument also covers a purported opposite-starter collision at zero rights. A same-starter positive-rights copy does not erase a White-only board. For the exterior, in general \(p(R_W\setminus R_B)\) need not equal \(p(R_W)\setminus p(R_B)\). Membership requires the absence of **every** opposite realization.

### A03-14 · Survives · Conditional arithmetic and the EP boundary

The first-exit raw double pushes have distinct raw keys. The field identifies the pushed file and the turn fixes the moving color, so restoring the pawn recovers the previous board. A cage placement admits no earlier raw tag. Thus two cage edges cannot double-count that raw fringe. The extra 780 have empty fields and exterior boards, disjoint from the fringe and the cage. The phantom partners of the 780 are already counted where applicable. Do not add them again.

\[
 2,079,173,445+10,120,119,148=12,199,292,593,\qquad
 12,199,292,593+780=12,199,293,373.
\]

Only the first summand is odd. V6's earlier omission of 780 changes the cardinality without changing parity. The numerical calculation does not require V8's general Theorem 3.

Two histories at the same legal key have identical legal moves. One common move overwrites the old raw field in the same way for both. Consequently a raw-only difference cannot propagate along a shared continuation. This does not mean that no other incoming history could create a difference elsewhere. To locate a White-only raw key, take a White witness and examine its penultimate legal key. If that key were shared, Black could play the same last move. **Conditional on legal exterior coverage**, the penultimate key must therefore belong to the White cage. An A− base cannot be in that cage because it admits no phantom realization. This gives the precise depth reduction and explains why paired legal states with different raw fields still suffice for all descendants.

R1 and R2 have positive rights, including the R2 effective-EP cases. Double pushes preserve the mask. R3 supplies the proposed zero-rights fringe. R4 handoffs and any omitted positive-rights families can cross to zero via king moves, rook moves or captures of eligible rooks, or castling. Non-castling paths can be replayed with rights stripped from the start. Paths that use castling require a separate argument, even if the last right disappears later. A blanket exclusion of all exterior active-EP or deeper FEN exceptions depends on this distinction.

### A03-15 · Confirmed numerical result · Directed cage enumeration

The directed forward pass is the principal numerical evidence for the interior. Zero indegree alone would not exclude an unreachable component with internal predecessors. P2-12 actually propagated reachability and found zero additional missing states. The new pass reran that code, independently of V6's original implementation. It was not a third newly implemented BFS. The census shares the P2-03 frame generator and tests its exceptions against the P2-12 data. These dependencies prevent counting all agreeing totals as independent proofs. Section 4 gives the complete subtraction and checks. The false §4.4 argument is unnecessary for this computation.

### A03-16 · Final disposition · E4360 resolved and no new vampire established

The final outstanding exit had tag `2049/2/10`, move `f2g3` and the following parent, alternative Black-start checkpoint and common target, in that order.

~~~text
1rbqkbr1/ppppppp1/7p/8/1N6/6nP/PPPPPPPR/1RBK1BNn w - -
1rbqkbr1/ppppppp1/7p/2n5/1N6/6nP/PPPPPPPR/1RBK1BN1 w - -
1rbqkbr1/ppppppp1/7p/8/1N6/6PP/PPPPP1PR/1RBK1BNn b - -
~~~

The header's ordering around 3054–3090 puts a knight on h1 before the capture on g3. A knight there attacks f2, obstructing the king cycle at 1909–1916. The instrumented victim branch exhausted its cycle alternatives, and the other branch failed its move plan at 3138. The trace establishes these failed calls. It does not show impossibility of the position.

The audit's first attempted repair also contained an error. After `e1d1 e4f2`, White is checked. `b4a6` at suffix ply 17 ignores that check. The bounded backward pass visited 1,250 positions, made zero cage-attachment attempts and left 4,500 queued. The decisive repair was to **delay the king's return to d1**. The verified suffix is

~~~text
f2g3 c5a6 d1e1 a6c5 e1f2 c5a6 f2e3 a6c5 e3f3 c5a6
f3f2 a6c5 f2e1 c5e4 b4a6 e4f2 a6b4 f2h1 e1d1
~~~

The [final verifier record](../../tracks/phase3/a03_audit_cr0_odd/logs2/e4360.json) contains the White-start 83-ply witness, the worker's 90-ply Black-start witness and a second 94-ply Black-start witness built by commuting an archived prefix. All three end at the stated key with raw EP empty. The verifier checked every move, board validity, rights and both key conventions. The Turn 2 provisional flag is superseded. There is no outstanding case in the test corpus.

## 6. What would close the theorems

| Obligation | Sufficient mathematical proof or certificate | Present status |
|---|---|---|
| Interior | Prove the full ancestor restriction and parity invariant. Certify a bijection between all valid cage placements and enumeration indices, the legal edge rules, roots, reachability and count. | Strong structural argument and reproduced finite calculation. Drop the defective V6 reflection argument. |
| No-castling exterior | Prove a total construction for every legal first exit, or supply an exhaustive edge-to-landing cover and a legal opposite-starter witness per distinct landing. Symmetry may halve the oriented work if its action on the indexed set is proved. | **Open.** 28,061,184,465 White-start edges, 56,122,368,930 across starters. A count and 47,650 selected tests do not give a coverage map. |
| Raw FEN | After legal closure, prove the last-move reduction and unique raw fringe. Enumerate every empty-field exit with a possible phantom twin, including sealed returns. Prove the fast shuttle criterion, validate each delayed parent against reachability, and certify all 780 exclusions against every attainable non-DP predecessor. | Strong conditional support. The raw scan has no residual. A direct proof can bypass V8 Theorem 3. If retaining it, prove its missing converse on the claimed domain. |
| Castling and full chess | Prove an invariant that pairs every relevant game containing one or both castles, or certify a complete boundary of still-unpaired roots and all ways to leave it. Include attacks on the return squares, checks, terminal castles, captures, moves that extinguish the last right and histories whose remaining rights must be preserved. | **Open.** The fixed script and single-move repair fail. V7 and the hostile games certify defined finite families only. |
| Projection | Use downward closure, cage injectivity and exclusion of opposite cage fibers. Show every remaining White board/turn has some Black realization. A proof at identical full legal key is sufficient and stronger than necessary. | The set-theoretic reduction survives. The castling-dependent exterior implication remains open. |

A checkable finite certificate should fix the state encoding and generator version, enumerate disjoint index ranges with counts, record the mapping from each exit to its landing, and validate roots and exact terminal keys with an independent move checker. Shared prefixes or a directed witness graph can compress the histories. A witness graph needs a well-founded route back to a starter for every claimed reachable vertex. A negative reachability claim needs a closed predecessor argument or a demonstrably exhaustive search. Empty queues after heuristic pruning, agreement of totals, and a list of successful samples cannot supply these guarantees.

For the board-plus-turn **parity** objective, a proof that any additional White-only exterior projects to an even number of distinct keys would suffice. That weaker route would leave the proposed exact integer open.

## 7. Evidence and replay conventions

- Primary claims are [V6 §§2 and 4.4](../vampire_parity/v06_cr0_vampire_cage.md), [V8 §2.3](../vampire_parity/v08_ep_vampire_differential.md), [V9 §2](../vampire_parity/v09_board_only_and_fixed_points.md), [P2-03 §§2–4](../phase2/p2_03_cr0_and_board_stm_completeness.md) and [P2-12](../phase2/p2_12_cleanroom_vampire_replication.md).
- Boundary context comes from [V7](../vampire_parity/v07_pocket_interior_vampires.md), [V13](../vampire_parity/v13_cold_audit_hidden_vampires.md), [P2-14](../phase2/p2_14_cold_audit_f1_f2_f3_v7_v13.md) and [F2](../fide_75_universal/f2_p3_7axis_partA.md).
- [Turn 1 directory](../../tracks/phase3/a03_audit_cr0_odd/logs/) contains `status.tsv`, `census.log`, `frames.tsv`, `guard.log`, `r3.log`, `local.log`, `extract.log`, `v7.log`, `fen.log`, `exits.log`, `games.log`, `corridor.log`, `corridor.jsonl`, the five shards per error family and `phantom_25.tsv`. The [census source](../../tracks/phase3/a03_audit_cr0_odd/exit_census.cpp) and [independent replay driver](../../tracks/phase3/a03_audit_cr0_odd/hostile.py) specify the tests.
- [Turn 2 and 3 directory](../../tracks/phase3/a03_audit_cr0_odd/logs2/) contains `bfs.log`, `compare.log`, `cage.log`, `fibers.log`, `f2.log`, `triage.log`, `backward.jsonl`, [summary](../../tracks/phase3/a03_audit_cr0_odd/logs2/summary.tsv), [case records](../../tracks/phase3/a03_audit_cr0_odd/logs2/cases.jsonl) and [final E4360 log](../../tracks/phase3/a03_audit_cr0_odd/logs2/e4360.log). The [triage driver](../../tracks/phase3/a03_audit_cr0_odd/turn2_triage.py) and [final verifier](../../tracks/phase3/a03_audit_cr0_odd/verify_e4360.py) are the operative replay specifications.

Each full UCI line below starts from the orthodox initial array with all rights, empty EP and the indicated player moving first. A Black-start game uses the rank-reflected, color-exchanged initial state with Black on move. Require each move to be legal before pushing it. Compare the first four FEN fields with legal EP for legal equality and with unconditional double-push EP for raw equality. A zero-rights no-castling game can omit initial stripping loops. Conversely one standard White-start stripping prefix is

~~~text
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8
g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
~~~

The 94 alternative histories certify reachability even though the submitted algorithm failed. The two-starter no-castling interpretation of a history with no castle follows by starting with rights absent. The ten game records concern standard chess. No new computations were run for the final write-up.

## Appendix A · All 94 constructor failures and verified repairs

Each expandable record below gives the exact input and legal target, the archived instrumented trace in order, both raw endpoints and both verified UCI histories. For E rows the constructor input is the parent and move. For G rows the full White game is the constructor input. Numerical trace tokens are header lines. Named tokens denote test hooks or a branch, waiting move, index or swap count. Repeated 3865 entries are individual unsuccessful closure calls. E4360 includes the second Black-start history. Frame tags are retained verbatim.

### A.1 · Double pushes (34)

<details>
<summary><strong>E5771</strong> · 2736/0/0 · a2a4 · opposite_miss · split_before_1</summary>

~~~text
Input    rnbqkbNr/Npppppp1/p6p/8/8/7P/PPPPPPP1/R1BQKBnR w - -   a2a4
Target   rnbqkbNr/Npppppp1/p6p/8/P7/7P/1PPPPPP1/R1BQKBnR b - -
Raw W    rnbqkbNr/Npppppp1/p6p/8/P7/7P/1PPPPPP1/R1BQKBnR b - a3
Raw B    rnbqkbNr/Npppppp1/p6p/8/P7/7P/1PPPPPP1/R1BQKBnR b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a6 a3c4 a6b8 c4a3 a7a6 a3c4 f5g3 c4e3 g3f5 e3g4 f5g3 g4h6 g3f5 h6g8 f5e3
f4d3 e3f5 d3b4 f5e3 b4c6 e3f5 c6a7 f5e3 a1b1 e3d5 b1a1 d5f4 a1b1 f4h3 b1a1 h3g1
h2h3 h7h6 a2a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5e4 c4a3 e4g5 a3c4 g5h3 c4a3 h3g1 a3c4 f5e3 h2h3 e3f5 c4a3 a7a6 a3c4 f5g3 c4e3
g3f5 e3g4 f5g3 g4h6 g3f5 h6g8 f5e3 f4d3 e3f5 d3b4 f5e3 b4c6 e3f5 c6a7 f5d4 a1b1
d4c6 b1a1 c6b8 a2a3 h7h6 a3a4
~~~

</details>

<details>
<summary><strong>E12287</strong> · 8220/0/0 · g7g5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1bqkbNr/ppppppp1/7p/8/8/P6P/1PPPPPPR/RNBQKBnn b - -   g7g5
Target   r1bqkbNr/pppppp2/7p/6p1/8/P6P/1PPPPPPR/RNBQKBnn w - -
Raw W    r1bqkbNr/pppppp2/7p/6p1/8/P6P/1PPPPPPR/RNBQKBnn w - g6
Raw B    r1bqkbNr/pppppp2/7p/6p1/8/P6P/1PPPPPPR/RNBQKBnn w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3 d3e5 e3f5
e5g4 f5e3 g4h6 e3f5 h6g8 f5e3 a2a3 e3f5 h2h3 f5e3 h1h2 e3f5 a1a2 h7h6 a2a1 f5g3
a1a2 g3h1 a2a1 g7g5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a3 b3c5 a3b1 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3f5 d3e5
f5e3 e5g4 e3f5 g4h6 f5e3 h6g8 e3f5 a2a3 f5e3 a1a2 e3f5 h2h3 f5e3 h1h2 e3f5 a2a1
h7h6 a1a2 f5g3 a2a1 g3h1 a1a2 g7g6 a2a1 g6g5
~~~

</details>

<details>
<summary><strong>E12431</strong> · 8268/0/0 · d7d5 · opposite_miss · split_before_1</summary>

~~~text
Input    1rb1kbNr/ppppppp1/7p/8/8/P6P/nPPPPPP1/RNBQKBnR b - -   d7d5
Target   1rb1kbNr/ppp1ppp1/7p/3p4/8/P6P/nPPPPPP1/RNBQKBnR w - -
Raw W    1rb1kbNr/ppp1ppp1/7p/3p4/8/P6P/nPPPPPP1/RNBQKBnR w - d6
Raw B    1rb1kbNr/ppp1ppp1/7p/3p4/8/P6P/nPPPPPP1/RNBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3 d3e5 e3f5 e5g4 f5e3 g4h6 e3f5
h6g8 f5e3 a2a3 e3f5 h2h3 a8b8 a1a2 h7h6 a2a1 f5e3 h1h2 e3d5 h2h1 d5c3 h1h2 c3a2
h2h1 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 c5e4 b3d4 e4g5 d4b3
g5h3 b3d4 h3g1 d4f3 f5e3 f3e5 e3f5 e5g4 f5e3 g4h6 e3f5 h6g8 f5e3 a2a3 e3f5 h2h3
a8b8 f4d3 h7h6 d3f4 f5e3 f4d3 e3d5 d3f4 d5c3 f4d3 c3a2 d3f4 b8a8 f4d5 a8b8 d5c3
d7d6 c3b1 d6d5
~~~

</details>

<details>
<summary><strong>E15167</strong> · 9504/0/0 · b7b5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1bqkbNr/1pppppp1/p6p/8/8/P6P/nPPPPPP1/RNBQKBnR b - -   b7b5
Target   r1bqkbNr/2ppppp1/p6p/1p6/8/P6P/nPPPPPP1/RNBQKBnR w - -
Raw W    r1bqkbNr/2ppppp1/p6p/1p6/8/P6P/nPPPPPP1/RNBQKBnR w - b6
Raw B    r1bqkbNr/2ppppp1/p6p/1p6/8/P6P/nPPPPPP1/RNBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3 d3e5 e3f5
e5g4 f5e3 g4h6 e3f5 h6g8 f5e3 a2a3 e3f5 h2h3 a7a6 a1a2 h7h6 a2a1 f5e3 h1h2 e3d5
h2h1 d5c3 h1h2 c3a2 h2h1 b7b5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5e4 c4a3 e4g5 a3c4 g5h3 c4a3 h3g1 a3c4 f5g3 c4e3 g3f5 e3g4 f5g3 g4h6 g3f5 h6g8
f5e3 a2a3 e3f5 h2h3 a7a6 f4d3 h7h6 d3f4 f5e3 f4d3 e3d5 d3f4 d5c3 f4d3 c3a2 d3f4
a8a7 f4d5 a7a8 d5c3 b7b6 c3b1 b6b5
~~~

</details>

<details>
<summary><strong>E15239</strong> · 9528/0/0 · d7d5 · opposite_miss · split_before_1</summary>

~~~text
Input    2bqkbNr/rpppppp1/p6p/8/8/P6P/1PPPPPPR/RNBQKBnn b - -   d7d5
Target   2bqkbNr/rpp1ppp1/p6p/3p4/8/P6P/1PPPPPPR/RNBQKBnn w - -
Raw W    2bqkbNr/rpp1ppp1/p6p/3p4/8/P6P/1PPPPPPR/RNBQKBnn w - d6
Raw B    2bqkbNr/rpp1ppp1/p6p/3p4/8/P6P/1PPPPPPR/RNBQKBnn w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3 d3e5 e3f5
e5g4 f5e3 g4h6 e3f5 h6g8 f5e3 a2a3 e3f5 h2h3 f5e3 h1h2 e3f5 a1a2 a7a6 a2a1 a8a7
a1a2 h7h6 a2a1 f5g3 a1a2 g3h1 a2a1 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a3 b3c5 a3b1 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3f5 d3e5
f5e3 e5g4 e3f5 g4h6 f5e3 h6g8 e3f5 a2a3 f5e3 a1a2 e3f5 h2h3 f5e3 h1h2 e3f5 a2a1
a7a6 a1a2 a8a7 a2a1 h7h6 a1a2 f5g3 a2a1 g3h1 a1a2 d7d6 a2a1 d6d5
~~~

</details>

<details>
<summary><strong>E15527</strong> · 9624/0/0 · g7g5 · opposite_miss · split_before_1</summary>

~~~text
Input    rNbk1br1/1pppppp1/p6p/8/8/P6P/1PPPPPPR/RNBQKBnn b - -   g7g5
Target   rNbk1br1/1ppppp2/p6p/6p1/8/P6P/1PPPPPPR/RNBQKBnn w - -
Raw W    rNbk1br1/1ppppp2/p6p/6p1/8/P6P/1PPPPPPR/RNBQKBnn w - g6
Raw B    rNbk1br1/1ppppp2/p6p/6p1/8/P6P/1PPPPPPR/RNBQKBnn w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3 d3b4 e3f5 b4a6 f5e3 a6b8 e3f5
a2a3 f5e3 h2h3 e3f5 h1h2 a7a6 a1a2 h7h6 a2a1 h8g8 a1a2 e8d8 a2a1 f5g3 a1a2 g3h1
a2a1 g7g5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b5 c5b3 b5a3 b3c5 a3b1
c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3f5 d3b4 f5e3 b4a6 e3f5 a6b8
f5e3 a2a3 e3f5 a1a2 f5e3 h2h3 e3f5 h1h2 a7a6 a2a1 h7h6 a1a2 h8g8 a2a1 e8d8 a1a2
f5g3 a2a1 g3h1 a1a2 g7g6 a2a1 g6g5
~~~

</details>

<details>
<summary><strong>E22241</strong> · 3924/0/0 · a2a4 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbqkbNr/1pppppp1/1p5p/8/8/7P/PPPPPPP1/R1BQKBnR w - -   a2a4
Target   nrbqkbNr/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/R1BQKBnR b - -
Raw W    nrbqkbNr/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/R1BQKBnR b - a3
Raw B    nrbqkbNr/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/R1BQKBnR b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 c4e3 f5g3 e3g4 g3f5 g4h6 f5g3 h6g8 g3f5
h2h3 a8b8 f4d3 h7h6 d3f4 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3 b6a8 d3f4 h8h7 f4d5 h7h8
d5b6 a7b6 a2a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5e4 c4a3 e4g5 a3c4 g5h3 c4a3 h3g1 a3c4 f5g3 c4e3 g3f5 e3g4 f5g3 g4h6 g3f5 h6g8
f5e3 h2h3 e3f5 f4d3 a8b8 d3f4 h7h6 f4d3 f5e3 d3f4 e3c4 f4d3 c4b6 d3f4 b6a8 f4d5
h8h7 d5b6 h7h8 a2a3 a7b6 a3a4
~~~

</details>

<details>
<summary><strong>E23594</strong> · 4464/0/0 · a2a4 · opposite_miss · split_before_1</summary>

~~~text
Input    rnbqkbNr/1pppppp1/p6p/8/8/6P1/PPPPPPP1/R1BQKBRN w - -   a2a4
Target   rnbqkbNr/1pppppp1/p6p/8/P7/6P1/1PPPPPP1/R1BQKBRN b - -
Raw W    rnbqkbNr/1pppppp1/p6p/8/P7/6P1/1PPPPPP1/R1BQKBRN b - a3
Raw B    rnbqkbNr/1pppppp1/p6p/8/P7/6P1/1PPPPPP1/R1BQKBRN b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5b3 c4a3 b3c5 a3b1 c5b3 b1c3 b3c5 c3e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3
d3f4 f5e3 h2g3 e3f5 f4d3 f5e3 d3e5 e3f5 e5g4 f5e3 g4h6 e3f5 h6g8 h7h6 a1b1 f5d4
b1a1 d4c6 a1b1 c6b8 b1a1 a7a6 a2a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5b3 a3b1 b3c5 b1c3 c5b3 c3e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3
c5e4 d3f4 e4g3 h2g3 f5e3 f4d3 e3f5 d3e5 f5e3 e5g4 e3f5 g4h6 f5e3 h6g8 e3f5 a1b1
h7h6 b1a1 f5d4 a1b1 d4c6 b1a1 c6b8 a2a3 a7a6 a3a4
~~~

</details>

<details>
<summary><strong>E28264</strong> · 7728/0/0 · g2g4 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbqkbNr/1pppppp1/1p5p/8/8/P7/1PPPPPPP/RnB1KBR1 w - -   g2g4
Target   nrbqkbNr/1pppppp1/1p5p/8/6P1/P7/1PPPPP1P/RnB1KBR1 b - -
Raw W    nrbqkbNr/1pppppp1/1p5p/8/6P1/P7/1PPPPP1P/RnB1KBR1 b - g3
Raw B    nrbqkbNr/1pppppp1/1p5p/8/6P1/P7/1PPPPP1P/RnB1KBR1 b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4 b5a3
c4e3 a3b1 e3c4 f5g3 c4e3 g3f5 e3g4 f5g3 g4h6 g3f5 h6g8 f5e3 a2a3 e3f5 h1g1 a8b8
f4d3 h7h6 d3f4 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3 b6a8 d3f4 h8h7 f4d5 h7h8 d5b6 a7b6
g2g4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5a4 c4a3 a4c3 a3c4 c3d1 c4a3 d1c3 a3c4 c3b5 c4a3 b5d4 a3c4 a8b8 c4a3 d4b3 a3c4
b3c5 c4a3 c5a4 a3c4 a4b6 c4a3 b6a8 a3c4 f5e3 c4b6 e3f5 f4d3 a7b6 d3f4 f5e3 f4d3
e3f5 d3e5 f5e3 e5g4 e3f5 g4h6 f5e3 h6g8 e3f5 a2a3 f5e3 h1g1 e3f5 a1b1 h7h6 b1a1
f5e3 a1b1 e3d1 b1a1 d1c3 g2g3 c3b1 g3g4
~~~

</details>

<details>
<summary><strong>E28626</strong> · 8714/2/0 · a7a5 · opposite_miss · split_before_1</summary>

~~~text
Input    1rb1kbrN/ppppppp1/6p1/8/8/P6P/1PPPPPP1/RnBQKBnR b - -   a7a5
Target   1rb1kbrN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/RnBQKBnR w - -
Raw W    1rb1kbrN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/RnBQKBnR w - a6
Raw B    1rb1kbrN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/RnBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a1b1 c5e4 b1a1 e4g5 a1b1 g5h3 b1a1 h3g1 h2h3 a8b8 h1h2 f5e3
h2h1 e3c4 h1h2 c4a3 h2h1 a3b1 a2a3 a7a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5a4 h1g1 a4c3 g1h1
c3b1 a2a3 f5e3 a1a2 e3f5 h1g1 a8b8 g1h1 f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2
h3g1 h2h3 a7a6 a2a1 a6a5
~~~

</details>

<details>
<summary><strong>E29034</strong> · 8856/0/0 · e2e4 · opposite_miss · split_before_1</summary>

~~~text
Input    r1bqkbrn/ppppppp1/6p1/8/8/P6P/1PPPPPP1/RNBQKBnR w - -   e2e4
Target   r1bqkbrn/ppppppp1/6p1/8/4P3/P6P/1PPP1PP1/RNBQKBnR b - -
Raw W    r1bqkbrn/ppppppp1/6p1/8/4P3/P6P/1PPP1PP1/RNBQKBnR b - e3
Raw B    r1bqkbrn/ppppppp1/6p1/8/4P3/P6P/1PPP1PP1/RNBQKBnR b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 a2a3 f5e3 h2h3 e3f5
f4d3 h8g8 d3f4 f5h4 f4d3 h4g6 d3f4 g6h8 f4g6 h7g6 e2e4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a3 b3c5 a3b1 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 a2a3 e3f5 h2h3
h8g8 f4d3 f5h4 d3f4 h4g6 f4d3 g6h8 d3f4 a8b8 f4g6 b8a8 e2e3 h7g6 e3e4
~~~

</details>

<details>
<summary><strong>E29585</strong> · 10260/0/0 · e7e5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1b1kbrN/1pppppp1/p5p1/8/8/P6P/1PPPPPP1/RnBQKBnR b - -   e7e5
Target   r1b1kbrN/1ppp1pp1/p5p1/4p3/8/P6P/1PPPPPP1/RnBQKBnR w - -
Raw W    r1b1kbrN/1ppp1pp1/p5p1/4p3/8/P6P/1PPPPPP1/RnBQKBnR w - e6
Raw B    r1b1kbrN/1ppp1pp1/p5p1/4p3/8/P6P/1PPPPPP1/RnBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a1b1 c5e4 b1a1 e4g5 a1b1 g5h3 b1a1 h3g1 h2h3 a7a6 h1h2 f5e3
h2h1 e3c4 h1h2 c4a3 h2h1 a3b1 a2a3 e7e5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5a4 h1g1 a4c3 g1h1
c3b1 a2a3 f5e3 a1a2 e3f5 h1g1 a7a6 g1h1 f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2
h3g1 h2h3 e7e6 a2a1 e6e5
~~~

</details>

<details>
<summary><strong>E29626</strong> · 10274/2/0 · e7e5 · opposite_miss · split_before_1</summary>

~~~text
Input    1rb1kbrN/1pppppp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -   e7e5
Target   1rb1kbrN/1ppp1pp1/p5p1/4p3/8/P6P/1PPPPPPR/RnBQKBn1 w - -
Raw W    1rb1kbrN/1ppp1pp1/p5p1/4p3/8/P6P/1PPPPPPR/RnBQKBn1 w - e6
Raw B    1rb1kbrN/1ppp1pp1/p5p1/4p3/8/P6P/1PPPPPPR/RnBQKBn1 w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a1b1 c5e4 b1a1 e4g5 a1b1 g5h3 b1a1 h3g1 h2h3 f5e3 h1h2 e3f5
a1b1 a7a6 b1a1 a8b8 h2h1 f5e3 h1h2 e3c4 h2h1 c4a3 h1h2 a3b1 a2a3 e7e5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 c5a4 b3d4 a4c3 d4b3
c3b1 b3d4 f5g3 d4b3 g3e4 b3d4 e4g5 d4b3 g5h3 b3d4 h3g1 a2a3 a8b8 h2h3 b8a8 h1h2
a7a6 d4b3 a8b8 b3d4 h8g8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 a1a2
e7e6 a2a1 e6e5
~~~

</details>

<details>
<summary><strong>E30216</strong> · 10476/0/0 · c7c5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1bqkbrn/1pppppp1/p5p1/8/8/P6P/1PPPPPP1/RNBQKBnR b - -   c7c5
Target   r1bqkbrn/1p1pppp1/p5p1/2p5/8/P6P/1PPPPPP1/RNBQKBnR w - -
Raw W    r1bqkbrn/1p1pppp1/p5p1/2p5/8/P6P/1PPPPPP1/RNBQKBnR w - c6
Raw B    r1bqkbrn/1p1pppp1/p5p1/2p5/8/P6P/1PPPPPP1/RNBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 h8g8 a3c4 c5b3 c4a3 b3d4 a3c4 d4c6 c4a3 c6e5 a3c4 e5g6 c4a3 g6h8 a3c4 f5e3
c4e5 e3f5 e5g6 h7g6 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 a8b8
h2h3 b8a8 f4d3 a7a6 d3f4 a8a7 f4d5 a7a8 d5c3 a8a7 c3b1 a7a8 a2a3 c7c5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
h8g8 c4a3 c5b3 a3c4 b3d4 c4a3 d4c6 a3c4 c6e5 c4a3 e5g6 a3c4 g6h8 c4e5 f5e3 e5g6
e3f5 f4d3 h7g6 d3f4 f5e3 f4d5 e3f5 d5c3 f5e3 c3b1 e3f5 a2a3 f5e3 a1a2 e3f5 h1g1
a7a6 g1h1 f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2 h3g1 h2h3 c7c6 a2a1 c6c5
~~~

</details>

<details>
<summary><strong>E31477</strong> · 10908/0/0 · g7g5 · opposite_miss · split_before_1</summary>

~~~text
Input    Nrb1kb1r/1pppppp1/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -   g7g5
Target   Nrb1kb1r/1ppppp2/1p5p/6p1/8/P6P/1PPPPPP1/RnBQKBnR w - -
Raw W    Nrb1kb1r/1ppppp2/1p5p/6p1/8/P6P/1PPPPPP1/RnBQKBnR w - g6
Raw B    Nrb1kb1r/1ppppp2/1p5p/6p1/8/P6P/1PPPPPP1/RnBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a1b1 c5e4 b1a1 e4g5 a1b1 g5h3 b1a1 h3g1
h2h3 h7h6 h1h2 f5e3 h2h1 e3c4 h1h2 c4a3 h2h1 a3b1 a2a3 g7g5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5a4 h1g1 a4c3 g1h1 c3b1 a2a3 f5e3 a1a2 e3f5 h1g1 h7h6 g1h1 f5e3 a2a1 e3d5 a1a2
d5f4 a2a1 f4h3 a1a2 h3g1 h2h3 g7g6 a2a1 g6g5
~~~

</details>

<details>
<summary><strong>E31510</strong> · 10920/0/0 · e2e4 · opposite_miss · split_before_1</summary>

~~~text
Input    Nrb1kb1r/1pppppp1/1p5p/8/8/P6P/1PPPPPPR/RnBQKBn1 w - -   e2e4
Target   Nrb1kb1r/1pppppp1/1p5p/8/4P3/P6P/1PPP1PPR/RnBQKBn1 b - -
Raw W    Nrb1kb1r/1pppppp1/1p5p/8/4P3/P6P/1PPP1PPR/RnBQKBn1 b - e3
Raw B    Nrb1kb1r/1pppppp1/1p5p/8/4P3/P6P/1PPP1PPR/RnBQKBn1 b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8
d4b3 a8b8 b3d4 h7h6 d4b3 h8h7 b3a5 h7h8 a5c4 h8h7 c4b6 h7h8 b6a8 h8h7 f4d5 h7h8
d5b6 a7b6 e2e4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5e4 a1b1 e4g5 b1a1 g5h3 a1b1 h3g1 b1a1 f5e3 a2a3 e3f5 h2h3 f5e3 h1h2 e3f5 a1b1
h7h6 b1a1 f5e3 a1b1 e3d5 b1a1 d5c3 e2e3 c3b1 e3e4
~~~

</details>

<details>
<summary><strong>E31518</strong> · 10922/2/0 · g7g5 · opposite_miss · split_before_1</summary>

~~~text
Input    Nrb1kbr1/1pppppp1/1p5p/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -   g7g5
Target   Nrb1kbr1/1ppppp2/1p5p/6p1/8/P6P/1PPPPPPR/RnBQKBn1 w - -
Raw W    Nrb1kbr1/1ppppp2/1p5p/6p1/8/P6P/1PPPPPPR/RnBQKBn1 w - g6
Raw B    Nrb1kbr1/1ppppp2/1p5p/6p1/8/P6P/1PPPPPPR/RnBQKBn1 w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a1b1 c5e4 b1a1 e4g5 a1b1 g5h3 b1a1 h3g1
h2h3 f5e3 h1h2 e3f5 a1b1 h7h6 b1a1 h8g8 h2h1 f5e3 h1h2 e3c4 h2h1 c4a3 h1h2 a3b1
a2a3 g7g5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 c5a4 b3d4 a4c3 d4b3
c3b1 b3d4 f5g3 d4b3 g3e4 b3d4 e4g5 d4b3 g5h3 b3d4 h3g1 a2a3 a8b8 h2h3 b8a8 h1h2
a8b8 d4b3 h7h6 b3d4 h8g8 d4b3 g8h8 b3a5 h8g8 a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5
h8g8 d5b6 a7b6 a1a2 g7g6 a2a1 g6g5
~~~

</details>

<details>
<summary><strong>E32180</strong> · 11150/2/0 · f7f5 · opposite_miss · split_before_1</summary>

~~~text
Input    nrb1kb1r/1ppppppp/1p6/8/8/P6P/1PPPPPPR/RNBQKBn1 b - -   f7f5
Target   nrb1kb1r/1pppp1pp/1p6/5p2/8/P6P/1PPPPPPR/RNBQKBn1 w - -
Raw W    nrb1kb1r/1pppp1pp/1p6/5p2/8/P6P/1PPPPPPR/RNBQKBn1 w - f6
Raw B    nrb1kb1r/1pppp1pp/1p6/5p2/8/P6P/1PPPPPPR/RNBQKBn1 w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3d4 a4b6 d4b3 b6a8
b3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6 a7b6 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5
d3f4 g5h3 f4d3 h3g1 d3f4 h8g8 h2h3 g8h8 h1h2 h8g8 f4d5 g8h8 d5c3 h8g8 c3b1 g8h8
a2a3 f7f5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b5 c5b3 b5a3 b3c5 a3b1
c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 a2a3 e3f5 h2h3 f5e3 h1h2 e3f5 f4d3
a8b8 d3f4 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3 b6a8 d3f4 h8g8 f4d5 g8h8 d5b6 a7b6 a1a2
f7f6 a2a1 f6f5
~~~

</details>

<details>
<summary><strong>E32607</strong> · 11294/2/0 · c7c5 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbqkb2/1ppppppr/1p5p/8/8/P6P/1PPPPPPR/RNBQKBn1 b - -   c7c5
Target   nrbqkb2/1p1ppppr/1p5p/2p5/8/P6P/1PPPPPPR/RNBQKBn1 w - -
Raw W    nrbqkb2/1p1ppppr/1p5p/2p5/8/P6P/1PPPPPPR/RNBQKBn1 w - c6
Raw B    nrbqkb2/1p1ppppr/1p5p/2p5/8/P6P/1PPPPPPR/RNBQKBn1 w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 a8b8 a3c4 c5a4 c4a3 a4b6 a3c4 b6a8 c4b6 a7b6 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5
d3f4 g5h3 f4d3 h3g1 d3f4 h8g8 h2h3 g8h8 h1h2 h7h6 f4d3 h8h7 d3f4 h7h8 f4d5 h8h7
d5c3 h7h8 c3b1 h8h7 a2a3 c7c5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a3 b3c5 a3b1 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 a2a3 e3f5 h2h3
f5e3 h1h2 e3f5 f4d3 a8b8 d3f4 h7h6 f4d3 h8h7 d3f4 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3
b6a8 d3f4 h7h8 f4d5 h8h7 d5b6 a7b6 a1a2 c7c6 a2a1 c6c5
~~~

</details>

<details>
<summary><strong>E32634</strong> · 11304/0/0 · b2b4 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbqkbNr/1pppppp1/1p5p/8/8/P6P/RPPPPPP1/2BQKBnR w - -   b2b4
Target   nrbqkbNr/1pppppp1/1p5p/8/1P6/P6P/R1PPPPP1/2BQKBnR b - -
Raw W    nrbqkbNr/1pppppp1/1p5p/8/1P6/P6P/R1PPPPP1/2BQKBnR b - b3
Raw B    nrbqkbNr/1pppppp1/1p5p/8/1P6/P6P/R1PPPPP1/2BQKBnR b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 c4e3 f5g3 e3g4 g3f5 g4h6 f5g3 h6g8 g3f5
a2a3 f5e3 a1a2 e3f5 h2h3 a8b8 f4d3 h7h6 d3f4 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3 b6a8
d3f4 h8h7 f4d5 h7h8 d5b6 a7b6 b2b4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5e4 c4a3 e4g5 a3c4 g5h3 c4a3 h3g1 a3c4 f5g3 c4e3 g3f5 e3g4 f5g3 g4h6 g3f5 h6g8
f5e3 a2a3 e3f5 a1a2 f5e3 h2h3 e3f5 f4d3 a8b8 d3f4 h7h6 f4d3 f5e3 d3f4 e3c4 f4d3
c4b6 d3f4 b6a8 f4d5 h8h7 d5b6 h7h8 b2b3 a7b6 b3b4
~~~

</details>

<details>
<summary><strong>E32669</strong> · 11316/0/0 · d7d5 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbk1br1/1pppppp1/1p5p/8/8/P6P/1PPPPPP1/RNBQKBnR b - -   d7d5
Target   nrbk1br1/1pp1ppp1/1p5p/3p4/8/P6P/1PPPPPP1/RNBQKBnR w - -
Raw W    nrbk1br1/1pp1ppp1/1p5p/3p4/8/P6P/1PPPPPP1/RNBQKBnR w - d6
Raw B    nrbk1br1/1pp1ppp1/1p5p/3p4/8/P6P/1PPPPPP1/RNBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3d4 a4b6 d4b3 b6a8
b3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6 a7b6 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5
d3f4 g5h3 f4d3 h3g1 d3f4 h8g8 h2h3 g8h8 f4d3 h7h6 d3f4 h8g8 f4d3 e8d8 d3f4 g8h8
f4d5 h8g8 d5c3 g8h8 c3b1 h8g8 a2a3 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4b6 b3d4 b6a8 d4b3 f5e3 b3a5 e3f5 a5c4 f5e3 c4b6 e3f5 f4d3 a7b6 d3f4 f5e3 f4d5
e3f5 d5c3 f5e3 c3b1 e3f5 a2a3 f5e3 a1a2 e3f5 h1g1 h7h6 g1h1 h8g8 h1g1 e8d8 g1h1
f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2 h3g1 h2h3 d7d6 a2a1 d6d5
~~~

</details>

<details>
<summary><strong>E32677</strong> · 11318/2/0 · f7f5 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbk1b2/1ppppppr/1p5p/8/8/P6P/1PPPPPP1/RNBQKBnR b - -   f7f5
Target   nrbk1b2/1pppp1pr/1p5p/5p2/8/P6P/1PPPPPP1/RNBQKBnR w - -
Raw W    nrbk1b2/1pppp1pr/1p5p/5p2/8/P6P/1PPPPPP1/RNBQKBnR w - f6
Raw B    nrbk1b2/1pppp1pr/1p5p/5p2/8/P6P/1PPPPPP1/RNBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3d4 a4b6 d4b3 b6a8
b3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6 a7b6 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5
d3f4 g5h3 f4d3 h3g1 d3f4 h8g8 h2h3 g8h8 f4d3 h7h6 d3f4 h8h7 f4d3 e8d8 d3f4 h7h8
f4d5 h8h7 d5c3 h7h8 c3b1 h8h7 a2a3 f7f5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4b6 b3d4 b6a8 d4b3 f5e3 b3a5 e3f5 a5c4 f5e3 c4b6 e3f5 f4d3 a7b6 d3f4 f5e3 f4d5
e3f5 d5c3 f5e3 c3b1 e3f5 a2a3 f5e3 a1a2 e3f5 h1g1 h7h6 g1h1 h8h7 h1g1 e8d8 g1h1
f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2 h3g1 h2h3 f7f6 a2a1 f6f5
~~~

</details>

<details>
<summary><strong>E32710</strong> · 11330/2/0 · e2e4 · opposite_miss · split_before_1</summary>

~~~text
Input    nrbk1b2/1ppppppr/1p5p/8/8/P6P/1PPPPPPR/RNBQKBn1 w - -   e2e4
Target   nrbk1b2/1ppppppr/1p5p/8/4P3/P6P/1PPP1PPR/RNBQKBn1 b - -
Raw W    nrbk1b2/1ppppppr/1p5p/8/4P3/P6P/1PPP1PPR/RNBQKBn1 b - e3
Raw B    nrbk1b2/1ppppppr/1p5p/8/4P3/P6P/1PPP1PPR/RNBQKBn1 b - -
Trace    class=0,late,2075,early,2075,2286
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 a2a3 f5e3 h2h3 e3f5 h1h2 a8b8 f4d3 h7h6
d3f4 h8h7 f4d3 e8d8 d3f4 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3 b6a8 d3f4 h7h8 f4d5 h8h7
d5b6 a7b6 e2e4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b5 c5b3 b5a3 b3c5 a3b1
c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 a2a3 e3f5 h2h3 f5e3 h1h2 e3f5 f4d3
a8b8 d3f4 h7h6 f4d3 h8h7 d3f4 e8d8 f4d3 f5e3 d3f4 e3c4 f4d3 c4b6 d3f4 b6a8 f4d5
h7h8 d5b6 h8h7 e2e3 a7b6 e3e4
~~~

</details>

<details>
<summary><strong>E33681</strong> · 11736/0/0 · d7d5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1b1kbNr/ppppppp1/7p/8/8/P5P1/1PPPPPP1/RnBQKBRN b - -   d7d5
Target   r1b1kbNr/ppp1ppp1/7p/3p4/8/P5P1/1PPPPPP1/RnBQKBRN w - -
Raw W    r1b1kbNr/ppp1ppp1/7p/3p4/8/P5P1/1PPPPPP1/RnBQKBRN w - d6
Raw B    r1b1kbNr/ppp1ppp1/7p/3p4/8/P5P1/1PPPPPP1/RnBQKBRN w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 h1g1 b3c5 d4f3 c5b3 f3g5 b3c5
g5e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3 d3f4 f5e3 h2g3 e3f5 f4d3 f5e3 d3f4 e3c4
f4d3 c4a3 d3f4 a3b1 f4d3 a8b8 d3e5 b8a8 e5g4 a8b8 g4h6 b8a8 h6g8 a8b8 a2a3 b8a8
a1a2 h7h6 a2a1 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 f5e3 f4d3 e3c4 d3f4
c4a3 f4d3 a3b1 d3f4 a8b8 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 b8a8 a2a3
a8b8 a1a2 b8a8 a2a1 h7h6 a1a2 d7d6 a2a1 d6d5
~~~

</details>

<details>
<summary><strong>E34707</strong> · 12132/0/0 · g7g5 · opposite_miss · split_before_1</summary>

~~~text
Input    1rbk1br1/1pppppp1/p6p/8/8/P5P1/nPPPPPP1/RNBQKBRN b - -   g7g5
Target   1rbk1br1/1ppppp2/p6p/6p1/8/P5P1/nPPPPPP1/RNBQKBRN w - -
Raw W    1rbk1br1/1ppppp2/p6p/6p1/8/P5P1/nPPPPPP1/RNBQKBRN w - g6
Raw B    1rbk1br1/1ppppp2/p6p/6p1/8/P5P1/nPPPPPP1/RNBQKBRN w - -
Trace    class=0,late,2097,early,2108,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a2a3 b3c5 h1g1 a8b8 d4b3 h7h6
b3d4 h8g8 d4b3 e8d8 b3d4 c5b3 d4f3 b3c5 f3g5 c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5
f4d3 c5a4 d3f4 a4c3 f4d3 c3a2 d3f4 f5g3 f4d5 b8a8 d5c3 a8b8 c3b1 a7a6 h2g3 g7g5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 f5e3 a2a3 e3f5 f4d3
a7a6 d3f4 a8b8 f4d3 h7h6 d3f4 h8g8 f4d3 e8d8 d3f4 f5e3 f4d3 e3d5 d3f4 d5c3 f4d3
c3a2 d3f4 b8a8 f4d5 a8b8 d5c3 g7g6 c3b1 g6g5
~~~

</details>

<details>
<summary><strong>E36623</strong> · 13044/0/0 · c7c5 · opposite_miss · split_before_1</summary>

~~~text
Input    1rbqkbNr/1pppppp1/p6p/8/8/P5P1/1PPPPPP1/RNBQKBRn b - -   c7c5
Target   1rbqkbNr/1p1pppp1/p6p/2p5/8/P5P1/1PPPPPP1/RNBQKBRn w - -
Raw W    1rbqkbNr/1p1pppp1/p6p/2p5/8/P5P1/1PPPPPP1/RNBQKBRn w - c6
Raw B    1rbqkbNr/1p1pppp1/p6p/2p5/8/P5P1/1PPPPPP1/RNBQKBRn w - -
Trace    class=0,late,2108,early,2097,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5e4 c4a3 e4g3 a3c4 g3h1 c4a3 f5g3 a3c4 a8b8 h2g3 b8a8 c4a3 a8b8 a3b1 b8a8
f4d3 a8b8 d3e5 b8a8 e5g4 a8b8 g4h6 b8a8 h6g8 a8b8 a2a3 b8a8 a1a2 a7a6 a2a1 a8b8
a1a2 h7h6 a2a1 c7c5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5e4 a3c4 e4g3 c4a3 g3h1 a3c4 f5g3 h2g3 a8b8 c4a3 b8a8 a3b1
a8b8 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 b8a8 a2a3 a8b8 a1a2 b8a8 a2a1
a7a6 a1a2 a8b8 a2a1 h7h6 a1a2 c7c6 a2a1 c6c5
~~~

</details>

<details>
<summary><strong>E36729</strong> · 13080/0/0 · d7d5 · opposite_miss · split_before_1</summary>

~~~text
Input    2b1kbNr/rpppppp1/p6p/8/8/P5P1/1PPPPPP1/RNBQKBRn b - -   d7d5
Target   2b1kbNr/rpp1ppp1/p6p/3p4/8/P5P1/1PPPPPP1/RNBQKBRn w - -
Raw W    2b1kbNr/rpp1ppp1/p6p/3p4/8/P5P1/1PPPPPP1/RNBQKBRn w - d6
Raw B    2b1kbNr/rpp1ppp1/p6p/3p4/8/P5P1/1PPPPPP1/RNBQKBRn w - -
Trace    class=0,late,2108,early,2097,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 h1g1 b3c5 d4b3 c5e4 b3d4 e4g3
d4b3 g3h1 b3d4 f5g3 h2g3 a8b8 d4b5 b8a8 b5a3 a8b8 a3b1 b8a8 f4d3 a8b8 d3e5 b8a8
e5g4 a8b8 g4h6 b8a8 h6g8 a8b8 a2a3 b8a8 a1a2 a7a6 a2a1 a8a7 a1a2 h7h6 a2a1 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5e4 d4b3 e4g3 b3d4
g3h1 d4b3 f5g3 b3d4 a8b8 h2g3 b8a8 d4b5 a8b8 b5a3 b8a8 a3b1 a8b8 f4d3 b8a8 d3e5
a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 b8a8 a2a3 a8b8 a1a2 b8a8 a2a1 a7a6 a1a2 a8a7 a2a1
h7h6 a1a2 d7d6 a2a1 d6d5
~~~

</details>

<details>
<summary><strong>E38787</strong> · 14162/2/0 · c7c5 · opposite_miss · split_before_1</summary>

~~~text
Input    1rb1kb1r/pppppppp/8/8/8/1P5P/1PPPPPPR/NRBQKBNn b - -   c7c5
Target   1rb1kb1r/pp1ppppp/8/2p5/8/1P5P/1PPPPPPR/NRBQKBNn w - -
Raw W    1rb1kb1r/pp1ppppp/8/2p5/8/1P5P/1PPPPPPR/NRBQKBNn w - c6
Raw B    1rb1kb1r/pp1ppppp/8/2p5/8/1P5P/1PPPPPPR/NRBQKBNn w - -
Trace    class=0,late,routeB,2252,routeW,2243,BFS5000,2281,early,2108,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 c5a4 b3a1 a4c5
f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4h3 f5e3 h3g1 e3f5 h2h3 f5e3 h1h2 e3f5 h2h1 a8b8
h1h2 f5g3 g1f3 g3h1 f3g1 c7c5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 c5a4 d4b3 a4c5 b3a1
c5b3 a2b3 f5e3 h2h3 e3f5 h1h2 a8b8 f4d3 f5g3 d3f4 g3h1 f4d3 b8a8 d3e5 a8b8 e5f3
c7c6 f3g1 c6c5
~~~

</details>

<details>
<summary><strong>E39139</strong> · 14280/0/0 · a7a5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1b1kbNr/ppppppp1/7p/8/8/1P5P/1PPPPPPR/NRBQKBn1 b - -   a7a5
Target   r1b1kbNr/1pppppp1/7p/p7/8/1P5P/1PPPPPPR/NRBQKBn1 w - -
Raw W    r1b1kbNr/1pppppp1/7p/p7/8/1P5P/1PPPPPPR/NRBQKBn1 w - a6
Raw B    r1b1kbNr/1pppppp1/7p/p7/8/1P5P/1PPPPPPR/NRBQKBn1 w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 c5a4 b3a1 a4c5
f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1
d3f4 a8b8 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 b8a8 h2h3 a8b8 h1h2 b8a8
h2h1 h7h6 h1h2 a7a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 c5a4 d4b3 a4c5 b3a1
c5b3 a2b3 f5g3 f4d3 g3e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 a8b8 d3e5 b8a8 e5g4
a8b8 g4h6 b8a8 h6g8 a8b8 h2h3 b8a8 h1h2 h7h6 h2h1 a7a6 h1h2 a6a5
~~~

</details>

<details>
<summary><strong>E39553</strong> · 14472/0/0 · d7d5 · opposite_miss · split_before_1</summary>

~~~text
Input    rNb1kb1r/1ppppppp/p7/8/8/1P5P/1PPPPPP1/NRBQKBnR b - -   d7d5
Target   rNb1kb1r/1pp1pppp/p7/3p4/8/1P5P/1PPPPPP1/NRBQKBnR w - -
Raw W    rNb1kb1r/1pp1pppp/p7/3p4/8/1P5P/1PPPPPP1/NRBQKBnR w - d6
Raw B    rNb1kb1r/1pp1pppp/p7/3p4/8/1P5P/1PPPPPP1/NRBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 c5a4 b3a1 a4c5
f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1
d3f4 h8g8 f4d3 g8h8 d3b4 h8g8 b4a6 g8h8 a6b8 h8g8 h2h3 g8h8 h1h2 a7a6 h2h1 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 c5a4 d4b3 a4c5 b3a1
c5b3 a2b3 f5g3 f4d3 g3e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 h8g8 d3b4 g8h8 b4a6
h8g8 a6b8 g8h8 h2h3 h8g8 h1h2 g8h8 h2h1 a7a6 h1h2 d7d6 h2h1 d6d5
~~~

</details>

<details>
<summary><strong>E39561</strong> · 14474/2/0 · b7b5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1b1kbr1/1ppppppp/p7/8/8/1P5P/nPPPPPP1/NRBQKBNR b - -   b7b5
Target   r1b1kbr1/2pppppp/p7/1p6/8/1P5P/nPPPPPP1/NRBQKBNR w - -
Raw W    r1b1kbr1/2pppppp/p7/1p6/8/1P5P/nPPPPPP1/NRBQKBNR w - b6
Raw B    r1b1kbr1/2pppppp/p7/1p6/8/1P5P/nPPPPPP1/NRBQKBNR w - -
Trace    class=0,late,2108,early,2097,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 c5a4 b3a1 a4c5
f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4h3 f5e3 h3g1 e3f5 h2h3 a7a6 h1h2 h8g8 h2h1 f5e3
h1h2 e3d5 h2h1 d5c3 h1h2 c3a2 h2h1 b7b5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 c5a4 d4b3 a4c5 b3a1
c5b3 a2b3 f5e3 h2h3 e3f5 f4d3 a7a6 d3f4 h8g8 f4d3 f5e3 d3f4 e3d5 f4d3 d5c3 d3f4
c3a2 f4d3 a8a7 d3e5 a7a8 e5f3 b7b6 f3g1 b6b5
~~~

</details>

<details>
<summary><strong>E39985</strong> · 14616/0/0 · g7g5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1bqkbNr/1pppppp1/p6p/8/8/1P5P/1PPPPPP1/NRBQKBnR b - -   g7g5
Target   r1bqkbNr/1ppppp2/p6p/6p1/8/1P5P/1PPPPPP1/NRBQKBnR w - -
Raw W    r1bqkbNr/1ppppp2/p6p/6p1/8/1P5P/1PPPPPP1/NRBQKBnR w - g6
Raw B    r1bqkbNr/1ppppp2/p6p/6p1/8/1P5P/1PPPPPP1/NRBQKBnR w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
a1b1 c5a4 c4a5 a4c5 a5b3 c5a4 b3a1 a4c5 f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4d3 f5g3
d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 a8b8 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8
g4h6 a8b8 h6g8 b8a8 h2h3 a7a6 h1h2 h7h6 h2h1 g7g5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 a1b1 b3c5 c4a5 c5a4 a5b3 a4c5 b3a1 c5b3 a2b3 f5g3 f4d3 g3e4 d3f4 e4g5 f4d3
g5h3 d3f4 h3g1 f4d3 a8b8 d3e5 b8a8 e5g4 a8b8 g4h6 b8a8 h6g8 a8b8 h2h3 b8a8 h1h2
a7a6 h2h1 h7h6 h1h2 g7g6 h2h1 g6g5
~~~

</details>

<details>
<summary><strong>E40057</strong> · 14640/0/0 · b7b5 · opposite_miss · split_before_1</summary>

~~~text
Input    2bqkbNr/rpppppp1/p6p/8/8/1P5P/1PPPPPPR/NRBQKBn1 b - -   b7b5
Target   2bqkbNr/r1ppppp1/p6p/1p6/8/1P5P/1PPPPPPR/NRBQKBn1 w - -
Raw W    2bqkbNr/r1ppppp1/p6p/1p6/8/1P5P/1PPPPPPR/NRBQKBn1 w - b6
Raw B    2bqkbNr/r1ppppp1/p6p/1p6/8/1P5P/1PPPPPPR/NRBQKBn1 w - -
Trace    class=0,late,2075,early,2075,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
a1b1 c5a4 c4a5 a4c5 a5b3 c5a4 b3a1 a4c5 f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4d3 f5g3
d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 a8b8 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8
g4h6 a8b8 h6g8 b8a8 h2h3 a8b8 h1h2 b8a8 h2h1 a7a6 h1h2 a8a7 h2h1 h7h6 h1h2 b7b5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 a1b1 b3c5 c4a5 c5a4 a5b3 a4c5 b3a1 c5b3 a2b3 f5g3 f4d3 g3e4 d3f4 e4g5 f4d3
g5h3 d3f4 h3g1 f4d3 a8b8 d3e5 b8a8 e5g4 a8b8 g4h6 b8a8 h6g8 a8b8 h2h3 b8a8 h1h2
a7a6 h2h1 a8a7 h1h2 h7h6 h2h1 b7b6 h1h2 b6b5
~~~

</details>

<details>
<summary><strong>E43360</strong> · 16416/0/0 · f7f5 · opposite_miss · split_before_1</summary>

~~~text
Input    r1bqkbNr/1pppppp1/p6p/8/8/1P5P/1PPPPPP1/nRBQKBNR b - -   f7f5
Target   r1bqkbNr/1pppp1p1/p6p/5p2/8/1P5P/1PPPPPP1/nRBQKBNR w - -
Raw W    r1bqkbNr/1pppp1p1/p6p/5p2/8/1P5P/1PPPPPP1/nRBQKBNR w - f6
Raw B    r1bqkbNr/1pppp1p1/p6p/5p2/8/1P5P/1PPPPPP1/nRBQKBNR w - -
Trace    class=0,late,2097,early,2097,2286,1949
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
a1b1 c5b3 c4a3 b3a1 a3c4 f5d4 c4a3 d4b3 a3c4 a8b8 a2b3 b8a8 c4e5 a8b8 e5f3 b8a8
f3g1 a8b8 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 b8a8 h2h3 a7a6 h1h2 h7h6
h2h1 f7f5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 a1b1 b3c5 c4a3 c5b3 a3c4 b3a1 c4a3 f5d4 a3c4 d4b3 a2b3 a8b8 c4e3 b8a8 e3g4
a8b8 g4h6 b8a8 h6g8 a8b8 h2h3 b8a8 f4d3 a7a6 d3f4 h7h6 f4d3 a8a7 d3e5 a7a8 e5f3
f7f6 f3g1 f6f5
~~~

</details>

### A.2 · Checking knight captures (23)

<details>
<summary><strong>E28627</strong> · 8715/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    1rbk1brN/ppppppp1/6p1/8/8/P6P/1PPPPPP1/RnBQKBnR w - -   h8f7
Target   1rbk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw W    1rbk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw B    1rbk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8
b3d4 e8d8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3
h8g8 b3d4 e8d8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E28642</strong> · 8721/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    r1bk1brN/ppppppp1/6p1/8/8/P6P/1PPPPPPR/RnBQKBn1 w - -   h8f7
Target   r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw W    r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw B    r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8
d4b3 h8g8 b3d4 e8d8 d4f3 a8b8 f3h4 b8a8 h4g6 a8b8 g6h8 b8a8 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2
b8a8 d4b3 h8g8 b3d4 e8d8 d4f3 a8b8 f3h4 b8a8 h4g6 a8b8 g6h8 b8a8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E28833</strong> · 8787/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    r1bk1brN/ppppppp1/6p1/8/8/P6P/1PPPPPP1/RnBK1BnR w - -   h8f7
Target   r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw W    r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw B    r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 h8g8 e1d1 e8d8 d4f3 a8b8 f3h4 b8a8 h4g6 a8b8 g6h8 b8a8
f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 h8g8 e1d1 e8d8 d4f3 a8b8 f3h4 b8a8 h4g6 a8b8 g6h8
b8a8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E28839</strong> · 8789/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    1rbk1brN/ppppppp1/6p1/8/8/P6P/1PPPPPP1/RnB1KBnR w - -   h8f7
Target   1rbk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw W    1rbk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw B    1rbk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8 b3d4 e8d8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8
g6h8 a8b8 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8 b3d4 e8d8 d4f3 b8a8 f3h4 a8b8 h4g6
b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E28875</strong> · 8801/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    r1bk1brN/ppppppp1/6p1/8/8/P6P/1PPPPPPR/RnB1KBn1 w - -   h8f7
Target   r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw W    r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw B    r1bk1br1/pppppNp1/6p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 h8g8 b3d4 e8d8 d4f3 a8b8 f3h4 b8a8
h4g6 a8b8 g6h8 b8a8 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 h8g8 b3d4 e8d8 d4f3 a8b8 f3h4
b8a8 h4g6 a8b8 g6h8 b8a8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E29627</strong> · 10275/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    1rbk1brN/1pppppp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 w - -   h8f7
Target   1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw W    1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw B    1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8
d4b3 a7a6 b3d4 a8b8 d4b3 h8g8 b3d4 e8d8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8 a8b8
f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2
b8a8 d4b3 a7a6 b3d4 a8b8 d4b3 h8g8 b3d4 e8d8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8
a8b8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E29632</strong> · 10277/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    2bk1brN/rpppppp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 w - -   h8f7
Target   2bk1br1/rppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw W    2bk1br1/rppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw B    2bk1br1/rppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8
d4b3 a7a6 b3d4 a8a7 d4b3 h8g8 b3d4 e8d8 d4f3 a7a8 f3h4 a8a7 h4g6 a7a8 g6h8 a8a7
f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2
b8a8 d4b3 a7a6 b3d4 a8a7 d4b3 h8g8 b3d4 e8d8 d4f3 a7a8 f3h4 a8a7 h4g6 a7a8 g6h8
a8a7 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E29918</strong> · 10375/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    1rbk1brN/1pppppp1/p5p1/8/8/P6P/1PPPPPP1/RnBK1BnR w - -   h8f7
Target   1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw W    1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw B    1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a7a6 d4b3 a8b8 b3d4 h8g8 e1d1 e8d8 d4f3 b8a8 f3h4 a8b8
h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a7a6 d4b3 a8b8 b3d4 h8g8 e1d1 e8d8 d4f3 b8a8 f3h4
a8b8 h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E29984</strong> · 10397/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    1rbk1brN/1pppppp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 w - -   h8f7
Target   1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw W    1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw B    1rbk1br1/1ppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 a7a6 b3d4 a8b8 d4b3 h8g8 b3d4 e8d8
d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 a7a6 b3d4 a8b8 d4b3 h8g8 b3d4
e8d8 d4f3 b8a8 f3h4 a8b8 h4g6 b8a8 g6h8 a8b8 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E29996</strong> · 10401/0/5 · h8f7 · opposite_miss · prepay_f7</summary>

~~~text
Input    2bk1brN/rpppppp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 w - -   h8f7
Target   2bk1br1/rppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw W    2bk1br1/rppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw B    2bk1br1/rppppNp1/p5p1/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 a7a6 b3d4 a8a7 d4b3 h8g8 b3d4 e8d8
d4f3 a7a8 f3h4 a8a7 h4g6 a7a8 g6h8 a8a7 f4g6 h7g6 h8f7
Black start
f7f6 g1f3 b8a6 f3e5 a6b8 e5g4 b8a6 g4f6 e8f7 f6g4 f7e8 g4e5 a6b8 e5f3 b8a6 f3g1
a6b8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 a7a6 b3d4 a8a7 d4b3 h8g8 b3d4
e8d8 d4f3 a7a8 f3h4 a8a7 h4g6 a7a8 g6h8 a8a7 f4g6 h7g6 h8f7
~~~

</details>

<details>
<summary><strong>E30936</strong> · 10719/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrbqkb1r/1ppppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR w - -   a8c7
Target   1rbqkb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw W    1rbqkb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw B    1rbqkb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3b1 a3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1
a2a3 a8b8 h2h3 b8a8 c4e3 a8b8 e3c4 h8g8 c4b6 g8h8 b6a8 h8g8 f4d5 g8h8 d5b6 a7b6
a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a3 c5a4 a3c4 a4c3 c4a3 c3b1 a3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4
h3g1 a2a3 a8b8 h2h3 b8a8 c4e3 a8b8 e3c4 h8g8 c4b6 g8h8 b6a8 h8g8 f4d5 g8h8 d5b6
a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E30985</strong> · 10737/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kb1r/1ppppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR w - -   a8c7
Target   1rb1kb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw W    1rb1kb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw B    1rb1kb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8
b3a5 g8h8 a5c4 h8g8 c4b6 g8h8 b6a8 h8g8 f4d5 g8h8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3
h8g8 b3a5 g8h8 a5c4 h8g8 c4b6 g8h8 b6a8 h8g8 f4d5 g8h8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31011</strong> · 10747/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kbr1/1ppppppp/1p6/8/8/P6P/1PPPPPPR/RnBQKBn1 w - -   a8c7
Target   1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw W    1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw B    1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8
d4b3 a8b8 b3d4 h8g8 d4b3 g8h8 b3a5 h8g8 a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8
d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2
b8a8 d4b3 a8b8 b3d4 h8g8 d4b3 g8h8 b3a5 h8g8 a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5
h8g8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31082</strong> · 10773/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrbqkb1r/1ppppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR w - -   a8c7
Target   1rbqkb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw W    1rbqkb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw B    1rbqkb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4 b5a3
c4e3 a3b1 e3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 a2a3 a8b8 h2h3 b8a8
c4e3 a8b8 e3c4 h8g8 c4b6 g8h8 b6a8 h8g8 f4d5 g8h8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4
b5a3 c4e3 a3b1 e3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 a2a3 a8b8 h2h3
b8a8 c4e3 a8b8 e3c4 h8g8 c4b6 g8h8 b6a8 h8g8 f4d5 g8h8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31112</strong> · 10783/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrbqkbr1/1ppppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 w - -   a8c7
Target   1rbqkbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw W    1rbqkbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw B    1rbqkbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4 b5a3
c4e3 a3b1 e3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 a2a3 a8b8 h2h3 b8a8
h1h2 a8b8 c4e3 h8g8 e3c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4
b5a3 c4e3 a3b1 e3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 a2a3 a8b8 h2h3
b8a8 h1h2 a8b8 c4e3 h8g8 e3c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31189</strong> · 10809/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kb1r/1ppppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR w - -   a8c7
Target   1rb1kb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw W    1rb1kb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw B    1rb1kb1r/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8 b3a5 g8h8 a5c4 h8g8 c4b6 g8h8 b6a8 h8g8
f4d5 g8h8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8 b3a5 g8h8 a5c4 h8g8 c4b6 g8h8 b6a8
h8g8 f4d5 g8h8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31207</strong> · 10815/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kbr1/1ppppppp/1p6/8/8/P6P/1PPPPPP1/RnBK1BnR w - -   a8c7
Target   1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw W    1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw B    1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8 b3d4 b8a8 e1d1 a8b8 d4b3 g8h8 b3a5 h8g8
a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h8g8 b3d4 b8a8 e1d1 a8b8 d4b3 g8h8 b3a5
h8g8 a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31249</strong> · 10829/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kbr1/1ppppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 w - -   a8c7
Target   1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw W    1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Raw B    1rb1kbr1/1pNppppp/1p6/8/8/P6P/1PPPPPPR/RnB1KBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 a8b8 b3d4 h8g8 d4b3 g8h8 b3a5 h8g8
a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 h1h2 b8a8 d4b3 a8b8 b3d4 h8g8 d4b3 g8h8 b3a5
h8g8 a5c4 g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31409</strong> · 10883/2/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrbqkb2/1ppppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR w - -   a8c7
Target   1rbqkb2/1pNppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw W    1rbqkb2/1pNppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw B    1rbqkb2/1pNppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3b1 a3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1
a2a3 a8b8 h2h3 b8a8 c4e3 a8b8 e3c4 h7h6 c4e3 h8h7 e3c4 h7h8 c4b6 h8h7 b6a8 h7h8
f4d5 h8h7 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a3 c5a4 a3c4 a4c3 c4a3 c3b1 a3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4
h3g1 a2a3 a8b8 h2h3 b8a8 c4e3 a8b8 e3c4 h7h6 c4e3 h8h7 e3c4 h7h8 c4b6 h8h7 b6a8
h7h8 f4d5 h8h7 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31419</strong> · 10887/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrbqkb1r/1pppppp1/1p5p/8/8/P6P/1PPPPPPR/RnBQKBn1 w - -   a8c7
Target   1rbqkb1r/1pNpppp1/1p5p/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw W    1rbqkb1r/1pNpppp1/1p5p/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Raw B    1rbqkb1r/1pNpppp1/1p5p/8/8/P6P/1PPPPPPR/RnBQKBn1 b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3b1 a3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1
a2a3 a8b8 h2h3 b8a8 h1h2 a8b8 c4e3 h7h6 e3c4 h8h7 c4b6 h7h8 b6a8 h8h7 f4d5 h7h8
d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a3 c5a4 a3c4 a4c3 c4a3 c3b1 a3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4
h3g1 a2a3 a8b8 h2h3 b8a8 h1h2 a8b8 c4e3 h7h6 e3c4 h8h7 c4b6 h7h8 b6a8 h8h7 f4d5
h7h8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31489</strong> · 10912/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kb2/1ppppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR w - -   a8c7
Target   1rb1kb2/1pNppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw W    1rb1kb2/1pNppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Raw B    1rb1kb2/1pNppppr/1p5p/8/8/P6P/1PPPPPP1/RnBQKBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3 f5g3
b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h7h6
b3d4 h8h7 d4b3 h7h8 b3a5 h8h7 a5c4 h7h8 c4b6 h8h7 b6a8 h7h8 f4d5 h8h7 d5b6 a7b6
a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3b1 d4b3
f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3
h7h6 b3d4 h8h7 d4b3 h7h8 b3a5 h8h7 a5c4 h7h8 c4b6 h8h7 b6a8 h7h8 f4d5 h8h7 d5b6
a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31633</strong> · 10963/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrbqkb1r/1pppppp1/1p5p/8/8/P6P/1PPPPPP1/RnBK1BnR w - -   a8c7
Target   1rbqkb1r/1pNpppp1/1p5p/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw W    1rbqkb1r/1pNpppp1/1p5p/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Raw B    1rbqkb1r/1pNpppp1/1p5p/8/8/P6P/1PPPPPP1/RnBK1BnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4 b5a3
c4e3 a3b1 e3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 a2a3 a8b8 h2h3 b8a8
c4e3 a8b8 e3c4 h7h6 e1d1 h8h7 c4b6 h7h8 b6a8 h8h7 f4d5 h7h8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e3 d4b5 e3c4
b5a3 c4e3 a3b1 e3c4 f5g3 c4a3 g3e4 a3c4 e4g5 c4a3 g5h3 a3c4 h3g1 a2a3 a8b8 h2h3
b8a8 c4e3 a8b8 e3c4 h7h6 e1d1 h8h7 c4b6 h7h8 b6a8 h8h7 f4d5 h7h8 d5b6 a7b6 a8c7
~~~

</details>

<details>
<summary><strong>E31800</strong> · 11020/0/5 · a8c7 · opposite_miss · prepay_c7</summary>

~~~text
Input    Nrb1kbr1/1pppppp1/1p5p/8/8/P6P/1PPPPPP1/RnB1KBnR w - -   a8c7
Target   1rb1kbr1/1pNpppp1/1p5p/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw W    1rb1kbr1/1pNpppp1/1p5p/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Raw B    1rb1kbr1/1pNpppp1/1p5p/8/8/P6P/1PPPPPP1/RnB1KBnR b - -
Trace    class=5,2731
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3 h3g1
b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h7h6 b3d4 h8g8 d4b3 g8h8 b3a5 h8g8 a5c4 g8h8
c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
Black start
c7c6 b1a3 g8h6 a3b5 h6g8 b5d4 g8h6 d4c6 h6g8 c6d4 g8h6 d4b5 h6g8 b5a3 g8h6 a3b1
h6g8 b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1
f6g8 b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4
h6f5 c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3
d1c3 b3d4 c3e4 d4b3 e4c3 b3d4 c3b1 d4b3 f5g3 b3d4 g3e4 d4b3 e4g5 b3d4 g5h3 d4b3
h3g1 b3d4 a8b8 a2a3 b8a8 h2h3 a8b8 d4b3 h7h6 b3d4 h8g8 d4b3 g8h8 b3a5 h8g8 a5c4
g8h8 c4b6 h8g8 b6a8 g8h8 f4d5 h8g8 d5b6 a7b6 a8c7
~~~

</details>

### A.3 · Occupied-home edge pushes (26)

<details>
<summary><strong>E7886</strong> · 5619/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rbqkbNr/ppppppp1/7p/8/8/P7/nPPPPPPP/RNBQKBnR w - -   a3a4
Target   1rbqkbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw W    1rbqkbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw B    1rbqkbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 a2a3 a8b8 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3
d3f4 e3d5 f4d3 d5c3 d3f4 c3a2 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 h7h6
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4e3 b3c5 e3g4 c5b3 g4h6 b3c5 h6g8 a8b8 f4d3 h7h6 d3f4 c5e4 f4d3 e4g5 d3f4
g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E8003</strong> · 5658/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rb1kbNr/ppppppp1/7p/8/8/P7/nPPPPPPP/RNBQKBnR w - -   a3a4
Target   1rb1kbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw W    1rb1kbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw B    1rb1kbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 a8b8 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3 d3f4 e3d5 f4d3 d5c3
d3f4 c3a2 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 h7h6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4f3 c5b3 f3e5 b3c5 e5g4
c5b3 g4h6 b3c5 h6g8 a8b8 f4d3 h7h6 d3f4 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E8039</strong> · 5670/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rb1kbNr/ppppppp1/7p/8/8/P7/nPPPPPPP/RNBQKBRn w - -   a3a4
Target   1rb1kbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBRn b - -
Raw W    1rb1kbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBRn b - -
Raw B    1rb1kbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h1g1 b3c5 f4d3 a8b8 d3f4 c5e4 f4d3 e4g3 d3f4 g3h1 f4d3 f5e3 d3f4 e3d5
f4d3 d5c3 d3f4 c3a2 f4d3 b8a8 d3e5 a8b8 e5g4 b8a8 g4h6 a8b8 h6g8 h7h6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4f3 c5b3 f3e5 b3c5 e5g4
c5b3 g4h6 b3c5 h6g8 c5b3 h1g1 b3c5 f4d3 a8b8 d3f4 h7h6 f4d3 c5e4 d3f4 e4g3 f4d3
g3h1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E8219</strong> · 5730/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rbqkbNr/ppppppp1/7p/8/8/P7/nPPPPPPP/RNB1KBnR w - -   a3a4
Target   1rbqkbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw W    1rbqkbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw B    1rbqkbNr/ppppppp1/7p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4a3 d4b3 a3b1 b3d4
f4d3 d4b3 d3e5 b3d4 e5g4 d4b3 g4h6 b3d4 h6g8 d4b3 a2a3 b3d4 a1a2 a8b8 a2a1 h7h6
a1a2 f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2 h3g1 a2a1 d4b5 e1d1 b5c3 d1e1 c3a2
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5a4 c4a3 a4c3 a3c4 c3d1 c4a3 d1c3 a3c4 c3b5 c4a3 b5d4 a3c4 d4b3 c4e3 b3d4 e3g4
d4b3 g4h6 b3d4 h6g8 a8b8 f4d3 h7h6 d3f4 d4e6 f4d3 e6g5 d3f4 g5h3 f4d3 h3g1 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E8966</strong> · 6195/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    rNbk1br1/1ppppppp/p7/8/8/P7/nPPPPPPP/RNBQKBnR w - -   a3a4
Target   rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw W    rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw B    rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 h8g8 f4d3 e8d8 d3f4 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3d5
d3f4 d5c3 f4d3 c3a2 d3f4 g8h8 f4d3 h8g8 d3b4 g8h8 b4a6 h8g8 a6b8 a7a6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4c6 c5b3 c6b8 b3c5 f4d3
a7a6 d3f4 h8g8 f4d3 e8d8 d3f4 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3
e3d5 d3f4 d5b4 f4d5 a8a7 d5c3 a7a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E9002</strong> · 6207/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    rNbk1br1/1ppppppp/p7/8/8/P7/nPPPPPPP/RNBQKBRn w - -   a3a4
Target   rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNBQKBRn b - -
Raw W    rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNBQKBRn b - -
Raw B    rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h1g1 b3c5 f4d3 h8g8 d3f4 e8d8 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1 d3f4 f5e3
f4d3 e3d5 d3f4 d5c3 f4d3 c3a2 d3f4 g8h8 f4d3 h8g8 d3b4 g8h8 b4a6 h8g8 a6b8 a7a6
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4c6 c5b3 c6b8 b3c5 h1g1
a7a6 f4d3 h8g8 d3f4 e8d8 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1 d3f4 f5e3 f4d3 e3d5 d3f4
d5b4 f4d5 a8a7 d5c3 a7a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E9404</strong> · 6341/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    rNbk1br1/1ppppppp/p7/8/8/P7/nPPPPPPP/RNB1KBnR w - -   a3a4
Target   rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw W    rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw B    rNbk1br1/1ppppppp/p7/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b5 e4c3 b5a3 c3e4 a3b1 e4c3 f4d3 c3e4 d3b4 e4c3 b4a6 c3e4 a6b8 e4c3
a2a3 c3e4 a1a2 a7a6 a2a1 h8g8 a1a2 e8d8 a2a1 f5e3 a1a2 e3d5 a2a1 d5f4 a1a2 f4h3
a2a1 h3g1 e1d1 e4c3 d1e1 c3a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 c5a4 b3d4 a4c3 d4b3
c3d1 b3d4 d1c3 d4b3 c3e4 b3d4 e4c3 d4c6 c3e4 c6b8 a7a6 f4d3 h8g8 d3f4 e8d8 f4d3
e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8a7 d5c3 a7a8 a2a4
b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E9983</strong> · 6534/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1b1kbNr/1pppppp1/p6p/8/8/P7/nPPPPPPP/RNBQKBnR w - -   a3a4
Target   r1b1kbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw W    r1b1kbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Raw B    r1b1kbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNBQKBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4f3 b3c5 f3e5 c5b3 e5g4 b3c5
g4h6 c5b3 h6g8 b3c5 a2a3 h7h6 f4d3 c5e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4d3 f5e3
d3f4 e3d5 f4d3 d5c3 d3f4 c3a2 f4d5 a8b8 d5c3 b8a8 c3b1 a7a6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4f3 c5b3 f3e5 b3c5 e5g4
c5b3 g4h6 b3c5 h6g8 a7a6 f4d3 h7h6 d3f4 c5e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8a7 d5c3 a7a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E10307</strong> · 6642/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1bqkbNr/1pppppp1/p6p/8/8/P7/nPPPPPPP/RNB1KBnR w - -   a3a4
Target   r1bqkbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw W    r1bqkbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw B    r1bqkbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4a3 d4b3 a3b1 b3d4
f4d3 d4b3 d3e5 b3d4 e5g4 d4b3 g4h6 b3d4 h6g8 d4b3 a2a3 b3d4 a1a2 a7a6 a2a1 h7h6
a1a2 f5e3 a2a1 e3d5 a1a2 d5f4 a2a1 f4h3 a1a2 h3g1 a2a1 d4b5 e1d1 b5c3 d1e1 c3a2
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5a4 c4a3 a4c3 a3c4 c3d1 c4a3 d1c3 a3c4 c3b5 c4a3 b5d4 a3c4 d4b3 c4e3 b3d4 e3g4
d4b3 g4h6 b3d4 h6g8 a7a6 f4d3 h7h6 d3f4 d4e6 f4d3 e6g5 d3f4 g5h3 f4d3 h3g1 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8a7 d5c3 a7a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E10631</strong> · 6750/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1b1kbNr/1pppppp1/p6p/8/8/P7/nPPPPPPP/RNB1KBnR w - -   a3a4
Target   r1b1kbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw W    r1b1kbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Raw B    r1b1kbNr/1pppppp1/p6p/8/P7/8/nPPPPPPP/RNB1KBnR b - -
Trace    class=6,BFS5000_g1h3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5a4 d4b3 a4c3 b3d4 c3d1 d4b3 d1c3
b3d4 c3e4 d4b5 e4c3 b5a3 c3e4 a3b1 e4c3 f4d3 c3e4 d3e5 e4c3 e5g4 c3e4 g4h6 e4c3
h6g8 c3e4 a2a3 a7a6 a1a2 h7h6 a2a1 f5e3 a1a2 e3d5 a2a1 d5f4 a1a2 f4h3 a2a1 h3g1
e1d1 e4c3 d1e1 c3a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 c5a4 b3d4 a4c3 d4b3
c3d1 b3d4 d1c3 d4b3 c3e4 b3d4 e4c3 d4f3 c3e4 f3e5 e4c3 e5g4 c3e4 g4h6 e4c3 h6g8
c3e4 f4d3 a7a6 d3f4 h7h6 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 f5e3 f4d3 e3d5 d3f4
d5b4 f4d5 a8a7 d5c3 a7a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E12269</strong> · 8214/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1bqkbNr/ppppppp1/7p/8/8/P6P/nPPPPPP1/RNBQKBRn w - -   a3a4
Target   r1bqkbNr/ppppppp1/7p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw W    r1bqkbNr/ppppppp1/7p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw B    r1bqkbNr/ppppppp1/7p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 a2a3 c5b3 h2h3 b3c5 h1g1 c5e4 f4d3 e4g3 d3f4 g3h1 f4d3 f5e3
d3f4 e3d5 f4d3 d5c3 d3f4 c3a2 f4d3 a8b8 d3e5 b8a8 e5g4 a8b8 g4h6 b8a8 h6g8 h7h6
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4e3 b3c5 e3g4 c5b3 g4h6 b3c5 h6g8 c5b3 h2h3 b3c5 h1g1 h7h6 f4d3 c5e4 d3f4
e4g3 f4d3 g3h1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8b8 d5c3 b8a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E12449</strong> · 8274/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1b1kbNr/ppppppp1/7p/8/8/P6P/nPPPPPP1/RNBQKBRn w - -   a3a4
Target   r1b1kbNr/ppppppp1/7p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw W    r1b1kbNr/ppppppp1/7p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw B    r1b1kbNr/ppppppp1/7p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h2h3 b3c5 h1g1 c5e4 f4d3 e4g3 d3f4 g3h1 f4d3 f5e3 d3f4 e3d5 f4d3 d5c3
d3f4 c3a2 f4d3 a8b8 d3e5 b8a8 e5g4 a8b8 g4h6 b8a8 h6g8 h7h6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4f3 c5b3 f3e5 b3c5 e5g4
c5b3 g4h6 b3c5 h6g8 c5b3 h2h3 b3c5 h1g1 h7h6 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8b8 d5c3 b8a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E15212</strong> · 9519/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    2bqkbNr/rpppppp1/p6p/8/8/P6P/nPPPPPP1/RNBQKBRn w - -   a3a4
Target   2bqkbNr/rpppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw W    2bqkbNr/rpppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw B    2bqkbNr/rpppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5b3 a3b1 b3c5 a2a3 c5b3 h2h3 b3c5 h1g1 a7a6 f4d3 a8a7 d3f4 c5e4 f4d3 e4g3
d3f4 g3h1 f4d3 f5e3 d3f4 e3d5 f4d3 d5c3 d3f4 c3a2 f4d3 a7a8 d3e5 a8a7 e5g4 a7a8
g4h6 a8a7 h6g8 h7h6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4e3 b3c5 e3g4 c5b3 g4h6 b3c5 h6g8 c5b3 h2h3 b3c5 h1g1 a7a6 f4d3 a8a7 d3f4
h7h6 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a7a8 d5c3
a8a7 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E15473</strong> · 9606/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    rNbk1br1/1pppppp1/p6p/8/8/P6P/nPPPPPP1/RNBQKBRn w - -   a3a4
Target   rNbk1br1/1pppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw W    rNbk1br1/1pppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw B    rNbk1br1/1pppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h2h3 b3c5 h1g1 h7h6 f4d3 h8g8 d3f4 e8d8 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1
d3f4 f5e3 f4d3 e3d5 d3f4 d5c3 f4d3 c3a2 d3f4 g8h8 f4d3 h8g8 d3b4 g8h8 b4a6 h8g8
a6b8 a7a6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4c6 c5b3 c6b8 b3c5 h2h3
c5b3 h1g1 b3c5 f4d3 a7a6 d3f4 h7h6 f4d3 h8g8 d3f4 e8d8 f4d3 c5e4 d3f4 e4g3 f4d3
g3h1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8a7 d5c3 a7a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E15500</strong> · 9615/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    2b1kbNr/rpppppp1/p6p/8/8/P6P/nPPPPPP1/RNBQKBRn w - -   a3a4
Target   2b1kbNr/rpppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw W    2b1kbNr/rpppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Raw B    2b1kbNr/rpppppp1/p6p/8/P7/7P/nPPPPPP1/RNBQKBRn b - -
Trace    class=6,BFS5000_h1g3,victim,finish4B,3401,finish4W,3409,3422,alt,finish4B,3401,finish4W,3409,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h2h3 b3c5 h1g1 a7a6 f4d3 a8a7 d3f4 c5e4 f4d3 e4g3 d3f4 g3h1 f4d3 f5e3
d3f4 e3d5 f4d3 d5c3 d3f4 c3a2 f4d3 a7a8 d3e5 a8a7 e5g4 a7a8 g4h6 a8a7 h6g8 h7h6
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4f3 c5b3 f3e5 b3c5 e5g4
c5b3 g4h6 b3c5 h6g8 c5b3 h2h3 b3c5 h1g1 a7a6 f4d3 a8a7 d3f4 h7h6 f4d3 c5e4 d3f4
e4g3 f4d3 g3h1 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a7a8 d5c3 a8a7 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E33302</strong> · 11610/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1bqkb1r/pppppppp/8/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   r1bqkb1r/pppppppp/8/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    r1bqkb1r/pppppppp/8/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    r1bqkb1r/pppppppp/8/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5b3 c4a3 b3c5 a3b1 c5b3 b1c3 b3c5 c3e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3
d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5 c3b1 f5e3 a2a3 e3f5 b1c3 f5e3 c3b1 e3d5
b1c3 d5b4 c3b1 b4a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5b3 a3b1 b3c5 b1c3 c5b3 c3e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3
c5e4 d3f4 e4g3 h2g3 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a8b8 d5c3 b8a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E33338</strong> · 11622/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1b1kb1r/pppppppp/8/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   r1b1kb1r/pppppppp/8/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    r1b1kb1r/pppppppp/8/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    r1b1kb1r/pppppppp/8/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 h1g1 b3c5 d4f3 c5b3 f3g5 b3c5
g5e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3 d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5
c3b1 f5e3 a2a3 e3f5 a1a2 f5e3 a2a1 e3d5 a1a2 d5c3 a2a1 c3a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 f5e3 f4d3 e3d5 d3f4
d5b4 f4d5 a8b8 d5c3 b8a8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E33693</strong> · 11740/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    r1b1kb2/pppppppr/7p/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   r1b1kb2/pppppppr/7p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    r1b1kb2/pppppppr/7p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    r1b1kb2/pppppppr/7p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 h1g1 b3c5 d4f3 c5b3 f3g5 b3c5
g5e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3 d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5
c3b1 f5e3 a2a3 e3f5 a1a2 h7h6 a2a1 h8h7 a1a2 f5e3 a2a1 e3d5 a1a2 d5c3 a2a1 c3a2
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 h7h6 f4d3 h8h7 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 h7h8 d5c3 h8h7 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34121</strong> · 11936/2/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rbqkb1r/1ppppppp/p7/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   1rbqkb1r/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    1rbqkb1r/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    1rbqkb1r/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5b3 c4a3 b3c5 a3b1 c5b3 b1c3 b3c5 c3e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3
d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5 c3b1 f5e3 a2a3 e3f5 a1a2 a7a6 a2a1 a8b8
b1c3 f5e3 c3b1 e3d5 b1c3 d5b4 c3b1 b4a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5b3 a3b1 b3c5 b1c3 c5b3 c3e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3
c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8b8 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3
a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34179</strong> · 11956/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rb1kb1r/1ppppppp/p7/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   1rb1kb1r/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    1rb1kb1r/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    1rb1kb1r/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h1g1 b3c5 f4d3 a8b8 d3f4 c5b3 f4h5 b3c5 h5g3 c5b3 g3h1 b3c5 a1a2 f5g3
a2a1 c5a4 a1a2 a4c3 a2a1 c3a2 h2g3 a7a6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8b8 d3f4
f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34190</strong> · 11959/2/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rbk1br1/1ppppppp/p7/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   1rbk1br1/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    1rbk1br1/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    1rbk1br1/1ppppppp/p7/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h1g1 b3c5 f4d3 a8b8 d3f4 h8g8 f4d3 e8d8 d3f4 c5b3 f4h5 b3c5 h5g3 c5b3
g3h1 b3c5 a1a2 f5g3 a2a1 c5a4 a1a2 a4c3 a2a1 c3a2 h2g3 a7a6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8b8 d3f4
h8g8 f4d3 e8d8 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34612</strong> · 12100/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rbqkbr1/1pppppp1/p6p/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   1rbqkbr1/1pppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    1rbqkbr1/1pppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    1rbqkbr1/1pppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5b3 c4a3 b3c5 a3b1 c5b3 b1c3 b3c5 c3e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3
d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5 c3b1 f5e3 a2a3 e3f5 a1a2 a7a6 a2a1 a8b8
a1a2 h7h6 a2a1 h8g8 b1c3 f5e3 c3b1 e3d5 b1c3 d5b4 c3b1 b4a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5b3 a3b1 b3c5 b1c3 c5b3 c3e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3
c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8b8 d3f4 h7h6 f4d3 h8g8 d3f4 f5e3 f4d3 e3d5 d3f4
d5b4 f4d5 b8a8 d5c3 a8b8 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34615</strong> · 12101/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    1rbqkb2/1ppppppr/p6p/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   1rbqkb2/1ppppppr/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    1rbqkb2/1ppppppr/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    1rbqkb2/1ppppppr/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5b3 c4a3 b3c5 a3b1 c5b3 b1c3 b3c5 c3e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3
d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5 c3b1 f5e3 a2a3 e3f5 a1a2 a7a6 a2a1 a8b8
a1a2 h7h6 a2a1 h8h7 b1c3 f5e3 c3b1 e3d5 b1c3 d5b4 c3b1 b4a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5b3 a3b1 b3c5 b1c3 c5b3 c3e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3
c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8b8 d3f4 h7h6 f4d3 h8h7 d3f4 f5e3 f4d3 e3d5 d3f4
d5b4 f4d5 h7h8 d5c3 h8h7 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34622</strong> · 12103/2/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    2bqkbr1/rpppppp1/p6p/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   2bqkbr1/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    2bqkbr1/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    2bqkbr1/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
h1g1 c5b3 c4a3 b3c5 a3b1 c5b3 b1c3 b3c5 c3e4 c5b3 e4g3 b3c5 g3h1 c5e4 f4d3 e4g3
d3f4 f5e3 h2g3 e3f5 f4d5 f5e3 d5c3 e3f5 c3b1 f5e3 a2a3 e3f5 a1a2 a7a6 a2a1 a8a7
a1a2 h7h6 a2a1 h8g8 b1c3 f5e3 c3b1 e3d5 b1c3 d5b4 c3b1 b4a2 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 h1g1 b3c5 c4a3 c5b3 a3b1 b3c5 b1c3 c5b3 c3e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3
c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8a7 d3f4 h7h6 f4d3 h8g8 d3f4 f5e3 f4d3 e3d5 d3f4
d5b4 f4d5 a7a8 d5c3 a8a7 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34719</strong> · 12136/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    2bk1b1r/rpppppp1/p6p/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   2bk1b1r/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    2bk1b1r/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    2bk1b1r/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h1g1 b3c5 f4d3 a7a6 d3f4 a8a7 f4d3 e8d8 d3f4 c5b3 f4h5 b3c5 h5g3 c5b3
g3h1 b3c5 a1a2 f5g3 a2a1 c5a4 a1a2 a4c3 a2a1 c3a2 h2g3 h7h6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8a7 d3f4
h7h6 f4d3 e8d8 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a7a8 d5c3 a8a7 a2a4 b4a2 c3b1
~~~

</details>

<details>
<summary><strong>E34722</strong> · 12137/0/6 · a3a4 · opposite_miss · late_knights</summary>

~~~text
Input    2b1kbr1/rpppppp1/p6p/8/8/P5P1/nPPPPPP1/RNBQKBRN w - -   a3a4
Target   2b1kbr1/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw W    2b1kbr1/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Raw B    2b1kbr1/rpppppp1/p6p/8/P7/6P1/nPPPPPP1/RNBQKBRN b - -
Trace    class=6,BFS5000_a2c3,victim,finish4B,3399,finish4W,3407,3422,alt,finish4B,3399,finish4W,3407,3422,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 d4b5 b3c5 b5a3 c5b3 a3b1 b3c5
a2a3 c5b3 h1g1 b3c5 f4d3 a7a6 d3f4 a8a7 f4d3 h8g8 d3f4 c5b3 f4h5 b3c5 h5g3 c5b3
g3h1 b3c5 a1a2 f5g3 a2a1 c5a4 a1a2 a4c3 a2a1 c3a2 h2g3 h7h6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 h1g1 c5b3 d4f3 b3c5 f3g5
c5b3 g5e4 b3c5 e4g3 c5b3 g3h1 b3c5 f4d3 c5e4 d3f4 e4g3 h2g3 a7a6 f4d3 a8a7 d3f4
h7h6 f4d3 h8g8 d3f4 f5e3 f4d3 e3d5 d3f4 d5b4 f4d5 a7a8 d5c3 a8a7 a2a4 b4a2 c3b1
~~~

</details>

### A.4 · The f-pawn capture (1)

<details>
<summary><strong>E4360</strong> · 2049/2/10 · f2g3 · opposite_miss · king return delayed</summary>

~~~text
Input    1rbqkbr1/ppppppp1/7p/8/1N6/6nP/PPPPPPPR/1RBK1BNn w - -   f2g3
Target   1rbqkbr1/ppppppp1/7p/8/1N6/6PP/PPPPP1PR/1RBK1BNn b - -
Raw W    1rbqkbr1/ppppppp1/7p/8/1N6/6PP/PPPPP1PR/1RBK1BNn b - -
Raw B    1rbqkbr1/ppppppp1/7p/8/1N6/6PP/PPPPP1PR/1RBK1BNn b - -
Trace    class=10,BFS5000_b8a8,victim,3216,3216,3223,alt,3138,3432
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 c5a4 a3c4 a4c3 c4a3 c3d1 a3c4 d1c3 c4a3 c3b5 a3c4 b5d4 c4e5 d4b3 e5f3 b3d4
f3g1 d4b3 a1b1 b3d4 h2h3 d4b3 h1h2 b3d4 f4d3 a8b8 d3f4 h7h6 f4d3 h8g8 d3f4 d4b3
e1d1 b3d4 f4d3 d4b3 d3f4 b3c5 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1 d3f4 f5g3 f4d3 b8a8
d3b4 a8b8 f2g3
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5a4 c4a3 a4c3 a3c4 c3d1 c4a3 d1c3 a3c4 c3b5 c4a3 b5d4 a3c4 d4b3 c4e5 b3d4 e5f3
d4b3 f3g1 b3d4 a1b1 d4b3 h2h3 b3d4 h1h2 a8b8 f4d3 h7h6 d3f4 h8g8 e1d1 f5g3 f4d3
d4b3 d3b4 b3d4 b1a1 d4b3 a1b1 b3c5 f2g3 c5a6 d1e1 a6c5 e1f2 c5a6 f2e3 a6c5 e3f3
c5a6 f3f2 a6c5 f2e1 c5e4 b4a6 e4f2 a6b4 f2h1 e1d1
Black start, independently commuted prefix
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5a4 c4a3 a4c3 a3c4 c3d1 c4a3 d1c3 a3c4 c3b5 c4a3 b5d4 a3c4 d4b3 c4e5 b3d4 e5f3
d4b3 f3g1 b3d4 a1b1 d4b3 h2h3 b3d4 h1h2 a8b8 f4d3 h7h6 d3f4 h8g8 f4d3 d4b3 d3f4
b3d4 e1d1 d4b3 f4d3 b3c5 d3f4 f5g3 f4d3 b8a8 d3b4 a8b8 f2g3 c5a6 d1e1 a6c5 e1f2
c5a6 f2e3 a6c5 e3f3 c5a6 f3f2 a6c5 f2e1 c5e4 b4a6 e4f2 a6b4 f2h1 e1d1
~~~

</details>

### A.5 · Castling games (10)

<details>
<summary><strong>G19</strong> · twin_knight_block · game_miss · early_C3</summary>

~~~text
Input    White game below, ending e1c1
Target   r1bqkb1r/pppppppp/8/8/7N/n7/PPPnPPPP/2KR1BNR b - -
Raw W    r1bqkb1r/pppppppp/8/8/7N/n7/PPPnPPPP/2KR1BNR b - -
Raw B    r1bqkb1r/pppppppp/8/8/7N/n7/PPPnPPPP/2KR1BNR b - -
Trace    final_castle_d2c4,3635,final_castle_d2e4,3635,final_castle_a3c4,3635,final_castle_a3b5,3635,final_castle_a8b8,3635,final_castle_h8g8,3635,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_43_swaps_5,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_43_swaps_5,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_43_swaps_5,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_43_swaps_5,3970
White start
g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 b8c6 b1a3 a8b8 a3c4 b8a8 c4e5 f6e4 e5f3 e4c3
f3h4 c3d1 h4f3 d1e3 f3h4 e3c4 h4f3 c4a5 f3h4 a5b3 h4f3 b3c1 f3h4 c1b3 h4f3 b3a5
f3h4 a5c4 h4f3 c4d2 f3h4 c6a5 h4f3 a5c4 f3h4 c4a3 e1c1
Black start
b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1
g8f6 g1f3 f6g8 h1g1 g8f6 g1h1 f6g8 f3g1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 b8c6 f3g1
a8b8 b1a3 b8a8 a3c4 f6e4 c4e5 e4c3 e5f3 c3d1 f3h4 d1e3 h4f3 e3c4 f3h4 c4a5 h4f3
a5b3 f3h4 b3c1 h4f3 c1b3 f3h4 b3a5 h4f3 a5c4 e1c1 c4a5 c1b1 a5c4 d1c1 c4a5 c1e1
a5c4 e1d1 c4a5 b1c1 a5c4 f3h4 c4d2 h4f3 c6a5 f3h4 a5c4 h4f3 c4a3 f3h4
~~~

</details>

<details>
<summary><strong>G28</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   rnbqkb1r/ppppp1pp/8/1n6/8/8/PPPPPPPP/R1BQ1RK1 b - -
Raw W    rnbqkb1r/ppppp1pp/8/1n6/8/8/PPPPPPPP/R1BQ1RK1 b - -
Raw B    rnbqkb1r/ppppp1pp/8/1n6/8/8/PPPPPPPP/R1BQ1RK1 b - -
Trace    B3_stop_26_c3b5_d6b5,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_5,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_5,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_5,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_5,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 b1c3 f6e4 c3b1 e4g3
b1c3 g3f1 g1f3 f1e3 f3e5 e3f5 e5f7 c6b8 f7d6 f5d6 c3b5 d6b5 e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 b1c3 f6e4 c3b1
e4g3 b1c3 g3f1 g1f3 f1e3 f3e5 e3f5 e5f7 c6b8 f7d6 f5d6 c3b5 d6b5 e1g1 g8h8 g1h1
h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G150</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/n3N3/3n4/8/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/n3N3/3n4/8/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/n3N3/3n4/8/5P2/PPPPP1PP/R1BQ1RK1 b - -
Trace    B3_stop_26_h5f4_g3h5,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_11,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_11,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_7,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_7,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 b1c3 f5g3 f4h5 c6b8 h5f4 g3h5 c3a4 h5f4 a4c5 b8a6
c5e6 f4d5 e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 b1c3 f5g3 f4h5 c6b8 h5f4 g3h5 c3a4 h5f4 a4c5
b8a6 c5e6 f4d5 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G152</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/3nn3/8/5N2/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/3nn3/8/5N2/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/3nn3/8/5N2/5P2/PPPPP1PP/R1BQ1RK1 b - -
Trace    3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_7,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_7,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_5,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_5,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 b1c3 c6d4 c3b5 d4e6 b5d6 f5d6 e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 b1c3 c6d4 c3b5 d4e6 b5d6 f5d6 e1g1 g8h8 g1h1
h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G157</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/8/4nn2/8/N4P2/PPPPP1PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/8/4nn2/8/N4P2/PPPPP1PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/8/4nn2/8/N4P2/PPPPP1PP/R1BQ1RK1 b - -
Trace    3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_7,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_7,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_3,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_29_swaps_3,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4d3 f5h4 b1a3 h4f5 d3e5 c6e5 e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4d3 f5h4 b1a3 h4f5 d3e5 c6e5 e1g1 g8h8 g1h1
h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G159</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/8/1N6/7n/3N1P2/PPPP2PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/8/1N6/7n/3N1P2/PPPP2PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/8/1N6/7n/3N1P2/PPPP2PP/R1BQ1RK1 b - -
Trace    B3_stop_28_a3b5_f4d3,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_9,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_9,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_7,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_7,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4h3 c6d4 h3f2 d4e2 b1a3 e2f4 a3b5 f4d3 f2d3 f5h4
e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4h3 c6d4 h3f2 d4e2 b1a3 e2f4 a3b5 f4d3 f2d3
f5h4 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G161</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/8/5n1N/N7/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/8/5n1N/N7/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/8/5n1N/N7/5P2/PPPPP1PP/R1BQ1RK1 b - -
Trace    B3_stop_30_f4d5_e6f4,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_37_swaps_11,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_37_swaps_11,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_37_swaps_5,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_37_swaps_5,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 b1c3 f5d4 f4d3 d4e6 c3a4 c6d4 d3f4 d4b5 f4d5 e6f4
d5f4 b5d6 f4h5 d6f5 e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 b1c3 f5d4 f4d3 d4e6 c3a4 c6d4 d3f4 d4b5 f4d5
e6f4 d5f4 b5d6 f4h5 d6f5 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G177</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/n7/3N4/3N4/8/PPPPP1PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/n7/3N4/3N4/8/PPPPP1PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/n7/3N4/3N4/8/PPPPP1PP/R1BQ1RK1 b - -
Trace    B3_stop_24_h3g1_d4f3,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_9,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_9,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_7,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_35_swaps_7,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4h3 f5d4 h3g1 d4f3 g1f3 c6b8 b1c3 b8c6 f3d4 c6b8
c3d5 b8a6 e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4h3 f5d4 h3g1 d4f3 g1f3 c6b8 b1c3 b8c6 f3d4
c6b8 c3d5 b8a6 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G190</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/ppppnppp/8/8/3Nn3/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw W    r1bqkb1r/ppppnppp/8/8/3Nn3/5P2/PPPPP1PP/R1BQ1RK1 b - -
Raw B    r1bqkb1r/ppppnppp/8/8/3Nn3/5P2/PPPPP1PP/R1BQ1RK1 b - -
Trace    B3_stop_24_d5e7_c6e7,3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_11,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_11,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_9,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_9,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5e7 c6e7 b1a3 f2e4 a3b5 e4d6 b5d4 d6e4
e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5e7 c6e7 b1a3 f2e4 a3b5 e4d6 b5d4
d6e4 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

<details>
<summary><strong>G196</strong> · knight_disturbance · game_miss · carry_h8g8</summary>

~~~text
Input    White game below, ending e1g1
Target   r1bqkb1r/pppppppp/8/8/1n2n3/5P2/PPPPP1PP/RNBQ1RK1 b - -
Raw W    r1bqkb1r/pppppppp/8/8/1n2n3/5P2/PPPPP1PP/RNBQ1RK1 b - -
Raw B    r1bqkb1r/pppppppp/8/8/1n2n3/5P2/PPPPP1PP/RNBQ1RK1 b - -
Trace    3865,B4_start_b8a6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_5,B4_start_b8c6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_5,B4_start_g8f6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_3,B4_start_g8h6,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,3865,B4_end_33_swaps_3,3970
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5e3 f2e4 e3g4 c6b4 g4f2 e4d6 f2e4 d6e4
e1g1
Black start
g8f6 b1c3 h8g8 a1b1 g8h8 b1a1 b8c6 c3b1 a8b8 g1f3 b8a8 f3g1 h8g8 f2f3 f6e4 b1c3
e4g3 c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5e3 f2e4 e3g4 c6b4 g4f2 e4d6 f2e4
d6e4 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
~~~

</details>

## Appendix B · All 25 phantom flags

P identifiers use frame numbers. In a repaired row the first Black raw field is from the original White/Black legal pair. The final Black line gives the verified replacement. For the twelve listed cases the Black phantom is expected. Surviving predecessor rows give the exact parent, last move and cage parity after the pawn-displacement exclusion. With 16 pawns alive, the sum of absolute file displacements between ordered pawn files and their ordered starting files is a lower bound on that color's captures. If it exceeds missing opposing material the proposed uncapture is impossible. No promotion or EP capture can explain these full-pawn targets, and the fixed bishops exclude a last castle. Positive predecessor rights can be removed for the ordinary last move by the submask argument.

<details>
<summary><strong>P3555</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrbqkbr1/1ppppppp/1p6/8/7P/8/PPPPPPP1/nRBQKBRn b - -
Raw W     Nrbqkbr1/1ppppppp/1p6/8/7P/8/PPPPPPP1/nRBQKBRn b - -
First B   Nrbqkbr1/1ppppppp/1p6/8/7P/8/PPPPPPP1/nRBQKBRn b - h3
Final B   Nrbqkbr1/1ppppppp/1p6/8/7P/8/PPPPPPP1/nRBQKBRn b - h3
Parent    Nrbqkbr1/1ppppppp/1p6/8/8/7P/PPPPPPP1/nRBQKBRn w - -   h3h4   Phi=0
Parent    Nrbqkbr1/1ppppppp/1p6/8/8/8/PPPPPPPP/nRBQKBRn w - -   h2h4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 a8b8 a3c4 c5b3 c4b6 b3c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a1b1 c5b3 h2h3 b3c5
h1g1 h8g8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h3h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
a8b8 c4b6 c5b3 b6a8 b3c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1 c5b3 a1b1 b3c5 h1g1
h8g8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h2h4
~~~

</details>

<details>
<summary><strong>P3699</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrbk1br1/1pppppp1/1p5p/8/7P/8/PPPPPPP1/nRBQKBRn b - -
Raw W     Nrbk1br1/1pppppp1/1p5p/8/7P/8/PPPPPPP1/nRBQKBRn b - -
First B   Nrbk1br1/1pppppp1/1p5p/8/7P/8/PPPPPPP1/nRBQKBRn b - h3
Final B   Nrbk1br1/1pppppp1/1p5p/8/7P/8/PPPPPPP1/nRBQKBRn b - h3
Parent    Nrbk1br1/1pppppp1/1p5p/8/8/7P/PPPPPPP1/nRBQKBRn w - -   h3h4   Phi=0
Parent    Nrbk1br1/1pppppp1/1p5p/8/8/8/PPPPPPPP/nRBQKBRn w - -   h2h4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a1b1 c5b3 h2h3 b3c5 h1g1 h7h6 b1a1 h8g8
a1b1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h3h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 a1b1 b3c5 h1g1 h7h6 b1a1 h8g8 a1b1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1
g3h1 h2h4
~~~

</details>

<details>
<summary><strong>P5965</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     r1bk1brN/ppppppp1/6p1/8/P7/8/1PPPPPPP/nRBQKBRn b - -
Raw W     r1bk1brN/ppppppp1/6p1/8/P7/8/1PPPPPPP/nRBQKBRn b - -
First B   r1bk1brN/ppppppp1/6p1/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Final B   r1bk1brN/ppppppp1/6p1/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Parent    r1bk1brN/ppppppp1/6p1/8/8/P7/1PPPPPPP/nRBQKBRn w - -   a3a4   Phi=0
Parent    r1bk1brN/ppppppp1/6p1/8/8/8/PPPPPPPP/nRBQKBRn w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a2a3 c5b3 a1b1 b3c5 h1g1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3
h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a1b1 b3c5 h1g1
e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4
~~~

</details>

<details>
<summary><strong>P10933</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     Nrbk1b1r/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
Raw W     Nrbk1b1r/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
First B   Nrbk1b1r/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/nRBQKBRn b - a3
Final B   Nrbk1b1r/1pppppp1/1p5p/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
Last three Black-history plies   a2a4 e8d8 h2h3
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a2a3 c5b3 a1b1 b3c5 h2h3 c5b3 h1g1 b3c5
b1a1 h7h6 a1b1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 a1b1 b3c5 h1g1 h7h6 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4 e8d8 h2h3
~~~

</details>

<details>
<summary><strong>P3267</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     1rbk1brN/1pppppp1/p5p1/8/7P/8/PPPPPPP1/nRBQKBRn b - -
Raw W     1rbk1brN/1pppppp1/p5p1/8/7P/8/PPPPPPP1/nRBQKBRn b - -
First B   1rbk1brN/1pppppp1/p5p1/8/7P/8/PPPPPPP1/nRBQKBRn b - h3
Final B   1rbk1brN/1pppppp1/p5p1/8/7P/8/PPPPPPP1/nRBQKBRn b - h3
Parent    1rbk1brN/1pppppp1/p5p1/8/8/7P/PPPPPPP1/nRBQKBRn w - -   h3h4   Phi=0
Parent    1rbk1brN/1pppppp1/p5p1/8/8/8/PPPPPPPP/nRBQKBRn w - -   h2h4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a1b1 c5b3 h2h3 b3c5 h1g1 a7a6 b1a1 a8b8 a1b1 e8d8 b1a1 c5b3
a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h3h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a1b1 b3c5 h1g1
a7a6 b1a1 a8b8 a1b1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h2h4
~~~

</details>

<details>
<summary><strong>P6973</strong> · DUAL_RAW_NONE · delayed_DP_other</summary>

~~~text
Legal     1rbqkbrN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - -
Raw W     1rbqkbrN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - -
First B   1rbqkbrN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - a6
Final B   1rbqkbrN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - -
Last three Black-history plies   a7a5 a1b1 b3a1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
a1b1 a7a6 c4a3 a8b8 a3c4 h8g8 c4a3 c5b3 a3c4 b3a1 c4e5 f5e3 e5g6 e3f5 g6h8 f5g3
f4d3 g3e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4g6 h7g6 a2a3 a6a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
h8g8 c4e5 c5b3 e5g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a2a3 b3c5 a1b1
a8b8 b1a1 c5e4 a1b1 e4g5 b1a1 g5h3 a1b1 h3g1 b1a1 f5d4 a1b1 d4b3 b1a1 a7a5 a1b1
b3a1
~~~

</details>

<details>
<summary><strong>P7311</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrbk1b1r/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBnR b - -
Raw W     Nrbk1b1r/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBnR b - -
First B   Nrbk1b1r/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBnR b - a3
Final B   Nrbk1b1r/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBnR b - a3
Parent    Nrbk1b1r/1ppppppp/1p6/8/8/P7/1PPPPPPP/nRBQKBnR w - -   a3a4   Phi=0
Parent    Nrbk1b1r/1ppppppp/1p6/8/8/8/PPPPPPPP/nRBQKBnR w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a2a3 b3c5 a1b1 a8b8 d4b3 e8d8
b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6 f5e3 b6a8 e3f5
f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 h8g8 f4d5 g8h8 d5b6 a7b6
a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 a8b8 d4b3 e8d8 b3d4
c5b3 d4f3 b3a1 f3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6 f5e3 b6a8 e3f5 f4d3
f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 h8g8 f4d5 g8h8 d5b6 a7b6 a2a4
~~~

</details>

<details>
<summary><strong>P7407</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrbqkb1r/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBRn b - -
Raw W     Nrbqkb1r/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBRn b - -
First B   Nrbqkb1r/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Final B   Nrbqkb1r/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Parent    Nrbqkb1r/1pppppp1/1p5p/8/8/P7/1PPPPPPP/nRBQKBRn w - -   a3a4   Phi=0
Parent    Nrbqkb1r/1pppppp1/1p5p/8/8/8/PPPPPPPP/nRBQKBRn w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 a8b8 a3c4 c5b3 c4b6 b3c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a2a3 c5b3 a1b1 b3c5
h1g1 h7h6 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
a8b8 c4b6 c5b3 b6a8 b3c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1 c5b3 a1b1 b3c5 h1g1
h7h6 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4
~~~

</details>

<details>
<summary><strong>P10287</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     1rbk1brN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/nRBQKBRn w - -
Raw W     1rbk1brN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/nRBQKBRn w - -
First B   1rbk1brN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/nRBQKBRn w - a6
Final B   1rbk1brN/1pppppp1/6p1/p7/8/P6P/1PPPPPP1/nRBQKBRn w - -
Last three Black-history plies   a7a5 a2a3 e8d8
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a1b1 c5b3 h2h3 b3c5 h1g1 a7a6 b1a1 a8b8 a1b1 e8d8 b1a1 c5b3
a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a3 a6a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a1b1 b3c5 h1g1
a8b8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h2h3 a7a5 a2a3 e8d8
~~~

</details>

<details>
<summary><strong>P10753</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     Nrb1kb1r/1ppppppp/1p6/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
Raw W     Nrb1kb1r/1ppppppp/1p6/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
First B   Nrb1kb1r/1ppppppp/1p6/8/P7/7P/1PPPPPP1/nRBQKBRn b - a3
Final B   Nrb1kb1r/1ppppppp/1p6/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
Last three Black-history plies   a2a4 d8e8 h2h3
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a2a3 c5b3 a1b1 b3c5 h2h3 c5b3 h1g1 b3c5
b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 a1b1 b3c5 h1g1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4 d8e8 h2h3
~~~

</details>

<details>
<summary><strong>P3697</strong> · DUAL_RAW_NONE · delayed_DP_other</summary>

~~~text
Legal     Nrbk1b1r/1pppppp1/1p6/7p/8/7P/PPPPPPP1/nRBQKBRn w - -
Raw W     Nrbk1b1r/1pppppp1/1p6/7p/8/7P/PPPPPPP1/nRBQKBRn w - -
First B   Nrbk1b1r/1pppppp1/1p6/7p/8/7P/PPPPPPP1/nRBQKBRn w - h6
Final B   Nrbk1b1r/1pppppp1/1p6/7p/8/7P/PPPPPPP1/nRBQKBRn w - -
Last three Black-history plies   h7h5 a1b1 b3a1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a1b1 c5b3 h1g1 b3c5 b1a1 h7h6 a1b1 e8d8
b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h2h3 h6h5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 h2h3 b3c5 h1g1 e8d8 a1b1 c5e4 b1a1 e4g3 a1b1 g3h1 b1a1 f5d4 a1b1 d4b3 b1a1
h7h5 a1b1 b3a1
~~~

</details>

<details>
<summary><strong>P6999</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     1rbk1brN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBnR b - -
Raw W     1rbk1brN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBnR b - -
First B   1rbk1brN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBnR b - a3
Final B   1rbk1brN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBnR b - a3
Parent    1rbk1brN/1pppppp1/p5p1/8/8/P7/1PPPPPPP/nRBQKBnR w - -   a3a4   Phi=0
Parent    1rbk1brN/1pppppp1/p5p1/8/8/8/PPPPPPPP/nRBQKBnR w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a2a3 b3c5 a1b1 a7a6 d4b3 a8b8
b3d4 h8g8 d4b3 e8d8 b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4f3 e3f5 f3h4 f5e3 h4g6 e3f5
g6h8 f5g3 f4d3 g3e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4g6 h7g6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 a7a6 d4b3 a8b8 b3d4
h8g8 d4b3 e8d8 b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4f3 e3f5 f3h4 f5e3 h4g6 e3f5 g6h8
f5g3 f4d3 g3e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4g6 h7g6 a2a4
~~~

</details>

<details>
<summary><strong>P7431</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrbk1br1/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBnR b - -
Raw W     Nrbk1br1/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBnR b - -
First B   Nrbk1br1/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBnR b - a3
Final B   Nrbk1br1/1pppppp1/1p5p/8/P7/8/1PPPPPPP/nRBQKBnR b - a3
Parent    Nrbk1br1/1pppppp1/1p5p/8/8/P7/1PPPPPPP/nRBQKBnR w - -   a3a4   Phi=0
Parent    Nrbk1br1/1pppppp1/1p5p/8/8/8/PPPPPPPP/nRBQKBnR w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a2a3 b3c5 a1b1 a8b8 d4b3 h7h6
b3d4 h8g8 d4b3 e8d8 b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5
c4b6 f5e3 b6a8 e3f5 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 g8h8
f4d5 h8g8 d5b6 a7b6 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 a1b1 a8b8 d4b3 h7h6 b3d4
h8g8 d4b3 e8d8 b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6
f5e3 b6a8 e3f5 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 g8h8 f4d5
h8g8 d5b6 a7b6 a2a4
~~~

</details>

<details>
<summary><strong>P14485</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     rNbk1b1r/1ppppppp/p7/8/7P/1P6/1PPPPPP1/NRBQKBRn b - -
Raw W     rNbk1b1r/1ppppppp/p7/8/7P/1P6/1PPPPPP1/NRBQKBRn b - -
First B   rNbk1b1r/1ppppppp/p7/8/7P/1P6/1PPPPPP1/NRBQKBRn b - h3
Final B   rNbk1b1r/1ppppppp/p7/8/7P/1P6/1PPPPPP1/NRBQKBRn b - -
Last three Black-history plies   h2h4 c5b3 a2b3
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 c5a4 b3a1 a4c5
f4d3 c5b3 d3f4 f5e3 a2b3 e3f5 f4d3 f5e3 d3b4 e3f5 b4a6 f5e3 a6b8 e3f5 h2h3 f5e3
h1g1 e3f5 g1h1 a7a6 h1g1 e8d8 g1h1 f5g3 h1g1 g3h1 h3h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4c6 c5b3 c6b8 b3c5 a1b1
c5b3 h1g1 b3c5 f4d3 a7a6 d3f4 e8d8 f4d3 c5e4 d3f4 e4g3 f4d3 g3h1 d3f4 f5g3 f4d3
g3e4 d3f4 e4c5 f4d3 a8a7 d3e5 a7a8 e5f3 a8a7 f3d4 a7a8 d4b3 a8a7 b3a1 a7a8 h2h4
c5b3 a2b3
~~~

</details>

<details>
<summary><strong>P3265</strong> · DUAL_RAW_NONE · delayed_DP_other</summary>

~~~text
Legal     r1bk1brN/1pppppp1/6p1/p7/8/7P/PPPPPPP1/nRBQKBRn w - -
Raw W     r1bk1brN/1pppppp1/6p1/p7/8/7P/PPPPPPP1/nRBQKBRn w - -
First B   r1bk1brN/1pppppp1/6p1/p7/8/7P/PPPPPPP1/nRBQKBRn w - a6
Final B   r1bk1brN/1pppppp1/6p1/p7/8/7P/PPPPPPP1/nRBQKBRn w - -
Last three Black-history plies   a7a5 a1b1 b3a1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a1b1 c5b3 h1g1 b3c5 b1a1 a7a6 a1b1 e8d8 b1a1 c5b3 a1b1 b3a1
g1h1 f5g3 h1g1 g3h1 h2h3 a6a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 h2h3 b3c5 h1g1
e8d8 a1b1 c5e4 b1a1 e4g3 a1b1 g3h1 b1a1 f5d4 a1b1 d4b3 b1a1 a7a5 a1b1 b3a1
~~~

</details>

<details>
<summary><strong>P7405</strong> · DUAL_RAW_NONE · delayed_DP_other</summary>

~~~text
Legal     Nrbqkbr1/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - -
Raw W     Nrbqkbr1/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - -
First B   Nrbqkbr1/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - h6
Final B   Nrbqkbr1/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - -
Last three Black-history plies   h7h5 a1b1 b3a1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
a1b1 a8b8 c4a3 h7h6 a3c4 h8g8 c4a3 c5b3 a3c4 b3a1 c4b6 f5e3 b6a8 e3f5 f4d3 f5g3
d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 g8h8 f4d5 h8g8 d5b6 a7b6 a2a3 h6h5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
a8b8 c4b6 c5b3 b6a8 b3c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1 c5b3 a2a3 b3c5 a1b1
h8g8 b1a1 c5e4 a1b1 e4g5 b1a1 g5h3 a1b1 h3g1 b1a1 f5d4 a1b1 d4b3 b1a1 h7h5 a1b1
b3a1
~~~

</details>

<details>
<summary><strong>P10285</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     r1bk1brN/1pppppp1/p5p1/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
Raw W     r1bk1brN/1pppppp1/p5p1/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
First B   r1bk1brN/1pppppp1/p5p1/8/P7/7P/1PPPPPP1/nRBQKBRn b - a3
Final B   r1bk1brN/1pppppp1/p5p1/8/P7/7P/1PPPPPP1/nRBQKBRn b - -
Last three Black-history plies   a2a4 e8d8 h2h3
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 h8g8 d4f3 c5b3 f3h4 b3c5 h4g6 c5b3
g6h8 b3c5 f4g6 h7g6 a2a3 c5b3 a1b1 b3c5 h2h3 c5b3 h1g1 b3c5 b1a1 a7a6 a1b1 e8d8
b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a1b1 b3c5 h1g1
a7a6 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4 e8d8 h2h3
~~~

</details>

<details>
<summary><strong>P10765</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrb1kb1r/1ppppppp/1p6/8/7P/P7/RPPPPPP1/n1BQKBRn b - -
Raw W     Nrb1kb1r/1ppppppp/1p6/8/7P/P7/RPPPPPP1/n1BQKBRn b - -
First B   Nrb1kb1r/1ppppppp/1p6/8/7P/P7/RPPPPPP1/n1BQKBRn b - h3
Final B   Nrb1kb1r/1ppppppp/1p6/8/7P/P7/RPPPPPP1/n1BQKBRn b - h3
Parent    Nrb1kb1r/1ppppppp/1p6/8/8/P6P/RPPPPPP1/n1BQKBRn w - -   h3h4   Phi=0
Parent    Nrb1kb1r/1ppppppp/1p6/8/8/P7/RPPPPPPP/n1BQKBRn w - -   h2h4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a2a3 c5b3 a1a2 b3c5 h2h3 c5b3 h1g1 b3c5
g1h1 c5b3 h1g1 b3a1 g1h1 f5g3 h1g1 g3h1 h3h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 a2a3 b3c5 a1a2 c5b3 h1g1 b3c5 g1h1 c5b3 h1g1 b3a1 g1h1 f5g3 h1g1 g3h1 h2h4
~~~

</details>

<details>
<summary><strong>P10935</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     Nrbk1br1/1pppppp1/1p6/7p/8/P6P/1PPPPPP1/nRBQKBRn w - -
Raw W     Nrbk1br1/1pppppp1/1p6/7p/8/P6P/1PPPPPP1/nRBQKBRn w - -
First B   Nrbk1br1/1pppppp1/1p6/7p/8/P6P/1PPPPPP1/nRBQKBRn w - h6
Final B   Nrbk1br1/1pppppp1/1p6/7p/8/P6P/1PPPPPP1/nRBQKBRn w - -
Last three Black-history plies   h7h5 a2a3 e8d8
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 a8b8 d4b3 c5a4 b3a5 a4c5 a5c4 c5a4
c4b6 a4c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a1b1 c5b3 h2h3 b3c5 h1g1 h7h6 b1a1 h8g8
a1b1 e8d8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a3 h6h5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 a1b1 b3c5 h1g1 h8g8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 h2h3 h7h5 a2a3
e8d8
~~~

</details>

<details>
<summary><strong>P2199</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     1rbqkbrN/ppppppp1/6p1/8/7P/8/PPPPPPP1/RnBQKBRn b - -
Raw W     1rbqkbrN/ppppppp1/6p1/8/7P/8/PPPPPPP1/RnBQKBRn b - -
First B   1rbqkbrN/ppppppp1/6p1/8/7P/8/PPPPPPP1/RnBQKBRn b - h3
Final B   1rbqkbrN/ppppppp1/6p1/8/7P/8/PPPPPPP1/RnBQKBRn b - h3
Parent    1rbqkbrN/ppppppp1/6p1/8/8/7P/PPPPPPP1/RnBQKBRn w - -   h3h4   Phi=0
Parent    1rbqkbrN/ppppppp1/6p1/8/8/8/PPPPPPPP/RnBQKBRn w - -   h2h4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 h8g8 a3c4 c5b3 c4e5 b3c5 e5g6 c5b3 g6h8 b3c5 f4g6 h7g6 h2h3 c5b3 h1g1 b3c5
a1b1 a8b8 b1a1 c5a4 a1b1 a4c3 b1a1 c3b1 g1h1 f5g3 h1g1 g3h1 h3h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
h8g8 c4e5 c5b3 e5g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 h1g1 b3c5 a1b1
a8b8 b1a1 c5a4 a1b1 a4c3 b1a1 c3b1 g1h1 f5g3 h1g1 g3h1 h2h4
~~~

</details>

<details>
<summary><strong>P3385</strong> · DUAL_RAW_NONE · delayed_DP_planned</summary>

~~~text
Legal     Nrbqkbrn/1pppppp1/6p1/p7/8/7P/PPPPPPP1/R1BQKBnR w - -
Raw W     Nrbqkbrn/1pppppp1/6p1/p7/8/7P/PPPPPPP1/R1BQKBnR w - -
First B   Nrbqkbrn/1pppppp1/6p1/p7/8/7P/PPPPPPP1/R1BQKBnR w - a6
Final B   Nrbqkbrn/1pppppp1/6p1/p7/8/7P/PPPPPPP1/R1BQKBnR w - -
Last three Black-history plies   a7a5 e5g6 h7g6
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 h8g8 a3c4 c5b3 c4a3 b3d4 a3c4 d4c6 c4a3 c6e5 a3c4 e5g6 c4a3 g6h8 a3c4 f5e3
c4e5 e3f5 e5g6 h7g6 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 a8b8
h2h3 b8a8 f4d3 a7a6 d3f4 a8b8 f4d5 b8a8 d5b6 a8b8 b6a8 a6a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5e4 c4a3 e4g5 a3c4 g5h3 c4a3 h3g1 a3c4 f5e3 h2h3 e3f5 c4a3 a8b8 a3c4 h8g8 c4b6
f5e3 b6a8 e3f5 f4d3 f5e3 d3e5 e3f5 a1b1 f5h4 b1a1 h4g6 a1b1 g6h8 b1a1 a7a5 e5g6
h7g6
~~~

</details>

<details>
<summary><strong>P6975</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     r1bqkbrN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBRn b - -
Raw W     r1bqkbrN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBRn b - -
First B   r1bqkbrN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Final B   r1bqkbrN/1pppppp1/p5p1/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Parent    r1bqkbrN/1pppppp1/p5p1/8/8/P7/1PPPPPPP/nRBQKBRn w - -   a3a4   Phi=0
Parent    r1bqkbrN/1pppppp1/p5p1/8/8/8/PPPPPPPP/nRBQKBRn w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 h8g8 a3c4 c5b3 c4e5 b3c5 e5g6 c5b3 g6h8 b3c5 f4g6 h7g6 a2a3 c5b3 a1b1 b3c5
h1g1 a7a6 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
h8g8 c4e5 c5b3 e5g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a1b1 b3c5 h1g1
a7a6 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4
~~~

</details>

<details>
<summary><strong>P6997</strong> · DUAL_RAW_NONE · delayed_DP_other</summary>

~~~text
Legal     r1bk1brN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - -
Raw W     r1bk1brN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - -
First B   r1bk1brN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - a6
Final B   r1bk1brN/1pppppp1/6p1/p7/8/P7/1PPPPPPP/nRBQKBnR w - -
Last three Black-history plies   a7a5 a1b1 b3a1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 a7a6 b3d4 h8g8
d4b3 e8d8 b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4f3 e3f5 f3h4 f5e3 h4g6 e3f5 g6h8 f5g3
f4d3 g3e4 d3f4 e4g5 f4d3 g5h3 d3f4 h3g1 f4g6 h7g6 a2a3 a6a5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 h8g8 b3d4 c5b3 d4f3
b3c5 f3h4 c5b3 h4g6 b3c5 g6h8 c5b3 f4g6 b3c5 a1b1 h7g6 b1a1 c5b3 a2a3 b3c5 a1b1
e8d8 b1a1 c5e4 a1b1 e4g5 b1a1 g5h3 a1b1 h3g1 b1a1 f5d4 a1b1 d4b3 b1a1 a7a5 a1b1
b3a1
~~~

</details>

<details>
<summary><strong>P7297</strong> · KNOWN_A_PLUS · listed_Aplus_unique_nonDP</summary>

~~~text
Legal     Nrbqkbr1/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBRn b - -
Raw W     Nrbqkbr1/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBRn b - -
First B   Nrbqkbr1/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Final B   Nrbqkbr1/1ppppppp/1p6/8/P7/8/1PPPPPPP/nRBQKBRn b - a3
Parent    Nrbqkbr1/1ppppppp/1p6/8/8/P7/1PPPPPPP/nRBQKBRn w - -   a3a4   Phi=0
Parent    Nrbqkbr1/1ppppppp/1p6/8/8/8/PPPPPPPP/nRBQKBRn w - -   a2a4   Phi=1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a3 a8b8 a3c4 c5b3 c4b6 b3c5 b6a8 c5b3 f4d5 b3c5 d5b6 a7b6 a2a3 c5b3 a1b1 b3c5
h1g1 h8g8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
a8b8 c4b6 c5b3 b6a8 b3c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1 c5b3 a1b1 b3c5 h1g1
h8g8 b1a1 c5b3 a1b1 b3a1 g1h1 f5g3 h1g1 g3h1 a2a4
~~~

</details>

<details>
<summary><strong>P7429</strong> · DUAL_RAW_NONE · delayed_DP_other</summary>

~~~text
Legal     Nrbk1b1r/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - -
Raw W     Nrbk1b1r/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - -
First B   Nrbk1b1r/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - h6
Final B   Nrbk1b1r/1pppppp1/1p6/7p/8/P7/1PPPPPPP/nRBQKBnR w - -
Last three Black-history plies   h7h5 a1b1 b3a1
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
b1a3 b8a6 a3c4 a6b8 g1h3 b8a6 h3f4 a6b8 c4a3 b8a6 a3c4 a6c5 c4a3 g8h6 a3c4 h6f5
c4a5 c5b3 a5c6 b3c5 c6d8 c5b3 d8c6 b3c5 c6d4 c5b3 a1b1 b3c5 d4b3 a8b8 b3d4 h7h6
d4b3 e8d8 b3d4 c5b3 d4f3 b3a1 f3d4 f5e3 d4b3 e3f5 b3a5 f5e3 a5c4 e3f5 c4b6 f5e3
b6a8 e3f5 f4d3 f5g3 d3f4 g3e4 f4d3 e4g5 d3f4 g5h3 f4d3 h3g1 d3f4 h8h7 f4d5 h7h8
d5b6 a7b6 a2a3 h6h5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4a5 b3c5 a5c6 c5b3 c6d8 b3c5 d8c6 c5b3 c6d4 b3c5 d4b3 a8b8 b3d4 c5a4 d4b3
a4c5 b3a5 c5a4 a5c4 a4c5 c4b6 c5a4 b6a8 a4c5 f4d5 c5b3 d5b6 b3c5 a1b1 a7b6 b1a1
c5b3 a2a3 b3c5 a1b1 e8d8 b1a1 c5e4 a1b1 e4g5 b1a1 g5h3 a1b1 h3g1 b1a1 f5d4 a1b1
d4b3 b1a1 h7h5 a1b1 b3a1
~~~

</details>

## Appendix C · Every false or invalid fixed-corridor checkpoint

These are the actual positions immediately after castling, before the hypothetical turn change. The original rights and counters are preserved. The first step fails in each valid negative test. The invalid checkpoints instead put the nonmoving king in check. A negative result here concerns that script, not the existence of an alternative history.

<details>
<summary><strong>C1</strong> · permanent_a2 · blocked</summary>

~~~text
FEN   rnbqkbnr/p1pppppp/8/8/8/2NPB3/pPPQPPPP/2KR1BNR b kq - 1 5
Attackers of first destination   a2
Check   false   Mate   false
White start
d2d3 b7b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1
~~~

</details>

<details>
<summary><strong>C2</strong> · castle_mate · invalid checkpoint</summary>

~~~text
FEN   rnbq1bnr/2pp3p/1p3p2/1Q6/4P3/p1NBNk2/PPPP3P/R1B2RK1 b - - 1 14
Attackers of first destination   none
Check   true   Mate   true
White start
f2f4 e7e5 f4e5 f7f6 e5f6 g7f6 g2g4 e8f7 e2e4 f7g6 d1e2 g6g5 e2b5 g5g4 b1c3 a7a6
g1f3 a6a5 f3d4 a5a4 d4f5 g4f3 f1d3 a4a3 f5e3 b7b6 e1g1
~~~

</details>

<details>
<summary><strong>C3</strong> · castle_check · invalid checkpoint</summary>

~~~text
FEN   rnbq1bnr/2pp3p/1p3p2/1Q3N2/4P3/pPNB1k2/P1PP3P/R1B2RK1 b - - 1 14
Attackers of first destination   none
Check   true   Mate   false
White start
f2f4 e7e5 f4e5 f7f6 e5f6 g7f6 g2g4 e8f7 e2e4 f7g6 d1e2 g6g5 e2b5 g5g4 b1c3 a7a6
g1f3 a6a5 f3d4 a5a4 d4f5 g4f3 f1d3 a4a3 b2b3 b7b6 e1g1
~~~

</details>

<details>
<summary><strong>C4</strong> · permanent_a7 · blocked</summary>

~~~text
FEN   2kr1bnr/Pppqpppp/2npb3/8/8/5N2/P1PPPPPP/RNBQKB1R w KQ - 1 6
Attackers of first destination   a7
Check   false   Mate   false
White start
g1f3 d7d6 b2b4 c8e6 b4b5 d8d7 b5b6 b8c6 b6a7 e8c8
~~~

</details>

<details>
<summary><strong>C5</strong> · Castle-C6: f2-f3 + BN@f2 attacking h1 + O-O (cr K->0) · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/2n5/3N4/8/5P2/PPPPPnPP/RNBQ1RK1 b - - 7 13
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 e1g1
~~~

</details>

<details>
<summary><strong>C6</strong> · twin_knight_block · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/8/8/7N/n7/PPPnPPPP/2KR1BNR b - - 7 22
Attackers of first destination   d2 a3
Check   false   Mate   false
White start
g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 b8c6 b1a3 a8b8 a3c4 b8a8 c4e5 f6e4 e5f3 e4c3
f3h4 c3d1 h4f3 d1e3 f3h4 e3c4 h4f3 c4a5 f3h4 a5b3 h4f3 b3c1 f3h4 c1b3 h4f3 b3a5
f3h4 a5c4 h4f3 c4d2 f3h4 c6a5 h4f3 a5c4 f3h4 c4a3 e1c1
~~~

</details>

<details>
<summary><strong>C7</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   rnbq1rk1/pppppNpp/8/8/8/8/PPPnPPPP/RNBQ1RK1 w - - 1 11
Attackers of first destination   f7
Check   false   Mate   false
White start
g1f3 g8f6 f3g5 f6g4 g5e6 g4e3 e6f8 e3f1 f8g6 f1g3 g6e5 g3e4 e1g1 e4g3 e5f3 g3e4
f3g5 e4d2 g5f7 e8g8
~~~

</details>

<details>
<summary><strong>C8</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/ppppNppp/8/n7/8/n7/PPPPPPPP/2KR1BNR b - - 2 20
Attackers of first destination   a3
Check   false   Mate   false
White start
g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 b8c6 b1a3 a8b8 a3c4 b8a8 c4e5 f6e4 e5f3 e4c3
f3h4 c3d1 h4f3 d1e3 f3h4 e3c4 h4f3 c4a5 f3h4 a5b3 h4f3 b3c1 f3h4 c1b3 h4f3 b3a5
f3h4 a5c4 h4g6 c6a5 g6e7 c4a3 e1c1
~~~

</details>

<details>
<summary><strong>C9</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   rnbqkb1r/pppppppp/8/1N6/8/5N2/PPPnPPPP/2KR1B1R b - - 1 20
Attackers of first destination   d2
Check   false   Mate   false
White start
g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 b8c6 b1a3 a8b8 a3c4 b8a8 c4e5 f6e4 e5f3 e4c3
f3h4 c3d1 h4f3 d1e3 f3h4 e3c4 h4f3 c4a5 f3h4 a5b3 h4f3 b3c1 f3h4 c1b3 h4f3 b3a5
f3d4 c6b8 g1f3 a5c4 d4b5 c4d2 e1c1
~~~

</details>

<details>
<summary><strong>C10</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   2kr1b1r/pppppppp/N1n5/6N1/8/8/PPPPPPPP/2KR1B1R w - - 1 22
Attackers of first destination   a6
Check   false   Mate   false
White start
b1a3 b8a6 a3c4 a6c5 c4e5 c5e4 e5c6 e4c3 c6d8 c3d1 d8e6 d1e3 e6c5 e3c4 c5a4 c4a5
a4b6 a5b3 b6c8 b3c1 c8b6 c1b3 b6a4 b3a5 e1c1 a5c6 a4c5 c6b8 c5a6 g8f6 a6b4 f6d5
b4a6 d5f4 a6c5 f4h3 c5a6 h3g5 g1h3 b8c6 h3g5 e8c8
~~~

</details>

<details>
<summary><strong>C11</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   2kr1b1r/pppNpppp/8/n7/4n3/8/PPPPPPPP/2KR1BNR w - - 1 16
Attackers of first destination   d7
Check   false   Mate   false
White start
b1a3 b8a6 a3c4 a6c5 c4e5 c5e4 e5c6 e4c3 c6d8 c3d1 d8e6 d1e3 e6c5 e3c4 c5a4 c4a5
a4b6 a5b3 b6c8 b3c1 c8b6 c1b3 b6a4 b3a5 e1c1 g8f6 a4c5 f6e4 c5d7 e8c8
~~~

</details>

<details>
<summary><strong>C12</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/6N1/8/1n6/2N2P2/PPPPPnPP/R1BQ1RK1 b - - 13 16
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3f5 f4e6 f5h6 b1c3 c6b4 e6f4 h6g4 f4g6 g4f2 e1g1
~~~

</details>

<details>
<summary><strong>C13</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/8/8/3n4/4NP2/PPPPPnPP/RNBQ1RK1 b - - 9 14
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5e3 c6d4 e1g1
~~~

</details>

<details>
<summary><strong>C14</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/1N6/n7/8/5P2/PPPPPnPP/RNBQ1RK1 b - - 9 14
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5b6 c6a5 e1g1
~~~

</details>

<details>
<summary><strong>C15</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/8/n7/8/2N2P2/PPPPPnPP/RNBQ1RK1 b - - 9 14
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5c3 c6a5 e1g1
~~~

</details>

<details>
<summary><strong>C16</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   rnbqkb1r/pppppppp/8/8/8/2N2P2/PPPPPnPP/RNBQ1RK1 b - - 9 14
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5c3 c6b8 e1g1
~~~

</details>

<details>
<summary><strong>C17</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/8/8/1n6/5P2/1PPPPnPP/RNBQ1RK1 b - - 3 16
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5b4 c6b4 b1a3 b4a2 a3b1 a2b4 e1g1
~~~

</details>

<details>
<summary><strong>C18</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/ppnppppp/8/8/8/5P2/PPPPNnPP/R1BQ1RK1 b - - 1 20
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5f4 f2h3 b1c3 c6d4 c3d5 d4e2 d5b4 e2d4
f4e2 d4e6 b4d5 h3f2 d5c7 e6c7 e1g1
~~~

</details>

<details>
<summary><strong>C19</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/7N/n7/8/5P2/PPPPPnPP/RNBQ1RK1 b - - 13 16
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5e3 c6a5 e3g4 a5b3 g4h6 b3a5 e1g1
~~~

</details>

<details>
<summary><strong>C20</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bqkb1r/pppppppp/2n5/3N4/8/5P2/PPPPPnPP/RNBQ1RK1 b - - 11 15
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 f2f3 f6e4 b1c3 e4g3
c3b1 g3f1 g1h3 f1e3 h3f4 e3g4 f4d5 g4f2 d5b4 c6d4 b4d5 d4c6 e1g1
~~~

</details>

<details>
<summary><strong>C21</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   r1bq1rk1/ppppbNpp/n3p3/7n/8/4P3/PPPPBPPP/RNBQ1RK1 w - - 1 9
Attackers of first destination   f7
Check   false   Mate   false
White start
e2e3 e7e6 f1e2 f8e7 g1f3 g8f6 e1g1 b8a6 f3e1 a6c5 e1f3 c5a6 f3e5 f6h5 e5f7 e8g8
~~~

</details>

<details>
<summary><strong>C22</strong> · knight_disturbance · blocked</summary>

~~~text
FEN   rnbqkb1r/ppppppp1/6p1/4N3/8/8/PPPPPnPP/R1BQ1RK1 b - - 1 17
Attackers of first destination   f2
Check   false   Mate   false
White start
b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3b1 b8c6 g1f3 a8b8 f3g1 b8a8 g1f3 f6e4 f3h4 e4g3
h4g6 h7g6 b1c3 g3f1 c3b1 f1e3 b1c3 e3f5 c3d5 c6b8 d5e3 f5g3 e3g4 g3e4 g4e5 e4f2
e1g1
~~~

</details>

## Appendix D · Additional verified boundary and move-law examples

The W and B lines below are the zero-final-rights witnesses. Their prefixes may remove rights that survived the original test game. Keys use effective EP unless explicitly marked raw.

<details>
<summary><strong>F2</strong> · Simultaneous H4 and H5</summary>

~~~text
Target   r1bqkb1r/ppppp1pp/8/7p/7P/8/PPPPP1PP/R1BQKB1R w - -
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
g1f3 g8f6 f3e5 f6e4 e5g6 e4g3 f2g3 f7g6 b1c3 b8c6 c3d5 c6d4 d5f4 d4f5 f4h5 f5h4
g3h4 g6h5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
g8f6 g1f3 f6e4 f3e5 e4g3 e5g6 f7g6 f2g3 b8c6 b1c3 c6d4 c3d5 d4f5 d5f4 f5h4 f4h5
g6h5 g3h4 e8f7 e1f2 f7f6 f2e1 f6e6 e1f2 e6f7 f2e1 f7e8
~~~

</details>

<details>
<summary><strong>G485</strong> · seal_return</summary>

~~~text
Target   r1bqkb1r/pppppppp/8/8/P7/8/1PPPPPPP/NRBQKBNR b - -
Raw W    r1bqkb1r/pppppppp/8/8/P7/8/1PPPPPPP/NRBQKBNR b - -
Raw B    r1bqkb1r/pppppppp/8/8/P7/8/1PPPPPPP/NRBQKBNR b - -
White start
g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8 b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8
g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1a3 g8f6 a1b1 f6e4 a3c4 e4c5 c4a5 c5a4
a5b3 a4c5 b3a1 c5b3 a2b3 b8c6 g1f3 c6b4 f3g1 b4d5 g1f3 d5b6 f3g1 b6a4 b3a4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 a1b1 b3c5 c4a5 c5a4 a5b3 a4c5 b3a1 c5b3 a2b3 f5e3 f4d3 e3c4 d3f4 c4b6 f4d3
b6a4 d3f4 a8b8 b3a4 b8a8 a1b3 a8b8 b3d4 b8a8 d4f5 a8b8 f4d3 b8a8 d3e5 a8b8 e5g4
b8a8 f5h4 a8b8 b1a1 b8a8 a1a2 a8b8 a2a3 b8a8 a3a1 a8b8 a1b1 b8a8 g4e3 a8b8 e3c4
b8a8 c4a5 a8b8 a5b3 b8a8 b3a1 a8b8 h4f3 b8a8 f3g1
~~~

</details>

<details>
<summary><strong>G495</strong> · double_check</summary>

~~~text
Target   rnbqkbnr/5pp1/pp1p4/1B5p/3p4/5N2/PPP2PPP/RNBQR1K1 b - -
Raw W    rnbqkbnr/5pp1/pp1p4/1B5p/3p4/5N2/PPP2PPP/RNBQR1K1 b - -
Raw B    rnbqkbnr/5pp1/pp1p4/1B5p/3p4/5N2/PPP2PPP/RNBQR1K1 b - -
White start
b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8
e2e4 e7e5 d2d4 e5d4 e4e5 d7d6 e5d6 c7d6 g1f3 a7a6 f1e2 h7h6 e1g1 h6h5 f1e1 b7b6
e2b5
Black start
b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1
b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 b8c6 e2e3 c6b8 e3e4 e7e5 d2d4 e5d4 e4e5
d7d6 e5d6 c7d6 g1f3 a7a6 f1e2 h7h6 e1g1 h6h5 f1e1 b7b6 e2b5
~~~

</details>

<details>
<summary><strong>G489</strong> · ep_check_evasion</summary>

~~~text
Target   rnbqkbnr/1pp1ppp1/8/p2pP2p/4K3/8/PPPP1PPP/RNBQ1BNR w - d6
Raw W    rnbqkbnr/1pp1ppp1/8/p2pP2p/4K3/8/PPPP1PPP/RNBQ1BNR w - d6
Raw B    rnbqkbnr/1pp1ppp1/8/p2pP2p/4K3/8/PPPP1PPP/RNBQ1BNR w - d6
White start
b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8
e2e4 a7a6 e4e5 a6a5 e1e2 h7h6 e2e3 h6h5 e3e4 d7d5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3b5 b8a6 b5d4 a6b8 g1f3 b8a6 f3e5 a6b8 e5c4 b8a6 c4a3 a6b4 a3c4
b4d5 c4a3 d5f4 a3c4 g8f6 c4a3 f6d5 a3c4 f4h3 e2e3 h3f4 c4a3 f4h3 a3b1 h3f4 d4b3
f4h5 b3d4 h5f6 d4b3 f6g8 b3d4 d5c3 d4e2 c3d5 e2g1 d5b4 e1e2 b4a6 e2e1 a6b8 e3e4
a7a6 e4e5 a6a5 e1e2 h7h6 e2e3 h6h5 e3e4 d7d5
~~~

</details>

<details>
<summary><strong>G494</strong> · ep_discovered_double_capture</summary>

~~~text
Target   rnbq1bnr/2p1kppp/1p1P4/p7/2Bp4/5N2/PPP2PPP/RNBQR1K1 b - -
Raw W    rnbq1bnr/2p1kppp/1p1P4/p7/2Bp4/5N2/PPP2PPP/RNBQR1K1 b - -
Raw B    rnbq1bnr/2p1kppp/1p1P4/p7/2Bp4/5N2/PPP2PPP/RNBQR1K1 b - -
White start
e2e4 e7e5 d2d4 e5d4 e4e5 a7a6 g1f3 e8e7 f1c4 a6a5 e1g1 b7b6 f1e1 d7d5 e5d6
Black start
b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1
b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 b8c6 e2e3 c6b8 e3e4 e7e5 d2d4 e5d4 e4e5
a7a6 g1f3 e8e7 f1c4 a6a5 e1g1 b7b6 f1e1 d7d5 e5d6
~~~

</details>

<details>
<summary><strong>G488</strong> · file_pin</summary>

~~~text
Target   rnb1kbnr/ppppq1pp/8/4Pp2/3p4/5N2/PPP2PPP/RNBQKB1R w - -
Raw W    rnb1kbnr/ppppq1pp/8/4Pp2/3p4/5N2/PPP2PPP/RNBQKB1R w - f6
Raw B    rnb1kbnr/ppppq1pp/8/4Pp2/3p4/5N2/PPP2PPP/RNBQKB1R w - f6
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
e2e4 e7e5 d2d4 e5d4 e4e5 d8e7 g1f3 f7f5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3b5 b8a6 b5d4 a6b8 g1f3 b8a6 f3e5 a6b8 e5c4 b8a6 c4a3 a6b4 a3c4
b4d5 c4a3 d5f4 a3c4 g8f6 c4a3 f6d5 a3c4 f4h3 e2e3 h3f4 c4a3 f4h3 a3b1 h3f4 d4b3
f4h5 b3d4 h5f6 d4b3 f6g8 b3d4 d5c3 d4e2 c3d5 e2g1 d5b4 e1e2 b4a6 e2e1 a6b8 e3e4
e7e5 d2d4 e5d4 e4e5 d8e7 g1f3 f7f5
~~~

</details>

<details>
<summary><strong>G493</strong> · ep_discovered_double</summary>

~~~text
Target   rnbq1bnr/2p1kppp/1p6/p2pP3/2Bp4/5N2/PPP2PPP/RNBQR1K1 w - d6
Raw W    rnbq1bnr/2p1kppp/1p6/p2pP3/2Bp4/5N2/PPP2PPP/RNBQR1K1 w - d6
Raw B    rnbq1bnr/2p1kppp/1p6/p2pP3/2Bp4/5N2/PPP2PPP/RNBQR1K1 w - d6
White start
e2e4 e7e5 d2d4 e5d4 e4e5 a7a6 g1f3 e8e7 f1c4 a6a5 e1g1 b7b6 f1e1 d7d5
Black start
b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1
b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 b8c6 e2e3 c6b8 e3e4 e7e5 d2d4 e5d4 e4e5
a7a6 g1f3 e8e7 f1c4 a6a5 e1g1 b7b6 f1e1 d7d5
~~~

</details>

<details>
<summary><strong>G486</strong> · three_locks</summary>

~~~text
Target   nr1qkb1r/1pp1pppp/1p1p4/8/8/1P1P2P1/1PPQPPP1/NR2KBRN b - -
Raw W    nr1qkb1r/1pp1pppp/1p1p4/8/8/1P1P2P1/1PPQPPP1/NR2KBRN b - -
Raw B    nr1qkb1r/1pp1pppp/1p1p4/8/8/1P1P2P1/1PPQPPP1/NR2KBRN b - -
White start
g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1a3 b8a6 a1b1 a8b8 a3c4 a6c5 c4a5 c5a4
a5b3 a4b6 b3a1 b6a8 d2d3 d7d6 c1e3 c8e6 e3b6 e6b3 a2b3 a7b6 g1h3 g8f6 h1g1 f6e4
h3f4 e4f6 f4h5 f6e4 h5g3 e4f6 g3h1 f6e4 d1d2 e4g3 h2g3
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 a1b1 b3c5 c4a3 a8b8 a3c4 c5b3 c4e5 b3c5 e5f3 c5b3 f3g1 b3c5 f4e6 c5a4 e6d4
a4c5 d4b3 c5a4 b1a1 a4b6 a1b1 b6a8 b1a1 f5h6 a1b1 h6g8 b3a1 a8b6 d2d3 b6a8 c1d2
a8b6 d2e3 b6a8 e3c1 d7d6 c1e3 c8e6 e3b6 e6b3 a2b3 a7b6 g1h3 g8f6 h1g1 f6e4 h3f4
e4f6 f4h5 f6e4 h5g3 e4f6 g3h1 f6e4 d1d2 e4g3 h2g3
~~~

</details>

<details>
<summary><strong>G491</strong> · mate</summary>

~~~text
Target   rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w - -
Raw W    rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w - -
Raw B    rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w - -
White start
b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
f2f3 e7e5 g2g4 d8h4
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4e5 b3c5 e5f3 c5b3 f3g1 b3c5 f4d3 c5b3 d3e5 b3c5 e5c4 c5b3 c4a3 b3c5 a1b1
c5a6 b1a1 a6b8 a1b1 f5h6 b1a1 h6g8 a3b1 b8a6 f2f3 a6b8 e1f2 b8a6 f2e3 a6b8 e3d3
b8a6 d3d4 a6b8 d4e3 b8a6 e3f2 a6b8 f2e1 e7e5 g2g4 d8h4
~~~

</details>

<details>
<summary><strong>G487</strong> · horizontal_pin</summary>

~~~text
Target   rnbqkbn1/pp2p3/3p1pp1/KPp4r/7p/3P4/P1P1PPPP/RNBQ1BNR w - -
Raw W    rnbqkbn1/pp2p3/3p1pp1/KPp4r/7p/3P4/P1P1PPPP/RNBQ1BNR w - c6
Raw B    rnbqkbn1/pp2p3/3p1pp1/KPp4r/7p/3P4/P1P1PPPP/RNBQ1BNR w - c6
White start
b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 d2d3 h7h5 e1d2 h5h4 d2c3 h8h5 b2b4 g7g6
b4b5 f7f6 c3b4 d7d6 b4a5 c7c5
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4e5 b3c5 e5f3 c5b3 f3g1 b3c5 f4d3 c5b3 d3e5 b3c5 e5c4 c5b3 c4a3 b3c5 a1b1
c5a6 b1a1 a6b8 a1b1 f5h6 b1a1 h6g8 a3b1 b8a6 d2d3 a6b8 c1d2 b8a6 d2e3 a6b8 e3c1
h7h5 e1d2 h5h4 d2c3 h8h5 b2b4 g7g6 b4b5 f7f6 c3b4 d7d6 b4a5 c7c5
~~~

</details>

<details>
<summary><strong>G492</strong> · stalemate</summary>

~~~text
Target   5bnr/4p1pq/4Qpkr/7p/7P/4P3/PPPP1PP1/RNB1KBNR b - -
Raw W    5bnr/4p1pq/4Qpkr/7p/7P/4P3/PPPP1PP1/RNB1KBNR b - -
Raw B    5bnr/4p1pq/4Qpkr/7p/7P/4P3/PPPP1PP1/RNB1KBNR b - -
White start
b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8 g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8
e2e3 a7a5 d1h5 a8a6 h5a5 h7h5 a5c7 a6h6 h2h4 f7f6 c7d7 e8f7 d7b7 d8d3 b7b8 d3h7
b8c8 f7g6 c8e6
Black start
b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1
b8a6 b1a3 a6b8 a3c4 b8a6 g1h3 a6b8 h3f4 b8a6 c4a3 a6c5 a3c4 g8h6 c4a3 h6f5 a3c4
c5b3 c4e5 b3c5 e5f3 c5b3 f3g1 b3c5 f4d3 c5b3 d3e5 b3c5 e5c4 c5b3 c4a3 b3c5 a1b1
c5a6 b1a1 a6b8 a1b1 f5h6 b1a1 h6g8 a3b1 b8a6 e2e3 a6b8 f1e2 b8a6 e2d3 a6b8 d3f1
a7a5 d1h5 a8a6 h5a5 h7h5 a5c7 a6h6 h2h4 f7f6 c7d7 e8f7 d7b7 d8d3 b7b8 d3h7 b8c8
f7g6 c8e6
~~~

</details>

**End of audit.** The finite counterexamples and their repairs are documented above. The global closure obligations in §6 remain open.
