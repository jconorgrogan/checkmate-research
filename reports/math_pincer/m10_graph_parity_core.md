# Graph-Theoretic Parity-Core, Fiber Homology, and Two-Sided Pincer Theory for the Chess Checkmate Symmetry Problem ($W = B$)

**Author:** M10 — Graph-Theoretic Parity-Core & Homology Theorist  
**Mode:** 100% Pure Mathematics (Zero Computation)  
**Target:** Structural characterization of the Unpaired Core $\mathcal{U}$, fiber cohomology $H^1(-;\mathbb{Z}/2\mathbb{Z})$, exact quotient criteria connecting turn-reversal to $\mathcal{P}$-absorption, and a sharp pure graph-theoretic pincer for proving $\mathcal{U} \cap \mathcal{M} = \emptyset$.

---

## Executive Scorecard of Rigorous Results

| # | Result | Status | Scope / Exact Statement |
|---|--------|--------|-------------------------|
| **1** | **Automorphic Pairing & Path-Confinement** (Thms 1.1–1.3) | **Proved (Unconditional)** | $R(s_0) = \mathcal{P} \sqcup \mathcal{U}$; $\tau(\mathcal{P})=\mathcal{P}$ pairs all checkmates in $\mathcal{P}$; $\mathcal{P}$ is forward-closed, $\mathcal{U}$ is backward-closed; **every** legal walk $s_0 \leadsto v \in \mathcal{U}$ stays 100% inside $\mathcal{U}$. Strong $W=B$ ($\mathcal{U}\cap\mathcal{M}=\emptyset$) $\iff$ $\mathcal{P}$ is a directed $(s_0,\mathcal{M})$-vertex separator. |
| **2** | **Opening Collapse** (Thm 1.4) | **Proved (Unconditional)** | Explicit 8-ply & 4-ply witnesses prove all 5 slider hubs (`b3,c3,d3,e3,g3`) and all 8 double pushes (`a4..h4`) collapse into $\mathcal{P}$ (at ply 1 under legal-EP; all ply-2 children under phantom-EP), and likewise all 13 Black mirrors. At most **7** ply-1 and **49** ply-2 positions survive in $\mathcal{U}^*$. |
| **3** | **16-Stratum Unpaired Spine & `cr = 0` Refutation** (Thms 2.1–2.2) | **Proved (Unconditional) + Conditional Scope of `SA-19`** | **Disproves** the naive claim "$cr(v)=0 \implies v \in \mathcal{P}$": all 16 castling-flag copies of the start board $s_0^{(c)} = (B_0, W, c, \varnothing)$ ($c \in \{0,1\}^4$), including **`cr = 0`** (16-ply explicit witness) and the rook cage $v_{\text{rook}}$ (12-ply witness), lie **strictly in $\mathcal{U}$**. By contrast, `1. f3 f6 2. Kf2 Kf7` (`cr = 0`) lies in $\mathcal{P}$ (15-ply King-triangle witness). Crucially, because $V_{cr=0}$ is **forward-closed**, `SA-19` ($\mathcal{U}\cap\mathcal{M}\cap V_{cr=0}=\emptyset$) forces the **Vampire-Ancestral Core** $\mathcal{U}^* := \mathcal{U}\cap\mathrm{Anc}_{\mathcal{U}}(\mathcal{M})$ to satisfy **$\mathcal{U}^* \cap V_{cr=0} = \emptyset$**. |
| **4** | **Fiber Homology & Exact $K_4$ Quotient Criterion** (Thms 3.1–3.5) | **Proved (Unconditional)** | Check-free reversible fibers $F_\alpha^0$ are alternating bipartite double covers of $\Gamma_\alpha=(X_\alpha;E_W,E_B)$; turn-reversal requires a non-zero edge-parity cocycle $\omega \in H^1(\Gamma_\alpha;\mathbb{Z}/2\mathbb{Z})$. Complete piece-type bipartiteness theorem (including proof that King obstacle graphs have **no induced $C_5$** yet **do** admit induced $C_7$, e.g. `a2-b1-c1-d2-d3-c4-b3-a2`). Resolves the $\rho \neq \tau$ subtlety via the Klein four-group $K_4=\langle\tau,\rho\rangle$: every $v\in\mathcal{U}\cap V_0$ is either **Regime A** (parity-locked in $\mathcal{Q}$, zero turn-reversal paths $\rho(v)\leadsto v$) or **Regime B** (board-asymmetric: $\pi_\rho(v)\notin\pi_\rho(R(\tau(s_0)))$). |
| **5** | **Maximal Backward-Closed Bipartite Cage $\mathcal{K}_{\max}$ & Non-Fiber Toggles** (Thms 4.1–4.4) | **Proved (Unconditional)** | Constructs the exact maximal pawn-intact backward-closed cage $\mathcal{K}_{\max} \subseteq \mathcal{U}$ (allowing all 6 frozen captures `{Bc1,Qd1,Bf1,bc8,qd8,bf8}` under exact castling guards), proves $\mathcal{K}_{\max}\cap\mathcal{P}=\emptyset$ and **$\mathcal{K}_{\max}\cap\mathcal{M}=\emptyset$**, proves three non-fiber collapse mechanisms (Commuting-Diamond, Double-Push Split/Compress, Capture-Mediated Parity Injection / Pawn-Pre-Push Injection), and identifies the **sole surviving exit channel** from $\mathcal{K}_{\max}$ into $\mathcal{U}$: the **`{a,f,h}`-pawn-captures-knight corridor** (explicit witness `5. axb3` $\in \mathcal{U}$ at `cr = 15`, plus Gate-3 EP exception). |
| **6** | **3-Lemma Pincer Reduction** (§5) | **Open Program (Explicitly Scoped)** | Reduces $\mathcal{U}\cap\mathcal{M}=\emptyset$ (given `SA-19`) to sealing the `{a,f,h}`-pawn-captures-knight corridor (P1), Regime-B shuttle starvation (P2), and the rank-7 diagonal-capture EP edge case (P3). |

---

## 1. Exact State-Space Model, Automorphic Involution $\tau$, and the $(\mathcal{P}, \mathcal{U})$ Decomposition

### 1.1 The Legal Chess Digraph and Color-Flip Automorphism

Let $\mathcal{S} = \{a,\dots,h\} \times \{1,\dots,8\}$ be the $8\times 8$ chessboard. A **Markovian legal chess state** is a tuple
$$v = (B, s, cr, ep)$$
consisting of:
1. $B: \mathcal{S} \to \{\varnothing\} \cup (\{W,B\} \times \{K,Q,R,B,N,P\})$, a legal piece placement (exactly one king of each color, no pawns on ranks $1$ or $8$, and the non-moving king not in check);
2. $s = \mathrm{stm}(v) \in \{W, B\}$, the side to move;
3. $cr = \mathrm{cr}(v) = (WK, WQ, BK, BQ) \in \{0,1\}^4$, the 4-bit castling-rights mask (with each bit $0$ if the corresponding king or corner rook is not on its home square);
4. $ep = \mathrm{ep}(v) \in \{\varnothing\} \cup (\{a,\dots,h\}\times\{3,6\})$, the en passant target square (on rank $3$ only if $s=B$; on rank $6$ only if $s=W$).

Let $G = (V, E)$ be the finite directed graph whose vertices are all legal chess states and whose directed edges $(u, v) \in E$ correspond to legal single-ply moves (ignoring move-count history rules: 50-move and threefold repetition draws do not restrict vertex reachability in $G$; see Remark 1.1). Denote by $s_0 = (B_0, W, (1,1,1,1), \varnothing)$ the standard initial position, and by
$$\mathcal{M} := \{v \in V : \mathrm{in\_check}(v) \text{ and } \deg^+(v) = 0\} = \mathcal{M}_W \sqcup \mathcal{M}_B$$
the terminal checkmate set, partitioned into $\mathcal{M}_W := \{m \in \mathcal{M} : \mathrm{stm}(m) = B\}$ (White delivers checkmate / White wins) and $\mathcal{M}_B := \{m \in \mathcal{M} : \mathrm{stm}(m) = W\}$ (Black delivers checkmate / Black wins).

**Remark 1.1 (State-Space Conventions and Equivariant Quotients).**
Two standard conventions exist for `ep`:
- **Canonical Legal-EP Space $V_{\mathrm{leg}}$ (Bisimulation Quotient):** `ep(v)` is set to a target square if and only if at least one *strictly legal* en passant capture exists in $v$ (so two states are identical iff their future move trees are isomorphic). Under this convention, every checkmate $m \in \mathcal{M}$ automatically has $\mathrm{ep}(m) = \varnothing$ (a legal en passant capture would be a legal move, contradicting $\deg^+(m)=0$).
- **Strict FEN / Phantom-EP Space $V_{\mathrm{FEN}}$:** `ep(v)` is set on every double pawn push regardless of whether a legal en passant capture exists.
- **Board-Only Projection $V_{\mathrm{board}}$:** Forgets $(cr, ep)$, projecting $(B, s, cr, ep) \mapsto (B, s)$.

Let $\sigma: \mathcal{S} \to \mathcal{S}$ be vertical rank reflection, $\sigma(f, r) := (f, 9-r)$ (note: **not** $180^\circ$ rotation, which would swap King and Queen files `e`/`d` and kingside/queenside castling!). Define the **color-flip involution** $\tau: V \to V$ by
$$\tau(B, s, cr, ep) := \big(\sigma(\overline{B}),\; \bar{s},\; \overline{cr},\; \sigma(ep)\big),$$
where $\overline{B}$ swaps piece colors $W \leftrightarrow B$, $\bar{s}$ swaps $W \leftrightarrow B$, $\overline{(WK,WQ,BK,BQ)} := (BK,BQ,WK,WQ)$, and $\sigma(\varnothing)=\varnothing$.

**Proposition 1.0 (Exact Automorphic Properties of $\tau$).**
1. $\tau^2 = \mathrm{id}_V$ and $\tau$ is **fixed-point-free** on $V$ (since $\mathrm{stm}(\tau(v)) = \overline{\mathrm{stm}(v)} \neq \mathrm{stm}(v)$).
2. $\tau$ is an **exact graph automorphism** of $G = (V, E)$ under both $V_{\mathrm{leg}}$ and $V_{\mathrm{FEN}}$: $(u,v) \in E \iff (\tau(u), \tau(v)) \in E$.
3. $\tau(\mathcal{M}_W) = \mathcal{M}_B$ and $\tau(\mathcal{M}_B) = \mathcal{M}_W$.
4. At the starting position, $\sigma(\overline{B_0}) = B_0$ and $\overline{cr(s_0)} = cr(s_0)$, so $\tau(s_0) = (B_0, B, (1,1,1,1), \varnothing)$ is the **exact same board and castling state as $s_0$ with Black to move**.

*Proof.* Every rule of chess (piece movement vectors, pawn advance direction $+1$ vs $-1$, double push from rank $2$ vs $7$, en passant rank $5/6$ vs $4/3$, promotion rank $8$ vs $1$, kingside castling `e1-g1`/`h1-f1` vs `e8-g8`/`h8-f8`, queenside castling `e1-c1`/`a1-d1` vs `e8-c8`/`a8-d8`, check, and checkmate) is invariant under $(f,r) \mapsto (f,9-r)$ coupled with color exchange. Square color reverses ($f+(9-r) \equiv f+r+1 \pmod 2$), which affects no chess rule. $\square$

---

