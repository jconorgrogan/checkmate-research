# C14 · Board-only mating symmetry with automatic draws

## 1. Executive verdict

**CONDITIONAL for the material-bin claim.** The global statement remains open. I found neither a board-only mating vampire nor a complete pairing. There is a provable repair of the entire *same-starter* V9/A05 stripping operation, including when one or both sides castle later. There are also new unconditional *opposite-starter* results. The distinction matters because the opening subgraph has a parity invariant.

| Result | Scope |
|---|---|
| **PROVED** by geometry and exact BFS | No castle or mate before the first pawn move or capture. Maximum shortest distance from a specified array is **29**. A fixed-rights version costs at most **26** after stripping. All finite directed distances in the ordinary opening graph are at most **56**. |
| **PROVED** | Fivefold is irrelevant to length-insensitive mating reachability, including after changes of rights, with the 75-move bound maintained. The raw histories can still fail. |
| **PROVED** by finite enumeration and transport | Every mating game whose first reset is a double push, a knight taking a rook, or a knight or rook taking a knight pairs, regardless of subsequent castles, clocks, promotions or checks. This includes a small set of knight-loss checks that fail at an exact-mask intermediate join. |
| **PROVED** in additional slices | First knight capture of a home pawn with the next quiet run at most 110 plies (111 if ending in mate), including all immediate checking cases. First knight capture of a home bishop on a wing never used to castle with the analogous limits 106 and 107. |
| **DISPROVED** | Literal preservation of the draw rules by unrestricted prefixing, projected joins, or arbitrary added quiet moves. Even exact legal-position joins can require strictly positive clock cost. |
| **DISPROVED** for the different length question | Exact-ply opposite-starter pointwise pairing fails by turn parity. At four plies even the winner counts differ. This also separates the at-most-four convention. |

The remaining first-reset categories are single pushes, pawn captures of knights, knight takes queen, and the uncovered pawn and bishop victims above. The categories describe the witnesses still needing work. Different witnesses can certify the same board. No claim that each category actually contains an obstruction is needed.

The [working directory](../../tracks/closure/c14_fide75_clock_safe_attack/) contains the scripts, full replay ledgers and logs. All new calculations were local, with CPython 3.12.7, chess 2.0.0, NumPy 2.5.5 and assertions enabled. I used no cloud compute or external lookup. **Source limitation** — I checked the Laws model against the local article-by-article treatment in [M8 §§1–3](../math_pincer/m08_fide_draws_parity.md), the requested reports, the installed implementation and boundary replays. I did not independently fetch the official FIDE text, since external disclosure approval was unavailable.

## 2. What is being counted

The primary sources are [A05 §§1–3, 4–10](../phase3/a05_astra_board_only_wb_audit.md), P2-10 (`phase2/p2_10_fide75_constructive_stresstest.md`, working-tree archive), P2-11 (`phase2/p2_11_r5_cold_referee_f4_m11.md`, working-tree archive), and V9 §2 (`vampire_parity/v09_board_only_and_fixed_points.md`, working-tree archive). A05 and V9 primarily use an unclocked legal graph. P2-10 and P2-11 discuss the official lift. An old assertion about individual four-field states is logically stronger than a statement about counts.

* The two roots are the ordinary array with KQkq, empty EP, clock zero and either White or Black to move. Black first is a comparison experiment. Write τ for rank reversal, color exchange and turn reversal with reflected rights and EP.
* A legal key is x = (D,t,C,e) with colored piece placement, turn, castling rights and EP only if a legal EP capture exists. For automatic draws, use a history, or augment x by the quiet clock and occurrence information for repetition-equivalent positions. The initial key counts once. The FEN fullmove number is irrelevant. A raw double-push target need not be effective. Ordinary promoted origin does not label a man for this comparison.
* For this V_full model use legal orthodox moves, mate, stalemate, dead position and mandatory draws. Allow both sides to decline optional claims and ignore voluntary endings and tournament time controls. Article 9.2.2 supplies the position comparison, 9.6.1 the fifth occurrence, and 9.6.2 the quiet limit of 75 moves by each player. Mate ends play immediately under 5.1.1 and prevails on quiet ply 150. A fifth occurrence of a mate is impossible since an earlier identical position already had no legal move. There is no need for an extra tie rule at fivefold.
* The installed Board.outcome(claim_draw=False) tests mate before the two automatic draws. See engine.txt. Insufficient material is an incomplete test of general deadness. Every complete legal mating suffix itself proves all its proper prefixes live under the possible-mate criterion. For isolated nonmate diagnostics I certify legal moves and the stated clock/repetition tests, without claiming a general dead-position oracle.
* M_W and M_B are **sets of distinct mating placements** reached by the two starters at any permitted length. Adjudicate first, then project. Only the nonmoving-last side can be checked, so a legal mating diagram determines the turn and winner. A mate has no effective EP. Extra rights cannot evade check by castling. W(n,p) and B(n,p) count White and Black wins respectively **both from White start**, with n surviving men including kings and p surviving pawns. These are neither ply lengths nor capture counts. Promotions can reduce p independently of captures.
* τ bijects the two starter sets and reverses winner. M_W = M_B would therefore make τ a winner-exchanging involution on M_W preserving every bin. This gives a board bijection without a game bijection. A single one-starter board would disprove set equality but does not by itself disprove the bin counts. More precisely the bin imbalance equals the White-win minus Black-win count on M_W minus M_B (set difference), because the intersection is τ-invariant.

