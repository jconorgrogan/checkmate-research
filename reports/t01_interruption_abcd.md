# SA-1 Final Report: 100% Closure of All 13-Pawn Interruption Branches with Triple File in `{a, b, c, d}`

**Status:** **100% CLOSED & ZERO-TRUST VERIFIED** (`2,159 / 2,159` branches across all `25 / 25` shapes in both the legal move graph and ordinary FIDE chess under automatic-draw rules; flagship shape `(a, b, d)` closed across all `50 / 50` geometrically possible castling masks at Depth 0 with `halfmove_clock == 0`).

---

## 1. Headline Machine-Verified Scoreboard

All numbers below were independently reproduced and verified from standard `chess.Board()` and read-only `/Users/computer/checkmate-work/extracted/` by [`verify_t01.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/verify_t01.py) running Python **without `-O`** (`assert __debug__`), reading only the flat metadata-free raw game list [`t01_games.csv`](file:///Users/computer/checkmate-work/tracks/t01_extract13/t01_games.csv) (`9,119` unique White-first games, `1,739,932` bytes; full log at [`verify_t01.log`](file:///Users/computer/checkmate-work/tracks/t01_extract13/verify_t01.log)):

| Metric | Exact Verified Count | Notes |
|---|---:|---|
| Reproduction of `model4/newseeds.py` & `model4/starts` | **3,852 seeds** (byte-for-byte match) | `counts == {1: 4513, 2: 22552, 'joined': 16582}` |
| Total surviving 2-capture interruption branches (all pawn counts) | **10,483** | `4,513 + 22,552 - 16,582` |
| Total 13-pawn `[0,0,2,2,2,2,2,3]` interruption branches (all 8 files) | **4,191** across **45 shapes** | Saved in `branches_13p_all.json` |
| **Target scope: 13-pawn branches with triple file in `{a, b, c, d}`** | **2,159** across **25 shapes** | `1,690` distinct `(board_fen, turn)`; `2,159` distinct `(fen, turn, req_cr, ep)` |
| **Move-Graph closure (tag-exact, both starters `0` & `1`)** | **2,159 / 2,159 (100.00%)** | `2,114` at Depth 0 + `45` Depth-0 vampires closed at Depth ≤ 3 (`0` open) |
| **Ordinary FIDE Chess closure (tag-exact, automatic draws, clock-matched)** | **2,159 / 2,159 (100.00%)** | `2,006` at D0, `43` at D1, `73` at D2, `37` at D3 (`0` open across `4,318` pairs) |
| **Flagship `(a, b, d)` closure (tag-exact AND full geometric masks)** | **20 / 20 branches; 50 / 50 geometric masks** | `15/15` placements, `100/100` `(mask, starter)` pairs ALL closed at **Depth 0, `clock == 0`** |
| Unique raw White-first witness games replayed from `chess.Board()` | **9,119** (`9,103` endpoints) | Max plies `111`; max play clock `71` (`0` states `>= 100`); max rep `4`; `0` legal EP endpoints |
| Open residuals / counterexample candidates | **0** | Zero open leaves at depths 0, 1, 2, and 3 |

---

## 2. Flagship Target Shape `(a, b, d)` — Complete Closure

Shape `(a, b, d)` (`20` pawn words in `model4/starts`, `18,900,000` layouts in `Wing-Checks/Thirteen/model4`, receiving contributions **exclusively** from the interruption list) consists of:
- **20 tagged interruption branches** (`tag='02'`: 10, `tag='12'`: 10) across **15 distinct `(board_fen, turn)` placements**, all arising from `b7xa6` followed by `(h2h3 | f2f3 | a2a3)` and `Nb3xd2` (`8`, `8`, and `4` branches respectively).
- **Unrestricted Full Geometric Mask Verification (Stage 4 of `verify_t01.py`):** Over all `15` placements, enumerating every subset `r` of geometrically possible corner castling rights (`rooks & BB_CORNERS`) yields **50 distinct `(placement, mask)` states** and **100 `(placement, mask, starter)` pairs**.
- **Result:** All **100 / 100** pairs are closed **at Depth 0 with `halfmove_clock == 0`**, `max_rep <= 2`, zero legal en passant, and exact castling domination `(end_norm.castling_rights & r) == r`, via pre-deletion `remove(d2)` (Checkmate-32 removal table) paired with delayed `b7xa6` last (preserving `K` and `q` simultaneously).

---

## 3. Complete 25-Shape Closure Table (`triple ∈ {a, b, c, d}`)

Every row below is copied verbatim from Stage 3 of [`verify_t01.log`](file:///Users/computer/checkmate-work/tracks/t01_extract13/verify_t01.log) (both starters `s ∈ {0, 1}` independently verified for every branch):

| Shape `(triple, e1, e2)` | Branches | Move-Graph Closed | FIDE Closed | D0 (`clk=0`) | D1 | D2 | D3 | Max Depth (FIDE) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `(a, b, c)` | 28 | 28 / 28 | 28 / 28 | 20 | 0 | 0 | 8 | 3 |
| **`(a, b, d)` (Flagship)** | **20** | **20 / 20** | **20 / 20** | **20** | **0** | **0** | **0** | **0** |
| `(a, b, e)` | 48 | 48 / 48 | 48 / 48 | 48 | 0 | 0 | 0 | 0 |
| `(a, b, f)` | 25 | 25 / 25 | 25 / 25 | 25 | 0 | 0 | 0 | 0 |
| `(a, b, h)` | 20 | 20 / 20 | 20 / 20 | 20 | 0 | 0 | 0 | 0 |
| `(b, a, c)` | 35 | 35 / 35 | 35 / 35 | 25 | 10 | 0 | 0 | 1 |
| `(b, a, d)` | 63 | 63 / 63 | 63 / 63 | 54 | 2 | 7 | 0 | 2 |
| `(b, a, e)` | 140 | 140 / 140 | 140 / 140 | 112 | 12 | 16 | 0 | 2 |
| `(b, a, f)` | 40 | 40 / 40 | 40 / 40 | 33 | 7 | 0 | 0 | 1 |
| `(b, a, h)` | 35 | 35 / 35 | 35 / 35 | 25 | 8 | 2 | 0 | 2 |
| `(b, c, d)` | 198 | 198 / 198 | 198 / 198 | 180 | 0 | 18 | 0 | 2 |
| `(b, c, e)` | 297 | 297 / 297 | 297 / 297 | 297 | 0 | 0 | 0 | 0 |
| `(b, c, f)` | 190 | 190 / 190 | 190 / 190 | 190 | 0 | 0 | 0 | 0 |
| `(b, c, h)` | 45 | 45 / 45 | 45 / 45 | 45 | 0 | 0 | 0 | 0 |
| `(c, a, b)` | 63 | 63 / 63 | 63 / 63 | 45 | 0 | 16 | 2 | 3 |
| `(c, b, d)` | 135 | 135 / 135 | 135 / 135 | 135 | 0 | 0 | 0 | 0 |
| `(c, b, e)` | 171 | 171 / 171 | 171 / 171 | 171 | 0 | 0 | 0 | 0 |
| `(c, b, f)` | 100 | 100 / 100 | 100 / 100 | 100 | 0 | 0 | 0 | 0 |
| `(c, b, h)` | 45 | 45 / 45 | 45 / 45 | 45 | 0 | 0 | 0 | 0 |
| `(c, d, e)` | 108 | 108 / 108 | 108 / 108 | 108 | 0 | 0 | 0 | 0 |
| `(c, d, f)` | 55 | 55 / 55 | 55 / 55 | 55 | 0 | 0 | 0 | 0 |
| `(c, d, h)` | 90 | 90 / 90 | 90 / 90 | 45 | 4 | 14 | 27 | 3 |
| `(d, c, e)` | 108 | 108 / 108 | 108 / 108 | 108 | 0 | 0 | 0 | 0 |
| `(d, c, f)` | 55 | 55 / 55 | 55 / 55 | 55 | 0 | 0 | 0 | 0 |
| `(d, c, h)` | 45 | 45 / 45 | 45 / 45 | 45 | 0 | 0 | 0 | 0 |
| **TOTAL (25 shapes)** | **2,159** | **2,159 / 2,159** | **2,159 / 2,159** | **2,006** | **43** | **73** | **37** | **3** |

### Aggregate FIDE Continuation Tree Visits (`4,318` `(branch, starter)` pairs)

| Tree Depth | Joined | Expanded | Capture Edges Out | Open Leaves |
|---:|---:|---:|---:|---:|
| 0 | 4,165 | 153 | 571 | 0 |
| 1 | 2,180 | 444 | 1,579 | 0 |
| 2 | 9,520 | 365 | 1,134 | 0 |
| 3 | 3,253 | 0 | 0 | 0 |

---

## 4. Structural Taxonomy of the 153 Non-Depth-0 Branches (45 Vampires + 108 Clock-`>0` Joins)

1. **2,006 Depth-0 FIDE0 Branches (`92.91%`, 16 shapes completely closed at Depth 0):**
   Closed directly at Depth 0 for both starters with `halfmove_clock == 0` via reversed capture order, Checkmate-32 `remove(sq)` pre-deletions, slider-cycle parity flips (`Qd8`, `Bc8`, `Qd1`, `Ra8`), and double-pawn splits (`pass4_witnesses.json`).
2. **108 Depth-0 Move-Graph (`clock > 0`) Branches (closed in FIDE at Depth 1–3):**
   Already closed in the Move Graph at Depth 0 (`alt_clock >= 1`), so every pawn move and capture reply automatically resets `alt_clock -> 0 <= 0` at Depth 1, and checking replies whose only legal responses are captures auto-close one ply later.
   - `21` branches have zero quiet non-pawn replies (or only checking moves) and auto-close at Depth 1/2 from Depth-0 witnesses alone (`trees_d2_results.json`).
   - `47` `a6xb5 + (g6e7 | b6d7 | g8e7 | g8h6)` branches close at Depth 1 (`clock <= 1`) via `remove(victim)` + `a6xb5` last or `[orig->victim, m1]` (`solve_73_fide_d1.py`).
   - `18` `d7xc6 + c2xb3` (`(b, c, d)`) branches close at Depth 1/2 (`d8d7`/`c8d7`/`e8d7` via 2-step slider parity paths and `Qd8`/`Bc8` 3-cycles; `h7h8` via `Qd1` `c`-file cycle + `d7xc6` last giving `clock == 0`; `a1c2+` auto-closing at Depth 2).
   - `8` `b7xa6 + c2xb3` (`(a, b, c)`) branches close at Depth 1 (`h7h8`, `a8b8`, `b8a8`, `b8b7..b4`), Depth 2 (`a1c2+`), and Depth 3 (`c8b7 + d1c2 + m3` via 2-step `Bb7`/`Qd8` paths, `Qd8->b8->c8 + Ra8-b8`, and `Qd1` `c`-file cycle + `b7xa6, c4c2, c8b7`).
3. **45 Genuine Depth-0 Intermediate Vampires (closed in both Move Graph & FIDE at Depth ≤ 3):**
   All 45 sit in exactly two families (every one already has one starter closed at Depth 0 with `clock == 0`, while the opposite starter is blocked by color-parity locking of trapped corner knights `Ng8`/`Nb8`/`Na1`/`Nh1` and reserved castling rights):
   - **18 Pawn Vampires in `(c, a, b)` (`b7xc6, a2xb3`, tags `02`: 10, `12`: 4, `22`: 4):**
     - `16 / 18` close completely at Depth ≤ 2 via double-push splits (`clock == 0`), 4-ply trap-entry templates `[Nh6-g8, h7-h6, a2xb3, Rh8-h7]` / `[Na6-b8, a7-a6, a2xb3, Ra8-a7]`, `remove(a2) + mini_kill_b8` for `Na1xb3`, `remove(c2)` for `Na1xc2+`, and parked-slider returns.
     - The remaining `2 / 18` (`row=235` `idx=905` and `row=237` `idx=917`, `tag=02`) admit the Depth-1 capture `Rb8xb3`; every Depth-2/3 continuation closes at Depth ≤ 3, including the two tightest Depth-3 capture leaves `(b8b3, f2f3, b3f3)` and `(b8b3, h2h3, b3h3)` closed at **`clock == 0`** via `remove(a2) + mini_kill_b8` and the 8-ply `Ra2-a1-b1` rook-tempo tail `[Nh6-g8, h7-h6, Ra2-a1, Rh8-h7, Ra1-b1, Nb3-a1, f2-f3/h2-h3, Rf4xf3/Rh4xh3]`.
   - **27 Bishop Vampires in `(c, d, h)` (`d7xc6, h2-h3, Bc8xh3`, tags `01`: 5, `02`: 10, `11`: 4, `12`: 8):**
     - All `27 / 27` close completely at Depth ≤ 3 in Ordinary FIDE Chess via Depth-1 double-push splits (`clock == 0`), `remove(g2)` + `Bf1xh3` (`g2xh3`, `clock == 0`), parked-slider Move-1 MG joins, Depth-2 6-ply master template `[Nh6-g8, h7-h6/h5, h2-h3, Rh8-h7, m1, Bc8/mid->h3]` (`clock == 0`), `remove(h2)` 4-ply template (`clock == 1`), `remove(h1/a1/a2/f2) + mini_kill_b8` for all five 28-piece recaptures (`clock == 0`), `remove(d2)` / `remove(c2)` / `remove(h2)` with `(f1,e2)/(c1,d2)/(d1,c2)/(c1,b2)/(a2,a3)` slider/rook bridges for `Qd8xd2+`, `Na1xc2+`, `Bh3xg2` (`clock == 0`), `Bh3xf1` (`clock == 0`), and Depth-3 closure of `g8f6+` and `(g1h1/b1a1/a2a1, h3g2, rook_move)`.

---

## 5. Exact Scope, FIDE Draw Rules & Unrestricted Castling Audit (Epistemic Discipline)

1. **Tag-Exact vs. Unrestricted Castling Subsets (Stage 5 Audit):**
   - Under the exact `Checkmate-47` / `model4/newseeds.py` tag-reservation convention (`q.castling_rights == req_cr`, matching `newseeds.py` line 34, where a tag specifies the exact set of castles used in the remaining game and smaller tags are handled by their own tag rows or earlier paired tables): **`2,159 / 2,159` (`100.00%`)** are closed in both Move Graph and Ordinary FIDE Chess.
   - Without invoking the tag reduction (checking every strict subset `r <= req_cr` independently, as in `unrestricted.py`):
     - **Flagship `(a, b, d)`**: **50 / 50 (100%)** of all geometrically possible castling masks (`100 / 100` pairs) are closed at Depth 0 (`clock == 0`).
     - **16 of 25 shapes** (`2,006` Depth-0 FIDE0 branches) are automatically **100% closed for every subset `r <= req_cr`**.
     - Across all `6,270` `(branch, r <= req_cr)` pairs: **`6,215 / 6,270` (`99.12%`) MG-closed** and **`6,072 / 6,270` (`96.84%`) FIDE-closed** (`198` strict-subset pairs with `r < req_cr` were not expanded past `req_cr`-losing moves because they are non-tag-required under `Checkmate-47`).
     - Across all `6,552` `(placement, r <= rooks & corners)` pairs over all `1,690` distinct placements: `5,896 / 6,552` Depth-0 FIDE0, `6,263 / 6,552` (`95.59%`) MG-closed, `6,130 / 6,552` (`93.56%`) FIDE-closed.
2. **FIDE Draw Rules Convention (matching `Mirror-Proof.md` & `unrestricted.py`):**
   - All `9,119` witness games respect automatic FIDE draws (`halfmove_clock < 150`, max observed during play `71`, max endpoint clock `27`, `0` states reaching even the optional 50-move threshold `100`; no 5-fold repetition, max observed repetition `4`, with `134 / 9,119` games touching 3- or 4-fold where optional claims may be declined; no insufficient material or premature checkmate/stalemate).
   - At every splice leaf, `alt_clock <= orig_clock`, matching `Mirror-Proof.md`'s loop-deletion and 75-move splicing proof for all continuations through these `2,159` positions. As noted in `Mirror-Proof.md`, extending the full 13-pawn material-class equality theorem from the legal move graph to ordinary FIDE chess still requires draw-aware verification of the inherited upstream `Checkmate-47` / `Checkmate-31-Equality` reductions outside this 2,159-branch interruption list.

---

## 6. Artifacts & Zero-Trust Verification Command

All files live inside `/Users/computer/checkmate-work/tracks/t01_extract13/` (neither `/Users/computer/checkmate-research` nor `/Users/computer/checkmate-work/extracted/` was modified):

- **Extraction & Provenance:** [`extract_13p.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/extract_13p.py), [`branches_13p_all.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/branches_13p_all.json) (`4,191` branches), [`branches_13p_abcd.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/branches_13p_abcd.json) (`2,159` ABCD branches).
- **Solvers & Witness Stores:** [`witness_engine.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/witness_engine.py), [`solve_abd.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/solve_abd.py), [`witnesses_abd.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/witnesses_abd.json), [`pass4_witnesses.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/pass4_witnesses.json), [`trees_d2_results.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/trees_d2_results.json), [`solve_45_vampires_v4.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/solve_45_vampires_v4.py), [`vampires_v4_results.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/vampires_v4_results.json), [`solve_73_fide_d1.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/solve_73_fide_d1.py), [`fide_73_results.json`](file:///Users/computer/checkmate-work/tracks/t01_extract13/fide_73_results.json).
- **Canonical Flat Raw Game Certificate Table & Zero-Trust Verifier:** [`export_games.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/export_games.py), [`t01_games.csv`](file:///Users/computer/checkmate-work/tracks/t01_extract13/t01_games.csv) (`9,119` raw games), [`verify_t01.py`](file:///Users/computer/checkmate-work/tracks/t01_extract13/verify_t01.py), [`verify_t01.log`](file:///Users/computer/checkmate-work/tracks/t01_extract13/verify_t01.log).

### Independent Reproduction Command (Must Run Without `-O`)

```bash
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t01_extract13/verify_t01.py
```

Observed runtime: `105.06s`, exit code `0`, `ALL STAGES PASSED IN 105.06s! ZERO FAILURES.`
