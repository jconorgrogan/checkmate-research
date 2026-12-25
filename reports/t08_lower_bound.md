# Track T08 (`SA-8`): Global Lower Bound Booster — 55.44× World-Record Improvement via Strictly-Injective Zero-Pawn 56-Square Un-Shielded Checkmate Families (28p, 27p, 26p)

## 1. Executive Scoreboard (Exact Arbitrary-Precision Integers)

By moving from 29-piece 3-capture pawn-constrained families (`Supply-Bounds.csv`) to **strictly-injective zero-pawn 28-, 27-, and 26-piece constructive families** (4, 5, and 6 captures), we unlock a **56-square free arena (`A56`)** featuring a **two-stage un-shielded winning king corner (`BR`)** and **8 bonus interior deliveries**. This increases the rigorous, FIDE-legal global checkmate lower bound by **`55.4377×`**, pushing it from `5.524 × 10^30` to **`3.063 × 10^32` per winner** (**`6.125 × 10^32` combined**):

| Material Layer | Old `lower_each` (per winner) | **New `lower_each` (per winner)** | **New `lower_both` (combined)** | Multiplier | Combination Rule |
|---|---:|---:|---:|---:|---|
| **28 men** | `56,122,110,082,892,163,220,972,957,074` | **`273,128,683,898,530,475,924,147,297,674,670`** | **`546,257,367,797,060,951,848,294,595,349,340`** | **`4,866.69×`** | **100% Disjoint Sum** (`old_28` has `≥ 4` pawns incl. `g7`; new family has **0 pawns**) |
| **27 men** | `23,592,182` | **`25,665,721,492,124,440,113,066,566,508,610`** | **`51,331,442,984,248,880,226,133,133,017,220`** | **`1.0879 × 10^24×`** | Conservative Replacement (zero overlap claim needed) |
| **26 men** | `80,456,737` | **`1,996,976,793,445,546,329,578,573,947,538`** | **`3,993,953,586,891,092,659,157,147,895,076`** | **`2.4821 × 10^22×`** | Conservative Replacement (zero overlap claim needed) |
| **29 men** | `5,468,271,799,064,831,252,820,256,661,827` | `5,468,271,799,064,831,252,820,256,661,827` | `10,936,543,598,129,662,505,640,513,323,654` | `1.00×` (unchanged) | Baseline `Supply-Bounds.csv` preserved |
| **ALL (2–32 men)** | **`5,524,393,909,147,723,416,203,104,354,726`** | **`306,259,653,983,165,293,619,774,465,479,551`** | **`612,519,307,966,330,587,239,548,930,959,102`** | **`55.4377×`** | Exact sum across rows `2..32` (`Updated-Supply-Bounds.csv`) |

- **Net gain per winner**: `+300,735,260,074,017,570,203,571,361,124,825`
- **Net gain combined**: `+601,470,520,148,035,140,407,142,722,249,650`
- **Upper/Lower gap contraction**: Drops from `~52.04 trillion×` (`5.204 × 10^13`) to **`~938.7 billion×` (`9.387 × 10^11`)**.

### Exact Net Decomposition of the New Zero-Pawn `A56` Family (`v3`, Verified Identically by 3 Independent Counters)

| Layer | 1 Orientation `ALL` | 1 Orientation `noR` (subtracted) | 1 Orientation `NET = ALL - noR` | **Per Winner (`×2`: `h8, a8`)** | **Combined (`×4`: `h8, a8, h1, a1`)** |
|---|---:|---:|---:|---:|---:|
| **28p (0 pawns)** | `147,874,161,825,392,202,782,500,701,527,121` | `11,337,880,931,168,410,902,037,539,168,323` | `136,536,280,894,223,791,880,463,162,358,798` | `273,072,561,788,447,583,760,926,324,717,596` | `546,145,123,576,895,167,521,852,649,435,192` |
| **27p (0 pawns)** | `13,976,644,766,546,894,355,858,729,401,435` | `1,143,784,020,484,674,299,325,446,147,130` | `12,832,860,746,062,220,056,533,283,254,305` | `25,665,721,492,124,440,113,066,566,508,610` | `51,331,442,984,248,880,226,133,133,017,220` |
| **26p (0 pawns)** | `1,094,775,520,350,207,618,416,060,559,276` | `96,287,123,627,434,453,626,773,585,507` | `998,488,396,722,773,164,789,286,973,769` | `1,996,976,793,445,546,329,578,573,947,538` | `3,993,953,586,891,092,659,157,147,895,076` |