### The length variant

White-first `f2f3 e7e5 g2g4 d8h4` gives

```
rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3
```

Black first reaches the same key by `e7e6 f2f3 e6e5 g2g4 d8h4`. Both have max clock 1 and repetition 1. At the same length the turns are opposite, excluding any such mate pairing. The full legal tree from White start has 20, 400, 8,902, 197,281 nodes at depths one through four and 0, 0, 0, 8 mating **lines**. Every four-ply winner is Black. The displayed mate has 32 men, 16 pawns and zero captures. Thus there is a positive Black count and zero White count even in that bin at this cutoff. The four-ply example supplies no length-insensitive vampire.

## 3. Two rules for transporting a suffix

Call pawn moves and captures **resets**. E₀ precedes the first reset m₁, Eᵢ follows reset mᵢ up to but excluding the next reset. Include a quiet mating move in the final run. A mating reset leaves an empty final run. Castles, rook steps and king steps are quiet even on loss of rights. The library predicate is_irreversible is broader than is_zeroing.

**Loop erasure.** Order positions lexicographically by lost men, number of promotions inferable along the history if needed, and pawn progress. More simply use (32 − men, 16 − pawns, sum of distances advanced by surviving pawns). Each reset strictly increases this triple and all other moves preserve it. A capture dominates any loss of pawn progress, a quiet promotion increases the second entry, and every other noncapturing pawn move increases the last. Thus no identical legal key straddles any reset. Repeated keys bound quiet loops. Delete the moves from just after the earlier occurrence through the later one. The same legal continuations remain available, including castles and legal EP. An inert raw target expires without effect. No quiet run increases, and the turn and mate survive. Iterate to distinct keys. This argument operates on a candidate legal-move walk **before** adjudicating draws, then rechecks the resulting witness. It works with any quiet cap. A reset makes earlier history irrelevant, without literally clearing the game record.

**Clock test.** For a candidate join at incoming clock c and r copied quiet plies through the next epoch end, require c+r ≤ 149 before another reset, or ≤ 150 when the last quiet ply mates. All earlier runs of the candidate must pass too. Exact legal equality plus a weakly smaller clock is sufficient for every matching mating suffix after erasure. A larger clock works if there is slack. If the join is a mate itself, check its own terminal bound. A reset next does not rescue a draw on the preceding quiet ply. These inequalities decide the raw clock test for that walk. An overrun can still be repaired by a shorter walk.

For a weaker join require placement, turn, the needed EP behavior, and every right exercised in the suffix. A safe default is exact effective EP. The same ordinary moves preserve placement and update rights by intersection with the same survival masks. Each owed castle keeps its required bit until played. Attacks and ordinary legality do not require any unused rights. At mate extra rights are immaterial. An alternative missing the bit for a later castle cannot justify copying that castle. Erase loops **after** any mask change and concatenation.

An equivalent finite search for this mating problem labels each legal key by minimum attainable clock from each root, propagating reset edges to zero and quiet edges to clock plus one with the above cutoffs. A smaller label dominates a larger one by suffix transport. For this formulation omit fivefold during search and erase after finding the witness. Nonmate dead states cannot lead to a positive mating answer. At terminals compare projected sets. This gives an exact decision procedure, without claiming that the whole graph has been explored.

## 4. Opening geometry and exact distance

### 4.1 No E₀ mate or castle

