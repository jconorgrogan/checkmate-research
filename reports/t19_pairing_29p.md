# SA-19 Final Report: Universal No-Castling Checkmate Pairing ($W_0(n) = B_0(n)$ for All $n \in \{2,\dots,32\}$) and Tightened Castling-Allowed Pairing at 29–27 Pieces

**Track:** `t19_pairing_29p`  
**Scripts & Certificates:** `/Users/computer/checkmate-work/tracks/t19_pairing_29p/`  
**Verification Environment:** CPython 3.12.7 (`/Users/computer/checkmate-work/.venv/bin/python`, `chess==2.0.0`, assertions enabled / no `-O`), Apple Clang `g++ -std=c++20 -O3` (`#ifdef NDEBUG #error`), macOS arm64 (14 cores, 48 GB RAM). Pristine repo `/Users/computer/checkmate-research` verified untouched via `check.py`.

---

## 1. Executive Summary & Before-vs-After Pairing Table

### Headline Breakthroughs

1. **Theorem 1 (Universal No-Castling Checkmate Pairing — ALL Material Counts $2 \le n \le 32$, Move Graph):**  
   Conditional on the archived no-castling opening reductions (`Checkmate-30.md` and its nested `Checkmate-Layers` / `Checkmate-31-Proof` / `Checkmate-32-Proof` inputs), **every reachable checkmate placement $P$ at every material count $n \in \{2, 3, \dots, 32\}$ and every surviving pawn count $p \in \{0, 1, \dots, 16\}$ that admits at least one legal history without castling has a reachable $J$-twin $J(P)$ that also admits a legal history without castling** (in the legal move graph omitting automatic fivefold-repetition and 75-move draws).  
   Consequently, for **every** $n \in \{2, \dots, 32\}$ and every fixed pawn count $p \in \{0, \dots, 16\}$:
   $$W_0(n) = B_0(n) \qquad \text{and} \qquad W_0(n, p) = B_0(n, p).$$
   **Equivalently (Global Castling-Necessity Theorem):** *Any unmatched checkmate placement in the entire chess move graph — at any piece count $2 \le n \le 32$ — must use castling in every legal history reaching it.*  
   Why the proof terminates finitely across all $n$: every surviving pre-$D$ no-castling branch strictly decreases the finite resource `(queens, free knights)` from `(2, 4)` down to `Q+Q+C+C` at `(0, 0)` (depth 4: 0 queens, 0 free knights, only 2,000 board states), where every ordinary advance and every 5th capture pairs with **zero survivors**.

2. **Theorem 2 (Sharp Boundary Obstruction — Castling Cannot Be Eliminated Even at 4 Pieces and 0 Pawns, Ordinary FIDE Chess):**  
   One might ask whether Theorem 1 immediately closes all 0-pawn checkmates *with castling allowed* by eliminating castling from any 0-pawn history. We prove this fails sharply as low as **4 pieces and 0 pawns**:  
   - **`8/8/8/8/8/8/5R2/k4RK1 b - -`** (4 pieces, 0 pawns; White `Kg1, Rf1, Rf2` vs Black `Ka1`) and **`8/8/8/8/2N5/N7/5R2/2k2RK1 b - -`** (6 pieces, 0 pawns) are legally reachable checkmates (certified by complete FIDE-legal proof games from the standard starting array of 71 plies for White and 74 plies for the Black $J$-twin, passing automatic 75-move and 5-fold repetition checks) whose **unique legal last move is `O-O#`** (**0** non-castling retractions exist by exhaustive check over all piece origins, captures, and promotions).  
   - Thus the class of checkmate placements requiring castling in *every* legal history is nonempty all the way down to $n = 4$ and $0$ pawns.

