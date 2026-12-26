# C1 · Exact Buchanan Tier-1 closure for Kq and Qk

**Closed with zero unresolved keys and zero unpaired checkmates.** The effective-EP union contains **2,954,156,374** White-start-only keys. The raw-FEN union contains **16,744,202,326**. Both unions have parity **0**. The two raw counts are individually odd.

The domain is orthodox chess from the initial array with either starter, without clocks, repetition or draw stopping. U is the set reachable with White starting and unreachable with Black starting. WTM and BTM denote the literal endpoint turn. V_leg retains a target only if there is a legal EP capture. Raw FEN retains the skipped square after every double push. Both use placement, turn and exact rights.

## Final counts

| Convention | Rights | WTM | BTM | Total | mod 2 | Mates | Open |
|---|---|---:|---:|---:|---:|---:|---:|
| A7 core | Kq (9) | 738,384,152 | 738,375,244 | 1,476,759,396 | 0 | 0 | 0 |
| A7 core | Qk (6) | 738,373,012 | 738,386,340 | 1,476,759,352 | 0 | 0 | 0 |
| A7 core | Union | 1,476,757,164 | 1,476,761,584 | 2,953,518,748 | 0 | 0 | 0 |
| V_leg | Kq (9) | 738,522,824 | 738,555,452 | 1,477,078,276 | 0 | 0 | 0 |
| V_leg | Qk (6) | 738,553,178 | 738,524,920 | 1,477,078,098 | 0 | 0 | 0 |
| V_leg | Union | 1,477,076,002 | 1,477,080,372 | 2,954,156,374 | 0 | 0 | 0 |
| Raw FEN | Kq (9) | 4,186,055,035 | 4,186,047,316 | 8,372,102,351 | 1 | 0 | 0 |
| Raw FEN | Qk (6) | 4,186,052,472 | 4,186,047,503 | 8,372,099,975 | 1 | 0 | 0 |
| Raw FEN | Union | 8,372,107,507 | 8,372,094,819 | 16,744,202,326 | 0 | 0 | 0 |

The V_leg increments over the original checkpoint are 68 per mask. Kq gained 16 WTM and 52 BTM. Qk gained 52 WTM and 16 BTM. The final difference is 178. The masks are disjoint. Reversing ranks, exchanging colours and flipping turn pairs the two-starter intersection across masks without fixed points. Thus the parity of the ordinary White-start reachable union is also 0 under each convention.

### Verbatim final summary.tsv

```text
cr	group	W	B	T	parity
9	v4	737245460	737236536	1474481996	0
6	v4	737234320	737247632	1474481952	0
9	patch	1137732	1137748	2275480	0
6	patch	1137732	1137748	2275480	0
9	v5	640	640	1280	0
6	v5	640	640	1280	0
9	historical_s0	320	320	640	0
6	historical_s0	320	320	640	0
9	active	320	320	640	0
6	active	320	320	640	0
9	mates	0	0	0	0
6	mates	0	0	0	0
9	depth0	25924	156850	182774	0
6	depth0	156808	25784	182592	0
9	depth1	105962	4302	110264	0
6	depth1	4302	106010	110312	0
9	depth2	56	18580	18636	0
6	depth2	18580	56	18636	0
9	depth3	6324	112	6436	0
6	depth3	112	6324	6436	0
9	depth4	0	528	528	0
6	depth4	528	0	528	0
9	depth5	572	0	572	0
6	depth5	0	572	572	0
9	depth6	0	156	156	0
6	depth6	156	0	156	0
9	depth7	154	0	154	0
6	depth7	0	154	154	0
9	core	738384152	738375244	1476759396	0
6	core	738373012	738386340	1476759352	0
9	LEGAL	738522824	738555452	1477078276	0
6	LEGAL	738553178	738524920	1477078098	0
9	D	3447461747	3447410812	6894872559	1
6	D	3447418218	3447452139	6894870357	1
9	A+	70784	81372	152156	0
6	A+	81396	70764	152160	0
9	A-	0	0	0	0
6	A-	0	0	0	0
9	RAW	4186055035	4186047316	8372102351	1
6	RAW	4186052472	4186047503	8372099975	1
```

## Closure evidence

I copied S03 into C1 and kept the inherited output in `inherited_s03/`. There was no mixed.bin in the workspace at initial inspection. The local build used Apple Clang, C++20, Homebrew libomp, four workers, assertions enabled and the read-only `../../t20_cleanroom_qc` header. All processing was local. An initial unmodified-search pass was stopped after a confirmed 3,000,000-node cutoff. Its completed first 585,942 rows match the new run byte for byte.

