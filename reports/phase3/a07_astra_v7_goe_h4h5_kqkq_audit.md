# A7 | Corrected vampire census and hostile audit of P2-04 and P2-05

**Phase 3 · Turn 7 · Final consolidation record**  
Evidence set — successful Turn 6 closure, following Turn 5 enumeration. [Working directory and evidence](../../tracks/phase3/a07_v7_goe_and_h4h5_fix/). All bare artifact names below are relative to that directory.

## 1. Executive decision

**Use 22,766,285,188 for Core and 22,766,525,330 for Expanded. Both are even.** These are exact counts within the named sets below, using the inherited V4 and V6 baselines. They do not settle the parity of all reachable chess positions, all vampires, or the unenumerated leak tails. Use one total at a time. Expanded already contains Core.

| Population | WTM | BTM | Total | Total mod 2 |
|---|---:|---:|---:|---:|
| V4, historical Regime I | 10,330,757,988 | 10,330,760,842 | 20,661,518,830 | 0 |
| V5 historical claim, comparison only | 9,824 | 9,824 | 19,648 | 0 |
| **V5 corrected** | **6,632** | **6,632** | **13,264** | **0** |
| V6, no rights | 1,039,588,159 | 1,039,585,286 | 2,079,173,445 | 1 |
| **Historical V7 corrected** | **860,881** | **860,352** | **1,721,233** | **1** |
| H4/H5 Regime I patch | 11,929,238 | 11,929,178 | 23,858,416 | 0 |
| **Core** | **11,383,142,898** | **11,383,142,290** | **22,766,285,188** | **0** |
| H4/H5 pocket addition | 120,138 | 120,004 | 240,142 | 0 |
| **Expanded** | **11,383,263,036** | **11,383,262,294** | **22,766,525,330** | **0** |

The [P2-05](../phase2/p2_05_16_clan_taxonomy_and_parities.md) baseline was 22,742,531,927, odd. Replace V5 by removing 6,384 paired members. Remove 41,739 unreachable and 57,032 paired members from historical V7. Add 23,858,416 new cage keys for Core and another 240,142 exterior keys for Expanded. V6 and corrected historical V7 supply the two odd summands. The V5 correction and both H additions are even globally.

* **Core odd clans** — 0 `-`, 1 `K`, 2 `Q`, 11 `KQq`.
* **Expanded odd clans** — 0 `-`, 1 `K`, 2 `Q`, 7 `KQk`, 13 `Kkq`, 14 `Qkq`. The four odd pocket additions are 63,673, 30,921, 63,657 and 30,959 in masks 7, 11, 13 and 14 respectively.

### Scope and notation

A key is piece placement, side to move, clean castling rights and **legally effective** en passant. Clock fields in example FENs are incidental. W and B denote the player to move, independent of the starter. The rights bits are K=1, Q=2, k=4 and q=8. The initial array with White to move is $s_0$, with Black to move $s_1$. For reachability sets $R_i$, the mask is $[v\in R_0]+2[v\in R_1]$. Only mask 1 contributes to the census.

| Mask | Meaning | Regime II W / B / total | Historical V7 W / B / total | H-pocket W / B / total |
|---|---|---:|---:|---:|
| 0 | Neither starter, GoE | 1,808 / 1,808 / 3,616 | 20,859 / 20,880 / 41,739 | 6,977 / 6,957 / 13,934 |
| 1 | White-start only | 6,632 / 6,632 / 13,264 | 860,881 / 860,352 / 1,721,233 | 120,138 / 120,004 / 240,142 |
| 2 | Black-start only | 6,632 / 6,632 / 13,264 | 0 / 0 / 0 | 0 / 0 / 0 |
| 3 | Both starters | 6,816 / 6,816 / 13,632 | 28,582 / 28,450 / 57,032 | 4,159 / 4,171 / 8,330 |
| All | Audit universe | 21,888 / 21,888 / 43,776 | 910,322 / 909,682 / 1,820,004 | 131,274 / 131,132 / 262,406 |

Regime II is a two-starter frame universe. The pocket lists were generated as candidate White-start vampires. This selection explains why the latter can have zero mask 2 and need not be mirror closed. The combined pocket input has **2,082,410 distinct keys, 0 LIMITED, 0 SKIPPED**. A representative proof is a separate layer of evidence from the exhaustive C++ classification.

## 2. The Regime II underpromotion break

[The V5 count](../vampire_parity/v05_c_ext_reg2_exact.md) correctly enumerated 19,648 White-start constructions under its restricted history. Its exclusivity premise fails. Of these, **6,384** have a Black-start construction too. The **13,632** paired keys in the full frame universe include keys outside the old White-start list. Subtracting all 13,632 from 19,648 would mix denominators.

### Why a knight can replace a victim

Orient the eight-pawn army as White. W1 has an a-pawn on d5 or d6 and Black missing its f-pawn. W2 has an f-pawn on c5 or c6 and Black missing its a-pawn. White's permanently boxed officers cannot supply diagonal pawn victims. The missing black pawn can take at most the two white knights. The only potentially open penultimate squares are a2, f2 and h2. A black pawn checking the permanently fixed e1 king from f2 must be taken. File distance eliminates the far corner. A surviving corner pawn on rank three, with the neighbor still home, blocked rank two or rank three throughout. Entry must be diagonal. Reaching the applicable gate then spends the full capture budget, so the pawn must promote straight and the castling rook must have vacated the corner.

* **W1** needs h3 and loss of K. The black f-pawn advances to f5, takes on g4, pushes to g3, takes on h2 and promotes to a knight on h1.
* **W2** needs a3 and loss of Q. The a-pawn advances to a5, takes on b4, pushes to b3, takes on a2 and promotes to a knight on a1.

The new knight escapes and becomes the third victim of the advancing White pawn. Using a double first push or two singles with a compensating knight move gives joins of opposite starter parity. Both constructions require legal prefixes. With the gate closed, the two black knights and the missing pawn must supply the three displacement captures. File and rank force the pawn meeting on d5 or c5. Each pair of knight losses has equal square color and the meeting removes an even rank displacement. The old parity test applies on this branch.

With both Black rights retained, after the attacking pawn's last capture the only remaining Black tempi are surviving outer pawn pushes. Count these by Black pawns on rank six. Require one for White to move and one more for a sixth-rank finish on the closed branch. With fewer than both rights, the table checks the available shuttle constructions. The test is a necessary bound matched against actual forward paths on all 43,776 keys. See `TURN5.md`, `r2audit.hpp`, `r2_full.tsv` and `check_r2.py`.

**Replay accounting.** Python audited all 43,776 masks, checked mirror exchange of the starter bits, and replayed every stored White-start game, 16,240 without promotion and **10,656 with knight underpromotion**. That is 26,896 White-start games. The other keys have no White-start game. The mirrored map supplies the opposite orientation. The following two literal rows show h1 and a1 respectively. Columns are cr, turn, phi, old mask, final mask, open gate, FEN and game.

```tsv
10	1	1	2	3	1	r1bqkb1r/ppppp1pp/8/3P4/8/7P/1PPPPPP1/R1BQKB1R b Qq - 0 1	b1a3 b8a6 g1f3 a6c5 a3b1 c5b3 b1a3 g8f6 a3c4 f6e4 f3d4 e4d6 c4e3 d6c4 e3g4 h8g8 h2h3 g8h8 h1g1 f7f6 g4e5 f6f5 e5g4 f5g4 d4f3 g4g3 f3h2 g3h2 a2b3 h2h1n b3c4 h1g3 g1h1 g3e4 h1g1 e4c3 g1h1 c3d5 c4d5 
9	1	1	2	3	1	r1bqkb1r/1ppppppp/8/2P5/8/P7/1PPPP1PP/R1BQKB1R b Kq - 0 1	b1c3 b8c6 g1f3 c6d4 c3e4 g8f6 f3e5 f6g4 e5d3 g4e3 d3b4 h8g8 a2a3 g8h8 a1b1 a7a6 b4d5 a6a5 d5b4 a5b4 e4c3 b4b3 c3a2 b3a2 f2e3 a2a1n e3d4 a1b3 b1a1 b3c5 a1b1 c5a4 b1a1 a4c5 d4c5 
```

The effect propagates. In `r2_cross.tsv`, 4 in the earlier column means pending at 1,024 nodes. For instance both Qk EP tags split into 320 old singletons and 480 previously pending pairs per tag. An active EP key forces its last double push. Its parent still requires a two-starter decision. Fam2 also needs the other possible push histories. Fam1 ultimately retains 7,392 of 10,944 and Fam2 retains 608 of 896.

