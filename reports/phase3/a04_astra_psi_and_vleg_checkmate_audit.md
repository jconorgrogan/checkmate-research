# A04 · Astra | Outer-pawn switches and full-state checkmate vampires

**Phase 3 final audit · 26 December 2026 · Targets A and B**

The complete two-rook E31 template has **15,170 White wins and 15,167 Black wins**. Its odd total of **30,337** rules out any winner-reversing involution on that set. The entire excess consists of three White wins with a free f-pawn switch. In each, pulling the pawn back from f3 to f2 lets a knight wait on f3 for the Black h-pawn to pass. The resulting mate is reachable from **both** starts.

The original P2-01 catalog survives a different test. **All 21,626 exported rows are genuine.** Its E31 enumeration missed 4,816 double checks on the rook placement it searched and another 10,047 vampires on the other rook placement. This distinction between soundness and completeness is essential to the result.

## 1. Executive scorecard

**[T]** denotes a deduction or explicit construction. **[T/C]** denotes a theorem conditional on the stated finite enumeration and implementation, with a proof of the reduction. **[X]** denotes a refuted claim in the scope specified. **[O]** denotes a question left open. The bare letter X in data tables means excluded from both starts.

| Status | Claim and exact envelope | Result |
|---|---|---|
| [T/C] | E31, both rook arms, all \(M=0,\ldots,12\) | 502,840 candidate diagrams, 798,157 game replays, **15,170 W / 15,167 B**, Δ = **+3**, 0 unknown |
| [T/C] | Ra2 arm alone | 5,025 W / 5,022 B, total 10,047. Locked 8 W / 8 B, first-choice failures 16 W / 13 B |
| [T/C] | Rb1 arm alone | 10,145 W / 10,145 B, total 20,290. No locked or missing first-choice images |
| [T/C] | Sharp largest E31 displacement | **6** on both arms. At 6 there are 176 Ra2 and 404 Rb1 vampires. None at 7–12 |
| [T] | Any winner-reversing bijection of this E31 set with itself | Impossible by the unequal cardinalities, also by odd total for an involution |
| [T/C] | Locked Ra2 E30, modes 2–8 only | 8 W / 8 B, all in E3, Δ = 0, 0 unknown |
| [T/C] | Locked GX, both arms, mobile light bishop, all clocks | 412,751 candidates, **3,017 W / 2,914 B**, total **5,931**, Δ = **+103**, largest \(M=11\), 0 unknown |
| [T/C] | P2-01's three disjoint exports | 21,626/21,626 individually certified, 0 ghosts, 0 paired, 0 limits, 0 unresolved |
| [X] | P2-01 Rb1 completeness and claimed \(M\le5\) cutoff | Exactly 4,816 additional Rb1 states, all double checks, including 404 at 6 |
| [X] | Extension of P2-01 Theorem 4.1 to all E31, or all locked GX | The rule can be undefined or can land outside the vampire set. Its restriction to the original exports passes |
| [X] | Theorem 5.1(2) lower bounds of 24/25 plies for the named KQkq endpoints | Identical endpoints in 20/21. Six mating-side knight moves suffice |
| [T/C] | Shortest game in the specified E and F envelopes of §7 | 20 plies attained by three displayed endpoints. No vampire by ply 19 in those envelopes |
| [O] | Unrestricted material-layer \(\Delta(31,16)\), \(\Delta(30,15)\), unrestricted record | Neither global imbalance nor global ply minimality follows from these enumerations |

The primary run ends with `TURN4 exit status 0`. See [the consolidated log](../../tracks/phase3/a04_break_psi_vleg_wb/turn4.log), [E31](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/e31.log), [locked E30](../../tracks/phase3/a04_break_psi_vleg_wb/verify2.log), [locked GX](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/gx.log) and [catalog audit](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/catalog.log).

## 2. Objects, search domains and proof obligations

### 2.1 States and orientation

A state records placement, turn, castling rights and effective legal en passant, written as FEN4. Move counters are outside the identity. Let \(s_0\) be the usual array with White to move. The involution \(\tau\) reflects ranks, exchanges colors, turns and rights, and reflects EP. Thus \(\tau(s_0)\) has the usual array with Black to move. A checkmate vampire here is a mate reachable from \(s_0\) and unreachable from \(\tau(s_0)\).

Normalize every candidate to White mating, Black to move. A reachable-starter mask of 1 means White only (W), 2 Black only (B), 3 both (P), and 0 neither (X). A B singleton becomes an ordinary Black win by reflecting every move and the position. Thus W and B in the census count actual winners. P requires two proof games. A mask upper bound of 3 alone never proves P. X includes static mate diagrams with impossible histories. Candidate counts are counts of normalized diagrams, not counts of ordinary reachable wins.

On file \(i\in\{a,f,h\}\), \(T_i\) exchanges the White pawn between ranks 2 and 3 if its destination is empty. Let \(T_*\) choose the first available file in that order. In actual orientation the conjugate rule applies for Black. The proposed partner is \(\Psi=\tau\circ T_*\). In a normalized table its existence requires the **opposite singleton sign** at the toggled position. A lock occupies both squares of a file. A syntactically locked orphan has no available switch. A geometric orphan has a free switch but no opposite singleton among its images.

### 2.2 Exact enumeration boundary

Start from the standard array in the normalized orientation, make the following replacements, require disjoint occupancy, `b Kkq -` and checkmate. All unspecified men remain home.

* **E31.** White's a1 rook goes to b1 or a2. White's a, f, h pawns are home or one step forward, with a3 compulsory for Ra2. The c-pawn goes to b3. Vary both White knights as an unordered pair and the queen over empty squares. One Black knight is on a1, the other is missing. Black a, f, h pawns lie on their original files, ranks 7 through 3. The clock \(M=\sum_{i=a,f,h}(7-r_i)\) counts rank loss, including both ranks of a double push. It is an upper bound on available pawn moves, not a FEN clock.
* **Locked E30.** Use Ra2 only and require all three switches blocked. Remove Black Qd8 (mode 2), Black Bf8 (3), or White Bf1 (4). Alternatively remove one White knight and place the specified capturing Black pawn on b6 from a7 (5), e6 from f7 (6), g6 from f7 (7), or g6 from h7 (8). The capture counts one unit and that pawn stays on the capture square.
* **Locked GX.** Use either rook arm. White f2 stays home, the g-pawn is on f3, and the Black f-pawn is gone. Vary the surviving White light bishop over every vacant light square, the queen over every vacancy and both knights as above. Require all switches blocked. Here \(M=4+(7-r_a)+(7-r_h)\). The four units are the maximum for the captured f-pawn. A bishop can turn at h3 and continue to g4. A restriction to f1, g2 and h3 would be incomplete.

The check generator retains discovered and double checks. With the inner pawn walls, the possible knight-only checks are from d6 and f6. A lone checker admits c7xd6 or g7xf6 respectively, with neither departing pawn on a ray to e8. Two knight attacks cannot both arise on one legal last move. Accordingly a slider check is necessary in these templates. A checking knight alongside the slider is permitted. In GX the checking slider may be the bishop while the queen is elsewhere.

### 2.3 Why the retrograde cut is sound

**Capture accounting.** All sixteen pawns survive in E, precluding promotion or pawn capture as a victim. The fixed home pawns force c2xb3. In E31 the victim is the missing Black knight. In E30 the missing d8/f8 pieces were caged and could die only at home, and a missing White Bf1 without a g-pawn release could die only on f1. The E4 file pattern identifies the unique Black capture. In GX White retains sixteen men, Black never captured, and the f-pawn cannot pass the home f2 pawn. Its disappearance forces g2xf3. The other victim at b3 is the knight. In all these cases the pawn geometry forbids a legal EP capture. The retained rights fix both kings, both Black rooks and White Rh1 throughout.

