# Track 03 (`SA-3`): Complete Closure of the Pre-$D$ Home-Diagonal Frontier at 30 Pieces, 13 Pawns

## Executive Theorem & Verdict

**Main Result (Computer-Assisted, Zero Residuals).** Conditional on the inherited opening reductions of `Checkmate-32-Proof`, `Checkmate-30-Proof` ($W_0(30)=B_0(30)$), `Checkmate-Four-Diagonals` (`pawn31/filter.log`, `wave4/unlock/both.cpp`), and `Checkmate-47` (`Y2 x X3` and `N x Y2`), in the legal chess move graph (omitting automatic 5-fold repetition and 75-move adjudication):

> **Every history of a 30-piece, 13-pawn checkmate whose first capture is one of the four home diagonals $(X, Y) \in \{(a7, b6), (f7, e6), (f7, g6), (h7, g6)\}$ and whose second capture occurs BEFORE the first ordinary straight pawn advance $D$ pairs under $J$ (rank reflection + color exchange).**
>
> **Surviving Pre-$D$ Home-Diagonal Residual Positions: `0`.**

Consequently, across ALL **27 home-diagonal pawn shapes** in `reduction.md` ($23$ third-file shapes $(Y, \{X, Z\})$ plus $4$ shifted-triple shapes $(W, \{X, Y\})$), **ZERO** unmatched 30-piece, 13-pawn mates can arise from any pre-$D$ second capture. Every surviving home-diagonal candidate must reach $D$ (handing off cleanly to Track 04, post-$D$).

---

## 1. Exact Scope, Inherited Inputs, and Pre-$D$ Geometry

Let Upper ($U$, ranks 7–8) make Capture 1 on one of the four home diagonals $(X, Y) \in \{(a7, b6), (f7, e6), (f7, g6), (h7, g6)\}$ taking a Lower ($L$, ranks 1–2) knight, as the boundary (first move outside the restricted opening: quiet knight jumps, quiet wing-rook moves, opening single steps on $a, h$, and an opening single $f$-step on a side holding a castling reservation).

### Inherited Boundary Conditions (Explicit Accounting)
1. **Castling tags ($t = t_U t_L \neq 00$):** `Checkmate-30-Proof` (`W_0(30) = B_0(30)`) closes all 30-piece mates admitting a castling-free history (separately for every surviving pawn count, including 13). Thus $t \in \{01, 02, 10, 11, 12, 20, 21, 22\}$.
2. **Active tags & corner-knight constraint (from `pawn31`):**
   - `a7xb6` ($X=48, Y=41$): all 8 nonzero tags; for $t_U = 1$ (`10, 11, 12`) `Ra8` is reserved on `a8`; for $t_U \neq 1$ (`01, 02, 20, 21, 22`) a knight of either color occupies `a8` and `Ra8` sits on `b8`. (The non-corner `a7xb6` branch has 10 entries in `pawn31/filter.log` — 6 at tag `01` and 4 at tag `02` — which belong to the 1,075-diagram Interruption track, Track 02.)
   - `h7xg6` ($X=55, Y=46$): all 8 nonzero tags; for $t_U = 2$ (`20, 21, 22`) `Rh8` is reserved on `h8`; for $t_U \neq 2$ (`01, 02, 10, 11, 12`) a knight of either color occupies `h8` and `Rh8` sits on `g8`. (Non-corner `h7xg6` has 0 entries in `pawn31/filter.log`.) If $t_U = 1$ and `f7-f6` is played, a quiet escape `Nh8-f7` by either knight color is already 100% paired by `wave4/unlock/both.cpp` (0 misses / 200,290 targets).
   - `f7xe6` ($X=53, Y=44$) and `f7xg6` ($X=53, Y=46$): 6 tags with $t_U \neq 0$ (`10, 11, 12, 20, 21, 22`). (Tags `01, 02` are completely closed by `pawn31` + `filter.py` with 0 entries in `pawn31/filter.log`.)