## 3. Historical V7 and extended pockets

### The two errors in the boundary test

A legal predecessor inside the cage can itself have no path from either start. The old one-ply test accepted local moves without proving the earlier knight captures, clearance and available tempi. A knight can occupy the only square needed to retract a capture. Further retractions then terminate, or the search closes a reversible component without a root. [P2-04](../phase2/p2_04_kqkq_clan_solution.md) detected this error on KQkq.

Even exact reachability of the prescribed entry and forward propagation gives a **lower bound** on the starters of the endpoint. An alternative game can enter through another exit, sacrifice a different piece, split a pawn push or promote. A candidate tag describes the generating history. It does not constrain an alternative last move. In particular the apparent e7xf6 or g7xf6 may instead be f7-f6 after a different pawn disappeared. The restricted entry graph missed **1,054** reachable keys across both lists, all paired. An entry rejection is insufficient for a GoE verdict, and a White entry is insufficient for exclusivity.

The enumeration checked 2,495,984 candidate entry edges and found 62,009 unreachable parents. The forward audit recorded 49,071,814 edges, 350,694 internal and zero mates in that sweep. The final test uses full reverse chess outside the certified cuts, including restoration of captured men and rights, uncaptures on promotion, unpromotion, castling and contracted double-push/EP histories. The endpoint has exact EP. Earlier ordinary moves erase the predecessor's EP, so earlier states allow all compatible prior tags. State equality compares the full key. Finite component exhaustion or a valid prior bound is required for an absent starter. A paired certificate extends along any legal common-key forward edge.

For eight surviving pawns all eight origins must be assigned. The parity of total file changes is fixed by the endpoint file sum relative to the origins. When the rank or victim budget excludes two extra changes, the minimum assignments suffice. The C++ filter uses their union of landing squares and counts each compatible missing victim once. Python separately enumerates walks and injective victim assignments. On a2xb3xc4xd5 all three captures are light-square captures. A native f8 bishop cannot be the third victim. A missing pawn must reach a feasible death square or retain an affordable promotion gate. Templates and queue scores accelerate acceptance only.

### Census by clan

The following are direct columns of `master_exact.tsv`. Each block gives W, B, total and total parity in that order. The blocks are unreachable, White-only, paired and raw. Black-only is identically zero. Historical V7 is odd only in KQq after correction. The seven Tier-2 clans contain all non-EP candidates. The only Tier-1 exceptions are **Fam1 EP** in Qk, Kq and Qq. Their 1,600 raw keys each reduce to 640, 640 and 1,120. There is no pocket key in the no-rights clan.

```tsv
cr	name	historical_unreachable_W	historical_unreachable_B	historical_unreachable_T	historical_unreachable_pT	historical_s0_W	historical_s0_B	historical_s0_T	historical_s0_pT	historical_both_W	historical_both_B	historical_both_T	historical_both_pT	historical_raw_W	historical_raw_B	historical_raw_T	historical_raw_pT
0	-	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
1	K	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
2	Q	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
3	KQ	60	2576	2636	0	16750	75312	92062	0	28	1721	1749	1	16838	79609	96447	1
4	k	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
5	Kk	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
6	Qk	0	0	0	0	320	320	640	0	480	480	960	0	800	800	1600	0
7	KQk	112	8612	8724	0	38368	325988	364356	0	2956	9796	12752	0	41436	344396	385832	0
8	q	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
9	Kq	0	0	0	0	320	320	640	0	480	480	960	0	800	800	1600	0
10	Qq	0	0	0	0	560	560	1120	0	240	240	480	0	800	800	1600	0
11	KQq	112	4940	5052	0	20380	168025	188405	1	92	5491	5583	1	20584	178456	199040	0
12	kq	2551	60	2611	1	74998	16792	91790	0	1735	32	1767	1	79284	16884	96168	0
13	Kkq	8632	112	8744	0	328040	38048	366088	0	9748	2924	12672	0	346420	41084	387504	0
14	Qkq	4924	112	5036	0	167336	20516	187852	0	5461	92	5553	1	177721	20720	198441	1
15	KQkq	4468	4468	8936	0	213809	214471	428280	0	7362	7194	14556	0	225639	226133	451772	0
```

### Census by clan and family

Direct columns of `family_exact.tsv` follow. The first column is 0 for the historical population and 1 for the extension. **Every omitted combination of extra, cr and Fam1–Fam6 is all-zero**, including Fam6 in KQkq. The linked [full rectangular ledger](../../tracks/phase3/a07_v7_goe_and_h4h5_fix/family_exact.tsv) includes all 192 rows and separate W and B parities. The table preserves the same block order as above.

```tsv
extra	cr	fam	unreachable_W	unreachable_B	unreachable_T	unreachable_pT	s0_W	s0_B	s0_T	s0_pT	both_W	both_B	both_T	both_pT	raw_W	raw_B	raw_T	raw_pT
0	3	3	0	2570	2570	0	0	55158	55158	0	0	0	0	0	0	57728	57728	0
0	3	4	0	0	0	0	4912	3744	8656	0	0	0	0	0	4912	3744	8656	0
0	3	5	60	6	66	0	2172	0	2172	0	28	1721	1749	1	2260	1727	3987	1
0	3	6	0	0	0	0	9666	16410	26076	0	0	0	0	0	9666	16410	26076	0
0	6	1	0	0	0	0	320	320	640	0	480	480	960	0	800	800	1600	0
0	7	1	0	0	0	0	640	256	896	0	0	384	384	0	640	640	1280	0
0	7	2	0	0	0	0	0	64	64	0	0	96	96	0	0	160	160	0
0	7	3	0	8596	8596	0	0	298736	298736	0	60	260	320	0	60	307592	307652	0
0	7	4	0	0	0	0	23632	18044	41676	0	0	0	0	0	23632	18044	41676	0
0	7	5	112	16	128	0	8896	0	8896	0	2896	9056	11952	0	11904	9072	20976	0
0	7	6	0	0	0	0	5200	8888	14088	0	0	0	0	0	5200	8888	14088	0
0	9	1	0	0	0	0	320	320	640	0	480	480	960	0	800	800	1600	0
0	10	1	0	0	0	0	560	560	1120	0	240	240	480	0	800	800	1600	0
0	11	1	0	0	0	0	640	448	1088	0	0	192	192	0	640	640	1280	0
0	11	2	0	0	0	0	0	112	112	0	0	48	48	0	0	160	160	0
0	11	3	0	4936	4936	0	0	154773	154773	1	80	314	394	0	80	160023	160103	1
0	11	4	0	0	0	0	10920	8342	19262	0	0	0	0	0	10920	8342	19262	0
0	11	5	112	4	116	0	6292	0	6292	0	8	4897	4905	1	6412	4901	11313	1
0	11	6	0	0	0	0	2528	4350	6878	0	4	40	44	0	2532	4390	6922	0
0	12	3	2545	0	2545	1	54750	0	54750	0	0	0	0	0	57295	0	57295	1
0	12	4	0	0	0	0	3786	4968	8754	0	0	0	0	0	3786	4968	8754	0
0	12	5	6	60	66	0	0	2192	2192	0	1735	32	1767	1	1741	2284	4025	1
0	12	6	0	0	0	0	16462	9632	26094	0	0	0	0	0	16462	9632	26094	0
0	13	1	0	0	0	0	256	640	896	0	384	0	384	0	640	640	1280	0
0	13	2	0	0	0	0	64	0	64	0	96	0	96	0	160	0	160	0
0	13	3	8616	0	8616	0	300980	0	300980	0	260	60	320	0	309856	60	309916	0
0	13	4	0	0	0	0	17852	23376	41228	0	0	0	0	0	17852	23376	41228	0
0	13	5	16	112	128	0	0	8832	8832	0	9008	2864	11872	0	9024	11808	20832	0
0	13	6	0	0	0	0	8888	5200	14088	0	0	0	0	0	8888	5200	14088	0
0	14	1	0	0	0	0	448	640	1088	0	192	0	192	0	640	640	1280	0
0	14	2	0	0	0	0	112	0	112	0	48	0	48	0	160	0	160	0
0	14	3	4916	0	4916	0	154052	0	154052	0	314	80	394	0	159282	80	159362	0
0	14	4	0	0	0	0	8414	11016	19430	0	0	0	0	0	8414	11016	19430	0
0	14	5	8	112	120	0	0	6268	6268	0	4867	8	4875	1	4875	6388	11263	1
0	14	6	0	0	0	0	4310	2592	6902	0	40	4	44	0	4350	2596	6946	0
0	15	1	0	0	0	0	512	512	1024	0	0	0	0	0	512	512	1024	0
0	15	2	0	0	0	0	128	128	256	0	0	0	0	0	128	128	256	0
0	15	3	4388	4388	8776	0	186353	186791	373144	0	296	296	592	0	191037	191475	382512	0
0	15	4	0	0	0	0	20488	20488	40976	0	0	0	0	0	20488	20488	40976	0
0	15	5	80	80	160	0	6328	6552	12880	0	7066	6898	13964	0	13474	13530	27004	0
1	7	3	0	3580	3580	0	0	60857	60857	1	0	0	0	0	0	64437	64437	1
1	7	5	80	0	80	0	2816	0	2816	0	0	2212	2212	0	2896	2212	5108	0
1	11	3	0	1785	1785	1	0	29549	29549	1	0	0	0	0	0	31334	31334	0
1	11	5	40	0	40	0	1372	0	1372	0	0	1079	1079	1	1412	1079	2491	1
1	13	3	3620	0	3620	0	60873	0	60873	1	0	0	0	0	64493	0	64493	1
1	13	5	0	80	80	0	0	2784	2784	0	2188	0	2188	0	2188	2864	5052	0
1	14	3	1765	0	1765	1	29571	0	29571	1	0	0	0	0	31336	0	31336	0
1	14	5	0	40	40	0	0	1388	1388	0	1091	0	1091	1	1091	1428	2519	1
1	15	3	1440	1440	2880	0	24386	24306	48692	0	0	0	0	0	25826	25746	51572	0
1	15	5	32	32	64	0	1120	1120	2240	0	880	880	1760	0	2032	2032	4064	0
```