**Gate.** Cut immediately before c2xb3. The surviving Black knight must have entered a1 before that capture. Later b3 is occupied by the White pawn. A Black knight on c2 would already attack e1 at the start of Black's turn, impossible with the White king fixed there. The knight cannot leave and return. The Black bishops and queen, when alive, have permanent walls. Thus only Black pawn moves occur in the suffix. Before the gate White Qd1 is caged by c1, c2, d2, e2 and e1. In this claim c1 is fixed by b2 and d2.

**Rook parity [T].** In the entire history b2 and c1 are occupied, and at least one of a2 and a3 is barred by the White a-pawn. The rook's accessible graph is contained in \(b1-a1-a2\). There is no diagonal b1–a2 rook edge. Every step changes the part of this bipartite graph, so either leaf costs odd parity from a1. Once Na1 is sealed the rook is frozen. This proves both the Ra2 parity rule and exhaustion of the two rook locations under the given walls.

**Starter exclusion.** At a closed gate, XOR the square colors of the four knights, counting any prior death at its forced square, the parity of single-rank pawn moves, and the rook leaf indicator. Initial knight colors XOR to zero. Each knight move flips one bit. The gate is White to move, so even total means White started and odd means Black started. A deep pawn that could have doubled or a previously released GX bishop makes the simple parity test inconclusive. Both bits are then retained. An impossible gate contributes neither. The F cut is just before the last of the two Black-knight captures. In the d2xc3-last case include the earlier death on b3. The other order is conservatively allowed both starters unless excluded by the search. Rights, material, confinement and legal forward replay are checked along the way.

**Search and independent checks.** The suffix BFS inserts complete keys on enqueue. Legal retractions require origin vacancy, reciprocal geometry, no previous illegal check and matching forward state. Positive prefix searches can supply games only. An unsuccessful search never proves a ghost. An exhausted root bounds every visited predecessor because each has a legal suffix to that root. Only such upper bounds are shared. Thinned frontiers are used solely for positive games. A cap leaves uncertainty unless two games already settle the case.

The accelerated sweep uses a necessary move bound. Subtract one from the surviving Black pawn displacement if White is to move. Call the result \(m\). Black moves first after c2xb3, so this bounds White suffix moves while all relevant pawns survive. Charge the queen's first exit via c2 and a shortest relaxed path thereafter, plus separate landings for knights on c2 or d1. If GX happened before the gate, allow the a/h budget with no obligatory post-gate bishop journey. If GX happened later, add at most four Black moves, charge g2xf3 itself and the bishop's minimum distance through permanent walls, plus any knight landings required by the release on f1 or g2. Those latter moves each require a/h replies after the capture. Retain the more generous feasible order. The compact retry also charges a bishop landing on c2 or d1 in the earlier-GX case. It compares every encoded state with its full reconstructed key before deduplication. All 363 GX retries in fact ended with **two games**, so their resolution does not rest on tighter negative pruning.

The catalog BFS and Python flagship BFS use **no clock pruning**. They still use proved material and gate restrictions. The two C++ programs share the clean chess engine and A04 header. The separate Python retrograde uses python-chess and independently generates the knight and rook retractions. The census is a computer-assisted proof with independent checks on specified witnesses, not two independent exhaustive implementations of the entire census.


## 3. E31 census and the source of the odd difference

### 3.1 All clocks [T/C]

Each arm cell lists **X / P / W / B**. Combined columns are separate. Every row has zero unknowns. A zero for an absent clock means no generated candidates. For example, Ra2 forces a3, ruling out a Black pawn on a3 at \(M=12\).

| M | Ra2 · mode 0 | Rb1 · mode 1 | Combined X | P | W | B | Δ |
|---:|---|---|---:|---:|---:|---:|---:|
| 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 | 0 | 0 | 0 | 0 |
| 1 | 780 / 0 / 0 / 0 | 1560 / 0 / 0 / 0 | 2340 | 0 | 0 | 0 | 0 |
| 2 | 3176 / 0 / 700 / 704 | 6352 / 0 / 1404 / 1404 | 9528 | 0 | 2104 | 2108 | −4 |
| 3 | 5008 / 2600 / 1828 / 1832 | 10016 / 5200 / 3660 / 3660 | 15024 | 7800 | 5488 | 5492 | −4 |
| 4 | 4326 / 12754 / 1627 / 1625 | 8652 / 25508 / 3252 / 3252 | 12978 | 38262 | 4879 | 4877 | +2 |
| 5 | 3662 / 23007 / 781 / 774 | 7492 / 46482 / 1627 / 1627 | 11154 | 69489 | 2408 | 2401 | +7 |
| 6 | 3696 / 26458 / 89 / 87 | 7936 / 56120 / 202 / 202 | 11632 | 82578 | 291 | 289 | +2 |
| 7 | 3152 / 23506 / 0 / 0 | 7252 / 52752 / 0 / 0 | 10404 | 76258 | 0 | 0 | 0 |
| 8 | 2221 / 16127 / 0 / 0 | 5470 / 40290 / 0 / 0 | 7691 | 56417 | 0 | 0 | 0 |
| 9 | 1262 / 8414 / 0 / 0 | 3482 / 24542 / 0 / 0 | 4744 | 32956 | 0 | 0 | 0 |
| 10 | 510 / 3260 / 0 / 0 | 1772 / 11674 / 0 / 0 | 2282 | 14934 | 0 | 0 | 0 |
| 11 | 102 / 652 / 0 / 0 | 612 / 3912 / 0 / 0 | 714 | 4564 | 0 | 0 | 0 |
| 12 | 0 / 0 / 0 / 0 | 102 / 652 / 0 / 0 | 102 | 652 | 0 | 0 | 0 |
| **Total** | **27895 / 116778 / 5025 / 5022** | **60698 / 267132 / 10145 / 10145** | **88593** | **383910** | **15170** | **15167** | **+3** |

The manifest contains 154,720 Ra2 rows and 348,120 Rb1 rows. The replay checksums are 243,603 and 554,554 games. Independently, \(2(383910)+30337=798157\). A Black-start and a White-start proof of a P row both count toward this checksum.

### 3.2 Double checks and the missed cutoff

The E31 discovered check ends with Nf7–d6. It attacks e8 and unmasks Qg6 or Qh5. The knight must move last because its attack cannot be blocked. Of the potential screens f7 and g6, only f7 is a knight jump from d6. Neither can jump to f6. This excludes the analogous Qh5 plus Nf6 finish. Qg6 needs at least two queen moves after release and Qh5 at least three. Add the last jump and either a post-gate landing on f7 or a pre-gate Black move clearing f7. This gives \(M\ge4\) and \(M\ge5\) respectively. The two Rb1 games in §8 attain the respective bounds.

| M | Queen | Ra2 W / B | Rb1 W / B |
|---:|---|---:|---:|
| 4 | g6 | 487 / 485 | 972 / 972 |
| 5 | g6 | 142 / 142 | 300 / 300 |
| 5 | h5 | 445 / 439 | 934 / 934 |
| 6 | g6 | 2 / 0 | 2 / 2 |
| 6 | h5 | 87 / 87 | 200 / 200 |

P2-01's `p2_01_deep_31p.cpp` rejects either knight attacking e8 before testing mate (lines 150 and 154). The lone-knight defense does not answer the simultaneous slider attack. The actual comparison reports `new singles 0 new doubles 4816 old doubles 0` and `old not recertified 0`. Thus the entire Rb1 difference is explained. The count identity is \(15474+4816+10047=30337\). No extrapolation beyond a sampled clock is needed.

### 3.3 The locked Ra2 example

