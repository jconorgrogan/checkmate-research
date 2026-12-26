# A05 · Board-only checkmate symmetry and the Tier-1 castling cut

**Final hostile audit · Phase 3 · Turn 6 · Legal move graph unless stated otherwise**

**[O] The equality \(W(n,p)=B(n,p)\) remains unproved and unrefuted in this audit. [X] The submitted universal proof does not pass.** The castling-use reduction survives a precise correction. The first-exit and continuation arguments do not yet cover all its cases. **[C] The strongest new exhaustive result is exact pairing of all 1,198,792 direct short-castle landings in the enumerated minimum-zero Tier-1 stratum**, including every retained opposing right. No board-only mating vampire was established.

**[C] Scope of the green run.** The supervisor reports zero compiler warnings and exit status 0 for both programs. The synced logs show 128.457 s for C++, two threads, assertions enabled, default expansion, and python-chess 2.1.0. All 2,246 original residual events have matching certificates, plus 16 additional stripped mates. The primary unresolved file is empty. **[O] Two separate diagnostics still contain 53 projection misses and 352 mate-event misses.** Neither program requires those diagnostics to be empty. Section 8 gives a zero-rights construction for all 352 and a separate exact-rights construction for 320 of them. That leaves 32 at Kk and 53 at normalized Kq without an exact-rights resolution here. These hand arguments are separate from the machine run.

| Gate | Verdict | Decisive reason |
|---|---|---|
| 1 · No imported premise without audit | [T] reduction, [T[int]] Case A import, [O] global coverage | Neither P1–P3 nor a previous PASS label supplies an induction over exits. |
| 2 · Prose and theorem agree | [X] as printed, [T] corrected | Start the reduced path **after** stripping. Equality at an interior join must preserve the moves still needed, including the next castle and any immediate EP capture. |
| 3 · Try to break the proof | [X] specific lemmas, [C] bounded successes | A reachable one-starter Kk lock survives two plies beyond the first exit. A3 defeats the universal corridor. A4's full-state asymmetry disappears at the tested Kk projection. |
| 4 · Forced versus posited | [C] specified finite sets, [O] unrestricted claim | A count of placements, a legal predecessor, and a dual-start certificate answer three different questions. |

**Notation for evidence.** [T] means a deduction or explicit construction given here. [T[int]] means an implication relying on a named unclosed or externally imported result. [C] means finite computation, with the engine and domain specified. [X] identifies a false claim or invalid inference, with the scope of the refutation stated. [O] means unresolved. A failed search supplies no negative reachability certificate. The two raw logs are reproduced in Appendix A.

## 1. The proposition and the legal join

[T] Take \(s_W=s_0\) and \(s_B=\tau(s_0)\), the ordinary array with all four rights and opposite starters. Here \(\tau\) reverses ranks, exchanges colors and exchanges the turn, reflecting rights and the EP square. Use the four-field key \(x=(D,t,C,e)\) of placement, turn, castling mask and **effective** EP. Effective EP is absent unless a legal EP capture exists. Raw FEN, counters, repetition history and official draw adjudication are different objects. Masks `K,Q,k,q` have weights 1,2,4,8. Let \(R_W,R_B\) denote legal reachability, \(P=R_W\cap R_B\), and \(U_W=R_W\setminus R_B\), with \(U_B\) defined symmetrically. Use a subscript on these sets for a changed space. A "vampire" here requires one proved positive history and exclusion of the other starter in the specified space.

[T] Count distinct projected mating positions from White start, by winning color, total men \(n\) and pawns \(p\). Pairing every such mating key after projection is **sufficient** for the equality in each bin. Reflection then returns an opposite-winner mate in the same bin from White start. A failure of this particular pairing would not alone imply unequal counts, since unmatched contributions can cancel. Full-state counts cannot simply be summed after forgetting rights.

**[T] P2-02 Lemma 2.1.** Test mate before projecting. The last mover's king is safe and only the other king is checked. Its color determines the turn. Mate excludes legal EP, even if a mating double push wrote a raw target. Accordingly the *images of the mating sets* in placement, placement plus turn, and placement plus turn plus effective EP are canonically bijective. A fixed mate under color/rank reflection would require both kings checked. Equivariance is between the corresponding starter sets or on their union. Forgetting rights on full keys can be many-to-one. No castle can evade an existing check. An EP resource can change mate status on an arbitrary board.

[T] Exact equality in \(V_{\rm leg}\) is forward closed under a common suffix. Induct on the legal next move, noting that an inert raw EP field expires without effect. This covers promotions, checks, captures, castles and terminal moves. A pair of **projected** positions need not afford the same next move. A weaker join needs a separate suffix argument. For example, a shared placement with only `K` cannot justify copying a future Black short castle. All positive four-field certifications here preserve the **target** mask. Alternative histories need not use the same move order.

## 2. V9 and P2-02 · the exact reduction

### 2.1 Single-bit rook excursions

[T] The following table audits V9 Theorem 2.1 ply by ply for White first.

| Drop | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Q | b1c3 | b8c6 | a1b1 | c6b8 | b1a1 | b8c6 | c3b1 | c6b8 |
| K | g1f3 | g8f6 | h1g1 | f6g8 | g1h1 | g8f6 | f3g1 | f6g8 |
| q | b1c3 | b8c6 | c3b1 | a8b8 | b1c3 | b8a8 | c3b1 | c6b8 |
| k | g1f3 | g8f6 | f3g1 | h8g8 | g1f3 | g8h8 | f3g1 | f6g8 |

[T] The first two knights land on vacant squares. In rows 1–2 the rook takes the vacant knight square on ply 3, returns on 5 and its knight returns on 7. The other knight alternates on 2,4,6,8. In rows 3–4 the rook moves on 4 and 6, its knight on 2 and 8, the other knight on 1,3,5,7. All rook steps are adjacent. No line through a home pawn wall opens and none of the knight landings checks a king. Only the selected right falls, on ply 3 or 4. Placement, turn, parity and empty EP are restored. This holds for any incoming subset of rights at the array. For Black first reflect the row for the reflected bit.

[T/C] The endpoint identity composes in any order. The 16 deletion sets split by size as 1,4,6,4,1. At size two, deleting one bit of each color leaves exactly `Kk,Qk,Kq,Qq`. Deleting both bits of one color leaves the other color with two. Size three leaves `K,Q,k,q`, size four leaves zero. Python tested \(1+4+12+24+24=65\) ordered products per starter, with a legality, clock, mask, check and EP test after each ply. The empty product is included. Consecutive separate eight-ply strips are the construction here, independent of any optimized all-rights stripper in the pairer.

### 2.2 Which bits can be deleted?

[T] For a specific legal game \(G\), let \(A=C_{\rm used}(G)\) contain exactly the bits exercised by actual castles. At most one per color is possible. Prepend strips of a set \(D\) disjoint from \(A\). At the start of the replay and after every replay ply \(i\), placement, turn, raw EP and effective EP agree with \(G_i\) and the new mask is \(C_i\setminus D\). Ordinary right updates intersect with masks determined by the identical moving and captured pieces and squares. Attacks, self-check, ordinary captures, promotions, pawn doubles and EP tests do not require a right. Each recorded castle still has its own bit, rook, empty path and safe king squares. This proves the induction. An earlier terminal is impossible since the recorded next move remains legal. Deletion cannot add a reply to an original mate or stalemate. It can remove an alternative unplayed move.

[T] Taking \(D\) inside the **final** mask proves V9 downward closure. Taking \(D\) to be the complement of \(A\) also deletes rights naturally lost later without use. This stronger statement requires the move-by-move argument. On this latter replay the mask equals **exactly the bits still owed**. A later required castle could not have lost its bit earlier. A noncastle may not spend one. Each castle removes its own bit. The final mask is zero.

**[X] P2-02 Theorem 2.2 as worded.** The concatenation starts with `KQkq`. "Every state along G′" is false in all three cases. **[T]** Begin the cut at the returned array. Case A then has no rights, B1 has one bit until its castle, B2 has one per side, then one, then none. This is a reduction of witness games, not a partition of mate boards by uniquely determined biographies.

### 2.3 Case A and the zero-mask ambiguity

[T] \(R_{0,\rm leg}\) starts without rights and forbids castles. \(R_{\rm leg}^{(0)}\) starts normally and only requires zero **final** rights. The former embeds into the latter by stripping. The converse fails. In `Castle-C1` all pawns are home and White finishes with Kg1/Rf1 and both rooks. The c1 bishop remains boxed. The king and h-rook cannot exchange order on the confined back-rank segment by ordinary steps. The a-rook cannot cross c1, and no promotion could replace a rook. The fixture reaches the board by castling.

[T] A castling-free mating history projects directly to the no-rights start. Thus Case A requires only pairing of **no-castling mates**. An opposite no-castling history works in the ordinary legal graph, with an optional strip to force zero. This argument avoids P2-03's global nonmate exterior theorem and its Theorem 3 on histories using castles. P2-02 does separate these cases in its reduction.

