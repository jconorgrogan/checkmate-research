# Bottom-Up Sparse-Board Pairing & Parity-Cage Theory for $W(n, p) = B(n, p)$

**Role:** M1 — Bottom-Up Sparse-Board Pairing Theorist (Pure Mathematics, Zero Computation)  
**Scope:** Standard legal chess move graph $\mathcal{G}$ on states $(B, \mathrm{stm}, \mathrm{cr}, \mathrm{ep})$ with castling, promotion, and en passant enforced (both FIDE strict-EP and raw-FEN pseudo-EP tracked explicitly).

---

## 0. Executive Gate-4 Ledger (Strict Proved / Conditional / Blocked Separation)

| Status | Exact Mathematical Statement | Scope & Dependencies |
| :--- | :--- | :--- |
| **100% PROVED (Zero Gaps, Self-Contained)** | **Theorem 1 (Symmetry & Forward-Closure Pairing):** $\mathcal{H} := \mathrm{Reach}(\mathrm{startpos}_W) \cap \mathrm{Reach}(\mathrm{startpos}_B)$ is $\Phi$-invariant and forward-closed; $\mathcal{S} \cap \mathrm{Reach}(\mathrm{startpos}_W) \subseteq \mathcal{H}$ forces $W(\mathcal{S}) = B(\mathcal{S})$ via pointwise bijection $\Phi$. | All $(n, p)$, both EP conventions. |
| **100% PROVED (Zero Gaps, Self-Contained)** | **Theorem 2 (92-State `KQkq`-Preserving Hub Atlas):** Explicit square-by-square verified paths place all 20 single-step hub-pawn states ($f \in \{b,c,d,e,g\}$), all 32 double-push EP-cleared states (all 8 files $a$–$h$), all 8 single-knight-removal states ($H_{-N}$, keeping all 16 pawns unmoved), and all 32 single-pawn-removal states ($H_{-x}$, all 16 pawns) into $\mathcal{H}$ with `cr = KQkq` intact. | `cr = KQkq`, both `stm ∈ {W, B}`. |
| **100% PROVED (Zero Gaps, Self-Contained)** | **Theorem 3 (Witness-Game Interception Theorems 3A–3C):** (3A) Exact Phantom-Removal Replay Lemma (only 2 failure modes in chess); (3B) every reachable position with $p \le 15$ — and every reachable checkmate regardless of $(n,p,\mathrm{cr})$ — with a knight-only witness lies in $\mathcal{H}$; (3C) every game enters $\mathcal{H}$ at or before its first non-knight move $t_1$ unless $m_{t_1}$ lies in the 14-move cage alphabet $\mathcal{A}_{\mathrm{cage}}$ (or its Black mirror) with zero prior pawn or $N\times N$ captures. | All $(n, p, \mathrm{cr})$; uses hand-verified 2-vertex-connectivity of $G_W = \{a3..h6\}\setminus\{d6,f6\}$. |
| **100% PROVED (Zero Gaps, Self-Contained)** | **Theorem 4A ($n \le 3$ Complete Unconditional Pairing):** $W(2,0)=B(2,0)=0$, $W(3,1)=B(3,1)=0$, and $W(3,0)=B(3,0)$ for all $\mathrm{cr},\mathrm{ep}$, proved 100% from scratch (zero reliance on external `cr = 0` theorem). | $n \in \{2, 3\}$, all $p, \mathrm{cr}, \mathrm{ep}$. |
| **100% PROVED (Zero Gaps, Self-Contained)** | **Theorem 4B ($n = 4$ Complete Castling-Enabled Classification & Pairing):** $W_{\mathrm{cr}\neq 0}(4,p)=B_{\mathrm{cr}\neq 0}(4,p)=0$ for all $p \ge 1$, and $W_{\mathrm{cr}\neq 0}(4,0)=B_{\mathrm{cr}\neq 0}(4,0)=22$ (exact classification of all 22 mates + 22 $\Phi$-mirrors, all constructed from $B_{\mathrm{core}} \in \mathcal{H}$). | $n = 4$, all $p$, $\mathrm{cr}\neq 0$. |
| **100% PROVED (Uses Known `cr = 0` Theorem)** | **Corollary 4B′ ($n \le 4$ Complete Pairing):** Combining Theorem 4B with the previously proved unconditional `cr = 0` equality $W_0(n,p) = B_0(n,p)$ gives $W(n,p) = B(n,p)$ for all $n \le 4$ and all $p$. | $n \le 4$, all $p, \mathrm{cr}, \mathrm{ep}$. |
| **100% PROVED (Zero Gaps, Self-Contained)** | **Theorem 4C ($n = 5$ Multi-Castling Classification & Castling Thresholds):** $W_{|\mathrm{cr}|\ge 2}(5,p)=B_{|\mathrm{cr}|\ge 2}(5,p)=0$ for $p \ge 1$, and $W_{|\mathrm{cr}|\ge 2}(5,0)=B_{|\mathrm{cr}|\ge 2}(5,0)=7$ (3 with `kq`, 4 with `KQ`, 0 cross-side, 0 with $|\mathrm{cr}|\ge 3$). Exact minimum $n$ for castling checkmates: $|\mathrm{cr}|\ge 1 \Rightarrow n\ge 4$; same-side $|\mathrm{cr}|=2 \Rightarrow n\ge 5$; cross-side $\Rightarrow n\ge 6$; `KQkq` $\Rightarrow n\ge 8$. | $n = 5$ ($|\mathrm{cr}|\ge 2$); exact sharp thresholds up to $n=8$. |
| **100% PROVED (Exact Counterexamples)** | **Theorem 5 (Non-Hub Parity-Cage Obstructions):** Concrete hand-verified states in $\mathrm{Reach}(\mathrm{startpos}_W) \setminus \mathrm{Reach}(\mathrm{startpos}_B)$ down to $n=28, p=16, \mathrm{cr}=0$ (`P_trap_cr0`), plus pseudo-EP non-hub `1. e4`, proving naive parity-flipping and `cr = 0 => H` claims are false. | Exact obstructions to naive rerouting. |
| **CONDITIONAL (Open Conjecture)** | **Conditional Bridge (BCEL $\implies p \le 15$ and $n \le 17$):** If the *Bipartite-Cage Escape Lemma* (BCEL, Section 6) holds for all exits from the 16-pawn bipartite cage $\mathcal{L}$, then $W(n,p) = B(n,p)$ holds for **all $p \le 15$** (hence **all $n \le 17$** and all $n \le 31$ with $p \le 15$). | Missing lemma: full multi-move exit analysis from $\mathcal{L}$ (beyond first move $t_1$ proved in Theorem 3C). |
| **BLOCKED (Direct Bottom-Up Walls)** | **Sharpest Minimal Obstructions Blocking Naive Direct Synthesis:** (1) $n=3$ stalemate-mirror predecessor trap; (2) $n=4$ non-4-piece capture-blocker mate (`wK e1, wR a1, wQ a7, bK a8`) & frozen castling waiting-move deadlock (`cr = q`); (3) $n=5, |\mathrm{cr}|=1$ combinatorial explosion + double-check cross-checkmates & pinned-interposition mates; (4) $n \ge 6, p \ge 2$ locked pawn structures (doubled `e2/e3`, `2K+6P` rank-7 deadlocks, promoted trapped bishops) reducing direct synthesis to general chess retrograde reachability. | Exact barriers to pushing direct constructive $n^*$ past $n=4$ ($n=5$ for $|\mathrm{cr}|\ge 2$). |

---

## 1. Exact State Space, Vertical Involution, and Forward-Closure Criterion

### 1.1 Formal State Space
A legal chess state is a 4-tuple $P = (B, \mathrm{stm}, \mathrm{cr}, \mathrm{ep})$ where:
- $B : \{a..h\} \times \{1..8\} \to \{\varnothing\} \cup (\{W,B\} \times \{K,Q,R,B,N,P\})$ is the board placement, with total piece count $n(P) \in \{2,\dots,32\}$ (including both kings and all pawns) and total pawn count $p(P) \in \{0,\dots,16\}$;
- $\mathrm{stm} \in \{W, B\}$ is the side to move;
- $\mathrm{cr} \subseteq \{K, Q, k, q\}$ is the set of remaining castling rights;
- $\mathrm{ep} \in \{\mathrm{None}\} \cup \{a3..h3, a6..h6\}$ is the en passant target square. We track **both** FIDE strict-EP (set iff a legal en passant capture exists in $P$, hence always $\mathrm{None}$ in any checkmate) and raw-FEN pseudo-EP (set whenever the immediately preceding move was a two-square pawn advance).

Let $\mathrm{startpos}_W = (B_0, W, KQkq, \mathrm{None})$ denote the standard chess starting position, and let $\mathrm{startpos}_B = (B_0, B, KQkq, \mathrm{None})$ denote the identical board and castling rights with Black to move. Write $P \to Q$ if $Q$ is obtained from $P$ by one legal chess ply, and $P \to^* Q$ for the reflexive-transitive closure. Let $\mathrm{Reach}(P_0) := \{Q : P_0 \to^* Q\}$.

Define the **vertical color-flip involution** $\Phi$ on states by:
- reflecting every square vertically $(f, r) \mapsto (f, 9-r)$ while preserving files $a..h$;
- swapping piece colors $W \leftrightarrow B$;
- swapping side to move $\mathrm{stm}: W \leftrightarrow B$;
- swapping castling rights $K \leftrightarrow k$ and $Q \leftrightarrow q$;
- reflecting $\mathrm{ep}: (f, 3) \leftrightarrow (f, 6)$ and $\mathrm{None} \mapsto \mathrm{None}$.

For any state $P = (B, \mathrm{stm}, \mathrm{cr}, \mathrm{ep})$, also define the **turn-flip** $\mathrm{flip\_stm}(P) := (B, \neg \mathrm{stm}, \mathrm{cr}, \mathrm{None})$.

### 1.2 Theorem 1 (Symmetry & Forward-Closure Pairing Principle)
Define the **biparity set**:
$$\mathcal{H} := \mathrm{Reach}(\mathrm{startpos}_W) \cap \mathrm{Reach}(\mathrm{startpos}_B).$$

**Proof of Core Properties:**
1. **Exact Equivariance of $\Phi$:** Every rule of chess (piece movement, pawn direction $+1$ vs $-1$, home ranks $2$ vs $7$, promotion ranks $8$ vs $1$, castling squares $e1/a1/h1$ vs $e8/a8/h8$, en passant geometry under either EP convention, check, and checkmate) commutes with $\Phi$. Thus $P \to Q \iff \Phi(P) \to \Phi(Q)$, and since $\Phi(\mathrm{startpos}_W) = \mathrm{startpos}_B$ and $\Phi^2 = \mathrm{id}$,
   $$P \in \mathrm{Reach}(\mathrm{startpos}_W) \iff \Phi(P) \in \mathrm{Reach}(\mathrm{startpos}_B), \qquad \Phi(P) \in \mathrm{Reach}(\mathrm{startpos}_W) \iff P \in \mathrm{Reach}(\mathrm{startpos}_B).$$
2. **$\Phi$-Invariance and Forward Closure of $\mathcal{H}$:** If $P \in \mathcal{H}$, then $P \in \mathrm{Reach}(\mathrm{startpos}_W)$ and $P \in \mathrm{Reach}(\mathrm{startpos}_B)$, so $\Phi(P) \in \mathrm{Reach}(\mathrm{startpos}_B) \cap \mathrm{Reach}(\mathrm{startpos}_W) = \mathcal{H}$. If $P \in \mathcal{H}$ and $P \to^* Q$, then by transitivity $\mathrm{startpos}_W \to^* P \to^* Q$ and $\mathrm{startpos}_B \to^* P \to^* Q$, so $Q \in \mathcal{H}$.
3. **Pointwise Pairing Criterion:** Let $\mathcal{S}$ be any $\Phi$-invariant set of states (in particular, the set $\mathcal{M}(n, p)$ of all checkmate positions with $n$ pieces and $p$ pawns). If $\mathcal{S} \cap \mathrm{Reach}(\mathrm{startpos}_W) \subseteq \mathcal{H}$, then for every $M \in \mathcal{S} \cap \mathrm{Reach}(\mathrm{startpos}_W)$ we have $M \in \mathrm{Reach}(\mathrm{startpos}_B)$, hence $\Phi(M) \in \mathcal{S} \cap \mathrm{Reach}(\mathrm{startpos}_W)$. Because $\Phi$ is an involution swapping $\mathrm{stm} = W$ and $\mathrm{stm} = B$ and preserving $(n, p)$ and the checkmate predicate, $\Phi$ restricts to an exact bijection between White-to-move and Black-to-move reachable checkmates in $\mathcal{S}$. Hence $W(n, p) = B(n, p)$. $\blacksquare$