All pawns remain in their initial walls. Each bishop is boxed, each queen boxed by its bishop, king and pawns, and each king boxed by its queen, bishop and pawns. This is a simultaneous induction from the array. Both castling routes contain a fixed bishop. Rooks can move only along the two-square tracks a–b and h–g of their own home rank. The other mobile men are knights. Only an enemy knight can check, from d3 or f3 against e1, with c2 and g2 occupied, and likewise at the other end. Two knight checks cannot arise on one legal move because the stationary knight would already check the nonmover. The e-pawn can take a sole checker with no slider ray exposed. There is no quiet evasion. Without check at most four knights can block the eight forward singles, so a reset is always available. Consequently **every** reachable opening vertex qualifies as a predecessor of m₁ and every mating game has m₁.

The XOR of turn, square colors of all knights and the number of displaced rooks is invariant, up to the choice of initial constant. Every opening ply toggles both turn and one positional term. The two starters therefore have disjoint opening keys even after forgetting rights while retaining turn. Stripping at the array never supplies the starter change.

### 4.2 Exact BFS and the diameter convention

[opening.py](../../tracks/closure/c14_fide75_clock_safe_attack/opening.py) encodes each of four rook tracks by kept at home, displaced, or returned without a right. There are 81 frames. For each color use an unordered knight pair among the 32 central squares and eight track squares, 780 indices. Each row holds a bitset of opposing pairs. Masks reject overlaps and rook occupations. Expand a row only where the mover is unchecked. Replace one knight along a python-chess attack edge or move one rook, changing the track digit. Intersect with the destination occupancy masks, transpose the pairs, subtract the visited set for the new turn. Checking destinations remain as sinks. This exhausts exactly the moves proved above. No null moves, square symmetries or hash collisions identify keys.

Breadth induction gives the minimum distance at first discovery. The program compares complete successor sets for sampled checked and unchecked rows against python-chess, checks a legal reset and absence of mate/castle there, and reconstructs a shortest extremal path. The geometry proof covers every state. The bitset BFS does not call is_checkmate separately on every bit.

| White-first ordinary BFS | Result |
|---|---:|
| Full reachable keys | 25,452,174 |
| With rights projected out | 5,027,596 |
| Last layer | 29 |
| States at distance 29 | 2,744 |
| Checked among those | 304 |
| Maximum with all four rights kept | 21 |

Reflection gives Black first. The exact maximum L_min is **29**, not an all-pairs assertion. A shortest path is simple. A longest-distance witness, verified including the legal next capture g1e2, is

```
b1a3 b8c6 a1b1 a8b8 g1f3 g8f6 f3e5 f6d5 b1a1 c6d4
e5c4 d4b5 a3b1 d5f4 b1a3 f4h3 a3b1 b5a3 b1c3 h3g1
c3b1 b8a8 b1c3 h8g8 c3b1 g8h8 b1c3 a3b1 c4a3
r1bqkb1r/pppppppp/8/8/8/N1N5/PPPPPPPP/RnBQKBnR b K - 29 15
```

A second BFS seeds the array with each of the 16 masks separately and forbids further right losses. The components are disjoint by mask. The program asserts **bit-for-bit equality** of their union with ordinary reachability. The largest fixed-mask root distance is **26**. Thus each opening state can be assembled starting at the array with exactly its ending rights and never losing another right.

The usual directed graph is not strongly connected. In particular checked vertices have no outgoing quiet edge, and rights cannot be restored. Its diameter including unreachable pairs is infinite. Here is a bound for the maximum **finite** distance. For an unchecked White-root vertex X, look up its turn-reversed key in the Black-root fixed-mask union. If present, reverse that assembly with turns interchanged. Every position on it is check-free, all moves reversible at this mask. This returns X to the White-turn array with X's rights in ≤26. Any reachable Y has a subset of those rights, so its ordinary shortest path works from this array in ≤29. In follow.log the reversed lookup misses 27 Black-to-move and 24 White-to-move unchecked vertices. Every nonchecking quiet successor of every miss passes the lookup, explicitly checked by python-chess. Along any path of length at least two the first successor cannot be checked. This proves **1+26+29 = 56** as an upper bound, also by reflection. I do not assert sharpness for finite pairs.

### 4.3 The stripper actually works under official draws

Let A be exactly the bits exercised by castles of G. Choose any deletion set D disjoint from A. V9's final-mask deletion is included. A05's stronger choice deletes the complement of A. From either starter use the listed eight-ply strips. Each restores placement, turn and EP and drops just its designated bit. audit.log checks every order, both starters, including the empty product. Maximum prefix multiplicity is two. Literal prefixing pushes an originally quiet opening to 150 on its 142nd, 134th, 126th or 118th ply for one through four blocks. No opening mate can save it.