### 1.2 The Paired Sea $\mathcal{P}$, Unpaired Core $\mathcal{U}$, and Vampire-Ancestral Core $\mathcal{U}^*$

For any $x \in V$, let $R(x) := \{v \in V : x \leadsto v\}$ denote the set of vertices reachable from $x$ by a (possibly empty) directed walk in $G$. Because $\tau$ is an involution automorphism:
$$v \in R(\tau(s_0)) \iff \tau(v) \in R(s_0), \qquad \text{i.e., } R(\tau(s_0)) = \tau(R(s_0)).$$

We partition the reachable chess graph $R(s_0)$ into two disjoint sets:
$$\mathcal{P} := R(s_0) \cap R(\tau(s_0)) = R(s_0) \cap \tau(R(s_0)) \qquad \text{(\textbf{The Paired Sea})},$$
$$\mathcal{U} := R(s_0) \setminus R(\tau(s_0)) = R(s_0) \setminus \tau(R(s_0)) \qquad \text{(\textbf{The Unpaired Core})}.$$

A reachable checkmate $m \in \mathcal{M} \cap R(s_0)$ is called a **vampire** if its mirror twin $\tau(m)$ is unreachable from $s_0$—equivalently, $m \in \mathcal{M} \cap \mathcal{U}$. We further define the **Vampire-Ancestral (Co-Reachable) Core**:
$$\mathcal{U}^* := \{v \in \mathcal{U} : R_{G[\mathcal{U}]}(v) \cap \mathcal{M} \neq \emptyset\},$$
consisting of all vertices in $\mathcal{U}$ from which a vampire checkmate can be reached inside $\mathcal{U}$.

**Theorem 1.1 (Automorphic Pairing & Vampire Reduction).**
1. $\tau(\mathcal{P}) = \mathcal{P}$, and $\tau$ restricts to an exact bijection $\mathcal{P} \cap \mathcal{M}_W \xrightarrow{\;\sim\;} \mathcal{P} \cap \mathcal{M}_B$.
2. Consequently, $|\mathcal{P} \cap \mathcal{M}_W| = |\mathcal{P} \cap \mathcal{M}_B|$, and the global checkmate imbalance is concentrated entirely on $\mathcal{U}$:
   $$|\mathcal{M}_W \cap R(s_0)| - |\mathcal{M}_B \cap R(s_0)| = |\mathcal{M}_W \cap \mathcal{U}| - |\mathcal{M}_B \cap \mathcal{U}|.$$
3. The **Strong $W=B$ Conjecture** (No Vampires: $\mathcal{U} \cap \mathcal{M} = \emptyset$) holds if and only if $\mathcal{U}^* = \emptyset$, and implies $|\mathcal{M}_W \cap R(s_0)| = |\mathcal{M}_B \cap R(s_0)|$ via the canonical involution $\tau$.

*Proof.* If $v \in \mathcal{P} = R(s_0) \cap \tau(R(s_0))$, then $\tau(v) \in \tau(R(s_0)) \cap \tau^2(R(s_0)) = \mathcal{P}$. By Prop. 1.0(3), $\tau$ exchanges $\mathcal{P}\cap\mathcal{M}_W$ and $\mathcal{P}\cap\mathcal{M}_B$. The remaining identities follow from $R(s_0) = \mathcal{P} \sqcup \mathcal{U}$ and the definition of $\mathcal{U}^*$. $\square$

**Lemma 1.1 (Equivariant Quotient Descent).**
Let $q: V \to \widetilde{V}$ be any $\tau$-equivariant projection (such as $V_{\mathrm{FEN}} \to V_{\mathrm{leg}}$ or $V_{\mathrm{leg}} \to V_{\mathrm{board}}$) so that $q \circ \tau = \tilde{\tau} \circ q$. If $m \in \mathcal{P}$ (in $V$), then $q(m) \in \widetilde{\mathcal{P}} := q(R(s_0)) \cap \tilde{\tau}(q(R(s_0)))$. Contrapositively, if $\mathcal{U} \cap \mathcal{M} = \emptyset$ in the finer state space $V_{\mathrm{FEN}}$ (resp. $V_{\mathrm{leg}}$), then **no vampires exist** in $V_{\mathrm{leg}}$ or $V_{\mathrm{board}}$ either.

*Proof.* $m \in \mathcal{P} \implies m, \tau(m) \in R(s_0) \implies q(m), \tilde{\tau}(q(m)) = q(\tau(m)) \in q(R(s_0))$. $\square$

*(Warning: The converse can fail—two vertices $v_1, v_2$ with the same board $q(v_1)=q(v_2)$ and different `cr` could have $v_1 \in \mathcal{U}$ while $v_2 \in \mathcal{P}$, making $q(v_1)$ paired in $V_{\mathrm{board}}$ even though $v_1 \in \mathcal{U}$ in $V_{\mathrm{leg}}$. Thus proving $\mathcal{U} \cap \mathcal{M} = \emptyset$ in $V_{\mathrm{leg}}$ is strictly stronger than proving board-level $W = B$!)*

---

### 1.3 Forward-Closure of $\mathcal{P}$, Total Path-Confinement of $\mathcal{U}$, and Barrier Separators

**Theorem 1.2 (Forward-Closure of $\mathcal{P}$ and Total Path-Confinement of $\mathcal{U}$).**
1. **($\mathcal{P}$ is Forward-Closed / Upper Set):** For every edge $(u, v) \in E$, if $u \in \mathcal{P}$ then $v \in \mathcal{P}$. Equivalently, $R(\mathcal{P}) = \mathcal{P}$.
2. **($\mathcal{U}$ is Backward-Closed / Lower Set):** For every edge $(u, v) \in E$ with $u \in R(s_0)$, if $v \in \mathcal{U}$ then $u \in \mathcal{U}$.
3. **(Total Path-Confinement):** Let $v \in \mathcal{U}$. Then **every** legal directed walk $s_0 = v_0 \to v_1 \to \dots \to v_k = v$ from $s_0$ to $v$ in $G$ (not merely shortest paths, and including walks with cycles!) satisfies
   $$v_0, v_1, \dots, v_k \in \mathcal{U}.$$
   In particular, **no legal chess game leading to a vampire may ever touch even a single vertex of $\mathcal{P}$ at any intermediate ply.**

*Proof.* (1) If $u \in \mathcal{P} = R(s_0) \cap R(\tau(s_0))$ and $(u,v)\in E$, concatenating $(u,v)$ onto walks $s_0 \leadsto u$ and $\tau(s_0) \leadsto u$ gives $v \in R(s_0) \cap R(\tau(s_0)) = \mathcal{P}$.  
(2) Contrapositive of (1): if $u \in R(s_0) \setminus \mathcal{U} = \mathcal{P}$, then $v \in \mathcal{P}$, contradicting $v \in \mathcal{U}$.  
(3) By induction on $j$: if some $v_j \in \mathcal{P}$, repeated application of (1) gives $v_k = v \in \mathcal{P}$, contradiction. $\square$

**Corollary 1.3 (Barrier Deletion & Directed Separator Theorem).**
Let $S \subseteq \mathcal{P}$ be any certified subset of the Paired Sea, and let $Z \subseteq V$ be any **forward-closed, vampire-free sink** (meaning $R(Z) = Z$ and $Z \cap \mathcal{M} \cap \mathcal{U} = \emptyset$). Then:
1. Deleting $S$ from $G$ preserves $\mathcal{U}$ identically: $R_{G \setminus S}(s_0) \supseteq \mathcal{U}$ and $G[\mathcal{U}] \subseteq G \setminus S$.
2. Deleting $S \cup Z$ from $G$ preserves the Vampire-Ancestral Core $\mathcal{U}^*$ identically: every walk $s_0 \leadsto m \in \mathcal{U} \cap \mathcal{M}$ lies entirely inside $G \setminus (S \cup Z)$.
3. **(Exact Separator Characterization):**
   $$\mathcal{U} \cap \mathcal{M} = \emptyset \iff \mathcal{P} \text{ is a directed }(s_0, \mathcal{M})\text{-vertex separator in } G.$$

*Proof.* (1) Follows immediately from Theorem 1.2(3). (2) If a walk $s_0 \leadsto v \leadsto m \in \mathcal{U} \cap \mathcal{M}$ touched any $z \in Z$, then forward-closure $R(Z) = Z$ would force $m \in Z$, contradicting $Z \cap \mathcal{M} \cap \mathcal{U} = \emptyset$. (3) $(\Leftarrow)$ If every walk $s_0 \leadsto m \in \mathcal{M}$ hits $\mathcal{P}$, then by Theorem 1.2(1) $m \in \mathcal{P}$, so $m \notin \mathcal{U}$. $(\Rightarrow)$ If $\mathcal{U}\cap\mathcal{M}=\emptyset$, every $m \in \mathcal{M}\cap R(s_0)$ lies in $\mathcal{P}$, so every walk $s_0 \leadsto m$ hits $\mathcal{P}$ at $m$. $\square$

---

### 1.4 Exact Opening Collapse: 13 of 20 Moves Eliminated at Ply 1

**Theorem 1.4 (Opening Pruning of $\mathcal{U}$ and $\mathcal{U}^*$).**
1. All **5 slider-hub openings** $w \in \{\texttt{b3}, \texttt{c3}, \texttt{d3}, \texttt{e3}, \texttt{g3}\}$ enter $\mathcal{P}$ at ply 1 (in both $V_{\mathrm{leg}}$ and $V_{\mathrm{FEN}}$).
2. All **8 double pawn pushes** $w \in \{\texttt{a4}, \dots, \texttt{h4}\}$ enter $\mathcal{P}$ at ply 1 in $V_{\mathrm{leg}}$, and every ply-2 child of `1. x4` lies in $\mathcal{P}$ in $V_{\mathrm{FEN}}$.
3. Consequently, **only 7 of 20 White opening moves** can lie in $\mathcal{U}^*$:
   $$\mathcal{O}_W := \{\texttt{a3}, \texttt{f3}, \texttt{h3}, \texttt{Na3}, \texttt{Nc3}, \texttt{Nf3}, \texttt{Nh3}\}.$$
4. For every $w_1 \in \mathcal{O}_W$ and every Black reply $b_1$ outside the mirror 7-set $\mathcal{O}_B := \{\texttt{a6}, \texttt{f6}, \texttt{h6}, \texttt{Na6}, \texttt{Nc6}, \texttt{Nf6}, \texttt{Nh6}\}$, the ply-2 position `1. w1 b1` enters $\mathcal{P}$ (in $V_{\mathrm{leg}}$, and all its ply-3 children enter $\mathcal{P}$ in $V_{\mathrm{FEN}}$). Hence **at most $7 \times 7 = 49$ of 400 ply-2 positions** survive in $\mathcal{U}^*$.

*Proof.*
- **Part (1):** Starting from $\tau(s_0)$ (Black to move first), we exhibit explicit legal 8-ply walks (4 Black moves, 4 White moves $\implies \mathrm{stm}=B$, `cr = 15`, `ep = \varnothing`) landing on each `1. x3`:
  - `1. b3`: `1... Nf6 2. b3 Ng8 3. Bb2 Nf6 4. Ba3 Ng8 5. Bc1` (diagonal `c1-b2-a3`, no checks).
  - `1. c3`: `1... Nf6 2. c3 Ng8 3. Qc2 Nf6 4. Qb3 Ng8 5. Qd1` (diagonal `d1-c2-b3`, no checks).
  - `1. d3`: `1... Nf6 2. d3 Ng8 3. Bd2 Nf6 4. Be3 Ng8 5. Bc1` (diagonal `c1-d2-e3`, no checks).
  - `1. e3`: `1... Nf6 2. e3 Ng8 3. Be2 Nf6 4. Bd3 Ng8 5. Bf1` (diagonal `f1-e2-d3`, no checks).
  - `1. g3`: `1... Nf6 2. g3 Ng8 3. Bg2 Nf6 4. Bh3 Ng8 5. Bf1` (diagonal `f1-g2-h3`, no checks).
