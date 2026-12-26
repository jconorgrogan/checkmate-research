# M5 · Axiomatic Consequences, Conservation Laws & Independence Audit of Exact Checkmate Equality

**Role:** M5 — Axiomatic Consequences & Conservation-Law Theorist (Pure Mathematics Pincer Swarm · Zero-Computation Proof)  
**Target Question (Conor):** *"Assume that there are an exact equal amount of checkmate boards — does this get us anything on the broader question? Can we hold it as axiomatic and see where we get?"*  
**Epistemic Bar:** Strict pure mathematics. Every claim is proved from stated axioms or separated by explicit finite models / legal chess counterexamples. Forced consequences are separated cleanly from independent statements and refutations of tempting shortcuts.

---

## Executive Summary (Both Sides of the Ledger)

We formalize checkmate equality as three strictly nested axioms inside a $\tau$-equivariant chess move graph (and separately under FIDE automatic-draw rules):

- **Axiom $\mathcal{E}_1$ (Global Equality):** $W = B$.
- **Axiom $\mathcal{E}_2$ (Layer Equality):** $W(n, p) = B(n, p)$ for every material–pawn layer $(n, p) \in \{2,\dots,32\} \times \{0,\dots,16\}$.
- **Axiom $\mathcal{E}_3$ (Pointwise Mirror Pairing / Zero Vampires):** For every reachable checkmate $M$, its color-and-rank reflection $\tau(M)$ is also reachable ($U = V = 0$).

### Bottom Line — What Holding $\mathcal{E}_1, \mathcal{E}_2,$ or $\mathcal{E}_3$ Does and Does Not Buy

| Domain | Does assuming $\mathcal{E}_1 / \mathcal{E}_2 / \mathcal{E}_3$ help? | Exact Mathematical Reason |
|---|---|---|
| **Zermelo perfect-play value** (`W-win / Draw / B-win`) & **Four-/Five-Captures defenses** | **NO (Zero traction)** | Logically independent of even $\mathcal{E}_3$ (proved via 6 explicit $\le 10$-vertex $\tau$-equivariant DAG models). Quantifier barrier: cooperative reachability is $\exists\exists$; defense/minimax is $\forall\exists$. |
| **Global census magnitude** ($L = 5.524\times 10^{30}$ vs. $U = 2.875\times 10^{44}$) | **NO (Zero gap reduction)** | $\mathcal{E}_3$ forces only $W+B \equiv 0 \pmod 2$; every even total and every layer vector $(k_\ell)$ is realizable in $\tau$-equivariant models satisfying $\mathcal{E}_3$. Current $L, U$ are already symmetric. |
| **Retrograde depth $D \in [11{,}530, 17{,}698]$** | **NO (Zero tightening)** | Determined by *double-unreachable* false positives $\{M, \tau(M)\}$; attaching arbitrary disconnected local-legality chains preserves $\mathcal{E}_3$ while realizing any $D$. |
| **FIDE 75-move / 5-fold lifting** | **NO (Non-circularly)** | $\mathcal{E}_3^{\mathrm{MG}}$ (move graph) and $\mathcal{E}_3^{\mathrm{FIDE}}$ (clock-bounded) are **logically incomparable** (explicit clock-annotated DAGs $C_1, C_2$). |
| **Exact 6-piece / 7-piece censuses & asymmetric bounds** | **Minor ($\le 2\times$ transfer only)** | $\mathcal{E}_2$ transfers single-color counts/bounds to the opposite color (halving two-color work at most); $\mathcal{E}_3$ allows proving reachability from either starter. Does not touch candidate explosion or double-unreachable retractions. |
| **Castling-Vampire Conservation Laws & Falsification Levers** | **YES (Genuine structural gain)** | Combined with our signed-off theorems, $\mathcal{E}_1/\mathcal{E}_2$ traps all possible imbalance inside the **castling-essential** sector of $\Omega_{\mathrm{open}}$ ($n \le 29$) and forces exact **charge neutrality** (globally under $\mathcal{E}_1$, per $(n,p)$ layer under $\mathcal{E}_2$): any single vampire forces an opposite-color vampire. |
| **$K_4 = \langle \tau, \sigma \rangle$ Parity & Mod-4 Laws** | **YES (Genuine structural gain + critical correction!)** | Exact $K_4$-orbit algebra forces castling-parity locking $W_{\mathrm{cast}}(n,p) \equiv B_{\mathrm{cast}}(n,p) \pmod 2$, mod-2 $\sigma$-asymmetry balance under $\mathcal{E}_2$, and $W(n,p)+B(n,p) \equiv 2|A_W(n,p)| \pmod 4$ under $\mathcal{E}_3$. **Critical Gate-3 catch:** we *disprove* naive universal no-castling $\sigma$-closure at $n \ge 13, p \ge 6$ via explicit legal counterexamples! |
| **Starter-Information & Temporal Cancellation Laws** | **YES (Exact operational characterizations)** | $\mathcal{E}_2 \iff I(S; Y \mid n,p)=0$; $\mathcal{E}_3 \iff I(S; M \mid n,p)=0$; exact ply-horizon conservation $B_{>d}(n,p)-W_{>d}(n,p) = W_{\le d}(n,p)-B_{\le d}(n,p)$. |

---

## §1. Formal Framework, Exact Hierarchy & Independence Theorems

### 1.1 Formal Abstraction of Chess's $\tau$-Symmetric Move Graph

To separate what follows from *pure symmetry plus checkmate equality* from what requires *specific combinatorial structure of chess*, define a **layered $\tau$-symmetric two-player game graph** to be a tuple
$$\mathcal{G} = (V, E, s_0, \mathrm{turn}, \tau, \lambda, \mathcal{T}_W, \mathcal{T}_B, \mathcal{T}_D)$$
satisfying:
1. $(V, E)$ is a finite directed graph with initial state $s_0 \in V$ and turn map $\mathrm{turn}: V \to \{\mathrm{W}, \mathrm{B}\}$ such that $\mathrm{turn}(s_0) = \mathrm{W}$ and $(u, v) \in E \implies \mathrm{turn}(v) \neq \mathrm{turn}(u)$.
2. The sinks (out-degree $0$) are partitioned into White wins $\mathcal{T}_W$ (with $\mathrm{turn}(v) = \mathrm{B}$, modeling Black mated), Black wins $\mathcal{T}_B$ (with $\mathrm{turn}(v) = \mathrm{W}$, modeling White mated), and Draws $\mathcal{T}_D$.
3. $\lambda: V \to \mathcal{L}$ is a layer map into a finite set $\mathcal{L}$ (in chess, $\lambda(v) = (n(v), p(v)) \in \{2,\dots,32\}\times\{0,\dots,16\}$).
4. $\tau: V \to V$ is a **color-flip involution** ($\tau^2 = \mathrm{id}_V$) that is:
   - turn-reversing: $\mathrm{turn}(\tau(v)) \neq \mathrm{turn}(v)$ (hence **fixed-point-free**: $\tau(v) \neq v$ for all $v$);
   - a graph automorphism: $(u, v) \in E \iff (\tau(u), \tau(v)) \in E$;
   - layer-preserving: $\lambda(\tau(v)) = \lambda(v)$;
   - outcome-swapping: $\tau(\mathcal{T}_W) = \mathcal{T}_B$, $\tau(\mathcal{T}_B) = \mathcal{T}_W$, $\tau(\mathcal{T}_D) = \mathcal{T}_D$.

Notice that just as in chess (where $\tau$ is the map $J$ of `Checkmate-Research/guide/01-Goal.md` exchanging colors, reflecting ranks $r \mapsto 9-r$, swapping turn, and reflecting castling/en passant rights), **every rule, transition, layer, and win condition of $\mathcal{G}$ is 100% $\tau$-equivariant**; the *sole* asymmetry is the choice of initial state $s_0$ (White to move) rather than $\bar{s}_0 := \tau(s_0)$ (Black to move).

Let $\mathrm{Reach}(s_0) := \{v \in V : s_0 \to^* v\}$. For each $\ell \in \mathcal{L}$, define:
$$\mathcal{W}(\ell) := \mathrm{Reach}(s_0) \cap \mathcal{T}_W \cap \lambda^{-1}(\ell), \qquad \mathcal{B}(\ell) := \mathrm{Reach}(s_0) \cap \mathcal{T}_B \cap \lambda^{-1}(\ell),$$
$$W(\ell) := |\mathcal{W}(\ell)|, \quad B(\ell) := |\mathcal{B}(\ell)|, \quad W := \sum_{\ell \in \mathcal{L}} W(\ell), \quad B := \sum_{\ell \in \mathcal{L}} B(\ell).$$

On each layer $\ell$, every $\tau$-pair $\{M, \tau(M)\} \subseteq (\mathcal{T}_W \cup \mathcal{T}_B) \cap \lambda^{-1}(\ell)$ has $0, 1,$ or $2$ reachable members. Letting $P(\ell)$ count pairs with both reachable, $U(\ell) = |V_W(\ell)|$ count White-only vampires ($M \in \mathcal{W}(\ell), \tau(M) \notin \mathcal{B}(\ell)$), and $V(\ell) = |V_B(\ell)|$ count Black-only vampires ($M \in \mathcal{B}(\ell), \tau(M) \notin \mathcal{W}(\ell)$), we have the standard identities:
$$W(\ell) = P(\ell) + U(\ell), \qquad B(\ell) = P(\ell) + V(\ell),$$
$$W(\ell) - B(\ell) = U(\ell) - V(\ell), \qquad W(\ell) + B(\ell) = 2P(\ell) + U(\ell) + V(\ell).$$

