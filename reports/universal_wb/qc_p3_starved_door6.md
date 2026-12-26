> Historical Archive Notice (Dec 25, 2026): This referee log predates the Dec 26 Phase 3 refutations of full-state E_3 / Psi and the Dec 26 C1-C15 hybrid board-only closure. See README.md, MASTER_EXECUTIVE_REPORT.md, and reports/closure/c15_independent_cleanroom_verifier.md for authoritative current status.

# Q3 — Ruthless Cold Adversarial Audit of `P3` (Starved Door-6 Frontier & `P2`/`P3` Seam Closer)

**Auditor:** Q3 — Cold Adversarial Auditor (`P3` Break-Test)  
**Audited Targets:**
- Report: [p3_starved_door6.md](file:///Users/computer/checkmate-work/reports/universal_wb/p3_starved_door6.md)
- Shared Choreographer: [p3_choreographer.hpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_choreographer.hpp)
- Clean-Room C++20 Verifiers:
  - [p3_part1_classify.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part1_classify.cpp)
  - [p3_part2_ab.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part2_ab.cpp)
  - [p3_part2_cd.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part2_cd.cpp)
- Contract Lock: `P1`'s verbatim `in_C_ext()`, `phi_ext()`, and `classify_exit()` from [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp)

**Independent Audit Artifacts (Scratch, Zero Original Files Modified):**
- C++20 counterexample & partition harness: [q3_cpp_audit.cpp](file:///Users/computer/.gemini/antigravity/brain/a9ca6bad-ac65-4d64-b4e5-a56e6efa20e8/scratch/q3_cpp_audit.cpp)
- C++20 `v_{starve-X8c}` 3-push boundary check: [q3_x8c_3push.cpp](file:///Users/computer/.gemini/antigravity/brain/a9ca6bad-ac65-4d64-b4e5-a56e6efa20e8/scratch/q3_x8c_3push.cpp)
- Python `python-chess 2.0.0` (`assert __debug__`, no `-O`) replay, backward-predecessor & pocket audit: [q3_python_audit.py](file:///Users/computer/.gemini/antigravity/brain/a9ca6bad-ac65-4d64-b4e5-a56e6efa20e8/scratch/q3_python_audit.py)
- Table 5 / scoreboard cross-check: [check_table5_numbers.py](file:///Users/computer/.gemini/antigravity/brain/a9ca6bad-ac65-4d64-b4e5-a56e6efa20e8/scratch/check_table5_numbers.py)

---

## VERDICT: **`FAIL`** *(6 Blocking Theorem/Classification/Lifting Refutations + 4 Gate-2 Accounting & Code-to-Prose Defects)*

> [!CAUTION]
> **Executive Bottom Line:** `P3`'s engineering core is genuinely strong on the **base `(KQkq, all 12 officers alive, home knights)` frame** — every single one of `P3`'s `13 + 23,433 + 535 = 23,981` constructed dual-starter pairs is mathematically honest (`1,156 / 1,156` independently replayed in `python-chess 2.0.0` with `0` errors), and **Discovery #1 (`v_{starve-X5b}`, `16/16` orbits, `336/336` children in $\mathcal{P}$) is 100% VERIFIED PASS**.
>
> **HOWEVER, Theorem P3 ("unconditional `[T]` closure on 29/30 buckets with zero unclosed Door-6 exits") and Theorem 2.1 ("exhaustive 5-mode starvation classification") are FALSE.** Cold adversarial break-testing produced **10 dual-engine-certified legal counterexamples** (`clean_chess.hpp -UNDEBUG` + `python-chess 2.0.0`, every prefix starting from real `startpos` $s_0$ with `in_C_ext == true` and `phi_ext == 0` on every ply) plus **6 certified non-check piece-assisted starved states inside $\mathcal{C}_{\text{ext}}$** that:
> 1. **Refute Criterion `(B1)` on `X3a_INNER_PAWN_SINGLE`** (4 counterexamples with **unique** legal predecessor in $\mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!),
> 2. **Refute Criterion `(B1)` on `X3c_INNER_PAWN_CAPTURE`** (2 non-checking starved counterexamples with **unique** legal predecessor in $\mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!),
> 3. **Refute Criterion `(B1)` on `X6d_OUTER_CAP_GUARD_BREAK`** (`G3-Seal(a1) + b3xc4` and `G3-Seal(h1) + g3xf4` killing Black's last knight produce entire **depth-4+ $\mathcal{U}$-pockets**, missed completely by `P3`!),
> 4. **Refute Criterion `(B3)` on `X10a_NONPAWN_CAP_KNIGHT_CHK`** (dead `qd8 + bf8` on `P_kill_g1` leaves depth-1, depth-2, and depth-3 states strictly in $\mathcal{U}$!),
> 5. **Refute Theorem 3.2 (`v_{starve-X8c}`) Bullets #2 and #4 + expose a corrupted FEN on line 85** (missing `g2` and `Bf1`; 2nd Black push at `stm=W` stays in $\mathcal{U}$ — and `p3_part2_cd.cpp:891-896` silently appended `Nc3-b1` to hide it!; dead-`qd8` `c7-c6` stays in $\mathcal{U}$!),
> 6. **Refute Theorem 2.1's "5-mode / 6-square" completeness claim** (`6` non-check piece-assisted starved states on `{b8, b1, h7, a2, g1}` + 32-piece `b8+g8` outside `{a8,g8,h8,a1,g1,h1}`), and expose a **massive unproved lifting gap** between `p3_part2_ab`'s single `(KQkq, all-officers, home-knights)` frame and a universal theorem.

---

## 1. Clean-Room Recompilation, `python-chess 2.0.0` Torture Replay, & Choreographer Audit

### 1.1 Fresh Recompile & Execution (`-std=c++20 -O3 -UNDEBUG -Wall -Wextra`)

| Target | Build Warnings | Exit | Exact Verified Counts | Matches `p3_starved_door6.md`? |
|---|---:|---:|---|---|
| [p3_part1_classify.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part1_classify.cpp) | `0` | `0` | **`13 / 13`** `verify_in_P` pairs (`3,600` skeletons; `59,648 × 64` static trap scan) | **MISMATCH** — report claims `12/12` (lines 8, 35, 36; actual = `13`)! |
| [p3_part2_ab.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part2_ab.cpp) | `0` | `0` | **`23,433 / 23,433`** exits (`0` failed; `1,428` starved states; `336/336` `v_{starve-X5b}` children) | Grand total matches; **Table 5 overcounts `X3b_NOEP+X5a` by `112`** (see §5)! |
| [p3_part2_cd.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part2_cd.cpp) | `0` | `0` | **`535 / 535`** cases (`0` failed) | Grand total matches; **Table 2 C2 (`28` vs `26`) & Table 5 `X3a cd` (`184` vs `165`) mismatch** (see §5)! |
| `/Users/computer/checkmate-research/check.py` (read-only) | — | `0` | Manifest, material rows/overlaps, 54 shapes, archived tables all PASS | PASS |

### 1.2 Audit of `p3_choreographer.hpp` & Independent `python-chess 2.0.0` Replay (`1,156 / 1,156` Pairs)
- **Line-by-line audit of [p3_choreographer.hpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_choreographer.hpp):** **PASS (no cheating or silent bugs).** `replay_and_verify()` replays every move via `clean_chess::Game::push()` (strict FIDE legality), rejects `halfmove_clock >= 150` and `max_rep_seen >= 5` on every ply, compares exact 4-field `StateKey` `(w_bb, b_bb, turn, castling, eff_ep)`, and independently replays `m.mirror()` from real `Position::startpos()` (White to move) whenever `first_mover == BLACK`.
- **Exit-filter lock check on [p3_part2_ab.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_part2_ab.cpp):** Instrumented scratch verification against `P1`'s verbatim `!in_C_ext(u.push(e))` across all **`1,428`** starved states and **`23,433`** exits confirmed **`0` filter mismatches** (`100%` agreement on the tested `KQkq` all-officers home-knight frame; note line 960 omits `BISHOP`, which is latent-only while knights stay parked on `{b1, g1}`).
- **Independent `python-chess 2.0.0` (no `-O`, `assert __debug__`) torture replay:** Instrumented scratch builds dumped **`1,156`** dual-starter pairs covering **ALL `13`** `part1` pairs (incl. all `3` rank-8 Conor zig-zag `=N` games, `M4` Clash #1 EP, `P_trap`/`P_trap_cr0`), **`123`** stratified Regime-I pairs (`A0/A1/B`), **`85`** stratified Regime-II pairs, **ALL `64`** `R2:X3b_EP` pairs, **ALL `336`** `v_{starve-X5b}` Criterion-`B3` children, and **ALL `535`** `part2_cd` pairs (`C1–C3`, `D1–D4`, `v_{starve-X8c}`). Every single pair was replayed from real `chess.Board()` (both `s0W` directly and `tau(G_B)` mirrored via `sq ^ 56`) verifying strict legality, `< 150` halfmove clock, `< 5` repetitions, and exact 4-field `(board_fen, turn, clean_castling_rights, effective_ep)` equality: **`1,156 / 1,156` PASS (`0` failures)!**

---

## 2. Exhaustiveness vs. Sampling Audit (Gate-2 Critical Check)

### 2.1 Exact Partition of `P1`'s `2,064` Outer-Pawn Configurations (`q3_cpp_audit.cpp` Test 1)
Independently verified from `P1`'s `44 × 44 = 1,936` Regime-I + `128` Regime-II = **`2,064`** outer-pawn configurations:
- **Knightless on at least one side (`1,488` configs = `944` tested configs up to $\tau$):**
  - **One-sided knightless (`960` configs = `480` $\tau$-orbits):** `20 × 8 = 160` (`|B_N|=0, |W_N|=2`, Suite A0) + `20 × 16 = 320` (`|B_N|=0, |W_N|=1`, Suite A1), $\times 2$ by $\tau$. Included in `1,488`.
  - **Both-sides knightless (`528` configs):** `20 × 20 = 400` Regime-I (`|B_N|=|W_N|=0`, Suite B — all `400` configs tested at `stm = W`, covering `stm = B` via $\tau$) + `128` Regime-II (`64` W1+W2 tested at both `stm`, covering B1+B2 via $\tau$).
- **Remaining `2,064 - 1,488 = 576` configs (`24 × 24`):** All Regime-I configurations with **`|W_N| >= 1` AND `|B_N| >= 1`** (both sides retain `1` or `2` living knights). **Crucially, these `576` configs STILL contain huge families of Shuttle-Starved states** — via static traps on `{a8, g8, h8, a1, g1, h1}` AND piece-assisted traps on `{b8, b1, h7, a2, h2, g1, ...}` (see §4 Bug #6)!

### 2.2 What `P3` Exhaustively Verified vs. What `P3` Only Spot-Checked (or Omitted Entirely)

| Dimension of `P1`'s $\mathcal{C}_{\text{ext}}$ | `p3_part2_ab` (`23,433` exits) | `p3_part2_cd` (`535` cases) | Formal Proof in `p3_starved_door6.md`? |
|---|---|---|---|
| **Castling mask `cr in 1..15`** | **`cr = KQkq` (`15`) ONLY** (`1/15`) | `15` spot-checks (`D1`: `12` `X3a` + `3` `X7c`, 1 pawn config each) | **NONE** (zero proof lifting `23,433` `KQkq` exits to `cr = 1..14`; also misses `80` White-starved Reg-II states reachable when `BQ=0/BK=0`!) |
| **Dead frozen sliders `{Qd1, Bf1, qd8, bf8}`** | **ALL 4 ALIVE ONLY** (`0` dead-slider states!) | **`5` spot-checks total** (`D2.1`, `D2.2`, `D4 #1/#2/#5`) | **NONE — AND FALSE!** Naive lifting is refuted by `CE-P3-1a/1b/1c/1d`, `CE-P3-2a/2b`, `CE-P3-4`, `CE-P3-5b`! |
| **Displaced `Kd1/Kd8`, `P_3` rooks `Ra2/Rb1/Rg1/Rh2`** | **HOME SQUARES ONLY** (`0` displaced states!) | `2` spot-checks (`D1.2` `Kd1`, `D1.3` `Ra2`) | **NONE** |
| **`G3-Seal` corners (`a1, h1, a8, h8`, W & B sealing knights)** | **`0` states** | `26` spot-checks (`C2.1` `a1`, `C2.2` `h1`; **0** `a8/h8` mirrors, **0** `G3-Seal` `X6d`/`X9a`/`X9b`, **0** Black-knight `h1` `X8c`) | **NONE — AND FALSE!** `G3-Seal` `X6d` (`b3xc4`/`g3xf4`) produces depth-4+ $\mathcal{U}$-pockets (`CE-P3-3a/3b`)! |
| **Surviving knight positions (Suites A0/A1 & 576 configs)** | **FIXED AT `{b1,g1}` / `{b1}` ONLY** (`0` non-home knights; **`0` knight-capture exits** `X4a/X9a/X9b/X10a/X10b-N/X10c-N/X2a–c`!) | `5` blocking-knight checks (`D3.3`), `3` `X4a`, `1` `X9a`, **`0` `X9b`**, `1` `X10c Nxb6`, `4` `X2a–d` | **NONE** (Section 4 is an 8-line informal bullet list with zero formal lemmas, case analyses, or obstruction checks) |
| **Starved `X1_CASTLE_OO`** | **`0` states** | `2` spot-checks (`D2.3`, both with `h7` shielding `h1`!) | **Omitted Q2's open-`h`-file `rh8` attack (`CE-2`)** when starved! |

---

## 3. Audit of Discovery #1 (`v_{starve-X5b}`) & Discovery #2 (`v_{starve-X8c}`)

### 3.1 Discovery #1 (`v_{starve-X5b}`, `16` Orbits / `336` Children) — **VERIFIED PASS** *(with 1 minor stale code comment)*
- Independently enumerated all **`16` orbits (`32` exact `KQkq` states by $\tau$)** across Regime II `W1` (`4 wp × 2 bp`) and `W2` (`4 wp × 2 bp`) in `python-chess 2.0.0` (`q3_python_audit.py` Test 2).
- Verified representative FEN `r1bqkb1r/1pppp1pp/3P4/p7/8/8/1PPPPPPP/R1BQKB1R w KQkq -` has `22` legal 1-ply moves (`not is_checkmate()`), total legal 1-ply moves across all `16` orbits = **`336`** (`672` by $\tau$), and **every single one of the `336 / 336` children** matched its independently replayed dual-starter proof in $\mathcal{P}$ (`0` missing, `0` extra, `0` errors).
- Furthermore, inspecting all 7 subcases in `p3_part2_ab.cpp:1332-1482` confirms **none of them uses any slider (`Qd1, Bf1, qd8, bf8`)**, so `v_{starve-X5b}`'s Criterion `(B3)` collapse genuinely survives missing frozen sliders!
- *Minor hygiene:* `p3_part2_ab.cpp:1315` still carries the stale comment `(4 orbits = 8 states by tau)` (actual = `16` orbits = `32` states).

### 3.2 Discovery #2 (`v_{starve-X8c}` Pocket) — **FAIL** *(Corrupted FEN + Refutation of Theorem 3.2 Bullets #2 & #4)*
1. **Zero-Checkmate Claim — VERIFIED PASS:** Exhaustive `python-chess 2.0.0` sweep (`q3_python_audit.py` Test 3) over **`15,960`** valid states inside the `v_{starve-X8c}` pocket (`Nh1@h1, Rg1@g1, h2=g3, f2=e3, |B_N|=0, cr in {Qkq, kq}`, all `8` dead/alive subsets of `{Qd1, qd8, bf8}`, all `0..1` Black outer single pushes, all `a2 in {a2, a3}`, all `Ra1 in {a1, b1, a2}`, all legal squares for White's sole free knight `Nb1`, both turns) verified **`0` checkmates inside the pocket and `0` checkmates on any 1-ply exit**!
2. **Corrupted Representative FEN (`p3_starved_door6.md` line 85) — FAIL:** Report prints `r1bqkb1r/pppppppp/8/8/8/4P1P1/PPPPP3/RNBQK1RN b Qkq -`, which is **missing BOTH `g2` and `Bf1`** (illegal under `P1` Guard G2!). The actual FEN constructed in `p3_part2_cd.cpp:856-865` is **`r1bqkb1r/pppppppp/8/8/8/4P1P1/PPPPP1P1/RNBQKBRN b Qkq -`**.
3. **Theorem 3.2 Bullet #2 ("Any 2nd Black outer single push collapses immediately into $\mathcal{P}$") — REFUTED (`CE-P3-5a`):** See §4 Bug #5 below (`v_x8c + a7a6 + Nb1c3 + f7f6`, `stm = WHITE`, 2 Black pushes, lies strictly in $\mathcal{U}$ — and `p3_part2_cd.cpp:891-896` silently added `Nc3-b1` to flip `stm` to `BLACK`!). Only `3` Black pushes collapse unconditionally at `stm = W` (verified in `q3_x8c_3push.cpp`), or `2` Black pushes at `stm = B`.
4. **Theorem 3.2 Bullet #4 ("Any Door 1–5 exit collapses immediately into $\mathcal{P}$") — REFUTED (`CE-P3-5b`):** With `qd8` dead (legal inside $\mathcal{C}_{\text{ext}}$!), `v_x8c_noQ + c7c6` has a **unique** legal predecessor `v_x8c_noQ` $\in \mathcal{U}$, hence stays strictly in **$\mathcal{U}$**!

---

## 4. Six Blocking Theorem, Classification, & Lifting Refutations (Dual-Engine Certified)

Every counterexample below starts from real `startpos` $s_0$ (`WHITE` to move), stays `100%` inside `P1`'s verbatim `in_C_ext()` with `phi_ext == 0` at every ply `0..t-1`, and was independently verified in **both** C++20 (`clean_chess.hpp -UNDEBUG`, `q3_cpp_audit.cpp`) and `python-chess 2.0.0` (`assert __debug__`, `q3_python_audit.py`).

---

### BLOCKING BUG #1 — **Theorem-Level Refutation of Criterion `(B1)` for `X3a_INNER_PAWN_SINGLE`**

- **Claim Refuted:** Theorem P3 Clause 1 (line 24) and Table 5 Row 7 (line 138) assert that starved `X3a_INNER_PAWN_SINGLE` satisfies Criterion `(B1)` ($v \in \mathcal{P}$) unconditionally.
- **Why It Breaks:** `p3_part2_ab.cpp` keeps all 4 sliders `{Qd1, Bf1, qd8, bf8}` alive and closes starved Black `X3a` with `bp = {}` by parking the unlocked slider (`Qd8`/`Bf8`) and playing its final return move LAST (`after wp.cap_moves[1]`). When **`qd8` is dead** (for `c7-c6`), **`bf8` is dead** (for `g7-g6`), or **`qd8 + bf8` are both dead** (for `e7-e6`), **no slider exists to hold back**, and `v = u + c7-c6` (`stm = WHITE`, `KQkq`, `bp = {}`) has a **UNIQUE legal predecessor** $u \in \mathcal{C}_{\text{ext}}$ in the entire legal chess graph $G$! By `P1` Theorem C0 (backward-closure of $\mathcal{C}_{\text{ext}}$), **`v` lies strictly in $\mathcal{U}$ ($v \notin \mathcal{P}$)**!
- **Four Dual-Engine-Certified Counterexamples (ALL verified `#legal_predecessors == 1`, `pred in C_ext == True` in `python-chess 2.0.0`!):**
  1. **`CE-P3-1a` (Regime I, Starved `b_rev=0`, `qd8` dead, `c7-c6`):**
     - **39-ply prefix from $s_0$:** `b1a3 b8a6 a3c4 a6b8 c4a5 b8a6 a5c6 a6b8 c6d8 b8a6 d8c6 a6b8 c6b4 b8a6 b4d5 a6b8 d5c3 b8a6 c3b1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4d6 a3b1 d6c4 b3c4`
     - `u`: `r1b1kb1r/pppppppp/8/8/2P5/8/1PPPPPPP/RNBQKBNR b KQkq -` (`in_C_ext`, `b_rev=0`).
     - Exit `20... c7-c6` (`X3a_INNER_PAWN_SINGLE`) $\to v$: **`r1b1kb1r/pp1ppppp/2p5/8/2P5/8/1PPPPPPP/RNBQKBNR w KQkq -`** $\implies$ **UNIQUE legal predecessor `u` $\in \mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!**
  2. **`CE-P3-1b` (Regime II `W1`, Double-Starved `w_rev=0, b_rev=0`, `qd8+bf8` dead, `c7-c6`):**
     - **55-ply prefix from $s_0$:** `b1a3 b8a6 a3c4 a6b8 c4a5 b8a6 a5c6 a6b8 c6d8 b8a6 d8e6 a6b8 e6f8 b8a6 f8e6 a6b8 e6d4 b8a6 d4b5 a6b8 b5a3 b8a6 a3b1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 g1f3 g8f6 f3d4 f6g8 d4e6 f7e6 b1c3 g8f6 c3b1 f6e4 b1c3 e4d6 c3b1 d6b5 b1c3 b5a3 c3d5 a3c4 b3c4 e6d5 c4d5`
     - Exit `28... c7-c6` (`X3a_INNER_PAWN_SINGLE`) $\to v$: **`r1b1k2r/pp1pp1pp/2p5/3P4/8/8/1PPPPPPP/R1BQKB1R w KQkq -`** $\implies$ **UNIQUE legal predecessor `u` $\in \mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!** *(Note: independent predecessor enumeration also proved that child `w2 = v + d5-d6` gains alternate predecessor `c5xqd8(d6)`, so `v` is a genuine 1-ply $\mathcal{U}$-leaf requiring Criterion `(B3)`, NOT `(B1)`!)*
  3. **`CE-P3-1c` (Regime I, Starved `b_rev=0`, `bf8` dead, `g7-g6`):**
     - **35-ply prefix from $s_0$:** `g1f3 b8a6 f3d4 a6b8 d4e6 b8a6 e6f8 a6b8 f8e6 b8a6 e6d4 a6b8 d4f3 b8a6 f3g1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4d6 a3b1 d6c4 b3c4`
     - Exit `18... g7-g6` (`X3a_INNER_PAWN_SINGLE`) $\to v$: **`r1bqk2r/pppppp1p/6p1/8/2P5/8/1PPPPPPP/RNBQKBNR w KQkq -`** $\implies$ **UNIQUE legal predecessor `u` $\in \mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!**
  4. **`CE-P3-1d` (Living Piece-Trapped Knight `nb1@b1` via `a2-a3 + Nc3`, `qd8` dead, `c7-c6`):**
     - **33-ply prefix from $s_0$:** `g1f3 b8a6 f3d4 a6b8 d4c6 b8a6 c6d8 a6b8 d8c6 b8a6 c6d4 a6b8 d4f3 b8a6 f3g1 a6b8 b1c3 b8c6 g1f3 c6d4 f3g1 d4b5 g1f3 b5a3 f3g1 a3b1 a2a3 g8f6 g1f3 f6e4 f3g1 e4g3 h2g3`
     - Exit `17... c7-c6` (`X3a_INNER_PAWN_SINGLE`) $\to v$: **`r1b1kb1r/pp1ppppp/2p5/8/8/P1N3P1/1PPPPPP1/RnBQKBNR w KQkq -`** (`nb1` cannot have just moved onto `b1` because `{a3, c3, d2}` are all occupied by White!) $\implies$ **UNIQUE legal predecessor `u` $\in \mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!**

---

### BLOCKING BUG #2 — **Theorem-Level Refutation of Criterion `(B1)` for `X3c_INNER_PAWN_CAPTURE`**

- **Claim Refuted:** Theorem P3 Clause 1 (line 24) and Table 5 Row 10 (line 141) assert that starved `X3c_INNER_PAWN_CAPTURE` satisfies Criterion `(B1)` ($v \in \mathcal{P}$) unconditionally via Hatch D/E.
- **Why It Breaks:** `p3_part2_cd.cpp` D4 #1–#2 only tested `X3c` where the *non-starved* side made the capture and its opponent had `0` knights (allowing retroactive Pre-Capture Reordering before `Nxd1/Nxf8`). When the **starved side itself** (`|B_N|=0, bp={}, KQkq`) has `qd8` (or `bf8`) dead and captures a quietly parked White knight (`WN1@b6` via `c7xNb6`, or `WN1@h6` via `g7xNh6`), the resulting state `v` (`stm = WHITE`) has **ONLY ONE** legal predecessor in the entire chess graph $G$ — namely `u \in \mathcal{C}_{\text{ext}}` — making retroactive Pre-Capture Reordering **mathematically impossible**!
- **Two Dual-Engine-Certified Counterexamples (BOTH verified `#legal_predecessors == 1`, `pred in C_ext == True` in `python-chess 2.0.0`!):**
  1. **`CE-P3-2a` (Starved `b_rev=0`, `qd8` dead, `WN1@b6`, `c7xNb6`):**
     - **29-ply prefix from $s_0$:** `b1a3 b8a6 a3c4 a6b8 c4a5 b8a6 a5c6 a6b8 c6d8 b8a6 d8c6 a6b8 c6b4 b8a6 b4d5 a6b8 d5b6 b8a6 g1f3 a6c5 f3g1 c5b3 a2b3 g8f6 g1f3 f6e4 f3g1 e4g3 h2g3`
     - `u`: `r1b1kb1r/pppppppp/1N6/8/8/1P4P1/1PPPPPP1/R1BQKBNR b KQkq -` (`in_C_ext`, `b_rev=0`).
     - Exit `15... c7xb6` (`X3c_INNER_PAWN_CAPTURE`) $\to v$: **`r1b1kb1r/pp1ppppp/1p6/8/8/1P4P1/1PPPPPP1/R1BQKBNR w KQkq -`** $\implies$ **UNIQUE legal predecessor `u` $\in \mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!**
  2. **`CE-P3-2b` (Starved `b_rev=0`, `bf8` dead, `WN1@h6`, `g7xNh6`):**
     - **35-ply prefix from $s_0$:** `g1f3 b8a6 f3d4 a6b8 d4e6 b8a6 e6f8 a6b8 f8e6 b8a6 e6d4 a6b8 d4f5 b8a6 f5h6 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4d6 a3b1 d6c4 b3c4`
     - Exit `18... g7xh6` (`X3c_INNER_PAWN_CAPTURE`) $\to v$: **`r1bqk2r/pppppp1p/7p/8/2P5/8/1PPPPPPP/RNBQKB1R w KQkq -`** $\implies$ **UNIQUE legal predecessor `u` $\in \mathcal{C}_{\text{ext}} \implies v \in \mathcal{U}$!**

---

### BLOCKING BUG #3 — **Theorem-Level Refutation of Criterion `(B1)` for `X6d_OUTER_CAP_GUARD_BREAK` (Depth-4+ $\mathcal{U}$-Pockets on `G3-Seal`!)**

- **Claim Refuted:** Theorem P3 Clause 1 (line 24) and Table 5 Row 18 (line 149) assert `X6d_OUTER_CAP_GUARD_BREAK` satisfies Criterion `(B1)` ($v \in \mathcal{P}$) unconditionally (testing only `2` unsealed cases in `D4 #3–#4`, completely omitting `G3-Seal` `b3xc4` and `g3xf4`!).
- **Why It Breaks:** On `G3-Seal(a1)` (`Wa1@a1, Rb1, a2=b3, cr=Kkq`, `0` Black pushes), executing **`b3 x BN2(c4)` (`X6d_OUTER_CAP_GUARD_BREAK`)** simultaneously unseals `a1` and kills Black's 2nd knight (`Non-Starved(u) -> Starved(v)` seam!). Every reachable walk to `v` must consume BOTH Black knights on `a2->b3->c4`, leaving Black with `0` moves after `b3xc4` (eliminating all 8 other syntactic predecessors in `q3_python_audit.py` Test 4 as unreachable!). Thus `b3xc4` from `u \in \mathcal{C}_{\text{ext}}` is the **unique reachable predecessor** $\implies v \in \mathcal{U}$! Moreover, even **depth-4** `v4 = v + a7a6 + Ng1f3 + f7f6` (`stm = WHITE`, 2 Black pushes!) stays strictly in **$\mathcal{U}$**: running `Ra1-a2-a3-a1-b1` after `a2xb3` prevents `Wa1` from entering `a1` before `b3xc4`, forcing $\ge 2$ White moves (`-> b3 -> a1`) after `b3xc4`, which exhausts both Black moves and ends strictly at `stm = BLACK != v4.turn`! Exact mirror holds for `G3-Seal(h1) + g3xf4`!
- **Two Dual-Engine-Certified Counterexamples:**
  1. **`CE-P3-3a` (`X6d`, `G3-Seal(a1)` + `b3xc4` — Q2's `CE-3c`):**
     - **22-ply prefix from $s_0$:** `b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6a5 f3g1 a5c4`
     - Exit `12. b3xc4` (`X6d_OUTER_CAP_GUARD_BREAK`) $\to v$: **`r1bqkb1r/pppppppp/8/8/2P5/8/1PPPPPPP/NRBQKBNR b Kkq -`** $\in \mathcal{U}$; depth-4 `v4 = v + a7a6 + g1f3 + f7f6` (`r1bqkb1r/1pppp1pp/p4p2/8/2P5/5N2/1PPPPPPP/NRBQKB1R w Kkq -`) ALSO $\in \mathcal{U}$!
  2. **`CE-P3-3b` (`X6d`, `G3-Seal(h1)` + `g3xf4`):**
     - **30-ply prefix from $s_0$:** `g1f3 b8a6 h1g1 a6b8 f3d4 b8a6 d4f5 a6b8 f5g3 b8a6 g3h1 a6b8 b1a3 g8f6 a3b1 f6e4 b1a3 e4g3 a3b1 b8a6 h2g3 a6b8 b1a3 b8a6 a3b1 a6b4 b1a3 b4d5 a3b1 d5f4`
     - Exit `16. g3xf4` (`X6d_OUTER_CAP_GUARD_BREAK`) $\to v$: **`r1bqkb1r/pppppppp/8/8/5P2/8/PPPPPPP1/RNBQKBRN b Qkq -`** $\in \mathcal{U}$ (plus symmetric depth-4 continuation $\in \mathcal{U}$)!

---

### BLOCKING BUG #4 — **Theorem-Level Refutation of Criterion `(B3)` for `X10a_NONPAWN_CAP_KNIGHT_CHK` (Depth-3 $\mathcal{U}$-Pocket!)**

- **Claim Refuted:** Theorem P3 Clause 3 (line 28), Table 2 Mode S5 (line 64), and Table 5 Row 28 (line 159) assert `X10a_NONPAWN_CAP_KNIGHT_CHK` satisfies 1-ply Criterion `(B3)` ($N^+(v) \subseteq \mathcal{P}$) across `P_kill_g1` and the `Non-Starved(u) -> Starved(v)` seam.
- **Why It Breaks (`CE-P3-4` = Q2's `CE-1`):** `p3_part2_cd.cpp` Suite C3 (`2/2`) only tested `P_kill_g1` with **`qd8` and `bf8` alive**. When `qd8` and `bf8` are already dead inside $\mathcal{C}_{\text{ext}}$ (`30`-ply prefix `g1f3 g8f6 f3g5 f6h5 b1a3 h5f4 a3c4 f4h3 c4e5 h3g1 g5h3 b8a6 e5c6 a6b8 c6d8 b8a6 d8e6 a6b8 e6f8 b8a6 f8e6 a6b8 e6c5 b8a6 c5a4 a6c5 a4c3 c5e4 c3b5 e4d6` $\to u$: `r1b1k2r/pppppppp/3n4/1N6/8/7N/PPPPPPPP/R1BQKBnR w KQkq -`, `in_C_ext == true`, `phi_ext == 0`), **`16. Nb5xd6+` (`X10a_NONPAWN_CAP_KNIGHT_CHK`)** hits `v` (`r1b1k2r/pppppppp/3N4/8/8/7N/PPPPPPPP/R1BQKBnR b KQkq -`), and **BOTH** inner-pawn replies `w1 = v + c7xd6` and `w2 = v + e7xd6` — PLUS depth-3 `w1 + a2-a3` and `w1 + f2-f3` — **remain strictly in $\mathcal{U}$** (`c7xd6` is forced as Black's last move, preceded by `WN2 x BN2(d6)+`, locking $(m_W, m_B) \equiv (0, 0) \pmod 2$)!

---

### BLOCKING BUG #5 — **Refutation of Theorem 3.2 (`v_{starve-X8c}`) Pocket Exit Claims #2 & #4 + Silent Test-Rigging in `p3_part2_cd.cpp`**

- **Claims Refuted:** Theorem 3.2 (lines 32, 91–95) asserts that every exit from the `v_{starve-X8c}` pocket (`Nh1@h1, Rg1@g1, |B_N|=0, BK=BQ=1`, $\le 1$ Black outer push) collapses **immediately into $\mathcal{P}$**, specifically naming *"Any 2nd Black outer single push (`f7-f6`/`h7-h6`)"* and *"Any Door 1–5 exit (`e7-e6`, double pushes, etc.)"*.
- **Two Concrete Refutations:**
  1. **`CE-P3-5a` (2nd Black Outer Push at `stm = WHITE` Stays Strictly in $\mathcal{U}$):**
     - Real `v_{starve-X8c}` (`30`-ply prefix from $s_0$ + `16. f2xe3`): `r1bqkb1r/pppppppp/8/8/8/4P1P1/PPPPP1P1/RNBQKBRN b Qkq -` (report line 85 corrupted this FEN to `.../PPPPP3/RNBQK1RN`, dropping `g2` and `Bf1`!).
     - Continuing `16... a7-a6 17. Nb1-c3 f7-f6` reaches **`v2 = r1bqkb1r/1pppp1pp/p4p2/8/8/2N1P1P1/PPPPP1P1/R1BQKBRN w Qkq -`** (`2` Black outer pushes, `stm = WHITE`). To flip parity via `Rh1-h2-h3-h1`, `h2xg3` must precede `f2xe3`, forcing `Nh1` to enter `h1` via `-> f2 -> h1` ($\ge 2$ White moves) AFTER `f2xe3`, which consumes BOTH Black pushes and ends strictly at `stm = BLACK != v2.turn` (`f2xe3` before `h2xg3` requires $\ge 6$ White moves after `h2xg3`, impossible with 2 Black moves). **Hence `v2 \in \mathcal{U}`!**
     - **Caught Silent Workaround in `p3_part2_cd.cpp:891-896`:** The author literally hit this exact obstruction in a comment (`"after Nf2-h1 (stm = B) there is no 3rd Black move! Instead test ... + Nc3-b1 (stm = B)"`) and appended an extra White move `Nc3-b1` to make the test pass while still claiming in Theorem 3.2 that *"any 2nd Black outer push"* collapses to $\mathcal{P}$!
  2. **`CE-P3-5b` (Door-1 Exit `c7-c6` with Dead `qd8` Stays Strictly in $\mathcal{U}$):**
     - **50-ply prefix from $s_0$** (killing `qd8` before sealing `h1`) + `26. f2xe3` (`X8c`) reaches `v_x8c_noQ`: `r1b1kb1r/pppppppp/8/8/8/4P1P1/PPPPP1P1/RNBQKBRN b Qkq -` $\in \mathcal{U}$.
     - Playing Door-1 exit `26... c7-c6` reaches **`r1b1kb1r/pp1ppppp/2p5/8/8/4P1P1/PPPPP1P1/RNBQKBRN w Qkq -`**, which `q3_python_audit.py` proved has **`#legal_predecessors == 1`** — uniquely `c7-c6` from `v_x8c_noQ` $\in \mathcal{U}$ — **hence strictly in $\mathcal{U}$**!

---

### BLOCKING BUG #6 — **Refutation of Theorem 2.1 ("Exhaustive 5-Mode / 6-Square Classification") & Unproved Lifting Gap**

- **Claim Refuted:** Theorem 2.1 (lines 48–65) claims `p3_part1_classify.cpp` Part 1C (`59,648 × 64`) proves the exact set of zero-reversible-move knight squares is `{a8, g8, h8, a1, g1, h1}` and *"every Shuttle-Starved state $u \in \mathcal{C}_{\text{ext}}$ belongs to one of five exact modes S1–S5"* (with Mode S5 narrowed exclusively to `P_kill_g1` on `X10a_CHK`).
- **Why It Breaks:** `p3_part1_classify.cpp` Part 1C **completely omitted both `P_3` rook squares `{a2, h2, a7, h7}` AND all knight blockers** (own or enemy knights). In reality, **non-check piece-assisted starvation occurs inside $\mathcal{C}_{\text{ext}}$ on numerous squares OUTSIDE `{a8, g8, h8, a1, g1, h1}`** — including **`b8, b1, h7, a2`** (and mirrors `h2, a7`), PLUS non-check `g1`!
- **Six Dual-Engine-Verified Reachable Non-Check Starved States Inside $\mathcal{C}_{\text{ext}}$ (`q3_cpp_audit.cpp` Test 2, all `in_C_ext == true`, `!in_check`, `count_reversible_cr_moves(BLACK) == 0`):**
  1. **`nb8 @ b8`** (`a7-a6` + White `Nc6` + `h2xg3`): `rnbqkb1r/1ppppppp/p1N5/8/8/6P1/PPPPPPP1/R1BQKBNR b KQkq -`
  2. **`nb1 @ b1`** (`a2-a3` + White `Nc3` + `h2xg3`, **0 Black pushes!**): `r1bqkb1r/pppppppp/8/8/8/P1N3P1/1PPPPPP1/RnBQKBNR b KQkq -` *(and with `qd8` dead + `c7-c6`, yields `CE-P3-1d` $\in \mathcal{U}$!)*
  3. **`nh7 @ h7`** (`f7-f6 + bf8` + White `Ng5`, `h7xg6 + a2xb3`): `r1bqkb1r/1pppp1pn/p4pp1/6N1/8/1P6/1PPPPPPP/R1BQKB1R b KQkq -`
  4. **`na2 @ a2`** (`Bc1` + White `Nb4 + Nc3`, `a2xb3`): `r1bqkb1r/pppppppp/8/8/1N6/1PN5/nPPPPPPP/R1BQKB1R b KQkq -`
  5. **`ng1 @ g1` (non-check!)** (`f2-f3` + White `Nh3`, `a2xb3`): `r1bqkb1r/pppppppp/8/8/8/1P3P1N/1PPPP1PP/RNBQKBnR b KQkq -`
  6. **32-Piece 0-Capture Piece-Assisted Double-Trap (`nb8@b8` + `ng8@g8`):** `rnbqkbnr/1pppp1p1/p1N2p1p/8/8/8/PPPPPPPP/R1BQKBNR b KQkq -` (`32` pieces, `0` captures, `0` Black reversible moves!).
- **Missing Lifting Theorem:** Even aside from Bugs #1–#5, `p3_starved_door6.md` provides **no formal lifting proof** extending `p3_part2_ab`'s single `(cr=KQkq, all-officers, home-knights)` frame to `(cr in 1..14, dead sliders, displaced K/R, G3-Seal, arbitrary living knights, starved X9b [0 tests!], open-h-file starved O-O, and the 576 both-sides-knights configs)`.

---

## 5. Gate-2 Arithmetic & Code-to-Prose Discrepancies (`check_table5_numbers.py`)

1. **`p3_part1_classify` Witness Count (`12` vs. Actual `13`):** Report lines 8, 35, 36 claim `12 / 12` witnesses (and grand total `23,980`), but `p3_part1_classify.cpp` actually executes **`13`** `verify_in_P` calls (`5` mixed + `3` rank-8 `=N` + `3` Lemma P3/Clash #1 + `2` `P_trap`/`P_trap_cr0` $\implies$ `23,981` total, or `24,317` counting the `336` `v_{starve-X5b}` children).
2. **Table 5 `X3b_NOEP` + `X5a` Overcount (`+112`):** In `p3_part2_ab` stdout, pure `X3b` = `5,436`, pure `X5a` = `1,162`, and combined `R2:X3b/X5a` = `312` (`184 + 128`), totaling **`6,910`**. Table 5 (lines 139 & 144) lists `X3b_NOEP (ab) = 5,628` and `X5a (ab) = 1,394`, summing to **`7,022`** (**overcounted by `112`**!). Also `R2:X8b/X10 (282)` is silently lumped into `X8b (ab = 5,586)` rather than split across `X8b/X10b/X10c`.
3. **Table 5 `X3a (cd)` & Table 2 Suite `C2` Mismatches:** Table 5 line 138 lists `X3a (cd) = 184` (actual `X3a`-tagged count in `p3_part2_cd` = **`165`**, or `173` even counting all `D3` + `X8c e7e6`); Table 2 line 62 lists `28 / 28` for Mode S3 + `3 / 3` for Mode S4 = `31` (actual `p3_part2_cd` has **`26`** S3/X8c + **`3`** S4 = **`29`** C2 cases).
4. **Corrupted `v_{starve-X8c}` FEN & Stale Comment:** Line 85 drops `g2` and `Bf1` (`.../PPPPP3/RNBQK1RN` vs actual `.../PPPPP1P1/RNBQKBRN`); `p3_part2_ab.cpp:1315` has stale comment `(4 orbits = 8 states by tau)`.

---

## 6. Honest Gate-4 Status & Concrete Remediation Checklist for `FINAL PASS`

### What IS Already Proved/Verified (`[T]` / `[C]`)
- **Base `(cr=KQkq, all 12 officers alive, home knights)` Knightless Frontier:** `100%` exhaustive over all `1,488` knightless outer-pawn configs (`944` tested configs, `1,428` starved states, `23,433 / 23,433` exits verified in `clean_chess.hpp` + `1,156`-pair cross-engine replay in `python-chess 2.0.0`).
- **Discovery #1 (`v_{starve-X5b}`):** All `16/16` orbits (`32/32` by $\tau$) and all `336/336` legal 1-ply children verified in $\mathcal{P}$ across both engines (and structurally robust to dead frozen sliders).
- **`v_{starve-X8c}` Zero-Checkmate Property:** Exhaustively verified `0` pocket mates and `0` 1-ply exit mates across `15,960` valid pocket states (incl. all dead `{Qd1, qd8, bf8}`).
- **Conor's Zig-Zag `=N` Gate (`X6c` rank-4 & rank-8), `P_trap` Refutation, `M4` Clash #1 EP Fix, `M4` Candidate V1, & `535` Concrete Spot-Check Witnesses** (verified dual-engine).

### Exact Remediation Required Before `P3` Can Earn `FINAL PASS`
1. **Replace Unsound `(B1)`/`(B3)` Claims with a Unified Finite Zero-Mate Dead-End Pocket Closure Theorem** (synced with `P1`/`P2`/`P7`!):
   - Explicitly classify and close EVERY genuine starved/seam $\mathcal{U}$-pocket: (i) **`v_{starve-X5b}`** (`X5b`, depth-1 `B3`), (ii) **dead-slider starved `X3a` (`c7-c6`/`g7-g6`/`e7-e6`, `CE-P3-1a/1b/1c/1d`) & `X3c` (`c7xNb6`/`g7xNh6`, `CE-P3-2a/2b`)** (verify zero checkmates + all children/exits collapse into $\mathcal{P}$!), (iii) **`G3-Seal` `X6d` (`b3xc4`/`g3xf4`, `CE-P3-3a/3b`)** (exact depth-4+ zero-mate pocket + all exits in $\mathcal{P}$!), (iv) **dead-slider `X10a_CHK` (`P_kill_g1` + `P_kill_b1`, `CE-P3-4`)** (depth-3 zero-mate pocket), and (v) **corrected `v_{starve-X8c}` pocket (`CE-P3-5a/5b`)** (absorbing `2` Black pushes at `stm=W` AND dead-`qd8/bf8` Door-1 replies, proving zero mates and collapse at `3` Black pushes / `Nh1-f2` / `ra8-b8` / non-dead-slider exits!).
2. **Fix Theorem 2.1 Classification:** Upgrade `p3_part1_classify.cpp` Part 1C to include `P_3` rooks `{a2, h2, a7, h7}` AND `1..2` knight blockers, and replace the false "6-square / 5-mode" claim with the true complete classification (including non-check piece-assisted traps on `{b8, b1, h7, a2, h2, a7, g1, ...}`).
3. **Prove a Real, Case-Complete Universal Lifting Theorem (Zero Hand-Waving!):** Formally prove AND test lifting across ALL `15` `cr` masks, ALL `16` dead-slider subsets `{Qd1, Bf1, qd8, bf8}`, ALL displaced `{Kd1, Kd8, Ra2..Rh2}`, ALL `4` `G3-Seal` corners (both W and B sealing knights), ALL `80` `BQ=0/BK=0` Regime-II states, arbitrary living-knight placements & knight-capture exits (explicitly adding starved **`X9b`** [currently `0` tests!], starved **`X4a`** non-mate, starved **`X1_CASTLE_OO`** with open-`h`-file `rh8` [`CE-2`], and starved **`X9a/X9b`** on `G3-Seal`).
4. **Fix All 4 Gate-2 Prose/Arithmetic Bugs:** Fix line 85's corrupted `v_{starve-X8c}` FEN, update `12/12` $\to$ `13/13`, fix Table 5's `+112` `X3b/X5a` overcount and `X3a(cd)`/`C2` counts, split `R2:X8b/X10` cleanly, remove the silent `Nc3-b1` workaround in `p3_part2_cd.cpp:891-896`, and fix the stale comment on `p3_part2_ab.cpp:1315`.


---
---

# Round-2 Cold Adversarial Re-Audit (`Q3` — Post-Overhaul Verification & Multi-Axis Lifting Break-Test)

**Auditor:** `Q3` (Cold Adversarial Auditor)  
**Target Audited:** Round-2 Overhaul of [p3_starved_door6.md](file:///Users/computer/checkmate-work/reports/universal_wb/p3_starved_door6.md) and all 5 verifiers in `/Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/` (`p3_choreographer.hpp`, `p3_part1_classify.cpp`, `p3_part2_ab.cpp`, `p3_part2_cd.cpp`, `p3_part3_q3_remediation.cpp`, `p3_python_verify.py`).  
**Round-2 Verdict:** **`FAIL` (5 Concrete Dual-Engine-Verified Local Soundness/Exhaustiveness Defects Remaining — ZERO Unclosed `W != B` Threats; Fast Surgical Round-3 Patch Will Yield `FINAL PASS`!)**

---

## R2.1 — Executive Verdict & High-Signal Scoreboard

`P3`'s Round-2 structural overhaul was massive and resolved **100% of Round-1's 6 blocking refutations**, **all 10 `CE-P3-1a..5b` counterexamples**, **all 6 Round-1 piece-assisted traps**, **`Q2`'s `(B3-6)` sync**, **all 4 Gate-2 arithmetic/FEN defects** (`13 + 23,433 + 536 + 2,197 = 26,179` primary pairs, `26,515` incl. `336` `v_{starve-X5b}` children), and compiled all 4 C++20 verifiers with **`0` warnings under `-Wall -Wextra -Werror`** plus `2,197 / 2,197` dual-engine `python-chess 2.0.0` verification and `check.py` exit `0`.

**Critical Big-Picture Finding for Universal `W = B`:** Our ruthless simultaneous multi-axis adversarial break-testing found **ZERO genuine `W != B` soundness breaks** — the unified `(B1)/(B2)/(B3-6)` closure architecture and the Zero-Mutual-Trap Theorem (`0` mutual traps) both **SURVIVED** every multi-axis attack we threw at them!

**Why Round 2 Must Still Return `FAIL` (Strict Gate-2 / Gate-3 Bar):** Our independent dual-engine adversarial audit uncovered **5 concrete, reproducible blocking defects** (2 false mathematical claims in Formal Lifting Theorem 4.1 under simultaneous multi-axis interactions, 2 false `[T]` exhaustiveness claims verified against `P1`'s exact `in_C_ext()`, and 1 Guard-G2 bug in the `27,456`-state zero-mate sweep), plus 2 minor cosmetic defects. Every single one is surgically fixable in a fast Round-3 patch:

| # | Severity | Target & Claim Broken | Dual-Engine-Verified Defect / Counterexample | Impact on Universal `W = B` |
|---|---|---|---|---|
| **R2-1** | **BLOCKING** | Thm 4.1 Axis 3 (`p3_starved_door6.md:136`): *"Depth 2 (`stm=B`): dead-slider inner push + non-check White move $\in \mathcal{P}$"* | **`CE-R2-P3-1`:** `CE-P3-3a` (`G3-Seal(a1) + b3xc4`) + dead dark-squared `bf8` + `g7-g6` + `Nd4-b3` (`w2 = r1bqk2r/pppppp1p/6p1/8/2P5/1N6/1PPPPPPP/NRBQKB1R b Kkq -`) stays **strictly in $\mathcal{U}$ at Depth 2** (and Depth 3 `a7-a6`)! | **None** — closes cleanly at **Depth 4** (`+ a7-a6 + h2-h3`: `39p` vs `36p` verified in `python-chess 2.0.0`), still inside `(B3-6)`! |
| **R2-2** | **BLOCKING** | Thm 4.1 Axis 2 (`p3_starved_door6.md:120`): *"Depth-2 Closure (every checking White move $m_W: v \to w$): $w \notin \mathcal{M}$"* | **`CE-R2-P3-2`:** With `|W_N| = 2`, exhaustive `python-chess 2.0.0` scan finds **`26` legal Depth-1 checkmates $w \in \mathcal{M}$** inside dead-slider `(B3-2)` (`Nb5-c7#` with `qd8` dead + `WN2@e6`; `Nf5-g7#` with `bf8` dead + `WN2@e6`/`h7`; `Nf5xg7#` with `qd8+bf8` dead + `c7-c6` + `WN2@e6`)! | **None** — all 26 lie **directly in $\mathcal{P}$** via `Qd8-c7 -> Nb5xQc7#` / `Bf8-g7 -> Nf5xBg7#` (`19p` vs `16p` verified in `python-chess 2.0.0`: Depth-1 `(B1)` exit edges out of $\Pi(v)$!). |
| **R2-3** | **BLOCKING** | `Q3-5A` (`p3_part3_q3_remediation.cpp:1479-1490` & report lines 36, 110, 156, 226): *"`[T]` ALL `120 / 120` newly reachable `BQ=0/BK=0` Reg-II states (`2,148 / 2,148` exits)"* | Against `P1`'s exact `in_C_ext()`: (a) inline filter silently **dropped `16` genuine `X8a_ROOK_LAST_CR_F_VAC` exits** (`h8g8` when `BQ=0,BK=1` and `a8b8` when `BK=0,BQ=1` in `W1`, violating Guard G1 since `f7` is dead!), and (b) omitted **`12` newly reachable `P_3`-rook states (`228` exits)** (`ra8@a7` in `W1`: `4`; `rh8@h7` in `W1/W2`: `8`). True count = **`132` states (`264` by $\tau$), `2,392` exits**! | **None** — all `16` `X8a` exits close via King 5-cycle `Ke8-f7-f6-e6-f7-e8` (also giving Table 6 Row 22 its first `16` verified `X8a` pairs!), and all `12` `P_3` states close identically. |
| **R2-4** | **BLOCKING** | Thm 2.1(3) (`p3_part1_classify.cpp` Part 1C & report lines 75–78): *"`[T]` exact `19`/`30`/`32` non-check piece-assisted trapping squares (`114,889 x 64`)"* | Part 1C hardcoded all 4 sliders `{Qd1, Bf1, qd8, bf8}` alive and kings on `{e1, e8}`, omitting **`f1, f8`** at `k=1`, **`d1, e1, f1, d8, e8, f8`** at `k=2`, and **`d1, f1, h2, h7, d8, f8`** at `k=3`! Dual-engine legal games from `s_0` landing inside `p1_exact::in_C_ext()` confirmed for **`f1` (`k=1`), `f8` (`k=1`), and `e1` (`k=2`, `Kd1`)**! | **None** — our independent `115,995`-config sweep over `P1`'s full `44×44` Regime-I lattice (incl. `C5/D5/F5`, all 16 dead-slider masks, & `Kd1/Kd8`) **CONFIRMED `0` mutual 2-Black-knight traps** and unchanged `k=0` static sets (`{a8,g8,h8}` / `{a1,g1,h1,a8,g8,h8}`)! |
| **R2-5** | **BLOCKING** | Zero-Mate Sweep (`p3_part3_q3_remediation.cpp:1051-1056` & report lines 37, 133, 227): *"`[T]` ALL `27,456` states across ALL 3 `(B3-6)` pockets"* | For `kind=1,2` (`CE-P3-3b`, `v_{starve-X8c}`, `WK=0`), `dmask & 1` **illegally removed `Bf1`** (violating `P1` Guard G2 `WK=0 => Bf1 alive`) while **NEVER removing `Qd1`**; for `kind=0` (`CE-P3-3a`, `WK=1`), `Bf1` was never removed; `e7-e6`, multi-inner-push combos (`c7-c6+g7-g6`), and White pocket pushes were omitted. | **None** — our independent `127,648`-state `python-chess 2.0.0` sweep fixing Guard G2 and including `Qd1`/`Bf1` dead, `e7-e6`, combos, and White pocket moves confirmed **`0` pocket mates and `0` 1-ply exit mates**! |
| **R2-6** | Minor | Cosmetic / Prose Cleanup | Table 6 Row 26 (`X9b`) has unescaped `|` in `` `|W_N|=0, WK=0` `` breaking Markdown table columns; stale `(B3-5)` / `80 / 80` comments remain in `p3_part2_cd.cpp:887` and `p3_part3_q3_remediation.cpp:8,13,689,1363`; document `bf8`-dead Depth-3/Depth-5 branch on `CE-P3-5a`. | Cosmetic only — fix in same Round-3 pass. |

---

## R2.2 — Fresh Clean-Room Recompile, Run, & Round-1 Fix Verification (100% PASS)

All 4 C++20 verifiers were freshly compiled with `clang++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror -I/Users/computer/checkmate-work/include` and executed alongside `p3_python_verify.py` (no `-O`, `assert __debug__`) and `/Users/computer/checkmate-research/check.py`:

| Verifier | Build (`-Wall -Wextra -Werror`) | Exact Output & Counts Verified |
|---|---|---|
| `p3_part1_classify.cpp` | `0` warnings, exit `0` | `3,600` skeletons (`non-g1=0, non-g8=0`), `13/13` Part 1B pairs, `114,889` Part 1C configs (`0` mutual traps) |
| `p3_part2_ab.cpp` | `0` warnings, exit `0` | `944` orbits (`1,488/1,488` by $\tau$), `1,428` starved states, **`23,433 / 23,433`** exits + **`336`** `v_{starve-X5b}` children, exact split `R2:X3b/X5a/X8b/X10c` tags, fixed line 1315 comment |
| `p3_part2_cd.cpp` | `0` warnings, exit `0` | **`536 / 536`** cases (`C1=461, C2=30, C3=2, D1=18, D2=9, D3=11, D4=5`), `v_{starve-X8c}` honestly split into `Exit-Depth4-stmB` & `Exit-3BlackPushes-stmW` |
| `p3_part3_q3_remediation.cpp` | `0` warnings, exit `0` | **`2,197 / 2,197`** cases (`Q3-1=19, Q3-2=12, Q3-3=5, Q3-4=7, Q3-5=2,154`), `27,456` sweep, `120`-state `2,148/2,148` `BQ=0/BK=0` Reg-II |
| `p3_python_verify.py` (`python-chess 2.0.0`, no `-O`) | exit `0` | **`2,197 / 2,197`** pairs verified from real `chess.Board()` (`0` errors, `0` mismatches, max plies `89`, max halfmove clock `16 < 150`) |
| `/Users/computer/checkmate-research/check.py` | exit `0` | All 4 manifest/table/shape suites passed (`CHECK_EXIT=0`) |
| **Table 6 Arithmetic Partition** | **Exact** | `13 + 23,433 + 536 + 2,197 = 26,179` primary pairs (`26,515` incl. `336` `v_{starve-X5b}` children) — every bucket row matches stdout verbatim (once Row 26's unescaped `\|W_N\|` pipe is fixed)! |

All 6 Round-1 blocking refutations (`CE-P3-1a..5b`, real `v_{starve-X8c}` FEN `.../PPPPP1P1/RNBQKBRN`, all 6 Round-1 piece-assisted traps, starved `X9b`, open-`h` `O-O`, `G3-Seal X9a`) and all 4 Round-1 Gate-2 arithmetic bugs are verified **100% fixed**.

---

## R2.3 — Detailed Dual-Engine Proofs of the 5 Blocking Round-2 Defects

### Defect R2-1 (`CE-R2-P3-1` — Simultaneous Multi-Axis Break of Theorem 4.1 Axis 3 Line 136)
- **Claim Refuted:** `p3_starved_door6.md` line 136 asserts that inside all 3 sealed-corner `(B3-6)` pockets (`CE-P3-3a`, `CE-P3-3b`, `v_{starve-X8c}`), *"Depth 2 (`stm=B`): ... dead-slider inner push (`CE-P3-5b`: `v_x8c_noQ + c7-c6`) + non-check White move $\in \mathcal{P}$"*.
- **Counterexample (`CE-R2-P3-1` — `CE-P3-3a` + Dead Dark-Squared `bf8` + `g7-g6` + `Nd4-b3` Plug):**
  - Pre-exit `u` (`p1_exact::in_C_ext(u) == true`, reached legally in 34 plies from `s_0`):  
    `r1bqk2r/pppppppp/8/8/2nN4/1P6/1PPPPPPP/NRBQKB1R w Kkq -`
  - Depth 0 (`W`: `b3xc4`, `X6d`, `!in_C_ext`): `v0 = r1bqk2r/pppppppp/8/8/2PN4/8/1PPPPPPP/NRBQKB1R b Kkq -`
  - Depth 1 (`B`: `g7-g6`, dead-slider inner push): `w1 = r1bqk2r/pppppp1p/6p1/8/2PN4/8/1PPPPPPP/NRBQKB1R w Kkq -`
  - Depth 2 (`W`: `Nd4-b3`, non-check White move plugging `b3`!): `w2 = r1bqk2r/pppppp1p/6p1/8/2P5/1N6/1PPPPPPP/NRBQKB1R b Kkq -`
- **Airtight Proof that `w2 ∈ R(s_0) \ R(s_0^dag) ⊂ U`:**
  1. Missing Black pieces at `w2` are `{nb8, ng8, bf8}`. All 8 White pawns are alive (`a2 -> b3 -> c4`, others unmoved on rank 2).
  2. Both `b3` (`LIGHT`) and `c4` (`LIGHT`) are light squares, `b1` is `LIGHT`, and `a1` (`DARK`) is sealed behind White's unmoved `b2` pawn — whereas `bf8` is a **DARK-squared** bishop! Thus `bf8` can **never** be captured on `b3`, `c4`, `b1`, or `a1`.
  3. Exhaustive 1-ply legal predecessor enumeration of `w2` in `python-chess 2.0.0` finds 8 formal predecessors: the 3 knight captures `{d4,a5,c5}xnb3` require `bf8` captured on light squares `b3`/`c4` (unreachable), the 2 pawn moves `c3-c4`/`d3xc4` require `a2` teleporting off `a2->b3->c4` (unreachable), leaving ONLY the 3 quiet moves `{d4,a5,c5}->b3` from `w1`, whose **unique** legal predecessor is `g7-g6` from `v0`.
  4. Therefore `bf8` died before `g7-g6` (never moved: `0` moves) and `b3xc4` killed the 2nd Black knight before `g7-g6`. If `Ra1` left `K_2 = {a1, b1}` after `a2xb3` to flip parity, `Na1` could not enter `a1` until after `b3xc4`, requiring `3` White moves (`Nc5-b3, Nb3-a1, Nd4-b3`) after `b3xc4` vs. only `1` Black move (`g7-g6`) — impossible!
  5. Hence every legal game to `w2` has `#W ≡ 2(a2->c4) + 1(Ra1->b1) + 1(Na1->a1) + 1(WN2->b3) ≡ 1 (mod 2)` and `#B ≡ 1(g7-g6) + 1(nb8,ng8 -> b3,c4) ≡ 0 (mod 2)`, matching `s_0` (`#W ≡ #B + 1`) and **impossible from `s_0^dag`** (`#W ≡ #B`). (By the same invariant, Depth 3 `w2 + a7-a6` also stays in $\mathcal{U}$.)
- **Why `(B3-6)` Survives (Verified Depth-4 Closure):** At Depth 4 (`w2 + a7-a6 + h2-h3`, `stm = B`), `s_0^dag` executes `g7-g6` + `Bf8-g7-h6-f8` (3-cycle) BEFORE `Nxf8` (via `d5-e3-f1` without touching `g6`), plays `h2-h3` early, kills `bn2` with `b3xc4`, then plays `a7-a6, Nd4-b3` (`stm = B`). Verified constructively in `python-chess 2.0.0` (`s_0 = 39` plies vs `s_0^dag = 36` plies, exact 4-field `StateKey` match!).

### Defect R2-2 (`CE-R2-P3-2` — 26 Depth-1 Checkmates Inside Dead-Slider `(B3-2)`, Refuting Line 120)
- **Claim Refuted:** `p3_starved_door6.md` line 120 asserts for dead-slider `(B3-2)`: *"Depth-2 Closure (every checking White move $m_W: v \to w$, e.g., `Nb5-d6+` or `Ne4-f6+`): $w \notin \mathcal{M}$"*.
- **Counterexample (`CE-R2-P3-2` — `|W_N| = 2` Multi-Axis Interaction):** Exhaustive `python-chess 2.0.0` scan finds **`26` legal Depth-1 checkmates $w \in \mathcal{M}$** immediately after dead-slider `X3a`:
  - `u = r1b1kb1r/pppppppp/4N3/1N6/8/1P4P1/1PPPPPP1/R1BQKB1R b KQkq -` (`p1_exact::in_C_ext(u) == true`, `|B_N|=0, |W_N|=2`, `qd8` dead) $\xrightarrow{\text{c7-c6}}$ `v` $\xrightarrow{\text{Nb5-c7#}}$ `w = r1b1kb1r/ppNppppp/2p1N3/8/8/1P4P1/1PPPPPP1/R1BQKB1R b KQkq -` (**CHECKMATE!** `WN2@e6` guards `d8`!).
  - Symmetrically `Nf5-g7#` (`bf8` dead, `g7-g6`, `WN2@e6` or `WN2@h7`) and `Nf5xg7#` (`qd8+bf8` dead, `c7-c6`, `WN2@e6`).
- **Why `W = B` Survives (Direct Depth-1 `(B1)` Closure into $\mathcal{P}$):** Every single one of these 26 checkmates lies **directly in $\mathcal{P}$** — `Qd8-c7` (or `Bf8-g7`) is a 1-move slider step that itself flips parity by `1` (no 3-cycle needed!), followed immediately by `Nb5xQc7#` (or `Nf5xBg7#`)! Verified constructively in `python-chess 2.0.0` (`s_0 = 19` plies vs `s_0^dag = 16` plies, exact `StateKey` match!). Line 120 must split the Depth-1 checking branch into (i) 2-knight mates $\in \mathcal{P}$ (Depth-1 exit edges leaving $\Pi(v)$) and (ii) non-mate checks $\to$ Depth-2 replies $\in \mathcal{P}$, and add constructive witnesses to `p3_part3_q3_remediation.cpp`!

### Defect R2-3 (`Q3-5A` Exhaustiveness Audit Against `P1`'s Exact `in_C_ext()`)
- Running `Q3-5A`'s inline exit filter (`p3_part3_q3_remediation.cpp:1479-1490`) side-by-side against verbatim `p1_exact::in_C_ext(u.push(e))` on all `120` `K_2` states proved:
  1. **`16` Genuine `X8a_ROOK_LAST_CR_F_VAC` Exits Silently Dropped:** In `W1` (`f7` dead!), `h8g8` (when `BQ=0, BK=1`, `ra8 ∈ {a8,b8}`, `4` `wp` masks = `8` exits) and `a8b8` (when `BK=0, BQ=1`, `rh8 ∈ {h8,g8}`, `4` `wp` masks = `8` exits) drop Black's **last** castling right (`cr_B -> 0`) while `f7 != F7`, violating `P1` Guard G1 (`!in_C_ext(v)`!). They close cleanly via the King 5-cycle `Ke8-f7-f6-e6-f7-e8`.
  2. **`12` Newly Reachable `P_3`-Rook States (`228` Exits) Omitted:** `p1_exact::in_C_ext()` permits `ra8@a7` in `W1` (`BQ=0, a7-a6`, `bp_hold_kqkq=2 > 1`: `4` states) and `rh8@h7` in `W1` & `W2` (`BK=0, h7-h6`, `bp_hold_kqkq=2 > 1`: `4 + 4 = 8` states). True exhaustive count = **`132` states (`264` by $\tau$), `2,392` exits** (`2,148 + 16 + 228`).

### Defect R2-4 (Theorem 2.1(3) Part 1C Missing Dead-Slider & `Kd1/Kd8` Trapping Squares)
- Extending Part 1C across all `339,320` cap-budget-consistent configs (including all 16 dead-slider subsets respecting Guard G2 & `{Kd1, Kd8}` respecting Guard G1) + `115,995` exact `P1` `44×44` Regime-I `|B_N|=2` configs (incl. `{C5, D5, F5}`):
  - **`k = 0` Static Sets & Zero-Mutual-Trap Theorem CONFIRMED 100% INVARIANT:** `k=0` legal = `{a8,g8,h8}` (`3`), `k=0` rev = `{a1,g1,h1,a8,g8,h8}` (`6`), **`0 / 115,995` mutual 2-Black-knight traps**!
  - **Missing Piece-Assisted Squares Omitted by `p3_part1_classify.cpp:258-267`:**
    - `k = 1` omits **`f1, f8`**; `k = 2` omits **`d1, e1, f1, d8, e8, f8`**; `k = 3` omits **`d1, f1, h2, h7, d8, f8`**.
    - Three real legal games from `s_0` landing strictly inside `p1_exact::in_C_ext()` (`0` Black reversible moves, non-check) verified in both engines:
      - `k=1 sq=f1` (`Bf1` dead, `WK=1`, `f2xe3`, `WN@g3`): `r1bqkb1r/pppppppp/8/8/8/4PNN1/PPPPP1PP/R1BQKn1R b KQkq -`
      - `k=1 sq=f8` (`bf8` dead, `BK=1`, `f7xe6`, `WN@g6`): `r1bqkn1r/ppppp1pp/4p1N1/8/8/1P6/1PPPPPPP/R1BQKB1R b KQkq -`
      - `k=2 sq=e1` (`Kd1`, `Qd1` dead, `cr=kq`, `ng8@g8`, `WN1@d3`, `WN2@f3`): `r1bqk1nr/ppppp1p1/5p1p/8/8/3N1N2/PPPPPPPP/R1BKnB1R b kq -`

### Defect R2-5 (`p3_part3_q3_remediation.cpp:1051-1056` Guard-G2 Bug in Zero-Mate Sweep)
- Lines 1051–1056 removed `Bf1` on `kind=1,2` (`WK=0`, **illegal** under `P1` Guard G2!) and never removed `Qd1` on `kind=1,2` or `Bf1` on `kind=0`, while omitting `e7-e6` and multi-inner-push combos.
- Independent `python-chess 2.0.0` sweep across **`127,648`** Guard-G2-valid states across all 3 families (incl. `Qd1` dead on all 3, `Bf1` dead on `CE-P3-3a`, `e7-e6`, all dead-slider inner combos, and White pocket pushes `a2-a3`/`h2-h3`/`c4-c5`/`f4-f5`/`e3-e4`) independently certified **`0` pocket mates and `0` 1-ply exit mates** — `P3` simply needs to fix lines 1051–1056 to run the Guard-G2-clean sweep in C++20!

---

## R2.4 — Surgical Round-3 Remediation Checklist (Fast Path to Guaranteed `FINAL PASS`)

1. **Fix `p3_part1_classify.cpp` Part 1C & Theorem 2.1(3):** Include all valid dead-slider subsets $D \subseteq \{Qd1, Bf1, qd8, bf8\}$ (respecting Guard G2) and `{Kd1, Kd8}` (respecting Guard G1) in Part 1C; update the exact `k = 1, 2, 3` square lists in `p3_starved_door6.md` §3 (noting `{f1, f8}` at `k=1`, `{d1, e1, f1, d8, e8, f8}` at `k=2`, `{d1, f1, h2, h7, d8, f8}` at `k=3`) and verify `0` mutual traps across the expanded scan!
2. **Fix `p3_part3_q3_remediation.cpp` Suite `Q3-5A` (`132` states, `2,392` exits):**
   - Lock the exit filter to `P1`'s exact Guard G1 (`!(cr_B_after == 0 && !is_w2)` — capturing all **`16` `X8a_ROOK_LAST_CR_F_VAC` exits** via King 5-cycle `Ke8-f7-f6-e6-f7-e8` and populating Table 6 Row 22!).
   - Add the **`12` `P_3`-rook states** (`ra8@a7` in `W1`: `4`; `rh8@h7` in `W1/W2`: `8`; **`228` exits**) so the exhaustive `BQ=0/BK=0` Reg-II audit truly covers **ALL `132 / 132` states (`264` by $\tau$) and `2,392 / 2,392` exits**!
3. **Fix `p3_part3_q3_remediation.cpp` Zero-Mate Sweep (lines 1051–1056):** Enforce `P1` Guard G2 (`Qd1` removable on all 3 families; `Bf1` removable ONLY on `kind == 0` `CE-P3-3a` where `WK=1`; NEVER remove `Bf1` on `kind == 1, 2`) and include `e7-e6` + dead-slider inner combos!
4. **Add Constructive Witnesses + Patch Theorem 4.1 Axes 2 & 3 (`p3_starved_door6.md` lines 120, 136, 138):**
   - **Axis 2 (line 120):** Replace the false *"$w \notin \mathcal{M}$"* claim with the exact 2-branch split: (i) 2-knight Depth-1 checkmates (`Nb5-c7#` / `Nf5-g7#` / `Nf5xg7#`, `CE-R2-P3-2`) $\in \mathcal{P}$ directly via `Qd8-c7 -> Nb5xQc7#` / `Bf8-g7 -> Nf5xBg7#` (Depth-1 exit edges leaving $\Pi(v)$), and (ii) non-mate checks $\to$ Depth-2 replies $\in \mathcal{P}$; add constructive `Nb5-c7#` & `Nf5-g7#` pairs to `Q3-1` + `p3_python_verify.py`!
   - **Axis 3 (line 136 & 138):** Correct Depth-2 collapse for `CE-R2-P3-1` (`CE-P3-3a` + dead dark-squared `bf8` + `g7-g6` + `Nd4-b3` plug stays in $\mathcal{U}$ through Depth 3 and closes at **Depth 4** inside `(B3-6)`!) and add its constructive Depth-4 pair + `bf8`-dead `CE-P3-5a` Depth-5 pair to `Q3-2` + `p3_python_verify.py`!
5. **Cosmetic & Hygiene Cleanup:** Escape `\|W_N\|` in Table 6 Row 26 (`X9b`), update stale `(B3-5)` / `80 / 80` comments in `p3_part2_cd.cpp:887` and `p3_part3_q3_remediation.cpp:8,13,689,1363`, update Table 6 totals programmatically, and re-run all 4 C++20 verifiers (`-Werror`, `0` warnings) + `p3_python_verify.py` + `check.py`!


---
---

# Round-3 Final Verification Audit (`Q3` — Post-Surgical Patch Closure)

**Auditor:** `Q3` (Cold Adversarial Auditor)  
**Target Audited:** Round-3 Edition of [p3_starved_door6.md](file:///Users/computer/checkmate-work/reports/universal_wb/p3_starved_door6.md) and all 5 verifiers in `/Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/`.  
**Round-3 Verdict:** **`FINAL PASS` (0 Blocking Soundness, Lifting, Exhaustiveness, or Gate-2/Gate-4 Defects Remaining!)**

---

## R3.1 — Clean-Room Recompile, Re-Run & `python-chess 2.0.0` Verification (100% PASS)

All 4 C++20 verifiers were freshly compiled with `clang++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror -I/Users/computer/checkmate-work/include` and executed cleanly alongside `p3_python_verify.py` (no `-O`, `assert __debug__`) and `/Users/computer/checkmate-research/check.py`:

| Verifier / Check | Build / Status | Exact Verified Output |
|---|---|---|
| `p3_part1_classify.cpp` | `0` warnings (`-Werror`), exit `0` | `3,600` skeletons (`non-g1=0, non-g8=0`), `13/13` Part 1B pairs, **`357,168`** exact `P1` `C_ext` Part 1C configs (`215,864` with `\|B_N\|>=1`, `85,108` with `\|B_N\|=2`, **`0` mutual traps**, exact `k=0(3/6), k=1(14), k=2(30), k=3(35)` square lists matching report verbatim!) |
| `p3_part2_ab.cpp` | `0` warnings (`-Werror`), exit `0` | `944` orbits (`1,488/1,488` by $\tau$), `1,428` starved states, **`23,433 / 23,433`** exits + **`336`** `v_{starve-X5b}` `(B3-1)` children |
| `p3_part2_cd.cpp` | `0` warnings (`-Werror`), exit `0` | **`536 / 536`** cases (`C1=461, C2=30, C3=2, D1=18, D2=9, D3=11, D4=5`), `0` stale comments |
| `p3_part3_q3_remediation.cpp` | `0` warnings (`-Werror`), exit `0` | **`2,452 / 2,452`** cases (`Q3-1=22, Q3-2=17, Q3-3=5, Q3-4=10, Q3-5=2,398`), **`240,640`-state Guard-G2-clean sweep** (`0` pocket mates, `0` 1-ply exit mates), **`132 / 132`** `BQ=0/BK=0` Reg-II states (`120` `K_2` + `12` `P_3` = **`2,392 / 2,392`** exits incl. **`16 / 16` `X8a`**) |
| `p3_python_verify.py` (`python-chess 2.0.0`, no `-O`) | exit `0` | **`2,452 / 2,452`** dual-starter pairs verified from real `chess.Board()` (`0` errors, `0` mismatches, max plies `89`, max halfmove clock `16 < 150`) |
| `/Users/computer/checkmate-research/check.py` | exit `0` | All 4 manifest/table/shape suites passed (`CHECK_EXIT=0`) |
| **Independent `Q3` `P1`-Lock Check (`r3_p1_lock_check`)** | exit `0` | Across all **`132`** `Q3-5A` states (`120` `K_2` + `12` `P_3`) vs verbatim `!p1_exact::in_C_ext(u.push(e))`: **`filter_missed = 0`, `filter_extra = 0`**, exact **`2,392 / 2,392`** exits! |
| **Table 6 Programmatic Audit** | exit `0` | All `31` rows strictly 5 columns (Row 26 pipe fixed!); exact column 5 sum = **`26,434`** (`13 + 23,433 + 536 + 2,452`, `26,770` incl. `336` `v_{starve-X5b}` children); `0` stale strings across `.cpp`/`.hpp`/report body |

---

## R3.2 — Verification of All 5 Round-2 Checklist Items (`R2-1..R2-5`) + `R2-6` Cosmetics

1. **`R2-1` (`CE-R2-P3-1` & `bf8`-dead `CE-P3-5a`):** **PASS.** Axis 3 line 143–145 removes the Depth-2 overclaim on `G3-Seal` + dead-slider + plug, documents Depth-4 closure of `CE-R2-P3-1` inside `(B3-6)`, and adds dual-engine-verified witnesses for `CE-R2-P3-1` Depth-4 (`1/1`) and `bf8`-dead `CE-P3-5a` Depth-5 (`4/4` legal replies `e7xf6, g7xf6, Ke8-f7, Ke8-f8`).
2. **`R2-2` (`CE-R2-P3-2` Depth-1 2-Knight Checkmates):** **PASS.** Axis 2 line 125–127 replaces the false `$w \notin \mathcal{M}$` claim with the exact 2-subcase split classifying 2-knight Depth-1 mates as direct Depth-1 `(B1)` exit edges landing in $\mathcal{P}$ (`Qd8-c7 -> Nb5xQc7#`, `Bf8-g7 -> Nf5xBg7#`, `g7-g6 + Nxg6 + Nf5-g7#`), with `3/3` mate families dual-engine verified in `Q3-1` + `python-chess 2.0.0`.
3. **`R2-3` (`Q3-5A` `132`-State `P1`-Locked Exhaustion):** **PASS.** Independently verified against verbatim `p1_exact::in_C_ext()`: `0` missed exits, `0` extra non-exits across all `132` states (`120` `K_2` + `12` `P_3`) and all `2,392` exits (including all `16/16` `X8a_ROOK_LAST_CR_F_VAC` exits via King 5-cycle `{Ke8-f7-f6-g6-f7-e8}`, populating Table 6 Row 22!).
4. **`R2-4` (Part 1C Exact `P1` `C_ext` Exhaustion + `f1, f8, e1` Traps):** **PASS.** `p3_part1_classify.cpp` Part 1C now scans exact `P1` `44×44` Regime-I + `128` Regime-II with Guards G1–G3, dead sliders, and `Kd1/Kd8` (`357,168` total configs, `215,864` with `|B_N|>=1`, `85,108` with `|B_N|=2`, `0` mutual traps; `k=1` exact 14 squares match `Q3`'s independent audit square-for-square), and `Q3-4` dual-engine verifies all `3` new traps (`nf1@f1`, `nf8@f8`, `ne1@e1`, total `10/10` across all 9 piece-assisted traps).
5. **`R2-5` & `R2-6` (Guard-G2 Zero-Mate Sweep & Hygiene):** **PASS.** `p3_part3_q3_remediation.cpp:1239-1325` strictly enforces Guard G2 (`Qd1` removable on all 3 families; `Bf1` removable on `kind=0` `CE-P3-3a` ONLY; `e7-e6` + all dead-slider inner combos + White pocket moves) auditing **`240,640`** states with `0` pocket mates and `0` 1-ply exit mates. Row 26 pipe formatting and all stale comments are clean, and Gate-4 epistemic labeling (`[T]` / `[C]` / `[T[int]]` / `[O]`) is 100% honest.

**Final Sign-Off (`Q3`):** **`FINAL PASS`** — `P3` (Starved Door-6 Frontier & `P2`/`P3` Seam Closer) is certified clean-room verified and ready to lock into the `Universal W = B` synthesis!
