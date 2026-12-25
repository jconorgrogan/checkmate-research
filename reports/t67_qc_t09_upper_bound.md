# Cold Adversarial QC Audit — Track T09 Global Checkmate Upper Bound (`-46.09%`, `1.549930e44` per winner)

**Auditor:** Cold Adversarial QC (Gates 1–4, zero rubber-stamping)  
**Target Report:** [`/Users/computer/checkmate-work/reports/t09_upper_bound.md`](file:///Users/computer/checkmate-work/reports/t09_upper_bound.md)  
**Target Workspace:** `/Users/computer/checkmate-work/tracks/t09_upper_bound/`  
**Pristine Baseline:** `/Users/computer/checkmate-research/` (verified untouched via `check.py`)

---

## EXPLICIT VERDICT: `FINAL PASS` (Round-2 Verified — 100% Airtight across All 6 Audit Axes, Gates 1–4)

> **Audit Progression:** Round-1 verified 100% of code, Stage-1/Stage-2 mathematical soundness, 24,000 CRT integers, source-to-output reproduction, and exact arithmetic (`0` soundness bugs, `0` CRT/arithmetic errors), and flagged two Gate-2 prose-to-code lock defects in `t09_upper_bound.md` (`G2-1`: Theorem 3 / Section 3 $\sigma$-folding & `Bl <-> Bd` swap framing; `G2-2`: `1.225e55 -> 1.226e55` rounding typo). In Round-2, both Gate-2 defects (plus the non-blocking `d_mul_add_targets` accumulator note) were patched cleanly in [`t09_upper_bound.md`](file:///Users/computer/checkmate-work/reports/t09_upper_bound.md), inspected line-by-line, and re-verified against `independent_crt_and_math_audit.py`, `SHA256SUMS.txt` (`23/23`), and `check.py` (exit `0`). Zero open defects remain.

| Audit Axis | Result | Summary |
|---|---|---|
| **1. Stage 1 Checkmate Soundness (`super_pin` & Kernels)** | **PASS** | **0 / 16,906** false rejections across 30 extreme hand-crafted torture mates + 2,500 adversarial startpos fuzz mates (both original & file-mirrored, 5,060 boards) + all 1,181 PGN mates (2,362 w/ mirrors) + exhaustive 3-man (580) & 4-man (8,904) clean-room `clean_chess.hpp` mates across `ord = 0, 1, 2, 3`. Exhaustive 64×64 plan buffer check (`max_rays = 20 < 24`). |
| **2. Stage 2 Mathematical Soundness (`Hybrid-3Table-Pin`)** | **PASS** | Theorems 1, 2, and Theorem 3 ($\sigma$-folded exact integer LP duality, re-verified independently with `fractions.Fraction` dual certificates) are **100% mathematically sound**. Final integer bounds (`men = 26, 27, 28`) are strictly valid (and strictly $\ge$ the half-board doubled bound by `+1, +13, +15` boards). |
| **3. CRT Overflow & 7-Prime Reconstruction** | **PASS** | All 4×61-bit and 7×29-bit primes verified prime; rigorous worst-case combinatorial margin $\ge 2.36 \times 10^3\times$ (`Q1` at `men=28`) and empirical margin $1.72 \times 10^8\times$; `24,000 / 24,000` exact integers verified via independent CRT with `0` 7th-prime mismatches; `23 / 23` SHA-256 OK; all exact cross-table identities hold. |
| **4. Clean-Room Brute-Force & Source-to-Output Reproduction** | **PASS** | Fresh recompile of `super_pin.cpp` reproduced BOTH `super_pin_ord1.out` (52.4s) and `super_pin_ord3.out` (57.7s) **bit-for-bit**. All 5 Metal/CPU engines matched bit-for-bit on 4 diverse `(K, L)` pairs at `p6`. Built-in BF checks passed `73,752 / 73,752`. |
| **5. Exact Arithmetic & `New-Supply-Bounds.csv`** | **PASS** | Every single digit of all 31 layers (`men = 2..32`), `ALL` per-winner (`154,993,024,555,363,863,907,975,678,044,041,602,951,855,503`), `ALL` combined (`309,986,049,110,727,727,815,951,356,088,083,205,903,711,006`), reduction (`-46.0879%`, `1.8549x`), Ablation Ladder, and Section 7 diagnostics independently verified verbatim. |
| **6. Gate-2 Prose-to-Code Lock & Pristine Archive** | **PASS (Round-2 Closed)** | Pristine archive verified (`check.py` exit `0`), Move-Graph & FIDE scope valid. Both Round-1 Gate-2 prose items (`G2-1` exact $\sigma$-folding proof on L40 & L129–151, `G2-2` `1.226e55` on L252) plus the `d_mul_add_targets` accumulator note (L258) verified cleanly locked to code with zero wording slips. |

---

## Round-1 Defect Register (ALL CLOSED in Round-2)

### Defect G2-1 (Prose Proof Gap in Theorem 3 & Section 3 — Non-Numerical, Zero Bound Impact)
- **Location:** [`t09_upper_bound.md`](file:///Users/computer/checkmate-work/reports/t09_upper_bound.md#L40) and [`t09_upper_bound.md`](file:///Users/computer/checkmate-work/reports/t09_upper_bound.md#L130-L151).
- **What the prose currently claims:**
  - Line 40: *"By file-reflection symmetry we sum over $K$ in files `a..d` (`32` squares) and multiply by $2$."*
  - Lines 132–138: Claims Tables 1–3 hold *"Exact 1D counts $N_0^{(72, 1\text{D})}(iw, ib)$"* and states for each cell $g = (gw, gb)$: *"let $x_{s, k}$ be the true count of legally reachable checkmates in fine `32×32` subcell $s = (cw, cb) \subset g$ having $r_{72}(B) = k$ ... Then $0 \le x_{s, k} \le A_{s, k}$."*
- **Exact empirical counterexample / mismatch against the actual code & `.bin` tables:**
  1. Left-right file reflection $\sigma: (x, y) \mapsto (7 - x, y)$ reverses square parity: $(7 - x) + y \equiv x + y + 1 \pmod 2$, **swapping light-squared and dark-squared bishops (`T_BL <-> T_BD`)**.
  2. All three GPU tables (`q0_1d_pin`, `s32_1d_pin`, `s8_2d_pin`) sum ONLY over $K \in \{a..d\}$ and multiply each cell by `mult_factor = 2`, storing $2 \cdot N^{(K \in a..d)}(iw, ib)$ — **not** the full-64-square cell count $N^{(K \in a..d)}(iw, ib) + N^{(K \in a..d)}(\overline{iw}, \overline{ib})$.
  3. Direct inspection of the reconstructed `.bin` tables confirms massive cellwise asymmetry between $(iw, ib)$ and its bishop-color mirror $(\overline{iw}, \overline{ib})$:
     - `q0_1d_pin` (`72×72`): **`11,664 / 15,552` cells (`75.0%`) differ from their `Bl <-> Bd` mirror**, with maximum relative difference **`24.37%`** (`2.4368e-1`).
     - `s8_2d_pin` (`8×8` 2D): **`864 / 1,152` cells (`75.0%`) differ from their `Bl <-> Bd` mirror**, with maximum relative difference **`0.43%`** (`4.2711e-3`).
  4. Moreover, in Stage 1 (`super_pin.cpp` & all Stage-2 kernels), `add_def_rays()` allocates disjoint defender rays greedily in fixed `(tgts, DX[0..7], DY[0..7])` order, which is **not** invariant under $\sigma$: direct Metal runs verify `s8_2d_pin_metal --verify-kl 0 18 0 3` (`men=26 tot0 = 21,967,094`) $\ne$ its exact file mirror `(K=7, L=21)` (`men=26 tot0 = 67,030,131`), and `(9, 27)` (`442,891,091`) $\ne$ `(14, 28)` (`404,767,355`).
  5. Therefore, the literal cellwise inequality "$x^{\text{full-64}}_{s, k} \le 2 A^{(K \in a..d)}_{s, k}$" as currently written in Theorem 3 is **not valid cell-by-cell** for asymmetric bishop cells $s \ne \bar{s}$.
- **Why the ACTUAL numerical upper bound is STILL 100% SOUND (rigorous rescue proof):**
  - Partition all legally reachable White-win checkmates as $\mathcal{M} = \mathcal{M}_L \sqcup \mathcal{M}_R$, where $\mathcal{M}_L$ has $K \in \{a..d\}$ and $\mathcal{M}_R$ has $K \in \{e..h\}$.
  - For every $B \in \mathcal{M}_R$, its left-right reflection $B' = \sigma(B)$ has $K' = \sigma(K) \in \{a..d\}$ and is a legal checkmate geometry (all chess piece movements, pins, double-check last-move rules, and rank-dependent pawn rules are invariant under $\sigma$). Hence $B'$ satisfies **every** Stage-1 necessary condition for **any** ray ordering (including greedy `add_def_rays()` on `(K', L')`), so $\sigma$ maps $\mathcal{M}_R$ **injectively** into the left-half Stage-1 superset $\mathcal{S}_L$!
  - Furthermore, $\sigma$ swaps `Bl <-> Bd` while preserving $m_W, m_B$, and all symmetric functions $d_{72}, d_{32}, d_8, r_{72}$, and $P_{\text{pairs}}$ (`P_pairs(sigma(B)) == P_pairs(B)`). Thus every $B' \in \sigma(\mathcal{M}_R)$ obeys Theorems 1 & 2 in its own reflected cell $\bar{s} = (\overline{cw}, \overline{cb}) \subset \bar{g}$.
  - Define for each left-half cell $s \subset g$ and $k \in \{0..c\}$:
    $$y_{s, k} := \big|\{B \in \mathcal{M}_L : \text{cell}_{32}(B) = s,\; r_{72}(B) = k\}\big| + \big|\{B \in \mathcal{M}_R : \text{cell}_{32}(\sigma(B)) = s,\; r_{72}(\sigma(B)) = k\}\big|.$$
  - Then:
    1. $\sum_{g} \sum_{s \subset g} \sum_{k=0}^c y_{s, k} = |\mathcal{M}_L| + |\sigma(\mathcal{M}_R)| = |\mathcal{M}_L| + |\mathcal{M}_R| = |\mathcal{M}|$ (exact total!).
    2. Both summands independently obey the left-half Stage-1/Stage-2 bounds on $s$ and $g$, so their sum $y_{s, k}$ obeys **every single inequality in `reconstruct_hybrid.py`** against the doubled left-half tables $2 N^{(K \in a..d)}$!
    3. Independently verifying the half-board bound $2 \sum_g \Phi(F(g))$ vs `reconstruct_hybrid.py`'s $\sum_g \Phi(2 F(g))$ confirms $\Phi(2 F) \ge 2 \Phi(F)$ everywhere (by $\lfloor 2u \rfloor \ge 2\lfloor u \rfloor$), with `reconstruct_hybrid.py` being strictly conservative by `+1`, `+13`, `+15` boards at `men = 26, 27, 28`, respectively.
- **Exact Fix Instruction for `t09_upper_bound.md`:**
  1. On L40, replace *"By file-reflection symmetry we sum over $K$ in files `a..d` (`32` squares) and multiply by $2$."* with: *"Partition legal checkmates into $\mathcal{M}_L$ ($K \in \{a..d\}$) and $\mathcal{M}_R$ ($K \in \{e..h\}$). Horizontal file reflection $\sigma:(x,y)\mapsto(7-x,y)$ maps $\mathcal{M}_R$ injectively into the left-half Stage-1 superset $\mathcal{S}_L$ (all necessary conditions hold for $\sigma(B)$ under any greedy ray order; $\sigma$ swaps light/dark bishops `Bl <-> Bd` while preserving $m_W, m_B, d_{72}, d_{32}, d_8, r_{72}$, and $P_{\text{pairs}}$). Thus doubling the $K \in \{a..d\}$ tables rigorously bounds $|\mathcal{M}_L| + |\sigma(\mathcal{M}_R)| = |\mathcal{M}|$."*
  2. On L132–138, state explicitly that Tables 1–3 store the doubled left-half ($K \in \{a..d\}$) Stage-1 counts/sums $2 N^{(K \in a..d)}$, and define $x_{s, k}$ as the combined count of boards $B \in \mathcal{M}_L$ in subcell $s$ **plus** reflected boards $\sigma(B)$ ($B \in \mathcal{M}_R$) landing in subcell $s$ (which sums over all $g, s, k$ to $|\mathcal{M}|$ and satisfies every listed inequality cell-by-cell).

### Defect G2-2 (Minor Rounding Typo on L244)
- **Location:** [`t09_upper_bound.md`](file:///Users/computer/checkmate-work/reports/t09_upper_bound.md#L244).
- **Mismatch:** States *"product of first 3 $= 1.225 \times 10^{55}$"*.
- **Exact Value:** $\prod_{i=0}^{2} P_{61}[i] = (2^{61}-1)(2^{61}-31)(2^{61}-45) = 1.225996\ldots \times 10^{55}$, which rounds to **`1.226 × 10^55`** (not `1.225 × 10^55`).
- **Fix Instruction:** Change `1.225 \times 10^{55}` to `1.226 \times 10^{55}`.

---

## Detailed 6-Point Cold Adversarial Audit Evidence

### 1. Stage 1 Checkmate Soundness & Edge-Case Torture Audit (`super_pin.cpp` & Kernels)

#### 1.1 Line-by-Line Code Audit
- Audited every line of [`super_pin.cpp`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/super_pin.cpp), [`q0_1d_pin.cu`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/q0_1d_pin.cu), [`q0_1d_pin_metal.mm`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/q0_1d_pin_metal.mm), [`scalar_1d_pin_cpu.cpp`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/scalar_1d_pin_cpu.cpp), [`scalar_1d_pin.cu`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/scalar_1d_pin.cu), [`scalar_1d_pin_metal.mm`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/scalar_1d_pin_metal.mm), [`scalar_2d_pin_cpu.cpp`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/scalar_2d_pin_cpu.cpp), [`s8_2d_pin.cu`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/s8_2d_pin.cu), and [`s8_2d_pin_metal.mm`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/s8_2d_pin_metal.mm).
- **Plan-builder equivalence across all 6 CUDA/Metal/CPU engines:** Automated `difflib` check verified `double_check_last_move`, `build_flat_plan`, and `enumerate_KL_flat_plans` are **100% semantically identical** across all Stage-2 engines (only difference across all 5 pairwise comparisons is 1 comment line + 1 merged `bool` declaration in `q0_1d_pin_metal.mm`).
- **`T = E + Dn` algebraic reduction:** Independently verified from `(E, Pn, Dn)` transitions: $T' = E' + Dn' = T + x_W w_a T + x_B b_s T + x_W w_p (Pn - E)$, $Pn' = Pn + x_B b_p E$, with exact end-of-ray drop (`T`) vs keep (`T + Pn`) governed by `true_end`.
- **Plan merging safety:** Confirmed Stage 1 (`super_pin.cpp` L616) can merge adjacent `PT_P` + `PT_B` when `(fe=0, ac)` match — harmless because `x1` is adjacent to `K` (`BETWEEN[K][x1] = 0`, `RAY_DIR[K][x1]` hits `x1` on step 1). Confirmed all Stage-2 engines separate `c.pt == PT_P` in the grouping key (`sgrp`, `d1`, `d2`) so `fixed_wp_sq` is never mixed with `PT_B`.
- **Exhaustive 64×64 array-bound audit (`independent_bf_audit.cpp`):** Swept all `838,256` plans across all `64 × 64` `(K, L)` pairs (`cheb >= 2`) for `ord = 0, 1, 3`:
  - `max_rays = 20` (capacity `24`) — **0 overflows**
  - `max_esc = 8` (capacity `8`), `max_combos = 4` (capacity `4`)
  - `max_same_p = 15` (capacity `16`), `max_rr_p = 27` (capacity `36`), `max_Lsum_rr = 14` (`Fprod[15][15]`, indices `0..14`) — **0 overflows**
- **Exhaustive chess geometry theorems verified by script:**
  - Neither `O-O` nor `O-O-O` can **ever** uncover a discovered check over all 64 squares of `K` and all 64 squares of `S` (hence castling never produces double check, so omitting castling from `double_check_last_move` is 100% sound).
  - En passant can **never** produce 3 simultaneous checks over all `(f1, f2, K)` (max = 2: Pawn + 1 slider OR 2 sliders, both handled by `chk_ok` in `double_check_last_move`).
  - White pawn checking from rank 2 (`fy == 1`) is retrograde-impossible on Black's turn (pawns never move onto rank 2 and cannot be uncovered by discovery).

#### 1.2 Independent Adversarial Torture Suite + Clean-Room `clean_chess.hpp` Audit
Built independent suites testing **16,906 board instances** against `super_pin --check-boards` for ALL `ord ∈ {0, 1, 2, 3}`:
1. **30 Hand-Crafted Extreme Torture Checkmates (+ 30 file-mirrored = 60):**
   - Direct EP checkmate (`ep_direct_mate`)
   - Discovered EP single checkmate via vacated White pawn (`ep_disc_single_moving_pawn_rook`) and via vacated Black pawn (`ep_disc_single_captured_pawn_bishop`)
   - Discovered EP double checkmate: Pawn + Rook (`ep_double_pawn_rook`) AND **two-slider EP double checkmate where EP pawn does NOT check `K`** (`ep_double_TWO_SLIDERS_rook_bishop`: `3R4/4p3/5B2/2pP4/2pkp3/2ppp3/8/7K b` → `e7e5`, `d5e6++#`)
   - EP checkmate creating a vertical pin on a Black defender (`ep_creates_vertical_pin_on_defender_Re6`)
   - Double-push pawn checkmate with pinned Black EP-adjacent pawn (`double_push_mate_pinned_black_ep_pawn`)
   - Kingside (`O-O#`) and Queenside (`O-O-O#`) castling checkmates **legally reached from `startpos`**, plus castling mate with White King covering escape squares and pinned defender (`castling_OO_king_covers_and_pinned_defender`)
   - Direct/capture/underpromotion mates (`=Q`, `=R`, `=B`, `=N`) AND **discovered double-check promotion mates for all 4 pieces (`=Q`, `=R`, `=B`, `=N`)**
   - **Extreme 8-promotion inventories legally reached from `startpos`:** 9 White Queens (`men=17`, 249 plies), 10 White Knights (`men=17`, 123 plies), 10 White Bishops (`5L + 5D`, `men=17`, 125 plies), 10 White Rooks (`men=17`, 131 plies)
   - **5 simultaneous pinned Black defenders** (N, B, R, Q across orthogonal + diagonal pins), **4 simultaneous pinned Black defenders including a 2-step-push-capable Black pawn (`c7-c5`)**, king-move discovered checkmate with `L` covering escape, fixed checker covering escape square through `K` (adjacent & distant w/ pinned blocker), and all double-check last-move classes.
   - **Result: `60 / 60 PASSED (0 failures)` across `ord = 0, 1, 2, 3`.**
2. **2,500 Adversarial Theorem-2-Breaker Fuzz Checkmates from `startpos` (+ 2,500 file-mirrored = 5,000):**
   - Capture/officer-trade/promotion biased across 51,547 legal games (`men = 26: 201`, `27: 176`, `28: 169`, `29: 144`, `30: 142`, `31: 160`, `32: 160`).
   - All `2,530` torture + fuzz FENs independently verified as valid legal checkmates by clean-room C++20 [`clean_chess.hpp`](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp) (`0` disagreements with `python-chess`).
   - **Result: `5,060 / 5,060 PASSED (0 failures)` across `ord = 0, 1, 2, 3`.**
3. **All 1,181 PGN Checkmates in `/Users/computer/checkmate-research/games/*.pgn` (+ 1,181 file-mirrored = 2,362):**
   - **Result: `2,362 / 2,362 PASSED (0 failures)` across `ord = 0, 1, 2, 3`.**
4. **Exhaustive Clean-Room `clean_chess.hpp` 3-Man & 4-Man Checkmates (`9,484` boards):**
   - Exhaustively enumerated all `580` 3-man White-win legal checkmates across all `64 × 64` `(K, L)` (exact match with `Supply-Bounds.csv` and `super_pin[3] = 580`) + all `8,904` retro-valid 4-man legal checkmates across 6 diverse `(K, L)` pairs `(0,18), (0,17), (35,10), (49,7), (60,46), (63,45)`.
   - **Result: `9,484 / 9,484 PASSED (0 failures)` across `ord = 0, 1, 2, 3`.** (Notably on `(K=35, L=10)`, `super_pin ord=1` gives `16`, matching exact retro-valid legal count `16` with `0` slack; on `(0, 18)`, exact count `1,215 <= 1,297`.)

---

### 2. Stage 2 Mathematical Soundness Audit (`Hybrid-3Table-Pin`)

- **Theorem 1 (Officer Deficit):** Re-derived from original-officer tracking ($I_t \in \{2,2,1,1,1\}$). Promotions only increase on-board counts $c_t$ (reducing $I_t - \min(I_t, c_t)$), and captures of promoted pieces only increase $k_C - k_{C,\text{orig-off}} \ge 0$; bishop square color is invariant. Thus $0 \le d_{8,C} \le d_{32,C} \le d_{72,C} \le k_{C,\text{orig-off}} \le 15 - m_C$ and $d_{72,W} + d_{72,B} \le c$ hold universally.
- **Theorem 2 (`P_pairs` Lower Bound):** Re-derived from untouched-file counting. On any untouched file $f$, neither original pawn $w_f, b_f$ ever captures or is captured, so neither can change files, pass the other, or promote, guaranteeing $\text{rank}(w_f) < \text{rank}(b_f)$ at termination. At most $c_{\text{pawn-cap}} \le c - (d_{72,W} + d_{72,B})$ original pawns are captured and at most $c$ moves are captures (including en passant: 1 capturing pawn + 1 captured pawn = 1 capture), disturbing at most $2c - (d_{72,W} + d_{72,B})$ files and leaving $P_{\text{pairs}}(B) \ge \max(0, d_{72,W} + d_{72,B} - (2c - 8))$.
- **Empirical adversarial stress-test:** `0` Stage-2 violations across all `2,500` adversarial fuzz games (`187` tight equalities with $P_{\text{pairs}} = r_{72} > 0$, up to $r_{72} = 8$), all `1,181` PGN mates, and all `4` extreme 8-promotion startpos games.
- **Exact Integer LP Duality (`reconstruct_hybrid.py`):**
  - Re-implemented from scratch using exact rational `fractions.Fraction` dual optimization over $\lambda \in \{0\} \cup \{1/k : 1 \le k \le c\}$ (all dual weights $\lambda \ge 0$, valid upper-bound sign, zero floating-point rounding, exact floor).
  - Exact match to the last digit with `reconstruct_hybrid.py` on all three layers `men = 26, 27, 28`, and verified $\sum_g \Phi(2 F(g)) \ge 2 \sum_g \Phi(F(g))$ with differences `+1`, `+13`, `+15` respectively.
- **Rank-reflection + color-swap symmetry (`Black wins == White wins`):** Independently verified that $\tau:(x,y,\text{color})\mapsto(x,7-y,\text{!color})$ maps `startpos` to `startpos` (swapping `Bl <-> Bd`), preserves all Stage-1 rules, swaps $(m_W, m_B)$, and satisfies $P_{\text{pairs}}(\tau(B)) \equiv P_{\text{pairs}}(B)$ exactly. Hence Combined $= 2 \times$ Per-Winner is 100% sound.

---

### 3. CRT Overflow, Internal Arithmetic, & 7-Prime Reconstruction Audit

- **Primality:** Independently verified all 4 Stage-1 61-bit moduli ($2^{61}-\{1,31,45,229\}$) and all 7 Stage-2 29-bit moduli (`536870909, 536870879, 536870869, 536870849, 536870839, 536870837, 536870819`) are prime, with `C29 = 2^29 - P29` exact.
- **Rigorous worst-case CRT dynamic range bounds** (note: modular arithmetic mod $p$ is an exact ring homomorphism, so signed inclusion-exclusion / Möbius intermediates never cause CRT overflow; only the final nonnegative cell value must lie below $\prod_{i=0}^{k-1} p_i$):
  - **Stage 1 (`m = 30`, 32 men):** $\prod_{i=0}^{2} P_{61}[i] = 1.2260 \times 10^{55}$ vs naive 2D total $2.6263 \times 10^{50}$ (**$4.67 \times 10^4\times$ rigorous margin**; $8.5 \times 10^6\times$ vs actual `1.4347e48`).
  - **Stage 2 (`m = 26`, 28 men — largest layer):** $\prod_{i=0}^{5} P_{29}[i] = 2.3945 \times 10^{52}$ vs naive 1D total $8.4579 \times 10^{46}$ (**$2.83 \times 10^5\times$ margin on `Q0`**) and vs $120 \times \text{naive\_1D} = 1.0149 \times 10^{49}$ (**$2.36 \times 10^3\times$ rigorous worst-case margin on `Q1`**; even tighter: $\max P_{\text{pairs}} \le 37$ for $m \le 26$).
  - **Actual maximum reconstructed integer across all `24,000` cells:** `1.389879e44` (**$1.72 \times 10^8\times$ below `PROD6_29`**). All `24,000` values are even (`0` odd values, consistent with `mult_factor = 2`), satisfy `0 <= N1 <= 37 * N0`, and pass independent 7th-prime CRT verification with **`0` mismatches**.
- **SHA-256 & Cross-Table Identities:** `shasum -a 256 -c SHA256SUMS.txt` passed **`23 / 23 OK`**. `reconstruct_hybrid.py` (without `-O`) verified `3,072 / 3,072` `sum(Q0_1D_72x72) == N0_1D_32x32`, all 3 `sum(S8_2D_N0) == super_pin_ord3` to the 45th digit, and `192 / 192` `2D <= 1D`.
- **Internal Kernel Arithmetic Audit (`red32`, `red64`, `atomicAdd`, `d_mul_add_targets`):**
  - Verified `red32` inputs never exceed $6(p-1) < 2^{32}$ in `q0_1d_pin`, `scalar_1d_pin`, and `s8_2d_pin`; Metal 64-bit split-atomic carry logic (`old_lo + addv < old_lo`) is exact.
  - **Non-Blocking Code-Hygiene Note (`d_mul_add_targets` `uint64_t` accumulator):** In `s8_2d_pin.cu` L538–550 (and `s8_2d_pin_metal.mm`), a ray-ray pair with `Lsum = 14` can sum up to `90` products `T[w-i][b-j] * F[i][j]` before calling `red64`, where theoretically `90 * (p-1)^2 = 1.406 * 2^64 > UINT64_MAX` (though for mod-$p$ residues the mean is `22.5 * p^2`, `19.6σ` below `64 * p^2`). Direct `__uint128_t` instrumentation on the worst-case `Lsum = 14` pairs `(a2, a7)`, `(a1, a8)`, `(a2, a8)` measured `max_terms = 90`, `max_acc = 5.625e18` (`30.5%` of `UINT64_MAX`), **`0` overflows**, and 7th-prime CRT independently confirms `0` overflows occurred anywhere in the 2,304 production `s8_2d_pin` cells. Recommend reducing `acc` inside the outer `i`-loop in any future extension.

---

### 4. Independent Brute-Force & Source-to-Output Cross-Checks

- **Full Stage-1 reproduction from source:** Freshly compiled `super_pin.cpp` to scratch (`super_pin_fresh`) and ran `--run 1` (`52.4s`) and `--run 3` (`57.7s`); `diff -u` against stored `super_pin_ord1.out` and `super_pin_ord3.out` returned **0 bytes diff** (100% bit-for-bit identical across all 30 material layers `men = 3..32`).
- **Built-in exhaustive 3-piece brute-force suites:** Re-ran `super_pin --verify-bf` (`24/24`), `scalar_1d_pin_cpu --verify-bf` (`18,432/18,432`), and `scalar_2d_pin_cpu --verify-bf` (`55,296/55,296`) — **`73,752 / 73,752` exact (`0` errors)**.
- **Live Metal vs. CPU cross-architecture verification on 4 diverse `(K, L)` pairs (`(0,18)`, `(8,48)`, `(9,27)`, `(35,10)`) at `p6 = 536870819`:**
  - `q0_1d_pin_metal == scalar_1d_pin_metal == scalar_1d_pin_cpu == scalar_2d_pin_cpu (1D ref)` on every layer `men = 26, 27, 28` (`sumN0` & `tot1` bit-for-bit identical).
  - `s8_2d_pin_metal == scalar_2d_pin_cpu (kbits=3)` on every layer `men = 26, 27, 28` (`tot0` & `tot1` bit-for-bit identical).

---

### 5. Exact Arithmetic & `New-Supply-Bounds.csv` Audit

Independently re-summed [`Supply-Bounds.csv`](file:///Users/computer/checkmate-research/data/Supply-Bounds.csv), [`New-Supply-Bounds.csv`](file:///Users/computer/checkmate-work/tracks/t09_upper_bound/New-Supply-Bounds.csv), `super_pin_ord1.out`, `super_pin_ord3.out`, `super_stage1_fixed.out`, and fresh CRT Stage-2 bounds:
- **All 31 layers (`men = 2..32`)** and `ALL` row in `New-Supply-Bounds.csv` match independent recomputation **digit-for-digit**:
  - Old Global Per Winner: `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232`
  - New Global Per Winner: `154,993,024,555,363,863,907,975,678,044,041,602,951,855,503` (`1.549930e44`)
  - New Global Combined: `309,986,049,110,727,727,815,951,356,088,083,205,903,711,006` (`3.099860e44`)
  - Exact Reduction: `-46.0879%` (`1.8549x` tighter)
- **All 31 rows of Section 4**, the **Ablation Ladder**, and **Section 7 diagnostics** (`cell (7,7) = 6.6326e43 = 58.95%`, `Q0_1D[71,71] = 4.3379e43`) in `t09_upper_bound.md` verified verbatim.

---

### 6. Pristine Archive & Scope Check

- `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-research/check.py` exited `0`:
  `Manifest passed` / `Material rows, overlaps and totals passed` / `54 shapes and rank-aware sum passed` / `Archived tables match distributed CSVs`.
- **Move-Graph vs. FIDE scope:** Every FIDE-legal checkmate is a Move-Graph-legal checkmate, and none of Stage 1 or Stage 2 relies on automatic draws; thus the upper bound holds rigorously under both FIDE and unrestricted Move-Graph rules.

---

## Round-2 Closure Verification Log

- **Inspected [`t09_upper_bound.md`](file:///Users/computer/checkmate-work/reports/t09_upper_bound.md) end-to-end (L1–300):**
  - **Defect G2-1 — CLOSED:** L40 now partitions $\mathcal{M} = \mathcal{M}_L \sqcup \mathcal{M}_R$, states the exact injective file-reflection map $\sigma:(x,y)\mapsto(7-x,y)$ into $\mathcal{S}_L$ (explicitly noting `Bl <-> Bd` swap and greedy ray-order invariance for legal checkmates), and states the exact rank-reflection + color-swap map $\tau$ (including `startpos` invariance and `P_pairs` preservation). L129–151 (Theorem 3) explicitly defines Tables 1–3 as doubled left-half ($K \in \{a..d\}$) counts/sums $2 N_\bullet^{(K\in a..d)}$, explains both bishop-color flip and `add_def_rays()` asymmetries, defines the $\sigma$-folded count $x_{s,k} = x^{(K\in a..d)}_{s,k} + x^{(K\in e..h)}_{\bar{s},k}$ with exact total conservation $\sum x_{s,k} = |\mathcal{M}|$ and cellwise validity, and records the `+1, +13, +15` rounding conservatism of $\sum_g \Phi(2 F(g)) \ge 2 \sum_g \Phi(F(g))$.
  - **Defect G2-2 — CLOSED:** L252 now reads `1.226 \times 10^{55}` (`exact 1.225996... x 10^{55}`).
  - **Non-blocking accumulator note — INCORPORATED:** L258 documents the `s8_2d_pin` `d_mul_add_targets` `uint64_t` accumulator peak (`5.625e18`, `30.5%` of `UINT64_MAX`, `0` overflows) and outer-loop reduction guidance for future extensions.
- **Re-ran full automated regression suite after edits:**
  - `independent_crt_and_math_audit.py`: `24,000 / 24,000` CRT exact (`0` mismatches), exact rational LP dual match, `31 / 31` Section 4 table rows + global totals/ratios/percentages in `t09_upper_bound.md` verified verbatim.
  - `shasum -a 256 -c SHA256SUMS.txt`: `23 / 23 OK` (`0` non-OK lines).
  - `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-research/check.py`: exit `0` (pristine archive verified).
- **Final Sign-Off:** **`FINAL PASS`** — Track T09 (`154,993,024,555,363,863,907,975,678,044,041,602,951,855,503` per winner; `309,986,049,110,727,727,815,951,356,088,083,205,903,711,006` combined; `-46.0879%`, `1.8549x`) is 100% verified, self-contained, and referee-ready.