3. **Theorem 3 (Tightened Castling-Allowed Pairing & Necessary Conditions at 29p/8p, 28p/4p, 27p/0–1p, Move Graph):**  
   By auditing every 3rd-capture exit left open for 30-piece closure in `Checkmate-47` (`verify6.py`: 7 forced checks, 42 `pre42()` parents with 141 direct captures, 27 forced checks from `pre42()` — **0 pawn-on-pawn 3rd captures**!) plus `sol30rook`'s 3 branches and the 6 knight-exchange branches, we prove that every unmatched mate at `29p/8p`, `28p/4p`, or `27p/0–1p` must pass after Capture 2 through a **6-blocked-file Capture-2 shape**: either one of the **54 single-triple (`30p/13p`) shapes** (`Shapes-13.csv`) or one of the **40 two-triple (`30p/14p`, `3+3`) shapes** (`32` home `R(Q(B))` + `31` from `376` rows of `model4/starts`, union `40`; all quadruple `4`-pawn-file shapes — `3` home + `48` `1122` rows of `model4/starts` — have both neighboring files already empty and contribute `0`). Projecting **all** 6-blocked-file Capture-2 shapes yields:
   - **29 pieces, 8 pawns (castling allowed):** Surviving 4-empty-file sets drop from **30/70 to 20/70** (**10 newly proved-paired 4-empty-file sets**: `abde, abef, abfg, abgh, bcef, bcfg, bcgh, cdfg, cdgh, degh`; **50/70** now proved paired!). **Every surviving set contains at least three consecutive empty files** (so every 29p/8p mate whose 4 empty files lack 3 consecutive files is proved paired, plus 5 three-consecutive sets `acde, aefg, bcdg, befg, cdeg` are also proved paired). Exact rank-refined pawn-layout ceiling drops from **1,515,150** to **1,008,075** (**−33.47%**, with **`+0`** new empty-4 sets and **`+0`** new rank boxes from all 14-locked `(3+3)` and `(4)` shapes).
   - **28 pieces, 4 pawns (castling allowed):** Surviving 6-empty-file sets drop from **23/28 to 22/28** (**1 newly proved-paired set**: `abdegh`, intact pairs `cf`; **6/28** now proved paired: intact pairs `bd, bf, bg, bh, cf, eg`). Exact ceiling drops from **5,175** to **4,950** (**−4.35%**, with **`+0`** new empty-6 sets under both simultaneous Way A and separate Way B triple-breaking and **`+0`** new rank boxes from all 14-locked shapes).
   - **27 pieces, 0–1 pawns (castling allowed):** Exactly **35 / 94** single/two-triple 6-blocked-file Capture-2 shapes can reach 27p/0–1p — namely **20 / 54** single-triple (`30p/13p`) shapes plus **15 / 40** two-triple (`30p/14p`, `3+3`) shapes (`3` via simultaneous adjacent-triple breaking + `12` via separate triple breaking), while `0` quadruple shapes can reach it — and by Theorem 1 any unmatched mate at 27p/0–1p (or 26p/0p) requires castling in every legal history.

---

### Before vs. After Pairing Table (Legal Move Graph, Omitting Automatic Draws)

| Pieces ($n$) | Castling Allowed (BEFORE, `guide/02-Results.md`) | Castling Allowed (AFTER SA-19) | No-Castling History Admitted (BEFORE) | No-Castling History Admitted (AFTER SA-19) |
|---:|---|---|---|---|
| **32** | All | All | All | **All** |
| **31** | All | All | All | **All** |
| **30** | 0–12p (13p: 54 shapes, 1,498,590,000 layouts) | 0–12p (13p: 54 shapes, 1,498,590,000 layouts) | All | **All** |
| **29** | 0–7p (8p: 30/70 empty-4 sets, 1,515,150 layouts) | **0–7p + 50/70 empty-4 sets at 8p** (20/70 survive, all with $\ge 3$ consec. empty files; ceiling **1,008,075**, −33.47%) | 0–13p | **All (0–16p)** ★ |
| **28** | 0–3p (4p: 23/28 empty-6 sets, 5,175 layouts) | **0–3p + 6/28 empty-6 sets at 4p** (`bd,bf,bg,bh,cf,eg` paired; 22/28 survive; ceiling **4,950**, −4.35%) | 0–9p | **All (0–16p)** ★ |
| **27** | Restricted at 0–1p (`Four-Diagonals`) | Restricted at 0–1p (**35/94** 6-blocked-file Cap-2 shapes: 20/54 single-triple + 15/40 two-triple; castling forced in every history by Thm 1) | 0–5p | **All (0–16p)** ★ |
| **26** | Open | Open (castling forced in every history by Thm 1) | 0–1p | **All (0–16p)** ★ |
| **6–25** | Open (selected classes exact) | Open (castling forced in every history by Thm 1) | **Open** | **All (0–16p)** ★ |
| **2–5** | All (exact census, FIDE chess) | All (exact census, FIDE chess) | All | **All** |

