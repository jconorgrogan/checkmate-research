# C12 · Hostile search for an unpaired board-only checkmate

**No vampire found.** I tested 45,025 distinct mating placements with turn. Every one has two legal proof games ending at the **same zero-rights mating key**. In particular, the 3,438 formerly open S02 castles all have paired landings. This settles those specific landing obligations, including all legal continuations from them. It leaves the unrestricted question open.

The sharpest failed attack was `TwoForcedN`. Only one local predecessor survived, even allowing every compatible castling mask and every effective en-passant field. The last move had to be `h2h1n`. Both starters reached that predecessor. Another attack forced the last two plies `d7d5 e5d6` en passant with simultaneous discovered checks by a bishop and queen. Neither history needed another double push.

## Object and decision rule

I used [A05 §§1–2](../phase3/a05_astra_board_only_wb_audit.md), [A04 §2](../phase3/a04_astra_psi_and_vleg_checkmate_audit.md) and [A03 §2](../phase3/a03_astra_hostile_audit_cr0_odd_parity.md). Start with the orthodox array, KQkq and no EP. W starts with White, B with Black. The latter is a comparison root. The map τ exchanges colors and turn and sends each square on rank r to the same file on rank 9−r. Rights and EP transform along the game. A B proof reflected move by move gives an ordinary White-start proof of the mirrored mate.

Check legality and mate **before** projecting to placement and side to move. A live EP defense would defeat mate. Inert raw EP expires without an effect. No castle can evade check. The search uses the legal move graph, with no clocks, repetition or automatic draw adjudication. It allows ordinary castling histories before a zero-rights finish. I make no official-game claim.

For a vampire, one starter must reach a mate and the other must be excluded for every history with the projected target. One opposite game refutes that exclusion. A search timeout, a rigid suffix or failure at a particular rights mask cannot establish it. Even a failure of this pairing would require separate analysis of the count equality.

## Search ledger

The [C12 directory](../../tracks/closure/c12_hostile_board_only_hunter/) contains the C++20/Python source, verifiers, and [SHA256SUMS](../../tracks/closure/c12_hostile_board_only_hunter/SHA256SUMS) manifest; the nine multi-megabyte full ledger TSVs below are archived by SHA-256 and omitted from Git for repository size, with 29 representative pairs printed verbatim in the appendix. Each ledger row is tab-separated, with identifier, FEN4, W UCI and B UCI. The last two fields are complete games. `S2base_` and `base_` mark the only nonmate rows. All other rows are checkmates. IDs such as `S2_203_2` refer to one-based input rows and event numbers.

| Ledger | Mate rows | Distinct within file | Scope |
|---|---:|---:|---|
| `S2pairs.tsv` | 7,284 | 4,532 | All fourth-ply mates after the 3,438 castles, plus all 3,438 landing pairs separately |
| `A4pairs.tsv` | 36,268 | 36,268 | Entire A04 Turn 4 manifests 0, 1, 9 |
| `sealpairs.tsv` | 1,384 | 1,272 | Every mate event in A05 Ra2 and seal ledgers |
| `traps.tsv` | 113 | 64 | A03 C2 and all 112 A05 exported mate rows, plus 15 nonmate checkpoints |
| `extra.tsv` | 1,381 | 950 | 1,360 continuations, 16 corner variations and five special finishes |
| `corners.tsv` | 1,905 | 858 | Four hostile corner knights, all pawns initially home |
| `wallpairs.tsv` | 2,064 | 989 | Four hostile corner knights with b/g pawns advanced, plus five size controls |
| `harsh.tsv` | 4 | 4 | Forced EP or knight promotion |
| `bonus.tsv` | 130 | 130 | O-O plus one or two plies and all 128 T37 EP or promotion endings |
| **Union** | **50,533** | **45,025** | **0 unresolved among these keys** |

There are 53,986 pairs including 3,453 nonmates. Cross-file overlaps remove 42 keys. The unit is a literal oriented board and turn. I did not double the count for reflection or divide by two. The set already contains the reflection of 866 of its keys. See `census.log`.

## 1. Castling attacks

### S02 · Early O-O defeats the late blockade

All 3,438 rows of `s02_k_pair/out/castle_open.tsv` have distinct normalized White-to-move sources with K. The two input tags 0 and 1 occur 1,718 and 1,720 times. I replayed `e1g1` from every supplied FEN, giving Black to move with no rights. I did not assume the recorded starter tags proved reachability.

**Full-width C++ search** from these landings, counting paths with multiplicity and stopping at terminal nodes. Depth excludes O-O itself.

| Depth | Nodes | Checked | Mates |
|---:|---:|---:|---:|
| 0 | 3,438 | 0 | 0 |
| 1 | 64,418 | 876 | 0 |
| 2 | 1,649,415 | 44,240 | 0 |
| 3 | 35,558,979 | 634,989 | 0 |
| 4 | 925,923,710 | 24,451,609 | 7,284 |

The mates came from 843 rows. `s24.tsv` supplies the original post-castle moves. Python checked all these routes from the input positions and compared their endpoints with the games. It did not repeat the full C++ tree.

I tried to strand the castled king behind knights, seals, missing queens and pawn captures. The obstruction failed earlier in the game. [bridge.cpp](../../tracks/closure/c12_hostile_board_only_hunter/bridge.cpp) searched backward from each landing to just eight paired positions. Start from the array, delete Bf1 and any required subset of Qd1 and Qd8 by round trips of enemy knights, and arrange Nf3, Kg1 and Rf1 with the other men home. Each of four placements works with either turn. The bridges use 12–29 plies. `bridge.tsv` records input line, intermediate FEN4, forward continuation and final FEN4.

The paired prefixes first delete Qkq by reversible rook/knight excursions. After the material deletions, W plays `g1f3 b8c6 e1g1 c6b8` and B plays `g8f6 g1f3 f6g8 e1g1`. These reach identical placements on opposite turns. While h1 is safe, the White sequence `g1h1 f1e1 e1g1 g1f1 h1g1` with four or six Black b8–c6 shuttle moves restores the placement and flips the turn. Only then are the blockades assembled. Row 1126, with both White knights gone and both Black knights in Black's back corners, used a king step in the reconstruction. The first restricted trial missed 30 landings. Allowing the king return and correcting the g3 pawn-origin preference resolved them.