In White-mating orientation the 20-ply Black win in §8 has Ra2, a3, Nf3, Nh3 and home f2/h2. The pairs are (R,P), (P,N), (P,N). The only available Black pushes are f7–f6 and h7–h6. White needs Qd1–c2–g6, so both pushes occur after the gate. The Black knight destinations a1 and b3 give even total knight parity. White knight parity to f3 and h3 is odd. Adding a3, the odd rook route, cxb3 and two queen moves gives even White parity. Both counts are even and Black is to move at the endpoint, so Black alone started.

The narrow Turn 3 Ra2 slice produced 700 W, 704 B and 1,364 X. Its four locked Black wins persist under the two independent pawn/knight swaps. Each swap reverses both the pawn contribution and the knight color contribution. At larger clocks the negative contribution cancels. Across all Ra2 clocks the locked set is **8 W / 8 B**.

### 3.4 All first-choice failures

[missing.tsv](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/missing.tsv) gives every source, partner FEN and status. [routes.tsv](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/routes.tsv) gives the actual traffic through the toggled squares and suffixes relative to c2xb3. The following table exhausts the 29 rows. A dash denotes a blocked file. All have a locked a-file.

| M | Source | Free files | \(T_f\) | \(T_h\) | Count | Consequence |
|---:|---|---|---|---|---:|---|
| 4 | B | f,h | P | W | 12 | h works |
| 4 | B | f,h | X | W | 1 | h works |
| 4 | W | f,h | P | B | 12 | h works |
| 4 | W | f,h | X | B | 1 | h works |
| 5 | W | f | P | — | 1 | All free switches fail |
| 6 | W | f | P | — | 2 | All free switches fail |

A successful first toggle leaves the available-file set unchanged, so the inverse uses the same first file. Those 5,001 W / 5,001 B rows cancel. The remaining arithmetic is a disjoint partition, without assuming that independently chosen fallback moves form an involution.

| Ra2 subset | W | B | Δ |
|---|---:|---:|---:|
| No free switch | 8 | 8 | 0 |
| Canonical partner exists | 5,001 | 5,001 | 0 |
| Canonical failure, h works | 13 | 13 | 0 |
| Every free switch fails | 3 | 0 | +3 |
| **Total** | **5,025** | **5,022** | **+3** |

The two X images illustrate a different failure. Both sources have Ne4 and Nf5 and use Qc2–c3–g3–g6. The third-rank crossing requires f3 empty. Putting a pawn there cuts that route, and the complete search excludes alternatives. For the three decisive sources the toggle operates in the other direction. It **adds** a viable history.

### 3.5 Why the three free f-switches lose exclusivity

All three have Ra2/a3, White h2, Black h3, White f3, White Nh4 and Qg6. Only f is free. The Black h-pawn must cross h4 before the last arrival of Nh4. The four possible knight origins are f3, f5, g2 and g6. White g2 is fixed. An f3 pawn removes the most useful waiting square once it has advanced. A history that instead postpones f2–f3 must pay a separate White move later. The retro search permits both timings.

**G5, \(M=5\).** The other knight ends on f5. The source parks one knight on g6 and the other on f5. With f5 obstructing the direct diagonal, the queen goes c2–c4–g4. After ...h4–h3, Ng6–h4 vacates the mating square, ...f7–f6 follows and Qg4–g6 mates. Pulling the pawn back permits Nf3–h4. The Black-start proof uses the same four queen moves. In the White-start proof the queen goes c2–h7 **before** Ne3–f5, then returns h7–g6. That route saves a queen move and spends it on a knight. Knight parity depends on endpoints, while the three- versus four-move queen route changes overall parity. The two games are printed in §8.

**G6a and G6f, \(M=6\).** Here Nd6 replaces Nf5. The final move is Nf7–d6. The following normalized lines are copied from the route log. The common gate move c2b3 is omitted. Read each row with its indicated final Black move L.

| Position | L | Source's other distinguishing Black pawn |
|---|---|---|
| G6a | `a7a6` | f6 |
| G6f | `f6f5` | a7 |

```text
source W   h7h6 d1c2 h6h5 c2g6 h5h4 e3f5 h4h3 f5h4 L f7d6
toggle W   h7h5 d1c2 h5h4 c2g6 h4h3 f3h4 L f7d6
toggle B   h6h5 d1c2 h5h4 c2g6 h4h3 f3h4 L f7d6
```

The source knight has to avoid obstructing Qc2–g6 on f5 in the displayed route. It spends two moves, e3–f5–h4. The toggle parks it on f3 and spends one. This makes room for either a double push from h7 or a single push already made before the gate. The latter uses one more Black pawn move over the full history. The white-to-move and black-to-move initial arrays now both work. The games explain how exclusivity disappears. The exhaustive exclusion certificates, rather than uniqueness of a displayed route, establish the source signs.

## 4. Locked E30 [T/C]

All cells give **X / P**. The last two columns give the only singleton counts, all in mode 4. A dash means 0 / 0. The row for M=2 has four mode-4 B singletons even though X and P are both zero. All unknown counts are zero.

| M | 2 · Qd8 lost | 3 · Bf8 lost | 4 · Bf1 lost | 5 · axb6 | 6 · fxe6 | 7 · fxg6 | 8 · hxg6 | W / B | Δ |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | — | — | — | — | — | — | — | 0 / 0 | 0 |
| 1 | — | — | — | — | — | — | — | 0 / 0 | 0 |
| 2 | — | — | — | — | — | — | — | 0 / 4 | −4 |
| 3 | — | — | 0 / 8 | — | — | — | — | 0 / 4 | −4 |
| 4 | 4 / 0 | 10 / 6 | 8 / 30 | — | — | — | — | 2 / 0 | +2 |
| 5 | 4 / 8 | 20 / 24 | 14 / 184 | — | 0 / 2 | — | — | 6 / 0 | +6 |
| 6 | 4 / 16 | 32 / 44 | 24 / 336 | 0 / 4 | 0 / 2 | — | — | 0 / 0 | 0 |
| 7 | 4 / 24 | 44 / 64 | 36 / 476 | 0 / 4 | 0 / 2 | — | — | 0 / 0 | 0 |
| 8 | 18 / 99 | 149 / 224 | 136 / 1142 | 0 / 4 | 0 / 2 | — | — | 0 / 0 | 0 |
| 9 | 18 / 91 | 139 / 206 | 127 / 987 | 3 / 37 | — | — | — | 0 / 0 | 0 |
| 10 | 18 / 83 | 127 / 186 | 117 / 837 | — | — | — | — | 0 / 0 | 0 |
| 11 | 18 / 75 | 115 / 166 | 105 / 689 | — | — | — | — | 0 / 0 | 0 |
| 12 | — | — | — | — | — | — | — | 0 / 0 | 0 |
| **Total** | **88 / 396** | **636 / 920** | **567 / 4689** | **3 / 49** | **0 / 8** | **—** | **—** | **8 / 8** | **0** |

Combined X = 1,294 and P = 6,062. Two Qg6/Nd6 and six Qh5/Nd6 double checks offset the eight earlier Black wins. Modes 7 and 8 have empty locked mate manifests. These counts exclude unlocked rows, Rb1 and later moves by an E4 capturing pawn.

## 5. Locked GX [T/C]

