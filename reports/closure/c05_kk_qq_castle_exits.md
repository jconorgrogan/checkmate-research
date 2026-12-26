# C5 · Kk and Qq castling exits

**Closed.** All 1,030,310,351 legal Kk exits and all 20 legal Qq exits have both starters at the exact one-right destination. There are zero one-bit survivors and zero open events. The census unit is a legal edge from a White-only source. Counts exclude the reflected Black-only copy.

| Source | WTM | BTM | States | White castles | Black castles | Paired |
|---|---:|---:|---:|---:|---:|---:|
| Kk V4 | 1,557,713,536 | 1,557,709,040 | 3,115,422,576 | 513,762,516 | 513,761,416 | 1,027,523,932 |
| Kk H4_H5 increment | 2,336,336 | 2,336,304 | 4,672,640 | 952,388 | 952,372 | 1,904,760 |
| Kk core | 1,560,049,872 | 1,560,045,344 | 3,120,095,216 | 514,714,904 | 514,713,788 | 1,029,428,692 |
| Kk leaks.bin.gz | 1,680,747 | 1,680,367 | 3,361,114 | 440,913 | 440,746 | 881,659 |
| Kk close_open_leaks.tsv | 60 | 56 | 116 | 0 | 0 | 0 |
| **Kk total** | **1,561,730,679** | **1,561,725,767** | **3,123,456,446** | **515,155,817** | **515,154,534** | **1,030,310,351** |
| Qq core | 349,204,006 | 349,202,894 | 698,406,900 | 0 | 0 | 0 |
| Qq exterior.txt | 15,840 | 15,902 | 31,742 | 10 | 10 | 20 |
| **Qq total** | **349,219,846** | **349,218,796** | **698,438,642** | **10** | **10** | **20** |

| Move | Remaining mask | Destination | Paired | Open |
|---|---:|---|---:|---:|
| e1g1 | 4 | P_k | 515,155,817 | 0 |
| e8g8 | 1 | P_K | 515,154,534 | 0 |
| e1c1 | 8 | P_q | 10 | 0 |
| e8c8 | 2 | P_Q | 10 | 0 |

## Scope and proof rule

W and B are legal histories from the standard array with all four rights, starting with White and Black respectively. The graph ignores clocks and repetition stopping rules. Keys use placement, turn, exact mask and a strictly legal EP field. U is W minus B within the given mask. P is their intersection. Rank reflection (square XOR 56), colour exchange, turn exchange and reflected rights and EP commute with legal moves. This exchanges starters and exchanges the two one-sided differences. Keeping the turn unchanged would invalidate the argument.

The source universe is the requested A1 and A2 census. C5 rebuilds A1 core membership, checks A2 group coverage and reads the supplied exterior ledgers. It takes the source classifications in those ledgers and A2's visited counts and paired subtractions as inputs. It does not redo their entire negative reachability searches. Every post-castle inclusion has a positive construction independent of any S1/S2 claim or assumed pairing of a lower mask.

The projection prefixes in the examples move the b-knights out, cycle the a-rooks and restore the knights for Kk, or use the g-knights and h-rooks for Qq. Eight legal alternating plies restore the initial placement and starter with precisely the two intended bits. Any history ending at the two-bit mask kept both kings and both protected rooks fixed. Erasing the opposite-wing bits throughout leaves every move of such a history legal. Prefixing gives the converse construction. Every generated full game begins at all four rights.

A castle fixes the mover's king and rook destinations and empties EP. Both complete histories have the same state there. Every further legal suffix can be appended to both, including another castle, checkmate or stalemate. Thus there is no surviving one-starter continuation to trace.

## A1 core and the S3 event count

The S3 frame constructor takes 48 one-colour pawn configurations. For Kk removing the a-to-c4 options leaves 44. Both c-bishops stay, queens and f-bishops vary independently, and knight counts are forced by opposing pawn captures. A b3 or b6 seal requires a knight of either colour on the corresponding a-corner and the mobile rook on the neighbouring b-square. The extra flag is the union of f-to-h4 and its h5 reflection. The fixed inner pawns are b,c,d,e,g. All 16 pawns survive. There is no meeting stratum in this A1 core. A1's final_total.tsv equals the two reconstructed core rows plus the two exterior rows above, including both turn splits.