For **S + short(E₀)** define short on the post-strip mask. Replay of the original shortest route with D deleted is feasible, so a shortest path there costs ≤29. It is simple. The concatenated clock is ≤61, multiplicity ≤3 even by adding the independent maxima. For the fully reduced game the mask at m₁'s parent must be A. Use the fixed-mask result to get ≤32+26 = **58**. Alternatively skip the literal strips and take the ordinary shortest route to the desired already-reduced parent, costing ≤29 by opening reachability. These statements do not assume that an arbitrary shortest path stays simple under subsequent projection.

Copy m₁ and the entire suffix. The clock resets, all subsequent runs are unchanged and the new mask is the original mask minus D. Repetition can **still** merge visits in any later run where an unused right originally fell. Apply §3 globally. This proves the official same-starter deletion lemma and zero-final-rights realization for mates. For arbitrary nonmate endpoints the same walk argument covers clock and repetition, with any additional dead-position issue separate. Zero final rights must not be confused with starting without rights and never castling.

## 5. Opposite-starter results

All cases below allow the opponent to demand **any** legal mating continuation. A common suffix is justified at a reset, at a join passing §3, or at a rebuilt epoch end. These are finite computer-assisted proofs subject to the explicit graph implementations. White as reset mover is sufficient by reflection, but both starters must be enumerated.

### 5.1 First reset is a double pawn push

For each file x set s=x3. Take every White-to-move check-free G₀ key with x3 and x4 empty. After x2–x4 there cannot be an effective EP capture. For the other starter take every White-to-move check-free key with x3 empty. Play x2–x3, one quiet Black knight or rook move, then x3–x4. Compute the middle move with the same opening transition relation, accepting only endpoints with both x3 and x4 empty of knights. This is valid because Black cannot enter the occupied x3 in an accepted result. Knights jump, and the rook moves on its own back rank. The white pawn cannot check e8, and no new slider can check through the home walls. A Black check before the second single is excluded by comparison with the original check-free parent. The exact castling mask is part of the join. This construction allows an x4 occupant to vacate before the second push.

[extend.py](../../tracks/closure/c14_fide75_clock_safe_attack/extend.py) computes the image by bitsets. Counts below are parent/file incidences in White-push orientation, with both starters.

| Original starter | a | b | c | d | e | f | g | h |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| White, direct misses | 8 | 147 | 12 | 0 | 0 | 0 | 111 | 220 |
| Black, direct misses | 10 | 154 | 15 | 0 | 0 | 0 | 123 | 242 |

There are **143,282,811** tests and **1,042** direct misses. The complement joins at clock zero. The following two finite checks exhaust each miss.

1. If the subsequent move resets, first reach the target via another split and two further quiet plies. Retract White then Black knight/rook steps to another split landing, testing physical occupancy, possible right restorations and membership of the split base. For every miss there is a forward-checked solution with incoming clock two. A double here cannot mate.
2. If the subsequent move is quiet, enumerate **every** such reply by python-chess. For each resulting key retract Black to a possibly different covered split landing. Include knights landing on the just vacated x2. Replay both singles, the intervening move and the alternate last Black move. All **2,761** reply incidences passed with exact key and clock one. This covers checks as well. The copied suffix can use the whole remaining budget.

The split base is in the opposite BFS by construction. Its ≤29 quiet plies are followed by real resets. The numerical checks for the residuals are explicit forward move tests, independent of the validity of any rejected retraction. See follow.log and totals.log. Reflection covers Black pushes. No double later in an arbitrary game is licensed by this proof if EP or the geometry differs.

### 5.2 A sharp clock gap, even in this solved case

The following exact-rights **nonmate** shows why a proof insisting on zero excess immediately at m₁ would fail. From White first, clock zero at the end,

```
g1h3 g8f6 h3f4 f6e4 b1a3 e4g5 a3b1 g5h3 b1a3 h3g1
f4h3 b8c6 a3b1 c6a5 b1a3 a5c4 a3b1 c4a3 b1c3 a3b1 a2a4
r1bqkb1r/pppppppp/8/8/P7/2N4N/1PPPPPPP/RnBQKBnR b KQkq - 0 11
```

From Black first,

