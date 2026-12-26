# Phase 3 · A02 · Exact Buchanan census for Qq

**Final computational result · 26 December 2026 · castling mask 10**  
WK = 0, WQ = 1, BK = 0, BQ = 1. The controlling records are [summary.json](../../tracks/phase3/a02_qq_clan/results_final/summary.json), [census.txt](../../tracks/phase3/a02_qq_clan/results_final/census.txt) and [audit.json](../../tracks/phase3/a02_qq_clan/results_final/audit.json).

## 1. Executive exact scorecard

**Qq contains 698,438,642 White-start-only states with effective EP. The White-start reachable count in this clan is even.** The exterior contains 31,742 states, reaches depth three and contains no checkmates. The two endpoint turns differ by 1,050.

| Quantity | WTM | BTM | Total | mod 2 |
|---|---:|---:|---:|---:|
| Effective EP, $\lvert U_{Qq}\rvert$ | 349,219,846 | 349,218,796 | **698,438,642** | **0** |
| Raw FEN, $\lvert U^{FEN}_{Qq}\rvert$ | 1,971,711,219 | 1,971,714,737 | **3,943,425,956** | **0** |
| Raw FEN minus effective EP | 1,622,491,373 | 1,622,495,941 | **3,244,987,314** | **0** |

Verbatim opening fields of the final JSON follow.

```text
{
  "summary": {
    "legal": {
      "WTM": 349219846,
      "BTM": 349218796,
      "Total": 698438642,
      "mod2": 0
    },
    "FEN": {
      "WTM": 1971711219,
      "BTM": 1971714737,
      "Total": 3943425956,
      "mod2": 0
    },
    "difference": {
      "WTM": 1622491373,
      "BTM": 1622495941,
      "Total": 3244987314,
      "mod2": 0
    },
    "paired_parity": 0,
    "reachable_mod2": 0,
```

**Scope and notation.** Let $R_W$ and $R_B$ denote reachability from the standard full-rights array with White and Black respectively starting. Restrict the *endpoints* to Qq. Buchanan's vampire set is $U=R_W\setminus R_B$. Every counted state has a White-start history. Positions unreachable from both starters contribute zero. WTM and BTM refer to the endpoint. Keys contain placement, turn, rights and the applicable EP field. The graph uses orthodox moves without clocks, repetition history or automatic draw termination.

**Parity proof.** Reflect ranks by square XOR 56, exchange piece colours and flip the turn. This involution $\tau$ exchanges the starters, preserves files and wings, and fixes mask 10. It reflects a double push and its skipped square. Removing the captured pawn, moving the capturer and testing the resulting king safety commute with reflection, including discovered attacks and pinned EP. Thus legal EP survives exactly on both sides, and raw EP reflects even when no capture exists. The symmetric legal domain and $P=R_W\cap R_B$ have no fixed points because the turn changes. In contrast, $\tau(U)=R_B\setminus R_W$. There is no symmetry requirement on the two columns of $U$. Consequently

$$
|R(s_0)|_{Qq}=|P|+|U|\equiv |U|\equiv 0\pmod 2.
$$

The same argument gives even raw-FEN reachable parity. Neither result determines the cardinality of $P$.

## 2. Disjoint effective-EP census

### Core

Every row below has empty effective EP. The four meeting rows already exclude paired keys. H4 and H5 denote the corresponding event **alone** in this table.

| Stratum | WTM | BTM | Total | mod 2 |
|---|---:|---:|---:|---:|
| Regime I, original V4 | 348,649,022 | 348,647,918 | 697,296,940 | 0 |
| H4 only | 264,644 | 289,020 | 553,664 | 0 |
| H5 only | 289,020 | 264,636 | 553,656 | 0 |
| H4H5 intersection | 200 | 200 | 400 | 0 |
| **H increment** | **553,864** | **553,856** | **1,107,720** | **0** |
| **All 16-pawn core** | **349,202,886** | **349,201,774** | **698,404,660** | **0** |
| W1, White a-pawn meets on d5 | 160 | 160 | 320 | 0 |
| W2, White f-pawn meets on c5 | 400 | 400 | 800 | 0 |
| B1, Black f-pawn meets on c4 | 400 | 400 | 800 | 0 |
| B2, Black a-pawn meets on d4 | 160 | 160 | 320 | 0 |
| **Regime II retained** | **1,120** | **1,120** | **2,240** | **0** |
| **Core U** | **349,204,006** | **349,202,894** | **698,406,900** | **0** |
| Exterior U | 15,840 | 15,902 | 31,742 | 0 |
| **Clan U** | **349,219,846** | **349,218,796** | **698,438,642** | **0** |