The C++20 implementation adapts S3 frames, sweep, post and short join search with 14 standard threads and the local t20 clean-room engine. It builds only the required 44 × 44 × 16 = 30,976 core signatures. Saturation starts from both reduced arrays, alternates legal quiet rook and knight steps and tests irreversible entrances from earlier layers. The parity ceiling is never used as a reach seed. The original S3 log labels both starter rows 9 and 6 even for symmetric masks because Counts::dump hardcodes the mixed-clan labels. The numerical V4 and patch lines match A1 for each normalized starter.

A forward scan during saturation counts every reached White-start cell with empty f and g squares and no attack on e, f or g on the mover's back rank. Only knights can attack this corridor. Opposing pawns are too far away, the fixed home sliders have no such line and mobile rooks are on the a-wing. The independent destination-direction scan orients the castler as White. The f1 bishop must be gone, leaving 15,488 frames. Post axes reserve f1 and g1, and the inverse requires vacant e1 and h1. The same knight test, seal and exact reached pre-cell then recover precisely the legal sources. Black-start bits in this orientation correspond to actual White-start e8g8 events after reflection. Both scans agree by move. S3 postPass covers every A1 core family capable of castling, including the H increment. Excluded frames have the moving side's f-bishop in the way.

| Core classification | e1g1 | e8g8 | Total |
|---|---:|---:|---:|
| Direct post table | 514,684,212 | 514,682,972 | 1,029,367,184 |
| V4 residual | 26,840 | 26,948 | 53,788 |
| H residual | 3,852 | 3,868 | 7,720 |
| Residual subtotal | 30,692 | 30,816 | 61,508 |
| Residual plus ledger | 471,605 | 471,562 | 943,167 |

S3 castles.cpp enqueues the 61,508 residuals before readLedger() and prints events.size() afterward. Its 943,167 already includes them. The ledger adds 881,659. S3 castles.tsv contains the short run's Qq open rows only. The Kk reconciliation uses the final post and ledger lines in castles_castles.log.

## Constructive proof for the large table

For each of eight choices of the remaining home queens and black f-bishop, take all pawns home, mobile rooks on a1/a8, knights on b1,f3,b8,g8, White king g1, rook f1 and Black king e8, rook h8. Both turns give 16 seeds. roots.py searches back for the actual initial-array paths to the pre-castle setups, restoring captured home officers on knight unmoves. Legal forward replay decides acceptance. A knight wait g8–h6 and its return interleave with castling and, as needed, Kh1, Re1, Rg1, Rf1, Kg1. The 32 literal seed games are in out/kgames.tsv. The seed bit is 1 for White-first and 2 for Black-first.

From either pair of equal endpoints one legal move transports both histories. The normalized post table uses unchecking positions, mask k and no EP. Edges are alternating quiet single-square a-wing rook moves, knight jumps or one-rank pawn moves including captures of knights. A successful pawn entrance comes from a smaller layer. Within a frame the first transmitting predecessor is reproducible from post.hpp. Absence in this table carries no negative inference.

certify.cpp regenerated the parent forest for all 15,488 frames and compared the full sorted missing-key lists to out/post.bin. It checked both literal seed games per root with the C++ engine, pawn edges by legal generation and exact key comparison, and quiet edges by separate square geometry, turn, occupancy and king-safety tests. Each quiet edge changes one unit. The other axis stays fixed and each endpoint is collision-free. Both fixed kings are safe from stationary men, every possible mobile rook misses the opposite king even on empty rays and knight checks are recomputed from file and rank differences. No quiet move changes rights or creates EP. The parent walk rejects cycles and unproved origins. It verified 16 roots, 15,847,470 pawn arrivals and 3,307,766,382 quiet arrivals, totaling 3,323,613,868 positive nodes. The 5,644,692 table gaps include non-events. Only 61,508 legal core exits require a different construction.