| List and family | Raw | GoE | Paired | White-only | White-only mod 2 |
|---|---:|---:|---:|---:|---:|
| Historical 1 | 10,944 | 0 | 3,552 | 7,392 | 0 |
| Historical 2 | 896 | 0 | 288 | 608 | 0 |
| Historical 3 | 1,434,568 | 40,955 | 2,020 | 1,391,593 | 1 |
| Historical 4 | 179,982 | 0 | 0 | 179,982 | 0 |
| Historical 5 | 99,400 | 784 | 51,084 | 47,532 | 0 |
| Historical 6 | 94,214 | 0 | 88 | 94,126 | 0 |
| Extension 3 | 243,172 | 13,630 | 0 | 229,542 | 0 |
| Extension 5 | 19,234 | 304 | 8,330 | 10,600 | 0 |

### KQkq reconciliation

Of **451,772** raw keys, **428,280** survive, **14,556** pair and **8,936** are unreachable. Fam3 has 8,776 GoEs and 592 pairs. Fam5 has 160 GoEs and 13,964 pairs. No other family accounts for a loss in this clan. Fam6 is absent. The 442,660 entry survivors of P2-04 include 14,380 pairs. The 9,112 rejected entries contain 8,936 genuine GoEs and **176 rescued pairs**. These 176 belong to the 14,556 already counted above.

The Fam5 rejected subset can be checked directly in `tags_exact.tsv` with extra=0, cr=15, entry=0. Each row below combines both turns.

| Type A, bn0 | P2-04 rejections | EMPTY | Paired |
|---|---:|---:|---:|
| D0 | 192 | 128 | 64 |
| D1 e7xf6 | 48 | 0 | 48 |
| D1 g7xf6 | 96 | 32 | 64 |
| Total | 336 | 160 | 176 |

The 48 still-open Reg2_D0_g7g6 cases at the start of Turn 6 all proved mask 1. Python found R2 parent mask 1 and zero other retained parents in every case. All four Reg2_D1_c5c6 cases paired. The 701 remaining historical Fam5 cases split into 70 GoEs and 631 pairs. The 37 extended Fam5 cases all paired. The row that had lower mask 3 was pending because lower bits accumulated across waves while the final wave hit its cap. New replay proofs closed it. Both earlier entry-zero lower-mask-2 rows also paired. The 790 cases closed as **70 / 48 / 0 / 672** in mask order. Five remained after 24,000 nodes and none after 200,000.

### Concrete witnesses and counterexamples

IDs join `proof_targets.tsv`, `exact_games.tsv`, `mechanisms.tsv` and `empty_exact.tsv`. For EMPTY, the last three numbers in the description are states, maximum depth and edges. These examples used zero cage cuts.

| ID | Finding | FEN |
|---:|---|---|
| 320 | Historical Fam3 EMPTY, 10 / 2 / 9 | `r1bqk2r/pppppp1p/7p/8/2P5/1N3P1P/1PPPP1P1/R1B1K2R w KQkq - 0 2` |
| 419 | Historical Fam5 EMPTY, 53 / 3 / 58 | `r1bqkb1r/1pppp1p1/1n3p1p/2p5/8/5n2/PPPPP1PP/R1B1K2R w KQkq - 0 1` |
| 162 | Extended Fam5 EMPTY, 54 / 3 / 59 | `r1bqkb1r/ppppp1pp/5N2/8/7P/P5NP/1PPPP1P1/R1B1K2R b KQkq - 0 1` |
| 186 | Historical Fam5, rejected entry, both starters | `r1bqkb1r/ppppp1pp/5N2/8/5P2/P4PN1/1PPPP1P1/R1B1K2R b KQkq - 0 1` |
| 293 | Historical Fam3, both starters | `r1b1k2r/1pppp1pp/p7/8/8/2p3P1/1PPPPP1P/R1B1K2R w KQkq - 0 2` |
| 11 | Historical Fam6, both starters | `r1b1kbrn/1ppppnp1/p3p1p1/8/7P/8/PPPPPPP1/R1BQKB1R b KQq - 0 3` |
| 182 | Historical Fam5, White-only | `r1bqkbNr/ppppp1pp/5N2/8/8/P3P1P1/1PPPP1P1/R1B1K2R b KQkq - 0 1` |
| 161 | Extended Fam5, White-only | `r1bqkb1r/1pppp1p1/p6p/7p/8/5n2/PPPPP1PP/R1B1K1nR w KQkq - 0 1` |

ID 186 has f7-f6-f5 in one history and f7-f5 in the other, with different legal prefixes. ID 293 takes the a-pawn via an a4 double push or a3 followed by a4. ID 11 uses h3-h4 versus h2-h4. That h4 is the original h-pawn. Its mere presence cannot identify the H4 patch. The following replay records include both starts of 186 and the two surviving examples. Fields are ID, starter, cut FEN, prefix length and full UCI game.

```tsv
161	0	r1bqkb1r/1pppp1p1/p6p/7p/3n4/5P2/PPPPP1PP/R1B1K1nR b KQkq - 0 1	35	b1a3 b8c6 g1f3 c6d4 a3b1 g8f6 b1a3 f6e4 a3b1 e4c3 b1a3 c3d1 a3b1 d1e3 b1a3 e3f1 a3b1 f1e3 b1a3 e3d5 a3b1 d5f4 b1c3 f4h3 c3d5 h3g1 f3e5 h7h6 e5g6 a7a6 d5f4 f7g6 f4h5 g6h5 f2f3 d4f3 
182	0	r1bqkbNr/ppppp1pp/5p2/8/4N3/P3P1P1/1PPPP1P1/R1B1K2R w KQkq - 0 1	28	b1a3 b8a6 g1f3 a6b4 a3b1 b4d5 b1a3 d5c3 a3b1 c3d1 b1c3 d1e3 c3e4 e3f1 f3d4 f1e3 d4f5 g8f6 f5h6 e3f5 h6g8 f6d5 a2a3 f5g3 h2g3 d5e3 f2e3 f7f6 e4f6 
186	0	r1bqkb1r/ppppp1pp/5p2/4n3/6N1/6n1/PPPPPPPP/R1B1KN1R b KQkq - 0 1	21	b1a3 b8c6 g1f3 c6e5 a3b1 g8f6 b1a3 f6e4 a3c4 e4c3 f3d4 c3d1 d4f5 d1e3 f5h6 e3f1 c4e3 f1g3 h6g4 f7f6 e3f1 f6f5 h2g3 f5f4 g3f4 e5f7 f1g3 f7h6 f2f3 h6g8 a2a3 g8f6 g4f6 
186	1	r1bqkb1r/pppppppp/8/4n3/6N1/6n1/PPPPPPPP/R1B1KN1R b KQkq - 0 1	18	b8c6 b1a3 g8f6 a3b5 f6d5 b5d4 d5c3 d4f5 c3d1 g1f3 d1e3 f3e5 e3f1 e5g4 c6e5 f5e3 f1g3 e3f1 f7f5 h2g3 f5f4 g3f4 e5f7 f1g3 f7h6 f2f3 h6g8 a2a3 g8f6 g4f6 
```

