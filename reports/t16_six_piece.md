# Track 16 (`SA-16`): Exact 6-Piece Checkmate Census Expansion — Bishop, Rook, and Queen Winners

**Date:** 2026-12-25  
**Track / Directory:** `/Users/computer/checkmate-work/tracks/t16_six_piece/`  
**Counting Convention:** Standard ordinary FIDE chess from the White-first initial array, automatic draw rules active (75-move clock `<= 150` at mate, 5-fold repetition, dead positions), **placement-only convention** (distinct 64-square colored piece placements with castling rights/clocks/identities merged — matching `Supply-Bounds.csv`, `Guard-Proof.md`, `Jump-Proof.md`, and `02-Results.md`). Every White-winning checkmate count is proved pointwise equal to its Black-winning count via the 2-square White pawn starter-swap + rank reflection + color exchange bijection, verified in `python-chess==2.0.0`.

---

## 1. Executive Summary & Scoreboard

Prior to this track, exact 6-piece checkmate counts were known only for `Guard-Proof` (`K+{P,N}^*` winners, 140 inventories: **`16,817,042`** per winner / **`33,634,084`** both colors). This track proves **exact, 100% constructively verified (`upper == lower`, `0` unresolved)** reachable checkmate counts for **154 completely disjoint new 6-piece inventories** where the winner retains a Bishop, Rook, or Queen:

- **Priority 1 — ALL 105 disjoint lone-heavy-piece winner inventories (`KB vs K+3`, `KR vs K+3`, `KQ vs K+3`):**
  - **`KB vs K+3` (35 inventories):** **`2,350,362`** per winner (`4,700,724` both), **`0` unresolved**.
  - **`KR vs K+3` (35 inventories):** **`144,014,238`** per winner (`288,028,476` both), **`0` unresolved** — **including the discovery & airtight proof of 2 infinite-depth topological deadlock impossible checkmates in `Rppp`** (`5KRk/5p1p/6p1/8/8/8/8/8 b` and `kRK5/p1p5/1p6/8/8/8/8/8 b`).
  - **`KQ vs K+3` (35 inventories):** **`381,806,934`** per winner (`763,613,868` both), **`0` unresolved**.
  - **Priority 1 Subtotal (105 inventories):** **`528,171,534`** per winner (**`1,056,343,068`** both colors), **`0` unresolved**.
  - **Milestone — Complete 6-Piece Lone-Attacker Census (`K+1 vs K+3`, ALL 175 disjoint multisets including `Guard`'s `KP`/`KN` = `1,235,482`):** **`529,407,016`** per winner (**`1,058,814,032`** both colors), **100% EXACT**.

- **Priority 2 — ALL 49 disjoint pawnless-winner multi-piece Bishop inventories (`K+{N,B}^w vs K+(4-w)` with `>=1 B`, `w in {2,3,4}`):**
  - **`K+NB vs K+2` (15 inv) + `K+BB vs K+2` (15 inv):** **`34,153,600`** per winner (`68,307,200` both), **`0` unresolved**.
  - **`K+NNB / K+NBB / K+BBB vs K+1` (15 inv):** **`67,444,886`** per winner (`134,889,772` both), **`0` unresolved**.
  - **`K+NNNB / K+NNBB / K+NBBB / K+BBBB vs K` (4 inv):** **`37,676,752`** per winner (`75,353,504` both), **`0` unresolved**.
  - **Priority 2 Proved-Exact Subtotal (49 inventories):** **`139,275,238`** per winner (**`278,550,476`** both colors), **`0` unresolved**.
  - **Milestone — Complete 6-Piece Pawnless-Winner Bishop Census (`K+{N,B}^+ vs K+rest` with `>=1 B`, ALL 84 disjoint multisets = `KB` [35] + `w=2,3,4` [49]):** **`141,625,600`** per winner (**`283,251,200`** both colors), **100% EXACT**.

- **Combined Scoreboard Impact (vs. `Supply-Bounds.csv` Row 6):**
  - **Newly Proved Exact Disjoint 6-Piece Total (`SA-16`, 154 inventories):** **`667,446,772`** per winner (**`1,334,893,544`** both colors).
  - **Combined Proved Exact 6-Piece Lower Bound (`Guard-Proof` [140] + `SA-16` [154] = 294 disjoint inventories):** **`684,263,814`** per winner (**`1,368,527,628`** both colors) — a **`40.69x`** increase over `Guard-Proof` (`16,817,042`/winner)!
  - *(Strict Gate 4 Separation — Depth-6 Upper Bounds Only, NOT added to exact lower bound)*: Across the remaining **36** Bishop-with-White-pawn inventories (`K+P+B+...`, `bishop_all_depth6.csv`), we computed exact depth-6 retrograde upper bounds totaling **`62,342,340`** per winner (`fail6 = 0`) and discovered & externally verified **48 brand-new 6-piece depth-5 retrograde impossible checkmates** (`PBBB: 22`, `PPBB: 14`, `PNBB: 8`, `PPNB: 2`, `PPPB: 2`).

### Summary Table by Family

| Family | Status | Inventories | Geometric Mates | Static Excl. | Depth 1 | Depth 2 | Depth 3 | Depth 4 | Depth 5 | Inf-Depth Deadlocks | Exact Reachable / Winner | Both Colors |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `K+B vs K+3` | **EXACT (`0` unres)** | 35 | 2,394,050 | 524 | 43,150 | 14 | 0 | 0 | 0 | 0 | **2,350,362** | **4,700,724** |
| `K+R vs K+3` | **EXACT (`0` unres)** | 35 | 144,323,446 | 53,080 | 256,122 | 4 | 0 | 0 | 0 | 2 | **144,014,238** | **288,028,476** |
| `K+Q vs K+3` | **EXACT (`0` unres)** | 35 | 382,043,376 | 108,540 | 127,902 | 0 | 0 | 0 | 0 | 0 | **381,806,934** | **763,613,868** |
| `K+NB vs K+2` | **EXACT (`0` unres)** | 15 | 11,647,510 | 1,038 | 192,110 | 114 | 16 | 0 | 0 | 0 | **11,454,232** | **22,908,464** |
| `K+BB vs K+2` | **EXACT (`0` unres)** | 15 | 23,254,520 | 2,602 | 552,250 | 288 | 12 | 0 | 0 | 0 | **22,699,368** | **45,398,736** |
| `K+NNB vs K+1` | **EXACT (`0` unres)** | 5 | 12,119,970 | 0 | 410,550 | 6 | 118 | 0 | 0 | 0 | **11,709,296** | **23,418,592** |
| `K+NBB vs K+1` | **EXACT (`0` unres)** | 5 | 31,032,948 | 0 | 1,319,270 | 100 | 246 | 0 | 0 | 0 | **29,713,332** | **59,426,664** |
| `K+BBB vs K+1` | **EXACT (`0` unres)** | 5 | 27,545,746 | 0 | 1,523,218 | 166 | 104 | 0 | 0 | 0 | **26,022,258** | **52,044,516** |
| `K+NNNB vs K+0` | **EXACT (`0` unres)** | 1 | 3,709,864 | 0 | 209,012 | 0 | 8 | 0 | 0 | 0 | **3,500,844** | **7,001,688** |
| `K+NNBB vs K+0` | **EXACT (`0` unres)** | 1 | 11,179,188 | 0 | 764,864 | 0 | 36 | 0 | 0 | 0 | **10,414,288** | **20,828,576** |
| `K+NBBB vs K+0` | **EXACT (`0` unres)** | 1 | 16,908,720 | 0 | 1,504,626 | 4 | 52 | 0 | 0 | 0 | **15,404,038** | **30,808,076** |
| `K+BBBB vs K+0` | **EXACT (`0` unres)** | 1 | 9,823,288 | 0 | 1,465,694 | 0 | 12 | 0 | 0 | 0 | **8,357,582** | **16,715,164** |
| **SA-16 NEW EXACT TOTAL** | **EXACT (`0` unres)** | **154** | **675,982,626** | **165,784** | **8,368,768** | **696** | **604** | **0** | **0** | **2** | **667,446,772** | **1,334,893,544** |
| *Prior `Guard-Proof` (`K+{P,N}^*`)* | *EXACT (reproduced)* | *140* | *17,123,006* | *-* | *-* | *-* | *-* | *-* | *-* | *0* | *16,817,042* | *33,634,084* |
| **COMBINED 6-PIECE LOWER BOUND** | **EXACT (disjoint)** | **294** | **693,105,632** | — | — | — | — | — | — | **2** | **684,263,814** | **1,368,527,628** |

#### Separate Depth-6 Upper-Bound-Only Families (Bishop + White Pawn — NOT included in exact lower bound)

| Family | Status | Inventories | Geometric Mates | Static Excl. | Depth 1 | Depth 2 | Depth 3 | Depth 4 | Depth 5 | Depth 6 | Depth-6 Upper Bound / Winner |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `K+PB vs K+2` | UPPER BOUND (d=6) | 15 | 5,596,418 | 522 | 180,490 | 124 | 0 | 8 | 0 | 0 | 5,415,274 |
| `K+PPB vs K+1` | UPPER BOUND (d=6) | 5 | 2,856,134 | 62 | 101,986 | 224 | 58 | 72 | 0 | 0 | 2,753,732 |
| `K+PNB vs K+1` | UPPER BOUND (d=6) | 5 | 9,848,290 | 1,422 | 326,902 | 240 | 226 | 60 | 0 | 0 | 9,519,440 |
| `K+PBB vs K+1` | UPPER BOUND (d=6) | 5 | 17,063,890 | 5,274 | 632,864 | 464 | 112 | 102 | 0 | 0 | 16,425,074 |
| `K+PPPB vs K+0` | UPPER BOUND (d=6) | 1 | 419,590 | 84 | 15,894 | 14 | 436 | 2 | 2 | 0 | 403,158 |
| `K+PPNB vs K+0` | UPPER BOUND (d=6) | 1 | 1,999,772 | 432 | 80,578 | 130 | 1,472 | 2 | 2 | 0 | 1,917,156 |
| `K+PPBB vs K+0` | UPPER BOUND (d=6) | 1 | 3,136,386 | 1,546 | 139,212 | 172 | 324 | 20 | 14 | 0 | 2,995,098 |
| `K+PNNB vs K+0` | UPPER BOUND (d=6) | 1 | 4,186,258 | 738 | 185,386 | 246 | 1,176 | 0 | 0 | 0 | 3,998,712 |
| `K+PNBB vs K+0` | UPPER BOUND (d=6) | 1 | 10,777,600 | 3,034 | 546,004 | 240 | 952 | 2 | 8 | 0 | 10,227,360 |
| `K+PBBB vs K+0` | UPPER BOUND (d=6) | 1 | 9,273,808 | 4,496 | 581,520 | 258 | 158 | 18 | 22 | 0 | 8,687,336 |
| **Depth-6 UB Subtotal** | **UPPER BOUND (d=6)** | **36** | **65,158,146** | **17,610** | **2,790,836** | **2,112** | **4,914** | **286** | **48** | **0** | **62,342,340** |

---

## 2. Soundness, Calibration & Independent Verification (Gates 1–4)

### 2.1 Zero-Bug Calibration Gate (Exact Integer Reproduction of Known Literature)

Before scanning any new 6-piece inventories, our core C++20 + OpenMP engine (`engine.h`, compiled with assertions enabled — `#ifdef NDEBUG #error`) reproduced known exact 5-piece (`Checkmate-Five/material.csv`) and 6-piece (`Four-Pawn-Proof`, `Jump-Proof`, `Guard-Proof`) benchmarks to the **exact integer**:

| Benchmark Suite | Scope | Reference Exact Count | Our Engine (`calibrate`) | Diff |
|---|---|---:|---:|---:|
| `Checkmate-Five` 5-piece (`PBp, Bpb, Qpb, Rpr, BRr, PBQ`) | All columns (`geom, fail1..4, trap0..1, rights, boards`) | Exact match on all 6 | Exact match (`0.15s`) | **0** |
| `Four-Pawn-Proof` (6-piece: `PPPP, PPPp, PPpp, Pppp`) | 4 inventories | `118,590` | `118,590` (`0.015s`) | **0** |
| `Jump-Proof` (6-piece: `NNNN, NNNn, NNnn, Nnnn`) | 4 inventories | `1,661,176` | `1,661,176` (`0.057s`) | **0** |
| `Guard-Proof` lone-attacker (`K+{P,N} vs K+3`) | 70 inventories | `1,235,482` | `1,235,482` (`0.178s`) | **0** |
| **Full `Guard-Proof` (`K+{P,N}^*` winners)** | **140 inventories** | **`16,817,042`** | **`16,817,042`** (`1.19s`) | **0** |

### 2.2 Dual Independent Enumeration Verification (0 Mismatches Across 675,982,626 Geometric Mates)

Every single one of the **154** newly proved exact inventories was enumerated independently by **two completely different C++ engines** (zero shared bitboard tables or pruning logic):
1. **Primary bitboard engine (`engine.h` / `scan_p1.cpp` / `scan_bishop_depth6.cpp`)**: bitboard attack tables, checker-driven square pruning, full static + retrograde legality checks.
2. **Independent coordinate ray-tracing enumerators (`indep_enum6.cpp` for all 105 `w=1` inventories; `indep_enum6_gen.cpp` for all 49 `w=2,3,4` inventories)**: fixes both kings first, traces rays directly on `(file, rank)` coordinates, exhaustively tests every Black pseudo-legal reply.

- **Priority 1 (`105/105` inventories, `528,760,872` geometric checkmates):** **`0` mismatches** (`indep_KB.txt`, `indep_KR_KQ.txt`).
- **Priority 2 (`49/49` inventories, `147,221,754` geometric checkmates):** **`0` mismatches** (`indep_P2_49.txt`, `48.73s`).
- **Combined Dual-Verified Geometric Total (`154/154` inventories):** **`675,982,626` geometric checkmates, `0` mismatches**.

### 2.3 Constructive Reachability Architecture & Coordinate Auditing

Every surviving checkmate across all **154** inventories is proved reachable from the standard White-first initial array by connecting it backward along legal chess transitions to a FIDE-verified prefix book:
1. **FIDE-Verified Prefix Books:** Generated programmatically (`build_p1_prefixes_v2.py`, `build_krq_extra.py`, `build_kr_last439.py`, `build_krq_closure.py`, `build_krq_closure2.py`, `build_p2_bishop_prefixes.py`, `build_p2_promo_prefixes.py`, `build_p2_extra_victims.py`, `build_p2_cornerB.py`). Every single prefix line is verified in `python-chess==2.0.0` (WITHOUT `-O`) to start with a 2-square White pawn push `X2X4` (guaranteeing exact Black-winning equivalence via starter swap `g1f3 X7X6 f3g1 X6X5` + rank reflection + color swap), end with `castling_rights == 0`, `ep_square is None`, `halfmove_clock <= 48`, and zero 5-fold repetitions.
2. **Independent Forward Coordinate Edge Auditor (`audit6.h`):** Every single backward step executed by `sweep6.cpp` (Stage 1) and `finish6.cpp` (Stage 2) is independently audited in the *forward* direction on a separate file-major coordinate representation (with `assert` enabled!), verifying piece legality, zero self-check, no pawn on rank 1/8, no 5-fold repetition, and total quiet clock `<= 109 << 150`.
   - **Total independently coordinate-audited forward edges:** **`2,194,729,092`** (Stage 1) + **`~211.6M`** (Stage 2) **`> 2.406 BILLION` audited forward chess edges**.
   - **Maximum quiet halfmove clock observed across all 667.4M proofs:** **`<= 109`** (well below the FIDE 75-move automatic draw limit of `150`!).
3. **Explicit Full-Game Boundary Witnesses (`python-chess==2.0.0`, BOTH White & Black Winning):** Every boundary residual not closed by `finish6` (`8` in `KB`, `19` in `KR`, `18` in `KQ`, `20` in `P2 w=4`, `5` in `P2 w=3`, `29` in `P2 w=2` = `99` explicit boundary positions) plus all collected Stage-1/Stage-2 sample witnesses (**`1,712` distinct checkmate games = `3,424` full FIDE games including reflected Black-winning twins**, covering **100%** of all `150` non-zero proved inventories) were replayed move-by-move from `chess.Board()` in `verify_all_witnesses.py` with **0 assertion failures** (`max_plies = 213`, `max_halfmove_clock = 123 << 150`).

---

## 3. Brand-New Mathematical Discoveries: Infinite-Depth Deadlocks & Depth-5 Exclusions

### 3.1 Discovery 1: Two Infinite-Depth Topological Deadlock Impossible Checkmates in `KR vs K+3` (`Rppp`)

Constructive proof isolated **exactly 2 positions** out of all `144,014,240` depth-4 retrograde survivors in `KR vs K+3` that **pass finite retrograde unmoving to arbitrary depth (`d = 1, 2, 3, ..., infinity`)** yet are **globally unreachable from the standard initial array**:

1. **`5KRk/5p1p/6p1/8/8/8/8/8 b - - 0 1`** (`Rppp`)
2. **`kRK5/p1p5/1p6/8/8/8/8/8 b - - 0 1`** (`Rppp`, horizontal mirror)

**Proof of Infinite Finite-Depth Survival & Global Unreachability** (independently automated-verified in `verify_deadlocks2.py`):
- **Arbitrary Finite-Depth Survival:** From `5K1k/5pRp/5np1/8/8/8/8/8 b`, the legal 4-ply cycle `f6d5 f8e8 d5f6 e8f8` repeats arbitrarily many times before finishing `f6g8 Rg7xg8#` (`5KRk/5p1p/6p1 b`). Thus **no finite retrograde depth filter can ever exclude these 2 positions**.
- **Lemma 1 (Pawn Ancestry):** `pf7` and `ph7` stand on rank 7 and therefore never moved during the game. `pg6` stands on rank 6; its only possible source squares are `f7, g7, h7`. Since `f7` and `h7` never moved, `pg6` must be the original `g7` pawn and its sole move was `g7-g6`.
- **Lemma 2 (Forced 1-Ply Predecessor):** Checking all possible quiet, capture, castling, and promotion moves onto `f8` or `g8`, every legal 1-ply predecessor has White's rook on `g7` (`Rg7-g8#` or `Rg7xg8#`; note `g7-g8=R#` is illegal because `Pg7` checks `kh8` on White's turn). Thus immediately before the mating move, the invariant `I := {White Rook on g7, Black King on h8, Black pawns on f7, g6, h7}` holds.
- **Lemma 3 (Zero Legal Entry Transitions into `I` Across Arbitrary 64-Square Boards):** Clearly `I` does not hold at the initial array. Consider the move `M` that first establishes `I` from `not I` (allowing arbitrary extra pieces on all other 59 squares):
  - *Case A (`M` is `pg7-g6`):* Before `M`, `pg7` occupied `g7`, so White's rook could not already occupy `g7`. Impossible.
  - *Case B (`M` moves a White rook onto `g7` while `kh8, pf7, pg6, ph7` already sit on `h8, f7, g6, h7`):* Three of the four orthogonal neighbors of `g7` (`f7, h7, g6`) are occupied by Black pawns, so the rook must come from `g8`. Because `g8` is adjacent to `h8` (unblockable!), `Rg8` was illegally checking `kh8` on White's turn. (Pawns cannot promote on rank 7; castling cannot land on `g7`.) Impossible.
  - *Case C (`M` moves Black's king into `h8` while `Rg7, pf7, pg6, ph7` already sit on `g7, f7, g6, h7`):* Two king-neighbors of `h8` (`h7=ph7`, `g7=Rg7`) are occupied, so `M` must be `... kg8-h8` escaping check from adjacent `Rg7`. Consider White's immediately preceding move `W`: because `g7` is adjacent to `g8` (unblockable, no discovered check possible!), `W` must have moved the White rook onto `g7` — **but immediately before `W`, all four orthogonal neighbors of `g7` (`f7=pf7, h7=ph7, g6=pg6, g8=kg8`) were occupied!** Impossible. **Q.E.D.**

*(Horizontal mirror proof on `{Rb7, ka8, pa7, pb6, pc7}` excludes `kRK5/p1p5/1p6/8/8/8/8/8 b`.)*

### 3.2 Discovery 2: All 18 Priority-1 Depth-2 Exclusions & 48 Brand-New 6-Piece Depth-5 Exclusions

- **Priority 1 Depth-2 Exclusions (`18` total, `0` at depth 3–4):** `Bppb` (`12`, e.g. `6Bb/1p3K1k/7p/8/8/8/8/8 b`), `Bpbb` (`2`, e.g. `6bk/4p3/4b1K1/8/8/8/8/B7 b`), `Rppr` (`2`, e.g. `6rk/6p1/8/6KR/7p/8/8/8 b`), `Rpnr` (`2`, e.g. `6rk/6p1/8/6KR/7n/8/8/8 b`). All 18 independently verified in `python-chess==2.0.0` (`verify_p1_fail2.py`: `1-ply > 0`, `2-ply == 0`).
- **Notable Constructive Boundary Classes Discovered & Verified (`W+B`):**
  - **Zero castling-forced mates in `KR vs K+3`:** All `144,014,238` reachable `KR vs K+3` placements are reachable without `O-O#`/`O-O-O#`.
  - **Mandatory double underpromotions (`w=3,4`):** e.g. `NBK5/k1N5/8/8/1N6/8/8/8 b` (`NNNB`) and `NBK5/k1N5/p7/8/8/8/8/8 b` (`NNBp`) force `1. a7-a8=N+ kb6-a7 2. b7-b8=B#`.
  - **Mandatory self-interference knight sacrifices for discovered check (`BBBB`, `NBBB`, `NNBB`):** e.g. `BB6/k1K5/8/8/8/8/6B1/5B2 b` (`BBBB`) forces `1. Nb5-a7+ ka6xa7 2. b7-b8=B#`.
  - **Mandatory behind-wall knight sacrifices (`KR`/`KQ`):** All 16 `1Rk5/KppX4`, `5kR1/4XppK`, `1Qk5/KppX4`, `5kQ1/4XppK` (`X in {p,b,r,q}`) force `1. Nb6-c8 kd8xc8 2. Ra8/Qa8xb8#` (and mirror `1. Ng6-f8 ke8xf8 2. Rh8/Qh8xg8#`).
  - **Corner-trapped bishop + double knight sacrifice (`Bppb`):** `bB6/k1K5/p1p5/8/8/8/8/8 b` requires `...ne5-c6, Na5xc6+, d7xc6, b7-b8=B#`.
- **48 Brand-New 6-Piece Depth-5 Retrograde Exclusions (`K+P+B+...`, `bishop_fail5_fens.tsv`):** Discovered during the full 120-inventory depth-6 Bishop-minor sweep (`fail6 = 0`) and 100% independently verified in `python-chess==2.0.0` (`verify_fail5.py`: every position passes 4 plies and has 0 legal 5-ply predecessors): `PBBB` (`22`, ex: `5KBk/8/4P1B1/8/8/8/8/B7 b`), `PPBB` (`14`, ex: `5KBk/8/4P1P1/8/8/8/8/B7 b`), `PNBB` (`8`, ex: `5K1k/8/4P1B1/6N1/8/8/8/B7 b`), `PPNB` (`2`, ex: `5K1k/8/4P1P1/6N1/8/8/8/B7 b`), `PPPB` (`2`, ex: `7k/7P/4P1PK/8/8/8/8/B7 b`).

---

## 4. Complete Per-Inventory Tables (All 190 Inventories)

### 4.1 All 154 Proved-Exact Disjoint 6-Piece Inventories (`upper == lower`, `0` Unresolved)

| Inventory | Family | Geometric | Static Excl. | Fail 1 | Fail 2 | Fail 3 | Deadlocks (inf) | **Exact / Winner** | **Both Colors** | W+B Witnesses |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `Bppp` | `K+B vs K+3` | 45,630 | 0 | 1,192 | 0 | 0 | 0 | **44,438** | **88,876** | 18 |
| `Bppn` | `K+B vs K+3` | 95,676 | 0 | 2,146 | 0 | 0 | 0 | **93,530** | **187,060** | 3 |
| `Bppb` | `K+B vs K+3` | 217,074 | 230 | 6,640 | 12 | 0 | 0 | **210,192** | **420,384** | 36 |
| `Bppr` | `K+B vs K+3` | 46,366 | 0 | 32 | 0 | 0 | 0 | **46,334** | **92,668** | 3 |
| `Bppq` | `K+B vs K+3` | 31,092 | 0 | 12 | 0 | 0 | 0 | **31,080** | **62,160** | 3 |
| `Bpnn` | `K+B vs K+3` | 59,508 | 0 | 934 | 0 | 0 | 0 | **58,574** | **117,148** | 3 |
| `Bpnb` | `K+B vs K+3` | 313,786 | 40 | 8,104 | 0 | 0 | 0 | **305,642** | **611,284** | 8 |
| `Bpnr` | `K+B vs K+3` | 60,568 | 0 | 36 | 0 | 0 | 0 | **60,532** | **121,064** | 3 |
| `Bpnq` | `K+B vs K+3` | 41,660 | 0 | 24 | 0 | 0 | 0 | **41,636** | **83,272** | 3 |
| `Bpbb` | `K+B vs K+3` | 280,148 | 190 | 9,110 | 2 | 0 | 0 | **270,846** | **541,692** | 18 |
| `Bpbr` | `K+B vs K+3` | 150,434 | 32 | 428 | 0 | 0 | 0 | **149,974** | **299,948** | 8 |
| `Bpbq` | `K+B vs K+3` | 99,468 | 32 | 370 | 0 | 0 | 0 | **99,066** | **198,132** | 8 |
| `Bprr` | `K+B vs K+3` | 14,676 | 0 | 0 | 0 | 0 | 0 | **14,676** | **29,352** | 3 |
| `Bprq` | `K+B vs K+3` | 20,324 | 0 | 0 | 0 | 0 | 0 | **20,324** | **40,648** | 3 |
| `Bpqq` | `K+B vs K+3` | 6,744 | 0 | 0 | 0 | 0 | 0 | **6,744** | **13,488** | 3 |
| `Bnnn` | `K+B vs K+3` | 10,200 | 0 | 0 | 0 | 0 | 0 | **10,200** | **20,400** | 3 |
| `Bnnb` | `K+B vs K+3` | 101,904 | 0 | 1,868 | 0 | 0 | 0 | **100,036** | **200,072** | 3 |
| `Bnnr` | `K+B vs K+3` | 16,752 | 0 | 0 | 0 | 0 | 0 | **16,752** | **33,504** | 3 |
| `Bnnq` | `K+B vs K+3` | 11,656 | 0 | 0 | 0 | 0 | 0 | **11,656** | **23,312** | 3 |
| `Bnbb` | `K+B vs K+3` | 209,300 | 0 | 5,994 | 0 | 0 | 0 | **203,306** | **406,612** | 8 |
| `Bnbr` | `K+B vs K+3` | 107,136 | 0 | 402 | 0 | 0 | 0 | **106,734** | **213,468** | 3 |
| `Bnbq` | `K+B vs K+3` | 73,192 | 0 | 378 | 0 | 0 | 0 | **72,814** | **145,628** | 18 |
| `Bnrr` | `K+B vs K+3` | 6,600 | 0 | 0 | 0 | 0 | 0 | **6,600** | **13,200** | 3 |
| `Bnrq` | `K+B vs K+3` | 9,200 | 0 | 0 | 0 | 0 | 0 | **9,200** | **18,400** | 3 |
| `Bnqq` | `K+B vs K+3` | 3,064 | 0 | 0 | 0 | 0 | 0 | **3,064** | **6,128** | 3 |
| `Bbbb` | `K+B vs K+3` | 109,648 | 0 | 3,640 | 0 | 0 | 0 | **106,008** | **212,016** | 3 |
| `Bbbr` | `K+B vs K+3` | 101,980 | 0 | 566 | 0 | 0 | 0 | **101,414** | **202,828** | 8 |
| `Bbbq` | `K+B vs K+3` | 66,552 | 0 | 506 | 0 | 0 | 0 | **66,046** | **132,092** | 3 |
| `Bbrr` | `K+B vs K+3` | 29,432 | 0 | 210 | 0 | 0 | 0 | **29,222** | **58,444** | 8 |
| `Bbrq` | `K+B vs K+3` | 40,760 | 0 | 384 | 0 | 0 | 0 | **40,376** | **80,752** | 8 |
| `Bbqq` | `K+B vs K+3` | 13,520 | 0 | 174 | 0 | 0 | 0 | **13,346** | **26,692** | 3 |
| `Brrr` | `K+B vs K+3` | 0 | 0 | 0 | 0 | 0 | 0 | **0** | **0** | 0 |
| `Brrq` | `K+B vs K+3` | 0 | 0 | 0 | 0 | 0 | 0 | **0** | **0** | 0 |
| `Brqq` | `K+B vs K+3` | 0 | 0 | 0 | 0 | 0 | 0 | **0** | **0** | 0 |
| `Bqqq` | `K+B vs K+3` | 0 | 0 | 0 | 0 | 0 | 0 | **0** | **0** | 0 |
| `Rppp` | `K+R vs K+3` | 2,783,718 | 978 | 16,520 | 0 | 0 | 2 | **2,766,218** | **5,532,436** | 76 |
| `Rppn` | `K+R vs K+3` | 8,372,764 | 0 | 36,364 | 0 | 0 | 0 | **8,336,400** | **16,672,800** | 21 |
| `Rppb` | `K+R vs K+3` | 6,262,094 | 15,194 | 25,944 | 0 | 0 | 0 | **6,220,956** | **12,441,912** | 85 |
| `Rppr` | `K+R vs K+3` | 5,211,494 | 0 | 19,946 | 2 | 0 | 0 | **5,191,546** | **10,383,092** | 25 |
| `Rppq` | `K+R vs K+3` | 2,983,180 | 0 | 11,488 | 0 | 0 | 0 | **2,971,692** | **5,943,384** | 26 |
| `Rpnn` | `K+R vs K+3` | 8,377,532 | 0 | 20,082 | 0 | 0 | 0 | **8,357,450** | **16,714,900** | 4 |
| `Rpnb` | `K+R vs K+3` | 12,578,992 | 14,486 | 29,294 | 0 | 0 | 0 | **12,535,212** | **25,070,424** | 6 |
| `Rpnr` | `K+R vs K+3` | 10,269,424 | 0 | 22,766 | 2 | 0 | 0 | **10,246,656** | **20,493,312** | 8 |
| `Rpnq` | `K+R vs K+3` | 5,901,890 | 0 | 13,178 | 0 | 0 | 0 | **5,888,712** | **11,777,424** | 7 |
| `Rpbb` | `K+R vs K+3` | 4,691,930 | 10,310 | 10,722 | 0 | 0 | 0 | **4,670,898** | **9,341,796** | 5 |
| `Rpbr` | `K+R vs K+3` | 8,035,142 | 8,038 | 17,132 | 0 | 0 | 0 | **8,009,972** | **16,019,944** | 12 |
| `Rpbq` | `K+R vs K+3` | 4,571,844 | 4,074 | 10,154 | 0 | 0 | 0 | **4,557,616** | **9,115,232** | 8 |
| `Rprr` | `K+R vs K+3` | 3,132,382 | 0 | 6,148 | 0 | 0 | 0 | **3,126,234** | **6,252,468** | 13 |
| `Rprq` | `K+R vs K+3` | 3,679,358 | 0 | 7,570 | 0 | 0 | 0 | **3,671,788** | **7,343,576** | 10 |
| `Rpqq` | `K+R vs K+3` | 1,058,846 | 0 | 2,342 | 0 | 0 | 0 | **1,056,504** | **2,113,008** | 3 |
| `Rnnn` | `K+R vs K+3` | 2,783,560 | 0 | 302 | 0 | 0 | 0 | **2,783,258** | **5,566,516** | 3 |
| `Rnnb` | `K+R vs K+3` | 6,295,696 | 0 | 910 | 0 | 0 | 0 | **6,294,786** | **12,589,572** | 3 |
| `Rnnr` | `K+R vs K+3` | 5,037,464 | 0 | 954 | 0 | 0 | 0 | **5,036,510** | **10,073,020** | 8 |
| `Rnnq` | `K+R vs K+3` | 2,902,448 | 0 | 540 | 0 | 0 | 0 | **2,901,908** | **5,803,816** | 3 |
| `Rnbb` | `K+R vs K+3` | 4,721,120 | 0 | 524 | 0 | 0 | 0 | **4,720,596** | **9,441,192** | 4 |
| `Rnbr` | `K+R vs K+3` | 7,952,952 | 0 | 1,146 | 0 | 0 | 0 | **7,951,806** | **15,903,612** | 7 |
| `Rnbq` | `K+R vs K+3` | 4,531,632 | 0 | 624 | 0 | 0 | 0 | **4,531,008** | **9,062,016** | 5 |
| `Rnrr` | `K+R vs K+3` | 3,034,528 | 0 | 594 | 0 | 0 | 0 | **3,033,934** | **6,067,868** | 14 |
| `Rnrq` | `K+R vs K+3` | 3,582,280 | 0 | 702 | 0 | 0 | 0 | **3,581,578** | **7,163,156** | 11 |
| `Rnqq` | `K+R vs K+3` | 1,031,640 | 0 | 168 | 0 | 0 | 0 | **1,031,472** | **2,062,944** | 4 |
| `Rbbb` | `K+R vs K+3` | 1,163,224 | 0 | 0 | 0 | 0 | 0 | **1,163,224** | **2,326,448** | 3 |
| `Rbbr` | `K+R vs K+3` | 3,093,416 | 0 | 8 | 0 | 0 | 0 | **3,093,408** | **6,186,816** | 3 |
| `Rbbq` | `K+R vs K+3` | 1,729,288 | 0 | 0 | 0 | 0 | 0 | **1,729,288** | **3,458,576** | 3 |
| `Rbrr` | `K+R vs K+3` | 2,474,920 | 0 | 0 | 0 | 0 | 0 | **2,474,920** | **4,949,840** | 8 |
| `Rbrq` | `K+R vs K+3` | 2,877,752 | 0 | 0 | 0 | 0 | 0 | **2,877,752** | **5,755,504** | 13 |
| `Rbqq` | `K+R vs K+3` | 807,976 | 0 | 0 | 0 | 0 | 0 | **807,976** | **1,615,952** | 3 |
| `Rrrr` | `K+R vs K+3` | 590,840 | 0 | 0 | 0 | 0 | 0 | **590,840** | **1,181,680** | 3 |
| `Rrrq` | `K+R vs K+3` | 1,065,432 | 0 | 0 | 0 | 0 | 0 | **1,065,432** | **2,130,864** | 8 |
| `Rrqq` | `K+R vs K+3` | 621,368 | 0 | 0 | 0 | 0 | 0 | **621,368** | **1,242,736** | 3 |
| `Rqqq` | `K+R vs K+3` | 115,320 | 0 | 0 | 0 | 0 | 0 | **115,320** | **230,640** | 3 |
| `Qppp` | `K+Q vs K+3` | 5,285,846 | 1,340 | 5,286 | 0 | 0 | 0 | **5,279,220** | **10,558,440** | 30 |
| `Qppn` | `K+Q vs K+3` | 16,243,912 | 0 | 12,722 | 0 | 0 | 0 | **16,231,190** | **32,462,380** | 3 |
| `Qppb` | `K+Q vs K+3` | 13,884,860 | 27,940 | 9,934 | 0 | 0 | 0 | **13,846,986** | **27,693,972** | 15 |
| `Qppr` | `K+Q vs K+3` | 12,106,340 | 0 | 8,490 | 0 | 0 | 0 | **12,097,850** | **24,195,700** | 5 |
| `Qppq` | `K+Q vs K+3` | 7,579,834 | 0 | 6,070 | 0 | 0 | 0 | **7,573,764** | **15,147,528** | 5 |
| `Qpnn` | `K+Q vs K+3` | 16,686,028 | 0 | 9,304 | 0 | 0 | 0 | **16,676,724** | **33,353,448** | 3 |
| `Qpnb` | `K+Q vs K+3` | 28,635,070 | 26,984 | 13,924 | 0 | 0 | 0 | **28,594,162** | **57,188,324** | 3 |
| `Qpnr` | `K+Q vs K+3` | 24,701,670 | 0 | 10,890 | 0 | 0 | 0 | **24,690,780** | **49,381,560** | 13 |
| `Qpnq` | `K+Q vs K+3` | 15,604,148 | 0 | 7,970 | 0 | 0 | 0 | **15,596,178** | **31,192,356** | 3 |
| `Qpbb` | `K+Q vs K+3` | 12,351,066 | 22,336 | 5,156 | 0 | 0 | 0 | **12,323,574** | **24,647,148** | 3 |
| `Qpbr` | `K+Q vs K+3` | 21,893,350 | 18,848 | 8,168 | 0 | 0 | 0 | **21,866,334** | **43,732,668** | 8 |
| `Qpbq` | `K+Q vs K+3` | 13,754,220 | 11,092 | 5,686 | 0 | 0 | 0 | **13,737,442** | **27,474,884** | 3 |
| `Qprr` | `K+Q vs K+3` | 9,193,228 | 0 | 3,146 | 0 | 0 | 0 | **9,190,082** | **18,380,164** | 8 |
| `Qprq` | `K+Q vs K+3` | 11,720,416 | 0 | 4,446 | 0 | 0 | 0 | **11,715,970** | **23,431,940** | 13 |
| `Qpqq` | `K+Q vs K+3` | 3,719,140 | 0 | 1,512 | 0 | 0 | 0 | **3,717,628** | **7,435,256** | 3 |
| `Qnnn` | `K+Q vs K+3` | 5,735,916 | 0 | 1,822 | 0 | 0 | 0 | **5,734,094** | **11,468,188** | 8 |
| `Qnnb` | `K+Q vs K+3` | 14,822,136 | 0 | 3,500 | 0 | 0 | 0 | **14,818,636** | **29,637,272** | 3 |
| `Qnnr` | `K+Q vs K+3` | 12,615,516 | 0 | 1,810 | 0 | 0 | 0 | **12,613,706** | **25,227,412** | 3 |
| `Qnnq` | `K+Q vs K+3` | 8,042,752 | 0 | 1,482 | 0 | 0 | 0 | **8,041,270** | **16,082,540** | 3 |
| `Qnbb` | `K+Q vs K+3` | 12,837,488 | 0 | 2,150 | 0 | 0 | 0 | **12,835,338** | **25,670,676** | 3 |
| `Qnbr` | `K+Q vs K+3` | 22,519,104 | 0 | 1,668 | 0 | 0 | 0 | **22,517,436** | **45,034,872** | 3 |
| `Qnbq` | `K+Q vs K+3` | 14,268,672 | 0 | 1,300 | 0 | 0 | 0 | **14,267,372** | **28,534,744** | 3 |
| `Qnrr` | `K+Q vs K+3` | 9,327,376 | 0 | 24 | 0 | 0 | 0 | **9,327,352** | **18,654,704** | 13 |
| `Qnrq` | `K+Q vs K+3` | 11,985,432 | 0 | 12 | 0 | 0 | 0 | **11,985,420** | **23,970,840** | 13 |
| `Qnqq` | `K+Q vs K+3` | 3,829,332 | 0 | 0 | 0 | 0 | 0 | **3,829,332** | **7,658,664** | 3 |
| `Qbbb` | `K+Q vs K+3` | 3,699,556 | 0 | 502 | 0 | 0 | 0 | **3,699,054** | **7,398,108** | 3 |
| `Qbbr` | `K+Q vs K+3` | 9,987,544 | 0 | 524 | 0 | 0 | 0 | **9,987,020** | **19,974,040** | 3 |
| `Qbbq` | `K+Q vs K+3` | 6,258,988 | 0 | 392 | 0 | 0 | 0 | **6,258,596** | **12,517,192** | 3 |
| `Qbrr` | `K+Q vs K+3` | 8,517,556 | 0 | 12 | 0 | 0 | 0 | **8,517,544** | **17,035,088** | 8 |
| `Qbrq` | `K+Q vs K+3` | 10,837,368 | 0 | 0 | 0 | 0 | 0 | **10,837,368** | **21,674,736** | 3 |
| `Qbqq` | `K+Q vs K+3` | 3,411,812 | 0 | 0 | 0 | 0 | 0 | **3,411,812** | **6,823,624** | 8 |
| `Qrrr` | `K+Q vs K+3` | 2,259,280 | 0 | 0 | 0 | 0 | 0 | **2,259,280** | **4,518,560** | 3 |
| `Qrrq` | `K+Q vs K+3` | 4,362,884 | 0 | 0 | 0 | 0 | 0 | **4,362,884** | **8,725,768** | 3 |
| `Qrqq` | `K+Q vs K+3` | 2,783,228 | 0 | 0 | 0 | 0 | 0 | **2,783,228** | **5,566,456** | 3 |
| `Qqqq` | `K+Q vs K+3` | 582,308 | 0 | 0 | 0 | 0 | 0 | **582,308** | **1,164,616** | 3 |
| `NNNB` | `K+NNNB vs K+0` | 3,709,864 | 0 | 209,012 | 0 | 8 | 0 | **3,500,844** | **7,001,688** | 29 |
| `NNBB` | `K+NNBB vs K+0` | 11,179,188 | 0 | 764,864 | 0 | 36 | 0 | **10,414,288** | **20,828,576** | 24 |
| `NBBB` | `K+NBBB vs K+0` | 16,908,720 | 0 | 1,504,626 | 4 | 52 | 0 | **15,404,038** | **30,808,076** | 84 |
| `BBBB` | `K+BBBB vs K+0` | 9,823,288 | 0 | 1,465,694 | 0 | 12 | 0 | **8,357,582** | **16,715,164** | 119 |
| `NNBp` | `K+NNB vs K+1` | 2,875,666 | 0 | 83,944 | 2 | 114 | 0 | **2,791,606** | **5,583,212** | 35 |
| `NNBn` | `K+NNB vs K+1` | 2,830,640 | 0 | 83,312 | 0 | 0 | 0 | **2,747,328** | **5,494,656** | 3 |
| `NNBb` | `K+NNB vs K+1` | 3,107,328 | 0 | 102,000 | 4 | 2 | 0 | **3,005,322** | **6,010,644** | 3 |
| `NNBr` | `K+NNB vs K+1` | 1,996,984 | 0 | 75,208 | 0 | 2 | 0 | **1,921,774** | **3,843,548** | 3 |
| `NNBq` | `K+NNB vs K+1` | 1,309,352 | 0 | 66,086 | 0 | 0 | 0 | **1,243,266** | **2,486,532** | 3 |
| `NBBp` | `K+NBB vs K+1` | 7,981,852 | 0 | 301,386 | 84 | 230 | 0 | **7,680,152** | **15,360,304** | 59 |
| `NBBn` | `K+NBB vs K+1` | 7,553,888 | 0 | 304,166 | 0 | 0 | 0 | **7,249,722** | **14,499,444** | 19 |
| `NBBb` | `K+NBB vs K+1` | 8,326,208 | 0 | 335,188 | 16 | 14 | 0 | **7,990,990** | **15,981,980** | 19 |
| `NBBr` | `K+NBB vs K+1` | 4,341,608 | 0 | 206,558 | 0 | 2 | 0 | **4,135,048** | **8,270,096** | 13 |
| `NBBq` | `K+NBB vs K+1` | 2,829,392 | 0 | 171,972 | 0 | 0 | 0 | **2,657,420** | **5,314,840** | 3 |
| `BBBp` | `K+BBB vs K+1` | 7,268,362 | 0 | 366,596 | 154 | 102 | 0 | **6,901,510** | **13,803,020** | 98 |
| `BBBn` | `K+BBB vs K+1` | 7,062,204 | 0 | 372,538 | 0 | 0 | 0 | **6,689,666** | **13,379,332** | 23 |
| `BBBb` | `K+BBB vs K+1` | 7,252,096 | 0 | 383,692 | 12 | 2 | 0 | **6,868,390** | **13,736,780** | 18 |
| `BBBr` | `K+BBB vs K+1` | 3,624,556 | 0 | 220,936 | 0 | 0 | 0 | **3,403,620** | **6,807,240** | 3 |
| `BBBq` | `K+BBB vs K+1` | 2,338,528 | 0 | 179,456 | 0 | 0 | 0 | **2,159,072** | **4,318,144** | 3 |
| `NBpp` | `K+NB vs K+2` | 714,316 | 0 | 11,886 | 2 | 14 | 0 | **702,414** | **1,404,828** | 33 |
| `NBpn` | `K+NB vs K+2` | 1,258,042 | 0 | 17,104 | 0 | 0 | 0 | **1,240,938** | **2,481,876** | 3 |
| `NBpb` | `K+NB vs K+2` | 1,681,422 | 1,038 | 34,216 | 112 | 0 | 0 | **1,646,056** | **3,292,112** | 16 |
| `NBpr` | `K+NB vs K+2` | 842,906 | 0 | 8,668 | 0 | 2 | 0 | **834,236** | **1,668,472** | 3 |
| `NBpq` | `K+NB vs K+2` | 537,396 | 0 | 7,370 | 0 | 0 | 0 | **530,026** | **1,060,052** | 3 |
| `NBnn` | `K+NB vs K+2` | 553,392 | 0 | 5,598 | 0 | 0 | 0 | **547,794** | **1,095,588** | 3 |
| `NBnb` | `K+NB vs K+2` | 1,462,576 | 0 | 26,180 | 0 | 0 | 0 | **1,436,396** | **2,872,792** | 13 |
| `NBnr` | `K+NB vs K+2` | 810,176 | 0 | 8,790 | 0 | 0 | 0 | **801,386** | **1,602,772** | 3 |
| `NBnq` | `K+NB vs K+2` | 513,200 | 0 | 7,380 | 0 | 0 | 0 | **505,820** | **1,011,640** | 3 |
| `NBbb` | `K+NB vs K+2` | 928,236 | 0 | 21,832 | 0 | 0 | 0 | **906,404** | **1,812,808** | 8 |
| `NBbr` | `K+NB vs K+2` | 951,392 | 0 | 13,462 | 0 | 0 | 0 | **937,930** | **1,875,860** | 3 |
| `NBbq` | `K+NB vs K+2` | 596,208 | 0 | 11,600 | 0 | 0 | 0 | **584,608** | **1,169,216** | 3 |
| `NBrr` | `K+NB vs K+2` | 297,432 | 0 | 5,100 | 0 | 0 | 0 | **292,332** | **584,664** | 3 |
| `NBrq` | `K+NB vs K+2` | 382,568 | 0 | 8,942 | 0 | 0 | 0 | **373,626** | **747,252** | 8 |
| `NBqq` | `K+NB vs K+2` | 118,248 | 0 | 3,982 | 0 | 0 | 0 | **114,266** | **228,532** | 3 |
| `BBpp` | `K+BB vs K+2` | 1,595,320 | 0 | 42,838 | 72 | 12 | 0 | **1,552,398** | **3,104,796** | 38 |
| `BBpn` | `K+BB vs K+2` | 2,927,448 | 0 | 74,044 | 56 | 0 | 0 | **2,853,348** | **5,706,696** | 18 |
| `BBpb` | `K+BB vs K+2` | 3,465,318 | 2,602 | 97,794 | 156 | 0 | 0 | **3,364,766** | **6,729,532** | 57 |
| `BBpr` | `K+BB vs K+2` | 1,562,012 | 0 | 21,624 | 2 | 0 | 0 | **1,540,386** | **3,080,772** | 8 |
| `BBpq` | `K+BB vs K+2` | 1,002,226 | 0 | 17,432 | 0 | 0 | 0 | **984,794** | **1,969,588** | 3 |
| `BBnn` | `K+BB vs K+2` | 1,318,868 | 0 | 33,174 | 0 | 0 | 0 | **1,285,694** | **2,571,388** | 3 |
| `BBnb` | `K+BB vs K+2` | 3,194,496 | 0 | 87,950 | 0 | 0 | 0 | **3,106,546** | **6,213,092** | 23 |
| `BBnr` | `K+BB vs K+2` | 1,501,336 | 0 | 26,632 | 0 | 0 | 0 | **1,474,704** | **2,949,408** | 3 |
| `BBnq` | `K+BB vs K+2` | 978,856 | 0 | 21,376 | 0 | 0 | 0 | **957,480** | **1,914,960** | 3 |
| `BBbb` | `K+BB vs K+2` | 1,789,200 | 0 | 51,926 | 2 | 0 | 0 | **1,737,272** | **3,474,544** | 22 |
| `BBbr` | `K+BB vs K+2` | 1,680,432 | 0 | 26,268 | 0 | 0 | 0 | **1,654,164** | **3,308,328** | 8 |
| `BBbq` | `K+BB vs K+2` | 1,052,192 | 0 | 21,192 | 0 | 0 | 0 | **1,031,000** | **2,062,000** | 3 |
| `BBrr` | `K+BB vs K+2` | 434,944 | 0 | 8,752 | 0 | 0 | 0 | **426,192** | **852,384** | 8 |
| `BBrq` | `K+BB vs K+2` | 571,280 | 0 | 14,960 | 0 | 0 | 0 | **556,320** | **1,112,640** | 3 |
| `BBqq` | `K+BB vs K+2` | 180,592 | 0 | 6,288 | 0 | 0 | 0 | **174,304** | **348,608** | 3 |

### 4.2 Remaining 36 Bishop-with-White-Pawn Inventories (Depth-6 Upper Bounds Only — Separate from Exact Lower Bound)

| Inventory | Family | Geometric | Static Excl. | Fail 1 | Fail 2 | Fail 3 | Fail 4 | Fail 5 | Fail 6 | Depth-6 UB / Winner |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `PBpp` | `K+PB vs K+2` | 345,800 | 8 | 10,658 | 28 | 0 | 8 | 0 | 0 | 335,098 |
| `PBpn` | `K+PB vs K+2` | 597,642 | 8 | 18,878 | 2 | 0 | 0 | 0 | 0 | 578,754 |
| `PBpb` | `K+PB vs K+2` | 861,940 | 482 | 28,234 | 88 | 0 | 0 | 0 | 0 | 833,136 |
| `PBpr` | `K+PB vs K+2` | 371,388 | 2 | 10,370 | 0 | 0 | 0 | 0 | 0 | 361,016 |
| `PBpq` | `K+PB vs K+2` | 257,858 | 2 | 8,378 | 0 | 0 | 0 | 0 | 0 | 249,478 |
| `PBnn` | `K+PB vs K+2` | 258,860 | 2 | 8,316 | 0 | 0 | 0 | 0 | 0 | 250,542 |
| `PBnb` | `K+PB vs K+2` | 731,816 | 8 | 23,662 | 4 | 0 | 0 | 0 | 0 | 708,142 |
| `PBnr` | `K+PB vs K+2` | 344,394 | 0 | 10,508 | 0 | 0 | 0 | 0 | 0 | 333,886 |
| `PBnq` | `K+PB vs K+2` | 243,300 | 0 | 8,580 | 0 | 0 | 0 | 0 | 0 | 234,720 |
| `PBbb` | `K+PB vs K+2` | 497,474 | 6 | 17,096 | 2 | 0 | 0 | 0 | 0 | 480,370 |
| `PBbr` | `K+PB vs K+2` | 447,280 | 2 | 12,188 | 0 | 0 | 0 | 0 | 0 | 435,090 |
| `PBbq` | `K+PB vs K+2` | 304,244 | 2 | 9,844 | 0 | 0 | 0 | 0 | 0 | 294,398 |
| `PBrr` | `K+PB vs K+2` | 114,726 | 0 | 4,144 | 0 | 0 | 0 | 0 | 0 | 110,582 |
| `PBrq` | `K+PB vs K+2` | 163,282 | 0 | 6,854 | 0 | 0 | 0 | 0 | 0 | 156,428 |
| `PBqq` | `K+PB vs K+2` | 56,414 | 0 | 2,780 | 0 | 0 | 0 | 0 | 0 | 53,634 |
| `PPBp` | `K+PPB vs K+1` | 689,098 | 18 | 23,606 | 212 | 42 | 72 | 0 | 0 | 665,148 |
| `PPBn` | `K+PPB vs K+1` | 647,496 | 14 | 23,344 | 2 | 0 | 0 | 0 | 0 | 624,136 |
| `PPBb` | `K+PPB vs K+1` | 784,322 | 26 | 27,994 | 10 | 16 | 0 | 0 | 0 | 756,276 |
| `PPBr` | `K+PPB vs K+1` | 430,872 | 2 | 14,830 | 0 | 0 | 0 | 0 | 0 | 416,040 |
| `PPBq` | `K+PPB vs K+1` | 304,346 | 2 | 12,212 | 0 | 0 | 0 | 0 | 0 | 292,132 |
| `PNBp` | `K+PNB vs K+1` | 2,399,978 | 324 | 74,472 | 216 | 210 | 60 | 0 | 0 | 2,324,696 |
| `PNBn` | `K+PNB vs K+1` | 2,225,890 | 346 | 70,146 | 4 | 0 | 0 | 0 | 0 | 2,155,394 |
| `PNBb` | `K+PNB vs K+1` | 2,679,768 | 336 | 89,100 | 20 | 12 | 0 | 0 | 0 | 2,590,300 |
| `PNBr` | `K+PNB vs K+1` | 1,523,106 | 246 | 50,984 | 0 | 4 | 0 | 0 | 0 | 1,471,872 |
| `PNBq` | `K+PNB vs K+1` | 1,019,548 | 170 | 42,200 | 0 | 0 | 0 | 0 | 0 | 977,178 |
| `PBBp` | `K+PBB vs K+1` | 4,415,440 | 1,138 | 158,734 | 416 | 98 | 102 | 0 | 0 | 4,254,952 |
| `PBBn` | `K+PBB vs K+1` | 4,121,168 | 1,258 | 155,636 | 18 | 0 | 0 | 0 | 0 | 3,964,256 |
| `PBBb` | `K+PBB vs K+1` | 4,680,706 | 1,294 | 176,256 | 30 | 14 | 0 | 0 | 0 | 4,503,112 |
| `PBBr` | `K+PBB vs K+1` | 2,320,486 | 922 | 78,016 | 0 | 0 | 0 | 0 | 0 | 2,241,548 |
| `PBBq` | `K+PBB vs K+1` | 1,526,090 | 662 | 64,222 | 0 | 0 | 0 | 0 | 0 | 1,461,206 |
| `PPPB` | `K+PPPB vs K+0` | 419,590 | 84 | 15,894 | 14 | 436 | 2 | 2 | 0 | 403,158 |
| `PPNB` | `K+PPNB vs K+0` | 1,999,772 | 432 | 80,578 | 130 | 1,472 | 2 | 2 | 0 | 1,917,156 |
| `PPBB` | `K+PPBB vs K+0` | 3,136,386 | 1,546 | 139,212 | 172 | 324 | 20 | 14 | 0 | 2,995,098 |
| `PNNB` | `K+PNNB vs K+0` | 4,186,258 | 738 | 185,386 | 246 | 1,176 | 0 | 0 | 0 | 3,998,712 |
| `PNBB` | `K+PNBB vs K+0` | 10,777,600 | 3,034 | 546,004 | 240 | 952 | 2 | 8 | 0 | 10,227,360 |
| `PBBB` | `K+PBBB vs K+0` | 9,273,808 | 4,496 | 581,520 | 258 | 158 | 18 | 22 | 0 | 8,687,336 |

---

## 5. Artifact Manifest & Reproducibility

All code, binaries, verified prefix books, CSV tables, witness archives, and independent verifiers are preserved under `/Users/computer/checkmate-work/tracks/t16_six_piece/` (zero modifications to `/Users/computer/checkmate-research` or `/Users/computer/checkmate-work/extracted/`):

- **Master Data & Witness Deliverables:**
  - `six_piece_exact_census.csv` — Complete 190-row census table (`154` `EXACT_PROVED` + `36` `UPPER_BOUND_DEPTH6`).
  - `witnesses_sample.pgn` — 169 FIDE-legal PGN games from the standard initial array covering 100% of all 150 non-zero proved exact inventories (plus boundary classes).
  - `kr_deadlocks_2.tsv`, `p1_fail2_fens.tsv`, `bishop_fail5_fens.tsv` — Complete FEN lists of the 2 infinite-depth `Rppp` deadlocks, 18 Priority-1 depth-2 exclusions, and 48 6-piece depth-5 exclusions.
- **C++20 + OpenMP Engines (all compiled with assertions enabled):**
  - `engine.h`, `audit6.h` — 6-piece bitboard + retrograde engine and independent file-major forward coordinate move auditor.
  - `calibrate.cpp`, `scan_p1.cpp`, `scan_bishop_depth6.cpp` — Calibration suite, Priority-1 scanner, and 120-inventory depth-6 Bishop-minor scanner.
  - `indep_enum6.cpp`, `indep_enum6_gen.cpp` — Completely independent coordinate ray-tracing enumerators (`0` mismatches across all 154 inventories / `675,982,626` geometric mates).
  - `sweep6.cpp`, `finish6.cpp` — Two-stage 14-thread constructive reachability provers (`>2.406B` coordinate-audited forward edges).
- **Python (`chess==2.0.0`, run without `-O`) Prefix Builders & External Verifiers:**
  - `gen_prefixes.py`, `build_p1_prefixes_v2.py`, `build_krq_extra.py`, `build_kr_last439.py`, `build_krq_closure.py`, `build_krq_closure2.py`, `build_p2_bishop_prefixes.py`, `build_p2_promo_prefixes.py`, `build_p2_extra_victims.py`, `build_p2_cornerB.py`.
  - `run_last8_KB.py`, `prove_final37.py`, `prove_final54_P2.py` — Explicit full-game FIDE constructors (`W+B` verified) for all 99 boundary checkmates.
  - `verify_deadlocks2.py`, `verify_p1_fail2.py`, `verify_fail5.py`, `verify_all_witnesses.py` — Independent external verification suites (`3,424` replayed W+B FIDE games, `0` failures).

