# Track 37 (`SA-37`): Exact 6-Piece Checkmate Census — Complete Closure of All 36 Bishop-with-White-Pawn Inventories (`K+P+B+...`) & Zero-Trust Cross-Check of `K+BB`/`K+NB vs K+2`

**Date:** 2026-12-25  
**Track / Workspace:** `/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/`  
**Deliverables:**
- Exact per-inventory CSV (66 inventories): [census_kpb36_and_kbb_kbn_exact.csv](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/census_kpb36_and_kbb_kbn_exact.csv)
- Verified sample witness PGNs (75 games across 66/66 inventories + special motifs): [sample_witnesses.pgn](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/sample_witnesses.pgn)
- Full verified witness archive (879 unique games = 1,758 White+Black FIDE games): [witnesses_all_verified.tsv](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/witnesses_all_verified.tsv)
- Complete verified clean-chain used prefixes (21,325 unique prefixes = 42,650 White+Black openings): [used_prefixes_clean_chain_all.txt](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/used_prefixes_clean_chain_all.txt)
- Complete verified `K+P+B+...` prefix library (37,427 prefixes = 74,854 openings): [prefixes_kpb_clean_verified.txt](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_kpb_clean_verified.txt)
- Core C++20/OpenMP engines & Python `chess==2.0.0` verifiers: [chess6.hpp](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/chess6.hpp), [enum6_scan.cpp](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/enum6_scan.cpp), [enum_kpb21.cpp](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/enum_kpb21.cpp), [prove_gen.cpp](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prove_gen.cpp), [astar_finish.cpp](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/astar_finish.cpp), [verify_witnesses.py](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/verify_witnesses.py), [audit_ledger_and_fail5.py](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/audit_ledger_and_fail5.py), [cross_check_sa16_and_fail5_py.py](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/cross_check_sa16_and_fail5_py.py)

**Counting Convention:** Standard ordinary FIDE chess from the White-first initial array, automatic draw rules active (75-move clock `<= 150` at mate, 5-fold repetition, dead positions). All primary totals use the **placement-only convention** (distinct 64-square colored piece placements, castling rights/clocks merged — matching `Supply-Bounds.csv`, `Guard-Proof.md`, and `SA-16`). For the three `w = 2` families (`K+PB vs K+2`, `K+BB vs K+2`, `K+NB vs K+2`), we additionally enumerate and report exact **retained Black castling-right variants** (`r in {4, 8, 12}` matching `Checkmate-Five/material.csv` `rights`); for the three `w = 3` Black-rook inventories (`PPBr`, `PNBr`, `PBBr`), enumeration was placement-only (`not computed (placement-only)` for retained Black castling rights). Every White-winning checkmate count is proved pointwise equal to its Black-winning count via the 2-square White pawn starter-swap (`g1f3 X7X6 f3g1 X6X5`) + rank reflection + color exchange bijection, verified in `python-chess==2.0.0` (without `-O`).

---

## 1. Executive Summary & Milestones