This is a positive search with restricted moves and a 5,000-pop limit per row. The final run used 175,406 pops, maximum 221, and left no gap. No exclusion rests on the restriction. Every bridge was replayed as part of both full games. **The paired landing equals the literal post-O-O key**, including turn, mask and effective EP. Any legal suffix therefore copies by induction, without a depth limit. The proofs need not castle on the original final ply. This says nothing about opposite reachability of the pre-castle K sources or the rest of the S02 exterior.

### A03, MechE and terminal castles

I enumerated through depth four from the 15 checkpoints (`roots.tsv`, archived by SHA-256). They are A03 C3, G19 and the permanent a2 pawn, A05's eleven one-Castle-C controls and its zero-mask MechE example. Some controls already have moves after the castle. Depth here starts at the recorded checkpoint. The paths numbered 15, 356, 9,193, 248,048 and 6,824,365 by depth, with 0, 0, 0, 162 and 79 mates. All 241 paths gave 237 distinct endpoints.

* A03 C2 itself is O-O#. C3 is O-O+ with 49 fourth-ply mating continuations. Splitting the earlier black e-push supplies the opposite starter before the king walk.
* The a2 pawn attacks b1 after O-O-O. All 162 third-ply mates came from this root. In 80 the pawn promoted to a rook on a1, in 80 to a queen, and in two the bishop mated on a3. Black can split the earlier b-push. No move through the attacked b1 square is needed.
* G19 with Na3 and Nd2 and the MechE double seal produced no mates through four. At ply five I enumerated 13,290,774 more paths, yielding 1,075 G19 and 44 MechE mates, 692 keys combined. The G19 B game castles before the two knights take their final stations. The zero-mask MechE B game shuttles the h1 rook via g1 during the castled king and rook maneuver. I used the supplied positive checkpoint games and tested each new continuation.
* The exported A05 profiles include both wings, an attacked b1, an attacked h1 and two-castle mates. Across traps.tsv, 21 W games end by castling. The new `post1` and `post2` controls end with `e1g1 h4h2` and `e1g1 g7g5 d1h5`. Neither requires a quiet move after mate.

## 2. Seals, four corners and double checks

I generated both histories for every A05 three-ply mate event, including 136 Ra2/Rb8, 928 Ra2/Ra7 and 320 other seal events. `A5_32.tsv` extracts exactly the 32 distinct machine misses with middle move b3b4 or b6b5. All 352 flagged Ra2 misses are included. I checked each original continuation at its original rights and each complete pair at zero rights. The queen can leave through c2 or c7 on an odd five-move circuit, while a free rook shuttles. This works even when the middle pawn move prevents delaying the b-file seal. It uses the freedom to spend unused rights. I did not resolve exact Kk for the 32.

For A04, I adapted the A05 `a04.inc` prefix and queen maneuver using the existing FastChoreo helper, then explicitly removed unused rights. The inputs were all 10,047 Ra2, 20,290 Rb1 and 5,931 GX rows, normalized to White mating. A4pairs has 7,368 double checks and 358 GX boards with Bh3. The two named Nd6 discoveries are `A4_1_17993` and `A4_1_15257`. The locked Ra2 and Bh3 examples map to `A4_0_100` and `A4_9_216`. All 53 A05 normalized Kq misses were cross-indexed as well. These results concern their projected mates only.

**Four-corner challenge.** I stationed Black knights at a1 and h1, White knights at a8 and h8, with every rook on b or g. I searched all legal paths through five plies from two WTM zero-mask roots.

```text
NrbqkbrN/pppppppp/8/8/8/8/PPPPPPPP/nRBQKBRn w - -
NrbqkbrN/p1pppp1p/1p4p1/8/8/1P4P1/P1PPPP1P/nRBQKBRn w - -
```

The first root gave 6,191,824 depth-five paths and 1,905 mates. The second gave 13,618,213 and 2,059. Neither gave earlier mates. From the first, every found mating route starts with a c-, d- or e-pawn move. The freed bishop or queen can make an odd return during three Black knight round trips. In the second, Black can play `f8g7 b1b2 g7h6 b2b1 h6f8` to flip the turn after assembly. Opening the b- and g-files to occupy knight destinations also released the waiting pieces.

With the five explicit size controls, **340 distinct mates** in wallpairs still have all four enemy knights in the corners and all eight destination squares occupied. `Locked_32` through `Locked_28` end with `e2e3 f7f6 f1c4 f6f5 c4f7`. The knight on h8 guards f7. For successively smaller boards, enemy knights first remove Bc1, Qd1, Pa2 and Ph2 and retrace their routes. This is an occupancy test. A knight may capture an enemy blocker, and occupancy at mate cannot prove that the pieces were immobile throughout history. I found no four-corner zero-tempo obstruction.

## 3. Forced special moves

* `ep` and `seal_ep` include a discovered queen check plus a pawn check. Their reverse sets still allowed an ordinary capture from e5. In `ForcedEP` and `SinglesEP`, the king is on e6. Moving the pawn off e5 opens Qe3 and removing the pawn from d5 opens Bc4. The reverse test admits only `e5d6` EP, with four parent masks. The preceding double is compulsory. In `SinglesEP` both histories use singles for every other pawn advance. Black changes parity on the queen diagonal after e7e6 while White waits with Nb1. There is no splitting of the last double.
* In `prom`, `two_prom` and `seal_prom`, the local alternative Ng3–h1 survived. In `ForcedN` and `TwoForcedN`, Rg3 occupies that origin. The only last move is h2h1=N#. The respective incoming arc counts are two and one. In the latter, Na1 and Na8 accompany the new third Black knight. The opposite game splits g7g5 before the forced ending. The single arc is a particularly severe **local** bottleneck.
* The two `seal_` games also put a White pawn on b3 beside Na1. In one it comes from c2 and in the other from a2. I additionally paired all 43 EP mates and all 85 last-ply promotions in the 879-row [T37 verified ledger](../../tracks/t37_six_piece_kb2/witnesses_all_verified.tsv). The promotions were 78 bishops and seven knights. The B games use an earlier split push, with reversible knight waits if needed.
* A literal 16-pawn final board cannot result from either an EP capture or a promotion. Each reduces the pawn count, and no move increases it. The 31-man promotion examples retain 15 pawns. The dense forced EP examples retain 14. The separate 32-man corner tests keep all 16.

## 4. Gate 3 and evidence boundary

[gate.cpp](../../tracks/closure/c12_hostile_board_only_hunter/gate.cpp) uses C++20 with assertions and the local S02 clean chess header. It runs independently of the positive construction heuristics. For each distinct mating board it exhausts the first inverse layer over **all compatible masks**, accepting every effective parent EP option, even one declined by the last mover. It checks every emitted root move by legal forward replay and tests the resulting mate. The parent set is a conservative local superset of historical predecessors.