```
g8f6 g1f3 f6e4 b1c3 e4g5 c3a4 g5h3 f3g5 h3g1 g5h3
b8c6 a4c5 c6d4 c5a6 d4b5 a6c5 b5a3 c5e4 a3b1 a2a3
b1c3 a3a4 c3b1 e4c3
r1bqkb1r/pppppppp/8/8/P7/2N4N/1PPPPPPP/RnBQKBnR b KQkq - 2 13
```

All men and pawns survive. Only the white a-pawn could have moved among pawns. The last reset must be its arrival at a4. A final double from Black start would require the identical WTM opening parent, excluded by parity. A final single requires a previous Black move while a3 is occupied. With KQkq only a Black knight could have moved. The b1 origins a3,c3,d2 are occupied. The g1 origins h3,e2 are occupied and f3 would already check the nonmoving white king before Black moved. Thus clock zero is impossible. The reset was White's and the turn is Black, forcing an even clock. The minimum is exactly two. full.log verifies both lines. Neither a drawing continuation of this particular repair nor the impossibility of an exact-clock join establishes a board-only vampire.

### 5.3 First reset removes a rook or a knight without a pawn move

The first reset types here are N×R, N×N, R×N. Walls still fix bishops, kings and queens. Through E₁ the only moves are quiet knight and rook steps, with both squares on a lost rook's track now available. A check still forces a reset. In particular there is no mate or castle in this run.

[captures.py](../../tracks/closure/c14_fide75_clock_safe_attack/captures.py) seeds a second BFS with **all** relevant captures from the two opening reach sets. For knight loss, retain the singleton Black knight and require that it no longer checks White. This permits taking the checker. For rook loss require both surviving Black knights to leave White safe. Sources with a checking white knight against the nonmover were never in G₀. Capturing a rook removes its right, capturing by a rook updates its track. At later steps propagate one color only, reject occupancy conflicts, and stop expanding check. The distance is now minimum clock since that capture. There is no cap truncation.

| Black victim | W-start keys | B-start keys | Maximum minimum clock W/B | W-only / B-only |
|---|---:|---:|---:|---:|
| a-rook | 19,088,764 | 19,088,764 | 14 / 14 | 0 / 0 |
| h-rook | 19,088,759 | 19,088,759 | 14 / 13 | 0 / 0 |
| knight | 3,179,917 | 3,179,921 | 3 / 4 | 28 / 32 |

Differences are bitset subtractions in both directions. Counts refer to this restricted first-capture history space. Take the last position before the next reset. For every shared key, rebuild it at the displayed small clock from the opposite starter, then copy the next reset. Even a saturated E₁ is replaced in full.

**Closing all the knight-loss exceptions.** First apply §4.3 with only used rights retained. No castle yet occurred. Of the 60 differences in captures.log all are checks, 32 have at most one right per color. All 32 retain a Black bit, now owed. Each legal evasion is a pawn taking the checking knight and is a reset. Enumerate each such reply and call the resulting key Y.

* The 64 reply incidences all admit a short alternate route to Y. Starting from a different reached G₀ check, let the Black pawn take first and White's remaining knight take the other Black knight. A Black wait and return surround the final White knight or rook step. The code also stages the White rook on a different square when needed. The joins have clock at most three. If fewer than three quiet plies follow before another reset or mate, this already suffices.
* Otherwise expand the first three quiet moves, stopping at the first certified join. A first White knight move permits changing the knight origin at the earlier check and matching the landing with the same clock. For a first rook move, continue through Black's reply. A noncastle spending Black's owed right cannot occur in this reduced game. All 160 discarded occurrences were such losses, with no castle available on that turn. On a third-ply knight move change a prior knight origin, including the Black mover's when necessary. On a third-ply rook move prearrange the White rook setup and interleave the actual Black move with the new capture schedule. Every accepted path is forward checked.
* forced.log records 208 early knight joins, 1,776 third-ply knight joins and 1,024 third-ply rook joins. These joins have clock at most the elapsed run. At a later castle the full matching mask is available. The remaining earlier-reset cases only need the short route. Even if a mate ended a short branch it could be copied under the short bound.

[forced.py](../../tracks/closure/c14_fide75_clock_safe_attack/forced.py) enumerates the exceptions, legal branches and replacement sequences. [full.py](../../tracks/closure/c14_fide75_clock_safe_attack/full.py) independently retracts to BFS layers, restores a captured knight when required and supplies **complete opposite-root games**. proofs.tsv contains all 3,072 replays from 144 distinct base keys, maximum clock 21, maximum repetition one, maximum join clock three. The table's exact-mask differences are intermediate obstructions only.