1. **100% Exact Closure of ALL 36 Six-Piece Bishop-with-White-Pawn Inventories (`K+P+B+...`, 0 R/Q for Winner):**
   - Starting from `65,158,146` geometric checkmates across all **36** disjoint inventories (`K+PB vs K+2` [15], `K+PPB/PNB/PBB vs K+1` [15], `K+PPPB/PPNB/PPBB/PNNB/PNBB/PBBB vs K` [6]), we independently enumerated, depth-6 filtered (matching `SA-16`'s depth-6 upper bounds to the exact single integer on **36/36** inventories, `diff = 0`), and **constructively proved every single one of the `62,342,340` surviving checkmates reachable (`upper == lower`, `0` unresolved across all 36/36 inventories)**:
     - **Newly Proved Exact Disjoint 6-Piece Total (`SA-37`, 36 inventories, placement-only):** **`62,342,340`** per winner (**`124,684,680`** both colors), **`0` unresolved**.
     - **Scoped Retained Black Castling Rights (`K+PB vs K+2` only, `+4,500` variants):** **`5,415,274 + 4,500 = 5,419,774`** with-rights positions per winner (**`0` unresolved** — all `4,500` retained-rights variants in `K+PB vs K+2` constructively proved reachable). Retained Black castling rights for `PPBr`, `PNBr`, and `PBBr` (`w = 3`) were **not computed** under our placement-only scan (cold auditor `SA-60` independently measured `10,268` depth-5 retained-rights variants across `PPBr: 1,564`, `PNBr: 3,605`, `PBBr: 5,099`, which are intentionally excluded from placement-only totals).
     - **Zero Infinite-Depth Deadlocks:** Unlike `KR vs K+3` (`Rppp`, 2 infinite-depth deadlocks), **all 36 `K+P+B+...` inventories have `0` exclusions beyond depth 5** (`fail6 = 0`, and `0` unreachables among all `62,342,340` depth-6 survivors).

2. **Historic Milestone — 100% Completion of ALL 120 Six-Piece Bishop-Winner (No R/Q) Inventories & ALL 260 Minor-and-Pawn-Winner Inventories:**
   - Combining `SA-16`'s **84** exact pawnless-winner Bishop inventories (`141,625,600` / winner) with `SA-37`'s **36** exact Bishop-with-White-pawn inventories (`62,342,340` / winner) completes **120 / 120 (100%)** of all six-piece winner-with-Bishop-and-no-Rook/Queen inventories: **`203,967,940`** per winner (**`407,935,880`** both colors), **`0` unresolved**.
   - Combining further with `Guard-Proof` (`K+{P,N}^*`, **140** inventories = `16,817,042` / winner) completes **260 / 260 (100%)** of **ALL six-piece minor-and-pawn-winner inventories (`K+{P,N,B}^+ vs K+rest`, zero Rooks or Queens for the winner)**: **`220,784,982`** per winner (**`441,569,964`** both colors), **`0` unresolved**.
   - **Updated Global Proved Exact 6-Piece Lower Bound (`Guard-Proof` [140] + `SA-16` [154] + `SA-37` [36] = 330 disjoint exact inventories):** **`746,606,154`** per winner (**`1,493,212,308`** both colors) — a **`44.40x`** increase over `Guard-Proof`!

3. **Zero-Trust Cross-Check of `K+BB vs K+2` (15 inv) & `K+NB vs K+2` (15 inv) + Exact Opposite/Same-Color Bishop & Retained-Rights Splits:**
   - Independently enumerated and depth-5 filtered all **30** `K+BB`/`K+NB vs K+2` inventories with **exact `0` integer discrepancy** against `SA-16` on every single row:
     - **`K+BB vs K+2` (15 inv):** **`22,699,368`** boards/winner (`diff = 0`), splitting into **`21,923,514`** opposite-color bishop mates + **`775,854`** same-color bishop mates (`0` same-color mates in `BBrr`, `BBrq`, `BBqq`), plus **`+9,896`** retained Black castling-right variants (`22,709,264` with-rights).
     - **`K+NB vs K+2` (15 inv):** **`11,454,232`** boards/winner (`diff = 0`), plus **`+3,495`** retained Black castling-right variants (`11,457,727` with-rights).
   - *(Strict Gate 4 Scope Note)*: On `K+BB`/`K+NB vs K+2`, `SA-37` independently constructively closed `26/30` inventories to `0` including **100% (`13,391 / 13,391`)** of all retained Black castling-right variants (`9,896` in `K+BB`, `3,495` in `K+NB`) before pivoting full compute to close all `36/36` `K+P+B+...` inventories; `SA-16` independently closed all `30/30` `K+BB`/`K+NB` placement-only inventories to `0`.

### Summary Table by Family (All 36 Newly Proved Exact `K+P+B+...` Inventories)

| Family | Status | Inv. | Geometric | Static Excl. | Depth 1 | Depth 2 | Depth 3 | Depth 4 | Depth 5 | Depth 6 | **Exact / Winner** | **Both Colors** | Retained Black Rights |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `K+PB vs K+2` | **EXACT (`0` unres)** | 15 | 5,596,418 | 522 | 180,490 | 124 | 0 | 8 | 0 | 0 | **5,415,274** | **10,830,548** | 4,500 |
| `K+PPB vs K+1` | **EXACT (`0` unres)** | 5 | 2,856,134 | 62 | 101,986 | 224 | 58 | 72 | 0 | 0 | **2,753,732** | **5,507,464** | not computed (`PPBr`, placement-only) |
| `K+PNB vs K+1` | **EXACT (`0` unres)** | 5 | 9,848,290 | 1,422 | 326,902 | 240 | 226 | 60 | 0 | 0 | **9,519,440** | **19,038,880** | not computed (`PNBr`, placement-only) |
| `K+PBB vs K+1` | **EXACT (`0` unres)** | 5 | 17,063,890 | 5,274 | 632,864 | 464 | 112 | 102 | 0 | 0 | **16,425,074** | **32,850,148** | not computed (`PBBr`, placement-only) |
| `K+PPPB vs K` | **EXACT (`0` unres)** | 1 | 419,590 | 84 | 15,894 | 14 | 436 | 2 | 2 | 0 | **403,158** | **806,316** | 0 |
| `K+PPNB vs K` | **EXACT (`0` unres)** | 1 | 1,999,772 | 432 | 80,578 | 130 | 1,472 | 2 | 2 | 0 | **1,917,156** | **3,834,312** | 0 |
| `K+PPBB vs K` | **EXACT (`0` unres)** | 1 | 3,136,386 | 1,546 | 139,212 | 172 | 324 | 20 | 14 | 0 | **2,995,098** | **5,990,196** | 0 |
| `K+PNNB vs K` | **EXACT (`0` unres)** | 1 | 4,186,258 | 738 | 185,386 | 246 | 1,176 | 0 | 0 | 0 | **3,998,712** | **7,997,424** | 0 |
| `K+PNBB vs K` | **EXACT (`0` unres)** | 1 | 10,777,600 | 3,034 | 546,004 | 240 | 952 | 2 | 8 | 0 | **10,227,360** | **20,454,720** | 0 |
| `K+PBBB vs K` | **EXACT (`0` unres)** | 1 | 9,273,808 | 4,496 | 581,520 | 258 | 158 | 18 | 22 | 0 | **8,687,336** | **17,374,672** | 0 |
| **SA-37 NEW EXACT TOTAL** | **EXACT (`0` unres)** | **36** | **65,158,146** | **17,610** | **2,790,836** | **2,112** | **4,914** | **286** | **48** | **0** | **62,342,340** | **124,684,680** | **4,500 (`K+PB vs K+2` only; `w=3` rook rows placement-only)** |

### Updated Global 6-Piece Scoreboard

| Component | Inventories | Exact Reachable / Winner | Both Colors | Status |
|---|---:|---:|---:|---|
| Prior `Guard-Proof` (`K+{P,N}^*` winners) | 140 | 16,817,042 | 33,634,084 | Exact (published & reproduced) |
| `SA-16` (`K+{B,R,Q} vs K+3` [105] + pawnless Bishop `w=2,3,4` [49]) | 154 | 667,446,772 | 1,334,893,544 | Exact (`0` unres; `KBB`/`KBN` [30] cross-checked `0` diff) |
| **`SA-37` (ALL Bishop-with-White-pawn `K+P+B+...`)** | **36** | **62,342,340** | **124,684,680** | **Exact (`0` unres; 100% verified)** |
| **COMBINED PROVED EXACT 6-PIECE LOWER BOUND** | **330** | **746,606,154** | **1,493,212,308** | **100% Disjoint Exact (`44.40x` Guard-Proof)** |
| *Milestone: Complete 6-Piece Bishop-No-R/Q Census (`SA-16` [84] + `SA-37` [36])* | *120* | *203,967,940* | *407,935,880* | *100% Complete (`120/120`)* |
| *Milestone: Complete 6-Piece Minor+Pawn-Winner Census (`Guard` + `SA-16` + `SA-37`)* | *260* | *220,784,982* | *441,569,964* | *100% Complete (`260/260`)* |

---

## 2. Soundness, Calibration & Independent Verification (Gates 1–4)

1. **Zero-Bug 5-Piece Calibration Gate (`calibrate5.cpp`):**
   - Before any 6-piece scan, `chess6.hpp` (compiled with assertions enabled — `#ifdef NDEBUG #error`) reproduced **18 / 18** five-piece inventories from `Checkmate-Five/material.csv` (`BB{p,n,b,r,q}`, `NB{p,n,b,r,q}`, `PB{p,n,b,r,q}`, `PBB`, `PBR`, `BBR`) to the **exact single integer across all 10 columns** (`geom, fail1..4, c0, c1, win, rights, boards`, `0` failures).
2. **Triple-Way Independent Enumeration Cross-Check (`0` Discrepancies):**
   - **Engine 1 (`chess6.hpp` + `enum6_scan.cpp` + `enum_kpb21.cpp`):** Bitboard checker-pruned enumerator with full static and depth-5/depth-6 retrograde filtering.
   - **Engine 2 (`indep_enum_verify.cpp`):** Completely independent coordinate ray-tracer (zero bitboard tables) matched **8 / 8** benchmarked `KBB/KBN/KBP` inventories (`BPqq=56,414`, `BPrr=115,502`, `BPrq=163,786`, `BNqq=118,248`, `BBqq=180,592`, `BPpp=345,800`, `BBrr=436,509`, `BNrr=298,082`) to the **exact integer**.
   - **Engine 3 (Zero-Trust Cross-Track Audit vs `SA-16` `bishop_all_depth6.csv`):** Independent row-by-row diff (`cross_check_sa16_and_fail5_py.py`) verified **66 / 66** inventories (`36` `K+P+B+...` + `15` `K+BB` + `15` `K+NB`) match `SA-16` with **`0` diff** on every single `surv_d6` / `pass6`, `fail5`, `fail6`, and placement-only `geom` count!
3. **Independent Pure-Python Verification of ALL 48 Depth-5 Exclusions (`cross_check_sa16_and_fail5_py.py`):**
   - Our independent C++ engine `enum_kpb21.cpp` isolated **48** depth-5 exclusions (`ex_kpb21/w4_*_f5.tsv`: `PPPB: 2`, `PPNB: 2`, `PPBB: 14`, `PNBB: 8`, `PBBB: 22`), matching `SA-16`'s `bishop_fail5_fens.tsv` with **exact 48/48 set equality (`0` diff)**.
   - Furthermore, an independent pure-Python (`chess==2.0.0`, without `-O`) retrograde search verified that **all 48 / 48** are valid Black-to-move checkmates possessing at least one 4-ply legal chess history and **zero 5-ply legal chess histories even without any static pawn-capture pruning**.
4. **End-to-End Clean-Chain Constructive Proof & Independent Forward Auditing (`0` Unresolved):**
   - Every surviving placement-only checkmate in all `36 / 36` `K+P+B+...` inventories (`62,342,340` boards; plus all `4,500` retained Black castling-right variants in `K+PB vs K+2`, i.e., `5,419,774` with-rights in `K+PB vs K+2`) was constructively connected backward to a FIDE-verified prefix book via greedy DFS (`prove_gen.cpp`, Passes 1–3) followed by a consolidated pawn-obstacle-aware weighted A* finisher (`astar_finish.cpp`, Clean Final Pass 4 / 4b).
   - Every single backward step across all passes was independently audited in the *forward* direction on a separate file-major coordinate board (`audit::ordinary` and `audit::link`, assertions enabled, verifying move legality, zero self-check, no rank-1/8 pawn, quiet path `<= 84` plies + prefix clock `<= 50` + suffix `<= 5` => total clock `<= 139 < 150`, zero 5-fold repetitions via loop erasure, zero dead positions).
   - **100% Prefix Verification in `python-chess==2.0.0` (WITHOUT `-O`):**
     - **Clean-chain logged used prefixes (`used_prefixes_clean_chain_all.txt`):** All **`21,325 / 21,325`** unique prefixes actually used across all 13 proof stages (**`42,650`** White+Black openings) passed `verify_witnesses.py` with **`0` failures**.
     - **Complete `K+P+B+...` prefix library (`prefixes_kpb_clean_verified.txt`):** All **`37,427 / 37,427`** prefixes (**`74,854`** White+Black openings) passed `verify_witnesses.py` with **`0` failures** (removing `37,440 - 37,427 = 13` entries from `prefixes_kpb_complete_book.txt`: 12 unused 0-pawn same-color-bishop CF5 dead-position entries plus 1 unused pinned `bottle_cL` entry replaced by `bottle_cL_unpin`).
   - **Full-Game Witnesses (`python-chess==2.0.0`, BOTH White & Black Winning):**
     - **`879` unique full-game witnesses** (`1,758` White+Black FIDE games) across **all `66 / 66` inventories** (plus **`185`** consolidated clean-pass witnesses = `370` games across all 21 `w=3,4` + `K+PB` tail classes) passed `verify_witnesses.py` with **`0` failures** (White-winning `max_plies = 185`, end-position `max_halfmove_clock = 52`; across all `1,758` W+B games and all intermediate plies: `max_plies = 188`, `max_hm_any = 63 << 150`, `max_rep = 3`; including `32` explicit retained Black castling-rights witnesses).

---

## 3. Structural & Theoretical Discoveries in `K+P+B+...`

Constructively closing every single one of the `62,342,340` checkmates uncovered **five distinct rare structural checkmate families** in 6-piece Bishop+Pawn endgames (all verified end-to-end in [sample_witnesses.pgn](file:///Users/computer/checkmate-work/tracks/t37_six_piece_kb2/sample_witnesses.pgn)):

1. **Forced Two-Capture (`n0 = 8`) Six-Piece Checkmates (`3,881+` positions):**
   - Unlike `Guard-Proof` (where 1 capture suffices at 6 pieces), thousands of reachable 6-piece `K+P+B+...` checkmates (`PBBB`, `PNBB`, `PPBB`, `PNNB`, `PNBp`, `PBBp`, `PPBp`) require **two consecutive captures passing through 8 pieces on the board**, e.g.:
     - `PNBp` (`7k/5KPB/5N1p/8/8/8/8/8 b`): `Bh7` sits on `ph6`'s origin square `h7` and `kh8` is boxed in; our verified 81-ply witness passes through 8 pieces via **`... Ne5 [8p] Ke6 [8p] Nf7 [8p] Kxf7 [7p] gxh6 [6p] g7# [6p]`** (forced 2-capture `n0 = 8` mate).
     - `PBBB`/`PNBB`/`PPBB`: **`1... n x N 2. B x n#`** (`+N+n` 8-piece prefixes).
2. **Forced-Capture Trapped Enemy-Corner Bishop Pockets (`895+` positions in `PBBb`, `PNBb`, `PPBb`, `PBBp`, `BPpp`):**
   - E.g. `PNBb` (`8/8/8/8/8/8/5KPk/1B3N1b b`), `PBBb` (`8/8/8/8/8/6B1/5KPk/1B5b b`), and `PPBb` (`8/8/8/8/8/1B6/kPP5/b1K5 b`): Black's promoted bishop sits trapped in `h1` behind unmoved `Pg2` (or `a1` behind `Pb2`), while `kh2` is simultaneously deprived of all quiet predecessors (`g1/g3` controlled by `Kf2`, `h3` controlled by unmoved `Pg2`). Reaching these forces a 7-piece `+n` corner-pocket capture **`1... n -> sq 2. White x sq#`**.
   - Symmetrically, `BPpp` (`kBK5/pPp5/8/8/8/8/8/8 b` and `5KBk/5pPp/8/8/8/8/8/8 b`) traps a promoted White bishop on `b8` behind unmoved `pa7+pc7` (or `g8` behind `pf7+ph7`), forcing a 7-piece `b8`/`g8`-pocket capture **`1... n -> b7 2. Pa6xb7#`**.
3. **"King-in-a-Bottle" 3-Pawn-Wall Checkmates (`20` positions in `PPBp`):**
   - Across all 8 files `x in {a..h}`, `kx8` is sealed on the single square `x8` above a 3-pawn stack `Px7 + Px6 + px5` (`Px7` guards `(x±1)8`, `Px6` guards `(x±1)7`, `px5` freezes `Px6`). Black's king can never enter or exit `x8` once the bottle is corked, so the king must walk onto `x8` *before* the pawn stack closes while an extra Black knight `n` supplies tempo moves. The final 62,342,340th checkmate (`2k5/2PP4/1K2B3/2p5/8/8/8/8 b`) further requires a 3-ply bishop-check + knight-interposition capture: **`1. Bc4-e6+ nf6-d7 2. Pc6xd7#`**.
4. **Forced 3-Ply & 5-Ply Discovered En Passant Checkmates (`35+` positions in `PBBB`, `PNBB`, `PPNB`):**
   - E.g. `PBBB` (`8/8/4Pk2/7K/8/B6B/8/B7 b`): `Ba1` cannot leave `a1-f6`, forcing **`1. Pd4-d5+ e7-e5 2. Pd5xe6 e.p.#`**.
   - E.g. `PPNB` (`8/2K5/kPN5/8/8/8/6P1/5B2 b`) and `PNBB` (`8/2K5/kPN5/8/8/8/6B1/5B2 b`): `Pg2`/`Bg2` blocks `f1-g2`, forcing the 5-ply sequence **`1. Ne5-c6+ ka5-a6 2. Pc4-c5+ b7-b5 3. Pc5xb6 e.p.#`**.
5. **Double-White Pawn Sandwich Promotion (`BPpb`) & Low-Rank Doubled-Pawn Promotion (`PPBB`):**
   - `BPpb` (`6Bb/5K1k/6p1/6P1/8/8/8/8 b`) forces `Pg7-g8=B#` from a triple same-file sandwich `Pg7 > pg6 > Pg5`.
   - `PPBB` (`7B/7B/8/8/8/K6P/7P/k7 b` and mirror `B7/B7/8/8/8/P6K/P7/7k b`) forces capture-promotion `Pg7xh8=B#` while keeping doubled pawns at `h2, h3` (built via `Ph2` + `g2xh3` + `f2xg3`).

---

## 4. Complete Per-Inventory Exact Tables (66 Inventories)

### 4.1 All 36 Newly Proved Exact Disjoint `K+P+B+...` Inventories (`upper == lower`, `0` Unresolved)

| Inventory | Geometric | Static Excl. | Fail 1 | Fail 2 | Fail 3 | Fail 4 | Fail 5 | **Exact / Winner** | **Both Colors** | Retained Black Rights |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `PBpp` | 345,800 | 8 | 10,658 | 28 | 0 | 8 | 0 | **335,098** | **670,196** | 0 |
| `PBpn` | 597,642 | 8 | 18,878 | 2 | 0 | 0 | 0 | **578,754** | **1,157,508** | 0 |
| `PBpb` | 861,940 | 482 | 28,234 | 88 | 0 | 0 | 0 | **833,136** | **1,666,272** | 0 |
| `PBpr` | 371,388 | 2 | 10,370 | 0 | 0 | 0 | 0 | **361,016** | **722,032** | 1,060 |
| `PBpq` | 257,858 | 2 | 8,378 | 0 | 0 | 0 | 0 | **249,478** | **498,956** | 0 |
| `PBnn` | 258,860 | 2 | 8,316 | 0 | 0 | 0 | 0 | **250,542** | **501,084** | 0 |
| `PBnb` | 731,816 | 8 | 23,662 | 4 | 0 | 0 | 0 | **708,142** | **1,416,284** | 0 |
| `PBnr` | 344,394 | 0 | 10,508 | 0 | 0 | 0 | 0 | **333,886** | **667,772** | 1,055 |
| `PBnq` | 243,300 | 0 | 8,580 | 0 | 0 | 0 | 0 | **234,720** | **469,440** | 0 |
| `PBbb` | 497,474 | 6 | 17,096 | 2 | 0 | 0 | 0 | **480,370** | **960,740** | 0 |
| `PBbr` | 447,280 | 2 | 12,188 | 0 | 0 | 0 | 0 | **435,090** | **870,180** | 1,105 |
| `PBbq` | 304,244 | 2 | 9,844 | 0 | 0 | 0 | 0 | **294,398** | **588,796** | 0 |
| `PBrr` | 114,726 | 0 | 4,144 | 0 | 0 | 0 | 0 | **110,582** | **221,164** | 776 |
| `PBrq` | 163,282 | 0 | 6,854 | 0 | 0 | 0 | 0 | **156,428** | **312,856** | 504 |
| `PBqq` | 56,414 | 0 | 2,780 | 0 | 0 | 0 | 0 | **53,634** | **107,268** | 0 |
| `PPBp` | 689,098 | 18 | 23,606 | 212 | 42 | 72 | 0 | **665,148** | **1,330,296** | 0 |
| `PPBn` | 647,496 | 14 | 23,344 | 2 | 0 | 0 | 0 | **624,136** | **1,248,272** | 0 |
| `PPBb` | 784,322 | 26 | 27,994 | 10 | 16 | 0 | 0 | **756,276** | **1,512,552** | 0 |
| `PPBr` | 430,872 | 2 | 14,830 | 0 | 0 | 0 | 0 | **416,040** | **832,080** | not computed (placement-only) |
| `PPBq` | 304,346 | 2 | 12,212 | 0 | 0 | 0 | 0 | **292,132** | **584,264** | 0 |
| `PNBp` | 2,399,978 | 324 | 74,472 | 216 | 210 | 60 | 0 | **2,324,696** | **4,649,392** | 0 |
| `PNBn` | 2,225,890 | 346 | 70,146 | 4 | 0 | 0 | 0 | **2,155,394** | **4,310,788** | 0 |
| `PNBb` | 2,679,768 | 336 | 89,100 | 20 | 12 | 0 | 0 | **2,590,300** | **5,180,600** | 0 |
| `PNBr` | 1,523,106 | 246 | 50,984 | 0 | 4 | 0 | 0 | **1,471,872** | **2,943,744** | not computed (placement-only) |
| `PNBq` | 1,019,548 | 170 | 42,200 | 0 | 0 | 0 | 0 | **977,178** | **1,954,356** | 0 |
| `PBBp` | 4,415,440 | 1,138 | 158,734 | 416 | 98 | 102 | 0 | **4,254,952** | **8,509,904** | 0 |
| `PBBn` | 4,121,168 | 1,258 | 155,636 | 18 | 0 | 0 | 0 | **3,964,256** | **7,928,512** | 0 |
| `PBBb` | 4,680,706 | 1,294 | 176,256 | 30 | 14 | 0 | 0 | **4,503,112** | **9,006,224** | 0 |
| `PBBr` | 2,320,486 | 922 | 78,016 | 0 | 0 | 0 | 0 | **2,241,548** | **4,483,096** | not computed (placement-only) |
| `PBBq` | 1,526,090 | 662 | 64,222 | 0 | 0 | 0 | 0 | **1,461,206** | **2,922,412** | 0 |
| `PPPB` | 419,590 | 84 | 15,894 | 14 | 436 | 2 | 2 | **403,158** | **806,316** | 0 |
| `PPNB` | 1,999,772 | 432 | 80,578 | 130 | 1,472 | 2 | 2 | **1,917,156** | **3,834,312** | 0 |
| `PPBB` | 3,136,386 | 1,546 | 139,212 | 172 | 324 | 20 | 14 | **2,995,098** | **5,990,196** | 0 |
| `PNNB` | 4,186,258 | 738 | 185,386 | 246 | 1,176 | 0 | 0 | **3,998,712** | **7,997,424** | 0 |
| `PNBB` | 10,777,600 | 3,034 | 546,004 | 240 | 952 | 2 | 8 | **10,227,360** | **20,454,720** | 0 |
| `PBBB` | 9,273,808 | 4,496 | 581,520 | 258 | 158 | 18 | 22 | **8,687,336** | **17,374,672** | 0 |
| **TOTAL (36 inv)** | **65,158,146** | **17,610** | **2,790,836** | **2,112** | **4,914** | **286** | **48** | **62,342,340** | **124,684,680** | **4,500 (`K+PB vs K+2` only; `w=3` rook rows placement-only)** |

### 4.2 Zero-Trust Cross-Check of `K+BB vs K+2` (15 inv) — Exact `0` Diff vs `SA-16` + Opposite/Same-Color & Retained-Rights Splits

| Inventory | Geometric | Static Excl. | Fail 1 | Fail 2 | Fail 3 | **Exact / Winner** | Opposite-Color Bishops | Same-Color Bishops | Retained Black Rights | Diff vs `SA-16` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `BBpp` | 1,595,320 | 0 | 42,838 | 72 | 12 | **1,552,398** | 1,493,356 | 59,042 | 0 | 0 |
| `BBpn` | 2,927,448 | 0 | 74,044 | 56 | 0 | **2,853,348** | 2,785,352 | 67,996 | 0 | 0 |
| `BBpb` | 3,465,318 | 2,602 | 97,794 | 156 | 0 | **3,364,766** | 3,162,750 | 202,016 | 0 | 0 |
| `BBpr` | 1,562,012 | 0 | 21,624 | 2 | 0 | **1,540,386** | 1,509,448 | 30,938 | 2,461 | 0 |
| `BBpq` | 1,002,226 | 0 | 17,432 | 0 | 0 | **984,794** | 963,516 | 21,278 | 0 | 0 |
| `BBnn` | 1,318,868 | 0 | 33,174 | 0 | 0 | **1,285,694** | 1,271,722 | 13,972 | 0 | 0 |
| `BBnb` | 3,194,496 | 0 | 87,950 | 0 | 0 | **3,106,546** | 2,981,536 | 125,010 | 0 | 0 |
| `BBnr` | 1,501,336 | 0 | 26,632 | 0 | 0 | **1,474,704** | 1,464,390 | 10,314 | 2,469 | 0 |
| `BBnq` | 978,856 | 0 | 21,376 | 0 | 0 | **957,480** | 950,360 | 7,120 | 0 | 0 |
| `BBbb` | 1,789,200 | 0 | 51,926 | 2 | 0 | **1,737,272** | 1,601,312 | 135,960 | 0 | 0 |
| `BBbr` | 1,680,432 | 0 | 26,268 | 0 | 0 | **1,654,164** | 1,593,392 | 60,772 | 2,458 | 0 |
| `BBbq` | 1,052,192 | 0 | 21,192 | 0 | 0 | **1,031,000** | 989,564 | 41,436 | 0 | 0 |
| `BBrr` | 434,944 | 0 | 8,752 | 0 | 0 | **426,192** | 426,192 | 0 | 1,565 | 0 |
| `BBrq` | 571,280 | 0 | 14,960 | 0 | 0 | **556,320** | 556,320 | 0 | 943 | 0 |
| `BBqq` | 180,592 | 0 | 6,288 | 0 | 0 | **174,304** | 174,304 | 0 | 0 | 0 |
| **Subtotal `K+BB vs K+2`** | **23,254,520** | **2,602** | **552,250** | **288** | **12** | **22,699,368** | **21,923,514** | **775,854** | **9,896** | **0** |

### 4.3 Zero-Trust Cross-Check of `K+NB vs K+2` (15 inv) — Exact `0` Diff vs `SA-16` + Retained-Rights Split

| Inventory | Geometric | Static Excl. | Fail 1 | Fail 2 | Fail 3 | **Exact / Winner** | Retained Black Rights | Diff vs `SA-16` |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `NBpp` | 714,316 | 0 | 11,886 | 2 | 14 | **702,414** | 0 | 0 |
| `NBpn` | 1,258,042 | 0 | 17,104 | 0 | 0 | **1,240,938** | 0 | 0 |
| `NBpb` | 1,681,422 | 1,038 | 34,216 | 112 | 0 | **1,646,056** | 0 | 0 |
| `NBpr` | 842,906 | 0 | 8,668 | 0 | 2 | **834,236** | 797 | 0 |
| `NBpq` | 537,396 | 0 | 7,370 | 0 | 0 | **530,026** | 0 | 0 |
| `NBnn` | 553,392 | 0 | 5,598 | 0 | 0 | **547,794** | 0 | 0 |
| `NBnb` | 1,462,576 | 0 | 26,180 | 0 | 0 | **1,436,396** | 0 | 0 |
| `NBnr` | 810,176 | 0 | 8,790 | 0 | 0 | **801,386** | 806 | 0 |
| `NBnq` | 513,200 | 0 | 7,380 | 0 | 0 | **505,820** | 0 | 0 |
| `NBbb` | 928,236 | 0 | 21,832 | 0 | 0 | **906,404** | 0 | 0 |
| `NBbr` | 951,392 | 0 | 13,462 | 0 | 0 | **937,930** | 883 | 0 |
| `NBbq` | 596,208 | 0 | 11,600 | 0 | 0 | **584,608** | 0 | 0 |
| `NBrr` | 297,432 | 0 | 5,100 | 0 | 0 | **292,332** | 650 | 0 |
| `NBrq` | 382,568 | 0 | 8,942 | 0 | 0 | **373,626** | 359 | 0 |
| `NBqq` | 118,248 | 0 | 3,982 | 0 | 0 | **114,266** | 0 | 0 |
| **Subtotal `K+NB vs K+2`** | **11,647,510** | **1,038** | **192,110** | **114** | **16** | **11,454,232** | **3,495** | **0** |
