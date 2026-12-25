# SA-2 Report: 100% Closure of All 13-Pawn Interruption Branches with Triple File in `{e, f, g, h}`

## 1. Executive Summary & Certified Headline Results

We have achieved **100.00% machine-verified closure** of **all 2,032 surviving 2-capture interruption branches** (`1,310` distinct 30-piece placements, `20` pawn shapes) whose locked 13-pawn structure `[0, 0, 2, 2, 2, 2, 2, 3]` has triple file in `{e, f, g, h}` — under **both** the move-graph convention of `reduction.md` / `Checkmate-47.md` **and** full ordinary FIDE automatic-draw rules (75-move rule, 5-fold repetition, legal en passant matching, and arbitrary later captures, matching `Mirror-Proof.md` / `unrestricted.py`).

### Main Theorems (Verified by Independent Replay in `verify_t02.py`)

1. **Theorem 1 (Unconditional Full-FIDE Closure on All 2,032 Tagged Branches — Zero Unverified Dependencies):**
   For every one of the **2,032 tagged 30-piece positions** extracted from the surviving 2-capture interruptions of `model4/newseeds.py` with triple file in `{e, f, g, h}` (`4,064` `(branch, starter)` targets across `1,310` distinct `(board_fen, turn)` placements), and for **every** legal continuation to checkmate preserving the declared castling tag until each declared castle is executed (including arbitrary later captures, promotions, and castling, with automatic 75-move and 5-fold repetition adjudication enforced), the rank-reflected color-swapped checkmate (`J`-image) is reachable from the standard White-first initial array via **Suffix / Global Loop-Erasure** (`G_alt_ext + loop_erase(J(S))` or `loop_erase(G_alt_ext + J(S))`; see Section 3.3).
   - **Move-Graph Closure:** `2,032 / 2,032` (**100.00%**; `4,064 / 4,064` targets; depth-0 joined: `4,019`, depth-0 expanded: `45`, depth-1 joined: `747`, depth-1 expanded: `0`).
   - **Full Ordinary FIDE Closure:** `2,032 / 2,032` (**100.00%**; `4,064 / 4,064` targets; depth 0–3 joined: `[3,491, 1,216, 3,292, 7]`, expanded: `[573, 201, 7, 0]`, `0` open leaves; combined with the Loop-Erasure Lemma in Section 3.3).