| M | X | P | W | B | Δ | Turn 3 unknowns resolved to P | Remaining |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 4 | 2702 | 0 | 0 | 0 | 0 | 0 | 0 |
| 5 | 10696 | 148 | 8 | 0 | +8 | 0 | 0 |
| 6 | 15466 | 2794 | 122 | 127 | −5 | 26 | 0 |
| 7 | 17947 | 8787 | 48 | 67 | −19 | 51 | 0 |
| 8 | 31200 | 49757 | 1955 | 1939 | +16 | 200 | 0 |
| 9 | 17216 | 62055 | 776 | 672 | +104 | 74 | 0 |
| 10 | 13260 | 59982 | 104 | 103 | +1 | 12 | 0 |
| 11 | 12064 | 52822 | 4 | 6 | −2 | 0 | 0 |
| 12 | 9315 | 40609 | 0 | 0 | 0 | 0 | 0 |
| **Total** | **129866** | **276954** | **3017** | **2914** | **+103** | **363** | **0** |

**Why the bishop matters.** The forced capture puts White pawns on both f2 and f3. Ra2, a knight or another occupant can block a. Bh3 beside h2 can block h. The bishop is now mobile, but an odd bishop excursion would require time. In the 29-ply witness the a-file is blocked by Na3 and a2. Before-gate gxf3 leaves at most two a/h replies, insufficient even for Qc2–g6 and a knight landing on c2. In the other order White must play gxf3, Bh3, Nc2 and the queen route. A two-move Qc2–g6 would require the knight to occupy c2 afterwards. The queen could not already be checking. No final knight on a3 or c2 can have uncovered that check by leaving f7, and the f-pawn cannot legally expose its own king. Bh3 cannot have come directly from f7. At least three queen moves are needed. Six required moves exhaust four f-pawn steps and the two a/h replies. No double push or bishop detour fits. The proof game selects White.

The fixed Bh3 slice in `audit3.log` has 52 W, 48 B and 36 X. The 5,931 figure covers **all locked GX bishop placements**, including other ways to obstruct the outer files. Its Δ comes overwhelmingly from \(M=9\), where 776 W and 672 B contribute +104. All other clocks sum to −1. Nothing in this arithmetic assumes that unlocked GX cancels. The reported `missing partners 0` in a locked-only run is vacuous.


## 6. Target B · hostile audit of P2-01

The [P2-01 report](../phase2/p2_01_fullstate_checkmate_vampire_census.md) mixes witness validity, completeness and generalization. These require different tests. The [P2-04 solutions](../phase2/p2_04_kqkq_clan_solution.md) supply the short KQkq controls. Source references below are relative to `tracks/phase2/p2_01/`.

| # | Tag | Claim or procedure | Disposition |
|---:|---|---|---|
| 1 | [T/C] | Export integrity | All three files have the claimed numbers of distinct full states, correct winner orientation, legal mate, rights, material and EP. The 3,824-row shallow file is a subset and is not added again. |
| 2 | [T/C] | Positive reachability, A10 concern | All 21,626 claimed starts replayed. Zero proved Garden-of-Eden (GoE) ghosts, including among the 6,152 rows outside E31. |
| 3 | [T/C] | Opposite-start exclusion | Independent clock-unpruned C++ suffix searches on every row. Zero paired, capped or unresolved rows. |
| 4 | [X] | `p2_01_common.hpp` near line 656, `is_cext_entry_reachable` as a general proof of reachability | A local predecessor or corner shortcut does not supply a path to the array. This is a proof gap in the method. The direct row audit repairs it for these files. No false exported row was found. |
| 5 | [X] | Reading `p2_01_dual_verify_python.py` as independent retrograde certification | Its replay and diagram checks do not implement the required per-row reverse BFS. A04 distinguishes replay, exclusion, and independent cross-engine checks. |
| 6 | [T/C] | Theorem 4.1 on the original finite exports | First-free closure and involutivity pass on each file. The old 31p all-ranks list has **54** misses for a noncanonical f-toggle. Thus arbitrary free toggles do not even preserve that list. |
| 7 | [X] | Theorem 4.1 as a general three-switch argument | Ra2 can block a with neither knight. A defending pawn or the released bishop can block another file. Even a vacant destination does not preserve the starter set. See §3.4. |
| 8 | [X] | Exhaustive E31 rook treatment | The graph admits a2 as well as b1. The omitted arm has 10,047 vampires, including a 20-ply locked mate. |
| 9 | [X] | Exhaustiveness on Rb1 | The checking-knight filter loses exactly 4,816 double checks. Every old row was recertified. |
| 10 | [X] | Sharp \(M\le5\) in E31 | Rb1 alone contributes 404 at 6. The two-arm upper boundary was tested through 12. |
| 11 | [X] | Treating the GX bishop as confined to f1, g2, h3 after release | Bh3–g4 and longer routes are legal. The Qg8 examples in §8 show this explicitly. The locked GX census has 5,931 additional configurations outside the original free-switch export. |
| 12 | [X] | Broad queen-cage inference from c, d, e pawns alone | `1.b3 b6 2.Bb2 Bb7 3.Qc1` is legal with all six central c/d/e pawns home. The c1 neighbor matters. E31 has the extra b2 and d2 walls. This counterexample alone makes no assertion about a 32-man vampire. |
| 13 | [T] | Theorem 5.1 E assignment | The two assignments to a8,b6 cost 4+4 and 3+5 on the empty board. The eight-move minimum survives this test. |
| 14 | [X] | Theorem 5.1(2) knight distances for F1 | To a2,b4 the assignments cost 2+4 and 3+3. Reflect for a7,b5. The claimed minimum eight is two too high. |
| 15 | [X] | Theorem 5.1(2) 24/25-ply minima | The quoted games are valid but longer than necessary. The 20/21-ply solutions have identical full endpoints. The KQkq White endpoint has a compulsory extra h-pawn move. |
| 16 | [X] | The displayed F1 pair labeled \(\Psi(1)\) | The normalized Black winner has both f2 and h2 home. With a gone, the canonical switch is f. The displayed White winner has h3 instead. `prepare3.log` reports `P201 F1 claimed image correct? False`. |
| 17 | [T/C] | GX 39,461 nodes, seven entries, depth 13 | Reconciled exactly after aligning the counting boundary. The coarse gate search visits 47,318 nodes including 7,857 rejected gates. |
| 18 | [T/C] | Published flagship endpoints | All 13 replay and pass C++ exclusion. Two shorter games and two double checks bring the Turn 3 flag job count to 17, not 17 distinct endpoints. |
| 19 | [O] | Universal sufficiency of clock slack, a local predecessor, or a free pawn as a pairing criterion | No such shortcut is needed for the reported totals. A clock allowance alone supplies neither a prefix nor a legal path around blockers. |

### 6.1 Exhaustive GoE test

A ghost in this audit means that the **claimed start is excluded**. Failure to find a prefix is unresolved. A mate reachable from both starts is a separate catalog error. The job label binds file, one-based source line and winner, and verification reopens the original files in order. The fresh Rb1 run supplied 15,474 positive witnesses. It did not bypass any of the 21,626 exclusion searches.

| Export | W | B | Replayed and certified | Maximum C++ nodes | Ghosts / paired / limits / unresolved |
|---|---:|---:|---:|---:|---:|
| `vampires_31p_all_exact.txt` | 7737 | 7737 | 15474 | 118208 | 0 / 0 / 0 / 0 |
| `vampires_30p.txt` | 2886 | 2886 | 5772 | 9842 | 0 / 0 / 0 / 0 |
| `vampires_30_15_gxf3.txt` | 190 | 190 | 380 | 86383 | 0 / 0 / 0 / 0 |
| **Total** | **10813** | **10813** | **21626** | **118208** | **0 / 0 / 0 / 0** |

Both `turn4/ghosts.tsv` and `turn4/review.tsv` are zero bytes. The positive evidence is the nonempty proof file and matching per-row results, not the emptiness of the error files. Turn 3's 3,265 jobs comprised 17 flag jobs, 2,768 Ra2, 136 Bh3 and 344 sampled catalog rows. The sample's 174 W / 170 B has no census interpretation. Turn 4 supersedes it.

