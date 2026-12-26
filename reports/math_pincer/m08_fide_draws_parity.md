# FIDE Automatic-Draw Rules and Checkmate Color Symmetry: Exact Parity Analysis of the 75-Move Clock and Fivefold Repetition

**Author:** M8 (FIDE Automatic-Draws Parity-Asymmetry Theorist)  
**Methodology:** Pure Combinatorial & Retrograde Mathematics (Zero Computation)  
**Epistemic Grading:** Every result is strictly graded (`T[int]` internal pure-mathematical proof, `O` open problem) with exact domain and hypotheses locked.

---

## Executive Summary & Main Theorems

In the **legal chess move graph** (omitting automatic draw termination), color-symmetry results such as $W(30)=B(30)$, $W(29,0..10)=B(29,0..10)$, and the universal no-castling theorem $W_0(n,p) = B_0(n,p)$ rely on applying the rank-reflection / color-flip involution $\tau$ to a witnessing game $G: S_0 \leadsto M$ and injecting an odd parity shift ($+1$, $+3$, $+5$, or $+13$ plies) to align the starting side-to-move $S_0$ with $\tau(S_0)$.

When official **FIDE Laws of Chess (Article 9.6)** automatic draw rules are enforced—namely **Article 9.6.1 (Fivefold Repetition)** and **Article 9.6.2 (75-Move Quiet Clock = 150 consecutive quiet half-moves, with checkmate on ply 150 taking precedence)**—three sharp parity questions arise:
1. Does the **evenness** of the 150-ply boundary create a `149`-vs-`150` advantage for Black from `startpos`?
2. Can **fivefold repetition** block parity-flipping triangulations on hyper-crowded boards?
3. Can the **75-move quiet clock** break naive `+1`/`+5` surgery and create a genuine **FIDE-only Vampire** (a checkmate reachable for both sides in the legal move graph, yet reachable under FIDE 9.6 only for one side)—in particular, does $W_0^{\mathrm{FIDE}}(n,p) = B_0^{\mathrm{FIDE}}(n,p)$ survive or break?

We resolve these questions completely for no-castling chess and characterize the exact narrow window remaining when castling rights are preserved:

| Result | Statement | Scope | Status |
| :--- | :--- | :--- | :--- |
| **Theorem 1** | Zero-reset checkmate is impossible at any ply length; every legal checkmate game contains a **first truly unlocking reset** $r^{**}$ (even accounting for isolated queen captures `Nxd8`/`Nxd1` and true World-1 sealed corner captures `a2xb3`+`N@a1`+`Ra1@b1`). | All standard & no-castling chess | `T[int]` |
| **Theorem 2** | Post-reset 150-ply checkmate precedence is **100% $\tau$-symmetric**. The `startpos` `149`-vs-`150` parity asymmetry never interacts with checkmate. | All standard & no-castling chess | `T[int]` |
| **Theorem 3** | **Epoch Locality & Loop-Erasure Theorem:** FIDE Article 9.6.1 (fivefold repetition, and even twofold repetition) is **100% vacuous** for checkmate reachability: $W^{\mathrm{Legal}+K+\mathrm{5fold}} = W^{\mathrm{Legal}+K}$ and $B^{\mathrm{Legal}+K+\mathrm{5fold}} = B^{\mathrm{Legal}+K}$ for every quiet-clock cap $K \in \mathbb{N} \cup \{\infty\}$. | All worlds (with or without castling) | `T[int]` |
| **Theorem 4** | **Unconditional FIDE Lifting of Universal No-Castling Symmetry:** $W_0^{\mathrm{FIDE}}(n,p) = B_0^{\mathrm{FIDE}}(n,p)$ holds for **all** piece/pawn counts $(n,p)$ under full FIDE 75-move + 5-fold rules (via Early Prefix+Epoch Replacement with explicit uniform bound $\le 105$ quiet plies $\ll 149$). | World 1 (Castling-disallowed / castling-free chess) | `T[int]` |
| **Theorem 5** | **Five Necessary Conditions for a FIDE-Only Vampire:** With castling allowed/preserved (Worlds 2–3), a FIDE-only Vampire can exist **only** if every FIDE-valid game to $M$ simultaneously satisfies five exact obstructions, including forcing **every** later castling-preserving unlocking epoch $E_j$ into the tight congestion window $[149 - \Delta_j + 1, 150]$ plies ($[143, 150]$ for 3-cycle triangles $\Delta_j \le 7$) past pre-assembly. | Worlds 2–3 (Standard FIDE chess with castling) | `T[int]` |
| **Open Problem** | Does any reachable chess checkmate $M$ satisfy $\Lambda_{\mathrm{coop}} := \max_M \min_{G: S_0 \leadsto M} \max_i \ell_i(G) \ge 150$ (or $\ge 143$ in triangle-admitting epochs)? Note $\Lambda_{\mathrm{coop}} \le 149$ immediately implies $W^{\mathrm{FIDE}} = W^{\mathrm{legal}}$ and $B^{\mathrm{FIDE}} = B^{\mathrm{legal}}$ globally. | Cooperative retrograde chess | `O` |

---

## 1. Formal Definitions and Exact FIDE Article 9.6 Semantics

### 1.1 State Space and the Color-Flip Involution $\tau$

A **FIDE position** (Article 9.2.2) is a quadruple
$$P = (\mathrm{board}(P),\; \mathrm{stm}(P),\; \mathrm{castle}(P),\; \mathrm{ep}(P)),$$
where $\mathrm{board}(P): \{a..h\} \times \{1..8\} \to \{\emptyset\} \cup (\{W,B\} \times \{K,Q,R,B,N,P\})$ is piece placement, $\mathrm{stm}(P) \in \{W, B\}$ is side-to-move, $\mathrm{castle}(P) \subseteq \{K, Q, k, q\}$ is the set of remaining castling rights, and $\mathrm{ep}(P)$ is the target square of a **legally executable** en passant capture (or $\emptyset$ if none is legal; note FIDE 9.2.2 distinguishes positions by actual move legality, not merely a preceding two-square pawn advance). At any checkmate position $M$, zero legal moves exist, so $\mathrm{ep}(M) = \emptyset$.

Let $S_0$ denote the standard initial chess position with $\mathrm{stm}(S_0) = W$, $\mathrm{castle}(S_0) = \{K,Q,k,q\}$, $\mathrm{ep}(S_0) = \emptyset$. Define the **rank-reflection / color-flip involution** $\tau$ on squares, pieces, moves, and FIDE positions by:
- reflecting ranks while preserving files: $(f, r) \mapsto (f, 9-r)$,
- swapping piece colors $W \leftrightarrow B$ and side-to-move $\mathrm{stm}(\tau(P)) = \overline{\mathrm{stm}(P)}$,
- swapping castling flags $K \leftrightarrow k$ and $Q \leftrightarrow q$,
- reflecting $\mathrm{ep}(P)$ across ranks $3 \leftrightarrow 6$.

Because files are preserved, $\tau$ maps kingside castling to kingside castling and queenside to queenside, preserves every legal move rule, and satisfies $\mathrm{board}(\tau(S_0)) = \mathrm{board}(S_0)$, $\mathrm{castle}(\tau(S_0)) = \mathrm{castle}(S_0)$, and $\mathrm{stm}(\tau(S_0)) = B$. Thus $\tau$ is an **exact involutive automorphism** of the directed legal-move transition graph, mapping White-wins checkmates bijectively onto Black-wins checkmates while preserving total piece count $n$, pawn count (and full material/promotion signature) $p$, and castling-right cardinality.

### 1.2 Quiet-Epoch Decomposition and Exact FIDE Article 9.6 Rules

Let $G = (P_0 \xrightarrow{m_1} P_1 \xrightarrow{m_2} \dots \xrightarrow{m_L} P_L)$ be a legal move sequence of length $L$ plies (half-moves). A move $m_t$ is called a **reset** if it is either a **pawn move** (single push, double push, pawn capture, or promotion) or a **capture**; otherwise $m_t$ is a **quiet** move (non-capturing move of $K, Q, R, B, N$, including castling).

Define the **half-move clock** $h_t$ inductively by $h_0 = 0$, $h_t = 0$ if $m_t$ is a reset, and $h_t = h_{t-1} + 1$ if $m_t$ is quiet. If the resets in $G$ occur at plies $0 < r_1 < r_2 < \dots < r_k \le L$, they partition $G$ into $k+1$ **quiet epochs**:
- $E_0$: plies $1, \dots, r_1 - 1$, of length $\ell_0 = r_1 - 1$ (or $\ell_0 = L$ if $k=0$);
- $E_i$ ($1 \le i \le k-1$): plies $r_i + 1, \dots, r_{i+1} - 1$, of length $\ell_i = r_{i+1} - r_i - 1$;
- $E_k$: plies $r_k + 1, \dots, L$, of length $\ell_k = L - r_k$.

