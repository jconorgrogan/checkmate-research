# R3 — Cold Adversarial Mathematical Referee Report: `M6`, `M5`, and `M7`

**Referee:** R3 (Cold Adversarial Mathematical Referee — Strictly Zero-Computation Pure Hand Verification)  
**Audited Manuscripts:**
1. [m06_top_down_algebraic.md](file:///Users/computer/checkmate-work/reports/math_pincer/m06_top_down_algebraic.md) (`M6`)
2. [m05_axiomatic_consequences.md](file:///Users/computer/checkmate-work/reports/math_pincer/m05_axiomatic_consequences.md) (`M5`)
3. [m07_pawn_geometry_counting.md](file:///Users/computer/checkmate-work/reports/math_pincer/m07_pawn_geometry_counting.md) (`M7`)

---

## Master Verdict Scoreboard

| Paper | Headline Result | Grade | Core Finding |
|---|---|---|---|
| **`M6`** | **Theorem 1** (`a`-Vacancy Dichotomy & King–Queen Asymmetry) | **PATCHABLE MINOR GAP** | Deduction Lemma 1.1 $\implies$ Thm 1 is **VERIFIED**; Lemma 1.1 proof (L77) overlooks off-`a` $P\times P$ + `N×a` + `O×O` (empirically absent in `SA-66`). |
| **`M6`** | **Theorem 2** (`29p/11p`–`28p/6p`–`27p/2p` Exit Basis Dissection) | **PATCHABLE MINOR GAP** | Exact `24`-pair / `20` `e3` / `15` `R` table is **VERIFIED**; L60 falsely claims every surviving `e3` hits $\{a,d,f,h\}$ in $\ge 2$ files (refuted by `bfg, egh, abg, abe`). |
| **`M6`** | **Theorem 3 & §3.1** (Refutation of Slider-Release & 14-Capture Law) | **REFUTED** | **Catastrophic geometry blunder:** M6 forgot the bishop's second diagonal and the queen's file/second diagonal. All 3 "Self-Blocking ($S$)" captures (`b2×Na3, c2×Nb3, g2×Nh3`) admit `KQkq`-safe **5-move odd cycles**! Explicit dual-starter games refute $P^*$ and L122. (Lemma 3.1 and positive closure of $R$ are **VERIFIED** and expand to **10/14** captures.) |
| **`M6`** | **Theorem 4** (Dark-Alphabet Isolation Theorem) | **PATCHABLE MINOR GAP** *(Stronger once patched!)* | Pure $P_8$ 3-case graph proof on $H \cup S$ is **VERIFIED**, but because $S$ is non-dark, the claim that 5 `(5,11)` shapes survive Depth 0 is **FALSE** (too weak): the true Dark Alphabet is $\mathcal{D}_{\text{true}} = H$ alone, closing **100%** of pre-$D$ `(5,11)` exits at Depth 0! |
| **`M6`** | **Theorem 5** (`O-O-O` Rank-1 Queen-Cycle & `O-O` Corridor) | **REFUTED** | **6 distinct chess/logic holes:** non-exhaustive `Qd1` exit split, unexcluded `a5–e1` (`Qd2`) and `e`-file (`Be2`) pins, waiting-move vs. reversible-shuttle fallacy, dropped uncastled-king checks in Part (3), missing `Bf1` capture exceptions, and repeats the `g2/e2` $K_2$ blunder. |
| **`M5`** | **Prop 1.1, Thms 1.2, 1.3** (`M_1, M_2, Z^\pm_{W/D/B}`) | **VERIFIED** | All 8 finite DAG models checked vertex-, edge-, turn-, and minimax-by-hand. |
| **`M5`** | **Theorem 1.4** (Magnitude Spectrum & Extension Blindness) | **PATCHABLE MINOR GAP** | Trivial edge case: when $\sum k_\ell = 0$ (or $m_\ell = W_{\mathcal{G}}(\ell)$ for all $\ell$), adjoined $\{x, \bar{x}\}$ become unlabeled sinks (omit them or put in $\mathcal{T}_D$). |
| **`M5`** | **Theorem 2.1 & Cor 2.2** (Castling-Vampire Conservation) | **PATCHABLE MINOR GAP** | **VERIFIED** in Placement Convention; **Gate-2 bug** in Masked Convention clause (L159): a castling-essential vampire can finish with surviving terminal mask `cr = 0` (castling consumed all rights!), so summing only over surviving terminal masks $\{1..15\}$ drops castling-essential `cr = 0` states. |
| **`M5`** | **Theorems 2.3, 2.8, 2.9, 3.1; Lem 2.5; Prop 2.4** (`K_4`, `C_1, C_2`) | **VERIFIED** | Exact information formulas, 10-piece/6-pawn citadel bound, all 16 $K_4$ subsets & mod-4 law, and clock DAGs `C_1, C_2` fully verified (minor L259 phrasing & explicit $\sigma(M,\mathrm{cr})$ definition nits). |
| **`M5`** | **Theorem 2.7** (All 3 Zero-Castling $\sigma$-Counterexamples) | **VERIFIED** | All 3 games (`17`-ply `9. Nf6#`; `cr=0` `(13,6)`; `29`-ply `15. c3#`) hand-verified ply-by-ply; `Bc1, Bf1` truly seal `{d1, e1}` on `(13,6)` despite empty `a2, h2`. (Harmless typo L249: `Ke4` $\to$ `Kd4`.) |
| **`M7`** | **Theorem 1** (Conservation & Hidden-Replacement Identity) | **VERIFIED** | Exact proof of $p_C + e_C \le 8 \iff m_C + d_{72,C} \le 15$ and $\Delta_C \ge 0$. |
| **`M7`** | **Theorem 2** (Cone-OT, 36-Interval Hall, 1-Lip Dual, Witness) | **VERIFIED** | Exact TU dual integrality, 36-interval proof, and `{b2,c2,c3,d7,e2,f2,g2,h2}` witness ($\mathrm{OT}=4 > 2=\mathrm{EMD}$) fully verified. |
| **`M7`** | **Theorem 3 & Cor 3.1** (Joint Pawn Flow & `t09` Dominance) | **VERIFIED** | All $\omega_f \in \{0,1,2\}$, $\mathcal{F}^{\text{dir}}$, $\Delta=0$ optimality, and `t09` strict dominance exact. (Tiny L18 prose nit: "strictly" $\to$ "weakly" cost-minimizing.) |
| **`M7`** | **Theorem 4** (28-Man $P_8$-Rigidity, Exact `517`, Color Lock) | **VERIFIED** | Unique $P_8$ matching, exact `517 = 1+24+132+360` patterns/pair, uniform promotion-color vectors, $G_W(z)$, and `(6,6)` count `6,298,560,000` all hand-verified. (Minor L233 table slip: `(1,1)` survival is $42/47 = 0.894$, not $42/48 = 0.875$.) |
| **`M7`** | **Theorem 5** (5-Stage Constructive Reachability Sketch) | **REFUTED (as stated for $\mathcal{P}_{\text{route}}$) / PATCHABLE GAP (architecture)** | Static predicate $\mathcal{P}_{\text{route}}$ admits **4 explicit legal-routing counterexamples**: (1) corner-pocket disconnection by $K^* = b8$ + Stage-3 screens isolating `a8`; (2) Stage-3 screens blocking Stage-4 deferred pawn corridors; (3) immovable pawn on `(1,1)` of $C_{12}$ disconnecting `(0,0)` on light-bishop graph; (4) empty-ray blocker shortage & missing $d_{72}\ge 1$/`27p` opening schedule. |
| **`M7`** | **Entropy & Saddle-Point Audit (`P`)** | **VERIFIED (Arithmetic & Gate-4)** | Hand Stirling/saddle-point algebra remarkably accurate and cleanly segregated as `P`. |

---

## 1. Detailed Audit of `M6` (`m06_top_down_algebraic.md`)

### 1.1 Theorem 3 & §3.1 — **REFUTED** (Catastrophic Cross-Diagonal / Queen-File Blunder)

**What M6 claims (L108–L135):**
- §3.1 constructs $P^*$ (`a7×Nb6 + f7×Ne6 + b2×Na3`, tag `Qq`, `nb=5, lp=11`) and claims `Bc1` is trapped on the bipartite edge $K_2 = \{c1, b2\}$ because the pawn on `a3` plugs `c1–b2–a3`, making $m_W \bmod 2$ and $m_B \bmod 2$ strictly invariant so $P^*$ cannot be closed at Depth 0.
- L122 extends this to `a7×Nb6 + h7×Ng6 + b2×Na3 + g2×Nh3` (`n=28, nb=4, lp=8`, full `KQkq`), claiming `Bc1` is trapped on $K_2 = \{c1, b2\}$ and `Bf1` on $K_2 = \{f1, g2\}$.
- The Table (L133) classifies $S = \{b2\times Na3,\; c2\times Nb3,\; g2\times Nh3\}$ as **Self-Blocking ($K_2$)** with **"No"** Depth-0 `KQkq` odd cycle.

**Complete Refutation:**  
M6 treated bishops as moving on only **one** diagonal and treated the queen as moving on only **one** diagonal! On a real chessboard, vacating `b2`, `g2`, or `c2` opens a perpendicular diagonal (and for `Qd1`, the open `c`-file!), yielding **immediate `KQkq`-preserving 5-move odd cycles** with zero checks to `Ke8`:

1. **`b2×Na3` (`Bc1` 5-cycle: `c1 → b2 → c3 → d4 → b2 → c1`):**  
   In `startpos + b2×Na3` (and in $P^*$ itself!), `b2, c3, d4, e5, f6` are **all empty**. `Bc1` is a dark-squared bishop while `Ke8` sits on a light square, so `Bc1` can **never** check `Ke8` from any square.  
   - *White-first legal game to `(startpos + b2×Na3, Black to move, KQkq)` ($m_W = 5, m_B = 4$):*  
     `1. Nf3 Nc6 2. Ng1 Nd4 3. Nf3 Nb5 4. Ng1 Na3 5. bxa3`  
     (Knight path `b8-c6-d4-b5-a3` is 4 legal jumps, zero checks to `Ke1`.)
   - *Black-first legal game to the **exact same** state `(startpos + b2×Na3, Black to move, KQkq)` ($m_W = 10, m_B = 10$):*  
     `1... Nc6 2. Nf3 Nd4 3. Ng1 Nb5 4. Nf3 Na3 5. bxa3 Nh6 6. Ng1 Ng8 7. Bb2 Nh6 8. Bc3 Ng8 9. Bd4 Nh6 10. Bb2 Ng8 11. Bc1`  
     (Counting plies from Black's move 1: B1 `Nc6`, W1 `Nf3`, B2 `Nd4`, W2 `Ng1`, B3 `Nb5`, W3 `Nf3`, B4 `Na3`, W4 `bxa3`, B5 `Nh6`, W5 `Ng1`, B6 `Ng8`, W6 `Bb2`, B7 `Nh6`, W7 `Bc3`, B8 `Ng8`, W8 `Bd4`, B9 `Nh6`, W9 `Bb2`, B10 `Ng8`, W10 `Bc1`. After W10 it is **Black to move**, all pieces match `5. bxa3` identically, full `KQkq` is intact, zero checks occurred.)  
   From this dual-starter hub, replaying `a7×Nb6` and `f7×Ne6` identically reaches **$P^*$** from **both starters under full `KQkq`** (and likewise reaches L122's 28-piece position by running the 5-cycle before `g2×Nh3` while Black still has a knight!). **Both $P^*$ and L122 are completely refuted.**

2. **`g2×Nh3` (`Bf1` 5-cycle: `f1 → g2 → f3 → e4 → g2 → f1`):**  
   Squares `g2, f3, e4` lie on the open `h1–a8` diagonal; none attacks `Ke8` (`e8` diagonals are `e8-a4` and `e8-h5`).  
   - *White-first ($m_W = 5, m_B = 4$):* `1. Nc3 Nf6 2. Nb1 Ne4 3. Nc3 Ng5 4. Nb1 Nh3 5. gxh3` (Black to move, `KQkq`).
   - *Black-first ($m_W = 10, m_B = 10$):* B1 `Nf6`, W1 `Nc3`, B2 `Ne4`, W2 `Nb1`, B3 `Ng5`, W3 `Nc3`, B4 `Nh3`, W4 `gxh3`, B5 `Na6`, W5 `Nb1`, B6 `Nb8`, W6 `Bg2`, B7 `Na6`, W7 `Bf3`, B8 `Nb8`, W8 `Be4`, B9 `Na6`, W9 `Bg2`, B10 `Nb8`, W10 `Bf1` (Black to move, `KQkq`, zero checks).

3. **`c2×Nb3` (`Qd1` 5-cycle: `d1 → c2 → c3 → c4 → c2 → d1`, or `d1 → c2 → d3 → e4 → c2 → d1`):**  
   `Qd1` steps to `c2`, then uses the open `c`-file (`c2, c3, c4` never check `Ke8`).  
   - *Black-first ($m_W = 3, m_B = 3$):* B1 `Na6`, W1 `Nf3`, B2 `Nc5`, W2 `Ng1`, B3 `Nb3`, W3 `cxb3` (Black to move, `KQkq`).
   - *White-first ($m_W = 10, m_B = 9$):* W1 `Nf3`, B1 `Na6`, W2 `Ng1`, B2 `Nc5`, W3 `Nf3`, B3 `Nb3`, W4 `cxb3`, B4 `Nh6`, W5 `Ng1`, B5 `Ng8`, W6 `Qc2`, B6 `Nh6`, W7 `Qc3`, B7 `Ng8`, W8 `Qc4`, B8 `Nh6`, W9 `Qc2`, B9 `Ng8`, W10 `Qd1` (Black to move, `KQkq`, zero checks).

**What survives in Theorem 3:**  
- **Lemma 3.1** (Stepped $P\times N$ parity swap: `x2-x3, x3×Ny4` vs. `x2×Ny3, y3-y4` executed first from `startpos`) is **VERIFIED**.
- **Positive Closure of $R$ + `remove(v)`** is **VERIFIED** (all 7 rays in $R$ are 3-square unobstructed non-checking cycles from `startpos`; minor routing note: if $C_3 \in \{b7\times Nc6, d7\times Nc6\}$ occupies `c6`, corner-knight routing to `a8` must use `b8-a6-c5-a4-b6-a8` instead of `b8-c6-e5-c4-b6-a8`).
- **Corrected 14-Capture Law:** There are **0** self-blocking captures; **10 / 14** home-rank $P\times N$ captures ($R \cup S$) are universal `KQkq`-safe odd-cycle releasers, leaving only the **4** castling-shielded captures $H = \{a2\times b3, f2\times e3, f2\times g3, h2\times g3\}$.

### 1.2 Theorem 4 (Dark-Alphabet Isolation Theorem) — **PATCHABLE MINOR GAP (Stronger Once Patched!)**

- The exhaustive 3-case path-graph isolation proof on $H \cup S$ (L166–L187) is **VERIFIED** by hand (every `H×H×(H∪S)` signature with `lp ≥ 12` indeed isolates an overloaded vertex `b`, `g`, or `h`, and the 5 `(5,11)` shapes `(abf,e), (abf,g), (abh,g), (agh,b), (fgh,e)` project at `27p/2p` to `{a,c,d,e,f}`, closing `b, g, h`).
- **Required Patch:** Because $S$ is refuted as non-dark, M6's scoreboard claims (L16, L209–L221) that those 5 `(5,11)` shapes survive Depth 0 and require Depth-1 `a3-a4`/`h3-h4` closure are **FALSE** (too weak!). With the true Dark Alphabet $\mathcal{D}_{\text{true}} = H$, all three cases of Theorem 4 leave **ONLY** $E = \{a, f, h\}$ with isolated $g \in T$ (`lp ≥ 12`), closing **100% of pre-$D$ `(5,11)` exits at Depth 0**! *(Post-$D$ leaves where pushed pawns genuinely block `c3`/`d4`/`f3`/`e4` still require separate handling, as M6 correctly flags in L205.)*

### 1.3 Theorem 1 & Theorem 2 — **PATCHABLE MINOR GAPS**

- **Theorem 1 (L71–L97):** The deduction from Lemma 1.1 to Theorem 1(1,2,3) — why $P_8 \setminus H = \{b,c,d,e\} \sqcup \{g\}$ kills file `b` on `27p/2p` and all `15/15` `b`-without-`a` sets on `28p/6p` while preserving `g` via `bm=94, tm=18` — is **100% VERIFIED**.  
  *Minor gap in Lemma 1.1 proof (L77):* Claims "without using a $P\times P$ capture that breaks `a` ..., each of $C_1, C_2, C_3$ must empty a distinct file." Logically, a $P\times P$ capture on two *other* files (dropping `nb: 8 → 6`) plus `N×a` (`6 → 5`) plus an `O×O` capture (`5 → 5`) would not break `a` by $P\times P$ yet would not have each capture empty one file. Patch: explicitly exclude $P\times P$ on *any* file (or cite the `SA-66` signature audit directly).
- **Theorem 2 (L43–L64):** All `24` unordered `(E, t)` pairs (`48` oriented shapes), `20` `e3` sets, `5` isolated triples, `3 + 1` `(5,12) tm=bc` shapes, and exact `15` surviving `28p/6p` sets `R` are **VERIFIED**.  
  *Explicit Falsehood (L60):* M6 claims *"every surviving empty-3 set intersects $\{a, d, f, h\}$ in at least 2 files."* **FALSE:** four of the 20 sets in M6's own table — **`bfg`** ($\cap = \{f\}$), **`egh`** ($\cap = \{h\}$), **`abg`** ($\cap = \{a\}$), and **`abe`** ($\cap = \{a\}$) — intersect $\{a, d, f, h\}$ in only **1** file!

### 1.4 Theorem 5 (`O-O-O` Rank-1 Queen-Cycle & `O-O` Corridor Theorem) — **REFUTED**

Theorem 5 (L249–L256) fails on **six independent grounds**:
1. **Non-exhaustive case split in Part (1):** The three bullets omit the common case where `Qd1` exits `d1` by a 1-square step (`d1-d2`) while `Nb1, Bc1` still sit on `b1, c1` (with `c2, e2, d3` occupied), and then moves off `d2` (e.g., `d2-c3`) prior to $P_{\text{pre}}$ without ever making a $\ge 2$-square slide.
2. **Unexcluded pins:** Part (1) excludes only `e`-file pins on `Qe2`, missing diagonal **`a5–e1` pins on `Qd2`** (which block `{c1, d1, d2}`). Part (2) omits **`e`-file pins on `Be2`** (which block `f1-e2-d3-f1`).
3. **Waiting-move vs. reversible-shuttle fallacy:** Executing a 3-cycle or 5-cycle requires Black to execute an **even-length reversible, non-checking, castling-preserving shuttle `u → v → u`** at the exact moment of the cycle ($t_{\text{vac}}$, not necessarily $P_{\text{pre}}$). Having "a legal quiet waiting move" (e.g., an irreversible pawn push) is strictly insufficient!
4. **Dropped uncastled-king check obstruction:** Part (1) Bullet 1 parenthetically admits `d1-c1-b1-d1` fails if an uncastled Black king sits on the `b/c/d`-files or `b1-h7`/`c1-h6` diagonals (and similarly `e2, d3, g2, h3` in Part (2)), yet Part (3) silently drops this from its "exhaustive" obstruction list `(a), (b), (c)`.
5. **Missing `Bf1` capture exceptions in Part (2):** `Bf1` can vacate `f1` by **capturing** on `d3`/`h3` (preventing a quiet 3-cycle!) or be captured after stepping to `e2`/`g2` (not on `f1`).
6. **Repeats the $K_2$ blunder in Part (2):** Even when `h3`/`d3` is plugged, `Bf1` on `g2` still has `f1-g2-f3-e4-g2-f1` and `Bf1` on `e2` still has `f1-e2-f3-g4-e2-f1` whenever those perpendicular diagonals are open.

---

## 2. Detailed Audit of `M5` (`m05_axiomatic_consequences.md`)

`M5` is exceptionally rigorous. Almost every model, identity, and chess counterexample survives ruthless break-testing verbatim.

### 2.1 §1 Models & Hierarchy (Prop 1.1, Thms 1.2–1.4)

- **Proposition 1.1 & Theorem 1.2 (`M_1, M_2`):** **VERIFIED.** All 8 vertices, 6 edges, turn alternations, sink partitions, layer maps, and $\tau$-equivariance check out cleanly.
- **Theorem 1.3 (`Z^+_W, Z^+_D, Z^+_B, Z^-_W, Z^-_D, Z^-_B`):** **VERIFIED.** Every one of the 6 DAGs is acyclic, strictly turn-alternating, $\tau$-equivariant, has exact sink set matching $\mathcal{T}_W \sqcup \mathcal{T}_B \sqcup \mathcal{T}_D$, and realizes its exact stated $(\mathcal{E}_3/\neg\mathcal{E}_1) \times (\text{W/D/B})$ Zermelo value by backward induction.
- **Theorem 1.4 (Magnitude Spectrum & Extension Blindness):** **PATCHABLE MINOR GAP.** Proof works for all $\sum k_\ell \ge 1$ (and $\sum (m_\ell - W_{\mathcal{G}}(\ell)) \ge 1$), but when all $k_\ell = 0$ in (1) (or $m_\ell = W_{\mathcal{G}}(\ell)$ for all $\ell$ in (2)), the adjoined vertices $\{x, \bar{x}\}$ have out-degree $0$ and must be assigned to $\mathcal{T}_D$ (or omitted). Also in (2), if $s_0$ happened to be a draw sink in $\mathcal{G}$, remove $\{s_0, \bar{s}_0\}$ from $\mathcal{T}_D$.

### 2.2 §2.2–§2.3 Conservation, Information & Ply-Horizon Laws

- **Theorem 2.1 & Corollary 2.2 (Castling-Vampire Conservation Laws):** **PATCHABLE MINOR GAP.**
  - Under the **Placement Convention** (partitioning castling-essential mates by the non-empty union of castling types *used* across minimal-castling histories), Theorem 2.1 and Corollary 2.2 are **100% VERIFIED**.
  - **Gate-2 Bug in the Masked-Convention clause (L159):** M5 writes *"or in the masked convention, the terminal surviving rights mask $\mathrm{cr} \in \{1,\dots,15\}$."* **FALSE!** A masked checkmate state $(M, \mathrm{cr}_{\text{term}} = 0)$ can be **castling-essential** (every legal history executes castling, and both sides' remaining castling rights are consumed before checkmate, leaving surviving terminal mask `0`). `SA-19` ($W_0 = B_0$) pairs mates reachable **without castling**, NOT states with terminal mask `cr = 0`! Summing only over surviving terminal masks $\mathrm{cr} \in \{1..15\}$ drops castling-essential `cr = 0` vampires. *Fix:* Define the signature $\mathrm{cr} \neq 0$ by *used* castling types in both conventions.
- **Theorem 2.3 (Starter Information) & Proposition 2.4 (Ply-Horizon Cancellation):** **VERIFIED.** Exact Bayes posteriors give $I(S; Y \mid n,p) = 1 - h_2(W/N)$ and $I(S; M \mid n,p) = 1 - \frac{2P}{N} = \frac{U+V}{W+B}$ bits.

### 2.3 §2.4 Zero-Castling $\sigma$-Counterexamples (Thm 2.7), Citadel Bound (Thm 2.8) & $K_4$ Algebra (Thm 2.9)

- **Lemma 2.5 & Corollary 2.6:** **VERIFIED.** $\sigma$ has no fixed file ($2f \neq 9$), so the unique White king proves $\sigma(M) \neq M$, making $K_4 = \langle \tau, \sigma \rangle$ act freely. *(Minor polish: explicitly state $\sigma(M, \mathrm{cr}) := (\sigma M, \mathrm{cr})$ on masked states.)*
- **Theorem 2.7 — ALL THREE ZERO-CASTLING $\sigma$-COUNTEREXAMPLES VERIFIED PLY-BY-PLY:**
  1. **Counterexample 1 ($n=32, p=16$, `1. Nh3 e5 2. Nf4 g5 3. Nd5 d6 4. Nc3 Be6 5. Nb1 Na6 6. Nc3 Qd7 7. Nb1 Ne7 8. Nc3 Rd8 9. Nf6#`):**  
     All 17 plies strictly legal; zero captures; zero castling; zero repetitions (Black's position changes on every move 1–8); halfmove clock $= 17 - 6 = 11 \le 150$. `Ke8` is checked by `Nf6`, all 5 neighbor squares (`Rd8, Qd7, Ne7, f7, Bf8`) are blocked by Black, and **zero** Black pieces attack `f6` (`Be6` is light-squared vs. dark `f6`; `Bf8` same file; `Qd7` knight's move away; `Ne7` diagonally adjacent; `e7, g7` pawns advanced to `e5, g5`). In $\sigma(M_1)$, `a2..h2` never moved, sealing `Bc1` (exits `b2, d2`) and `Bf1` (exits `e2, g2`), hermetically sealing `{d1, e1}` so `Qd1, Ke1` can never become `Kd1, Qe1`. **VERIFIED.**
  2. **Counterexample 2 ($n=13, p=6$, zero-castling AND `cr = 0`):**  
     Board $M_2$: White `Bc1, Qd1, Ke1, Bf1, b2..g2, Rg7, Rh8` vs. Black `Ka8`. Reachable with zero castling and `cr = 0` (`a2, h2` pushed and captured, `Ra1, Rh1` leave `a1, h1` revoking `K, Q`, `Ke8` moves revoking `k, q`, `Rg7, Rh6` vs `Kb8` $\to$ `Kb8-a8 Rh6-h8#`).  
     *Adversarial break-test on empty `a2, h2` in $\sigma(M_2)$:* Although `a2` and `h2` are empty, all six pawns `b2..g2` sit on rank 2 and can never have moved. The **only** diagonal neighbors of `c1` are `b2, d2` (permanently occupied by unmoved White pawns) and pawns cannot promote on rank 1, so `Bc1` never left `c1` and could never be replaced there; symmetrically `e2, g2` permanently seal `Bf1` on `f1`. Thus `{c1, c2, d2, e2, f2, f1}` hermetically seals `{d1, e1}` from move 0 to mate — blocking `Ke1`/`Qd1` from reaching `b1/g1`! Even if a Black knight jumped in and captured `Qd1` so `Ke1` stepped to `d1`, no promoted White Queen can ever jump into `e1` over `{c1, c2, d2, e2, f2, f1}`. Thus $\sigma(M_2)$ is **100% unreachable**. **VERIFIED.**
  3. **Counterexample 3 ($n=32, p=16$, `15. c3#` dynamic unlock):**  
     All 29 plies legal (`1. Na3 e5 2. Nb1 e4 3. Na3 d5 4. Nb1 c5 5. Na3 c4 6. Nb1 Ke7 7. Na3 Kd6 8. Nb1 Kc5 9. Na3 Kd4 10. Nb1 Na6 11. Na3 Nc5 12. Nb1 Nf6 13. Na3 Ng4 14. Nb1 Ne5 15. c3#`): zero collisions on `c5`/`e5`, `Na3` never checks `Kc5` (`a3-c5` is diagonal) or `Kd4`, zero repetitions, max clock $18 \le 150$. At `15. c3#`, `Kd4` has 5 neighbors blocked by Black (`Nc5, d5, Ne5, c4, e4`), `c3` defended by `b2, d2`, `d3` by `e2`, `e3` by `d2, f2`, and no Black piece attacks `c3` (no EP on 1-step `c2-c3`). In $\sigma(M_3)$ (`f2` empty, `f3` pawn checking `Ke4`), zero captures occurred and `f3` cannot have been checking `Ke4` prior to White's move, forcing the **unique** last move `f2-f3#` from a full rank-2 sealed `Kd1, Qe1` citadel — unreachable. **VERIFIED.** *(Harmless typo L249: "`Ke4` was not in check before `15. c3#`" should read `Kd4`.)*
- **Theorem 2.8 (Minimum Static `KQ`-Citadel = 10 Pieces, 6 Pawns & Low-Material Parity):** **VERIFIED.** Checked that `c2` truly is required (`Qd1-c2` is diagonal, allowing `Qd1-c2-c3` escape), all 3 zone counts (`≥ 3 + 2 + 3 + 2 = 10` pieces, `≥ 2 + 2 + 2 = 6` pawns), the exact 11-move `f2-f3` swap and `b2-b3` swap, and `278,552,825 - 278,509,456 = 43,369` (odd). *(Tiny phrasing polish L259: "starting square" rather than "$\sigma$-reflected square" for the unmoved $\sigma$-symmetric pieces.)*
- **Theorem 2.9 ($K_4$ Orbit Algebra & Mod-4 Identity):** **VERIFIED.** All $2^4 = 16$ subsets / 9 non-empty orbit types, all 5 algebraic identities, the $S_{1,W} = S_{3,B} = 1$ separation of $|A_W|$ from $|A_B|$ under $\mathcal{E}_2$, and the 5-piece mod-4 verification (`557,018,912 ≡ 0`, `557,105,650 ≡ 2 mod 4`) are exact.
- **Theorem 3.1 (`C_1, C_2` Clock-Bounded Incomparability) & §3 Open-Problem Audit:** **VERIFIED.** Both $C_1$ ($Q_{\max}=3$: $w$ at 1 ply, $\bar{w}$ at 4 plies) and $C_2$ ($Q_{\max}=2$: $w, \bar{w}$ at $\le 2$ plies, $w'$ at 3 plies) are exact, as is the disjoint-path construction for retrograde depth $D$.

---

## 3. Detailed Audit of `M7` (`m07_pawn_geometry_counting.md`)

### 3.1 Theorems 1, 2, 3, and 4 — ALL **VERIFIED**

- **Theorem 1 (Conservation & Hidden-Replacement Identity):** **VERIFIED.** Exact identities $u_{C,t} - e_{C,t} = (I_t - s_{C,t}) - d_{C,t} \ge 0$, $k_{C,\text{pawn}} = k_C - d_{72,C} - \Delta_C = 8 - p_C - e_C - \Delta_C \ge 0$, and $p_C + e_C \le 8 \iff m_C + d_{72,C} \le 15$.
- **Theorem 2 (Single-Color Cone-OT, 36-Interval Convex Hall, 1-Lipschitz Dual & Strict Separation Witness):** **VERIFIED.**
  - Square-color parity (`a1=(0,1)` dark, `a8=(0,8)` light, $\mathcal{L}_8 = \{0,2,4,6\}$, $\mathcal{L}_1 = \{1,3,5,7\}$) and promotion-cost formulas exact.
  - 36-interval Convex Hall proof via maximal contiguous components $N(S) = I_1 \sqcup \dots \sqcup I_m$ exact.
  - Kantorovich-Rubinstein dual tightening ($\tilde{\alpha}_f = \min_g(\beta_g + |f-g|)$, setting $u = \tilde{\alpha}$) exact, and integer optimality holds because the bipartite $K_{8,8}$ constraint matrix is totally unimodular and the $c$-transform preserves integrality.
  - **Witness $W_P = \{b2, c2, c3, d7, e2, f2, g2, h2\}$ verified by hand:** Unconstrained EMD matches `c3 → a` (2) and `d7 → d` (0), dual $u = (0,1,2,1,0,0,0,0)$ certifies $\mathrm{EMD}_W = \mathbf{2}$. Under cones, the six rank-2 pawns lock $\{b,c,e,f,g,h\}$; `c3` has cone $A_W(2,3) = \{b,c,d\}$ (excluding `a`!), forcing $\phi(c3) = d$ (cost `1`), leaving only `a` for `d7` ($\phi(d7) = a$, cost `3`), giving exact cone-OT $= 1 + 3 = \mathbf{4} > 2$.
- **Theorem 3 & Corollary 3.1 (Joint Two-Color Pawn Flow, Zero-$\Delta$ Optimality & Strict Dominance over `t09`):** **VERIFIED.**
  - All cases of $\omega_f \in \{0,1,2\}$ (including same-parity bishop promotions forcing even $\kappa$), directed sets $\mathcal{F}_W^{\text{dir}}, \mathcal{F}_B^{\text{dir}}$ (where $s_f \in \{6,7\} \implies \kappa(b_f) \le 1$ and even $\implies \kappa(b_f) = 0$), $\Delta_W = \Delta_B = 0$ optimality (replacing $H \to \mathrm{Cap}$ keeps $\lambda=0$, increases $\chi: 0\to 1$, and drops $\omega_f \to 0$), and $Q_f \ge 1 - \mathrm{Opp}(f)$ yielding $U_{\text{files}} \ge d_{72,W} + d_{72,B} - (2c - 8)$ are 100% rigorous. *(Tiny prose nit in L18: "strictly cost-minimizing" should read "weakly cost-minimizing", matching Theorem 3(2).)*
- **Theorem 4 (28-Man $P_8$-Rigidity, Exact `517` Patterns & Uniform Promotion-Color Lock):** **VERIFIED.**
  - Pigeonhole saturation $8 \le (k_{W,\text{pawn}} + k_{B,\text{pawn}}) + (\kappa_W + \kappa_B) \le 4 + 4 = 8$ forces $\Delta_W = \Delta_B = 0$, zero officer captures, and $\chi + \kappa = 1$ on every file. On $f \in K$ and $g \in C$, the immobile opposing pawn deadlocks promotion before capture/exit, forcing all 4 captures to be unpromoted adjacent pawn-captures-pawn (including EP), which form the unique perfect matching $\{\{a,b\},\{c,d\},\{e,f\},\{g,h\}\}$ of $P_8$.
  - **Exact count `517` verified by hand:** $3^{12} = 531{,}441$. For Code 0 ($w_{2j}\times b_{2j+1}$), any rank pair $2 \le r_{\text{low}} < r_{\text{high}} \le 7$ on file $2j+1$ is reachable ($w_{2j+1}$ at $r_{\text{low}}$, $w_{2j}$ captures $b_{2j+1}$ at $r_{\text{high}} \ge 3$), and a single surviving White pawn on rank 2 is valid (when $w_{2j}$ promoted), giving $(1 + 6 + \binom{6}{2})(1 + 6) = 22 \times 7 = 154$ per code. Taking the exact disjoint union over all 4 codes by pawn count: $1$ (0p) $+ 4 \cdot 6$ (1p) $+ (4 \cdot 15 + 2 \cdot 36)$ (2p) $+ 4 \cdot 90$ (3p) $= 1 + 24 + 132 + 360 = \mathbf{517}$.
  - **Uniform promotion-square color lock verified by hand:** File $2j$ (even) is Light on rank 8, Dark on rank 1; file $2j+1$ (odd) is Dark on rank 8, Light on rank 1. Thus Code 0 $\to (0,2,0,1)$ Dark, Code 1 $\to (2,0,1,0)$ Light, Code 2 $\to (1,0,2,0)$ Light, Code 3 $\to (0,1,0,2)$ Dark, proving all 6 bishop inequalities verbatim.
  - **Polynomial $G_W(z)$ and exact `(6,6)` count verified by hand:** $(1+6z+15z^2)^2(1+6z)^2 = 1 + 24z + 246z^2 + 1404z^3 + 4761z^4 + 9180z^5 + 8100z^6$; $96 \times 8100^2 = \mathbf{6{,}298{,}560{,}000}$, divided by $\binom{48}{6}\binom{42}{6} = 12{,}271{,}512 \times 5{,}245{,}786 = 6.437 \times 10^{13}$ equals $9.784 \times 10^{-5}$ ($10{,}220\times$).
  - *(Minor arithmetic slip in §1.5 Table L233: for $(p_W, p_B) = (1,1)$, $N_{\text{free}} = 48 \times 47 = 2{,}256$, and legal pairs $= 48 \times 42 = 2{,}016$, so exact survival is $42/47 = \mathbf{0.8936}$ [$1.12\times$], not $42/48 = 0.875$ [$1.14\times$].)*

### 3.2 Theorem 5 (Constructive Reachability Sketch for $\mathcal{F}_{\text{next}}$) — **REFUTED AS STATED FOR $\mathcal{P}_{\text{route}}$ / PATCHABLE ARCHITECTURE**

M7 candidly labels Theorem 5 a `Proof Sketch`, not a completed certificate. However, the static predicate $\mathcal{P}_{\text{supply}} \land \mathcal{P}_{\text{mate}} \land \mathcal{P}_{\text{route}}$ (L323–L330) is **strictly too permissive** — explicit legal checkmate boards satisfy all three predicates yet **break the 5-stage algorithm** in four distinct ways:

1. **Counterexample 1 — Corner-Pocket Disconnection After Stages 2–3 (Breaks Tier $\mathcal{F}_1$!):**  
   Let $K^* = b8$ (an edge square explicitly included in Tier $\mathcal{F}_1$!), place a Light-squared Bishop (or Rook/Queen) on **`a8`**, and place Stage-3 ray-screen pieces on **`a7`** and **`b7`** (both immediate ray screens around $K^* = b8$). After Stage 2 puts Black's king on `b8` and Stage 3 locks `a7` and `b7`, square **`a8` has ZERO empty neighbors** on the Rook, Light-Bishop, or Queen graphs! Thus Stage 4's claim that reverse-BFS peeling maintains connectivity on all three slider graphs after Stage 3 is **FALSE** — no slider can ever enter `a8` in Stage 4!  
   *Patch:* Peel any corner pocket sealed by $K^*$ (or $L^*$) + its adjacent screens **before** walking the king onto $K^*$/$L^*$, or restrict $\mathcal{P}_{\text{route}}$ so $\{K^*, L^*, \text{screens}\}$ never disconnects the slider graphs.
2. **Counterexample 2 — Stage-3 Ray Screens Blocking Stage-4 Deferred Pawn Corridors:**  
   Stage 4 holds surviving pawns on ranks `2/3/6/7` for mid-Stage-4 FIDE 75-move resets, noting only *"filling squares behind a pawn only after it vacates them"* (L342). It overlooks **squares in front of a pawn**: if a Stage-3 ray screen for $K^*$ or $L^*$ sits at `(f, r')` between a deferred White pawn's waiting square and its target `(f, r_{\text{target}})` ($r' < r_{\text{target}}$), the locked screen permanently blocks the pawn!  
   *Patch:* Push corridor-colliding pawns before Stage 3, and require $R_{\text{push}} \ge 4$ to count only pushes on corridors disjoint from Stage-3 screens.
3. **Counterexample 3 — Surviving Pawns Inside $C_{12}$ Disconnecting the $3\times 4$ Core:**  
   $\mathcal{P}_{\text{route}}$ (L330) restricts only piece count ($\le 6$) and bishop colors ($\le 3$ Light, $\le 3$ Dark) inside $C_{12}$, allowing surviving pawns inside $C_{12}$. An immovable pawn at interior square `(1,1)` of the $3 \times 4$ core $C_{12}$ cuts corner `(0,0)` completely off from the other 4 Light squares of $C_{12}$ on the Light-bishop graph, breaking Stage 4's reconfiguration guarantee!  
   *Patch:* Forbid surviving pawns inside $C_{12}$ (or restrict them to non-cut-vertex border squares).
4. **Counterexample 4 — Empty-Ray Blocker Shortage, `u_src` Reachability, & Missing $d_{72} \ge 1$ Opening:**  
   Boards with $\ge 5$ completely empty rays from $K^*, L^*$ can exceed available non-checking temporary blockers whose final target squares lie inside $C_{12}$ (and whose escape paths into $C_{12}$ remain unobstructed after peeling the 48 outer squares); Stage 4 also needs at least one non-pawn/non-knight slider reserved for $C_{12}$ (or Stage-2 odd-cycle parity) in case all surviving pawns lack double-push options; and Stage 1's reference to `t08`'s 4-Box opening covers only `28p` ($d_{72} = 0$), requiring an explicit modified opening for $d_{72} = 1$ and `27p` ($c = 5$).

### 3.3 M7 Entropy & Saddle-Point Estimates (`P`) — **VERIFIED (Internal Arithmetic & Gate-4 Discipline)**

All key hand calculations check out to remarkable precision (`3,612` king pairs, $N_{\text{uncon},28} \approx 1.83 \times 10^{46}$, $\sum_{k=11}^{15}\binom{26}{k}2^{-26} = 45{,}168{,}320 / 67{,}108{,}864 = 0.6731$, $\frac{\binom{62}{26}}{\binom{56}{22}}8^3 = 97.9 \times 512 = 5.01 \times 10^4$, $(5/4)^{20} = 86.7$, $p^*_{\text{free}} = 598/147 = 4.07$), and M7 rigorously segregates `P` estimates from `T` theorems in Part 3. Tightening $\mathcal{P}_{\text{route}}$ to fix Theorem 5's 4 holes will shave a modest factor ($\sim 2\text{--}5\times$) off L2/L3 without altering the qualitative `10^{40}–10^{42}` architectural conclusion.