## 4. The H4/H5 repair

### Completeness within the stated frame rules

[F2](../fide_75_universal/f2_p3_7axis_partA.md) found a real omission. Keep b,c,d,e,g at home on each side. For the a,f,h origins, enumerate home, a single quiet advance, one diagonal capture, or two consecutive diagonal captures in the same direction. Require distinct endpoints, at most two captures per side, and no off-board file. These are the locked frame rules. A prior quiet push followed by a capture belongs to a different exit class. This enumeration is exhaustive for those rules, without asserting that arbitrary chess histories obey them.

`frames.hpp::geometry` independently generates the masks by file displacement and rank, checks one-to-one equality with the amended options and enumerates both orientations of every legal pawn meeting and possible further step. `verify_exact.py` independently permutes the three origins and checks unique minimum assignments. The four additions are {a2,a3} × {f2xg3xh4} × {h2,h3} and their Black reflections. A pawn still at h2 fixes its identity. A pawn at h3 must have come from h2 because g2 is permanent. The h4 pawn must therefore come from f2, and two file changes in two ranks force both captures. Both knights of the other side are consumed. No spare rank, victim, promotion or double push can insert an alternative pawn tempo. The reflected argument fixes h5.

There are 8, 16 and 20 old frames costing 0, 1 and 2 captures. The last number becomes 24. Thus **44 → 48**, Regime I **1,936 → 2,304**, Regime II **128 → 128**, total **2,064 → 2,432**. F2's +208 in the knightless slice counted the new-new block twice too often. The correct difference is $24^2-20^2=176$, equivalently $4·20+20·4+4·4$. The increments by surviving (WN, BN) are **(0,0) +176, (1,0) +64, (0,1) +64, (2,0) +32, (0,2) +32**, totaling **+368**. These are outer masks before officer placement and reachability.

### Why the patch has no second starter

The count uses the Regime I backward-closure argument of [V4](../vampire_parity/v04_c_ext_reg1_vampires.md), with the added forced chains above. Sixteen surviving pawns exclude all earlier promotions and pawn deaths. The permanent inner pawns, retained rights, boxed officers and sealed corners restrict earlier moves to the frame transitions. On the new chain each capture consumed a knight. Reversing the second capture returns the known g3 or g6 configuration and reversing the first returns the original f-pawn. With both new chains, retract either according to turn. No additional capture route is introduced. Neither chain gives an active EP endpoint or an additional meeting frame.

In Regime I, $\Phi$ XORs the Black-turn bit, shifted rook indicators, kings on d1/d8, pawn rank displacement, light-square knight parity and corrections for a White pawn on b3 and each Black pawn on e6 and g6. Count the latter two separately. White takes black knights on g3 and h4, both dark squares, so neither capture changes the light-square knight term. On the reflected chain both victim squares are light and the g6 correction toggles on entering and leaving g6, compensating the removed knight. In each case the pawn step and turn cancel. The two initial arrays differ by one turn bit. Backward closure and parity conservation exclude a path from the other starter.

The implementation enumerated officer frames, corner seals and the remaining knights, checked turn and check legality, removed double checks and solved reachability through the 6,371,654-position root BFS and exact predecessor searches. It distinguished no-predecessor and deeper failures in `patch.tsv`. Across **23,858,416** live keys and **157M+** in-frame reverse edges, every tested parent had phi 0 and every one of the 32 rows of `patch_parity.tsv` had **mirror_phi0 = 0**. This is an exhaustive in-frame consistency check. Exclusion of outside histories also needs the structural argument above. Python replayed all 66 nonempty axis/turn/clan representatives and inspected 199 general reverse edges.

### Patch by clan and axis

The first table is copied from `patch.tsv`. W, B and T are live counts. The preceding columns separate the static candidates and disjoint rejection classes. The second table is `patch_strata.tsv`, with 1 = H4 only, 2 = H5 only and 3 = both. Counting the intersection once gives **11,929,238 W + 11,929,178 B = 23,858,416**, even. The individual W and B parities are odd only for K, Q, k and q.

```tsv
cr	static_W	static_B	double_W	double_B	indeg0_W	indeg0_B	deep_W	deep_B	W	B	T	pW	pB	pT	reg2	ep
0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0
1	928491	1036983	0	1500	180	0	0	0	928311	1035483	1963794	1	1	0	0	0
2	451039	504549	0	750	90	0	0	0	450949	503799	954748	1	1	0	0	0
3	371382	414798	0	600	72	0	0	0	371310	414198	785508	0	0	0	0	0
4	1036967	928459	1500	0	0	180	0	0	1035467	928279	1963746	1	1	0	0	0
5	2346640	2346640	800	800	9024	9056	480	480	2336336	2336304	4672640	0	0	0	0	0
6	1142840	1142840	400	400	4468	4452	240	240	1137732	1137748	2275480	0	0	0	0	0
7	951488	951008	320	320	3616	59480	9632	9584	937920	881624	1819544	0	0	0	0	0
8	504551	451061	750	0	0	90	0	0	503801	450971	954772	1	1	0	0	0
9	1142840	1142840	400	400	4468	4452	240	240	1137732	1137748	2275480	0	0	0	0	0
10	556380	556380	200	200	2196	2204	120	120	553864	553856	1107720	0	0	0	0	0
11	463472	463232	160	160	1784	28982	4804	4780	456724	429310	886034	0	0	0	0	0
12	414782	371398	600	0	0	72	0	0	414182	371326	785508	0	0	0	0	0
13	951008	951488	320	320	59480	3616	9680	9728	881528	937824	1819352	0	0	0	0	0
14	463232	463472	160	160	28958	1784	4732	4756	429382	456772	886154	0	0	0	0	0
15	385536	385536	128	128	23760	23824	7648	7648	354000	353936	707936	0	0	0	0	0
```

```tsv
cr	axis	W	B
0	1	0	0
0	2	0	0
0	3	0	0
1	1	928311	1035483
1	2	0	0
1	3	0	0
2	1	450949	503799
2	2	0	0
2	3	0	0
3	1	371310	414198
3	2	0	0
3	3	0	0
4	1	0	0
4	2	1035467	928279
4	3	0	0
5	1	1117696	1217840
5	2	1217840	1117664
5	3	800	800
6	1	543892	593320
6	2	593440	544028
6	3	400	400
7	1	447072	487136
7	2	490528	394168
7	3	320	320
8	1	0	0
8	2	503801	450971
8	3	0	0
9	1	544012	593440
9	2	593320	543908
9	3	400	400
10	1	264644	289020
10	2	289020	264636
10	3	200	200
11	1	217608	237376
11	2	238956	191774
11	3	160	160
12	1	0	0
12	2	414182	371326
12	3	0	0
13	1	394072	490432
13	2	487136	447072
13	3	320	320
14	1	191846	239004
14	2	237376	217608
14	3	160	160
15	1	157680	196192
15	2	196192	157616
15	3	128	128
```

**Disjointness.** Every new White chain requires a retained White right in the frame, and every new Black chain a Black right. Hence cr=0 contributes exactly zero and [V6](../vampire_parity/v06_cr0_vampire_cage.md) remains 2,079,173,445. The old V4 masks omit these endpoints, V5 requires 15 pawns, and the code asserts that pocket keys are outside the enlarged cage. The H-pocket ledger uses the generating side and family together with the endpoint and distinct-key checks. It contains only Fam3 and Fam5. Patch Regime II and active EP are both zero. [V8](../vampire_parity/v08_ep_vampire_differential.md) concerns additional FEN/EP distinctions. No extra tag copy is added to these effective-EP keys. A projection that forgets an EP tag can share a board with a cage key. This report gives no revised raw-FEN multiplicity.

## 5. The 16-clan master

**Core = V4 + corrected V5 + V6 + historical V7 mask 1 + patch. Expanded = Core + extension mask 1.** The V5 old column is for comparison only. V5 both is the full two-starter intersection, not the subtraction from the old list. The `core_change` and `expanded_change` columns of the source compare against the intermediate A7 `master.tsv`, not the original P2-05 baseline.