### 5.4 Knight takes a home pawn or bishop

[prepay.py](../../tracks/closure/c14_fide75_clock_safe_attack/prepay.py) builds an array missing just the victim, with starter switched, by taking it earlier. For each Black pawn and either starter the pawn advances once (one or two squares), White makes a knight excursion taking it and returning, and Black supplies the remaining waits. In particular d- and f-file targets can be taken on rank five with no need for a king move. All rights survive. The maximum terminal clock is nine. For c8 or f8 take the boxed bishop and interleave the appropriate back-rank rook triangle once the knight vacates. Only the corresponding wing is lost. Maximum terminal clock is 13. Use this only when that wing is unused. Reflect for White victims.

Append a shortest ordinary E₀ to the original parent and play the original capture as a quiet knight move. Before that move the missing home square was never used. No stationary opponent slider can reach the moving side's king through the latter's intact pawn wall. The victim's king remains shielded from the other side's sliders by that other side's home wall. A newly opened file does not create an enemy rook on that file beyond its own pawn wall. The knight checks are unchanged. There was no castle. The resulting key matches apart from the permitted right deletion. The worst incoming clocks are 9+29+1 = 39 and 13+29+1 = 43. This proves the limits in §1 by §3. For Nxc7+ and Nxg7+ the boxed king has no quiet escape, knight checks cannot be blocked and no other quiet evasion exists. These cases need no additional slack assumption. This reasoning does not assume a later bishop can still be used after it was captured.

## 6. Gate-by-gate audit of the proposed universal proof

V9 Theorem 2.1 is downward closure. Its Theorem 2.3 explicitly imports no-castling first-exit work. [A05](../phase3/a05_astra_board_only_wb_audit.md) supplies a corrected reduction, families of exact joins, hostile examples and open obligations. **There is no total opposite-starter Φ in those texts to which one can apply a uniform check.** The cage XOR is an invariant, not a construction. The following audit treats every branch by what would justify its continuation.

### 6.1 Case A, B1 and B2

| Branch | Valid use | Remaining risk |
|---|---|---|
| A, no castles, Tier 0 | Delete all four rights. An opposite no-castling mating line works from the ordinary array with unused rights. Conversely a zero-final-rights game may have castled. | No automatic starter change. The no-castling first-exit premise is still required outside §5. |
| B1, one castle | Start the replay after stripping with exactly K, Q, k or q. Copy the actual castle. Afterwards no debt remains. | Before the castle a king move or using its rook for a wait spends the bit. A zero-rights alternative needs a separate proof of the remainder. |
| B2, both colors castle | Start the replay with Kk, Kq, Qk or Qq. Either order, keep both until the first castle, then exactly the other bit through the second. | An early join must support both. At a first-castle landing it must still support the other. A second castle may mate. |
| A game keeps extra rights through E₀ and loses them later | Delete only unexercised rights up front. Rights are never restored in forward play. | A later king or rook move that originally split repetition classes may now leave the mask unchanged. It still adds one to the clock. |
| Terminal castle, checking castle or discovered attack | Rebuild the actual mating key or join before the castle. | No post-mate wait. A checking castle forces an evasion. A corridor needs an independent opposite-turn history and legal interleaving. |

The reduced mask statement starts at the **returned** array. The real initial key has KQkq. For ordinary continuation no substitution of king and rook for O-O is part of V9's deletion proof. The five-own-move post-O-O circuit uses king g1–h1, rook f1–e1–g1–f1, king h1–g1. The rook's e1g1 here is an ordinary rook step. Four intervening waits give nine plies from the appropriate turn. Checks, occupied squares, unsafe h1 or a missing wait defeat blind use. Likewise the queenside c1–b1 return can fail even after a legal long castle. In `d2d3 b7b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1`, a2 attacks b1. totals.log verifies this, a two-seal example with both rights exercised, and illegal immediate deletion of an owed short or long bit.

### 6.2 Cages and exits

V9's C₀ fixes the interior pawns including f, boxed bishops, home or missing queens, d/e king boxes and constrained rook tracks, with its knight and corner-seal conditions. The larger A05 Tier-1 predicate allows additional f-pawn and bishop histories. In the fixed-wall geometry a lone checking knight on d3/f3 against e1 is taken by e2, or on c3/e3 against d1 by d2. The other candidate origins are occupied by fixed pawns. The allowed sliders and outer pawns cannot deliver a mating attack there. Reflect for Black. The double-knight static mates cannot result from a legal last move. This no-mate argument concerns the stated cages, not every position with similar material.