*(Convention note: Since $\Phi$ is a bijection between White-to-move and Black-to-move checkmates, $W(n,p)=B(n,p)$ is invariant under whether $W(n,p)$ counts checkmates delivered by White or against White. Throughout, we take WLOG Black to move and checkmated when analyzing individual mates.)*

**Parity Arithmetic Lemma:** In any legal game starting from $\mathrm{startpos}_W$ with $m_W$ White plies and $m_B$ Black plies, $\mathrm{stm} = W \iff m_W = m_B$ and $\mathrm{stm} = B \iff m_W = m_B + 1$. In any legal game starting from $\mathrm{startpos}_B$, $\mathrm{stm} = B \iff m_B = m_W$ and $\mathrm{stm} = W \iff m_B = m_W + 1$.

---

## 2. Theorem 2: The 92-State `KQkq`-Preserving Biparity Hub Atlas

Every move sequence below has been checked square-by-square for piece coordinates, unobstructed paths, zero accidental checks, untouched castling rights `KQkq`, and exact `ep = None`. Square color convention: $a1 = (1,1)$ is **dark** ($f+r$ even = dark; $f+r$ odd = light). Thus $b1, g8$ are light and $g1, b8$ are dark.

### 2.1 Family 1: The 10 Single-Step Hub-Pawn Openings (20 States)
Let $S_{10} := \{b2, c2, d2, e2, g2, b7, c7, d7, e7, g7\}$.

**Proposition 2.1:** For every $f \in \{b, c, d, e, g\}$ and both $\mathrm{stm} \in \{W, B\}$,
$$(B_0 + f2{\to}f3,\ \mathrm{stm},\ KQkq,\ \mathrm{None}) \in \mathcal{H} \quad \text{and} \quad (B_0 + f7{\to}f6,\ \mathrm{stm},\ KQkq,\ \mathrm{None}) \in \mathcal{H}.$$

**Proof (Square-by-Square Verification for White; Black follows by $\Phi$):**
For each $f \in \{b,c,d,e,g\}$, let $(T_1, T_2, T_3)$ be the 3-ply triangulation of the freed back-rank slider:
- $f = b$: `Ba3`, `Bb2`, `Bc1` (uses empty $b2, a3$; `a3` diagonal $a3$–$f8$ blocked by $e7$, no check).
- $f = c$: `Qb3`, `Qc2`, `Qd1` (uses empty $c2, b3$; `b3` diagonals/file blocked by $b7, f7$, no check).
- $f = d$: `Be3`, `Bd2`, `Bc1` (uses empty $d2, e3$; `e3` diagonals end at $h6, a7$, no check).
- $f = e$: `Bd3`, `Be2`, `Bf1` (uses empty $e2, d3$; `d3` diagonals end at $a6, h7$, no check).
- $f = g$: `Bh3`, `Bg2`, `Bf1` (uses empty $g2, h3$; `h3` diagonal $h3$–$c8$ blocked by $d7$, no check).

Then:
- **To $\mathrm{stm} = B$ from $\mathrm{startpos}_W$:** `1. f3` ($m_W=1, m_B=0$).
- **To $\mathrm{stm} = B$ from $\mathrm{startpos}_B$:** `1... Nf6 2. f3 Ng8 3. T1 Nf6 4. T2 Ng8 5. T3` ($m_B=4, m_W=4$, none of $T_i$ lands on $f6$ or checks $e8$).
- **To $\mathrm{stm} = W$ from $\mathrm{startpos}_B$:** `1... Nf6 2. f3 Ng8` ($m_B=2, m_W=1$).
- **To $\mathrm{stm} = W$ from $\mathrm{startpos}_W$:** `1. f3 Nf6 2. T1 Ng8 3. T2 Nf6 4. T3 Ng8` ($m_W=4, m_B=4$).

In every case $ep = \mathrm{None}$ and no king or rook moves, preserving `KQkq`. $\blacksquare$

### 2.2 Family 2: All 16 Double-Push EP-Cleared Hubs (32 States — All 8 Files!)
**Proposition 2.2:** For **every** file $x \in \{a, b, c, d, e, f, g, h\}$ (including $a, f, h$!) and both $\mathrm{stm} \in \{W, B\}$,
$$(B_0 + x2{\to}x4,\ \mathrm{stm},\ KQkq,\ \mathrm{None}) \in \mathcal{H} \quad \text{and} \quad (B_0 + x7{\to}x5,\ \mathrm{stm},\ KQkq,\ \mathrm{None}) \in \mathcal{H}.$$

**Proof (for White; Black follows by $\Phi$):**
No slider moves are required; parity flips via 1-ply `x2-x4` versus 2-ply `x2-x3-x4`.
- **To $\mathrm{stm} = W$ from $\mathrm{startpos}_W$:** `1. x3 Nf6 2. x4 Ng8` ($m_W=2, m_B=2$, `ep = None`).
- **To $\mathrm{stm} = W$ from $\mathrm{startpos}_B$:** `1... Nf6 2. x4 Ng8` ($m_B=2, m_W=1$; `2. x4` sets `ep = x3`, then `2... Ng8` clears `ep` to `None`).
- **To $\mathrm{stm} = B$ from $\mathrm{startpos}_B$:** `1... Nf6 2. x3 Ng8 3. x4` ($m_B=2, m_W=2$; `3. x4` is a single step $x3{\to}x4$, so `ep = None`).
- **To $\mathrm{stm} = B$ from $\mathrm{startpos}_W$:** If $x \neq c$, play `1. x4 Nf6 2. Nc3 Ng8 3. Nb1`; if $x = c$, play `1. c4 Nf6 2. Nf3 Ng8 3. Ng1` ($m_W=3, m_B=2$; `1... Nf6` clears `ep` to `None`).

None of `x3, x4, Nf6, Nc3, Nf3` collides or checks either king; `KQkq` is untouched. $\blacksquare$

### 2.3 Family 3: The 4 Single-Knight-Removal Hubs (8 States — All 16 Pawns Unmoved!)
**Proposition 2.3:** For every starting knight $N \in \{Nb1, Ng1, Nb8, Ng8\}$ and both $\mathrm{stm} \in \{W, B\}$,
$$H_{-N}(\mathrm{stm}) := (B_0 - N,\ \mathrm{stm},\ KQkq,\ \mathrm{None}) \in \mathcal{H}.$$

