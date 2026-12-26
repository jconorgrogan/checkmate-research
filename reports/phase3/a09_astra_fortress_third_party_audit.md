# A09 | Independent audit of six chess fortress certificates

**Third-party audit · 26 December 2026**  
Scope covers the [P2-15 report](../phase2/p2_15_machine_synthesized_8piece_fortress.md), [InvariantDefense.lean](../../lean-checkmate/Checkmate/InvariantDefense.lean) and the two new [A09 artifacts](../../tracks/phase3/a09_fortress_audit/).

> **Executive verdict**
>
> **Target 1A — PASS.** The four P2-15 policies for 5p f7, 5p g7, 8p and 9p prevent White from checkmating Black from the 13 supplied seeds. Two chess engines agreed on all **124,305 stored states**, **748,360 certified transitions**, **2,094,894 transcript records** and **1,181 counters**. There were zero closure leaks, illegal policy moves, en passant holes or unreachable entries.
>
> **Target 1B — FAIL / CORRECTIONS REQUIRED.** The abstract Lean safety proofs stand. Kernel-checked examples expose the history drop in `FideAttackerWinsDef` and the ineffective `miniKQvsKRP` blunder. All 21 theorems are axiom-free, but `SafetyGame.toDefeatFortressGame` depends on `propext`, `Classical.choice` and `Quot.sound`. The report lists 14 declarations in place of 21 theorems plus the reflection constructor, conflates optional claims with forced cutoffs and overstates links to `FideValueVacuity` and full-board chess. Restrict the 9p king and rook barriers to full-material White-to-move states, correct “5-piece” to “6-piece” for the pawn core and remove the impossible `1. Kxg6`. See §§3 and 6–8.
>
> **Target 2 — PASS.** A09 synthesized and dual-verified a **10-piece** queen-versus-rook chain beyond the eight-piece scope and a **9-piece** rookless, queenless opposite-coloured-bishop fortress with White a pawn ahead. The two new artifacts add **18,114 states** and **107,678 certified transitions**. Both transcript hashes matched. Two other bounded searches failed.

**What the pass means.** Black has a specified legal response to every covered White continuation until a safe exit. This proves a one-sided non-loss against White's checkmating objective. It leaves open whether Black can force a win. It gives no evaluation of other placements of the same material. All state totals sum entries across artifacts without cross-certificate deduplication.

## 1. Evidence and verification standard

The initial C++ and Python audit implementations were written before inspecting P2-15's Python verifier. No P2-15 chess code entered either auditor. The C++ engine implements its own move generation, legal filtering, castling, promotion, en passant, parsing and serialization. Python independently generates moves with the installed **`chess` 2.1.0** module under Python 3.12.3. Its distribution metadata identifies `chess`, with no separate `python-chess` distribution entry. A09's bonus synthesizer reuses the A09 C++ engine. The independent cross-check for those artifacts is Python. The two Python auditors in P2-15 and A09 share the underlying chess library.

The Supervisor ran the binaries and Lean on RunPod with the requested two-thread setting. This review read the synced evidence, compared all six pairs of JSON counters byte for byte, recomputed the six compressed input digests from local copies and reconciled the two logged SHA-256 values and reported record counts for every transcript. The decompressed traces themselves were not synced. Their digests come from the remote byte comparisons, with no local chess replay. The original four local input sizes agree with the remote log. The remote logs do not independently bind those four inputs to compressed-file digests.

**Evidence trail.** [Perft](../../tracks/phase3/a09_fortress_audit/run_turn2/perft.log) · [original C++](../../tracks/phase3/a09_fortress_audit/run_turn2/original-cpp.log) · [original Python](../../tracks/phase3/a09_fortress_audit/run_turn2/original-python.log) · [counter pairs](../../tracks/phase3/a09_fortress_audit/run_turn2/original/) · [synthesis](../../tracks/phase3/a09_fortress_audit/run_turn2/bonus-synthesis.log) · [10-piece audit](../../tracks/phase3/a09_fortress_audit/run_turn2/bonus-audits/10p_chain/) · [bishop audit](../../tracks/phase3/a09_fortress_audit/run_turn2/bonus-audits/9p_ocb/) · [Lean audit](../../tracks/phase3/a09_fortress_audit/run_turn1/lean-audit.log) · [explicit build](../../tracks/phase3/a09_fortress_audit/run_turn2/lean-explicit-axiomcheck.log).

The first Python run failed in the reporting function after the 8-piece comparison. Its two-element tablebase-ratio tuple used `i` instead of `i-2`. Turn 2 corrected that error, removed the failing call from exception handling and reran all four. The final logs show four C++ passes, `ALL CHECKS PASS []` and two additional `SINGLE PASS []` results.

### 1.1 Tests and closure argument

| Mandatory position | Depth | Expected | Observed |
|---|---:|---:|---:|
| Initial | 4 | 197,281 | 197,281 |
| Kiwipete | 3 | 97,862 | 97,862 |
| Endgame EP and pins | 4 | 43,238 | 43,238 |
| Promotion, check and castling | 3 | 9,467 | 9,467 |

