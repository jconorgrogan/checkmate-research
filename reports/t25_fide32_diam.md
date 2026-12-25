# Track 25 (`SA-25`): 32-Piece Unconditional FIDE Quiet-Diameter Closer (Round-3 Hardened Final)

**Agent:** `SA-25` (`32-Piece Unconditional FIDE Quiet-Diameter Closer`)  
**Writable Workspace:** `/Users/computer/checkmate-work/tracks/t25_fide32_diam/`  
**Hardened Master Verifier:** [verify_t25_all.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_t25_all.py) (`assert __debug__`, `chess==2.0.0`, `OMP_NUM_THREADS=4`, all `10/10` suites PASS with literal zero-unr, strict per-case `hub_fen` dictionary equality, and `<= 149` assertions, exit code `0`)  
**Pristine Upstream Repo Check:** `/Users/computer/checkmate-research/check.py` **PASSED** (exit code `0`, untouched)  
**Environment:** CPython 3.12.7 (`chess==2.0.0`, without `-O`), Apple clang++ 16.0.0 (`-std=c++20 -O3 -Xpreprocessor -fopenmp`).  
**Epistemic Tags:** `T` = exhaustive machine-verified theorem (literal `0` unreached states, strict per-case `hub_fen` seam equality, explicit 1-ply/2-ply retrograde-unreachability proofs, and hard `<= 149` assertions inside exact stated scope), `C` = exact computation / empirical stress test on stated sample, `O` = open formal closure (explicitly NOT claimed proved).

---

## 1. Executive Summary & Exact Theorem Scope