3. **Pre-$D$ Structural Lemmas (independently verified in [verify_1a.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_1a.py)):**
   - **Zero slider rays to either king:** Even on an otherwise empty board, NONE of the home bishops/queens (`Bc1, Qd1, Bf1, Bc8, Qd8, Bf8`) or restricted rook squares (`{a1,b1,a2,h1,g1,h2,a8,b8,a7,h8,g8,h7}`) lies on any rank, file, or diagonal containing the opposing king (`e8` or `e1`).
   - **Zero pre-$D$ king, bishop, or queen moves:** Across every valid pre-$D$ pawn/rook configuration and active tag, neither king, neither queen, nor any bishop has any legal tag-preserving move (quiet or capture). Castling is blocked by home bishops.
   - **Zero pre-$D$ tag-preserving rook-takes-pawn captures:** Verified exhaustively over all valid pre-$D$ wing/f-step frames and active tags. Hence every pre-$D$ officer-takes-pawn capture is strictly a **knight capturing a pawn**.
   - **Zero pawn-takes-pawn or pawn-takes-non-knight captures:** Upper pawns sit on ranks 6–7, Lower pawns on ranks 2–3 (rank separation $\ge 3$, no double pushes so no en passant); all non-knight officers stay on ranks 1–2 and 7–8, unreachable by pawn captures onto ranks 3–6.
   - **No pre-$D$ mate before Capture 2:** Only knights can check (`d3, f3` against `e1`; `d6, f6` against `e8`), and home central pawns (`e2, g2` / `e7, g7`) are always present and unpinned, so capture of the checking knight is always legal.

---

## 2. Exhaustive Pre-$D$ Capture-2 Case Split (208 Templates)

Exhaustive enumeration in [verify_1a.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_1a.py) checks all **208** Capture-2 templates across the 4 home diagonals (officer-takes-officer, knight-takes-every-pawn, and every pawn-takes-knight from home or restricted single step) and computes the exact minimum number of permanently mutually blocked pawns remaining (since no 3rd capture occurs at 30 men):

| Category | Mechanism | Templates | Min Blocked Pawns | Status & Method | Residuals |
|---|---|---:|---:|---|---:|
| Excluded (Material/Blocking) | Officer takes officer (4), $N\times$ pawn on $X$ or $U_Y$ (12), Upper $P\times N$ (all), non-qualifying Lower $P\times N$ | 146 | $\ge 14$ | Cannot reach 13 pawns (7+ blocked pairs / 4-on-$Y$ / double-triple) | **0** |
| Already Closed (`Checkmate-47`) | Upper $N \times L_{Y2}$ (stationary) | 4 | 12 | `remove(Y2)` pre-deletion (also covered by Subcase 1a) | **0** |
| Already Closed (`Checkmate-47`) | Lower $Y2 \times X3$ (`b2xa3, e2xf3, g2xf3, g2xh3`) | 4 | 12 | `Checkmate-47` (`bigger.cpp` + `verify6.py`, 0 pre-$D$ residuals) | **0** |
| **Subcase 1a (non-steppable $Z$)** | $N \times$ stationary pawn on $Z \notin \{X, Y, a, f, h\}$ (both colors) | 32 | 13 | Stationary-Pawn Pre-Deletion Lemma (`remove`, 64 verified histories) | **0** |
| **Subcase 1a + 1b ($Z=f \neq X$)** | $N \times$ $f$-pawn (`f2`/`f7` stationary $\to$ 1a; `f3`/`f6` stepped $\to$ 1b, 24 `(diag, victim, tag)` cases) | 4 | 13 | Stationary $\to$ `remove`; stepped `Nxf3+`/`Nxf6+` forces a **3rd capture** (29 men) | **0** |
| **Subcase 1a + 1b ($Z \in \{a, h\} \setminus \{X\}$)** | $N \times$ edge pawn (`a2/h2/a7/h7` stationary $\to$ 1a; `a3/h3/a6/h6` stepped $\to$ 1b, 80 groups) | 12 | 13 | Stationary $\to$ `remove`; stepped $\to$ `subcase1b.cpp` BFS (6,338,624) + 18 explicit dual-starter certs | **0** |
| **Subcase 1c** | Lower $Z2 \times X3$ ($Z \notin \{X, Y\}$): `(f7xe6, g2xf3)` and `(f7xg6, e2xf3)` (12 groups) | 2 | 13 | `p2k_preD.cpp` reversed-capture BFS (`pawn31` exact 1,075 exclusion + `Bf1`/`Qd1` slider parity) | **0** |
| **Case 2** | Lower $Y2 \times W3$ ($W \neq X$): `(a7xb6, b2xc3)`, `(f7xe6, e2xd3)`, `(f7xg6, g2xh3)`, `(h7xg6, g2xf3)` (28 groups) | 4 | 13 | `p2k_preD.cpp` reversed-capture BFS (`pawn31` exact 1,075 exclusion + `Bc1`/`Qd1`/`Bf1` slider parity) | **0** |
| **TOTAL** | **All pre-$D$ Capture-2 templates across all 4 home diagonals** | **208** | — | **100% Machine-Verified Closed** | **0** |