**Promotion correction.** Each of W1, W2, B1 and B2 first contributes 400 + 400 caged keys. In W1 and B2 remove 240 + 240 each. The 960 removed keys already occur in the phase-zero traversal. Another 960 paired keys lie in the opposite phase. Thus 3,200 − 960 = 2,240 White-only, 1,920 dual-starter keys and 4,160 White-reachable Regime-II keys (2,080 per turn). Subtracting all 1,920 from 3,200 would charge the second phase twice.

**EP correction.** The 1,600 historical Fam1 candidates split 800 + 800. The paired portion is 240 + 240. W1 and B2 each retain 160 effective EP endpoints, W2 and B1 each retain 400. The remaining 560 + 560 = 1,120 form the only nonempty effective-EP row below. The other **698,437,522** keys have no effective EP.

### All 24 exterior strata

Depth zero is the first state outside the repaired core. Depth counts further exterior plies at minimum distance. Rows carry the originating exit label through the breadth-first traversal. The ledger stores one predecessor per full key, so these are disjoint accounting rows even when multiple histories exist. The last 15 rows have the literal prefix `outside/unexpected_` in the census. They represent eight distinct exit labels, with checking and nonchecking X10a separate.

| Exit label | Depth | WTM | BTM | Total | mod 2 |
|---|---:|---:|---:|---:|---:|
| L1 | 0 | 1,316 | 1,332 | 2,648 | 0 |
| L2 | 0 | 12 | 12 | 24 | 0 |
| L2 | 1 | 46 | 46 | 92 | 0 |
| L2 | 2 | 4 | 4 | 8 | 0 |
| L3 | 0 | 152 | 152 | 304 | 0 |
| L3 | 1 | 552 | 552 | 1,104 | 0 |
| L3 | 2 | 16 | 16 | 32 | 0 |
| L3 | 3 | 20 | 20 | 40 | 0 |
| V7_EP | 0 | 560 | 560 | 1,120 | 0 |
| X10a_check | 0 | 616 | 616 | 1,232 | 0 |
| X10a_check | 1 | 154 | 154 | 308 | 0 |
| X10a | 0 | 8 | 8 | 16 | 0 |
| X10a | 1 | 20 | 20 | 40 | 0 |
| X10b | 0 | 228 | 228 | 456 | 0 |
| X10b | 1 | 798 | 798 | 1,596 | 0 |
| X10b | 2 | 304 | 304 | 608 | 0 |
| X10b | 3 | 266 | 266 | 532 | 0 |
| X10c | 0 | 320 | 328 | 648 | 0 |
| X3a_dead | 0 | 9,666 | 9,692 | 19,358 | 0 |
| X3c_dead | 0 | 260 | 264 | 524 | 0 |
| X3c_dead | 1 | 92 | 92 | 184 | 0 |
| X6a | 0 | 112 | 112 | 224 | 0 |
| X6a | 1 | 138 | 138 | 276 | 0 |
| X6d | 0 | 180 | 188 | 368 | 0 |
| **All exterior** | **0–3** | **15,840** | **15,902** | **31,742** | **0** |

| Depth | WTM | BTM | Total | mod 2 |
|---|---:|---:|---:|---:|
| 0 | 13,430 | 13,492 | 26,922 | 0 |
| 1 | 1,800 | 1,800 | 3,600 | 0 |
| 2 | 324 | 324 | 648 | 0 |
| 3 | 286 | 286 | 572 | 0 |