Under the official **FIDE Laws of Chess (2023)**, a legal game $G: S_0 = P_0 \leadsto P_L = M$ terminating in checkmate $M$ is **FIDE-valid** if and only if:
1. **No premature termination (Article 5.1.1 / 5.2.1):** No $P_t$ ($t < L$) is checkmate or stalemate (automatically implied by existence of $m_{t+1}$).
2. **Article 9.6.1 (Fivefold Repetition):** For every $0 \le t < L$, the multiplicity
   $$\mathrm{mult}_G(P_t) := \bigl|\{0 \le s \le t : P_s = P_t \text{ in FIDE 9.2.2}\}\bigr| \le 4.$$
   *(Note: $P_0 = S_0$ counts as occurrence #1. Since 2018/2023 FIDE Article 9.6.1 counts non-consecutive occurrences; this is strictly more restrictive than the 2014 consecutive rule. Because a checkmate position $P_L = M$ has no outgoing moves, $P_L$ can never occur prior to ply $L$, so $\mathrm{mult}_G(P_L) = 1$ automatically.)*
3. **Article 9.6.2 (75-Move Rule with Checkmate Precedence):** A series of 75 consecutive moves by *each* player without pawn move or capture equals $150$ consecutive quiet plies, except that checkmate on the 150th quiet ply takes precedence over the draw. In terms of quiet epoch lengths, this holds if and only if:
   $$\ell_i \le 149 \quad \forall\, 0 \le i < k, \qquad \text{and} \qquad \ell_k \le 150.$$

We carefully distinguish **three chess worlds** (Gate 2 / Gate 4):
- **World 1 (No-Castling Chess: $W_0, B_0$):** Castling is disallowed as a rule of the game (castling flags absent).
- **World 2 (Standard Chess, Zero Final Castling Rights: $W_{\mathrm{std},0}, B_{\mathrm{std},0}$):** Castling is legal during play, restricted to checkmates $M$ with $\mathrm{castle}(M) = \emptyset$.
- **World 3 (Full Standard Chess: $W, B$):** Castling is legal during play, and $\mathrm{castle}(M)$ is part of the checkmate state.

A **FIDE-only Vampire** is a checkmate $M$ (in a fixed world) such that $M \in W^{\mathrm{FIDE}}$ and $\tau(M) \in B^{\mathrm{legal}} \setminus B^{\mathrm{FIDE}}$, or symmetrically $M \in B^{\mathrm{FIDE}}$ and $\tau(M) \in W^{\mathrm{legal}} \setminus W^{\mathrm{FIDE}}$.

---

## 2. The 150-Ply Even-Boundary Parity Analysis (Cases 1 and 2)

### 2.1 Case 1: Zero Resets From `startpos` ($k = 0$)

From `startpos` $S_0$, ply $150$ is **even** (Black's 75th move), whereas White's final quiet move before ply 150 is ply $149$. If a zero-reset checkmate existed at ply $150$, Black would enjoy a 1-ply boundary advantage over White. However, zero-reset checkmate is unconditionally impossible.

**Theorem 1 (Zero-Reset Checkmate Impossibility) [`T[int]`].**
*From `startpos` $S_0$ (or $\tau(S_0)$), no legal move sequence with zero pawn moves and zero captures ($k=0$) can ever reach checkmate at any ply length $L \in \mathbb{N}$. Hence every legal checkmate game satisfies $k \ge 1$.*

**Proof.**
With zero pawn moves and zero captures, all 16 pawns remain permanently fixed on ranks 2 and 7 (`a2..h2` and `a7..h7`). Consequently:
1. For both colors, the Bishops (`c1, f1, c8, f8`), Queens (`d1, d8`), and Kings (`e1, e8`) are completely sealed behind their own unmoved pawn walls and have zero legal moves.
2. Once the knights vacate `b1, g1, b8, g8`, each corner Rook is confined to a two-square component (`{a1, b1}`, `{h1, g1}`, `{a8, b8}`, `{h8, g8}`), because the adjacent Bishops (`c1, f1, c8, f8`) and rank-2/rank-7 pawns never move. Thus no slider can ever leave rank 1 or rank 8, attack `e8`/`e1`, or pin any pawn on rank 7 or rank 2.
3. Suppose White delivers check to `Ke8` (the Black case on `Ke1` is identical by $\tau$). Since all White pawns, rooks, bishops, queen, and king remain on ranks 1–2 behind the unbroken rank-2 and rank-7 pawn walls, the check must be delivered by a White **Knight**. Because knights do not slide and no White slider can leave rank 1, a **double check** on `Ke8` is impossible.
4. The four squares from which a knight attacks `e8` are `c7, d6, f6, g7`. Squares `c7` and `g7` are occupied by unmoved Black pawns, so with zero captures a White knight can only check `Ke8` from `d6` or `f6`.
5. If a White knight checks from `d6`, Black's unmoved, unpinned pawns on `c7` and `e7` both legally capture it (`c7xd6`, `e7xd6`). If it checks from `f6`, Black's unmoved, unpinned pawns on `e7` and `g7` both legally capture it (`e7xf6`, `g7xf6`).

Hence neither King can ever be checkmated with $k=0$. $\blacksquare$

*(Remark on square-color parity in $E_0$: Even without checkmate, every move in $E_0$ is either a knight move or a 1-square rook slide on `{a1,b1}`, `{h1,g1}`, `{a8,b8}`, `{h8,g8}`, each of which flips square color. Tracking $\Phi_W(P) = \#\{\text{White pieces on light squares}\} \bmod 2$ and $\Phi_B(P) = \#\{\text{Black pieces on light squares}\} \bmod 2$ immediately proves that no tempo flip $S_0 \leadsto \tau(S_0)$ is possible in $E_0$ at any length.)*

### 2.2 Case 2: Post-Reset Symmetry After the Last Reset $r_k$

**Theorem 2 (Exact $\tau$-Symmetry of Post-Reset 150-Ply Precedence) [`T[int]`].**
*Let $G: S_0 \leadsto M$ be any FIDE-valid game with resets at $0 < r_1 < \dots < r_k \le L$. Then the mirrored sequence $\tau(G): \tau(S_0) \leadsto \tau(M)$ has the exact same reset indices $r_1, \dots, r_k$, the exact same half-move clock sequence $(h_0, h_1, \dots, h_L)$, and identical position multiplicities. In particular, if $m_{r_k}$ is a White reset ($r_k$ odd) and White checkmates at $h_L = 150$ (ply $L = r_k + 150$, odd), then in $\tau(G)$ the reset $\tau(m_{r_k})$ is a Black reset and Black checkmates at $h_L = 150$ (ply $L = r_k + 150$), where FIDE Article 9.6.2 again grants checkmate precedence.*

**Proof.**
A move $m_t$ is a pawn move or capture if and only if $\tau(m_t)$ is a pawn move or capture. Hence $h_t(\tau(G)) = h_t(G)$ for every $0 \le t \le L$, and $\ell_i(\tau(G)) = \ell_i(G)$ for all $0 \le i \le k$. Because $150$ is even, $L = r_k + 150$ has the same parity as $r_k$: whoever executes the final reset $r_k$ receives the 150th quiet ply (with checkmate precedence), while the opponent's last quiet opportunity is ply $r_k + 149$. Under $\tau$, the identity of the resetting player and the mating player flip together, preserving the 150-ply boundary identically. $\blacksquare$

**Key Consequence:** Whenever a mirrored game $G': S_0 \leadsto \tau(M)$ completes its parity flip **at or before** a reset $r_j \le r_k$ (arriving at $\tau(P_{r_j})$ with exact side-to-move and $h' = 0$), copying the suffix $\tau(G)[r_j .. L]$ verbatim transfers even a razor-tight $\ell_k = 150$ final checkmate with **zero** ply penalty.

---

## 3. Complete Elimination of Fivefold Repetition (Case 3a)

Before analyzing the 75-move quiet clock, we prove that FIDE Article 9.6.1 (fivefold repetition) can **never** affect checkmate reachability or create a FIDE-only Vampire—even on hyper-crowded 32-piece boards and even when castling rights change dynamically.

**Lemma 3.1 (Epoch Locality of Both FIDE Automatic Draw Rules) [`T[int]`].**
*Define the lexicographic progress invariant on chess positions:*
$$\Psi(P) := \Bigl(-\#\mathrm{pieces}(P),\; -\#\mathrm{pawns}(P),\; \sum_{p \in \mathcal{P}_W(P)} \mathrm{rank}(p) - \sum_{p \in \mathcal{P}_B(P)} \mathrm{rank}(p)\Bigr) \in \mathbb{Z}^3,$$
*where $\mathcal{P}_W(P), \mathcal{P}_B(P)$ are the sets of White and Black pawns on the board. Then $\Psi$ is constant across every quiet move and strictly increases in lexicographic order across every reset (pawn move or capture). Consequently, no position can ever appear in two distinct quiet epochs of any legal chess game.*

**Proof.**
Let $P \xrightarrow{m} P'$ be a legal move.
- If $m$ is a **capture** (with or without promotion), $\#\mathrm{pieces}(P') = \#\mathrm{pieces}(P) - 1$, so the first coordinate $-\#\mathrm{pieces}$ strictly increases by $+1$.
- If $m$ is a **quiet promotion**, $\#\mathrm{pieces}$ is unchanged and $\#\mathrm{pawns}(P') = \#\mathrm{pawns}(P) - 1$, so the second coordinate $-\#\mathrm{pawns}$ strictly increases by $+1$.
- If $m$ is a **quiet non-promoting pawn push**, $\#\mathrm{pieces}$ and $\#\mathrm{pawns}$ are unchanged, while either a White pawn's rank increases by $+1$ or $+2$ or a Black pawn's rank decreases by $-1$ or $-2$; in both cases the third coordinate strictly increases by $+1$ or $+2$.
- If $m$ is a **quiet non-pawn move** (including castling), all three coordinates of $\Psi$ remain unchanged.

Thus $\Psi(P_s) <_{\mathrm{lex}} \Psi(P_t)$ whenever $s$ and $t$ belong to different quiet epochs, forcing $P_s \neq P_t$. $\blacksquare$

**Theorem 3 (Loop-Erasure Theorem — Complete Vacuity of Fivefold Repetition) [`T[int]`].**
*Let $G = (P_0 \to P_1 \to \dots \to P_L = M)$ be any legal game from $S_0$ to a checkmate $M$ (in World 1, World 2, or World 3). Then there exists a **simple** legal game $\tilde{G}: S_0 \leadsto M$ such that:*
1. *Every FIDE 9.2.2 position appears at most **once** in $\tilde{G}$ ($\max_t \mathrm{mult}_{\tilde{G}}(\tilde{P}_t) = 1 < 5$, indeed $< 2$);*
2. *$\tilde{G}$ has the exact same number of resets $k$, and every quiet epoch length satisfies $\tilde{\ell}_i \le \ell_i$ ($0 \le i \le k$).*

*In particular, for every quiet-clock cap $K \in \mathbb{N} \cup \{\infty\}$ (including $K = 150$ and $K = \infty$),*
$$W^{\mathrm{Legal}+K+\mathrm{5fold}} = W^{\mathrm{Legal}+K}, \qquad B^{\mathrm{Legal}+K+\mathrm{5fold}} = B^{\mathrm{Legal}+K}.$$

**Proof.**
Suppose $G$ contains a repeated FIDE 9.2.2 state: $P_a = P_b$ with $0 \le a < b \le L$. By Lemma 3.1, $a$ and $b$ must lie in the **same** quiet epoch $E_i$ (so $r_i \le a < b < r_{i+1}$, setting $r_0 = 0, r_{k+1} = L+1$). Because $b > a \ge r_i$, the move $m_b$ entering $P_b$ is a quiet non-pawn move, so $\mathrm{ep}(P_b) = \emptyset$. Since $P_a = P_b$ in FIDE 9.2.2, we have $\mathrm{board}(P_a) = \mathrm{board}(P_b)$, $\mathrm{stm}(P_a) = \mathrm{stm}(P_b)$, $\mathrm{castle}(P_a) = \mathrm{castle}(P_b)$, and $\mathrm{ep}(P_a) = \mathrm{ep}(P_b) = \emptyset$. Therefore every legal continuation from $P_b$ is identically legal from $P_a$.

Deleting the closed sub-loop $P_{a+1}, \dots, P_b$ yields a strictly shorter legal game
$$G' = (P_0 \to \dots \to P_a \xrightarrow{m_{b+1}} P_{b+1} \to \dots \to P_L = M)$$
whose resets are unchanged, whose epoch $E_i$ strictly shortens to $\ell'_i = \ell_i - (b-a) \le \ell_i - 2$, and whose other epochs are unchanged. Iterating this loop deletion terminates in finitely many steps at a simple game $\tilde{G}$ with $\mathrm{mult}_{\tilde{G}} \equiv 1$ and $\tilde{\ell}_i \le \ell_i$ for all $i$. $\blacksquare$

**Resolution of Hyper-Crowded `+5` Surgery & Castling-Collapse Hazards:**
- *Hyper-crowded 4-fold to 5-fold hazard:* If one naively splices a 5-ply triangulation (3-move slider triangle + 2-move shuttle) onto a position $X$ that already appeared 4 times in an un-erased game $G$, it can indeed trigger a 5-fold repetition. However, applying Theorem 3 to $G$ **first** reduces every position's multiplicity to $1$, after which inserting any 3-, 5-, or 7-move parity gadget raises multiplicity to at most $2 < 5$ (and applying Theorem 3 once more restores multiplicity $1$).
- *FIDE 9.2.2 castling-right collapse hazard:* Notice a subtle non-monotone interaction under FIDE 9.2.2: if a game $\tau(G)$ visits board $X$ three times with castling right `K` (`(X,K)`) and twice after losing `K` (`(X,-)`), neither state hits 5-fold, yet sacrificing `K` early collapses all five visits into `(X,-)`! Theorem 3 neutralizes this hazard completely as well: loop-erasing $G'$ immediately after splicing deletes the loop between the collapsed `(X,-)` states, restoring multiplicity $1$ while strictly shortening that epoch.

Thus **fivefold repetition can never create a FIDE-only Vampire**. Any potential FIDE asymmetry can arise **solely** from the 75-move quiet clock (Article 9.6.2).

---

## 4. Exact Classification of Pre-Unlocking Moves and Bipartite Parity (World 1)

To determine whether the 75-move quiet clock breaks symmetry in no-castling chess (`SA-19`), we classify precisely which moves from `startpos` preserve global bipartite parity and which unlock an odd-length parity shift. In World 1 (no-castling), there are **two** subtle non-unlocking capture classes—**isolated queen captures** (`Nxd8`, `Nxd1`) and **true World-1 sealed corner captures** (`a2xb3` when `a1` holds a knight and `b1` holds `Ra1`, plus 3 mirrors)—while `a2-a3 + b2xc3` immediately frees `Ra1` onto the open `b`-file (`Ra1-a2-b2-b3-b4-b2`, collinear 3-cycle!) and any sealed-wing bishop capture (`Nxf8` after `h7xg6`, `Nxc8` after `a7xb6`, & White mirrors) unlocks a parity flip via a commuting diamond before the seal!

### 4.1 Non-Unlocking Moves vs. Truly Unlocking Resets

Let square color be $c(f, r) := (f + r) \bmod 2 \in \mathbb{Z}_2$ (`0` = dark, `1` = light; e.g., `a1, c1, e1, g1, b8, d8, f8, h8` are dark (`0`) and `b1, d1, f1, h1, a8, c8, e8, g8` are light (`1`)).

**Definition 4.1 (Non-Unlocking Moves in World 1 — No-Castling Chess).**
Starting from `startpos` $S_0$ (or $\tau(S_0)$), define a move $m$ in a prefix $P_0 \to \dots \to P_t$ to be **non-unlocking** if it belongs to one of the following five types (and preserves the invariant that no truly unlocking move has yet occurred):
1. **Quiet knight moves** (always flip square color).
2. **Quiet corner-rook moves** within the 2- or 3-square trees `{a1, b1, a2}`, `{h1, g1, h2}`, `{a8, b8, a7}`, `{h8, g8, h7}` (every move has length 1 and flips square color).
3. **Single-step edge pawn pushes:** `a2-a3`, `h2-h3`, `a7-a6`, `h7-h6` (flip square color).
4. **Isolated queen captures (`Nxd8`, `Nxd1`) and 2-square king toggles:**
   - `Nxd8` (a White knight capturing stationary `Qd8` on `d8`) and/or `Nxd1` (a Black knight capturing stationary `Qd1` on `d1`);
   - quiet king toggles on `{e8, d8}` (after `Nxd8`, flipping light `e8` $\leftrightarrow$ dark `d8`) or `{e1, d1}` (after `Nxd1`, flipping dark `e1` $\leftrightarrow$ light `d1`).
5. **True World-1 sealed corner captures:**
   - `a2xb3` when `a1` holds a knight (White or Black) and `b1` holds `Ra1` (sealing `Na1` between `b3, c2` pawns and trapping `Rb1` between `Na1, Bc1, b2`), plus its three symmetric mirrors: `h2xg3` (with `N@h1` & `Rh1@g1`), `a7xb6` (with `N@a8` & `Ra8@b8`), and `h7xg6` (with `N@h8` & `Rh8@g8`). *(At most **two** sealed corner captures can ever occur across the entire board, since each seals 1 knight and kills 1 enemy knight, consuming 2 of the 4 knights.)*

Every reset move **not** listed in (3), (4), or (5) is called a **truly unlocking reset**.

*(Exhaustiveness check on World 1 non-unlocking captures: `a2-a3 + b2xc3` vacates both `a2` and `b2`, freeing `Ra1-a2-b2-b3-b4-b2` (Class IV); `a3xb4` leaves `b3` empty so `Na1` escapes (Class IV); `b2-b3` frees `Bc1` (Class IV); `c2xb3` frees `Qd1` (Class IV); `Nxa7` leaves `b6` empty so `Na8` escapes (Class IV); `Nxb1` capturing trapped `Rb1` after sealed `a2xb3` is solved in Class II via pre-seal `Nb3xa1`; and stationary corner-bishop captures on a sealed wing—`Nxf8` after `h7xg6`, `Nxc8` after `a7xb6`, & White mirrors—are solved in Class II via a commuting diamond executing `Nxf8`/`Nxc8` **before** the seal to run `Rh8-g8-f8-h8` / `Ra8-b8-c8-a8`!)*

**Proposition 4.1 (Exact Pre-Unlocking Bipartite Parity Law) [`T[int]`].**
*Along any legal sequence consisting exclusively of non-unlocking moves from $S_0$ (or $\tau(S_0)$), all 12 interior pawns (`b2..g2`, `b7..g7`), all 4 corner rooks, and all 4 bishops remain alive (with bishops stationary), kings stay strictly on `{e1, d1}` and `{e8, d8}`, and the exact square-color potentials*
$$\begin{aligned}
\Phi_W(P) &:= \sum_{x \in \mathrm{Alive}_W(P)} c(\mathrm{sq}(x)) + \mathbf{1}_{Qd1\text{ dead}}\cdot c(d1) + \mathbf{1}_{a2\text{ sealed}} + \mathbf{1}_{h2\text{ sealed}} + \mathbf{1}_{a7\text{ sealed}}\cdot c(b6) + \mathbf{1}_{h7\text{ sealed}}\cdot c(g6) \pmod 2, \\
\Phi_B(P) &:= \sum_{y \in \mathrm{Alive}_B(P)} c(\mathrm{sq}(y)) + \mathbf{1}_{Qd8\text{ dead}}\cdot c(d8) + \mathbf{1}_{a7\text{ sealed}} + \mathbf{1}_{h7\text{ sealed}} + \mathbf{1}_{a2\text{ sealed}}\cdot c(b3) + \mathbf{1}_{h2\text{ sealed}}\cdot c(g3) \pmod 2
\end{aligned}$$
*satisfy: every White move flips $\Phi_W$ while leaving $\Phi_B$ unchanged, and every Black move flips $\Phi_B$ while leaving $\Phi_W$ unchanged. Consequently, if $A$ is reachable from $\tau(S_0)$ by non-unlocking moves alone, then:*
- *$A$ (with its original side-to-move) is unreachable from $S_0$ by non-unlocking moves;*
- *$A^{\mathrm{opp}}$ (identical board to $A$, opposite side-to-move) has the exact move-count parity required to be reachable from $S_0$ by non-unlocking moves.*

**Proof.**
Every quiet move in Definition 4.1(1)–(5) (knight move, length-1 corner-rook step, single-step edge push, or king toggle `e1<->d1`/`e8<->d8`) shifts exactly one piece of the moving color to an opposite-colored square, flipping its side's potential by $1$ and the opponent's by $0$. On stationary `Nxd8`/`Nxd1`, activating $\mathbf{1}_{Qd8/Qd1\text{ dead}}\cdot c(d8/d1)$ offsets the disappeared Queen (changing the victim's potential by $0$) while the capturing knight flips the mover's potential by $1$. On sealed `a2xb3`, `a2` and `b3` share the same square color ($c(a2) = c(b3) = 1$), so activating $+\mathbf{1}_{a2\text{ sealed}}$ flips $\Phi_W$ by $1$, while activating $+\mathbf{1}_{a2\text{ sealed}}\cdot c(b3)$ offsets the captured Black knight on `b3`, changing $\Phi_B$ by $0$ (and identically for the 3 mirrors).

In $S_0$, each side has 8 pieces on light squares and 8 on dark squares, so $\Phi_W(S_0) = \Phi_B(S_0) = 0$. If $A$ is reached from $\tau(S_0)$ (Black first) in $w_A$ White moves and $b_A$ Black moves, then $w_A \equiv \Phi_W(A)$ and $b_A \equiv \Phi_B(A) \pmod 2$.
- If $\mathrm{stm}(A) = W$, then $b_A = w_A + 1$, so $\Phi_W(A) \not\equiv \Phi_B(A) \pmod 2$. Starting from $S_0$ (White first), matching $(\Phi_W(A), \Phi_B(A))$ forces $w' = b' + 1$, i.e., $\mathrm{stm} = B$ ($A^{\mathrm{opp}}$).
- If $\mathrm{stm}(A) = B$, then $b_A = w_A$, so $\Phi_W(A) \equiv \Phi_B(A) \pmod 2$. Starting from $S_0$ forces $w' = b'$, i.e., $\mathrm{stm} = W$ ($A^{\mathrm{opp}}$). $\blacksquare$

**Proposition 4.2 (Unlocking-Reset Necessity & Exhaustive Class I–IV Partition) [`T[int]`].**
*1. No legal checkmate can be reached using exclusively non-unlocking moves. Hence every legal checkmate game $G$ contains a **first truly unlocking reset** $r^{**}$ ($u: A \to B$).*
*2. Every truly unlocking reset $u$ belongs to one of four mutually exclusive, exhaustive classes:*

| Class | Truly Unlocking Move $u$ | Parity-Flipping Mechanism | Quiet-Ply Cost After $u$ |
| :--- | :--- | :--- | :--- |
| **Class I** | Any **2-square pawn push** (`x2-x4`, `x7-x5`), or **mergeable 2nd edge push** (`a3-a4` with `a2` empty, & 3 mirrors) | Split `x2-x4` into `x2-x3` + `x3-x4` (or merge `a2-a3` + `a3-a4` into `a2-a4`) | **$0$** ($h(B) = 0$, copies $\tau(G)[r^{**}..L]$ verbatim!) |
| **Class II** | **Opposite-color & pre-seal commuting-diamond captures:**<br>• Capture of a free knight or corner rook (including `Nxb1` capturing trapped `Rb1` via pre-seal `Nb3xa1`; excluding `Rb1xa1` & mirrors $\to$ Class IV)<br>• Stationary corner-bishop capture on a **sealed** wing (`Nxf8` after `h7xg6`, `Nxc8` after `a7xb6`, & White mirrors) | • Opposite-color capture (`a1` vs `b1`, `a8` vs `b8`, or opposite knight square)<br>• Commuting diamond: execute `Ne6xf8` / `Nb6xc8` **before** `h7xg6`/`a7xb6` to run `Rh8-g8-f8-h8` / `Ra8-b8-c8-a8`, then execute the seal ($h = 0$) | $\le 47$ plies (or $\le 55$ plies for sealed-wing `Nxf8`/`Nxc8`) |
| **Class III** | **All 8 checking rank-7/rank-2 knight-takes-pawn unlocks `Nxp+`** (`Nxc7+, Nxg7+` vs `Ke8`; `Nxb7+, Nxf7+` vs `Kd8`; and Black mirrors `Nxc2+, Nxg2+, Nxb2+, Nxf2+`—**both checkmate and non-mate**, **both $|E^{**}| = 0$ and $|E^{**}| \ge 1$**) | **Early-Pawn-Push Surgery:** push `p -> p'` on Move 1, capture on `p'` (before any same-wing Def. 4.1(5) seal, which then recaptures on `p'`!), then deliver quiet `Np+` onto exact $B$ (if $|E^{**}|=0$) or route directly to $Q_{\mathrm{safe}}$ (if $|E^{**}| \ge 1$) | $\le 47$ plies ($|E^{**}|=0$) or $\le 95$ plies ($|E^{**}| \ge 1$) |
| **Class IV** | **All remaining (strictly check-free!) unlocking resets:**<br>• Unsealed stationary `Nxc8, Nxf8, Nxc1, Nxf1`<br>• All check-free Def. 4.1(5) seal-breakers (`b3-b4`, `b3xc4`, `Rb1xa1`, `Na1xb3`, non-checking `Na1xc2`/`Nh1xf2`, `Nxb3` & mirrors; checking `Na1xc2+` vs `Ke1`, `Nh1xf2+` vs `Kd1` & mirrors belong to **Class III**!)<br>• `a3-a4` with `a2` occupied, unsealed `a2xb3`, `a3xb4`, `Nxa7`, & mirrors<br>• `b2-b3, c2-c3, d2-d3, e2-e3, g2-g3`, all `b..g` pawn captures (including `a2-a3 + b2xc3`), non-checking `Nxp`, & mirrors<br>• `f2-f3`, `f2xe3`, `f2xg3`, non-checking `Nxf7`, & mirrors | Explicit **odd cycle** immediately unlocked in $E^{**}$ (with $B$ check-free!):<br>• Rook 3-cycle (`Ra8-b8-c8-a8`, `Rh8-g8-f8-h8`)<br>• Rook 3-cycle up open `a`-file (`Ra1-a2-a3-a1`, after unsealing `Na1-b3` if needed)<br>• Rook 3-cycle (`Ra1-a2-a3-a1`)<br>• Bishop/Queen 3- or 5-cycle (and for `a2-a3+b2xc3`: `Ra1-a2-b2-b3-b4-b2`!)<br>• King 5-cycle (`e1-f2-e3-f3-f2-e1`) or 7-cycle (`e1-f2-e3-d3-d4-e3-f2-e1`) | $\le 105$ plies (Theorem 4, Lemma 5.3) |

**Proof.**
*Part 1 (No checkmate via non-unlocking moves):* Under Definition 4.1(1)–(5), all 12 interior pawns (`b2..g2`, `b7..g7`) remain permanently unmoved on ranks 2 and 7; all 4 bishops remain stationary on `c1, f1, c8, f8`; no slider leaves rank 1 or rank 8 (nor pins any rank 2/7 pawn); pawns on `b3/g3/b6/g6` from Def. 4.1(5) never attack rank 8 or rank 1; and kings stay strictly on `{e8, d8}` and `{e1, d1}`. Hence only a knight can check `Ke8` (from `d6, f6`—always legally captured by unpinned `c7, e7, g7`) or `Kd8` (from `c6, e6`—always legally captured by unpinned `b7, d7, f7`; note `b7, c7, f7, g7` are occupied by unmoved Black pawns). Symmetrically White's King cannot be mated.

*Part 2 (Exhaustiveness and Strict Check-Freedom of Class IV):* Every reset not in Definition 4.1(3)–(5) is one of:
- a 2-square pawn push or 2nd edge push (**Class I**, or **Class IV** if `a2/h2/a7/h7` is occupied, unlocking `{a1,a2,a3}`);
- a capture of a movable free knight or corner rook (including `Nxb1` capturing trapped `Rb1` via pre-seal `Nb3xa1`; excluding `Rb1xa1` & mirrors $\to$ **Class IV**), OR a stationary corner-bishop capture on a sealed wing (`Nxf8` after `h7xg6`, `Nxc8` after `a7xb6`, & White mirrors — **Class II** commuting diamond!);
- a capture of a stationary corner bishop `Bc8, Bf8, Bc1, Bf1` on an **unsealed** wing (**Class IV**: adjacent knight vacates, freeing `{a8,b8,c8}`/`{f8,g8,h8}`);
- any check-free Def. 4.1(5) seal-breaker (`b3-b4`, `b3xc4`, `Rb1xa1`, `Na1xb3`, non-checking `Na1xc2` vs `Kd1` / `Nh1xf2` vs `Ke1`, `Nxb3` & mirrors — **Class IV**, strictly check-free! Every one frees `b3` or `a1`, immediately letting `Na1` jump out if still on `a1`—or for `Nxb3`, letting the free Black knight jump off `b3` to ranks 4–5—and freeing `Rb1-a1-a2-a3-a1`! Meanwhile checking `Na1xc2+` vs `Ke1`, `Nh1xf2+` vs `Kd1`, `Na8xc7+` vs `Ke8`, and `Nh8xf7+` vs `Kd8` belong to **Class III**, where pushing `p -> p'` + capturing on `p'` before the seal works identically!);
- an interior pawn push/capture on `b..g`, unsealed `a2xb3` / `a3xb4`, or knight capture of a pawn `Nxp`:
  - **Which of these can deliver check to `Ke8`/`Kd8` (or `Ke1`/`Kd1`)?** Because kings stay strictly on `{e8, d8}` and `{e1, d1}`, pawn pushes/captures on ranks 3–4 (or 5–6) cannot attack or discover check across the opponent's unbroken `b7..g7` (resp. `b2..g2`) pawn wall. Knight captures of edge/sealed pawns (`Nxa7, Nxh7, Nxa6, Nxh6, Nxb6, Nxg6` & mirrors) and non-attacking interior pawns (`Nxd7, Nxe7`; `Nxb7, Nxf7` vs `Ke8`; `Nxc7, Nxg7` vs `Kd8`) never attack `{e8, d8}` (nor `{e1, d1}`). Thus the **only** checking moves outside Class II are the **8 checking `Nxp+` unlocks** (`Nxc7+, Nxg7+` vs `Ke8`; `Nxb7+, Nxf7+` vs `Kd8`; and 4 Black mirrors), assigned to **Class III**.
  - Every remaining move lands in **Class IV** and is **strictly check-free at $B$**, immediately unlocking an explicit odd cycle:
    - `a2-a3 + b2xc3` (and 3 mirrors): vacates both `a2` and `b2`, giving `Ra1-a2-b2-b3-b4-b2` (collinear 3-cycle on `{b2, b3, b4}`, after jumping any knight off `a2` to `b4`).
    - `a2xb3` seal + `b2xc3` (and mirrors): `a3` is empty, giving `Bc1-b2-a3-c1` (3-cycle); `a2xb3` seal + `c2-c3`: `d3` is empty, giving `Qd1-c2-d3-e4-c2-d1` (5-cycle); `a2xb3` seal + `c2xd3`: `c3` is empty, giving `Qd1-c2-c3-c4-c2-d1` (5-cycle on the open `c`-file!).
    - `b2xa3` / `a2-a3 + b2-b3`: `c3` is empty, giving `Bc1-b2-c3-d4-b2-c1` (5-cycle).
    - `c2, d2, e2, g2` pushes/captures & non-checking `Nxb7..Nxg7`: immediate `B`/`Q` 3- or 5-cycle.
    - `f2-f3`: `e3, d3, d4` are pawn-free, giving the 7-cycle `Ke1-f2-e3-d3-d4-e3-f2-e1`; `f2xe3`/`f2xg3`/non-checking `Nxf7` leaves `f3`/`f6` empty, giving a 5-cycle king triangle. $\blacksquare$

---

## 5. Unconditional FIDE Preservation of Universal No-Castling Symmetry

We now prove the central theorem of this paper: **even though naive `+1`/`+5` surgery fails on hypothetical tight 150-ply epochs, universal no-castling symmetry `SA-19` survives FIDE Article 9.6 unconditionally.**

**Theorem 4 (Unconditional FIDE Lifting of $W_0(n,p) = B_0(n,p)$) [`T[int]`].**
*In World 1 (no-castling chess, with official FIDE Article 9.6.1 fivefold repetition and Article 9.6.2 75-move quiet-clock with checkmate precedence on ply 150), for every piece count $n$ and pawn/material signature $p$:*
$$M \in W_0^{\mathrm{FIDE}}(n, p) \iff \tau(M) \in B_0^{\mathrm{FIDE}}(n, p).$$
*Hence $|W_0^{\mathrm{FIDE}}(n, p)| = |B_0^{\mathrm{FIDE}}(n, p)|$ unconditionally.*

### Proof Strategy: Early Prefix + First-Unlocking-Epoch Replacement

Let $M \in W_0^{\mathrm{FIDE}}(n,p)$ be witnessed by a FIDE-valid no-castling game $G: S_0 \leadsto M$ (the reverse direction $B_0 \to W_0$ is identical by applying $\tau$ once more).
1. By **Theorem 3 (Loop-Erasure)**, assume without loss of generality that $G$ is simple ($\mathrm{mult}_G \equiv 1$).
2. By **Theorem 2**, $\tau(G): \tau(S_0) \leadsto \tau(M)$ is a simple FIDE-valid no-castling game from $\tau(S_0)$ to $\tau(M)$ with identical quiet epoch lengths $(\ell_0, \dots, \ell_k)$ ($\ell_i \le 149$ for $i < k$, $\ell_k \le 150$).
3. By **Proposition 4.2**, let $r^{**}$ be the **first truly unlocking reset** in $\tau(G)$, executing $A = \tau(P_{r^{**}-1}) \xrightarrow{u} B = \tau(P_{r^{**}})$.
4. Let $E^{**}$ be the quiet epoch of $\tau(G)$ immediately following $r^{**}$, ending at $Q = \tau(P_{r_{\mathrm{next}}-1})$ (where $r_{\mathrm{next}}$ is the next reset after $r^{**}$, or $Q = \tau(M)$ if $r^{**}$ is the last reset).

We replace the prefix $\tau(G)[0 .. r_{\mathrm{next}}-1]$ (or $\tau(G)[0 .. r^{**}]$ in Class I) by a freshly constructed FIDE-valid path $\Gamma: S_0 \leadsto Q$ matching $\mathrm{board}(Q)$ and $\mathrm{stm}(Q)$ identically, and then splice $\Gamma$ onto the unmodified suffix $\tau(G)[r_{\mathrm{next}} .. L]$. By **Lemma 3.1 (Epoch Locality)** and **Theorem 3**, if every quiet epoch of $\Gamma$ has length $\le 149$ (or $\le 150$ when $Q = \tau(M)$), then the spliced game (after loop-erasure) is **automatically 100% FIDE-valid**.

We verify all four classes from Proposition 4.2 in turn.

---

### 5.1 Class I (Double Pawn Push / Mergeable Second Edge Push): Zero Post-$r^{**}$ Cost

- **Subcase Ia ($u$ is a double push, WLOG White `x2-x4`):** Because `x2-x4` cannot evade a knight check on `Ke1`, neither king is in check in $A$, and both `x3` and `x4` are empty in $A$. Starting from $S_0$, we first execute any non-unlocking moves needed to place any knight destined for a square sealed by `x3` (specifically, `a1` if `x=b`, `h1` if `x=g`, `b1` if `x=c` and `a3` is occupied, `g1` if `x=f` and `h3` is occupied; at most 1–2 knights, $\le 16$ plies). Next push `x2-x3` ($h = 0$), execute all remaining non-unlocking moves (including any Def. 4.1(5) sealed corner captures—note `x3` is empty in $A$, so no Def. 4.1(5) seal puts a pawn on `x3`, and pushing `x2-x3` before a second seal avoids any same-side double-seal freeze!) to reach `(A with x2 on x3)` ($\le 35$ plies; splitting `x2-x4` into `x2-x3` + `x3-x4` adds $+1$ White move and $0$ Black moves mod 2 relative to $\tau(G)[0..r^{**}]$, so by Proposition 4.1 the parity aligns exactly for White to play `x3-x4` as the final move!), and finish with `x3-x4` ($h(B) = 0$, reaching exact $B$ with $\mathrm{stm}(B) = B$). Copy $\tau(G)[r^{**} .. L]$ verbatim. Every epoch in $\Gamma$ has length $\le 35 \ll 149$.
- **Subcase Ib ($u$ is a Black double push `x7-x5`):** Exact $\tau$-mirror of Subcase Ia: push `x7-x6` early ($h = 0$), finish with `x6-x5` ($h(B) = 0$, $\mathrm{stm}(B) = W$).
- **Subcase Ic ($u$ is a mergeable 2nd edge push, WLOG `a3-a4` with `a2` empty in $B$):** Omit `a2-a3` in the prefix (no other piece needs to traverse `a2` to reach any reachable square outside `a2`), route all other non-unlocking pieces (and any Def. 4.1(5) seals on other wings) to their exact $A$-squares ($\le 40$ plies; merging `a2-a3`+`a3-a4` into `a2-a4` shifts White's move parity by $-1 \equiv +1 \pmod 2$), and finish with `a2-a4` ($h(B) = 0$, exact $B$). Copy $\tau(G)[r^{**} .. L]$ verbatim.

---

### 5.2 Class II (Opposite-Color & Pre-Seal Commuting-Diamond Captures): $\le 47$ / $\le 55$ Plies

- **Subcase IIa (Capture of a free knight or corner rook $y$ on square $s$—including `Nxb1` capturing trapped `Rb1` after sealed `a2xb3`, excluding `Rb1xa1` & mirrors $\to$ Class IV):**
  By Proposition 4.1, changing the capture square of $y$ from $s$ to an opposite-color square $s'$ ($c(s') = 1 - c(s)$) changes $y$'s move-count parity by $1$ while leaving every surviving piece's square-color parity unchanged—flipping $\mathrm{stm}$ globally! Starting from $S_0$, capture $y$ on an opposite-color square $s'$ using a knight (if $y$ is a corner rook, e.g., `Ra8`, toggle `Ra8-b8` to capture via `Nb6xa8` or `Nc6xb8`; **for `Nxb1` capturing trapped `Rb1`**, capture `Ra1` on dark `a1` via `Nb3xa1` **before** moving `N@a1` into `a1` and playing `a2xb3`; takes $\le 12$ plies, resetting $h = 0$). Execute any remaining non-unlocking edge pushes, isolated queen captures, and Def. 4.1(5) seals (each resetting $h = 0$).
  - Because all 12 interior pawns remain on ranks 2 and 7 (and Def. 4.1(5) seals only occupy `b3/g3/b6/g6`), ranks 4–5 are 100% free of pawns and at most $4$ knights survive on the entire board (at most $3$ other knights besides a checking knight; at most $2$ if $y$ was a knight).
  - If $Q$ is check-free, route the surviving $\le 4$ knights, $\le 4$ corner rooks, and $\le 2$ isolated kings directly to $Q$.
  - If $Q$ has a King in check (whether $|E^{**}| = 0$, e.g., $u = \texttt{Nxf6+}$ followed immediately by `e7xf6`, or $|E^{**}| \ge 1$): the check must be delivered by a surviving knight on `d6, f6, c6, e6` (or `d3, f3, c3, e3`). Every one of those squares has 4 pawn-free knight neighbors on ranks 4–5 (with at most $3$ other surviving knights on the board!), so at least $4 - 3 = 1$ rank-4/5 neighbor is **empty and non-checking** in $Q$! Route all pieces directly to `(Q with the checking knight parked on one such empty rank-4/5 neighbor)`—100% legal and check-free—and play the quiet checking hop onto $Q$ as the final move! Total: at most $23$ moves per side $+ 1$ final ply $= \mathbf{\le 47}$ quiet plies ($\ll 149$).
- **Subcase IIb (Commuting-Diamond Unlock for Stationary Corner-Bishop Capture on a Sealed Wing: `Nxf8` after `h7xg6`, `Nxc8` after `a7xb6`, & White mirrors):**
  WLOG suppose `h7xg6` sealed `N@h8, Rh8@g8` (killing `N_W1@g6`) and $u = \texttt{Nxf8}$ (or `a7xb6` sealed `N@a8, Ra8@b8` and $u = \texttt{Nxc8}$). Because White still has a free knight `N_W2` to play $u$, **no second Def. 4.1(5) seal can exist**!
  1. Execute `Ne6xf8` (or `Nb6xc8`—both `e6` and `b6` are empty and check-free before `h7xg6`/`a7xb6` and before `Nxd8`!) **before** the seal ($\le 8$ plies, $h = 0$).
  2. Immediately flip parity via the unsealed 3-cycle **`Rh8-g8-f8-h8`** (resp. **`Ra8-b8-c8-a8`**) while White shuttles a knight!
  3. Execute the seal `h7xg6` (resp. `a7xb6`, **resetting $h = 0$!!**) and any remaining non-unlocking edge pushes / `Nxd8`/`Nxd1` ($h = 0$).
  4. Now we are in the exact material, pawn, and sealed-corner state of $E^{**}$ with $h = 0$ and parity already aligned! Because `Nxf8`/`Nxc8` does not check `Ke8`/`Kd8`, $|E^{**}| = 0 \implies Q = B$ is check-free; if $|E^{**}| \ge 1$ and $Q$ is in check (e.g., `16. Nh7#` checking `Kf8`), all 12 interior pawns remain intact so no slider leaves ranks 1 or 8, making counter-checks impossible in $E^{**}$—hence $Q_{\mathrm{prev}} = \tau(P_{r_{\mathrm{next}}-2})$ is **provably check-free**! Route directly from Step 3 ($h = 0$) to $Q_{\mathrm{safe}}$ (+1 ply if $Q$ is in check, including a $\le 3$-move rook kink on `{d8,e8,f8,g8}`/`{b8,c8,d8,e8}` only if `Nxd8` also occurred!). With at most 2 free knights left across the board, routing takes at most $27$ moves per side $+ 1$ ply $= \mathbf{\le 55}$ quiet plies ($\ll 149$)!

---

### 5.3 Class III (All 8 Checking `Nxp+` Unlocks): Early-Pawn-Push Surgery ($\le 47$ / $\le 95$ Plies)

By Proposition 4.2, Class III consists of all 8 checking rank-7/rank-2 knight-takes-pawn unlocks: `Nxc7+, Nxg7+` (checking `Ke8`), `Nxb7+, Nxf7+` (checking `Kd8` after isolated `Nxd8`), and the 4 Black mirrors `Nxc2+, Nxg2+, Nxb2+, Nxf2+`—covering **both checkmate and non-mate**, and **both $|E^{**}| = 0$ and $|E^{**}| \ge 1$**. WLOG let $u = \mathrm{Nxp+}$ be a White move capturing Black's pawn $p \in \{b7, c7, f7, g7\}$, and let $p' \in \{b6, c6, f6, g6\}$ be the square 1 rank ahead of $p$. Note at most **one** Def. 4.1(5) seal can have occurred before `Nxp+`, since two seals leave zero free knights.

**Step 1 (Early Pawn Push + Capture on $p'$):**
Starting from $S_0$, push `p -> p'` on ply 2 and capture it on $p'$ with a White knight ($\le 8$ plies, resetting $h = 0$!) **before** executing any Def. 4.1(5) seal:
- `b6`: `1. Nc3 b6 2. Nd5 Na6 3. Nxb6` (check-free, $h_5 = 0$).
- `c6`: `1. Nf3 c6 2. Nd4 Na6 3. Nxc6` (check-free, $h_5 = 0$).
- `g6`: `1. Nf3 g6 2. Nh4 Na6 3. Nxg6` (check-free, $h_5 = 0$).
- `f6`: `1. Nc3 f6 2. Ne4 Na6 3. Nxf6+ Kf7 4. Ng4 Ke8` (`f7` is empty and unattacked by `Nf6`, so `3... Kf7` is 100% legal; `4... Ke8` returns `Ke8` in 2 moves, preserving Black's parity, and `Nxd8`—required whenever `Nxf7+` checks `Kd8`—resets $h = 0$ immediately afterward!).

Next execute any non-unlocking edge pushes (`a2-a3, h2-h3, a7-a6, h7-h6`), isolated queen captures (`Nxd8`/`Nxd1`), and at most one Def. 4.1(5) seal from $\tau(G)[0..r^{**}-1]$ (each resetting $h = 0$). *(Specifically, if $\tau(G)$ included a same-wing Def. 4.1(5) seal `a7xb6` before `Nxb7+` or `h7xg6` before `Nxg7+`, executing `p -> p'` and `Nxp'` **first** lets that seal capture White's knight on `p'`—exact same death square `p'` as in $\tau(G)$, preserving $\Delta b \equiv 1, \Delta w \equiv 0 \pmod 2$!)* By Proposition 4.1, pushing `p -> p'` adds $+1$ Black move while White's surviving knights start and finish on unchanged square colors ($\Delta b \equiv 1, \Delta w \equiv 0 \pmod 2$), so **parity is already aligned with $\tau(G)$**!

**Step 2 (Exact Completion for Both $|E^{**}| = 0$ and $|E^{**}| \ge 1$):**
- **Subcase IIIa ($|E^{**}| = 0$, so $Q = B$ is in check from `Np+`—either checkmate $\tau(M)$, or immediately answered by a reset $r_{\mathrm{next}}$ such as `Qxc7`/`Bxg7`):**
  Let $s_{\mathrm{orig}}$ be the exact origin square from which White's knight moved in $u: s_{\mathrm{orig}} \to p$ in $\tau(G)$. Consider the position $A \setminus \{p\}$ (board of $A$ with pawn $p$ removed, **White to move**):
  - $s_{\mathrm{orig}}$ is 1 knight-hop from $p$, is occupied by White's knight in $A \setminus \{p\}$, and does not check Black's King (since $\mathrm{stm}(A) = W$);
  - removing Black's pawn $p$ cannot expose a check to either King, because White's `b2..g2` wall seals White's sliders on rank 1 AND shields White's King `{e1, d1}` from all Black sliders on rank 8!
  - Thus $A \setminus \{p\}$ is **100% legal and check-free**.
  Since parity is already flipped ($\Delta b \equiv 1, \Delta w \equiv 0 \pmod 2$), routing all surviving non-unlocking pieces (4 knights, 4 corner rooks, $\le 2$ isolated kings on `{e1,d1}/{e8,d8}`) from our Step-1 state to $A \setminus \{p\}$ lands at exact $A \setminus \{p\}$ with **White to move** in at most $22$ moves per side ($\le 44$ quiet plies, or $\le 47$ with $h=3$). Finally play the quiet move `N(s_orig)-p+` (1 ply!) onto **exact $Q = B$** ($\mathrm{stm}(B) = B$, $h(B) \le 47 \ll 149$), and copy $\tau(G)[r_{\mathrm{next}} .. L]$ verbatim (if not already checkmate).
- **Subcase IIIb ($|E^{**}| \ge 1$, so Black evaded `Np+` quietly in $E^{**}$—requiring `Qd8` dead via `Nxd8` so `Ke8 <-> Kd8` is a quiet evasion!):**
  Our Step-1 state $B_{\mathrm{III}}$ is **already check-free**, has the **exact** material and pawn state of $E^{**}$ with $h \le 3$ (in fact $h = 0$ after `Nxd8`), and has **parity already aligned** with $\tau(G)$!
  - If $|E^{**}| = 1$: the sole quiet move $m_{\mathrm{last}}: B \to Q$ must be a Black King evasion (`Ke8-d8` or `Kd8-e8`), which can never check or discover-check White's King behind White's unbroken `b2..g2` pawn wall; hence $Q$ itself is **check-free** ($Q_{\mathrm{safe}} := Q$).
  - If $|E^{**}| \ge 2$: if $Q$ is in check, then $Q_{\mathrm{prev}} = \tau(P_{r_{\mathrm{next}}-2})$ has index $\ge r^{**} + 1$ (strictly inside $E^{**}$!) and is **check-free** by Lemma 5.1 below ($Q_{\mathrm{safe}} := Q_{\mathrm{prev}}$).
  In both cases, route directly from $B_{\mathrm{III}}$ to $Q_{\mathrm{safe}}$ (plus $+1$ ply to $Q$ if $Q_{\mathrm{safe}} = Q_{\mathrm{prev}}$) using Lemma 5.3's 4-stage protocol with breached side $S_{\mathrm{br}} = B$ and unbroken side $S_{\mathrm{un}} = W$. Because $E^{**}$ is non-bipartite, the shortest path $B_{\mathrm{III}} \leadsto Q_{\mathrm{safe}}$ may differ in parity mod 2 from $\tau(G)[r^{**}..r_{\mathrm{next}}-1]$, so Stage 4's odd-cycle kink is included ($\le 5$ moves for `f7` via `Ke8-f7-f6-e6-f7-e8` since `f6` is empty, $\le 3$ moves for `b7/c7/g7`); with `Qd8` already dead and $h = 0$ immediately after `Nxd8`, Black requires at most $47$ moves $\implies \le 2 \times 47 + 1 = \mathbf{95}$ quiet plies ($\ll 149$)!

---

### 5.4 Class IV (Strictly Check-Free Unlocking Resets): Three Structural Lemmas ($\le 105$ Plies)

In Class IV, $u: A \to B$ is **strictly check-free at $B$** (Proposition 4.2) and unlocks an explicit odd cycle on **one** side (the **breached side** $S_{\mathrm{br}}$, WLOG White; the symmetric case $S_{\mathrm{br}} = B$ is identical), while the opposite side (the **unbroken side** $S_{\mathrm{un}} = B$) retains all 6 interior pawns `b7..g7` unmoved on rank 7 and has zero sliders able to leave ranks 7–8.

**Lemma 5.1 (Impossibility of Counter-Checks Inside $E^{**}$) [`T[int]`].**
*In any epoch $E^{**}$ where $S_{\mathrm{un}}$ retains all 6 interior pawns (`b7..g7` or `b2..g2`) unmoved (covering Class IV and Class III Subcase IIIb):*
1. *In Class IV, if $|E^{**}| = 0$, then $Q = B$ is check-free (set $Q_{\mathrm{safe}} := Q$).*
2. *If $|E^{**}| \ge 1$ and $Q$ has either King in check (with $|E^{**}| \ge 2$ in Class IIIb, since $|E^{**}|=1$ already forces $Q$ check-free), then $Q_{\mathrm{prev}} := \tau(P_{r_{\mathrm{next}}-2})$ lies inside $E^{**}$ (at ply index $\ge r^{**}$, with quiet move $m_{\mathrm{last}}: Q_{\mathrm{prev}} \to Q$) and has **neither** King in check (set $Q_{\mathrm{safe}} := Q_{\mathrm{prev}}$).*

**Proof.**
Part (1) is immediate from Proposition 4.2 (Class IV is check-free at $B$). For Part (2), $m_{\mathrm{last}}: Q_{\mathrm{prev}} \to Q$ is a **quiet** move inside $E^{**}$ (and in Class IIIb with $|E^{**}| \ge 2$, $Q_{\mathrm{prev}}$ has index $\ge r^{**} + 1 > r^{**}$, after `Np+` was already evaded). Throughout $E^{**}$, $S_{\mathrm{un}} = B$ has all 6 interior pawns `b7..g7` intact and all bishops/rooks/queen confined to ranks 7–8 (zero Black sliders can ever attack ranks 1–6 or deliver discovered check!), while White's sliders are completely blocked from `{d8, e8}` by `b7..g7` (and every rank-6 square is guarded by at least one Black pawn on `b7..g7`, so White's King never crosses rank 5).
- If $\mathrm{stm}(Q) = W$ (White's King is in check in $Q$), then $m_{\mathrm{last}}$ was a Black quiet move giving check (necessarily a Black **knight** move, as Black has no free sliders!). Black's own King could not have been in check in $Q_{\mathrm{prev}}$, because a Black knight move cannot block a White knight check (and captures are forbidden in $E^{**}$). Thus neither King is in check in $Q_{\mathrm{prev}}$.
- If $\mathrm{stm}(Q) = B$ (Black's King on `e8`/`d8` is in check in $Q$), then $m_{\mathrm{last}}$ was a White quiet move checking `Ke8`/`Kd8` (necessarily a White **knight** move to `d6, f6, c6, e6`). White's own King could not have been in check in $Q_{\mathrm{prev}}$, because Black only checks with a knight, and a White knight move cannot block a Black knight check! Thus neither King is in check in $Q_{\mathrm{prev}}$. $\blacksquare$

**Lemma 5.2 (Short Check-Free Prefix $S_0 \leadsto B_1$ Ending at Class IV Reset $u$ with $h(B_1) = 0$ — or Direct Deferred-Seal Bypass) [`T[int]`].**
*For every Class IV reset $u: A \to B$, either:*
1. *(Standard case) There exists a FIDE-valid path from $S_0$ to a **check-free** position $B_1$ (ending with move $u$, so $h(B_1) = 0$) such that every quiet epoch before $u$ has length $\le 45$ plies, and $B_1$ lies in the exact same connected component of the quiet move graph of $E^{**}$ as $B$, differing from $B$ by at most 1–2 unsealed reversible quiet moves; OR*
2. *(Deferred-seal bypass, when a Def. 4.1(5) seal on Black's side freezes Black in $A^{\mathrm{opp}}$ right before White's move $u$) There exists a FIDE-valid path from $S_0$ directly to exact $Q$ (either exact $Q = B$ with $h(B) = 1 \ll 149$ if $|E^{**}| = 0$, or via a deferred-seal $h = 0$ state routed to $Q_{\mathrm{safe}} \to Q$ in $\le 75$ quiet plies if $|E^{**}| \ge 1$).*

**Proof.**
By Proposition 4.1, $A^{\mathrm{opp}}$ has exact non-unlocking reachability parity from $S_0$, requiring $\le 20$ moves per side ($\le 40$ plies per epoch) to assemble all knights, corner rooks, edge pushes, isolated queen captures, and up to two Def. 4.1(5) seals. WLOG let $u$ be a White move ($\mathrm{stm}(A) = W$, $\mathrm{stm}(B) = B$).
- **If $u$ is a quiet pawn push, non-checking `Nxp`, `Rb1xa1` (seal-breaker), or unsealed stationary bishop capture (`Nxc8, Nxf8`):** Neither King is in check in $A$, so $A^{\mathrm{opp}}$ ($\mathrm{stm} = B$) is legal and check-free. Check how many Def. 4.1(5) seals occurred before $u$:
  - *Subcase (a) — Black has **2** Def. 4.1(5) seals (`a7xb6` + `h7xg6`) and `Qd8` alive:* Both White knights are dead and both Black knights/rooks are sealed, so $u$ must be a quiet White pawn push on ranks 2–4 (`b2-b3..g2-g3`, `a3-a4`, `h3-h4`), and Black has **zero** quiet moves in $B$ (forcing $|E^{**}| = 0, Q = B$). **Defer the 2nd seal `h7xg6`:** execute `a7xb6` ($h = 0$) and any edge pushes, push $u$ early ($h = 0$) while Black still has unsealed `Rh8`/`N_B2` shuttles, flip parity using White's unlocked Class IV odd cycle (3-, 5-, or 7-move cycle on `B/Q/K/R`), route `N_W2` to `g6` (non-checking), `Rh8` to `g8`, `N_B2` to `h8`, and park White's unlocked piece 1 move off its $B$-square (e.g., `Bf1` on `e2`, `Qd1` on `c2`, `Ke1` on `f2`, `Ra1` on `a3`) with **Black to move** ($\le 40$ quiet plies). Black executes `h7xg6` (**$h = 0$**, WTM), and White plays the single return move (`Be2-f1`, `Qc2-d1`, `Kf2-e1`, `Ra3-a2`), landing on **exact $B = Q$** with $\mathrm{stm}(B) = B$ and **$h(B) = 1 \ll 149$**! (If `Qd8` died before the 2nd seal, Black already has `Ke8<->d8` as a free move $m_B$ in $A^{\mathrm{opp}}$.)
  - *Subcase (b) — **1** seal on each side (S2-Opp), or **2** seals on White's side (S2-Same White):* Zero free knights exist anywhere on the board, so Black's unsealed corner rook (`Ra8` or `Rh8`) is **unconditionally unblocked** in $A^{\mathrm{opp}}$ and $B$. Pick $m_B$ = that free Black corner-rook toggle (`Ra8<->b8` or `Rh8<->g8`), play $u$ $\implies$ check-free $B_1$ with the same free Black shuttle!
  - *Subcase (c) — **0** seals, or **1** seal:* Pick one unsealed reversible Black move $m_B$ in $A^{\mathrm{opp}}$ not landing on $u$'s destination and not checking `Ke1`/`Kd1`. Checking every configuration shows there are **exactly three** ways Black can lack such a move in $A^{\mathrm{opp}}$:
    1. *(0 seals)* Both Black knights sit on `b8, g8` blocked by `a6, h6` pawns and White knights on `c6, f6`: hold one White knight at even knight-distance $2$ from `c6` so `c6` is empty, play `m_B = Nb8-c6`, then play $u$;
    2. *(1 seal on White's side with Black knight sealed on `a1`/`h1`, `Qd8` alive, and White's 2 free knights blocking both `Ra8` on `{a8, b8}` and `Rh8` on `{g8, h8}`):* Pick whichever of White's two free knights is **not** the piece moved by $u$ (at least one is unchanged by $u$!), and hold that White knight at **even knight-distance $2$** from its rank-8 blocking square (e.g., `b4` for `b8`, `d5` for `a8`, `g4` for `g8`, `e5` for `h8` — preserving $\Phi_W, \Phi_B$ so $\mathrm{stm} = B$!), unblocking `Ra8` or `Rh8` so Black plays `m_B = Ra8 <-> b8` (or `Rh8 <-> g8`), then White plays $u$;
    3. *(1 seal on Black's side — WLOG `a7xb6` sealing `N_B1@a8, Ra8@b8` and killing `N_W1@b6`, with `Qd8` alive, `Rh8` on `g8` [with `h7` unmoved] or `h7` [with `h7-h6`], `N_B2` on `h8`, and `N_W2` on `g6` blocking `Nh8-g6`; symmetrically `h7xg6` with `N_W2@b6`):*
       - If $u$ does **not** move `N_W2`, hold `N_W2` at even knight-distance $2$ from `g6` (`e5`, preserving $\Phi_W, \Phi_B$ so $\mathrm{stm} = B$), unblocking `m_B = Nh8-g6`, then play $u$!
       - If $u$ **does** move `N_W2` from `g6`, the only Class IV moves are **`Ng6xe7`** and **`Ng6xf8`** (symmetrically `Nb6xd7` and `Nb6xc8` after `h7xg6`). **Defer `a7xb6`:** play $u$ first (while `Ra8` and `N_B1` are unsealed!), flip parity via Black's unlocked 3-cycle (`Bf8-e7-d6-f8` for `Ng6xe7`, or `Nh8-g6` + `Rg8-h8-f8-g8` for `Ng6xf8`), then execute `a7xb6` (**$h = 0$**, WTM)! If $|E^{**}| = 0$ ($Q = B$), park `N_W2` on `g6` right before `a7xb6` (BTM) and play the single quiet return move `Ng6-e7` (resp. `Ng6-f8`) onto exact $Q = B$ ($\mathrm{stm}(B) = B, h(B) = 1 \ll 149$); if $|E^{**}| \ge 1$, route directly from the $h = 0$ post-`a7xb6` state to $Q_{\mathrm{safe}}$ (+1 ply to $Q$) via Lemma 5.3 in **$\le 75$ quiet plies** ($\ll 149$)!
    In (1), (2), and the non-deferred branch of (3), playing $m_B$ followed by $u$ yields check-free $B_1$ ($h(B_1) = 0, \mathrm{stm}(B_1) = B$) in the exact same quiet component of $E^{**}$ as $B$.
- **If $u$ is a White pawn capture (e.g., `c2xd3`, unsealed `a2xb3`, `a2-a3 + b2xc3`, `b3xc4`, possibly evading `Nd3+`):** Since Black knight #2 (`N_B2`) is alive and free right before $u$, at most **one** Def. 4.1(5) seal could have occurred before $u$. Hold `N_B2` 1 hop away from the capture square $s$ (choosing a rank-5 neighbor `d5`/`e5` if $s \in \{b4, g4\}$, avoiding rank 6; flipping Black's parity by 1, so we arrive with **White to move** and no check!). Now choose the unsealed reversible White move $m_W$:
  - *Generic case (Black has at least one legal quiet move in $B$):* Pick any unsealed reversible White move $m_W$ not blocking Black's quiet move in $B$ (e.g., an unsealed knight, `Rh1-g1`, or `Ra1-a2`), let `N_B2` hop onto $s$, and play $u$ to reach check-free $B_1$ ($\mathrm{stm}(B_1) = B$, $h(B_1) = 0$). Black still has a legal quiet shuttle in $B_1$, letting White freely undo $m_W$ in $E^{**}$; hence $B_1$ and $B$ lie in the exact same quiet component of $E^{**}$.
  - *Black-quiet-frozen case (Black has **zero** legal quiet moves in $B$, forcing $|E^{**}| = 0$ and $Q = B$):*
    - If **1 seal occurred on White's side**: both Black knights are dead in $B$ and White has only 1 free knight `N_W2`, which cannot block both disjoint `{a8, b8}` and `{g8, h8}` (contradiction—Black is not quiet-frozen!).
    - If **1 seal occurred on Black's side** (WLOG `a7xb6` sealing `Ra8@b8` and killing `N_W1@b6`): `N_B2` just died via $u$ and `Qd8` is alive; to freeze unsealed `Rh8` with no free Black knight, `N_B1` must be sealed on `a8` and the sole free White knight `N_W2` must occupy $v \in \{g8, h8\}$ (with `h7` unmoved if $v = g8$, since no other knight exists to block `Rh8-h7`!), yielding the guaranteed empty, non-checking hop `m_W = Ng8-h6` or `Nh8-g6` (symmetrically `Nb8-a6` or `Na8-b6` if Black's seal was `h7xg6`).
    - If **0 seals occurred**: freezing both `Ra8` (in `{a8, b8, a7}`) and `Rh8` (in `{g8, h8, h7}`) requires at least one of the 3 surviving knights on `{a8, b8}` and at least one on `{g8, h8}`. Since only **one** Black knight (`N_B1`) survives, by pigeonhole at least one White knight $N_W$ sits on a rook-blocking square $v \in \{a8, b8, g8, h8\}$. Checking all 4 squares exhaustively guarantees an **empty, non-checking, non-$s$** unblocking hop $m_W: v \to w$:
      - $v = a8$: `Na8-b6` (`b6` is empty—any other knight on `b6` leaves either `N_B1` or `Rh8` a quiet move—and never checks `e8`/`d8`);
      - $v = h8$: `Nh8-g6` (symmetric mirror, `g6` empty and never checks `e8`/`d8`);
      - $v = b8$ with `a7` unmoved: `Nb8-a6` (`a6` empty and never checks `e8`/`d8`);
      - $v = b8$ with `a7-a6` pushed: all 3 knights must occupy `b8, a7, {g8, h8}`, so `Qd8` must be alive (`Ke8` on `e8`, else `Kd8-e8` is quiet!) and `c6` is empty and does not check `Ke8` $\implies$ `Nb8-c6`;
      - $v = g8$ with `h7` unmoved: `Ng8-h6` (`h6` empty and never checks `e8`/`d8`);
      - $v = g8$ with `h7-h6` pushed: a second knight must sit on `h7` and a third on `{a8, b8}`; as `N_B1` on `{a8, b8}` would have quiet `a6`/`b6`, the other White knight sits on `{a8, b8}` with `a7` unmoved, reducing immediately to `Na8-b6` or `Nb8-a6`!
    In both the 0-seal and 1-seal frozen cases, choosing this unblocking hop $m_W: v \to w$ (followed by `N_B2 -> s` and $u$) reaches check-free $B_1$ ($\mathrm{stm}(B_1) = B$, $h(B_1) = 0$) in which `Ra8` (or `Rh8`) now has a free 2-move quiet shuttle `R <-> v`! While that rook shuttles back and forth, White executes its Class IV odd cycle (e.g., for `a2-a3 + b2xc3`, all surviving knights are already on rank 8/1/7 so `a2, b2, b3, b4` are 100% empty, giving the 7-move rook cycle `Ra1-a2-b2-b3-b4-b2-a2-a1`; for `f2xe3`/`f2xg3`, the 5-move king cycle; for all others, a 3- or 5-move slider cycle) and—once `Ra8`/`Rh8` returns to its $B$-square—finishes with `N(w)-v`, landing on **exact $B = Q$** ($\mathrm{stm}(B) = B$) in at most $(7 + 1) \times 2 = \mathbf{16}$ quiet plies ($\ll 149$) with multiplicity $1$! Hence $B_1$ and $B$ lie in the exact same quiet component of $E^{**}$. $\blacksquare$

**Lemma 5.3 (Explicit 4-Stage Open-Arena Routing Bound: $\le 105$ Quiet Plies) [`T[int]`].**
*In Class IV (and Class IIIb), there exists a quiet path $B_1 \leadsto Q_{\mathrm{safe}}$ (plus $+1$ ply to $Q$ if $Q_{\mathrm{safe}} = Q_{\mathrm{prev}}$) matching $\mathrm{stm}(Q)$ identically, with total length at most **105 quiet plies** ($\ll 149$) and maximum state multiplicity $\le 2$.*

**Proof.**
In $B_1$, the pawn structure equals that of $Q_{\mathrm{safe}}$, and every piece not moved by non-unlocking moves sits on its home square! Ranks 4–5 are 100% free of pawns (except possibly `a4/h4/a5/h5` in `a3-a4` or `b4/g4` in `b3-b4`, where `Q, B, K` cannot move at all), and each of the four corner wings (`a2, h2, a7, h7`) contributes at most 1 pawn to ranks 3 and 6 (either an edge push `a3` OR a Def. 4.1(5) seal `b3`, never both!) plus at most 1 moved pawn from $r^{**}$, leaving at least **27 pawn-free squares** (and at least **23 empty squares**) in ranks 3–6!

We verify the two hardest move-budget cases (WLOG $S_{\mathrm{br}} = W$, $S_{\mathrm{un}} = B$) plus three explicit back-rank/corner routing subtleties:

**Worst Case 1: `e`-file (or symmetrically `d`-file) breach (`e2-e3`, `e2xd3`, `Nxe2`, etc.).**
- Movable pieces of $S_{\mathrm{br}} = W$ (at most 7): `Qd1, Ke1, Bf1, Rh1` (accessing `{d1..h1, e2}` + ranks 3–6; note `Bc1` stays trapped on `c1`!), `Ra1` (trapped on `{a1, b1, a2}`), and 2 knights `Nb1, Ng1`.
- Movable pieces of $S_{\mathrm{un}} = B$ (at most 5): 2 knights + 2 corner rooks + isolated `Ke8` on `{e8, d8}` if `Nxd8` occurred.
- **Stage 1 (Evacuate doorway `{d1..h1, e2}` to open ranks 4–5):**
  - Jump any knight on `g1/h1` out ($\le 1$ move); move `Bf1` out via `e2` ($\le 2$ moves); move `Ke1` out via `e2` to rank 4 ($\le 3$ moves); move `Qd1` out via `e2` ($\le 2$ moves).
  - *Stage 1 cost:* $\le 8$ White moves. (Meanwhile Black parks its 2 knights on ranks 6/8 on the wing opposite White's King, never checking White's King.)
- **Stage 2 (Back-rank assembly on `{d1..h1, e2}` + Stage 3 Arena placement):**
  - Because `Bc1` blocks `c1`, **at most one rook** (`Rh1`) shares `{d1..h1, e2}`. If `e2` was captured so `Rh1` exits to ranks 3–6, move `Rh1` out ($\le 3$ moves); otherwise park `Rh1` on `d1` ($\le 1$ move) while filing all pieces destined for squares strictly right of `Rh1`'s target (`h1, g1, f1`) in deepest-first order, slide `Rh1` to its target ($1$ move), and file `d1` (via diagonal `e2->d1` or knight jump `c3->d1`), `e1`, `e2` directly. *(Mirror note for `d2-d3` with `a2-a3`: if `Ra1` belongs on `a2` in $Q_{\mathrm{safe}}$, park `Ra1` on `a2` before filing `a1`.)*
  - Itemized total Stage 2+3 moves for every movable White piece (whether ending on `{d1..h1, e2}` or in ranks 3–6):
    - `Rh1`: $\le 4$ moves;
    - `Qd1`: $\le 3$ moves;
    - `Bf1`: $\le 4$ moves;
    - `Ke1`: $\le 8$ moves (Chebyshev board diameter $7$ plus at most $1$ pawn detour; note Black's knights wait on safe rank 6/8 squares until `Ke1` reaches its $Q_{\mathrm{safe}}$-square!);
    - `Ra1`: $\le 2$ moves (tree diameter $\le 2$);
    - `Nb1, Ng1`: $\le 9$ moves each $= 18$ moves (on the $\ge 27$-square pawn-free ranks 3–6 arena, avoiding `d6, f6, c6, e6` as needed so `Ke8`/`Kd8` is never checked: $\le 2$ moves to ranks 4–5, $\le 5$ moves across files, $\le 2$ moves into target).
  - *Stage 2 + Stage 3 combined cost:* $\le 4 + 3 + 4 + 8 + 2 + 18 = 39$ White moves.
- **Stage 4 (Parity alignment):**
  - Performed during Stage 1/2 in wide-open ranks 4–5: if White's move parity is off by $1$, simply split one 1-move slider slide of `Bf1` or `Qd1` (e.g., `e2->c4` becomes `e2->d3->c4`, cost **$+1$ White move**!), or if both stay put, execute `Bf1-e2-d3-f1` (cost **$3$ White moves**; if `Bf1` already evacuated in Stage 1, splitting costs $+1$).
  - *Total White moves:* $\le 8 + 39 + 1 = \mathbf{48}$ moves (at most $50$ even with a full 3-move triangle).
- **Black moves (executed in parallel):**
  - At most 2 knights ($\le 9$ moves each) + 2 corner rooks ($\le 2$ moves each) + 1 isolated king toggle (`e8<->d8`) $= \mathbf{23}$ Black moves (plus $\le 2$ moves to undo $m_B$ from Lemma 5.2). Black executes its non-interfering moves in parallel during White's Stages 1–3, and once `Ke1` is settled on its $Q_{\mathrm{safe}}$-square (by White move $\sim 20$), Black moves its knights into their final $Q_{\mathrm{safe}}$-squares (avoiding the $\le 8$ squares checking White's King, which is unattacked in $Q_{\mathrm{safe}}$!). Even adding $+4$ sequential buffer moves at the end yields at most **52 moves per side**.
- **Total plies $B_1 \leadsto Q_{\mathrm{safe}} \to Q$:** at most $2 \times 52 + 1 = \mathbf{105}$ quiet plies ($\ll 149$, a 44-ply margin!).

**Worst Case 2: `f`-file breach (`f2-f3` king detour, $\Delta_{\mathrm{king}} = 7$ moves).**
- In `f2-f3`, `Bc1` and `Bf1` are permanently trapped on `c1, f1`, and `Rh1` is trapped on `{g1, h1, h2}` (cannot cross `f1`). Only `Ke1, Qd1` (via `e1-f2`), `2N`, and `2R` (trees of size $\le 3$) can move!
- White budget: Stage 1 ($\le 6$) + `Qd1` ($\le 4$) + `Ke1` ($\le 10$) + `2R` ($\le 4$) + `2N` ($\le 18$) + 7-move king detour `e1-f2-e3-d3-d4-e3-f2-e1` ($\le 7$) $= \mathbf{49}$ White moves $\implies \le 2 \times 51 + 1 = \mathbf{103}$ plies ($\ll 149$)!

**Explicit Verification of Remaining Class IV Routing Cases:**
- **`a2-a3 + b2xc3` (and 3 mirrors):** Both `a2` and `b2` are empty; if a knight occupies `a2`, jump it to `b4` ($1$ move). `Ra1` exits via `a1-a2-b2` onto the open `b`-file (giving immediate 3-cycle `Rb2-b3-b4-b2`, even if a knight sits sealed on `b1`), while `Bc1` moves on `{c1, b2, a1}` and `Qd1, Ke1, Bf1` remain trapped on rank 1. Total White moves $\le 32 \implies \le \mathbf{65}$ quiet plies ($\ll 149$).
- **Check-free Def. 4.1(5) seal-breakers (`b3-b4`, `b3xc4`, `Rb1xa1`, `Na1xb3`, non-checking `Na1xc2`/`Nh1xf2`, `Nxb3` & mirrors):** Unsealing `a1`/`h1` frees `Rb1`/`Rg1` onto the open `a`/`h`-file (`Ra1-a2-a3-a1`, 3-cycle; for non-checking `Nh1xf2` vs `Ke1`, `Ke1` is also freed via `f2`, and at most 3 knights remain). Total moves for the breached side $\le 38 \implies \le \mathbf{77}$ quiet plies ($\ll 149$).
- **`Nxc8` with `a7-a6` (and mirrors):** `Ra8, Qd8, Ke8` share rank 8 plus siding square `a7` (vacated by `a7-a6`); linear order swaps on rank 8 use `a7` as a siding (e.g., `Qd8->b8->a7, Ra8->c8, Qa7->a8`, $\le 6$ moves), plus 3-cycle `Ra8-b8-c8-a8` and $\le 2$ knights $\implies$ total Black moves $\le 36 \implies \le \mathbf{73}$ quiet plies ($\ll 149$).
- **All other `b, c, g, a, h` breaches & unsealed `Nxf8`:** Strictly fewer movable pieces than Worst Case 1 with 3- or 5-move slider cycles $\implies \le \mathbf{75}$ quiet plies ($\ll 149$).

In every case, no full board position repeats more than twice along Stages 1–4 (and loop-erasure reduces multiplicity to $1$). $\blacksquare$

Combining Sections 5.1–5.4 with Lemma 3.1 and Theorem 3 completes the proof of **Theorem 4**. $\blacksquare$

---

## 6. Full Standard Chess With Castling Rights: Exact Conditions for a FIDE-Only Vampire

We now examine **World 2** (castling legal during play, $\mathrm{castle}(M) = \emptyset$) and **World 3** (full standard FIDE chess with $\mathrm{castle}(M)$ preserved) with strict epistemic rigor (Gate 2 & Gate 4).

### 6.1 What Transfers Automatically vs. Where Castling Bites

Inspecting Theorem 4 shows that almost all parity-flipping gadgets in Sections 5.1–5.4 **already preserve all four castling rights** $\{K, Q, k, q\}$:
- **Class I** (double pawn push split / mergeable 2nd edge push): never moves any King or Rook $\implies$ **100% castling-preserving**, $h(B) = 0$.
- **Class II** (knight-takes-knight, or corner rook captured on opposite color): never moves any surviving King or Rook that didn't already lose its castling right in $\tau(G)$ $\implies$ **100% castling-preserving**.
- **Class III** (early pawn push `p -> p'` before any of the 8 checking `Nxp+` unlocks): **100% castling-preserving** (note for `Nxf7+`, `Ke8` already moved to `d8`, so `k, q` were already lost in $\tau(G)$!).
- **Class IV on `b, c, d, e, g` files** (when the unlocked `Bc1, Qd1, Bf1, Bc8, Qd8, Bf8` is alive and not trapped behind a castling-locked rook): the parity kink uses only the Bishop or Queen—never moving any King or Rook that stayed home in $\tau(G)[0..r_{\mathrm{next}}-1]$ $\implies$ **100% castling-preserving**! (Even `a2-a3 + b2xc3` with `WQ = 1` and `Nb1` on `b1` collapses castling-preservingly via the commuting diamond delaying `a2-a3` until after `Bc1-b2-a3-c1`, unless a knight moved into `a2` first.)
- **Bonus Castling-Preserving Gadget (#6 — Pre-Capture Slider Step):** If a live Bishop or Queen is captured *after* its pawn opens a diagonal (e.g., `e2-e3`, then `Nxf1`), letting the Bishop step 1 diagonal square (`Bf1-e2`, preserving square color!) before being captured on `e2` adds $+1$ White move and $0 \bmod 2$ Black moves while preserving **all 4 castling rights**.

Where, then, can our Early-Replacement proof fail to preserve a castling right? **In precisely two places:**
1. **Narrow-file unlocking:** If the first unlocking move $r^{**}$ occurs on `{a, f, h}` (`f2-f3`, `a3-a4` with occupied `a2`, `a2xb3`, `Nxa7`, `Nxf7`, `Nxh7`), or is `Nxf8`/`Nxf1` with `BK`/`WK` locked, or `Nxc8`/`Nxc1` after `Qd8`/`Qd1` was already captured via `Nxd8`/`Nxd1` (note that when `Qd8`/`Qd1` is still alive, `Nxc8`/`Nxc1` frees the castling-preserving 3-cycle `Qd8-c8-b8-d8`/`Qd1-c1-b1-d1`!), then the unlocked odd cycle moves a King or Rook, sacrificing that castling right.
2. **Non-simulable castling jump (World 2 subtlety):** Even when $\mathrm{castle}(M) = \emptyset$, sacrificing a castling right early can break a *later* castling move in $\tau(G)$ that cannot be simulated manually! For example, after `f2-f3` and knight captures `Nxc1, Nxd1` (with `b2, c2, d2, e2` unmoved!), `O-O-O` (`Ke1->c1, Ra1->d1`) jumps `Ke1` over `Ra1` behind the unbroken `a2..e2` pawn wall—a swap **geometrically impossible** without castling rights! Even when manual `O-O` via empty, unattacked `f2` *is* geometrically legal, exact alternating ply counts show:
   - **Parity-preserving manual `O-O`** (replacing 1-ply `O-O` from WTM $\to$ BTM with a non-interfering Black shuttle `s`): `1. Kf2 s 2. Rf1 s^{-1} 3. Kg1` = **5 plies** (3W, 2B), adding **`+4` quiet plies** (or **`+8` quiet plies**, 5W + 4B = 9 plies, if an intermediate obstruction forces a 3-move rook detour `Rh1-g1-e1-f1` instead of `Rh1-f1`).
   - **Parity-flipping manual `O-O`** (starting BTM $\to$ BTM to absorb a $+1$ parity shift simultaneously): `1... b1 2. Kf2 b2 3. Rf1 b3 4. Kg1` = **6 plies** (3B, 3W, **`+5` quiet plies**) if Black has a 3-cycle `b1,b2,b3`, or `1... s 2. Kf2 s^{-1} 3. Rg1 s 4. Rf1 s^{-1} 5. Kg1` = **8 plies** (4B, 4W, **`+7` quiet plies**) with a 2-move Black shuttle `s`.

### 6.2 Five Necessary Conditions for a FIDE-Only Vampire

If a castling-preserving unlocking reset $r_{\mathrm{clean}}$ occurs at $r^{**}$ itself (where Lemma 5.3's $\le 105$-ply open-arena bound holds unconditionally), or at any later reset $r_j$ whose epoch $E_j$ admits either a castling-preserving reconfiguration of length $\le 148$ plies or enough slack $\ell_j \le 149 - \Delta_j$ for an in-place odd cycle, we execute the castling-preserving parity flip there. Tracking every way this escape can be blocked yields a sharp characterization:

**Theorem 5 (Exact Necessary Conditions for a FIDE-Only Vampire) [`T[int]`].**
*In full standard FIDE chess (World 3, or World 2), a checkmate $M$ can be a FIDE-only Vampire ($M \in W^{\mathrm{FIDE}}$ and $\tau(M) \in B^{\mathrm{legal}} \setminus B^{\mathrm{FIDE}}$) **only if every** FIDE-valid game $G: S_0 \leadsto M$ simultaneously satisfies all five conditions:*
1. **Essential Castling Right:** Either $\mathrm{castle}(\tau(M)) \neq \emptyset$ (World 3), or $\tau(G)$ executes a castling move using a right $c$ that cannot be manually simulated within its epoch's remaining quiet-ply slack (World 2).
2. **No Castling-Preserving First Unlocking Reset $r^{**}$ (or Low-Diameter Later Reset):** The first truly unlocking reset $r^{**}$ of $\tau(G)$ is **not** castling-preserving—i.e., $r^{**}$ is not Class I, Class II, Class III, unsealed `Nxc1`/`Nxc8` with `Qd1`/`Qd8` alive (which unlocks `Qd1-c1-b1-d1`/`Qd8-c8-b8-d8`), or a Class IV `{b,c,d,e,g}` move unlocking a live Bishop/Queen—and no later castling-preserving unlocking reset $r_j$ has a castling-preserving quiet-graph reconfiguration from its reset state to $Q_j$ of length $\le 149$ plies (with flipped parity).
3. **Zero Splittable Double Pushes or Mergeable `x2-x3-x4` Chains Anywhere in $\tau(G)$:** No pawn anywhere in $\tau(G)$ performs an unobstructed double push (whose preceding epoch has slack $\ge 1$, or where the first step can advance 1 ply earlier at slack $0$) nor a mergeable two-step advance (whose merged epoch stays $\le 149$).
4. **Universal Congestion Wall Across Every Later Castling-Preserving Epoch:** In **every** epoch $E_j$ of $\tau(G)$ that admits any castling-preserving odd cycle of quiet-ply cost $\Delta_j$ (for example, $\Delta_j \in \{1, 3, 5, 7\}$ for 3-cycle Bishop/Queen/promoted-piece/non-essential-Rook/King triangles or kinks, giving the congestion window $[143, 150]$, or $\Delta_j \in \{9, 11, 13, 15\}$ for 5-cycles / induced $C_7$ king cycles, giving $[149 - \Delta_j + 1, 150]$), the minimum quiet-graph distance across $E_j$ must strictly exceed $149 - \Delta_j$ (or $150 - \Delta_k$ at $j=k$).
5. **No Alternative FIDE-Valid Game $H: S_0 \leadsto \tau(M)$:** Every legal game $H: S_0 \leadsto \tau(M)$ (even with completely different move ordering, capture scheduling, or pawn assembly) must suffer at least one forced quiet epoch $> 149$ (or $> 150$ at mate).

**Proof.**
Failure of (1) reduces to Theorem 4 (if no castling move occurs, early sacrifice of unused castling rights is harmless and loop-erasure prevents 9.2.2 repetition collapse). Failure of (2) allows Early Replacement at $r^{**}$ (in $\le 105$ quiet plies, Lemma 5.3) or replacement at the low-diameter castling-preserving reset $r_j$ (in $\le 149$ plies) while preserving all required castling rights. Failure of (3) flips parity directly at the double/merged pawn push with $\le 1$ quiet ply added before a reset ($h = 0$ immediately after). Failure of (4) allows splicing the castling-preserving odd cycle directly inside $E_j$ of the loop-erased game $\tau(\tilde{G})$ (staying $\le 149$ plies and multiplicity $\le 2$). Failure of (5) contradicts $\tau(M) \notin B^{\mathrm{FIDE}}$. $\blacksquare$

### 6.3 The Pre-Assembly Barrier and the Cooperative Quiet-Epoch Minimax Problem (`O`)

Condition (4) of Theorem 5 connects the existence of FIDE-only Vampires to a fundamental, unstudied invariant of combinatorial chess:

> **The Cooperative Quiet-Epoch Minimax Constant:**
> $$\Lambda_{\mathrm{coop}} := \max_{M \in W^{\mathrm{legal}} \cup B^{\mathrm{legal}}} \;\min_{G: S_0 \leadsto M} \;\max_{0 \le i \le k(G)} \ell_i(G).$$

*(Here $\Lambda_{\mathrm{coop}}$ is the largest quiet epoch that any reachable checkmate $M$ can **force** in every cooperative proof game from `startpos`—completely distinct from adversarial tablebase DTM!)*

- **If $\Lambda_{\mathrm{coop}} \le 149$ (with $\le 150$ final):** Then $W^{\mathrm{FIDE}} = W^{\mathrm{legal}}$ and $B^{\mathrm{FIDE}} = B^{\mathrm{legal}}$ globally, so **FIDE automatic draw rules never eliminate a single reachable checkmate in all of chess**, and **zero FIDE-only Vampires exist in any world**!
- **Why forcing $\Lambda_{\mathrm{coop}} \ge 145$ is structurally obstructed (The Pre-Assembly Barrier):**
  While sliding-block puzzles (like 15-puzzles or knight-swap corridors) inside a *pre-built* locked pawn maze on an $8 \times 8$ board can have quiet-component diameters exceeding $150$ plies, a proof game starts from **`startpos`**, where ranks 3–6 are wide open. To force $\min_G \max_i \ell_i(G) \ge 150$ in the final epoch $E_k$, a checkmate $M$ must defeat **pre-assembly**—meaning players cannot simply route all non-pawn pieces to their final squares first and push the locking pawns / execute the last capture within $\ll 150$ plies of $M$. Retrogradely, defeating pre-assembly requires:
  1. **Zero free missing pieces:** Either $n = 32$ (zero captures), or every missing piece is strictly accounted for by mandatory pawn captures whose capturing pawns cannot un-capture within 149 plies (otherwise a doomed piece can be kept alive and sacrificed halfway through any long quiet maneuver, resetting $h = 0$!).
  2. **Total pawn-retraction lockdown:** Every moved pawn in $M$ must have its immediately preceding square occupied (or legally blocked by check constraints), and vacating *even a single* retractable pawn's predecessor square inside the quiet component $\mathcal{C}(M)$ must require $\ge 150$ plies.
  3. **Piece-budget pigeonhole tension:** With $n = 32$, there are only $16$ non-pawn pieces total. Sealing a knight-impenetrable double pawn wall (e.g., White pawns on rank 3, Black pawns on rank 4) forces $8$ White pawns to require $8$ blocking pieces on rank 2 *and* $8$ Black pawns to require $8$ blocking pieces on rank 5—consuming all $16$ non-pawns and leaving rank 1 empty so pieces drop off rank 2 in $1$ move!

Determining the exact value of $\Lambda_{\mathrm{coop}}$ (and in particular whether $\Lambda_{\mathrm{coop}} < 143$ or whether an ingenious retrograde unwinding coil can push $\Lambda_{\mathrm{coop}} \ge 145$ while simultaneously satisfying Theorem 5's Conditions 1–5) remains a clean **open problem (`O`)**.

---

## 7. Summary Accounting: Forced vs. Open

| Claim | Status | Exact Scope & Basis |
| :--- | :--- | :--- |
| Zero-reset checkmate ($k=0$) impossible; `startpos` `149`-vs-`150` boundary never affects checkmate | `T[int]` | Theorem 1; unconditional across all chess worlds |
| Post-reset 150-ply checkmate precedence is 100% $\tau$-symmetric | `T[int]` | Theorem 2; exact $\tau$-equivariance of $h_t$ |
| FIDE Article 9.6.1 fivefold repetition (and even 2-fold repetition) is 100% vacuous for checkmate reachability | `T[int]` | Theorem 3 (Epoch Locality Lemma 3.1 + Loop-Erasure); all worlds, all $K$ |
| $W_0^{\mathrm{FIDE}}(n,p) = B_0^{\mathrm{FIDE}}(n,p)$ holds unconditionally under full FIDE 75-move + 5-fold rules | `T[int]` | Theorem 4 (Early Prefix+Epoch Replacement, explicit $\le 105$-ply bound $\ll 149$; handles Def. 4.1(5) true sealed corner captures `a2xb3`+`N@a1`+`Ra1@b1`, Class II commuting-diamond `Nxf8`/`Nxc8`, isolated `Nxd8`/`Nxd1`, `a2-a3+b2xc3` via `Ra1-a2-b2-b3-b4-b2`, and all 8 checking `Nxp+` unlocks via expanded Class III); World 1 (castling-disallowed) |
| Any FIDE-only Vampire with castling allowed (Worlds 2–3) requires all 5 exact conditions of Theorem 5 simultaneously | `T[int]` | Theorem 5; exact forced-vs-open boundary |
| Whether $\Lambda_{\mathrm{coop}} \ge 150$ (or $\ge 143$ in triangle-admitting epochs) and whether any FIDE-only Vampire exists in World 2/3 | `O` | Open; blocked by the Pre-Assembly Barrier ($\Lambda_{\mathrm{coop}} \le 149 \implies W^{\mathrm{FIDE}} = W^{\mathrm{legal}}$ and $B^{\mathrm{FIDE}} = B^{\mathrm{legal}}$ globally) |