*(Note: All $32 + 4 + 12 = 48$ third-file $N\times P$ templates are stationary-capable [Subcase 1a]; the $4 + 12 = 16$ templates on $Z \in \{a, f, h\} \setminus \{X\}$ are additionally step-capable [Subcase 1b].)*

---

## 3. Detailed Results & Machine-Verified Counts by Subcase

### 3.1 Subcase 1a: Knight Takes Any Stationary Pawn on $Z \notin \{X, Y\}$ (and $L_{Y2}$)
- **Proof:** Pre-remove the stationary victim pawn $P \in \{a2..h2, a7..h7\}$ from the initial array using the **64 verified histories** (`Checkmate-32-Proof/remove` and their $J$-reflections: all 16 home pawns $\times$ 2 starters $\times$ 2 turns, preserving **all 4 castling rights `KQkq`** and zero en passant; max length 17 plies, max post-capture quiet tail 9 plies). Choose the `remove` history starting from the **opposite** starter and ending with the turn matching the original game's starter, then replay the exact original prefix up through Capture 2, replacing Capture 2 ($N \times P$) by a quiet landing onto the already-empty square $P$.
- **Soundness Verification ([verify_1a.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_1a.py)):** Since $P$ never moved before Capture 2, no earlier move originates at, lands on, or passes through $P$; and since zero pre-$D$ sliders have any ray to `e1` or `e8` even on an empty board, omitting $P$ creates no check and leaves every move (including corner-knight captures such as `Nh8xf7` after `h7xg6`) 100% legal with identical castling rights and empty en passant.
- **Quiet-Clock Note:** Capture 1 (`X7 x Y6`) occurs *after* the `remove` prefix and resets the halfmove clock to `0`. Thus the pre-deletion game matches the original halfmove clock after Capture 1 and adds only `+1` quiet ply at Capture 2 (compared to `0` in the original game).
- **Residuals:** **0**.

### 3.2 Subcase 1b: Knight Takes a Moved Pawn on Third File $Z \in \{a, f, h\} \setminus \{X\}$

#### 3.2.1 Moved `f3` and `f6` Victims (4 templates, 24 `(diagonal, victim, tag)` cases)
- Verified in [verify_1a.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_1a.py): An `f2-f3` or `f7-f6` step before $D$ requires that side to hold a castling reservation ($t_L \neq 0$ or $t_U \neq 0$). Capturing on `f3` or `f6` delivers check (`Nxf3+` / `Nxf6+`), the reserved king cannot move without losing its tag, and the home `e`- and `g`-pawns are intact and unpinned—so the position is never checkmate and **every legal tag-preserving reply is a 3rd capture** (dropping to 29 men).
- **Residuals:** **0**.