The clean pass used `S03_LIMIT=3000000` and the a3 refinement below. It covered 13,728 core frames, 2,050,307,032 core products, 605,840 envelope frames and 87,703,129,984 envelope products. The fixed-mask forward search expanded through depth eight, with the last new keys at depth seven. The raw pre-merge log in `clean/out/solve.log` and its copy in `out/solve.log` end with 32 open **depth-three** rows. The final authority is `out/closure.log`, `out/summary.tsv` and the empty `out/open.tsv`. The pre-merge 638,874 records plus 32 individually closed rows give 638,906. The pre-merge 12,167,901 forward edges plus 640 edges from those rows give the independently recounted 12,168,541.

### Original and subsequent frontier

* The 32 original depth-two bishop captures were single-starter. `roots.cpp` rebuilt the core without the envelope and ran a fresh reverse queue for each row. Eight queues each exhausted at 53, 59, 60 and 66 nodes. The depth-six position had both starters. Its second arrival was found after 927,921 dequeues. The original arrival is independently recovered from a depth-five parent in `depth6-arrivals.tsv`. The other arrival includes `g2g1n` and is printed below. Its base has a3, Rb1 and Rg8 displaced. Both searches and the replay use the actual turn.
* The 32 roots had 576 fixed-mask moves. Of these 472 were paired and 104 were single-starter children. The 104 arose from 16 a2a3, 16 a2b3, 16 c2b3, 16 c2c3, 8 e2e3 and 32 f2f3. The clean pass already contained 72 of these. The remaining 32 captures on b3 are stored in `solved-depth3.tsv`, 16 per starter. Fresh searches in `certify.cpp` exhausted all 104 exclusions in 55–203 visits each. Their 2,368 fixed-mask moves were all paired. This ends the supplemental subtree. The other 888 moves from the 136 sources lose rights.
* For 2,704 paired children a suffix starts at a certified paired first exit. The base is outside the core, has an actual legal edge from a reachable core parent and is absent from the completed 365,366-row depth-zero single-starter set. This use of absence requires the complete first-exit pass. No arbitrary off-table position is labelled paired. For the other 136 children, `routes.py` constructs two complementary core starts. A split g-pawn advance changes the starter. The pawn captures on h7, the h8 rook recaptures and the remaining moves restore the requested endpoint. Both routes were replayed for every target. The stored candidate suffixes in `trial/last138.tsv` are checked again by `certify.cpp`. The program verifies base membership, replays moves, and reruns single-starter exclusions. Python independently regenerates every outgoing move and checks exact child sets and both orientations.
* The strengthened material cut in `retro.hpp::wallKq` allows a2 or a3 with b2 through g2 intact. A pawn on a3 must come from a2 since b2 never moved. With eight black pawns, both black rooks and bishops, at least 15 black men, g7 and h7 or h6, White has made at most one capture. The h-pawn cannot pass the h-pawn on its own file, get around g7 after changing files, or promote. A g-file survivor requires one black loss. Under the extra c1 bishop condition the white queen is boxed and both bishops can only have stayed home or died. Black b7, c7 and c6 require d7xc6. With both white rooks and knights surviving there is no c6 victim. The clean pass used the narrower two-black-knight case. The continuation also covers a missing knight with the queen present. The exclusion relies on the one-capture bound and permits either missing officer type.

## Raw-FEN accounting and mate check

For each mask and literal turn, **RAW = LEGAL + D − active + A+ − A−**. A nonempty raw target determines its last double and source placement. Previous EP fields cannot affect a double, so the source is counted once per exclusive EP-erased fibre. `sweep.hpp` counts clear doubles from unchecked dense sources. `export.cpp` recounts the dense contribution, tests ambiguous EP fibres, and generates legal doubles from the V5 and sparse sources. There were 3,160,392 such nondense doubles, with no mating result.

A paired effective position can have an exclusive raw dash only when the other starter needs a double. The saturation pass logs any necessary double entry lacking paired non-double arrivals. The retrograde pass adds paired candidates with a geometrically possible double. The continuation includes all 600 distinct effective-empty children of the 32 added rows conservatively. `raw.cpp` tested 298,508 + 459,262 + 600 = 758,370 distinct candidates under NONE_RAW, which forbids a last double. It made 11,264,221 visits with zero open and 304,316 exclusive raw dash keys. No empty effective single lost its dash. Every such sparse key has a replayed non-double parent and the dense core has no terminal double. The 640 active keys per mask are each counted exactly once.