For each complete W and B game it then works from the zero-mask target backward to the appropriate full-rights array. It generates the whole incoming layer at each visited key, checks that the indicated parent and move occur exactly once, and follows that branch. Both roots were reached every time. There is no clock, parity, distance, beam, material-history or move-budget cutoff in this test. Only chess necessities and key equality filter arcs. **This refutes exclusion for every candidate.** It does not exhaust all alternative histories after a positive path has already disproved exclusion. No negative reachability certificate is claimed.

The inverse audit used these cases.

1. Reverse rays with current blockers, symmetric jumps and king steps. Restore no victim or any opposing nonking type at the destination as appropriate. Require an empty origin, valid king counts, no more than 16 men and eight pawns per side, and no pawn on an end rank. Reject a parent where the nonmoving king is in check. A checked mover is permitted. Safety after moving follows from the child.
2. Include both pawn advances with a clear intermediate square, diagonal captures and every N/B/R/Q unpromotion on the last rank. For EP restore a pawn on the bypassed square, require the effective field, and reconstruct the preceding double with the proper empty squares and king safety. Include every possible live EP field for an unrelated preceding double. A live child field forces its matching push.
3. Reassemble both wings of castling for either color, restore king and rook, and test the legal castle including transit safety. Enumerate every subset of geometrically possible rights and require forward mask equality at internal nodes. No mask equality is imposed at the projected root. An inert raw EP field is equivalent to absent.
4. [verify.py](../../tracks/closure/c12_hostile_board_only_hunter/verify.py) uses the specified python-chess 2.0.0. It checks legality before every push, final validity, exact effective FEN4 and mate status, including a third replay of every reflected B game from the ordinary start. Total **11,032,234 forward plies**. [inverse.py](../../tracks/closure/c12_hostile_board_only_hunter/inverse.py) independently uses stationary-checker screen intersections, plus separate EP and castle cases, and counts compatible rights subsets analytically. It matched the **total incoming arc count per mate and the set of UCI moves with EP distinguished** for every key. This is not an arc-by-arc identity comparison or a second exhaustive interior traversal.

| C++ run | Pairs | Mate keys | Projected incoming arcs | Reverse nodes with repeats | Incoming arcs with repeats |
|---|---:|---:|---:|---:|---:|
| Main | 51,788 | 43,902 | 9,986,557 | 7,219,178 | 140,605,264 |
| Special | 134 | 134 | 639 | 25,628 | 2,285,132 |
| Walls | 2,064 | 989 | 33,088 | 131,373 | 1,319,612 |
| Total | 53,986 | 45,025 | 10,020,284 | 7,376,179 | 144,210,008 |

The reverse proof paths included 96 EP captures, 24,340 castles and 648 promotions, with repeats. Of the 45,025 mates, 7,703 had a single UCI/EP label and 24 had only one incoming arc. All 24 paired. The machine ledgers are main (`frontier.tsv`, archived by SHA-256), special (`bonus/frontier.tsv`, archived by SHA-256) and walls (`wall/frontier.tsv`, archived by SHA-256). Each line gives a first identifier, FEN4, local arc count and move labels.

## Reproduction and limits

From the [working directory](../../tracks/closure/c12_hostile_board_only_hunter/), `LC_ALL=C bash run.sh` rebuilds and replaces the generated tables. The script collects the commands used in the separate runs. It uses clang++ -std=c++20 -O3, the repository venv, local inputs and no network or external compute. The [checksum manifest](../../tracks/closure/c12_hostile_board_only_hunter/SHA256SUMS) covers the nine proof ledgers and three reverse ledgers. Check with `LC_ALL=C shasum -a 256 -c SHA256SUMS` before regenerating. Detailed logs are in the same directory and its bonus and wall subdirectories.

The exhaustive scopes here are the supplied manifests, the stated finite forward trees and the incoming layers at visited nodes. The search does not enumerate all possible corner geometries, castle preparations, EP histories, promotions or checkmates. A05's broad coverage assumptions were unnecessary for the literal games. Nothing here resolves the exact-rights residuals, the full S02 exterior, or universal board-only pairing.

## Appendix · Selected complete dual-starter games

Each heading is the ledger ID. The first line is FEN4, followed by the two start orders. The B game is in the same coordinates as the W game. Reflect every rank in the B moves to play the mirrored board from the standard White start. The `S2base_1126` exhibit is a nonmate landing. All other exhibits are mates.

#### `SinglesEP`

```text
r1bq1b1r/1pp2pp1/1NnPkn2/2P5/2Bp2P1/p3Q2p/PP3P1P/R1B1K1NR b - -
W b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8 g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8 d2d3 e7e6 d3d4 e6e5 e2e3 e5d4 e3e4 g8f6 e4e5 b8c6 d1e2 e8e7 b1c3 e7e6 c3a4 a7a6 a4b6 a6a5 c2c3 a5a4 c3c4 a4a3 c4c5 h7h6 g2g3 h6h5 g3g4 h5h4 e2e3 h4h3 f1c4 d7d5 e5d6
B b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 g8f6 g1f3 f6g8 h1g1 g8f6 g1h1 f6g8 f3g1 e7e6 b1c3 d8e7 c3b1 e7f6 b1c3 f6g5 c3b1 g5e7 d2d3 e7d8 d3d4 e6e5 e2e3 e5d4 e3e4 g8f6 e4e5 b8c6 d1e2 e8e7 b1c3 e7e6 c3a4 a7a6 a4b6 a6a5 c2c3 a5a4 c3c4 a4a3 c4c5 h7h6 g2g3 h6h5 g3g4 h5h4 e2e3 h4h3 f1c4 d7d5 e5d6
```

#### `ForcedEP`

```text
r1bq1b1r/1pp2pp1/1NnPkn1p/2P5/2Bp2P1/p3Q3/PP3P1P/R1B1K1NR b - -
W b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8 g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8 d2d4 e7e5 e2e4 e5d4 e4e5 g8f6 d1e2 e8e7 b1c3 e7e6 c3a4 b8c6 a4b6 a7a6 c2c4 a6a5 c4c5 a5a4 g2g4 a4a3 e2e3 h7h6 f1c4 d7d5 e5d6
B b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 g8f6 g1f3 f6g8 h1g1 g8f6 g1h1 f6g8 f3g1 e7e6 d2d4 e6e5 e2e4 e5d4 e4e5 g8f6 d1e2 e8e7 b1c3 e7e6 c3a4 b8c6 a4b6 a7a6 c2c4 a6a5 c4c5 a5a4 g2g4 a4a3 e2e3 h7h6 f1c4 d7d5 e5d6
```