| A05 family | Clock and legality obligation |
|---|---|
| X0 and X2a/b/c/d/x | A noncastle losing an owed right or a mate before discharging it is incompatible with that biography. With no obligation use Case A. |
| X1 | The c-bishop blocks direct long castles inside the cage. Direct short castles need the actual short bit, empty corridor and safety. Minimum-mobility landing certificates need their incoming clocks before any further copying. A static count cannot furnish those clocks. |
| X3a/b/c, both EP cases | A double split can destroy an immediate EP capture. Match the legal EP key or separately construct every needed reply, including EP and a castle instead. Regime II reply tests do not generalize to arbitrary exits. |
| X4a/b, X5a/b | Test the capture order, checking capture, blocked double-push origin, dead queen and immediate evasion. §5 applies only when its first-reset conditions hold. |
| X6a/b/c/d | Both pawn orders, a true return to file, corner seals, and the patched f-to-h histories matter. Repeated positions may be internal. Exit classification supplies no global join. |
| X7a/b/c, X8a/b/c | King steps, rook releases and changing tracks are quiet unless a capture occurs. Preserve every debt. A newly legal waiting square may be occupied or attacked. |
| X9a/b, X10a with or without check, X10b/c | Include bishop loss before long castling, knight deaths, missing rooks, checks and checking pawn captures. A checked parent cannot be freely assigned the opposite turn. |

In the no-castling argument, double-push splits or merges must preserve the next move. Changing a death square requires a real alternative history. A checking pawn victim can allow early capture, and a quiet unlock may permit a rook, king or slider cycle. The alternative cycle is **after** a reset in many V9 examples. The f-pawn king excursion spends both own rights. An unsealed wing rook excursion spends that wing. The Regime II, EP, knight-death, starved-rook and dead-slider examples, including the erasure/left family, do not prove that a shuttle or surviving queen exists in every needed position. A seal may freeze the intended mover. A05's two-seal history in totals.log still needs a later join. Neither a fixed delay after exit nor a fixed number of castles remaining proves induction.

### 6.3 The F4 timing proposals

The F4 table (`fide_75_universal/f4_m11_fide_universal_castling.md`, working-tree archive) uses G0–G5 as exit-group names distinct from the opening graph. Its G0 uses no-castling coverage, G1 terminates, G2 requires no clock excess, G3 separates empty from occupied bridges, G4 includes delayed and checking exits, and G5 includes direct castling and other quiet exits. A verified incoming clock ≤60 plus a copied run ≤89 works, or ≤90 through mate. The missing hypothesis is a legal prefix at that cost for every required exit. P2-10's examples are existence proofs per game, including a king cycle, a rook triangle retaining a future long castle, slider rerouting and deferred resets. The cases without a working prefix do not inherit the arithmetic.

P2-11 §§2–4 (`phase2/p2_11_r5_cold_referee_f4_m11.md`, working-tree archive) explains why neither short nor long replacement is automatic. B01–02 concern the full-key interface and lost short joins. B03–06 invalidate general deferred reset reasoning through an opened back rank, a postponed capture leaving an attack on a castling square, illegal interchanges or blocked neighbors. B07–08 require corrected long-castle geometry and an actual proof bounding discovered counterchecks. B09–12 concern sealed f-squares, king access after shield placement, serial versus concurrent costs, and omitted occupied bridges. B13–14 concern a missing queen and an assumed outer reset. The referee's 8+18+120+13+8 = 167 budget illustrates a failed upper-bound argument. It is no lower bound on the shortest realizable route. I did not import either proposed universal router or the suggested patches as a theorem.

### 6.4 Actual failures and repairs under automatic draws

All full UCI traces and FENs are in stress.log. A record after a stop is only a legal-move continuation for diagnosis. The **first** stop decides playability.