L1 is the outer single push to rank four in mover coordinates (X5b). L2 and L3 are the live-slider inner single push and capture (X3a and X3c). A c-pawn vacating its home square with its queen gone releases no slider, giving the dead variants. X10a records a nonpawn taking a knight, X10b a rook victim and X10c a pawn victim after the earlier bucket tests. X6a is a third-rank outer pawn capture and X6d a guard-breaking outer capture. [The classification code](../../tracks/phase3/a02_qq_clan/audit.cpp) fixes precedence. The 2,830 direct entries with an H source are an overlapping provenance statistic.

## 3. Why the upper bound covers the whole graph

### Exact rights reduction

Every ancestor of a Qq endpoint retains Q and q, since lost rights cannot return. Both kings and the original a-rooks stay home, both a-rooks survive and neither side castles. The possible ancestor masks are 10, 11, 14 and 15. In order to begin directly at mask 10, play

```text
g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8
```

For Black starting use the reflected line. The array, turn and empty EP are restored. Project any full history ending at 10 by stripping both h-rights from every position. Every move remains legal because no castle occurred. Conversely prepend the displayed rights-loss line to a mask-10 game. This works independently for each starter, including raw EP because the prefix ends in a knight move.

A rook move losing one h-right or a capture losing both has exactly the same projected edge. Python tested all four masks, both starters and the simultaneous drops `h1h8` and `h8h1`. A parent-only rescue would project to a rescue in the search. A leak entering from a parent would project to a path from the same starting array. This equivalence concerns endpoint reachability. It never presumes that a parent vampire keeps that status after projection.

### Forward trapping

Let $S$ contain the White-reached core candidates retained after explicit pairings and the final exterior ledger. The projected White start is in $S$. The paired intersection is forward closed, because the same legal suffix extends both histories. Every path ending in $U$ must therefore have only White-only prefixes. The computation checks every retained successor of $S$ and places it in $S$ or certifies an opposite-starter history. A first edge leaving $S$ on a path to $U$ would enter the forward-closed intersection, a contradiction. Rights-losing edges cannot return.

This proves $U\subseteq S$ over the **entire** legal Qq domain. Even an extra paired candidate left in $S$ would only loosen this upper bound. The argument needs sound positive certificates and exhaustive edge coverage. It needs no P2-03 premise, random coverage estimate, castling corridor, depth cutoff, or assumption that the historical families exhaust the graph. It does not require proving every member of $S$ unpaired first.

[space.hpp](../../tracks/phase3/a02_qq_clan/space.hpp) indexes the fixed men and knight counts by frame. Each rook coordinate and unordered knight pair has an exact index, with pair rank $i+\binom j2$ for $i<j$. Pawn advance and missing queens order the frames. Alternating quiet rook and knight edges close each frame, while the other edges advance or exit. The parent array records visited states and reconstructs legal prefixes. [cover.hpp](../../tracks/phase3/a02_qq_clan/cover.hpp) propagates certified pairs through directed alternating quiet edges using bitsets. The sparse ledger compares all bitboards, turn and EP after hashing. Core membership and exterior membership are checked to be disjoint. Python independently checks each ledger edge and the strictly decreasing predecessor depth. The queue ran to exhaustion. Depth three emerged from the search.

## 4. Why the lower bound counts actual vampires

### Sixteen pawns, including F2's missing routes

All sixteen original pawns survive, ruling out promotion. Home pawns on b, c, d, e and g never moved. The c- and f-bishops are boxed and present, and the d-queens can only disappear at home. With the kings and a-rooks fixed, the h-rooks remain in the h1–g1–h2 box or its reflection. In a seal the rook is on g1, a knight plugs h1, and f2 and g3 block its two exits after h2xg3. The rook had to leave first. In the other cases the h-pawn and g2 wall confine it. The outer pawns can therefore expend their early captures only on opposing knights.

In White coordinates the a-pawn options are a2, a3, b3, c4. The f-pawn options are f2, f3, e3, g3, d4, h4. The h-pawn options are h2, h3, g3, f4. File displacement gives the capture cost, with at most two knight victims per colour, distinct destinations and the seal constraint. A two-file displacement in two advances forces two captures. In particular [F2](../fide_75_universal/f2_p3_7axis_partA.md) restores **f2xg3xh4** and **f7xg6xh5**. These events can coexist. Their 400-key intersection is charged once. Within each event the historical routes determine the square colours of the dead knights.