### 6.2 Node accounting

For `M_30_15_GXF3` the independent queue counts a node before rejecting an unmove of c2xb3 with the queen away from home. The more restrictive admission convention rejects those nodes before counting. Thus

\[
47,318-7,857=39,461,\qquad (\text{admissible gates},\text{depth},\text{mask})=(7,13,1).
\]

The analogous net counts are 8,305 for A7 and 9,208 for Bh3. Equality of the first aggregate with P2-01's reported count does not establish identity of traversal order. The exclusion conclusion is unchanged.

## 7. The 18- and 19-ply challenge

**E [T].** Reflect the empty-board distance calculation for White b1,g1 to a8,b6 to obtain Black b8,g8 to a1,b3. At least eight defending knight moves precede the gate. They cannot also pay for post-gate replies. The E31 queen needs at least two post-gate moves, beginning Qc2. The same lower bound applies to the E30 templates with the light bishop home or missing. The defender therefore needs at least ten moves. A Black winner needs at least 20 plies and a White winner at least 21. In GX the captured f-pawn alone requires at least three advances in addition to the eight knight moves, independent of bishop timing.

**Relaxed F1 and F3 [T/C].** Work in White-mating orientation with KQkq. In F1 the a- and d-pawns take knights on b3,c3, White knights finish a2,b4 and the slider mates on g6 with the queen. In F3 the h- and e-pawns take knights on g3,f3, White knights finish h2,g4 and the bishop mates on g6. Other officers are home, with only the defending a/f/h pushes allowed in the relaxation. These are specific endpoints and slider choices.

| Empty-board assignment from b1,g1 | Two assignment costs | Minimum |
|---|---|---:|
| a8,b6 | 4+4 or 3+5 | 8 |
| a2,b4 | 2+4 or 3+3 | 6 |
| b6,c6 | 3+3 or 4+4 | 6 |
| h2,g4 | 3+3 or 4+2 | 6 |
| g6,f6 | 4+4 or 3+3 | 6 |

Both F patterns need at least six mating knight moves, two captures and two slider moves. Nine mating moves cannot suffice. At ply 19 White must spend all ten moves on those tasks. The defending knights need at least six moves of even total parity to their death squares. The f-pawn must clear the check line and the h-pawn must leave h7 to remove ...hxg6. In nine defending moves this forces exactly six knight moves and three pawn pushes. There is no spare mating move to interleave a different officer tour.

In normalized defending ranks \((r_a,r_f,r_h)\), one push on each file gives \(\{5,6\}^3\). With a7 untouched, one f/h file gets two pushes to 4 or 5, the other one push to 5 or 6. The overlap at (7,5,5) is counted once. This gives 15 F1 triples. F3's two-move bishop route through d3 crosses f5, excluding f5 as a final blocker. The f-pawn must have cleared f7 before the final check, and it cannot move again after mate. Removing the seven f5 triples leaves eight. The [record log](../../tracks/phase3/a04_break_psi_vleg_wb/record.log) supplies reflected ordinary games equivalent to Black-start proofs for **15/15 F1 and 8/8 F3**. Even if a relaxed endpoint has no 19-ply White-start construction, the alternative start already prevents a White-start vampire.

For the particular Fool's Mate control, ordinary `f2f3 e7e5 g2g4 d8h4` and Black-start `e7e5 b1a3 d8e7 a3b1 e7f6 f2f3 f6d8 g2g4 d8h4` finish at `rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq -`. This excludes that endpoint only.

**Conclusion.** The 20-ply games for `M_B_VAMP_31`, `M_KQKQ_30_B` and the locked Ra2 mate tie in the tested domains. The exact KQkq White mate needs its h2–h3 in addition to the ten compulsory moves, giving 21 plies. No unrestricted exclusion of alternative mate squares, capture geometries, castling clans or other mechanisms is claimed.


## 8. Witness compendium

### 8.1 Certificate register

A tuple gives **distinct nodes, admissible gates, depth, starter mask** in normalized orientation. C++ records the deepest admissible gate, Python the maximum visited depth. They coincide on the ten fixed cross-checks. The Python counts for the free pair are independent of the accelerated C++ sweep. Its work counters include multiple passes and cannot be interpreted as distinct-node counts. A dash means no such tuple was logged. The data come from [retro3.log](../../tracks/phase3/a04_break_psi_vleg_wb/retro3.log), [dual.log](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/dual.log), [proofs.tsv](../../tracks/phase3/a04_break_psi_vleg_wb/proofs.tsv) and [audit3.log](../../tracks/phase3/a04_break_psi_vleg_wb/audit3.log).

| Endpoint | Ordinary proof length | C++ raw tuple | Python raw tuple |
|---|---:|---|---|
| M_B_VAMP_31 | 20 | 974, 1, 5, 2 | 974, 1, 5, 2 |
| M_VAMP_31 | 21 | 787, 1, 5, 1 | 787, 1, 5, 1 |
| M_VAMP_31_QF7 | 23 | 3139, 1, 5, 1 | — |
| M_VAMP_31_R5_ND1 | 23 | 2487, 2, 7, 1 | — |
| M_KQKQ_30_B | 20 and 24 | 888, 1, 5, 2 | 888, 1, 5, 2 |
| M_KQKQ_30_W | 21 and 25 | 999, 1, 5, 1 | 999, 1, 5, 1 |
| M_E2_BF8_30 | 21 | 870, 1, 5, 1 | — |
| M_E3_BF1_30 | 29 | 787, 1, 5, 1 | — |
| M_E4B_F7XE6_30 | 21 | 824, 1, 5, 1 | — |
| M_30_15_GXF3_A7 | 27 | 9752, 4, 11, 1 | 9752, 4, 11, 1 |
| M_30_15_GXF3 | 29 | 47318, 7, 13, 1 | 47318, 7, 13, 1 |
| M_29_KQKQ_BF8 | 24 | 888, 1, 5, 2 | — |
| M_28_QBFBF | 29 | 963, 1, 5, 1 | — |
| Locked Ra2 | 20 | 900, 1, 5, 2 | 900, 1, 5, 2 |
| Locked Bh3 | 29 | 10509, 3, 13, 1 | 10509, 3, 13, 1 |
| Qg6_Nd6 | 25 | 2529, 4, 9, 1 | 2529, 4, 9, 1 |
| Qh5_Nd6 | 27 | 12153, 4, 11, 1 | 12153, 4, 11, 1 |
| G5 | 31 | sweep W, 112 expansions | 11645, 1, 11, 1 |
| G5 after f-toggle | 27 W-start / 30 B-start | sweep P, 148 expansions | 16202, 5, 11, 3 |

**Evidence boundary.** The twelve Python retrograde endpoints consist of ten fixed tests plus G5 and its toggle. The other rows have the recorded C++ classifications and Python replay where indicated. In particular, no Python retrograde tuple was logged for the Qg8 bishop mates or for the paired Ra3 control. Two complete games already suffice to prove pairing.

### 8.2 Ordinary-start proofs

The following games start from the ordinary array with White to move. Each block contains the six-field FEN for the displayed game followed by its UCI sequence. The four-field identity is the logged endpoint. The two counters are supplied for replay convenience. The final defending pawn move resets the halfmove counter and the mating move advances it to one. Different proof lengths can change the fullmove number while preserving the state used here.

**M_B_VAMP_31 · B**

```text
Nrb1kb1r/pp1ppppp/1pn5/8/8/4nPqP/PPPPP1P1/R1BQKB1R w KQk - 1 11
b1a3 b8c6 a3c4 a8b8 c4b6 c6a5 b6a8 g8f6 g1f3 f6g4 f3e5 g4e3 e5c4 a5c6 c4b6 c7b6 f2f3 d8c7 h2h3 c7g3
```