[T[int]/O] The imported mate coverage remains a dependency. V9 Theorem 2.3 explicitly assumes the archived 32/31/30-man first-exit reductions and SA-19 Modules 1–6 (reported 1,032,428,620 targets), with the 720 `erasure/left` repairs. V6's interior computation and its 17,057,578-edge audit over 863,019 positions and 16,875 frames do not prove that the reductions cover every relevant history. M8 Theorem 4 is a World 1 **official no-castling** result, with a claimed 105-ply bound. Its stated FIDE domain alone cannot cover arbitrary legal-graph histories. A complete independent legal mate argument, or verified coverage and legal lifts for the imported reductions, would discharge Case A. The failure of a stronger exterior proof does not refute that weaker implication.

## 3. Why the same history argument fails under official draws

[T/X] The stripped replay is a legal-graph construction. Every strip adds eight nonzeroing plies, including moves that lose a right. With \(j=1,2,3,4\) blocks, the first original quiet ply reaching 150 is respectively **142, 134, 126, 118**. A mate on the threshold takes precedence. A pawn move or capture before it clears this particular penalty. A right loss does not reset the halfmove clock. [C] Python constructs a 149-ply quiet, check-free knight path without a repeated key and tests each cut after prefixing, obtaining the automatic draw at 150 without fivefold. The original cut is below threshold. This is a counterexample to preservation of playability, not to the existence of some shorter witness.

[T/C] A fresh single block has no repeated full key. In a product only adjacent mask epochs can overlap across a boundary, counting the shared endpoint once. For example, `Q` followed by `q` repeats the first block's plies 5–7 at the next block's 1–3. In reverse order ply 6 meets ply 2. Different wings do not produce these internal coincidences. Maximum multiplicity within the prefix is two. Across both starters the numbers with maxima one/two by length 0 through 4 were 2/0, 8/0, 16/8, 16/32, 16/32.

[T/X] Let \(L=\) `b1c3 b8c6 c3b1 c6b8` and \(S\) be the Q row. In \(L^3\) followed by `b1c3` the last placement and turn occur four times. With \(S\) prefixed there is a fifth occurrence from ply 5 of \(S\), now with the same mask. Also \(L^2 S L^2\) separates visits by loss of Q. Prepending \(S\) coalesces those epochs, reaching fivefold. Both examples are checked in Python. Monotonicity alone cannot prevent either collision. Erasing an exact loop can help in the legal graph but does not supply a general quiet-clock bound. An official lift must account for the incoming clock, the entire affected quiet epoch, repetition equivalence across joins, mate precedence and other applicable automatic endings. No such lift for arbitrary castle-using histories is certified here.

## 4. The patched cage and its boundary

### 4.1 Grammar, wall and parity

[T] In the Tier-1 predicate \(C_{\rm ext}^{+}\) used here the mask is nonempty, EP absent, and the nonmoving king safe. Both colors retain home b,c,d,e,g pawns, c-bishop and both rooks. The d-queen and f-bishop are home or absent, with the additional guards in `cage_plus.hpp`. A side with rights has its king on e. Without rights the f-pawn and f-bishop must be home and the king can also use d if the queen is absent. Loss of the f-bishop requires the short right in this predicate. Rooks are home or on their allowed adjacent tracks, subject to pawn locations, rights and occupied sealed corners. This is a static predicate. Satisfying it supplies no history.

[T] Regime I admits a home outer pawn, one straight single, or one or two successive diagonal knight captures with no return to the origin file. The complete White endpoint grammar, with the number of captures as subscript, is

| Origin | 0 | 1 | 2 |
|---|---|---|---|
| a2 | a2, a3 | b3 | c4 |
| f2 | f2, f3 | e3, g3 | d4, **h4** |
| h2 | h2, h3 | g3 | f4 |

[T] Reflect ranks for Black, including **h5**. The board edge or a home-file return excludes the other second steps. For each side cap total captures at two, reject occupied-square collisions and require the corresponding number of enemy knights missing. The counts are 8, 16 and 24, totaling 48 distinct outer masks. At two captures there are 16 same-pawn cases and 8 split cases after rejecting the g3 collision. A doubled h-file can occur. The f-to-h biography here leaves the original h-pawn at home or one step out. An h-pawn returning to its own file is a different test. This proves completeness **within the grammar**, with no further missing A/F/H endpoint. It says nothing about pairing histories that violate it.

[T] The h4 pawn attacks only g5, absent from the opposite two-capture landing set c5,d5,f5,h5. Reflect for h5. Thus no extra Regime II meeting is introduced. Regime II has no knights and one fewer outer pawn. In White orientation either the a-pawn finishes on d5/d6 and Black's f-pawn is gone, or the f-pawn finishes on c5/c6 and Black's a-pawn is gone. The four other outer pawns have their two on-file choices. This gives 64 layouts plus their reflections, hence \(48^2+128=2,432\) outer layouts before frame restrictions.

[T] On the new internal f–g–h capture the moving pawn's rank parity and turn cancel. In the implemented XOR the white h4 victim contributes zero. On h5 the victim's light-square term cancels removal of the black g6 correction. The other terms are knight-square colors, shifted rook parity, kings on d, pawn rank displacement and corrections at White b3 and Black e6/g6. No castling-mask term exists. [C] F2 identified 3,840 anomalous old X6c edges, including 3,456 with the reported reversible cycles. A05 patches the predicate and return classifier locally. The old 44-record totals are not totals for this predicate. [O] The grammar calculation does not establish P1, P2 or P3 globally.

### 4.2 No reachable mate inside

[T] The fixed walls box the surviving sliders. A rook on b or g has an inner pawn in front, and an outside-file rook cannot check the d/e king through these walls. The allowed advanced pawns cannot check that king. At e1 the only available checking knight squares are d3 and f3, since c2 and g2 are occupied. A sole checker is taken by the e2 pawn. At d1, b2 and f2 are fixed and the d2 pawn takes a sole checker on c3 or e3. These captures expose no line to the king. Reflect for Black. Two knights checking at once cannot arise by a legal last move. Knight attacks cannot be uncovered by moving a screen, and even a promotion creates at most one new knight attack. The stationary knight would already have checked the nonmoving king. The start is not such a position. This proves the no-reachable-mate claim independently of any census.

[C] The C++ all-static count forces both checking origins and tests king escapes geometrically, with periodic engine assertions. It finds **4,376,500** static mates, all excluded by the argument above. Separately, the expanded rows found exactly ten, in Q/Qk/Kq/Qq with counts 3/2/3/2. All ten FENs appear in Appendix A. Python verified mate, both attackers d3 and f3, and persistence of check after deleting either one. Python did not enumerate 4,376,500 mates. The zero `stale` and `phiBad` counters refer to expanded states and their tested internal edges.

### 4.3 Castles and the remaining exit classes

[T] A first direct castle from the cage can only be short. The fixed c-bishop blocks the long side. White needs `K,Kk,Kq`, Black `k,Kk,Qk`. The short-side bishop must be gone, f/g vacant, e/f/g safe. An enemy knight on the rook square before castling is incompatible with the rook. The e and h squares are empty immediately afterward. The walls preclude the castle itself checking the enemy king here. An attack on h1 by Nf2 is possible, while Ng3 also attacks f1 and forbids the castle. An unobstructed h8 rook can attack h1. A bishop on f3 is outside this predicate. Long castles and terminal castles require a prior departure from the cage.

[T[int]] On a suitable opposite-turn history, a quiet reversible defending rook shuttle and a safe corner can permit the five own moves `g1h1 f1e1 e1g1 g1f1 h1g1` interleaved with waits. This requires the actual history, legal interleaving, safe squares, and retention of the opposing right. The `safeLocalOnly` column is a geometry count. It does not construct those histories.

| Bucket | Implication for a reduced first exit before the first required castle |
|---|---|
| X0, X2a/b/c/d/x | [T] A noncastle spending the last owed bit, or a noncastling mate ending play first, cannot be on this replay. Counting them is diagnostic. |
| X1 | [C/O] Exact strata below. For other sources prove a join or continue with the updated obligation. |
| X3a, X3b with/without EP, X3c | [O] Check live/dead sliders, L2/L3, both seal orders, loss of the last free knight, and EP at the actual ply. The Regime II subproblem is covered below. |
| X4a/b, X5a/b | [O] Track knight and outer-pawn captures of inner pawns, double pushes and compressed singles. L1 can occupy a needed origin. |
| X6a/b/c/d | [O] Both push/capture orders, true file returns, guard breaks and L5. The patched f–g–h edge is internal when guards survive. |
| X7a/b/c, X8a/b/c | [O] King escapes, f moves, last-right changes, rook tracks and unsealing. Discard only transitions incompatible with the owed bits. |
| X9a/b, X10a quiet/check, X10b/c | [O] Include bishop releases before long castles, knight deaths of either color, L4, missing rooks, and checking outer-pawn captures. A noncheck-only analysis loses cases such as V7 Fam5. |

[O] These labels organize the search. They do not prove the assembler total. In particular an apparently mobile parent can lose its last shuttle on the exit, or only the wrong side can move. The census tests scarcity on **both** sides.