For the phase invariant, add modulo two the Black-to-move bit, pawn rank advances, colours of surviving knights and of the squares where knights died, and the h-rook displacement bits (g1 or h2, reflected for Black). Initial knight colours sum to zero modulo two. Each quiet knight or box step reverses its contribution. Each single pawn step reverses rank parity, with a captured knight's colour transferred to the death term. A queen capture by a knight obeys the same rule. The turn bit compensates on every step. No double push can supply a two-capture displacement. The forced histories thus preserve the starter phase. The search retains only actual phase-zero arrivals, excluding static ghosts and illegal double checks. All 698,404,660 counted 16-pawn keys have White histories and exclude Black histories.

### Fifteen pawns and exceptional re-entry

Orient the side keeping eight pawns as White. Apart from the meeting pawn, home or one-step flank survivors fix the origins. Without promotion the advanced pawn must take three victims, the two mobile knights and the missing pawn. The missing pawn can take at most two knights. For the a2 versus f7 route the meeting must be d5, and for f2 versus a7 it must be c5. The preceding landing is too far across for the missing pawn, and the next rank leaves it too few advances. The optional straight advance follows the meeting. EP cannot supply the necessary two-file displacement by the missing pawn's initial double. These ordinary histories lie in the phase traversal.

The exceptional possibility is a promotion before the meeting. The [rank-route enumeration](../../tracks/phase3/a02_qq_clan/results_final/promotion_routes.json) allows two mobile victims above the first rank and relaxes the final capture. Home inner pawns block the other files. A pawn on f2 checks the immobile king and cannot survive to promote. The a-file route is blocked or has exhausted the captures needed to escape. Only the missing f-pawn with h3 already played admits h1, or the colour reflection h8. The route through g3 and h2 consumes both knights. This isolates the susceptible W1 and B2 positions. A knight underpromotion supplies a constructive alternative throughout that subset, so uniqueness of the promotion piece is unnecessary.

The engine constructs both starter histories with either queen present or absent, reflects the constructions and closes their continuations inside the core. The 1,920 paired keys cover the susceptible subset at both phases. All other meeting keys retain the ordinary phase obstruction. Explicit exception lookup also applies to reverse searches that return to the core. This establishes the retained 2,240 independently of the exterior census.

### Exterior exclusion

Every retained exterior key has a White path by its predecessor chain. [retro.hpp](../../tracks/phase3/a02_qq_clan/retro.hpp) searches the opposite starter over ordinary retractions, restored captures, unpromotions, reverse EP and earlier effective EP possibilities. The projected kings and a-rooks are immutable. Necessary material tests include the minimum pawn-file transport cost, promotion inventory, trapped officers and available victims. For example, with seven opposing home pawns a–g, a surviving g2 and h2/h3 wall, and at most a queen missing, the opposing h-pawn cannot traverse that wall, promote, or cross the h-pawn and return to its file. A pawn on c3 with b2 and c2 intact needs a real d2xc3 victim.

Short constructions and paired-cache hits certify reachability. A failed construction merely continues the search. A negative result requires an exhausted frontier with no opposite-start source. Resource limits abort certification. The 16 previously unresolved L3 bishop captures all returned **exhausted**, eight per colour, with independent Python exclusions. An empty bishop diagonal alone supplies no intervening legal waiting move. Those 16 are included in L3 depth two. Combining the core exclusions and exterior exclusions gives $S\subseteq U$. Together with Section 3 this is an exact internal computational proof.

## 5. Raw-FEN differential

Effective EP retains the target only if at least one legal capture exists. Raw FEN records the skipped square after **every** double push, even without an adjacent pawn. A pseudo-legal-only rule would be a third convention. The pinned EP control in [verify.py](../../tracks/phase3/a02_qq_clan/verify.py) separates the two tests.

For a double push, the endpoint and skipped square determine the prior placement and turn. An incoming EP field has no effect on the legality of that push. The exterior scan groups sources by placement and turn, checks all possible earlier effective fields and counts a raw arrival only once. Any Black-start lift of the same source pairs the ordinary reply. A legal EP reply is still checked separately. Let $D$ count raw nonempty-field arrivals, $E$ their effective subset, $A^+$ paired effective keys whose empty raw field is White-only, and $A^-$ White-only effective keys with no White empty-field history. Then $\Delta=D-E+A^+-A^-$.