- **Part (2):** For any $x \in \{a,\dots,h\}$, from $\tau(s_0)$ play the legal 4-ply walk `1... Nf6 2. x3 Ng8 3. x4` (2 Black moves, 2 White moves $\implies \mathrm{stm}=B$, `cr = 15`). Since Black has no pawn on rank $4$, no legal en passant capture exists, so this lands identically on `1. x4` in $V_{\mathrm{leg}}$. In $V_{\mathrm{FEN}}$, appending any Black ply-2 reply `m_B` gives `1... Nf6 2. x3 Ng8 3. x4 m_B`, which yields the exact same state (including `ep` if `m_B` is a double push, and `ep = \varnothing` otherwise) as `1. x4 m_B`. Since `1. x4` is not a checkmate, no path to $\mathcal{M}$ through `1. x4` stays in $\mathcal{U}$.
- **Part (4):** Let $w_1 \in \mathcal{O}_W$. Choose a non-interfering White knight shuttle $s_W \in \{\texttt{Ng1-f3-g1}, \texttt{Nb1-c3-b1}\}$: if $w_1 \in \{\texttt{a3}, \texttt{Na3}, \texttt{Nc3}\}$, choose `Nf3`/`Ng1`; if $w_1 \in \{\texttt{f3}, \texttt{h3}, \texttt{Nf3}, \texttt{Nh3}\}$, choose `Nc3`/`Nb1`.
  - If $b_1 \in \{\texttt{b6}, \texttt{c6}, \texttt{d6}, \texttt{e6}, \texttt{g6}\}$, let $(B_1, B_2, B_3)$ be Black's mirror slider 3-cycle on ranks 6–8 (`Bb7-a6-c8`, `Qc7-b6-d8`, `Bd7-e6-c8`, `Be7-d6-f8`, `Bg7-h6-f8`). From $\tau(s_0)$, play the 7-ply walk:
    $$\text{Ply 1 (B): } b_1,\;\; \text{Ply 2 (W): } w_1,\;\; \text{Ply 3 (B): } B_1,\;\; \text{Ply 4 (W): } s_W,\;\; \text{Ply 5 (B): } B_2,\;\; \text{Ply 6 (W): } s_W^{-1},\;\; \text{Ply 7 (B): } B_3.$$
    All White moves stay on ranks 1–3 and all Black moves stay on ranks 6–8; none of `Ba6, Qb6, Be6, Bd6, Bh6` checks `e1`. After ply 7 (`stm = W`), the state is identically `1. w1 b1` (`cr = 15`, `ep = \varnothing`).
  - If $b_1 = \texttt{x5}$ ($x \in \{a,\dots,h\}$), from $\tau(s_0)$ play the 3-ply walk `1... x6 2. w1 x5` (`stm = W`). Since White has no pawn on rank 5, this equals `1. w1 x5` in $V_{\mathrm{leg}}$ (and all ply-3 children match in $V_{\mathrm{FEN}}$). $\square$

---

## 2. The 16-Stratum Unpaired Spine and Exact Scope of `SA-19` (`cr = 0`)

A natural tempting conjecture is that losing all castling rights (`cr = 0`) automatically forces a reachable position into $\mathcal{P}$ (which would make `SA-19` a theorem about *all* `cr = 0` states rather than only checkmates). **This is FALSE.** We refute it unconditionally with an entire 16-stratum family of explicit witnesses, and then clarify the exact, sharp consequence of `SA-19` via monotonicity of `cr`.

### 2.1 Exact Parity Lock of the 16-Stratum No-Pawn Subgraph

Let $V_{\mathrm{np}} \subset V$ be the set of all 32-piece states in which all 16 pawns stand on their home ranks (`a2..h2` and `a7..h7`) and `ep = \varnothing`, across **all 16 castling bitmasks** $cr \in \{0,1\}^4$.

**Theorem 2.1 (The 16-Stratum Unpaired Spine & Explicit `cr = 0` Witnesses in $\mathcal{U}$).**
1. $V_{\mathrm{np}}$ is **backward-closed** in $G$: every directed walk in $G$ from $s_0$ or $\tau(s_0)$ to any $v \in V_{\mathrm{np}}$ lies 100% inside $V_{\mathrm{np}}$.
2. Define $\Phi_0: V_{\mathrm{np}} \to \mathbb{Z}/2\mathbb{Z}$ by
   $$\Phi_0(v) := \chi_W^N(v) + \chi_B^N(v) + r_{Wa}(v) + r_{Wh}(v) + r_{Ba}(v) + r_{Bh}(v) + \mathbf{1}_{\mathrm{stm}(v)=B} \pmod 2,$$
   where $\chi_W^N(v) := \big(c(q_{N_1^W}) + c(q_{N_2^W}) - c(\texttt{b1}) - c(\texttt{g1})\big) \bmod 2$ is the relative square-color sum of White's two knights ($c(f,r) := (f+r) \bmod 2$), $\chi_B^N(v)$ is the Black mirror, and each corner-rook indicator $r \in \{0,1\}$ equals $0$ on its home square (`a1,h1,a8,h8`) and $1$ on its unique adjacent back-rank square (`b1,g1,b8,g8`). Then $\Phi_0$ is an **exact invariant** along every edge inside $V_{\mathrm{np}}$, satisfies $\Phi_0(s_0) = 0$, and satisfies
   $$\Phi_0(\tau(v)) = \Phi_0(v) + 1 \pmod 2 \qquad \forall v \in V_{\mathrm{np}}.$$
3. Consequently, $V_{\mathrm{np}} \cap R(s_0) \subseteq \mathcal{U}$, $V_{\mathrm{np}} \cap \mathcal{P} = \emptyset$, and $V_{\mathrm{np}} \cap \mathcal{M} = \emptyset$. In particular, **$s_0 \in \mathcal{U}$ (so $\mathcal{U} \neq \emptyset$)**, and for **every** castling mask $c \in \{0,1\}^4$, the start-board state
   $$s_0^{(c)} := (B_0,\; W,\; cr=c,\; \varnothing)$$
   is reachable from $s_0$ in at most 16 plies and lies **strictly in $\mathcal{U}$**.
4. **Explicit `cr = 0` Witness in $\mathcal{U}$:** The 16-ply game
   $$\texttt{1. Nc3 Nc6 2. Rb1 Rb8 3. Ra1 Ra8 4. Nb1 Nb8 5. Nf3 Nf6 6. Rg1 Rg8 7. Rh1 Rh8 8. Ng1 Ng8}$$
   reaches $s_0^{(0)} = (B_0, W, (0,0,0,0), \varnothing) \in \mathcal{U} \cap V_{cr=0}$. Likewise, the 12-ply rook-cage game
   $$v_{\text{rook}} := \texttt{1. a3 a6 2. Ra2 Ra7 3. Ra1 Ra8 4. h3 h6 5. Rh2 Rh7 6. Rh1 Rh8}$$
   satisfies $v_{\text{rook}} \in \mathcal{U} \cap V_{cr=0}$.

*Proof.*
(1) Pawns never move backward and captured pieces never return; hence no walk entering $V_{\mathrm{np}}$ can ever move a pawn or capture a piece.  
(2) Inside $V_{\mathrm{np}}$, all 16 pawns occupy ranks 2 and 7, permanently immobilizing `Bc1, Qd1, Ke1, Bf1, bc8, qd8, ke8, bf8` (zero legal moves at every state in $V_{\mathrm{np}}$). Each corner rook is strictly trapped on a 2-square edge $K_2$ (`Ra1` on `{a1,b1}`, `Rh1` on `{h1,g1}`, `ra8` on `{a8,b8}`, `rh8` on `{h8,g8}`). Every rook move flips its corresponding $r$-bit by $+1\pmod 2$, and every knight move flips its side's $\chi^N$ by $+1\pmod 2$ (even if the two knights of a color swap places, because $\chi^N$ is symmetric in the two knight squares). Every legal move also flips $\mathbf{1}_{\mathrm{stm}=B}$ by $+1\pmod 2$, so $\Delta\Phi_0 = 1 + 1 \equiv 0 \pmod 2$. Under $\tau$, vertical rank reflection flips $c(f,r)$ by $+1$ on each square; because each side has **2** knights, $\chi_W^N(\tau(v)) = \chi_B^N(v)$ (change $2 \equiv 0 \pmod 2$) and $\chi_B^N(\tau(v)) = \chi_W^N(v)$; the four $r$-bits permute pairwise; and $\mathbf{1}_{\mathrm{stm}=B}$ flips by $+1$. Thus $\Phi_0(\tau(v)) = \Phi_0(v)+1 \pmod 2$.  
(3) Every $v \in V_{\mathrm{np}} \cap R(s_0)$ has $\Phi_0(v)=0$, whereas every $v \in V_{\mathrm{np}} \cap R(\tau(s_0))$ has $\Phi_0(v) = \Phi_0(\tau(s_0)) = 1$, proving $V_{\mathrm{np}} \cap \mathcal{P} = \emptyset$. To reach $s_0^{(c)}$ for any $c \in \{0,1\}^4$, clear each zero bit of $c$ using the independent 4-move corner gadgets (`Nc3, Rb1, Ra1, Nb1` for `WQ`; `Nf3, Rg1, Rh1, Ng1` for `WK`; and Black mirrors), padding the side with fewer cleared bits by pairs of `(Nf3, Ng1, Nf3, Ng1)` / `(Nf6, Ng8, Nf6, Ng8)` shuttles; if $k = \max(\text{cleared}_W, \text{cleared}_B) \in \{0,1,2\}$, this terminates at $s_0^{(c)}$ in $8k \le 16$ plies. No checkmate exists in $V_{\mathrm{np}}$: the only squares from which a Black knight can check `e1` are `c2, g2` (occupied by White pawns) and `d3, f3` (each guarded by two unpinnable White pawns).  
(4) The 16-ply sequence sets $c=(0,0,0,0)$ directly. For $v_{\text{rook}}$, the backward-closed ancestor set of $v_{\text{rook}}$ fixes all pawns on `b2..g2, b7..g7`, allows `a2->a3, h2->h3, a7->a6, h7->h6` once each (2 White, 2 Black), traps `Ra1` on the 3-vertex tree $P_3 = (\texttt{a2}-\texttt{a1}-\texttt{b1})$ (bipartite, with `a1` color $0$ and `a2,b1` color $1$), and similarly traps `Rh1, ra8, rh8` on $P_3$ trees while immobilizing both kings, queens, and all four bishops. Extending $\Phi_0$ by these $P_3$ 2-colorings and the four `{a,h}` pawn flags gives $\Phi(v_{\text{rook}}) = 0$ on every path from $s_0$ and $1$ on every path from $\tau(s_0)$, proving $v_{\text{rook}} \in \mathcal{U} \cap V_{cr=0}$. $\square$

---

### 2.2 Sharp Contrast: Why `1. f3 f6 2. Kf2 Kf7` (`cr = 0`) Collapses Into $\mathcal{P}$, and the Exact Scope of `SA-19`

