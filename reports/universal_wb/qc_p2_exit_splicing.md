> Historical Archive Notice (Dec 25, 2026): This referee log predates the Dec 26 Phase 3 refutations of full-state E_3 / Psi and the Dec 26 C1-C15 hybrid board-only closure. See README.md, MASTER_EXECUTIVE_REPORT.md, and reports/closure/c15_independent_cleanroom_verifier.md for authoritative current status.

# Q2 — Ruthless Cold Adversarial Audit of `P2` (Universal Non-Starved First-Exit Splicing Theorem)

**Auditor:** Q2 — Cold Adversarial Auditor (`P2` Break-Test)  
**Audited Targets:**
- [p2_exit_splicing.md](file:///Users/computer/checkmate-work/reports/universal_wb/p2_exit_splicing.md)
- [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md) (exact seam contract lock)
- [verify_cage_geometry.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_cage_geometry.cpp)
- [verify_congestion_bfs.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_congestion_bfs.cpp)
- [verify_clutter_and_rook_shuttles.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_clutter_and_rook_shuttles.cpp)
- [verify_splicing_witnesses.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_splicing_witnesses.cpp)
- [cross_check_python.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/cross_check_python.py)

---

## VERDICT: **`FAIL`** (6 Blocking Loopholes / Concrete Counterexamples + Seam/Accounting Errors)

Every existing `P2` verifier compiles and passes its own assertions, and many of `P2`'s core constructions (Door 3 Combined King/Rook fallback, Door 1 self-blocking 5-cycles, `X2d`, `X4b`, `X6a/b/c`, `X3b_EP` active-EP leaf catch) are strong. **However, cold adversarial break-testing produced 9 concrete, dual-engine-certified legal counterexamples** — each starting from `startpos` $s_0$, staying 100% inside `P1`'s exact `in_C_ext()` predicate with `phi_ext == 0` on every ply `0..t-1`, 100% **Non-Starved** at $u$ (explicit White and Black reversible shuttles certified), and exiting into its exact `P1` `ExitClass` bucket — that **directly refute Theorem P2 itself** (Criterion `(B3)` on `X10a_CHK` is **FALSE**) and break `P2`'s stated proofs across Doors 1, 2, 3, 4, and 5.

---

## 1. Independent Clean-Room Recompilation & Verifier Audit

All 4 C++20 verifiers were recompiled from scratch with `clang++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -I/Users/computer/checkmate-work/include` and executed alongside `cross_check_python.py` (no `-O`, `assert __debug__`) and `/Users/computer/checkmate-research/check.py`:

| Verifier | Build (`-Wall -Wextra`) | Result | Counts Matched Against `p2_exit_splicing.md`? |
|---|---|---|---|
| `verify_cage_geometry.cpp` | Clean (`0` warnings) | PASS | `3,728` configs; min main comp `34`; Door 3 `2,676 = 2,672 + 4`, `0` fail; CHECK 3 `0`; CHECK 4 `f2` / `a3`; CHECK 4b `0` / `420`; CHECK 5 `c4 d4`. **Exact match (but CHECK 4 omits open-file rooks — see Bug #2!).** |
| `verify_congestion_bfs.cpp` | **3 warnings** (`cycle_piece_homes`, `allow_evacuate_white_b1`, `valid` unused) | PASS | `135/135` (`max plies=25`) + 4 Door 4 checks + PART 1 `0`. Exact match. |
| `verify_clutter_and_rook_shuttles.cpp` | Clean (`0` warnings) | PASS | `108/108` (`max plies=17`), combined `135 + 108 = 243/243`. Exact match. |
| `verify_splicing_witnesses.cpp` | Clean (`0` warnings) | PASS | `37/37` dual-starter pairs + 2 `C_ext` survivors + 3 U-leaves. Exact match. |
| `cross_check_python.py` | `assert __debug__` | PASS | `12/12` dual-starter pairs. Exact match. |
| `checkmate-research/check.py` | `assert __debug__` | PASS | Manifest, material rows/overlaps, 54 shapes, archived tables all PASS. |

### Honest Passes Under Cold Stress-Testing
- **Knight-graph connectivity (`CHECK 1`) with corner rooks added:** Independent Python sweep adding worst-case corner rooks on `{a1/b1/a2, h1/g1/h2, a8/b8/a7, h8/g8/h7}` confirmed **`0` rank 2–7 squares** ever disconnect (min main component drops from `34` to `30`, isolated set unchanged `{a1, g1, h1, a8, g8, h8}` / `+b8` for `Kd8`).
- **Door 3 Combined King/Rook (`CHECK 2`) with open-file `ra8`/`rh8` rook rays added:** Independent sweep across all `1,460` `f2`-vacated `P1` outer-pawn configs incorporating open `a`-file `ra8` and open `h`-file `rh8` attacks confirmed **`0` newly tube-trapped configs** (`1,456` King odd-cycle + the exact same `4` tube-trapped configs where all 4 knights are dead and `h2, h3` are empty, and `X7a/X7b/X8a` all clear `WK -> 0` unlocking `Rh1-h2-h3-h1`).
- **`X0_CR0` (cond. on `SA-19`), `X2a–X2d` (incl. sealed-corner `Na8xc7#`, `Nh8xf7#`), `X4b`, `X6a`, `X6b`, `X6c`:** Survived adversarial attack even in the shuttle-starved regime (modulo the `X10a_CHK` refutation and `12` vs `13` miscount below).

---

## 2. Six Blocking Loopholes & Concrete Certified Counterexamples

Every counterexample below (`CE-1` through `CE-5a`) was independently verified in **both** `python-chess 2.0.0` (`assert __debug__`) and C++20 `clean_chess.hpp` (`-UNDEBUG`) against **`P1`'s verbatim `in_C_ext()`, `phi_ext()`, and `classify_exit()`** from [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp).

---

### BLOCKING BUG #1 — **Theorem-Level Refutation of Criterion `(B3)` for `X10a_CHK` (and Theorem P2 Itself!)**

- **Claim Refuted:** Theorem P2 (lines 33–36), Section 3.5(3) (lines 228–234), and Section 4 Row 28 (line 278) claim that `X10a_NONPAWN_CAP_KNIGHT_CHK` satisfies Criterion `(B3)` — i.e., **every** legal 1-ply reply $v \xrightarrow{m'} w$ enters $\mathcal{P}$ ($N^+(v) \subseteq \mathcal{P}$) unconditionally because every inner-pawn capture (`c7xd6`, `e7xd6`, `g7xf6`, `b7xc6`, `d7xe6`) unlocks a rank-8 slider (`Qd8-c7`, `Bf8-e7`, `Bc8-b7`).
- **Why It Breaks:** Inside $\mathcal{C}_{\text{ext}}$ under full `KQkq`, **`qd8` and `bf8` can ALREADY be dead**! When `qd8` and `bf8` are dead and Black's surviving knight `ng1` is trapped on `g1` by `Nh3`, **neither `c7xd6` nor `e7xd6` unlocks ANY rank-8 slider** (`bc8` is still blocked by `b7, d7`; `ra8, ke8, rh8` are frozen by `KQkq`). The same break hits `g7xf6` when only `bf8` is dead (`N x N(f6)+`) and `c7xd6` when only `qd8` is dead (`N x N(d6)+`).
- **Concrete Certified Counterexample (`CE-1`):**
  - **30-ply prefix to $u_1 \in \mathcal{C}_{\text{ext}}$ (`phi_ext == 0` at every ply):**  
    `g1f3 g8f6 f3g5 f6h5 b1a3 h5f4 a3c4 f4h3 c4e5 h3g1 g5h3 b8a6 e5c6 a6b8 c6d8 b8a6 d8e6 a6b8 e6f8 b8a6 f8e6 a6b8 e6c5 b8a6 c5a4 a6c5 a4c3 c5e4 c3b5 e4d6`
  - **`FEN(u_1)`:** `r1b1k2r/pppppppp/3n4/1N6/8/7N/PPPPPPPP/R1BQKBnR w KQkq -`
  - **100% Non-Starved at $u_1$:** White shuttle `Nb5-d4` (`h3f4` also legal), Black shuttle `Nd6-f5` (`d6c4` also legal).
  - **First Exit (`X10a_NONPAWN_CAP_KNIGHT_CHK`):** `16. Nb5xd6+` $\to v_1$: `r1b1k2r/pppppppp/3N4/8/8/7N/PPPPPPPP/R1BQKBnR b KQkq -`.
  - **Legal 1-ply replies at $v_1$:** `{e8f8, e8d8, c7d6, e7d6}`.
  - **BOTH inner-pawn children $w_1 = v_1 + \texttt{c7xd6}$ (`r1b1k2r/pp1ppppp/3p4/8/8/7N/PPPPPPPP/R1BQKBnR w KQkq -`) and $w_2 = v_1 + \texttt{e7xd6}$ (`r1b1k2r/pppp1ppp/3p4/8/8/7N/PPPPPPPP/R1BQKBnR w KQkq -`) LIE STRICTLY IN $\mathcal{U}$ ($w_1, w_2 \notin \mathcal{P}$)!**
  - **Rigorous Proof that $w_1 \in \mathcal{U}$ (identical for $w_2$):**
    1. Consider **any** legal walk $W$ from $s_0$ or $s_0^\dagger$ to $w_1$ (`stm = WHITE`, `cr = KQkq`).
    2. Since `cr = KQkq` and `{a7, b7, d7, e7, f7, g7, h7}` are on rank 7, `{ra8, bc8, ke8, rh8}` and those 7 pawns never moved. Moreover `ng1` could not have entered `g1` on Black's last move (`e2` has a White pawn, `h3` has White's `Nh3`, and `f3` checks `Ke1`, illegal on Black's turn).
    3. Hence the **last move** $w_{-1} \to w_1$ MUST be `c7 x ?(d6)`. Since all 8 White pawns and all 6 White non-knight officers are alive at $w_1$, the captured piece MUST be White's missing knight `WN2` on `d6` (giving check to `Ke8` at $w_{-1}$!).
    4. Therefore the move $w_{-2} \to w_{-1}$ (White) MUST be `WN2` moving onto `d6+`, so at $w_{-2}$ (`stm = WHITE`) all 8 Black pawns are still on rank 7, `cr = KQkq`, `ng1` is already trapped on `g1` by `Nh3`, and `qd8, bf8` are already dead (having had `0` legal moves prior to capture).
    5. Consequently, NO surviving Black piece at $w_{-1}$ could have made the Black move $w_{-3} \to w_{-2}$! Thus Black's missing knight `BN2` MUST have been alive on `d6` at $w_{-2}$ and captured on **Dark `d6`** by `WN2 x BN2(d6)+`!
    6. Parity in **every** legal walk to $w_1$: White moves $m_W \equiv c(b1)+c(g1)+c(h3)+c(d6) = 1+0+1+0 \equiv 0 \pmod 2$; Black moves $m_B \equiv (c(b8)+c(g8)+c(g1)+c(d6)) + 1_{\texttt{c7xd6}} = (0+1+0+0) + 1 \equiv 0 \pmod 2$. Reaching `stm = WHITE` from $s_0^\dagger$ requires $m_B \equiv m_W + 1 \pmod 2$, a contradiction (`0 != 1 mod 2`). **Thus $w_1, w_2 \in \mathcal{U}$!**
    7. **Depth-3 Persistence Outside $\mathcal{C}_{\text{ext}}$:** Even 1 ply further, **$w_1 + \texttt{a2-a3}$** (`r1b1k2r/pp1ppppp/3p4/8/8/P6N/1PPPPPPP/R1BQKBnR b KQkq -`, `3` plies outside $\mathcal{C}_{\text{ext}}$!) and **$w_1 + \texttt{f2-f3}$** ALSO remain strictly in $\mathcal{U}$ by the exact same backward forcing (`a2-a3` is White's last move, so Black's last move before it is still forced to be `c7 x WN2(d6)` preceded by `WN2 x BN2(d6)+`!).
- **Required Fix:** `X10a_CHK` does NOT satisfy 1-ply `(B3)` (nor even 2-ply `N^{2+}(v) \subseteq \mathcal{P}`). `P1`/`P2` must either generalize `(B3)` to a bounded-depth checkmate-free dead-end pocket criterion (depth 3: $v \to w \to w' \to w''$, proving zero mates in the pocket and that every Black reply from `w' = w + {a2-a3, f2-f3}` enters $\mathcal{P}$) or absorb these finite dead-end pockets into the cutset reduction.

---

### BLOCKING BUG #2 — **Proof & Verifier Refutation of Door 4 (`X1_CASTLE_OO`, Theorem 3.1 & `verify_cage_geometry.cpp` CHECK 4): Open `h`-File `rh8` Attacks `h1`!**

- **False Claims Refuted:**
  - `p2_exit_splicing.md` line 207: *"`O-O` uncovers zero Black rays, `verify_cage_geometry.cpp` CHECK 4 certifies that `f2` (Black knight `Nf2`, when `f2` vacated) is the **UNIQUE** square on the entire chessboard from which a Black piece can legally attack `h1` at $v$."*
  - `p2_exit_splicing.md` lines 208–212: Claims Case 4A (`Kg1-h1` 5-cycle from $\rho(v)$) or Case 4B (9-ply `Nf2` evacuation from $\rho(v)$) closes every Non-Starved `O-O` exit.
- **Why It Breaks:** `verify_cage_geometry.cpp` CHECK 4 (lines 287–290) ONLY computed `knight_attacks(H1)` and completely forgot **Black's rook `rh8` on `h8` along an open `h`-file** (`h2` off `h`-file via `h2xg3`/`h2xg3xf4`, `h7` off `h`-file via `h7xg6`/`h7xg6xf5`)! Executing `O-O` moves `Rh1` off `h1`, **uncovering `rh8`'s ray onto `h1` and `h2`**. When `BK = 1`, `rh8` cannot evacuate without breaking `cr(v)`, and when `|W_N| = |B_N| = 0` and `f2` is intact, **NO piece can interpose on the `h`-file** and `Kg1` has **ZERO legal moves**!
- **Concrete Certified Counterexample (`CE-2`):**
  - **28-ply prefix to $u_2 \in \mathcal{C}_{\text{ext}}$ (`phi_ext == 0` at every ply):**  
    `b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 g1f3 g8f6 f3h4 f6e4 h4g6 h7g6 c3b5 e4g3 b5d4 g3f1 d4f5 f1g3 h2g3 g6f5 a1b1 c6b4 b1a1 b4d5 a1b1 d5f4 g3f4 a8b8`
  - **`FEN(u_2)`:** `1rbqkb1r/ppppppp1/8/5p2/5P2/8/PPPPPPP1/1RBQK2R w Kk -`
  - **100% Non-Starved at $u_2$:** White shuttle `Rb1-a1`, Black shuttle `rb8-a8`.
  - **First Exit (`X1_CASTLE_OO`):** `15. O-O` (`e1g1`) $\to v_2$: `1rbqkb1r/ppppppp1/8/5p2/5P2/8/PPPPPPP1/1RBQ1RK1 b k -`.
  - **Machine-Verified Failure of Theorem 3.1's Proof:**
    - `h1` and `h2` are **both attacked by `rh8`** (`is_attacked_by(BLACK, H1) == True`).
    - At $\rho(v_2)$, `Kg1-h1` is **ILLEGAL**, and `Kg1` has **0 legal moves**.
    - Exhaustive BFS over the **entire** quiet CR-preserving component of $\rho(v_2)$ visits all `16` reachable states (`Ra1` on `{a1,b1}`, `ra8` on `{a8,b8}`, `Rf1`/`Qd1` on `{e1,f1,d1}`) and proves **`v_2` is 100% UNREACHABLE from $\rho(v_2)$ by ANY quiet CR-preserving walk!**
- **Secondary Door 4 Gap (Case 4B `Nf2` Congestion):** `P2`'s hardcoded 9-ply sequence `1. Rf1-e1 Nf2-g4 2. Kg1-h1 Ng4-y ...` (lines 210–211) assumes `g4` and `y in {e5, h6, f6}` are empty of knights; if a White or Black knight occupies `g4` (or `e5` under `{f6, h6}` pawns), `1... Nf2-g4` is illegal or a capture unless preceded by a conjugated knight evacuation walk `E` (never stated or verified for Door 4!).
- **Required Fix:** Fix CHECK 4 to audit all piece types (not just knights); add **Pre-`h7xg6` `O-O` Reordering** from $s_0^\dagger$ (execute `O-O` + Corridor 5-Cycle while `h7` still shields `h1` from `rh8`, then execute `h7xg6`/`h7xg6xf5` — note `v_2` itself DOES lie in $\mathcal{P}$ under this retroactive construction!); and wrap Case 4B inside Lemma 2.3's conjugated evacuation `E · C · E^{-1}` when knights occupy `g4` or `{e5, f6, h6}`.

---

### BLOCKING BUG #3 — **Systematic `P2`/`P3` Seam Abyss: Non-Starved $u$ $\to$ Starved $v$ (`X8c`, `X3c`, `X6d`)**

- **The Contract Crack:**
  - Theorem P2 (line 24) promises closure of **every** first exit from a **Non-Starved $u \in \mathcal{C}_{\text{ext}}$**.
  - `P2`'s Handoff Contract to `P3` (line 282) states: *"`P3` ONLY needs to handle states $u \in \mathcal{C}_{\text{ext}}$ where at least one side has **zero** legal check-free CR-preserving reversible shuttles at $u$."*
  - Yet in Section 4 (Rows 10, 18, 24), `P2` silently shifts the condition from **Starved $u$** to **Starved $v$** — because `P2`'s post-exit cycles (`X8c` 13-ply Unseal 7-Cycle, `X3c` 6-ply check-resolution lift + Lemma 2.3, `X6d` forward Rook 3-cycle) **crash whenever the exit move $e: u \to v$ captures a side's last free shuttle!** Every such edge falls into the crack between `P2` and `P3`.
- **Three Concrete Certified Counterexamples (100% Non-Starved $u \in \mathcal{C}_{\text{ext}}$ $\to$ 0-shuttle $v$):**
  1. **`CE-3a` (`X8c_UNSEAL_H_CORNER_F_MOVE` via `f2 x N(e3)`):**
     - **22-ply prefix to $u$ (`in_C_ext`, `phi_ext = 0`):** `g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1c3 e4g3 h2g3 b8c6 c3b1 c6e5 b1c3 e5c4 c3b1 c4e3`
     - `FEN(u)`: `r1bqkb1r/pppppppp/8/8/8/4n1P1/PPPPPPP1/RNBQKBRN w Qkq -` — **Non-Starved** (`Nb1-c3` & `ne3-f5`).
     - Exit `12. f2xe3` (`X8c`) $\to v$: `r1bqkb1r/pppppppp/8/8/8/4P1P1/PPPPP1P1/RNBQKBRN b Qkq -`.
     - **Failure:** Black has **0 shuttles at $v$** (`|B_N(v)| = 0`, `BK = BQ = 1`). `P2`'s 13-ply Unseal 7-Cycle (`Nh1-f2, b, Rg1-h1, b^{-1}, ...`) is impossible! *(Fixable via retroactive Pre-Seal `Rh1-h2-h3-h1` before `h2xg3`, which `P2` never gave.)*
  2. **`CE-3b` (`X3c_INNER_PAWN_CAPTURE` check-evasion `e7 x Nf6`):**
     - **13-ply prefix to $u$ (`in_C_ext`, `phi_ext = 0`):** `b1c3 b8c6 c3a4 c6b8 a4b6 a7b6 g1f3 b8c6 f3e5 c6b8 e5g4 b8c6 g4f6`
     - `u_{-1}` is **Non-Starved** (`Ng4-e3` & `nc6-b4`), so in-check `u` (`r1bqkbnr/1ppppppp/1pn2N2/8/8/8/PPPPPPPP/R1BQKB1R b KQkq -`) is **Non-Starved** by `P2` Line 19.
     - Exit `7... e7xf6` (`X3c`) $\to v$: `r1bqkbnr/1ppp1ppp/1pn2p2/8/8/8/PPPPPPPP/R1BQKB1R w KQkq -`.
     - **Failure:** White has **0 shuttles at $v$** (`|W_N(v)| = 0`, `cr = KQkq`). BOTH `M10` Thm 3.5(3)'s 6-ply check-resolution lift `(b, m_chk, e, a, b^{-1}, a^{-1})` (Line 124) AND Lemma 2.3's `Bf8` 3-cycle crash because `a` does not exist! *(Fixable via retroactive Knight-Swap executing `e7xf6` + `Bf8` 3-cycle before `a7xb6`, never stated for check-evasion `X3c`.)*
  3. **`CE-3c` (`X6d_OUTER_CAP_GUARD_BREAK` sealed-corner `b3 x N(c4)` — also unsealed `a2 x N(b3)` with `WQ=0`):**
     - **22-ply prefix to $u$ (`in_C_ext`, `phi_ext = 0`):** `b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6a5 f3g1 a5c4`
     - `FEN(u)`: `r1bqkb1r/pppppppp/8/8/2n5/1P6/1PPPPPPP/NRBQKBNR w Kkq -` — **Non-Starved** (`Ng1-f3` & `nc4-a3`).
     - Exit `12. b3xc4` (`X6d`) $\to v$: `r1bqkb1r/pppppppp/8/8/2P5/8/1PPPPPPP/NRBQKBNR b Kkq -`.
     - **Failure:** Black has **0 shuttles at $v$** (`|B_N(v)| = 0`, `BK = BQ = 1`), so forward `Na1-b3 + Rb1-a1-a2-a3` cannot execute! Moreover, `P2` Section 3.3 never even addressed `G3-Seal` `b3xc4` / `g3xf4` exits in `X6d` at all!

---

### BLOCKING BUG #4 — **`G3-Seal` Corner Traps Break `P2`'s Forward Proofs of `X9a`, `X9b`, and `X8c` (Black Sealing Knight)**

`P1`'s `G3-Seal` permits sealed corners (`a1/h1/a8/h8`) with **either a White OR a Black** sealing knight. `P2`'s forward post-exit proofs break on all three:

1. **`CE-4a` (`X9a_KNIGHT_CAP_BC` on `G3-Seal (a1)`):**
   - **23-ply prefix to $u$ (`in_C_ext`, `phi_ext = 0`, Non-Starved: `Nf3-g1` & `na2-c3`):** `b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6b4 f3g1 b4a2 g1f3`
   - Exit `12... na2xc1` (`X9a`) $\to v$: `r1bqkb1r/pppppppp/8/8/8/1P3N2/1PPPPPPP/NRnQKB1R w Kkq -`.
   - **Failure:** `P2` lines 186–187 claim `Qd1-c1-b1-d1` immediately unlocks and `Nc1` returns to `b3`/`d3`. In `CE-4a`: (i) `b3` is occupied by White's `a2=b3` pawn and `d3` checks `Ke1` (`Nc1` can only evacuate via `a2`), and (ii) even after `Nc1-a2`, `Rb1` is permanently blocked on `b1` by sealed `Na1`. The joint configuration graph of `(Rb1, Qd1)` on `{b1, c1, d1}` is the 3-vertex path $P_3$ `(b1,c1) -- (b1,d1) -- (c1,d1)`, which is **100% bipartite (`0` odd cycles)**! Confirmed by exhaustive quiet CR-preserving BFS (`reachable = False`). Requires retroactive **Pre-Seal Reordering** (capture `Bc1` + run `Qd1-c1-b1-d1` BEFORE `Ra1-b1`/`Na1`/`a2xb3`), omitted by `P2`.
2. **`CE-4b` (`X9b_KNIGHT_CAP_BF_NO_KCR` on `G3-Seal (h1)`):**
   - **23-ply prefix to $u$ (`in_C_ext`, `phi_ext = 0`, Non-Starved: `Nc3-b1` & `ne3-c4`):** `g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1c3 e4g3 h2g3 b8c6 c3b1 c6e5 b1c3 e5c4 c3b1 c4e3 b1c3`
   - Exit `12... ne3xf1` (`X9b`) $\to v$: `r1bqkb1r/pppppppp/8/8/8/2N3P1/PPPPPPP1/R1BQKnRN w Qkq -`.
   - **Failure:** `Nh1` stays permanently sealed on `h1` (`f2=f2`, `h2=g3`), trapping `Rg1` on the bipartite edge `{g1, f1}` ($K_2$, **0 odd cycles**!). `P2` only proved Pre-Seal Reordering for `Ng1` sealed by `f2-f3 + h2-h3` (Witness #17) and completely missed `G3-Seal (h1)`! Requires retroactive Pre-Seal `Rh1-g1-f1-h1` before `Nh1@h1` + `h2xg3`.
3. **`CE-4c` (`X8c_UNSEAL_H_CORNER_F_MOVE` with BLACK sealing knight `nh1` on `h1`):**
   - **20-ply prefix to $u$ (`in_C_ext`, `phi_ext = 0`, Non-Starved: `Nb1-a3` & `ra8-b8`):** `g1f3 b8c6 h1g1 a8b8 f3g5 g8f6 g5f3 f6e4 f3g5 e4g3 g5f3 g3h1 f3g5 c6d4 g5f3 d4f5 f3g5 f5g3 h2g3 b8a8`
   - `FEN(u)`: `r1bqkb1r/pppppppp/8/6N1/8/6P1/PPPPPPP1/RNBQKBRn w Qk -`.
   - Exit `11. f2-f3` (`X8c`) $\to v$: `r1bqkb1r/pppppppp/8/6N1/8/5PP1/PPPPP1P1/RNBQKBRn b Qk -`.
   - **Failure:** At $\rho(v)$ (`stm = WHITE`), `h1` holds a **BLACK** knight (`nh1`). White **cannot** play `Nh1-f2` (`is_legal(h1f2) == False`), and `Rg1` has **`0` quiet moves**! `P2`'s 13-ply Unseal 7-Cycle only handles White `Nh1` and completely forgot `P1`'s Black-knight `G3-Seal (h1)`! *(Fixable either via `a, nh1-f2, Rg1-h1, nf2-g4, Rh1-h2-h3-h1-g1, ng4-f2-h1, a^{-1}` or retroactive Pre-Seal `Rh1-h2-h3-h1`.)*

---

### BLOCKING BUG #5 — **Three Additional Omitted / Broken Subcases (`X3c` Regime II, `X3b_EP`, `X10b`)**

1. **`CE-5a` (`X3c` Regime II with Dead `Qd1` or Dead `Qd1 + Bf1`):**
   - `P2` line 133 claims that in Regime II (`b2xc3, d2xc3, c2xd3, e2xd3`), *"the unlocked slider immediately runs its 3-cycle interleaved with the opponent's corner-rook/king shuttle."*
   - **Counterexample (`CE-5a`):** 26-ply prefix `b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3a4 f6e4 a4b6 a7b6 g1f3 e4c3 f3g5 c3d1 g5e4 d1e3 f2e3 b8c6 e4c5 c6d4 e3d4 b6c5 a1b1 c5d4 b1a1 d4d3` $\to u$ (`r1bqkb1r/1ppppppp/8/8/8/3p4/PPPPP1PP/R1B1KB1R w Kq -`, 100% `in_C_ext`, `phi_ext = 0`, Non-Starved: `Ra1-b1` & `rh8-g8`) $\xrightarrow{\texttt{c2xd3}} v$ (`X3c`).
   - **Failure:** Because `Qd1` is dead, **`c2xd3` unlocks ZERO sliders at $v$!** Exhaustive quiet CR-preserving BFS from $\rho(v)$ visits the **entire 4-state component** (`Ra1` on `{a1,b1}` $\times$ `rh8` on `{h8,g8}`) and returns **`reachable = False`**! Same break for `e2xd3` when both `Qd1` and `Bf1` are dead. *(Requires retroactive Pre-Capture Reordering from $s_0^\dagger$, omitted in line 133.)*
2. **`CE-5b` (`X3b_EP` Stated `s0^dag` Construction Breaks When `Qd1` / `Bf1` Dead under `KQkq`):**
   - `P2` lines 163–166 claim: (i) for non-EP reply $m'$, *"split `x2-x4` into `x2-x3 + x3-x4` at Moves 1–2, replay the exact assembly, and append $m'$,"* and (ii) for `c2-c4, d4xc3 e.p.`, *"play `c2-c3 + Qd1-c2-b3-d1` at Moves 1–4, then assemble the chain and replace EP by ordinary `d4xc3`."*
   - **Failure:** In Regime II B2 (`a7xb6xc5xd4`, `f2` dead) with `cr = KQkq`, `a2, h2` home, and `Qd1` dead (plus `Bf1` dead for `e2-e4`), moving `c2-c3` (or `e2-e3, e3-e4`) at Moves 1–2 leaves **ZERO legal White spacer moves** between `c5xd4` (Black) and `d4xc3` / `h7-h6` (Black) — unlike Witness #14–15, which relied on alive `Bc1-b2-c1`! *(Fixable by having `WN1` capture `BN1` on an opposite-color square / unlocking `Qd1` or `Bf1` to sacrifice on the `a7` chain while saving the final pawn push for the spacer, but `P2`'s stated proof crashes.)*
3. **`CE-5c` (`X10b_CAP_ROOK` Omitted Open-File `Ra1 x ra8` & Non-Checking `Rh1 x rh8` with `bf8` Alive):**
   - `P2` lines 235–237 only treat `N x Ra8/Rh8` and checking `Rh1 x rh8+` (`bf8` dead), completely omitting non-checking open-file `Ra1 x ra8` and non-checking `Rh1 x rh8` (when `bf8` is alive, so `rh8-g8-f8-h8` does NOT exist — requires post-capture `Ra8-a7-a6-a8` / `Rh8-h7-h6-h8` or `Ra8`/`Rh8` 3-cycle!).

---

### BLOCKING BUG #6 — **Seam-Lock & Accounting Mismatches Against `P1`**

1. **`30` Buckets, Not `29`:** `P1`'s `ExitClass` enum in [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp#L418-L452) has **`30` non-guardrail exit buckets** (`27 (B1) + 1 (B2) + 2 (B3)`). `P2` repeated `P1`'s prose off-by-1 label ("29 buckets"), wrote `26 (B1) + 1 (B2) + 2 (B3)`, and jammed `X10b_CAP_ROOK` and `X10c_NONPAWN_CAP_OUTER_PAWN` into a single Row 29 of Section 4.
2. **Miscounted Unconditional-When-Starved List (`13` vs `11 + partial` — and `10 + partial` after `CE-1`):** `P2` lines 38 and 282 claim "`13` unconditionally closed buckets" and "`16` residual buckets for `P3`." Even before `CE-1`, its own list had only `11` full buckets + half of `X9a`; after refuting `X10a_CHK`, only `10` full buckets (`X0, X2a–X2d, X3b_EP [once CE-5b patched], X4b, X6a, X6b, X6c`) + `X9a`-no-`Qd1` close unconditionally when starved, leaving **`19–20` buckets** in the `P3` residual.
3. **Four Stale `P1` Check Counts Quoted Verbatim:**
   - `X4a` checks: `P2` quotes `183,746` vs `P1`'s actual `209,237`.
   - `X4b` checks: `P2` quotes `2,088` vs `P1`'s actual `2,736`.
   - `X10c` checks: `P2` quotes `115,675` vs `P1`'s actual `124,211`.
   - `X10b` checks: `P2` quotes `838` vs `P1`'s actual `2,484`.
4. **Minor Verifier Hygiene:** Fix the 3 `-Wall -Wextra` unused-variable/parameter warnings in `verify_congestion_bfs.cpp`.

---

## 3. Concrete Remediation Checklist Required for `FINAL PASS`

To earn `FINAL PASS`, `P2` must close all 6 blocking items and add dual-engine (`clean_chess.hpp` + `python-chess`) regression witnesses for every one of `CE-1`–`CE-5c`:

1. **Resolve `CE-1` (`X10a_CHK`):** Replace the refuted 1-ply `(B3)` claim with a rigorously proved finite-depth dead-end pocket theorem (depth 3: verifying `w_1 = v_1 + c7xd6`, `w_2 = v_1 + e7xd6`, and `w' = w_i + {a2-a3, f2-f3}` are never checkmate and every Black reply from `w'` enters $\mathcal{P}$, covering dead `qd8`, dead `bf8`, and dead `qd8+bf8` on all check squares `d6/f6/c6/e6`), synced with `P1`'s Cutset Theorem.
2. **Fix Door 4 (`CE-2` & `Nf2` Congestion):** Upgrade `verify_cage_geometry.cpp` CHECK 4 to audit **all** piece types (catching `rh8` on open `h`-file); add retroactive Pre-`h7xg6` `O-O` Reordering for `CE-2` (dual-engine witness!); and prove/verify conjugated knight evacuation `E` when knights occupy `g4` or `{e5, f6, h6}` in Case 4B.
3. **Close the Non-Starved-$u$ $\to$ Starved-$v$ Seam Abyss (`CE-3a/b/c`):** Add explicit retroactive Pre-Exit Reordering proofs + witnesses for `X8c` (`f2xe3`), `X3c` (check-evasion `e7xf6` & capture killing last shuttle), and `X6d` (unsealed & sealed-corner `b3xc4`/`g3xf4`) so **zero** Non-Starved-$u$ exits leak into the `P2`/`P3` seam.
4. **Handle `G3-Seal` Completely (`CE-4a/b/c`):** Add retroactive Pre-Seal Reordering proofs + witnesses for `X9a` on `G3-Seal (a1)`, `X9b` on `G3-Seal (h1)`, and `X8c` with a **Black** sealing knight `nh1` on `h1`.
5. **Patch `CE-5a/b/c`:** Add retroactive Pre-Capture Reordering for `X3c` Regime II with dead `Qd1`/`Bf1`, patch the dead-`Qd1`/`Bf1` spacer proof in `X3b_EP`, and explicitly cover non-checking open-file `Ra1 x ra8` / `Rh1 x rh8` (`bf8` alive) in `X10b`.
6. **Lock Exact `30`-Bucket Seam & Numbers:** Split `X10b` and `X10c` into 30 distinct rows (`27 (B1) + 1 (B2) + 2 (B3/pocket)`), fix the unconditional count, sync all 4 `P1` check counts (`209,237 / 2,736 / 124,211 / 2,484`), and silence the 3 `-Wall -Wextra` warnings in `verify_congestion_bfs.cpp`.


---

## 4. Round-2 Cold Adversarial Audit (Post-Remediation)

**Round-2 Verdict:** **`FAIL`** *(Surgical — 4 of 6 Round-1 bugs are 100% closed, and `P2` validly refuted our Round-1 Line-66 claim on `w_1 + a2-a3` / `w_1 + f2-f3`, **but** Round-2 break-testing surfaced **2 remaining blocking defects** — including two C++20 `P1`-certified **Depth-5 $\mathcal{U}$-survivors** refuting `P2`'s `(B3-5)` bound on `X8c` and `X6d` — plus 1 illegal move typo on Line 156!)*

### 4.1 Clean-Room Recompilation & Verifier Scorecard (`-Wall -Wextra -Werror`)
- All **5** C++20 verifiers (`verify_cage_geometry`, `verify_congestion_bfs`, `verify_clutter_and_rook_shuttles`, `verify_splicing_witnesses`, `verify_q2_remediations`) compiled from scratch with **`0` warnings under `-Wall -Wextra -Werror -UNDEBUG`** and passed `100%` (`63/63` dual-starter pairs, `251/251` congestion BFS, `144` open-`h`-file `rh8` configs caught in CHECK 4).
- `cross_check_python.py` (no `-O`, `assert __debug__`): **`38/38` PASS**.
- `/Users/computer/checkmate-research/check.py`: **PASS (exit `0`)**.

### 4.2 Round-1 Bug Resolution Audit (`4/6` Fully Closed, `2/6` Partially Broken)

| Round-1 Item | Round-2 Status | Audit Notes |
|---|---|---|
| **Bug #1 (`CE-1`, `X10a_CHK` `(B3-3)`)** | **PROOF CLOSED / PROSE FALSE CLAIM** | `#Q1–#Q8, #Q26` verified! **`P2` validly disproved our Round-1 Line-66 claim** that `w_1 + a2-a3` and `w_1 + f2-f3` stay in $\mathcal{U}$ (`stm = B` lets White play sealing `Nf4-h3` LAST after Pre-Capture `Qd8` 3-cycle!). Steps 0–3 of `(B3-3)` hold across dead `qd8`/`bf8`, `Kd8`, and checking ply-2. **However**, Lines 56/285/291 falsely assert `X10a_CHK` has "`0` starved-$u$ instances" — refuted by **`CE-R2-3`** below! |
| **Bug #2 (`CE-2`, Door 4 `X1_CASTLE_OO`)** | **100% CLOSED** | CHECK 4 audits all 6 piece types (`rh8 = 144/3,728`); Case 4C Pre-`h7xg6` `O-O` (`#Q9`) works for `BK=1`, `BK=0`, `cr -> 0`, and simultaneous `Nf2`; Case 4B (`8/8`) independently stress-tested by Q2 on **sole `Nf2` + `h2` intact + `{g4, e5}`** (17-ply conjugated walk) and **all 3 of `{d3, e4, g4}` occupied** (13-ply walk): **100% airtight**. |
| **Bug #3 (`CE-3a/b/c`, Seam & `(B3-5)`)** | **BROKEN ON `(B3-5)`** | `CE-3b` (`#Q13`) and unsealed `X6d` (`#Q16`) are 100% closed at Depth 0 `(B1)`. **HOWEVER, `P2`'s `(B3-5)` pocket bound on `CE-3a` (`X8c`) and `CE-3c` (`X6d`) IS REFUTED by two certified Depth-5 $\mathcal{U}$-survivors (`CE-R2-1`, `CE-R2-2`) below!** Also Line 181's Ply-4 formula collides with `Ke1-f2` (though `Ke1-f2` closes at Depth 2/4 via `Ke1-f2-g3-f3-f2-e1` 5-cycle, verified by Q2), and Line 178 omits Ply-1 outer captures (`a7xNb6/f7xNe6/h7xNg6`). |
| **Bug #4 (`CE-4a/b/c`, `G3-Seal`)** | **100% CLOSED** | `#Q17` (`X9a` Pre-Seal), `#Q18` (`X9b` Pre-Seal), and `#Q19` (`X8c` Black `nh1` 13-ply Black-Unseal 7-Cycle) all verified airtight. |
| **Bug #5 (`CE-5a/b/c`)** | **CLOSED (1 Typo)** | `#Q20` (`CE-5a`), `#Q21–#Q23` (`CE-5b` dead `Qd1+Bf1`, `KQkq`, `a2/h2` home!), and `#Q24–#Q25` (`CE-5c` non-checking `R x R`) all verified airtight. **Minor typo on Line 156:** cites illegal `Qd1-e2-d3-d1` (`d2` pawn blocks `d3-d1`!); replace with the legal 5-cycle `Qd1-e2-d3-c4-e2-d1`. |
| **Bug #6 (30 Buckets, Counts, Warnings)** | **100% CLOSED** | 30 distinct rows char-for-char locked to `P1`, all 4 check counts synced (`209,237 / 2,736 / 2,484 / 124,211`), `0` warnings under `-Wall -Wextra -Werror`. |

---

### 4.3 Two Blocking Round-2 Counterexamples (C++20 `P1`-Certified + `python-chess`)

#### BLOCKING ROUND-2 BUG #1 — **Refutation of `(B3-5)` on `X8c` (`CE-3a`) AND `X6d` (`CE-3c`) via Certified Depth-5 $\mathcal{U}$-Survivors (`CE-R2-1` & `CE-R2-2`)**

- **Claims Refuted:** Theorem P2 (lines 38, 49–50) and Section 3.3(3) (lines 175–184) claim `CE-3a` (`X8c` `f2xe3` killing Black's last knight) and `CE-3c` (`X6d` sealed-corner `b3xc4` killing Black's last knight) satisfy **Criterion `(B3-5)`** (`k = 5`: every path of length `5` exits into $\mathcal{P}$, and *"Every non-checking legal White move $m_4$ at Ply 4 enters $\mathcal{P}$ immediately"*!).
- **Counterexample `CE-R2-1` (`X8c` Depth-4 & Depth-5 $\mathcal{U}$-Survivors via Non-Checking `Ng4-f2`):**
  - **22-ply prefix to $u \in \mathcal{C}_{\text{ext}}$ (`phi_ext == 0`, Non-Starved: `W_sh = Ng4-h2`, `B_sh = ne3-c4`):**  
    `g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1a3 e4g3 h2g3 b8c6 a3c4 c6b4 c4e5 b4d5 e5g4 d5e3`
  - **First Exit (`X8c_UNSEAL_H_CORNER_F_MOVE`):** `f2xe3` $\to v$.
  - **5-Ply Continuation Staying 100% in $\mathcal{U}$:** `a7-a6` (Ply 1), `a2-a3` (Ply 2), `f7-f6` (Ply 3), **`Ng4-f2`** (Ply 4 — **NON-CHECKING!**), **`h7-h6`** (Ply 5) reaching:
    - Depth 4 `w_4`: `r1bqkb1r/1pppp1pp/p4p2/8/8/P3P1P1/1PPPPNP1/R1BQKBRN b Qkq -`
    - Depth 5 `w_5`: `r1bqkb1r/1pppp1p1/p4p1p/8/8/P3P1P1/1PPPPNP1/R1BQKBRN w Qkq -`
  - **Rigorous Retrograde Proof that BOTH $w_4 \in \mathcal{U}$ AND $w_5 \in \mathcal{U}$:**
    1. `cr = Qkq` + all 10 inner pawns home freeze `Ra1, Bc1, Qd1, Ke1, Bf1, ra8, bc8, qd8, ke8, bf8, rh8` (`0` moves). White outer pawns made exact moves `a2-a3, f2xBN(e3), h2xBN(g3)` (`3` W pawn moves, both Black knights dead on Dark `{e3, g3}`); both White knights are alive on `f2` (Dark) and `h1` (Light) ($\Delta m_W^{(N)} \equiv 0 \pmod 2$). Black made exact pawn moves `{a7-a6, f7-f6}` (`2` in $w_4$) or `{a7-a6, f7-f6, h7-h6}` (`3` in $w_5$).
    2. Hence **`Rh1` is the ONLY piece that can flip parity** — any walk from $s_0^\dagger$ MUST move `Rh1` onto `h2` (after `h2xBN(g3)`) and later return `Rh1` through `h1` to `g1`.
    3. Let $T_{\text{last\_kill}} := \max(T_{\texttt{h2xg3}}, T_{\texttt{f2xe3}})$ (a White move leaving `stm = B`, `|B_N| = 0`, and $\le 2$ Black moves left in $w_4$ or $\le 3$ in $w_5$):
       - **If $T_{\texttt{f2xe3}} > T_{\texttt{h2xg3}}$:** After `h2xg3`, `g3` is permanently occupied and `f2` was occupied until $T_{\texttt{f2xe3}}$, so immediately after $T_{\texttt{f2xe3}}$ neither `h1` nor `f2` can hold a knight. Placing `N1` on `h1` AND `N2` on `f2` strictly after $T_{\texttt{f2xe3}}$ requires **$\ge 3$ distinct White moves** (`N1->f2`, `N1:f2->h1`, `N2->f2`), forcing $\ge 3$ Black moves after $T_{\texttt{f2xe3}}$ in $w_4$ (`stm = B`, impossible: only `2` exist!) and $\ge 4$ Black moves after $T_{\texttt{f2xe3}}$ in $w_5$ (`stm = W`, impossible: only `3` exist!).
       - **If $T_{\texttt{h2xg3}} > T_{\texttt{f2xe3}}$:** `Rh1` cannot visit `h2` until after $T_{\texttt{h2xg3}}$, requiring `Rh1-h2-h3-h1-g1` + `N1:f2->h1` + `N2->f2` ($\ge 5$ White moves strictly after $T_{\texttt{h2xg3}}$), impossible with $\le 3$ Black moves!
    4. Therefore `Rh1` stays on bipartite `{h1, g1}` in **every** legal walk to $w_4$ and $w_5$, locking $m_W \equiv 0 \pmod 2$ against $m_B \equiv 1 \pmod 2$ ($w_4$, `stm = B`) and $m_B \equiv 0 \pmod 2$ ($w_5$, `stm = W`) $\implies$ **$w_4, w_5 \in \mathcal{U}$!** (Direct length-5 walk inside $\mathcal{U}$ refuting `(B3-5)`!)
- **Counterexample `CE-R2-2` (`X6d` Sealed-Corner `b3xc4` Depth-4 & Depth-5 $\mathcal{U}$-Survivors via Non-Checking `Nd4-b3`):**
  - **22-ply prefix to $u \in \mathcal{C}_{\text{ext}}$ (`phi_ext == 0`, Non-Starved: `W_sh = Nd4-f3`, `B_sh = nc4-a3`):**  
    `b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6a5 f3d4 a5c4`
  - **First Exit (`X6d_OUTER_CAP_GUARD_BREAK`):** `b3xc4` $\to v$, followed by **5-ply walk** `a7-a6`, `h2-h3`, `f7-f6`, **`Nd4-b3`** (non-checking!), **`h7-h6`** reaching `w_5` (`r1bqkb1r/1pppp1p1/p4p1p/8/2P5/1N5P/1PPPPPP1/NRBQKB1R w Kkq -`), proved strictly in $\mathcal{U}$ at both Depth 4 and Depth 5 by the identical 3-White-move bottleneck (`N1->b3, N1:b3->a1, N2->b3`)!
- **Exact Clean Fix (`(B3-6)`):** Upgrade `X8c` and `X6d` from `(B3-5)` to **Depth-6 Finite Zero-Mate Pocket `(B3-6)`**: at Depth 6 (`w_5 + m_6`, `stm = B`), Black's 3 pushes `{a7-a6, f7-f6, h7-h6}` supply the exact 3 tempos needed for `N1->f2, N1:f2->h1, N2->f2` (and `N1->b3, N1:b3->a1, N2->b3`), and neither `Nf2`/`Nb3` nor `Nh1`/`Na1` can check `Ke8` in 1 move! Independently verified by Q2 (`CE-R2-1 + Ra1-b1`: `29p vs 36p`; `CE-R2-2 + Rh1-g1`: `29p vs 36p`). Also note `Ke1-f2` at Ply 2/4 (`Ke1-f2-g3-f3-f2-e1` 5-cycle) and Ply-1 Black outer captures (`a7xNb6/f7xNe6/h7xNg6`) explicitly in Section 3.3(3).

#### BLOCKING ROUND-2 BUG #2 — **False "Zero Starved-$u$" Claim on `X10a_CHK` (`CE-R2-3`, Lines 56, 285, 291)**

- **Claim Refuted:** Lines 56, 285 (Row 28), and 291 assert that `X10a_CHK` has **strictly `0` Shuttle-Starved-$u$ instances** (*"both moving and captured knights sit on ranks 2–7 and are guaranteed free at $u$"*).
- **Counterexample `CE-R2-3` (100% C++20 `P1`-Certified):**
  - **18-ply prefix to $u \in \mathcal{C}_{\text{ext}}$ (`phi_ext == 0`):**  
    `g1f3 g8f6 f3h4 f6e4 h4f5 b8c6 f5h6 c6b8 h6g8 h7h6 b1c3 b8c6 c3a4 c6b8 a4b6 a7b6 a2a3 e4f6`
  - **`FEN(u)`:** `rnbqkbNr/1pppppp1/1p3n1p/8/8/P7/1PPPPPPP/R1BQKB1R w KQkq -`
  - **Shuttle-Starved on White at $u$:** `W_shuttle = NONE`! White's sole surviving knight sits on **rank 8 (`g8`)** — NOT ranks 2–7 — with ONLY captures `{Ng8xe7, Ng8xh6, Ng8xf6+}`! Exit `Ng8 x nf6+` classifies as **`X10a_NONPAWN_CAP_KNIGHT_CHK`**.
- **Exact Clean Fix:** Replace `"VACUOUS (0 starved-u)"` with **`YES — Unconditionally Closed via (B3-3) Even When Starved at u`** (since Steps 0–3 start directly from $s_0^\dagger$ and never require a White shuttle at $u$!), making `X10a_CHK` the **11th** unconditionally-closed-even-when-starved bucket (`11 + 19 = 30`).

### 4.4 Minimal 3-Point Checklist for Round-3 `FINAL PASS`
1. Upgrade `X8c` (`CE-3a`) and `X6d` (`CE-3c`) from `(B3-5)` to **`(B3-6)`**, explicitly covering the `Nf2`/`Nb3`-blocking Ply-2/4 branch (`CE-R2-1`, `CE-R2-2`), `Ke1-f2` Ply-2/4 (`Ke1-f2-g3-f3-f2-e1`), and Ply-1 Black outer captures (`a7xNb6/f7xNe6/h7xNg6`), and add dual-starter witnesses for `CE-R2-1` (Depth 6), `CE-R2-2` (Depth 6), and `CE-3a + Ke1-f2` (Depth 2) to `verify_q2_remediations.cpp` and `cross_check_python.py`.
2. Fix the false `"0 starved-u"` prose on `X10a_CHK` (Lines 56, 285, 291) to reflect that `CE-R2-3` (`Ng8 x nf6+`) IS a starved-$u$ instance and that Steps 0–3 close `X10a_CHK` unconditionally (`11` unconditional + `19` `P3` residual = `30`; add a `CE-R2-3` witness!).
3. Fix the illegal move typo `Qd1-e2-d3-d1` $\to$ **`Qd1-e2-d3-c4-e2-d1`** on Line 156.


---

## 5. Round-3 Cold Adversarial Audit (Final Sign-Off)

**FINAL VERDICT: `FINAL PASS`** *(All 6 Round-1 blocking bugs, all 9 Round-1 counterexamples `CE-1`–`CE-5c`, all 2 Round-2 blocking bugs, all 3 Round-2 counterexamples `CE-R2-1`–`CE-R2-3`, and the Line 156 typo are 100% closed and independently verified in clean-room C++20 and `python-chess 2.0.0` with `0` remaining defects!)*

### 5.1 Round-3 Verification Ledger
1. **Fresh `-Wall -Wextra -Werror -UNDEBUG` Recompile & Execution (all 5 C++20 verifiers):**
   - `verify_cage_geometry.cpp`: **`0` warnings, PASS** (`3,728` configs; min main comp `34`; Door 3 `2,676 = 2,672 + 4`, `0` fail; Door 4 all-6-piece-type `h1` audit `rh8(open-h) = 144`, all other non-knights `0`; CHECK 4b `0` `O-O` interference).
   - `verify_congestion_bfs.cpp`: **`0` warnings, PASS** (`135/135` 4-knight blocking + `8/8` Door-4 Case 4B `Nf2 + {g4,e5}` max-clutter congestion).
   - `verify_clutter_and_rook_shuttles.cpp`: **`0` warnings, PASS** (`108/108` heavy-clutter + 1-knight + 0-knight/corner-rook shuttle; combined **`251/251`** congestion BFS certified).
   - `verify_splicing_witnesses.cpp`: **`0` warnings, PASS** (`37/37` flagship dual-starter pairs).
   - `verify_q2_remediations.cpp`: **`0` warnings, PASS** (**`31/31`** Q2 remediation pairs `#Q1–#Q31`, combined **`68/68`** C++20 dual-starter pairs).
2. **Independent `python-chess 2.0.0` Cross-Check (`assert __debug__`, no `-O`):** **`43/43` PASS** (including `#Q27` `CE-R2-1` Depth-6 `29p vs 36p`, `#Q28` `CE-R2-2` Depth-6 `29p vs 32p`, `#Q29` `Ke1-f2` Depth-2 `25p vs 36p`, `#Q30` Ply-1 `a7xNb6` Depth-4 `27p vs 34p`, `#Q31` starved-$u$ `CE-R2-3` `Ng8xnf6+` `19p vs 16p`).
3. **Repository Integrity (`/Users/computer/checkmate-research/check.py`):** **PASS (exit `0`)**.
4. **Zero Depth-6 Escapes in `(B3-6)` Verified:** For `CE-R2-1` (`X8c` `Ng4-f2` plug), `CE-R2-2` (`X6d` `Nd4-b3` plug), and `g3xf4` (`Ne4-g3` plug), at Depth 5 (`w_5`) the corner knight has `0` legal moves and the plugging knight (`Nf2`/`Nb3`/`Ng3`) cannot deliver check to `Ke8` in 1 move (`0` checking Depth-6 moves exist across the entire legal move list of `w_5`). Hence Black's 3 outer moves `{m_1, m_3, m_5}` always supply the exact 3 tempos for `N1 -> plug -> corner, N2 -> plug` at Depth 6 (`stm = B`), proving zero checkmates in $D(v)$ and `100%` forced collapse into $\mathcal{P}$ by Depth `<= 6`.
5. **Seam Lock & Stale-String Audit:** `0` stale strings (`B3-5`, `VACUOUS`, `Qd1-e2-d3-d1` eliminated); exact `30`-bucket partition (`1 (B2) + 25 pure (B1) + 2 hybrid (B1/B3-6) + 2 pure (B3-1/B3-3) = 30`), exact `11` unconditional + `19` `P3` residual = `30`, and all 4 `P1` check counts (`209,237 / 2,736 / 2,484 / 124,211`) matched verbatim.