#### 3.2.2 Moved Edge Pawns `a3, h3, a6, h6` (12 templates, 80 `(tag, X, Y, P_home)` groups)
- **Method:** Since `remove(P_home)` is paired for **both turns** from **both starters** with all 4 castling rights, any 30-piece position reachable by an explicitly constructed legal tag-preserving sequence from `remove(P_home)` (for either initial turn) is paired at that sequence's exact ending turn.
- [gen_seeds_1b.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/gen_seeds_1b.py) constructs **200 explicit seeds** (`seeds_1b.txt`): **100 `turn = 1` seeds** (`halfmove_clock = 0`, ending directly with `X7 x Y6`) AND **100 `turn = 0` seeds** (`halfmove_clock = 1`, ending with `X7 x Y6` followed by 1 quiet tag-preserving Lower move returning a temporarily displaced White knight or unreserved White rook home, landing on the exact same board in the opposite bipartite parity component), covering plain and both upper/lower corner-knight placements when `corner = true`. [verify_t03.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_t03.py) independently replays **all 400 full White-first and Black-first games** from the standard initial array (max full length 40 plies, exact `turn` and `halfmove_clock`, zero 5-fold/75-move triggers at every ply) and verifies **all 8,356 frames and 37,436 frame edges** via `python-chess`.
- [subcase1b.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/subcase1b.cpp) (compiled with `-UNDEBUG`) inserts each seed **only** at its verified `end_turn` and runs exact 37-slot bitset BFS (`666` Upper knight pairs $\times$ `37` Lower knight slots $\times$ `2` turns):

| Template | Active Groups | Geometric Targets | BFS Reached | BFS Misses | Closed by Explicit Dual-Starter Cert | Final Residuals |
|---|---:|---:|---:|---:|---:|---:|
| `a7xb6` + $N \times h3$ | 8 | 442,871 | 442,871 | 0 | 0 | **0** |
| `a7xb6` + $N \times h6$ | 8 | 231,220 | 231,211 | 9 | 9 | **0** |
| `f7xe6` + $N \times a3$ | 6 | 839,020 | 839,020 | 0 | 0 | **0** |
| `f7xe6` + $N \times a6$ | 6 | 408,595 | 408,595 | 0 | 0 | **0** |
| `f7xe6` + $N \times h3$ | 6 | 839,020 | 839,020 | 0 | 0 | **0** |
| `f7xe6` + $N \times h6$ | 6 | 408,595 | 408,595 | 0 | 0 | **0** |
| `f7xg6` + $N \times a3$ | 6 | 839,020 | 839,020 | 0 | 0 | **0** |
| `f7xg6` + $N \times a6$ | 6 | 408,595 | 408,595 | 0 | 0 | **0** |
| `f7xg6` + $N \times h3$ | 6 | 839,020 | 839,020 | 0 | 0 | **0** |
| `f7xg6` + $N \times h6$ | 6 | 408,595 | 408,595 | 0 | 0 | **0** |
| `h7xg6` + $N \times a3$ | 8 | 442,871 | 442,871 | 0 | 0 | **0** |
| `h7xg6` + $N \times a6$ | 8 | 231,220 | 231,211 | 9 | 9 | **0** |
| **Total (Subcase 1b)** | **80** | **6,338,642** | **6,338,624** | **18** | **18** | **0** |