This is a compressed dual-game certificate. It shares prefixes among endpoints. To recover a particular direct pair, witness.py invokes trace.cpp to regenerate the transmitting parents for that target down to its seed. The same move list follows each seed game. For a Black castle reflect every move and exchange the two starter labels.

## Residual and exterior constructions

For each normalized target, reverse candidate pawn moves, knight moves, captures and slider moves until hitting a certified post node. repair.cpp also searches king and rook waits with a priority queue. repair5.cpp gives greater weight to shorter lines. Each trial is positive-only. Every accepted suffix was replayed legally and compared with the exact target. Search limits never establish an exclusion.

| Pass | Input | New pairs | Remaining |
|---|---:|---:|---:|
| Short join | 943,167 | 838,178 | 104,989 |
| Repair 120 | 104,989 | 88,867 | 16,122 |
| Repair 3,000 | 16,122 | 13,048 | 3,074 |
| Repair 30,000 | 3,074 | 2,806 | 268 |
| Shorter lines 4,000 | 268 | 268 | 0 |

out/joins{,2,3,4,5}.tsv gives group, actual source, normalized intermediate position and UCI suffix. out/stems.tsv gives intermediate position, seed and UCI path from that seed. The 608,029 distinct intermediate keys were all expanded and all were used. The earlier miss files are intermediate queues. out/miss5.tsv is empty.

## A2 fixed-piece audit

A2 audit.cpp writes each group's fixed placement before adding variable h-wing rook and knight coordinates. verify.py reads all 6,596 rows, checks both c-bishops and Qq, tests both turns, checks the 16- or 15-pawn split and reconciles the counts to census.txt. The bishop on c1 or c8 occupies the king's destination in every completion. Neither EP nor any assignment to a variable coordinate can remove it on the castling move.

| Family | Groups | Phase-zero WTM | Phase-zero BTM | Paired removed W/B | U total | Castles |
|---|---:|---:|---:|---:|---:|---:|
| I / V4 | 4,900 | 348,649,022 | 348,647,918 | 0 / 0 | 697,296,940 | 0 |
| H4 | 560 | 264,644 | 289,020 | 0 / 0 | 553,664 | 0 |
| H5 | 560 | 289,020 | 264,636 | 0 / 0 | 553,656 | 0 |
| H4H5 | 64 | 200 | 200 | 0 / 0 | 400 | 0 |
| W1 | 128 | 400 | 400 | 240 / 240 | 320 | 0 |
| W2 | 128 | 400 | 400 | 0 / 0 | 800 | 0 |
| B1 | 128 | 400 | 400 | 0 / 0 | 800 | 0 |
| B2 | 128 | 400 | 400 | 240 / 240 | 320 | 0 |

The 15-pawn meetings contribute 3,200 phase-zero entries. A missing pawn may have promoted, including the h-corner knight route. A2's 1,920 alternate entries across phases correspond to 960 paired removals on the counted phase, leaving 2,240. The obstruction holds even before subtraction. Thus 697,296,940 + 1,107,720 + 2,240 = 698,406,900. Released-bishop boundaries outside these groups are covered by the complete exterior scan.

All 20 legal sources are L3 depth 3. In White-castler orientation the original line ends d2c3 h7h6 c1h6, an opposing pawn step, then e1c1. In the second history keep Rh1, h2 and an opposing knight on h3 until later. Play d2c3 h7h6 c1d2 h3g1 d2h6 g1h3 e1c1 h3g1 h2h3, the same opposing pawn step, and h1h2. This delays trapping the knight until the tempo change has been made. The Black castles use the reflected construction with starters exchanged. out/qgames.tsv contains all 20 source and target keys followed by complete W and B games.

## Independent checks and gates