## 5. Exact scope of the Turn-5 computation

### 5.1 Static enumeration versus constructive reachability

[C] Regime I is counted White to move. Reflection supplies the other orientation and reflects the mask. Fix a frame and a legal White knight subset excluding checks on the nonmover. If \(E\) is the remaining square set, \(M\) the still mandatory seal squares, and \(b\) the Black knight count, the count is \(\binom{|E|-|M|}{b-|M|}\) when feasible and zero otherwise. Further exclusions count short-castle path occupation and attacks. This is a static superset of reachable placements. No multiplication of the following counts into numbers of reachable games is justified.

| Mask | Static WTM | In check | H45 | Direct O-O | Geometric GOE mates | Minimum-zero expanded |
|---|---:|---:|---:|---:|---:|---:|
| K | 2,513,554,425 | 190,703,225 | 1,856,950 | 821,363,725 | 438,050 | 242,096 |
| Q | 1,186,956,685 | 91,243,475 | 902,100 | 0 | 412,800 | 92,350 |
| k | 2,593,040,900 | 270,189,700 | 2,073,950 | 0 | 1,332,900 | 232,976 |
| q | 1,225,136,110 | 129,422,900 | 1,009,100 | 0 | 648,350 | 88,330 |
| Kk | 3,122,266,912 | 235,107,840 | 4,693,280 | 1,029,481,776 | 533,960 | 2,090,752 |
| Qk | 1,477,805,048 | 112,735,520 | 2,285,680 | 0 | 505,160 | 951,456 |
| Kq | 1,477,826,488 | 112,756,960 | 2,285,680 | 484,304,684 | 259,740 | 953,504 |
| Qq | 698,920,212 | 54,035,000 | 1,112,760 | 0 | 245,540 | 434,512 |