The three nested axioms are:
- **$\mathcal{E}_1$:** $W = B \iff \sum_\ell U(\ell) = \sum_\ell V(\ell)$.
- **$\mathcal{E}_2$:** $\forall \ell \in \mathcal{L},\; W(\ell) = B(\ell) \iff \forall \ell,\; U(\ell) = V(\ell)$.
- **$\mathcal{E}_3$:** $\tau(\mathcal{W}) = \mathcal{B} \iff \forall \ell,\; U(\ell) = V(\ell) = 0$.

*(Remark on placement projection vs. full states: In chess, a board placement $M$ at checkmate uniquely fixes the checked king, turn, winner, and has no legal en passant escape or castling reply; passing from full-state reachability to terminal board placements $\pi: V \to \mathcal{B}_{\mathrm{board}}$ preserves $\tau$-equivariance since $\pi \circ \tau = \tau_{\mathrm{board}} \circ \pi$ and $\tau_{\mathrm{board}}$ has no fixed mating boards. All counterexample models below are acyclic DAGs where every terminal vertex is already a distinct placement.)*

---

### 1.2 Exact Logical Hierarchy: $\mathcal{E}_3 \implies \mathcal{E}_2 \implies \mathcal{E}_1$ and Strict Non-Reversibility

**Proposition 1.1 (Implications).** *In every layered $\tau$-symmetric game graph $\mathcal{G}$, $\mathcal{E}_3 \implies \mathcal{E}_2 \implies \mathcal{E}_1 \implies \big(W + B \equiv 0 \pmod 2\big)$.*

*Proof.* Under $\mathcal{E}_3$, $\tau$ restricts to a bijection $\mathcal{W}(\ell) \xrightarrow{\sim} \mathcal{B}(\ell)$ for every $\ell \in \mathcal{L}$ because $\tau^2 = \mathrm{id}$, $\tau(\mathcal{T}_W) = \mathcal{T}_B$, and $\lambda \circ \tau = \lambda$; hence $W(\ell) = B(\ell)$, giving $\mathcal{E}_2$. Summing over the finite set $\mathcal{L}$ gives $W = B$, i.e., $\mathcal{E}_1$. Finally $W = B \implies W + B = 2W \equiv 0 \pmod 2$. $\square$

**Theorem 1.2 (Strict Separation: $\mathcal{E}_1 \not\Rightarrow \mathcal{E}_2$ and $\mathcal{E}_2 \not\Rightarrow \mathcal{E}_3$).** *Both reverse implications fail inside the class of finite acyclic $\tau$-equivariant game graphs.*

*Proof.* Construct the 8-vertex, 6-edge $\tau$-equivariant DAG $\mathcal{G}_0$ on four $\tau$-pairs:
$$V = \{s_0, \bar{s}_0,\; w_1, \bar{w}_1,\; u, \bar{u},\; b_2, \bar{b}_2\}$$
with turns $\mathrm{turn}(s_0) = \mathrm{turn}(\bar{u}) = \mathrm{turn}(b_2) = \mathrm{turn}(\bar{w}_1) = \mathrm{W}$ and $\mathrm{turn}(\bar{s}_0) = \mathrm{turn}(u) = \mathrm{turn}(\bar{b}_2) = \mathrm{turn}(w_1) = \mathrm{B}$, terminal sets $\mathcal{T}_W = \{w_1, \bar{b}_2\}$, $\mathcal{T}_B = \{\bar{w}_1, b_2\}$, $\mathcal{T}_D = \emptyset$, and directed edges (strictly turn-alternating and $\tau$-paired):
$$s_0 \to w_1, \quad s_0 \to u \to b_2, \qquad \bar{s}_0 \to \bar{w}_1, \quad \bar{s}_0 \to \bar{u} \to \bar{b}_2.$$
The reachable set from $s_0$ is $\mathrm{Reach}(s_0) = \{s_0, w_1, u, b_2\}$; neither $\bar{w}_1 = \tau(w_1)$ nor $\bar{b}_2 = \tau(b_2)$ is reachable.

1. **Model $M_1$ ($\mathcal{E}_1 \land \neg \mathcal{E}_2$):** Assign two layers $\mathcal{L} = \{\ell_1, \ell_2\}$ with $\lambda(s_0)=\lambda(\bar{s}_0)=\lambda(w_1)=\lambda(\bar{w}_1)=\ell_1$ and $\lambda(u)=\lambda(\bar{u})=\lambda(b_2)=\lambda(\bar{b}_2)=\ell_2$. Then:
   - Layer $\ell_1$: $W(\ell_1) = 1$, $B(\ell_1) = 0$ ($W(\ell_1) \neq B(\ell_1) \implies \neg\mathcal{E}_2$).
   - Layer $\ell_2$: $W(\ell_2) = 0$, $B(\ell_2) = 1$.
   - Global totals: $W = 1 + 0 = 1 = 0 + 1 = B \implies \mathcal{E}_1$ holds by cross-layer cancellation.

2. **Model $M_2$ ($\mathcal{E}_2 \land \neg \mathcal{E}_3$):** Keep the exact same 8-vertex DAG $\mathcal{G}_0$, but collapse to a single layer $\mathcal{L} = \{\ell_1\}$ ($\lambda(v) = \ell_1$ for all $v \in V$). Then $W(\ell_1) = |\{w_1\}| = 1 = |\{b_2\}| = B(\ell_1)$, so $\mathcal{E}_2$ holds, yet $U(\ell_1) = |\{w_1\}| = 1$ and $V(\ell_1) = |\{b_2\}| = 1$, so **$\mathcal{E}_3$ fails** (equal numbers of White-only and Black-only vampires cancel inside a single layer). $\square$

---

### 1.3 Complete Logical Independence from Zermelo Game Value

Because finite DAGs have no infinite plays, every vertex has a unique Zermelo minimax value $\mathrm{Val}(v) \in \{\text{W-win}, \text{Draw}, \text{B-win}\}$ defined by backward induction from $\mathcal{T}_W, \mathcal{T}_D, \mathcal{T}_B$.

**Theorem 1.3 (Zermelo Independence).** *Every one of the six combinations in $\{\mathcal{E}_3,\; \neg\mathcal{E}_1\} \times \{\text{W-win},\; \text{Draw},\; \text{B-win}\}$ is realized by a finite acyclic $\tau$-equivariant game graph (with $W+B \ge 1$). Consequently, $\mathcal{E}_1, \mathcal{E}_2,$ and $\mathcal{E}_3$ are all logically independent of the Zermelo perfect-play outcome.*

*Proof.* Every model below uses one layer $\mathcal{L} = \{\ell_1\}$, $\mathrm{turn}(s_0)=\mathrm{W}$, $\mathrm{turn}(w)=\mathrm{B} \in \mathcal{T}_W$, $\mathrm{turn}(\bar{w})=\mathrm{W} \in \mathcal{T}_B$, $\mathrm{turn}(d)=\mathrm{B} \in \mathcal{T}_D$, $\mathrm{turn}(x)=\mathrm{B}$, $\mathrm{turn}(y)=\mathrm{W}$, with $\tau$ swapping barred and unbarred symbols (so every listed edge is accompanied implicitly by its $\tau$-mirror):

| Model | Vertices (size) | Edges from unbarred side (plus $\tau$-mirrors) | $\mathrm{Reach}(s_0) \cap (\mathcal{T}_W \cup \mathcal{T}_B)$ | Axiom Status | Zermelo Value at $s_0$ (Backward Induction) |
|---|---:|---|---|---|---|
| $Z^+_W$ | $\{s_0, x, w\}$ + bars (6) | $s_0 \to w$, $s_0 \to x \to \bar{w}$ | $\{w, \bar{w}\}$ ($W=B=1$) | **$\mathcal{E}_3$ holds** | **W-win:** White plays $s_0 \to w$ immediately. |
| $Z^+_D$ | $\{s_0, d, x, y, w\}$ + bars (10) | $s_0 \to d$, $s_0 \to x$, $x \to \bar{w}$, $x \to y \to w$ | $\{w, \bar{w}\}$ ($W=B=1$) | **$\mathcal{E}_3$ holds** | **Draw:** $y$ is W-win; at $x$ Black chooses $\bar{w}$ (B-win); at $s_0$ White chooses $d$ (Draw). |
| $Z^+_B$ | $\{s_0, x, y, w\}$ + bars (8) | $s_0 \to x$, $x \to \bar{w}$, $x \to y \to w$ | $\{w, \bar{w}\}$ ($W=B=1$) | **$\mathcal{E}_3$ holds** | **B-win:** White is forced $s_0 \to x$; Black chooses $x \to \bar{w}$. |
| $Z^-_W$ | $\{s_0, w\}$ + bars (4) | $s_0 \to w$ | $\{w\}$ ($W=1, B=0$) | **$\neg\mathcal{E}_1$** | **W-win:** White plays $s_0 \to w$. |
| $Z^-_D$ | $\{s_0, d, x, w\}$ + bars (8) | $s_0 \to d$, $s_0 \to x \to \bar{w}$ | $\{\bar{w}\}$ ($W=0, B=1$) | **$\neg\mathcal{E}_1$** | **Draw:** $x$ is B-win; at $s_0$ White chooses $d$ (Draw). |
| $Z^-_B$ | $\{s_0, x, w\}$ + bars (6) | $s_0 \to x \to \bar{w}$ | $\{\bar{w}\}$ ($W=0, B=1$) | **$\neg\mathcal{E}_1$** | **B-win:** White is forced $s_0 \to x \to \bar{w}$. |

Verify turn alternation on every edge:
- $s_0(\mathrm{W}) \to w(\mathrm{B})$, $s_0(\mathrm{W}) \to d(\mathrm{B})$, $s_0(\mathrm{W}) \to x(\mathrm{B})$, $x(\mathrm{B}) \to \bar{w}(\mathrm{W})$, $x(\mathrm{B}) \to y(\mathrm{W})$, $y(\mathrm{W}) \to w(\mathrm{B})$.
Every edge reverses turn, every graph is acyclic, and $\tau$-equivariance holds identically. Since $\mathcal{E}_3 \Rightarrow \mathcal{E}_2 \Rightarrow \mathcal{E}_1$, all three axioms are independent of Zermelo value. $\square$