- **Closure of the 18 BFS Misses ([close_18_1b.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/close_18_1b.py)):** All 18 misses have the exact same frozen-Upper geometry: `tag in {10, 11}` (`h7xg6`, `a7` missing, `u=(h8, g1)`, `v=a6`, `h2->h3`, `Rh1->h2`) or mirror `tag in {20, 21}` (`a7xb6`, `h7` missing, `u=(a8, g1)`, `v=h6`, `h2->h3`, `Rh1->h2`). The fixed-seed BFS missed them solely because `X7 x Y6` had been played before `Ng1` was trapped by `h2-h3` and `Rh1-h2`. Delaying `X7 x Y6` to the second-to-last ply (`... Nh3-g1, h2-h3, X7xY6, Rh1-h2`) from `remove(a7)` / `remove(h7)` produces explicit, `python-chess`-verified **White-first and Black-first histories from the standard starting array** for all **18 / 18** states (`certs_1b_18.txt`; max total length 66 plies, **terminal halfmove clock = 1**!).
- **Quiet-Clock Distribution ([subcase1b_clocks.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/subcase1b_clocks.cpp)):** Initializing each `turn = 1` seed at its true post-Capture-1 `halfmove_clock = 0` and each `turn = 0` seed at its true post-Capture-1 `halfmove_clock = 1`, across all 6,338,624 BFS-closed targets the maximum post-Capture-1 halfmove clock is **26 plies** (well below the 100-ply 50-move / 150-ply 75-move thresholds; exact `DEPTH_HIST`: `7:1601, 8:5690, 9:24008, 10:47770, 11:143593, 12:203104, 13:428200, 14:563685, 15:665291, 16:1027035, 17:537427, 18:1194089, 19:223002, 20:832488, 21:58412, 22:305365, 23:13578, 24:53300, 25:1690, 26:9296`, sum = `6,338,624`). For all 18 explicit certificates, the terminal halfmove clock is **1**.
- **Residuals:** **0**.

### 3.3 Subcase 1c & Case 2: Pawn-Takes-Knight as Capture 2 (6 Templates, 40 Groups)
- **Method:** Reverse the capture order! Play Lower's `Z2 x W3` FIRST (`Z in {b2, e2, g2}`, `W in {c3, d3, f3, h3}`). In the $J$-reflected orientation (`tag_rev`, `(Z^56) x (W^56)`), all five reversed diagonals (`b7xc6, e7xd6, e7xf6, g7xf6, g7xh6`) belong to `pawn31/full.log` for **all 9 tags** (with **zero corner suppressions** since `Z` is never `a` or `h`, and **zero `filter.log` misses** for `e7xd6` and `e7xf6`).
- Using the **exact 1,075 exclusion set** from `pawn31/filter.log` ([export_holes.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/export_holes.py), bijection verified 1,075/1,075 in [audit_p2k.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/audit_p2k.py)), every non-excluded 31-man board after `Z2 x W3` (with `X7` still at home and an extra Lower knight on `Y6`) is paired with Upper to move; playing `X7 x Y6` seeds the 30-piece graph at `turn = 1` (Lower to move).
- The BFS in [p2k_preD.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/p2k_preD.cpp) propagates knight jumps, wing-rook and restricted single pawn moves, plus same-color diagonal slider shuttles into the vacated `Z2` square (`Bc1 <-> b2` for `b2xc3`; `Qd1 <-> e2` and `Bf1 <-> e2` for `e2xd3, e2xf3`; `Bf1 <-> g2` for `g2xf3, g2xh3`). All **14,680 frames and 87,828 frame edges** across all 40 groups are independently verified in `python-chess` by [verify_t03.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_t03.py).
- **Exact Counts & Quiet-Clock Depths ([p2k_preD.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/p2k_preD.cpp), [p2k_clocks.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/p2k_clocks.cpp)):**