| cr | Rights | Core W | Core B | Core T | mod 2 | Expanded W | Expanded B | Expanded T | mod 2 |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|
|0|–|1039588159|1039585286|2079173445|1|1039588159|1039585286|2079173445|1|
|1|K|1255946125|1294650598|2550596723|1|1255946125|1294650598|2550596723|1|
|2|Q|593077706|611657085|1204734791|1|593077706|611657085|1204734791|1|
|3|KQ|516137252|532659120|1048796372|0|516137252|532659120|1048796372|0|
|4|k|1294646450|1255951146|2550597596|0|1294646450|1255951146|2550597596|0|
|5|Kk|1560049872|1560045344|3120095216|0|1560049872|1560045344|3120095216|0|
|6|Qk|738373012|738386340|1476759352|0|738373012|738386340|1476759352|0|
|7|KQk|640907752|641632172|1282539924|0|640910568|641693029|1282603597|1|
|8|q|611659329|593075235|1204734564|0|611659329|593075235|1204734564|0|
|9|Kq|738384152|738375244|1476759396|0|738384152|738375244|1476759396|0|
|10|Qq|349204566|349203454|698408020|0|349204566|349203454|698408020|0|
|11|KQq|303462080|303810441|607272521|1|303463452|303839990|607303442|0|
|12|kq|532659334|516138186|1048797520|0|532659334|516138186|1048797520|0|
|13|Kkq|641635852|640907400|1282543252|0|641696725|640910184|1282606909|1|
|14|Qkq|303809224|303462104|607271328|0|303838795|303463492|607302287|1|
|15|KQkq|263602033|263603135|527205168|0|263627539|263628561|527256100|0|
|**Σ**|**All**|**11383142898**|**11383142290**|**22766285188**|**0**|**11383263036**|**11383262294**|**22766525330**|**0**|

Component totals by clan, projected directly from the master, appear below. The entire source table including W, B, T and all three parity fields for every component is reproduced verbatim in Appendix A.

```tsv
cr	name	v4_T	v5_old_T	v6_T	v5_T	historical_s0_T	extension_s0_T	patch_T	core_T	expanded_T
0	-	0	0	2079173445	0	0	0	0	2079173445	2079173445
1	K	2548632929	0	0	0	0	0	1963794	2550596723	2550596723
2	Q	1203780043	0	0	0	0	0	954748	1204734791	1204734791
3	KQ	1047918802	0	0	0	92062	0	785508	1048796372	1048796372
4	k	2548633850	0	0	0	0	0	1963746	2550597596	2550597596
5	Kk	3115422576	0	0	0	0	0	4672640	3120095216	3120095216
6	Qk	1474481952	3200	0	1280	640	0	2275480	1476759352	1476759352
7	KQk	1280354392	2160	0	1632	364356	63673	1819544	1282539924	1282603597
8	q	1203779792	0	0	0	0	0	954772	1204734564	1204734564
9	Kq	1474481996	3200	0	1280	640	0	2275480	1476759396	1476759396
10	Qq	697296940	3200	0	2240	1120	0	1107720	698408020	698408020
11	KQq	606196186	2160	0	1896	188405	30921	886034	607272521	607303442
12	kq	1047920222	0	0	0	91790	0	785508	1048797520	1048797520
13	Kkq	1280356180	2160	0	1632	366088	63657	1819352	1282543252	1282606909
14	Qkq	606195426	2160	0	1896	187852	30959	886154	607271328	607302287
15	KQkq	526067544	1408	0	1408	428280	50932	707936	527205168	527256100
```

## 6. Hostile audit of P2-04

**All 14 primary KQkq witnesses passed** literal replay, cr=15 and independent NO_BLACK exclusion. The two additional reduced-rights twins are replay controls, outside that set of 14. The names identify the delivering side for WM. The following are the exact verification records. After the FEN, the tuple gives verdict, states, depth, edges and cuts.

```text
P204 M_KQkq_30 20 r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq - 1 11 ('NO_BLACK', 802, 5, 2274, 1)
P204 WM_KQkq_30 21 r1bqkb1r/ppppp1p1/5pQp/8/1N6/1PP4P/NPP1PPP1/R1B1KB1R b KQkq - 1 11 ('NO_BLACK', 907, 5, 2477, 1)
P204 L1_KQkq 15 r1bqkb1r/1pppppp1/1pn3p1/8/P7/8/nPPPPPPP/R1BQKB1R b KQkq - 0 8 ('NO_BLACK', 1, 0, 1, 1)
P204 MechF_v_kqkq_alive 16 r1bqkb1r/npp1pppp/1pp5/1n6/8/8/PPPPPPPP/R1BQKB1R w KQkq - 0 9 ('NO_BLACK', 15, 1, 15, 1)
P204 MechF_Kingside_h7xg6+e7xf6 16 r1bqkb1r/pppp1ppn/5pp1/6n1/8/8/PPPPPPPP/R1BQKB1R w KQkq - 0 9 ('NO_BLACK', 10, 1, 10, 1)
P204 MechF_b7xc6 16 r1bqkb1r/n1pppppp/1pp5/1n6/8/8/PPPPPPPP/R1BQKB1R w KQkq - 0 9 ('NO_BLACK', 7, 1, 7, 1)
P204 MechF_g7xf6 16 r1bqkb1r/pppppp1n/5pp1/6n1/8/8/PPPPPPPP/R1BQKB1R w KQkq - 0 9 ('NO_BLACK', 6, 1, 6, 1)
P204 MechF_Center_12p 12 r1bqkb1r/pp1ppnpp/3pp3/4n3/8/8/PPPPPPPP/R1BQKB1R w KQkq - 0 7 ('NO_BLACK', 10, 1, 10, 1)
P204 L2_KQkq 17 r1bqkb1r/pppppppp/8/8/8/P1P3P1/NP1PPPPN/RnBQKB1R b KQkq - 0 9 ('NO_BLACK', 7, 1, 7, 1)
P204 L4_KQkq 15 r1bqkb1r/pppppppp/8/8/1N6/7P/PPPPPPPN/R1BQKBnR b KQkq - 0 8 ('NO_BLACK', 7, 1, 12, 6)
P204 X6a_KQkq_a_wing 15 r1bqkb1r/pppppppp/8/8/1P6/2N4P/1PPPPPPN/R1BQKBnR b KQkq - 0 8 ('NO_BLACK', 10, 1, 10, 1)
P204 X6a_KQkq_f_wing 17 r1bqkb1r/pppppppp/8/8/4P3/7P/PPPPP1PN/RNBQKBnR b KQkq - 0 9 ('NO_BLACK', 6, 1, 6, 1)
P204 15p_MechF_Bxh3 18 r2qkb1r/npp1pppp/1pp5/1n6/8/7b/PPPPPPP1/R1BQKB1R w KQkq - 0 10 ('NO_BLACK', 94, 3, 113, 1)
P204 15p_Kingside_Bxa3 18 r1bqk2r/pppp1ppn/5pp1/6n1/8/b7/1PPPPPPP/R1BQKB1R w KQkq - 0 10 ('NO_BLACK', 58, 3, 77, 1)
```

* **M_KQkq_30** ends on ply 20 with Black's d6-g3#, White mated. **WM_KQkq_30** ends on ply 21 with White's d3-g6#, Black mated. Both have 30 men, 16 pawns and all four rights. Their reverse proofs visited 802 and 907 states. The 25- and 32-ply twins reproduce the mirrored boards and turn with different rights, cr=13 and 7. They illustrate exactly what board-plus-turn projection loses.
* **X6a** is strictly outside the enlarged cage. The a-wing game pushes a2-a3 and later takes a knight on b4. The f-wing pushes f2-f3 and later takes a knight on e4. One file change in two advances violates the rank-four frame rule. Neither endpoint has the two-capture H signature. Both are genuine exterior witnesses. Such push-then-capture variants require separate leak accounting. They neither enlarge the 48-option table nor justify adding a whole family to Core.
* **15p_MechF_Bxh3** ends on ply 18 with 29 men and 15 pawns. Black's a7xb6 and d7xc6 remove the two White knights. The d-pawn move frees c8, White pushes h2-h3 and the bishop takes that pawn. The king and rook rights remain KQkq. The 94-state exclusion and the 58-state companion Bxa3 exclusion show that a missing pawn alone does not imply pairing. Neither example proves completeness of a clock tail.