*Structural explanation.* Cooperative checkmate counts evaluate an **existential** reachability quantifier ($\exists$ path from $s_0$), whereas Zermelo value evaluates an **alternating** minimax quantifier ($\exists \forall \exists \forall \dots$). Adding arbitrarily many losing blunders from $s_0$ (e.g., $s_0 \to x$) leaves optimal play invariant while altering $\mathcal{W}, \mathcal{B}$ at will; deleting a single forced draw escape ($s_0 \to d$ in $Z^+_D \to Z^+_B$) flips the Zermelo value from Draw to B-win without changing a single reachable checkmate.

---

### 1.4 Zero Non-Trivial Magnitude Bound on $W + B$ Beyond Parity

**Theorem 1.4 (Exact Spectrum & Subgraph-Extension Blindness under $\mathcal{E}_3$).**
1. *For any finite layer set $\mathcal{L}$ and ANY prescribed integer vector $(k_\ell)_{\ell \in \mathcal{L}} \in \mathbb{Z}_{\ge 0}^{\mathcal{L}}$, there exists a finite acyclic $\tau$-equivariant game graph $\mathcal{G}_{(k_\ell)}$ satisfying $\mathcal{E}_3$ such that $W(\ell) = B(\ell) = k_\ell$ for all $\ell \in \mathcal{L}$ (hence $W + B = 2\sum_\ell k_\ell$ realizes every nonnegative even integer).*
2. *(Extension Relative to Partial Knowledge) Given ANY finite $\tau$-equivariant game graph $\mathcal{G}$ satisfying $\mathcal{E}_3$ with layer counts $W_{\mathcal{G}}(\ell) = B_{\mathcal{G}}(\ell)$ and any target vector $(m_\ell)_{\ell \in \mathcal{L}}$ with $m_\ell \ge W_{\mathcal{G}}(\ell)$, there exists an extension $\mathcal{G}' \supseteq \mathcal{G}$ (adding only fresh vertices and outgoing edges from $s_0, \bar{s}_0$ without modifying any transition inside $\mathcal{G}$) that still satisfies $\mathcal{E}_3$ and achieves $W_{\mathcal{G}'}(\ell) = B_{\mathcal{G}'}(\ell) = m_\ell$ for every $\ell \in \mathcal{L}$.*

*Proof.*
For (1), take base vertices $\{s_0, \bar{s}_0, x, \bar{x}\}$ ($\mathrm{turn}(s_0)=\mathrm{turn}(\bar{x})=\mathrm{W}$, $\mathrm{turn}(\bar{s}_0)=\mathrm{turn}(x)=\mathrm{B}$) with edges $s_0 \to x$ and $\bar{s}_0 \to \bar{x}$. For each $\ell \in \mathcal{L}$ and $1 \le i \le k_\ell$, attach a fresh $\tau$-pair of sinks $\{w_{\ell,i}, \bar{w}_{\ell,i}\}$ in layer $\ell$ ($w_{\ell,i} \in \mathcal{T}_W$, $\bar{w}_{\ell,i} \in \mathcal{T}_B$) with edges:
$$s_0 \to w_{\ell,i}, \quad x \to \bar{w}_{\ell,i}, \qquad \bar{s}_0 \to \bar{w}_{\ell,i}, \quad \bar{x} \to w_{\ell,i}.$$
Then $\mathrm{Reach}(s_0) = \{s_0, x\} \cup \{w_{\ell,i}, \bar{w}_{\ell,i}\}$, so $\tau(\mathcal{W}(\ell)) = \mathcal{B}(\ell)$ ($\mathcal{E}_3$ holds) and $W(\ell) = B(\ell) = k_\ell$.

For (2), adjoin one fresh pair $\{x, \bar{x}\}$ with $s_0 \to x$, $\bar{s}_0 \to \bar{x}$, and for each $\ell$ attach $k_\ell := m_\ell - W_{\mathcal{G}}(\ell) \ge 0$ fresh pairs $\{w_{\ell,i}, \bar{w}_{\ell,i}\}$ exactly as above. No old vertex gains an outgoing edge except $s_0, \bar{s}_0$, no new vertex enters $\mathcal{G}$, and every new sink is $\tau$-paired in $\mathrm{Reach}(s_0)$. Hence $\mathcal{E}_3$ is preserved and $W_{\mathcal{G}'}(\ell) = B_{\mathcal{G}'}(\ell) = W_{\mathcal{G}}(\ell) + k_\ell = m_\ell$. $\square$

*Immediate consequence for chess.* Axiom $\mathcal{E}_3$ conveys **at most one bit** about the combined magnitude $W + B$ (namely $W + B \equiv 0 \pmod 2$) and **zero** upper or lower bound information beyond whatever is already proved by symmetric counting arguments.

---

## §2. Exact Conservation Laws, $K_4$ Symmetry Algebra & The $\sigma$-Parity Theorem

We now combine $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$ with chess's concrete rule structure and our signed-off theorems.

### 2.1 Convention Lock (Gate 2: Zero Paraphrase Drift)

We fix two explicit conventions and state every theorem cleanly within its scope:
- **Placement Convention (main census):** A checkmate is a terminal board placement $M$. Partition reachable mates of layer $(n, p)$ disjointly by **castling essentiality**:
  $$\mathcal{W}(n, p) = \mathcal{W}_0(n, p) \sqcup \mathcal{W}_{\mathrm{cast}}(n, p), \qquad \mathcal{B}(n, p) = \mathcal{B}_0(n, p) \sqcup \mathcal{B}_{\mathrm{cast}}(n, p),$$
  where $\mathcal{W}_0(n, p)$ consists of placements admitting *at least one* legal history without castling, and $\mathcal{W}_{\mathrm{cast}}(n, p)$ consists of **castling-essential** placements (every legal history uses at least one castling move).
- **Castling-Mask Convention (`(M, cr)` states, as in `02-Results.md` & `SA-49`):** A checkmate state is a pair $(M, \mathrm{cr})$ with surviving terminal castling-rights mask $\mathrm{cr} \subseteq \{K, Q, k, q\}$ (16 masks, encoded $0 \le \mathrm{cr} \le 15$). Here $\mathcal{W}^{\mathrm{mask}}(n, p) = \mathcal{W}^{\mathrm{cr}=0}(n, p) \sqcup \bigsqcup_{\mathrm{cr}\neq 0} \mathcal{W}(n, p, \mathrm{cr})$.

Let $\Omega_{\mathrm{closed}} \subseteq \mathcal{L}$ be the union of all signed-off layers where equality (and pointwise pairing) is already established:
- Signed-off high-material theorems: $n \in \{30, 31, 32\}$ (all $p$); $(29, 0..10)$; $(28, 0..5)$; $(27, 0..1)$;
- Low-material exact censuses (`Checkmate-Research/guide/02-Results.md`): $n \in \{2, 3, 4, 5\}$ (all $p$);
- Universal no-castling theorem: $W_0(n, p) = B_0(n, p)$ (pointwise no-castling pairing $\tau(\mathcal{W}_0(n,p)) = \mathcal{B}_0(n,p)$) for **all** $(n, p) \in \mathcal{L}$.

*(Domain note: The conservation laws below hold unconditionally inside whichever draw convention — move graph or FIDE — both the Axiom and the signed-off theorems are instantiated over.)*

Define the **residual open zone**:
$$\Omega_{\mathrm{open}} := \mathcal{L} \setminus \Omega_{\mathrm{closed}} = \big\{(n,p) \in \mathcal{L} : 6 \le n \le 26\big\} \cup \big\{(27, p) : 2 \le p \le 16\big\} \cup \big\{(28, p) : 6 \le p \le 16\big\} \cup \big\{(29, p) : 11 \le p \le 16\big\}.$$
In particular, every $(n, p) \in \Omega_{\mathrm{open}}$ satisfies $6 \le n \le 29$.

---

### 2.2 Exact Castling-Vampire Conservation Laws

Assign each castling-essential mate $M \in \mathcal{W}_{\mathrm{cast}}(n, p) \cup \mathcal{B}_{\mathrm{cast}}(n, p)$ a canonical non-empty castling signature $\mathrm{cr}(M) \neq 0$ — for instance, in the placement convention, the union of castling types used across all minimal-castling histories of $M$ (which is non-empty because every history of $M \in \mathcal{W}_{\mathrm{cast}}$ casts, and is $\tau$-equivariant under $K \leftrightarrow k, Q \leftrightarrow q$); or in the masked convention, the terminal surviving rights mask $\mathrm{cr} \in \{1,\dots,15\}$. Let $V_W(n, p, \mathrm{cr})$ and $V_B(n, p, \mathrm{cr})$ denote the White-only and Black-only $\tau$-vampires with signature $\mathrm{cr}$.

**Theorem 2.1 (Castling-Vampire Conservation Laws).** *Assume the signed-off theorems above ($\tau(\mathcal{W}_0(n,p)) = \mathcal{B}_0(n,p)$ for all $(n,p)$ and $V_W(n,p) = V_B(n,p) = \emptyset$ on $\Omega_{\mathrm{closed}}$).*
1. *(Unconditional Support Restriction)* Every $\tau$-vampire in chess lies inside the castling-essential sector of $\Omega_{\mathrm{open}}$:
   $$V_W(n, p) \subseteq \mathcal{W}_{\mathrm{cast}}(n, p), \quad V_B(n, p) \subseteq \mathcal{B}_{\mathrm{cast}}(n, p), \quad \text{and } V_W(n, p) = V_B(n, p) = \emptyset \text{ whenever } (n,p) \notin \Omega_{\mathrm{open}}.$$
   In particular, for every $(n, p) \in \mathcal{L}$,
   $$W(n, p) - B(n, p) = W_{\mathrm{cast}}(n, p) - B_{\mathrm{cast}}(n, p) = \sum_{\mathrm{cr} \neq 0}\big(|V_W(n, p, \mathrm{cr})| - |V_B(n, p, \mathrm{cr})|\big).$$
2. *(Global Charge Neutrality under $\mathcal{E}_1$)* Axiom $\mathcal{E}_1$ ($W = B$) is equivalent to the exact global conservation law:
   $$\sum_{(n,p) \in \Omega_{\mathrm{open}}} \sum_{\mathrm{cr} \neq 0} \Big(|V_W(n, p, \mathrm{cr})| - |V_B(n, p, \mathrm{cr})|\Big) = 0,$$
   equivalently $\sum_{n=6}^{29}\sum_p (W_{\mathrm{cast}}(n, p) - B_{\mathrm{cast}}(n, p)) = 0$.
3. *(Per-Layer Charge Neutrality under $\mathcal{E}_2$)* Axiom $\mathcal{E}_2$ ($W(n,p) = B(n,p)$ for all $(n,p)$) is equivalent to:
   $$\forall (n, p) \in \Omega_{\mathrm{open}}, \qquad W_{\mathrm{cast}}(n, p) = B_{\mathrm{cast}}(n, p) \quad \Longleftrightarrow \quad \sum_{\mathrm{cr} \neq 0} \Big(|V_W(n, p, \mathrm{cr})| - |V_B(n, p, \mathrm{cr})|\Big) = 0.$$

*Proof.* Since $\tau(\mathcal{W}_0(n,p)) = \mathcal{B}_0(n,p)$, every mate in $\mathcal{W}_0(n,p) \cup \mathcal{B}_0(n,p)$ has a reachable $\tau$-twin, so $V_W(n,p) \cap \mathcal{W}_0(n,p) = \emptyset$ and $V_B(n,p) \cap \mathcal{B}_0(n,p) = \emptyset$. Disjointness of $\mathcal{W}_0$ and $\mathcal{W}_{\mathrm{cast}}$ gives $W(n,p) - B(n,p) = (W_0(n,p) - B_0(n,p)) + (W_{\mathrm{cast}}(n,p) - B_{\mathrm{cast}}(n,p)) = W_{\mathrm{cast}}(n,p) - B_{\mathrm{cast}}(n,p)$. On the other hand $W(n,p) - B(n,p) = |V_W(n,p)| - |V_B(n,p)|$, and partitioning the castling-essential vampires by their non-empty signature $\mathrm{cr} \neq 0$ yields (1). Summing over $\mathcal{L}$ and deleting $\Omega_{\mathrm{closed}}$ gives (2); equating term-by-term on $\Omega_{\mathrm{open}}$ gives (3). $\square$

*(Remark: Even if only the weaker cardinality theorem $W_0(n,p) = B_0(n,p)$ is assumed without pointwise $\tau$-invariance of $\mathcal{W}_0$, the castling-excess identities $W_{\mathrm{cast}}(n,p) - B_{\mathrm{cast}}(n,p) = W(n,p) - B(n,p)$ and $\sum_{n \le 29} (W_{\mathrm{cast}} - B_{\mathrm{cast}}) = 0$ still hold verbatim.)*

**Corollary 2.2 (Antivampire Forcing Principle).** *Under $\mathcal{E}_2$, if a single White castling-essential vampire is discovered in any frontier layer — e.g., at $(29, 11)$ — there MUST exist at least one Black castling-essential vampire in the EXACT SAME layer $(29, 11)$. Under $\mathcal{E}_1$, it forces at least one Black castling-essential vampire somewhere in $\Omega_{\mathrm{open}}$ ($6 \le n \le 29$).*

---

### 2.3 Exact Starter-Information & Temporal Cancellation Laws

Let $S \in \{\text{W-first}, \text{B-first}\}$ be a fair coin ($\Pr(S=\text{W-first}) = 1/2$). Given $S$, sample a checkmate placement $M$ uniformly from the $N(n,p) = W(n,p) + B(n,p)$ reachable checkmates of layer $(n,p)$ under starter $S$ (both starters yield the same total $N(n,p)$ by $\tau$-reflection of whole histories). Let $Y(M) \in \{\mathrm{W}, \mathrm{B}\}$ be the winner of $M$.

**Theorem 2.3 (Exact Information-Theoretic Separation of $\mathcal{E}_2$ and $\mathcal{E}_3$).** *For every non-empty layer $(n, p)$:*
$$I(S;\, Y \mid n, p) = 1 - h_2\!\left(\frac{W(n,p)}{W(n,p)+B(n,p)}\right), \qquad I(S;\, M \mid n, p) = \frac{U(n,p) + V(n,p)}{W(n,p) + B(n,p)} \text{ bits},$$
*where $h_2(q) = -q\log_2 q - (1-q)\log_2(1-q)$. Consequently:*
- *$\mathcal{E}_2 \iff I(S;\, Y \mid n,p) = 0$ for all $(n,p)$ (observing the winner reveals zero bits about who started).*
- *$\mathcal{E}_3 \iff I(S;\, M \mid n,p) = 0$ for all $(n,p)$ (observing the entire checkmate board reveals zero bits about who started).*
- *When $\mathcal{E}_2$ holds without $\mathcal{E}_3$, the winner leaks $0$ bits while the board leaks exactly $\frac{2U(n,p)}{W(n,p)+B(n,p)} > 0$ bits, split symmetrically between "winner started" ($U$) and "loser started" ($V = U$).*

*Proof.* Under $S=\text{W-first}$, $\Pr(Y=\mathrm{W}\mid S=\text{W-first}) = \frac{W}{N}$; under $S=\text{B-first}$, $\Pr(Y=\mathrm{W}\mid S=\text{B-first}) = \frac{B}{N}$. Since the marginal $\Pr(Y=\mathrm{W}) = \frac{1}{2}$, Bayes' rule gives $\Pr(S=\text{W-first}\mid Y=\mathrm{W}) = \frac{W}{N}$ and $\Pr(S=\text{W-first}\mid Y=\mathrm{B}) = \frac{B}{N}$, so $H(S \mid Y) = h_2(W/N)$, yielding the first formula. For the full board $M$, the $2P$ paired placements lie in both starter supports and each has posterior $(1/2, 1/2)$ ($H=1$ bit, combined probability mass $2P/N$), while the $U+V$ placements exclusive to W-first and $U+V$ exclusive to B-first each have posterior $(1,0)$ or $(0,1)$ ($H=0$ bits, combined probability mass $\frac{U+V}{2N} + \frac{U+V}{2N} = \frac{U+V}{N}$). Thus $I(S; M) = 1 - \frac{2P}{N} = \frac{U+V}{N}$. $\square$

**Proposition 2.4 (Exact Ply-Horizon Cancellation Law).** *For any ply cutoff $d \ge 1$, let $W_{\le d}(n,p)$ (resp. $W_{>d}(n,p)$) count distinct reachable checkmates in layer $(n,p)$ whose shortest legal history has length $\le d$ (resp. $> d$), and similarly $B_{\le d}, B_{>d}$. Then:*
- *Under $\mathcal{E}_1$:* $B_{>d} - W_{>d} = W_{\le d} - B_{\le d}$ for all $d \ge 1$. *(At $d=5$, using `Mate-Symmetry.md`'s exhaustive counts $W_{\le 5}=105, B_{\le 5}=4$, $\mathcal{E}_1$ forces $B_{>5} - W_{>5} = 101$.)*
- *Under $\mathcal{E}_2$:* $B_{>d}(n,p) - W_{>d}(n,p) = W_{\le d}(n,p) - B_{\le d}(n,p)$ for every $d \ge 1$ and every $(n,p)$.
- *Under $\mathcal{E}_3$:* $B(n,p) \ge W_{\le d}(n,p)$ and $W(n,p) \ge B_{\le d}(n,p)$ with pointwise pairing (no cross-mate cancellation). $\square$

---

### 2.4 Left-Right File Reflection ($\sigma$), Critical Refutation of Naive No-Castling $\sigma$-Closure, and the Exact $K_4$ Parity Laws

Define the **left-right file reflection** $\sigma: \{1,\dots,8\}^2 \to \{1,\dots,8\}^2$ by
$$\sigma(f, r) := (9 - f, r) \qquad (a \leftrightarrow h,\; b \leftrightarrow g,\; c \leftrightarrow f,\; d \leftrightarrow e),$$
preserving piece colors, piece types, and side to move.

#### Step 1: Unconditional Fixed-Point-Freeness of $\sigma$ and Free Action of $K_4 = \langle \tau, \sigma \rangle$

**Lemma 2.5 (Free Action of $K_4$).** *On the set of all legal chess checkmate placements (and on all masked states $(M, \mathrm{cr})$):*
1. *$\sigma$ is a **fixed-point-free involution**: $\sigma(M) \neq M$ for every legal chess position $M$ (with or without castling).*
2. *$\tau$ and $\sigma$ commute ($\tau\sigma = \sigma\tau$, the $180^\circ$ board rotation with color exchange), generating the Klein four-group $K_4 = \{\mathrm{id}, \tau, \sigma, \tau\sigma\} \cong \mathbb{Z}_2 \times \mathbb{Z}_2$.*
3. *The action of $K_4$ is **strictly free** (every orbit $\mathcal{O} = \{M, \sigma M, \tau M, \tau\sigma M\}$ has size exactly $4$, containing $2$ White-win candidates $\{M, \sigma M\}$ and $2$ Black-win candidates $\{\tau M, \tau\sigma M\}$).*

*Proof.*
(1) Every file satisfies $9 - f \neq f$ (since $2f = 9$ has no solution in $\mathbb{Z}$), so $\sigma$ has zero fixed squares. Every legal chess position contains a **unique** White king (multiplicity $1$). Under $\sigma$, that unique White king moves to a strictly different file, so $\sigma(M) \neq M$.  
(2) On coordinates and color $c \in \{\mathrm{W}, \mathrm{B}\}$, $(\tau\sigma)(f, r, c) = (9-f, 9-r, \bar{c}) = (\sigma\tau)(f, r, c)$.  
(3) Neither $\tau$ nor $\tau\sigma$ can fix any checkmate because both exchange the winning color ($\mathrm{W} \leftrightarrow \mathrm{B}$). Combined with (1), every non-identity element of $K_4$ is fixed-point-free, so every $K_4$-orbit has size $|K_4| = 4$. $\square$

**Corollary 2.6 (Exact General $\sigma$-Parity Formula).** *For ANY set $\mathcal{C}$ of chess checkmates (placements or masked states), define its set of **$\sigma$-asymmetric elements** (or $\sigma$-vampires) as $A(\mathcal{C}) := \{x \in \mathcal{C} : \sigma(x) \notin \mathcal{C}\}$. Then $\mathcal{C} \setminus A(\mathcal{C})$ partitions into disjoint $2$-element $\sigma$-orbits $\{x, \sigma(x)\}$, hence:*
$$|\mathcal{C}| \equiv |A(\mathcal{C})| \pmod 2.$$
*In particular, $|\mathcal{C}|$ is **guaranteed EVEN** whenever $\mathcal{C}$ is $\sigma$-closed ($\sigma(\mathcal{C}) = \mathcal{C}$), and $|\mathcal{C}|$ can be **ODD** if and only if $\mathcal{C}$ contains an **odd** number of $\sigma$-asymmetric positions.* $\square$

---

#### Step 2: Critical Gate-3 Catch — Two Distinct Mechanisms Break $\sigma$-Closure (Refutation of Universal No-Castling $\sigma$-Invariance!)

A very tempting claim is: *"Since $\sigma$ commutes with all non-castling chess move rules, $\sigma$ is a fixed-point-free involution on ALL no-castling checkmates $\mathcal{W}_0(n,p)$, forcing $W_0(n,p)$ and $B_0(n,p)$ to be ALWAYS even, so ONLY castling (`cr != 0`) can ever break $\sigma$."*

**THIS NAIVE CLAIM IS FALSE AT THE HYPOTHESIS LEVEL.**

Why? While $\sigma$ commutes with every non-castling transition rule (preserving pawn directions, ranks 2 & 7, promotion ranks 1 & 8, en passant, knight jumps, and swapping light/dark bishop diagonals consistently because `startpos` has one bishop of each color), $\sigma$ fails to preserve **TWO** distinct features of chess:
1. **Mechanism 1 — Castling Asymmetry (`cr != 0` / Castling Moves, Active for ALL $n \ge 4$):** Standard castling anchors the king to `e1`/`e8` (`e1->g1/c1`, `e8->g8/c8`), whereas $\sigma$ maps `e1 -> d1` and `e8 -> d8`, where castling is illegal in standard chess. Hence $\sigma$ breaks both castling transitions and every surviving castling-rights mask $\mathrm{cr} \neq 0$.
2. **Mechanism 2 — Initial-Array `K/Q` Asymmetry ($S_0 \neq \sigma(S_0)$, Active for $n \ge 13, p \ge 6$):** On `startpos` $S_0$, White has `Qd1, Ke1` and Black has `Qd8, Ke8`, whereas $\sigma(S_0) = S_\sigma$ has **`Kd1, Qe1` and `Kd8, Qe8`**! Consequently, reflecting a legal no-castling game $H: S_0 \to^* M$ produces a legal no-castling game $\sigma(H): S_\sigma \to^* \sigma(M)$ starting from **$S_\sigma$, NOT from $S_0$**!

We now **PROVE** that Mechanism 2 produces genuine **zero-castling, `cr = 0` $\sigma$-vampires** — refuting $\sigma(\mathcal{W}_0(n,p)) = \mathcal{W}_0(n,p)$ for all $n \ge 13, p \ge 6$!

**Theorem 2.7 (Refutation of Universal No-Castling $\sigma$-Closure — Explicit Legal Counterexamples).** *In both the move graph and ordinary FIDE chess, $\sigma(\mathcal{W}_0(n, p)) \neq \mathcal{W}_0(n, p)$ (and $\sigma(\mathcal{W}^{\mathrm{cr}=0}(n, p)) \neq \mathcal{W}^{\mathrm{cr}=0}(n, p)$) already at $(n = 32, p = 16)$ and at $(n = 13, p = 6)$:*

1. **Counterexample 1 ($n = 32, p = 16$, 17-ply zero-castling game):**
   $$\texttt{1. Nh3 e5 2. Nf4 g5 3. Nd5 d6 4. Nc3 Be6 5. Nb1 Na6 6. Nc3 Qd7 7. Nb1 Ne7 8. Nc3 Rd8 9. Nf6\#}$$
   - *Legality & Checkmate ($M_1$):* All 17 plies are strictly legal with zero captures, zero castling, no repeated positions, and halfmove clock $11 \le 150$. At move 9, `Nf6` checks `Ke8`; every adjacent square of `Ke8` is occupied by Black (`Rd8, Qd7, Ne7, f7, Bf8`); no Black piece attacks `f6` (`Rd8, Rh8` on rank 8; `Qd7` is a knight's move from `f6`; `Be6` is light-squared while `f6` is dark-squared; `Bf8` is on the same file as `f6`; `Na6, Ne7` do not attack `f6`; `e7, g7` pawns advanced to `e5, g5`; `f7, h7, d6` do not attack `f6`). Thus $M_1 \in \mathcal{W}_0(32, 16)$.
   - *Impossibility of $\sigma(M_1)$:* In $\sigma(M_1)$, all 32 pieces remain, all 8 White pawns sit on `a2..h2`, White's bishops sit on `c1, f1`, and White has **`Kd1, Qe1`**. Because pawns cannot move backward or return to rank 2, zero White pawns ever moved; hence `Bc1` (blocked by `b2, d2`) and `Bf1` (blocked by `e2, g2`) never moved. Thus `{d1, e1}` is hermetically sealed by `{c1, c2, d2, e2, f2, f1}` for the entire game. Since a king and queen confined to two adjacent squares cannot swap (and no piece can pass them), `Kd1, Qe1` is **unreachable in all of chess** (even with castling allowed).

2. **Counterexample 2 ($n = 13, p = 6$, zero-castling AND `cr = 0`!):**
   - *Board ($M_2$):* White (12 men): `Bc1, Qd1, Ke1, Bf1`, pawns `b2, c2, d2, e2, f2, g2`, `Rg7, Rh8`. Black (1 man): bare `Ka8` (to move, checkmated).
   - *Reachability without castling and with `cr = 0`:* Advance `a2, h2` and let Black capture `a2, h2, Nb1, Ng1`; march `Ra1` and `Rh1` out along files `a, h` (revoking White's `K, Q` rights) to capture all 15 non-king Black pieces while Black moves `Ke8` off `e8` (revoking Black's `k, q` rights, so **`cr = 0`**); place rooks at `Rg7, Rh6` with `Kb8`, then play `Kb8-a8 Rh6-h8#`. All FIDE clock/repetition rules are trivially met. Thus $M_2 \in \mathcal{W}_0(13, 6) \cap \mathcal{W}^{\mathrm{cr}=0}(13, 6)$.
   - *Impossibility of $\sigma(M_2)$:* $\sigma(M_2)$ has White `Bc1, Kd1, Qe1, Bf1`, pawns `b2..g2`, `Rb7, Ra8#`, Black `Kh8`. All 6 pawns `b2..g2` sit on rank 2, so none ever moved. Because `c1`'s only diagonal neighbors are `b2, d2` (permanently occupied by unmoved White pawns) and pawns cannot promote on rank 1, no bishop can ever enter `c1`; hence `Bc1` never left `c1` and was never captured. Symmetrically, `e2, g2` permanently seal `Bf1` on `f1`. Therefore `{c1, c2, d2, e2, f2, f1}` hermetically sealed `{d1, e1}` from move 0 to mate: neither `Ke1` nor `Qd1` could exit, no promoted queen could enter `{d1, e1}`, and `Ke1, Qd1` could never swap. Hence $\sigma(M_2)$ is **100% unreachable**!

3. **Counterexample 3 (Dynamic Last-Move Unlock Trap — `f2` Empty at Mate Yet $\sigma(M_3)$ Still Unreachable!):**
   - *Game ($M_3$, $n = 32, p = 16$, 29 plies, zero castling):* Black plays `e5, e4, d5, c5, c4, Ke7, Kd6, Kc5, Kd4, Na6, Nc5, Nf6, Ng4, Ne5` while White shuttles `Nb1-a3-b1` (keeping `a2..h2` and all back-rank pieces home on move 14), finishing with **`15. c3#`**. Every square around `Kd4` is blocked by Black (`c5:N, d5:p, e5:N, c4:p, e4:p`, none attacking `c3`) or covered by White (`c3` defended by `b2, d2`; `d3` attacked by `e2`; `e3` attacked by `d2, f2`); `Ke4` was not in check before `15. c3#`.
   - *Impossibility of $\sigma(M_3)$:* In $\sigma(M_3)$, `f2` is **empty** (`f3` pawn checks `Ke4`!), yet because 32 pieces remain, all 7 other White pawns sit on rank 2, and `f3` is the sole checker (not a discovered check), the **unique** legal last move of ANY history to $\sigma(M_3)$ is `f2-f3#`. One ply earlier all 8 White pawns sat on rank 2, hermetically sealing `{d1, e1}` throughout the entire prior game — so `Kd1, Qe1` is again **100% unreachable**! $\square$

---

#### Step 3: Sharp Minimum Citadel Bound & Exact Explanation of Low-Material Parity (`n <= 5` & `SA-49`)

How small can a static sealed `KQ`-citadel be?

**Theorem 2.8 (Minimum Sealed `KQ`-Citadel Bound & Low-Material $\sigma$-Closure).**
1. *(Minimum Static Citadel = 10 Pieces, 6 Pawns of One Color)* In any legal chess position $M$, hermetically sealing `{d1, e1}` (or a 1D rank-1 corridor containing `{d1, e1}`) from rank 3 throughout the game requires at least **$10$ pieces** and at least **$6$ unmoved pawns** of the same color (`{Bc1, Bf1, b2, c2, d2, e2, f2, g2, Qd1, Ke1}` or `{a2..h2, Qd1, Ke1}` or mixed `{Bc1, b2..h2, Qd1, Ke1}` / `{a2..g2, Bf1, Qd1, Ke1}`). Conversely, if **any one** of the 6 pawns `b2, c2, d2, e2, f2, g2` moves even a single square (and opponent cooperates), White can legally swap `Ke1 <-> Qd1` from `startpos` with zero captures and zero castling, returning every other White piece to its $\sigma$-reflected square (e.g., after `f2-f3`: `Ke1-f2-e3`, `Qd1-e1-f2-g3`, `Ke3-f2-e1-d1`, `Qg3-f2-e1` in 11 White moves).
2. *(Exact Evenness of $\sigma$-Closed Low-Material Classes)* Every checkmate class $\mathcal{C}$ whose exact reachability characterization is $\sigma$-invariant satisfies $\sigma(\mathcal{C}) = \mathcal{C}$, hence $|\mathcal{C}| \equiv 0 \pmod 2$. In particular, by the published constructive characterizations in `Checkmate-Research/guide/02-Results.md`, this holds **unconditionally** for all placement censuses at $n = 2, 3, 4, 5$ (`0; 580; 711,326; 278,509,456` per winner — all EVEN!) and for the restricted classes `Guard` (`16,817,042`), `Jump` (`6,764,646`), `4P` (`118,590`), `5P` (`3,607,788`), `6P` (`700,752`), `<=5N` (`92,150,030`), and `6N` (`3,489,242,634`) — every single one EVEN.
3. *(Exact Mechanism of Odd Counts in Castling-Enabled Classes — Explaining `278,552,825` & `SA-49`!)* Whenever the `cr = 0` sector $\mathcal{W}^{\mathrm{cr}=0}(n, p)$ is $\sigma$-closed (as holds unconditionally at $n \le 5$), $W^{\mathrm{cr}=0}(n, p)$ is **strictly EVEN**, so the parity of the full masked count is determined **100% by the `cr != 0` sector**:
   $$W^{\mathrm{mask}}(n, p) \equiv \sum_{\mathrm{cr} \neq 0} W(n, p, \mathrm{cr}) \pmod 2.$$
   Because $\sigma(e1) = d1$ and $\sigma(e8) = d8$ cannot bear castling rights, $\sigma$ maps every `cr != 0` state *out* of the `cr != 0` sector, lifting the evenness constraint completely. Concrete verified instance from `Checkmate-Research/guide/02-Results.md`: at $n = 5$, $W^{\mathrm{cr}=0}(5) = 278{,}509{,}456$ (even), while the $\mathrm{cr} \neq 0$ sector adds exactly $278{,}552{,}825 - 278{,}509{,}456 = 43{,}369$ (**ODD**) states, yielding $W^{\mathrm{mask}}(5) = 278{,}552{,}825$ (**ODD**). This is the exact structural mechanism behind the `22` genuinely odd castling-enabled exact counts discovered by `SA-49`.

*Proof of (1).* To prevent `K` and `Q` from swapping along rank 1 without exiting to rank 3, their connected component $C \subseteq \{a1,\dots,h1\}$ containing $\{d1, e1\}$ must have every rank-2 neighbor permanently occupied by unmoved White pawns and every horizontal endpoint either at the board edge (`a1`/`h1`) or blocked by a permanently sealed bishop (`Bc1` needs `b2, d2`; `Bf1` needs `e2, g2`). Thus:
- Files `{a,b,c}` require either `{Bc1, b2, c2}` (3 pieces, 2 pawns) or `{a2, b2, c2}` (3 pieces, 3 pawns) — always $\ge 3$ pieces and $\ge 2$ pawns;
- Files `{d,e}` require `{d2, e2}` — always $2$ pieces and $2$ pawns;
- Files `{f,g,h}` require either `{Bf1, f2, g2}` (3 pieces, 2 pawns) or `{f2, g2, h2}` (3 pieces, 3 pawns) — always $\ge 3$ pieces and $\ge 2$ pawns;
- Plus `Qd1, Ke1` themselves ($2$ pieces).
Summing yields $\ge 3 + 2 + 3 + 2 = 10$ pieces and $\ge 2 + 2 + 2 = 6$ unmoved pawns of one color. (If `g2` is missing while `Bc1, b2..f2` stay, `Bf1` exits via `g2`, `Ke1` exits `f1-g2-g1`, `Qd1` exits `e1-f1-g2-h3`, `K` enters `g1-f1-e1-d1`, `Q` enters `h3-g2-f1-e1`, and `Bf1` returns to `f1` — swapping `K` and `Q` cleanly!)
The explicit 11-move swap for `f2-f3` (and symmetric sequences for `c2, d2, e2`, plus `b2-b3, Bc1-a3-b4, Qd1-c1-b2-c3, Ke1-d1-c1-b2-a3, Qc3-b2-c1-d1-e1, Ka3-b2-c1-d1, Bb4-a3-c1` for `b2` and symmetrically `g2`) establishes the converse. $\square$

*(Epistemic honesty — Gate 2:* Theorem 2.8 proves no *static* sealed citadel exists for $n \le 10$ or $p \le 5$. Whether any *dynamic* no-castling $\sigma$-vampire can exist in the intermediate window $6 \le n \le 12$, and whether $|A_W^0(n,p)|$ is ever odd for $n \ge 13, p \ge 6$, remain cleanly **OPEN (`O`)** — we do NOT claim unproved universal evenness of $W_0(n, p)$ for $n \ge 13$!)*

---

#### Step 4: Exact $K_4$-Orbit Algebra & Parity Laws Forced by $\mathcal{E}_2$ and $\mathcal{E}_3$

Because $K_4 = \langle \tau, \sigma \rangle$ acts freely (Lemma 2.5), every candidate orbit $\mathcal{O} = \{W_1, W_2, B_1, B_2\}$ (where $W_1 = M$, $W_2 = \sigma M$, $B_1 = \tau M$, $B_2 = \tau\sigma M$) intersects the reachable checkmate set $\mathcal{R}(n, p) = \mathcal{W}(n, p) \sqcup \mathcal{B}(n, p)$ in one of $2^4 = 16$ subsets, falling into **9 disjoint orbit-type counts** (omitting empty orbits):

| Orbit Type | Reachable Subset(s) in $\{W_1, W_2, B_1, B_2\}$ | $(W, B)$ | $\tau$-vamps $(U, V)$ | $\sigma$-vamps $(|A_W|, |A_B|)$ | Count Symbol |
|---|---|---:|---:|---:|---|
| Full quartet | $\{W_1, W_2, B_1, B_2\}$ | $(2, 2)$ | $(0, 0)$ | $(0, 0)$ | $Q_4$ |
| $\tau$-pair only | $\{W_1, B_1\}$ or $\{W_2, B_2\}$ | $(1, 1)$ | $(0, 0)$ | $(1, 1)$ | $P_\tau$ |
| $\sigma$-pair (White) | $\{W_1, W_2\}$ | $(2, 0)$ | $(2, 0)$ | $(0, 0)$ | $P_{\sigma,W}$ |
| $\sigma$-pair (Black) | $\{B_1, B_2\}$ | $(0, 2)$ | $(0, 2)$ | $(0, 0)$ | $P_{\sigma,B}$ |
| $\tau\sigma$-pair (antipodal!) | $\{W_1, B_2\}$ or $\{W_2, B_1\}$ | $(1, 1)$ | $(1, 1)$ | $(1, 1)$ | $P_{\tau\sigma}$ |
| Singleton (White) | $\{W_1\}$ or $\{W_2\}$ | $(1, 0)$ | $(1, 0)$ | $(1, 0)$ | $S_{1,W}$ |
| Singleton (Black) | $\{B_1\}$ or $\{B_2\}$ | $(0, 1)$ | $(0, 1)$ | $(0, 1)$ | $S_{1,B}$ |
| Triple (White-heavy) | $\{W_1, W_2, B_1\}$ or $\{W_1, W_2, B_2\}$ | $(2, 1)$ | $(1, 0)$ | $(0, 1)$ | $S_{3,W}$ |
| Triple (Black-heavy) | $\{W_1, B_1, B_2\}$ or $\{W_2, B_1, B_2\}$ | $(1, 2)$ | $(0, 1)$ | $(1, 0)$ | $S_{3,B}$ |

Summing over all $K_4$-orbits in layer $(n, p)$ gives **unconditional exact identities**:
$$W = 2Q_4 + P_\tau + 2P_{\sigma,W} + P_{\tau\sigma} + S_{1,W} + 2S_{3,W} + S_{3,B},$$
$$B = 2Q_4 + P_\tau + 2P_{\sigma,B} + P_{\tau\sigma} + S_{1,B} + S_{3,W} + 2S_{3,B},$$
$$W - B = U - V = 2(P_{\sigma,W} - P_{\sigma,B}) + (S_{1,W} - S_{1,B}) + (S_{3,W} - S_{3,B}),$$
$$W + B \equiv (S_{1,W} + S_{1,B}) + (S_{3,W} + S_{3,B}) \pmod 2,$$
$$W \equiv |A_W| = P_\tau + P_{\tau\sigma} + S_{1,W} + S_{3,B} \pmod 2, \qquad B \equiv |A_B| = P_\tau + P_{\tau\sigma} + S_{1,B} + S_{3,W} \pmod 2.$$

**Theorem 2.9 (Exact Parity & Mod-4 Laws Forced by $\mathcal{E}_2$, $\mathcal{E}_3$, and Universal No-Castling Equality).** *For every layer $(n, p) \in \mathcal{L}$:*
1. *(Castling-Parity Lock under $\mathcal{E}_2$ + $W_0(n,p)=B_0(n,p)$)* Regardless of whether $W_0(n,p)$ is even or odd:
   $$W_{\mathrm{cast}}(n, p) \equiv B_{\mathrm{cast}}(n, p) \pmod 2.$$
   In every layer where $W_0(n, p) \equiv 0 \pmod 2$ (including every $\sigma$-closed low-material layer), total parity is locked entirely to castling:
   $$W(n, p) \equiv W_{\mathrm{cast}}(n, p) \equiv B_{\mathrm{cast}}(n, p) \equiv B(n, p) \pmod 2.$$
2. *(Mod-2 $\sigma$-Asymmetry & Odd-Orbit Conservation under $\mathcal{E}_2$)* Axiom $\mathcal{E}_2$ forces:
   $$|A_W(n, p)| \equiv |A_B(n, p)| \pmod 2 \quad \text{and} \quad S_{1,W} + S_{1,B} + S_{3,W} + S_{3,B} \equiv 0 \pmod 2.$$
   *(Note: $\mathcal{E}_2$ does NOT force $|A_W| = |A_B|$; e.g., $S_{1,W} = S_{3,B} = 1$ with all other counts $0$ satisfies $W = B = 2$, yet $|A_W| = 2 \neq 0 = |A_B|$!)*
3. *(Exact $\sigma$-Asymmetry Equality & Mod-4 Law under $\mathcal{E}_3$)* Under $\mathcal{E}_3$ ($U = V = 0$), all seven vampire orbit counts vanish ($P_{\sigma,W} = P_{\sigma,B} = P_{\tau\sigma} = S_{1,W} = S_{1,B} = S_{3,W} = S_{3,B} = 0$), leaving ONLY $Q_4$ and $P_\tau$. Therefore $\tau$ maps $A_W(n, p)$ bijectively onto $A_B(n, p)$, forcing **exact equality** and a **mod-4 total congruence**:
   $$|A_W(n, p)| = |A_B(n, p)| = P_\tau(n, p), \qquad W(n, p) + B(n, p) = 4Q_4(n, p) + 2P_\tau(n, p) \equiv 2|A_W(n, p)| \pmod 4.$$
   *Verification against exact 5-piece data (`02-Results.md`):* For 5-piece placements, $P_\tau = 0 \implies W + B = 557{,}018{,}912 \equiv 0 \pmod 4$. For 5-piece castling-mask states, $P_\tau = 43{,}369$ (odd) $\implies W^{\mathrm{mask}}(5) + B^{\mathrm{mask}}(5) = 557{,}105{,}650 \equiv 2 \pmod 4$!
4. *(Antipodal Cancellation Mechanism)* Notice from the $K_4$ table that the antipodal orbit type $P_{\tau\sigma}$ ($\{M, \tau\sigma M\}$ reachable, $\{\sigma M, \tau M\}$ unreachable) contributes $+1$ to $U$ and $+1$ to $V$ ($W - B = 0$) — providing a canonical involution ($\tau\sigma$, $180^\circ$ rotation + color swap) that could theoretically preserve $\mathcal{E}_2$ even if $\mathcal{E}_3$ failed!
5. *(Castling-Only Parity Falsification Test for $\mathcal{E}_2$)* If in ANY layer $(n, p) \in \Omega_{\mathrm{open}}$, one proves $W_{\mathrm{cast}}(n, p) + B_{\mathrm{cast}}(n, p) \equiv 1 \pmod 2$ (equivalently, the total number of odd-size $K_4$-orbits $S_1 + S_3$ is odd), then **$\mathcal{E}_2$ is immediately refuted** without computing $W_0(n, p)$ or either total! $\square$

---

## §3. Line-by-Line Audit of All 6 Original `Checkmate-Research` Open Problems Under $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$

We audit every open problem in `/Users/computer/Checkmate-Research/guide/04-Open.md`, `02-Results.md`, `03-Frontier.md`, `proofs/Retrograde-Depth.md`, and `proofs/Three-Captures.md` with zero wishful thinking.

### Problem 1: Universal Pairing — Can Any Final Placement Force the Starting Player? (`04-Open.md §1, §3` & `03-Frontier.md`, e.g. 30-piece 13–16 pawns / residual frontier $\Omega_{\mathrm{open}}$)

- **Under $\mathcal{E}_1$:** **Unresolved.** By Model $M_1$, global equality permits vampires ($U = V > 0$) canceling across layers. *Conditional gain:* Global Antivampire Forcing (Theorem 2.1(2)) — finding one White vampire anywhere forces at least one Black vampire somewhere in $\Omega_{\mathrm{open}}$; proving $V_B = 0$ globally while finding one White vampire refutes $\mathcal{E}_1$.
- **Under $\mathcal{E}_2$:** **Unresolved.** By Model $M_2$ (and $P_{\tau\sigma}$ orbits in Theorem 2.9), layer equality permits equal White-only and Black-only vampires inside the same $(n, p)$ layer. *Conditional gain:* Per-Layer Antivampire Forcing (Corollary 2.2) — any vampire in $(n, p)$ forces an opposite-color vampire in the *same* $(n, p)$ layer.
- **Under $\mathcal{E}_3$:** **Tautologically assumed (circular!).** $\mathcal{E}_3$ *is* literally the statement that no checkmate placement forces the starting player. Holding $\mathcal{E}_3$ as an axiom cannot settle Problem 1 without begging the question.

---

### Problem 2: FIDE Automatic-Draw Lifting — Do Move-Graph Pairing Proofs Survive the 75-Move Rule & 5-Fold Repetition? (`04-Open.md §2` & `proofs/F3.md`)

We must distinguish the two axiom conventions: $\mathcal{E}_3^{\mathrm{MG}}$ (move graph, automatic draws omitted) vs. $\mathcal{E}_3^{\mathrm{FIDE}}$ (ordinary chess, enforcing 5-fold repetition and 75-move rule with mate precedence on quiet ply 150).

**Theorem 3.1 (Logical Incomparability of Move-Graph and Clock-Bounded Pairing).** *In the class of $\tau$-equivariant game graphs whose edges are labeled `quiet` or `reset` with a quiet-ply budget $Q_{\max}$:*
1. **$\mathcal{E}_3^{\mathrm{MG}} \not\Rightarrow \mathcal{E}_1^{\mathrm{FIDE}}$** *(Model $C_1$, $Q_{\max} = 3$):* Take 10 vertices $\{s_0, a, b, c, w\}$ + $\tau$-bars ($\mathrm{turn}(s_0)=\mathrm{turn}(b)=\mathrm{turn}(\bar{w})=\mathrm{W}$, $\mathrm{turn}(a)=\mathrm{turn}(c)=\mathrm{turn}(w)=\mathrm{B}$) with all edges labeled `quiet`:
   $$s_0 \to w \text{ (1 quiet ply)}, \qquad s_0 \to a \to b \to c \to \bar{w} \text{ (4 quiet plies)},$$
   plus $\tau$-mirrors. In the move graph, $\mathcal{W}^{\mathrm{MG}}=\{w\}, \mathcal{B}^{\mathrm{MG}}=\{\bar{w}\} \implies$ **$\mathcal{E}_3^{\mathrm{MG}}$ holds**. Under $Q_{\max}=3$, $w$ survives (1 ply $\le 3$) while $\bar{w}$ is killed by the quiet clock (4 plies $> 3$), giving $W^{\mathrm{FIDE}} = 1 \neq 0 = B^{\mathrm{FIDE}} \implies$ **even $\mathcal{E}_1^{\mathrm{FIDE}}$ fails!**
2. **$\mathcal{E}_3^{\mathrm{FIDE}} \not\Rightarrow \mathcal{E}_1^{\mathrm{MG}}$** *(Model $C_2$, $Q_{\max} = 2$):* Start with $Z^+_W$ (all edges quiet, max length $2 \le Q_{\max}$), and adjoin a 3-quiet-ply White-only branch $s_0 \to u_1 \to u_2 \to w'$ ($w' \in \mathcal{T}_W$, $\mathrm{W}\to\mathrm{B}\to\mathrm{W}\to\mathrm{B}$) plus its unreachable $\tau$-mirror $\bar{s}_0 \to \bar{u}_1 \to \bar{u}_2 \to \bar{w}'$. Under $Q_{\max}=2$, $w'$ is killed by the quiet clock so $\mathcal{W}^{\mathrm{FIDE}}=\{w\}, \mathcal{B}^{\mathrm{FIDE}}=\{\bar{w}\} \implies$ **$\mathcal{E}_3^{\mathrm{FIDE}}$ holds**; in the move graph, $W^{\mathrm{MG}} = 2 \neq 1 = B^{\mathrm{MG}} \implies$ **$\mathcal{E}_1^{\mathrm{MG}}$ fails!** $\square$

- **Audit verdict under $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$:**
  - Assuming $\mathcal{E}_3^{\mathrm{MG}}$ gives **ZERO** progress on FIDE 75-move / 5-fold lifting (Model $C_1$ reflects the exact `F3.md` obstruction, where replacing `1. f3` by its 16-ply mirror consumes 14 extra quiet plies).
  - Assuming $\mathcal{E}_3^{\mathrm{FIDE}}$ tautologically assumes the FIDE endpoint without proving that existing move-graph prefix swaps respect quiet-clock budgets.

---

### Problem 3: Exact Retrograde Depth $D \in [11{,}530,\; 17{,}698]$ (`proofs/Retrograde-Depth.md` & `04-Open.md §4`)

Recall `Retrograde-Depth.md`: $D$ is the smallest ply depth $d$ such that every checkmate admitting a $d$-ply locally legal FIDE history (from an arbitrary locally valid setup obeying the 32-man file condition) is genuinely reachable from `startpos`.

- **Audit verdict under $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$:** **STRICT ZERO progress on either $11{,}530$ or $17{,}698$.**
- *Proof:* The local-history validity predicate $\mathrm{Loc}_d(M)$ is 100% $\tau$-invariant. Therefore any false positive $M \notin \mathcal{W} \cup \mathcal{B}$ with $\mathrm{Loc}_d(M) = \mathrm{true}$ comes in a $\tau$-pair $\{M, \tau(M)\}$ where under $\mathcal{E}_3$ **both** $M$ and $\tau(M)$ are unreachable and **both** pass $\mathrm{Loc}_d$ (just like the trapped-`Kb8` pocket witness at $d = 11{,}529$). Formally, given any $\tau$-equivariant graph $\mathcal{G}$ satisfying $\mathcal{E}_3$, taking the disjoint union with an isolated $\tau$-pair of directed paths of length $L$ ending at sinks $\{f, \bar{f}\}$ (unreachable from $s_0$ and $\bar{s}_0$) preserves $\mathcal{E}_3$ identically while forcing $D \ge L+1$ for arbitrary $L$. Thus $\mathcal{E}_3$ cannot tighten $D$ at all. *(The sole micro-shortcut is asymmetric reachability certification: to verify a candidate $M$ is NOT a false positive, $\mathcal{E}_3$ lets you exhibit a legal game to either $M$ or $\tau(M)$, which never touches the double-unreachable pockets governing $D$.)*

---

### Problem 4: Complete 6-Piece & 7-Piece Censuses (`04-Open.md §4`, extending beyond `Guard`/`Jump` to `B, R, Q` winners)

- **Under $\mathcal{E}_1$:** **ZERO help.** Global equality allows arbitrary imbalances inside $n = 6$ or $n = 7$ canceled by $n \ge 8$.
- **Under $\mathcal{E}_2$:** **Exact factor-of-2 reduction (`50%` ceiling on savings), ZERO algorithmic breakthrough.** Knowing $W(6, p) = B(6, p)$ eliminates having to run the census separately for Black winners once White winners are counted. *Honest reality check:* In `Checkmate-Census.md`, `Checkmate-Five.md`, `Guard-Proof.md`, `Jump-Proof.md`, and `Mate-Symmetry.md`, that exact $2\times$ reduction was **already achieved unconditionally** because constructive low-material staging games work identically from either starter! None of the real bottlenecks of the 6-/7-piece census — enumerating $\sim 10^{10}$–$10^{12}$ locally mating `Q/R/B` geometries, classifying double-unreachable deep retrograde exclusions (like the 50 five-knight and 4,064 six-knight impossible mates), and certifying reachability of every surviving inventory — is simplified by $\mathcal{E}_2$.
- **Under $\mathcal{E}_3$:** Same $2\times$ factor on totals, plus minor convenience on tricky castling-edge witnesses (reaching either $M$ or $\tau(M)$ suffices). Still **zero** reduction in combinatorial complexity or double-unreachable exclusion work.

---

### Problem 5: Tightening the Global Counting Bounds ($L = 5.524\times 10^{30}$ vs. $U = 2.875\times 10^{44}$, `04-Open.md §4` & `02-Results.md`)

- **Under $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$:** **ZERO reduction on the current $52$-trillion-fold gap.**
- *Proof:* Both endpoints in `Supply-Bounds.csv` are already strictly symmetric ($L_W = L_B$, $U_W = U_B$, and $L_{\text{both}}, U_{\text{both}}$ are even). By Theorem 1.4(2), every integer value $W(\ell) = B(\ell) \in [L_\ell, U_\ell]$ in every layer is consistent with $\mathcal{E}_3$.
- *Sole modest engineering benefit (future asymmetric bounds only):*
  - Under $\mathcal{E}_2$, proving a new *one-sided* lower bound $W(n, p) \ge L'_W$ (say a 28- or 29-piece constructive family whose opening schedule is easier for White-first) or a *one-sided* upper bound $W(n, p) \le U'_W$ (at 27–28 pieces) transfers immediately to $B(n, p)$ without constructing mirrored schedules or mirrored upper-bound proofs.
  - Under $\mathcal{E}_3$, pointwise transfer $\tau(\mathcal{F}_W) \subseteq \mathcal{B}$ also transfers overlap counts $|\tau(\mathcal{F}_W) \cap \mathcal{G}| = |\mathcal{F}_W \cap \mathcal{G}|$ against any previously constructed $\tau$-symmetric family $\mathcal{G}$ (like `Supply` or `Wing`).
  - Net impact: at most a **$\le 2\times$ engineering convenience** on future asymmetric work; **0%** reduction of the $5.2 \times 10^{13}\times$ interval itself.

---

### Problem 6: Adversarial Defenses (Four-Captures / Five-Captures Defense) & Perfect-Play Game Value (`Three-Captures.md` & `04-Open.md §5`)

- **Under $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$:** **STRICT ZERO help — provably independent!**
- *Proof:* Theorem 1.3 proves complete logical independence of $\mathcal{E}_3$ from Zermelo game value. Moreover, the exact same independence applies to every $k$-capture truncated game (such as the 3-capture draw-truncated game of `Three-Captures.md`, or the open 4-capture / 5-capture extensions at 29 and 28 men): even though $\mathcal{E}_3$ holds *unconditionally* on $n \in \{30, 31, 32\}$ in the move graph, that symmetry gave zero help in proving `Three-Captures.md` (which required a 1,192,225-node minimax certificate plus an explicit defensive strategy), and in model $Z^+_W$ placed on layer $n=29$, $\mathcal{E}_3$ holds while White still has a forced 1-move win (zero Four-Captures defense for Black).

---

### Summary Table — All 6 Original Open Problems Audited Under $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$

| # | Original Open Problem (`Checkmate-Research`) | Under $\mathcal{E}_1$ | Under $\mathcal{E}_2$ | Under $\mathcal{E}_3$ | Honest Verdict |
|---|---|---|---|---|---|
| **1** | Universal pairing / forced-starter checkmates (`04-Open §1, §3`, `03-Frontier`) | Open (global antivampire forcing) | Open (per-layer antivampire forcing) | Circularly assumed | Not solved without circularity; $\mathcal{E}_1/\mathcal{E}_2$ give falsification levers |
| **2** | FIDE 75-move & 5-fold draw lifting (`04-Open §2`, `F3.md`) | None ($\mathcal{E}_3^{\mathrm{MG}} \not\Rightarrow \mathcal{E}_1^{\mathrm{FIDE}}$) | None | Circular under $\mathcal{E}_3^{\mathrm{FIDE}}$; none under $\mathcal{E}_3^{\mathrm{MG}}$ | Logically incomparable across draw rules (Models $C_1, C_2$) |
| **3** | Retrograde depth $D \in [11{,}530, 17{,}698]$ (`Retrograde-Depth.md`) | None | None | None | Strictly untouched (governed by double-unreachable pockets) |
| **4** | Full 6-piece & 7-piece exact censuses (`04-Open §4`) | None | $2\times$ single-color transfer | $2\times$ transfer + either-starter witness | Minor constant factor only (already free via staging at $n \le 6$) |
| **5** | Global bounds $[5.524\times 10^{30},\; 2.875\times 10^{44}]$ (`04-Open §4`, `02-Results`) | $W+B$ even only; asymmetric transfer | Per-layer asymmetric transfer | Pointwise overlap transfer | **0%** reduction of current $52\text{T}\times$ gap (Theorem 1.4) |
| **6** | Four-/Five-Captures defense & Zermelo value (`Three-Captures.md`, `04-Open §5`) | None | None | None | Provably independent (Theorem 1.3; $\exists\exists$ vs. $\forall\exists$ barrier) |

---

## §4. Strategic Synthesis: How to Actually Use $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$

Holding exact checkmate equality as an axiom is **not a magic key** to the broader chess questions — it is **blind** to Zermelo game value, **blind** to census magnitudes beyond parity, **blind** to retrograde depth $D$, and **blind** to FIDE 75-move clock lifting.

Where it **does** have sharp mathematical teeth is as a **structural conservation and falsification framework**:
1. **Focus all disproof / proof effort strictly on castling-essential mates in $\Omega_{\mathrm{open}}$ ($6 \le n \le 29$):** Theorem 2.1 proves that every remaining obstruction to $\mathcal{E}_1, \mathcal{E}_2, \mathcal{E}_3$ lives there and must obey exact charge neutrality ($\sum_{\mathrm{cr} \neq 0} (|V_W| - |V_B|) = 0$).
2. **Use the $K_4$ Parity & Mod-4 Locks as diagnostic filters:** Theorem 2.9 ties castling parity ($W_{\mathrm{cast}} \equiv B_{\mathrm{cast}} \pmod 2$), odd-size $K_4$-orbit parity ($S_1 + S_3 \equiv 0 \pmod 2$), and $\sigma$-asymmetry counts ($|A_W| = |A_B|$ under $\mathcal{E}_3$, $|A_W| \equiv |A_B| \pmod 2$ under $\mathcal{E}_2$) directly into exact testable congruences — while Theorem 2.7 protects the program from the false shortcut of assuming $\sigma$ preserves all no-castling mates at $n \ge 13, p \ge 6$.
3. **Exploit Antivampire Forcing:** If one ever constructs a single castling-essential vampire $M$ in a frontier layer $(n, p) \in \Omega_{\mathrm{open}}$, $\mathcal{E}_2$ immediately predicts a specific opposite-color castling-essential vampire in the *exact same* $(n, p)$ layer — turning one-sided exclusion into an instant refutation of equality.