2. **Theorem 2 (Tag-Independent Submask Closure — Exact Move-Graph vs. Full-FIDE Scope):**
   - **All 34 `pawn x knight` placements** (`214` all geometrically possible `2^k` castling submasks = `428` targets): **100% closed under Full Ordinary FIDE** by depth 3 (joined: `[371, 712, 3,591, 7]`, expanded: `[57, 221, 7, 0]`, `0` open leaves, tag-independent).
   - **All 922 non-check `knight x pawn` placements** (`4,834` all geometrically possible `2^k` castling submasks = `9,668` targets): **100% closed under Full Ordinary FIDE at depth 0 (`halfmove_clock == 0`, tag-independent)**.
   - **All 354 in-check `knight x pawn` placements** (`1,854` geometric submasks; `1,572` `{0, K, Q} x {0, k, q}` **single-castle-per-side future-requirement masks**):
     - **Move-Graph (tag-independent):** **100% closed at depth 0** across all `1,572` single-castle-per-side future-requirement masks (`3,144` targets). (The `78` `KQ`-containing geometric submasks on the `34` `f3` boards are game-realizable and fail exact-mask depth-0 opposite-starter matching, but every legal game executes at most one White castle, so the `K` and `Q` single-castle masks cover every future castling plan.)
     - **Full Ordinary FIDE:** Closed by depth 1 across **`1,216 / 1,572`** single-castle masks — namely all `843 / 843` checked-king-reserved single-castle masks (`1,686` targets; every **tag-preserving** legal reply is a capture resetting `halfmove_clock` to `0`) plus `373 / 729` unreserved masks with zero quiet king escapes (`303` `c2` with `f2` pawn home + `70` `f3` where `f2` is attacked by Black's knight). The remaining **`356 / 729` unreserved quiet-king-escape masks** (`202` `c2` with legal `Ke1-f2` + `154` `f6` with legal `Ke8-f7`) remain open at `d <= 3` under `kxp_games.json`; this has **zero impact on Theorem 1**, because all `526 / 526` tagged in-check branches reserve the checked king.

3. **Corollary (Move-Graph Shape Elimination — Conditional on Archived Opening Reductions in `reduction.md` / `Checkmate-47.md`):**
   Conditional on the archived **move-graph** opening reductions feeding `model4/newseeds.py` (`filter.log`, `a0.txt..split.txt`, the `16,582` `other()` knight-exchange joins in `newseeds.py`, `Checkmate-47.md`, and `reduction.md`), **all 8 interruption-only shapes with triple file in `{e, f, g, h}`** are **completely eliminated in the move graph** (0 surviving unmatched 30-piece 13-pawn mates), removing exactly **195,525,000 colored pawn layouts** from the `1,498,590,000` ceiling in `Shapes-13.csv`:
   - `(f, c, g)`: `18,900,000` -> **0**
   - `(f, d, g)`: `18,900,000` -> **0**
   - `(e, c, d)`: `19,350,000` -> **0**
   - `(f, e, g)`: `20,250,000` -> **0**
   - `(h, c, g)`: `28,687,500` -> **0**
   - `(h, d, g)`: `28,687,500` -> **0**
   - `(e, d, h)`: `30,375,000` -> **0**
   - `(h, e, g)`: `30,375,000` -> **0**
   In addition, **all 12 `home + interruptions` shapes** with triple file in `{e, f, g, h}` have 100% of their interruption-list histories eliminated in the move graph, leaving only the 4-home-diagonal histories (`SA-3` / `SA-4`). Note on FIDE dependency boundary (Gate 4): while Theorems 1–2 hold under full ordinary FIDE rules from these intermediate boards onward, lifting the *upstream* move-graph opening reductions (`newseeds.py`, `a0..split.txt`, `Checkmate-47.md`) to full FIDE belongs to the dedicated FIDE-lift tracks (`t06_fide_lift` / `t18`).

---

## 2. Exact Provenance & Extraction Audit

Independent reproduction of `model4/newseeds.py` from `Checkmate-Three-Steps/pairs/` (`proof.py`, `a0.txt`, `a270.txt`, `a540.txt`, `a810.txt`, `split.txt`) yielded:
- Exact loop counts: `{1: 4513, 2: 22552, 'joined': 16582}` (exact assertion match).
- Exact seed set equality with `Wing-Checks/Thirteen/model4/starts`: **3,852** seeds (`0` extra, `0` missing).
- Total surviving 2-capture branches projecting to 13 locked pawns `[0, 0, 2, 2, 2, 2, 2, 3]` across all 8 files: **4,191** branches across **45** shapes (`2,159` across 25 shapes in `{a,b,c,d}`; **2,032** across **20** shapes in `{e,f,g,h}`).
- All 2,032 `{e, f, g, h}` branches stem from **576** rows of `filter.log` (**369** unique `(first_from, first_to, root_fen)` root boards; `0` legal en passant, `0` checkmates/stalemates).
- On all **1,310** distinct `(board_fen, turn)` placements, every king, queen, and bishop stands on its original home square, and every rook lies on its corner or adjacent unit square.

### Structural Breakdown of the 2,032 Branches (`1,310` Distinct Placements)

| Category | Second Capture Type | Ply Depth | Victim Squares | Tagged Branches | Distinct Placements | In Check | Forced Depth-0 Vampires (Tagged / All Submasks) |
|---|---|---:|---|---:|---:|---:|---:|
| **1A** | `knight x home pawn` | 2 (`w`) | `d2` (335), `e2` (455), `f2` (224) | 1,014 | 638 | 0 | 0 / 0 |
| **1B** | `knight x home pawn` | 2 (`w`) | `c2` (380) | 380 | 250 | 380 | 0 / 0 |
| **1C** | `knight x adv. pawn` | 2 (`w`) | `f3` (56) | 56 | 34 | 56 | 0 / 0 |
| **1D** | `knight x home/adv. pawn` | 1 (`b`) | `d7` (168), `e7` (168), `h6` (100) | 436 | 284 | 0 | 0 / 0 |
| **1E** | `knight x adv. pawn` | 1 (`b`) | `f6` (90) | 90 | 70 | 90 | 0 / 0 |
| **2A** | `pawn x knight` (`f6g5+g2h3`) | 1 (`b`) | `h3` (11) | 11 | 9 | 0 | 0 / 0 (88 submasks) |
| **2B** | `pawn x knight` (`g7f6+h2g3`) | 1 (`b`) | `g3` (7) | 7 | 5 | 0 | **7 / 7** (of 14 submasks) |
| **2C** | `pawn x knight` (`g7h6+f2g3`) | 1 (`b`) | `g3` (38) | 38 | 20 | 0 | **38 / 46** (of 112 submasks) |
| **Total** | | | | **2,032** | **1,310** | **526** | **45 / 53** |

---

## 3. Proof Techniques & Key Structural Discoveries

### 3.1 Category 1 (`knight x pawn` — 1,976 Branches, 1,276 Placements)
1. **369 / 369 Restricted-Opening Root Prefixes:** Bitboard weighted A* (`fast_solve_kxp.py`) constructed verified legal White/Black-first prefixes from `chess.Board()` for all 369 unique root boards in `1.17s`, supplying `halfmove_clock == 0` games for the original starter on all 1,276 placements.
2. **Pre-Deletion Lemma (`Checkmate-32.md` `remove`) + Clock-0 Reordering:**
   - All **638** ply-2 non-check placements close for both starters with full `maxR` and **`halfmove_clock == 0` at depth 0** by pre-deleting the victim pawn via `remove` and executing the Black pawn capture `x -> y` as the very last move.
   - All **284** ply-1 non-check placements close for both starters with full `maxR` and **`halfmove_clock == 0` at depth 0**: `98` via saving a White single pawn step (`a2a3`/`f2f3`/`h2h3`) for last after `remove`, and the remaining `186` via `KQkq`-preserving parity flips before the final knight-takes-pawn capture:
     - `f6g5` -> `f7xg6 + g6-g5` (dark-square capture swap, `KQkq` intact)
     - `f6e5` -> `f7xe6 + e6-e5` (dark-square capture swap, `KQkq` intact)
     - `h6g5` -> `h7xg6 + g6-g5` (dark-square capture swap, `KQkq` intact)
     - `d7e6` -> `Qd8-d7-d6-d8` (3-move collinear queen triangle, `KQkq` intact)
     - `g7h6` -> `Bf8-g7-f6-e5-g7-f8` (5-move bishop circuit, `KQkq` intact)
     - `g7f6` -> `Bf8-g7-h6-f8` (3-move bishop triangle, `KQkq` intact)
   - All **354** in-check placements (`526` tagged branches: `c2`, `f3`, `f6`) close in the move graph at depth 0 via `remove` (for `320` with full `maxR`, and for the `34` `f2f3 + g1f3` placements across all maximal **single-castle-per-side future-requirement masks** `Q+...` and `K+...`; the `78` `KQ`-containing geometric submasks on those `34` `f3` boards are realizable and fail exact-mask depth-0 matching, yet are covered by `K` or `Q` separately since White can castle at most once). Across the **526** tagged in-check branches (`879` total legal replies), `637` are captures and `242` (`242 / 526` branches: `152` `c2` with `Ke1-f2` + `90` `f6` with `Ke8-f7`) are legal quiet king escapes that forfeit the checked king's reserved castling right; thus **every tag-preserving legal reply is a capture** resetting `halfmove_clock` to `0 <= 0` at **depth 1** under full FIDE rules (likewise for all `843` checked-king-reserved single-castle masks, plus `373` unreserved masks with zero quiet king escapes; the remaining `356 / 729` unreserved quiet-king-escape masks remain open under Full FIDE at `d <= 3` with zero impact on Theorem 1).

### 3.2 Category 2 (`pawn x knight` — 56 Branches, 34 Placements, 214 Submasks) — The 13-Pawn Vampires!
Exact exhaustive backward retraction (`inspect_vampire_tree.py`) classifies all **214** `(board_fen, submask)` keys across the 34 `pawn x knight` placements:
- **161 non-forced keys** admit both starters at depth 0:
  - All `88 / 88` submasks (`9` boards, `11` tagged branches) of `f6g5 + g2h3` (`(h, f, g)`) close at depth 0: `7` boards (`72` submasks) directly at `clock == 0` via the `f7xg6 + g6-g5 + g2xh3` dark-square capture swap (`KQkq` intact!), and the `2` `r1bqkbN1` boards (`16` submasks) at `clock == 0` for non-`q` masks via `ke8_f6_KQ` and at `clock <= 3` at depth 0 (closing full FIDE by depth 2) for `KQq`/`Qq` via `g2xh3` + 5-move `Bf1-g2-f3-e4-g2-f1`.
  - All `7` non-`Q` submasks of `g7f6 + h2g3` and all `66` non-forced submasks of `g7h6 + f2g3` (`56` non-`Q` + `10` `Q`-only with `f7->f6` via `ke8_f6_KQ`) close at depth 0 with `clock == 0`.
- **53 genuine depth-0 intermediate vampire keys** (`7` of `g7f6+h2g3` + `46` of `g7h6+f2g3`, spanning **25** placements and **45** of the 56 tagged branches) are **proved by exhaustive retraction (`inspect_vampire_tree.py`, `7–12` nodes each)** to admit strictly ONE starter at depth 0 — the exact 13-pawn analogues of the 41 forced keys among the 33 boards of `Checkmate-47` / `Mirror-Proof.md`.
- **Key Discovery — Zero Depth-1 Vampires!** Unlike the 12-pawn `g7h6 + h2g3` vampires of `Mirror-Proof.md` (which left 47 forced depth-1 quiet moves because `f2` remained blocked by the `f2` pawn), **all 53 13-pawn depth-0 vampires shatter completely at depth 1**:
  - On all `20` `g7h6 + f2g3` boards, `f2xg3` vacates `f2`, allowing Black's knight to enter `h1` *after* `f2xg3` via `e4-f2-h1` (`62/62` quiet moves `{f8g7, a7a6, a8b8, b8a8, a8a7, a7a8, f7f6}` closed deterministically in O(1) with `clock <= 3` after `g7xh6 + Bf8-g7-f6-e5-g7-f8`). At depth 2, all White pawn pushes and captures auto-reset `clock` to `0`, and the only quiet non-pawn reply (`Ng8-f6+`) closes via the free-knight launchpad `g7h6_bf8_free` (`KQkq` intact).
  - On all `5` `g7f6 + h2g3` boards, `Rh8-h7` can follow `h2xg3` (`clock == 1`), closing every depth-1 quiet move immediately or by depth 2.
  - All 3rd-capture leaves (`h1g3`, `h1f2`, `h8g8`, `g8e7`, `g8f6`, `g8h6`, `g1h1`) close with `clock == 0` via `g7h6_bf8_flip`/`g7f6_bf8_flip` + `Nxg3` or `remove[f2/g1/g8/e7/h7]`.

### 3.3 FIDE Splicing Rigor: Mandatory Suffix / Global Loop-Erasure Lemma
Under full ordinary FIDE rules (automatic 75-move draw and automatic 5-fold repetition adjudication), splicing the reflected suffix `J(S)` directly onto an opposite-starter leaf prefix `G_alt_ext` **cannot** be done verbatim in general:
- **Why verbatim `G_alt + J(S)` fails (`SA-39` explicit counterexample):** Whenever a witness leaf joins with `alt_clock > 0` or visits a position twice (`max_ext_rep == 2`), a suffix `S` that repeats the join position three more times before an irreversible move stays legal in `G_real` (`max_rep = 4 < 5`), yet triggers automatic 5-fold repetition in verbatim `G_alt + J(S)`. Specifically, `SA-39` (`t39_qc_t02.md`, `t39_extra_checks2.py`) constructed an explicit 52-ply FIDE checkmate through `g7h6+f2g3` tag `Q` (`pxn_games.json[531]` -> `h1f2`, `real_clock = 1`, `max_rep = 4`) whose verbatim splice onto `pxn_games.json[533]` (`alt_clock = 1`) dies to automatic `FIVEFOLD_REPETITION` at ply 56 before mate, whereas `G_alt + loop_erase(J(S))` reaches the exact reflected checkmate `J(M)` cleanly in 57 plies (`max_rep = 2 < 5`).
- **Loop-Erasure Lemma (matching `Mirror-Proof.md` line 46 and compiled `0 sorry` Lean 4 `Splicing.lean` line 1162):** Across all `8,006` concrete tagged FIDE leaves and all `4,681` concrete `pxn` all-submask FIDE leaves (each extending a witness prefix by at most 1 ply), every leaf prefix `G_alt_ext` satisfies `max_ext_rep <= 2`, `alt_clock <= real_clock` (`max_ext_clock = 2`), `C_alt >= req`, and zero legal en passant options. Repeatedly deleting any closed loop between equal full states `(board, turn, castling_rights, legal_ep)` inside `J(S)` (Suffix Loop-Erasure, `G_alt_ext + loop_erase(J(S))`) or across the whole spliced game (Global Loop-Erasure, `loop_erase(G_alt_ext + J(S))`) removes only reversible quiet moves (never captures, pawn moves, or right-losing moves), strictly shortens quiet runs (preserving `halfmove_clock <= clock(G_real) < 150` at every non-mate ply, with final checkmate precedence intact), and guarantees `max_rep <= 2 + 1 = 3 < 5` under Suffix Loop-Erasure (and `max_rep = 1 < 5` under Global Loop-Erasure). Hence every terminal mate `M` reached via the certified tree has a full ordinary FIDE-legal White-first game reaching `J(M)`.

---

## 4. Certified Per-Shape Closure Table (All 20 `{e, f, g, h}` Shapes)

| Shape `(triple, e1, e2)` | Source in `Shapes-13.csv` | Layout Ceiling | Rows | Uniq Boards | `kxp` | `pxn` | In-Check | Move-Graph Closed | Full FIDE Closed | FIDE d0 | FIDE d1+ | Remaining Int. Layouts |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `(e, c, f)` | home + int | 30,375,000 | 10 | 10 | 10 | 0 | 10 | **10 / 10** | **10 / 10** | 0 | 10 | 0 (int) |
| `(e, f, h)` | home + int | 30,375,000 | 10 | 10 | 10 | 0 | 0 | **10 / 10** | **10 / 10** | 10 | 0 | 0 (int) |
| `(f, c, g)` | **int-only** | **18,900,000** | 35 | 25 | 35 | 0 | 35 | **35 / 35** | **35 / 35** | 0 | 35 | **0 (ELIMINATED)** |
| `(f, d, g)` | **int-only** | **18,900,000** | 35 | 25 | 35 | 0 | 0 | **35 / 35** | **35 / 35** | 35 | 0 | **0 (ELIMINATED)** |
| `(f, g, h)` | home + int | 30,375,000 | 42 | 30 | 35 | 7 | 0 | **42 / 42** | **42 / 42** | 35 | 7 | 0 (int) |
| `(e, c, d)` | **int-only** | **19,350,000** | 45 | 35 | 45 | 0 | 45 | **45 / 45** | **45 / 45** | 0 | 45 | **0 (ELIMINATED)** |
| `(e, d, h)` | **int-only** | **30,375,000** | 45 | 35 | 45 | 0 | 0 | **45 / 45** | **45 / 45** | 45 | 0 | **0 (ELIMINATED)** |
| `(g, c, f)` | home + int | 30,375,000 | 55 | 45 | 55 | 0 | 55 | **55 / 55** | **55 / 55** | 0 | 55 | 0 (int) |
| `(f, e, g)` | **int-only** | **20,250,000** | 84 | 60 | 84 | 0 | 0 | **84 / 84** | **84 / 84** | 84 | 0 | **0 (ELIMINATED)** |
| `(g, e, f)` | home + int | 30,375,000 | 87 | 73 | 87 | 0 | 0 | **87 / 87** | **87 / 87** | 87 | 0 | 0 (int) |
| `(h, c, g)` | **int-only** | **28,687,500** | 95 | 50 | 95 | 0 | 95 | **95 / 95** | **95 / 95** | 0 | 95 | **0 (ELIMINATED)** |
| `(h, d, g)` | **int-only** | **28,687,500** | 95 | 50 | 95 | 0 | 0 | **95 / 95** | **95 / 95** | 95 | 0 | **0 (ELIMINATED)** |
| `(g, d, f)` | home + int | 30,375,000 | 111 | 79 | 111 | 0 | 0 | **111 / 111** | **111 / 111** | 111 | 0 | 0 (int) |
| `(e, d, f)` | home + int | 30,375,000 | 121 | 89 | 121 | 0 | 19 | **121 / 121** | **121 / 121** | 102 | 19 | 0 (int) |
| `(g, c, h)` | home + int | 30,375,000 | 140 | 85 | 140 | 0 | 140 | **140 / 140** | **140 / 140** | 0 | 140 | 0 (int) |
| `(h, f, g)` | home + int | 30,375,000 | 179 | 104 | 130 | 49 | 54 | **179 / 179** | **179 / 179** | 85 | 94 | 0 (int) |
| `(g, f, h)` | home + int | 30,375,000 | 195 | 130 | 195 | 0 | 73 | **195 / 195** | **195 / 195** | 122 | 73 | 0 (int) |
| `(g, d, h)` | home + int | 30,375,000 | 196 | 119 | 196 | 0 | 0 | **196 / 196** | **196 / 196** | 196 | 0 | 0 (int) |
| `(g, e, h)` | home + int | 30,375,000 | 224 | 136 | 224 | 0 | 0 | **224 / 224** | **224 / 224** | 224 | 0 | 0 (int) |
| `(h, e, g)` | **int-only** | **30,375,000** | 228 | 120 | 228 | 0 | 0 | **228 / 228** | **228 / 228** | 228 | 0 | **0 (ELIMINATED)** |
| **TOTAL (20 shapes)** | **8 int-only + 12 home+int** | **195,525,000 (int-only)** | **2,032** | **1,310** | **1,976** | **56** | **526** | **2,032 / 2,032** | **2,032 / 2,032** | **1,459** | **573** | **0 (100% CLOSED)** |

---

## 5. Independent Verification & Artifact Manifest

All files reside strictly under `/Users/computer/checkmate-work/tracks/t02_interruption13/` (`/Users/computer/checkmate-research/check.py` re-verified intact and untouched):

- **Independent replay verifier:** `/Users/computer/checkmate-work/tracks/t02_interruption13/verify_t02.py`
  - Read-only by default (pass `--write-json` only to regenerate `verified_summary.json`; asserts `m.promotion is None` on every witness and tree move).
  - Run command (assertions active, no `-O`):
    ```bash
    /Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t02_interruption13/verify_t02.py
    ```
  - Checksum manifest: `/Users/computer/checkmate-work/tracks/t02_interruption13/SHA256SUMS` (`sha256sum -c SHA256SUMS`).
  - Replayed **3,209** explicit White-first games from `chess.Board()` (`2,654` in `kxp_games.json` + `555` in `pxn_games.json`):
    - Max game length: **49 plies**
    - Max endpoint quiet clock: **4 half-moves** (`<< 150`)
    - Max position repetition count in any game: **2** (strictly `< 5`, not even 3-fold)
    - Zero promotions, zero castling moves in prefixes, zero legal en passant options, zero premature checkmates/stalemates/automatic draws.
- **Certificate & data files:**
  - `/Users/computer/checkmate-work/tracks/t02_interruption13/efgh_branches.json` (all 2,032 extracted branches with exact provenance)
  - `/Users/computer/checkmate-work/tracks/t02_interruption13/root_prefixes.json` (all 369 verified restricted-opening root prefixes)
  - `/Users/computer/checkmate-work/tracks/t02_interruption13/kxp_games.json` (2,654 verified White-first games for all 1,276 `knight x pawn` placements)
  - `/Users/computer/checkmate-work/tracks/t02_interruption13/pxn_games.json` (555 verified White-first games for all 34 `pawn x knight` placements & continuation trees)
  - `/Users/computer/checkmate-work/tracks/t02_interruption13/verified_summary.json` (machine-readable certification output from `verify_t02.py --write-json`)
  - `/Users/computer/checkmate-work/tracks/t02_interruption13/SHA256SUMS` (SHA-256 integrity manifest)
- **Solvers & analysis scripts:**
  - `extract_branches.py`, `fast_solve_kxp.py`, `solve_kxp_fide.py`, `inspect_vampire_tree.py` (exact 53-key retraction proof, `7–12` nodes each; supersedes earlier exploratory `analyze_pxn_vampires.py`), `solve_pxn_complete.py`, `solve_pxn_fast.py`, `verify_t02.py`.