The witnesses survive scrutiny. The P2-04 census does not. In particular the old 442,660 and any derived raw-FEN differential using that exact population should not be carried forward as corrected results.

## 7. Hostile audit of P2-05

### Mirror law and tempo

Theorem P2-05-1's paired bijection is sound. Rank reflection with color and turn exchange maps a move to a legal move and swaps the two initial arrays. Write $\tau(c)$ for exchange of the low and high two rights bits. Then $R_0(c,W)\leftrightarrow R_1(\tau(c),B)$, preserving path length, with the analogous B/W identity. The intersection maps to itself across the orbit. In a fixed clan its two turn counts are equal and its size is even. For distinct mirror clans the two intersection sizes are equal, so their **sum** is even. A White-only key reflects to a Black-only key. The theorem entails no equality of White-only counts, parities or White-start minimal plies across a mirror pair.

The following differences use first clan minus second. The last two columns are differences of complete named counts, including the patch.

| Pair | Historical V7 White-only | Patch | H-pocket White-only | Core | Expanded |
|---|---:|---:|---:|---:|---:|
| K − k | 0 | 48 | 0 | −873 | −873 |
| Q − q | 0 | −24 | 0 | 227 | 227 |
| KQ − kq | 272 | 0 | 0 | −1,148 | −1,148 |
| Qk − Kq | 0 | 0 | 0 | −44 | −44 |
| KQk − Kkq | −1,732 | 192 | 16 | −3,328 | −3,312 |
| KQq − Qkq | 553 | −120 | −38 | 1,193 | 1,155 |

The one-sided V7 list need not contain the mirror of each paired member. For example the historical KQ and kq lists contain 1,749 and 1,767 pairs. The theorem concerns the full intersection, or a mirror-closed universe.

`mirror4.tsv` checks the identities over 77,796 White-start keys through four plies. KQ WTM has R0=1,477, R1=120, both=48 and minima 4/3. Its mirror kq BTM has 120/1,477, both=48 and minima 3/4. This is a real tempo difference. At KQkq, minima 0/1 and 1/0 already expose the initial-turn distinction. The opposite-starter law also holds for checkmate endpoints. No same-starter minimum follows from it.

The [P2-01](../phase2/p2_01_fullstate_checkmate_vampire_census.md) files contain 15,474, 5,772 and 380 checkmates, **21,626 unique keys**. Their nonempty WTM/BTM cells are KQk 10,807/0, Kkq 0/10,807, KQq 4/0, Qkq 0/4 and KQkq 2/2. In `mate_subset.tsv` W and B label the **winner**, so the turn order is reversed here. Both P2-04 mates and all five ledger mates occur in this subset. The latter have witnesses of 28, 29, 24, 21 and 20 plies in that clan order. These lengths are upper bounds. The observed mirror balance in these files cannot establish a global mate law. Do not add this subset to either master.

### Ledger and certificate strength

The leak matrix and witness ledger matched on all **88** occupied cells. All games replayed with their stated endpoints, plies and exit depths. There are **86 unique keys**. Mech-F and SS135 use the same endpoint at cr=3 and likewise at cr=12. Cell existence and distinct endpoint counts answer different questions.

* **82** rows carry direct CERT_PHI_0 endpoint certificates.
* **Four** rows are the two duplicated castled keys. Two rows cite an 11-node exit and two a 12-node exit, followed by a 500k-capped search. The cap supplies no general exclusion.
* **Two** OP033 rows at cr=13 and 7 have promoted material and active EP. Their original strength is an exit certificate plus a chronological argument. The independent reverse check here is at the exit.

Thus the prose count of 84 direct bounded cells and four special cells overstates independent endpoint coverage by two rows. The earlier certificates do not by themselves upgrade the six rows to fresh unrestricted endpoint exclusions. Likewise a mirrored game starts with the other player. Same-starter leak-cell existence needs a game in each claimed cell.

### Tier-1 zeros and the restoration gap

**No counterexample was found. The universal zero claims remain open.** The separate stress run closed **1,397/1,397** formerly difficult probes with both games independently replayed. The split was L2 386, L5 957 and mate 54, with zero singles and zero limits. The historical cutoffs were search failures, never impossibility proofs.

`frozen.hpp` enumerates eligible Regime I frames with one right per side, the specified rook and knight mobility restrictions, and typed exits. It tests the Kk inner single pushes for L2, the applicable a- or h-side pawn captures for L5 and the f6xe5 pattern for X6a, with reflection. H=1 denotes the added frames. The following is an exhaustive **local obstruction classification** for the selected live parent/move pairs. It does not classify every such child as paired.

```tsv
test	cr	H	eligible	live	rook_home	own_N	other	enemy_N_blocked	enemy_N_quiet_restore
L2	5	0	3362176	2978992	415580	1314560	0	45760	1203092
L2	5	1	348480	282840	66240	0	0	8400	208200
L5	5	0	239872	239872	43392	71168	0	4608	120704
L5	6	0	94144	94144	20040	26432	0	1152	46520
L5	9	0	94144	94144	20040	26432	0	1152	46520
L5	10	0	34544	34544	9232	8704	0	256	16352
X6a	5	0	213312	213312	31968	90240	0	3200	87904
X6a	6	0	93672	93672	18912	33360	0	1056	40344
X6a	9	0	93672	93672	18928	33360	0	1056	40328
X6a	10	0	40512	40512	10880	10960	0	288	18384
```

P2-05 §4 uses a quiet enemy-knight retraction followed by a home-rook retraction. This recipe can fail before the parity argument begins. For Kk L2 without the H addition, 415,580 live instances already have the rook home, 1,314,560 have a friendly knight on the corner and 45,760 have an enemy knight blocked for this recipe. Even among the 1,203,092 successful quiet restorations, the proposed inference fails.

1. A quiet knight move toggles square color and turn. A home-to-adjacent rook move toggles the rook-shift term and turn. Each preserves the displayed parity expression. The rights bits are absent from that expression. Restoring a right changes legal options but supplies no parity flip by itself.
2. A quiet turn by the enemy knight and a move by the defender's rook cannot clear the opposite rook's castling right in forward play. Giving that right back during reversal without a corresponding loss would change the target. A separate earlier move or capture must justify it.
3. The H sweep explicitly adds 282,840 live Kk L2 cases, including 8,400 blocked enemy-knight cases. H membership, X6a, Mech-F, EP, promotion or underpromotion, king walks and alternative timing of rights losses require appropriate history arguments. Neither the local occupancy split nor the finite mate ledger exhausts all such histories.

Accordingly **L2(Kk)=0**, **L5(Kk,Qk,Kq,Qq)=0** and **M_VAMP=0 for K,Q,k,q,Kk,Qk,Kq,Qq** remain open as universal statements. The finite named V7 non-EP confinement result stands. The repair adds no observed Tier-1 mate and no observed counterexample to those zero cells.

## 8. Gates and reproducibility

| Gate | Disposition | Evidence and boundary |
|---|---|---|
| 1 — definitions and enumeration | Pass for the specified sets | 2,432 outer masks, clean keys, both turns, distinct pocket membership, classification separated from generating tag. V4 and V6 are inherited baselines reconciled to their rerun logs. |
| 2 — reachability and exclusivity | Pass for the named counts | Literal positive joins, Regime II promotion map, Regime I invariant, finite reverse closure and propagated dual games. No limit is interpreted as exclusion. |
| 3 — independent verification | Pass at the recorded coverage | Python checked all R2 masks, stored R2 games, 66 patch representatives, 1,770 pocket targets, 1,397 probe pairs, the P2-04 and P2-05 replays and the P2-01 keys. It did not rerun the multi-billion-state C++ census. |
| 4 — universal closure | **Open** | The restoration argument is incomplete. Unbounded leak and mate tails and full global parity are outside this certification. |

**Paths.** Local evidence root `tracks/phase3/a07_v7_goe_and_h4h5_fix/`. Execution root `/workspace/checkmate-work/tracks/phase3/a07_v7_goe_and_h4h5_fix/`. This report is `reports/phase3/a07_astra_v7_goe_h4h5_kqkq_audit.md`. The Phase 2 comparisons use `../../phase2/p2_05/{master_16clan_exact.json,v7_by_cr_exact.tsv,p2_05_leak_matrix.json,p2_05_witness_ledger.tsv}` and `../../phase2/p2_01/{vampires_31p_all_exact,vampires_30p,vampires_30_15_gxf3}.txt` relative to the evidence root.