#### `TwoForcedN`

```text
Nrbqkb2/pppppp1p/8/P4n1P/8/5Pr1/1PPPPKP1/nRB1QBNn w - -
W b1c3 b8c6 a1b1 a8b8 c3a4 c6a5 a4b6 a5b3 b6a8 b3a1 h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 g8h6 d1e1 h6f5 a2a3 h8g8 a3a4 g8g3 a4a5 h2h1n
B b8c6 b1c3 a8b8 a1b1 c6a5 c3a4 a5b3 a4b6 b3a1 b6a8 g7g6 h2h4 g6g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 g8h6 d1e1 h6f5 a2a3 h8g8 a3a4 g8g3 a4a5 h2h1n
```

#### `ForcedN`

```text
rnbqkb2/pppppp1p/8/P4n1P/8/5Pr1/1PPPPKP1/RNB1QBNn w - -
W b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 g8h6 d1e1 h6f5 a2a3 h8g8 a3a4 g8g3 a4a5 h2h1n
B b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g7g6 h2h4 g6g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 g8h6 d1e1 h6f5 a2a3 h8g8 a3a4 g8g3 a4a5 h2h1n
```

#### `seal_ep`

```text
1rbq1br1/1pp1kpp1/1N1P1N1p/2P3P1/3p4/pP6/1P2QP1P/nRB1KB1R b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 b1c3 b8c6 a1b1 a8b8 c3a4 c6a5 a4b6 a5b3 b6a8 b3a1 a8b6 g8f6 b6a4 f6e4 a4c3 e4c5 c3d5 c5b3 a2b3 h7h6 d2d4 e7e5 e2e4 e5d4 e4e5 a7a6 d5b6 e8e7 d1e2 a6a5 g1h3 a5a4 h3f4 a4a3 f4h5 h8g8 h5f6 g8h8 c2c4 h8g8 c4c5 g8h8 g2g4 h8g8 g4g5 d7d5 e5d6
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8c6 b1c3 a8b8 a1b1 c6a5 c3a4 a5b3 a4b6 b3a1 b6a8 g8f6 a8b6 f6e4 b6a4 e4c5 a4c3 c5b3 c3d5 h7h6 a2b3 e7e6 d2d4 e6e5 e2e4 e5d4 e4e5 a7a6 d5b6 e8e7 d1e2 a6a5 g1h3 a5a4 h3f4 a4a3 f4h5 h8g8 h5f6 g8h8 c2c4 h8g8 c4c5 g8h8 g2g4 h8g8 g4g5 d7d5 e5d6
```

#### `seal_prom`

```text
1rbqkb1r/ppppp2p/8/3N3P/5p2/1P3P2/PP1PPKP1/nRB1QBNn w - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 b1c3 b8c6 a1b1 a8b8 c3a4 c6a5 a4b6 a5b3 b6a8 b3a1 a8b6 g8f6 b6a4 f6e4 a4c3 e4c5 c3d5 c5b3 c2b3 f7f5 h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 f5f4 d1e1 h2h1n
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8c6 b1c3 a8b8 a1b1 c6a5 c3a4 a5b3 a4b6 b3a1 b6a8 g8f6 a8b6 f6e4 b6a4 e4c5 a4c3 c5b3 c3d5 f7f6 c2b3 f6f5 h2h4 g7g5 h4h5 g5g4 h1h2 g4g3 f2f3 g3h2 e1f2 f5f4 d1e1 h2h1n
```

#### `Locked_32`

```text
NrbqkbrN/p1pppB1p/1p4p1/5p2/8/1P2P1P1/P1PP1P1P/nRBQK1Rn b - -
W b1c3 b8c6 a1b1 a8b8 c3a4 c6a5 a4b6 a5b3 b6a8 b3a1 g1f3 g8f6 h1g1 h8g8 f3e5 f6e4 e5g6 e4g3 g6h8 g3h1 b2b3 b7b6 g2g3 g7g6 e2e3 f7f6 f1c4 f6f5 c4f7
B b8c6 b1c3 a8b8 a1b1 c6a5 c3a4 a5b3 a4b6 b3a1 b6a8 g8f6 g1f3 h8g8 h1g1 f6e4 f3e5 e4g3 e5g6 g3h1 g6h8 b7b6 b2b3 g7g6 g2g3 f8g7 b1b2 g7h6 b2b1 h6f8 e2e3 f7f6 f1c4 f6f5 c4f7
```

#### `Locked_28`

```text
NrbqkbrN/p1pppB1p/1p4p1/5p2/8/1P2P1P1/2PP1P2/nR2K1Rn b - -
W b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 b3c1 b1a3 c1b3 a3b1 b3c5 b1a3 c5a6 a3b1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5e4 a3b1 e4c3 b1a3 c3d1 a3b1 d1c3 b1a3 c3e4 a3b1 e4c5 b1a3 c5a6 a3b1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5e4 a3b1 e4c3 b1a3 c3a2 a3b1 a2c3 b1a3 c3e4 a3b1 e4c5 b1a3 c5a6 a3b1 a6b8 b1a3 g8f6 a3b1 f6g4 b1a3 g4h2 a3b1 h2g4 b1a3 g4f6 a3b1 f6g8 b1c3 b8c6 a1b1 a8b8 c3a4 c6a5 a4b6 a5b3 b6a8 b3a1 g1f3 g8f6 h1g1 h8g8 f3e5 f6e4 e5g6 e4g3 g6h8 g3h1 b2b3 b7b6 g2g3 g7g6 e2e3 f7f6 f1c4 f6f5 c4f7
B b8a6 b1a3 a6c5 a3b1 c5b3 b1a3 b3c1 a3b1 c1b3 b1a3 b3c5 a3b1 c5a6 b1a3 a6b8 a3b1 b8a6 b1a3 a6c5 a3b1 c5e4 b1a3 e4c3 a3b1 c3d1 b1a3 d1c3 a3b1 c3e4 b1a3 e4c5 a3b1 c5a6 b1a3 a6b8 a3b1 b8a6 b1a3 a6c5 a3b1 c5e4 b1a3 e4c3 a3b1 c3a2 b1a3 a2c3 a3b1 c3e4 b1a3 e4c5 a3b1 c5a6 b1a3 a6b8 a3b1 g8f6 b1a3 f6g4 a3b1 g4h2 b1a3 h2g4 a3b1 g4f6 b1a3 f6g8 a3b1 b8c6 b1c3 a8b8 a1b1 c6a5 c3a4 a5b3 a4b6 b3a1 b6a8 g8f6 g1f3 h8g8 h1g1 f6e4 f3e5 e4g3 e5g6 g3h1 g6h8 b7b6 b2b3 g7g6 g2g3 f8g7 b1b2 g7h6 b2b1 h6f8 e2e3 f7f6 f1c4 f6f5 c4f7
```