**M_VAMP_31 · W**

```text
r1bqkb1r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1KB1R b Kkq - 1 11
b1c3 b8a6 a1b1 a6c5 c3a4 c5b3 g1f3 b3a1 f3g5 g8f6 g5e6 f6e4 a4c3 e4c5 c3a4 c5b3 c2b3 f7f6 d1c2 h7h6 c2g6
```

**M_KQKQ_30_B · P2-04 short game · B**

```text
r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq - 1 11
b1a3 g8f6 a3c4 f6e4 c4b6 a7b6 g1f3 b8c6 f3e5 c6a7 e5c4 e4c3 c4a5 c3b5 a5c6 d7c6 f2f3 d8d6 h2h3 d6g3
```

**M_KQKQ_30_B · P2-01 game · B**

```text
r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq - 1 13
b1a3 b8c6 a3c4 c6d4 c4b6 a7b6 g1f3 d4b5 f3e5 b5a7 e5f3 g8f6 f3e5 f6e4 e5f3 e4d6 f3e5 d6b5 e5c6 d7c6 f2f3 d8d6 h2h3 d6g3
```

**M_KQKQ_30_W · P2-04 short game · W**

```text
r1bqkb1r/ppppp1p1/5pQp/8/1N6/1PP4P/NPP1PPP1/R1B1KB1R b KQkq - 1 11
g1f3 g8h6 f3e5 h6f5 e5d3 b8a6 b1c3 a6c5 h2h3 c5b3 a2b3 f5d4 c3a2 d4b5 d3b4 b5c3 d2c3 f7f6 d1d3 h7h6 d3g6
```

**M_KQKQ_30_W · P2-01 game · W**

```text
r1bqkb1r/ppppp1p1/5pQp/8/1N6/1PP4P/NPP1PPP1/R1B1KB1R b KQkq - 1 13
b1c3 b8a6 c3d5 a6c5 d5b4 c5b3 a2b3 g8f6 b4a2 f6e4 g1f3 e4f6 f3e5 f6e4 e5d3 e4f6 d3b4 f6e4 h2h3 e4c3 d2c3 f7f6 d1d3 h7h6 d3g6
```

**M_30_15_GXF3_A7 · W**

```text
r1bqkb1r/ppppp1p1/6Qp/8/8/1P3P2/PPNPPP1P/nRB1KBNR b Kkq - 1 14
b1a3 b8a6 a1b1 a6c5 a3c4 c5b3 c4a3 b3a1 g1f3 g8h6 f3g1 h6f5 a3c4 f5d4 c4a3 d4b3 c2b3 f7f6 d1c2 f6f5 c2e4 f5f4 a3c2 f4f3 g2f3 h7h6 e4g6
```

**M_30_15_GXF3 · W**

```text
r1bqkb1r/1pppp1p1/p5Qp/8/8/1P3P2/PPNPPP1P/nRBNKB1R b Kkq - 1 15
b1a3 b8a6 a1b1 a6c5 g1h3 c5b3 h3g5 b3a1 g5e4 g8h6 e4c3 h6f5 a3c4 f5d4 c4a3 d4b3 c2b3 f7f6 d1c2 f6f5 c2e4 f5f4 c3d1 f4f3 g2f3 a7a6 a3c2 h7h6 e4g6
```

**Qg6_Nd6 · W**

```text
r1bqkb1r/1pppp1p1/3N1pQp/p7/8/1P6/PP1PPPPP/nRB1KBNR b Kkq - 1 13
b1c3 b8a6 a1b1 a6c5 c3e4 c5b3 e4g5 b3a1 g1f3 g8h6 f3g1 h6f5 g1f3 f5d4 f3g1 d4b3 c2b3 f7f6 g5f7 a7a6 d1c2 a6a5 c2g6 h7h6 f7d6
```

**Qh5_Nd6 · W**

```text
r1bqkb1r/1pppp1p1/3N1p1p/7Q/p7/1P6/PP1PPPPP/nRB1KBNR b Kkq - 1 14
b1c3 b8a6 a1b1 a6c5 c3e4 c5b3 e4g5 b3a1 g1f3 g8h6 f3g1 h6f5 g1f3 f5d4 f3g1 d4b3 c2b3 f7f6 g5f7 a7a6 d1c2 a6a5 c2c5 a5a4 c5h5 h7h6 f7d6
```

**M_VAMP_31_QF7 · W**

```text
r1bqkb1r/1ppppQp1/p4p1p/N5N1/8/1P6/PP1PPPPP/nRB1KB1R b Kkq - 1 12
b1a3 b8a6 a1b1 a6c5 a3c4 c5b3 g1h3 b3a1 h3g5 g8f6 c4a5 f6e4 a5c4 e4c5 c4a5 c5b3 c2b3 a7a6 d1c2 f7f6 c2c4 h7h6 c4f7
```

**M_VAMP_31_R5_ND1 · W**

```text
r1bqkb1r/ppppp1p1/5pQ1/7p/8/1P6/PP1PPPPP/nRBNKBNR b Kkq - 1 12
b1c3 b8a6 a1b1 a6c5 c3a4 c5b3 g1f3 b3a1 a4c3 g8f6 f3g5 f6e4 g5f3 e4c5 f3g1 c5b3 c2b3 h7h6 d1c2 h6h5 c3d1 f7f6 c2g6
```

**M_E2_BF8_30 · W**

```text
r1bqk2r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1KB1R b Kkq - 1 11
b1c3 b8a6 a1b1 a6c5 c3a4 c5b3 g1f3 b3a1 f3g5 g8f6 g5e6 f6e4 e6f8 e4c5 f8e6 c5b3 c2b3 f7f6 d1c2 h7h6 c2g6
```

**M_E3_BF1_30 · W**

```text
r1bqkb1r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1K2R b Kkq - 1 15
b1c3 b8a6 a1b1 a6c5 c3a4 c5b3 g1f3 b3a1 f3g5 g8f6 g5e6 f6e4 a4c3 e4g3 c3a4 g3f1 a4c3 f1g3 c3a4 g3e4 a4c3 e4c5 c3a4 c5b3 c2b3 f7f6 d1c2 h7h6 c2g6
```

**M_E4B_F7XE6_30 · W**

```text
r1bqkb1r/ppppp1p1/4p1Qp/8/N7/1P6/PP1PPPPP/nRB1KB1R b Kkq - 1 11
b1c3 b8a6 a1b1 a6c5 c3a4 c5b3 g1f3 b3a1 f3g5 g8f6 g5e6 f6e4 a4c3 e4c5 c3a4 c5b3 c2b3 f7e6 d1c2 h7h6 c2g6
```

**M_29_KQKQ_BF8 · B**

```text
r1b1k2r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq - 1 13
b1a3 b8c6 a3c4 c6d4 c4b6 a7b6 g1f3 d4b5 f3e5 b5a7 e5g6 g8f6 g6f8 f6e4 f8e6 e4d6 e6d4 d6b5 d4c6 d7c6 f2f3 d8d6 h2h3 d6g3
```

**M_28_QBFBF · W**

```text
r1b1k2r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1K2R b Kkq - 1 15
b1c3 b8a6 a1b1 a6c5 c3a4 c5b3 g1f3 b3a1 f3g5 g8f6 g5e6 f6e4 e6d8 e4g3 d8e6 g3f1 e6f8 f1g3 f8e6 g3e4 a4c3 e4c5 c3a4 c5b3 c2b3 f7f6 d1c2 h7h6 c2g6
```

**Locked Ra2 · B · 20 plies**