The [C++ self-test](../../tracks/phase3/a09_fortress_audit/astra_independent_verifier.cpp#L318) also exercised two otherwise identical EP positions. Removing a rook converts an illegal horizontal discovery into a legal EP capture. The compilation logs are empty and all runs show `SELFTEST PASS`.

1. **A0.** Validate nonempty distinct seeds, legal White turn, canonical four-field keys, main piece count and explicit membership. The original run additionally matched every published seed.
2. **A1.** Reject duplicate object keys and WTM entries, wrong counts or turns, missing or adjacent kings, check on the nonmover, back-rank pawns, inconsistent castling or EP, and noncanonical input. Python checks both `status()` and `is_valid()`. No stored WTM state was terminal. No BTM key was mated or stalemated.
3. **A2.** For every legal White move, demand a matching BTM key or a sound exit. Black mate always fails. All legal Black alternatives are also generated for the transcript.
4. **A3.** Require exactly one legal selected UCI move including the promotion suffix as applicable. Its child must match a WTM key or exit. The legal alternatives outside this policy have no closure obligation.
5. **Reachability.** BFS starts at all seeds and follows all White moves and selected Black replies. Every stored key was reached. This graph omits clocks and repetition history. The result concerns reachability before imposing history cutoffs.
6. **Induction.** Any first Black mate would require an earlier failure of exclusion, closure or exit soundness. Stalemate and White mate terminate play. At a bare-White-king exit both kings remain, White has exactly one man and no non-king material. White can never regain a pawn or legally check with adjacent kings, even with cooperation. This one-sided impossibility supports the mating-material test relevant to Art. 6.9. Art. 5.2.2 dead position requires impossibility for **both** players. Black may retain mating material here.

### 1.2 Identities and digests

The IDs below identify the certificate and material. Material differences use Q=9, R=5, B=N=3, P=1. Input hashes cover the gzip bytes. Transcript hashes cover the uncompressed ordered records, including LF terminators.

| ID | Input file | White vs Black | White balance | Bytes | KiB |
| --- | --- | --- | --- | --- | --- |
| 5f | [cert_5p_kq_krp_f7.json.gz](../../tracks/phase2/p2_15/cert_5p_kq_krp_f7.json.gz) | KQ vs KRP f7 | +3 | 54,616 | 53.336 |
| 5g | [cert_5p_kq_krp_g7.json.gz](../../tracks/phase2/p2_15/cert_5p_kq_krp_g7.json.gz) | KQ vs KRP g7 | +3 | 105,186 | 102.721 |
| 8R | [cert_8p_kqph5_kr3p.json.gz](../../tracks/phase2/p2_15/cert_8p_kqph5_kr3p.json.gz) | KQP vs KR3P | +2 | 240,441 | 234.806 |
| 9R | [cert_9p_kqph5_kr4p.json.gz](../../tracks/phase2/p2_15/cert_9p_kqph5_kr4p.json.gz) | KQP vs KR4P | +1 | 97,023 | 94.749 |
| 10R | [cert_10p_chain.json.gz](../../tracks/phase3/a09_fortress_audit/cert_10p_chain.json.gz) | KQP vs KR5P | 0 | 52,014 | 50.795 |
| 9B | [cert_9p_ocb.json.gz](../../tracks/phase3/a09_fortress_audit/cert_9p_ocb.json.gz) | KB3P vs KB2P | +1 | 29,105 | 28.423 |

| ID | Input SHA-256 |
| --- | --- |
| 5f | `62ac8ec56ef0d3dee6eeefc912303f0e4ccc85f938526cf648c12b2c948cb816` |
| 5g | `e34e2a66174947c3d792f3c1a3bc27987b0e69dd6d4f127dedc7c532985de550` |
| 8R | `97d3ccceb065d1ce05362abc7109edade5dc65814547ccbe83fa752fbaa58ad4` |
| 9R | `ae3254687d36d5cf50ce79e7f95ab810ed312749fde0cd447114dc32821dc7a0` |
| 10R | `4e844a90bf1fec75daae0a1535a445a78fa1e96b9195be8fa6aefa37942bd913` |
| 9B | `2cb24521cf3b667c336c1f8b3a83ab4f921f46963c3e14a76600715847a62ee6` |

| ID | Decompressed transcript SHA-256, identical for both engines |
| --- | --- |
| 5f | `48b1c6825d50f125c6987dbd4929beb131b763224e920cc3ba91ea4d90d1faef` |
| 5g | `77617e9831bb99998b0c119c1009cbdf1496c2329766967dcbc5fe92422fe4d3` |
| 8R | `871b3af5bef6f87579f040b2c0555b497acb9eb1de7e7cd59c58aef01e98e39a` |
| 9R | `0656a39dea7f1dcd70b4218faa82a6a8a6c51184ef75d1919521b97158acbfb1` |
| 10R | `f5848b52365dcd4ad5fcf02cd4722160157b48c48469bd330914c3549136a70a` |
| 9B | `5d4ab7f6aa947484f932428d60a3113a1b2d2e42c1a344c8888e7b1005762740` |

The four P2-15 files total 497,266 bytes (485.61 KiB). The two new files total 81,119 bytes. Re-synthesis may change the recorded time and compressed bytes. Preserve these artifacts for hash reproduction.

## 2. Complete certificate accounting

### 2.1 Coverage

| ID | Seeds | WTM reached | BTM reached | Total | White moves | Policy moves | Certified edges | Dead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5f | 3 | 3,602 | 10,508 | 14,110 | 84,427 | 10,508 | 94,935 | 0 |
| 5g | 4 | 7,469 | 20,141 | 27,610 | 178,422 | 20,141 | 198,563 | 0 |
| 8R | 4 | 15,990 | 43,184 | 59,174 | 286,030 | 43,184 | 329,214 | 0 |
| 9R | 2 | 7,347 | 16,064 | 23,411 | 109,584 | 16,064 | 125,648 | 0 |
| 10R | 1 | 4,378 | 7,514 | 11,892 | 59,185 | 7,514 | 66,699 | 0 |
| 9B | 1 | 2,824 | 3,398 | 6,222 | 37,581 | 3,398 | 40,979 | 0 |

| ID | All Black legal moves | Records | Counters | CRC32 decimal | Record differences | Counter differences |
| --- | --- | --- | --- | --- | --- | --- |
| 5f | 155,164 | 253,701 | 167 | 2141547977 | 0 | 0 |
| 5g | 281,808 | 487,840 | 189 | 4044012162 | 0 | 0 |
| 8R | 623,185 | 968,389 | 482 | 4115530428 | 0 | 0 |
| 9R | 251,969 | 384,964 | 343 | 1330036598 | 0 | 0 |
| 10R | 119,667 | 190,744 | 248 | 2923315519 | 0 | 0 |
| 9B | 34,610 | 78,413 | 160 | 320217834 | 0 | 0 |

| Scope | WTM | BTM | Entries | White moves | All Black moves | Certified edges | Records | Counters |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| P2-15 | 34,408 | 89,897 | 124,305 | 658,463 | 1,312,126 | 748,360 | 2,094,894 | 1,181 |
| A09 | 7,202 | 10,912 | 18,114 | 96,766 | 154,277 | 107,678 | 269,157 | 408 |
| All six | 41,610 | 100,809 | 142,419 | 755,229 | 1,466,403 | 856,038 | 2,364,051 | 1,589 |

For each certificate, **records = entries + legal White moves + all legal Black moves** and **certified edges = legal White moves + BTM entries**. The `S` records include check/terminal status, policy and move count. Sorted `M` records include UCI, raw and effective child keys, adjacency, EP legality, membership and the certified outcome or a skip marker. Python compares each line before checking the aggregate counters. The hashes supplement the line comparison.

### 2.2 Exits and move breakdown

| ID | White bare king | Stalemate BTM | Stalemate WTM | White mate | Black mate |
| --- | --- | --- | --- | --- | --- |
| 5f | 2,977 | 0 | 0 | 0 | 0 |
| 5g | 5,344 | 0 | 0 | 0 | 0 |
| 8R | 1,010 | 0 | 25 | 25 | 0 |
| 9R | 1,099 | 0 | 18 | 0 | 0 |
| 10R | 932 | 0 | 3 | 0 | 0 |
| 9B | 0 | 0 | 0 | 0 | 0 |

There are **10,430** bare-king exits, **43** WTM stalemates and **25** White mates in P2-15. Across all six the counts are **11,362**, **46** and **25**. These are transition counts. Bare king has priority over terminal classification. The counters show no overlap. Queen removal is never used as an independent exit test.

Move cells show total moves followed by captures in parentheses. B columns refer to selected replies.

| ID | W king | W queen | W bishop | B king | B rook | B bishop | B pawn | B captures of wQ |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5f | 18,451 (0) | 65,976 (1,825) | 0 (0) | 4,976 (605) | 5,230 (2,070) | 0 (0) | 302 (302) | 2,977 |
| 5g | 38,672 (0) | 139,750 (3,703) | 0 (0) | 8,837 (825) | 10,696 (3,911) | 0 (0) | 608 (608) | 5,344 |
| 8R | 82,163 (183) | 203,867 (9,919) | 0 (0) | 26,198 (1,674) | 15,552 (2,057) | 0 (0) | 1,434 (1,432) | 4,153 |
| 9R | 37,958 (164) | 71,626 (4,266) | 0 (0) | 8,682 (628) | 6,777 (1,349) | 0 (0) | 605 (593) | 1,471 |
| 10R | 21,761 (108) | 37,424 (2,266) | 0 (0) | 2,749 (504) | 4,468 (1,826) | 0 (0) | 297 (296) | 1,694 |
| 9B | 15,297 (0) | 0 (0) | 22,284 (0) | 0 (0) | 0 (0) | 3,398 (0) | 0 (0) | 0 |

### 2.3 En passant and promotion

| ID | All B pawn moves | Singles | Ordinary captures | Doubles | Raw e6 | Raw f6 | Raw g6 | Adjacent | Legal EP |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5f | 15,415 | 7,993 | 302 | 7,120 | 0 | 7,120 | 0 | 0 | 0 |
| 5g | 30,829 | 15,612 | 608 | 14,609 | 0 | 0 | 14,609 | 0 | 0 |
| 8R | 93,530 | 66,634 | 2,817 | 24,079 | 0 | 0 | 24,079 | 24,079 | 24,079 |
| 9R | 53,536 | 37,487 | 1,346 | 14,703 | 6,914 | 0 | 7,789 | 7,789 | 7,789 |
| 10R | 31,251 | 24,190 | 592 | 6,469 | 2,968 | 0 | 3,501 | 3,501 | 3,501 |
| 9B | 6,398 | 3,199 | 0 | 3,199 | 0 | 0 | 3,199 | 3,199 | 3,199 |

| ID | White pawn moves | Selected B singles | Selected B captures | Selected doubles, either side | EP captures | Promotions Q/R/B/N | EP keys | Castle keys |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5f | 0 | 0 | 302 | 0 | 0 | 0/0/0/0 | 0 | 0 |
| 5g | 0 | 0 | 608 | 0 | 0 | 0/0/0/0 | 0 | 0 |
| 8R | 0 | 2 | 1,432 | 0 | 0 | 0/0/0/0 | 0 | 0 |
| 9R | 0 | 12 | 593 | 0 | 0 | 0/0/0/0 | 0 | 0 |
| 10R | 0 | 1 | 296 | 0 | 0 | 0/0/0/0 | 0 | 0 |
| 9B | 0 | 0 | 0 | 0 | 0 | 0/0/0/0 | 0 | 0 |

All **60,511** P2-15 doubles were off policy. Of these, **31,868** created a legal EP right. Across six artifacts the figures are **70,179** and **38,568**. Every double creates the raw target. The effective key keeps it only if a king-safe EP capture exists. All legal rights here follow g7–g5 against h5. The other raw targets disappear. Neither raw nor effective double-push children hit stored keys, which is harmless for off-policy moves. No stored White pawn reaches rank 7 or 8. The 8R, 9R and 10R entries each have one White pawn on rank 5. The 9B entries each have one on ranks 3, 4 and 5. These runs exercise no actual promotions or selected EP captures. Perft supplies separate regression evidence, without exhausting the chess rules.

### 2.4 Material layers and geometry

Each cell lists piece count → number of keys. Shell counts use the pair (Black king, Black rook) when a rook exists.

| ID | WTM layers | BTM layers | Main W shells | All W shells | All B shells |
| --- | --- | --- | --- | --- | --- |
| 5f | 5 → 3,602 | 5 → 10,237, 4 → 271 | 6 | 6 | 6 |
| 5g | 5 → 7,469 | 5 → 19,609, 4 → 532 | 8 | 8 | 8 |
| 8R | 8 → 11,594, 7 → 1,724, 6 → 1,829, 5 → 532, 4 → 311 | 8 → 35,354, 7 → 4,109, 6 → 1,931, 5 → 1,031, 4 → 759 | 37 | 109 | 109 |
| 9R | 9 → 4,368, 8 → 642, 7 → 1,434, 6 → 471, 5 → 432 | 9 → 11,188, 8 → 1,779, 7 → 1,659, 6 → 537, 5 → 901 | 19 | 67 | 67 |
| 10R | 10 → 2,376, 9 → 856, 8 → 606, 7 → 318, 6 → 222 | 10 → 4,858, 9 → 1,385, 8 → 663, 7 → 357, 6 → 251 | 4 | 41 | 41 |
| 9B | 9 → 2,824 | 9 → 3,398 | — | 0 | 0 |

For 9B the schema reports one main pair `h8/-`. The dash is an absent-rook sentinel. There are zero actual rook shells.

White king rank histograms, with zero for absent ranks, give the scope of each claimed barrier.

| ID | Scope | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5f | Main W | 691 | 690 | 729 | 767 | 725 | 0 | 0 | 0 |
| 5f | Main B | 2,038 | 2,006 | 2,061 | 2,121 | 2,011 | 0 | 0 | 0 |
| 5f | All W | 691 | 690 | 729 | 767 | 725 | 0 | 0 | 0 |
| 5f | All B | 2,090 | 2,058 | 2,116 | 2,179 | 2,065 | 0 | 0 | 0 |
| 5g | Main W | 1,172 | 1,170 | 1,164 | 1,165 | 1,167 | 247 | 810 | 574 |
| 5g | Main B | 3,161 | 3,137 | 3,113 | 3,092 | 3,077 | 296 | 2,257 | 1,476 |
| 5g | All W | 1,172 | 1,170 | 1,164 | 1,165 | 1,167 | 247 | 810 | 574 |
| 5g | All B | 3,244 | 3,220 | 3,196 | 3,175 | 3,159 | 308 | 2,316 | 1,523 |
| 8R | Main W | 2,135 | 2,121 | 2,106 | 1,892 | 803 | 969 | 743 | 825 |
| 8R | Main B | 7,012 | 6,895 | 6,824 | 6,087 | 1,482 | 2,887 | 2,051 | 2,116 |
| 8R | All W | 2,828 | 2,867 | 2,855 | 2,599 | 1,131 | 1,404 | 1,119 | 1,187 |
| 8R | All B | 8,164 | 8,214 | 8,135 | 7,324 | 2,104 | 3,687 | 2,750 | 2,806 |
| 9R | Main W | 1,125 | 1,117 | 1,132 | 960 | 34 | 0 | 0 | 0 |
| 9R | Main B | 2,834 | 2,823 | 2,912 | 2,516 | 63 | 40 | 0 | 0 |
| 9R | All W | 1,629 | 1,714 | 1,749 | 1,485 | 240 | 190 | 164 | 176 |
| 9R | All B | 3,645 | 3,821 | 3,899 | 3,444 | 399 | 314 | 283 | 259 |
| 10R | Main W | 595 | 594 | 594 | 593 | 0 | 0 | 0 | 0 |
| 10R | Main B | 1,229 | 1,221 | 1,206 | 1,202 | 0 | 0 | 0 | 0 |
| 10R | All W | 1,016 | 1,012 | 1,009 | 988 | 97 | 78 | 89 | 89 |
| 10R | All B | 1,780 | 1,765 | 1,757 | 1,727 | 146 | 128 | 107 | 104 |
| 9B | Main W | 472 | 472 | 354 | 352 | 294 | 292 | 294 | 294 |
| 9B | Main B | 531 | 615 | 441 | 409 | 351 | 348 | 351 | 352 |
| 9B | All W | 472 | 472 | 354 | 352 | 294 | 292 | 294 | 294 |
| 9B | All B | 531 | 615 | 441 | 409 | 351 | 348 | 351 | 352 |

## 3. Report claims and independent arithmetic

### 3.1 Which barriers actually hold?

**P2-15 lines 80, 90, 104 and 115.** The main WTM shell counts 6, 8, 37 and 19 agree. For 8R the four largest pairs are g8/e5 (2,221), g8/g5 (1,714), g8/e8 (1,251) and g8/e7 (1,116). For 9R the rank-five rook histogram is e5 2,225, g5 1,781, c5 180, a5 92, f5 34, b5 30 and d5 26. It sums to just the 4,368 full-material WTM keys.

**Replace the unrestricted 9R sentence with** “In all 4,368 nine-man White-to-move positions the black rook is on rank 5 and the white king is on ranks 1–5. Lower-material layers allow both barriers to change. At full material White can temporarily step onto rank 6 before Black replies.”

- The all-layer counters show **530 WTM and 856 BTM** keys with White above rank 5. Exactly **40** full-material BTM keys already put the king on rank 6. The WTM example `1K3k2/8/5p1p/7P/8/8/8/8 w - -` has White on b8.
- The rook is present off rank 5 in **899 WTM and 1,006 BTM** keys. The example `1K4k1/4p1p1/5p1p/7P/8/8/8/1r6 w - -` exhibits both exceptions simultaneously.
- Shell frequencies alone do not prove a named manoeuvre is forced. The verified closure establishes safety even when the geometric explanation is incomplete.

### 3.2 The h6 blocker is restored on Black's reply

P2-15 lines 54–57 require a turn qualification. The [gap test](../../tracks/phase3/a09_fortress_audit/astra_pychess_audit.py#L329) examines every key carrying a white h5 pawn without a black h6 pawn, then checks the actual selected child.

| ID | WTM gaps | BTM gaps | Restored by g7h6 | Unrestored | Queenless policy child retaining a White pawn without bPh6 |
|---|---:|---:|---:|---:|---:|
| 8R | 0 | 473 | 473 | 0 | 0 |
| 9R | 0 | 171 | 171 | 0 | 0 |
| 10R | 0 | 96 | 96 | 0 | 0 |
| 9B | 0 | 0 | 0 | 0 | 0 |

These are **distinct BTM keys**, potentially with several incoming edges. In the rook cases every such key admits the selected g7xh6. The white h5 pawn cannot move during the gap. With no White pawn moves and neither king capturable, White's queen is the only possible victim of this legal recapture. There are 644 restorations in P2-15 and 740 including 10R. Representative positions from the logs follow.

```text
8R   1K3k2/4r1p1/5p1Q/7P/8/8/8/8 b - -        g7h6
9R   5k2/4p1p1/5p1Q/1r5P/8/2K5/8/8 b - -      g7h6
10R  5k2/4p1p1/3p1p1Q/4r2P/1K6/8/8/8 b - -    g7h6
```

### 3.3 Signature-space comparison

With \(w,b\) indistinguishable white and black pawns and four distinguishable other men, the report's convention is

\[
N(w,b)=2\binom{48}{w}\binom{48-w}{b}(64-w-b)_{\underline{4}}.
\]

The last factor is a falling factorial. First place the pawns on ranks 2–7, then the four distinguishable men on remaining squares. Multiply by two turns. No filters for king adjacency, legality, reachability, bishop colour complex, castling, EP or history are included. The exact ratio is the integer numerator divided by the indicated certificate size.

| ID | w,b | Exact naive numerator | Certificate entries | Ratio, approximate | Published rounding |
|---|---|---:|---:|---:|---:|
| 5f | 0,1 | 1,372,412,160 | 14,110 | 97,265.2133 | 9.73 × 10⁴ |
| 5g | 0,1 | 1,372,412,160 | 27,610 | 49,707.0685 | 4.97 × 10⁴ |
| 8R | 1,3 | 18,217,731,513,600 | 59,174 | 307,867,163.1730 | 3.08 × 10⁸ |
| 9R | 1,4 | 187,035,376,872,960 | 23,411 | 7,989,209,212.4625 | 7.99 × 10⁹ |
| 10R | 1,5 | 1,499,453,106,117,120 | 11,892 | 126,089,228,566.8618 | New |
| 9B | 3,2 | 374,070,753,745,920 | 6,222 | 60,120,661,161.3500 | New |

The previously published naive counts round to 1.372 × 10⁹, 1.822 × 10¹³ and 1.870 × 10¹⁴. Fixing the five-piece pawn gives 28,591,920 placements with turn and ratios 2,026.3586 and 1,035.5639, rounding to 2,026 and 1,036. Conditional on the quoted 38,200,000,000,000,000 baseline, 8R and 9R give 645,553,790,516.1050 and 1,631,711,588,569.4759, rounding to 6.46 × 10¹¹ and 1.63 × 10¹². All published rounding checks passed. No external tablebase size or availability claim was independently established.

For **9B with the actual bishop colours fixed**, let \(j\) of the five pawn squares be light. The exact narrower numerator is

\[
2\binom{5}{3}\,(57)(56)
\sum_{j=0}^{5}\binom{24}{j}\binom{24}{5-j}(32-j)(27+j)
=95{,}005{,}049{,}610{,}240.
\]

There are 24 eligible pawn squares of either colour. One bishop goes on each remaining specified complex, followed by the two kings. This gives 15,269,214,016.4320 times the 9B certificate size. Allowing either orientation of opposite colours doubles the numerator to 190,010,099,220,480. These are **state-count comparisons** against a main signature. A certificate covers selected seeds and may include subsidiary signatures. It neither encodes every placement nor measures equivalent tablebase storage savings.

### 3.4 Independent enumeration of the reported Z3 core

[P2-15 lines 27 and 123–131](../phase2/p2_15_machine_synthesized_8piece_fortress.md#L123) and [A09 core enumeration](../../tracks/phase3/a09_fortress_audit/astra_pychess_audit.py#L442). The fixed material K+Ph5 vs K+Pf6,Pg7,Ph6 has **six** men. The “5-piece” heading counts one too few.

The Python audit enumerated the two king placements with fixed pawns, obtaining **3,057** valid WTM boards. On that domain, zero-based rank ≥ 6 and file ≥ 5 selects f7 (52), h7 (55), f8 (54), g8 (54), h8 (56). The sixth square g7 is occupied. All **271** guarded boards passed one-round universal/existential closure to the same pawn mask and guard or safe exit. A counterexample query can be unsatisfiable even though the guard itself has 271 models.

| Proposed change | Legal WTM witness | White moves breaking guard closure |
|---|---|---|
| Restrict king to rank 8 | `7k/4K1p1/5p1p/7P/8/8/8/8 w - -` | `e7f8`, `e7f7` |
| Remove g7 pawn | `7k/8/5pKp/7P/8/8/8/8 w - -` | `g6h6`, `g6f6` |

Delete “1. Kxg6” on report line 131. White already stands on g6. A failed guard proves failure of that inductive condition only. The audit did not reproduce Z3's discovery trajectory, encoder equivalence, optimization, timings or prime-implicate claims.

## 4. Bonus scaling results

### 4.1 Restricted greatest-fixed-point search

[A09 synthesizer](../../tracks/phase3/a09_fortress_audit/astra_bonus_synth.cpp#L57) · [RunPod synthesis output](../../tracks/phase3/a09_fortress_audit/run_turn2/bonus-synthesis.log). White nodes require **all** legal moves. Black nodes retain one legal witness. Loss of a required White successor invalidates its parent. Loss of a selected Black destination reopens the reply search. Nonterminal White destinations outside the candidate domain cannot be selected. Legal promotions and captures go through the move generator. Dropping the queen is never an exit by itself. Selection preferences affect the search space and the witness, while the separate closure pass checks the actual exported keys and policy.

The solver explores on demand, allows cycles, and propagates refutations until the queues drain or a bound is met. It exports only a surviving seed's reachable graph with at least 100 main WTM and 100 BTM entries. The restricted domain prevents claims of global completeness. Successful export alone was insufficient for the PASS decisions.

| Candidate | Material balance for White | Explored | Elimination waves | Logged seconds | Result |
|---|---:|---:|---:|---:|---|
| 10p_chain | 0 | 11,980 | 56 | 0.0555722 | Exported, dual PASS |
| 10p_plus2 | +2 | 9,587 | 259 | 0.0318582 | No export |
| 9p_ocb | +1 | 6,222 | 0 | 0.0169273 | Exported, dual PASS |
| 9p_minor | +1 | 20,038 | 725 | 0.0710952 | No export |

The individual times total **0.175453 seconds**. They exclude separate audit runs and do not measure end-to-end wall time. The unsuccessful queen and two-pawn candidate used f5 and h5 against e7, f6, g7, h6 and a rook. The unsuccessful queen-and-pawn candidate faced bishop, knight and three pawns. Neither failure demonstrates a forced White win. No timeout marker appears in the log.

| ID | Recorded GFP iterations | Metadata seconds | Safe WTM | Main WTM | Safe BTM | Exported BTM |
|---|---:|---:|---:|---:|---:|---:|
| 5f | 19 | 6.5568 | 62,857 | 62,857 | 215,507 | 10,508 |
| 5g | 14 | 5.53604 | 69,862 | 69,862 | 197,941 | 20,141 |
| 8R | 14 | 8.97436 | 370,937 | 65,026 | 471,069 | 43,184 |
| 9R | 17 | 9.17668 | 362,757 | 28,403 | 428,218 | 16,064 |
| 10R | 57 | 0.0529201 | 4,378 | 2,376 | 7,546 | 7,514 |
| 9B | 1 | 0.0158725 | 2,824 | 2,824 | 3,398 | 3,398 |

P2-15 basin numbers are input metadata cross-checked against the report where given. They were not regenerated. A09 counts the explored surviving arena, with waves plus one for the convergence pass. Its time field is sampled before serialization finishes. For 10R, 32 surviving BTM nodes outside the exported seed closure explain the difference between 7,546 and 7,514.

### 4.2 Ten-piece chain

**[10p_chain](../../tracks/phase3/a09_fortress_audit/cert_10p_chain.json.gz)** · 52,014 bytes · 50.795 KiB  
`5k2/4p1p1/3p1p1p/4r2P/8/2KQ4/8/8 w - -`

White Kc3, Qd3, Ph5 faces Black Kf8, Re5 and pawns d6, e7, f6, g7, h6. Conventional material is 10 points each. Black's e7 pawn covers d6 and f6, g7 covers f6 and h6, and f6 covers e5 and g5. The four main WTM pairs are f8/e5 (1,070), f8/g5 (1,026), f7/e5 (140), f7/g5 (140). All full-material WTM and BTM kings of White stay on ranks 1–4. This restriction disappears in the subsidiary layers.

The policy includes 1,694 queen recaptures, while only 932 transitions reach White bare king. The independent checks include all intervening queenless play. The only other exits are three WTM stalemates. There is no use of a nine-piece or smaller tablebase.

### 4.3 Nine-piece opposite-coloured bishops

**[9p_ocb](../../tracks/phase3/a09_fortress_audit/cert_9p_ocb.json.gz)** · 29,105 bytes · 28.423 KiB  
`7k/6p1/7p/7P/2B4P/b2K3P/8/8 w - -`

White Kd3, Bc4 and three h-pawns face Black Kh8, Ba3, Pg7, Ph6. White is a pawn ahead. No rook or queen appears. Black's king protects g7, which protects h6. White's light-squared bishop cannot take the dark-square guards. The h-pawns block each other behind h6. The policy moves the dark-squared bishop along a3–b4–c5–d6–e7–f8 to a square safe from White. White's king can approach the bishop and force it to move. The diagonal is clear of the locked pawns.

All **37,581** White moves are king or bishop moves. All **3,398** replies are bishop moves. Every one of the **6,222** keys retains all nine men. There are **zero atomic exits**, so closure rests entirely on legal transitions within this finite set. Clock-free play can continue indefinitely and necessarily repeats positions. Actual automatic draw rules can end play earlier. This does not imply one cycle, one strongly connected component, or a single forced line.

### 4.4 Retrograde sanity check for the tripled h-pawns

A static validity test and a seed-rooted BFS cannot certify prior play from the initial array. The three white h-pawns require at least three net file-changing captures. A constructive route takes the original f-pawn to g3, h4 and h5, the g-pawn to h3 and h4, then advances the original h-pawn to h3. The capture victims can be the black queen, g8 knight and c8 bishop. The surviving light and dark bishops originate on f1 and f8.

Below is a **hand-constructed, hand-checked 35-move candidate proof game** and a reproducible replay test. It is new evidence outside the RunPod run. No local engine replay was performed. Treat machine confirmation of this line as outstanding. The numerical verdict does not depend on the line.

```python
import chess

line = """
d2d4 e7e5  d4e5 d8h4  e2e4 h4g3  f2g3 g8e7  g1f3 e7g6
f1e2 g6h4  g3h4 d7d5  h4h5 c8h3  g2h3 h7h6  h3h4 f8e7
h2h3 e8g8  d1d5 g8h8  d5b7 b8d7  b7c7 a7a5  c7d7 a8a7
d7a7 f7f5  a7a5 f5e4  a5d5 f8f3  d5e4 f3f2  e2c4 f2h2
e1d1 h2h1  d1d2 h1c1  e4d3 c1b1  d3d4 b1a1  d4c3 a1a2
c3d3 a2b2  d2e2 b2c2  e2f1 c2c3  d3d2 c3e3  d2d4 e3e5
d4d6 e5e1  f1f2 e1d1  f2e2 d1d6  e2e3 d6d3  e3d3 e7a3
""".split()
b = chess.Board()
for ply, u in enumerate(line, 1):
    m = chess.Move.from_uci(u)
    if b.is_game_over(claim_draw=False) or m not in b.legal_moves:
        raise ValueError((ply, u, b.fen()))
    b.push(m)
if len(line) != 70 or b.epd(en_passant="legal") != "7k/6p1/7p/7P/2B4P/b2K3P/8/8 w - -":
    raise ValueError(b.fen())
print(b.fen())
```

The other seeds received static validation and forward closure checks only. No general proof-game search was performed.

## 5. Post-clean-room review of P2-15's Python verifier

[Source under review](../../tracks/phase2/p2_15/verify_fortress_cert.py). The review took place after the independent implementations and Turn 1 execution. P2-15's C++ synthesizer was outside this code review.

| Check | Lines | Result if challenged |
|---|---|---|
| EP normalization | 30–33, 90–91, 106–110, 124–125, 139–144 | Legal EP retained, including king-safety filtering by the library. A missing effective key on a required nonexit edge fails. Raw targets are not independently tabulated. |
| Promotions | 99–112, 130–135 | All generated White promotions, including underpromotions, are visited. A missing or wrong Black promotion suffix cannot substitute for a legal move. |
| Bare king, mate, stalemate | 36–52, 126–135 | Bare White king sound on valid inputs. Black mate fails membership or BTM exclusion. A stalemated BTM policy cannot supply a legal move. |
| Already safe WTM | 94–97 | Counts and skips an already-safe root. Bare-king safety remains valid, but this weakens a literal every-edge enumeration claim. No such stored roots were found here. |
| Duplicate keys | 57–70 | WTM duplicate assertion in ordinary execution. Ordinary JSON decoding can silently keep the last repeated policy or top-level key. No seed uniqueness test. |
| Seed and schema integrity | 64–78, 147–166 | Canonicalizes a seed before testing membership. No raw seed equality, report-seed list, main count, declared set size or shell cross-check. An empty seed list can fail late at `seeds[0]`. |
| Optimized interpreter | 40, 70, 75–78 | `python -O` removes those assertions. Explicit exception branches remain. |
| Reachability | 86–145 | A disconnected yet closed component can pass. There is no seed-rooted traversal or proof of play from move one. |

These are latent implementation limitations. The independent runs found no corresponding A0–A3 violation in the four supplied exports.

## 6. Gate 2 — exact Lean scope

[Audited source](../../lean-checkmate/Checkmate/InvariantDefense.lean#L754) · [standalone audit](../../tracks/phase3/a09_fortress_audit/astra_lean_audit.lean) · [Lean output](../../tracks/phase3/a09_fortress_audit/run_turn1/lean-audit.log). The project pins Lean 4.37.1. The isolated [module build](../../tracks/phase3/a09_fortress_audit/run_turn1/lean-build.log) took 668 ms for `InvariantDefense`. The [default build](../../tracks/phase3/a09_fortress_audit/run_turn1/lean-full-build.log) completed 31 jobs. The [explicit AxiomCheck target](../../tracks/phase3/a09_fortress_audit/run_turn2/lean-explicit-axiomcheck.log) built `Checkmate.AxiomCheck` at 31/32 and finished all 32. This reconciles the job count. The dedicated A09 audit supplies the Part 8 dependency evidence.

### 6.1 Prose-to-theorem findings

| Report lines | Lean lines | Finding |
|---|---|---|
| 5, 11–24, 28, 197–198 | 49, 754–773, 778–820, 1133–1160 | **Scope correction.** The report's §5 acknowledges a missing chess-kernel link. Neither a FEN nor a JSON certificate appears as a Lean witness. Keep the four full-board claims computational. |
| 27 | No corresponding Part 8 theorem | The Z3 findings are external computational claims. §3.4 verifies the finite guard independently, with no validation of solver timing or optimality. |
| 148 | 49, 751–773, 1401 | The new part is a section inside `Checkmate.InvariantDefense`. Build success is established. Preservation of earlier text requires an earlier revision to compare. |
| 152 | 66–107, 778–820 | **Conditional pass.** The capture-budget embedding exists. Its reset test only detects a piece-count drop. The abstract step relations and reset function do not encode chess legality or quiet pawn moves by construction. |
| 154 | 849–871, 919–949 | **Pass as stated for finite horizons.** A fixed certified policy never loses within any finite number of rounds. Missing or illegal replies outside exits count as attacker wins. |
| 155 | 875–915, 954–958 | **Pass from attacker-set members.** Arbitrary histories and strategy functions are allowed. A successful history-dependent strategy yields a finite winning path. |
| 156 | 827–845, 963–983 | **Qualify.** The conclusion omits the policy, while the proof obtains existential replies from the certificate. It gives no guarantee about other policies. Infinite-horizon safety means all finite horizons. |
| 157–159 | 992–1126 | **Fail for exact FIDE semantics.** One-way erasure of draw guards is proved. A strict separation, exact claim procedure and concrete chess-key equivalence are absent. The master bundle starts from `S_att`. Defender-start results are separate. |
| 161 | 1133–1297 | **Pass within the supplied finite game.** The checker uses supplied move lists and pre-proved exit laws. `verifyFinFortressCert_sound` constructs data and is a `def`. |
| 162–163 | 1302–1399 | **Mixed.** The seven states, reset flag, Boolean check via `decide` and bundled conclusions exist. The advertised mate blunder does not work as a loss. Checks, probes and piece identities are labels on a graph. |
| 165–189 | §6.4 below | The 14 printed entries each have an empty footprint. The inventory and blanket “zero axioms” interpretation require correction. |

**Missing bridge.** The only import is `Checkmate.Symmetry` at line 49. `FideValueVacuity` and `FideEpochVacuity` appear in commentary, without a theorem application or equivalence. There is no referenced `WinIn` premise. The Part 8 formal object supplies neither a board representation nor an equivalence to `Checkmate/Chess/Basic.lean`. It lacks legal-move completeness, black move soundness against real chess, seed membership, canonical EP/castling equality, reset correctness and a proved correspondence of the three concrete exits. The master theorem does not consume a JSON export.

**Vacuity and assumptions.** At 785–788 `FortressGame` explicitly requires an exit to exclude defeat and to be closed under both step relations. A nonclosed exit cannot simply be installed without proof. These obligations constrain the **chosen** relations. An empty attacker relation hides every chess attack. An overly permissive defender relation can admit illegal chess replies. The game has no built-in turn partition. `defStep_not_checkmated` constrains the source only. The four obligations at 816–820 do not require disjoint or inhabited sets. The [empty-set negative control](../../tracks/phase3/a09_fortress_audit/astra_lean_audit.lean#L265) passed even with a nowhere-defined policy. This does not undermine the membership-conditional theorem. Seed inclusion must be proved separately.

### 6.2 Repetition and move-clock semantics

**Defender history drop.** At 1002–1004, `kFoldTriggered` adds one for the current arrival. Lines 1038–1048 test `repTrig hist s`, test `repTrig hist s₂` again and continue with `s₂ :: hist`. The current defender state `s` is absent from both successor histories. Including it in the caller's history instead double-counts the entry test. The [audit at 293–311](../../tracks/phase3/a09_fortress_audit/astra_lean_audit.lean#L293) checks the actual continuation rule and the following count calculation.

```text
Path                      0 → 2 → 1 → 3 → 0 → 2 → 1 → 2
Previous list at second 2 [0,3,1,2,0]
Code at final 2           [1,0,3,1,2,0]    + arrival = 2 occurrences
Correct at final 2        [1,2,0,3,1,2,0]  + arrival = 3 occurrences
```

These checks expose a count discrepancy. They do not claim a winning chess line. The attacker-start branch naturally uses a current-inclusive history at recursive entry. A caller that passes an empty initial list can omit the starting position. A single history convention is preferable. The monotonicity proofs at 1055–1094 erase the suspect guards, so the semantic defect is compatible with valid implication proofs.

**Precedence and degenerate cases.** At 1019–1031 and 1038–1048, defender mate bypasses the clock and repetition tests, subject to exit exclusion. The [Lean example at 288–291](../../tracks/phase3/a09_fortress_audit/astra_lean_audit.lean#L288) witnesses a defender-entry win even with `K = 0`, `repTrig := True`, clock 150 and horizon zero. At attacker horizon zero the predicate is false. For `K = 0` a nonmating continuation cannot pass. A constant-true trigger and `r = 0` also suppress continuation. A general `eqb` need not test equality and a general `key` need not encode chess positions. Histories need not be legal plays. The initial attacker state is not pre-screened for an already ended game, so an immediate mate or a clock-resetting move may still be considered.

**FIDE language.** The disjunction captures immediate mate ahead of the quiet-clock cutoff. Art. 9.6.2 expressly gives mate precedence. Art. 9.6.1's repeated position cannot be an earlier legal occurrence of a terminal mate in continuing play. Bypassing an arbitrary history predicate is a modeling choice. It does not establish a separate exact implementation of that article. The 100-ply/threefold case forces termination on threshold, omitting the choice to claim or decline and claims based on an intended move. The 150-ply/fivefold case likewise relies on supplied key, clock and history semantics. A safe exit signifies that White cannot win, which includes a White loss. Calling every such exit a draw is incorrect.

### 6.3 The miniature does not detect the advertised blunder

At 1321, `defMoves 2 = [1,6]`. State 6 is marked defender-mated, but it has no attacker moves. No attacker edge anywhere leads to 6. After a legal defender reply the definition at 863–871 evaluates the attacker-start predicate at its destination. It does not test defender mate on that destination. Thus the purported blunder reaches a state with **no possible winning attacker move**.

[Lean audit lines 267–286](../../tracks/phase3/a09_fortress_audit/astra_lean_audit.lean#L267) establish edge membership, the mate flag, the empty successor list, absence of an incoming attacker edge and, for every horizon, failure of `FortressAttackerWinsInfDef` from 2 even under the constant reply 6. The good policy still passes genuine closure obligations. The example fails as a demonstration that a mate-causing bad policy is distinguishable. A legal chess defender move cannot finish with that defender in checkmate.

### 6.4 Complete declaration ledger

The [audit log](../../tracks/phase3/a09_fortress_audit/run_turn1/lean-audit.log) was matched to all **49 explicitly authored Part 8 declarations** by name. This count excludes compiler-generated recursors and projections. There are 3 structures, 25 definitions, 17 public theorems and 4 private theorems. All **21 theorems** are axiom-free. The report's 14 names are 13 theorems plus the proof-bearing constructor definition `verifyFinFortressCert_sound`. Counting all theorems and that one definition gives **21 + 1**, not 14 theorems.

The omitted theorem helpers are `listAllBool_mem`, `finListMem_imp_mem`, `finAllAux_spec`, `finAllBool_spec`, `bool_and_left`, `bool_and_right`, `bool_or_elim` and `fin7_lt_of_val`. The last four are private. The audit resolves the actual private names and runs the axiom inspection command for each. All four succeeded.

**∅** denotes no dependencies reported by `#print axioms`. **P, C, Q** denotes exactly `[propext, Classical.choice, Quot.sound]`. These are standard Lean axioms. Their presence refutes a blanket dependency claim without implying inconsistency.

| Line | Kind | Name under `Checkmate.InvariantDefense` | Axioms |
| --- | --- | --- | --- |
| 778 | structure | `FortressGame` | ∅ |
| 793 | def | `SafetyGame.toDefeatFortressGame` | P, C, Q |
| 812 | structure | `ClosedFortressCert` | ∅ |
| 827 | def | `FortressSafeFromAtt` | ∅ |
| 836 | def | `FortressSafeFromDef` | ∅ |
| 841 | def | `FortressInfiniteHorizonSafeAtt` | ∅ |
| 844 | def | `FortressInfiniteHorizonSafeDef` | ∅ |
| 849 | def | `FortressAttackerWinsInf` | ∅ |
| 863 | def | `FortressAttackerWinsInfDef` | ∅ |
| 875 | def | `AttackerStrategyWinsInf` | ∅ |
| 892 | theorem | `attackerStrategyWinsInf_imp_winsInf` | ∅ |
| 919 | theorem | `closedFortress_no_attacker_win_inf` | ∅ |
| 937 | theorem | `closedFortress_no_attacker_win_inf_def` | ∅ |
| 954 | theorem | `closedFortress_no_attacker_strategy_inf` | ∅ |
| 963 | theorem | `closedFortress_infinite_horizon_safe_att` | ∅ |
| 976 | theorem | `closedFortress_infinite_horizon_safe_def` | ∅ |
| 992 | def | `fideNextClock` | ∅ |
| 996 | def | `countKey` | ∅ |
| 1002 | def | `kFoldTriggered` | ∅ |
| 1013 | def | `FideAttackerWins` | ∅ |
| 1034 | def | `FideAttackerWinsDef` | ∅ |
| 1055 | theorem | `fideAttackerWins_imp_inf` | ∅ |
| 1076 | theorem | `fideAttackerWinsDef_imp_infDef` | ∅ |
| 1100 | theorem | `closedFortress_no_attacker_win_fide` | ∅ |
| 1106 | theorem | `closedFortress_no_attacker_win_fide_def` | ∅ |
| 1116 | theorem | `closedFortress_master_fide_safety` | ∅ |
| 1133 | structure | `FinFortressGame` | ∅ |
| 1144 | def | `FinFortressGame.toFortressGame` | ∅ |
| 1163 | def | `listAllBool` | ∅ |
| 1167 | theorem | `listAllBool_mem` | ∅ |
| 1181 | def | `finListMem` | ∅ |
| 1185 | theorem | `finListMem_imp_mem` | ∅ |
| 1201 | def | `finAllAux` | ∅ |
| 1205 | theorem | `finAllAux_spec` | ∅ |
| 1221 | def | `finAllBool` | ∅ |
| 1224 | theorem | `finAllBool_spec` | ∅ |
| 1230 | def | `verifyFinFortressCert` | ∅ |
| 1240 | private theorem | `bool_and_left` | ∅ |
| 1243 | private theorem | `bool_and_right` | ∅ |
| 1246 | private theorem | `bool_or_elim` | ∅ |
| 1254 | def | `verifyFinFortressCert_sound` | ∅ |
| 1299 | private theorem | `fin7_lt_of_val` | ∅ |
| 1312 | def | `miniKQvsKRP` | ∅ |
| 1359 | def | `miniKQvsKRP_sAtt` | ∅ |
| 1360 | def | `miniKQvsKRP_sDef` | ∅ |
| 1361 | def | `miniKQvsKRP_policy` | ∅ |
| 1370 | theorem | `miniKQvsKRP_cert_valid` | ∅ |
| 1374 | def | `miniKQvsKRP_cert` | ∅ |
| 1382 | theorem | `miniKQvsKRP_master_safety` | ∅ |

The sole exception at line 793 reaches `SafetyGame.not_isDefeat_of_drawExit` through line 800. Its proof at 91–95 uses `omega`. The other three earlier proof dependencies at 801–803 are axiom-free. The 48/49 finding qualifies the unconditional constructive-core wording in lines 757–770 and the report manifest. It does not contradict the literal empty footprints of the 14 printed entries.

The separate earlier-declaration scan found the same three axioms on `SafetyGame.not_isDefeat_of_drawExit`, `SafetyGame.safeFromAtt_mono_horizon`, both `SafetyGame.strategy_*sound_imp_safe*` results, `mirror_transfer_safeFromAtt`, `both_colors_defense_of_mirror`, the three- and four-capture corollaries, `toySafetyGame`, `toyDomain`, `toyBFS` and `toySafety_infinite_horizon_demo`. No audited name reported `sorryAx` or a native-reduction axiom. Source inspection of the target module found no active `sorry`, `admit`, `native_decide`, custom axiom, `unsafe`, `implemented_by` or metaprogramming bypass. Occurrences of the banned proof terms in explanatory comments do not introduce dependencies. The inspection code in the separate audit file is outside the target.

## 7. Proposed repairs to InvariantDefense.lean

These source-level patches refer to the original line numbers in [the audited module](../../lean-checkmate/Checkmate/InvariantDefense.lean). **They have not been applied or compiled.** The successful Lean runs concern the original module and negative controls. Keep those results as the pre-repair baseline.

### 7.1 Remove the embedding's dependency

Replace the body at 92–95 with the elementary order argument below. The statement is unchanged.

```lean
theorem not_isDefeat_of_drawExit {T : Nat} {s : G.CState}
    (h : G.IsDrawExit T s) : ¬ G.IsDefeat T s := by
  intro ⟨hgt, _⟩
  exact Nat.not_lt_of_ge h hgt
```

If earlier parts must remain byte-identical, replace only line 800 with this field instead. Either approach targets the embedding. The latter leaves the old standalone lemma's dependencies untouched.

```lean
  safeExit_not_checkmated := fun h hm => Nat.not_lt_of_ge h hm.1
```

Recheck both declarations by name. Do not generalize that result to all earlier theorems.

### 7.2 Give both entry points one history convention

Use newest-first prior positions **excluding** the state currently being evaluated. A repetition test receives the list before the queried arrival. In both definitions the recursive call should receive all prior arrivals and exclude its own new current state. Apply all four hunks together.

```diff
@@ FideAttackerWins, lines 1021–1023
-        let hist₁ := s₁ :: hist
+        let hist₁ := s :: hist
         (G.isDefCheckmated s₁ ∨
-          (clk₁ < K ∧ ¬ repTrig hist s₁ ∧
+          (clk₁ < K ∧ ¬ repTrig hist₁ s₁ ∧
@@ FideAttackerWins, lines 1029–1031
-                let hist₂ := s₂ :: hist₁
-                (¬ G.IsSafeExit s₂ ∧ clk₂ < K ∧ ¬ repTrig hist₁ s₂ ∧
+                let hist₂ := s₁ :: hist₁
+                (¬ G.IsSafeExit s₂ ∧ clk₂ < K ∧ ¬ repTrig hist₂ s₂ ∧
                   FideAttackerWins G K repTrig π k hist₂ clk₂ s₂)))
@@ FideAttackerWinsDef, lines 1046–1048
-          let hist₂ := s₂ :: hist
-          (¬ G.IsSafeExit s₂ ∧ clk₂ < K ∧ ¬ repTrig hist s₂ ∧
+          let hist₂ := s :: hist
+          (¬ G.IsSafeExit s₂ ∧ clk₂ < K ∧ ¬ repTrig hist₂ s₂ ∧
             FideAttackerWins G K repTrig π k hist₂ clk₂ s₂)))
@@ Proof call sites, lines 1073 and 1093 respectively
-        · exact Or.inr ⟨hnex₂, fideAttackerWins_imp_inf k (s₂ :: s₁ :: hist)
+        · exact Or.inr ⟨hnex₂, fideAttackerWins_imp_inf k (s₁ :: s :: hist)
-      · exact Or.inr ⟨hnex₂, fideAttackerWins_imp_inf k (s₂ :: hist)
+      · exact Or.inr ⟨hnex₂, fideAttackerWins_imp_inf k (s :: hist)
```

The third line of the audit's continuation hypothesis at 302–303 must now use `¬ trig (s :: h) t` and `FideAttackerWins G K trig p k (s :: h) ... t`. Keep the two-versus-three count test. A separate caller that treats histories as including the current state must convert them at the API boundary. The unrelated history convention in `AttackerStrategyWinsInf` should be documented separately.

### 7.3 Make the blunder an actual two-ply loss

A minimal seven-state option merges the two ordinary responses at state 2 and repurposes 3 as an uncertified attacker-turn state. The bad path becomes **0 → 2 → 3 → 6**. Replace the specified branches within `miniKQvsKRP`. Preserve the other fields and proofs.

```diff
@@ attMoves, lines 1315–1316
-    | 0 => [⟨2, fin7_lt_of_val rfl⟩, ⟨3, fin7_lt_of_val rfl⟩, ⟨4, fin7_lt_of_val rfl⟩]
-    | 1 => [⟨2, fin7_lt_of_val rfl⟩, ⟨3, fin7_lt_of_val rfl⟩, ⟨4, fin7_lt_of_val rfl⟩]
+    | 0 => [⟨2, fin7_lt_of_val rfl⟩, ⟨4, fin7_lt_of_val rfl⟩]
+    | 1 => [⟨2, fin7_lt_of_val rfl⟩, ⟨4, fin7_lt_of_val rfl⟩]
+    | 3 => [⟨6, fin7_lt_of_val rfl⟩]
@@ defMoves, lines 1321–1322
-    | 2 => [⟨1, fin7_lt_of_val rfl⟩, ⟨6, fin7_lt_of_val rfl⟩]
-    | 3 => [⟨0, fin7_lt_of_val rfl⟩, ⟨1, fin7_lt_of_val rfl⟩]
+    | 2 => [⟨1, fin7_lt_of_val rfl⟩, ⟨3, fin7_lt_of_val rfl⟩]
@@ line 1360
-def miniKQvsKRP_sDef : Fin 7 → Bool := fun s => s.val == 2 || s.val == 3 || s.val == 4
+def miniKQvsKRP_sDef : Fin 7 → Bool := fun s => s.val == 2 || s.val == 4
@@ miniKQvsKRP_policy, line 1364
-  | 3 => some ⟨0, fin7_lt_of_val rfl⟩
```

Update lines 1302–1311 to describe the changed graph and remove the old blunder checks from the post-repair suite. Retain the good-policy `by decide` test. Add the following positive control inside the namespace.

```lean
theorem mini_bad_policy_loses :
    FortressAttackerWinsInf miniKQvsKRP.toFortressGame
      (fun _ => some (3 : Fin 7)) 2 (0 : Fin 7) := by
  refine ⟨(2 : Fin 7), ?_, ?_, Or.inr ?_⟩
  · exact (show (2 : Fin 7) ∈ miniKQvsKRP.attMoves 0 by decide)
  · exact (show miniKQvsKRP.isSafeExit 2 ≠ true by decide)
  · refine Or.inr ⟨?_, ?_⟩
    · exact (show miniKQvsKRP.isSafeExit 3 ≠ true by decide)
    · refine ⟨(6 : Fin 7), ?_, ?_, Or.inl ?_⟩
      · exact (show (6 : Fin 7) ∈ miniKQvsKRP.attMoves 3 by decide)
      · exact (show miniKQvsKRP.isSafeExit 6 ≠ true by decide)
      · rfl

example : (3 : Fin 7) ∈ miniKQvsKRP.defMoves 2 := by decide
```

This makes the reply legal and witnesses the mate disjunct after an attacker step. It remains an abstract graph. If keeping separate probe and check nodes is required, allocate an eighth state instead.

### 7.4 Make the stated scope match the implementation

Replace the opening documentation at 754–770 and the claims of exact FIDE modeling at 986–987, 1006–1012 and 1112–1115 with appropriately scoped descriptions. Suggested text for the section header follows.

```lean
/-!
### Part 8. Conditional fortress safety for an abstract alternating game

The caller supplies the two step relations, defeat predicate, closed exits
and clock resets. A closed certificate excludes every finite winning path
against its policy from a member state. The guarded predicates impose
automatic cutoffs on nonmating arrivals. Erasing these guards preserves
a winning path. The 100/3 and 150/5 examples are parameter settings.
Optional draw claims and the legality of starting histories are outside
this model. The finite example is a seven-state graph. Full-board move
generation, seed membership and exported JSON require separate validation.
-/
```

For a nonvacuous wrapper after line 820, carry explicit coverage evidence.

```lean
structure SeededFortress (G : FortressGame) where
  cert : ClosedFortressCert G
  seeds : List G.State
  nonempty : seeds ≠ []
  covered : ∀ s, s ∈ seeds → cert.S_att s
```

To restore a future **exact FIDE** claim, formalize legal active histories, initial termination, lawful key equality, EP/castling identity, resets, terminal priorities, optional current-position and intended-move claims, and automatic adjudication. Prove the simulation into the clock-free game. Supply a chess instance with complete White moves, sound Black moves, actual exit lemmas and a checked import of the seed lists and policy. Cite an explicit bridge theorem for earlier work or describe that connection as conceptual. Changing the thresholds alone cannot discharge these obligations.

## 8. Gate 4 — evidence and remaining trust

| Claim | Classification | Boundary |
|---|---|---|
| Abstract safety, finite reflection and good miniature certificate as defined | **T — kernel checked** | Conditional on the supplied game, exit proofs, move lists and membership. All 21 Part 8 theorem dependencies are empty. |
| Empty certificate, missing history continuation, count discrepancy, ineffective old blunder and precedence edge case | **T / source interpretation** | Audited Lean examples compile. Their implications for the report depend on matching its intended semantics. |
| Six full-board certificates | **C — independently cross-checked** | Exact on the supplied four-field state graph. Trust remains in the two move engines, loaders, classification, build and execution environment, trace comparison and synced evidence. No tablebase oracle in the auditors. |
| No future legal White mate from a covered seed | **F — consequence of closure** | Depends on correct chess semantics and the three exit arguments. Adding genuine draw options cannot manufacture a mating path. This does not establish an exact two-sided draw value or exact Lean adjudication. |
| 9B tripling and history | **Hand analysis** | Explicit capture routes and candidate game in §4.4. Historical reachability is separate from the computed BFS. |
| Six-piece corner guard | **C** | Independent finite enumeration. No reproduction of the Z3 optimization pipeline or novel-discovery priority. |
| Combinatorial arithmetic | **Exact under stated conventions** | Includes illegal placements and both turns. The external baseline is conditional. Material values are descriptive. |
| Failed bonus candidates | **Bounded negative search evidence** | No result outside their restricted arenas. No proof of forced White victory. |
| Original basin maximality, minimal policy size, total tablebase storage, historical build speed and source preservation | **Unestablished** | These claims require independent evidence beyond the compact exports. |
| Proposed Lean changes and new proof-game replay | **Unexecuted** | No post-repair compilation or game replay is claimed. |

## 9. Artifact manifest and reproduction

All links below are relative to this report. The staged copies match their synced Turn 2 counterparts byte for byte. The original auditors were preserved under [turn1_sources](../../tracks/phase3/a09_fortress_audit/turn1_sources/). [Turn 1 evidence](../../tracks/phase3/a09_fortress_audit/run_turn1/) is unchanged. [Turn 2 evidence](../../tracks/phase3/a09_fortress_audit/run_turn2/) includes all six C++/Python JSON pairs with every individual counter, including all shell histograms. The earlier Turn 1 Python error log remains available for provenance.

| Source | SHA-256 |
|---|---|
| [C++ auditor](../../tracks/phase3/a09_fortress_audit/astra_independent_verifier.cpp) | `a218c664d0250c1fc39a7eb740cb2da8a56cb7fc9aa618d8c0caec3c989929ab` |
| [Python auditor](../../tracks/phase3/a09_fortress_audit/astra_pychess_audit.py) | `a3f1408fafcba457257e99f0e3e087a202e92874394e650aa25e7eea9fdcacb8` |
| [Bonus synthesizer](../../tracks/phase3/a09_fortress_audit/astra_bonus_synth.cpp) | `ae9cf349028ad9ec4cea987df63cca8e27a7f64c5d2b5b3fef11c268947fe76c` |
| [Lean audit](../../tracks/phase3/a09_fortress_audit/astra_lean_audit.lean) | `75df5156ac292c91d6767bd31c6ecae9616f18458bfc52193e91fcdebb36d77b` |
| [Audited Lean source](../../lean-checkmate/Checkmate/InvariantDefense.lean) | `dc1a7f61e48230ecac1c07bc15e2b7ce037ceced7afd12e44b5da2df89a43d4f` |

For reproduction on the Supervisor's prepared Linux host, from the A09 directory, use a fresh output tree. The first loop rechecks the archived bonus files, and the second rechecks fresh synthesis.

```bash
set -euo pipefail
export OMP_NUM_THREADS=2 LEAN_NUM_THREADS=2 PYTHONDONTWRITEBYTECODE=1
out=$(mktemp -d "$PWD/replay.XXXXXX")
g++ -O3 -std=c++20 -Wall -Wextra -pedantic astra_independent_verifier.cpp -lz -o "$out/audit"
g++ -O3 -std=c++20 -Wall -Wextra -pedantic astra_bonus_synth.cpp -lz -o "$out/synth"
"$out/audit" --selftest
"$out/audit" ../../phase2/p2_15 "$out/original"
python3 -u astra_pychess_audit.py ../../phase2/p2_15 "$out/original"
for f in cert_10p_chain.json.gz cert_9p_ocb.json.gz; do
    "$out/audit" --single "$f" "$out/archived"
    python3 -u astra_pychess_audit.py --single "$f" "$out/archived"
done
"$out/synth" "$out/new"
for f in "$out"/new/cert_*.json.gz; do
    "$out/audit" --single "$f" "$out/new-check"
    python3 -u astra_pychess_audit.py --single "$f" "$out/new-check"
done
for f in "$out"/*/*.cpp.json; do cmp "$f" "${f%.cpp.json}.py.json"; done
for f in "$out"/*/*.trace.gz; do echo "$f"; gzip -dc "$f" | sha256sum; done
mkdir "$out/lean"
cp -R ../../../lean-checkmate/Checkmate "$out/lean/"
cp ../../../lean-checkmate/{Checkmate.lean,lean-toolchain,lakefile.toml,lake-manifest.json} "$out/lean/"
cp astra_lean_audit.lean "$out/lean/"
cd "$out/lean"
lake build Checkmate.InvariantDefense
lake env lean astra_lean_audit.lean
lake build
lake build Checkmate.AxiomCheck
```

**Change boundary.** This audit session made zero workspace edits outside `tracks/phase3/a09_fortress_audit/` and `reports/phase3/a09_astra_fortress_third_party_audit.md`. The P2-15 artifacts and Lean project remain untouched. The final local pass used lightweight file inspection, digest and counter comparisons, artifact copying and report writing. No local chess verification, synthesis, C++ compilation, Lean or Lake build was run.