**Recorded execution.** The earlier enumeration is described in `TURN5.md` and `exact.log`. The successful incremental command was `bash run_turn6_runpod.sh`, 37 seconds for closure and verification. C++20 used g++ -O3, OpenMP, assertions enabled, two threads, dynamic threading off and a 3.75 GiB virtual-memory cap. Python used python-chess 2.1.0. The merger checked that the 2,081,620 settled rows retained ordered SHA-256 `277d59cbba94de71c8bc3e33df96bf9e389bf4e61ab3a2965841f3c9f94a1989`. Turn 5 hashed source inputs. The first output-table hashes were taken at the Turn 6 snapshot. This is a continuity check from that snapshot onward.

See `turn6.log`, `preflight6.json`, `closure6.tsv`, `wave_stats.tsv`, `verify6_core.log`, `verify6_probes.log`, `core_ok.json` and `probes_ok.json`. Of 1,770 distinct pocket proof targets, 938 had both games, 644 had a White-start game and 188 had finite EMPTY proofs. These include all 790 new decisions. The two earlier wide Fam6 regressions independently excluded Black in 54 and 31 states, and the former Fam4 example in six. A header-only `limited.tsv` and empty `pending6.tsv` have different hashes by design.

### Recorded SHA-256 manifest

The following are verbatim `inputs6.sha256` and `outputs6.sha256` entries from the completed run. They are recorded checksums, with no new local computation in the reporting turn.

```text
7ad32e5492b5b79cdd8a7b60206e04cf85355325f9f661dae6ab6927b2deebde  check5.sha256
f008a900288bf81e51db1711bdfc872671e99cacf21eef3ba5468b9753495155  before_turn6/turn5_dependencies.sha256
d620568417406c4bb06fc1e5cca48fde9347d50fd8b93aed88ce1dcb9d3d0cfb  before_turn6/turn5_outputs.sha256
89db950a748d292701e26beef386bd040d7760177a479a2d41cb2693a6021f6a  run_turn6_runpod.sh
c518137fe8e5c3b0bfda68b43220eae852a0dfae0868a2c895758464cc509703  close790.cpp
0750ff7860d4269326071320300e081ad1c2c6bc049879457fadde769591bb5a  matching6.hpp
0b0217257e846defeedb755fd959faf1b5f90665546e79ad9fcf4911017de486  slider6.hpp
02fed3454c0f658d8e4d0141835703b6d6bdef9ee7a842a5b98b08e99a78c187  merge6.py
9d0a53d9bdf0b5dd0f3e6401804d243068825521be26e0bf178efaaeadf0bd71  victims6.py
751f81d185be163b2cb81ccce43bd0f235d4e997a708222fe3cf7539c97d80f0  verify_exact.py
385d0465b4acd0252e53d5ac9b7705e5ac8a5839a2bc62722bae4b3a7434559c  master_exact.py
60d6e8c9591aed452d1a5ffac1929cf27e60828222f714e7a4b510639f306d74  inputs6.sha256
ebcc3be465f015e468987f0353c012ec3772d72e240f0b3c7e25f1f0be9f6fe6  preflight6.json
c8a786c500171690fa40cbdf21beeb9d2bb647aa4960b761e7190256678d7a43  closure6.tsv
11dbb3040d8c121f3b70529b0546fcb563ae5632289ac15f4158303347d7325b  games6.tsv
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855  pending6.tsv
81decfe320eea7ecaa7b893b0397bbd8a4561d964b540df7b1114c7b55a9727a  candidates_exact.tsv
babceda513f9d4d75f67d3e8e68c64c312df47476ba3b6115b1c1370bdcd2eca  tags_exact.tsv
67fc9e59aa2473f6860d62843f42ea8f55de86b4ad09e3aca276ac3e6ecc130d  limited.tsv
2c3e9df5bc68523c74c7959e829cf436c1cf29e6899aa2935b24b559f166e254  exact_games.tsv
63c68e81422fde111d5eb67794e755dd7f83a6f165ca34f164c5d88987305eae  proof_targets.tsv
287c0df406b017aadecfbd9c49f27a81a52e5853dc6199713c365a369b0ecd2f  wave_stats.tsv
dc802d02b403186aa4184bd734e57f7e65d002473a58f5cd4b9def3de786f751  tag_cost.tsv
fb0d19bb7b3f75d3a11c526de75bd398a19664c83a45ffa8b75517784ea0ff2d  empty_exact.tsv
62374d352007e5d28879f979551556e1e8a5a34fbd7194968873f8c759a80c8e  mechanisms.tsv
cd1d4b0b286e9c61091ae3b4b0645cc486449c1d08503c5f13102d87a9b50365  core_ok.json
34d2635edcdd91f53c45a0a4a8356a11efd437c8c0d7a902cfd315f991dd1566  probes_ok.json
393af78426b7d014138317252a2dd91c8968aae8296c703a4e28cb24d47d6e0c  family_exact.tsv
f686606cc62eba46a304d22903effa5d9322c0bf4bcdee77a60fd3c6c2016692  master_exact.tsv
c202e9f9e8c9649bac200bd791e339937954ae24f24d2022d14bbb58e4386fbb  master_exact.json
```

## Appendix A. Complete master, verbatim

The following is the complete [master_exact.tsv](../../tracks/phase3/a07_v7_goe_and_h4h5_fix/master_exact.tsv). Section 1 supplies the global row by component. [master_exact.json](../../tracks/phase3/a07_v7_goe_and_h4h5_fix/master_exact.json) also supplies the global split, parity, recovery counts and family records. The suffixes pW, pB and pT denote residues modulo two. Mirror WB means W here minus B in the reflected clan.