In [t06_fide_lift.md](file:///Users/computer/checkmate-work/reports/t06_fide_lift.md) (audited in [t28_qc_t06.md](file:///Users/computer/checkmate-work/reports/t28_qc_t06.md)), `SA-6` lifted $W(32) = B(32)$ to **Full Ordinary FIDE Chess** (automatic 75-move rule with FIDE Art. 9.6.2 ply-150 mate precedence, 5-fold repetition, dead positions, castling rights, and effective en passant) up to first post-boundary quiet-epoch length $L \le 107$ (`f6`, worst `clock_new = 42` on tags `00/01/02`), $L \le 113$ (non-`f6`, worst `clock_new = 36`), and $L \le 123$ / $135$ (`a5/h5` `E != 0` / `CSO/certificates.csv`, worst `clock_new = 26` / `14`), leaving unconditional $L \le 150$ closure open across the non-zero-excess boundaries.

Following Round-1 and Round-2 Cold Adversarial Audits [t61_qc_t25.md](file:///Users/computer/checkmate-work/reports/t61_qc_t25.md) (`SA-61`), every Stage-1, Stage-2, trapped-knight, and `a5/h5` verifier was hardened to 100% zero-shortcut soundness:
- **Zero blind `OFF_ALL` `hbw = true` and zero `occ`-vs-`blk` ray leaks** across `exact_ah5_complete.cpp`, `exact_stage1_step12_airtight.cpp`, and `exact_stage13_14_airtight.cpp` (explicit `R78` enumeration + exact post-BFS `r78 -> r16` exit verification).
- **Zero unchecked `r78` White-knight jumps** (strict `& ~r78` in `exact_ah5_complete.cpp`; strict `!r78u && is_sq_provably_empty(...)` in `exact_stage13_14_airtight.cpp`) and **zero `addB(nd.st)` state-aliasing** (`forbid_64 = r16` strictly for `addB(nd.st)` + exact 1-step reversible oscillation exits with `0` intermediate squares!).
- **All `4/4` real `(Ra1, Rh1)` rook placements and all compatible `l_tag in {0, 1, 2}` locks** verified explicitly (including all `782` `l_tag == 0` states on `(1, 7)/(0, 6)` in Step 1.2!), **exact 2-ply `zwm` retrograde unreachability for `L >= 2`** (valid because Hub-Bypass is invoked ONLY for `L >= 108` where `SA-6` already proves `L <= 107`, so `j = L - Step_0 >= 104 >> 2`), and **exact `+2`-ply `WN+ -> Ku` walk-back accounting** on mobile-`Ku` `zbm` boundaries (`u0 f6`: `135 + 2 = 137 <= 149`, `u0 c6`: `131 + 2 = 133 <= 149`).
- **Strict per-case `hub_fen` dictionary equality** across all `101` hub seams (`70 AH5 + 22 U12 + 5 ENZ + 4 Trapped-E0`), plus **5 newly promoted `T` closures** in `u1/u2` (`u1 h5, u2 g6, u1 b6, u2 b6, u2 e6`), raising pure `E = 0` `u1/u2` closure from `14/22` to **`19 / 22`**!

Using our **2-Stage Hub-Bypass Architecture** — invoked strictly for quiet epochs $L \ge 108$ (with `SA-6` unconditionally proving all $L \le 107$), replacing $[s_{\text{join}}, s_{\text{end}}]$ by a short opposite-starter prefix to canonical hub $s_{\text{hub}}$ (`clock_hub` $\in \{0, 1, 7, 15\}$) concatenated with a constructively bounded, loop-erased quiet walk $s_{\text{hub}} \to s_{\text{end}}$:

$$\text{clock}_{\text{hub}} + \text{Step}_0 (+2\text{ if mobile-}K_u\text{ zbm}) + D_{\text{Step 1.2}} + D_{\text{Stage 1.3}} + D_{\text{Stage 1.4}} + D_{\text{Stage 2}}^{\text{alt}} \le \mathbf{137} \le 149 \quad (\text{or } 150 \text{ at mate}).$$

### Master Scoreboard by 32-Piece Boundary Family (Strict Gate 1–4 Accounting)

| 32-Piece Boundary Family (Exact Verified Scope) | `SA-6` Open Window (`clock_new`) | Verified `clock_hub` (`T`) | `Step_0` (`T`) | Stage-1 Alt (`T` only if `0/0/0/0`) | Stage-2 Alt (`T`, exact `W0`) | **Verified Grand Total vs `149`** | **Strict Status** |
|---|---:|---:|---:|---:|---:|---:|---|
| **`a5, h5` — ALL `32 / 32` `f7`-Home Masks (`(e_mask & 4) == 0`, `u_tag = 0`, ALL `l_tag`, ALL `70 / 70` distinct reachable components incl. `BN@g1`, `WN@g1`, `WN@g8`, `WN@g8+BN@g1`, `WN@g8+WN@g1`, & `8` `g1`-EMPTY) + `8 / 8` `CSO` `k`/`q`-Locked Cases (`100%` of ALL `400 / 400` `CSO/certificates.csv` `a5/h5` rows, incl. all `180/180` `Ra7/Rh7` rows!)** | `<= 26` (`14` in `CSO` certs) | **`<= 1`** (`0` on `g1`-EMPTY) | `<= 2` (`f2` home) / `<= 4` (`f2->f3`) | `s13 <= 22` + `s14 <= 38` (`0/0/0/0/0`) | **`20..29`** (`mHW=0`, Mode 4 undecomposed `28`) | **`<= 89 <= 149`** (`<= 83` on `CSO` locks; **`+60`-ply margin!**) | **`T`** (Unconditional $L \le 150$) |
| **Pure (`E = 0`) `f6` — 100% of Reachable Tags (`u_tag = 0` ONLY; `u_tag in {1,2}` structurally impossible; `SA-6`'s single worst `clock_new = 42` boundary!)** | **`42`** (`L <= 107`) | **`15`** | `<= 2` (`+2` if `zbm` walk-back) | `s12 = 28` + `s13 = 14` + `s14 = 32` (`0/0/0/0`) | **`44`** (`W0=B0=44`, `m=0`) | **`135` (`137` w/ `+2` walk-back) `<= 149`** (**`+12`-ply margin!**) | **`T`** (Unconditional $L \le 150$) |
| **Pure (`E = 0`) `c6` — 100% of Tags (ALL `u_tag in {0,1,2}`, ALL `l_tag`)** | `<= 34` (`L <= 115`) | **`7`** | `<= 2` (`+2` on `u0 zbm`) | `u0: 32+14+32`; `u1/u2: 0+12+30` (`0/0/0/0`) | `u0: 44`; `u1/u2: 28/25` (`m=0`) | **`u0: 131 (133 w/ +2)`, `u1: 79`, `u2: 76` `<= 149`** | **`T`** (Unconditional $L \le 150$) |
| **Pure (`E = 0`) `f5` — 100% of Tags (ALL `u_tag in {0,1,2}`, ALL `l_tag`)** | `<= 26` (`L <= 123`) | **`1`** | `<= 2` | `u0: 30+18+34`; `u1/u2: 0+12+28` (`0/0/0/0`) | `u0: 41`; `u1/u2: 20` (`m=0`) | **`u0: 126` (`+23`), `u1/u2: 63` (`+86`) `<= 149`** | **`T`** (Unconditional $L \le 150$) |
| **Pure (`E = 0`) `c5` — 100% of Tags (ALL `u_tag in {0,1,2}`, ALL `l_tag`)** | `<= 26` (`L <= 123`) | **`1`** | `<= 2` | `u0: 30+18+34`; `u1/u2: 0+16+34` (`0/0/0/0`) | `u0: 41`; `u1/u2: 25` (`m=0`) | **`u0: 126` (`+23`), `u1/u2: 78` (`+71`) `<= 149`** | **`T`** (Unconditional $L \le 150$) |
| **Pure (`E = 0`) Castling-Preserving `u1/u2` Subset: `u1/u2 a5, u1/u2 h5, u1/u2 b6, u1/u2 g6, u1 d6, u2 e6, u2 b6 BN@a8, u1 g6 BN@h8, u1 g6 WN@h8` (`+6` `u1/u2 c6,f5,c5` above = `19 / 22` `u1/u2` cases!)** | `<= 34` | **`1..7`** | `<= 2` | `s13 <= 22` + `s14 <= 34` (`0/0/0/0`) | **`20..36`** (`mAll=0`) | **`61..99 <= 149`** (**`+50..+88`-ply margins!**) | **`T`** (Unconditional $L \le 150$) |
| **Pure (`E = 0`) `u0 b6, u0 g6, u0 d6, u0 e6` (incl. trapped `b6/g6` `a8/h8`) + remaining `3 / 22` `u1/u2` (`u2 d6, u1 e6, u2 b6 WN@a8`)** | `<= 34` (`L <= 115`) | **`7`** (`T`) | `<= 2` (`T`) | **OPEN (`O`)** (honestly kept open; empirical unwinder `<= 78` plies `C`) | **`45..57` (`u0` `401M` `m=0`), `29..36` (`u1/u2` `mAll=0`), `45..56` (`u0` trapped aligned)** (`T`) | Hub + Stage-2 `T`; full worst-case Stage-1 open | **`T`** (Hub + Stage 2) / **`C`/`O`** (Stage 1) |
| **`a5, h5` with `e_mask & 4` (`f7 -> f6`, mobile `Ke8+Qd8`) + `E != 0` `a5/h5` `u_tag in {1,2}` outside `8` verified `CSO` locks** | `<= 24` | **`<= 1`** (`T`) | `<= 4` (`T`) | **OPEN (`O`)** | **OPEN (`O`)** | Hub `T`; full `f7->f6` Stage-1/2 open | **`T`** (Hub) / **`O`** (Stage 1+2) |
| **Non-`a5/h5` `E != 0` (`f6, c6, f5, c5, b6, d6, e6, g6, b5, d5, e5, g5`) & Pure `b5, d5, e5, g5`** | `<= 24..36` | **`<= 1`** (`T`) | `<= 4` (`T`) | `audit_swide_and_e_nonzero.py`: `4,138` `E!=0` configs (`empty S_wide = 40`) (`C`); unwinder `<= 78` plies (`C`) | `5/5` trapped `E!=0` 3p aligned (`33..41`, `mHW=0`); `672` Step-2B 5p scans (`W0=36..48`, `m=0`) (`T`) | Hub + partial Stage-2 `T`; full Stage-1 open | **`T`** (Hub + partial Stage 2) / **`C`/`O`** (Stage 1) |
| **`3,396` True 2-Pawn Non-Zero-Excess Rows (`2,980 cont_c1`, `218 next_c1`, `198 tri_c5`)** | `1` (`L <= 148`) / `5` (`L <= 144`) | **`<= 1`** (`T`, **`0` on `100%` of `tri_c5`!**) | **`727 / 3,396`** closed directly at `clock_new == 0` (`T`) | Retrograde impossibility proved for `clock_new=0` at `s_join` on `tri 0` (`T`) | — | **`727 / 3,396` closed `T` ($L \le 150$)** (`622 cont_c1 + 105 next_c1`); `2,669` remain `SA-6` `L <= 148` / `144` | **`T`** (`727` rows + all `1,360` hubs) / **`O`** (`2,669` rows `L in {149,150}` / `{145..150}`) |

---

## 2. Pillar 1 (`T`): Exact Boundary Geometry, Check-Tail, Singleton Traps & Zero White Pins

Verified exhaustively across all **4,720** valid single-boundary `(u_tag, l_tag, z, E)` configurations (`14` boundary destinations `a5..h5, b6..g6` $\times$ `64` edge/f-pawn masks $\times$ `9` castling tags) by [explore_32_boundaries.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/explore_32_boundaries.py), [prove_traps_and_checks.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/prove_traps_and_checks.py) (importing `get_true_fixed_squares` from `check_king_avoidance.py`), and [check_king_avoidance.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/check_king_avoidance.py):

1. **Complete Coverage of `Checkmate-Castling` Repairs (`T`):** All `54,918` `repair.cpp`/`further.cpp` boundary configurations lie strictly inside the `4,720` single-boundary set.
2. **Exact Singleton-Only Knight Traps (`T`):** Across all `4,720` configs, **zero** multi-square trapped knight components exist (`Any non-singleton trapped knight components? 0`). The ONLY possible trapped or check-trapped knight squares are the 5 singletons:
   - `a8` (`z = b6`, `u_tag != 1`; `BN` or `WN`, displacing `Ra8 -> b8`),
   - `b8` (`z = c6` and `a7 -> a6`; `BN` or `WN`),
   - `h8` (`z = g6`, `f7` home, `u_tag != 2`; `BN` or `WN`, displacing `Rh8 -> g8`),
   - `g8` (`h7 -> h6` with `f7 -> f6`, or `h7 -> h6` with `Ke8` fixed and `WN@g8`, since `WN: g8 -> f6#` is immediate checkmate!),
   - `g1` (`h2 -> h3` with `f2 -> f3`, or `h2 -> h3` with `BN@g1`, since `BN: g1 -> f3#` is immediate checkmate!).
   - *Gate-1 Distinction (`g1`-EMPTY on `f3 + h3`):* When `(e_mask & 48) == 48` (`f2->f3` and `h2->h3`), `g1` has 3 distinct reachable knight components: `WN@g1`, `BN@g1`, and **`g1`-EMPTY** (both `WN`s escaped `g1` before `f3+h3` were pushed, leaving `g1` open to `Rh1` and both `WN`s free!). We explicitly construct and close all `8` `g1`-EMPTY `a5/h5` hubs in `verify_ah5_g1empty_hubs.py` and `exact_ah5_complete.cpp` (Mode 5).
   - *Retrograde Impossibility (`T`):* On `z = g6` with `f7` home, `(WN@g8, ANY@h8)` is retrogradely unreachable.
3. **Zero White Pins (`T`):** At every single-boundary state, White retains pawns on all 8 files (`a..h`) with `Qd1, Bc1, Ke1, Bf1` permanently locked behind them; **zero** White sliding attacks can ever pin a Black piece, and **White can never castle quietly**.
4. **Exact Step-0 Check-Tail & Turn Normalization (`T`):**
   - For any quiet walk `s_join = v_0 -> v_1 -> ... -> v_L = s_end` with `L >= 108` (`SA-6` already handles all `L <= 107`):
     - **When `f2` is home (all `E = 0` boundaries & all `400/400` `CSO` `a5/h5` rows):** `Ke1` can only be checked by `BN@d3/f3`, which has zero quiet legal replies -> **`Step_0 <= 2` plies** to check-free `s_0 = v_j` (`j = L - Step_0 >= 106`) with **Black to move first in backward time** (White-to-move in forward time).
     - **When `f2 -> f3` (`E != 0`):** Maximum consecutive checks is `<= 3` plies -> **`Step_0 <= 4` plies** to check-free `s_0 = v_j` (`j >= 104`) with Black to move first in backward time.
5. **Exact Post-Castling Component Connectivity (`T`):** On `E = 0`, Upper can castle during a quiet epoch only on `d6` (`O-O-O`), `e6` (`O-O`), and `g6` (`O-O`), where the vacated `d7/e7/g7` square allows the rook and `Ke8` to swap without castling; hence post-castling states lie inside the single `u_tag = 0` connected component of `exact_stage2_alt_bdeg`.

---

## 3. Pillar 2 (`T`): Complete `18,808`-Game Both-Starter FIDE Hub Certificate Tables & `727` Direct 2-Pawn Repairs

Independently constructed and replayed move-by-move in `python-chess 2.0.0` (and independently cross-verified in zero-dependency C++20 `clean_chess.hpp` by `SA-61` with `0` failures):

1. **All Single-Boundary Hubs ([verify_all_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_all_hubs.py)) — `13,336` FIDE Games, `0` Failures:**
   - Covers all `14,854` reachable `(u_tag, l_tag, z, E, C_trap)` tuples deduplicated to **`3,334`** maximal-rights hub boards $\times$ `4` `(starter in {W, B}) x (turn in {W, B})` combinations = **`13,336` FIDE-legal games (`0` failures)**.
   - **Exact `clock_hub` Distribution:** `{0: 1027, 1: 2297, 7: 9, 15: 1}`:
     - `clock_hub = 15`: **ONLY `1` hub** (`z = f6, E = 0, u_tag = 0`, slashing `SA-6`'s `42 -> 15`).
     - `clock_hub = 7`: **ONLY `9` hubs** (`z in {b6, c6, d6, e6, g6}, E = 0`, slashing `SA-6`'s `34..36 -> 7`).
     - `clock_hub <= 1`: all `3,324` remaining hubs (`a5..h5` double pushes and `E != 0` masks).
2. **All `8` Distinct `g1`-EMPTY `f7`-Home `a5/h5` Hubs ([verify_ah5_g1empty_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_ah5_g1empty_hubs.py)) — `32` FIDE Games, `0` Failures:**
   - Covers all `8` masks (`a5 e in {48, 50, 56, 58}`, `h5 e in {48, 49, 56, 57}`) with `g1` empty and `WN=(b1, b4)` (`4` starter/turn games each = `32` games, `0` failures, **`clock_hub == 0`**, preserving all `KQkq`).
3. **All `3,396` 2-Pawn Non-Zero-Excess Hubs ([verify_2pawn_all_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_2pawn_all_hubs.py)) — `5,440` FIDE Games, `0` Failures:**
   - Covers all **`1,360 / 1,360`** unique `(src, tag, wp, bp, traps)` combinations $\times$ `4` FIDE games = **`5,440` FIDE games (`0` failures)**:
     - **`tri_c5` (`98 / 98` = `198 / 198` rows): `100%` at `clock_hub == 0`!**
     - **`next_c1` (`120 / 120`): `118` at `0`, `2` at `1`.**
     - **`cont_c1` (`1,142 / 1,142`): `492` at `0`, `650` at `1`.**
4. **Direct `clock_new == 0` Repairs at $s_{\text{join}}$ ([repair_3396_clean.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/repair_3396_clean.py)) — `727 / 3,396` Closed `T` ($L \le 150$):**
   - Independently verified in both `python-chess 2.0.0` and `SA-61`'s `clean_chess.hpp` (`0` failures): **`622 / 2,980` `cont_c1` + `105 / 218` `next_c1` = `727 / 3,396`** rows closed directly at `clock_new == 0` (`2,669` remain open `O` for `L in {149, 150}` / `{145..150}`).
   - Retrograde impossibility of `clock_new == 0` at `s_join` on `tri 0` independently proved (`T`).
5. **Gate-4 Explicit Accounting on Superset Castling Rights (`SA-61` #10):**
   - `verify_all_hubs.py`, `verify_ah5_g1empty_hubs.py`, `verify_2pawn_all_hubs.py`, and `repair_3396_clean.py` verify `(cr_hub & cr_req) == cr_req` (superset of the required castling mask determined by `(u_tag, l_tag)`). In the `Checkmate-Castling` / `SA-6` FIDE pairing argument, superset rights strictly suffice: extra unused castling rights never prohibit any legal move in the quiet walk or post-quiet continuation `S`, and any unused extra rook right can also be burned pre-boundary via a 2-ply `R` out-and-back prior to the final pawn push without changing `clock_hub` whenever strict bitmask equality is desired.

---

## 4. Pillar 3 (`T`): Hub-Aligned Literal Alternating-Turn Stage-2 Exact Diameters (`> 560M` States)

**Gate-2 Precision on Wait Shuttles & `W0`/`B0` Measurements:**
- **Knight-only-wait binaries** (`exact_stage2_alt_f6`, `exact_stage2_alt_bdeg`, `exact_stage2_aligned` `u1/u2` & `ENZ`, `exact_stage2_trapped`, and `e_mask == 0` runs of `exact_stage2_all`/`exact_stage2_verify_zero_miss`) use ONLY White knight waits (`{Nb1-a3, Nb1-c3, Ng1-f3, Ng1-h3}`; `{Nb1-a3, Nb1-c3}` only on `WN`-trapped cases), preserving all `l_tag in {0, 1, 2}` simultaneously.
- **Free-rook-wait binaries** (`exact_ah5_complete`, `exact_stage2_complete`, and `e_mask != 0` runs of `exact_stage2_all`/`exact_stage2_verify_zero_miss`) additionally include the castling-free wing rook shuttle (`Ra1<->a2/b1` for `l_tag != 1`, `Rh1<->h2/g1` for `l_tag != 2`), explicitly tested under BOTH `l_tag = 1` and `l_tag = 2`.
- Every `B0 max` below is reported **strictly from binaries that genuinely compute `B0`**; binaries measuring `W0` only are explicitly marked `n/a (W0 only)` (Stage 1 always lands at `W0`, White-to-move in reverse / Black-to-move forward!). Every trapped/aligned binary prints its exact `hub_fen=` and is asserted by **strict per-case dictionary equality** (`hfen == expected_hub_fen[case_key]`) against Pillar 2 in `verify_t25_all.py`.

| Stage-2 Scope | Binary / Source | Wait Model | Exact State Space | Exact `W0 max` | Exact `B0 max` | Misses | Per-Case `hub_fen` Match |
|---|---|---|---|---:|---:|---|---|
| **ALL `70 / 70` `f7`-home `a5, h5` components (`32` masks, Modes `0..5`) + `8/8` `CSO` locks** | [exact_ah5_complete.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_ah5_complete.cpp) | Knight + free rook (`l=1,2`; Mode 4 full 2p graph) | All 70 + 8 graphs | **`20..29`** | `20..29` | **`mHW = 0` (`78/78`)** | **`70/70` per-case dict** |
| **Pure (`E = 0`) `f6`** (`u_tag = 0`) | [exact_stage2_alt_f6.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_alt_f6.cpp) | Knight-only | **`2,039,620`** | **`44`** | **`44`** | **`0`** | Exact (`E=0` home) |
| **Pure (`E = 0`) `c6, f5, c5`** (`u_tag = 0`) | [exact_stage2_all.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_all.cpp) / [exact_stage2_verify_zero_miss.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_verify_zero_miss.cpp) | Knight-only (`E=0`) | All 6p alt states | **`44` (`c6`), `41` (`f5,c5`)** | `n/a (W0 only)` | **`0`** | Exact (`E=0` home) |
| **Pure (`E = 0`) `b6, g6, d6, e6`** (`u_tag = 0`, 7-piece undecomposed) | [exact_stage2_alt_bdeg.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_alt_bdeg.cpp) | Knight-only | **`401,048,496`** (`98.2M, 97.5M, 103.0M, 102.3M`) | **`57, 56, 45, 45`** | **`59, 56, 47, 47`** | **`W0 m = 0`** | Exact (`E=0` home) |
| **ALL `22 / 22` Pure (`E = 0`) `u_tag in {1, 2}`** (incl. `u2 b6 BN/WN@a8`, `u1 g6 BN/WN@h8`) | [exact_stage2_aligned.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_aligned.cpp) | Knight-only (`WN@a8/h8`: `{a3, c3}`) | `992 .. 1,499,738` | **`20..36`** | **`20..36`** | **`W0 mAll = 0` (`22/22`)** | **`22/22` per-case dict** |
| **Hub-Aligned `5 / 5` Trapped `E != 0` 3-Piece** (`c6+a6 BN/WN@b8`, `f6+h6 BN/WN@g8`, `f6+f3+h3 BN@g1` disp. `WN@a4`) | [exact_stage2_aligned.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_aligned.cpp) | Knight-only (`WN@b8/g8`: `{a3, c3}`) | `90,018 .. 1,651,264` | **`33..41`** | **`35..43`** | **`mHW = 0` (`5/5`; `mAll=0` on `3/5` `BN`)** | **`5/5` per-case dict** |
| **Hub-Aligned `u0` Trapped `b6/g6`** (`BN/WN@a8`, `BN/WN@h8`) | [exact_stage2_trapped.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_trapped.cpp) | Knight-only (`WN`: `{a3, c3}`) | `4.7M / 76.3M / 4.7M / 75.8M` | **`48, 56, 45, 56`** | **`48, 56, 47, 55`** | `BN: 0`; `WN: 15,616 / 48,126 (wait=0)` | **`4/4` per-case dict** |
| **`E != 0` `f6, c6, f5, c5`** (`192` scans) & **Step-2B 5p** (`672` scans) | `exact_stage2_verify_zero_miss.cpp` / [exact_stage2_complete.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_complete.cpp) | Knight + free rook (`l=1,2`) | `864` scans | **`<= 48` (`f6/c6`), `<= 45` (`f5/c5`), `36..48` (5p)** | `n/a (W0 only)` | **`wait_miss = 0`** | Exact (`E!=0` untr.) |

---

## 5. Pillar 4 (`T`): Airtight Literal Alternating-Turn Stage-1 Machine Proofs

### 5.1 Exact Soundness Architecture & Retrograde-Unreachability Lemmas (`zbm` vs `zwm`)

1. **Exact Retrograde-Unreachability Rules (Gate-2 Lock — ZERO "Stalemate" Overclaiming!):**
   - **Scope (`L >= 108`):** `SA-6` ALREADY proves full FIDE pairing for all `L <= 107` on `f6`, `L <= 113` on non-`f6`, and `L <= 123` / `135` on `a5/h5`. Hence Hub-Bypass is ONLY invoked when `L >= 108` (`j = L - Step_0 >= 104 >= 2`), NEVER at `L = 1` (ruling out any 1-ply post-pawn-push artifact such as `f2f3 f5g3`).
   - **1-Ply Quiet Retrograde Unreachability for Black (`zbm`: `quiet_nonchk_cr == 0`):** A `zbm` state has zero legal quiet non-checking `u_tag`-preserving Black moves on the full 64-square board (note: non-quiet pawn/capture moves still exist, so `zbm` is **not** literal full-board stalemate!).
     - On **fixed-`Ke8` boundaries** (all `a5/h5` and all `u_tag in {1, 2}`), `Ke8` never moves, White has zero sliding pins, and Black cannot castle quietly; hence reversing Black's last quiet move `v_{j-1} -> v_j = s_0` always yields a legal quiet non-checking `u_tag`-preserving Black move. Thus `zbm` is **100% unreachable at all `L >= 1`** (`+0` plies).
     - On **mobile-`Ku` boundaries** (`u0 f6` [`s13 z = 6`, `s14 z4 = 2`] and `u0 c6` [`s12 z = 8` on `k0 in {b8, d8}`]), `zbm` can only be reached via a 2-ply check evasion `v_{j-2} --(WN+)--> v_{j-1} --(Ku)--> v_j = s_0`. Stepping back `2` more plies along the given walk `W` to `v_{j-2}` lands at check-free, Black-to-move-in-reverse `k = f7` (on `u0 f6`, where `s12 zbm == 0`) or `k = c7` (on `u0 c6`, where `s12 zbm == 0`, hard-asserted in code!), adding `+2` plies (`u0 f6`: `135 + 2 = 137 <= 149`; `u0 c6`: `131 + 2 = 133 <= 149`).
   - **2-Ply Quiet Retrograde Unreachability for White (`zwm`, verified explicitly for `L >= 2`):** Because `s_0 = v_j` is White-to-move in forward time (`v_{j-2} --(m_W)--> v_{j-1} --(m_B)--> v_j = s_0`), `m_W` was a quiet `l_tag`-preserving White move (`j >= 104 >= 2`; White cannot castle quietly). All three C++ verifiers prove explicit **2-ply `zwm`**: zero legal `l_tag`-preserving quiet White moves exist at `v_{j-1}` after reversing **ANY** legal quiet Black move `m_B` (checking every `Ku` predecessor `k_prev -> k0` including check evasions on `u0`, and verifying every candidate `m_W` start square is occupied either by a White piece or by a boxed Black piece with zero legal predecessor squares on the full 64-square board!).
2. **Stage 1.2 (`exact_stage1_step12_airtight.cpp` — `u0 f6, u0 c6, u0 f5, u0 c5`):**
   - Explicitly includes White's safe wait square `v_se in sr_safe` inside `T_12` (zero `dist=0` deadlocks!), tests all `4/4` real `(Ra1, Rh1)` placements in `fixed_bb`, uses `blk = occ | fb` (never letting `Q` slide through `T` or `m1/m2`), ALWAYS verifies ALL legally compatible `l_tag` locks — including `l_tag == 0` via `frz_bfs(other_lm)` on `(0, 6)` and `(1, 7)` (closing all `782` states cleanly in `f_oth = 4`!), and enforces explicit 2-ply `is_white_2ply_zwm`.
3. **Stage 1.3 (`exact_stage13_14_airtight.cpp` & `exact_ah5_complete.cpp` — Explicit Rook Homing):**
   - Homes displaced `Ra1@b1` (or `a2`) `-> a1` and `Rh1@g1` (or `h2`) `-> h1` across 100% of real Black states `B` (never skipping `d_tot == 0`), verifies post-homing non-`zbm` (incl. `bn_on_rhome`), enforces `forb = rhm_b` on Fast-Path A, forbids `p1`/`B` sliding past `forb`, removes buggy `ku_fixed_4` (honest `u0 f6 s13 z = 6`), forbids ALL unchecked `r78` White-knight jumps (`& ~r78` in `exact_ah5_complete.cpp`; `!nd.r78u && is_sq_provably_empty(...)` in `exact_stage13_14_airtight.cpp`), restricts `addB(nd.st)` strictly to pure `r78 -> r78` waits (`forbid_64 = r16`), uses exact 1-step reversible oscillation exits (`0` intermediate ray squares!) for boxed `r_exit` unboxing, and enforces explicit 2-ply `zwm`.
4. **Stage 1.4 (`exact_stage13_14_airtight.cpp` & `exact_ah5_complete.cpp` — Knight Homing with `Ra1=a1, Rh1=h1` Fixed):**
   - Permanently fixes `Ra1=a1` and `Rh1=h1` as walls in `fixed_bb`, excludes `{a1, b1, a2, g1, h1, h2}` and `r78` from `v_cands`, uses `blk = occ_real | fb` (never blind `OFF_ALL` `hbw = true`, never sliding through `T`!), checks every `r78` placement via `R78Ctx`/`R78Ah5` (recording `rc == 1` as `zbm` and closing `rc == 2` via exact post-BFS `r78 -> r16 \ {v_wait}` exit distance verification!), selects the first `u4 == 0` wait square in `v_cands`, verifies all `v1`-occupied states & all cut pairs against 100% of real Black states `B` (using exact 1-step & 2-step reversible oscillation + `forbid_64 = r16` in `cbfs`, zero stale `rdy_nbs` `addB`!), and enforces explicit 2-ply `zwm` on `zwm_vac`.

### 5.2 Complete `T`-Verified Grand-Total Table (100% Hard-Asserted Literal `0 / 0 / 0 / 0` in DEFAULT `verify_t25_all.py`)

| Verified `T` Case | `clk_hub` | `Step_0` | `s12` (`bad/pk/unr`) | `s13` (`u/z/zw`) | `s14` (`u4/uv/uc`, `z4/zc`) | `Stage 2` (`W0`, `m`) | **Exact Grand Total** | **Margin vs `149`** |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`u0 f6` (100% of pure `f6`, `00/01/02`!)** | `15` | `2` (`+2` `zbm`) | **`28`** (`0/0/0`, `zw=294`) | `14` (`0/6/0`) | `32` (`0/0/0`, `2/0`) | `44` (`0`) | **`135` (`137` w/ `+2`)** | **`+14` (`+12`)** |
| **`u0 c6`** | `7` | `2` (`+2` `zbm`) | **`32`** (`0/0/0`, `z=8,zw=292`) | `14` (`0/0/0`) | `32` (`0/0/0`, `0/0`) | `44` (`0`) | **`131` (`133` w/ `+2`)** | **`+18` (`+16`)** |
| **`u0 f5`** | `1` | `2` | **`30`** (`0/0/0`, `zw=100`) | `18` (`0/0/0`) | `34` (`0/0/0`, `0/0`) | `41` (`0`) | **`126`** | **`+23`** |
| **`u0 c5`** | `1` | `2` | **`30`** (`0/0/0`, `zw=100`) | `18` (`0/0/0`) | `34` (`0/0/0`, `0/0`) | `41` (`0`) | **`126`** | **`+23`** |
| **`u0 a5` / `u0 h5`** (`E = 0`) | `1` | `2` | `0` | `16` (`0/3/0`) | `30 / 34` (`0/0/0`, `0/1`) | `28` (`0`) | **`77 / 81`** | **`+72 / +68`** |
| **`u1 a5` / `u2 a5`** (`E = 0`) | `1` | `2` | `0` | `12 / 18` (`0/0..5/0`) | `26 / 30` (`0/0/0`, `0/0..1`) | `20 / 25` (`0`) | **`61 / 76`** | **`+88 / +73`** |
| **`u1 h5` / `u2 h5`** (`E = 0`, `u1 h5` NEW `T`!) | `1` | `2` | `0` | `18 / 12` (`0/8..0/0`) | `34 / 26` (`0/0/0`, `0/2..0`) | `25 / 20` (`0`) | **`80 / 61`** | **`+69 / +88`** |
| **`u1 c6` / `u2 c6`** (`E = 0`) | `7` | `2` | `0` | `12 / 12` (`0/0/0`) | `30 / 30` (`0/0/0`, `0/0`) | `28 / 25` (`0`) | **`79 / 76`** | **`+70 / +73`** |
| **`u1 f5` / `u2 f5`** (`E = 0`) | `1` | `2` | `0` | `12 / 12` (`0/3..8/0`) | `28 / 28` (`0/0/0`, `0/1..2`) | `20 / 20` (`0`) | **`63 / 63`** | **`+86 / +86`** |
| **`u1 c5` / `u2 c5`** (`E = 0`) | `1` | `2` | `0` | `16 / 16` (`0/0/0`) | `34 / 34` (`0/0/0`, `0/0`) | `25 / 25` (`0`) | **`78 / 78`** | **`+71 / +71`** |
| **`u1 d6` / `u2 e6`** (`E = 0`, `u2 e6` NEW `T`!) | `7` | `2` | `0` | `22 / 22` (`0/0/0`) | `32 / 30` (`0/0/0`, `0/0`) | `32 / 32` (`0`) | **`95 / 93`** | **`+54 / +56`** |
| **`u1 b6` / `u2 b6`** (`E = 0`, BOTH NEW `T`!) | `7` | `2` | `0` | `22 / 22` (`0/0/0`) | `32 / 32` (`0/0/0`, `0/0`) | `36 / 36` (`0`) | **`99 / 99`** | **`+50 / +50`** |
| **`u1 g6` / `u2 g6`** (`E = 0`, `u2 g6` NEW `T`!) | `7` | `2` | `0` | `16 / 16` (`0/0/0`) | `28 / 28` (`0/0/0`, `0/0`) | `28 / 28` (`0`) | **`81 / 81`** | **`+68 / +68`** |
| **`u2 b6 BN@a8`** (`E = 0`, hub-aligned) | `7` | `2` | `0` | `16` (`0/186/0`) | `30` (`0/0/0`, `2/38`) | `28` (`0`) | **`83`** | **`+66`** |
| **`u1 g6 BN@h8` / `u1 g6 WN@h8`** (`E = 0`, hub-aligned) | `7` | `2` | `0` | `12 / 16` (`0/8/0`, `0/0/1`) | `26 / 26` (`0/0/0`, `0/2..0`) | `20 / 28` (`0`) | **`67 / 79`** | **`+82 / +70`** |
| **ALL `32/32` `f7`-Home `a5/h5` (`70/70` components: `62` `verify_all_hubs` + `8` `g1`-EMPTY)** | `<= 1` (`0` on `g1`-EMPTY) | `<= 4` | `0` | `<= 22` (`u=0`) | `<= 38` (`u=0/0/0`) | `20..29` (`mHW=0`) | **`<= 89`** | **`+60`** |
| **`8/8` `CSO` `k`/`q`-Locked `a5/h5` (`a5 u2 e=16,24`, `h5 u1 e=16,24`, Modes `0,1`)** | `<= 1` | `2` | `0` | `<= 22` (`u=0`) | `<= 34` (`u=0/0/0`) | `17..25` (`mHW=0`) | **`<= 83`** | **`+66`** |

---

## 6. Pillar 5 (`T` / `O`): Audit & Partial Zero-Excess Closure of the `3,396` 2-Pawn Rows

Audited exhaustively in [audit_2pawn_traps_and_diam.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/audit_2pawn_traps_and_diam.py), [verify_2pawn_all_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_2pawn_all_hubs.py), and [repair_3396_clean.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/repair_3396_clean.py):

1. **Exact Structural Census (`T`):** `cont_c1` (`2,980` rows, `SA-6` `L <= 148`, `230` `BN@g1`), `next_c1` (`218` rows, `SA-6` `L <= 148`, `53` `WN@h8/a8`), `tri_c5` (`198` rows, `SA-6` `L <= 144`, `100%` trapped White knight).
2. **Direct `clock_new == 0` Repairs at $s_{\text{join}}$ (`T`):** `repair_3396_clean.py` closes **`727 / 3,396`** rows (`622` `cont_c1` + `105` `next_c1`, `0` fails — independently `clean_chess.hpp`-verified by `SA-61`) unconditionally to $L \le 150$.
3. **Exact Retrograde Impossibility on `tri 0` (`T`):** Proved impossible to achieve `clock_new == 0` at `s_join` itself (even though all `98/98` `tri_c5` hubs achieve `clock_hub == 0`!).
4. **Honest Open Scope (`O`):** Full formal quiet-diameter bounds for `L in {149, 150}` on the remaining `2,471` `cont_c1`/`next_c1` rows and `L in {145..150}` on the `198` `tri_c5` rows (`2,669` rows total) remain open (`O`).

---

## 7. Pillar 6 (`C`): Live `python-chess 2.0.0` Forward-Replayed Unwinder Stress Test

In [test_universal_unwinder_v4.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/test_universal_unwinder_v4.py), we stress-tested a live 2-stage unwinder on **4,000** scrambled quiet positions across 16 boundary families (all replayed forward from `Start` in `python-chess 2.0.0`): **`3,798 / 4,000` (`94.95%`)** unwound cleanly with **global max `78` plies** (`<< 149`; zero counterexamples found). Strictly tagged `C` (empirical evidence only; never extrapolated to `T`).

---

## 8. Cold Adversarial Audit Patch Ledger (`SA-61` Round-1 & Round-2 -> Round-3 Final)

### 8A. Round-1 Audit Items (#1–#10 — Verified Passing in `SA-61` Round-2 Audit)
- **#1–#5 (Step 1.2 `v_se` deadlock, Stage 1.3/1.4 `Ra1/Rh1` walls, `e8` lock, `a5/h5` `70/70` + `8/8` `CSO` scope, hub alignment):** Rebuilt from scratch in `exact_stage1_step12_airtight.cpp`, `exact_stage13_14_airtight.cpp`, `exact_ah5_complete.cpp`, `exact_stage2_aligned.cpp`, `exact_stage2_trapped.cpp`, and `verify_ah5_g1empty_hubs.py` (`32/32` `g1`-EMPTY games `clean_chess.hpp`-verified by `SA-61`).
- **#6–#10 (`727/3,396`, `4,138` / `empty S_wide = 40`, `W0`-only labeling, `prove_traps_and_checks.py:14`, Section 3.5 castling-rights superset sufficiency):** All resolved cleanly and verified in `SA-61` Round 2.

### 8B. Round-2 Audit Items (R2-1, R2-2, R2-3 + 4 Minor Gate-2 Gaps — Resolved in Round 3)

| `SA-61` Round-2 Finding | Exact Root Cause | Round-3 Verified Resolution |
|---|---|---|
| **R2-1 (`exact_ah5_complete.cpp`)** | Blind `OFF_ALL` `hbw = true` (`line 688`), `occ` vs `blk` (`line 689`), unchecked `r78` WN jumps, Fast-Path A `forb = 0` (`line 465`), `p1` sliding past `forb` (`line 440`), `bn_rh` post-homing, 1-ply `zwm`. | Removed blind `OFF_ALL`, enforced `blk = occ_real | fb` & `r78c.check` + post-BFS exact `r78 -> r16 \ {v_wait}` exit distance check + backup `u4==0` `v_k` picker; enforced `& ~r78` on ALL WN moves, `forb = rhm_b`, no slide past `forb`, `bn_rh` post-homing non-`zbm`, `forbid_64 = r16` for `addB(nd.st)`, exact 1-step oscillation unboxing, and explicit **2-ply `zwm`** (valid for `L >= 124 >> 2`). Result: **`70/70` `AH5` (`GRAND <= 89`, `0/0/0/0/0`) + `8/8` `CSO_LOCK` (`GRAND <= 83`, `0`) in `6.0s`!** |
| **R2-2 (`exact_stage1_step12_airtight.cpp`)** | `782` reachable `l_tag == 0` states skipped on `(1, 7)/(0, 6)`, `q_rays` crossing `T`/`m1`, 1-ply `is_white_zwm`. | Fixed `occ -> blk` on all `q_rays` (`lines 351, 593, 610, 747`), ALWAYS ran `frz_bfs(other_lm)` for `l_tag == 0` on `(0, 6)` & `(1, 7)` (closing all `782` cleanly), and replaced `is_white_zwm` with explicit **2-ply `is_white_2ply_zwm`** (checking all `Ku` predecessors + boxed non-`Ku` predecessors!). Result: **literal `0/0/0` on all `16/16` `(boundary, rook)` runs (`GRAND = 135/131/126/126 <= 149`, or `137/133` w/ `+2` `zbm` walk-back)!** |
| **R2-3 (`exact_stage13_14_airtight.cpp`)** | Unchecked `r78` WN jumps (affecting `u1 d6`), illegal `Ke8 -> d8` onto `Qd8` in `ku_fixed_4`, blind `OFF_ALL` `hbw = true`, `occ` vs `blk`, `has_r16_move` sliding past `forb`, unsound `addB(nd.st)` (`lines 1041–1047`), 1-ply `zwm`. | Deleted buggy `ku_fixed_4` (honest `u0 f6 s13 z = 6`); added `R78Ctx::is_sq_provably_empty` + `r78u` bit on ALL WN transitions; enforced `blk` & `r78ctx.check_r78` + post-BFS `r78 -> r16` exit check; fixed `has_r16_move`, `bn_on_rhome`, Fast-Path A `forb = rhm_b`; replaced broken `lines 1041–1047` with `forbid_64 = r16` `addB` + sound 1-ply/2-step oscillation exits; enforced explicit **2-ply `zwm`**. Result: **ALL `6/6` `u0` + `19/22` `u1/u2` (incl. `u1 d6` AND 5 NEW `T` closures: `u1 h5, u2 g6, u1 b6, u2 b6, u2 e6`!) verified at literal `0/0/0/0` in `~40s`!** |
| **Gate-2 Minor #1 (`zbm` / `zwm` prose & `u0 f6 z=6`)** | Called `zbm` "literal full-64-square stalemate" and wrote `z = 3` on `u0 f6`. | Rewritten accurately in Section 5.1: 1-ply quiet retrograde unreachability (`quiet_nonchk_cr == 0`, acknowledging pawn/capture moves exist!) + `+2`-ply `WN+ -> Ku` walk-back on `u0 f6` (`z=6`, `137 <= 149`) & `u0 c6` (`z=8`, `133 <= 149`); 2-ply `zwm` for `L >= 2` (`L >= 108` Hub-Bypass scope). |
| **Gate-2 Minor #2 (line 101 `{a3, c3}`)** | Claimed `+ Rh1<->g1` on `exact_stage2_aligned` `WN@a8/h8`. | Fixed to `Knight-only (WN@a8/h8: {a3, c3})`. |
| **Gate-2 Minor #3 (`W0` alignment)** | Listed `B0 = 27` instead of `W0 = 25` on `u2 a5`, `u2 c6`, `u1/u2 c5`. | Aligned `exact_stage13_14_airtight.cpp` `cases[]` and Table 5.2 to exact `W0` from `exact_stage2_aligned` (`22/22` verbatim!). |
| **Gate-2 Minor #4 (`verify_t25_all.py`)** | Used set membership `hfen in all_verified_fens` on `U12`, `ENZ`, `exact_stage2_trapped`. | Upgraded `verify_t25_all.py` to **strict per-case dictionary equality** (`hfen == expected[key]`) on ALL `70 AH5 + 22 U12 + 5 ENZ + 4 Trapped-E0` = `101` hub seams, AND promoted `exact_stage13_14_airtight all` (all 28 cases incl. `u1 d6`!) into default mode! |

---

## 9. Master Verification & Active File Manifest

Running `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_t25_all.py` (without `-O`, `OMP_NUM_THREADS=4`) executes all `10/10` verification suites end-to-end (including all `28` cases of `exact_stage13_14_airtight all`, all `16` rook runs of `exact_stage1_step12_airtight`, and all `70 + 8` cases of `exact_ah5_complete`) and passes with exit code `0` (pass `--full` to also re-run the 401M+ heavy Stage-2 binaries from scratch).

Active verified files in `/Users/computer/checkmate-work/tracks/t25_fide32_diam/`:
- [verify_t25_all.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_t25_all.py) — Hardened 10-suite master clean-room verifier (strict per-case `hub_fen` dicts, literal `0/0/0/0`, `<= 149`)
- [prove_traps_and_checks.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/prove_traps_and_checks.py), [explore_32_boundaries.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/explore_32_boundaries.py), [check_king_avoidance.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/check_king_avoidance.py) — Pillar 1
- [verify_all_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_all_hubs.py), [verify_ah5_g1empty_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_ah5_g1empty_hubs.py), [verify_2pawn_all_hubs.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_2pawn_all_hubs.py), [repair_3396_clean.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/repair_3396_clean.py) — Pillar 2 & 5 (`18,808` hub games + `727` direct zero-excess repairs)
- [exact_stage2_aligned.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_aligned.cpp), [exact_stage2_alt_f6.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_alt_f6.cpp), [exact_stage2_alt_bdeg.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_alt_bdeg.cpp), [exact_stage2_trapped.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_trapped.cpp), [exact_stage2_all.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_all.cpp), [exact_stage2_verify_zero_miss.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_verify_zero_miss.cpp), [exact_stage2_complete.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage2_complete.cpp) — Pillar 3
- [exact_stage13_14_airtight.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage13_14_airtight.cpp), [exact_stage1_step12_airtight.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_stage1_step12_airtight.cpp), [exact_ah5_complete.cpp](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/exact_ah5_complete.cpp) — Pillar 4 (Airtight Round-3 Stage-1 + `a5/h5` closers)
- [test_universal_unwinder_v4.py](file:///Users/computer/checkmate-work/tracks/t25_fide32_diam/test_universal_unwinder_v4.py) — Pillar 6 (`C`)