* **Gate 1 passed.** Both initial turns and both projection prefixes replay. Directions, masks, fixed-piece blockers and promotion-sensitive strata are explicit. All target paths start at the full initial array. No S1/S2 result or mobility conjecture is used.
* **Gate 2 passed.** Core totals precede exterior addition and A2's phase subtraction is explicit. The forward and inverse Kk counts agree. The independent Python scan decodes the three type planes and White occupancy with e1 encoding turn, checks the class tag and empty EP, and generates castles for all binary records. It matches every legal binary source by full FEN4 and class. It also reads all continuation and A2 rows. A2 has 560 active EP rows on each turn, with zero castles. All 20 legal A2 keys match S3's open list.
* **Gate 3 passed.** python-chess 2.0.0 played 123,016 Kk residual games and 1,763,318 Kk exterior games with explicit initial turn, legal moves, intermediate equality and final placement, turn, exact right and empty EP. That is 1,886,334 games and 111,709,911 plies. Qq adds 40 games and 1,788 plies. Total event replay is 1,886,374 games, 111,711,699 plies, zero failures. Separately all 32 Kk seed games and their 32 reflections replayed. Adversarial controls cover missing rook, wrong right or turn, double check, occupied lanes, attacked transit and destination, attacked b1, pinned versus effective EP, promotion and colour reflection.
* **Gate 4 passed within the supplied census.** All rows are assigned and all final searches closed. The direct Kk table was checked as a compressed forest in C++, with Python seed verification and an extraction example. The full-game Python totals cover every residual and ledger event, excluding the billion direct joins. The C++ checker shares the frame generator with the solver. The separate geometry, forest and Python tests mitigate implementation risk without claiming a second end-to-end census.

## Reproduction and artifacts

Work in `/Users/computer/checkmate-work/tracks/closure/c05_kk_qq_castle_exits`. Run `bash reproduce.sh` to rebuild with C++20, standard threads and the specified local Python. CXX and PYTHON can override the defaults. The binary cache is local to the build and is regenerated. Worker ordering may change row order. The run used local Apple clang and the supplied virtual environment. Linux was not tested.

For an individual census source run the following from that directory.

```sh
/Users/computer/checkmate-work/.venv/bin/python3 witness.py 'rnbqkbnr/pppppppp/8/8/3N4/8/PPPPPPPP/RNBQK2R w Kk -'
```

out/closure.json is the summary. out/log through out/log5, out/certify.log and out/trace.log record the C++ stages. out/audit.json, out/replay.json and out/gates.log record independent checks. out/manifest.sha256 covers the selected inputs, code, results and report. Use `LC_ALL=C shasum -a 256 -c out/manifest.sha256` in the work directory.

## Ledger detail

Depth is the suffix dN. WTM and BTM count source rows. Every legal event in the last two columns is paired in the indicated one-bit clan. Every row has zero survivors and zero open events.

### Kk binary and continuation

| Group | WTM | BTM | e1g1 | e8g8 |
| --- | ---: | ---: | ---: | ---: |
| L1.d0 | 4,736 | 4,736 | 1,848 | 1,848 |
| L3.d0 | 232 | 232 | 116 | 116 |
| L3.d1 | 836 | 836 | 228 | 228 |
| L3.d2 | 56 | 56 | 28 | 28 |
| Mech-E.d0 | 152,816 | 152,848 | 57,800 | 57,808 |
| Mech-E.d1 | 154,756 | 154,756 | 70,846 | 70,846 |
| Mech-E.d2 | 22,256 | 22,264 | 3,888 | 3,888 |
| Mech-E.d3 | 8,768 | 8,768 | 4,192 | 4,192 |
| Mech-E.d4 | 512 | 512 | 64 | 64 |
| Mech-E.d5 | 512 | 512 | 256 | 256 |
| X10a+.d0 | 2,560 | 2,560 | 0 | 0 |
| X10a+.d1 | 1,760 | 1,760 | 700 | 700 |
| X10b.d0 | 816 | 816 | 408 | 408 |
| X10b.d1 | 3,468 | 3,468 | 1,734 | 1,734 |
| X10c.d0 | 1,552 | 1,600 | 0 | 0 |
| X3a-dead.d0 | 99,760 | 99,316 | 37,357 | 37,182 |
| X3c-dead.d0 | 554,120 | 554,136 | 209,528 | 209,528 |
| X3c-dead.d1 | 555,471 | 555,435 | 35,348 | 35,348 |
| X3c-dead.d2 | 80,564 | 80,560 | 14,076 | 14,076 |
| X3c-dead.d3 | 31,984 | 31,984 | 2,096 | 2,096 |
| X3c-dead.d4 | 1,696 | 1,696 | 152 | 152 |
| X3c-dead.d5 | 1,196 | 1,196 | 128 | 128 |
| X6a.d0 | 320 | 320 | 120 | 120 |
| continuation | 60 | 56 | 0 | 0 |