```text
N1b1kb1r/rp1ppppp/pp3n1n/8/8/5PqP/PPPPP1P1/R1BQKB1R w KQk - 1 11
b1a3 a7a6 a3c4 a8a7 c4b6 b8c6 b6a8 c6e5 g1h3 e5g4 h3f4 g4h6 f4d5 g8f6 d5b6 c7b6 f2f3 d8c7 h2h3 c7g3
```

**Locked Bh3 · W · 29 plies**

```text
r1bqkb1r/1pppp1p1/p5Qp/8/8/NP3P1B/PPNPPP1P/nRB1K2R b Kkq - 1 15
b1c3 b8a6 a1b1 a6c5 c3b5 c5b3 b5a3 b3a1 g1f3 g8h6 f3e5 h6f5 e5d3 f5d4 d3b4 d4b3 c2b3 f7f6 d1c2 f6f5 c2e4 f5f4 b4c2 f4f3 g2f3 a7a6 f1h3 h7h6 e4g6
```


### 8.3 Three geometric orphans and the paired image

These blocks use **normalized** White-mating orientation. A Black-start line begins from the ordinary placement with Black to move, both sides retaining all rights, EP absent and counters 0 1. For an ordinary-start game of the opposite color, reflect every move by exchanging ranks 1↔8, 2↔7, 3↔6 and 4↔5. The paired image has two different fullmove counters. See [the selected case](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/free_case.json).

**G5 · White start only**

```text
r1bqkb1r/ppppp1p1/5pQ1/5N2/7N/PP3P1p/RP1PP1PP/n1B1KB1R b Kkq - 1 16
g1h3 g8f6 h3f4 f6d5 f4g6 d5b4 b1a3 b4c6 a3c4 c6a5 c4e3 b8c6 e3f5 c6d4 a2a3 a5b3 a1a2 b3a1 f2f3 d4b3 c2b3 h7h6 d1c2 h6h5 c2c4 h5h4 c4g4 h4h3 g6h4 f7f6 g4g6
```

**G5 after f3→f2 · White start**

```text
r1bqkb1r/ppppp1p1/5pQ1/5N2/7N/PP5p/RP1PPPPP/n1B1KB1R b Kkq - 1 14
b1a3 g8h6 a3b1 b8c6 b1a3 h6f5 a3c4 c6a5 g1f3 f5d4 a2a3 a5b3 a1a2 b3a1 c4e3 d4b3 c2b3 h7h6 d1c2 h6h5 c2h7 h5h4 e3f5 h4h3 f3h4 f7f6 h7g6
```

**Same image · Black start**

```text
r1bqkb1r/ppppp1p1/5pQ1/5N2/7N/PP5p/RP1PPPPP/n1B1KB1R b Kkq - 1 16
g8f6 b1a3 f6d5 a3b1 d5b4 b1a3 b4c6 a3c4 c6a5 c4e3 b8c6 e3f5 c6d4 a2a3 a5b3 a1a2 b3a1 g1f3 d4b3 c2b3 h7h6 d1c2 h6h5 c2c4 h5h4 c4g4 h4h3 f3h4 f7f6 g4g6
```

**G6a · White start only**

```text
r1bqkb1r/1pppp1p1/p2N1pQ1/8/7N/PP3P1p/RP1PP1PP/n1B1KB1R b Kkq - 1 15
g1f3 g8h6 f3e5 f7f6 e5f7 b8c6 b1a3 h6f5 a3c4 c6a5 c4e3 f5d4 a2a3 a5b3 a1a2 b3a1 f2f3 d4b3 c2b3 h7h6 d1c2 h6h5 c2g6 h5h4 e3f5 h4h3 f5h4 a7a6 f7d6
```

Paired f-image, FEN4 · `r1bqkb1r/1pppp1p1/p2N1pQ1/8/7N/PP5p/RP1PPPPP/n1B1KB1R b Kkq -`. Both suffixes appear in Section 3.5.

**G6f · White start only**

```text
r1bqkb1r/ppppp1p1/3N2Q1/5p2/7N/PP3P1p/RP1PP1PP/n1B1KB1R b Kkq - 1 15
g1f3 g8h6 f3e5 f7f6 e5f7 b8c6 b1a3 h6f5 a3c4 c6a5 c4e3 f5d4 a2a3 a5b3 a1a2 b3a1 f2f3 d4b3 c2b3 h7h6 d1c2 h6h5 c2g6 h5h4 e3f5 h4h3 f5h4 f6f5 f7d6
```

Paired f-image, FEN4 · `r1bqkb1r/ppppp1p1/3N2Q1/5p2/7N/PP5p/RP1PPPPP/n1B1KB1R b Kkq -`. Both suffixes appear in Section 3.5.

### 8.4 GX slider controls

[The GX report](../../tracks/phase3/a04_break_psi_vleg_wb/turn4/gx.log) gives these W singletons at M=9. The queen square labels the diagram. It is the **bishop and knight** that attack e8. For instance, in the first block Bf8 screens Qg8 from the king. White's last Nf7–d6 uncovers Bg6. The three blocks have C++ exclusion and replayed games. No separate raw queue sizes are asserted.

**Qg8, Bg6 and Nd6**

```text
r1bqkbQr/1pppp1p1/p2N2B1/8/8/PP3P1p/RP1PPP1P/nNB1K2R b Kkq - 1 18
b1a3 g8h6 a3b1 b8c6 b1a3 h6f5 a3b1 c6a5 g1f3 f5d4 a2a3 a5b3 a1a2 b3a1 f3g5 d4b3 c2b3 a7a6 d1c2 f7f6 c2c4 f6f5 c4g8 f5f4 g5f7 f4f3 g2f3 h7h6 f1h3 h6h5 h3f5 h5h4 f5g6 h4h3 f7d6
```

**Qg8, Bh5 and Nd6**

```text
r1bqkbQr/1pppp1p1/p2N4/7B/8/PP1N1P1p/RP1PPP1P/n1B1K2R b Kkq - 1 20
g1f3 b8a6 f3e5 a6b8 e5g4 g8h6 b1c3 h6f5 g4h6 b8c6 c3d5 c6a5 d5b4 f5d4 a2a3 a5b3 a1a2 b3a1 b4d3 d4b3 c2b3 f7f6 d1c2 a7a6 c2c4 f6f5 c4g8 f5f4 h6f7 f4f3 g2f3 h7h6 f1h3 h6h5 h3g4 h5h4 g4h5 h4h3 f7d6
```

**Qg3, Bh5 and Nd6**

```text
r1bqkb1r/1pppp1p1/p2N4/7B/4N3/PP3PQp/RP1PPP1P/n1B1K2R b Kkq - 1 18
b1a3 g8h6 a3b1 b8c6 g1f3 h6f5 f3g5 c6a5 b1c3 f5d4 a2a3 a5b3 a1a2 b3a1 c3e4 d4b3 c2b3 a7a6 d1c2 f7f6 g5f7 f6f5 c2c3 f5f4 c3g3 f4f3 g2f3 h7h6 f1h3 h6h5 h3g4 h5h4 g4h5 h4h3 f7d6
```

### 8.5 The Ra3/a4 control

The [preparation log](../../tracks/phase3/a04_break_psi_vleg_wb/prepare3.log) gives a paired example outside the enumeration. Both games finish at the same normalized position. The single-step history inserts the first a-pawn push at the very beginning.

```text
r1bqkb1r/ppppp1p1/5pQp/8/P7/RP3N1N/1P1PPPPP/n1B1KB1R b Kkq - 1 11
Black start
b8a6 a2a4 a6c5 a1a3 c5b3 b1c3 b3a1 c3e4 g8h6 e4g5 h6f5 g5h3 f5d4 g1f3 d4b3 c2b3 f7f6 d1c2 h7h6 c2g6
White start
a2a3 b8a6 a3a4 a6c5 a1a3 c5b3 b1c3 b3a1 c3e4 g8h6 e4g5 h6f5 g5h3 f5d4 g1f3 d4b3 c2b3 f7f6 d1c2 h7h6 c2g6
```