| Case | Template (`Cap 1`, `Cap 2`) | Shape `(triple, holes)` | Groups | All `turn=0` Targets | Pre-$D$ Corner-Filtered `turn=0` Targets | `turn=0` Misses | Max Plies After `X7xY6` |
|---|---|---|---:|---:|---:|---:|---:|
| **1c** | `f7xe6`, `g2xf3` | `(e, {f, g})` | 6 | 1,011,600 | 1,011,600 | **0** | 3 |
| **1c** | `f7xg6`, `e2xf3` | `(g, {e, f})` | 6 | 1,041,300 | 1,041,300 | **0** | 3 |
| **2** | `a7xb6`, `b2xc3` | `(c, {a, b})` | 8 | 1,802,645 | 778,695 | **0** | 3 |
| **2** | `f7xe6`, `e2xd3` | `(d, {e, f})` | 6 | 1,517,300 | 1,517,300 | **0** | 3 |
| **2** | `f7xg6`, `g2xh3` | `(h, {f, g})` | 6 | 616,900 | 616,900 | **0** | 3 |
| **2** | `h7xg6`, `g2xf3` | `(f, {g, h})` | 8 | 1,148,605 | 531,795 | **0** | 3 |
| **Total** | **All 6 Pawn-Takes-Knight Templates** | **6 shapes** | **40** | **7,138,350** | **5,497,590** | **0** | **3** |

*(Across both turns combined: 14,276,700 geometric states; all 429 misses have `turn = 1`, which is the wrong turn immediately after Lower's Capture 2 `Z2 x W3`, and **0** have `turn = 0`.)*

- **Why `0` `turn = 0` Misses (Geometric Explanation):** Unlike `Checkmate-47`'s 12-pawn `h7xg6 + g2xh3` (where `g2xh3` simultaneously blocked `h3` trapping `Ng1` while `h7xg6` trapped the `h8` knight behind `g6` and `f7`), in all six 13-pawn templates either `X = f7` leaves `f7` open so `h8` is never trapped (`f7xg6 + g2xh3`), or `W != h3` so `Ng1` is only trapped after `h2-h3` + `Rh1-h2`. Using the exact 1,075 `filter.log` exclusion set (instead of `bigger.cpp`'s 111-tuple rook-agnostic projection), the `Rh1-on-h1` precursor is a valid paired seed and reaches every `Rh1-on-h2` `turn = 0` state in **1 ply** (`Rh1-h2`)!
- **Quiet-Clock Histogram (all 5,497,590 pre-$D$ `turn = 0` targets):**
  - **Depth 1** (halfmove clock = 1 after `X7 x Y6`): **5,242,926** (`95.37%`)
  - **Depth 3** (halfmove clock = 3 after `X7 x Y6`): **254,664** (`4.63%`)
  - **Depth $\ge 4$:** **0** (`0.00%`)

---

## 4. Verification Artifacts & Reproducibility

All code and certificates live in `/Users/computer/checkmate-work/tracks/t03_home_preD/` (pristine `/Users/computer/checkmate-research/check.py` verified passing):

- [verify_t03.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_t03.py) — Master end-to-end verifier (run without `-O`; passes with exit code 0).
- [verify_1a.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/verify_1a.py) — Exhaustive 208-template case split, pre-$D$ slider/rook/king/f3/f6 checks, and 64-history `remove` verification.
- [gen_seeds_1b.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/gen_seeds_1b.py), [seeds_1b.txt](file:///Users/computer/checkmate-work/tracks/t03_home_preD/seeds_1b.txt), [subcase1b.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/subcase1b.cpp), [subcase1b_clocks.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/subcase1b_clocks.cpp), [close_18_1b.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/close_18_1b.py), [certs_1b_18.txt](file:///Users/computer/checkmate-work/tracks/t03_home_preD/certs_1b_18.txt) — Complete Subcase 1b proof (80 groups, 6,338,642 targets, 0 residuals).
- [export_holes.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/export_holes.py), [holes_exact.txt](file:///Users/computer/checkmate-work/tracks/t03_home_preD/holes_exact.txt), [p2k_preD.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/p2k_preD.cpp), [p2k_clocks.cpp](file:///Users/computer/checkmate-work/tracks/t03_home_preD/p2k_clocks.cpp), [audit_p2k.py](file:///Users/computer/checkmate-work/tracks/t03_home_preD/audit_p2k.py) — Complete Subcase 1c & Case 2 proof (40 groups, 7,138,350 `turn=0` / 5,497,590 pre-$D$ targets, 0 residuals).

Reproduction command:
```bash
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t03_home_preD/verify_t03.py
```