*Note on Move Graph vs. Ordinary FIDE Chess:* Theorems 1 and 3 hold in the **legal move graph** (omitting automatic fivefold-repetition and 75-move adjudication), matching the exact scope of `Checkmate-32.md`, `Checkmate-31-Equality.md`, `Checkmate-30.md`, `Four-Diagonals.md`, and `Checkmate-47.md`. Extending Theorem 1 to automatic FIDE draw rules would require tracking quiet halfmove clocks and loop removal across every prefix replacement (including the inherited `Checkmate-30` / `Checkmate-31-Proof` / `Checkmate-32-Proof` inputs). Theorem 2's proof games (`4-piece` and `6-piece` forced-`O-O#` mates) are verified under **full ordinary FIDE chess** including automatic draw rules.

---

## 2. Proof of Theorem 1: Universal No-Castling Checkmate Pairing ($W_0(n) = B_0(n)$ for All $n$)

### 2.1 Scope, Inherited Inputs, and Forced-vs-Posited Accounting (Gates 1–4)

- **Convention:** Exact placement key (omitting rights and clocks). $J$ reflects ranks and exchanges colors, interchanging White-first and Black-first starts. Every new construction avoids castling completely and ensures no legal en passant option at joins.
- **Inherited inputs (from `Checkmate-30.md` and its nested archives):**
  1. `Checkmate-32-Proof` (tag `00`): Every first ordinary straight pawn advance at 32 men pairs at that advance (0 residuals).
  2. `Checkmate-31-Proof` (tag `00`): Every first capture before $D$ pairs at that capture (`front.cpp`, `step.cpp`, removal histories) except **`Q`** (knight takes home queen `d1/d8`) and **`C`** (home edge pawn takes knight `a7xb6/h7xg6/a2xb3/h2xg3` with a knight of either color in that corner). Every first ordinary advance $D$ after `Q` (`qlate.cpp` + residual certs) or after `C` (`corner.cpp + late.cpp + lr.py`) pairs **at $D$** with zero reliance on forbidding later captures.
  3. `Checkmate-30-Proof` (no castling):
     - Every second capture before $D$ after `Q` or `C` pairs **at Capture 2** (`bothrooks`, `queenknight`, `cornerknights`, `erasure/second.cpp`, `erasure/retake.cpp`, `erasure/qxp.cpp`, `Checkmate-Layers` reorderings) except **`Q+Q`**, **`Q+C`**, and **`C+C`**.
     - Every first ordinary advance $D$ after `Q+Q` (`qq/full.cpp + repair.cpp + loop.py`) pairs **at $D$** (0 residuals).
     - Every first ordinary advance $D$ after `C+C` (`double.py`, 6,000 cases) pairs **at $D$**, and every 3rd capture after `C+C` (`third.py`, 600 cases) pairs **at Capture 3**. Thus **`C+C` is completely eliminated for all $n \le 29$**.
     - Every first ordinary advance $D$ after `Q+C` pairs **at $D$** (`erasure/wide.cpp` for displaced pawn's own step; `erasure/locked.cpp + finish.py` for all other pushes) except **720 labeled cases** (`erasure/left`), for which `erasure/last.py` pairs all 12,672 quiet replies and proves every legal capture reply targets either a stationary central pawn (`c7, d7, e7, f7`) or the trapped corner knight (`a1, h1`).
     - In `Q+C` before $D$, `Checkmate-30.md` lines 137–150 already pair a different pawn taking a knight (except **`Q+C+C`**) and a knight taking a different advanced edge pawn. In `Q+C+C`, `third.py` already pairs all 12,000 ordinary/displaced advances **at $D$** and classifies all 1,200 legal 4th captures.
- **What is NEW in SA-19:** We exhaust **every remaining branch** at Captures 3, 4, and 5 so that **zero unpaired histories survive at any depth**. Because every branch strictly reduces `(queens, free knights)` from `(2, 4)` to `(0, 0)`, the proof tree terminates finitely at `Q+Q+C+C`.

### 2.2 Finite Termination Tree

```
Start (2Q, 4 free N)
 ├── Q (1Q, 4 free N) ──[C30]──► Q+Q (0Q, 4 free N)
 │                                ├── D: paired [C30 qq]
 │                                └── Cap 3 [Module 2: ALL 0 misses] ──► Q+Q+C (0Q, 2 free N)
 │                                                                         ├── D: paired [Module 5A: 0 misses]
 │                                                                         └── Cap 4 [Module 5B-G: ALL 0 misses] ──► Q+Q+C+C (0Q, 0 free N)
 │                                                                                                                    ├── D: paired [Module 6: 24,000/24,000]
 │                                                                                                                    └── Cap 5: paired [Module 6: 2,400/2,400] -> EMPTY!
 ├── C (2Q, 2 free N) ──[C30]──► C+C (2Q, 0 free N) ──[C30 double+third]──► EMPTY!
 └── Q+C (1Q, 2 free N)
      ├── D: paired [C30 locked+finish+last] except 720 left captures ──[Module 3A: 1,040 stat P + 720 Rxa1/h1 = ALL paired]
      └── Cap 3 [Module 3B-G: ALL 0 misses]
           ├── N x Qd8 ──► Q+Q+C (closed above!)
           └── 2nd corner ──► Q+C+C (1Q, 0 free N)
                                ├── D: paired [C30 third.py: 12,000/12,000]
                                └── Cap 4: paired [Module 4: 1,200/1,200] -> EMPTY!
```

### 2.3 Exact Verification Ledger of All New Modules (SA-19)

Every C++ verifier enforces `#ifdef NDEBUG #error` and exact bitboard state indexing. Every Python verifier enforces `assert __debug__` (no `-O`) with `chess==2.0.0`.

| Module | Branch / Case Exhausted | Program / Script | Seeds / Inputs | Targets / Cases Checked | Misses / Failures |
|---|---|---|---|---:|---:|
| **1** | 112 single-piece & 44 multi-piece no-castling seed histories + slider-safety check for all 20 stationary home pawns/bishops | `seeds_verify.py` | `Checkmate-31-Proof/remove` | 156 seed games + all slider rays + 1,040 `left` stat-P caps | **0** |
| **2A** | `Q+Q` + stationary home pawn / home bishop | `seeds_verify.py` + `audit_theorem1.py` | 112 verified single removals | All 20 stationary victims | **0** |
| **2B** | `Q+Q` + knight takes advanced edge pawn (`a3, h3`; `a6, h6` by $J$) | `qq_second.cpp` | `qq_a2`, `qq_h2` | 64,470,000 | **0** (even without origin filter) |
| **2C** | `Q+Q` + knight takes rook (`a1, h1`; `a8, h8` by $J$) | `qq_rooks.cpp` | `qq_a1`, `qq_h1` | 88,716,000 | **0** |
| **2D** | `Q+Q` + officer takes knight (Lower victim; Upper by $J$; both turns checked!) | `qq_knight.cpp` | `qq_b1` | 116,555,000 (`t0`: 56.7M, `t1`: 59.855M) | **0** |
| **2E** | `Q+Q` + pawn takes knight (16 Upper diags; Lower by $J$) | `qq_qxp.cpp` | `erasure/qxp.cpp` + `Nxd8`/`Nxd1` | 636,106,000 (1,685,000 corner = `Q+Q+C`) | **0 non-corner** |
| **2E′** | `Q+Q` + displaced pawn advance (`b6-b5`, `g6-g5`; Lower by $J$) | `qq_qxp.cpp --wide` | `erasure/wide.cpp` + `Nxd8`/`Nxd1` | 64,470,000 | **0** |
| **3A** | `Q+C` + `erasure/left` (720 cases): 1,040 stat-P caps + 720 `b1xa1`/`g1xh1` caps | `verify_qc_720.cpp` + `verify_qcc_qqcc.py` | `qc_knights` Stage 2 (`d_J=1, t=0`) + `D` + quiet `Rb1-a1` | 720 `Rxa1/h1` + 1,040 stat-P | **0** |
| **3B** | `Q+C` + stationary home pawn / home bishop | `seeds_verify.py` + `audit_theorem1.py` | 112 verified single removals | All 20 stationary victims | **0** |
| **3D** | `Q+C` + knight (trapped or free) takes displaced pawn on `Y` (all 4 corners) | `qc_retake.cpp` | `qc_a7_g1`, `qc_h7_g1`, `qc_a2_b8`, `qc_h2_b8` | 1,785,000 (446,250 × 4) | **0** |
| **3E** | `Q+C` + displaced pawn on `Y` takes knight (all 8 diagonals) | `qc_samepxn.cpp` | `erasure/qxp.cpp` + `Nw->Z` + `YxZ` | 66,000 (8,250 × 8) | **0** |
| **3F** | `Q+C` + officer takes knight (incl. `Rx(corner N)`, all 4 corners × 2 mixes) | `qc_knights.cpp` | Self-contained 2-stage from `queenknight/seeds.txt` | 1,963,000 | **0** |
| **3G** | `Q+C` + knight takes rook (all 4 corners × all 4 rooks, **incl. `V==J`**!) | `qc_rooks.cpp` | Self-contained 2-stage from `bothrooks/seeds.txt` | 181,800 (16 pairs) | **0** |
| **4** | `Q+C+C` at Capture 4 (all 1,200 legal 4th captures across 1,000 states) | `verify_qcc_qqcc.py` | Undo other corner → `qc_knights` (400) / `qc_retake` (400) + stat-P (400) | 1,200 | **0** |
| **5A** | `Q+Q+C` + first ordinary advance $D$ (2 Upper corners × 25 non-displaced pushes × 2 $z$ [+1 displaced push in `qq_wide`]; Lower by $J$) | `qqc_locked.cpp` | `Checkmate-30` zero-residual `qq` theorem | 52,530,800 | **0** |
| **5C** | `Q+Q+C` + diff `PxN` (excl. 1,000 `Q+Q+C+C`) & diff `Nx(adv edge)` | `verify_qqc_diff.cpp` + `verify_qqc_diff_pxn.py` + `verify_qqc_diff_edge.py` | Undo `C` → `qq_qxp` (1,261,000) / `qq_second` (105,000) | 1,366,000 (+ 42,912 python-chess replays) | **0** |
| **5D** | `Q+Q+C` + knight takes displaced pawn on `Y` (`a8, h8`; Lower by $J$) | `qqc_retake.cpp` | `qqc_a7_g1`, `qqc_h7_g1` | 1,890,000 (945,000 × 2) | **0** |
| **5E** | `Q+Q+C` + displaced pawn takes knight (4 Upper diags; Lower by $J$) | `qqc_samepxn.cpp` | `qq_qxp` (Module 2E) + `Nw->Z` + `YxZ` | 68,000 (17,000 × 4) | **0** |
| **5F** | `Q+Q+C` + officer takes knight (incl. `Rx(corner N)`, 2 corners × 2 mixes) | `qqc_knights.cpp` | Self-contained 2-stage from `qq_b1` | 2,073,000 | **0** |
| **5G** | `Q+Q+C` + knight takes rook (2 corners × all 4 rooks, **incl. `V==J`**!) | `qqc_rooks.cpp` | Self-contained 2-stage from `qq_a1`/`qq_h1` | 187,300 (8 pairs) | **0** |
| **6** | `Q+Q+C+C` (all 2,000 states: 5,200 quiet + 24,000 ordinary/displaced $D$ + 2,400 Cap 5) | `verify_qcc_qqcc.py` | Undo other corner → `qqc_locked` (22,000) / `qq_wide` (2,000) / `qqc_knights` (800) / `qqc_retake` (800) + stat-P (800) | 31,600 legal moves across all 2,000 states | **0** |
| **Audit** | Cold independent capture-classification & seed-replay audit (`Q+Q`, `Q+C`, `Q+Q+C`) | `audit_theorem1.py` | 41,739 valid boards + 3,178 seed replays in `chess==2.0.0` | 0 unlisted captures, 0 mates, 0 illegal seeds | **0** |

**Total new C++ target states verified:** **1,032,428,620** targets (**1,032,427,900** graph targets + **720** `verify_qc_720` certificates) with **zero unresolved misses**.

---

## 3. Theorem 2: Sharp Obstruction to Eliminating Castling at 0 Pawns ($n = 4$ and $n = 6$)

Because Theorem 1 proves $W_0(n) = B_0(n)$ for all $n$, any putative universal castling-elimination lemma for 0-pawn mates would immediately close 0-pawn pairing with castling allowed. We tested this under Gate 3 and **disproved universal castling-elimination all the way down to 4 pieces and 0 pawns**:

- **4-piece 0-pawn forced-`O-O#` checkmate:**
  - Terminal placement (no rights in key): `8/8/8/8/8/8/5R2/k4RK1 b - -` (White: `Kg1, Rf1, Rf2`; Black: `Ka1`).
  - **Exhaustive retraction check (`verify_oo_and_ranks.py`):** **0** non-castling legal last moves exist (testing every piece, every empty origin, every restored Black victim type, and promotions). Why: `Rf1` checks `Ka1` along rank 1; `Rf1` cannot come from `b1..e1` (already giving check), `f2` (occupied by `Rf2`), or `g1/h1` (blocked by `Kg1`); `Kg1` cannot come from `f2/g2/h2/h1` (`Rf1` already giving check); `Rf2` cannot come from rank 1. The **unique** legal last move is `O-O#` from `8/8/8/8/8/8/5R2/k3K2R w K -`.
  - **Certified FIDE-legal proof game from standard start (71 plies, passing 75-move & 5-fold draw rules):**
    `1. e4 d5 2. exd5 Qxd5 3. c4 Qxc4 4. Bxc4 e5 5. Bxf7+ Kxf7 6. d4 exd4 7. Qxd4 Bb4+ 8. Bd2 Bxd2+ 9. Nxd2 Nf6 10. Qxf6+ Kxf6 11. a4 b5 12. axb5 a6 13. bxa6 Rxa6 14. Rc1 Ra5 15. Rxc7 Ba6 16. Rxc8 Nd7 17. Rxh8 Ra4 18. Rxh7 Ra2 19. Rxg7 Rxb2 20. Rg6+ Ke7 21. Rxa6 Rxd2 22. Ra2 Rxf2 23. Nf3 Rxg2 24. Ng5 Rxh2 25. Raxh2 Nf6 26. Nf7 Kxf7 27. Rh6 Ne4 28. Rf6+ Ke7 29. Rf2 Nc3 30. Rc2 Kd6 31. Rxc3 Kd5 32. Rf3 Kc4 33. Rf2 Kb3 34. Rf3+ Kb2 35. Rf2+ Ka1 36. O-O#`
  - **Certified FIDE-legal $J$-twin game (74 plies, Black mating with `O-O#`):** Start `1. Nf3 e6 2. Ng1 e5` followed by the rank-reflected continuation of moves `1...d5` through `36. O-O#`, terminating at `K4rk1/5r2/8/8/8/8/8/8 w - -`.
- **6-piece 0-pawn forced-`O-O#` checkmate:** `8/8/8/8/2N5/N7/5R2/2k2RK1 b - -` (Black king on `c1` rather than corner `a1`) likewise has **0** non-castling retractions (`verify_oo_and_ranks.py`).

Note: Both 4-piece and 6-piece examples *do* have reachable $J$-twins (they do not refute pairing); rather, they establish that the class of placements requiring castling in every history is nonempty even at $(n, p) = (4, 0)$, so closing castling-allowed pairing at low $n$ requires either direct pairing of castling histories or endgame constructions that explicitly include `O-O#`/`O-O-O#`.

---

## 4. Theorem 3: Tightened Castling-Allowed Pairing at 29p/8p, 28p/4p, and 27p/0–1p

### 4.1 Audit of All 3rd-Capture Exits in `Checkmate-47` (`verify6.py`)

`Four-Diagonals.md` derived its 29p/8p (`30/70` empty-4 sets, `1,515,150` layouts) and 28p/4p (`23/28` empty-6 sets, `5,175` layouts) ceilings **before** `Checkmate-47.md` and `Mirror-Proof.md` closed `30p/12p` and ruled out pawn-on-pawn Capture 2 in officer-first games across all $n$. To lift `Checkmate-47` + `Mirror-Proof` safely to $n \le 29$ ($c \ge 3$), we audited **every** point where `Checkmate-47` (`verify6.py`) and `Checkmate-31-Equality` (`sol30rook`) dismissed a branch via "no 3rd capture at 30 men" (`thrust2_castling_bounds.py`):

1. **`verify6.py` `forced` checks (7 cases):** 14 forced 3rd-capture replies — all 14 are `PxN` (**0** pawn-on-pawn). Breaks at most 1 of 6 intact pairs $\implies \ge 5$ intact pairs ($\ge 10$p at 29p, $\ge 6$p at 28p, $\ge 2$p at 27p).
2. **`verify6.py` `pre42()` parents (42 cases):** 141 direct 3rd-capture replies (`42 RxN`, `99 NxP`) — **0** pawn-on-pawn! Breaks at most 1 of 6 intact pairs $\implies \ge 5$ intact pairs.
3. **`verify6.py` `pre42()` `check` replies (27 cases):** 30 forced 3rd-capture replies — all 30 are `PxN` (**0** pawn-on-pawn) $\implies \ge 5$ intact pairs.
4. **All 47 `open` roots (`Residual-47.txt`):** Already closed for **arbitrary later captures** (including automatic draws) by `Mirror-Proof.md` (`unrestricted.py`).
5. **Officer-first branch (`Checkmate-47.md`), 3 `sol30rook` branches, 6 knight-exchange branches:** All retain $\ge 7$ opposing-pair files after Capture 2 $\implies \ge 5$ pairs at 29p ($\ge 10$p), $\ge 3$ pairs at 28p ($\ge 6$p), $\ge 1$ pair at 27p ($\ge 2$p).

Consequently, **every unmatched mate at `29p/8p`, `28p/4p`, or `27p/0–1p` (even with castling allowed) must pass after Capture 2 through a 6-blocked-file Capture-2 shape**: either one of the **54 single-triple (`30p/13p`) shapes** (`Shapes-13.csv`: 1 triple file $T$, 5 opposing-pair files, 2 empty files $H_1, H_2$) OR one of the **40 two-triple (`30p/14p`, `3+3`) shapes** (`32` home `R(Q(B))` + `31` from the `376` `(112, 122)` rows of `model4/starts`, union `40`, e.g., reachable via `1. Nc3 Nf6 2. Na4 Nd5 3. Nb6 axb6 4. Nf3 Nc3 5. dxc3` and then breaking adjacent triples simultaneously via `5... c5 6. b4 cxb4`). All remaining 6-blocked-file Capture-2 states are quadruple (`4`-pawn-file) shapes (`3` home + `48` balanced `1122` rows in `model4/starts`), every one of which has both neighboring files already empty and therefore cannot pair with an intact file on Capture 3, 4, or 5.

### 4.2 Exact Projections & Rank-Refined Ceilings (`rank29_28.py` & `thrust2_castling_bounds.py`)

- **29 pieces, 8 pawns (castling allowed):**  
  To drop to 8 locked pawns in Capture 3, a single-triple shape must break $\{T, W\}$ for an adjacent intact file $W \notin \{H_1, H_2\}$, while a two-triple `(3+3)` shape must have adjacent triples ($|T_1 - T_2| = 1$) and break $\{T_1, T_2\}$ simultaneously. Both classes are included in `rank29_28.py`; the `(3+3)` shapes contribute **`+0`** new empty-4 sets and **`+0`** new rank boxes.
  - **Surviving 4-empty-file sets: 20 / 70** (down from 30 / 70):  
    - 15 home-reachable (`50,625` each): `abcd, abce, abcf, abcg, abch, adef, afgh, bdef, bfgh, cdef, cfgh, defg, defh, dfgh, efgh`  
    - 5 interruption-only (exact union-of-boxes counts from `model4/starts`, including all `376` `(3+3)` rows): `bcde` (`49,800`), `bcdf` (`50,400`), `bcdh` (`50,625`), `cdeh` (`50,625`), `cefg` (`47,250`).
  - **10 newly proved-paired 4-empty-file sets:** `abde, abef, abfg, abgh, bcef, bcfg, bcgh, cdfg, cdgh, degh`.
  - **Structural corollary:** **50 / 70** sets of 4 empty files are proved paired at 29p/8p; in particular, **every 29-piece, 8-pawn mate whose 4 empty files do not contain 3 consecutive files has a reachable twin** (and 5 three-consecutive sets `acde, aefg, bcdg, befg, cdeg` are also proved paired).
  - **Exact rank-refined pawn-layout ceiling:** **1,008,075** (down from 1,515,150; **−33.47%**).

- **28 pieces, 4 pawns (castling allowed):**  
  For `(3+3)` shapes we include both **Way A** (adjacent triples break simultaneously + one adjacent intact pair) and **Way B** (triples break separately with two disjoint adjacent intact files $\{T_1, W_1\}$ and $\{T_2, W_2\}$); both contribute **`+0`** new empty-6 sets and **`+0`** new rank boxes.
  - **Surviving 6-empty-file sets: 22 / 28** (down from 23 / 28; 21 home + 1 E-only `bcdegh` [rem `af`]).
  - **Newly proved-paired 6-empty-file set:** `abdegh` (intact pairs on `c, f`). Total proved paired: **6 / 28** intact-pair file sets (`bd, bf, bg, bh, cf, eg`).
  - **Exact pawn-layout ceiling:** **4,950** (down from 5,175; **−4.35%**).

- **27 pieces, 0–1 pawns (castling allowed):**  
  Across all 6-blocked-file Capture-2 shapes (`54` single-triple + `40` two-triple = `94`, plus `0` from quadruple shapes), exactly **35 / 94** shapes can reach 27p/0–1p (**59 / 94** eliminated):
  - **20 / 54 single-triple (`30p/13p`) shapes** `(T, H)`: `(e,cd), (d,cf), (b,cd), (b,ad), (b,af), (b,ah), (b,cf), (b,ch), (c,ab), (d,ch), (d,ef), (e,af), (e,cf), (f,gh), (g,af), (g,ah), (g,cf), (g,ch), (g,ef), (g,eh)`.
  - **15 / 40 two-triple (`30p/14p`, `3+3`) shapes** `(H, T1T2)` (`14` home, `11` E, union `15`):
    - **3 via Way A** (simultaneous adjacent-triple breaking): `(ad,bc), (cf,de), (eh,fg)`.
    - **12 via Way B** (separate triple breaking): `(ad,be), (af,be), (af,bg), (ah,bg), (cd,be), (cf,be), (cf,bg), (cf,dg), (ch,bg), (ch,dg), (ef,dg), (eh,dg)`.

---

## 5. Reproduction & File Inventory

All scripts live in `/Users/computer/checkmate-work/tracks/t19_pairing_29p/`:
- Master runner: `bash /Users/computer/checkmate-work/tracks/t19_pairing_29p/verify_all.sh`
- Theorem 1 C++ verifiers: `qq_second.cpp`, `qq_rooks.cpp`, `qq_knight.cpp`, `qq_qxp.cpp`, `qc_retake.cpp`, `qc_knights.cpp`, `qc_samepxn.cpp`, `qc_rooks.cpp`, `qqc_locked.cpp`, `qqc_retake.cpp`, `qqc_samepxn.cpp`, `qqc_knights.cpp`, `qqc_rooks.cpp`, `verify_qc_720.cpp`, `verify_qqc_diff.cpp`
- Theorem 1 Python verifiers & certificates: `seeds_verify.py`, `verified_seeds.txt`, `qc_720_certs.txt`, `verify_qcc_qqcc.py`, `verify_qqc_diff_pxn.py`, `verify_qqc_diff_edge.py`, `audit_theorem1.py`
- Theorems 2 & 3 verifiers: `thrust2_castling_bounds.py`, `rank29_28.py`, `verify_oo_and_ranks.py`