### Qq exterior

| Group | WTM | BTM | e1c1 | e8c8 |
| --- | ---: | ---: | ---: | ---: |
| L1.d0 | 1,316 | 1,332 | 0 | 0 |
| L2.d0 | 12 | 12 | 0 | 0 |
| L2.d1 | 46 | 46 | 0 | 0 |
| L2.d2 | 4 | 4 | 0 | 0 |
| L3.d0 | 152 | 152 | 0 | 0 |
| L3.d1 | 552 | 552 | 0 | 0 |
| L3.d2 | 16 | 16 | 0 | 0 |
| L3.d3 | 20 | 20 | 10 | 10 |
| V7_EP.d0 | 560 | 560 | 0 | 0 |
| unexpected_X10a.d0 | 8 | 8 | 0 | 0 |
| unexpected_X10a.d1 | 20 | 20 | 0 | 0 |
| unexpected_X10a_check.d0 | 616 | 616 | 0 | 0 |
| unexpected_X10a_check.d1 | 154 | 154 | 0 | 0 |
| unexpected_X10b.d0 | 228 | 228 | 0 | 0 |
| unexpected_X10b.d1 | 798 | 798 | 0 | 0 |
| unexpected_X10b.d2 | 304 | 304 | 0 | 0 |
| unexpected_X10b.d3 | 266 | 266 | 0 | 0 |
| unexpected_X10c.d0 | 320 | 328 | 0 | 0 |
| unexpected_X3a_dead.d0 | 9,666 | 9,692 | 0 | 0 |
| unexpected_X3c_dead.d0 | 260 | 264 | 0 | 0 |
| unexpected_X3c_dead.d1 | 92 | 92 | 0 | 0 |
| unexpected_X6a.d0 | 112 | 112 | 0 | 0 |
| unexpected_X6a.d1 | 138 | 138 | 0 | 0 |
| unexpected_X6d.d0 | 180 | 188 | 0 | 0 |

## Literal witness examples

Each block gives source, castle, target and both initial-array histories in UCI. Only the starter changes on the initial array. Either history may reach the target by another legal order.

### Kk table

```text
rnbqkbnr/pppppppp/8/8/3N4/8/PPPPPPPP/RNBQK2R w Kk -
e1g1
rnbqkbnr/pppppppp/8/8/3N4/8/PPPPPPPP/RNBQ1RK1 b k -
W  b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 b1a3 g8f6 a3b1 f6g4 b1a3 g4e3 a3b1 e3f1 b1a3 f1g3 a3b1 g3e4 b1a3 e4f6 a3b1 f6g8 g1f3 g8h6 e1g1 h6g8 f3d4
B  b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 b1a3 f6g4 a3b1 g4e3 b1a3 e3f1 a3b1 f1g3 b1a3 g3e4 a3b1 e4f6 g1f3 f6g8 e1g1 g8h6 g1h1 h6g8 f1e1 g8h6 e1g1 h6g8 g1f1 g8h6 h1g1 h6g8 f3d4
```

### Kk residual