```tsv
cr	name	tau	v4_W	v4_pW	v4_B	v4_pB	v4_T	v4_pT	v5_old_W	v5_old_pW	v5_old_B	v5_old_pB	v5_old_T	v5_old_pT	v6_W	v6_pW	v6_B	v6_pB	v6_T	v6_pT	v5_unreachable_W	v5_unreachable_pW	v5_unreachable_B	v5_unreachable_pB	v5_unreachable_T	v5_unreachable_pT	v5_W	v5_pW	v5_B	v5_pB	v5_T	v5_pT	v5_s1_W	v5_s1_pW	v5_s1_B	v5_s1_pB	v5_s1_T	v5_s1_pT	v5_both_W	v5_both_pW	v5_both_B	v5_both_pB	v5_both_T	v5_both_pT	historical_unreachable_W	historical_unreachable_pW	historical_unreachable_B	historical_unreachable_pB	historical_unreachable_T	historical_unreachable_pT	historical_s0_W	historical_s0_pW	historical_s0_B	historical_s0_pB	historical_s0_T	historical_s0_pT	historical_s1_W	historical_s1_pW	historical_s1_B	historical_s1_pB	historical_s1_T	historical_s1_pT	historical_both_W	historical_both_pW	historical_both_B	historical_both_pB	historical_both_T	historical_both_pT	historical_raw_W	historical_raw_pW	historical_raw_B	historical_raw_pB	historical_raw_T	historical_raw_pT	extension_unreachable_W	extension_unreachable_pW	extension_unreachable_B	extension_unreachable_pB	extension_unreachable_T	extension_unreachable_pT	extension_s0_W	extension_s0_pW	extension_s0_B	extension_s0_pB	extension_s0_T	extension_s0_pT	extension_s1_W	extension_s1_pW	extension_s1_B	extension_s1_pB	extension_s1_T	extension_s1_pT	extension_both_W	extension_both_pW	extension_both_B	extension_both_pB	extension_both_T	extension_both_pT	extension_raw_W	extension_raw_pW	extension_raw_B	extension_raw_pB	extension_raw_T	extension_raw_pT	patch_W	patch_pW	patch_B	patch_pB	patch_T	patch_pT	core_W	core_pW	core_B	core_pB	core_T	core_pT	expanded_W	expanded_pW	expanded_B	expanded_pB	expanded_T	expanded_pT	core_change	expanded_change	historical_s0_mirror_diff	historical_s0_mirror_WB	extension_s0_mirror_diff	extension_s0_mirror_WB	patch_mirror_diff	patch_mirror_WB	core_mirror_diff	core_mirror_WB	expanded_mirror_diff	expanded_mirror_WB
0	-	0	0	0	0	0	0	0	0	0	0	0	0	0	1039588159	1	1039585286	0	2079173445	1	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	1039588159	1	1039585286	0	2079173445	1	1039588159	1	1039585286	0	2079173445	1	0	0	0	0	0	0	0	0	0	2873	0	2873
1	K	4	1255017814	0	1293615115	1	2548632929	1	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	928311	1	1035483	1	1963794	0	1255946125	1	1294650598	0	2550596723	1	1255946125	1	1294650598	0	2550596723	1	0	0	0	0	0	0	48	32	-873	-5021	-873	-5021
2	Q	8	592626757	1	611153286	0	1203780043	1	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	450949	1	503799	1	954748	0	593077706	0	611657085	1	1204734791	1	593077706	0	611657085	1	1204734791	1	0	0	0	0	0	0	-24	-22	227	2471	227	2471
3	KQ	12	515749192	0	532169610	0	1047918802	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	60	0	2576	0	2636	0	16750	0	75312	0	92062	0	0	0	0	0	0	0	28	0	1721	1	1749	1	16838	0	79609	1	96447	1	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	371310	0	414198	0	785508	0	516137252	0	532659120	0	1048796372	0	516137252	0	532659120	0	1048796372	0	-1710	-1710	272	-42	0	0	0	-16	-1148	-934	-1148	-934
4	k	1	1293610983	1	1255022867	1	2548633850	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	1035467	1	928279	1	1963746	0	1294646450	0	1255951146	0	2550597596	0	1294646450	0	1255951146	0	2550597596	0	0	0	0	0	0	0	-48	-16	873	-4148	873	-4148
5	Kk	5	1557713536	0	1557709040	0	3115422576	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	2336336	0	2336304	0	4672640	0	1560049872	0	1560045344	0	3120095216	0	1560049872	0	1560045344	0	3120095216	0	0	0	0	0	0	0	0	32	0	4528	0	4528
6	Qk	9	737234320	0	737247632	0	1474481952	0	1600	0	1600	0	3200	0	0	0	0	0	0	0	0	0	0	0	0	0	640	0	640	0	1280	0	640	0	640	0	1280	0	1920	0	1920	0	3840	0	0	0	0	0	0	0	320	0	320	0	640	0	0	0	0	0	0	0	480	0	480	0	960	0	800	0	800	0	1600	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	1137732	0	1137748	0	2275480	0	738373012	0	738386340	0	1476759352	0	738373012	0	738386340	0	1476759352	0	-2880	-2880	0	0	0	0	0	-16	-44	-2232	-44	-2232
7	KQk	13	639930600	0	640423792	0	1280354392	0	1200	0	960	0	2160	0	0	0	0	0	0	0	64	0	448	0	512	0	864	0	768	0	1632	0	864	0	768	0	1632	0	768	0	576	0	1344	0	112	0	8612	0	8724	0	38368	0	325988	0	364356	0	0	0	0	0	0	0	2956	0	9796	0	12752	0	41436	0	344396	0	385832	0	80	0	3580	0	3660	0	2816	0	60857	1	63673	1	0	0	0	0	0	0	0	0	2212	0	2212	0	2896	0	66649	1	69545	1	937920	0	881624	0	1819544	0	640907752	0	641632172	0	1282539924	0	640910568	0	641693029	1	1282603597	1	-13072	-15224	-1732	320	16	32	192	96	-3328	352	-3312	384
8	q	2	611155528	0	592624264	0	1203779792	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	503801	1	450971	1	954772	0	611659329	1	593075235	1	1204734564	0	611659329	1	593075235	1	1204734564	0	0	0	0	0	0	0	24	2	-227	2244	-227	2244
9	Kq	6	737245460	0	737236536	0	1474481996	0	1600	0	1600	0	3200	0	0	0	0	0	0	0	0	0	0	0	0	0	640	0	640	0	1280	0	640	0	640	0	1280	0	1920	0	1920	0	3840	0	0	0	0	0	0	0	320	0	320	0	640	0	0	0	0	0	0	0	480	0	480	0	960	0	800	0	800	0	1600	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	1137732	0	1137748	0	2275480	0	738384152	0	738375244	0	1476759396	0	738384152	0	738375244	0	1476759396	0	-2880	-2880	0	0	0	0	0	-16	44	-2188	44	-2188
10	Qq	10	348649022	0	348647918	0	697296940	0	1600	0	1600	0	3200	0	0	0	0	0	0	0	0	0	0	0	0	0	1120	0	1120	0	2240	0	1120	0	1120	0	2240	0	960	0	960	0	1920	0	0	0	0	0	0	0	560	0	560	0	1120	0	0	0	0	0	0	0	240	0	240	0	480	0	800	0	800	0	1600	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	553864	0	553856	0	1107720	0	349204566	0	349203454	0	698408020	0	349204566	0	349203454	0	698408020	0	-1440	-1440	0	0	0	0	0	8	0	1112	0	1112
11	KQq	14	302983944	0	303212242	0	606196186	0	1200	0	960	0	2160	0	0	0	0	0	0	0	112	0	544	0	656	0	1032	0	864	0	1896	0	1032	0	864	0	1896	0	384	0	288	0	672	0	112	0	4940	0	5052	0	20380	0	168025	1	188405	1	0	0	0	0	0	0	92	0	5491	1	5583	1	20584	0	178456	0	199040	0	40	0	1785	1	1825	1	1372	0	29549	1	30921	1	0	0	0	0	0	0	0	0	1079	1	1079	1	1412	0	32413	1	33825	1	456724	0	429310	0	886034	0	303462080	0	303810441	1	607272521	1	303463452	0	303839990	0	607303442	0	-5767	-6816	553	-136	-38	-16	-120	-48	1193	-24	1155	-40
12	kq	3	532170154	0	515750068	0	1047920222	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	2551	1	60	0	2611	1	74998	0	16792	0	91790	0	0	0	0	0	0	0	1735	1	32	0	1767	1	79284	0	16884	0	96168	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	0	414182	0	371326	0	785508	0	532659334	0	516138186	0	1048797520	0	532659334	0	516138186	0	1048797520	0	-1728	-1728	-272	-314	0	0	0	-16	1148	214	1148	214
13	Kkq	7	640425516	0	639930664	0	1280356180	0	960	0	1200	0	2160	0	0	0	0	0	0	0	448	0	64	0	512	0	768	0	864	0	1632	0	768	0	864	0	1632	0	576	0	768	0	1344	0	8632	0	112	0	8744	0	328040	0	38048	0	366088	0	0	0	0	0	0	0	9748	0	2924	0	12672	0	346420	0	41084	0	387504	0	3620	0	80	0	3700	0	60873	1	2784	0	63657	1	0	0	0	0	0	0	2188	0	0	0	2188	0	66681	1	2864	0	69545	1	881528	0	937824	0	1819352	0	641635852	0	640907400	0	1282543252	0	641696725	1	640910184	0	1282606909	1	-12992	-15120	1732	2052	-16	16	-192	-96	3328	3680	3312	3696
14	Qkq	11	303211642	0	302983784	0	606195426	0	960	0	1200	0	2160	0	0	0	0	0	0	0	544	0	112	0	656	0	864	0	1032	0	1896	0	864	0	1032	0	1896	0	288	0	384	0	672	0	4924	0	112	0	5036	0	167336	0	20516	0	187852	0	0	0	0	0	0	0	5461	1	92	0	5553	1	177721	1	20720	0	198441	1	1765	1	40	0	1805	1	29571	1	1388	0	30959	1	0	0	0	0	0	0	1091	1	0	0	1091	1	32427	1	1428	0	33855	1	429382	0	456772	0	886154	0	303809224	0	303462104	0	607271328	0	303838795	1	303463492	0	607302287	1	-5741	-6802	-553	-689	38	22	120	72	-1193	-1217	-1155	-1195
15	KQkq	15	263033520	0	263034024	0	526067544	0	704	0	704	0	1408	0	0	0	0	0	0	0	640	0	640	0	1280	0	704	0	704	0	1408	0	704	0	704	0	1408	0	0	0	0	0	0	0	4468	0	4468	0	8936	0	213809	1	214471	1	428280	0	0	0	0	0	0	0	7362	0	7194	0	14556	0	225639	1	226133	1	451772	0	1472	0	1472	0	2944	0	25506	0	25426	0	50932	0	0	0	0	0	0	0	880	0	880	0	1760	0	27858	0	27778	0	55636	0	354000	0	353936	0	707936	0	263602033	1	263603135	1	527205168	0	263627539	1	263628561	1	527256100	0	-14380	-16092	0	-662	0	80	0	64	0	-1102	0	-1022
```