#### `C2`

```text
rnbq1bnr/2pp3p/1p3p2/1Q6/4P3/p1NBNk2/PPPP3P/R1B2RK1 b - -
W f2f4 e7e5 f4e5 f7f6 e5f6 g7f6 g2g4 e8f7 e2e4 f7g6 d1e2 g6g5 e2b5 g5g4 b1c3 a7a6 g1f3 a6a5 f3d4 a5a4 d4f5 g4f3 f1d3 a4a3 f5e3 b7b6 e1g1
B e7e6 f2f4 e6e5 f4e5 f7f6 e5f6 g7f6 g2g4 e8f7 e2e4 f7g6 d1e2 g6g5 e2b5 g5g4 b1c3 a7a6 g1f3 a6a5 f3d4 a5a4 d4f5 g4f3 f1d3 a4a3 f5e3 b7b6 e1g1
```

#### `post_93_fixture_A03_03_04_pawn_81`

```text
rnbqkbnr/2pppppp/p7/8/N7/3PB3/1PPQPPPP/r1KR1BNR w - -
W b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 d2d3 b7b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1 a7a6 c3a4 a2a1r
B b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 b7b6 d2d3 b6b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1 a7a6 c3a4 a2a1r
```

#### `deep_G19_1`

```text
r1b1kb1r/pp1ppppp/2p5/8/7N/nPq5/P2nPPPP/2KR1BNR w - -
W g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 b8c6 b1a3 a8b8 a3c4 b8a8 c4e5 f6e4 e5f3 e4c3 f3h4 c3d1 h4f3 d1e3 f3h4 e3c4 h4f3 c4a5 f3h4 a5b3 h4f3 b3c1 f3h4 c1b3 h4f3 b3a5 f3h4 a5c4 h4f3 c4d2 f3h4 c6a5 h4f3 a5c4 f3h4 c4a3 e1c1 c7c6 b2b3 d8a5 c2c3 a5c3
B b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 g8f6 g1f3 f6g8 h1g1 g8f6 g1h1 f6g8 f3g1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 b8c6 f3g1 a8b8 b1a3 b8a8 a3c4 f6e4 c4e5 e4c3 e5f3 c3d1 f3h4 d1e3 h4f3 e3c4 f3h4 c4a5 h4f3 a5b3 f3h4 b3c1 h4f3 c1b3 f3h4 b3a5 h4f3 a5c4 e1c1 c4a5 c1b1 a5c4 d1c1 c4a5 c1e1 a5c4 e1d1 c4a5 b1c1 a5c4 f3h4 c4d2 h4f3 c6a5 f3h4 a5c4 h4f3 c4a3 f3h4 c7c6 b2b3 d8a5 c2c3 a5c3
```

#### `deep_21_one_W_ME_34_MechE_G3Seal_Ba8_OO_cr_K_1076`

```text
Nrb1Q1k1/1pppp1pp/1p3p2/8/8/1P2P2P/PP1P1PP1/nRB1KB1R b - -
W b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8 g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8 b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 b1c3 b8a6 a1b1 a8b8 c3a4 a6c5 a4b6 c5b3 b6a8 b3a1 g1f3 g8f6 f3e5 f6e4 e5c6 e4g5 c6d8 g5e4 d8e6 e4g5 e6f8 g5e4 f8e6 e4g5 e6c5 g5e4 c5a4 e4c5 h2h3 c5b3 a4b6 a7b6 c2b3 e8g8 e2e3 f7f6 d1h5 f8e8 h5e8
B b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 g8f6 g1f3 f6g8 h1g1 g8f6 g1h1 f6g8 f3g1 b8a6 b1c3 a6b8 g1f3 b8a6 a1b1 a8b8 c3a4 a6c5 a4b6 c5b3 b6a8 b3a1 f3g1 a1b3 g1f3 g8f6 f3e5 f6e4 e5c6 e4g5 c6d8 g5e4 d8e6 e4g5 e6f8 g5e4 f8e6 e4g5 e6c5 g5e4 c5a4 e4c5 h2h3 b3a1 a4c3 c5b3 c3a4 b3d4 a4b6 d4b3 h1g1 a7b6 c2b3 e8g8 g1h1 g8h8 h1g1 f8e8 g1h1 e8g8 h1g1 g8f8 g1h1 h8g8 e2e3 f7f6 d1h5 f8e8 h5e8
```

#### `post_C3_1`

```text
rnbq1bnr/2pp3p/1p3p2/1Q3N2/4P3/pP1B3k/P1PP1N1P/R1B2RK1 b - -
W f2f4 e7e5 f4e5 f7f6 e5f6 g7f6 g2g4 e8f7 e2e4 f7g6 d1e2 g6g5 e2b5 g5g4 b1c3 a7a6 g1f3 a6a5 f3d4 a5a4 d4f5 g4f3 f1d3 a4a3 b2b3 b7b6 e1g1 f3g4 c3d1 g4h3 d1f2
B e7e6 f2f4 e6e5 f4e5 f7f6 e5f6 g7f6 g2g4 e8f7 e2e4 f7g6 d1e2 g6g5 e2b5 g5g4 b1c3 a7a6 g1f3 a6a5 f3d4 a5a4 d4f5 g4f3 f1d3 a4a3 b2b3 b7b6 e1g1 f3g4 c3d1 g4h3 d1f2
```

#### `post1`

```text
rnb1k1nr/1ppp1ppp/3bp3/p7/3NP3/8/PPPPBPPq/RNBQ1RK1 w - -
W b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 e2e4 e7e6 f1e2 f8d6 g1f3 d8h4 f3d4 a7a5 e1g1 h4h2
B b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 b8c6 e2e3 c6b8 e3e4 e7e6 f1e2 f8d6 g1f3 d8h4 f3d4 a7a5 e1g1 h4h2
```

#### `post2`

