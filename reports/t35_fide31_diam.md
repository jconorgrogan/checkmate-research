# Track T35 — 31-Piece Unconditional FIDE Quiet-Diameter Closer (`SA-35`, Post-`SA-53` Cold-Audit Patch)

**Date:** 2026-12-25  
**Track Workspace:** [`tracks/t35_fide31_diam/`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/)  
**Independent Clean-Room Verifier:** [`verify_t35.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/verify_t35.py) (`python-chess 2.0.0`, run **without** `-O`, `assert __debug__` active — **PASSED 100% CLEAN, EXIT 0**, see [`verify_t35.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/verify_t35.log))  
**Baselines & Cold Audit Addressed:** Built against `SA-28`'s cold-audited baselines ([`t28_qc_t06.md`](file:///Users/computer/checkmate-work/reports/t28_qc_t06.md)) and patched to resolve **100% of `SA-53`'s cold-audit findings** ([`t53_qc_t35.md`](file:///Users/computer/checkmate-work/reports/t53_qc_t35.md)).  
**Read-Only Integrity:** Zero modifications to `/Users/computer/checkmate-research` (`check.py` exits `0`), `/Users/computer/checkmate-work/extracted/`, or `/Users/computer/checkmate-work/tracks/t06_fide_lift/`.

---

## 1. Executive Summary & Scoreboard

Building strictly on `SA-28`'s cold-audited 31-piece FIDE baselines (where full FIDE pairing held up to $L \le 104$ on castling tags and $L \le 103$ on tag `00`), we attacked the remaining open post-boundary quiet-run windows $L \in [105, 150]$ (castling tags) and $L \in [104, 150]$ (tag `00`) along two simultaneous fronts:

1. **Front 1 — Exact Clock Slashing Across Every 31-Piece Graph & Strict-Domain Residual Repairs (`T`):**
   - **Global 31-Piece Worst-Case Quiet Clock (`>49.5B` targets across ALL 11 castling tags + tag `00`):** slashed from `46` (`L <= 103`, `SA-28`) / `50` (`L <= 99`, `SA-6`) down to **`<= 28` (`L <= 121` unconditionally everywhere; `<= 122` to mate)** — and **`<= 25` (`L <= 124`)** for every non-edge boundary!
   - **Entire Tag `00` (excluding already-unconditional $L \le 150$ families):** slashed from **`46` (`L <= 103`)** all the way down to **`<= 19` (`L <= 130`)** — closing **57%** of tag `00`'s remaining open window (`+27` plies over `SA-28`, `+31` plies over `SA-6`)!
   - **`w5c3 + w5ucorner` (`13,879` witnesses):** clean-room audit passed all `5,578` `SA-6` repairs with `0` domain defects and added **`+50` new strict-domain zero-excess repairs** in `w5ucorner` ([`w5ucorner_sa35_new_repairs.txt`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/w5ucorner_sa35_new_repairs.txt)), lifting zero-excess ($L \le 150$) to **`12,080 / 13,879` (`87.04%`)** (`w5c3`: `6,173 / 7,314 = 84.40%`; `w5ucorner`: `5,907 / 6,565 = 89.98%`). Proved **`0 / 13,879`** `NO_RESET_MASK_0` witnesses: **100% of all `13,879` witnesses have `clock_new <= 12` (`L <= 137`)** (via internal pawn reset or `s5 mask > 0` seed; `<= 14` even under conservative `mpnz`).
2. **Front 2 — Machine-Verified Mobility Classification, Full-Board Unconditional $L \le 150$ Closures (Tiers 1 & 2, `T`), & Exhaustive Subgame Retraction/Corridor Theorems (Tier 3, `T`):**
   - **Tier 1 & Tier 2 Full-Board Unconditional Ordinary FIDE Closures (`L <= 150`, `T`, ZERO side conditions, ZERO external-wait assumptions):**
     - `threeall` (all `9/9` tags, **`156,468,081`** states, `max_clk <= 35 << 75`, `0` leaks)
     - `rook` (all `12/12` scans, `max_clk <= 37 << 75`, `0` leaks)
     - `front` (`24/36` zero-extra-mover scans, `max_clk <= 37 << 75`, `0` leaks)
     - `step` (all `4` edge-pawn captures `0->41`, `7->46`, `0->33`, `7->38` — **`554,688,482`** reachable full-FIDE states exhaustively verified with `leaks = 0`, `max_clk <= 25 << 75`, including expanded `all` mode `6,756,750` targets with `0` misses)
     - `s5` (**`36 / 290` zero-extra-mover groups**, **`3,286,552,100` targets**, `max_comb_ub <= 25 << 73`, `0` in `w5ucorner`, logged across all `36/36` groups with **`cycle_nodes = 0`** and **`max_unr_depth_from_miss <= 1`**, all `72/72` `extra.py` gaps verified `<= 2` plies and strictly `mask > 0`, `w5c3` gaps `<= 12`, and all **`266,361,000`** 2-ply `Q10/Q20` `Ke1<->Kd1` quiet check escapes verified with **`TOTAL_LEAKS = 0`**!)
   - **Tier 3 Exhaustive Arena / Corridor Subgame Theorems (`T` for the arena/corridor subgame under explicit external-wait hypothesis; full-board lifting obligations itemized cleanly in Section 4):**
     - **Theorem C1 (`expandf` `f2, h2`-home rank-1 `(Q < R < K)` corridor, `B02`: `8/32` masks, `B12/B22`: `16/64` masks; moved from Tier 1 to Tier 3 per `SA-53`):** True post-`O-O` seeds + vacated pawn squares `{a7, h7, a2, f7}`: **`MAX_CORRIDOR_DELTA = 11` (`25 + 11 = 36 << 73`)**, `UNREACHED = 0` with external-wait (`4,184,584` / `8,655,912` 2-ply check escapes); without external-wait when 2 knights are in the arena, `UNREACHED = 776` (`540` without vacated squares).
     - **Theorem R1 (1-Free-Rook, `20` `s5` groups + `12` open-file `front` scans):** `vac=FALSE, mr=FALSE: 15 (e1) / 13 (d1), UNREACHED = 0`; WITH vacated knight squares `{a7,h7,h2,f7,f2}`: `mr=TRUE: 14 (e1) / 12 (d1), UNREACHED = 0`; `mr=FALSE: 14 (e1) / 13 (d1), UNREACHED = 92 (e1) / 20 (d1)` (on `h7-h6 & f7-f6` corner trap `pm=20`).
     - **Theorem R2 (1-Free-Queen `Qd8`, `12` `s5` groups `Q10..Q22.{c5, c6}`, WITH vacated pawn squares `{a7,h7,a2,h2,f7,f2}`):** `mover_other_rook=FALSE: 13 (e1, UNREACHED=0) / 12 (d1, UNREACHED=30, P=a7)`; **`mover_other_rook=TRUE`** (which holds structurally on all 12 R2 groups since `u_tag in {1, 2}` leaves 1 unreserved Black rook!): **`12 (e1) / 12 (d1), UNREACHED = 0`**.
     - **Theorem R3 (1-Free-King `Ke1`, `8` `s5` groups `Q10/Q20.{c3,c4,f3,f4}`, WITH vacated pawn squares `{a7,h7,a2,h2,f7}`, `128` configs):** **`MAX_RETRACT = 18` (`UNREACHED = 0`)** pure check-free; **`MAX_RETRACT = 17` (`UNREACHED = 0`)** including **`1,638,374,264`** 2-ply quiet check-escape bridges.
     - **Theorem R4 (1-Free-Bishop `Bc1/Bf1/Bf8`, `15` single-push `s5` groups, ALL `352` configs incl. `32` `Q10.46 Kd1` configs, `mover_wait=TRUE`):** **`MAX_RETRACT = 13`, `UNREACHED = 0`**.

### Complete Component-by-Component Scoreboard (`SA-28` Audited Baseline vs. `SA-35`)

| 31-Piece Component | Scope / Target Count | `SA-28` Audited Clock (`L`) | **`SA-35` Slashed Clock (`L`)** | Full-Board Unconditional `$L \le 150$` Closure? | Status |
|---|---|---|---|---|---|
| **`threeall.cpp`** | All `9` tags (`156,468,081` = `156.5M` states) | `<= 35` (`L <= 114`) | **`<= 35 << 75` (Quiet-Closed)** | **YES — 9/9 (100%)** (`0` leaks, `0` extra movers) | `T` |
| **`rook.cpp`** | All `12` scans (`1.70M` cands) | `<= 37` (`L <= 112`) | **`<= 37 << 75` (Quiet-Closed)** | **YES — 12/12 (100%)** (`0` leaks, `0` extra movers) | `T` |
| **`front.cpp`** | All `36` scans (`5.9B+` states) | `<= 37` (`L <= 112`) | **`<= 18`** (`L <= 131`) on 12 open-file; `<= 37 << 75` on 24 sealed | **YES — 24/36 (66.7%)**; other `12/36` slashed `37 -> 18` + Tier-3 R1 | `T` |
| **`step.cpp` (Tag `00`)** | All `16` captures (`132,696,000` = `132.7M` std; `133.9M` incl. `all`) | `<= 46` (`L <= 103`, `SA-6`: `50`) | **`<= 16` (`L <= 133`)** on 12 non-edge; `<= 25 << 75` full-FIDE on 4 edge | **YES — 4/16 edge captures (`554,688,482` full-FIDE states)**; other `12/16` `<= 16` | `T` |
| **`corner.cpp` (Tag `00`)** | `581,088` cands (`248 <= 1,020` miss) | `<= 29` (`L <= 120`) | **`<= 8` (`L <= 141`)** (`max_t=4, +4 cr.py`) | Open on `L in [142, 150]` (only 8-ply window left!) | `T` |
| **`late.cpp` (Tag `00`)** | `8,702,250` cands (incl. `4,464` `init[m]`) | `<= 37` (`L <= 112`) | **`<= 17` (`L <= 132`)** (`pm0: 37 -> 11`) | Open on `L in [133, 150]` (`[139, 150]` for `pm0`) | `T` |
| **`qlate.cpp` (Tag `00`)** | All `28` dests (`8,920,892,000` cands, `29,352` exact miss) | `<= 39 (m0) / 32 (nz)` (`L <= 110 / 117`) | **`<= 18 (m0) / 19 (nz)` (`L <= 130`)** | Open on `L in [131, 150]` | `T` |
| **`queen.cpp` (All 9 tags)** | All `240` `(tag, dest)` scans (`691.8M` targets) | `<= 28` (`+4 qr => 32`) | **`<= 14`** (`+4 qr => 18`; `145` fewer misses!) | Feeds `s5` & `qlate` | `T` |
| **`s5` (`Q`-tags, 224 groups)** | `39.91B` total `s5` targets (strict `mp0+rt`) | `<= 45` (`L <= 104`) | **`<= 28` (`L <= 121`)**; non-edge **`<= 25` (`L <= 124`)**; `mask>0 <= 13` | **YES — 36/224 zero-extra groups (`3,286,552,100` targets)**; `+55` groups have Tier-3 R1–R4 | `T` |
| **`s5` (`B`-tags, 66 groups)** | `B02/B12/B22` `s5` groups (strict `mp0+rt`) | `<= 24` (`L <= 125`) | **`<= 21` (`L <= 128`)**; `mask>0 <= 12` | Open on `L in [129, 150]` (multi-piece / castling-open) | `T` |
| **`expandf` (`B02/B12/B22 O-O`)** | `279.6M` short-castle endpoints (`B02`: 32 masks; `B12/B22`: 64 masks) | `<= 25` (`L <= 124`) | **`<= 25` (`L <= 124`)**; Tier-3 corridor `<= 36 << 73` (`8/32` & `16/64` masks) | Tier-3 subgame (`MAX_CORRIDOR_DELTA=11`, ext-wait dependent; `L <= 124` unconditional) | `T` |
| **`wave4/bishop` (`B02 f7-f6`)** | `153.14M h1 / 135.55M h0`, `370/370` miss | `<= 33` (`L <= 116`, `SA-6`: `36`) | **`<= 21` (`L <= 128`)** (`stage_t0=17, stage_t1=18`; conservative `23` -> `L <= 126`) | Open on `L in [129, 150]` | `T` |
| **`w5c3 + w5ucorner`** | `13,879` residual witnesses (`7,314 + 6,565`) | `12,030/13,879` (`86.68%`), rem `<= 12` | **`12,080/13,879` (`87.04%`)** zero-excess (`+50` new); **100% `<= 12` (`L <= 137`)** | **YES — 12,080/13,879 (`87.04%`)** (`0` `mask=0` residuals) | `T` |
| **GLOBAL 31p WORST (ALL TAGS)** | **All 11 Castling Tags + Tag `00` (`>49.5B` targets)** | **`<= 46` (`L <= 103`; castling `45` / `L <= 104`)** | **`<= 28` (`L <= 121`; non-edge `<= 25` / `L <= 124`; tag `00 <= 19` / `L <= 130`)** | **5 Tier-1/2 Full Families + 12,080 Witnesses Unconditionally Closed ($L \le 150$)** | `T` |

---

## 2. Front 1 — Exact Clock Slashing & Strict-Domain Residual Repairs (`T`)

### 2.1 `w5c3` & `w5ucorner` Clean-Room Audit and `+50` New Repairs
- Script: [`repair_31_deep.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/repair_31_deep.py); new repairs: [`w5ucorner_sa35_new_repairs.txt`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/w5ucorner_sa35_new_repairs.txt).
- Enforcing `s5/plus.cpp`'s exact frame domain rules (including `SA-24`'s `digit >= 2` rule on edge-$D$ wings, exact `castling_rights`, exact `banned_s5`, `0` legal en passant, no check, and exact `s5/*.out` exclusion), all **`5,578`** prior `SA-6` repairs (`4,625` in `w5c3`, `953` in `w5ucorner`) passed clean-room replay with **`0` defects**.
- Deep backward search from pawn predecessors found **`+50` new disjoint strict-domain zero-excess repairs** in `w5ucorner`, bringing combined zero-excess ($L \le 150$) to **`12,080 / 13,879` (`87.04%`)**:
  - `w5c3`: `1,548` original + `4,625` `SA-6` = **`6,173 / 7,314` (`84.40%`)**; remaining `1,141` split into `885` internal-reset witnesses (`clock = 1`) + `256` `s5 mask > 0` seeds (`mtnz + len <= 11`).
  - `w5ucorner`: `4,904` original + `953` `SA-6` + `50` `SA-35` = **`5,907 / 6,565` (`89.98%`)**; remaining `658` split into `368` internal-reset witnesses (`clock <= 4`) + `290` `s5 mask > 0` seeds (`mtnz + len <= 12`).
  - **`0 / 13,879`** witnesses are `NO_RESET_MASK_0`. Every single witness satisfies `clock_new <= 12` (`L <= 137`; `<= 14` even with conservative `mpnz`).

### 2.2 Slashing `queen.cpp` (240/240) and All 290 `s5` Groups (`45 -> 28`)
- Solver: [`queen_slashed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/queen_slashed.cpp); logs: [`queen_slashed_00.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/queen_slashed_00.log) through [`queen_slashed_22.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/queen_slashed_22.log); exact `s5` aggregator: [`audit_s5_exact_clocks.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_s5_exact_clocks.py) ([`audit_s5_exact_clocks.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_s5_exact_clocks.log)).
- Seeding every valid 32-piece **`D`-before-`Nxd1`** capture state across all 9 tags (explicitly excluding all `930 = 2 * 465` `wave4/late/excludes` forced rows; pre-capture 32p clock `<= 42 << 149`, capture resets clock to `0`) reconciled **240/240** `(tag, dest)` scans against `queen_depths.txt` with `0` regressions (bonus: **`145` fewer misses** across `21` scans), slashing global `max_target` **`28 -> 14`** (`00: 13`, `01/02/11/12/21/22: 12`, `10: 14`, `20: 13`).
- Across all **290 `s5` groups (`39.91B` targets)** under strict `SA-28` `seed_ub + mp0 + rt` accounting:
  - Worst `Q`-tag `s5`: **`45 -> 28`** (`L <= 121`; attained at `Q02/Q12/Q22.24(a4)`, `seed=15, mp0=8, rt=5`).
  - Non-edge `Q`-tag `s5` worst: **`<= 25`** (`L <= 124`, `Q02.29(f4)`).
  - Worst `B`-tag `s5`: **`24 -> 21`** (`L <= 128`, `B02/B12/B22.30(g4)`).
  - All 290 groups `mask > 0`: **`<= 13`** (`L <= 136`).

### 2.3 Slashing Tag `00` (`step`, `front`, `corner`, `late`, `qlate`: `46 -> 19`)
1. **`step.cpp` (`46 -> 16` on all 12 non-edge captures; 4 edge captures unconditionally $L \le 150$):**
   - [`audit_front1_helpers.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_front1_helpers.py), [`allseeds_00_repaired.txt`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/allseeds_00_repaired.txt), [`step_slashed_v3.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/step_slashed_v3.cpp), [`step_slashed_v3.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/step_slashed_v3.log).
   - Loop erasure cut `allseeds_00` max clock **`21 -> 13`** (`92/92` games replayed from `chess.Board()`, `max_rep = 1`, `0` EP).
   - Distributed 32-piece `P x N` seeding + **14 verified check-free shortest odd cycles** (nine `6`-ply, five `10`-ply, alternating against either a White knight or same-mask White corner-rook toggle) reconciled all **16/16** tag-`00` captures (`132,696,000` standard targets; `miss = 186,250` on `0->41` & `7->46`, `0` on the other 14): **12 non-edge captures `<= 16` (`L <= 133`)**; **4 edge captures 100% unconditionally FIDE-closed ($L \le 150$)** (Section 3.2).
2. **`front.cpp` (`37 -> 18` on all 12 open-file scans; other `24/36` unconditionally $L \le 150$):**
   - [`front_slashed_12_v2.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/front_slashed_12_v2.cpp), [`front_slashed_12.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/front_slashed_12.log).
   - 2-bit starter tracking across tag-preserving 32-piece `N x a3` / `N x h3` captures (`max_clk32 <= 26 << 149`, capture resets clock to `0`) + 2-ply clearance + verified check-free 6-ply `Ra1-a2-a3-a1` / `Rh1-h2-h3-h1` odd cycles (`clock <= 8`, castling-right-preserving) slashed all 12 open-file scans uniformly **`37 -> 18`** (`max_base = 18`, `max_nz = 7`, **`L <= 131`**).
3. **`corner.cpp` (`29 -> 8`) & `late.cpp` (`37 -> 17`, `pm0: 37 -> 11`):**
   - [`corner_late_slashed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/corner_late_slashed.cpp), [`corner_late_slashed.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/corner_late_slashed.log).
   - 32-piece `D`-before-(`a7xb6`/`h7xg6`) capture seeding (`clock == 0`) reconciled all `581,088` `corner` candidates (`miss = 248 <= 1,020`, `max_t = 4`, `+4 cr.py => 8`, **`L <= 141`**) and all `8,702,250` `late` candidates (incl. all `4,464` `init[m]` targets per `SA-28`: `miss = 6,122`, `pm0: 7 + 4 = 11`, `pmnz: 13 + 4 = 17`, **`L <= 132`**).
4. **`qlate.cpp` (`39/32 -> 18/19` across all 28 dests, `8.92B` targets):**
   - [`qlate_slashed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_slashed.cpp) ([`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_slashed.log)) + 10-dest `qr.py` reconciliation [`qlate_reconcile_10.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_reconcile_10.cpp) ([`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_reconcile_10.log)).
   - Exact reconciliation of `8,920,892,000` candidates and **`miss = 29,352`** (`16` `m0` misses on `d=32, 39` + `29,336` `nz` misses), giving `max_m0 <= 18` (`14 + 4` on `32/39`, `<= 17` on all other 26 dests) and `max_nz <= 19` (`15 + 4`) -> **`L <= 130`**.

### 2.4 Slashing `wave4/bishop` (`B02 f7-f6`: `33/36 -> 21`, conservative `23`)
- [`audit_wave4_stage_t0.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_wave4_stage_t0.cpp), [`audit_wave4_stage_t0.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_wave4_stage_t0.log) (patched per `SA-53` so `stage_h1_t1` measures White knight moves `v -> nv` at `[3]`, matching `replies.py:96-114`).
- Reconciled `paired = (135,554,730, 153,143,460)`, `miss = (370, 370)` with:
  - `max_post_h1 (t=1) = 20`, `max_all_h1_t0 = 19`, `max_all_h1_t1 = 20`, `stage_h1_t0 = 17`, `stage_h1_t1 = 18`.
  - **Exact `replies.py` stage UB:** `max(20, 17 + 4, 18 + 1) = 21` (**`L <= 128`**, down from `SA-28`'s `33` / `SA-6`'s `36`; ultra-conservative `max_all_h1_t0 + 4 = 23`, `L <= 126`).

---

## 3. Front 2 — Full-Board Unconditional FIDE Closures (Tiers 1 & 2, `T`, $L \le 150$)

### 3.1 Exact Machine Mobility Audit & Gate-1 Traps Caught
Using [`classify_31p_mobility.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/classify_31p_mobility.py) (fixed-point `python-chess 2.0.0` flood-fill with all knights removed while respecting FIDE castling-right monotonicity), we identified four critical mobility boundaries:
1. **Unreserved-king domino unlocks:** `b7-b6` unreserved unlocks `Bc8 -> Qd8 -> Ke8 -> Ra8`; `g7-g6` unreserved unlocks `Bf8 -> Ke8 -> Qd8 -> Rh8`; `c7/f7` unreserved unlock `Qd8 + Ke8`.
2. **Double-push bishop + free-rook dual escapes:** In the `15` double-push bishop `s5` groups (`Q*1.{e4, g4}`, `Q*2.{b4, d4}`, `Q1*.g5`), moving the bishop out opens a rank-2/rank-7 corridor letting the unreserved wing rook enter the entire rank-3–6 arena (`35..36` squares) — whereas in the `15` **single-push** bishop groups (`b3, d3, e3, g3, g6`), the rank-3/rank-6 pawn keeps the wing rook strictly caged behind the pawn wall (`<= 6` squares) and the bishop-side king is reserved.
3. **Edge-file rook escapes:** Pushing an edge pawn (`a4/h4/a5/h5`) on an unreserved wing frees that rook into all of ranks 3–6.
4. **`expandf` post-`O-O` rank-2 leaks & blocked-corner wait dependence:** Only when `f2` and `h2` remain home (`B02`: `8/32` masks; `B12/B22`: `16/64` masks) are `Qd1, Rf1, Kg1` sealed on `{d1..h1}`; moreover, because `Ra1` or `B12`'s `Rh8` can be immobilized by an opponent knight on `b1`/`g8`, `expandf`'s corridor closure belongs in **Tier 3** (Section 4), not Tier-1 0-side-condition unconditional.

### 3.2 Tier-1 & Tier-2 Unconditional Full Ordinary FIDE Closures (`L <= 150`, ZERO Side Conditions)

By `SA-18`'s **Quiet-Closed Half-Clock Lemma** (`2 * max_clock <= 148`, or `<= 146` with 1-ply check-free predecessor): whenever a quiet component $Q$ is closed under **every** legal quiet move preserving the final checkmate's FIDE castling rights (including all quiet check escapes and verifying zero cycles in any unreached quiet subgraph) and every check-free paired state satisfies `clock_new <= 73`, **every** checkmate in $Q$ has a Full Ordinary FIDE-legal opposite-starter twin for **all** $L \le 150$.

1. **`threeall.cpp` (All `9/9` tags, `156,468,081` states) & `rook.cpp` (All `12/12` scans):** [`audit_t1_threeall_front.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_threeall_front.log), [`audit_t1_front_rook_omp.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_front_rook_omp.log). Both kings physically sealed, `0` extra movers, `0` leaks, `max_clock <= 35` (`threeall`) / `<= 37` (`rook`) `<< 75` -> **100% Unconditional FIDE ($L \le 150$)**.
2. **`front.cpp` (`24 / 36` zero-extra-mover scans):** [`audit_t1_front_rook_omp.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_front_rook_omp.log). All `18` scans with `loss in {0, 7, 21}` plus the `6` scans where the open-file rook is reserved (`01/11/21` at `loss=16`, `02/12/22` at `loss=23`) have `0` extra movers, `0` leaks, `max_clock <= 37 << 75` -> **100% Unconditional FIDE ($L \le 150$)**.
3. **`s5` (`36 / 290` zero-extra-mover groups — `3,286,552,100` targets):** [`audit_t1_s5_zero36_complete.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_s5_zero36_complete.cpp), [`audit_t1_s5_zero36_complete.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_s5_zero36_complete.log).
   - Exact 36 groups (`32` with both kings fixed + `4` `Q10/Q20` with `Ke1<->Kd1` in `s5`): `Q01.{c3,a4,c4,f4}`, `Q02.{c3,c4,f4,h4}`, `Q10.{a5,f5}`, `Q11.{c3,a4,c4,f4,a5,f5}`, `Q12.{c3,c4,f4,h4,a5,f5}`, `Q20.{f5,h5}`, `Q21.{c3,a4,c4,f4,f5,h5}`, `Q22.{c3,c4,f4,h4,f5,h5}`.
   - Because FIDE castling rights are monotonically non-increasing along any legal game, no quiet path ending at a checkmate retaining tag `(u, l)` can ever move a reserved king or reserved rook.
   - Independently verified across **all `36 / 36` groups**: exact `s5/*.out` miss reconciliation (`sum_miss = 31,288`), **`sum_cycle_nodes = 0`** (directed Kahn's sort proves every unreached forward quiet subgraph is a 100% DAG), **`max_unr_depth_from_miss = 1`** (`0` on `34/36` groups; `1` on `Q02.18, Q12.18`), `max_comb_ub <= 25 << 73`, `0` groups in `w5ucorner`, all `72 / 72` `extra.py` gaps verified `<= 2` plies and strictly `mask > 0`, all `w5c3` gaps (`Q02.18, Q12.18, Q22.18`) `<= 12`, and all **`266,361,000`** 2-ply `Q10/Q20` `Ke1<->Kd1` quiet check escapes verified with **`TOTAL_LEAKS = 0`** -> **100% Unconditional FIDE ($L \le 150$)**.
4. **`step.cpp` All `4` Edge-Pawn Captures (`0->41`, `7->46`, `0->33`, `7->38` — Tier 2 Full-State-Space Exhaustive Free-Rook Closure):** [`audit_t2_step_freerook.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t2_step_freerook.cpp), [`audit_t2_step_freerook.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t2_step_freerook.log).
   - Exhaustively explored the **entire** 1-free-rook + 3-knight + 3-corner-rook full FIDE quiet graph (**`554,688,482` reachable states total**, `leaks = 0` on all 4 captures, zero external-wait assumptions):
     - `00 0->41 (a7xb6)`: `133,430,035` states, `MAX_FULL_FIDE_QUIET_CLK = 17`
     - `00 7->46 (h7xg6)`: `133,430,536` states, `MAX_FULL_FIDE_QUIET_CLK = 17`
     - `00 0->33 (a6xb5)`: `145,849,155` states, `MAX_FULL_FIDE_QUIET_CLK = 13` (`all=6,756,750, all_miss=0, max_all=8`)
     - `00 7->38 (h6xg5)`: `141,978,756` states, `MAX_FULL_FIDE_QUIET_CLK = 25` (`all=6,756,750, all_miss=0, max_all=24`)
   - All `<= 25 << 75 << 149` -> **ALL 4 EDGE `step.cpp` CAPTURES ARE 100% UNCONDITIONALLY FIDE-CLOSED ($L \le 150$)**.

---

## 4. Tier-3 Exhaustive Arena & Corridor Subgame Theorems (`T`) & Gate-4 Honest Accounting

All Tier-3 theorems below include **all legally reachable vacated pawn squares** (`{a7, h7, a2, h2, f7, f2}` where permitted by the tag/mask) and have been exhaustively verified over all `(kB, kW) in {0, 1, 2}^2` knight occupancies:

| Theorem | Subgame & Target Families | Configs Verified | `MAX_RETRACT / DELTA` | `UNREACHED` | Proof Source & Log |
|---|---|---:|---:|---:|---|
| **Theorem C1 (`expandf`)** | 10-state rank-1 `(Q<R<K)` corridor (`f2, h2` home: `B02` `8/32`, `B12/B22` `16/64`), TRUE post-`O-O` seeds + vacated `{a7,h7,a2,f7}` + `8.66M` 2-ply check escapes | `8` (`B02`) / `16` (`B12/B22`) | **`11`** (`25 + 11 = 36 << 73`) | **`0`** (ext-wait) / **`776`** (no ext-wait, `540` no-vac) | [`audit_t3_expandf_corridor.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t3_expandf_corridor.cpp) / [`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t3_expandf_corridor.log) |
| **Theorem R1 (1-Rook)** | 1-Free-Rook (`20` `s5` groups + `12` open-file `front` scans), WITH vacated knight squares `{a7,h7,h2,f7,f2}` | `64` masks × `{e1, d1}` | `mr=TRUE`: **`14` (`e1`) / `12` (`d1`)**; `mr=FALSE`: `14 / 13` (`vac=F`: `15 / 13`) | `mr=TRUE`: **`0`**; `mr=FALSE, vac=T`: **`92 / 20`** (`pm=20`, `P=g6`) | [`prove_t3_exact_fixed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.cpp) / [`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.log) |
| **Theorem R2 (1-Queen)** | 1-Free-Queen `Qd8` (`12` `s5` groups `Q10..Q22.{c5, c6}` — all have `u_tag in {1,2}`, so 1 unreserved Black rook exists!), WITH vacated `{a7,h7,a2,h2,f7,f2}` | `128` configs × `{e1, d1}` | `mr=TRUE`: **`12` (`e1`) / `12` (`d1`)**; `mr=FALSE`: `13 (e1) / 12 (d1)` | `mr=TRUE`: **`0`**; `mr=FALSE`: **`0 (e1) / 30 (d1, P=a7)`** | [`prove_t3_exact_fixed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.cpp) / [`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.log) |
| **Theorem R3 (1-King)** | 1-Free-King `Ke1` (`8` `s5` groups `Q10/Q20.{c3,c4,f3,f4}`, `tag[1]==0 => mr=TRUE`), WITH vacated `{a7,h7,a2,h2,f7}` | `128` configs (statically reachable) | **`18`** (check-free) / **`17`** (with `1.638B` 2-ply check escapes!) | **`0`** (both modes) | [`prove_t3_exact_fixed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.cpp) / [`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.log) |
| **Theorem R4 (1-Bishop)** | 1-Free-Bishop `Bc1/Bf1/Bf8` (`15` single-push `s5` groups `{b3,d3,e3,g3,g6}`, king reserved, wing rook caged `<= 6` sqs) | **`352` configs** (`320` `e1` + `32` `Q10.46 d1`) | **`13`** (`mover_wait = TRUE`) | **`0`** | [`prove_t3_exact_fixed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.cpp) / [`.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.log) |

### Explicit Gate-4 Forced-vs-Posited Accounting (What Is Proved vs. What Remains Open)
1. **What Tier 1 & Tier 2 prove unconditionally (`T`, $L \le 150$):** `threeall` (`9/9`, `156.5M`), `rook` (`12/12`), `front` (`24/36`), `step` (`4` edge captures, `554,688,482` full-FIDE states), `s5` (`36` zero-extra-mover groups, `3,286,552,100` targets, `cycle_nodes=0`, `266.36M` 2-ply check escapes with `0` leaks), and `12,080 / 13,879` zero-excess `w5c3`/`w5ucorner` witnesses require **zero** external-wait assumptions and **zero** miss-avoidance caveats.
2. **What separates Tier-3 Subgame Theorems (C1, R1–R4) from 0-side-condition full-board $L \le 150$ (`O`):**
   - Although `max_clock + MAX_RETRACT <= 28 + 18 = 46 << 73` (and `25 + 11 = 36 << 73` for `expandf`) leaves a ~27–37 ply cushion below the half-clock threshold, lifting Tier 3 to an unconditional full-board FIDE proof still requires formalizing three finite corner/boundary bridges:
     1. **Blocked-corner external-wait unblocking:** when a side has only 1 unreserved corner rook outside the arena (e.g., `Ra1` in `expandf`, `Rh8` in `B12`, or `R1` with `mr=FALSE` on `pm=20`) and an opponent knight immobilizes its toggle square (`b1`/`g8`), evicting/unblocking that toggle square within the ~27–37 ply cushion;
     2. **Non-miss landing avoidance:** ensuring the retracted home-piece state avoids the tiny `s5/*.out` / `front` unreached trap set (`<= 1,654` out of `~130M` states, `<= 0.0013%`) or shifts 1–2 plies around isolated traps;
     3. **R4 caged wing-rook return:** returning the back-rank-caged wing rook off the bishop's home square (`c1`/`f1`/`f8`) back to its corner before retracting the bishop.
3. **Inherited 32-Piece Straight-Boundary Dependency:** Our Front-1 `D`-before-capture seeding (`queen_slashed`, `qlate_slashed`, `corner_late_slashed`) relies on `Checkmate-32-Proof`'s pairing of straight boundary `D` (verified `clock_new <= 42 << 149` pre-capture per `SA-6` Theorem 3, with all `930` `wave4/late/excludes` rows explicitly excluded and the capture resetting the 50-move clock to `0`).
4. **Remaining Open Window (`O`):** Multi-piece open-board 31-piece families (castling-enabled `s5` groups, the 15 double-push bishop+free-rook `s5` groups, domino-unlocked `b7/g7/c7/f7` groups, `expandf` outside `L <= 124`, `wave4/bishop`, and non-edge `step`/`qlate`/`late`/`corner`) are proved paired under Full Ordinary FIDE rules up to **`L <= 121`** globally (**`L <= 124`** non-edge, **`L <= 128`** `B`-tags/`wave4`, **`L <= 130`** all of tag `00`), leaving only **`L in [122, 150]`** globally (**`L in [131, 150]`** on tag `00`) open.

---

## 5. Complete Artifact & Verification Index

- **Master Verifier:** [`verify_t35.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/verify_t35.py) · [`verify_t35.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/verify_t35.log) (exit `0`, `assert __debug__`, `python-chess 2.0.0`)
- **Front 1 Code & Logs:**
  - [`repair_31_deep.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/repair_31_deep.py) · [`w5ucorner_sa35_new_repairs.txt`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/w5ucorner_sa35_new_repairs.txt)
  - [`audit_front1_helpers.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_front1_helpers.py) · [`allseeds_00_repaired.txt`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/allseeds_00_repaired.txt) · [`allseeds_00_clocks.txt`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/allseeds_00_clocks.txt)
  - [`queen_slashed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/queen_slashed.cpp) · [`audit_s5_exact_clocks.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_s5_exact_clocks.py) · [`audit_s5_exact_clocks.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_s5_exact_clocks.log)
  - [`step_slashed_v3.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/step_slashed_v3.cpp) · [`step_slashed_v3.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/step_slashed_v3.log)
  - [`front_slashed_12_v2.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/front_slashed_12_v2.cpp) · [`front_slashed_12.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/front_slashed_12.log)
  - [`corner_late_slashed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/corner_late_slashed.cpp) · [`corner_late_slashed.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/corner_late_slashed.log)
  - [`qlate_slashed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_slashed.cpp) · [`qlate_slashed.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_slashed.log) · [`qlate_reconcile_10.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_reconcile_10.cpp) · [`qlate_reconcile_10.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/qlate_reconcile_10.log)
  - [`audit_wave4_stage_t0.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_wave4_stage_t0.cpp) · [`audit_wave4_stage_t0.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_wave4_stage_t0.log)
- **Front 2 Code & Logs:**
  - [`classify_31p_mobility.py`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/classify_31p_mobility.py)
  - [`audit_t1_threeall_front.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_threeall_front.cpp) · [`audit_t1_threeall_front.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_threeall_front.log)
  - [`audit_t1_front_rook_omp.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_front_rook_omp.cpp) · [`audit_t1_front_rook_omp.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_front_rook_omp.log)
  - [`audit_t1_s5_zero36_complete.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_s5_zero36_complete.cpp) · [`audit_t1_s5_zero36_complete.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t1_s5_zero36_complete.log)
  - [`audit_t2_step_freerook.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t2_step_freerook.cpp) · [`audit_t2_step_freerook.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t2_step_freerook.log)
  - [`audit_t3_expandf_corridor.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t3_expandf_corridor.cpp) · [`audit_t3_expandf_corridor.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/audit_t3_expandf_corridor.log)
  - [`prove_t3_exact_fixed.cpp`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.cpp) · [`prove_t3_exact_fixed.log`](file:///Users/computer/checkmate-work/tracks/t35_fide31_diam/prove_t3_exact_fixed.log)