In the dense core the only possible check is a knight. The two home pawns at c2 and g2 exclude those origins, leaving d3 or f3. Two knight checks cannot arise on one legal last move. The home e-pawn can take the sole checker without exposing a slider. Reflect for Black. A dense-source double cannot check the fixed enemy king, and it cannot uncover a home slider or wing rook against that king. V5 and the entire sparse ledger were tested for mate. Python also checked the raw additions. This establishes zero unpaired checkmates in both conventions.

## Handoff to C6

All output paths below are absolute. The per-mask exports include the overlapping historical EP family so C6 can scan every sparse key. The 319,520 Kq rows split 138,992 WTM and 180,528 BTM. The 319,386 Qk rows split 180,486 WTM and 138,900 BTM. The sparse scan found 37,582 e1g1 and 52 e8c8 in Kq, and 37,573 e8g8 and 52 e1c1 in Qk. V5 adds 320 short castles per mask separately. Dense short castles require the core traversal.

- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/mixed.bin`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/Kq.bin`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/Kq.tsv`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/Qk.bin`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/Qk.tsv`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/castle_sources.tsv`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/SCHEMA.md`
- `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact/out/SHA256SUMS`

### Ledger formats

Use the effective-EP ledger. The literal per-clan files and the combined file are two views of the same rows. Use either one. All keys are clockless. Text is ASCII, tab-delimited, with LF endings. FEN4 contains placement, side to move, castling rights, and either a strictly legal EP target or a dash.

| File | Contents |
|---|---|
| mixed.bin | Original S03 normalized format, both starters in Kq. All supplemental rows are merged in depth order. Do not append another file. |
| Kq.bin, Qk.bin | Already literal White-only endpoints, filtered in mixed order, one file per rights mask. |
| Kq.tsv, Qk.tsv | Literal binary order with a header. Columns are depth, fen, parent, uci. The last two are a verified incoming edge. Depth zero comes from the dense core or a V5 meeting, subsequent parents are in the same file at depth one less. |
| castle_sources.tsv | All legal castles from these sparse endpoints. Columns are cr, depth, fen, uci, child. Rights drop on this move. This table makes no claim about pairing at the destination. |
| summary.tsv | cr, group, W, B, T, parity. W and B are literal turns, not starters. |
| raw-edits.tsv | Headerless. Normalized starter mask 1 or 2, then normalized FEN4. These are the added raw empty-field keys. |
| raw-minus.tsv | Headerless. One literal FEN4 per effective empty-field key lost when only double-push arrivals exist. |

### Binary

No header or trailer. Each record has five little-endian unsigned 64-bit words, 40 bytes in all. Python unpack format is <5Q. Bit 0 is a1 and bit 63 is h8. For the first three words a, b, c, the square's type code is its a bit plus twice its b bit plus four times its c bit. Codes 0 through 6 denote empty, pawn, knight, bishop, rook, queen, king. Code 7 is invalid. In word four w, bit 4 indicates White to move when set. Restore White occupancy as w OR 16. Black occupancy is (a OR b OR c) XOR White occupancy. The e1 king is always White.

Word five is (depth << 9) | (s << 8) | (ep + 1). A zero low byte means no EP, otherwise subtract one. In mixed.bin, s=0 means literal Kq. For s=1 convert the stored Black-only Kq to White-only Qk by mapping every square i to i XOR 56, including EP if present, exchanging piece colours and flipping turn. In the literal files s is always zero and the file name fixes rights. Never reflect a literal Qk row again.

### Census boundary

The sparse ledger includes the historical Fam1 effective EP keys. Add it once to v4 + patch + v5. When using the A7 core sum instead, omit the overlapping Fam1 rows. The effective sparse tables do not enumerate the raw double-push targets. For a full castle-source audit also use the dense 16-pawn core and V5. C1 counts only histories retaining the endpoint rights. C6 evaluates exits after rights loss.

## Gate 1–4 self-audit

| Gate | Verdict | Test and proof boundary |
|---|---|---|
| 1 · Premises | PASS | Both-starter eight-ply rook strippers were replayed for each mask. They restore placement, turn and empty EP. Rights decrease, so kings and protected rooks never moved and no castle occurred in a history retaining both rights. Erasing unused rights preserves such a transcript. Prefixing the stripper proves the converse. No higher-clan parity or castling-destination assumption enters C1. |
| 2 · Prose and code | PASS | Core means v4 + patch + v5 + historical_s0. LEGAL means v4 + patch + v5 + the deduplicated sparse ledger. The verifier compares all 30 A7 W/B/T cells by cr, checks tau and expanded, and compares both input files bytewise. The raw identity is checked by turn. The two literal ledgers reconstruct the normalized one exactly. |
| 3 · Adversarial cases | PASS | Reflection swaps turn, starter, colour and EP rank. Both rook strippers, both castle lengths, attacked transit squares, lost rights, pinned and legal EP, underpromotion and the complete supplemental move sets were checked. A node ceiling produces an open row. Only a witnessed second starter or exhaustion with valid cuts closes a query. |
| 4 · Forced and assumed | PASS for C1 | Starter bits are inherited only from reachable parents or replayed paths. A single starter requires exclusion of the other. The proof uses the S03 dense-core confinement and phase argument, A7 corrected meeting classification, and the clean-room engine. The A7 games and gate predicates were rechecked. Python does not independently enumerate the billions of core products or re-prove every reverse cut. No status of a one-right castling destination is posited. |

The counts are computational results under those premises. The raw totals were computed by the C++ source-fibre and restricted-last-ply passes. Python verified the ledger, additions, arithmetic and local move semantics. It did not enumerate a second full raw graph.

## Reproduction and verification

Working directory is `/Users/computer/checkmate-work/tracks/closure/c01_kq_qk_exact`. Run `bash run_c1.sh` to reproduce the clean pass and the continuation with the saved trial witnesses. `bash run_c1.sh resume` uses the already certified branch files and clean output. The solve stage deliberately retains its pre-merge cutoffs for audit. The source S03 directory was left unchanged.

The local package is python-chess 2.0.0. The copied `verify.py` accepts this version with assertions enabled. Its C1 mode retains the core, meeting games, walks, binary scans and arithmetic, and compares every sparse castle with the exported move and child. The original four-clan destination-join section is separate. Those proofs belong to C6 and the other castling tracks. Earlier exploratory logs are under `trial/`. Two missing text suffixes caught by replay were corrected before the final checks.

### Verbatim python-chess outputs

#### verify.log

```text
python-chess 2.0.0 assertions on C1 endpoints
core and raw arithmetic OK
meeting gates, games and legal EP OK Counter({'a8': 1440, 'a1': 1440, 'h8': 1440, 'h1': 1440})
input/leaks.bin.gz Counter({(5, True): 1680747, (5, False): 1680367}) mates Counter() active Counter()
out/mixed.bin Counter({(9, False): 180528, (6, True): 180486, (9, True): 138992, (6, False): 138900}) mates Counter() active Counter({(9, True): 320, (6, False): 320, (6, True): 320, (9, False): 320})
mixed sparse castle sources Counter({(9, 'exterior', 'e1g1'): 37422, (6, 'exterior', 'e8g8'): 37413, (9, 'EP', 'e1g1'): 160, (6, 'EP', 'e8g8'): 160, (6, 'exterior', 'e1c1'): 52, (9, 'exterior', 'e8c8'): 52})
mixed V5 castles Counter({(6, 'V5', 'e8g8'): 320, (9, 'V5', 'e1g1'): 320})
{
  "core": {
    "9": [
      738384152,
      738375244,
      1476759396
    ],
    "6": [
      738373012,
      738386340,
      1476759352
    ],
    "union_parity": 0
  },
  "LEGAL": {
    "9": [
      738522824,
      738555452,
      1477078276
    ],
    "6": [
      738553178,
      738524920,
      1477078098
    ],
    "union_parity": 0
  },
  "RAW": {
    "9": [
      4186055035,
      4186047316,
      8372102351
    ],
    "6": [
      4186052472,
      4186047503,
      8372099975
    ],
    "union_parity": 0
  },
  "open": 0,
  "mates": 0,
  "scope": "C1 endpoints",
  "sparse_castles": 75259
}
C1 verify.py PASS, failures=0
```

#### verify_branches.log

```text
python-chess 2.0.0
depth 6 second starter replayed in both orientations: f7f5 h6g8 f5f4 g2h3 f4f3 f1g2 f3g2 f2f3 g2g1n e3g2 e4f6 g8f6
depth 2 exhausted queues [(53, 8), (59, 8), (60, 8), (66, 8)]
272 paired g-file continuations replayed for 136 targets, including mirrors
paired suffixes 2840 plies before reflection 17344
subtree sources 136 fixed-mask edges 2944 by (depth, paired) [((2, False), 104), ((2, True), 472), ((3, True), 2368)]
rights-losing moves excluded 888
frontier and child replay PASS, failures=0
```

#### integrity.log

```text
python-chess 2.0.0 full literal and normalized ledger audit
A7 master_exact.tsv and r2_full.tsv byte-identical
replayed 100000
replayed 200000
replayed 300000
replayed 400000
replayed 500000
replayed 600000
unique records 638906 replayed parents 638906 duplicate, malformed, invalid, mate, mismatch counts all 0
WTM/BTM [((6, False), 138900), ((6, True), 180486), ((9, False), 180528), ((9, True), 138992)] effective EP [((6, False), 320), ((6, True), 320), ((9, False), 320), ((9, True), 320)] checks [(6, 16864), (9, 16856)]
castle source reconciliation [((6, 'e1c1'), 52), ((6, 'e8g8'), 37573), ((9, 'e1g1'), 37582), ((9, 'e8c8'), 52)]
depth 6 original arrival witnesses 1
checkpoint roots and branch membership match
raw-minus.tsv 0 valid, unique, mates 0
raw-edits.tsv 304316 valid, unique, mates 0
D and A- recount matched, raw arithmetic checked by verify.py
all depths, both turns, both masks PASS, failures=0
```

#### closure.log

```text
python-chess 2.0.0 castling through check, missing rights, EP pin and legal capture, both orientations PASS
Kq all empty-EP sparse rows have non-double witnesses. Active targets [('b6', 160), ('c3', 160), ('d6', 160), ('e3', 160)]
Qk all empty-EP sparse rows have non-double witnesses. Active targets [('b3', 160), ('c6', 160), ('d3', 160), ('e6', 160)]
core union WTM 1476757164 BTM 1476761584 total 2953518748 parity 0
LEGAL union WTM 1477076002 BTM 1477080372 total 2954156374 parity 0
RAW union WTM 8372107507 BTM 8372094819 total 16744202326 parity 0
consolidated C1 closure open=0 mates=0 failures=0
```

### File integrity

```text
1eaab507ce5fd0568a5800f9062f6f7d9182fad0ec5a0a6f101bb423fc186d86  mixed.bin
ebf9cc4810f82c8124e20aebbd04365bffcddfe7a528789303c720f77a9cc7a5  Kq.bin
30b8cf8f1a648f15f3b05c2766ad22e2d851dd9f4bae5999c4ac6ccb078f8723  Kq.tsv
58e5e86b9f919aa5113721fb54ab74f1b51374f6c663a02549b7b9056fc3a2ae  Qk.bin
181f6bc47c506c79083ebe268c81919b037c90e70eeeb517a2892316768247ef  Qk.tsv
36d84630cc7f8711babf20737532beb5657daa9d97b9a01b0cf39766339399d3  castle_sources.tsv
8d96f0ceb01451dad6f8753d0895f8e8c65dd5861fa044f2f27fbf486a3e81ec  SCHEMA.md
194ecc3000131fd202f026f56b7d2a9143fd64b559a04fe0f48056787bbf0922  summary.tsv
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855  open.tsv
13bb8d1162f422e975f2517291f385ce90350edd9f03312018cf76259bc5c892  recheck.tsv
7c10342adf4847a886c003a0765ed816d9fe24d0d7e526b37e568fcdb0a9f578  branches.tsv
6a4af608b4bdddc0eb072648ec2c43a304c5f7c34552ca1d5d156fafed522a88  routes.tsv
f3488b749be1c0da24fc91225aa7af3f11d010059cfba129536032383673ea8f  depth6-arrivals.tsv
b20e56ab1266a670e352de594560ec0a7b5f6c8490d4cd105d123afa8d13b9ef  solved-depth3.tsv
20880f9769726157fd097bab65b77d56f230576f4b5ce19dcf866f379d24e1a2  raw-edits.tsv
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855  raw-minus.tsv
20880f9769726157fd097bab65b77d56f230576f4b5ce19dcf866f379d24e1a2  raw-results.tsv
6f61c94a40a52b001488ba515986fd0ab809cb92fc6901703084fd7137404805  recount.tsv
71d68babb9464f28131389d652166402b7875692cfdb9687487ee0e81c46b1c2  verify.log
127bce5628d46eb33b643e3a686932bd11c412bc1ae8215547e60beda95cc1da  verify_branches.log
7f31ccb55578700e7d144598f7e1bb4878158e7357020c564bbfbe0c8e532b08  integrity.log
dcd973929724670a314e010ab661b0983ade4a45f21c97ee54d528b8579859ec  closure.log
```

```text
mixed.bin: OK
Kq.bin: OK
Kq.tsv: OK
Qk.bin: OK
Qk.tsv: OK
castle_sources.tsv: OK
SCHEMA.md: OK
summary.tsv: OK
open.tsv: OK
recheck.tsv: OK
branches.tsv: OK
routes.tsv: OK
depth6-arrivals.tsv: OK
solved-depth3.tsv: OK
raw-edits.tsv: OK
raw-minus.tsv: OK
raw-results.tsv: OK
recount.tsv: OK
verify.log: OK
verify_branches.log: OK
integrity.log: OK
closure.log: OK
```