```text
rnbqkbnr/2ppp2p/p4p2/1p4pQ/2B1P3/7N/PPPP1PPP/RNB2RK1 b - -
W b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 e2e4 f7f6 f1c4 a7a6 g1h3 b7b5 e1g1 g7g5 d1h5
B b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 b7b6 e2e4 f7f6 f1c4 a7a6 g1h3 b6b5 e1g1 g7g5 d1h5
```

#### `S2_203_2`

```text
NrbqkbNr/1pppp2p/p4p2/6pQ/8/1P2P3/1PPP1PPP/nRB2RK1 b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4g3 a3b1 g3f1 b1a3 f1g3 a3b1 g3e4 b1a3 e4f6 a3b1 f6g8 g1f3 b8c6 e1g1 c6b8 g1h1 b8c6 f1e1 c6b8 e1g1 b8c6 g1f1 c6b8 h1g1 g8f6 b1c3 f6e4 f3h4 e4c5 c3d5 c5b3 a1b1 b3a1 h4f5 b8a6 d5b6 a6c5 f5h6 a8b8 b6a8 c5b3 h6g8 a7a6 a2b3 f7f6 e2e3 g7g5 d1h5
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 g8f6 b1a3 f6e4 a3b1 e4g3 b1a3 g3f1 a3b1 f1g3 b1a3 g3e4 a3b1 e4f6 b1a3 f6g8 a3b1 g8f6 g1f3 f6g8 e1g1 g8f6 b1c3 f6e4 f3h4 e4c5 c3d5 c5b3 a1b1 b3a1 h4f5 b8a6 d5b6 a6c5 f5h6 a8b8 b6a8 c5b3 h6g8 a7a6 a2b3 f7f6 e2e3 g7g5 d1h5
```

#### `S2_201_1`

```text
1rbq1brn/1pNppkpp/p4p2/4N3/8/4P3/PPPPP1PP/R1BQ1RK1 b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4g3 a3b1 g3f1 b1a3 f1g3 a3b1 g3e4 b1a3 e4f6 a3b1 f6g8 g1f3 b8c6 e1g1 c6b8 f3g5 g8f6 g5f3 b8c6 f3g5 c6e5 g5f3 f6d5 b1c3 d5e3 c3d5 e5g6 f3e5 h8g8 d5b6 g6h8 e5g6 a8b8 b6a8 a7a6 f2e3 f7f6 a8c7 e8f7 g6e5
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 g8f6 b1a3 f6e4 a3b1 e4g3 b1a3 g3f1 a3b1 f1g3 b1a3 g3e4 a3b1 e4f6 b1a3 f6g8 a3b1 g8f6 g1f3 f6g8 e1g1 b8c6 g1h1 c6b8 f1e1 b8c6 e1g1 c6b8 g1f1 b8c6 h1g1 c6b8 f3g5 g8f6 g5f3 b8c6 f3g5 c6e5 g5f3 f6d5 b1c3 d5e3 c3d5 e5g6 f3e5 h8g8 d5b6 g6h8 e5g6 a8b8 b6a8 a7a6 f2e3 f7f6 a8c7 e8f7 g6e5
```

#### `S2base_1126`

```text
nrbqkbrn/1pppppp1/1p4p1/8/8/8/PPPPPPPP/R1BQ1RK1 b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4g3 a3b1 g3f1 b1a3 f1g3 a3b1 g3e4 b1a3 e4f6 a3b1 f6g8 g1f3 b8c6 e1g1 c6b8 f3g5 b8c6 g5f3 c6e5 f3g5 e5g6 g5f3 g8f6 f3g5 f6d5 g5f3 d5b6 b1c3 a8b8 c3d5 b6a8 f3e5 h8g8 d5b6 g6h8 e5g6 a7b6 g1h1 h7g6 h1g1
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 g8f6 b1a3 f6e4 a3b1 e4g3 b1a3 g3f1 a3b1 f1g3 b1a3 g3e4 a3b1 e4f6 b1a3 f6g8 a3b1 g8f6 g1f3 f6g8 e1g1 b8c6 g1h1 c6b8 f1e1 b8c6 e1g1 c6b8 g1f1 b8c6 h1g1 c6b8 f3g5 b8c6 g5f3 c6e5 f3g5 e5g6 g5f3 g8f6 f3g5 f6d5 g5f3 d5b6 b1c3 a8b8 c3d5 b6a8 f3e5 h8g8 d5b6 g6h8 e5g6 a7b6 g1h1 h7g6 h1g1
```

#### `Ra2_Ra7_mate_4944`

```text
N1b1kb1r/rp1ppppp/pp6/8/1P6/P7/RP1PPPPP/n1q1KB1R w - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 g1f3 b8a6 f3g1 a6c5 g1f3 c5e4 f3g1 e4c3 g1f3 c3d1 f3g1 d1c3 g1f3 c3e4 f3g1 e4c5 g1f3 c5a6 f3g1 a6b8 b1c3 g8h6 a2a3 h6g8 a1a2 b8c6 c3d5 a7a6 d5c3 a8a7 c3d5 c6a5 d5c3 a5b3 c3d5 b3a1 d5c3 g8h6 c3a4 h6g8 a4b6 g8h6 b6a8 h6g8 a8b6 g8f6 b6a8 f6e4 a8b6 e4c5 b6a8 c5b3 c2b3 h8g8 g1f3 g8h8 f3e5 h8g8 e5c4 g8h8 c4b6 c7b6 h1g1 d8c7 g1h1 c7d6 h1g1 d6e5 g1h1 e5c7 h1g1 c7d8 g1h1 d8c7 b3b4 c7c1
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8a6 g1f3 a6c5 f3g1 c5e4 g1f3 e4c3 f3g1 c3d1 g1f3 d1c3 f3g1 c3e4 g1f3 e4c5 f3g1 c5a6 g1f3 a6b8 f3g1 g8h6 b1c3 h6g8 a2a3 g8h6 a1a2 h6g8 c3d5 b8c6 d5c3 a7a6 c3d5 a8a7 d5c3 c6a5 c3d5 a5b3 d5c3 b3a1 c3a4 g8h6 a4b6 h6g8 b6a8 g8f6 a8b6 f6e4 b6a8 e4c5 a8b6 c5b3 b6a8 h8g8 c2b3 g8h8 g1f3 h8g8 f3e5 g8h8 e5c4 h8g8 c4b6 g8h8 h1g1 c7b6 g1h1 d8c7 b3b4 c7c1
```

#### `A4_1_17993`

