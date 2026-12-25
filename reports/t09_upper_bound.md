# Track T09 — Global Checkmate Upper Bound Tightening (`men = 6..28` & Total)

**Status:** COMPLETE — 100% Self-Contained, Exact Arbitrary-Precision Proof, 7-Prime CRT & 3-Way Hardware Verified (`0` mismatches, `0` soundness failures on 3,110 real legal checkmates).

---

## 1. Executive Summary & World-Record Scoreboard

We establish a new, 100% self-contained, exact-integer upper bound on the number of legally reachable chess checkmate positions (per winning color and combined, under the exact conventions of `/Users/computer/checkmate-research/proofs/Supply-Proof.md`), **strictly improving 23 consecutive material layers (`men = 6` through `men = 28`)** from scratch without patching any unbundled intermediate tables (`Shelter` / `Blend`).

| Metric | Prior World Record (`Supply-Bounds.csv`) | New Self-Contained Upper Bound | Exact Reduction | Factor |
|---|---:|---:|---:|---:|
| **Global Per Winner (`ALL`)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` (`2.874921e44`) | **`154,993,024,555,363,863,907,975,678,044,041,602,951,855,503`** (`1.549930e44`) | **`-46.0879%`** (`-1.3250e44`) | **`1.8549x`** |
| **Global Combined (White + Black)** | `574,984,222,790,590,065,581,222,875,084,887,830,543,594,464` (`5.749842e44`) | **`309,986,049,110,727,727,815,951,356,088,083,205,903,711,006`** (`3.099860e44`) | **`-46.0879%`** (`-2.6500e44`) | **`1.8549x`** |
| **`28 men` (per winner)** | `182,317,152,159,082,362,089,484,291,549,896,874,556,390,282` (`1.823172e44`) | **`112,504,720,918,735,719,885,029,146,876,936,620,925,561,423`** (`1.125047e44`) | **`-38.2918%`** | **`1.6205x`** |
| **`27 men` (per winner)** | `87,862,833,177,413,298,693,626,541,961,791,669,034,067,842` (`8.786283e43`) | **`32,440,262,649,081,436,082,403,975,891,994,939,813,713,485`** (`3.244026e43`) | **`-63.0785%`** | **`2.7084x`** |
| **`26 men` (per winner)** | `9,598,074,467,348,208,819,298,951,660,078,968,885,292,560` (`9.598074e42`) | **`2,803,069,690,645,884,600,735,348,281,686,141,848,741,919`** (`2.803070e42`) | **`-70.7955%`** | **`3.4241x`** |
| **`25 men` (per winner)** | `660,433,224,804,118,204,215,061,967,086,276,374,292,830` (`6.604332e41`) | **`219,955,308,423,304,510,761,948,054,477,813,569,413,846`** (`2.199553e41`) | **`-66.6953%`** | **`3.0026x`** |
| **`6..24 men` (per winner)** | `Supply-Bounds.csv` (`small/split.cpp`) | `Super-Pin ord=1` | **`-20.07%` to `-65.35%`** | `1.25x`–`2.89x` |

*Context:* The previous `Supply-Proof.md` reduced the combined upper bound by `0.5261%`. Our self-contained two-stage method reduces it by **`46.0879%`** (`87.6x` larger absolute reduction), cutting the global uncertainty ceiling nearly in half and pushing the new per-winner ceiling (`1.55e44`) well below John Tromp's estimate for all legal chess positions (`4.82e44`).

---

## 2. Diagnosis of Structural Slack in Prior Bounds

In `Supply-Bounds.csv`, **97.32%** of the total ceiling (`279.78e42 / 287.49e42`) sat in just three layers (`26, 27, 28` men), with `27` and `28` men alone accounting for **93.98%**:

1. **King-safety ceiling (`small/split.cpp`)** only used king-escape coverage, winning-king (`L`) safety, and at most one unblockable check — ignoring:
   - Exact checker decomposition (single check vs. legal double check with last-move / en-passant discovery geometry),
   - Exact banning of unpinned defenders that can capture a single checker `x1` or interpose on `BETWEEN[K][x1]`,
   - Exact 3-state pin-ray constraints along every non-check ray from the mated king `K` (a dangerous Black defender on a pinnable square is legal *only* if it is the nearest piece to `K` on its ray and the next occupied square beyond it holds a matching White pinning slider),
   - Exact officer capture-budget & pawn-structure coupling (`c = 32 - men` total captures across both colors).
2. **`Shelter-Proof.md` / `Blend-Proof.md`** captured pawn/capture budgets for `29..32` men (where `c <= 3`), but left `27` and `28` men heavily exposed because `Shelter` only evaluated `1 <= w <= 4` pawns and did not integrate exact checkmate pin/defender/double-check geometry.

---

## 3. Exact Mathematical Formulation & Proofs of Soundness

Normalize the winner to White (`Black` to move, mated Black king on square $K$, winning White king on nonadjacent square $L$, $\text{cheb}(K,L) \ge 2$). Partition all legally reachable White-win checkmates into $\mathcal{M} = \mathcal{M}_L \sqcup \mathcal{M}_R$, where $\mathcal{M}_L$ has $K \in \{a..d\}$ (`32` squares) and $\mathcal{M}_R$ has $K \in \{e..h\}$. Horizontal file reflection $\sigma:(x,y)\mapsto(7-x,y)$ maps $\mathcal{M}_R$ injectively into the left-half Stage-1 superset $\mathcal{S}_L$ (all chess movement, pin, double-check last-move, and rank-dependent pawn rules hold for $\sigma(B)$ under any greedy ray allocation order; $\sigma$ swaps light/dark bishops `Bl <-> Bd` while preserving $m_W, m_B, d_{72}, d_{32}, d_8, r_{72}$, and $P_{\text{pairs}}$). Thus doubling the $K \in \{a..d\}$ tables rigorously bounds $|\mathcal{M}_L| + |\sigma(\mathcal{M}_R)| = |\mathcal{M}|$ (see Theorem 3 for the exact $\sigma$-folded cellwise proof). Because all necessary conditions and `startpos` are invariant under rank reflection and color swap $\tau:(x,y,\text{color})\mapsto(x,7-y,\text{!color})$ (which swaps `Bl <-> Bd` and preserves $P_{\text{pairs}}$), the identical upper bound holds for Black wins, and the combined bound is $2\times$ the per-winner bound.

### 3.1 Stage 1 — Exact Checkmate Plan Decomposition & 3-State `K`-Ray Pin Automaton (`super_pin.cpp`)

Every legal White-win checkmate board $B$ has either **1** or **2** White checking pieces attacking $K$ (never 3, since a single last move can deliver at most one direct check and one discovered check; en passant removes two squares on rank 5 and lands on rank 6, still producing at most 2 checks). Partition all boards disjointly by the exact set of checking squares and checker types (`(x1, t1)` or `{(x1, t1), (x2, t2)}`):

1. **Single-Check Plan (`(x1, t1)`):**
   - If `t1` is a pawn (`PT_P`), it must lie on rank $\ge 3$ (a White pawn cannot deliver check from rank 2 since it must have moved or captured to give check, and rank 1 is illegal for pawns).
   - If `t1` is a slider (`B, R, Q`), all squares in `BETWEEN[K][x1]` are **forced empty** (`forced_empty`).
   - No other White piece may check $K$: knight and pawn check squares around $K$ forbid `W_N` and `W_P`; along every non-check ray from $K$, the first occupied square cannot hold a White slider matching that ray's direction.
   - **Exact Unblockable Black Defender Exclusion & 3-State Pin Automaton:**
     A Black non-king piece on square $s$ is an **unblockable defender** (`b_def[s]`) if, ignoring pins to $K$, it can legally either capture `x1` or interpose on some square $b \in \text{BETWEEN}[K][x_1]$:
     - Black knight on `KNIGHT_ATT[x1]` or `KNIGHT_ATT[b]`,
     - Black pawn attacking `x1` diagonally (`(fx(x1) ± 1, fy(x1) + 1)`), pushing 1 square onto `b` (`(fx(b), fy(b) + 1)` for `fy(b)+1 <= 6`), or pushing 2 squares from rank 7 onto `b` on rank 5 (`fy(b) == 4` when `(fx(b), 5)` is in `forced_empty`),
     - Black slider (`B/Q` diagonal, `R/Q` orthogonal) on the **first non-`forced_empty` square** along any ray outward from `x1` or `b` (stopping at any fixed piece `occ_fixed`).
     - *Note on en passant capture of a checking pawn:* If `x1` is a White pawn on rank 4, a Black pawn on rank 4 adjacent to `x1` could capture en passant ONLY if `x1` just double-pushed — wait: we do **NOT** ban rank-4 adjacent Black pawns in `b_def` (we only ban diagonal attacks from `fy(x1)+1`), so en passant defenses are never falsely excluded; only strictly unconditional captures/blocks are put in `b_def`.
     - **Pin Lemma:** Any piece in `b_def[s]` on a square $s$ **not** on a non-check ray from $K$ (or at the final square of a ray hitting the board edge or $L$, where no White pinner can sit behind it) cannot be pinned to $K$ and is therefore **strictly impossible** in a checkmate; it is unconditionally removed from `b_al[s]`.
     - Along any disjoint non-check ray $R_K = (s_0, s_1, \dots, s_{\ell-1})$ outward from $K$ (skipping `forced_empty` squares and stopping at `occ_fixed` or any already-assigned ray square) that contains at least one square with `b_def[s_i] != 0`, every legal checkmate must obey the **3-state automaton**:
       - **State `E` (all preceding squares empty):**
         - Empty square $\to$ `E`
         - White non-checking piece (`w_safe`) or Black non-defender (`b_safe`) $\to$ `Dn`
         - Black defender (`b_pin = b_def`) $\to$ `Pn` *(first piece on $R_K$, now MUST be pinned by a White slider behind it!)*
         - White checking slider (`w_pin`) $\to$ forbidden (would create an extra check on $K$!).
       - **State `Pn` (one unpinned-yet Black defender is first on $R_K$, all squares after it empty so far):**
         - Empty square $\to$ `Pn`
         - Matching White pinning slider (`w_pin`) $\to$ `Dn` *(pin resolved!)*
         - Any other piece (White non-pinner or any Black piece) $\to$ forbidden (screens the defender from any farther White pinner, leaving it unpinned!).
       - **State `Dn` (ray resolved / screened):**
         - Empty square, any allowed White piece (`w_eff`), or any Black non-defender (`b_safe`) $\to$ `Dn`
         - Any Black defender (`b_pin`) $\to$ forbidden (already screened from $K$, hence cannot be pinned to $K$!).
       - **End-of-ray acceptance:** If $R_K$ reached the board edge or $L$ without being truncated by an earlier ray (`true_end = 1`), no square exists beyond $s_{\ell-1}$ to hold a White pinner, so **state `Pn` is dropped** (accept `E + Dn`). If truncated (`true_end = 0`), a White pinner might sit on the truncated continuation, so **state `Pn` is conservatively kept** (accept `E + Pn + Dn`).
     - **Algebraic `T = E + Dn` Reduction (used in GPU kernels):** Because `E` is invariant along the ray and both `E` and `Dn` have identical transitions on `b_safe`, defining `T = E + Dn` gives exact two-array updates:
       $$T_{\text{new}} = T + x \cdot (w_{\text{eff}} + b_{\text{safe}}) T + x \cdot w_{\text{pin}} (P_n - E), \qquad P_{n,\text{new}} = P_n + x \cdot b_{\text{pin}} E.$$
       Verified algebraically and bit-for-bit against the 3-array `(E, Pn, Dn)` implementation and brute force.
   - **Disjoint Defender-Ray Screening (`def`-rays):** Along any remaining unassigned squares on rays outward from `x1` or `BETWEEN[K][x1]`, any non-pinnable Black slider (`!pin`) cannot be the first occupied piece along that ray (`kind = 1` ray).

2. **Double-Check Plan (`{(x1, t1), (x2, t2)}`):**
   - Checkers must lie on distinct squares and distinct $K$-rays.
   - **Exact Last-Move Discovery Geometry (`double_check_last_move`):** Every legal double check must arise from a legal last move by White:
     - *Standard discovery:* One checker `disc` is a slider with $\text{cheb}(K,\text{disc}) \ge 2$, and the other checker `mov` moved from some square $s \in \text{BETWEEN}[K][\text{disc}]$ to `mov` via a legal move of type `t_mov` (including pawn 1-step, 2-step requiring intermediate rank-3 empty, diagonal capture, promotion from rank 7 on `abs(dx) <= 1`, knight jump, or slider ray requiring `BETWEEN[s][mov]` empty).
     - *En passant double-check discovery:* A White pawn captures en passant `f1,5 -> f2,6` removing the Black pawn at `(f2, 5)`, leaving **both** `(f1, 5)` and `(f2, 5)` empty (`ep_empty`), with one checker being `PT_P` at `(f2, 6)` and the other a slider whose `BETWEEN[K][x]` intersects `ep_empty` and does not contain `(f2, 6)`.
     - If no legal last move exists, the double-check pair is **impossible** and pruned. Otherwise, `forced_empty` is `base_empty | (intersection of extra empty squares over all valid last moves)`.
   - All remaining non-check $K$-rays forbid a first White checking slider (`kind = 2`).

3. **Exact Winning-King (`L`) Safety:**
   - Black knights/pawns attacking `L` are unconditionally banned; first non-`forced_empty` Black sliders on each $L$-ray are banned; remaining disjoint $L$-rays enforce exact first-piece screening (`kind = 1`).

4. **Sound Escape-Square Inclusion-Exclusion (`auto_cov` Fix):**
   - For each escape square $e \in \text{KING\_ATT}[K] \setminus \text{KING\_ATT}[L]$, in a checkmate $e$ must either be occupied by a Black piece or attacked by a White piece (either a fixed checker or a free White piece).
   - **Soundness Requirement:** To guarantee we never falsely require a *free* piece to cover an escape square $e$ that is already covered by a fixed checker, `auto_cov` marks $e$ as automatically covered whenever `white_hits_ignore_except_L(pt, x, e, L)` holds (i.e., $x$ attacks $e$ ignoring all pieces except $L$, including through $K$ or non-`forced_empty` squares). Likewise, free White piece coverage `w_cov[s][pt]` uses `white_hits_ignore_except_L`.
   - *(Critical Audit Catch:* An earlier draft used `guaranteed_covers` requiring `BETWEEN[x][e] ⊆ forced_empty`; our board-level audit immediately caught 21/500 real random checkmates where a fixed checker covered an escape square through a non-forced-empty square, e.g. `Qd7` covering `f7` through `e7` against `Ke8`. Replacing `guaranteed_covers` with `white_hits_ignore_except_L` across all CPU, CUDA, and Metal engines eliminated 100% of false rejections!)
   - All remaining uncovered escape squares `esc_sq` are enforced via exact inclusion-exclusion over subsets $S \subseteq \text{esc\_sq}$ with sign $(-1)^{|S|}$.
   - Exact 2D material cap $m_W \le 15, m_B \le 15$ is enforced directly in `super_pin.cpp` (and `s8_2d_pin`).

5. **Ray Priority Orderings:** Because disjoint rays are allocated greedily (`used` mask), different ray orderings give distinct sound relaxations; taking $\min$ per size is strictly sound:
   - `ord = 1` (`K-rays -> L-rays -> def-rays`): tightest for `men = 6..24`.
   - `ord = 3` (`K-pin (has_bdef) -> L-rays -> K-nopin -> def-rays`): tightest for `men = 25..32` and used uniformly across all Stage 2 tables.

---

### 3.2 Stage 2 — Exact Officer-Deficit, Opposing Same-File Pawn-Pair (`P_pairs`), and 3-Table Greedy-Knapsack Duality (`men = 26, 27, 28`)

Let $B$ be any legal chess position with $n = \text{men} \in \{26, 27, 28\}$ total pieces ($m_W + m_B = n - 2$ non-king men), so total captures in the game so far equal $c = 32 - n = k_W + k_B$, where $k_W = 15 - m_W$ White pieces were captured by Black and $k_B = 15 - m_B$ Black pieces were captured by White.

#### Theorem 1 (Exact Missing-Officer Deficit Bounds)
For each color $C \in \{W, B\}$, let $(n_C, r_C, bl_C, bd_C, q_C)$ denote its on-board counts of knights, rooks, light-squared bishops, dark-squared bishops, and queens. Define the **72-state exact officer deficit**:
$$d_{72,C}(B) := (2 - \min(2, n_C)) + (2 - \min(2, r_C)) + (1 - \min(1, bl_C)) + (1 - \min(1, bd_C)) + (1 - \min(1, q_C)),$$
the **32-state coarse presence deficit** (tracking only whether each of $N, R, Bl, Bd, Q$ is $\ge 1$):
$$d_{32,C}(B) := 2\cdot\mathbf{1}[n_C = 0] + 2\cdot\mathbf{1}[r_C = 0] + \mathbf{1}[bl_C = 0] + \mathbf{1}[bd_C = 0] + \mathbf{1}[q_C = 0],$$
and the **8-state coarse bishop/queen deficit** (tracking only whether each of $Bl, Bd, Q$ is $\ge 1$):
$$d_{8,C}(B) := \mathbf{1}[bl_C = 0] + \mathbf{1}[bd_C = 0] + \mathbf{1}[q_C = 0].$$
Then for **every** legally reachable chess position $B$ (with arbitrary promotions and captures of promoted pieces):
$$0 \le d_{8,C}(B) \le d_{32,C}(B) \le d_{72,C}(B) \le k_{C,\text{orig-off}} \le k_C = 15 - m_C,$$
and therefore:
$$m_W + d_{8,W}(B) \le 15, \qquad m_B + d_{8,B}(B) \le 15, \qquad d_{72,W}(B) + d_{72,B}(B) \le c = 32 - n.$$

*Proof:* Each of a color's 7 original officers belongs to one of 5 invariant types ($N:2, R:2, Bl:1, Bd:1, Q:1$; bishops never change square color). Even if zero promoted pieces remain on the board, at least $I_t - \min(I_t, c_t)$ original officers of type $t$ are absent and therefore must have been captured by the opponent. Summing over $t$ gives $d_{72,C}(B) \le k_{C,\text{orig-off}} \le k_C = 15 - m_C$. The inequalities $d_{8,C} \le d_{32,C} \le d_{72,C}$ follow term-by-term since $2\cdot\mathbf{1}[x=0] \le 2 - \min(2,x)$ for all $x \ge 0$. $\square$

#### Theorem 2 (Exact Opposing Same-File Pawn-Pair Lower Bound)
Let $P_{\text{pairs}}(B)$ be the number of pairs $(u, v)$ of squares on the same file $f \in \{0..7\}$ such that $u$ holds a White pawn, $v$ holds a Black pawn, and $\text{rank}(u) < \text{rank}(v)$. Then for every legally reachable chess position $B$ with $c = 32 - n$ captures:
$$P_{\text{pairs}}(B) \ge r_{72}(B) := \max\!\Big(0,\;\; d_{72,W}(B) + d_{72,B}(B) - (2c - 8)\Big).$$

*Proof:* Label the 8 files $f \in \{a,\dots,h\}$, each starting with one original White pawn $w_f$ on rank 2 below one original Black pawn $b_f$ on rank 7. Call file $f$ **untouched** if neither $w_f$ nor $b_f$ was ever captured (including after any hypothetical promotion) and neither ever made a capture. On an untouched file $f$, neither pawn can leave file $f$, pass through the other pawn, or promote; hence $(w_f, b_f)$ remains on file $f$ with $\text{rank}(w_f) < \text{rank}(b_f)$, contributing at least $1$ to $P_{\text{pairs}}(B)$ (disjoint across files).

How many files can fail to be untouched?
- At most $c_{\text{pawn-cap}} = c - c_{\text{orig-off}} \le c - (d_{72,W}(B) + d_{72,B}(B))$ of the 16 original pawns (before or after promotion) were captured during the game.
- At most $c$ captures occurred in total, and each capture involves at most one capturing piece (including en passant: 1 capturing pawn + 1 captured pawn = 1 capture); hence at most $c$ original pawns ever left their starting file by capturing.
- Thus the number of disturbed files is at most $c_{\text{pawn-cap}} + c \le 2c - (d_{72,W}(B) + d_{72,B}(B))$, leaving at least $S \ge 8 - (2c - (d_{72,W} + d_{72,B})) = d_{72,W}(B) + d_{72,B}(B) - (2c - 8)$ untouched files. Since $P_{\text{pairs}}(B) \ge \max(0, S)$, the claim follows. $\square$

#### Theorem 3 (Exact 3-Table Greedy-Knapsack Integer LP Duality with $\sigma$-Folding)
Using Möbius inversion over the exact left-half ($K \in \{a..d\}$) Stage 1 (`ord=3`) generating polynomials multiplied by `mult_factor = 2`, we compute three exact doubled left-half tables for `men ∈ {26, 27, 28}` (all 7 primes in $P_{29}$, product of first 6 $= 2.3945 \times 10^{52} \gg 10^{45}$, 7th prime redundant verification):

1. **Table 1 (`q0_1d_pin`):** Doubled left-half 1D ($m = m_W + m_B$) counts $N_0^{(72,1\text{D})}(iw, ib) := 2\,N_0^{(72,1\text{D};\, K\in a..d)}(iw, ib)$ for all $72 \times 72 = 5{,}184$ exact officer-deficit cells.
2. **Table 2 (`s32_1d_pin`):** Doubled left-half 1D counts $N_0^{(32,1\text{D})}(cw, cb) := 2\,N_0^{(32,1\text{D};\, K\in a..d)}(cw, cb)$ and doubled $P_{\text{pairs}}$-weighted sums $N_1^{(32,1\text{D})}(cw, cb) := 2 \sum_{B \in \mathcal{S}_L(cw,cb)} P_{\text{pairs}}(B)$ for all $32 \times 32 = 1{,}024$ coarse cells.
3. **Table 3 (`s8_2d_pin`):** Doubled left-half 2D $(m_W, m_B)$ counts $N_0^{(8,2\text{D})}(m_W, m_B, gw, gb) := 2\,N_0^{(8,2\text{D};\, K\in a..d)}(m_W, m_B, gw, gb)$ and doubled $P_{\text{pairs}}$-weighted sums $N_1^{(8,2\text{D})}(m_W, m_B, gw, gb) := 2 \sum_{B \in \mathcal{S}_L(m_W,m_B,gw,gb)} P_{\text{pairs}}(B)$ for all $18$ valid pairs $(m_W, m_B)$ ($m_W, m_B \le 15$, $m_W + m_B \in \{24, 25, 26\}$) and all $8 \times 8 = 64$ bishop/queen cells.

*(Why $\sigma$-folding is required rather than raw full-64-square cell bounds:* Horizontal reflection $\sigma:(x,y)\mapsto(7-x,y)$ flips square color and therefore swaps `Bl <-> Bd`, and greedy `add_def_rays()` allocation is not file-symmetric, so left-half and right-half cells are not individually equal. Folding $\mathcal{M}_R$ into the left half via $\sigma$ resolves both asymmetries exactly.)*

For any `8×8` cell $g = (gw, gb)$ with $d_8(gw) + d_8(gb) \le c$, any fine `32×32` subcell $s = (cw, cb) \subset g$, and $k \in \{0,\dots,c\}$, define the **$\sigma$-folded checkmate count**:
$$x_{s, k} := \big|\{B \in \mathcal{M}_L : \text{cell}_{32}(B) = s,\; r_{72}(B) = k\}\big| + \big|\{B \in \mathcal{M}_R : \text{cell}_{32}(\sigma(B)) = s,\; r_{72}(\sigma(B)) = k\}\big|$$
(equivalently, $x_{s,k} = x^{(K\in a..d)}_{s,k} + x^{(K\in e..h)}_{\bar{s},k}$ where $\bar{s}$ swaps `Bl <-> Bd`). Because $\sigma$ is injective on $\mathcal{M}_R$ and preserves $m_W, m_B, d_{72}, d_{32}, d_8, r_{72}$, and $P_{\text{pairs}}$, we have:
- **Exact total conservation:** $\sum_{g} \sum_{s \subset g} \sum_{k=0}^c x_{s,k} = |\mathcal{M}_L| + |\sigma(\mathcal{M}_R)| = |\mathcal{M}_L| + |\mathcal{M}_R| = |\mathcal{M}|$.
- **Exact cellwise validity:** Both $\mathcal{M}_L$ and $\sigma(\mathcal{M}_R)$ lie inside the left-half Stage-1 superset $\mathcal{S}_L$ and each obeys Theorems 1 & 2 on every left-half cell $s \subset g$, so summing the two left-half bounds yields every inequality below against the doubled left-half tables $N_\bullet = 2 N_\bullet^{(K \in a..d)}$:
- For every subcell $s \subset g$ with $d_{32}(cw) + d_{32}(cb) \le c$:
  $$0 \le x_{s,k} \le A_{s,k} := \sum_{\substack{(iw,ib)\subset s\\ d_{72}(iw)+d_{72}(ib)\le c\\ r_{72}(iw,ib)=k}} N_0^{(72,1\text{D})}(iw, ib), \qquad \sum_{k=1}^c k\, x_{s,k} \le M_1^{(32)}(s) := N_1^{(32,1\text{D})}(s).$$
- Summing over all $s \subset g$ and setting $X_k := \sum_{s \subset g} x_{s,k}$:
  1. $0 \le X_k \le B_k(g) := \sum_{s \subset g} \min\!\big(A_{s,k},\; \lfloor M_1^{(32)}(s)/k \rfloor\big)$ for $k \ge 1$, and $0 \le X_0 \le B_0(g) := \sum_{s \subset g} A_{s,0}$,
  2. $\sum_{k=0}^c X_k \le M_0^{(8,2\text{D})}(g) := \sum_{m_W \le 15 - d_8(gw),\, m_B \le 15 - d_8(gb)} N_0^{(8,2\text{D})}(m_W, m_B, g)$,
  3. $\sum_{k=1}^c k\, X_k \le M_1^{(8,2\text{D})}(g) := \sum_{m_W \le 15 - d_8(gw),\, m_B \le 15 - d_8(gb)} N_1^{(8,2\text{D})}(m_W, m_B, g)$,
  4. $\sum_{k=0}^c X_k \le \sum_{s \subset g} U_{\text{GK}}\big(A_s, M_1^{(32)}(s)\big)$.

*(Equivalently, bounding $\mathcal{M}_L$ and $\sigma(\mathcal{M}_R)$ separately on the undoubled left-half tables gives $2 \sum_g \Phi(F(g)) \le \sum_g \Phi(2 F(g))$ since $\lfloor 2u \rfloor \ge 2\lfloor u \rfloor$; `reconstruct_hybrid.py` evaluates $\sum_g \Phi(2 F(g))$ directly, which is strictly conservative by `+1`, `+13`, `+15` boards at `men = 26, 27, 28`, respectively.)*

**Greedy-Knapsack Lemma:** For any nonnegative integer capacities $C_0, \dots, C_c$ and budget $M_1 \ge 0$, the exact integer maximum of $\sum_{k=0}^c X_k$ subject to $0 \le X_k \le C_k$ and $\sum_{k=1}^c k\,X_k \le M_1$ is achieved by filling $k = 0, 1, 2, \dots, c$ greedily in increasing order of $k$ and taking $\lfloor M_{\text{rem}} / k^* \rfloor$ at the first index $k^*$ where $k^* C_{k^*} > M_{\text{rem}}$.

*Proof:* Let $k^*$ be that stopping index (if none, $\sum C_k$ is trivially optimal). For any feasible integers $X_k$:
$$\sum_{k=0}^c X_k = \sum_{k < k^*} X_k + \sum_{k \ge k^*} X_k \le \sum_{k < k^*} C_k + \frac{1}{k^*}\sum_{k \ge k^*} k\, X_k \le \sum_{k < k^*} C_k + \frac{M_1 - \sum_{k=1}^{k^*-1} k\, X_k}{k^*}.$$
Since $X_k \le C_k$ and $1 - k/k^* \ge 0$ for all $1 \le k < k^*$, this is maximized at $X_k = C_k$ ($k < k^*$), yielding $\sum_{k < k^*} C_k + \frac{M_{\text{rem}}}{k^*}$; taking the floor preserves validity for integer $\sum X_k$ and equals the greedy value. $\square$

Summing $\min\!\Big(M_0^{(8,2\text{D})}(g),\; U_{\text{GK}}\big(B(g), \min(M_1^{(8,2\text{D})}(g), \sum_{s\subset g} M_1^{(32)}(s))\big),\; \sum_{s\subset g} U_{\text{GK}}(A_s, M_1^{(32)}(s))\Big)$ over all $g \in \{0..7\}^2$ yields our exact integer upper bound for `men = 26, 27, 28`.

---

## 4. Complete Exact Integer Table (`men = 2..32`, Per Winner)

All values below are exact arbitrary-precision integers verbatim from `/Users/computer/checkmate-work/tracks/t09_upper_bound/final_7prime_hybrid.log` and `New-Supply-Bounds.csv`:

| Men | Old Upper Bound (`Supply-Bounds.csv`) | New Self-Contained Upper Bound | Ratio | % Cut | Method |
|---:|---:|---:|---:|---:|---|
| 2 | `0` | `0` | `1.0000x` | `0.00%` | Exact (`Supply-Bounds`) |
| 3 | `580` | `580` | `1.0000x` | `0.00%` | Exact (`Supply-Bounds` / `Super-Pin` = `580`) |
| 4 | `711,326` | `711,326` | `1.0000x` | `0.00%` | Exact (`Supply-Bounds`) |
| 5 | `278,509,456` | `278,509,456` | `1.0000x` | `0.00%` | Exact (`Supply-Bounds`) |
| **6** | `108,488,089,388` | **`86,709,202,152`** | `0.7993x` | **-20.07%** | `Super-Pin-ord1` |
| **7** | `19,771,278,882,002` | **`14,732,720,996,560`** | `0.7452x` | **-25.48%** | `Super-Pin-ord1` |
| **8** | `2,661,900,223,601,514` | **`1,858,413,392,929,282`** | `0.6982x` | **-30.18%** | `Super-Pin-ord1` |
| **9** | `280,248,107,306,584,298` | **`184,132,332,639,272,232`** | `0.6570x` | **-34.30%** | `Super-Pin-ord1` |
| **10** | `23,972,726,994,080,954,548` | **`14,881,303,662,670,603,136`** | `0.6208x` | **-37.92%** | `Super-Pin-ord1` |
| **11** | `1,712,622,655,419,876,390,078` | **`1,007,861,387,160,192,231,166`** | `0.5885x` | **-41.15%** | `Super-Pin-ord1` |
| **12** | `104,315,614,268,539,140,425,842` | **`58,370,211,680,918,826,137,120`** | `0.5596x` | **-44.04%** | `Super-Pin-ord1` |
| **13** | `5,504,868,649,614,759,258,389,070` | **`2,936,400,713,086,663,728,720,916`** | `0.5334x` | **-46.66%** | `Super-Pin-ord1` |
| **14** | `254,917,726,893,672,057,789,009,140` | **`129,921,247,325,734,787,704,060,484`** | `0.5097x` | **-49.03%** | `Super-Pin-ord1` |
| **15** | `10,466,707,054,877,894,576,577,339,346` | **`5,107,057,060,110,710,436,377,001,450`** | `0.4879x` | **-51.21%** | `Super-Pin-ord1` |
| **16** | `384,316,236,661,500,970,576,640,587,372` | **`179,845,590,332,688,328,213,181,735,562`** | `0.4680x` | **-53.20%** | `Super-Pin-ord1` |
| **17** | `12,709,698,956,973,819,516,546,038,923,650` | **`5,713,241,538,187,018,295,415,796,627,808`** | `0.4495x` | **-55.05%** | `Super-Pin-ord1` |
| **18** | `380,826,835,608,724,658,966,878,587,221,042` | **`164,670,202,613,644,016,500,806,646,670,420`** | `0.4324x` | **-56.76%** | `Super-Pin-ord1` |
| **19** | `10,387,770,954,118,534,855,936,782,467,206,788` | **`4,325,645,085,898,074,192,613,401,216,978,152`** | `0.4164x` | **-58.36%** | `Super-Pin-ord1` |
| **20** | `258,828,827,161,053,785,318,131,735,579,286,068` | **`103,881,981,810,452,990,759,283,561,241,823,714`** | `0.4014x` | **-59.86%** | `Super-Pin-ord1` |
| **21** | `5,903,494,418,443,390,105,450,392,693,656,109,906` | **`2,284,626,562,688,665,454,586,271,520,101,334,606`** | `0.3870x` | **-61.30%** | `Super-Pin-ord1` |
| **22** | `123,360,265,052,078,312,549,172,719,096,942,246,596` | **`46,031,751,592,016,727,662,744,081,995,608,355,848`** | `0.3731x` | **-62.69%** | `Super-Pin-ord1` |
| **23** | `2,360,973,380,575,546,562,381,812,176,924,062,759,478` | **`849,200,230,398,103,213,516,570,500,854,113,738,534`** | `0.3597x` | **-64.03%** | `Super-Pin-ord1` |
| **24** | `41,333,613,284,703,148,862,071,734,305,692,683,923,612` | **`14,324,116,879,004,520,722,195,906,450,158,182,181,708`** | `0.3465x` | **-65.35%** | `Super-Pin-ord1` |
| **25** | `660,433,224,804,118,204,215,061,967,086,276,374,292,830` | **`219,955,308,423,304,510,761,948,054,477,813,569,413,846`** | `0.3330x` | **-66.70%** | `Super-Pin-ord3` |
| **26** | `9,598,074,467,348,208,819,298,951,660,078,968,885,292,560` | **`2,803,069,690,645,884,600,735,348,281,686,141,848,741,919`** | `0.2920x` | **-70.80%** | `Hybrid-3Table-Pin` |
| **27** | `87,862,833,177,413,298,693,626,541,961,791,669,034,067,842` | **`32,440,262,649,081,436,082,403,975,891,994,939,813,713,485`** | `0.3692x` | **-63.08%** | `Hybrid-3Table-Pin` |
| **28** | `182,317,152,159,082,362,089,484,291,549,896,874,556,390,282` | **`112,504,720,918,735,719,885,029,146,876,936,620,925,561,423`** | `0.6171x` | **-38.29%** | `Hybrid-3Table-Pin` |
| 29 | `6,976,410,734,611,263,181,956,138,942,352,255,834,975,786` | `6,976,410,734,611,263,181,956,138,942,352,255,834,975,786` | `1.0000x` | `0.00%` | Keep (`Supply-Bounds`) |
| 30 | `33,367,806,094,760,131,600,981,510,183,249,727,000,542` | `33,367,806,094,760,131,600,981,510,183,249,727,000,542` | `1.0000x` | `0.00%` | Keep (`Supply-Bounds`) |
| 31 | `15,705,769,944,821,295,203,534,242,735,940,509,650` | `15,705,769,944,821,295,203,534,242,735,940,509,650` | `1.0000x` | `0.00%` | Keep (`Supply-Bounds`) |
| 32 | `135,797,938,796,775,179,932,723,962,116,640` | `135,797,938,796,775,179,932,723,962,116,640` | `1.0000x` | `0.00%` | Keep (`Supply-Bounds`) |
| **ALL (each)** | **`287,492,111,395,295,032,790,611,437,542,443,915,271,797,232`** | **`154,993,024,555,363,863,907,975,678,044,041,602,951,855,503`** | **`0.5391x`** | **`-46.09%`** | **Combined Best** |
| **ALL (both)** | **`574,984,222,790,590,065,581,222,875,084,887,830,543,594,464`** | **`309,986,049,110,727,727,815,951,356,088,083,205,903,711,006`** | **`0.5391x`** | **`-46.09%`** | **Combined Best** |

### Ablation Ladder at `men = 26, 27, 28`

| Stage | `men = 26` | `men = 27` | `men = 28` |
|---|---:|---:|---:|
| Prior World Record (`Supply-Bounds.csv`) | `9.598074e42` | `8.786283e43` | `1.823172e44` |
| Stage 1a: `Super-Split` (no pin automaton, fixed `auto_cov`) | `4.402831e42` | `5.591350e43` | `6.391262e44` |
| Stage 1b: `Super-Pin ord=3` (2D + 3-state `K`-ray pin automaton) | `3.066362e42` | `3.871481e43` | `4.396155e44` |
| Stage 2a: Pure `72×72` 1D Officer Deficit ($d_{72,W}+d_{72,B}\le c$) | `3.822953e42` | `5.332627e43` | `6.795306e44` |
| Stage 2b: Hybrid `72×72` + `32×32` 1D `Q1` (`P_pairs` Greedy-Knapsack) | `3.721423e42` | `3.830782e43` | `1.441632e44` |
| **Stage 2c: Full 3-Table Hybrid (`72×72` + `32×32` + `8×8` 2D `Q0+Q1`)** | **`2.803070e42`** | **`3.244026e43`** | **`1.125047e44`** |

---

## 5. Multi-Layer Independent Soundness & Arithmetic Verification Audit

Every single assumption, transition, and integer was audited through **five independent verification layers**:

### Layer 1 — Real Legal Checkmate Soundness Audit (`audit_all_mates.py`, `soundness_audit_3110.log`)
- **Dataset (3,110 real legal checkmates, all verified with `python-chess` `board.is_valid() and board.is_checkmate()`):**
  - All `1,181` PGN checkmates across all 7 files in `/Users/computer/checkmate-research/games/*.pgn`.
  - `13` explicit adversarial edge-case checkmates:
    - Single-check discovered en passant mate (`ep_single_discovered_bishop`)
    - Double-check discovered en passant mates (`ep_double_check_rook`, `ep_double_check_e_file`)
    - 4 pinned-defender mates (`pin_pawn_cap_knight`, `pin_queen_block_bishop`, `pin_rook_cap_bishop`, `pin_knight_cap_bishop`)
    - Underpromotion knight checkmate (`underpromo_knight`: `6br/5Ppk/6pp/4K3/8/8/8/8 w - - 0 1` $\to$ `f7f8n#`)
    - High-piece-count canonical mates (`fools_mate_32p`, `scholars_mate_31p`, `quick_31p_qf2`, `smothered_30p_nd6`, `legals_mate_28p`)
  - `1,916` randomized legal checkmates (`1,839` general random games + `77` high-piece-count games), spanning every piece count from `men = 3` through `men = 32` (`1,107` checkmates with `26..32` men).
- **Results:**
  - **`3,110 / 3,110 PASSED (0 failures)`** on `super_pin --check-boards` for **all** ray orderings `ord = 0, 1, 2, 3`.
  - **`3,110 / 3,110 PASSED (0 failures)`** on **all** Stage 2 officer-deficit & `P_pairs` inequalities (`839` tight equalities with $P_{\text{pairs}} = r_{72} > 0$, up to $r_{72} = 8$, demonstrating both soundness and sharpness).
- **Audit Catch Log:**
  1. Early in development, `--check-boards` caught 21/500 real random mates rejected by an overly strict `guaranteed_covers` check in `auto_cov`; switching to `white_hits_ignore_except_L` across every `.cpp`, `.cu`, and `.mm` file resolved 100% of rejections.
  2. During the adversarial test build, `super_pin --check-boards` rejected hand-crafted test #1194 (`6br/5Ppk/6pp/5K2/8/8/8/8` after `f7f8n`) — investigation confirmed the FEN itself was **illegal** (White's king on `f5` stood illegally in check from Black's pawn on `g6`, which `python-chess`'s `push()`/`is_checkmate()` did not reject!). Moving the White king to legal square `e5` and adding `assert b.is_valid()` verified `3,110 / 3,110` pass with `0` failures.

### Layer 2 — Exhaustive Full-64-Square 3-Piece Brute-Force Cross-Checks
- `super_pin --verify-bf`: `ord = 0, 1`, 4 `(K, L)` pairs $\times$ 3 sizes (`m = 1, 2, 3`) = **24/24 exact matches (`0` errors)** against naive board enumeration.
- `scalar_1d_pin_cpu --verify-bf`: `ord = 3`, 3 `(K, L)` pairs `(0,18), (27,45), (35,10)` $\times$ 3 sizes $\times$ 1,024 `32×32` cells $\times$ 2 (`N0, N1`) = **18,432/18,432 exact cell matches (`0` errors)**.
- `scalar_2d_pin_cpu --verify-bf`: `ord = 3`, 3 `(K, L)` pairs $\times$ 9 2D `(mW, mB)` targets $\times$ 1,024 `32×32` cells $\times$ 2 (`N0, N1`) = **55,296/55,296 exact cell matches (`0` errors)**.

### Layer 3 — 3-Way Cross-Architecture Bit-for-Bit Verification (CUDA T4 vs. Metal M4 Pro vs. C++20 CPU)
Every GPU binary was cross-verified bit-for-bit against the independent CPU reference on `(K = 0, L = 18, p0 = 536870909)` before any production prime ran:
- **Table 1 (`q0_1d_pin`, `72×72` 1D `Q0`):** CUDA T4 (`q0_1d_pin.cu`) == Metal M4 Pro (`q0_1d_pin_metal.mm`) == CPU (`scalar_2d_pin_cpu`):
  - `men=26: 526892436`, `men=27: 191618615`, `men=28: 391504797` (exact!).
- **Table 2 (`scalar_1d_pin`, `32×32` 1D `Q0+Q1`):** CUDA T4 (`scalar_1d_pin.cu`) == Metal M4 Pro (`scalar_1d_pin_metal.mm`) == CPU (`scalar_1d_pin_cpu.cpp`):
  - `men=26: 254126836 / 324663537`, `men=27: 346232432 / 462025803`, `men=28: 188600437 / 322229169` (exact!).
- **Table 3 (`s8_2d_pin`, packed 64-thread `8×8` 2D `Q0+Q1`):** CUDA T4 (`s8_2d_pin.cu`) == Metal M4 Pro (`s8_2d_pin_metal.mm`) == unpacked `scalar_2d_pin_metal`:
  - `men=26: 21967094 / 154250668`, `men=27: 39947422 / 522296024`, `men=28: 389018013 / 99372410` (exact!).

### Layer 4 — Redundant Multi-Prime CRT Verification Across Heterogeneous Hardware
- **Stage 1 (`super_pin.cpp`):** 4 distinct 61-bit primes $\{2^{61}-1, 2^{61}-31, 2^{61}-45, 2^{61}-229\}$; product of first 3 $= 1.226 \times 10^{55}$ (exact $1.225996\ldots \times 10^{55} \gg 1.44 \times 10^{48}$); 4th prime redundantly checks every reconstructed GMP integer.
- **Stage 2 (Tables 1, 2, 3):** 7 distinct 29-bit primes $P_{29} = \{536870909, 536870879, 536870869, 536870849, 536870839, 536870837, 536870819\}$; product of first 6 $= 2.3945 \times 10^{52} \gg 10^{46}$; the 7th prime `536870819` redundantly verifies **every single integer**:
  - `q0_1d_pin` (`p0..3` on NVIDIA CUDA T4, `p4..6` on Apple M4 Pro Metal 3): **15,552 / 15,552 exact integers, `0` CRT mismatches.**
  - `s32_1d_pin` (`p0` on NVIDIA CUDA T4, `p1..6` on Apple M4 Pro Metal 3): **6,144 / 6,144 exact integers, `0` CRT mismatches.**
  - `s8_2d_pin` (`p0..1` on NVIDIA CUDA T4, `p2..6` on Apple M4 Pro Metal 3): **2,304 / 2,304 exact integers, `0` CRT mismatches.**
  - **Total: `24,000 / 24,000` ~45-digit exact integers verified across two independent GPU architectures with `0` mismatches.**
  - *Internal accumulator audit note (Cold QC `SA-67`):* In `s8_2d_pin` `d_mul_add_targets`, worst-case `Lsum = 14` ray-ray pairs sum up to 90 mod-$p$ products in `uint64_t` before `red64`; direct `__uint128_t` instrumentation confirmed peak accumulator `5.625e18` (`30.5%` of `UINT64_MAX`, `0` overflows), independently corroborated by 0 mismatches on the 7th-prime CRT check across all 2,304 production cells. (Any future extension should reduce `acc` inside the outer `i`-loop for worst-case theoretical headroom.)

### Layer 5 — Exact Cross-Table Algebraic Identities
Verified automatically inside `reconstruct_hybrid.py` across all three layers `men ∈ {26, 27, 28}`:
- **3,072 / 3,072 coarse `32×32` cells:** $\sum_{(iw,ib)\subset(cw,cb)} N_0^{(72,1\text{D})}(iw,ib) \equiv N_0^{(32,1\text{D})}(cw,cb)$ **EXACT**!
- **All 3 material layers (`26, 27, 28` men):** $\sum_{m_W+m_B=m,\, g\in 8\times 8} N_0^{(8,2\text{D})}(m_W, m_B, g) \equiv \text{super\_pin\_ord3}[\text{men}]$ **EXACT to the 45th digit** (independently connecting the 7×29-bit-prime CUDA/Metal GPU engines to the 4×61-bit-prime CPU GMP engine!).
- **192 / 192 coarse `8×8` cells:** $\sum N_0^{(8,2\text{D})} \le \sum N_0^{(32,1\text{D})}$ and $\sum N_1^{(8,2\text{D})} \le \sum N_1^{(32,1\text{D})}$ hold everywhere.

---

## 6. Artifacts, Source Files & Exact Reproduction Commands

All artifacts reside in `/Users/computer/checkmate-work/tracks/t09_upper_bound/` (SHA-256 checksums recorded in `SHA256SUMS.txt`):

| Artifact | Role |
|---|---|
| `super_pin.cpp` / `super_pin_ord1.out` / `super_pin_ord3.out` | Stage 1 exact 2D 3-state `K`-ray pin automaton (CPU OpenMP + GMP, 4×61-bit CRT) |
| `q0_1d_pin.cu` / `q0_1d_pin_metal.mm` / `q0_1d_pin_p{0..6}.bin` | Stage 2 Table 1: exact `72×72` 1D `Q0` (`62,208` bytes/prime) |
| `scalar_1d_pin_cpu.cpp` / `scalar_1d_pin.cu` / `scalar_1d_pin_metal.mm` / `s32_1d_pin_p{0..6}.bin` | Stage 2 Table 2: exact `32×32` 1D `Q0 + Q1 (P_pairs)` (`24,576` bytes/prime) |
| `scalar_2d_pin_cpu.cpp` / `s8_2d_pin.cu` / `s8_2d_pin_metal.mm` / `s8_2d_pin_p{0..6}.bin` | Stage 2 Table 3: packed 64-thread exact `8×8` 2D `(mW, mB)` `Q0 + Q1` (`9,216` bytes/prime) |
| `audit_all_mates.py` / `soundness_audit_3110.log` | Complete 3,110-mate real-checkmate soundness verifier |
| `reconstruct_hybrid.py` / `final_7prime_hybrid.log` / `New-Supply-Bounds.csv` | Exact 7-prime CRT reconstructor, cross-table invariant checker, and global scoreboard |
| `SHA256SUMS.txt` | Cryptographic hashes of all 21 `.bin` prime files and both Stage 1 `.out` tables |

### Instant Exact Verification Commands
```bash
# 1. Re-verify all 24,000 exact 7-prime CRT integers, cross-table identities, and final global scoreboard (< 1s):
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t09_upper_bound/reconstruct_hybrid.py

# 2. Re-verify cryptographic integrity of all 23 exact data files:
shasum -a 256 -c /Users/computer/checkmate-work/tracks/t09_upper_bound/SHA256SUMS.txt

# 3. Re-run exhaustive 3-piece brute-force cross-checks & 3,110-mate soundness audit:
/Users/computer/checkmate-work/tracks/t09_upper_bound/super_pin --verify-bf
/Users/computer/checkmate-work/tracks/t09_upper_bound/scalar_1d_pin_cpu --verify-bf
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t09_upper_bound/audit_all_mates.py
```

---

## 7. Next Frontier (How to Push Below `1.0e44`)

Our cell-by-cell diagnostic shows why `112.50e42` remains at `men = 28`: **59.0%** (`66.33e42`) sits inside the single `(Bl, Bd, Q) = (7, 7)` cell (`d8 = (0, 0)`), and within that cell `43.38e42` is the 1D count of `d72 = 0` boards (`2N, 2R, 1Bl, 1Bd, 1Q` on both sides) which has `r72 = 0` (`P_pairs >= 0` unconstrained) and still includes impossible `mW >= 16` or `mB >= 16` splits. Computing `2D` (`mW <= 15, mB <= 15`) on `72×72` `Q0` (or tracking `p_W <= 8, p_B <= 8` pawn counts alongside `2D` `(mW, mB)` on an H100/RTX PRO 6000 once Colab high-tier GPUs provision) would immediately cut `men = 28` from `112.5e42` to `~75–85e42` and push the global per-winner bound toward `~1.1e44` (`~-62%`).