**Proof:** Parity flips by having $N$ captured by an enemy knight on a **dark** square versus a **light** square while all 16 pawns remain on ranks 2 and 7. Every ply below visits empty squares on ranks 3–6 (or the knight's own home square) and avoids all check squares $\{c7, d6, f6, g7, c2, d3, f3, g2\}$.

1. **$N = Ng1$** (dies on dark `e5` in 2 moves, or light `c4` via `g1-f3-e5-c4` in 3 moves; captured by `Nb8` via `b8-c6-e5` or `b8-c6-a5-c4`):
   - $\mathrm{startpos}_W \to H_{-Ng1}(W)$: `1. Nf3 Nc6 2. Ne5 Nxe5 3. Nc3 Nc6 4. Nb1 Nb8` ($m_W=4, m_B=4$).
   - $\mathrm{startpos}_B \to H_{-Ng1}(W)$: `1... Nc6 2. Nf3 Na5 3. Ne5 Nf6 4. Nc4 Nxc4 5. Nc3 Na5 6. Nb1 Nc6 7. Nc3 Nb8 8. Nb1 Ng8` ($m_B=8, m_W=7$).
   - $\mathrm{startpos}_W \to H_{-Ng1}(B)$: `1. Nf3 Nc6 2. Ne5 Na5 3. Nc4 Nxc4 4. Nc3 Na5 5. Nb1 Nc6 6. Nc3 Nb8 7. Nb1` ($m_W=7, m_B=6$).
   - $\mathrm{startpos}_B \to H_{-Ng1}(B)$: `1... Nc6 2. Nf3 Nf6 3. Ne5 Nxe5 4. Nc3 Nc6 5. Nb1 Nb8 6. Nc3 Ng8 7. Nb1` ($m_B=6, m_W=6$).

2. **$N = Nb1$** (dies on light `d5` via `b1-c3-d5` in 2 moves, or dark `f4` via `b1-c3-d5-f4` in 3 moves; captured by `Ng8` via `g8-f6-d5` or `g8-f6-h5-f4`):
   - $\mathrm{startpos}_W \to H_{-Nb1}(W)$: `1. Nc3 Nf6 2. Nd5 Nxd5 3. Nf3 Nf6 4. Ng1 Ng8` ($m_W=4, m_B=4$).
   - $\mathrm{startpos}_B \to H_{-Nb1}(W)$: `1... Nf6 2. Nc3 Nh5 3. Nd5 Nc6 4. Nf4 Nxf4 5. Nf3 Nh5 6. Ng1 Nf6 7. Nf3 Ng8 8. Ng1 Nb8` ($m_B=8, m_W=7$).
   - $\mathrm{startpos}_W \to H_{-Nb1}(B)$: `1. Nc3 Nf6 2. Nd5 Nh5 3. Nf4 Nxf4 4. Nf3 Nh5 5. Ng1 Nf6 6. Nf3 Ng8 7. Ng1` ($m_W=7, m_B=6$).
   - $\mathrm{startpos}_B \to H_{-Nb1}(B)$: `1... Nf6 2. Nc3 Nc6 3. Nd5 Nfxd5 4. Nf3 Nf6 5. Ng1 Ng8 6. Nf3 Nb8 7. Ng1` ($m_B=6, m_W=6$).

3. **$N \in \{Nb8, Ng8\}$:** Exact $\Phi$-images of $H_{-Nb1}$ and $H_{-Ng1}$. $\blacksquare$

### 2.4 Family 4: All 16 Single-Pawn-Removal Hubs (32 States)
**Proposition 2.4:** For **every** starting pawn $x \in \{a2..h2, a7..h7\}$ and both $\mathrm{stm} \in \{W, B\}$,
$$H_{-x}(\mathrm{stm}) := (B_0 - x,\ \mathrm{stm},\ KQkq,\ \mathrm{None}) \in \mathcal{H}.$$

**Proof (for Black pawn $x7$, $x \in \{a..h\}$; White pawns follow by $\Phi$):**
Start from $(B_0 + x7{\to}x5, \mathrm{stm}, KQkq, \mathrm{None}) \in \mathcal{H}$ (Proposition 2.2). Send a White knight along the explicit check-free rank-3/4/5 path $P_x$ below of length $k_x$ to capture $x5$, then return along the exact reverse path $P_x^{\mathrm{rev}}$ (total $2k_x$ White moves):
- $a5$: `g1-f3-d4-b3-xa5` ($k_a = 4$)
- $b5$: `g1-f3-d4-xb5` ($k_b = 3$)
- $c5$: `g1-h3-f4-d3-xc5` ($k_c = 4$)
- $d5$: `b1-c3-xd5` ($k_d = 2$)
- $e5$: `g1-f3-xe5` ($k_e = 2$)
- $f5$: `g1-f3-d4-xf5` ($k_f = 3$)
- $g5$: `g1-f3-xg5` ($k_g = 2$)
- $h5$: `g1-h3-f4-xh5` ($k_h = 3$)

Every intermediate and terminal square lies on ranks 3–5, so no move checks `Ke8` or collides with Black's waiting oscillation `Nb8 <-> Na6` (which uses only $\{b8, a6\}$).
- From $\mathrm{stm} = W$: White plays $P_x, P_x^{\mathrm{rev}}$ ($2k_x$ plies) interleaved with $k_x$ cycles of `Na6, Nb8` ($2k_x$ plies) $\to H_{-x7}(W)$.
- From $\mathrm{stm} = B$: Black starts `Na6`, then interleaves `Nb8, Na6, ..., Nb8` ($2k_x$ plies total, ending on `b8`) with White's $2k_x$-ply tour ending with White's final return ply $\to H_{-x7}(B)$.

By forward closure of $\mathcal{H}$ (Theorem 1), $H_{-x7}(W), H_{-x7}(B) \in \mathcal{H}$. $\blacksquare$

### 2.5 Bonus King-Triangulation Hubs (Losing Only One Side's Castling)
**Proposition 2.5:** $(B_0 + f7{\to}f6 + Ke8{\to}f7, W/B, KQ, \mathrm{None}) \in \mathcal{H}$ (and its $\Phi$-mirror).

**Proof:** From $\mathrm{startpos}_W$: `1. Na3 f6 2. Nb1 Kf7` gives $\mathrm{stm} = W$. From $\mathrm{startpos}_B$: `1... f6 2. Na3 Kf7 3. Nb1 Ke6 4. Na3 Ke5 5. Nb1 Kf5 6. Na3 Ke6 7. Nb1 Kf7` ($m_B=7, m_W=6 \Rightarrow \mathrm{stm}=W$; `a3` attacks `b5, c4, c2, b1`, never `e6, e5, f5, f7`). For $\mathrm{stm} = B$, append one `Na3`/`Nb1` parity-adjusted bounce (`1. Na3 f6 2. Nb1 Kf7 3. Na3 Ke6 4. Nb1 Ke5 5. Na3 Kf5 6. Nb1 Ke6 7. Na3 Kf7 8. Nb1` from $\mathrm{startpos}_W$; `1... f6 2. Na3 Kf7 3. Nb1` from $\mathrm{startpos}_B$). $\blacksquare$

---

## 3. Theorem 3: Witness-Game Interception Theorems (Phantom-Removal, Knight-Only, and First Non-Knight Escape)

### 3.1 Theorem 3A (Phantom-Removal Replay Lemma)
Let $\gamma = (m_1, \dots, m_T)$ be a legal game from $\mathrm{startpos}_W$ to a state $M$. Suppose some starting pawn or knight $X \in \{a2..h2, a7..h7, b1, g1, b8, g8\}$ never moves in $\gamma$ and is captured on its home square $s_X$ at ply $t_X \le T$. Suppose further that:
1. **(Non-Pawn Capture):** The piece capturing $X$ at ply $t_X$ is not a pawn (i.e., it is $K, Q, R, B,$ or $N$);
2. **(No Ray Exposure):** For every ply $0 \le t < t_X$, no sliding piece ($Q, R, B$) of either color lies on a line through $s_X$ whose unobstructed ray across $s_X$ attacks either king or any empty transit square used by a castling move $m_{t+1}$.

Then replaying the exact move sequence $(m_1, \dots, m_T)$ starting from $H_{-X}(W) = (B_0 - X, W, KQkq, \mathrm{None}) \in \mathcal{H}$ is a legal chess game ending at $M$; consequently $M \in \mathcal{H}$.

**Proof:** By induction on $t = 0, \dots, t_X - 1$, let $P_t$ be the state in $\gamma$ and $P'_t$ the state in the replay from $H_{-X}(W)$. At every $t < t_X$, $P'_t$ differs from $P_t$ solely by replacing $X$ on $s_X$ with $\varnothing$ (castling rights match since $X$ is neither a king nor a rook; $\mathrm{stm}$ and $\mathrm{ep}$ match since $X$ never moves). Removing a piece never blocks a legal move, never creates a non-sliding attack, and by Condition (2) never creates a sliding check against either king or across a castling transit square; hence $m_{t+1}$ remains legal for $t < t_X - 1$. At ply $t_X$, $m_{t_X}$ moves a piece $Y \neq P$ to $s_X$; by Condition (1), $Y$ moves identically to an empty square $s_X$ as to a square occupied by an enemy piece, and removing $X$ beforehand does not alter check status on $P_{t_X}$ (where $s_X$ is occupied by $Y$). Thus $P'_{t_X} = P_{t_X}$. From $t_X$ to $T$, the states are identical, so $P'_T = P_T = M$. Since $H_{-X}(W) \in \mathcal{H}$ and $\mathcal{H}$ is forward-closed, $M \in \mathcal{H}$. $\blacksquare$

### 3.2 Lemma 3.1 (2-Vertex-Connectivity of the Safe Middle-Board Knight Graph)
Let $G_W$ be the knight-move graph on the 30 squares $\{a3..h6\} \setminus \{d6, f6\}$ (the middle four ranks omitting the two squares that check `Ke8`), and let $G_B := \Phi(G_W)$ be the knight-move graph on $\{a3..h6\} \setminus \{d3, f3\}$.

**Claim:** $G_W$ (and hence $G_B$) is **2-vertex-connected**; in particular, for any square $s \in G_W$, $G_W \setminus \{s\}$ is connected.

**Proof (Explicit Whitney Ear Decomposition — Every Edge Verified by Coordinates):**
Start with the 14-cycle $C_1$:
$$d4{-}b3{-}a5{-}c4{-}e3{-}f5{-}h6{-}g4{-}e5{-}c6{-}b4{-}d5{-}c3{-}b5{-}d4.$$
(Every adjacent pair has $\{|\Delta f|, |\Delta r|\} = \{1, 2\}$, all 14 vertices are distinct, and none is $d6$ or $f6$.) Now attach the remaining 16 vertices of $G_W$ by 13 open ears whose endpoints are distinct already-added vertices:
1. $c4{-}a3{-}b5$ (`a3`)
2. $b4{-}a6{-}c5{-}b3$ (`a6, c5`)
3. $c5{-}a4{-}c3$ (`a4`)
4. $c4{-}b6{-}d5$ (`b6`)
5. $b4{-}d3{-}e5$ (`d3`)
6. $c5{-}e6{-}d4$ (`e6`)
7. $c5{-}e4{-}g3{-}f5$ (`e4, g3`)
8. $e6{-}f4{-}d3$ (`f4`)
9. $d4{-}f3{-}h4{-}f5$ (`f3, h4`)
10. $e6{-}g5{-}f3$ (`g5`)
11. $f4{-}h3{-}g5$ (`h3`)
12. $f4{-}h5{-}g3$ (`h5`)
13. $e5{-}g6{-}f4$ (`g6`)

Vertex count: $14 + 1 + 2 + 1 + 1 + 1 + 1 + 2 + 1 + 2 + 1 + 1 + 1 + 1 = 30$, covering every square of $\{a3..h6\} \setminus \{d6, f6\}$. By Whitney's theorem on ear decompositions, $G_W$ is 2-vertex-connected. $\blacksquare$

**Safe Back-Rank Access Check:** Every square in $R_B := \{a8, b8, c8, d8, f8, g8, h8, a7, b7, d7, e7, f7, h7\}$ (all rank-7/8 squares except $e8, c7, g7$) has at least one knight neighbor in $G_W$:
`a8(b6), b8(a6,c6), c8(b6), d8(c6,e6), f8(e6,g6), g8(h6), h8(g6), a7(b5,c6), b7(a5,c5), d7(b6,c5,e5), e7(c6,d5,f5,g6), f7(e5,g5,h6), h7(g5)`. None of these 13 squares checks `Ke8`. By $\Phi$, all 13 squares of $R_W$ are accessible from $G_B$ without checking `Ke1`.

### 3.3 Theorem 3B (Universal Knight-Only Theorem)
Let $M$ be any reachable state admitting a knight-only witness game $\gamma$ (every ply moves one of the four starting knights).
1. If $p(M) \le 15$ (at least one pawn is missing), then $M \in \mathcal{H}$.
2. If $M$ is a **checkmate** (regardless of $n, p, \mathrm{cr}$), then necessarily $p(M) \le 15$ and hence $M \in \mathcal{H}$.

**Proof:**
1. If $p(M) \le 15$, some starting pawn $x \in \{a2..h2, a7..h7\}$ was captured unmoved on $s_x$ by a knight (since only knights moved). Condition (1) of Theorem 3A holds trivially. Condition (2) holds because all surviving sliders ($Q, R, B$) remain on ranks 1 and 8, and both kings remain on $e1, e8$: no rank-1 slider aligns with $e8$ (the $e$-file has `Ke1` on $e1$, diagonals $a4{-}e8$ and $h5{-}e8$ miss rank 1), and no rank-8 slider aligns with $e1$. Thus Theorem 3A yields $M \in \mathcal{H}$.
2. Suppose $M$ is a knight-only checkmate (WLOG `Ke8` mated). Since only knights moved, `Ke8` is on $e8$ and the checking piece must be a White knight on $\{c7, d6, f6, g7\}$. If all 8 Black pawns remained on rank 7, then `c7` and `g7` are occupied by Black pawns (so cannot hold a White knight), while `d6` is attacked by both `c7` and `e7`, and `f6` is attacked by both `e7` and `g7`. Since no White slider ever moved, none of `c7, e7, g7` can be pinned to `e8`. Thus Black always has a legal pawn capture of the checking knight — contradicting checkmate. Hence $p(M) \le 15$, and part (1) gives $M \in \mathcal{H}$. $\blacksquare$

### 3.4 Theorem 3C (First Non-Knight Move Escape Theorem)
Let $\gamma = (P_0, \dots, P_T = M)$ be **any** legal game from $\mathrm{startpos}_W$, and let $t_1$ be the index of the first non-knight move in $\gamma$ (if none exists and $p(M) \le 15$, Theorem 3B already gives $M \in \mathcal{H}$). Then $M \in \mathcal{H}$ unconditionally whenever any of the following five events occurs:
1. **Early Pawn Capture:** Any pawn is captured before $t_1$;
2. **Early $N \times N$:** Any knight captures an enemy knight before $t_1$;
3. **Any Double Pawn Push:** $m_{t_1}$ is $x2{\to}x4$ or $x7{\to}x5$ on **any** of the 8 files $x \in \{a..h\}$ and $t_1 < T$ (automatically true whenever $M$ is a checkmate, since no first double push checks $e1$ or $e8$);
4. **Any Hub Single Push:** $m_{t_1}$ is $f2{\to}f3$ or $f7{\to}f6$ for any $f \in \{b, c, d, e, g\}$;
5. **Any Triangulating Hub Capture:** $m_{t_1}$ is one of the 14 diagonal pawn captures
   $$\{b2{\times}c3,\ c2{\times}d3,\ d2{\times}c3,\ d2{\times}e3,\ e2{\times}d3,\ e2{\times}f3,\ g2{\times}f3\}$$
   or their 7 Black $\Phi$-mirrors.

**Proof:** By forward closure of $\mathcal{H}$ (Theorem 1), it suffices to show $P_{t_1} \in \mathcal{H}$ (or $P_{t_1-1} \in \mathcal{H}$, or $P_{t_1+1} \in \mathcal{H}$ in Case 3).
- **Case 1:** Immediate from Theorem 3B applied to the knight-only prefix $P_0 \to^* P_{t_1 - 1}$, which has $p(P_{t_1 - 1}) \le 15$.
- **Case 2:** Let $t_N < t_1$ be the first $N \times N$ capture (with no pawn captured before $t_N$, else Case 1 applies). WLOG Black captures White's `Ng1` on square $Z$, reaching $P_{t_N}$ with $\mathrm{stm} = W$, all 16 pawns on ranks 2 and 7, some subsets $S_B \subseteq \{Ra8, Bc8, Qd8, Bf8, Rh8\}$ and $S_W \subseteq \{Ra1, Bc1, Qd1, Bf1, Rh1\}$ missing, and surviving knights at $u$ (`Nb1`) and $v, Z$ (`Nb8, Ng8`). Start from $H_{-Ng1}(\mathrm{stm}_0) \in \mathcal{H}$ (Proposition 2.3), where **both** $\mathrm{stm}_0 \in \{W, B\}$ are available.
  - While Black's knights wait on $\{b8, g8\}$ (oscillating $g8{\leftrightarrow}h6$), `Nb1` sweeps through $G_W$ (connected by Lemma 3.1), captures every piece of $S_B$ via the safe rank-6 access squares above (zero checks to `Ke8`), and moves to $u$ (note $u \notin \{c7, d6, f6, g7\}$ because $\mathrm{stm} = W$ at $P_{t_N}$, so `Ke8` is not in check).
  - If $u$ happens to occupy a square needed by Black's knights on $G_B$, park `Nb1` temporarily on $b1$ (or $a5$), let Black's two knights sweep $S_W$ via $G_B$ (avoiding `d3, f3`) and move the non-checking knight to $v$ first; then move `Nb1` to $u$ (avoiding $v$ by 2-connectivity of $G_W$), and finally move the second Black knight onto $Z$ on Black's very last ply (legal even if $Z \in \{d3, f3\}$ checks `Ke1`!).
  - Wait-move parity adjustment: every knight on $G_W \setminus \{v\}$ or $G_B \setminus \{u\}$ has a free neighbor to add $+2$ plies without changing its mod-2 parity. Choosing $\mathrm{stm}_0 \in \{W, B\}$ to match the exact parity of $(m_W - m_B) \bmod 2$ guarantees Black makes the final ply into $P_{t_N}$ with $\mathrm{stm} = W$. Thus $P_{t_N} \in \mathcal{H}$.
- **Case 3:** Assume no pawn capture or $N \times N$ occurred before $t_1$ (else Cases 1–2 apply). WLOG $m_{t_1}$ is $x2{\to}x4$. At $P_{t_1}$, all 8 Black pawns sit on rank 7, so no Black pawn can execute en passant on $x3$; thus $P_{t_1 + 1}$ is legally reachable from $\widetilde{P}_{t_1} := (B(P_{t_1}), B, \mathrm{cr}(P_{t_1}), \mathrm{None})$. We show $\widetilde{P}_{t_1} \in \mathcal{H}$. Start from $(B_0 + x2{\to}x4, \mathrm{stm}_0, KQkq, \mathrm{None}) \in \mathcal{H}$ (Proposition 2.2, both $\mathrm{stm}_0 \in \{W, B\}$ available). All 4 knights are alive; the only blocked middle-board square is $x4$. By Lemma 3.1, both $G_W \setminus \{x4\}$ and $G_B \setminus \{x4\}$ are connected, and every square of $S_B \subseteq \{a8,c8,d8,f8,h8\}$ and $S_W \subseteq \{a1,c1,d1,f1,h1\}$ is accessed from rank 6 or rank 3 (never rank 4). Route all 4 knights to capture $S_B, S_W$ and land on their $P_{t_1}$ squares (neither king is in check at $P_{t_1}$ because White just played $x2{\to}x4$, which cannot check `Ke8`). Choosing $\mathrm{stm}_0 \in \{W, B\}$ to match $(m_W - m_B) \bmod 2$ reaches $\widetilde{P}_{t_1}$, hence $P_{t_1 + 1} \in \mathcal{H}$.
- **Case 4:** Assume Cases 1–2 did not occur, and WLOG $m_{t_1}$ is $f2{\to}f3$ ($f \in \{b,c,d,e,g\}$). Start from $(B_0 + f2{\to}f3, \mathrm{stm}_0, KQkq, \mathrm{None}) \in \mathcal{H}$ (Proposition 2.1, both $\mathrm{stm}_0 \in \{W, B\}$). By Lemma 3.1, $G_W \setminus \{f3\}$ and $G_B \setminus \{f3\}$ are connected. We only need verify that every piece of $S_W \subseteq \{Ra1, Bc1, Qd1, Bf1, Rh1\}$ can still be removed despite $f3$ being occupied by White's pawn:
  - $f \in \{d, e\}$: $b3, c3, g3$ are empty; Black knights access $Ra1, Bc1$ via $b3$, $Qd1$ via $c3$, and $Bf1, Rh1$ via $g3$.
  - $f = c$: $b3, e3, g3$ are empty; Black knights access $Ra1, Bc1$ via $b3$, $Qd1$ via $e3$, and $Bf1, Rh1$ via $g3$.
  - $f = b$ ($b3$ occupied): $Qd1, Bf1, Rh1$ are accessed via $c3, g3$. If $Bc1 \in S_W$, simply move $Bc1 \to a3$ (empty!) where a Black knight captures it on $a3$. If $Ra1 \in S_W$ (which already implies $Q \notin \mathrm{cr}(P_{t_1})$!), move $Nb1$ out to $d5$, then slide $Ra1 \to b1$ (losing $Q$), where a Black knight captures it via the empty square $c3 \to xb1$ (zero check to $e1$!).
  - $f = g$ ($g3$ occupied): $Ra1, Bc1, Qd1$ are accessed via $b3, c3$. If $Bf1 \in S_W$, move $Bf1 \to h3$ (empty!) where a Black knight captures it on $h3$. If $Rh1 \in S_W$ (implying $K \notin \mathrm{cr}(P_{t_1})$), move $Ng1$ out to $d4$, slide $Rh1 \to g1$ (losing $K$), where a Black knight captures it via the empty square $h3 \to xg1$ (`h3` does not check `Ke1`!).
  Routing the 4 knights to their $P_{t_1}$ targets with matching $\mathrm{stm}_0$ yields $P_{t_1} \in \mathcal{H}$.
- **Case 5:** WLOG $m_{t_1}$ is one of the 7 White captures $p2{\times}y3 \in \{b2{\times}c3, c2{\times}d3, d2{\times}c3, d2{\times}e3, e2{\times}d3, e2{\times}f3, g2{\times}f3\}$, capturing a Black knight (say `Ng8`) on $y3$. First certify that $(B_0 - Ng8 + p2{\to}y3, \mathrm{stm}_0, KQkq, \mathrm{None}) \in \mathcal{H}$ for both $\mathrm{stm}_0 \in \{W, B\}$: from $\mathrm{startpos}_W$ or $\mathrm{startpos}_B$, route `Ng8` onto $y3$ (avoiding checks except on the final landing if $y3 \in \{d3, f3\}$, which `p2xy3` immediately captures!), execute `p2xy3`, and then triangulate the freed White slider without moving any king or rook:
  - `b2xc3`: $a3$ empty $\Rightarrow$ `Bc1-b2-a3-c1`;
  - `c2xd3`: $b3$ empty $\Rightarrow$ `Qd1-c2-b3-d1`;
  - `d2xc3`: $e3, d3$ empty $\Rightarrow$ `Bc1-d2-e3-c1` (and `Qd1-d2-d3-d1`);
  - `d2xe3`: $d3$ empty $\Rightarrow$ `Qd1-d2-d3-d1`;
  - `e2xd3`: $f3$ empty $\Rightarrow$ `Qd1-e2-f3-d1`;
  - `e2xf3`: $d3$ empty $\Rightarrow$ `Bf1-e2-d3-f1`;
  - `g2xf3`: $h3$ empty $\Rightarrow$ `Bf1-g2-h3-f1`.
  From $(B_0 - Ng8 + p2{\to}y3, \mathrm{stm}_0, KQkq, \mathrm{None}) \in \mathcal{H}$, notice $y3 \in \{c3, d3, e3, f3\}$, so $b3$ and $g3$ are ALWAYS empty, and at least one of $\{c3, e3\}$ is empty! Thus the surviving Black knight `Nb8` accesses ALL of $\{Ra1, Bc1, Qd1, Bf1, Rh1\}$ on $G_B \setminus \{y3\}$ (connected by Lemma 3.1), White's knights access ALL of $S_B$ on $G_W \setminus \{y3\}$, and matching $\mathrm{stm}_0 \in \{W, B\}$ reaches $P_{t_1} \in \mathcal{H}$. $\blacksquare$

**Exact Residual Alphabet:** The **only** first non-knight moves not already proved to enter $\mathcal{H}$ in Theorem 3C are the 14 White cage moves
$$\mathcal{A}_{\mathrm{cage}} := \{a2{\to}a3,\ f2{\to}f3,\ h2{\to}h3,\ a2{\times}b3,\ b2{\times}a3,\ c2{\times}b3,\ f2{\times}e3,\ f2{\times}g3,\ g2{\times}h3,\ h2{\times}g3,\ Ra1{\to}b1,\ Rh1{\to}g1,\ Ke1{\to}d1,\ Ke1{\to}f1\}$$
and their 14 Black $\Phi$-mirrors.

---

## 4. The Universal Castling-Preserving Liquidation Core $B_{\mathrm{core}} \in \mathcal{H}$

Before proving our bottom-up sparse-board theorems ($n \le 4$ and $n = 5, |\mathrm{cr}| \ge 2$), we construct a single verified 8-piece hub state preserving **all four castling rights `KQkq`**:
$$B_{\mathrm{core}}(\mathrm{stm}) := (\text{White: } Ra1, Qd1, Ke1, Rh1;\ \text{Black: } Ra8, Ke8, Ng8, Rh8;\ \mathrm{stm},\ KQkq,\ \mathrm{None}).$$

### Lemma 4.1: $B_{\mathrm{core}}(W) \in \mathcal{H}$ and $B_{\mathrm{core}}(B) \in \mathcal{H}$.
**Proof (52-Ply Hand-Verified Check-Free Knight Sweep from $H_B(e, 6) \in \mathcal{H}$):**
Start from $H_B(e, 6) = (B_0 + e7{\to}e6, W, KQkq, \mathrm{None}) \in \mathcal{H}$ (Proposition 2.1). Play:
1. `c3 c6` (`c2->c3`, `c7->c6`)
2. `g3 g6` (`g2->g3`, `g7->g6`)
3. `Nh3 Nf6` (`g1->h3`, `g8->f6`)
4. `Nf4 Ne4` (`h3->f4`, `f6->e4`)
5. `Nxe6 Nxg3` (`f4->e6` eats `e6`; `e4->g3` eats `g3`)
6. `Nxf8 Nxf1` (`e6->f8` eats `Bf8`; `g3->f1` eats `Bf1`)
7. `Nxh7 Nxh2` (`f8->h7` eats `h7`; `f1->h2` eats `h2`)
8. `Ng5 Ng4` (`h7->g5`; `h2->g4`)
9. `Nxf7 Nxf2` (`g5->f7` eats `f7`; `g4->f2` eats `f2`)
10. `Nxd8 Ne4` (`f7->d8` eats `Qd8`; `f2->e4`)
11. `Nxb7 Nxc3` (`d8->b7` eats `b7`; `e4->c3` eats `c3`)
12. `Na5 Nxe2` (`b7->a5`; `c3->e2` eats `e2`)
13. `Nxc6 Nxc1` (`a5->c6` eats `c6`; `e2->c1` eats `Bc1`)
14. `Nxa7 Nxa2` (`c6->a7` eats `a7`; `c1->a2` eats `a2`)
15. `Nxc8 Nc3` (`a7->c8` eats `Bc8`; `a2->c3`, empty)
16. `Nb6 Nxb1` (`c8->b6`; `c3->b1` eats `Nb1`)
17. `Nxd7 Nxd2` (`b6->d7` eats `d7`; `b1->d2` eats `d2`)
18. `Nxb8 Nc4` (`d7->b8` eats `Nb8`; `d2->c4`)
19. `Nc6 Nxb2` (`b8->c6`, empty; `c4->b2` eats `b2`)
20. `Ne5 Nc4` (`c6->e5`, empty; `b2->c4`, empty)
21. `Nxg6 Ne5` (`e5->g6` eats `g6`; `c4->e5`, empty)
22. `Qd2 Nxg6` (`d1->d2`, empty; `e5->g6` eats `Ng1`)
23. `Qd1 Ne7` (`d2->d1`; `g6->e7`, empty)

- **To $B_{\mathrm{core}}(B)$:** Continue `24. Qd2 Ng8 25. Qd1` ($d1{\to}d2{\to}d1$, $e7{\to}g8$; `stm = B`).
- **To $B_{\mathrm{core}}(W)$:** Continue `24. Qd3 Ng8 25. Qd2 Nf6 26. Qd1 Ng8` (`stm = W`).

**Verification:**
- Black pieces captured (12): `e6(5), Bf8(6), h7(7), f7(9), Qd8(10), b7(11), c6(13), a7(14), Bc8(15), d7(17), Nb8(18), g6(21)`. Remaining: `Ra8, Ke8, Ng8, Rh8`.
- White pieces captured (12): `g3(5), Bf1(6), h2(7), f2(9), c3(11), e2(12), Bc1(13), a2(14), Nb1(16), d2(17), b2(19), Ng1(22)`. Remaining: `Ra1, Qd1, Ke1, Rh1`.
- Zero checks occur (`Ng1` never visits $\{c7, d6, f6, g7\}$; `Ng8` never visits $\{c2, d3, f3, g2\}$; `Qd1` visits only $d1, d2, d3$). Neither king nor any rook ever moves, so `KQkq` is intact. By forward closure of $\mathcal{H}$, $B_{\mathrm{core}}(W), B_{\mathrm{core}}(B) \in \mathcal{H}$. $\blacksquare$

### Lemma 4.2 (Canonical 3-Piece Hubs $C_Q, C_R \in \mathcal{H}$)
Define:
$$C_Q(\mathrm{stm}) := (wK\,a1,\ wQ\,a2,\ bK\,h8,\ \mathrm{stm},\ 0,\ \mathrm{None}), \qquad C_R(\mathrm{stm}) := (wK\,a1,\ wR\,a2,\ bK\,h8,\ \mathrm{stm},\ 0,\ \mathrm{None}).$$

**Claim:** $C_Q(W), C_Q(B), C_R(W), C_R(B) \in \mathcal{H}$.

**Proof (Square-by-Square from $B_{\mathrm{core}}(W) \in \mathcal{H}$):**
First play the shared 8-move prefix from $B_{\mathrm{core}}(W)$:
`1. Qd4 Ke7 2. Qxh8 Nf6 3. Qxa8 Nd5 4. Qa4 Kf7 5. Rh6 Nc3 6. Rg6 Kxg6 7. Rb1 Nb5 8. Rxb5`
(Check: `2. Qxh8` not check to `e7`; `3. Qxa8` not check to `e7`; `4. Qa4` attacks file $a$, rank 4, $a4{-}e8, a4{-}d1$, none of $\{f7, g6, g7, h7, h8, f5, f6\}$; `6. Rg6` is diagonally adjacent to `Kf7`, not check, `Kxg6` eats `Rh1`; `8. Rxb5` eats `Nb5`.) Remaining: White `Ke1, Qa4, Rb5`; Black `Kg6` (`cr = 0`, `stm = B`).

- **Branch to $C_Q(B)$ and $C_Q(W)$:**
  `8... Kg7 9. Rf5 Kg6 10. Kd1 Kxf5 11. Kc1 Kg6 12. Kb1 Kh7 13. Ka1 Kh8 14. Qa2` $\to C_Q(B)$.
  Continue `14... Kh7 15. Kb1 Kg7 16. Ka1 Kh8` (`a2` attacks file $a$, rank 2, $a2{-}g8$, never $h8, h7, g7$) $\to C_Q(W)$.
- **Branch to $C_R(W)$ and $C_R(B)$:**
  `8... Kg7 9. Rb2 Kf6 10. Qa7 Kg6 11. Qg7+ Kxg7` (`Qg7+` undefended, `Kxg7` legal!) `12. Kd1 Kh8 13. Kc1 Kh7 14. Kb1 Kh8 15. Ka1 Kg7 16. Ra2 Kh8` $\to C_R(W)$.
  Continue `17. Kb1 Kh7 18. Ka1 Kg7 19. Rb2 Kh8 20. Ra2` $\to C_R(B)$.

By forward closure of $\mathcal{H}$, all four states lie in $\mathcal{H}$. $\blacksquare$

---

## 5. Theorem 4: Sharpest Unconditional Bottom-Up Sparse-Board Checkmate Theorems

### 5.1 Theorem 4A: Complete Self-Contained Pairing for $n \le 3$ (Zero External Dependencies)
**Statement:** $W(2, 0) = B(2, 0) = 0$, $W(3, 1) = B(3, 1) = 0$, and $W(3, 0) = B(3, 0)$ (for all $\mathrm{cr}$ and $\mathrm{ep}$), proved entirely from scratch.

**Proof:**
- **$n = 2$:** Two kings cannot give check. Hence $W(2,0) = B(2,0) = 0$.
- **$n = 3$, Material, Pawn, and Castling Constraints:** WLOG Black is checkmated (`stm = B`). The 3 pieces are `wK`, `bK`, and one White piece `wX`.
  1. $wX \notin \{P, B, N\}$:
     - If $wX = P$ checks `bK` on $(f_B, r_B)$, then `wP` stands on $(f_B \pm 1, r_B - 1)$ and attacks only one other square $(f_B \pm 2, r_B)$, leaving at least 2 adjacent squares of `bK` unattacked by `wP`; even in a corner (`bK = a8, wP = b7`), `wK` must defend `b7` without being adjacent to `a8`, so `wK ∈ {a6, b6, c6, c7, c8}`, none of which attacks both `a7` and `b8`. Thus $W(3,1) = B(3,1) = 0$.
     - If $wX = B$ checks `bK`, `wB` covers at most 1 square adjacent to `bK` (along the checking diagonal); on a corner `a8`, `wB` covers only `b7`, while `wK` can cover at most one of `{a7, b8}` (as `b7` is unavailable and `a8` is occupied).
     - If $wX = N$ checks `bK`, every square attacked by `wN` shares the square color of `bK`, whereas every square orthogonally adjacent to `bK` has the opposite color; thus `wN` covers ZERO orthogonally adjacent squares of `bK`. Even in a corner (`bK = a8`), both `b8` and `a7` are unattacked by `wN`, and `wK` (not adjacent to `a8`) can guard at most one of `{b8, a7}`.
     - Therefore $wX \in \{Q, R\}$, $p = 0$, and $\mathrm{ep} = \mathrm{None}$.
  2. **$\mathrm{cr} = 0$ ALWAYS for $n = 3$:** To have $\mathrm{cr} \neq 0$, White must have `wK = e1` and `wR ∈ {a1, h1}` (if Black had `bK e8, bR a8/h8`, White would have only `wK`). For `wR = a1`: if `bK` is on $a_r$ ($2 \le r \le 8$), then $b_r$ is unattacked (file distance $|2-5|=3>1$ from `e1`); if `bK` is on `b1` or `c1`, then `b2` is unattacked (`c1` also has `c2`; `b1` also has `Kxa1`). For `wR = h1`: if `bK` is on $h_r$ ($2 \le r \le 8$), then $g_r$ is unattacked ($|7-5|=2>1$ from `e1`); if `bK = g1`, `Kxh1` and `Kg2` are legal (`f1` is illegal, adjacent to `e1`). Thus $\mathrm{cr} = 0$.

- **Lemma 5.1 (Non-Stalemate 3-Piece Predecessor Lemma):** Every reachable 3-piece checkmate $M = (k_W, k_B, x, B, 0, \mathrm{None})$ ($wX \in \{Q, R\}$) admits a 3-piece predecessor $Q = (k_W, k_B, x', W, 0, \mathrm{None})$ with $Q \to M$, such that $x'$ does not attack $k_B$, $d_\infty(k_B, x') \ge 2$, `bK` is on rank 8 (up to 8-fold dihedral symmetry of the board, valid since $p = 0$ and $\mathrm{cr} = 0$), `wX` stands on rank 1, rank 2, or `h7`, and in $\mathrm{flip\_stm}(Q)$ Black has at least one **non-capturing** legal move along rank 8 or to `a7`.
  - **Proof (Coordinate-Verified):** By 8-fold dihedral symmetry of the empty board, assume `bK` stands on rank 8 at $k_B = (f_B, 8)$ with $1 \le f_B \le 4$ (`a8..d8`).
    - **Case $wX = R$:** `wR` must stand on rank 8 at $(f, 8)$ with $|f - f_B| \ge 2$, and `wK` stands on rank 6 (`(f_B, 6)`, or `b6` if $k_B = a8$). In particular, `wK` is NOT on file $f$. Retract `wR` straight down file $f$ to $x' = (f, 1)$: path clear, $x'$ does not attack $k_B$, and $(f_B+1, 8)$ is empty and unattacked (since $f \neq f_B+1$ and `wK` is on rank 6), giving a legal non-capturing move for `bK` on rank 8.
    - **Case $wX = Q$ on rank 8** ($x = (f, 8), f \neq f_B$):
      First note that `wK` can **never** stand on file $f$: if $|f - f_B| = 1$, defending `wQ` on $(f, 8)$ would force `wK` onto rank 7 adjacent to `bK` (illegal); if $|f - f_B| \ge 2$, then neither `wQ` at $(f, 8)$ nor `wK` on file $f$ attacks $(f_B, 7)$, contradicting checkmate! Hence file $f$ is completely unobstructed from $(f, 8)$ to $(f, 1)$.
      Retract `wQ` straight down file $f$ to $x' = (f, 1)$ (except in three corner-diagonal cases: $(f, 2)$ when $f_B = 2, f = 8$ where `h1` attacks `a8`; $(7, 2)$ when $f_B = 1, f = 7, wK \in \{c6,c7,c8\}$ where `g1` attacks `a7`; and $(8, 3)$ (`h3`) when $f_B = 1, f = 8, wK = b6$ where `h1` attacks `a8` and `h2` attacks `b8`). Check non-stalemate:
      - If $f_B \ge 2$: `wK` is on rank 6, leaving both $(f_B - 1, 8)$ and $(f_B + 1, 8)$ unattacked by `wK`. A queen on $(f, 1)$ (or `(8, 2)` when $f_B=2, f=8$) attacks at most ONE of them (if $f = f_B + 1$ then $(f_B-1, 8)$ is safe, and if $f = f_B - 1$ then $(f_B+1, 8)$ is safe).
      - If $f_B = 1$ (`a8`): `wK ∈ {b6, c6, c7, c8}`. If `wK ∈ {c6, c7, c8}`, then `a7` is unattacked by `wK` and by $x'$ (using `g2` when $f = 7$). If `wK = b6`, then $f \ge 3$ (else `Kxb8` is legal), so `b8` is unattacked by `wK` and by $x'$ (using `h3` when $f = 8$, which attacks neither `a8` nor `b8`).
    - **Case $wX = Q$ on rank 7** ($x = (f, 7)$, $|f - f_B| \le 1$, defended by `wK` on rank 6 or `{c7, c8}`):
      - Subcase $f = f_B$ ($1 \le f_B \le 4$): `wK` is on rank 6 (never rank 7!), so rank 7 is clear to `h7`. Retract `wQ` to $x' = h7$: `h7` attacks only `g8` on rank 8, while `wK` is on rank 6, leaving $(f_B + 1, 8)$ (all of `b8..e8`!) unattacked for `bK`.
      - Subcase $|f - f_B| = 1$: only checkmate when $k_B = a8, x = b7$, `wK ∈ {a6, b6, c6, c7, c8}`. If `wK ∈ {c6, c7, c8}`, retract `wQ` straight down file $b$ to $x' = b1$ (frees `a7`). If `wK ∈ {a6, b6}`, retract `wQ` along rank 7 to $x' = h7$ (frees `b8`). $\blacksquare$

- **Lemma 5.2 (Time-Reversible 3-Piece State-Space Connectivity):** For every predecessor $Q = (k_W, k_B, x', W, 0, \mathrm{None})$ produced by Lemma 5.1, $Q \in \mathcal{H}$.
  - **Proof:** Any legal sequence of non-capturing, non-pawn, check-free moves (with $\mathrm{cr} = 0$) is **strictly time-reversible**: reversing every ply maps a path $(B, B) \to^* (B_{\mathrm{base}}, \mathrm{stm}_1)$ into a legal path $(B_{\mathrm{base}}, \neg \mathrm{stm}_1) \to^* (B, W)$. Since BOTH $C_X(W), C_X(B) \in \mathcal{H}$ (Lemma 4.2), it suffices to give a completely explicit check-free, capture-free path from $\mathrm{flip\_stm}(Q) = (k_W, k_B, x', B, 0, \mathrm{None})$ to one of the four symmetric corner bases
    $$C_1 = (a1, h8, a2),\quad C_2 = (h1, a8, h2),\quad C_3 = (a8, h1, a7),\quad C_4 = (h8, a1, h7),$$
    which are mutually connected by explicit check-free paths (e.g., $C_1 \to^* C_2$: walk `wK` $a1{\to}h1$ while `bK` oscillates $h8{\leftrightarrow}h7$; move `wX` $a2{\to}f2{\to}f1$; `bK` moves $h8{\to}g8$; `wX` moves $f1{\to}d1$; `bK` moves $g8{\to}f8{\to}e8$; `wX` moves $d1{\to}f1$; `bK` moves $e8{\to}d8$; `wX` moves $f1{\to}e1$; `bK` walks $d8{\to}c8{\to}b8{\to}a8$ and oscillates $a8{\leftrightarrow}a7$ while `wX` moves $e1{\to}e2{\to}h2$ — none of `e1, e2, h2` attacks `a8` or `a7` — reaching $C_2$; symmetrically $C_1 \leftrightarrow C_3 \leftrightarrow C_4$).

  - **Explicit Check-Free Path from $\mathrm{flip\_stm}(Q)$ to $\{C_1, C_2\}$:**
    1. **Move `wX` onto rank 1 (if not already there):**
       - If $x' = (f, 1)$ (already on rank 1): skip to Step 2 (Black plays its legal non-capturing move from Lemma 5.1, and oscillates on that safe pair while Step 2 runs).
       - If $x' = h7$ (`wK` on rank 6, `bK` on `a8..d8`): Black walks `bK` along rank 8 to `e8` (safe from `h7` and rank-6 `wK`!) while White steps `wK` down from rank 6 to rank 5 (`(f_W, 6) -> (f_W, 5)` and oscillates if needed); once `bK` reaches `e8`, `wQ` drops straight down `h7 -> h1` (does not attack `e8` or `d8`!).
       - If $x' \in \{g2, h2, h3\}$ (the three corner-diagonal subcases of Lemma 5.1): Black plays its legal move from Lemma 5.1 and walks `bK` to `d8` (if `bK = a8, wK = c7/c8`, walk `wK` down to rank 4 first while `bK` oscillates `a8 <-> a7`, then `bK` walks `a8->b8->c8->d8`); once `bK` is on `d8` (oscillating `d8 <-> e8`), `wQ` drops straight down its file to `g1` or `h1` (neither `g1` nor `h1` attacks `d8` or `e8`!).
    2. **Walk `wK` down to `a1` or `h1` (whichever corner is not occupied by `wX`):**
       By direct coordinate check, a queen at any square $(f_B, 8)$ on rank 8 attacks **only 1 square on rank 1** (`(f_B, 1)`) if $2 \le f_B \le 7$, and **only 2 squares** (`a1, h1`) if $f_B \in \{1, 8\}$. Hence on any 2-square oscillation $\{u, v\}$ of `bK` along rank 8 (or `a8 <-> a7`, where `a8` attacks `a1, h1` and `a7` attacks `a1, g1`, leaving `b1..f1` all safe), at least 4 squares on rank 1 — including at least 2 interior squares in `{b1..g1}` — are completely safe for `wX`. If `wX` stands on `a1` or `h1`, shift `wX` along rank 1 onto any safe square in `{b1..g1}` first. Then walk `wK` straight down to rank 2 and into `a1` (rank 2 is clear of `wX`, since `wX` is on rank 1). WLOG `wK = a1`.
    3. **Walk `bK` across rank 8 to `h8`, then park `wX` on `a2`:**
       With `wK = a1`, for every step `(f_B, 8) -> (f_B + 1, 8)` along rank 8, the union of squares on rank 1 attacking `(f_B, 8)` or `(f_B + 1, 8)` has size at most 3, leaving at least 4 safe squares on `{b1..h1}`. In particular, keep `wX` on `b1` (shifting `b1 -> d1` while `bK` crosses `b8`, then `d1 -> b1` once `bK` passes `d8`, or starting on `d1` if `bK` starts at `b8`) as `bK` walks straight across rank 8 to `g8` (if `bK` oscillated on `a8 <-> a7`, return `bK` to `a8` first). When `bK` reaches `g8`, shift `wX` to `d1` (`(4,1)` attacks none of `g8, h8, h7`); then `bK` moves `g8 -> h8` and oscillates `h8 <-> h7` while `wX` plays `d1 -> d2 -> a2` (checking coordinates: `d1(4,1), d2(4,2), a2(1,2)` attack neither `h8(8,8)` nor `h7(8,7)`), reaching $C_1 = (a1, h8, a2)$.

  Reversing this check-free path yields $C_i(\neg \mathrm{stm}_1) \to^* Q$, so $Q \in \mathcal{H}$, and $Q \to M$ gives $M \in \mathcal{H}$. By Theorem 1, $W(3, 0) = B(3, 0)$. $\blacksquare$

---

### 5.2 Theorem 4B: Complete Exact Classification & Pairing for $n = 4, \mathrm{cr} \neq 0$
**Statement:**
1. For all $p \ge 1$: $W_{\mathrm{cr} \neq 0}(4, p) = B_{\mathrm{cr} \neq 0}(4, p) = 0$.
2. For $p = 0$: Every reachable 4-piece castling-enabled checkmate lies in $\mathcal{H}$. There are **exactly 22** such checkmates with Black checkmated (and 22 $\Phi$-mirrors with White checkmated), so
   $$W_{\mathrm{cr} \neq 0}(4, 0) = B_{\mathrm{cr} \neq 0}(4, 0) = 22.$$

**Proof:** WLOG Black is checkmated (`stm = B`). Having $\mathrm{cr} \neq 0$ requires at least one side to retain its unmoved king (`e1` or `e8`) and at least one unmoved corner rook (`a1, h1, a8, h8`). That consumes 3 of the 4 pieces (2 kings + 1 rook), leaving a single 4th piece $X$. (If both sides had a castling right, all 4 pieces would be `wK e1, wR a1/h1, bK e8, bR a8/h8`, where neither king is in check.) Thus $|\mathrm{cr}| = 1$.

#### Part 1: Proof that $p = 0$ (No $n = 4, p \ge 1, \mathrm{cr} \neq 0$ checkmate exists)
Clearly $p \le 1$ (only $X$ can be a pawn). Suppose $X$ is a pawn.
- **Subcase (a) — Black has `cr` (`bK e8, bR a8/h8`), $X = wP$:** `wP` must check `e8`, so `wP ∈ {d7, f7}`, attacking neither `d8` nor `f8`. `wK` must defend `wP` without being adjacent to `e8`, so `wK` lies on rank 6 and attacks neither `d8` nor `f8`. Thus `bK` escapes to `d8` or `f8`.
- **Subcase (b) — White has `cr` (`wK e1, wR a1/h1`), $X = wP$:**
  - If `wR` checks `bK` on file $a$ ($a2..a8$) or $h$ ($h2..h8$): `bK` has $\ge 2$ adjacent squares on file $b$ (or $g$). Neither `wK e1` (distance $\ge 2$ from files $b, g$) nor a single `wP` (which attacks two squares on *different* files $f\pm 1$, hence at most 1 square on file $b$ or $g$) can cover both. If `wR` checks `bK` on `b1` or `g1`, `K x wR` is legal (`wP` cannot defend rank 1). If `wR a1` checks `bK = c1`, `b2` and `c2` are adjacent on the same rank; a single `wP` attacks squares at file distance 2, never both `b2` and `c2`.
  - If `wP` checks `bK` (so `bK` is off rank 1 and off `wR`'s file): `bK` cannot sit on rank 2 (no `wP` on rank 1). For $r_B \ge 3$, `wK e1` attacks at most `d2, e2, f2`, and `wR a1` attacks only file $a$; on file $b$ ($r_B \ge 3$), `bK` has $\ge 3$ adjacent squares on files $b, c$, while `wP` guards at most 1 other square off file $b$, leaving $\ge 2$ escapes. On files $c..g$, `wR` guards 0 adjacent squares and `wK` + `wP` leave $\ge 2$ escapes.
- **Subcase (c) — White has `cr` (`wK e1, wR a1/h1`), $X = bP$:** `wR` must check `bK`. On $a2, b1, h2, g1$, `K x wR` is legal (`wK e1` does not defend `a1` or `h1`). On $a8$ (resp. $h8$), `bP` cannot stand on rank 8 to block `b8` (resp. `g8`), so `Kb8` (`Kg8`) is legal. On $a3..a7$ (resp. $h3..h7$), `bK` has 3 escapes on file $b$ (resp. $g$); 1 `bP` blocks at most 1. On $c1$, `bK` has 2 escapes `b2, c2`; 1 `bP` blocks at most 1.

Hence $p = 0$ (and $\mathrm{ep} = \mathrm{None}$). $\blacksquare$

#### Part 2: Complete Classification of All 22 Reachable Checkmates ($n = 4, p = 0, \mathrm{cr} \neq 0$)

**Case 1A — Black holds castling right (`bK = e8`, `bR ∈ {a8, h8}`), White has `wK + wX` (18 positions):**
`bK` on `e8` has 5 adjacent squares $\{d8, f8, d7, e7, f7\}$.
- $wX \in \{B, N\}$: neither can cover both $d8$ and $f8$, and `wK` cannot cover both $d8$ and $f8$ (no square outside `e8`'s neighborhood attacks both $d8$ and $f8$). Impossible.
- $wX = R$: must stand on rank 8 to cover $d8, f8$, cannot be adjacent to `e8` (undefended since `wK` must stand on `e6` to cover $d7, e7, f7$), and cannot stand on `bR`'s side of `e8` (else `bR x wR`).
  - `cr = q` (`bR = a8`): `wK = e6`, `wR ∈ {g8, h8}` (**2 positions**).
  - `cr = k` (`bR = h8`): `wK = e6`, `wR ∈ {a8, b8, c8}` (**3 positions**).
- $wX = Q$:
  - Rank $\le 6$: cannot cover both $d8$ and $f8$ while checking `e8`.
  - Rank 7: `Qd7` leaves $f8$ open; `Qf7` leaves $d8$ open; **`Qe7`** covers all 5 squares $\{d8, f8, d7, e7, f7\}$ and needs `wK` to defend `e7`, giving `wK ∈ {d6, e6, f6}` for both `cr = q` and `cr = k` (**6 positions**).
  - Rank 8: cannot sit on `bR`'s side (captured by `bR`) or on `d8`/`f8` (undefended: `Kxd8/Kxf8`, since if `wK = c7` defends `d8`, `f7` is unattacked by `c7` and `Qd8`). Remaining rank-8 squares:
    - `cr = q` (`bR = a8`): `wQ = h8` requires `wK = e6` (1); `wQ = g8` also guards `f7` diagonally, allowing `wK ∈ {d6, e6}` (2) (**3 positions**).
    - `cr = k` (`bR = h8`): `wQ ∈ {a8, b8}` require `wK = e6` (2); `wQ = c8` also guards `d7` diagonally, allowing `wK ∈ {e6, f6}` (2) (**4 positions**).
- **Subtotal Case 1A:** $2 + 3 + 6 + 3 + 4 = \mathbf{18}$ positions.

**Case 1B — White holds castling right (`wK = e1`, `wR ∈ {a1, h1}`), White has `wX`, Black has lone `bK` (4 positions):**
- **Subcase 1B-i (`wR` does NOT check `bK`, so `wX` checks `bK`):** `bK` is off rank 1 and off `wR`'s file. Checking every square adjacent to the zones controlled by `Ke1` ($\{d1, d2, e2, f2, f1\}$) and `wR` (file $a$/$h$ and rank 1):
  - Files $c..g$, rank $\ge 3$: except `g3` with `Rh1` (where `h2, h3, h4, f2` are guarded, leaving 4 squares `{g4, f4, f3, g2}` — no defended `wQ` checks `g3` and covers all 4), at least 5 adjacent squares remain unguarded by `Ke1, wR`, impossible for 1 piece `wX`.
  - File $b$ ($r \ge 3$) with `Ra1` (or file $g$, $r \ge 3$ with `Rh1`): on `b8`, `Qa8` leaves `c7` open and `Qa7` leaves `c8, c7` open; on `b3..b7`, 5 squares on files $b, c$ are unguarded by `Ke1, Ra1`.
  - Rank 2 (`b2, c2` with `Ra1`; `g2` with `Rh1`):
    - `bK = c2` (`Ra1`): `{b2, b3, c3, d3}` remain; `Qd2` leaves `b3`, `Qc1` leaves `b3, d3`, `Qb1/Qd1/Qa2` leave $\ge 3$.
    - `bK = b2` (`Ra1`): `{b3, c3, c2}` remain; `Qc1` leaves `b3`, `Qb1/Qa2` leave `c3`, `Qa3` leaves `c2`.
    - `bK = g2` (`Rh1`): `Ke1` guards `f1, f2` and `Rh1` guards `g1, h1, h2, h3`, leaving ONLY `{f3, g3}` plus defending `h1` against `Kxh1`! Checking all squares that both defend `h1` and check `g2`: `Qf1` leaves `g3`, `Qg1/Qh2` leave `f3`, while **`wQ = h3`** defends `h1`, is defended by `Rh1`, checks `g2`, and covers BOTH `f3` and `g3`! Reachable via quiet move `Qd3-h3#` (**1 position**: `wK e1, wR h1, wQ h3, bK g2, cr = K`).
- **Subcase 1B-ii (`wR` attacks `bK`'s square — either directly checking `bK` or screened by `wX`):**
  - If `wR` directly checks `bK` in $M$: since `wR` cannot have moved last without losing `cr`, the last move MUST be a discovered checkmate by `wX` vacating a square strictly between `wR` and `bK`.
    - Thus `bK` cannot be adjacent to `wR` (`a2, b1, h2, g1` are ALL unreachable!).
    - `wX` cannot be $Q$ or $R$ (else it already checked `bK` before moving!).
    - `wX` cannot be $B$ or $N$ (for `bK` on $a3..a8, c1, h3..h8$, `bK` has at least two orthogonally adjacent escape squares — e.g. `b8, b7` or `b2, c2` — of opposite square colors, which no single `B` or `N` can simultaneously attack!).
    - `wX` cannot be a promoting pawn (`a7xb8=Q/R#` leaves `b8` undefended, so `Kxb8` is legal!).
    - Hence **ZERO** reachable checkmates have `wR` directly checking `bK`!
  - Therefore `wX` MUST stand on the ray between `wR` and `bK` (defended by `wR`, checking `bK` itself, having just captured a Black blocker on that square so `wR` was not checking `bK` before the last move!):
    - `wR = a1`, `bK = a8`: only `wQ = a7` covers both `b8, b7` (**1 position**: `wK e1, wR a1, wQ a7, bK a8, cr = Q`; last move `Qc5xa7#` capturing a Black piece on `a7`). (For `bK = a3..a7`, `wQ` on $a_{r-1}$ leaves $b_{r+1}$ open.)
    - `wR = h1`, `bK = h8`: mirror (**1 position**: `wK e1, wR h1, wQ h7, bK h8, cr = K`; last move `Qf5xh7#`).
    - `wR = a1`, `bK = c1`: between `a1` and `c1` lies `b1`; `wQ = b1` (defended by `Ra1`, checks `c1`) covers `b2, c2`, while `Ke1` covers `d1, d2` (**1 position**: `wK e1, wR a1, wQ b1, bK c1, cr = Q`; last move `Qb4xb1#`).
- **Subtotal Case 1B:** $1 + 3 = \mathbf{4}$ positions. **Grand Total:** $18 + 4 = \mathbf{22}$ positions.

#### Part 3: Explicit Construction of All 22 Positions from $B_{\mathrm{core}} \in \mathcal{H}$ (Sacrificial-Knight Gadget)
- **All 18 positions of Case 1A (`bK e8, bR a8/h8` frozen!):**
  - *The 13 Queen-mate positions:* Start from $B_{\mathrm{core}}(W) \in \mathcal{H}$. Keep `bK e8` and the castling rook `bR_0 ∈ {a8, h8}` untouched throughout.
    1. Move `Ng8` off `g8` (`1. Qd2 Nf6`), then `wQ` captures the unwanted Black rook (`2. Qd4 Nh5 3. Qxh8` for `cr = q`; or `2. Qd4 Nh5 3. Qxa8` for `cr = k` — zero checks to `e8`!).
    2. Walk `wRa1` and `wRh1` to squares where `bN` captures them (e.g. `Ra1->a3->d3`, `Rh1->h3->e3`, eaten by `bN` while `wQ` waits safely on `a4` — zero moves of `bK e8, bR_0`!).
    3. Walk `wK` to its target square $k_W \in \{d6, e6, f6\}$ and `wQ` to a square attacking the mating square $s \in \{e7, g8, h8, a8, b8, c8\}$ without checking `e8` (e.g., `wQ = b4` for $s = e7$, `wQ = a2/g3` for $s = g8$, `wQ = h3` for $s = h8$, `wQ = a3` for $s = a8$, `wQ = b3` for $s = b8$, `wQ = c3` for $s = c8$) while `bN` bounces harmlessly on two distant squares (e.g., `h1 <-> g3` or `a1 <-> b3`).
    4. Route `bN` onto a knight neighbor of $s$ that does not check $k_W$ (e.g., `c6 -> e7`, `f6/h6 -> g8`, `g6 -> h8`, `b6 -> a8`, `a6/c6 -> b8`, `b6/d6 -> c8`), adjust parity with one `wQ` triangulation if needed (since `wQ` can triangulate on 3 squares along its file!), have Black jump `bN -> s` on the penultimate ply, and play **`Q x bN#`**!
  - *The 5 Rook-mate positions (`wK = e6, wR ∈ {g8, h8}` for `q` or `{a8, b8, c8}` for `k`):* Same from $B_{\mathrm{core}}(W)$: first `wQ` eats the unwanted Black rook (`Rh8` or `Ra8`), then `bN` eats `wQ` and `wRa1` (keeping `wRh1` for White), `wK` walks to `e6`, `wR` sets up on the target file (rank 3, triangulating along rank 3 if parity adjustment is needed!), `bN` jumps onto $s \in \{g8, h8, a8, b8, c8\}$, and White plays **`R x bN#`**!
- **All 4 positions of Case 1B (`wK e1, wR a1/h1` frozen!):**
  Start from $B_{\mathrm{core}}(W) \in \mathcal{H}$, keeping `wK e1` and the target rook `wR_0 ∈ {a1, h1}` untouched.
  1. `1. Qd4 Ke7 2. Qxh8 Nf6 3. Qxa8` clears both Black rooks (losing `kq`).
  2. Feed the unwanted White rook (`Rh1` for `cr = Q`, `Ra1` for `cr = K`) to `bN` (e.g., `Rh1->h2` captured by `Ng4xh2`, or `Ra1->b1` captured by `Nd2xb1`; neither `g4` nor `d2` checks `Ke1`).
  3. For the 3 capture-blocker mates (`Qxa7#, Qxh7#, Qxb1#`): route `bN` onto the blocking square (`a7`, `h7`, or `b1`) FIRST (shielding `wR_0`!), then walk `bK` onto `a8`, `h8`, or `c1` (zero premature check!), position `wQ` on `c5`, `f5`, or `b4` (using a `wQ` triangulation if `stm` needs flipping!), and execute **`Q x bN#`**!
  4. For `wK e1, wR h1, wQ h3, bK g2` (`cr = K`): let `wQ` capture `bN` (zero `cr` loss), walk `bK` to `g2` with `wQ` on `d3` (triangulating `wQ` on `d3-d4-e4` while `bK` oscillates `g2 <-> g3` to match `stm = W`), and play **`Qd3-h3#`**!

Every one of the 22 positions lies in $\mathcal{H}$. By Theorem 1, $W_{\mathrm{cr}\neq 0}(4,0) = B_{\mathrm{cr}\neq 0}(4,0) = 22$. $\blacksquare$

### 5.3 Corollary 4B′: Complete Pairing for All $n \le 4$
Combining Theorems 4A and 4B with the previously proved unconditional `cr = 0` theorem $W_0(n, p) = B_0(n, p)$, we obtain:
$$W(n, p) = B(n, p) \quad \text{for all } n \in \{2, 3, 4\} \text{ and all } p \ge 0.$$

### 5.4 Theorem 4C: Complete Classification for $n = 5, |\mathrm{cr}| \ge 2$ and Exact Castling Piece Thresholds
**Statement:**
1. For $n = 5$ and $|\mathrm{cr}| \ge 2$: $W_{|\mathrm{cr}| \ge 2}(5, p) = B_{|\mathrm{cr}| \ge 2}(5, p) = 0$ for all $p \ge 1$, and
   $$W_{|\mathrm{cr}| \ge 2}(5, 0) = B_{|\mathrm{cr}| \ge 2}(5, 0) = 7$$
   (all 7 Black-mated positions and their 7 $\Phi$-mirrors lie in $\mathcal{H}$).
2. **Exact Minimum Piece Counts for Castling Checkmates:**
   - $|\mathrm{cr}| \ge 1 \implies n \ge 4$ (Theorem 4A & 4B).
   - Same-side $|\mathrm{cr}| = 2$ (`KQ` or `kq`) $\implies n \ge 5$ (achieved at $n = 5$ below).
   - Cross-side castling ($\mathrm{cr} \cap \{K,Q\} \neq \emptyset$ and $\mathrm{cr} \cap \{k,q\} \neq \emptyset$) $\implies n \ge 6$ (0 at $n=5$; achieved at $n=6$ by `wK e1, wRa1, wQ e7, wB c5, bK e8, bRa8, cr = Qq`).
   - Full castling `cr = KQkq` $\implies n \ge 8$ (0 at $n=6, 7$; achieved at $n=8$ by `wK e1, wRa1, wRh1, wQ e7, wB c5, bK e8, bRa8, bRh8, cr = KQkq`, constructively in $\mathcal{H}$ from $H_B(e,6)$ via sacrificial `bN -> e7, Qxe7#`).

**Proof:** WLOG Black is checkmated (`stm = B`).
- **$|\mathrm{cr}| \ge 3$:** Requires at least 2 kings + 3 corner rooks = 5 pieces, leaving 0 attacking pieces; neither king is in check. Impossible for $n = 5$.
- **Cross-side castling (`Kk, Kq, Qk, Qq`) at $n = 5$:** Uses `wK e1, wR a1/h1, bK e8, bR a8/h8` (4 pieces), leaving 1 piece $X$. Neither `wK e1` nor `wR a1/h1` guards any square in $\{d8, f8, d7, e7, f7\}$ or defends `e7`; thus no single piece $X$ can checkmate `bK e8` (`Qe7` allows `Kxe7`). Hence **0 positions**.
- **`cr = kq` (`bK e8, bRa8, bRh8`) at $n = 5$:** Leaves `wK + wX`. Compared to Case 1A of Theorem 4B, having BOTH `Ra8` and `Rh8` eliminates every rank-8 mate (captured by `Ra8` or `Rh8`), and $wX = P, B, N, R$ fail as in Theorem 4B. Thus **only** `wQ = e7` with `wK ∈ {d6, e6, f6}` survive (**3 positions**, all $p = 0$). All 3 are constructed directly from $B_{\mathrm{core}}(W) \in \mathcal{H}$ without moving `bK e8, bRa8, bRh8`: `bN` eats `wRa1, wRh1`, `wK` walks to `{d6, e6, f6}`, `bN -> e7`, `Qxe7#`.
- **`cr = KQ` (`wK e1, wRa1, wRh1`) at $n = 5$:** Leaves `wX + bK`. Because `Ke1` separates `b1..d1` from `f1..g1`, and no square on the board is adjacent to both file $a$ and file $h$, adding the second rook (`Rh1` to `Ra1`, or `Ra1` to `Rh1`) neither adds any new guarded square adjacent to `bK` nor defends any new mating square for `wX`! Hence the reachable checkmates are **precisely** the 4 positions of Case 1B in Theorem 4B with the second unmoved rook present (**4 positions**, all $p = 0$). All 4 are constructed from $B_{\mathrm{core}}(W) \in \mathcal{H}$ identically to Case 1B (skipping step 2 so both `Ra1, Rh1` stay untouched!).
- **Total for $n = 5, |\mathrm{cr}| \ge 2$:** $3 + 4 = \mathbf{7}$ positions.
- **Proof that `KQkq` requires $n \ge 8$:** `KQkq` consumes 6 pieces (`Ke1, Ra1, Rh1, Ke8, Ra8, Rh8`). With $n = 7$, only 1 extra piece $X$ remains, which (as in cross-side $n = 5$) cannot simultaneously check `e8`, cover `{d8, f8, d7, e7, f7}`, and be defended (`Ke1, Ra1, Rh1` guard none of them). At $n = 8$, `wK e1, wRa1, wRh1, wQ e7, wB c5, bK e8, bRa8, bRh8` is a legal checkmate (`Bc5` defends `Qe7` along `c5-e7`). $\blacksquare$

---

## 6. Theorem 5 (Exact Non-Hub Obstructions) & The Conditional BCEL Bridge ($p \le 15$)

### 6.1 Theorem 5: Concrete Parity-Locked States in $\mathrm{Reach}(\mathrm{startpos}_W) \setminus \mathrm{Reach}(\mathrm{startpos}_B)$
To prevent any false "every capture or castling loss flips parity" shortcut (Gate 1), we prove five sharp non-hub counterexamples, culminating in a 28-piece `cr = 0` parity-locked state:

1. **Single-Step Non-Hub Pawn (`n = 32, p = 16, cr = KQkq`):** $P_1 = (B_0 + a2{\to}a3, B, KQkq, \mathrm{None})$ (likewise $f2{\to}f3, h2{\to}h3$). Because `KQkq` is intact and all 15 other pawns are unmoved, no king, rook, queen, or bishop can move; knights returning to $\{b1, g1\}$ and $\{b8, g8\}$ make even sums of moves. Hence in any legal path, $m_W$ is odd and $m_B$ is even, which satisfies $m_W = m_B + 1$ (from $\mathrm{startpos}_W$) but violates $m_W = m_B$ (from $\mathrm{startpos}_B$).
2. **Pseudo-EP Sensitivity (`n = 32, p = 16, cr = KQkq`):** Under raw-FEN pseudo-EP, $P_2 = (B_0 + e2{\to}e4, B, KQkq, \mathrm{ep} = e3) \notin \mathcal{H}$ (even though $\mathrm{ep} = \mathrm{None}$ IS in $\mathcal{H}$ by Proposition 2.2!): the final ply MUST be `e2-e4`, before which all 16 pawns were unmoved with `KQkq` intact, forcing $m_W, m_B$ both even before `e2-e4`, impossible with White to move from $\mathrm{startpos}_B$.
3. **Full Castling Loss Without Hub Entry (`n = 32, p = 16, cr = 0`):**
   $$P_3 = (B_0 + a2{\to}a3 + h2{\to}h3 + a7{\to}a6 + h7{\to}h6 + Ra1{\to}a2 + Rh1{\to}h2 + Ra8{\to}a7 + Rh8{\to}h7,\ W,\ 0,\ \mathrm{None}) \notin \mathcal{H}.$$
   *Proof:* Reached from $\mathrm{startpos}_W$ by `1. a3 a6 2. h3 h6 3. Ra2 Ra7 4. Rh2 Rh7`. Because $b2..g2$ and $b7..g7$ are unmoved and $a3, h3, a6, h6$ are occupied, the four rooks are strictly confined to the bipartite 3-vertex trees $\{b1{-}a1{-}a2\}$, $\{g1{-}h1{-}h2\}$, $\{b8{-}a8{-}a7\}$, $\{g8{-}h8{-}h7\}$, so each rook reaching its rank-2/7 square makes an odd number of moves. Counting parities: $m_W \equiv 2 + 1 + 1 + 0 \equiv 0 \pmod 2$ and $m_B \equiv 2 + 1 + 1 + 0 \equiv 0 \pmod 2$, impossible for $\mathrm{stm} = W$ from $\mathrm{startpos}_B$ ($m_B = m_W + 1$).
4. **The 28-Piece Knightless Cage Trap (`P_trap` with `cr = KQkq` AND `P_trap_cr0` with `cr = 0`):**
   From $\mathrm{startpos}_W$, let the four knights die to the non-triangulating diagonal pawn captures `b2xa3`, `g2xh3`, `b7xa6`, `g7xh6`:
   - `P_trap` (`n = 28, p = 16, cr = KQkq`, White to move): `Nb8, Ng8` died on `a3` (light) and `h3` (dark) — regardless of which knight died on which square, their move sum is $(\text{dark}\to\text{light}) + (\text{light}\to\text{dark}) = \text{odd} + \text{odd} = \text{even}$! Likewise `Nb1, Ng1` died on `a6` (dark) and `h6` (light) $\Rightarrow$ even. Meanwhile `Bc1` is trapped on the 2-vertex bipartite graph $\{c1, b2\}$ (blocked by `a3, d2`), `Bf1` on $\{f1, g2\}$ (blocked by `h3, e2`), `Bc8` on $\{c8, b7\}$, `Bf8` on $\{f8, g7\}$; all other back-rank pieces are blocked. Thus $m_W \equiv 2 + 0 \equiv 0$ and $m_B \equiv 2 + 0 \equiv 0 \pmod 2$, proving `P_trap` $\notin \mathcal{H}$!
   - `P_trap_cr0` (`n = 28, p = 16, cr = 0`, White to move): append `Ra1-b1, Ra8-b8, Rh1-g1, Rh8-g8` to `P_trap`. Because all four pawn captures occurred, all four knights HAD to die on `{a3, h3, a6, h6}` (no rook could capture a knight!). Each rook is confined to a 2-square edge (`{a1,b1}`, `{h1,g1}`, `{a8,b8}`, `{h8,g8}`), contributing $+1 \bmod 2$ each: $m_W \equiv 2 + 1 + 1 \equiv 0$ and $m_B \equiv 2 + 1 + 1 \equiv 0 \pmod 2$. Thus **`P_trap_cr0` $\in \mathrm{Reach}(\mathrm{startpos}_W) \setminus \mathrm{Reach}(\mathrm{startpos}_B)$ despite having $n = 28$, zero knights, and $\mathrm{cr} = 0$!**
5. **Back-Rank King Cage (`n = 31, p = 16, cr = kq`):** $P_{\mathrm{evil5}} = (B_0 - Qd1 + Ke1{\to}d1, B, kq, \mathrm{None})$ (reached when a Black knight captures `Qd1` and returns to `b8`, and White plays `Ke1-d1`): all 16 pawns are unmoved, all 4 knights return home (even), `Ra1, Rh1` are trapped on $\{a1,b1\}, \{h1,g1\}$ (even to return), and `Ke1` is trapped on $\{e1, d1\}$ (odd to end on `d1`). Thus $m_W$ is odd, $m_B$ is even $\Rightarrow P_{\mathrm{evil5}} \notin \mathcal{H}$. $\blacksquare$

### 6.2 The Conditional Bridge: Bipartite-Cage Escape Lemma (BCEL $\implies$ All $p \le 15$ and All $n \le 17$)
Every single counterexample in Theorem 5 lies inside a single structural cage:

**Definition (The 16-Pawn Bipartite Cage $\mathcal{L}$):** A reachable state $P$ lies in $\mathcal{L}$ iff:
1. $p(P) = 16$ with every White pawn on rank 2 or 3 and every Black pawn on rank 7 or 6;
2. `d2, e2, d7, e7` are unmoved; `b2 ∈ {b2, a3}`, `c2 ∈ {c2, b3}`, `g2 ∈ {g2, h3}`, `a2 ∈ {a2, a3, b3}`, `f2 ∈ {f2, f3, e3, g3}`, `h2 ∈ {h2, h3, g3}` (and Black mirrors);
3. Every surviving back-rank piece lies inside its bipartite home star (`Ra1 ∈ {a1,a2,b1}`, `Rh1 ∈ {h1,h2,g1}`, `Bc1 ∈ {c1,b2}`, `Qd1 ∈ {d1,c2}`, `Bf1 ∈ {f1,g2}`, `Ke1 ∈ {d1,e1,f1}`, and Black mirrors).

**Conditional Lemma (BCEL — OPEN):** *For every legal game $\gamma = (P_0, \dots, P_T)$ from $\mathrm{startpos}_W$, let $t^*$ be the first ply at which $P_{t^*} \notin \mathcal{L}$ (or at which $N \times N$ or a 2-color star capture $R \times N / K \times N$ occurs). Then $P_{t^*} \in \mathcal{H}$ (or $P_{t^*+1} \in \mathcal{H}$ if $m_{t^*}$ is a double pawn push and $t^* < T$).*

**Proposition 6.1 (Consequence of BCEL):** Assuming BCEL,
$$W(n, p) = B(n, p) \quad \text{for ALL } (n, p) \text{ with } p \le 15$$
— in particular, for **ALL $n \le 17$** (since $n \le 17 \implies p \le n - 2 \le 15$) and all $18 \le n \le 31$ with $p \le 15$!

**Proof:** Every state in $\mathcal{L}$ has $p = 16$. Therefore any legal witness game $\gamma : \mathrm{startpos}_W \to^* M$ to a state $M$ with $p(M) \le 15$ MUST exit $\mathcal{L}$ at some first step $t^* \le T$ (and if $m_{t^*}$ is a double pawn push, $p(P_{t^*}) = 16 > p(M)$ so $t^* < T$). By BCEL and forward closure of $\mathcal{H}$, $M \in \mathcal{H}$. Theorem 1 yields $W(n, p) = B(n, p)$. $\blacksquare$

*(What is proved vs. still open for BCEL: Theorem 3C proves BCEL completely when $t^* = t_1$, i.e., when the game exits $\mathcal{L}$ on its first non-knight move, and our stress tests verified the hardest multi-move exits such as `P_trap + a3-a4` via `b2-b3->b3xa4`, `P_trap2 + d2-d3` via pushing `d3` before `f2xe3`, `Ra1 x N` on `{a1, a2}` via dark `a1` vs light `a2`, and `P_evil2/P_evil3 + Ke1-d1` via `b1-b2-c1` / `a3-a4-b4` king triangles. Closing BCEL rigorously requires an exhaustive multi-move case proof across all combinations of the residual 14-move alphabet $\mathcal{A}_{\mathrm{cage}}$ before the exit $t^*$.)*

---

## 7. Exact Taxonomy of Minimal Obstructions Blocking Direct Bottom-Up Proofs

For direct bottom-up synthesis (constructing $M$ from a hub without analyzing the full witness game $\gamma$), our Gate-1 audit identified the exact minimal piece thresholds where naive bottom-up approaches fail:

| Minimal $(n, p, \mathrm{cr})$ | Exact Concrete Chess Position / Mechanism | Why Naive Bottom-Up Fails (and How It Is Handled) |
| :--- | :--- | :--- |
| **$n = 3, p = 0, \mathrm{cr} = 0$** | `wK c7, wQ b7, bK a8` (`stm = B`) | **Stalemate-Mirror Predecessor Trap:** Naive retraction `Qb6` yields `(wK c7, wQ b6, bK a8, W)`, whose $\mathrm{flip\_stm}$ is stalemate for Black — hence **unreachable**! Fixed in Lemma 5.1 by retracting to `b1` (leaving `Ka8-a7` legal). |
| **$n = 4, p = 0, \mathrm{cr} = Q$** | `wK e1, wR a1, wQ a7, bK a8` (`stm = B`) | **Zero $n$-Piece Predecessors (Castling Blocker):** Removing `wQ a7` exposes `bK a8` to illegal check from unmoved `Ra1`; every legal predecessor has $\ge 5$ pieces (`Qc5xa7#` capturing a Black blocker on `a7`). Handled in Theorem 4B. |
| **$n = 4, p = 2, \mathrm{cr} = 0$** | `wK b6, wP b7, wP c7, bK a8` (`stm = B`) | **Zero $n$-Piece Predecessors (Pawn Capture):** `b6` is occupied by `wK`, so `wP b7` MUST have just captured a Black piece on `b7` (`a6xb7#` or `c6xb7#`). |
| **$n = 4, p = 0, \mathrm{cr} = q$** | `wK e6, wQ e7, bK e8, bR a8` (`stm = B`) | **Frozen Castling Waiting-Move Deadlock:** Black has 0 legal moves preserving `cr = q`, preventing direct placement after liquidation. Solved by the **Sacrificial-Knight Gadget** (`bN -> e7, Qxe7#`). |
| **$n = 5, p = 0, \mathrm{cr} = 0$** | `bK h8, wR a8, wK f8 -> e7#` escaping `bB b4+ / bN d6+` | **Double-Check Cross-Checkmate & Pinned-Interposition Wall:** First piece count where $P_{T-1}$ can be forced into double check or pinned interposition (impossible at $n = 4$ because pinning the enemy checker requires a second White slider). |
| **$n = 5, |\mathrm{cr}| = 1$** | `bK e8, bR a8` + `wK` + 2 free pieces (incl. `p = 2`: `wK e6, wP d7, wP e7`) | **Combinatorial Explosion Wall:** Hundreds of distinct 2-piece mating geometries (including `B+B, B+N, N+N, P+P` and self-blocking Black pieces), defeating hand-exhaustive listing (whereas $|\mathrm{cr}| \ge 2$ at $n = 5$ still has only 7 mates, Theorem 4C). |
| **$n \ge 6, p \ge 2$** | Doubled `e2/e3` pawns (`d2xe3`), `2K + 6P` rank-7 deadlocks, promoted corner bishop behind unmoved `b7` | **Retrograde Reachability Wall:** Direct hub-to-$M$ construction cannot assume `e3` came from `e2-e3`, and must solve full pawn-capture-budget, promotion-color, and locked-cage order-of-entry retrograde problems. This proves why **witness-game interception (BCEL / Theorem 3)** — which preserves the suffix of $\gamma$ untouched — is the mathematically superior path above $n = 4$. |