[C] Total **14,295,506,780**. The mobility metric counts quiet, nonchecking, rights-preserving in-frame destinations with multiplicity for each color, taking their minimum. It is a structural filter, especially on checked rows, not the number of legal check evasions. Each enemy knight can occupy at most one distinct nonking destination. The scan retains a side with at most \(2+\#\) opposing knights such destinations before opposing occupancy, then computes the exact implemented metric including king targets. The second pass skips overlaps. Check flags have their own column. Minimum-zero includes **105,620** flagged checks. A castle is legal only out of check.

| Minimum | Static classified | Expanded | Exit occurrences in expanded rows | Unknown labels |
|---|---:|---:|---:|---:|
| 0 | 5,085,976 | 5,085,976 | 86,481,380 | 0 |
| 1 | 101,861,674 | 1,337,327 | 22,795,148 | 0 |
| 2 | 284,366,380 | 1,546,149 | 26,273,059 | 0 |

[C/O] The last table sums `a05_census.tsv`. The default also expands both-sides-at-most-two cases and samples other near-starved rows. Larger minima have no general edge expansion here. **Classifying all 86,481,380 minimum-zero exit occurrences does not pair them.** Only the separately specified constructions certify pairing. The checked share of any uncovered stratum still needs analysis. The optional `--full` widens near-starved expansion and probes, without exhausting arbitrary higher mobility.

### 5.2 Exact minimum-zero X1 certificates

[C] For each of eight survival patterns of Qd1, Qd8 and Bf8, build literal two-starter post-O-O histories at both turns with all pawns home, four knights, White Kg1/Rf1, and each retained Black mask `-,k,q`. Index a reversible knight tree by turn and the two sorted squares per color. Check the tree edges. The extra Black right commutes with quiet knight moves. Retract a candidate to a tree node, including legal pawn uncaptures and rook/king returns, verifying each step forward with equality of the resulting key. The shared tree plus checked suffix is the certificate. It does not require independent full replay of every tree path.

| Before O-O | After | Paired / candidates |
|---|---|---:|
| K | – | 74,648 / 74,648 |
| Kk | k | 772,192 / 772,192 |
| Kq | q | 351,952 / 351,952 |
| **Total** | | **1,198,792 / 1,198,792** |

[C] Overlapping flags in `a05_star.tsv` give 12,800 attacked h1, 587,216 without the tested Black rook shuttle, 206,878 with a seal, 132,080 H45, and 9,600 with Nf2. White-zero and Black-zero flags occur 654,648 and 544,464 times. The 1,628 prior misses had Na1 and the other White knight on a8/h7/h8/g8 in 668/544/392/24 rows. Retracting the b3 obstruction and freeing the other knight's entry before spending moves on rook waits closed all of them. Python checks their original castle edge and replays their complete dual histories. A post-state certificate does not prove every static source reachable.

### 5.3 Knightless regimes

[C] Every source below was built from a starter. The two histories for a successful exit may take different routes. In Regime I the original source replay is reused with each legal last edge, and the alternative is replayed. H45 counts exits **from frames with** f-origin H4 or H5, not that many instances of the capture itself.

| Domain | Built / enumerated | Exact target tests |
|---|---:|---|
| Regime I (0,0), WTM | 48,400 / 48,400 | 841,480 exits, including 376,040 H45 and 15,400 O-O. Unbuilt, misses and O-O misses all zero. |
| Regime II, White meeting-pawn orientation, both turns | 9,600 / 9,600 | 1,600 direct O-O, 166,080 other non-EP exits, 4,800 active-EP landings and all 104,720 replies, including 4,800 EP captures and 800 castles. Both miss counters zero. |

[T/C] The Regime II count **270,800** is 166,080 other exits plus 104,720 replies. With the separately counted 1,600 direct castles the total is **272,400** tested exit/reply events before mirrored extras. The 4,800 Fam1 landing keys are nonmates. The proof pairs **after each reply**, without asserting dual reachability of the EP-bearing intermediate. For a non-EP reply one can build with a displaced rook and return it between two singles. That implementation loses EP and cannot support an EP capture. The capture reply has a separate construction. Exact keys are required after either kind of reply. A white pawn on c5 with `Kq` and Bf1 gone permits immediate O-O during the EP window. The two possible doubles and \(20\times20\) frame choices give 800 canonical castle replies. A d5 meeting pawn uses Q and cannot add this White castle. Reflection covers the opposite direction. These counts overlap other audits.

## 6. A counterexample to the Tier-1 depth bound

### 6.1 The forced starter

[T/X] In this White-first line the parenthesized eight plies are optional. They take the f8 bishop and return the two moving knights to the same squares.

```text
b1a3 b8a6 a1b1 a8b8 a3c4 a6c5 c4b6 c5b3 b6a8 b3a1
g1f3 g8f6 f3d4 f6d5
( d4e6 d5f6 e6f8 f6d5 f8e6 d5f6 e6d4 f6d5 )
d4c6 d5c3 c6a5 c3a4 a5c4 a4c5 c4b6 c5b3
c2b3 a7b6 a2a3
```

The rook steps themselves remove both queenside rights. On the reduced replay the first exit is `c2b3`. The optional version reaches

```text
Nrbqk2r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk -
```

[T] All 16 pawns survive. Home pawns cannot have moved, so the indicated captures c2xb3 and a7xb6 and the a3 push are forced. Each missing knight died at the corresponding pawn landing. The optional missing f8 bishop was boxed by e7,g7 and could only die at home. No promotion or other victim is available. Kk freezes the kings and both h-rooks.

Retract up to restoration of c2. While b3 is occupied, the Black knight on a1 cannot retract via b3, and putting it back on c2 would already check the nonmoving White king. Black's b8 rook is blocked by a8,c8,b7. Black's other sliders are boxed. The only available Black retraction is a7xb6. The first White retraction cannot release Na8 through occupied b6 or c7, nor Rb1 through occupied a1,c1,b2. If White does not first undo c2xb3, Black must restore a White knight on b6. White then has to restore c2. Simply moving that restored knight back leaves a8 occupied and no next Black retraction. The one preliminary White move cannot be a queen excursion, since before c2 moves the queen cannot leave d1 and it would have to return. No other officer excursion fits. The no-a3 White-to-move version begins the retro with a7xb6.

At the cut the preceding play is confined to knights, a-rooks and the permitted pawn steps. With c2 home, the d1 queen is boxed. The optional f8 loss is by knight. If b6 is already sealed, Na8 had to arrive via b6 before the capture. Black's a-rook could not use the a-file to pass the pawn. Each a-rook's corner-to-leaf displacement has odd length on the allowed track. Together they contribute even parity. Knight moves toggle square color. The initial four knight colors XOR to zero, as do the two survivors a1,a8 and the two death squares b3,b6. Thus the knight total is even. The two forced pawn captures and optional a3 push determine total parity, even before a3 and odd after it. With the stated turns only White can have started. In particular a putative opposite history cannot use a castle or promotion to escape this cut.

[C] The specialized Python retro visited seven keys for the all-live pre-a3 test with one cut at depth 2. Each post-a3 test visited 23, with cuts at depths 1 and 3, all reporting parity 0. These small numbers belong to the specified conservation cut. They are independent of the capped general search. The optional version has the legal move `e8g8`. The all-live version has no such immediate castle.

[T/C] With f8 absent, append `e8g8 g2g3 h7h6 f1g2 h6h5 e1g1`. Both bits really are used. The first castle has an exact opposite history retaining K in `D2_seal_OO`. The opposite line reverses early move pairs, takes on b6 before b3, castles before a3, then interleaves Black's five moves with two Qd1–c2–d1 waits. The two-castle continuation is `D2_both`. Thus a one-starter **nonmate** survives two plies after the first exit, even in the actual two-owed-bit problem. Calling the completed seal depth zero still leaves the unpaired a3 child. This disproves P2-05's D0-only and no-depth-at-least-two claims. It supplies no unpaired mating board.

### 6.2 What the larger seal tree establishes

[C] The 1,280 static roots use the Kk a8 seal or the Kq h8 seal, with the opposite orientation by reflection. In Kk vary four home-slider survival bits, five optional outer pushes and both turns. In Kq retain Bf8 and the f7 pawn, with eight slider choices, sixteen push choices and both turns. These roots use one knight survivor and one pawn victim per color. The exact two-knight-sacrifice H4/H5 biography cannot coexist with that same Regime I material. Other later histories are not excluded.

| Preceding plies | Paths | Paired next castles / total | Of which second castles | Paired mates / total at this depth |
|---:|---:|---:|---:|---:|
| 0 | 1,280 | 576 / 576 | 0 | 0 / 0 |
| 1 | 24,128 | 10,272 / 10,272 | 256 | 0 / 0 |
| 2 | 432,448 | 145,152 / 145,152 | 3,584 | 0 / 0 |
| 3 | 8,510,920 | outside depth limit | | 320 / 320 |

[C] All **156,000** castle events and **320** mates have exact pairs. These are paths with multiplicity. The computation does not require every static root to be reachable or every noncastling child to pair. It enumerates the legal branches, skipping further mate tests only on nonchecking final plies. A paired first castle permits the common continuation. Otherwise the constructor castles before sealing, stages the knights and displaced rooks, and interleaves the setup with final deployment. The 576 former misses split into 320 `b3b4 a1b3 e1g1` and 256 reflected `b6b5 a8b6 e8g8` schedules. An opposing knight wait around a rook step allows the rook to return after unsealing. In the 16 `d1c2 f7f6 c2g6#` cases the h8 seal is delayed, the Black rook uses h8 and g8, and the queen can go through d3. Both Kq and stripped zero were certified. No conclusion about a fourth ply follows.

## 7. Hostile tests and what previous searches missed

**[X] P2-02's 750-board hunter.** In `p2_02_castling_vampire_hunter.cpp` around lines 488–545, the two starting keys are asserted equal **before** the search. The same suffix is then replayed from both. This guarantees pairing by construction. The 750 boards remain positive examples, with no power to exclude a vampire. Its 584 statistic uses `sp.used_castling || last_is_castle` on the first globally retained occurrence. It does not inspect intermediate castling. F7 and F10 mark pre-castle positions as already castled. Sample rows 26 and 38 labeled `POST_CASTLE` retain Q or K, with rook mates available instead of castling. The 200 final-castle counter is family-local before global deduplication. No corrected aggregate is inferred.

[X/O] The three P2-02 Mech-E searches reached 50,000 expansions with 336,089, 29,674 and 36,595 queued, with a separate depth-six limit. The seven-state Python result concerns the all-live target. A success message is no legal castle replay. An argument using the captured f1 bishop after castling, or treating Qd1–c2–c3–d3 as a closed cycle, fails. A noncastling mate before either required castle is incompatible with B2.

**[X] P2-02 V13 claim.** Absence of a castle in the supplied history does not imply absence of a legal castle now. The board-only inputs `remaining-pawns.txt` and `six.txt` were tested with rights set to zero. The 108 one-parent continuations are a filter on 187 rows. The figures 337+45+36+108 give 526 before separate board inputs. No exhaustive Tier-1 boundary follows from the "550" label.

[C] A05 replayed all 88 P2-05 ledger histories. Of them 34 are Tier 1, with 764 first replies. The two-ply scan found no castles or mate descendants. Python read V13 counts F/E/C/P/S = 465/44/187/24/6 and included L2d and L5 tests, giving 624 distinct family/key entries before projection. Testing nonempty Tier-1 submasks gives L1/L2a/L2b/L2c/L2d/L3/L4/L5 = 772/72/52/242/7/24/24/24. On 31,710 legal edges it found zero castles and zero mating replies. Single projected predecessor counts for L1/L2a/L2c were 512/0/132. The five selected ledger retros visited 2/7/7/9/12 nodes and reported only parity-0 cuts with multiplicities 1/1/1/4/1. Static submasks and local parents alone prove neither starter exclusion nor that the whole pocket boundary pairs.

**[C] A05 hunter.** Nineteen seeds enter with a White history, no castle so far and a Tier-1 mask. The selection stage does not require a pair. The Kk proof above gives genuinely one-starter controls. Some other seeds are stress fixtures. Selection uses up to 13 plies, a beam of ten per castle count, up to three probes per category per seed and additional scripted routes. Checks, captures, promotions, EP and castle proximity affect priority. The search logs 83,103 edges, 852 castle arrivals among newly seen keys per seed, and two post-castle mates. The 108 probes include scripts. The table counts probes, not all 852.

| Castles | Nonmate paired | Mate paired |
|---:|---:|---:|
| 1 | 65 | 4 |
| 2 | 37 | 2 |

[C] All 108 paired. The L2 `Qxe7#` target retained q. On the last `Kk_D2_dead` miss, `a1c2 d1c2` left the correct board with the wrong turn. Appending `g8h8 c2d1 f8e8 d1c2 e8g8 c2d1 g8f8 d1c2 h8g8` restored every man, kept K and reached White to move. Neither a turn edit nor a mask edit is counted as a move. Some successful repairs use known histories after selection. This is adversarial testing of a finite list, not a blind universal solver.

[C] The 34 fixtures include both wings, terminal castles, open h-file, Nf2, promotion, active EP, H4/H5, and A3/A4 regressions. There were 156 castle mutants, 45 mating, with 183/183 one-history tests successful including base games. All 14 first-castle checkpoints of the tested double-castle games paired with the next bit intact. A first-castle certificate can be reused through a legal suffix.

## 8. A4 cross-audit and the separate diagnostics

### 8.1 Full-state vampires under projection

[C, attributed] A4 reports E31 15,170 W versus 15,167 B, difference +3, and locked GX 3,017 versus 2,914, difference +103. Its Rb1 correction adds 4,816 double checks. These are specified full-state domains. Failure of the proposed switch involution or an odd difference on a partial domain is not a board-only count obstruction. A05 checks the exported positive histories and constructs projected pairs. It does not rerun A4's entire negative retrograde classification.

[C] Normalize the **mating** color to White, reflecting the game and starter where needed. Original `Kkq` becomes `Kk` or `Kq` by removing one defending right. The mirror of `Kq` is `Qk`. A05 lifts the prefix to the opposite starter with reversible waits, attempts `c2xb3` and a five-move queen excursion with defending shuttles, frees knight obstructions when possible, verifies the join, and copies the suffix. Failure of those schedules is not an impossibility proof.

| A4 export | Rows | Normalized Kk paired | Normalized Kq paired | Kq open |
|---|---:|---:|---:|---:|
| Mode 0 · Ra2 E31 | 10,047 | 10,047 | 10,029 | 18 |
| Mode 1 · Rb1 E31, including double checks | 20,290 | 20,290 | 20,255 | 35 |
| Mode 9 · locked GX, mobile light bishop | 5,931 | 5,931 | 5,931 | 0 |
| Total | 36,268 | **36,268** | **36,215** | **53** |

[C/T] This is 72,483 successes in 72,536 exact projection tests. All 36,268 have Kk pairs, hence also zero-rights pairs by stripping both starts. All supplied original games were castling-free. The zero-rights implication is a deduction, not a second run of 36,268 games. The 53 failures are at **normalized Kq**, 8 W and 10 B source rows in mode 0, 17 W and 18 B in mode 1. In the normalized final arrays the attacking knight on g8 obstructs the short rook track. This observation does not prove a history obstruction. They remain open only at the stronger projection tested. No general Tier-2 exclusivity follows.

[C] The 20-ply flagship is

```text
N1b1kb1r/rp1ppppp/pp3n1n/8/8/5PqP/PPPPP1P1/R1BQKB1R w KQk -
b1a3 a7a6 a3c4 a8a7 c4b6 b8c6 b6a8 c6e5 g1h3 e5g4 h3f4 g4h6 f4d5 g8f6 d5b6 c7b6 f2f3 d8c7 h2h3 c7g3
```

[C] `A04_Ra2` and reflected checks certify the zero-mask mate and its mirror. In the original orientation both Kk and Qk versions pair. Their reflected versions have Kk and Kq. The pre-capture Ra2 placement can be internal. The later c-pawn departure violates the fixed wall.

### 8.2 Additional Ra2 roots

[C] `ra2.inc` uses Kk, a3/Ra2, Na8 and black Na1, c2xb3, and either ...a7xb6/Rb8 or ...a6/Ra7 and ...c7xb6. Vary d/f home-slider survival for both colors, f/h single pushes for both colors, and the turn. Each family has \(2^8\cdot2=512\) **static** roots outside the cage. Explicit certificates `Ra2_inside` and `Ra2_released` demonstrate an actual legal castle before and after both c-pawn captures, preserving k at the join.

| Family | Immediate castles paired | Castles after one ply paired | Mates at plies 0–2 | Mate events paired at ply 3 |
|---|---:|---:|---:|---:|
| Ra2/Rb8 | 256/256 | 4,544/4,544 | 0 | 136/136 |
| Ra2/Ra7 | 256/256 | 4,480/4,480 | 0 | 576/928 |

[C] All **9,536** counted castles paired. The 10,600 TSV rows also contain 1,064 mates, 712 machine-paired. Python checked every event edge sequence from its listed root. It does not turn a zero hit flag into a starter exclusion.

**[C/O] Correction to the execution summary.** The 352 rows with flag 0 are 352 distinct four-field targets from 32 roots. Exactly 176 end in `d8c7 … c7c1#` and 176 in `d1c2 … c2c8#`. All local routes are castling-free. In each direction 144 retain Kk and 32 lose the defender's short right through an ordinary rook or king move. Thus 288 end at Kk, 32 at k and 32 at K. These are **not** 352 Kk endpoints. Example from the first direction:

```text
N1bqkb1r/rp1ppppp/pp6/8/8/PP6/RP1PPPPP/n1B1KB1R b Kk -
d8c7 d2d3 c7c1
N1b1kb1r/rp1ppppp/pp6/8/8/PP1P4/RP2PPPPP/n1q1KB1R w Kk -
```

[O] The exact target-mask pairing of these events remains unestablished by the run. The specialized `mateLine` tries to hold back a defender's outer single. In the missed roots the defender's a-pawn advance is already needed for Ra2 or Ra7, the rook occupies the home pawn square, and the defender's f/h pawns are home. The method has no candidate of that type. The flag is especially weak evidence here.

### 8.3 A separate zero-mask construction for the 352

[C] Inspection of the missed roots, reflecting the `c2c8` direction, gives exactly the following 16 Black-to-move templates. Start with the example root above. Independently delete Bf1 and/or Bf8 and advance either or both of Black's f7,h7 pawns by one. White Qd1 is always absent, Black Qd8 present. No other root variation occurs. The 16 reflected templates give the other direction.

[T] The following construction pairs every such **root at zero rights**. It is a hand proof, outside the Turn-5 machine counters. Start from either array after removing all rights. For each required deletion play the listed knight route out and retrace it, taking the boxed victim at the far end. The other color repeats the given two-step wait on its own turns. Each route has even length in that color's moves. Interleave starting with whichever side is to move, so the block restores that same turn.

| Victim | Outward route, then reverse | Other side's wait |
|---|---|---|
| Qd1 | b8–a6–c5–e4–c3–d1 | g1–f3–g1 |
| Bf1 if absent | g8–f6–e4–g3–f1 | b1–a3–b1 |
| Bf8 if absent | g1–f3–e5–g6–f8 | b8–a6–b8 |

[T] The routes avoid their waits, never attack the opposing king and leave the pawn walls intact. The missing home pieces therefore do not expose either king. Now play the following two lists in parallel, one move per side per round, still using the current starter first.

```text
W  a2a3 a1a2 b1c3 c3a4 a4b6 b6a8 g1f3 f3e5 e5c4
B  a7a6 a8a7 b8c6 c6a5 a5b3 b3a1 g8f6 f6e4 e4c5
```

[T] The rooks leave before the enemy knights enter the corners. The paths have no shared landing or checking step. Play each prescribed Black f/h single now. If White is to move before such a single, enclose it between `c4e5` and `e5c4`. Neither jump checks e8, the pawn can attack the knight without preventing its return, and f6 has been cleared. Each prescribed single changes the turn at the end of its block. From the resulting turn interleave White `c4b6 c2b3` and Black `c5b3 c7b6`, preserving that order within each color. Either starting order works since both knight landings precede either capture.

[T] This yields the required placement with the two starting histories on opposite turns. Keep the Black-to-move one. On the White-to-move one play

```text
h1g1 d8c7 g1h1 c7d6 h1g1 d6e5 g1h1 e5c7 h1g1 c7d8 g1h1
```

[T] The c7–d6–e5 ray is clear, e2 shields e1, and the h1 rook has an unobstructed g1 step with no right to spend. The odd-length sequence restores the placement, switches the turn and leaves EP empty. Both histories now have the same four-field zero-mask root. Append the recorded three plies. Every recorded move is a noncastle, so removal of unused rights preserves legality and mate. Reflect the construction for the other 176. **This proves the board-only conclusion for these 352 rows without assuming SA-19.** It deliberately spends the defending rook right and provides no general full-rights pairing proof. No additional 352 Python or C++ certificates are claimed.

### 8.4 A stronger exact-key construction for 320 of the 352

[T] One can delay the corner knight instead of moving the h-rook. The following deduction is **additional to the run**. Work in the Black-mating orientation of §8.3. Retain Kk at the array. Use the same deletion blocks. Instead of the nine rounds in §8.3, use these ten, with either starter:

```text
W  a2a3 a1a2 b1c3 c3a4 a4b6 b6a8 g1f3 f3e5 e5c4 c4b6
B  a7a6 a8a7 b8c6 c6a5 a5b3 g8f6 f6e4 e4c5 c5e4 e4c5
```

[T] The two knight pairs end on a8,b6 and b3,c5. Black has left a1 empty. The rooks are on a2,a7. As before, both lists avoid the opposing king's checking squares and the other color's landing squares. Now execute the required subset of Black's f7f6 and h7h6, then c7xb6. Before each of those Black steps, if it is White's turn, toggle Ra2–a1 or Ra1–a2 once. The a1 square is attacked by Nb3 but a rook can occupy it. Neither rook square is on the Black king's line. After c7xb6 it is White's turn.

* If the rook is on a2, play `a2a1 d8c7 a1a2`.
* If it is on a1, play `a1a2 d8c7 a2a1 c7d6 a1a2 d6e5 a2a1 e5c7 a1a2`.

[T] Both orders now give exactly the same Black-to-move position, with Qc7, Ra2, Black knights b3,c5 and White pawn c2. The queen moves on the same clear ray as in §8.3 and e2 still blocks check. No h-rook or king has moved. For a missed route `d8c7 M c7c1`, finish instead with

```text
b3a1 M c5b3 c2b3 c7c1
```

[T] The admissible middle moves in the missed set are `d2d3 d2d4 g2g3 g2g4 h2h3 h2h4 a3a4 a8b6 h1g1 h1f1 e1f1`, with the last two only when f1 is vacant. For `a8b6` the black pawn has already arrived and is captured. None uses c2, b3 or c5. The only king step f1 is safe from Na1, Nc5 and Qc7, and Nb3 does not check f1 or e1. The other moves leave e1 safe. After `c5b3 c2b3` the board and castling rights are precisely those before the recorded final queen capture. Any inert raw EP square from a double has expired and none of the doubles has a legal opposing EP capture there. The route preserves Kk until the original middle move, which drops K in exactly the original cases. The final move therefore gives the same exact legal mate key. Reflection gives the other direction.

[C/T] The middle-move counts in the Black-mating half are 16 per listed move except 8 each for `h1f1` and `e1f1`, totaling 160. Reflection adds 160. Thus **320 of the 352 machine misses have a direct exact-key argument**, including the 64 single-right endpoints. These schedules have not been added to the remote replay totals.

[O] The excluded middle move `b3b4` needs the white pawn already on b3. Its mirror is `b6b5`. Each occurs 16 times. The remaining **32 exact Kk** cases have the §8.3 zero-mask argument. Their exact-rights status requires another construction or a genuine exclusion proof. All 352 remain recorded as misses in the unchanged machine ledger. No theorem about arbitrary Ra2 continuations is inferred.

## 9. Prior proof packages · disposition

| Source | Finding and scope |
|---|---|
| [P2-02](../phase2/p2_02_board_only_wb_repair.md) | [T] Lemma 2.1 and corrected replay. [X] Whole-prefix quantifier, circular use of the 750-board search as negative evidence, 584 labeling and V13 coverage. [O] Its structural exhaustion remains unproved. |
| [P2-05](../phase2/p2_05_16_clan_taxonomy_and_parities.md) | [C] Positive ledger replays stand. [X] D0-only and universal depth limit. [O] Empty-cell and clock exclusions do not follow from the named templates. |
| [V9](../vampire_parity/v09_board_only_and_fixed_points.md) | [T] Theorem 2.1 legal downward closure. [T[int]] Theorem 2.3 expressly conditions on archived first-exit coverage. The fixed-board obstruction does not apply to mates. |
| [P2-03](../phase2/p2_03_cr0_and_board_stm_completeness.md) and [V6](../vampire_parity/v06_cr0_vampire_cage.md) | [X] Universal procedural claims, corridor proof of Theorem 3 and pure same-turn reflection. [O] The resulting mathematical equalities have not thereby been disproved. |
| [F2](../fide_75_universal/f2_p3_7axis_partA.md) | [T] The f-to-h endpoint is required and completes the stated syntax. [C] Its specified slices remain separate evidence. [O] No lift from those slices to every Tier-1 exit. |
| [A3](a03_astra_hostile_audit_cr0_odd_parity.md) | [X] Specific obstructed maneuvers and code coverage. [C] All 119 flags dispositioned, including 94 successful alternative pairs. |
| [A4](a04_astra_psi_and_vleg_checkmate_audit.md) | [X] The full-state switch proof fails on the reported domains. [C/T] All exported E31 and locked GX rows pair after Kk projection and hence board-only. [O] The stronger normalized Kq test misses 53. |

**[X/O] P2-05 §4.** Restoring a right is not a change of the parity formula. A legal reverse step still needs a reachable parent from the required starter. Counting only Black knights as possible blockers ignores White occupancy. A color difference between hypothetical victim squares is useful only with realizable histories for both timings. A castled Kk history can end with K or k. A two-right survivor in a named mechanism does not exclude another mechanism. The original ledger's comparison omitting EP, its four capped deep searches and two OP033 exit-level arguments do not constitute exhaustive exclusion. A05 explicitly checks legal keys on replay. P2-02's reported absence of unprojected Tier-1 masks in 1,809,060 non-EP V7 rows does not decide the same placements after a mask change.

**[C/X] A3 and P2-03.** A3 reports 56,122,368,930 directed no-castling boundary edges across both starters by symmetry and its census assumptions. Program 1's 59,400 two-seal, 15,180 opposite-orphan and 26,977 prioritized tests total 101,557 invocations. Even the ratio of invocations to edges is below 0.0005%. It is not a distinct-edge coverage fraction. The program samples placements and selects the first exit. Header failures comprised 84 reachable first exits and ten games. A3 resolved 94 legal-key pairs, 13 raw-none pairs and 12 known asymmetric raw fibers whose legal bases pair. All 119 records have dispositions. Reporting 119 identical raw-field pairs would be incorrect.

[T/X] The queenside script requires `c1b1` after the castle. In

```text
d2d3 b7b5 c1e3 b5b4 d1d2 b4b3 b1c3 b3a2 e1c1
```

the a2 pawn attacks b1. It cannot move or be captured in an exact reversible return. Reflect for a7 and b8. A3's G19 leaves `r1bqkb1r/pppppppp/8/8/7N/n7/PPPnPPPP/2KR1BNR b - -`. Both Na3 and Nd2 attack b1. One quiet relocation leaves the other attack. No interposition stops a knight. A legal castle vacates the origin and rook corner, so an extra occupant there at that instant is not the problem. The return square can be attacked. The `castle_check` and `castle_mate` tests also preclude an arbitrary turn flip or subsequent cycle. They need not satisfy a more restrictive no-earlier-opening hypothesis. G19 supplies the no-double-push obstruction. In `Castle-C11`, h2 still blocks the supposed open h-file. A05's `open_h` really clears it. The bounded relay requires legal swaps, a legal wait through each collision, retained future rights and eventual restoration. No total induction establishes them. A3 also reports continuation after unequal boards in the B3 swap loop. Positive exact endpoint comparisons remain valuable.

[T/X] For V6 §4.4 play `b1c3 b8c6 c3b5 c6b8 b5d6`. Black is checked. Reflecting ranks and colors while **keeping Black to move** leaves the nonmoving White king checked. The genuine turn-exchanging reflection is legal. A05 independently reproduced this and the pawn blockade in both engines.

## 10. What would complete the theorem?

1. **[O] Case A.** Establish coverage specifically for castling-free reachable mates in the legal graph. If using the archived reductions, prove coverage of their cases and legal transport to the whole mate suffix. For [M8 Theorem 4](../math_pincer/m08_fide_draws_parity.md) separately check the World 1 premises, including dead sliders, primary and opposite-side immobilization, check evasions and EP. The stronger P2-03 exterior and Theorem 3 are avoidable.
2. **[O] First exits.** Cover reachable Tier-1 exits missed by finite pairing results. These include minimum-zero **noncastle** exits, other minimum-one and minimum-two cases, higher mobility and checked positions. An X1 source cannot be checked, but a checking exit or evasion can precede a later castle. A classified edge or a local opposite-turn diagram does not certify the next state. Handle both wings, long-castle releases, and every mask with no assumption that a side still has a waiting move.
3. **[O] After the cut.** Exhaust the complete reachable worklist of unresolved states with castles still owed, or prove an equivalent covering construction. In particular, depth three is not an inductive invariant. A lost first-castle join can still be rescued at the second or a later checkpoint. Include terminal castles, rook traps, check chains, EP and promotions. The horizon after the last castle is unrestricted too if no join has yet been obtained.
4. **[O] Stronger diagnostic claims.** The 53 normalized Kq failures and 352 Ra2/Ra7 failed machine schedules have the distinctions in §8. The exact-mask hand argument leaves 32 of the latter unresolved. None of these residual tests is necessary evidence of a board-only obstruction. A mate keeping an unused bit is outside the final mask of the fully reduced replay.
5. **[O] Official games.** Supply a history-level transfer for the castling-allowed case, with quiet-clock and repetition control at every replacement. The legal key cannot distinguish two histories with different draw eligibility. The examples in §3 rule out the automatic transfer.

[T] A sufficient finite proof architecture is to enumerate the reduced reachable first exits, recording an exact pair or enqueuing the unclosed key with its owed mask. Retain every legal noncastle preserving that mask. For a castle require its own bit and remove it, retaining all other owed bits. Continue after zero is reached if needed. Stop at an exact pair by forward closure. A terminal with outstanding bits cannot complete that biography. At a zero-owed mate require an opposite projected mating history or a genuine proof that the source path is impossible. A projected mate may also be covered via a different biography. Mark repeated keys for graph traversal, but close a component only after exhausting its outgoing edges and relevant terminal cases. Infinite reversible play needs no arbitrary depth bound in this finite legal graph. A proof starting from a static superset must handle spurious paths separately. [O] A05 has not exhausted this worklist.

**Publication decision.** [T/C] Publish the corrected reduction, the specific counterexamples and the delimited positive certificates. [X] Withdraw claims of a completed universal proof on this evidence. [O] Retain board-only equality as open. No count inequality, genuine new board-only checkmate vampire or official universal lift has been established.

## 11. Reproduction and evidence manifest

[C] C++ registered **1,355,830 literal pair records**, including reused source histories, mirrors, overlapping families and repeat endpoints. The minimum-zero X1 proof additionally uses shared retro certificates. Python independently replayed **2,881/2,881 exported pairs**, checking every ply, both final four-field keys, validity, mate flag, castle counts and last-ply flags. Of these, 112 are mates, 20 have a White-starter history ending in a mating castle and 20 a Black-starter history ending in a mating castle. The latter sets can overlap. Python also tested 1,449 static frontier examples as legal edges only and independently walked the listed seal and Ra2 event paths from their static roots. It did not repeat the entire C++ search.

[C] Matching the frozen Turn-3 target multiset by family and key, with multiplicities, gives 1,628 star + 576 castle + 26 hostile + 16 mate = 2,246, no missing and no extra entries. The auxiliary 16 stripped mate tests are separate. The default bounded-retro diagnostics read **0/0**, so no general bounded search success is inferred. The two additional diagnostics must be inspected even when the executable returns zero.

The local evidence directory is [tracks/phase3/a05_audit_board_only_wb](../../tracks/phase3/a05_audit_board_only_wb/). The following paths are relative to that directory.

| Artifact | Use |
|---|---|
| `a05_tier1_exhaustive_verifier.cpp`, `cage_plus.hpp` | Driver, state checks, enumeration, patched predicate, classification |
| `r00.inc`, `x1.inc`, `seal.inc`, `keep.inc` | Knightless assembly, indexed post-castle trees, seal schedules, retained-right pairer |
| `hunt.inc`, `repairs.inc`, `a04.inc`, `ra2.inc` | One-history target selection, repairs, A4 projections, extra double-lock events |
| `a05_python_crosscheck.py`, `torture.tsv`, `v13_input.tsv`, `turn3_residual.tsv` | Independent checks, 34 fixtures, V13 input and frozen comparison set |
| [C++ log](../../tracks/phase3/a05_audit_board_only_wb/a05_turn5.log), [Python log](../../tracks/phase3/a05_audit_board_only_wb/a05_python_turn5.log) | Exact run records, also reproduced below |
| `a05_census.tsv`, `a05_star.tsv`, `a05_goe.tsv`, `a05_frontier.tsv` | By-mask expansion and exit counts, star flags, ten static FENs, sampled edges |
| `a05_seal.tsv`, `a05_ra2.tsv` | Event, root, UCI route, target and pairing flag. Ra2 misses have last column 0. |
| `a05_seeds.tsv`, `a05_hunt.tsv`, `a05_probes.tsv` | Single histories, selected targets, optional bounded probes |
| [Dual certificates](../../tracks/phase3/a05_audit_board_only_wb/a05_witnesses.txt) | Label, FEN4, mate, two castle counts, two last-castle flags and two UCI histories |
| `a05_unresolved.tsv`, [A4 misses](../../tracks/phase3/a05_audit_board_only_wb/a05_a04_open.tsv) | Primary unresolved rows and separate projected failures, respectively |

Required siblings are `../../t20_cleanroom_qc/clean_chess.hpp`, `../../fide_75_universal/p3_7axis_partA/` including `verify_slice1_reg2.cpp`, `fast_choreo.hpp` and `p1_cage_lock.hpp`, `../../phase2/p2_03/cr0_constructive_pairer.hpp`, `../../phase2/p2_05/p2_05_witness_ledger.tsv`, and `../a04_break_psi_vleg_wb/turn4/sweep{0,1,9}.vampires`. The A4 input checks matter because the driver can skip missing manifests. Preserve the relative tree.

**Commands for a separate compute checkout.** Use the supervisor's existing prepared environment with python-chess 2.1.0 and GNU OpenMP. The working directory below is the historical compute path. Change the checkout prefix if necessary. The program replaces its generated tables. Keep the archived outputs separate. No optimization flag for Python.

```bash
set -euo pipefail
cd /workspace/checkmate-work/tracks/phase3/a05_audit_board_only_wb
export OMP_NUM_THREADS=2
for mode in 0 1 9; do
  test -s "../a04_break_psi_vleg_wb/turn4/sweep$mode.vampires"
done
test -s turn3_residual.tsv
python3 -B -c 'import chess; assert __debug__ and chess.__version__ == "2.1.0"'
g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror -fopenmp \
  -I../../t20_cleanroom_qc a05_tier1_exhaustive_verifier.cpp -o a05
./a05 2>&1 | tee a05_turn5.log
python3 -B -u a05_python_crosscheck.py 2>&1 | tee a05_python_turn5.log
wc -l a05_unresolved.tsv a05_a04_open.tsv a05_ra2.tsv a05_witnesses.txt
awk -F '\t' '$5==0 {split($3,r," "); split($4,k," "); n[r[3],k[3]]++}
  END {for (j in n) print j,n[j]}' a05_ra2.tsv
```

Expected file lengths in command order are **0, 53, 10,600, 2,881**. The default evidence excludes `--full` and `--all-games`. The precise selection rules and input lists are part of the claims.

**Read-only boundary.** A05 made zero edits to the pristine archive (`checkmate-research/`), `extracted/`, the public checkout, or any earlier Phase-1, Phase-2 or F2 file. The patch and test files reside in the authorized A05 directory. This final turn writes only the requested report. No local compilation, search, heavy sweep or remote submission was performed in this turn. This is an account of A05 actions, not a filesystem-wide attestation about other actors.

## Appendix A · Turn-5 logs verbatim

The times and order of parallel completion belong to the archived execution. The duplicate GOE lines across engines concern the same ten observations.

### A.1 C++20

```text
A05 assertions enabled, threads=2 fullNear=0
knight BFS anchors=560736
fixtures=34 castle mutants=156 mates=45 paired by one-history search=183/183
first castle exact=14/14
R2 canonical states=9600 built=9600 OO=1600 EP=4800 replies=104720 epCapture=4800 epCastle=800 OOorEPmiss=0 otherExits=166080 otherMiss=0
RegI zero knights WTM=48400 unbuilt=0 exits tried=841480 H45=376040 OO=15400 misses=0 OOmisses=0
ledger=88 tier1=34 replies=764 descendantMates=0 castles=0
seal ply=0 paths=1280 matesPaired=0/0 castleNextPaired=576/576 second=0
seal ply=1 paths=24128 matesPaired=0/0 castleNextPaired=10272/10272 second=256
seal ply=2 paths=432448 matesPaired=0/0 castleNextPaired=145152/145152 second=3584
seal ply=3 paths=8510920 matesPaired=320/320
Ra2_Rb8 static Kk=512 castleD0=256/256 castleD1=4544/4544 mateD0=0/0 mateD1=0/0 mateD2=0/0 mateD3=136/136
Ra2_Ra7 static Kk=512 castleD0=256/256 castleD1=4480/4480 mateD0=0/0 mateD1=0/0 mateD2=0/0 mateD3=576/928
hostile edges=83103 distinct per-seed castles=852 afterCastleMates=2 probes paired=108/108 (includes scripted mates)
A04 normalized mode=0 Kk=10047/10047 Kq=10029/10047 (misses are open)
A04 normalized mode=1 Kk=20290/20290 Kq=20255/20290 (misses are open)
A04 normalized mode=9 Kk=5931/5931 Kq=5931/5931 (misses are open)
starting RegI at 97.5389s
census finished cr=2 t=5.57293e+06
census finished cr=1 t=5.57293e+06
census finished cr=4 t=5.57293e+06
census finished cr=8 t=5.57293e+06
census finished cr=6 t=5.57294e+06
census finished cr=9 t=5.57295e+06
census finished cr=10 t=5.57295e+06
census finished cr=5 t=5.57295e+06
cr=1 allDoubleN=1651950 allStaticGOEmates=438050
RegI WTM cr=1 frames=39420 static=2513554425 checked=190703225 H45=1856950 OO=821363725 hAttacked=25613800 noRookShuttle=5885112 safeLocalOnly=789957453 H45OO=850850 internal=872252 internalH4=160 phiBad=0 mateInside=0 stale=0 mateOut=1057 OOexpanded=123917
  min=0 expanded=242096/242096 unknown=0
  min=1 expanded=48669/5947304 unknown=0
  min=2 expanded=97811/31816563 unknown=0
cr=2 allDoubleN=801100 allStaticGOEmates=412800
GOE double knight min=2 r1bqkb1r/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Q -
GOE double knight min=2 r1bqkbNr/pppppppp/8/8/8/3n1n2/PPPPPPPP/R1BQKBNR w Q -
GOE double knight min=2 r1bqkbr1/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Q -
RegI WTM cr=2 frames=19590 static=1186956685 checked=91243475 H45=902100 OO=0 hAttacked=0 noRookShuttle=0 safeLocalOnly=0 H45OO=0 internal=352288 internalH4=80 phiBad=0 mateInside=3 stale=0 mateOut=529 OOexpanded=0
  min=0 expanded=92350/92350 unknown=0
  min=1 expanded=19070/2452758 unknown=0
  min=2 expanded=34773/13543205 unknown=0
cr=4 allDoubleN=3718700 allStaticGOEmates=1332900
RegI WTM cr=4 frames=39420 static=2593040900 checked=270189700 H45=2073950 OO=0 hAttacked=0 noRookShuttle=0 safeLocalOnly=0 H45OO=0 internal=2282843 internalH4=0 phiBad=0 mateInside=0 stale=0 mateOut=887 OOexpanded=0
  min=0 expanded=232976/232976 unknown=0
  min=1 expanded=48653/5623748 unknown=0
  min=2 expanded=97768/31024009 unknown=0
cr=8 allDoubleN=1807050 allStaticGOEmates=648350
RegI WTM cr=8 frames=19590 static=1225136110 checked=129422900 H45=1009100 OO=0 hAttacked=0 noRookShuttle=0 safeLocalOnly=0 H45OO=0 internal=867004 internalH4=0 phiBad=0 mateInside=0 stale=0 mateOut=10 OOexpanded=0
  min=0 expanded=88330/88330 unknown=0
  min=1 expanded=19061/2302796 unknown=0
  min=2 expanded=34754/13250631 unknown=0
cr=5 allDoubleN=2021440 allStaticGOEmates=533960
RegI WTM cr=5 frames=136336 static=3122266912 checked=235107840 H45=4693280 OO=1029481776 hAttacked=32493560 noRookShuttle=96074656 safeLocalOnly=903166936 H45OO=1913440 internal=13508119 internalH4=17681 phiBad=0 mateInside=0 stale=0 mateOut=14342 OOexpanded=1161448
  min=0 expanded=2090752/2090752 unknown=0
  min=1 expanded=627351/40306944 unknown=0
  min=2 expanded=681690/95407960 unknown=0
cr=6 allDoubleN=982320 allStaticGOEmates=505160
GOE double knight min=2 r1bqkb1r/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Qk -
GOE double knight min=2 r1bqkbNr/pppppppp/8/8/8/3n1n2/PPPPPPPP/R1BQKBNR w Qk -
RegI WTM cr=6 frames=68304 static=1477805048 checked=112735520 H45=2285680 OO=0 hAttacked=0 noRookShuttle=0 safeLocalOnly=0 H45OO=0 internal=6581411 internalH4=8586 phiBad=0 mateInside=2 stale=0 mateOut=3160 OOexpanded=0
  min=0 expanded=951456/951456 unknown=0
  min=1 expanded=241924/18390792 unknown=0
  min=2 expanded=254528/41061880 unknown=0
cr=9 allDoubleN=982560 allStaticGOEmates=259740
GOE double knight min=1 r1b1kbNr/1pppp1p1/p3p2p/8/8/3n1n2/PPPPPPPP/R1BQKB1R w Kq -
GOE double knight min=1 r1b1kb1r/ppppp1p1/5p1p/8/8/P2n1n1P/1PPPPPP1/NRBQKBNR w Kq -
GOE double knight min=2 rNbqkbr1/1ppppppp/p7/8/8/P2n1n1P/RPPPPPP1/2BQKBNR w Kq -
RegI WTM cr=9 frames=68304 static=1477826488 checked=112756960 H45=2285680 OO=484304684 hAttacked=15208040 noRookShuttle=45640600 safeLocalOnly=424526252 H45OO=929240 internal=5602468 internalH4=4811 phiBad=0 mateInside=3 stale=0 mateOut=12 OOexpanded=492891
  min=0 expanded=953504/953504 unknown=0
  min=1 expanded=241932/18419752 unknown=0
  min=2 expanded=254520/40865928 unknown=0
cr=10 allDoubleN=477280 allStaticGOEmates=245540
GOE double knight min=2 r1bqkb1r/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Qq -
GOE double knight min=2 r1bqkbNr/pppppppp/8/8/8/3n1n2/PPPPPPPP/R1BQKBNR w Qq -
RegI WTM cr=10 frames=34256 static=698920212 checked=54035000 H45=1112760 OO=0 hAttacked=0 noRookShuttle=0 safeLocalOnly=0 H45OO=0 internal=2744352 internalH4=2338 phiBad=0 mateInside=2 stale=0 mateOut=7 OOexpanded=0
  min=0 expanded=434512/434512 unknown=0
  min=1 expanded=90667/8417580 unknown=0
  min=2 expanded=90305/17396204 unknown=0
RegI allStatic=14295506780 GOEmates=4376500
post-OO core live=0 keys=891106
star hits through mask 0 = 100236
post-OO core live=1 keys=797578
star hits through mask 1 = 197744
post-OO core live=2 keys=797578
star hits through mask 2 = 295252
post-OO core live=3 keys=711618
star hits through mask 3 = 390032
post-OO core live=4 keys=797578
star hits through mask 4 = 603152
post-OO core live=5 keys=711618
star hits through mask 5 = 810348
post-OO core live=6 keys=711618
star hits through mask 6 = 1007372
post-OO core live=7 keys=632806
star hits through mask 7 = 1198792
min=0 X1 exact retro=1198792/1198792
repair_star certified=1628
repair_castle certified=576
repair_mate certified=16
repair_hostile certified=26
repair_mate_zero certified=16
bounded retro two-start hits=0/0 total literal pairs=1355830 elapsed=128.457s
DONE (unresolved is not U, no global PASS)
```

### A.2 python-chess

```text
python-chess 2.1.0
GOE 2 2 r1bqkb1r/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Q - ['d3', 'f3']
GOE 2 2 r1bqkbNr/pppppppp/8/8/8/3n1n2/PPPPPPPP/R1BQKBNR w Q - ['d3', 'f3']
GOE 2 2 r1bqkbr1/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Q - ['d3', 'f3']
GOE 6 2 r1bqkb1r/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Qk - ['d3', 'f3']
GOE 6 2 r1bqkbNr/pppppppp/8/8/8/3n1n2/PPPPPPPP/R1BQKBNR w Qk - ['d3', 'f3']
GOE 9 1 r1b1kbNr/1pppp1p1/p3p2p/8/8/3n1n2/PPPPPPPP/R1BQKB1R w Kq - ['d3', 'f3']
GOE 9 1 r1b1kb1r/ppppp1p1/5p1p/8/8/P2n1n1P/1PPPPPP1/NRBQKBNR w Kq - ['d3', 'f3']
GOE 9 2 rNbqkbr1/1ppppppp/p7/8/8/P2n1n1P/RPPPPPP1/2BQKBNR w Kq - ['d3', 'f3']
GOE 10 2 r1bqkb1r/pppppppp/8/8/8/3n1n1N/PPPPPPPP/R1BQKBNR w Qq - ['d3', 'f3']
GOE 10 2 r1bqkbNr/pppppppp/8/8/8/3n1n2/PPPPPPPP/R1BQKBNR w Qq - ['d3', 'f3']
GOE counts Counter({2: 3, 9: 3, 6: 2, 10: 2})
16 masks, all orders and both starters [((0, 1), 2), ((1, 1), 8), ((2, 1), 16), ((2, 2), 8), ((3, 1), 16), ((3, 2), 32), ((4, 1), 16), ((4, 2), 32)]
fivefold junction and epoch merger, 4 quiet-clock thresholds verified
A04 Ra2 zero-right mate and mirror verified
A03 pawn blockade and same-turn mirror counterexamples verified
seal Nrbqkb1r/1ppppppp/1p6/8/8/1P6/PP1PPPPP/nRBQKB1R w Kk - visited 7 first cuts Counter({(0, 2): 1})
legal castles []
seal Nrbqkb1r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk - visited 23 first cuts Counter({(0, 1): 1, (0, 3): 1})
legal castles []
seal Nrbqk2r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk - visited 23 first cuts Counter({(0, 1): 1, (0, 3): 1})
legal castles ['e8g8']
F2 r1bqkb1r/pppppppp/8/8/7P/8/PPPPP1PP/RNBQKBNR b Qq - replies 18
F2 r1bqkb1r/pppppppp/8/8/7P/8/PPPPP1PP/RNBQKBNR b Kk - replies 18
F2 rnbqkb1r/ppppp1pp/5n2/7p/8/8/PPPPPPPP/R1BQKB1R w Qq - replies 18
F2 rnbqkb1r/ppppp1pp/5n2/7p/8/8/PPPPPPPP/R1BQKB1R w Kk - replies 18
independently replayed labels H45_ 110
independently replayed labels zeroN_ 44
independently replayed labels sealD0_ 6
independently replayed labels sealD1_ 10
independently replayed labels sealD2_ 10
independently replayed labels starOO_ 44
independently replayed labels first_ 14
independently replayed labels hostile_ 13
all dual-start certificates Counter({'pairs': 2881, 'mate': 112, 'W_last_castle_mate': 20, 'B_last_castle_mate': 20})
residual exact multiset matched Counter({'repair_star': 1628, 'repair_castle': 576, 'repair_hostile': 26, 'repair_mate': 16, 'repair_mate_zero': 16}) missing Counter() extra Counter()
static frontier examples (legal edge only) 1449
Ra2 static Kk events (family, ply, paired) Counter({('Ra2_Rb8_castle', 2, 1): 4544, ('Ra2_Ra7_castle', 2, 1): 4480, ('Ra2_Ra7_mate', 3, 1): 576, ('Ra2_Ra7_mate', 3, 0): 352, ('Ra2_Rb8_castle', 1, 1): 256, ('Ra2_Ra7_castle', 1, 1): 256, ('Ra2_Rb8_mate', 3, 1): 136})
seal Nrbqkb1r/1ppppppp/1p6/8/8/1P6/PP1PPPPP/nRBQKB1R w Kk - visited 7 first cuts Counter({(0, 2): 1})
seal Nrbqkb1r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk - visited 23 first cuts Counter({(0, 1): 1, (0, 3): 1})
seal Nrbqk2r/1ppppppp/1p6/8/8/PP6/1P1PPPPP/nRBQKB1R b Kk - visited 23 first cuts Counter({(0, 1): 1, (0, 3): 1})
ledger cut L1 2 Counter({0: 1}) forced
ledger cut L2 7 Counter({0: 1}) forced
ledger cut L3 7 Counter({0: 1}) forced
ledger cut L4 9 Counter({0: 4}) forced
ledger cut L5 12 Counter({0: 1}) forced
hunt (castles, mate, paired) Counter({(1, 0, 1): 65, (2, 0, 1): 37, (1, 1, 1): 4, (2, 1, 1): 2})
V13 source rows Counter({'F': 465, 'C': 187, 'E': 44, 'P': 24, 'S': 6}) distinct family/keys 624
V13 Tier-1 submasks, no U assumption Counter({'edges': 31710, 'L1': 772, 'L1 single projected predecessor': 512, 'L2c': 242, 'L2c single projected predecessor': 132, 'L2a': 72, 'L2b': 52, 'L3': 36, 'L4': 24, 'L5': 24, 'L2d': 7, 'L2a single projected predecessor': 0, 'castles': 0, 'mate replies': 0})
seal endpoints (event, ply, paired) Counter({('castle', 3, 1): 145152, ('castle', 2, 1): 10272, ('castle', 1, 1): 576, ('mate', 3, 1): 320})
star 1 74648 / 74648
star 5 772192 / 772192
star 9 351952 / 351952
```