## 9. Reproducibility index

The project root on the authoring host is the workspace root (`checkmate-work/`). The remote root used for the recorded run is `/workspace/checkmate-work/`. The paths below are relative to either root unless explicitly shortened. The analysis directory **A** is [tracks/phase3/a04_break_psi_vleg_wb/](../../tracks/phase3/a04_break_psi_vleg_wb/).

| Location | Role |
|---|---|
| `tracks/phase2/p2_01/vampires_31p_all_exact.txt`, `vampires_30p.txt`, `vampires_30_15_gxf3.txt` in the same directory | Three disjoint catalog inputs |
| `tracks/phase2/p2_01/vampires_31p.txt` | Shallow subset cross-check |
| `tracks/t20_cleanroom_qc/clean_chess.hpp` | Shared C++ move legality and state identity |
| A / `engine.hpp`, `retro.cpp` | Independent capture cut, upper masks, constructive prefixes, clock-unpruned catalog search |
| A / `sweep.cpp`, `retry.hpp`, `merge_retry.py` | Template enumeration, accelerated BFS, state-key checked compact retries, replacement checks |
| A / `games.txt`, `audit.py`, `full_p201.py` | Flagship input, validation, complete per-line audit |
| A / `verify_sweep.py`, `analyze_missing.py`, `py_retro_dual.py`, `record.py` | Census verification, toggle graph, independent retrograde and short-game tests |
| A / `PROOF.md`, `TURN3.md`, `TURN4.md` | Development notes. Preliminary predictions are superseded by the logged counts here |
| A / `record.log`, `prepare3.log`, `retro3.log`, `audit3.log`, `proofs.tsv`, `verify2.log`, `verify9.log` | Distance checks, controls, raw C++ certificates, original slices, E30 and pre-retry GX |
| A / `turn4.log`, `turn4/e31.log`, `turn4/gx.log`, `turn4/dual.log` | Final totals, largest clocks and independent flagship checks |
| A / `turn4/missing.log`, `turn4/missing.tsv`, `turn4/routes.tsv`, `turn4/free_case.json` | Signed partition, each failed image and the selected free case |
| A / `turn4/catalog.jobs`, `turn4/catalog.results`, `turn4/catalog.proofs.tsv`, `turn4/catalog.log`, `turn4/ghosts.tsv`, `turn4/review.tsv` | Source-line evidence and exceptions |
| A / `turn4/sweep0.vampires`, `turn4/sweep1.vampires`, `turn4/sweep9.vampires`, `turn4/fix9.tsv` | Singleton proof exports and all 363 resolved rows |

### Remote reproduction

Use an isolated copy of the project on a Linux compute host with GCC 13, OpenMP, Python 3.10+ and python-chess. Keep assertions enabled. No local chess computation is required. With the original complete `sweep9.tsv` at the track root, the final run uses the following commands.

```bash
cd /workspace/checkmate-work/tracks/phase3/a04_break_psi_vleg_wb
set -o pipefail
export OMP_NUM_THREADS=2 OMP_DYNAMIC=FALSE
bash run_turn4.sh 2>&1 | tee turn4.log
```

The copied-back evidence includes the log and derived exports. A raw Mode 9 table is unnecessary for a fresh build. In a separate clean copy, run the following sequence to regenerate the record controls, E30 and the other tables as well. Preserve the archived logs first. The current prefix ordering can affect game choice, timings and the number of intermediate retries.

```bash
cd /workspace/checkmate-work/tracks/phase3/a04_break_psi_vleg_wb
set -euo pipefail
export OMP_NUM_THREADS=2 OMP_DYNAMIC=FALSE
python3 -u record.py 2>&1 | tee record.log
bash run_turn3.sh 2>&1 | tee turn3.log || echo "Inspect Turn 3 review status before accepting its results"
bash run_turn4.sh 2>&1 | tee turn4.log
```

A Turn 3 nonzero status is expected if there are provisional GX unknowns. Require successful compilation, complete sweep footers and zero unknowns in modes 2–8 before citing their table. To force Mode 9 regeneration directly in the final runner use `A04_REBUILD_GX=1 bash run_turn4.sh`. The runner uses `g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror -fopenmp -I../../t20_cleanroom_qc` for both binaries. The default caps are 6,500,000 entries for the separate catalog run, 12,000,000 for the first compact retry and 36,000,000 for a second pass if needed.

The first sweep already checks every generated game in C++. The retry manifest compares the complete ordered candidate list and replays every supplied game. Python replays every singleton and a stratified subset of P controls by default, plus all new retry proofs and every positive catalog row. An optional second Python replay of all sweep pairs is `python3 -u verify_sweep.py --directory turn4 --all-pairs 0 1 9` after generating the merged TSVs. That optional run is not part of the evidence claimed here.

Accept the result only with the following jointly observed markers and a complete E30 log.

```text
EXACT E31 15170 15167 total 30337 delta 3 sharp maximum M 6
P201 SET DIFFERENCE new singles 0 new doubles 4816 old doubles 0
P201 FULL replayed 21626 /21626 certified 21626 ghosts 0 paired 0 limits 0 unresolved 0
ALL TEN FIXED CERTIFICATES PASSED
ALL FREE TOGGLES FAILED BY X/P ['f']
SUMMARY 9 (0, 12) locked only {'X': 129866, 'P': 276954, 'W': 3017, 'B': 2914} orphans {'W': 3017, 'B': 2914} missing partners 0 delta 103 unknown 0 interval (103, 103)
TURN4 exit status 0
```

## 10. Gate 4 · what the theorem leaves open

The proved differences are **+3 on E31** and **+103 on locked GX**. Both domains include the reflected winning orientations. Both are closed finite enumerations under the explicit template restrictions. They belong to different material layers and their signed differences must not be added to infer a global result.

Let \(R_{31}\) and \(R_{15}\) denote the respective complements in the full vampire layers. Additivity gives exactly

\[
\Delta(31,16)=3+\Delta(R_{31}),\qquad
\Delta(30,15)=103+\Delta(R_{15}).
\]

Either complement could cancel its displayed contribution. To conclude unrestricted inequality one must exclude −3 or −103 respectively in the relevant complement. The following boundaries remain substantive.

1. **Mating-side pawns beyond rank 3.** Even a4 changes the rook graph. The Ra3 control is paired because two concrete legal chronologies exist. Replacing a double push by two singles in an arbitrary game may encounter occupied transit squares, checks or move-order constraints.
2. **Other rights and entry mechanisms.** The a1 argument uses the c2 check against a fixed e1 king. Neither f2 nor g3 supplies that same check for an h1 knight. The h1 rook is fixed here by K. Other rights masks, castled positions, different captures, different gates and hypothetical non-E mechanisms require their own reductions.
3. **Unlocked GX and other 15-pawn histories.** The sample of Bh3 mates and the 380 original GX rows cannot imply cancellation of every free-switch position. Different missing pawns, promotions and other sacrifice structures are outside this census. The E31 routing failures are a direct warning against inferring closure from a vacant square.
4. **Short games outside the specified endpoints.** The record search excludes the stated E and relaxed F envelopes. It does not classify all legal mating histories of length at most 19.

The decisive correction is that the starter set depends on **when a square must be free**. In the three excess White wins, f3 looks available as a pawn switch in the final diagram. Once the pawn is returned to f2, the same square becomes a staging point for Nh4 and restores a second legal start. This accounts for the entire signed difference of the complete E31 template.