| Contribution | WTM | BTM | Total | mod 2 |
|---|---:|---:|---:|---:|
| D | 1,622,457,069 | 1,622,461,709 | 3,244,918,778 | 0 |
| E, subtract | 560 | 560 | 1,120 | 0 |
| A+ from I | 30,096 | 30,000 | 60,096 | 0 |
| A+ from H4 | 0 | 4,792 | 4,792 | 0 |
| A+ from H5 | 4,768 | 0 | 4,768 | 0 |
| **A+ subtotal** | **34,864** | **34,792** | **69,656** | **0** |
| A−, subtract | 0 | 0 | 0 | 0 |
| **Net increase** | **1,622,491,373** | **1,622,495,941** | **3,244,987,314** | **0** |

The two arrival tests agree on 69,656 positive corrections. The [raw ledger](../../tracks/phase3/a02_qq_clan/results_final/raw_edits.tsv) supplies the key, source and move. Python checks each row for uniqueness, legal arrival, turn, field and exterior membership. A plus key has a non-double White arrival and a Black history requiring a final phantom double. The raw correction is a difference of cardinalities, since splitting an EP field can also change which starter owns the empty-field copy.

## 6. Corrections to the earlier classification

* **[P2-05](../phase2/p2_05_16_clan_taxonomy_and_parities.md), [V5](../vampire_parity/v05_c_ext_reg2_exact.md) and [V7](../vampire_parity/v07_pocket_interior_vampires.md).** The old Qq known-core subtotal was 697,301,740. V4 survives exactly. Add the F2 increment of 1,107,720, remove 960 from the V5 traversal and remove 480 paired EP endpoints. The result is **698,408,020** (349,204,566 WTM and 349,203,454 BTM). This independently matches [A7's mask-10 row](a07_astra_v7_goe_h4h5_kqkq_audit.md) integer for integer, including the 2,240 and 1,120 contributions. Add **30,622** further non-EP exterior keys (15,280 and 15,342). A7's subtotal and the full census have different scopes.
* **Tier-1 depth and [V13](../vampire_parity/v13_cold_audit_hidden_vampires.md).** The Qq restriction to L1–L3 plus EP fails. There are 4,820 keys beyond depth zero, including **1,220 at depth two or greater**. The nonchecking X10a bucket has 16 direct L4 candidates and 40 children. X6d has 368 direct L5 candidates. These are the engine's bucket tests. Further restrictions such as V13's particular unsealed L5 geometry cannot be inferred from a bucket count. V13 identified leaks and cautioned about incompleteness. Its examples did not exhaust Qq. The historical finite V7 non-EP list still contributes zero here. The wider search finds 22,826 unexpected non-EP direct entries outside the previously expected rows. Conflating that diagnostic with a recount of historical Fam2–Fam6 would be incorrect.
* **Home-bishop captures.** The [Run 6 log](../../tracks/phase3/a02_qq_clan/results_run6/progress.txt) recorded 45,085,829 + 71,383,901 = 116,469,730 edges with zero unpaired among completed groups. The complete [Run 7 boundary](../../tracks/phase3/a02_qq_clan/results_run7/progress.txt) and final JSON supersede that subtotal. **X9a 51,601,896 + X9b 81,943,808 = 133,545,704 edges, zero unpaired.** These are edge occurrences. A boxed bishop need never have moved for the resulting position to admit a second history.
* **Other mechanisms.** The ledger checks give zero original Mech-E a-corner hits, zero Mech-F geometry hits, zero OP033 material hits, zero SS135 castled hits and zero checkmate vampires. The retained rights themselves forbid the a-corner occupation by a knight and forbid a prior castle. Python tests checkmate with the full legal move list, including moves that would leave Qq. Diagnostic screens describe the predicates implemented in the verifier.

### A5 dual-seal comparison

[A5](a05_astra_board_only_wb_audit.md) certified the depth-two Kk witness `Nrbqk2r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk -`. Switching wings changes which pawn captures remain within the core. In Qq the line `h2g3 h7g6 f2f3` first creates both seals **inside** the core, then exits on the f-pawn step. The control `f2g3 h7g6 h2h3` ends inside. Both appear in [dual_probe.txt](../../tracks/phase3/a02_qq_clan/results_final/dual_probe.txt).

The [independent dual-seal audit](../../tracks/phase3/a02_qq_clan/results_final/dual_seal.json) starts at 32 doubly sealed core keys (16 + 16), generates 432 exits (216 + 216), then follows every exterior ledger continuation. **Eight keys (4 + 4) occur at depth zero and none at any positive depth.** The broad corner-occupation screen finds 260 level-one and eight level-three keys. The eight traced keys already belong to the census. Qq has a kingside dual-seal exit, and no counterpart of A5's depth-two dual-seal chain.

## 7. Representative verified witnesses

Four-field keys below come from [replay.txt](../../tracks/phase3/a02_qq_clan/results_final/replay.txt), [promotion_smoke.txt](../../tracks/phase3/a02_qq_clan/results_final/promotion_smoke.txt), [run7_decisions.json](../../tracks/phase3/a02_qq_clan/results_final/run7_decisions.json) and the dual-seal audit. The replay files carry the move sequences. A White replay proves arrival. Exclusion of Black follows from the separate arguments and searches above.

| Witness | FEN |
|---|---|
| H4 only, White-only | `r1bqkbr1/pppppppp/8/8/7P/8/PPPPP1PP/RNBQKBRN w Qq -` |
| H4H5, White-only | `r1bqkbr1/ppppp1pp/8/7p/7P/8/PPPPP1PP/R1BQKBR1 w Qq -` |
| W1, both starters by promotion | `r1bqkb1r/ppppp1pp/8/3P4/8/7P/1PPPPPP1/R1BQKB1R b Qq -` |
| Paired after c7c5 | `r1bqkb1r/pp1pp1pp/8/2pP4/8/7P/1PPPPPP1/R1BQKB1R w Qq c6` |
| White-only effective EP | `r1bqkbr1/1ppp2p1/p6p/3Pp3/8/8/1PPPPPPP/R1B1KBR1 w Qq e6` |
| Dual seal, depth zero | `r1bqkbrN/ppppppp1/6p1/8/8/5PP1/PPPPP1P1/R1BQKBRn b Qq -` |
| Nonchecking X10a | `r1b1kbN1/ppppp1pr/5p1p/8/8/7n/PPPPPPPP/R1B1KBnR w Qq -` |
| X6d | `r1b1kbrn/pppppNp1/5pp1/8/8/1P3P2/1PPPP1PP/R1B1KB1R w Qq -` |
| L3, depth two, c8xh3 | `r3kbN1/ppp1p1pr/2p2p1p/8/8/6nb/PPPPPPP1/R1B1KBRn w Qq -` |
| L3, depth three | `r1b1kbrN/1pppppp1/p5NB/8/8/2P4P/PPP1PPPR/R2QKBn1 w Qq -` |
| X10b, depth three | `r1b1kb2/pppppNpp/8/5p2/2P5/1N3P2/1PPPP1PP/R1BQKBR1 w Qq -` |
| Effective pair, White-only empty raw field | `r1b1kb1N/1ppppNpr/5p1p/p7/3P4/P6P/1PPPP1P1/R1B1KB1R w Qq -` |

For the W1 witness, after stripping the two h-rights, the White-start suffix is

```text
g1f3 f7f5 h1g1 f5f4 h2h3 b8c6 f3h2 c6d4 b1c3 d4b3
g1h1 g8h6 h1g1 h6f5 c3e4 f5d6 e4g3 d6c4 g1h1 f4g3
h1g1 g3h2 a2b3 h2h1n b3c4 h1g3 g1h1 g3e4 h1g1 e4f6
g1h1 f6d5 c4d5
```

For Black starting, use the reflected stripping prefix, insert `f7f6` before this suffix and replace `f7f5` by `f6f5`. Both games end at precisely the same key. Appending `c7c5` gives the paired effective-EP witness. Reflection supplies the h8=N counterpart.

## 8. Provenance and Gates 1–4

**Run 7.** The two-thread C++20/OpenMP boundary completed 6,596 of 6,596 frames, 8,811,410,452 exits and 26,922 distinct exterior roots, with zero incomplete groups in 401.851 seconds of scanning. The 8,799,143,267 figure is the tail after group 3,849. Sixteen later closure queries remained open. They were never counted as verdicts from a timeout.

**Run 9.** [The restart](../../tracks/phase3/a02_qq_clan/restart.hpp) validated the complete boundary and the exact 16 stopped child keys, rebuilt the core, checked every imported root edge and reconstructed the missing raw corrections. It reran the full recursive queue and dual-seal audit. [Progress](../../tracks/phase3/a02_qq_clan/results_final/progress.txt) records 638,695 closure search calls and 31,036,244 expanded nodes. Both final hard files are empty and [closure_incomplete.tsv](../../tracks/phase3/a02_qq_clan/results_final/closure_incomplete.tsv) has only its header. The [timing JSON](../../tracks/phase3/a02_qq_clan/results_final/timing.json) gives 327.691 seconds for the restarted C++ audit, including 138.489 seconds for closure and seal checks. The 46.8545-second restart stage reconstructed raw corrections. The full exit scan ran in Run 7. Unavailable scan metrics remain null.

**Final verification.** The [environment](../../tracks/phase3/a02_qq_clan/results_final/environment.txt) records GCC 13.3.0, Python 3.12.3 and python-chess 2.1.0. The compiler log is empty. All **449** regressions passed (23 + 99 + 24 + 123 + 97 + 67 + 16). The verifier checked 132 replay records, the promotion paths, all exterior predecessor edges, raw corrections and dual-seal reconstruction. The final standalone verifier returned exit 0 as reported by the supervisor and emitted [python.txt](../../tracks/phase3/a02_qq_clan/results_final/python.txt) and the final summary. The earlier wrapper's [timing.txt](../../tracks/phase3/a02_qq_clan/results_final/timing.txt) still reads `INCOMPLETE`. Its environment manifest predates the final Python negative-control fix. No successful single-wrapper elapsed time or post-fix verifier hash is claimed.

| Gate | Finding and scope |
|---|---|
| 1 · Smuggled premises | Rights projection and forward closure prove the graph-wide upper bound without P2-03, sampling or corridor assumptions. The reverse inclusion uses the separate 16-pawn history invariant, the 15-pawn promotion analysis and exhaustive exterior exclusions. |
| 2 · Claim-to-code lock | `space.hpp` supplies the phase traversal and promotion exceptions. `audit.cpp` and `restart.hpp` supply boundary, closure and raw ledgers. `retro.hpp`, `doors.hpp`, `knight.hpp` and `cover.hpp` supply exclusions and positive paths. `verify.py` reconciles the per-turn partition to the JSON, including imported core-group equivalence and every regression verdict against the ledger. |
| 3 · Adversarial checks | Parent drops, pinned EP, both underpromotions, blocked waiting moves, double seals, ghosts and the 16 bishop captures were tested. Only the deliberately impossible `double` row in [negative.txt](../../tracks/phase3/a02_qq_clan/results_final/negative.txt) may carry the sole status `STATUS_IMPOSSIBLE_CHECK` with two checking knights. It still undergoes reverse exclusion and never enters the census. |
| 4 · Forced versus conditional | The parity and quotient arguments are mathematical. The exact integers are an internal exhaustive computational result, conditional on faithful implementation of the stated graph and sound search tests. Python independently checks representative exclusions and all ledger links. It does not repeat the entire multi-billion-edge search. A7 independently corroborates the corrected common subtotal. No global chess parity, clock-aware result or exact size of the paired intersection follows. |

The [track directory](../../tracks/phase3/a02_qq_clan/) contains the full default runner `run_on_runpod.sh` and the checkpoint runner `run_closure_runpod.sh`. The latter requires the archived Run 7 files. The final evidence is under [results_final](../../tracks/phase3/a02_qq_clan/results_final/). The deliverable for consolidation is **698,438,642 effective-EP vampires, 3,943,425,956 raw-FEN vampires and reachable parity zero in Qq**.
