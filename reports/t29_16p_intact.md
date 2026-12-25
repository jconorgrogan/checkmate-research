# Track 29 (`SA-29`) Report: 100.000% Closure of ALL 30-Piece, 16-Pawn, 8-Intact-Pair Checkmates (`15⁸ = 2,562,890,625` Pawn Layouts)

**Track:** `t29_16p_intact`  
**Workspace:** `/Users/computer/checkmate-work/tracks/t29_16p_intact/`  
**Master Verifier:** [verify_t29.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/verify_t29.py) (run without `-O`, `assert __debug__`, **PASS in 73.0s, exit code 0**, all 8 independent verification gates cleared)  
**Scope / FIDE Clock Accounting (Gate 4):**
- **Legal Move Graph (omitting automatic 75-move and fivefold-repetition draws, exact convention of `Checkmate-31-Equality.md`, `Checkmate-47.md`, and `t07_30p_14to16.md`):** **100.000% PROVED PAIRED (`0` residuals)** across ALL 30-piece checkmates with 16 surviving pawns on their 8 original intact files (`a..h`, White below Black; `15⁸ = 2,562,890,625` pawn layouts).
- **FIDE Draw-Free Explicit Full Games:** Every newly constructed explicit full-game certificate from `chess.Board()` — all **`67,386`** full games closing the `83 / 83` `I-preD O×N` trapped-waiter positions ([close83.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close83.cert), `max halfmove_clock = 61`) and all **`12`** pre-$D$ `O-O` double-slider seed games ([oo_seeds.json](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/oo_seeds.json), `max halfmove_clock = 23`) — additionally satisfies `is_seventyfive_moves() == False` and `is_fivefold_repetition() == False` at every ply. The bulk C++ reachability graphs (`solve_pred_oo`, `solve_ds_postd_v2`) and inherited `s5` / `Checkmate-30-Proof` / `t07` graphs hold in the legal move graph without automatic draw clocks.

---

## 1. Main Theorem & Global Scoreboard Impact

> **Theorem (Complete 30-Piece 16-Pawn 8-Intact-Pair Parity).** In the legal chess move graph (with castling and en passant enforced, omitting automatic 75-move and fivefold-repetition draws), every legally reachable 30-piece checkmate in which all 16 pawns occupy their original files (`a..h`, White below Black) admits a legally reachable twin under rank reflection with color exchange (`J`).