Contrast $v_{\text{rook}} \in \mathcal{U} \cap V_{cr=0}$ with the 4-ply symmetric no-castling state $v_{\text{king}} := \texttt{1. f3 f6 2. Kf2 Kf7}$ (`cr = 0`, `stm = W`). Even though `f3` and `f6` avoid all 5 slider hubs and all double pushes, **`v_king` lies in $\mathcal{P}$**!

**Proposition 2.1 (King-Triangle Escape).**
$v_{\text{king}} = \texttt{1. f3 f6 2. Kf2 Kf7} \in \mathcal{P}$. More generally, for every $b_1 \in \mathcal{O}_B$, the ply-3 state `1. f3 b1 2. Kf2` lies in $\mathcal{P}$.

*Proof.* Starting from $\tau(s_0)$ (Black to move first), execute the legal 15-ply walk:
$$\texttt{1... f6 2. f3 Kf7 3. Kf2 Nh6 4. Ke3 Ng8 5. Kd3 Nh6 6. Kd4 Ng8 7. Ke3 Nh6 8. Kf2 Ng8}.$$
Every intermediate square (`e3, d3, d4` for the White King; `h6, g8` for the Black Knight) is empty and check-free (`Nh6` attacks `f7, f5, g4`, never `e3, d3, d4`; `f6` attacks `e5, g5`). White's King traverses the 3-cycle `e3 -> d3 -> d4 -> e3` (returning to `f2` in 5 extra moves: odd!) while Black shuttles `Nh6-g8` three times (6 moves: even!). At ply 15, `stm = W`, `cr = 0`, `ep = \varnothing`, matching $v_{\text{king}}$ identically. For `1. f3 b1 2. Kf2` with $b_1 \in \mathcal{O}_B$:
- If $b_1 \in \{\texttt{a6}, \texttt{f6}, \texttt{h6}, \texttt{Na6}, \texttt{Nc6}, \texttt{Nh6}\}$, use the White King triangle `Kf2-e3-d3-e4-e3-f2` (`e3=(5,3), d3=(4,3), e4=(5,4)`, pairwise $L_\infty=1$), none of whose squares is attacked by $b_1$, paired with the non-interfering Black knight shuttle `Ng8-h6-g8` (or `Nb8-a6-b8` when $b_1 = \texttt{Nh6}$).
- If $b_1 = \texttt{Nf6}$ (which attacks `e4`), use `Kf2-e3-d3-d4-e3-f2` (`Nf6` attacks `d5, e4, g4, h5`, missing `e3, d3, d4`) paired with the Black shuttle `Nb8-a6-b8` (`a6` attacks `b4, c5`, missing `e3, d3, d4`). $\square$

**Theorem 2.2 (Exact Scope of `SA-19` on the Vampire-Ancestral Core $\mathcal{U}^*$).**
Let $V_{cr=0} := \{v \in V : \mathrm{cr}(v) = (0,0,0,0)\}$.
1. **(Non-emptiness in $\mathcal{U}$):** $\mathcal{U} \cap V_{cr=0} \neq \emptyset$ (by Theorem 2.1, witnessed by $s_0^{(0)}$ and $v_{\text{rook}}$). Thus `SA-19` cannot hold as "$V_{cr=0} \cap R(s_0) \subseteq \mathcal{P}$"; its exact formal content is the **checkmate-level statement** $\mathcal{U} \cap \mathcal{M} \cap V_{cr=0} = \emptyset$.
2. **(Total Exclusion from $\mathcal{U}^*$):** Because castling rights are **monotonically non-increasing** along every edge of $G$, the set $V_{cr=0}$ is **forward-closed** ($R(V_{cr=0}) = V_{cr=0}$). Therefore, conditional on `SA-19` ($\mathcal{U} \cap \mathcal{M} \cap V_{cr=0} = \emptyset$), Corollary 1.3(2) yields:
   $$\mathcal{U}^* \cap V_{cr=0} = \emptyset.$$
   Equivalently, **every single vertex along every legal path from `startpos` to any hypothetical vampire MUST retain at least one intact castling right ($\mathrm{cr}(v) \neq 0$) all the way to checkmate.**

*Proof.* Immediate from forward-closure of $V_{cr=0}$ and Corollary 1.3(2) with $Z = V_{cr=0}$. $\square$

---

## 3. Irreversible DAG Grading, Fiber Homology, and the Exact $K_4$ Quotient Criterion

### 3.1 Monotone Irreversible Grading and Condensation DAG

To separate reversible maneuverability from irreversible game progress, define the **irreversible progress coordinate**
$$\iota(v) := \big(n_{\mathrm{tot}}(v),\; \mathbf{p}(v),\; \mathrm{cr}(v)\big) \in \mathcal{I},$$
where $n_{\mathrm{tot}}(v) \in \{2,\dots,32\}$ is total piece count, $\mathbf{p}(v)$ is the exact placement vector of all surviving pawns on $\mathcal{S}$ (ordered by total pawn-rank progress $\sum_{p\in W}\mathrm{rank}(p) + \sum_{p\in B}(9-\mathrm{rank}(p)) + 8\cdot(16 - n_{\mathrm{pawn}}(v))$), and $\mathrm{cr}(v) \in \{0,1\}^4$ carries the reverse bitwise order ($1 \prec 0$).

**Lemma 3.1 (Exact DAG Grading).**
Every legal edge $(u, v) \in E$ satisfies either:
- **Intra-fiber quiet move:** $\iota(u) = \iota(v)$ (non-pawn, non-capturing, non-castling, castling-right-preserving move, with $\mathrm{ep}(v) = \varnothing$), or
- **Irreversible transition:** $\iota(u) \prec \iota(v)$ strictly in the finite poset $\mathcal{I}$ (capture, pawn push/capture/promotion, castling, or king/rook first move).

Thus the quotient of $G$ collapsing each **reversible fiber** $F_\alpha := \iota^{-1}(\alpha) \cap \{\mathrm{ep}=\varnothing\}$ is a **finite DAG** graded by $\mathcal{I}$.

### 3.2 Alternating Bipartite Double Cover of Check-Free Fibers

Let $V_0 := \{v \in V : \neg\mathrm{in\_check}(v) \text{ and } \mathrm{ep}(v)=\varnothing\}$ be the **check-free, EP-free subgraph**. On $V_0$, the **pure turn-flip involution**
$$\rho(B, s, cr, \varnothing) := (B, \bar{s}, cr, \varnothing)$$
is everywhere well-defined, fixed-point-free, and commutes with $\tau$: $\tau \circ \rho = \rho \circ \tau$.

Inside a fixed fiber $\alpha \in \mathcal{I}$, let $X_\alpha$ be the set of check-free boards with profile $\alpha$, so $F_\alpha^0 := F_\alpha \cap V_0 = X_\alpha \times \{W, B\}$. Define two undirected edge sets on $X_\alpha$:
$$E_W := \{\{B, B'\} \subset X_\alpha : (B,W) \to (B',B) \in E\}, \qquad E_B := \{\{B, B''\} \subset X_\alpha : (B,B) \to (B'',W) \in E\}.$$