```text
Nrbqkb1r/pppppppp/1n6/8/8/1n6/PPPPPPPP/NRBQK2R w Kk -
e1g1
Nrbqkb1r/pppppppp/1n6/8/8/1n6/PPPPPPPP/NRBQ1RK1 b k -
W  b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 b1a3 g8f6 a3b1 f6g4 b1a3 g4e3 a3b1 e3f1 b1a3 f1g3 a3b1 g3e4 b1a3 e4f6 a3b1 f6g8 g1f3 g8h6 e1g1 h6g8 b1c3 g8h6 c3d5 b8a6 f3d4 h6f5 d4b3 a6c5 a1b1 a8b8 d5b6 c5a4 b6a8 a4b6 b3a1 f5d4 f1e1 d4b3 e1f1
B  b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 b1a3 f6g4 a3b1 g4e3 b1a3 e3f1 a3b1 f1g3 b1a3 g3e4 a3b1 e4f6 g1f3 f6g8 e1g1 g8h6 g1h1 h6g8 f1e1 g8h6 e1g1 h6g8 g1f1 g8h6 h1g1 h6g8 b1c3 g8h6 c3d5 b8a6 f3d4 h6f5 d4b3 a6c5 a1b1 a8b8 d5b6 c5a4 b6a8 a4b6 b3a1 f5d4 f1e1 d4b3 e1f1
```

### Kk exterior

```text
r1bqk2r/ppppp1pp/4n3/3p4/8/2P5/PP1PPPPP/RnB1KB1R b Kk -
e8g8
r1bq1rk1/ppppp1pp/4n3/3p4/8/2P5/PP1PPPPP/RnB1KB1R w K -
W  b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 f3g5 f6d5 g5e6 d5c3 e6f8 c3d1 f8g6 d1c3 g6e5 c3d5 e5f3 d5f6 f3g1 e8g8 g1h3 f6e8 b1a3 e8d6 h3f4 b8a6 a3c4 a6c5 a1b1 a8b8 b1a1 d6b5 f4e6 f7e6 c4b6 b5a3 b6d5 e6d5 a1b1 c5e6 b1a1 a3b1 c2c3 b8a8
B  b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 b8a6 g1f3 a6b8 f3g5 g8f6 g5e6 f6d5 e6f8 d5c3 f8g6 c3d1 g6e5 d1c3 e5f3 c3d5 f3g1 d5f6 g1h3 e8g8 h3g1 g8h8 g1h3 f8e8 h3g1 e8g8 g1h3 g8f8 h3g1 h8g8 g1h3 f6e8 b1a3 e8d6 h3f4 b8a6 a3c4 a6c5 a1b1 a8b8 b1a1 d6b5 f4e6 f7e6 c4b6 b5a3 b6d5 e6d5 a1b1 c5e6 b1a1 a3b1 c2c3 b8a8
```

### Qq exterior

```text
r1b1kbrN/ppppp1p1/5pNB/8/8/P1P2P1P/1PP1P1PR/R3KBn1 w Qq -
e1c1
r1b1kbrN/ppppp1p1/5pNB/8/8/P1P2P1P/1PP1P1PR/2KR1Bn1 b q -
W  g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 g1h3 b8a6 h3f4 a6b8 f4g6 b8a6 b1c3 a6b8 c3d5 g8f6 d5b4 h8g8 g6h8 b8a6 b4c6 a6c5 c6d8 c5e4 d8e6 e4g5 e6f4 g5h3 f4g6 h3g1 h2h3 f6e4 f2f3 e4f2 a2a3 f2d1 h1h2 d1c3 d2c3 h7h6 c1h6 f7f6 e1c1
B  g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8a6 g1h3 a6b8 h3f4 b8a6 f4g6 a6b8 b1c3 g8f6 c3d5 h8g8 g6h8 b8a6 d5b4 f6e4 b4c6 e4g5 c6d8 a6c5 d8e6 c5a4 e6f4 g5h3 f4g6 a4c3 f2f3 c3d1 a2a3 d1c3 d2c3 h7h6 c1d2 h3g1 d2h6 g1h3 e1c1 h3g1 h2h3 f7f6 h1h2
```