Combined with cold-audited `SA-7` ([t07_30p_14to16.md](file:///Users/computer/checkmate-work/reports/t07_30p_14to16.md), signed off PASS by `SA-24` in [t24_qc_t07.md](file:///Users/computer/checkmate-work/reports/t24_qc_t07.md)), **every single bucket** of 30-piece 16-pawn 8-intact-pair histories is now **100.000% closed (`0` residuals)**:

| Exhaustive 30p 16-Pawn 8-Intact-Pair Bucket | Source | Scope Checked | **Residuals** |
|---|---|---|---:|
| Castling-free histories (`tag 00`) | `Checkmate-30-Proof` ($W_0(30)=B_0(30)$) | All `tag 00` histories | **`0`** |
| Straight boundary (44 branches) + `V1 ∈ {P, R, Bc, unres Bf, N×O}` | `Checkmate-32`, `Checkmate-31-Equality`, `t07` | All `814` + `1,198` branches | **`0`** |
| Branch II (`1,075` `pawn31` list) | `t07` + `SA-24` | All 8-intact branches | **`0`** |
| Branch III-postD (`wave4/late` boomerangs) | `t07` + `SA-24` (`boomerang356_paths.txt`) | `356 / 356` (`712` FIDE games) | **`0`** |
| Branch III-preD (`50` boomerang sweeps) | `t07` + `SA-24` (`prove_boomerang16_pred`) | `6,884,660 / 6,884,660` | **`0`** |
| Branch I-postD (`O×O` interruptions) | `t07` + `SA-24` (`s5, w5ucorner, w5c3, bishop`) | `156,217 / 156,217` | **`0`** |
| Branch I-preD `Bc` & unreserved `Bf` | `t07` + `SA-24` (`A_{-B}`, 64 step masks) | All 11 tags | **`0`** |
| Branch I-preD unreserved rooks (`NxR`) | `t07` + `SA-24` (`prove_ipred_nxr_oxp`) | `259,870,710 / 259,870,710` | **`0`** |
| Branch I-preD knights (`O×N`, 22 sweeps) | `t07` (`262,549,017`) + **`SA-29` (`83 / 83`)** | **`262,549,100 / 262,549,100`** (`67,386` FIDE games) | **`0`** |
| **Branch I-preD double sliders: pre-$D$ `O-O` (7 classes)** | **`SA-29` (`solve_pred_oo`)** | **`855,413,000 / 855,413,000`** (`12` FIDE seed games) | **`0`** |
| **Branch I-preD double sliders: post-$D$ (12 classes, 277 groups)** | **`SA-29` (`solve_ds_postd_v2` + replies + `5000.cert`)** | **`46,707,910,260 / 46,707,910,260`** (`15,343` gap witnesses) | **`0`** |
| **ALL 30-PIECE 16-PAWN 8-INTACT-PAIR CHECKMATES** | **COMPLETE** | **`15⁸ = 2,562,890,625` pawn layouts** | **`0`** |

*Remaining 16-pawn frontier:* Only the `178,637,906,250` **displaced** 16-pawn layouts (at least one `P×O` capture moving a pawn off its home file) remain open at 16 pawns.

---

## 2. Bottleneck 1 Closed: ALL `83 / 83` Real Trapped-Waiter `I-preD O×N` Positions

All `83` real trapped-waiter `I-preD O×N` positions from `t07_30p_14to16/ipred_on_nc443.txt` (`B02 L` [10], `B12 L` [8], `Q01 L` [15], `Q02 L` [10], `Q11 L` [12], `Q11 U` [12], `Q12 L` [8], `Q21 U` [8]) share a single structural obstruction: the capturing side traps the victim's lone surviving knight on `g8` (behind `h7-h6` and `Rh8-h7`) or `g1` (behind `h2-h3` and `Rh1-h2`) while pinning the victim's unreserved rook with its own two knights, leaving the victim to move with zero pre-$D$ reversible waiting moves.

**Closure Method ([close_83.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_83.py), [close83.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close83.cert)):**
- Every one of the `83` positions is expanded through its complete legal tag-preserving continuation tree (depth $\le 6$; checking `not is_checkmate()` and `not is_stalemate()` at every internal node).
- Every leaf terminates as one of:
  1. **`CAP` (`5,117` leaves):** A 3rd capture (`< 30` pieces, impossible for a 30-piece checkmate).
  2. **`CHK_FORCED` (`931` leaves):** Non-checkmate check where every legal tag-preserving counter-reply is a 3rd capture.
  3. **`JOIN` (`33,693` leaves = `67,386` full `chess.Board()` games):** An explicit, complete UCI suffix appended to `verify_seeds.py`'s directly verified 30-piece double-removal seeds `(Qd1/Bf1 + Nb1/Nb8, ALL 4 rights KQkq, both starters, both turns)` using constructive staging + trap tails (`0`-ply untrapped `h3h4/h6h5`, `1`-ply `h7h6/h2h3`, `2`-ply corner-guard trap, `3`-ply `[h7h6, lone_step, Rh8h7]`, `4`-ply split double-step or two-step, and `12`-ply `O-O` + 5-move odd-parity castle loop `Kh1-Re1-Rg1-Rf1-Kg1` for the `18` `B02/B12` castling replies).
- **Exact Tree Audit (`verify_t29.py` §7):**

| Depth | `EXPAND` | `CAP` (3rd cap) | `CHK_FORCED` | `JOIN` (2-starter FIDE games) |
|---:|---:|---:|---:|---:|
| 0 | `83` | — | — | — |
| 1 | `581` | `391` | `59` | `564` (`18` `O-O` + `546` split double-steps) |
| 2 | `96` | `1,499` | `122` | `10,785` |
| 3 | `768` | `437` | `68` | `624` |
| 4 | `26` | `2,000` | `456` | `16,006` |
| 5 | `234` | `94` | `18` | `156` |
| 6 | `0` | `696` | `208` | `5,558` |
| **TOTAL** | **`1,788`** | **`5,117`** | **`931`** | **`33,693` (`67,386` full games, `max hm = 61`, `0` draws)** |

---

## 3. Bottleneck 2 Closed: ALL `12` Symmetry Classes of `I-preD` Double-Slider Losses

### 3.1 Exhaustive Case Decomposition & Gate-1 Pre-$D$ Catch
Up to J-reflection `(tu, tl) <-> (tl, tu)`, all unordered pairs `{S1, S2} ⊂ {Qd1, Qd8, Bf1, Bf8}` of home sliders (with `f1`/`f8` reserved whenever lost, since unreserved `f`-bishops are closed by `A_{-B}`) and castling tags `(tu, tl) ≠ (0, 0)` partition into **exactly `12` symmetry classes**:
- **`Q + Q` (`Qd1 + Qd8`, 5 classes):** `QQ_01` (`~10`), `QQ_02` (`~20`), `QQ_11` (J-sym), `QQ_12` (`~21`), `QQ_22` (J-sym).
- **`Q + B` same-side (`Qd1 + Bf1`, 3 classes):** `QBs_02`, `QBs_12`, `QBs_22` (J-isomorphic to `{Qd8, Bf8}` with `20, 21, 22`).
- **`Q + B` opposite-side (`Qd1 + Bf8`, 3 classes):** `QBo_20`, `QBo_21`, `QBo_22` (J-isomorphic to `{Bf1, Qd8}` with `02, 12, 22`).
- **`B + B` (`Bf1 + Bf8`, 1 class):** `BB_22` (J-sym).

**Gate-1 Departure Completeness (`verify_t29.py` §2):** Across all `12` classes and all `736` valid pre-$D$ pawn-step/king frames, there are **`0` slider/pawn checks** and **`0` checkmates** among all `2,320` single-knight checks (every check is answerable by a home-pawn capture or an unreserved king step `e1<->d1` / `e8<->d8` staying inside pre-$D$). Thus every unmatched 30-piece mate history must exit the pre-$D$ opening via either:
1. **A pre-$D$ short castle (`O-O` / `o-o`)** by a side missing its `f`-bishop (possible in the `7` classes `QBs_{02,12,22}`, `QBo_{20,21,22}`, `BB_22`; if `O-O` occurred before Capture 2 at 31 men, `Checkmate-30-Proof/expandf` already paired it for arbitrary continuations), **OR**
2. **The first ordinary pawn advance $D$** with both kings uncastled (possible in all `12` classes; `277` `(class, d)` groups).

### 3.2 Part 2A: Pre-$D$ Short-Castle (`O-O` / `o-o`) Departures (`855,413,000` Targets, `MISS = 0`)
Instead of relying on `expandf` as a black box, [verify_oo_seeds.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/verify_oo_seeds.py) constructs and directly replays **`12` complete FIDE-draw-free full games from `chess.Board()`** ([oo_seeds.json](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/oo_seeds.json), `max halfmove_clock = 23`, both starters, both turns `0` and `1`, preserving BOTH opposing castling rights `kq`) using the 5-move odd-parity castled loop `Kg1-h1, Rf1-e1, Re1-g1, Rg1-f1, Kh1-g1` to flip starter and turn parity.

Starting **solely** from these directly verified seeds, [solve_pred_oo.cpp](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/solve_pred_oo.cpp) (`-UNDEBUG`, `#ifdef NDEBUG #error`) runs an exact bitset-row forward propagation (`N = 38`, `K = 703`) over all 64 pre-$D$ pawn-step masks, all valid unreserved rook placements, all 5 castled `(K, R)` states on `{e1, f1, g1, h1}`, and `Ke8/Kd8` (for `QBo_20`):

| Pre-$D$ `O-O` Class | Missing Sliders (oriented Lower `O-O`) | Upper Res `tu` | Targets (Indep. Recount Verified) | **MISS** |
|---|---|---:|---:|---:|
| `QBs_02` | `Bf1 + Qd1` | `0` | `120,140,500` | **`0`** |
| `QBs_12` | `Bf1 + Qd1` | `1` | `98,998,300` | **`0`** |
| `QBs_22` | `Bf1 + Qd1` | `2` | `98,998,300` | **`0`** |
| `QBo_20` *(J-refl)* | `Bf1 + Qd8` | `0` (`Ke8/Kd8`) | `240,281,000` | **`0`** |
| `QBo_21` *(J-refl)* | `Bf1 + Qd8` | `1` | `98,998,300` | **`0`** |
| `QBo_22` *(J-refl)* | `Bf1 + Qd8` | `2` | `98,998,300` | **`0`** |
| `BB_22` *(J-sym)* | `Bf1 + Bf8` | `2` | `98,998,300` | **`0`** |
| **TOTAL (7 classes)** | | | **`855,413,000`** | **`0`** |

### 3.3 Part 2B: Post-$D$ Double-Slider Closure Across ALL `12` Classes (`46,707,910,260` Targets, `0` Residuals)

1. **Exact Castling-Aware Post-$D$ Graph ([solve_ds_postd_v2.cpp](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/solve_ds_postd_v2.cpp), `-UNDEBUG`, `#ifdef NDEBUG #error`):**
   - Covers all **`277`** `(class, d)` groups (`N = 38` empty squares, `K = 703` knight pairs, `W = 11` 64-bit words), including reversible wing-rook-onto-$s$ (`ext = 5000`, plus `s <-> h^8`) and surviving home-slider-onto-$s$ (`ext = 10000`) moves (exact lift of `s5/plus.cpp:38-45, 79-98`; all `346` extension transitions independently verified legal with 0 slider checks in `python-chess`).
   - **Strict Turn-Verified `s5` Seeding (ZERO blind dual-turn injection):** Every seed comes from a 31-piece `s5` state passing exact `s5/plus.cpp:32-34, 52-59, 112-113, 267-279` domain checks (with exact J-reflection when `S_other ∈ {d8, f8}`, skipping `B02.45` cleanly since `Q02.45` and `Q20.21` supply `s5` seeds) and strictly absent from `s5/*.out` (all 290 `.out` files strictly `< 10,000` cap, max `2,236` lines):
     - **Branch A (`cap_side == 1 - pusher`):** 1-ply `N(z) × S` seeds **strictly `end_turn = pusher`**.
     - **Branch B1/B2 (`cap_side == pusher`):** 2-ply `(1-pusher rook/king/knight wait) + N(z) × S` seeds **strictly `end_turn = 1 - pusher`**.
   - **Result across all `277` groups:** **`46,707,910,260`** targets (exact independent Python inclusion-exclusion recount match on all `277 / 277` groups!), **`173 / 277` groups already `MISS = 0`**, leaving **`95,542`** surviving post-$D$ misses (`99.99980%` closed at $D$, exported with ZERO cap to [ds_postd_v2.miss](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/ds_postd_v2.miss)).

| Class | Groups | Targets (`Indep. Verified`) | Post-$D$ Misses (`v2`) | Reply Gaps (`close_ds_replies`) | Gap Certs (`close_ds_5000`) | **Final Residuals** |
|---|---:|---:|---:|---:|---:|---:|
| `QQ_01` | `27` | `7,785,269,900` | `8,530` | `0` | `0` | **`0`** |
| `QQ_02` | `27` | `7,785,269,900` | `10,251` | `1,002` | `1,002` | **`0`** |
| `QQ_11` | `13` | `1,496,881,970` | `3,286` | `114` | `812` | **`0`** |
| `QQ_12` | `26` | `2,993,763,940` | `7,976` | `690` | `2,853` | **`0`** |
| `QQ_22` | `13` | `1,496,881,970` | `4,742` | `448` | `448` | **`0`** |
| `QBs_02` | `27` | `3,892,634,950` | `10,089` | `1,078` | `5,900` | **`0`** |
| `QBs_12` | `26` | `2,993,763,940` | `8,806` | `674` | `2,875` | **`0`** |
| `QBs_22` | `26` | `2,993,763,940` | `11,217` | `448` | `448` | **`0`** |
| `QBo_20` | `27` | `7,785,269,900` | `9,711` | `0` | `0` | **`0`** |
| `QBo_21` | `26` | `2,993,763,940` | `7,492` | `98` | `557` | **`0`** |
| `QBo_22` | `26` | `2,993,763,940` | `9,097` | `448` | `448` | **`0`** |
| `BB_22` | `13` | `1,496,881,970` | `4,345` | `0` | `0` | **`0`** |
| **TOTAL** | **`277`** | **`46,707,910,260`** | **`95,542`** | **`5,000`** | **`15,343`** | **`0`** |

2. **Exact `python-chess` Reply Closure ([close_ds_replies.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_replies.py)):**
   - Checks every legal tag-preserving reply across all `95,542` surviving misses directly in `chess.Board()`:
     - `CAP` (3rd capture): `411,853`
     - `CHK_FORCED` (non-mate check forcing 3rd capture): `53,358`
     - `MATE_R1` (depth-1 checkmate paired directly via 1-ply alternate knight origin, e.g. `BB_22 d=46 e6g7#`): **`2,031` (`0` unclosed mates!)**
     - `R1` (1-ply alternate knight origin): `342,375`
     - `R3_SWAP` (3-ply `[m, z->k, w->x]` allowing `z == x`): `1,579,750`
     - `R5_RT` (5-ply `[m, wait, z->w, rev(wait), w->x]`): `100,999`
     - `R3_ROOK` (3-ply unreserved rook swap): `144`
   - Leaves exactly **`5,000` gaps** (`1,085` distinct parents across `28` groups, saved to [ds_postd_v2.gap](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/ds_postd_v2.gap)).

3. **Final `5,000`-Gap Closure to `0` Residuals ([close_ds_5000.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_5000.py), [close_ds_5000.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_5000.cert)):**
   - Closes all **`5,000 / 5,000` gaps (`0` failures)** via **`15,343` explicit, independently replayed witnesses** (`4,636` depth-1, `5,965` depth-2, `4,742` depth-3) plus `509` `CHK_FORCED` (`129` depth-2, `380` depth-3):
     - `SWAP_D` (`c3/c6` swap-order): `6,487` (`3,027` d1 + `3,460` d3)
     - `RELAY6` (generalized 6-ply `w5ucorner` rook-knight relay): `3,790` (d2)
     - `RETRO_BFS` / `RETRO_BFS6` (backward BFS to any paired post-$D$ state or pre-$D$ `O-O` state): `3,173` (`1,016` d1 + `875` d2 + `1,282` d3)
     - `REORDER2` (depth-2 push reorder): `1,300` (d2)
     - `RETRO_N` (3-ply knight retro for `g3h5/g6h4`): `567` (d1)
     - `OO_LOOP` (undo $D$ into `solve_pred_oo` `MISS=0` target + replay $D$ + 5-move odd castle loop): `26` (d1)

---

## 4. Independent Verification & Reproducibility Ledger

Running `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t29_16p_intact/verify_t29.py` (no `-O`) executes all 8 independent verification gates in **73.0s** and exits `0`:
1. **Gate 1 (`-DNDEBUG` Guard):** Both `solve_pred_oo.cpp` and `solve_ds_postd_v2.cpp` reject `-DNDEBUG` (`#error keep assertions`).
2. **Gate 2 (Pre-$D$ Safety):** `736` pre-$D$ frames (`0` slider/pawn checks) and `2,320` knight-check tests (`0` checkmates) across all 12 classes.
3. **Gate 3 (`O-O` Seed Replay):** All `12 / 12` games in [oo_seeds.json](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/oo_seeds.json) replayed from `chess.Board()` (`max hm = 23`, 0 draws, `kq` intact).
4. **Gate 4 (`solve_pred_oo` Audit):** Independent Python inclusion-exclusion recount matches all 7 classes (`855,413,000`, `MISS = 0`); `192` castled `(K, R)` moves verified legal in `python-chess`.
5. **Gate 5 (`solve_ds_postd_v2` Audit):** Independent Python inclusion-exclusion recount matches all `277 / 277` groups (`46,707,910,260`, `95,542` misses); `346` `ext=5000/10000` transitions verified legal with 0 slider checks; `42` direct `chess.Board()` Branch A (1-ply) and Branch B (2-ply) `s5` seed + J-reflection + strict `end_turn` tests passed across all 12 classes.
6. **Gate 6 (`95,542` Misses & `15,343` Gap Witnesses):** Full 14-core `python-chess` recomputation reproduces exact `5,000` gaps (`0` `GAP_MATE`), and all `5,000` gap continuation trees + `15,343 / 15,343` witnesses in [close_ds_5000.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_5000.cert) pass round-trip domain + `key(q) == key(target)` checks (`0` uncovered, `0` unused).
7. **Gate 7 (`83 / 83` `I-preD O×N` FIDE Games):** All `83` continuation trees and all `33,693 × 2 = 67,386` full `chess.Board()` games in [close83.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close83.cert) independently replayed (`max FIDE hm = 61`, 0 draws, 0 uncovered, 0 unused).
8. **Gate 8 (Pristine Repo):** `/Users/computer/checkmate-research/check.py` exited `0`.

### Artifacts Directory (`/Users/computer/checkmate-work/tracks/t29_16p_intact/`)
- [close_83.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_83.py) & [close83.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close83.cert) — Closes all `83 / 83` `I-preD O×N` positions (`33,693` 2-starter FIDE-draw-free certificates = `67,386` full games).
- [verify_oo_seeds.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/verify_oo_seeds.py), [oo_seeds.json](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/oo_seeds.json), & [solve_pred_oo.cpp](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/solve_pred_oo.cpp) — Closes all `7` pre-$D$ `O-O` double-slider classes (`855,413,000` targets, `MISS = 0`).
- [solve_ds_postd_v2.cpp](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/solve_ds_postd_v2.cpp), [ds_postd_v2.log](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/ds_postd_v2.log), & [ds_postd_v2.miss](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/ds_postd_v2.miss) — Closes `99.99980%` of all `46,707,910,260` post-$D$ double-slider targets across all `12` classes (`277` groups, `95,542` misses exported uncapped).
- [close_ds_replies.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_replies.py), [ds_postd_v2.gap](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/ds_postd_v2.gap), [close_ds_5000.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_5000.py), & [close_ds_5000.cert](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/close_ds_5000.cert) — Closes all `95,542` misses (`5,000` gaps -> `15,343` explicit witnesses, `0` residuals).
- [verify_t29.py](file:///Users/computer/checkmate-work/tracks/t29_16p_intact/verify_t29.py) — Standalone master verifier (all 8 independent gates, exit `0` in 73.0s).