**Lemma 3.2 (Symmetry & Double-Cover Structure).**
Both $E_W$ and $E_B$ are **symmetric** (undirected) relations on $X_\alpha$: if $(B,W)\to(B',B)$ is a legal intra-fiber move and $B, B' \in X_\alpha$ are both check-free, then moving the same piece back along the reverse path is a legal intra-fiber move $(B',W)\to(B,B)$. Consequently, the directed graph $F_\alpha^0$ is precisely the **alternating bipartite double cover** of the bi-colored undirected graph $\Gamma_\alpha := (X_\alpha;\; E_W, E_B)$:
$$(B,W) \to (B',B) \iff \{B,B'\} \in E_W, \qquad (B,B) \to (B'',W) \iff \{B,B''\} \in E_B.$$

*Proof.* A non-pawn, non-capturing, CR-preserving move of a piece $P$ from square $x$ to square $y$ traverses empty intermediate squares (if $P$ is a slider) and leaves $x$ empty. Moving $P$ from $y$ back to $x$ traverses the exact same empty squares, touches no castling rights (since $x \to y$ touched none), and restores $B \in X_\alpha$, in which neither king is in check. $\square$

---

### 3.3 Cohomological Parity Obstruction and Exact Piece-Type Bipartiteness

View $\Gamma_\alpha = (X_\alpha, E_W \cup E_B)$ as a 1-dimensional CW-complex. Every directed walk $(B_0, s_0) \to (B_1, \bar{s}_0) \to \dots \to (B_L, s_L)$ in $F_\alpha^0$ projects to an **alternating walk** of length $L$ in $\Gamma_\alpha$ ($e_1 \in E_{s_0}, e_2 \in E_{\bar{s}_0}, \dots$). A **turn-reversal walk** $(B, s) \leadsto (B, \bar{s}) = \rho(B, s)$ inside $F_\alpha^0$ corresponds identically to a **closed alternating walk of odd length $L = 2m+1$** based at $B$ in $\Gamma_\alpha$.

Define the **edge-parity 1-cocycle** $\omega \in H^1(\Gamma_\alpha; \mathbb{Z}/2\mathbb{Z}) \cong \operatorname{Hom}(H_1(\Gamma_\alpha; \mathbb{Z}/2\mathbb{Z}), \mathbb{Z}/2\mathbb{Z})$ by $\omega(e) := 1 \in \mathbb{Z}/2\mathbb{Z}$ for every edge $e \in E_W \cup E_B$, so that $\omega([\gamma]) = \mathrm{len}(\gamma) \bmod 2$ on every closed cycle $\gamma$.

**Theorem 3.1 (Homological Parity Obstruction for Fibers).**
Let $C \subseteq \Gamma_\alpha$ be a connected component.
1. $F_\alpha^0|_C$ admits a turn-reversal walk $(B, s) \leadsto \rho(B, s)$ **only if** $\omega|_C \neq 0 \in H^1(C; \mathbb{Z}/2\mathbb{Z})$ (equivalently, the undirected union graph $C$ is non-bipartite).
2. **(Product-of-Bipartites Vanishing Criterion):** For each mobile (non-pawn, non-CR-locked) piece $P$ in profile $\alpha$, let $G_P(\alpha)$ be its single-piece obstacle graph on $\mathcal{S} \setminus O_\alpha$, where $O_\alpha$ consists of all fixed pawns and all CR-locked kings/rooks in $\alpha$. If $G_P(\alpha)$ is **bipartite** (admits a 2-coloring $c_P: V(G_P(\alpha)) \to \mathbb{Z}/2\mathbb{Z}$) for **every** mobile piece $P$ (using a shared 2-coloring for identical pieces of the same color and type), then the 0-cochain
   $$\chi_\alpha(B) := \sum_{P \text{ mobile}} c_P(\mathrm{sq}_B(P)) \pmod 2$$
   is well-defined even under permutation of identical pieces and satisfies $\delta \chi_\alpha = \omega$ on $\Gamma_\alpha$. Hence $\omega = 0 \in H^1(\Gamma_\alpha; \mathbb{Z}/2\mathbb{Z})$, and **no turn-reversal walk exists anywhere in $F_\alpha^0$**.

*Proof.* (1) If $\omega|_C = 0$, every closed walk in $C$ has even length, ruling out odd closed alternating walks. (2) Every intra-fiber move shifts exactly one mobile piece $P$ along one edge of $G_P(\alpha)$ (blocking by other pieces only deletes edges/vertices from the Cartesian product of single-piece graphs, and cannot create odd cycles) and leaves all other pieces fixed. Hence $\Delta_e \chi_\alpha = 1 \pmod 2$ for every $e \in E_W \cup E_B$, i.e., $\omega = \delta\chi_\alpha$ is a coboundary. Because $\chi_\alpha$ sums symmetrically over identical pieces (e.g., two knights of the same color), swapping identical pieces leaves $\chi_\alpha$ invariant. $\square$

**Theorem 3.2 (Exact Piece-Type Bipartiteness Classification on the $8\times 8$ Chessboard).**
Let $G_P(\alpha)$ be the induced move graph of a single piece $P$ on the unobstructed squares $U \subseteq \mathcal{S}$:
1. **Knight:** $G_N(\alpha)$ is **always bipartite** (chessboard 2-coloring $c(f,r) = (f+r)\bmod 2$).
2. **Rook and Bishop:** $G_R(\alpha)$ (resp. $G_B(\alpha)$) is **bipartite if and only if it contains no $K_3$**—equivalently, no unobstructed rank or file (resp. no unobstructed diagonal) contains $\ge 3$ squares of $U$.
3. **King:** The King graph on $\mathcal{S}$ is the strong grid product $P_8 \boxtimes P_8$ ($L_\infty$-distance $1$).
   - **No induced $C_5$:** No subset $U \subseteq \mathcal{S}$ has an induced King cycle of length $5$.
   - **Triangles $K_3$:** $G_K(\alpha)$ contains a triangle iff $U$ contains $\ge 3$ squares of some $2\times 2$ block.
   - **Induced $C_7$ exists:** Unlike Rooks and Bishops, a triangle-free King obstacle graph **need not be bipartite**! On the $8\times 8$ board, with pawns blocking `b2, c2, c3`, the 7 squares
     $$C_7 := \texttt{a2} - \texttt{b1} - \texttt{c1} - \texttt{d2} - \texttt{d3} - \texttt{c4} - \texttt{b3} - \texttt{a2}$$
     form an **induced 7-cycle** in $P_8 \boxtimes P_8$, giving a triangle-free odd cycle for a King.
4. **Queen:** $G_Q(\alpha)$ is non-bipartite whenever $U$ contains 3 collinear unobstructed squares, any right-angle $K_3$ (`(f,r)-(f+k,r)-(f+k,r+k)`), or any induced King odd cycle $C_{2k+1}$ ($k \ge 3$).

*Proof.*
(1) Standard: $(\pm 1, \pm 2)$ and $(\pm 2, \pm 1)$ always flip $(f+r)\bmod 2$.  
(2) For a Rook, if no rank or file has $\ge 3$ unobstructed consecutive squares in a component of $U$, then every horizontal segment and every vertical segment has length $\le 1$ (at most 2 squares); hence edges along any simple cycle must strictly alternate between horizontal and vertical moves, forcing even cycle length. Conversely, 3 collinear unobstructed squares $\{q_1, q_2, q_3\}$ are pairwise mutually reachable in 1 move, forming $K_3$. The identical argument applies to a Bishop using the two orthogonal diagonal families ($f+r=\text{const}$ vs $f-r=\text{const}$).  
(3) Suppose for contradiction that $v_0, v_1, v_2, v_3, v_4 \in \mathbb{Z}^2$ induce $C_5$ under $L_\infty$-distance $1$. Every pair of vertices in $C_5$ has graph distance $\le 2$, hence $L_\infty$-distance $\le 2$. Thus all 5 vertices fit inside a single $3 \times 3$ box $\{0,1,2\}^2$. The center $(1,1)$ is adjacent to all 8 other points of $\{0,1,2\}^2$, so it cannot lie in an induced $C_5$ (else it would have degree 4 in $C_5$). Each of the 4 corners (e.g. $(0,0)$) has only two remaining neighbors in $\{0,1,2\}^2\setminus\{(1,1)\}$, namely $(1,0)$ and $(0,1)$, which are mutually adjacent ($L_\infty = 1$); hence no corner can have degree 2 in a triangle-free induced subgraph! Removing the center and all 4 corners leaves only 4 squares $\{(1,0),(2,1),(1,2),(0,1)\}$, impossible for 5 vertices.  
For $C_7$, check coordinates `a2=(1,2), b1=(2,1), c1=(3,1), d2=(4,2), d3=(4,3), c4=(3,4), b3=(2,3)`: consecutive differences are $(+1,-1),(+1,0),(+1,+1),(0,+1),(-1,+1),(-1,-1),(-1,-1)$ (all $L_\infty = 1$), while every non-consecutive pair has $|\Delta f| \ge 2$ or $|\Delta r| \ge 2$. $\square$

**Theorem 3.3 (Exact Fiber Collapse Lemma — $(4k+1)$- and $(4k+3)$-Ply Turn-Reversal).**
Suppose at a check-free state $v = (B, s) \in F_\alpha^0$, one side (say White) admits a closed odd walk $B = B_0 \xrightarrow{w_1} B_1 \xrightarrow{w_2} \dots \xrightarrow{w_{2k+1}} B_{2k+1} = B$ ($k \ge 1$) of $2k+1$ intra-fiber moves in $E_W$, and Black admits a reversible intra-fiber shuttle $B \xleftrightarrow{b} B'$ in $E_B$ that **commutes** with every $w_i$ (meaning the squares touched by $b$ are disjoint from all moved pieces and slider rays of $w_1,\dots,w_{2k+1}$, and all $2k+2$ shifted boards $B_i'$ obtained by applying $b$ to $B_i$ are check-free). Then inside $F_\alpha^0$:
1. $(B, W) \leadsto (B, B) = \rho(B, W)$ via the **$(4k+1)$-ply** alternating walk:
   $$w_1,\; b,\; w_2,\; b^{-1},\; w_3,\; b,\; \dots,\; b^{-1},\; w_{2k+1} \qquad (2k+1 \text{ White moves},\; 2k \text{ Black moves}).$$
2. $(B, B) \leadsto (B, W) = \rho(B, B)$ via the **$(4k+3)$-ply** alternating walk:
   $$b,\; w_1,\; b^{-1},\; w_2,\; b,\; \dots,\; w_{2k+1},\; b^{-1} \qquad (2k+2 \text{ Black moves},\; 2k+1 \text{ White moves}).$$
In particular, for a 3-cycle ($k=1$, e.g., 3 collinear slider squares or a King triangle), turn-reversal takes **5 plies** from $(B,W)$ and **7 plies** from $(B,B)$.

*Proof.* By the commutation hypothesis, after any prefix containing $j$ White moves and $m$ Black moves, the board is $B_j$ if $m$ is even and $B_j'$ if $m$ is odd, both check-free and legal for the next move. At the end of walk (1), $j = 2k+1$ (closing $B_{2k+1}=B$) and $m = 2k$ (even, closing $b$), ending on White's move $\implies \mathrm{stm} = B$. At the end of walk (2), $j = 2k+1$ and $m = 2k+2$ (even), ending on Black's move $\implies \mathrm{stm} = W$. $\square$

---

### 3.4 The Klein Four-Group $K_4 = \langle \tau, \rho \rangle$ and the Exact Quotient Criterion for $\mathcal{P}$-Membership

**Critical Subtlety ($\rho(v) \neq \tau(v)$):** A turn-reversal walk $v \leadsto \rho(v)$ connects $(B, s)$ to $(B, \bar{s})$—**not** to $\tau(v) = (\sigma(\overline{B}), \bar{s})$! Only on the **board-symmetric locus**
$$V_{\mathrm{sym}} := \{v \in V_0 : \sigma(\overline{B(v)}) = B(v) \text{ and } \overline{\mathrm{cr}(v)} = \mathrm{cr}(v)\} = \mathrm{Fix}(\tau\rho)$$
do we have $\tau(v) = \rho(v)$ (note $s_0 \in V_{\mathrm{sym}}$!). Thus a turn-reversal walk at an asymmetric vertex $v \in R(s_0)$ does **not**, in pure abstract digraph theory, automatically imply $v \in \mathcal{P}$. Here is the **exact** algebraic-topological bridge connecting $\rho$-reversal to $\mathcal{P}$.

On $V_0$, the two commuting fixed-point-free involutions $\tau$ and $\rho$ generate a **Klein four-group** $K_4 = \{\mathrm{id}, \tau, \rho, \tau\rho\} \cong (\mathbb{Z}/2\mathbb{Z})^2$, where $\tau\rho$ is the *turn-preserving* color-and-rank flip $(B, s, cr, \varnothing) \mapsto (\sigma(\overline{B}), s, \overline{cr}, \varnothing)$. Define the **Tempo-Shifted (Shadow-Reachable) Set**:
$$\mathcal{Q} := \{v \in R(s_0) \cap V_0 : \rho(v) \in R(\tau(s_0))\} = \{v \in R(s_0) \cap V_0 : \tau\rho(v) \in R(s_0)\},$$
and let $\pi_\rho: V_0 \to V_0 / \langle \rho \rangle$ be the **turn-forgetting quotient map** $(B, s, cr, \varnothing) \mapsto (B, cr)$.

**Theorem 3.4 (Exact Quotient Criterion for $\mathcal{P}$-Absorption & Regime A/B Dichotomy).**
Let $v \in R(s_0) \cap V_0$.
1. **(Exact Sufficiency):** If $v \in \mathcal{Q}$ **and** there exists any directed walk $\rho(v) \leadsto v$ in $G$ (in particular, a fiber turn-reversal walk via Theorem 3.3), then
   $$\tau(s_0) \leadsto \rho(v) \leadsto v \implies v \in R(s_0) \cap R(\tau(s_0)) = \mathcal{P}.$$
2. **(Symmetric-Hub Specialization):** If $w \in V_{\mathrm{sym}} \cap R(s_0)$ and $\rho(w) \in R(s_0)$ (for instance, $w \leadsto \rho(w)$), then $\tau(w) = \rho(w) \in R(s_0)$, so $w \in \mathcal{P}$ immediately (without even needing $w \in \mathcal{Q}$ separately, since $w \in V_{\mathrm{sym}} \implies w \in \mathcal{Q}$ automatically via $s_0 \leadsto w \implies \tau(s_0) \leadsto \tau(w) = \rho(w)$!).
3. **(Exact Regime A / Regime B Dichotomy for $\mathcal{U} \cap V_0$):** Every check-free, EP-free vertex $v \in \mathcal{U} \cap V_0$ falls into **exactly one** of two disjoint regimes:
   - **Regime A ($\mathcal{U} \cap \mathcal{Q}$ — Parity-Locked Core):** $\rho(v) \in R(\tau(s_0))$ (so the board-CR class $\pi_\rho(v)$ **is** reachable from both $s_0$ and $\tau(s_0)$, with opposite turn), and **no directed walk $\rho(v) \leadsto v$ exists anywhere in $G$** (in particular, $F(v)$ admits zero turn-reversal walks $\rho(v) \leadsto v$).
   - **Regime B ($\mathcal{U} \setminus \mathcal{Q}$ — Board-Asymmetric Core):** Neither $v$ nor $\rho(v)$ lies in $R(\tau(s_0))$. Equivalently, in the turn-forgetting quotient $V_0 / \langle \rho \rangle$,
     $$\pi_\rho(v) \in \pi_\rho(R(s_0) \cap V_0) \setminus \pi_\rho(R(\tau(s_0)) \cap V_0),$$
     meaning the board-CR configuration $(B(v), \mathrm{cr}(v))$ is **strictly first-mover-exclusive** (unreachable from $\tau(s_0)$ under **either** side to move, or equivalently its color-flip $(\sigma(\overline{B(v)}), \overline{\mathrm{cr}(v)})$ is unreachable from $s_0$ under **either** side to move!).

*Proof.* (1) Immediate by walk concatenation. (2) If $w \in V_{\mathrm{sym}}$, $\tau(w)=\rho(w)$, so $\rho(w) \in R(s_0) \iff \tau(w) \in R(s_0) \iff w \in R(\tau(s_0))$. (3) By definition of $\mathcal{Q}$, $v \in \mathcal{U}\cap V_0$ either satisfies $\rho(v)\in R(\tau(s_0))$ (Regime A, where $\rho(v)\leadsto v$ would force $v\in\mathcal{P}$ by (1), contradiction) or $\rho(v)\notin R(\tau(s_0))$ (Regime B, where both $v$ and $\rho(v)$ lie outside $R(\tau(s_0))$, so $\pi_\rho^{-1}(\pi_\rho(v)) = \{v, \rho(v)\}$ is disjoint from $R(\tau(s_0))$). $\square$

---

### 3.5 Why Regime B Is Nearly Unreachable: The $\mathcal{Q}$-Propagation (Shuttle-Lift) Theorem

Theorem 3.4 shows that turn-reversal walks collapse $v$ into $\mathcal{P}$ *whenever $v \in \mathcal{Q}$*. How big is $\mathcal{Q}$? We now prove that **$\mathcal{Q}$ propagates automatically from $s_0 \in \mathcal{Q}$ across almost every legal move and check-resolution pair**!

**Theorem 3.5 ($\mathcal{Q}$-Propagation / Shuttle-Lift Theorem).**
1. **Base:** $s_0 \in \mathcal{Q}$ (since $\rho(s_0) = \tau(s_0) \in R(\tau(s_0))$).
2. **Single-Move 3-Ply Shuttle Lift:** Let $u \in \mathcal{Q}$ with $\mathrm{stm}(u) = s$, and let $u \xrightarrow{m} v$ be any legal move (quiet or capture) with $v \in V_0$. If the *opponent* ($\bar{s}$) possesses a reversible CR-preserving 2-move shuttle $(b, b^{-1})$ at $\rho(u)$ that does not interfere with $m$ (its squares are disjoint from $m$'s origin, destination, and ray, and no intermediate state leaves either king in check), then **$v \in \mathcal{Q}$** via the 3-ply lift:
   $$\rho(u) \xrightarrow{b} \bullet \xrightarrow{m} \bullet \xrightarrow{b^{-1}} \rho(v).$$
3. **Check-Resolution 6-Ply Double-Shuttle Lift:** Let $u \in \mathcal{Q}$ with $\mathrm{stm}(u) = s$, and let $u \xrightarrow{m_1} w \xrightarrow{m_2} v$ be a 2-ply segment where $m_1$ gives check ($w \notin V_0$) and $m_2$ resolves check ($v \in V_0$). If the opponent ($\bar{s}$) has a reversible CR-preserving shuttle $(b, b^{-1})$ non-interfering with $(m_1, m_2)$, and the mover ($s$) has a reversible CR-preserving shuttle $(a, a^{-1})$ at the post-$(m_1,m_2)$ board non-interfering with $b^{-1}$, then **$v \in \mathcal{Q}$** via the 6-ply lift:
   $$\rho(u) \xrightarrow{b} \bullet \xrightarrow{m_1} \bullet \xrightarrow{m_2} \bullet \xrightarrow{a} \bullet \xrightarrow{b^{-1}} \bullet \xrightarrow{a^{-1}} \rho(v).$$
4. **Exact Obstructions to Exiting $\mathcal{Q}$:** Along any path starting at $s_0 \in \mathcal{Q}$, a check-free state $v \in V_0$ can exit $\mathcal{Q}$ (enter Regime B) **only** by passing through one of three exact bottlenecks:
   - **(O1) Shuttle Starvation:** At some step, the opponent (or either side during a check-resolution step) has **zero** non-interfering reversible CR-preserving 2-move shuttles (e.g., all non-pawn, non-CR-locked pieces of that side are captured, pinned, or totally immobilized);
   - **(O2) Active En Passant Gate:** A double pawn push creates a legal en passant capture that is exercised on the very next ply (since $b^{-1}$ would clear `ep`);
   - **(O3) Unbroken Check Chain / Direct Checkmate:** A sequence of consecutive checks never returning to $V_0$ before terminating in $\mathcal{M}$.

*Proof.* (2) Starting at $\rho(u)$ ($\mathrm{stm}=\bar{s}$), ply 1 ($\bar{s}$: $b$), ply 2 ($s$: $m$), ply 3 ($\bar{s}$: $b^{-1}$) cancels $(b, b^{-1})$, preserves `cr`, clears `ep` (matching $v \in V_0$), and ends with $\mathrm{stm} = s = \overline{\mathrm{stm}(v)}$, i.e., identically at $\rho(v) \in R(\tau(s_0))$. (3) Starting at $\rho(u)$ ($\mathrm{stm}=\bar{s}$), plies 1–6 execute $b$ ($\bar{s}$), $m_1$ ($s$, check), $m_2$ ($\bar{s}$, evasion), $a$ ($s$), $b^{-1}$ ($\bar{s}$), $a^{-1}$ ($s$), cancelling both shuttles and ending on $s$'s move $\implies \mathrm{stm} = \bar{s} = \overline{\mathrm{stm}(v)}$, i.e., identically at $\rho(v)$. (4) Contrapositive of (2) and (3). $\square$

---

## 4. Non-Fiber Parity-Breaking Mechanisms and the Maximal Bipartite Cage $\mathcal{K}_{\max}$

Inside Regime A ($\mathcal{U} \cap \mathcal{Q}$), fiber turn-reversal (Theorem 3.3) is **not** the only mechanism that collapses states into $\mathcal{P}$. Three **inter-fiber** (DAG-level) mechanisms can collapse even a *strictly bipartite* fiber into $\mathcal{P}$—and adversarial testing also reveals one **genuinely parity-preserving** capture channel that resists them!

### 4.1 Three Inter-Fiber Parity-Breaking Mechanisms

**Theorem 4.1 (Mechanism A — Ancestral Commuting-Diamond Collapse).**
A state $v \in R(s_0)$ whose own fiber $F(v)$ is **100% bipartite** ($\omega|_{F(v)} = 0$) can still belong to $\mathcal{P}$ if two commuting irreversible moves in the grading DAG $\mathcal{I}$ can be reordered so that the path traverses a non-bipartite sibling fiber before entering $F(v)$.

*Proof by Exact Chess Witness.* Consider $v_{ab} := \texttt{1. a3 a6 2. b3 b6}$ (`cr = 15`, `stm = W`). Inside $F(v_{ab})$, White's `Bc1` is blocked at `a3` by the `a3` pawn, confining `Bc1` to `{c1, b2}` ($K_2$, bipartite); similarly `bc8` is confined to `{c8, b7}` ($K_2$, bipartite); hence $F(v_{ab})$ has **zero** odd cycles! Nevertheless, $v_{ab} \in \mathcal{P}$ via the commuting diamond (`b6, b3` *before* `a3, a6`) from $\tau(s_0)$:
$$\texttt{1... b6 2. b3 Bb7 3. Nf3 Ba6 4. Ng1 Bc8 5. a3 a6} \quad (\text{9 plies} \implies \mathrm{stm} = W).$$
Identically, `1. h3 h6 2. g3 g6` $\in \mathcal{P}$ by executing `g6, g3` and triangulating `Bf8-g7-h6-f8` before pushing `h3, h6`. $\square$

**Theorem 4.2 (Mechanism B — Double-Push Split & Compression, with Exact EP Boundary).**
1. **(Split):** Let $u \in \mathcal{Q}$ ($\mathrm{stm}=W$) and let $u \xrightarrow{\texttt{x2-x4}} v$ be a double pawn push such that Black has a non-interfering shuttle $(b, b^{-1})$ and `ep(v) = \varnothing` (in $V_{\mathrm{leg}}$, no legal EP capture exists). Then **$v \in \mathcal{P}$** via the 4-ply split:
   $$\rho(u) \xrightarrow{b} \bullet \xrightarrow{\texttt{x2-x3}} \bullet \xrightarrow{b^{-1}} \bullet \xrightarrow{\texttt{x3-x4}} v.$$
2. **(Compression):** Conversely, if a path from $s_0$ advances a pawn via two single pushes `x2-x3` then `x3-x4` (without intervening dependence on `x3` being occupied), replacing those two moves by the single double push `x2-x4` alters that side's move count by $-1 \pmod 2$, collapsing the destination into $\mathcal{P}$.
3. **(Exact Gate-3 En Passant Boundary):** If a double push `x2-x4` **is** immediately captured en passant (`y4 x x3 e.p.`), splitting fails because `x2-x3` + `y4 x x3` takes the *same* number of moves (1 each) as `x2-x4` + `y4 x x3 e.p.`! Moreover, if the enemy `y4` pawn reached rank $4$ via a **rank-7 diagonal capture** (e.g., `f7 x g6`, `g6-g5`, `g5-g4` after a White knight sacrifice on `g6`, followed by `h2-h4`, `g4 x h3 e.p.`), then the `y4` pawn itself never traversed a compressible 2-step push from rank $7$ and never unlocked a non-CR-breaking slider! Hence immediate EP captures following a `{a,f,h}`-pawn-captures-knight diagonal step form a **genuine edge case** that cannot be dismissed by double-push splitting alone.

**Theorem 4.3 (Mechanism C — Capture-Mediated Parity Injection / "Sacrifice-Toggle" & Pawn-Pre-Push Injection).**
Even when **every** piece on the board moves strictly on a bipartite graph (zero 3-cycles anywhere!), captures can destroy parity conservation because a captured piece leaves no final square to fix its move parity:
1. **(Sacrifice-Toggle on Any $K_2$):** Suppose in a state $v \in R(s_0)$, a piece $P$ of color $C$ is missing (captured by an opponent piece $Q$ whose own move graph is bipartite, e.g., a Knight). If prior to capture, $P$ had access to at least two adjacent squares $\{q_0, q_1\}$ of opposite $G_P$-parity without changing $\mathrm{cr}(v)$ or any other final piece position, and $Q$ could capture $P$ on either $q_0$ or $q_1$ and still reach its own target square $q_{\text{end}}$ (without premature checkmate), then toggling $P$'s death square between $q_0$ and $q_1$ flips $m_C$ by $+1 \pmod 2$ while leaving $m_{\bar{C}} \bmod 2$ **strictly invariant** (because $Q$'s total parity depends solely on $Q$'s start and end squares, never on where it visited $P$ along the way!).
   - **Concrete Chess Instances:**
     * *Captured Knight:* Kill on any two knight-adjacent squares (`b1` vs `c3`, or `c3` vs `e4`).
     * *Captured Rook (`Ra1`/`Rh1`):* Since capturing a corner rook already clears its castling bit, `Nb1`/`Ng1` can step aside so the rook slides `Ra1-b1` / `Rh1-g1` (or `a1-a2`/`h1-h2` if `a3`/`h3` pushed) before capture. *(Example: even the apparent cage checkmate with `1. f3`, `Kf2`, `Ne1`, `nf5`, and `Ng3xh1#` collapses into $\mathcal{P}$ by sliding `Ng1-h3`, `Rh1-g1`, `Nxg1`, `Nh3-g1`, `Ng3-h1#`!)*
     * *Captured Queen when King moved (`Ke1->f2`):* `Qd1` toggles on `{d1, e1}`.
     * *Captured Pawn (`N x p` on rank 2/7):* Push the pawn 1 square before capturing it (and for `{b,c,d,e,g}`, doing so also unlocks a 3-cycle slider!).
2. **(Pawn-Pre-Push Injection for Rank-7/2 Checkmate Captures):** If an advancing pawn delivers a capture-checkmate on rank 7 (e.g., `e6 x f7#`, defended by a knight `Ng5`, keeping `cr = 15`), having the defending pawn advance 1 square beforehand (`f7-f6`, $+1$ Black move) and replacing `e5-e6, e6 x f7#` (2 White moves) with `e5 x f6, f6-f7#` (still 2 White moves!) reaches the **identical checkmate state** (`cr = 15` preserved!) with opposite total parity, collapsing the checkmate into $\mathcal{P}$.

---

### 4.2 The Maximal Backward-Closed Bipartite Cage $\mathcal{K}_{\max}$ and the Sole Surviving Leakage Corridor

We can now determine the **exact largest pawn-intact parity-locked core** around $s_0$.

**Definition 4.1 (The Maximal Backward-Closed Bipartite Cage $\mathcal{K}_{\max}$).**
Let $\mathcal{K}_{\max} \subset V$ be the set of all legal states $v$ (`ep = \varnothing`) satisfying:
1. **Pawn Lock:** All 16 pawns are present on the board; pawns on `{b,c,d,e,g}` stand on ranks $2$ and $7$; pawns on `{a,f,h}` stand on `{2,3}` (White) and `{7,6}` (Black).
2. **Surviving Mobile Pieces:** All 4 rooks and all 4 knights are present on the board; only a subset of the **6 frozen royal/bishop pieces** $\{Bc1, Qd1, Bf1, bc8, qd8, bf8\}$ may be missing (captured).
3. **Exact No-3-Cycle & No-King-Escape Guards (White, and symmetrically Black):**
   - **(G1 — King-Triangle Guard):** If White's `f`-pawn is on `f3`, then White retains at least one castling right (`WK = 1` or `WQ = 1`, preventing `Ke1` from moving to `f2` and reaching the `e3-d3-d4` triangle inside the same `cr` fiber); if `f2` is unmoved and `Qd1` is alive, `Ke1` is on `e1`; if `f2` is unmoved and `Qd1` is missing, `Ke1` $\in \{\texttt{e1}, \texttt{d1}\}$.
   - **(G2 — Rook-3-Collinear Guard):** If `Bc1` is missing, then `WQ = 1` (preventing `Ra1` from unlocking `{a1,b1,c1}`); if `Bc1` is alive, `Ra1` $\in \{\texttt{a1}, \texttt{b1}\}$ (or $\{\texttt{a2}, \texttt{a1}, \texttt{b1}\}$ if `a3` pushed). Symmetrically, if `Bf1` is missing, then `WK = 1`; if `Bf1` is alive, `Rh1` $\in \{\texttt{h1}, \texttt{g1}\}$ (or $\{\texttt{h2}, \texttt{h1}, \texttt{g1}\}$ if `h3` pushed).
   - *(Note: If `Qd1` is missing and `Ke1` moves to `d1`, setting `WK = WQ = 0`, guard (G2) automatically forces both `Bc1` and `Bf1` to be alive, keeping `Ke1` strictly trapped on $K_2 = \{\texttt{e1}, \texttt{d1}\}$!)*

**Theorem 4.4 (Structure, Unpairedness, and Zero-Checkmate Theorem for $\mathcal{K}_{\max}$).**
1. **($\mathcal{K}_{\max}$ is Backward-Closed in $G$):** No directed walk in $G$ from $s_0$ or $\tau(s_0)$ can ever exit $\mathcal{K}_{\max}$ and later re-enter $\mathcal{K}_{\max}$.
2. **(Exact Global Parity Invariant — $\mathcal{K}_{\max} \subseteq \mathcal{U}$):** Define $\Phi_{\max}: \mathcal{K}_{\max} \to \mathbb{Z}/2\mathbb{Z}$ as the sum mod 2 of:
   - the 6 single-push pawn bits (`a3, f3, h3, a6, f6, h6`),
   - the 4 corner-rook $P_3$ 2-colorings (`a1,h1,a8,h8` $\mapsto 0$; `a2,b1,h2,g1,a7,b8,h7,g8` $\mapsto 1$),
   - the 2 King $K_2$ bits (`e1,e8` $\mapsto 0$; `d1,d8` $\mapsto 1$),
   - the relative chessboard color sums $\chi_W^N + \chi_B^N$ of the 4 knights,
   - and $\mathbf{1}_{\mathrm{stm}=B}$.
   Then $\Phi_{\max}$ is strictly invariant along every edge inside $\mathcal{K}_{\max}$ and satisfies $\Phi_{\max}(\tau(v)) = \Phi_{\max}(v) + 1 \pmod 2$. Hence
   $$\mathcal{K}_{\max} \cap R(s_0) \subseteq \mathcal{U} \qquad \text{and} \qquad \mathcal{K}_{\max} \cap \mathcal{P} = \emptyset.$$
   *(Explicit non-trivial capture witness in $\mathcal{K}_{\max} \cap \mathcal{U}$: `1. Nf3 Nf6 2. Ne5 Ne4 3. Ng6 Nc6 4. Nxf8`, `cr = 15`, `stm = B`, which captures frozen `bf8` while staying strictly in $\mathcal{U}$!)*
3. **(Zero Checkmates in $\mathcal{K}_{\max}$):**
   $$\mathcal{K}_{\max} \cap \mathcal{M} = \emptyset.$$

*Proof.*
(1) Every exit from $\mathcal{K}_{\max}$ violates either (1) (pawn advance outside `{a3,f3,h3,a6,f6,h6}` or pawn capture: irreversible), (2) (capture of a rook or knight: irreversible), or (3) (dropping `cr_W` to $0$ while `f3` pushed, or dropping `WQ`/`WK` to $0$ while `Bc1`/`Bf1` is missing, or moving `Ke1 -> f2` when `f3` pushed which sets `cr_W = 0`: all irreversible!). Inside $\mathcal{K}_{\max}$, `Bc1, Bf1, Qd1` (when alive) have zero legal moves; when `f2` is unmoved and `Qd1` is missing, `Ke1` cannot leave `{e1, d1}` because `c1, d2, e2, f2, f1` are all occupied by White (`Bc1, Bf1` alive by G2 when `cr_W=0`, or `Ke1` frozen on `e1` when `cr_W\neq 0`); and each rook cannot leave its $P_3$ tree while its bishop is alive or move at all when its castling bit is locked. Thus no reversible excursion outside $\mathcal{K}_{\max}$ can ever return to $\mathcal{K}_{\max}$.  
(2) By (1), every walk reaching $v \in \mathcal{K}_{\max}$ stays inside $\mathcal{K}_{\max}$. The 6 potentially captured pieces `{Bc1, Qd1, Bf1, bc8, qd8, bf8}` each have **zero legal moves** prior to capture (note: `Qd1` cannot move before being captured because `Ke1` can only vacate `e1` after `Qd1` is already gone, since `f3` + `cr_W=0` is forbidden by G1!). Hence every legal move inside $\mathcal{K}_{\max}$ shifts a single pawn, $P_3$-rook, $K_2$-king, or bipartite knight, flipping the piece sum by $+1$ and $\mathbf{1}_{\mathrm{stm}=B}$ by $+1$, conserving $\Phi_{\max}$. Since $\tau$ swaps each White/Black pair and shifts both knight-color sums by $2 \equiv 0 \pmod 2$ while flipping `stm`, $\Phi_{\max}(\tau(v)) = \Phi_{\max}(v)+1 \pmod 2$.  
(3) In $\mathcal{K}_{\max}$, no Black slider can cross rank 7 and no Black pawn reaches rank 5, so only Black knights can check White's King.
- If White's King is on `e1`, the 4 knight-check squares are `c2, g2` (occupied by uncaptured White pawns), `d3` (guarded by unpinnable White pawns `c2, e2`), and `f3` (either occupied by White pawn `f3` or guarded by unpinnable pawns `e2, g2`).
- If White's King is on `d1` (forcing `f2` unmoved), the 4 knight-check squares are `b2, f2` (occupied by uncaptured White pawns), `c3` (guarded by unpinnable pawns `b2, d2`), and `e3` (guarded by unpinnable pawns `d2, f2`).
In every case, no checking knight can avoid capture by an unpinnable White pawn. By $\tau$-symmetry, Black's King cannot be checkmated either. $\square$

---

### 4.3 Exhaustive Classification of the Exit Boundary $\partial^+ \mathcal{K}_{\max}$ and Discovery of the Pawn-Captures-Knight Corridor

Because $\mathcal{K}_{\max} \cap \mathcal{M} = \emptyset$, **every legal path from $s_0$ to any checkmate $m \in \mathcal{M}$ must traverse a first exit edge $e = (u, w) \in \partial^+ \mathcal{K}_{\max}$** ($u \in \mathcal{K}_{\max}$, $w \notin \mathcal{K}_{\max}$). Enumerating every legal move from $u \in \mathcal{K}_{\max}$ yields **exactly 6 exhaustive exit classes** (up to W/B symmetry):

| Exit Class | Legal Move Leaving $\mathcal{K}_{\max}$ | Collapse Mechanism (when $u \in \mathcal{Q}$) | Stays in $\mathcal{U}$? |
|------------|------------------------------------------|-----------------------------------------------|-------------------------|
| **E1** | Push `{b,c,d,e,g}` pawn 1 square | Slider 3-cycle (`Bc1,Qd1,Bf1`), directly or via Commuting Diamond (Thm 4.1) | **NO ($\to \mathcal{P}$)** |
| **E2** | Any double push `x2-x4`, or second push `a3-a4, f3-f4, h3-h4` | Double-Push Split or Compression (Thm 4.2; zero EP since enemy pawns on ranks 6–7) | **NO ($\to \mathcal{P}$)** |
| **E3** | King release (`Ke1->f2`, or dropping last `cr_W` bit while `f3` pushed) | Fiber-reachable King triangle `e3-d3-d4` / `g3-g4-h4` (Prop. 2.1) | **NO ($\to \mathcal{P}$)** |
| **E4** | Rook release (dropping `WQ->0` with `Bc1` missing, or `WK->0` with `Bf1` missing, or capturing `Bc1`/`Bf1` when `WQ=0`/`WK=0`) | 3-collinear Rook triangle `{a1,b1,c1}` or `{h1,g1,f1}` (Thm 3.3) | **NO ($\to \mathcal{P}$)** |
| **E5** | Knight capture of mobile piece (`N x n`, `N x p`, `N x ra8/rh8`) | Capture-Mediated Parity Injection (Thm 4.3; plus slider unlock for `{b,c,d,e,g}` pawns) | **NO ($\to \mathcal{P}$)** |
| **E6** | **`{a,f,h}`-Pawn Captures Enemy Knight** (`a2xb3`, `h2xg3`, `f2xe3`, `f2xg3`, `a3xb4`, `f3xe4`, `f3xg4`, `h3xg4`, keeping the relevant castling bit $=1$!) | **GENUINE SURVIVOR!** Pawn cannot reach the capture square in 2 parities, and knight-color sum mod 2 is invariant even under swapping the two enemy knights! | **YES! ($\mathcal{U}$ survives!)** |

**Proposition 4.5 (Explicit Parity-Locked Witness on Exit E6).**
The 9-ply game `1. Nc3 Nf6 2. Nb1 Ne4 3. Nc3 Nc5 4. Nb1 Nb3 5. axb3` (`cr = 15`, `stm = B`) exits $\mathcal{K}_{\max}$ via **E6** and lies **strictly in $\mathcal{U}$**.

*Proof.* Along every legal walk from $s_0$ or $\tau(s_0)$ to this state (`cr = 15`), all kings, rooks, bishops, queens, and the 15 unmoved pawns make $0$ moves. White's `a2` pawn ends on `b3` (exact move count $1$: cannot push `a2-a3` and capture `b3`), and White's two knights start and end on `{b1, g1}` (even moves), forcing $m_W \equiv 1 \pmod 2$. Black's two knights started on `{b8 (even), g8 (odd)}` (color sum $1$); one survived on `b8 (even)` and the other died on `b3 (odd)` (final/death color sum $1$). Whether `ng8` died on `b3` (even + even) or `nb8` died on `b3` (odd + odd), total Black moves satisfy $m_B \equiv 0 \pmod 2$. Thus $m_W + m_B \equiv 1 \pmod 2$ on every legal path, forcing `stm = B` from $s_0$ and `stm = W` from $\tau(s_0)$. Hence the state is unreachable from $\tau(s_0)$, i.e., strictly in $\mathcal{U}$. $\square$

*(Remark on E6 Continuation:* Even if the White pawn on `b3` (or `e3` from `f2xe3`) marches forward without capturing (`b3-b4-b5-b6`, `e3-e4-e5-e6`), parity remains locked as long as `cr` locks the vacated rook/king! And if **both** Black knights are captured by `{a,f,h}` pawns while all 8 Black pawns stay on rank 7 and `cr = 15`, Black loses its last reversible knight shuttle—entering **Regime B** ($\mathcal{U} \setminus \mathcal{Q}$, shuttle starvation)! Yet as shown in Theorem 4.3(2), the moment such a marching pawn captures a rank-7 pawn to deliver checkmate (e.g., `e6 x f7#`), **Pawn-Pre-Push Injection** collapses the checkmate into $\mathcal{P}$!)*

---

## 5. Pure Graph-Theoretic Pincer Strategy & Honest Open-Gap Ledger

### 5.1 The Two-Sided Graph-Theoretic Pincer on $\mathcal{U}^*$

Combining **Corollary 1.3 (Barrier Deletion)**, **Theorem 2.2 (`SA-19` $\implies \mathcal{U}^* \cap V_{cr=0} = \emptyset$)**, **Theorems 3.4–3.5 ($K_4$ Quotient & Shuttle-Lift)**, and **Theorem 4.4 ($\mathcal{K}_{\max}$ Boundary Classification)** yields a dramatically compressed **two-sided pincer** targeting $\mathcal{U}^*$:

1. **Top-Down Blade (From $s_0$ through $\partial^+ \mathcal{K}_{\max}$ inside $G \setminus (\mathcal{P}_{\mathrm{cert}} \cup V_{cr=0})$):**
   - Because $\mathcal{K}_{\max} \cap \mathcal{M} = \emptyset$ and exits **E1–E5** all trigger certified $\mathcal{P}$-collapse mechanisms (when $u \in \mathcal{Q}$), any top-down path from $s_0$ toward a hypothetical vampire can avoid immediate absorption into $\mathcal{P}$ **only** by either:
     * **(Channel 1 — Exit E6):** Traversing the ultra-narrow **`{a,f,h}`-pawn-captures-knight corridor** (at most 4 knights exist on the entire board, so at most 4 pawn-captures-knight events can ever occur across the whole game, with each vacated file/diagonal locked by intact castling rights!); OR
     * **(Channel 2 — Obstruction to E1–E5 collapse):** Entering a **Regime B (shuttle-starved)** or **congestion-blocked** state inside $\mathcal{K}_{\max}$ *before* crossing E1–E5, so that $u \notin \mathcal{Q}$ when the exit edge is traversed!

2. **Bottom-Up Blade (From $\mathcal{M} \cap \{cr \neq 0\}$ backward inside $\mathcal{U}^*$):**
   - Every hypothetical vampire $m \in \mathcal{U} \cap \mathcal{M}$ must simultaneously satisfy:
     * **(B1)** $\mathrm{cr}(m) \neq 0$ (at least one king and corner rook remain unmoved on home squares, by Theorem 2.2 given `SA-19`).
     * **(B2)** Every legal game history $s_0 \leadsto m$ stays 100% inside $\mathcal{U} \setminus V_{cr=0}$—never once touching a slider-hub, split-able double push, King triangle, or sacrifice-toggle!
     * **(B3)** Every legal predecessor $u \to m$ ($u \in R(s_0)$) satisfies either $u \in \mathcal{U} \cap \mathcal{Q}$ (zero turn-reversal paths $\rho(u)\leadsto u$, so every mobile piece in $F(u)$ must be globally bipartite!) or $u \in \mathcal{U}\setminus\mathcal{Q}$ (Regime B: board-asymmetric shuttle-starved/check-chain/EP bottleneck).
     * **(B4)** **Zero-Toggle Retrograde Condition:** No missing piece in $m$ may admit a $K_2$ Sacrifice-Toggle or Pawn-Pre-Push Injection relative to the pieces remaining on the board.

### 5.2 The Exact 3-Lemma Program to Close $\mathcal{U} \cap \mathcal{M} = \emptyset$

To convert this framework into a complete pure-mathematical proof of $\mathcal{U} \cap \mathcal{M} = \emptyset$ (conditional on `SA-19`), **exactly three focused lemmas** remain:

1. **Lemma P1 (Uniform Shuttle-Preservation Inside $\mathcal{K}_{\max}$ — Closing Channel 2):**
   Prove that every check-free state $u \in \mathcal{K}_{\max} \cap R(s_0)$ lies in $\mathcal{Q}$ (equivalently, $\mathcal{K}_{\max} \cap V_0 \cap R(s_0) \subseteq \mathcal{Q}$, and for every exit edge $(u, w)$ of types E1–E5 from $\mathcal{K}_{\max}$, a non-interfering commuting shuttle / toggle path exists so that $w \in \mathcal{P}$ unconditionally—handling any temporary knight congestion on the 3rd square of a slider diagonal by retracting the blocking knight first).
   *Why this looks highly tractable:* Inside $\mathcal{K}_{\max}$, all 4 knights remain alive and ranks 4–5 are completely empty of pawns! So neither side can be shuttle-starved inside $\mathcal{K}_{\max}$, and temporary knight occupancy of any single square (like `a3` or `d3`) is trivially cleared by moving the knight away.

2. **Lemma P2 (Complete Closure of the E6 `{a,f,h}`-Pawn-Captures-Knight Corridor):**
   Analyze the finite-width subgraph $\mathcal{E}_6$ reached by exiting $\mathcal{K}_{\max}$ solely through **E6** (up to 4 `{a,f,h}` pawns capturing enemy knights while retaining the castling locks that prevent `Ra1, Rh1, Ke1, ra8, rh8, ke8` from unlocking $K_3$'s, and avoiding E1–E5):
   - Notice every pawn in E6 that captures a knight can at most capture 1–2 knights before hitting either (a) a rank-7/2 enemy pawn (where **Pawn-Pre-Push Injection** kills captures of `{a,f,h}` pawns and **Slider Unlock** kills captures of `{b,c,d,e,g}` pawns), (b) the opponent's back rank (promotion to a Rook/Bishop/Queen immediately injects a 3-cycle slider; promotion to a Knight requires vacating a back-rank square, which only occurs after capturing a back-rank piece—check Promotion-to-Knight `=N` when capturing frozen `bc8, qd8, bf8`! **Crucial edge case to check in P2!**), or (c) entering **Regime B** when both knights of one side are captured (zero reversible shuttles left for the knightless side!).
   - Show either that every checkmate reachable via $\mathcal{E}_6$ collapses into $\mathcal{P}$ (e.g., via Pawn-Pre-Push Injection or an alternate non-E6 ancestor path!), or isolate the exact finite residual checkmate family (such as `=N` promotions on `c8/d8/f8` under `cr = 15`!).

3. **Lemma P3 (Sealing the E6 + Immediate-EP Sub-Corridor):**
   Close the Gate-3 en passant boundary (Theorem 4.2(3)): when an E6 pawn marches from rank 6 to rank 4 (`f7 x g6, g6-g5-g4`), White pushes `h2-h4`, and Black immediately plays `g4 x h3 e.p.` (putting a Black pawn on `h3` with `WK = 1` keeping `Rh1` frozen!). Determine whether any checkmate can follow `g4 x h3 e.p.` without triggering Pawn-Pre-Push Injection (`h3 x g2` $\leftrightarrow$ `g2-g3, h4xg3, g3-g2`), Slider Unlock, or King-Triangle Escape.

---

### 5.3 Honest Forced-vs-Open Accounting (Gate 4 Verification)

- **Proved Unconditionally (Zero Computation, Zero Unstated Assumptions):**
  - Theorems 1.1–1.4 (Automorphic pairing, forward-closure of $\mathcal{P}$, total path-confinement of $\mathcal{U}$, separator equivalence, 13-of-20 opening pruning).
  - Theorem 2.1 & Proposition 2.1 (16-stratum Unpaired Spine $s_0^{(c)} \in \mathcal{U}$, refutation of "$cr=0 \implies \mathcal{P}$" via $s_0^{(0)}$ and $v_{\text{rook}}$, contrasting King-triangle collapse of `1. f3 f6 2. Kf2 Kf7` $\in \mathcal{P}$).
  - Theorems 3.1–3.5 (Alternating double-cover structure of $F_\alpha^0$, $H^1(-;\mathbb{Z}/2\mathbb{Z})$ cocycle obstruction, piece-type bipartiteness including no-$C_5$ / yes-$C_7$ for Kings, $(4k+1)/(4k+3)$ Fiber Collapse Lemma, exact $K_4$ Quotient Criterion, Regime A/B dichotomy, Shuttle-Lift $\mathcal{Q}$-Propagation).
  - Theorems 4.1–4.4 & Proposition 4.5 (Commuting-Diamond, Double-Push Split/Compression with EP boundary, Sacrifice-Toggle & Pawn-Pre-Push Injection, backward-closed Maximal Bipartite Cage $\mathcal{K}_{\max} \subseteq \mathcal{U}$ with $\mathcal{K}_{\max}\cap\mathcal{M}=\emptyset$, and explicit E6 witness `5. axb3` $\in \mathcal{U}$).
- **Proved Conditionally on `SA-19` ($\mathcal{U}\cap\mathcal{M}\cap V_{cr=0} = \emptyset$):**
  - Theorem 2.2: $\mathcal{U}^* \cap V_{cr=0} = \emptyset$ (every vertex on every path to a vampire keeps `cr != 0`).
- **Explicitly Open (Not Yet Proved):**
  - Lemmas **P1, P2, P3** above—in particular: (i) rigorous congestion-clearance for all E1–E5 exits across arbitrary 4-knight placements in $\mathcal{K}_{\max}$, (ii) complete elimination of checkmates in the E6 `{a,f,h}`-pawn-captures-knight corridor (including Regime-B knightless states and knight promotions `=N` on frozen `c8/d8/f8` squares!), and (iii) the E6 + immediate en passant capture sub-corridor.