```text
r1bqkb1r/1pppp1p1/3N1p1p/7Q/p7/1P6/PP1PPPPP/nRB1KBNR b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 b1a3 b8a6 a3b5 a6b8 b5d4 g8h6 d4f3 b8c6 g1h3 h6f5 h3g1 c6a5 g1h3 f5d4 h3g1 a5b3 a1b1 b3a1 f3e5 d4b3 c2b3 f7f6 d1c2 h7h6 e5f7 a7a6 c2g6 a6a5 g6h5 a5a4 f7d6
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8a6 b1a3 a6b8 g1f3 b8a6 f3g1 a6b4 a3b5 b4a6 g1f3 a6b8 f3g1 b8a6 b5d4 a6b8 g1f3 g8h6 f3g1 h6g4 d4f3 g4h6 g1h3 b8c6 h3g1 c6b4 g1h3 b4c6 f3g1 h6f5 g1f3 f5e3 h3g1 e3f5 g1h3 c6a5 h3g1 a5b3 g1h3 b3a5 f3g1 f5d4 g1f3 d4b3 h3g1 b3d4 g1h3 a5b3 h3g1 b3a5 a1b1 a5b3 g1h3 b3a1 h3g1 a1b3 f3e5 b3a1 g1f3 d4b3 f3g1 a8b8 c2b3 b8a8 d1c2 a8b8 c2d3 b8a8 d3e4 a8b8 e4c2 b8a8 c2d1 f7f6 d1c2 h7h6 e5f7 a7a6 c2g6 a6a5 g6h5 a5a4 f7d6
```

#### `A4_1_15257`

```text
r1bqkb1r/1pppp1p1/3N1pQp/p7/8/1P6/PP1PPPPP/nRB1KBNR b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 b1a3 b8a6 a3b5 a6b8 b5d4 g8h6 d4f3 b8c6 g1h3 h6f5 h3g1 c6a5 g1h3 f5d4 h3g1 a5b3 a1b1 b3a1 f3e5 d4b3 c2b3 h7h6 d1c2 f7f6 e5f7 a7a6 c2g6 a6a5 f7d6
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8a6 b1a3 a6b8 g1f3 b8a6 f3g1 a6b4 a3b5 b4a6 g1f3 a6b8 f3g1 b8a6 b5d4 a6b8 g1f3 g8h6 f3g1 h6g4 d4f3 g4h6 g1h3 b8c6 h3g1 c6b4 g1h3 b4c6 f3g1 h6f5 g1f3 f5e3 h3g1 e3f5 g1h3 c6a5 h3g1 a5b3 g1h3 b3a5 f3g1 f5d4 g1f3 d4b3 h3g1 b3d4 g1h3 a5b3 h3g1 b3a5 a1b1 a5b3 g1h3 b3a1 h3g1 a1b3 f3e5 b3a1 g1f3 d4b3 f3g1 a8b8 c2b3 b8a8 d1c2 a8b8 c2d3 b8a8 d3e4 a8b8 e4c2 b8a8 c2d1 h7h6 d1c2 f7f6 e5f7 a7a6 c2g6 a6a5 f7d6
```

#### `A4_0_100`

```text
r1bqkb1r/ppppp1p1/5pQp/8/8/PP3N1N/RP1PPPPP/n1B1KB1R b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 b1a3 b8a6 a3b1 a6b4 b1a3 b4a6 g1f3 a6b8 f3g1 b8a6 a3b5 a6b8 g1f3 b8a6 f3g1 a6b4 b5d4 b4a6 g1f3 a6b8 f3g1 b8a6 d4f3 a6b8 g1h3 g8h6 h3g1 h6g4 g1h3 g4h6 f3g1 b8c6 g1f3 c6b4 h3g1 b4c6 g1h3 h6f5 h3g1 f5e3 g1h3 e3f5 f3g1 c6a5 g1f3 a5b3 h3g1 b3a5 g1h3 f5d4 h3g1 d4b3 a2a3 b3d4 g1h3 a5b3 h3g1 b3a5 a1a2 a5b3 g1h3 b3a1 h3g1 a1b3 g1h3 b3a1 f3g1 d4b3 g1f3 a8b8 c2b3 b8a8 d1c2 a8b8 c2d3 b8a8 d3e4 a8b8 e4c2 b8a8 c2d1 h7h6 d1c2 f7f6 c2g6
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8a6 b1a3 a6b8 a3b5 b8a6 b5d4 a6b8 d4f3 g8h6 g1h3 b8c6 h3g1 h6f5 g1h3 c6a5 h3g1 f5d4 a2a3 a5b3 a1a2 b3a1 g1h3 d4b3 c2b3 h7h6 d1c2 f7f6 c2g6
```

#### `A4_9_216`

```text
r1bqkb1r/1pppp1p1/p5Qp/8/8/NP3P1B/PPNPPP1P/nRB1K2R b - -
W b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 b1a3 g8h6 a3b1 b8c6 g1f3 h6f5 f3e5 c6a5 e5c4 f5d4 b1a3 a5b3 a1b1 b3a1 c4e3 d4b3 c2b3 f7f6 d1c2 f6f5 c2d3 f5f4 e3c2 f4f3 g2f3 a7a6 f1h3 h7h6 d3g6
B b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8a6 b1a3 a6b8 g1f3 g8h6 f3g1 h6g4 a3b1 g4h6 b1a3 b8c6 a3b1 c6b4 g1f3 b4c6 b1a3 h6f5 a3b1 f5e3 f3e5 e3f5 b1a3 c6a5 a3b1 a5b3 e5c4 b3a5 b1a3 f5d4 a3b1 d4b3 b1a3 b3d4 a3b1 a5b3 b1a3 b3a5 a1b1 a5b3 a3b5 b3a1 b5a3 a1b3 c4e3 b3a1 a3c4 d4b3 c4a3 a8b8 c2b3 b8a8 d1c2 a8b8 c2d3 b8a8 d3e4 a8b8 e4c2 b8a8 c2d1 f7f6 d1c2 f6f5 c2d3 f5f4 e3c2 f4f3 g2f3 a7a6 f1h3 h7h6 d3g6
```

#### `22_fixture_W_CAS_01_OO_mate_29p`