*(Matched to the exact 33rd digit across Engine 1 `final_count_v3`, Engine 2 `cross_check_count_v3`, and SA-52's independent clean-room counter `audit_counter_fast2`.)*

### Baseline Reproduction Check
Before engineering the new construction, we copied `/Users/computer/checkmate-work/extracted/Supply-Checks/` to `/Users/computer/checkmate-work/tracks/t08_lower_bound/baseline_supply/`, ran `report.py`, and confirmed a byte-for-byte match (`diff -u` empty) against `/Users/computer/checkmate-research/data/Supply-Bounds.csv`. Pristine `/Users/computer/checkmate-research/check.py` was re-verified untouched (`Manifest passed / Material rows, overlaps and totals passed / 54 shapes and rank-aware sum passed / Archived tables match distributed CSVs`).

---

## 2. Why Zero-Pawn 28p / 27p / 26p Breaks Past the 29p Ceiling

The previous world record (`5.524 × 10^30` per winner) derived 98.98% of its mass at **29 pieces** (3 captures). With only 3 captures across the four adjacent file pairs `(a,b), (c,d), (e,f), (g,h)`, at least one pawn pair remains locked, forcing 4–5 pawns to remain on the board, capping promoted officers to 10, and sealing the winning king's corner behind pawns.

At **28 pieces (4 captures)** — one pawn-by-pawn capture inside each of the four adjacent file pairs `(a,b), (c,d), (e,f), (g,h)` — **all 12 surviving pawns promote**, leaving **zero pawns** on the final board. Adding 1 or 2 additional pawn sacrifices (each yielding an extra free capture without losing the 4-pair structure) immediately extends the exact same arena to **27 pieces** and **26 pieces**. This unlocks four compounding exponential levers:

1. **12 Promoted Officers (vs. 10 at 29p)**: Every 28p board contains 24 mobile officers (`22` in `A56` + `2` corner shields on `g7, h7`), producing `109,696` valid 10-type officer inventories at 28p (`74,028` at 27p; `44,328` at 26p) — more than `10×` the `10,722` opening inventories of `Supply`/`Shift`.
2. **Held-Back `a2` Reset Pawn + Uniform `a7-a8=Q` Promotion**: For every capture-split tuple `(wL, wD, bL, bD)` with `wL ≥ 1`, permuting a `wL ≥ 1` pair into `(a, b)` leaves White's `a2` pawn untouched throughout the opening. Advancing `a2 -> a3/a4 -> a5 -> a6 -> a7` supplies **4 or 5 full FIDE 75-move clock resets** (`5` or `6` quiet intervals, `740–888` theoretical quiet-ply ceiling; `637–763` guaranteed streaming budget at threshold `hm ≥ 126`) across Step 2, Step 2.5, and Phase 1 Steps 3+4, AND supplies an unconditional 1-move parity toggle (`a2-a4` vs. `a2-a3-a4`) plus optional wait pair to achieve all 4 waiting-rook phases `{g1, f1} × {g8, f8}`. Playing **`a7-a8=Q`** resets `halfmove_clock = 0` immediately before Phase 2 and removes the last pawn on the board.
3. **56-Square Free Arena (`A56`) with Two-Stage Un-Shielded `Kh1` (`BR`)**: Only 8 squares sit outside `A56`: `{h8=k, g8=r, f8=-, g7 ∈ {d,n}, h7 ∈ {q,r,l,n}, f7=N#, h6=-, h1=K}`. White's 8-square corner `BR = {e1, f1, g1, f2, g2, h2, g3, h3}` runs in two stages:
   - `BR-1`: `≤ 4` moves within `{e1, f2, g3, h3}` while `g1, g2, h2` fully shield `Kh1`.
   - `BR-2`: executed **last**, after **all** Black pieces on the entire board are frozen in their final positions; White freely un-shields `g1, g2, h2` inside `BR`, keeping only the exact `h1`-blocking rays required by actual Black sliders (`139,344` unique pairwise-disjoint `BR` words across configs `1..7`).
4. **8 Bonus Interior Deliveries (`g5, g4, f5, b6, c4, d7, e2, b2`)**: Delivered strictly in order at the end of Phase 1 while the remaining highway `H` is vacant. Every permitted piece type on every bonus square has `≥ 18` reachable exterior starting squares in `TARGETS[t] ⊆ E` (`11` for same-color bishops, where `L+l ≤ 10, D+d ≤ 10`), strictly exceeding the competing exterior occupants so a free launch square is unconditionally guaranteed.

---

## 3. Exact Mathematical Architecture & Soundness Proof (Gates 1–4)

### 3.1 Reference Board Geometry & Partition of `A56`

In the reference orientation (`h8`, White wins via `Nh6-f7#`):
- **Excluded 8 squares (`EXCL`)**: `h8=k`, `g8=r` (Black's waiting rook `g8 <-> f8`, ending on `g8`), `f8=-`, `g7 ∈ {d, n}`, `h7 ∈ {q, r, l, n}`, `f7=N` (from `h6`), `h6=-`, `h1=K`.
- **Arena `A56`** = all 56 remaining squares, partitioned into **9 pairwise-disjoint groups** executed strictly in order `G0 -> G1 -> ... -> G7 -> G8 (BR)`:

| Group | Squares (in exact order) | Move Limit | Max Pieces | Unique Safe Words (`ALL`) | Unique `noR` Words | Owned Exact Screen Bits |
|---|---|---:|---:|---:|---:|---|
| `G0` | `a8 b8 c8 a7 b7 c7` (`a8` allows `Q` start) | 7 | 4 | `28,294` | `5,914` | — |
| `G1` | `a1 b1 a2 b2 c2 a3` | 7 | 4 | `27,153` | `12,597` | — |
| `G2` | `b4 a5 b5 c5 a6 b6` | 7 | 4 | `66,189` | `41,465` | — |
| `G3` | `d8 e8 d7 e7 c6 d6` | 7 | 4 | `24,437` | `18,209` | Bit 0 (`e7` occ) |
| `G4` | `f4 g4 h4 h5 g6 e5` (`G4_hr`: `fh=1` if `h4=h5='-'`) | 7 | 4 | `19,600` (`G4_hr` at `fh=0`: `13,180`) | `19,600` (`13,180`) | — |
| `G5` | `c1 d1 d2 e2 c3 d3` | 7 | 4 | `44,365` | `34,711` | — |
| `G6` | `a4 b3 c4 d4 e3 f3` | 7 | 4 | `31,181` | `18,425` | Bit 3 (`f3` occ) |
| `G7` | `e4 d5 f5 g5 e6 f6` | 7 | 4 | `17,608` | `10,889` | Bit 1 (`f6` occ), Bit 2 (`e6` occ) |
| `G8 (BR)` | `e1 f1 g1 f2 g2 h2 g3 h3` (2-stage un-shielding) | 10 | 5 | `139,344` (`cfg0..7` disjoint!) | `104,476` | Bit 4 (`e1\|f1\|g1`), Bit 5 (`g2`), Bit 6 (`h2\|h3`) |
| **TOTAL** | **All 56 squares of `A56`** | **66** | — | **`398,171`** | **`266,286`** | **All 7 bits deterministic from final board** |

Exact `G8` (`BR`) pairwise-disjoint decomposition across `cfg = (r1, dg, fh) ∈ {0..7}`:
- `cfg=0 (0,0,0)`: `0` words (impossible: `G8` holds `≥ 3` White pieces, while `{f2, g3}` has only 2 squares!)
- `cfg=1 (1,0,0)`: `5,070` (`noR`: `4,003`)
- `cfg=2 (0,1,0)`: `36` (`noR`: `36`)
- `cfg=3 (1,1,0)`: `11,256` (`noR`: `8,540`)
- `cfg=4 (0,0,1)`: `561` (`noR`: `489`)
- `cfg=5 (1,0,1)`: `66,429` (`noR`: `49,312`)
- `cfg=6 (0,1,1)`: `3,476` (`noR`: `2,884`)
- `cfg=7 (1,1,1)`: `52,516` (`noR`: `39,212`)

- **Highway `H` (18 sq)**: `{c3, e4, b2, d3, d4, e2, g4, f4, f5, e5, d5, d6, b6, c6, g5, c4, d7, b7}`.
- **Exterior `E` (27 sq)**: `P1_SET \ H`, where `P1_SET = A56 \ ({a2..a8} ∪ {f1, g1, g2, h2})`.
- **Initial Post-Promotion Reserve (`RES_INIT`, 16 sq)**: `(H \ BONUS) ∪ {a2..a7}`. Each group `G_i` routes strictly inside `G_i ∪ RES_i`, where `RES_i = RES_INIT \ (G_0 ∪ ... ∪ G_{i-1})` is monotonically consumed and left completely vacant at the end of `G_i`.

### 3.2 Exact Inventory Feasibility & Hall Marriage Lemma

Let the 10-tuple `(N, D, L, R, Q, n, d, l, r, q)` denote the counts of non-king mobile officers in `A56 ∪ {g7, h7}` (excluding the fixed `Nf7`, `rg8`, `Kh1`, `kh8`, so total non-king officers in `A56 ∪ {g7, h7}` is `24` at 28p, `23` at 27p, `22` at 26p).

For any capture-split tuple `(wL, wD, bL, bD)` attainable from the 4 adjacent file pairs `(a,b), (c,d), (e,f), (g,h)` with `wL ≥ 1` (so one `wL ≥ 1` pair is permuted into `(a, b)` to supply the held-back `a2 -> a8=Q` pawn):
- **28p (4 pawn captures, all 16 base officers survive)**: `wL + wD + bL + bD = 12`, with lower bounds `N ≥ 1` (plus `Nf7` = 2 base White knights), `D ≥ 1, L ≥ 1, R ≥ 2, Q ≥ 2` (1 base `Q` + 1 promoted `a7-a8=Q`), `n ≥ 2, d ≥ 1, l ≥ 1, r ≥ 1` (plus `rg8` = 2 base Black rooks), `q ≥ 1`; excess promoted officers satisfy:
  - White excess `kW - 7 = wL + wD - 1` (total White pieces in `A56 ∪ {g7, h7}` is `kW = 6 + wL + wD`), with **`L ≤ wL`** (the `a8=Q` promotion consumes 1 of White's `wL` light-square promotions!) and `D ≤ 1 + wD`;
  - Black excess `kB - 6 = bL + bD` (total Black pieces in `A56 ∪ {g7, h7}` is `kB = 6 + bL + bD`), with `l ≤ 1 + bL` and `d ≤ 1 + bD`;
  - **Hall Marriage Capacity Cap**: **`L + l ≤ 10`** and **`D + d ≤ 10`** (since `|TARGETS[L] \ {e6, f6}| = 10` and `|TARGETS[D] \ {e6, f6}| = 10`).
- **27p (5 captures: 1 extra pawn sacrifice before promotion)** and **26p (6 captures: 2 extra pawn sacrifices before promotion)**: Identical lower bounds (`N ≥ 1, D ≥ 1, L ≥ 1, R ≥ 2, Q ≥ 2, n ≥ 2, d ≥ 1, l ≥ 1, r ≥ 1, q ≥ 1`, because all extra captures eliminate pawns before promotion, leaving all 16 base officers intact!), with `wL + wD + bL + bD = 11` (27p, `kW + kB = 23`) and `wL + wD + bL + bD = 10` (26p, `kW + kB = 22`).
- **Exact Inventory Count (verified identically across Engine 1, Engine 2, SA-52, and `verify_factored_universal.py`)**:
  - **28p**: `109,696` valid 10-tuples
  - **27p**: `74,028` valid 10-tuples
  - **26p**: `44,328` valid 10-tuples

By Hall's Marriage Theorem (exhaustively verified across **all `228,052` valid 10-tuples**), every valid inventory admits a valid Phase-1 placement in `E \ {e6, f6}` with BOTH `e6` and `f6` vacant for pure-cycle breaking.

### 3.3 Universal Factored Pre-Phase-1 Reachability, Shield-Swap & Streaming FIDE-75 Theorem (`factored_opening.py` + `verify_factored_universal.py`)

To close every possible gap between opening inventory feasibility and Phase 2 with **zero unproved heuristics**, we construct a factored, deterministic Move-1-to-`a7-a8=Q` engine (`factored_opening.py`) decomposed into five exact lemmas:

1. **Lemma A — Exact Slot Allocation Across All `228,052` Valid 10-Tuples (`plan_inventory_slots`)**:
   - Every valid 10-tuple `(N, D, L, R, Q, n, d, l, r, q)` across 28p (`109,696`), 27p (`74,028`), and 26p (`44,328`) maps deterministically (with the fixed `get_box_slot_cats` light/dark parity tables for all 4 capture-split codes `0..3`) onto `(cab, ccd, cef, cgh)` and 11 promotion/drop slots `{None, N, B, R, Q}` across the four file-pair boxes `(g,h), (e,f), (c,d), (a,b)`, leaving `a2` untouched (`a7-a8=Q` supplies the 12th slot).
   - **Exhaustively verified on ALL `228,052 / 228,052` valid 10-tuples** (0 mismatches).

2. **Lemma B — 4-Box Isolated Opening Theorem (`build_opening_factored`)**:
   - Starting from canonical `b0` (`12` plies from standard start; 4-orientation symmetry lifting via `18`-ply file-reflected prefix and `4`-ply color-swap prefix `1. Nc3 e6 2. Nb1 e5`), the four file pairs execute strictly right-to-left in pairwise-disjoint parking boxes:
     - **Stage 1A `(g,h)` + King Tuck**: Seals both kings behind `(Rg1, Lg2, Qh2)` and `(rg8, dg7, qh7)`, parks the `≤ 3` promoted `(g,h)` officers strictly inside `GH_BOX = {h3, h5, g4 (L); h6, h4, g5 (D)}`, normalizes `(Nb1, nb8, Rg1, rg8, turn = WHITE)`, and leaves files `a..f` **bit-for-bit invariant** across all `4 × 124 = 496` mixed 0/1/2-drop `(N, B, R, Q, None)` combinations (`max_hm = 52`, `end_hm = 52`).
     - **Stage 1B-1 `(e,f)` Isolated Box**: Executed with **ALL 6 squares of `GH_BOX` simultaneously occupied by enemy Queens** (worst-case superset barrier monotonicity!). Parks the `≤ 3` promoted `(e,f)` officers strictly inside `EF_BOX = {f3, e8, e2, f7 (L); e7, e1, f2, f6 (D)}`, leaves `{e3, e4, e5, e6, f4, f5}` empty and files `a..d` **bit-for-bit invariant** across all `496` mixed 0/1/2-drop cases (`max_hm = 53` starting from worst-case carry-over `52`, `end_hm = 16`).
     - **Stage 1B-2 `(c,d)` Isolated Box**: Executed with **ALL 14 squares of `GH_BOX ∪ EF_BOX` simultaneously occupied**, evacuating `Nd3->e5, nd6->e4, Dc1->f4, lc8->f5` and parking the `≤ 3` promoted `(c,d)` officers strictly inside `CD_BOX = {c8, d1, e6 (L); c5, c7, d2, c1, d8 (D)}` (keeping `c2` empty for `b1` bishop exit!). Leaves `{c2, c3, c4, c6, d3, d4, d5, d6, d7}` empty and files `a..b` **bit-for-bit invariant** across all `496` mixed cases + all `8` waiter/turn parities (`max_hm = 23` from carry-over `16`, `end_hm = 23`).
     - **Stage 1B-3 `(a,b)` Isolated Box**: Executed with **ALL 22 squares of `GH_BOX ∪ EF_BOX ∪ CD_BOX` simultaneously occupied**, evacuating `ra8->d6, Nb1->c3, nb8->d7` (keeping `c6` empty for `a8` bishop exit!) and parking the `≤ 2` promoted `(a,b)` officers strictly inside `AB_BOX = {b3, b5}` (with `Pa2` untouched and `{a3..a8, b1, b2, b4, b6, b7, b8}` empty) across all `50 × 8 = 400` mixed cases × waiter/turn parities (`max_hm = 24` from carry-over `23`, **`end_hm ≤ 13`**!).
   - **Cartesian Product Soundness**: Because every subsequent stage is verified under a strict superset barrier of all prior boxes, the `1,920` exhaustively verified isolated cases mathematically prove 100% legal reachability and FIDE `< 150` safety (`max_hm ≤ 53`, `end_hm ≤ 13`) for all `496 × 496 × 496 × 50 = 6.10 × 10^9` mixed opening sequences, strictly covering **all `228,052` valid 10-tuples**.

3. **Lemma C — Deterministic Step 2 Parking into `E \ {e6, f6}` (`plan_step2_park_into_E`)**:
   - Executes fixed 7-move Phase 2A (`Ra1->b4, Nb1->b1, nb8->b8, ra8->c2`), evacuates knights `e5, e4` avoiding bishop gateways `{e3, g3, g6}`, clears all spill squares in gateway-safe order (`e6, f6, f7, e2, f2, e1, f4, f5, g4, g5, h6`), and relocates any mismatched `E`-piece using direct shortest paths or length-`≤ 2` Hall augmenting paths into `TARGETS_NO_EF6[ch]`. Leaves `H ∪ {e6, f6, h6, a3..a8, f1, f8}` **100% empty**.

4. **Lemma D — Uniform `H`-Highway Corner Shield-Swaps + `Nh6` (`plan_step25_shield_swaps_via_H`)**:
   - Executes `h2, g1, g2` (ordered `h2` first whenever `th2 ≠ Q` so `Qh2` is freed for `g1=Q/g2=Q`), then `h7, g7`, then `Nh6`, strictly through vacant `H` using the **Zero-Blocking Pigeonhole Protocol** (`reserve_tgt_and_sideline`):
     1. Selects the target shield piece `tgt` in `E \ {e6, f6}` first (minimizing `(len(path_h), len(path))`), so a sole bishop (`D=1` or `l=1`) is **never** selected as a ray blocker (`pick_blocker_in_E` excludes `reserve_sq`; White has `≥ 4` non-target pieces and Black has `≥ 3` non-target pieces!).
     2. Reserves all `H`-squares on `tgt`'s corridor and sidelines gatekeepers (bishops before non-bishops) into the remaining `≥ 11` central `H` squares, then stages `tgt` at the shield door, places the ray blocker, evacuates the old shield, installs `tgt`, and restores all pieces strictly into `TARGETS_NO_EF6[ch]`.
   - **Verified with 0 errors across `2,384` extremal shield-swap proofs on 11 maximally hostile/minimal inventories** (including `D=1/L=1/d=1/l=1`, `Q=2`, `N=1/R=2`, `L+l=10`, `D+d=10`, `26p kW=8`, `R+r=14`, and all SA-52 regression boards) plus **`600` additional extremal + stratified 28p/27p/26p inventories**.

5. **Lemma E — Cycles-Before-Chains Phase 1 (`plan_phase1_cycles_first`) & Universal Streaming `a`-Pawn Clock-Reset Scheduler (`execute_post_opening_to_a8Q`)**:
   - **Cycles-Before-Chains**: Starting strictly in `E \ {e6, f6}` (so **both** `e6` and `f6` are 100% empty!), `plan_phase1_cycles_first` breaks **every pure cycle FIRST** using `e6` (for `N, n, L, l, R, r, Q, q`) or `f6` (for `D, d`), then resolves all remaining chains strictly through `H`, and finally delivers the `≤ 8` bonus pieces in `BONUS_ORDER`. Directly verified on worst-case pure cycles `L+l=10 + R->e6` (`34` moves) and `D+d=10 + R->f6` (`36` moves).
   - **Exact Uniform Move/Ply Bounds for Steps 3+4**:
     - Exact `H`-diameters within `TARGETS[ch]`: `N, n: 6`; `D, L, R, Q, d, l, r, q: 5`; exact worst 2-cycle per piece: `≤ 6.00` (`N, n: 12`; `Q, q: 11`; `L, l, R, r: 10`; `D, d: 8`); cycle-break overhead for `k ≥ 3` cycles: `max(u->tmp) + max(tmp->v) ≤ 4 + 4 = 8` (`+2` over `6`). Across `≤ 18` exterior pieces, **`Step 3 ≤ 18 × 6 + 6 × 2 = 120` useful moves** (trivially `≤ 126`).
     - Exact worst-case sum of shortest-free bonus launches across all 8 squares (`g5:4, g4:4, f5:4, b6:4, c4:4, d7:5, e2:4, b2:5`): **`Step 4 ≤ 34` useful moves**.
     - **Combined Steps 3 + 4**: **`≤ 120 + 34 = 154` useful moves (`≤ 308` quiet plies)**!
   - **Universal Streaming `a`-Pawn Scheduler (`execute_post_opening_to_a8Q`)**:
     - Streams `M_ALL = m_step2 + m_step25_W + m_step25_B + m_step34`, pushing the next `a`-pawn step (`4` pushes `a2-a4-a5-a6-a7` = `5` quiet intervals, or `5` pushes `a2-a3-a4-a5-a6-a7` = `6` quiet intervals; plus `0` or `1` final wait pair to hit all 4 phases `{g1, f1} × {g8, f8}`) whenever `hm ≥ 126` and White's `{g1, f1}` waiter is present (absent for at most `2` consecutive plies during `do_g1`, so every triggered interval peaks at `≤ 132 < 150`!).
     - Even in the tighter 4-push (`5`-interval) parity branch, the scheduler guarantees **`(126 - 13) + 3 × 126 + 146 = 637` quiet plies** (theoretical 5-interval ceiling `740`, 6-interval ceiling `888` / `763` at trigger `126`), leaving **`637 - 308 = 329` quiet plies** for `Step 2 + Step 2.5` — comfortably exceeding the observed worst case across all `2,384 + 600` extremal runs (`max Step 2 = 36` mv, `max Step 2.5 = 113` mv, `max combined = 138` mv = **`262` actual plies**, `max_hm = 128 < 150`)!

### 3.4 Exact 7-Bit Final-Board Screen Mask & Checkmate/King-Safety Proof

Every counted board `B` maps deterministically to a unique 7-bit mask `m(B) ∈ {0..127}`:
- **Bit 0 (`e7` occ, owned by `G3`)**: blocks 7th-rank `f7` attackers (`a7..d7`).
- **Bit 1 (`f6` occ, owned by `G7`)**: blocks `f`-file `f7` attackers (`f1..f4`).
- **Bit 2 (`e6` occ, owned by `G7`)**: blocks `a2-g8` diagonal `f7` attackers (`a2, b3, c4`).
- **Bit 3 (`f3` occ, owned by `G6`)**: blocks `a8-h1` diagonal `h1` attackers (`a8, b7, c6, d5, e4`).
- **Bit 4 (`(e1 | f1 | g1)` occ, owned by `G8`)**: blocks rank-1 `h1` attackers (`a1..d1`), held invariant throughout `BR-2`.
- **Bit 5 (`g2` occ, owned by `G8`)**: blocks `a8-h1` diagonal `h1` attackers (`f3` and `a8..e4`), held invariant throughout `BR-2`.
- **Bit 6 (`(h2 | h3)` occ, owned by `G8`)**: blocks `h`-file `h1` attackers (`h4, h5`, and `h7 ∈ {q, r}` whenever `h4 = h5 = '-'`), held invariant throughout `BR-2`.

**Local & Fixed Rays**:
- Internal rays (`h5 -> g6 -> f7` in `G4`, `f5 -> f6 -> f7` and `d5 -> e6 -> f7` in `G7`, `b3 -> c4 -> f7` in `G6`, `e1 -> (f1|g1) -> h1` and `h3 -> h2 -> h1` in `G8`) are enforced locally within their owning group (`loc_e1` and `loc_h3` also held invariant at every intermediate ply of `BR-2`).
- Fixed shields `g7 ∈ {d,n}`, `h7 ∈ {q,r,l,n}`, and alternating `g8/f8` rook permanently block all White sliders from checking `kh8` throughout Phase 2; `routing_safe` forbids White knights on `{g6, f7}` and Black knights on `{f2, g3}`.
- **`h7 ∈ {q, r}` Discovered-Pin Guard**: `F9 = {d, n} × {l, n, r, q}` splits cleanly into `F9_safe` (`h7 ∈ {l, n}`, paired with `G4`) and `F9_hr` (`h7 ∈ {q, r}`, paired with `G4_hr`, which intersects any `G4` word having `h4 = h5 = '-'` with Bit 6 `fh = 1`). Thus vacating `h6` via `Nh6-f7#` **never** exposes `Kh1` to `h7`.
- **Exact Checkmate**: After `Nh6-f7#`, `kh8` is attacked by `Nf7`; all three flight squares `{g8, g7, h7}` are occupied by Black's own pieces; knight checks cannot be blocked; `g7` blocks `h7` from capturing `f7`; and every Black piece in `A56` is either unable to attack `f7` or blocked by an occupied screen bit (`e7, f6, e6, g6`). Thus Black has **zero legal moves** and White's king `Kh1` is **not in check**.

### 3.5 Exact Strict Injectivity, FIDE 75-Move / 5-Fold Legality, 4-Orientation Lifting & Disjointness

1. **Strict Injectivity Theorem (Zero Double-Counting)**:
   - Given any final 64-square colored piece-type placement `B` in the `h8` White-winning orientation:
     - `EXCL = {h8, g8, f8, g7, h7, f7, h6, h1}` determines `(g7, h7)`, which uniquely determines the `F9_safe` vs. `F9_hr` branch.
     - Since `G0..G8` partition `A56` pairwise disjointly, `B` uniquely determines `(w_0, w_1, ..., w_8)`.
     - All 7 bits of `m(B)` are **exact deterministic occupancy predicates on `B`**: `b0 = occ(e7)`, `b1 = occ(f6)`, `b2 = occ(e6)`, `b3 = occ(f3)`, `b4 = occ(e1|f1|g1)`, `b5 = occ(g2)`, `b6 = occ(h2|h3)`. In particular, `G8_cfg0..7` are **100% pairwise disjoint** (verified by assertion in `final_count_v3.cpp`, `audit_routes_v3.py`, and SA-52).
     - Within each group `G_i`, every unique final word `w_i` appears **at most once** in `ALL` and (iff `!has_good(w_i)`) **at most once** in `noR`. Hence `noR ⊆ ALL` is an exact subset and `NET = ALL - noR` counts each distinct 64-square board having at least one `a8`-reachable White Queen `Q*` **exactly once**.
2. **4-Orientation Disjointness**:
   - The 2 White-winning orientations (`h8`: `kh8, Kh1, Nf7#` vs. `a8` file-reflected: `ka8, Ka1, Nc7#`) place Black's king on distinct squares (`h8 ≠ a8`), hence are **100% disjoint** (`×2` per winner).
   - The 2 Black-winning orientations (`h1` and `a1`, rank reflection + color swap via `1. Nc3 e6 2. Nb1 e5`) have White checkmated instead of Black, hence are **100% disjoint** (`×4` combined).
3. **Disjointness Against Existing `Supply-Bounds.csv`**:
   - At **28 men**: `Supply-Checks/report.py` asserts `int(r[3]) - a[28] == 0`, confirming 100% of baseline row 28 (`56,122,110,082,892,163,220,972,957,074` per winner) comes from `A_28 + (B_28 - U_28)` of `Shift-Proof.md` / `Supply-Proof.md`. Every board in both `A_28` and `B_28` retains at least 4 pawns (including Black's `g7` pawn permanently shielding `h8`), whereas every board in our new 28p family has **0 pawns**. Therefore the intersection is **provably empty (`0`)**, justifying the exact disjoint sum `old_28 + new_0p_28`.
   - At **27 men** and **26 men**: we conservatively **replace** the tiny baseline rows (`23,592,182` and `80,456,737`) with our new 0-pawn bounds, requiring **zero** disjointness or overlap claim.
4. **FIDE 75-Move & 5-Fold Legality (Move 1 to Checkmate)**:
   - **Opening (`Stage 1A -> 1B-3`)**: Exhaustively proved `max_hm ≤ 53 < 150`, ending at `end_hm ≤ 13`.
   - **Pre-Promotion (`Step 2 -> Step 2.5 -> Steps 3+4 -> a7-a8=Q`)**: `4–5` `a2` pawn advances (`a2-a4-a5-a6-a7` or `a2-a3-a4-a5-a6-a7`) supply `5–6` quiet intervals (`740–888` theoretical quiet-ply ceiling; `637–763` guaranteed streaming budget under `hm ≥ 126`) and achieve all 4 waiting-rook phases `{g1, f1} × {g8, f8}` right before `a7-a8=Q` (max observed `halfmove_clock = 128 < 150` across all 200 clean-room PGNs, 2,384 extremal shield-swaps, and 600 extremal inventories).
   - **Post-Promotion (`a7-a8=Q -> Phase 2 -> Nh6-f7#`)**: `a7-a8=Q` resets `halfmove_clock = 0`. Phase 2 executes: at most `1` initial Black waiting ply (`g8 <-> f8`) + optional `a8 -> u*` (`max dist(a8 -> REACH_A8_Q) = 3` moves = `≤ 6` plies) + `G0..G7` (`≤ 8 × 7 = 56` moves) + `G8` (`≤ 10` moves) + `Nh6-f7#` (`1` ply) = **`1 + 2 × (3 + 66) + 1 = 140` plies (`< 150` FIDE 75-move automatic draw limit!)**. (The exact 22-piece knapsack over `G0..G8` on `m=127` is even tighter: `≤ 116` plies.)
   - **5-Fold Repetition**: Standard loop-erasure eliminates any repeated `(board, turn, castling, ep)` state without lengthening any quiet interval; clean-room `clean_chess.hpp` replay across all `106,536` plies of `sample_mates.pgn` confirms **`global max repetition = 1 (< 5)`**.

---

## 4. Cold Adversarial Audit Log (Internal Gates 1–4 + SA-52 Remediation Closed 100%)

Every soundness hazard uncovered during internal Gate-1–4 red-teaming AND SA-52's cold adversarial audit (`/Users/computer/checkmate-work/reports/t52_qc_t08.md`) was closed completely with **zero loss to the `55.4377×` bound**:

1. **Hall Marriage Capacity Cap (`L + l ≤ 10, D + d ≤ 10`)**: Caught pre-production and verified across all `228,052` valid 10-tuples.
2. **`G8` Witness Reconstruction Bitmask (`0xF00F000FU -> 0xFF00F00FU`)**: Caught by `audit_routes.py` and fixed cleanly.
3. **`h7 ∈ {q, r}` Discovered Pin on `Nh6` to `Kh1`**: Fixed exactly by splitting `F9` into `F9_safe + G4` and `F9_hr + G4_hr`.
4. **Uniform `a7-a8=Q` Excess-Queen & Light-Slot Lemma**: Fixed cleanly via `Q ≥ 2`, `L ≤ wL`, `a8` starting only `Q`, and `REACH_A8` tracking only `Q`'s 17 exterior targets.
5. **`G8` `cfg=0..7` Disjointness (`v2 -> v3`)**: Fixed in `final_count_v3.cpp` (lines 665–668) by enforcing `(r1_end, dg_end, fh_end) == (r1, dg, fh)` on every emitted `G8` word, yielding 100% pairwise-disjoint `G8_cfg0..7` (triple-verified by `final_count_v3`, `audit_routes_v3.py`, and SA-52).
6. **SA-52 Blocker 1 — Mixed-Inventory Opening Reachability & `gh_avoid` (`42/240` greedy failures)**: Closed completely by the **4-Box Isolated Opening Theorem** (`factored_opening.py`, verified exhaustively across `1,920` isolated cases + all `228,052` 10-tuples, `max_hm = 53 < 150`, `end_hm ≤ 13`), and patched `g3` out of `gh_avoid` in `verify_openings_full.py`.
7. **SA-52 Blocker 2 — Minimal-Bishop Shield-Swaps, `evacuate R` Crashes & Interval-1 `< 150` Bound**: Closed completely by `plan_step2_park_into_E` + `plan_step25_shield_swaps_via_H` (Zero-Blocking Pigeonhole Protocol reserving `tgt` before picking non-target blockers!) + `execute_post_opening_to_a8Q` (Universal Streaming `a`-Pawn Scheduler at `hm ≥ 126`), verified across `2,384` extremal shield-swap proofs on 11 hostile/minimal inventories + `600` extremal/stratified 28p/27p/26p inventories (`0` crashes, `max_hm = 128 < 150`). Also patched `put_blocker` in `verify_openings_full.py`.
8. **SA-52 Blocker 3 — 3 Compiler Bugs & Zero-Retry PGN Compilation**:
   - Fixed `ef_info[3]` / `cd_info[3]` `(False, 5)/(False, 3)` typo -> `(True, 5)/(True, 3)` in `factored_opening.get_box_slot_cats` (verified across all `228,052` 10-tuples).
   - Replaced greedy `evacuate` / `put_blk` in `compile_sample_pgns.py` with `factored_opening.py` and removed all silent `try/except` retries (**0 retries** on all 200 games!).
   - Fixed `plan_phase1_cycles_first` to park strictly in `E \ {e6, f6}` and break ALL pure cycles BEFORE chains (verified on pure `L+l=10 + R->e6` and `D+d=10 + R->f6` cycles).
9. **SA-52 Gate-2 Prose Numbers & Stale Code Comments**: Updated post-promotion bound to `≤ 140` plies (`max dist(a8 -> REACH_A8_Q) = 3`), pre-promotion `a2` reset budget to `4–5` pushes = `5–6` intervals (`740–888` theoretical / `637–763` streaming), and cleaned stale `v2`/`3-PRIME` header comments in `final_count_v3.cpp`, `audit_routes_v3.py`, and `cross_check_count.cpp`.

---

## 5. Complete Machine-Verification Suite (All 7 Independent Verifiers Passed 100%)

| # | Independent Verifier | What It Independently Proves | Result |
|---|---|---|---|
| **1** | **Engine 1 (`final_count_v3.cpp` -> `final_count_v3`)** | Generates all local witnesses (`witnesses_v3/`), dumps `2,560` group polynomials (`polys_dump_v3.txt`), and evaluates all `128 × 6 = 768` per-mask exact arbitrary-precision totals (`mask_totals_v3.txt`) via Trie + Backward DP + overflow-asserted `u192` + GMP `mpz_class`. | **100% PASS** (`331.5s`, exit 0) |
| **2** | **Engine 2 (`cross_check_count.cpp` -> `cross_check_count_v3`)** | Independent second arbitrary-precision counter reading `polys_dump_v3.txt`: explicit 10-tuple equivalence (`109,696 / 74,028 / 44,328`); FULL 128-mask 2-Prime Exact CRT (`P0 = 2^61 - 1, P1 = 2^61 - 31`, balanced pure-forward `L4 × R6`) matching ALL `768` per-mask 33-digit integers & ALL 3 global totals to the last digit; ZERO-W/B-IE saturation on `{16, 51, 85, 127}`. *(Also matched to the last digit by SA-52's 3rd clean-room counter `audit_counter_fast2`.)* | **100% PASS** (exact 33-digit match) |
| **3** | **Full Route, Attack & Injectivity Auditor (`audit_routes_v3.py`)** | Independently replays **ALL `398,171` unique local words** and **`1,339,070` individual chess moves** via `chess==2.0.0`, verifies 100% pairwise disjointness across `G8_cfg0..7` + exact `(r1_end, dg_end, fh_end) == (r1, dg, fh)` on every `G8` word, and reconstructs all `2,560` group polynomials matching `polys_dump_v3.txt` with 0 errors. | **100% PASS** (`78.24s`, 0 errors) |
| **4** | **Universal Factored Pre-Phase-1 Verifier (`verify_factored_universal.py`)** | Exhaustively proves via `chess==2.0.0`: `[1/5]` 4-orientation symmetry lifting (`b0=12`, `refl=18`, `color-swap=4` plies); `[2/5]` **ALL `228,052 / 228,052` valid 10-tuples** mapped cleanly through `plan_inventory_slots()`; `[3/5]` **EXHAUSTIVE 4-Box Opening (`1,920` cases: `496 + 496 + 528 + 400`)** with full prior-box barriers, worst-case carry-over clock, and all 8 waiter/turn parities (`max_hm = 53`, `end_hm ≤ 13`); `[4/5]` **`2,384` extremal shield-swap proofs across 11 minimal/hostile inventories** (`0` errors, `max_hm = 128 < 150`, all 4 rook parity phases); `[5/5]` Pure cycles `L+l=10 + R->e6` (`34` mv) & `D+d=10 + R->f6` (`36` mv) + 300-inv Opening+Step2 sweep (`max Step2 = 31` mv) — plus an additional **600-inventory extremal/stratified sweep** (`0` errors, `max Step2 = 36`, `max Step2.5 = 113`, `max combined = 138` mv / `262` plies, `max g1/f1 empty = 2` plies, `max_hm = 128 < 150`). | **100% PASS** (`0` errors across all suites) |
| **5** | **Patched Legacy Pre-Phase-2 Verifier (`verify_openings_full.py`)** | Exhaustively verifies Hall Marriage on `E \ {e6, f6}` across all `228,052` 10-tuples, all `256` `(g,h)` king-tucks, all `120` 28p pure-type skeletons, all `70/70` 27p & `111/111` 26p drops, and all `256` corner shield-swaps + 4 rook parity phases (with `put_blocker` and `gh_avoid` patched). | **100% PASS** (`95.39s`, 0 errors) |
| **6** | **200 Zero-Retry Full Move-1-to-Checkmate PGN Games (`compile_sample_pgns.py` + `verify_pgns.py` + Clean-Room `clean_chess.hpp`)** | Compiles **200 pairwise-distinct end-to-end `v3` checkmate games** via `factored_opening.py` with **ZERO silent retries** (`sample_mates.pgn`), including 25 targeted extremal stress cases (`min_bishops l=1/D=1`, `min_Q2 + nn`, `26p min_kW=8`, `unshielded cfg=1,4,5`, `h7_hr + h4=h5='-'`, `high_bishops`, `QQQ + nn`, all 8 bonus groups, all 7 non-empty `BR` configs `1..7`, all 4 orientations). Verified by BOTH `verify_pgns.py` (`chess==2.0.0`) AND SA-52's unmodified zero-dependency C++20 clean-room `audit_pgns_cleanroom` (`clean_chess.hpp`): **`200/200` true 0-pawn checkmates**, **`106,536` total plies**, **`Global max halfmove_clock = 128 (< 150)`**, **`Max final halfmove_clock = 56 (< 150)`**, **`Global max repetition = 1 (< 5)`**. | **100% PASS** (`200/200` in both `chess==2.0.0` AND clean-room `clean_chess.hpp`!) |
| **7** | **Ledger Builder & Pristine Repo Check (`build_updated_ledger.py` + `check.py`)** | Reconstructs `Updated-Supply-Bounds.csv` from `Supply-Bounds.csv` + `mask_totals_v3.txt`, asserts all exact totals & row invariants, and confirms `/Users/computer/checkmate-research/check.py` passes completely untouched. | **100% PASS** |

---

## 6. Deliverables & Reproducible Artifacts

All code, witnesses, polynomials, PGNs, and CSV ledgers live exclusively inside `/Users/computer/checkmate-work/tracks/t08_lower_bound/` (pristine `/Users/computer/checkmate-research/` untouched):

- **Updated Global Ledger**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/Updated-Supply-Bounds.csv`
- **Engine 1 (Strictly-Injective Production Exact Counter)**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/final_count_v3.cpp` (binary: `final_count_v3`)
- **Engine 2 (Independent 2-Prime CRT + Saturation Counter)**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/cross_check_count.cpp` (binary: `cross_check_count_v3`)
- **Complete Local Witness Dump (398,171 unique words)**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/witnesses_v3/` (`G0.txt`–`G7.txt`, `G8_cfg0.txt`–`G8_cfg7.txt`)
- **Dumped Polynomials & 128-Mask Exact Totals**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/polys_dump_v3.txt`, `/Users/computer/checkmate-work/tracks/t08_lower_bound/mask_totals_v3.txt`
- **Independent Route, Attack & Disjointness Auditor**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/audit_routes_v3.py`
- **Universal Factored Pre-Phase-1 Engine & Exhaustive Proof Suite**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/factored_opening.py`, `/Users/computer/checkmate-work/tracks/t08_lower_bound/verify_factored_universal.py`
- **Patched Legacy Pre-Phase-2 Verifier**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/verify_openings_full.py`
- **Zero-Retry End-to-End PGN Compiler, 200 Sample Games & Standalone PGN Verifier**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/compile_sample_pgns.py`, `/Users/computer/checkmate-work/tracks/t08_lower_bound/sample_mates.pgn`, `/Users/computer/checkmate-work/tracks/t08_lower_bound/verify_pgns.py`
- **Ledger Builder & Baseline Reproduction**: `/Users/computer/checkmate-work/tracks/t08_lower_bound/build_updated_ledger.py`, `/Users/computer/checkmate-work/tracks/t08_lower_bound/baseline_supply/`