* **Prefix collision.** In A05's Q strip the fifth ply already realizes the reduced Nc3 key. Three four-ply knight loops and Nc3 make four more. Separately, two loops on each side of a Q loss can coalesce on prefixing. audit.py rechecks both. After the first reset `h2h3`, three mirrored loops, a q loss, and two more loops have maximum repetition four. Pre-deleting q produces fivefold at ply 26 even though the opening clock is small. Erasure restores the same key with multiplicity one.
* **Late positive cost.** With runs of 147, 148, 149 before another reset, adding one quiet ply fails at 149, adding two fails at 148 and 149. These are explicit slider splits with the same join key. For O-O, substitute `e1f2 b8c6 h1f1 c6b8 f2g1` in the prepared position. This is legal and adds four. The original run 145 survives at 149, while 146 through 149 all draw before the reset. These examples have no repeated key to erase. In general for excess Δ the original cap is 149−Δ or 150−Δ through mate. Count actual interleaved plies and account for any part replaced.
* **Final run.** A White-start 154-ply game mates on quiet ply 150 after `f2f3 a7a6 g2g4 e7e5` and the suffix saved in stress.log. A Black-start alternative reaching the same legal key after a bishop triangle incurs five extra quiet plies and draws at game ply 154. The alternate prefix `e7e6 f2f3 a7a6 g2g4 e6e5` instead supports that entire suffix and mates on quiet ply 150. Final White-start FEN is `r1b1kb1r/1ppp1ppp/p3N3/1N2p3/n2n2Pq/5P2/PPPPP2P/R1BQKB1R w KQkq - 150 78`.

## 7. Evidence and limits

* **A05.** I replayed all 2,881 exported pairs (5,762 histories, 112 mate rows) from the real arrays. **30 literal histories hit fivefold**, 25 in E₀ and five in E₃. Thirteen were intended mating lines. These counts include duplicate histories. No claim of an A05 legal-graph error follows. Erasure alone repaired every exact four-field endpoint, maximum clock 60. Deleting every unexercised right and erasing also worked for every export, maximum clock 65 and repetition one. See ledger.tsv, audit.log and totals.log. audit.py counts castle types before making each move.
* **A05 Ra2.** I implemented the §8.3 zero-rights construction for every one of the 352 machine misses. All 704 histories checkmate. Maximum clock 41 and raw multiplicity two. ra2.games gives the erased UCI games and final FENs. This does not settle the stronger retained-rights diagnostics.
* **C04.** I checked the neighboring C04 normalized residual certificates as an additional test. All 3,438 pairs passed, maximum raw clock 64 and repetition two. After erasure the largest terminal clock was 14. Hence each side can safely copy at least 135 more quiet plies before a reset, or 136 through mate, subject to legal suffix compatibility and erasure. A longer tail requires its own calculation.
* **P2-10.** The local reruns reproduce all twelve named repairs and the gadget tests. In particular the White-winning and Black-winning full-key examples have Black-start board repairs in 34 and 35 plies, respectively. The independent exported sample verifier passed 1,260 games and their mirrors, including 69 mates, maximum clock 147, multiplicity one. I did not repeat the original large heuristic search or A05's full static enumeration. Failures to find histories in such searches are not exclusions.

### Reproduction

From the [track](../../tracks/closure/c14_fide75_clock_safe_attack/) run `bash reproduce.sh`. It regenerates the bitset caches before use. Only locally generated caches should be loaded. No compiled search or external service is required.

| Programs | Primary outputs |
|---|---|
| opening.py, extend.py | opening.log, follow.log, G0.pickle. BFS columns are distance, newly reached, checked, sampled comparisons. |
| captures.py, forced.py, full.py | captures.log, N.pickle, forced.log, forced.tsv, full.log, proofs.tsv. The starter in forced.tsv labels the original case, that in proofs.tsv the alternative. |
| prepay.py, stress.py | prepay.log and stress.log with actual move lists, clocks, FENs and stop reasons |
| audit.py, castles.py, totals.py | engine.txt, audit.log, ledger.tsv, castles.log, ra2.games, c04.tsv, totals.log |
| Read-only P2-10 audit_f4_mechanisms.py and crosscheck_pychess_1000.py, invoked by reproduce.sh | p2.log, audit_f4_mechanisms_results.json, samples.log, samples.stdout |

**Boundary of the verdict.** Every actual first reset must be a pawn push, pawn takes knight, knight takes a pawn or officer, or rook takes knight. Fixed back-rank occupants cannot move otherwise. Sections 4–5 give an unconditional reduction to the outstanding categories in §1. For global pointwise equality it suffices to cover all remaining mating histories from both roots by the minimum-clock criterion or an alternative mate biography. To refute pointwise equality one must exclude *every* opposite-root biography of the mating placement. Neither the positive clock gap nor a failed corridor or late overflow is such an exclusion. The bin-count question is weaker still.