```text
4rkr1/ppppp1pp/nN6/n7/8/6PB/PPPPP2P/R1BQ1RK1 b - -
W f2f4 f7f5 g1f3 g8f6 f3d4 f6d5 d4f5 d5f4 f5d4 f4d5 d4e6 b8c6 e6d8 c6a5 d8e6 d5b4 e6f8 e8f8 b1c3 b4a6 c3a4 a5c6 a4b6 c6a5 b6c8 a6b4 c8b6 a8e8 g2g3 b4a6 f1h3 h8g8 e1g1
B f7f5 f2f3 g8f6 f3f4 f6d5 g1f3 d5f4 f3d4 b8c6 d4f5 c6a5 f5d4 f4d5 d4e6 d5b4 e6d8 b4a6 d8e6 a5c6 e6f8 e8f8 b1c3 c6a5 c3a4 a6b4 a4b6 b4a6 b6c8 a6b4 c8b6 a8e8 g2g3 b4a6 f1h3 h8g8 e1g1
```

#### `38_fixture_W_CAS_02_OOO_mate_26p`

```text
2rkr1n1/ppp1pppp/6N1/n7/5B2/8/PPP1PPPP/2KR1B1R b - -
W d2d4 d7d5 b1c3 b8c6 c3d5 c6d4 d5b6 d4c6 b6c8 a8c8 d1d8 e8d8 g1f3 g8h6 f3e5 c6a5 e5g6 h6g4 g6f8 g4h6 f8g6 h8e8 c1f4 h6g8 e1c1
B d7d5 d2d3 b8c6 d3d4 c6d4 b1c3 d4c6 c3d5 g8h6 d5b6 h6g4 b6c8 a8c8 d1d8 e8d8 g1f3 c6a5 f3e5 g4h6 e5g6 h6g4 g6f8 g4h6 f8g6 h8e8 c1f4 h6g8 e1c1
```

#### `64_fixture_W_CAS_03_OOO_b1attacked_P3trap_mate_27p`

```text
rnbkr3/pppppNpp/8/8/N7/n7/PPPPPPPP/2KR1B1R b - -
W g1f3 g8f6 h1g1 f6g8 g1h1 g8f6 f3g1 f6g8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1c3 b8c6 c3b1 a8b8 b1c3 b8a8 c3b1 c6b8 b1a3 g8f6 a3c4 f6e4 c4a5 e4c3 a5c6 c3d1 c6d8 d1c3 d8e6 c3a4 e6f8 a4c5 f8e6 c5b3 g1f3 b3c1 f3g5 c1b3 e6c5 b3d4 c5e6 d4b5 e6c5 b5a3 e1c1 e8d8 c5a4 h8e8 g5f7
B g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 b8c6 b1c3 a8b8 c3b1 b8a8 b1c3 c6b8 c3b1 g8f6 b1a3 f6e4 a3c4 e4c3 c4a5 c3d1 a5c6 d1c3 c6d8 c3a4 d8e6 a4c5 e6f8 c5b3 f8e6 b3c1 g1f3 c1b3 f3g5 b3d4 e6c5 d4b5 e1c1 b5d4 c1b1 d4b5 d1c1 b5d4 c1e1 d4b5 e1d1 b5d4 b1c1 d4b5 c5a4 b5a3 a4c5 e8d8 c5a4 h8e8 g5f7
```

#### `66_fixture_W_CAS_04_DoubleOO_SmotheredMate_29p`

```text
rnbq2rk/pppppNpp/8/8/4n3/8/PPPPPPPP/RNBQ1RK1 b - -
W g1f3 g8f6 f3g5 f6g4 g5e6 g4e3 e6f8 e3f1 f8g6 f1g3 g6e5 g3e4 e1g1 e8g8 e5g4 g8h8 g4h6 f8g8 h6f7
B g8f6 g1f3 f6g4 f3g5 g4e3 g5e6 e3f1 e6f8 f1g3 f8g6 g3e4 g6e5 e8g8 e1g1 e4c5 g1h1 c5e4 f1e1 e4c5 e1g1 c5e4 g1f1 e4c5 h1g1 c5e4 e5g4 g8h8 g4h6 f8g8 h6f7
```

#### `69_fixture_W_CAS_05_Double_SS135_OOO_plus_OO_mate`

```text
2k2b1r/npp1pppp/1pp5/1n6/P7/1P3b2/1BPPPP2/R3R1Kr w - -
W b1c3 b8c6 a1b1 c6b8 b1a1 b8c6 c3b1 c6b8 g1f3 g8f6 f3g1 h8g8 g1f3 g8h8 f3g1 f6g8 b1a3 g8f6 a3c4 h8g8 c4a5 g8h8 a5c6 f6h5 c6d8 h5g3 d8c6 g3f1 c6a5 f1e3 a5c4 e3d1 c4b6 a7b6 g1f3 b8c6 f3e5 c6a7 e5g4 d1c3 g4e5 c3b5 e5c6 d7c6 h2h3 c8h3 a2a3 e8c8 e1g1 h3g2 f1e1 d8d5 a3a4 d5h5 b2b3 g2f3 c1b2 h5h1
B b8c6 b1c3 c6b8 a1b1 b8c6 b1a1 c6b8 c3b1 g8f6 g1f3 h8g8 f3g1 g8h8 g1f3 f6g8 f3g1 g8f6 b1a3 f6h5 a3c4 h5g3 c4a5 g3f1 a5c6 f1e3 c6d8 e3d1 d8c6 d1c3 c6a5 c3b5 a5c4 b8c6 c4b6 a7b6 g1f3 c6a7 f3e5 h8g8 e5g4 g8h8 g4e5 b5d4 e5c6 d7c6 h2h3 c8h3 a2a3 e8c8 e1g1 d4b5 g1h1 b5d4 f1e1 d4b5 e1g1 b5d4 g1f1 d4b5 h1g1 h3g2 f1e1 d8d5 a3a4 d5h5 b2b3 g2f3 c1b2 h5h1
```

#### `72_fixture_W_CAS_06_OO_h1attacked_Nf2_mate_29p`

```text
rnbq2rk/pppppNpp/8/8/8/2N5/PPPPPnPP/R1BQ1RK1 b - -
W g1f3 g8f6 f3g5 f6e4 g5e6 e4g3 e6f8 g3f1 f8g6 f1g3 g6e5 g3e4 b1c3 e4f2 e1g1 e8g8 e5g4 g8h8 g4h6 f8g8 h6f7
B g8f6 g1f3 f6e4 f3g5 e4g3 g5e6 g3f1 e6f8 f1g3 f8g6 g3e4 g6e5 e4f2 e1g1 e8g8 b1c3 f2g4 g1h1 g4e3 f1e1 e3g4 e1g1 g4e3 g1f1 e3g4 h1g1 g4f2 e5g4 g8h8 g4h6 f8g8 h6f7
```

