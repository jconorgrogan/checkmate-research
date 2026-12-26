# Castling-Vampire Necessary Conditions & Jammed-Band Structural Theory (M3)

**Role:** M3 — Castling-Vampire Necessary Conditions & Jammed-Band Theorist  
**Regime:** 100% Pure Mathematics (Zero Computation)  
**Target:** Necessary conditions on every castling-vampire checkmate position $M$ and every legal game $G: s_0 \to M$ in the legal chess move graph $\mathcal{G}$ (FIDE move legality, castling, promotion, en passant enforced; automatic draws omitted).

---

## Executive Summary & Epistemic Status Ledger

A **vampire** is a checkmate state $M \in \text{Reach}(s_0)$ such that its color-flipped, rank-reflected twin $\tau(M)$ satisfies $\tau(M) \notin \text{Reach}(s_0)$ (equivalently, $M \notin \text{Reach}(s_0^B)$, where $s_0^B := \tau(s_0)$ is `startpos` with Black to move).

To maintain zero paraphrase drift, every result below is strictly tagged:
- **`[T]`** — Unconditionally proved theorem (0 gaps, verified coordinate-by-coordinate).
- **`[T-cond]`** — Proved conditional on explicitly stated mid-game splicing / non-interference hypotheses.
- **`[C/Audited]`** — Imported signed-off top-down / no-castling closures (`W(32)=B(32)`, `W(31)=B(31)`, `W(30)=B(30)`, `W(29,0..10)=B`, `W(28,0..5)=B`, `W(27,0..1)=B`, and universal no-castling `W_0(n,p)=B_0(n,p)`, read as $\tau$-invariance / zero vampires in those classes).
- **`[X]`** — Refuted naive conjecture (with explicit counterexample / mechanism).
- **`[O]`** — Exact open mathematical gap isolated for the swarm pincer.

### Headline Results

1. **Exact `(n, p)` Allowed Vampire Window (`[T]` + `[C/Audited]`):**
   Combining the audited top-down closures, universal no-castling (`cr(M) ≠ ∅`), the Untouched-File Bound $p \ge \max(0, 4n - 112)$, and our exact minimum-piece / maximum-pawn floors per castling orbit, a vampire $M$ can reside ONLY in **302** of the 351 kinematically reachable $(n, p)$ cells (and ONLY **249** cells for four-right `{K, Q, k, q}` vampires):
   - $n \le 3$: **impossible** (`[T]`).
   - $n = 4$: **only `(4, 0)`**, and **only** for single-right tags $|\text{cr}(M)| = 1$ (`[T]`).
   - $n = 5..18$: $0 \le p \le n - 3$ (tightened by $p \le n - 2 - r(\text{cr})$, and for all two-side castling tags, $n \ge F(\text{cr}) + 2$ with $p \le 1$ at $n = F(\text{cr}) + 2$) (`[T]`).
   - $n = 19..26$: $0 \le p \le 16$.
   - $n = 27$: $p \in \{2..16\}$; $n = 28$: $p \in \{6..16\}$; $n = 29$: $p \in \{11..16\}$ (with $p = 11, 12$ forcing $\ge 2, 1$ promotions respectively); $n \ge 30$: **closed**.

2. **Castling-Right Lattice Monotonicity & Refutation of Capture-Only Descent (`[T]`, `[X]`):**
   - The 15 non-empty castling subsets split into **9 $\tau$-orbits** (3 self-dual, 6 dual pairs).
   - **Downward Reachability / Upward Unreachability Monotonicity (`[T]`):** Using explicit 8-ply `startpos` rook-strippers, $\text{Reach}(s_0, (x, S)) \implies \text{Reach}(s_0, (x, S'))$ for all $S' \subseteq S$. Hence **four-right vampires are strictly easier to keep parity-locked on a fixed board** than single-right vampires, and every vampire $(x, S)$ descends to a **minimal vampire** $(x, S_{\min})$ ($S_{\min} \neq \emptyset$) where stripping any single right $r \in S_{\min}$ destroys the vampire.
   - **Refutation (`[X]`):** Lost castling rights in a parity-locked game do **NOT** have to be lost only by capturing corner rooks on `{a1, h1, a8, h8}`! There are **four** distinct parity-locked loss mechanisms (`[T]`): **(L1)** home-square rook capture (1 capture), **(L2)** bipartite rook-cage excursion inside `{a1, b1}` / `{b1, a1, a2}` (**0 captures!**), **(L3')** 1-capture rank-1/8 king cage (`{e8, d8}` with `Bc8` intact or `{e8, f8}` with `Ng8` intact), and **(L4)** pawnless castling (`O-O` after `Bf` capture = 1 capture; `O-O-O` after `Bc, Qd` capture = 2 captures). Moreover, `(L4)` hits the **Post-Castling King-Triangle Trap** (`[T]`): any subsequent opening of `f7/g7/h7` after `O-O` (or `a7/b7/c7/d7` after `O-O-O`) immediately creates a King odd cycle.

3. **Unconditional Opening Cage & `f`-Pawn Castling Lock (`[T]`):**
   - **No Move-1 Double Push (`[T]`):** Neither $w_1$ nor $b_1$ can be a 2-square pawn push.
   - **Move-1 `{a, f, h}`-Only Cage (`[T]`):** Every vampire game MUST satisfy
     $$w_1 \in \{\text{Na3, Nc3, Nf3, Nh3, a3, f3, h3}\}, \qquad b_1 \in \{\text{Na6, Nc6, Nf6, Nh6, a6, f6, h6}\}.$$
   - **Move-1 `f`-Pawn Castling-Lock Theorem (`[T]`):** Contrary to casual intuition, `f2-f3` does **NOT** trap `Ke1` in `{e1, f2}` — `f2` connects diagonally to `e3`, exposing the **7-move King odd cycle** `Ke1-f2-e3-d3-e4-e3-f2-e1`! Therefore, if $w_1 = \text{f3}$, White MUST either retain $\{K, Q\} \cap \text{cr}(M) \neq \emptyset$ or castle in $G$ (and symmetrically for $b_1 = \text{f6}$, proved with collision-free 15-ply witnesses against all 7 surviving $w_1$, including `Nf3` and `Nc3`).

4. **Mid-Game Cage Anatomy, Order-Reversal Collapse, & Pawn-Capture Parity Switch (`[T-cond]`):**
   - Locally, the **`{f3, h3} -> g3` Fianchetto Lock** traps `Bf1` in the 2-square bipartite cage `{f1, g2}`, and `{a3, Nc3} -> b3` traps `Bc1` in `{c1, b2}` (whereas `f2-f3` + `e2-e3` unconditionally cascades `Qd1` into `f2 -> g3-h4` or `{e2, f2, g2}` unless `Qd1` is pre-captured or both knights are permanently frozen on `d3, g3`).
   - However, **Order-Reversal Splicing** (`h3 <-> g3` via a passenger knight) collapses the Fianchetto and Knight-Plug locks unless the blocking move was tactically forced prior to `g3`/`b3`.
   - **Pawn-Capture Parity Switch:** Capturing a rank-2/7 pawn with a surviving knight flips parity via 1-step advance (`x7-x6`, $\Delta b = +1, \Delta w = 0$). If the capturing knight dies immediately on `x7`, `x7-x6` suffers a **double-cancellation** ($\Delta b = +1, \Delta w = +1 \implies 0 \pmod 2$), resolved by the same-color 2-step advance `x7-x5` ($\Delta b = +1, \Delta w = 0$).
   - **Exact Bottleneck at `(29, 11..16)` and `(28, 6..16)`:** Explicit coordinate dissections of the tightest smothered-mate foils at `(30, 16)` and `(29, 14)` show how knight-check geometry (`c7, g7, d6, f6` check `Ke8`; `e7` does not), the 2-knight mobile budget, order-reversal, and forced promotions ($q_{\min} = \max(0, n - p - 16)$) crush naive vampire constructions.

---

## 1. Formal Foundations & The Frozen-Pawn Parity Invariant

### 1.1 Legal Move Graph and Tempo-Inversion Equivalence

Let $\mathcal{G} = (V, E)$ be the directed legal chess move graph. Each state $v = (B, \text{stm}, \text{cr}, \text{ep})$ records board placement $B$, side to move $\text{stm} \in \{W, B\}$, castling rights $\text{cr} \subseteq \{K, Q, k, q\}$, and en passant target square $\text{ep}$. Let $s_0$ be `startpos` (`stm = W`, `cr = {K, Q, k, q}`, `ep = ∅`).

Define the color-flip and rank-reflection map $\tau: V \to V$ by swapping White $\leftrightarrow$ Black, reflecting ranks $r \mapsto 9 - r$ (fixing files `a..h`), flipping $\text{stm}$, swapping $K \leftrightarrow k$ and $Q \leftrightarrow q$, and reflecting `ep`.

**Lemma 0.0 (Exact Tempo-Inversion Criterion) `[T]`.**
1. $\tau$ is an involutive graph automorphism of $\mathcal{G}$ preserving checkmate, piece count $n$, pawn count $p$, and $|\text{cr}|$.
2. $s_0^B := \tau(s_0)$ has the identical board, castling rights `{K, Q, k, q}`, and `ep = ∅` as $s_0$, with $\text{stm}(s_0^B) = B$.
3. A reachable checkmate $M \in \text{Reach}(s_0)$ is a **vampire** if and only if $M \notin \text{Reach}(s_0^B)$.
4. Any two paths $G: s_0 \to M$ (with $w$ White moves, $b$ Black moves) and $G^*: s_0^B \to M$ (with $w^*$ White moves, $b^*$ Black moves) satisfy
   $$(b^* - b) - (w^* - w) = +1 \implies (b^* - b) + (w^* - w) \equiv 1 \pmod 2.$$

*Proof.* Immediate from $\tau^2 = \text{id}$ and alternation of $\text{stm}$: from $s_0$, $w - b = \mathbf{1}[\text{stm}(M)=B]$; from $s_0^B$, $b^* - w^* = \mathbf{1}[\text{stm}(M)=W] = 1 - \mathbf{1}[\text{stm}(M)=B]$. Adding yields $(b^* - b) - (w^* - w) = 1$. $\blacksquare$

### 1.2 The Frozen-Pawn Subgraph $H_0$ and Why `startpos` Cannot Flip Tempo

Assign each square $(f, r) \in \{1..8\}^2$ (`a=1..h=8`) its color $c(f, r) := (f + r) \bmod 2$ (`0` = dark, `1` = light; e.g., `a1` dark, `e1` dark, `d1` light, `e8` light, `d8` dark).

**Theorem 0.1 (Square-Color Parity Invariant of $H_0$) `[T]`.**
Let $H_0 \subset \mathcal{G}$ be the subgraph of all states reachable without moving or capturing any of the 16 pawns and without capturing any piece (arbitrary castling-right losses permitted). Define $\Phi_W(v) := \sum_{x \in W(v)} c(\text{sq}(x)) \bmod 2$ and $\Phi_B(v) := \sum_{x \in B(v)} c(\text{sq}(x)) \bmod 2$.
1. In $H_0$, the 8 pieces `{Bc1, Qd1, Ke1, Bf1, Bc8, Qd8, Ke8, Bf8}` have zero legal moves.
2. The 4 rooks are confined to pairwise disjoint 2-square horizontal cages `{a1, b1}`, `{g1, h1}`, `{a8, b8}`, `{g8, h8}` (each isomorphic to $K_2$, alternating square color on every move).
3. The 4 knights change square color on every legal move.
4. Consequently, EVERY White move in $H_0$ flips $\Phi_W$ (preserving $\Phi_B$), and EVERY Black move in $H_0$ flips $\Phi_B$ (preserving $\Phi_W$).
5. Hence $(B_{\text{start}}, B, S, \emptyset)$ is **UNREACHABLE** from $s_0$ inside $H_0$ for **every** castling subset $S \subseteq \{K, Q, k, q\}$ (even $S = \emptyset$!). Moreover, $H_0$ contains **zero checkmates**.

*Proof.* Every starting piece on `c1, d1, e1, f1` is walled behind the rank-2 pawns and adjacent home pieces; symmetrically on rank 8. Even if `Nb1` vacates `b1`, `Ra1` can only toggle `a1 ↔ b1` (changing color); similarly for `Rh1, Ra8, Rh8`. Every knight move changes `(f+r) mod 2` by $\pm 1 \pm 2 \equiv 1 \pmod 2$. Returning to $B_{\text{start}}$ forces $\Phi_W(v) = \Phi_W(s_0)$ and $\Phi_B(v) = \Phi_B(s_0)$, hence $w \equiv 0 \pmod 2$ and $b \equiv 0 \pmod 2$, contradicting $w = b + 1$ (required for `stm = B` from $s_0$). Finally, in $H_0$ only knights can check `Ke8` `(5,8)`; its 4 knight-check squares are `c7, g7` (occupied by Black pawns, unreachable without capturing a pawn) and `d6, f6` (each attacked by two Black pawns `c7/e7` or `e7/g7`, neither pinned since no White slider can move). Thus no checkmate exists in $H_0$. $\blacksquare$

### 1.3 Exact Single-Piece Odd-Cycle Criteria

**Theorem 0.2 (Fixed-Board Piece Triangulation Criteria) `[T]`.**
Holding all other pieces fixed, the legal single-piece move graph on safe unobstructed squares contains an odd cycle (hence enables a single-side parity flip when paired with an opponent 2-move shuttle) if and only if:
- **Knight (`N`):** **Never** (the 64-square knight graph is bipartite by square color).
- **Rook (`R`):** Iff some unobstructed rank segment or file segment contains $\ge 3$ squares ($K_3$, e.g., `Ra1-a2-a3-a1`). *(Rank segments and file segments have a bipartite intersection graph, so a union of 2-square segments never creates an odd cycle; e.g., the 4-square box `{a1, b1, b2, a2}` is $C_4$, bipartite.)*
- **Bishop (`B`):** Iff some unobstructed diagonal segment contains $\ge 3$ squares ($K_3$, e.g., `Bc1-b2-a3-c1`). *(NE–SW and NW–SE diagonals have a bipartite intersection graph.)*
- **Queen (`Q`):** Iff some unobstructed line (rank, file, or diagonal) has $\ge 3$ squares, OR some 3 accessible squares form a right-isosceles L-triple (e.g., `c2-b1-b2`, mutually queen-adjacent).
- **King (`K`):** Iff the unobstructed safe-square subgraph is non-bipartite (e.g., contains 3 squares of a $2 \times 2$ block, such as `{e3, d3, e4}` or `{e8, d8, e7}`, or an odd cycle around an obstacle). Note that a 1D straight path of kings (e.g., `{a8..h8}`) is bipartite regardless of length!

*Proof.* A graph is bipartite iff it has no odd cycle. For Rook/Bishop, each maximal unobstructed line segment induces a clique $K_m$; if every segment has $m \le 2$, the graph is a subgraph of the square-color bipartite graph (for Rook: orthogonal steps flip $(f+r)\bmod 2$; for Bishop: diagonals partition into $f-r = \text{const}$ vs $f+r = \text{const}$ and any 2-square step on a diagonal flips $\lfloor (f+r)/2 \rfloor$ or $(f \bmod 2)$ cleanly—more simply, in the 2-coloring of any same-color sublattice by $(f \bmod 2)$, every 1-step diagonal move flips $f \bmod 2$!). Hence a Rook or Bishop restricted to 1-step segments strictly flips a $\mathbb{Z}/2\mathbb{Z}$ coordinate (`(f+r) mod 2` for `R`, `f mod 2` for `B`) on every move and cannot have any odd cycle! Conversely, any 3-square collinear segment gives a $K_3$ triangle. For Queen and King, the characterization is tautological. $\blacksquare$

---

## 2. Exact Piece-Count & Pawn-Count Window $(n, p)$

Let $n \in \{2..32\}$ be total pieces, $p \in \{0..16\}$ total pawns, $c = 32 - n$ total captures, and $m = 16 - p$ missing pawns (captured pawns $c_p$ + promoted pawns $q$, so $m = c_p + q$).

### 2.1 Universal Kinematic & Castling-Floor Bounds

**Theorem 1.1 (Untouched-File Pawn Floor) `[T]`.**
Every reachable chess position $(n, p)$ satisfies:
$$p \ge \max\bigl(0,\; 16 - 4(32 - n)\bigr) = \max(0,\; 4n - 112).$$

*Proof.* Label the 16 original pawns $W_f, B_f$ ($f \in \{a..h\}$). On any file $f$ where neither $W_f$ nor $B_f$ ever captures off file $f$ or is captured, both remain permanently on file $f$ with $\text{rank}(W_f) < \text{rank}(B_f)$, preventing either from promoting. Each of the $c = 32 - n$ captures touches at most 2 pawns (at most 1 capturer + 1 captured piece), hence touches at most 2 files. Therefore at least $\max(0, 8 - 2c)$ files remain untouched, leaving at least $2\max(0, 8 - 2c) = \max(0, 16 - 4c)$ surviving pawns. $\blacksquare$

**Theorem 1.2 (Castling Non-Pawn Floor & Minimum Piece Count by Orbit) `[T]`.**
By universal no-castling `W_0(n, p) = B_0(n, p)` `[C/Audited]`, every vampire satisfies $\text{cr}(M) \neq \emptyset$. Let $F(\text{cr})$ be the number of frozen home pieces forced by $\text{cr}$, and let $r(\text{cr}) \in \{1, 2, 3, 4\}$ be the number of frozen home rooks ($r(\text{cr}) = |\text{cr}|$). Then every checkmate $M$ with castling tag $\text{cr} \neq \emptyset$ obeys:
1. **Universal pawn ceiling:** $p \le n - 2 - r(\text{cr}) \le n - 3$.
2. **Exact minimum piece count $n_{\min}(\text{cr})$ and minimum-layer pawn ceiling:**
   - **Single-right orbits (`{K}`, `{Q}`, `{k}`, `{q}`):** $F = 2$, **$n_{\min} = 4$**, and at $n = 4$ ONLY **$p = 0$** is checkmate-feasible (`(4, 1)` has zero checkmates). At $n = 5$, $p \in \{0, 1, 2\}$ are ALL checkmate-feasible!
   - **Same-side pair (`{K, Q}`, `{k, q}`):** $F = 3$, **$n_{\min} = 5$**, and at $n = 5$ ONLY **$p = 0$** is checkmate-feasible (`(5, 1)` has zero checkmates).
   - **Two-side pair (`{K, k}`, `{Q, q}`, `{K, q}`, `{Q, k}`):** $F = 4$, **$n_{\min} = 6$**, and at $n = 6$ ONLY **$p \in \{0, 1\}$** (`(6, 2)` has zero checkmates).
   - **Size-3 orbits (`{K, Q, k}`, `{K, Q, q}`, `{K, k, q}`, `{Q, k, q}`):** $F = 5$, **$n_{\min} = 7$**, and at $n = 7$ ONLY **$p \in \{0, 1\}$** (`(7, 2)` has zero checkmates).
   - **Four-right orbit (`{K, Q, k, q}`):** $F = 6$, **$n_{\min} = 8$**, and at $n = 8$ ONLY **$p \in \{0, 1\}$** (`(8, 2)` has zero checkmates).

*Proof.*
- **Case $n = 3$, $|\text{cr}| \ge 1$:** W.l.o.g. White has frozen `Ke1, Rh1` (or `Ra1`) and Black has bare `K_B`. Neither frozen piece can make the checkmating last move, and bare `K_B` cannot checkmate. Thus $n \ge 4$.
- **Case `(4, 1)`, `cr = {K}` (or `{Q}`):** Pieces are `Ke1, Rh1, K_B` plus 1 pawn $P$.
  - If $P$ is Black: `Ke1` has 5 empty neighbors `{d1, d2, e2, f2, f1}`. `K_B` (non-adjacent to `Ke1`) can cover at most 3 of `{d2, e2, f2}`, while $P$ attacks at most 2 squares (`e1` + at most 1 of `{d1, f1}` if on `d2/f2`), leaving at least one of `{d1, f1}` unguarded.
  - If $P$ is White: `Ke1, Rh1` cannot move on the last ply, so $P$ delivers mate. `Rh1` only controls file `h` and rank `1` (blocked past `e1`), and `Ke1` only controls `{d1, d2, e2, f2, f1}`. No placement of $K_B$ lets $P$ check $K_B$ while keeping $P$ defended and covering all of $K_B$'s flight squares (if $K_B$ is on `h`-file or `g1`, `Rh1` would already be checking $K_B$ before $P$'s move since no piece shields `Rh1`; if $K_B$ is on `g2..g8`, `Ke1` cannot defend $P$ on `f`- or `h`-file except `f2`, where `g3` has flight squares `f4, g4, h4` or `h3` is open). Mirror holds for `{Q}`.
  - Tightness at `(4, 0)`: `Ke1, Rh1` vs `Ke3, Qd3xe2#` (from `Ke1, Rh1, Ng3` vs `Ke3, Qd3`, White plays `Ng3-e2`, then Black plays `Qd3xe2#` capturing White's last movable piece on the mating ply; `Qe2` is defended by `Ke3`, covers `d1, f1, d2, f2`, and `Rh1` cannot capture `e2`).
  - Tightness at `(5, 2)` for `{K}`: White `Ke1, Rh1` vs Black `Ke3, Pe2, Pc3xd2#` (from `Ke1, Rh1, Nb3` vs `Ke3, Pc3, Pe2`, White plays `Nb3-d2`, then Black plays `c3xd2#` capturing White's last movable piece on the checkmating ply; `Pd2` checks `Ke1`, `Pe2` covers `d1, f1`, `Ke3` defends `d2, e2` and covers `f2`).
- **Case `{K, Q}`:** $F = 3$ (`Ke1, Ra1, Rh1`) + `K_B` = 4 pieces; zero White movable pieces at $n = 4$, so $n \ge 5$. At `(5, 1)`: 1 Black pawn + `K_B` still fails to cover both `d1, f1` against `Ke1`; 1 White pawn + frozen `Ke1, Ra1, Rh1` cannot mate `K_B` because `Ra1, Rh1` only control `a`-file, `h`-file, and rank 1 (blocked by `Ke1`) and cannot shield themselves before mate. Tightness at `(5, 0)`: `Ke1, Ra1, Rh1` vs `Ke3, Qd3xe2#` (same `Ng3-e2 Qd3xe2#` sequence; neither `Ra1` nor `Rh1` attacks `e2`).
- **All two-side tags (`F ∈ {4, 5, 6}`):** Both kings sit on `e1, e8`, and all frozen rooks sit on `{a1, h1, a8, h8}`. Every frozen piece of White is disjoint from Black's $3 \times 2$ king neighborhood `{d8, e8, f8, d7, e7, f7}` (and symmetrically for Black vs `{d1, e1, f1, d2, e2, f2}`). No single extra piece can solo-mate an unblocked king on `e8` (5 empty neighbors), forcing at least **2** extra pieces: $n \ge F(\text{cr}) + 2$. Moreover, 2 pawns attack at most 4 squares total and cannot simultaneously give check to `e8` and cover all 5 flight squares `{d8, f8, d7, e7, f7}` (nor can 1 defending pawn + 1 attacking pawn), ruling out $p = 2$ at $n = F(\text{cr}) + 2$. Tightness for $p \in \{0, 1\}$ (capturing Black's last movable piece `Nc6-e7` on the mating ply): for $p = 0$, `Qc5xe7#` supported by `Qf6` (neither `Qf6` nor `Qc5` checks `Ke8` beforehand); for $p = 1$, `Qf6xe7#` supported by `Pd6` (`Pd6` defends `e7`, `Qe7` covers `d8, f8, d7, f7`). $\blacksquare$

### 2.2 Complete Allowed `(n, p)` Vampire Map

Combining Theorem 1.1, Theorem 1.2, and `[C/Audited]` (`n = 32, 31, 30` closed; `(29, 0..10)`, `(28, 0..5)`, `(27, 0..1)` closed), the **exact unconditionally surviving `(n, p)` region** is:

| Piece count $n$ | Captures $c$ | Kinematically reachable $p$ | Audited closures | **Surviving vampire $p$ window** | Surviving cells | Forced promotions $q_{\min} = \max(0, n - p - 16)$ |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| `32` | 0 | `16` | All (`W(32)=B`) | **NONE** | 0 | — |
| `31` | 1 | `12..16` | All (`W(31)=B`) | **NONE** | 0 | — |
| `30` | 2 | `8..16` | All (`W(30)=B`) | **NONE** | 0 | — |
| **`29`** | **3** | `4..16` | `0..10` closed | **`11..16`** | **6** | `p=11`: $q \ge 2$; `p=12`: $q \ge 1$; `p=13..16`: $q \ge 0$ |
| **`28`** | **4** | `0..16` | `0..5` closed | **`6..16`** | **11** | `p=6..11`: $q \ge 12 - p \in \{1..6\}$; `p=12..16`: $q \ge 0$ |
| **`27`** | **5** | `0..16` | `0..1` closed | **`2..16`** | **15** | `p=2..10`: $q \ge 11 - p \in \{1..9\}$; `p=11..16`: $q \ge 0$ |
| **`19..26`** | `6..13` | `0..16` | `cr = ∅` only | **`0..16`** | **136** | $p \le n - 17 \implies q \ge n - p - 16 \ge 1$ |
| **`6..18`** | `14..26` | `0..n-2` | `cr = ∅` only | **`0..n-3`** *(stricter for $|\text{cr}| \ge 2$)* | **130** | `0` (for all $n \le 18$, $n - p - 16$ can be $\le 0$; at $n=18, p=0,1$: $q \ge 2, 1$; at $n=17, p=0$: $q \ge 1$) |
| **`5`** | `27` | `0..3` | `cr = ∅` only | **`0..2`** (`{K}/{Q}`); **`0`** (`{K,Q}`) | **3** | `0` |
| **`4`** | `28` | `0..2` | `cr = ∅` only | **`0`** (`{K}/{Q}` ONLY) | **1** | `0` |
| **`2..3`** | `29..30` | `0..n-2` | `cr = ∅` only | **NONE** | **0** | — |
| **TOTAL** | — | **351 cells** | 49 eliminated | **Exact allowed region** | **302 cells** | (**249 cells** for `{K, Q, k, q}`!) |

*(Exact count verification: $351$ reachable cells minus $19$ eliminated in $n \in [2,18]$ by $\text{cr} \neq \emptyset$ and `(4,1)`, minus $2+6+7+15 = 30$ top-down audited closures in $n \in [27,32]$, yields $351 - 49 = 302$ cells. For `{K, Q, k, q}`, $n \ge 8$, $p \le n - 6$, and `(8,2)` impossible leaves $2 + (4 + \dots + 16) + 5\cdot 17 + 15 + 11 + 6 = 2 + 130 + 85 + 32 = 249$ cells.)*

---

## 3. Castling-Right Lattice Analysis (All 15 Non-Empty Subsets)

### 3.1 Exact $\tau$-Orbit Classification

Because the board is NOT file-symmetric (`Qd1` vs `Bf1`, `O-O` spans 2 squares vs `O-O-O` spanning 3), `K` and `Q` are inequivalent. The 15 non-empty subsets of `{K, Q, k, q}` partition into **9 distinct $\tau$-orbits**: 3 self-dual orbits and 6 dual pairs.

| Orbit # | Representative $S$ | $\tau$-Dual $\tau(S)$ | $|S|$ | Frozen home pieces | $F(S)$ | $n_{\min}(S)$ | $p_{\max}$ at $n_{\min}$ | Unfrozen kings / rooks |
| :---: | :--- | :--- | :---: | :--- | :---: | :---: | :---: | :--- |
| **O1** | `{K, Q, k, q}` | *self-dual* | 4 | `Ke1, Ra1, Rh1, Ke8, Ra8, Rh8` | 6 | **8** | 1 | none |
| **O2** | `{K, Q, k}` | `{K, k, q}` | 3 | `Ke1, Ra1, Rh1, Ke8, Rh8` | 5 | **7** | 1 | `Ra8` |
| **O3** | `{K, Q, q}` | `{Q, k, q}` | 3 | `Ke1, Ra1, Rh1, Ke8, Ra8` | 5 | **7** | 1 | `Rh8` |
| **O4** | `{K, k}` | *self-dual* | 2 | `Ke1, Rh1, Ke8, Rh8` | 4 | **6** | 1 | `Ra1, Ra8` |
| **O5** | `{Q, q}` | *self-dual* | 2 | `Ke1, Ra1, Ke8, Ra8` | 4 | **6** | 1 | `Rh1, Rh8` |
| **O6** | `{K, q}` | `{Q, k}` | 2 | `Ke1, Rh1, Ke8, Ra8` | 4 | **6** | 1 | `Ra1, Rh8` |
| **O7** | `{K, Q}` | `{k, q}` | 2 | `Ke1, Ra1, Rh1` | 3 | **5** | 0 | `Ke8, Ra8, Rh8` |
| **O8** | `{K}` | `{k}` | 1 | `Ke1, Rh1` | 2 | **4** | 0 | `Ra1, Ke8, Ra8, Rh8` |
| **O9** | `{Q}` | `{q}` | 1 | `Ke1, Ra1` | 2 | **4** | 0 | `Rh1, Ke8, Ra8, Rh8` |

### 3.2 Startpos Rook-Strippers & Lattice Monotonicity

**Theorem 2.2 (Downward Reachability Monotonicity & Minimal Vampire Decomposition) `[T]`.**
Let $x = (B, \text{stm}, \text{ep})$ be any board/turn/EP tuple and $S' \subseteq S \subseteq \{K, Q, k, q\}$.
1. **Downward Reachability:** $(x, S) \in \text{Reach}(s_0) \implies (x, S') \in \text{Reach}(s_0)$.
2. **Upward Unreachability:** $\tau(x, S') \notin \text{Reach}(s_0) \implies \tau(x, S) \notin \text{Reach}(s_0)$.
3. **Minimal Vampire Descent:** Every vampire $(x, S)$ contains at least one non-empty subset $S_{\min} \subseteq S$ such that $(x, S_{\min})$ is STILL a vampire on the identical board $x$, while for EVERY $r \in S_{\min}$, $(x, S_{\min} \setminus \{r\})$ is NOT a vampire (i.e. $(x, S_{\min} \setminus \{r\}) \in \text{Reach}(s_0^B)$).
4. **Rook-Uniqueness Witness for Dual-Right Minimal Vampires:** If $\{K, Q\} \subseteq S_{\min}$, then dropping $Q$ keeps `Ke1` and `Rh1` frozen (since $K \in S_{\min} \setminus \{Q\}$) and unlocks **ONLY `Ra1`**. Consequently, in some legal game $s_0^B \to (x, S_{\min} \setminus \{Q\})$, `Ra1` MUST escape its bipartite cage `{b1, a1, a2}` into a 3-square collinear line (`{a1, a2, a3}` or `{a1, b1, c1}`, etc.) to flip parity and return to `a1`! Symmetrically for `Rh1` (dropping $K$), `Ra8` (dropping $q$), and `Rh8` (dropping $k$).

*Proof.*
For (1), define the four 8-ply `startpos` rook-strippers, each beginning and ending at `(B_start, W, *, ∅)` while revoking exactly one castling right:
- Strip `Q`: `1. Nc3 Na6 2. Rb1 Nb8 3. Ra1 Na6 4. Nb1 Nb8`.
- Strip `K`: `1. Nf3 Na6 2. Rg1 Nb8 3. Rh1 Na6 4. Ng1 Nb8`.
- Strip `q`: `1. Nc3 Nc6 2. Nb1 Rb8 3. Nc3 Ra8 4. Nb1 Nb8`.
- Strip `k`: `1. Nc3 Nf6 2. Nb1 Rg8 3. Nc3 Rh8 4. Nb1 Ng8`.

Applying the strippers for each $r \in S \setminus S'$ reaches $(B_{\text{start}}, W, S', \emptyset)$ in $8|S \setminus S'|$ plies. Now append any legal game $G: s_0 \to (x, S)$. Because every right in $S$ survives at the end of $G$, NO move in $G$ ever executes a castling move using any right in $S$ (in particular, none in $S \setminus S'$: remember `O-O` consumes both `K, Q` and `O-O-O` consumes both `K, Q`, so if either `K` or `Q` is in $S$, White never castled in $G$!). Therefore every move of $G$ remains 100% legal from $(B_{\text{start}}, W, S', \emptyset)$, and the final castling rights are $S \cap S' = S'$, yielding $(x, S') \in \text{Reach}(s_0)$.

Statement (2) is the contrapositive of (1) applied to $\tau(x, S')$ and $\tau(x, S)$ (using $\tau(S') \subseteq \tau(S)$). Statement (3) follows because $(x, \emptyset)$ is never a vampire (`W_0 = B_0` `[C/Audited]`), so a minimal subset $S_{\min} \subseteq S$ preserving $\tau(x, S_{\min}) \notin \text{Reach}(s_0)$ must be non-empty. Statement (4) follows immediately because retaining $K$ fixes `Ke1` and `Rh1` on `e1, h1` for the entire game $s_0^B \to (x, S_{\min} \setminus \{Q\})$, leaving `Ra1` as the sole newly unlocked piece; by Theorem 0.2, `Ra1` can only change parity by reaching a 3-square collinear segment. $\blacksquare$

### 3.3 Refutation of Home-Square-Capture-Only Descent & Exact 4-Way Classification

**Refutation `[X]`:** It is **FALSE** that a parity-locked game losing a castling right $r \notin \text{cr}(M)$ must lose $r$ ONLY via capturing the corner rook on `{a1, h1, a8, h8}` without moving it first.

**Theorem 2.1 (Complete 4-Way Classification of Parity-Locked Castling-Right Losses) `[T]`.**
In a game $G: s_0 \to M$ where no piece executes a parity-flipping odd cycle, a lost castling right $r \notin \text{cr}(M)$ can arise via **four** distinct parity-locked mechanisms:

1. **(L1) Home-Square Rook Capture (`1 capture`, `0` rook moves):** A corner rook is captured on `{a1, h1, a8, h8}` by an enemy knight (e.g., `Nb8-a6-c5-b3-xa1`) without ever moving. No triangle is created; the partner king may stay frozen.
2. **(L2) Bipartite Rook-Cage Excursion (`0 captures`!):** After `Nb1` moves, `Ra1` moves inside `{a1, b1}` (or `{b1, a1, a2}` after `a2-a3`, a path $P_3$ — still strictly bipartite by Theorem 0.2!) and either remains on `b1/a2` or returns to `a1` (`Ra1-b1-a1`). This revokes `Q` with **zero captures and zero parity leak**. *(Crucial hazard: if `b2` later vacates while `Q` is lost, `Ra1-b1` gains the 3-square `b`-file triangle `{b1, b2, b3}`; symmetrically `Rh1-g1` gains `{g1, g2, g3}` if `g2` vacates!)*
3. **(L3') 1-Capture Rank-1/8 King Cage (`1 capture`, revokes BOTH rights of one side):**
   - Note that stepping `Ke8` onto `f7` after `f7-f6` is **NOT** a bipartite cage (`f7` connects to `e6, g6`, triggering the 7-move King odd cycle of Theorem 1.4 below unless both `e6` and `g6` are permanently blocked/attacked!).
   - Genuine 1-capture bipartite King cages on rank 8 (mirror on rank 1) are:
     - Capture `Qd8` on `d8` (by White knight from `c6/e6`) while `Bc8` stays on `c8` and `d7, e7, f7` stay frozen $\implies$ `Ke8` is confined to `{e8, d8}` ($K_2$, bipartite!).
     - Capture `Bf8` on `f8` (by White knight from `e6/g6`) while `Ng8` stays on `g8` (blocking `Rh8`!) and `d7, e7, f7` stay frozen $\implies$ `Ke8` is confined to `{e8, f8}` ($K_2$, bipartite!). *(Warning: if `Ng8` leaves `g8` while `f8` is empty and `k` is lost, `Rh8` immediately gains the 3-move triangle `{h8, g8, f8}` unless `Rh8` was already captured on `h8` or Black plays pawnless `O-O`!)*
4. **(L4) Pawnless Castling (`1 capture` for `O-O`; `2 captures` for `O-O-O`):**
   - Enemy knights capture `Bf8` on `f8` (for `O-O`, 1 capture) or `Bc8, Qd8` on `c8, d8` (for `O-O-O`, 2 captures) without moving a single pawn; the side then plays `O-O` (`Kg8, Rf8`) or `O-O-O` (`Kc8, Rd8`).
   - On the 1D rank-8 corridor with all rank-7 pawns frozen, `{Kg8, Rf8}` CANNOT be reached without `O-O` (king and rook cannot pass each other in 1D), and after `O-O`, `Kg8` is confined to `{g8, h8}` ($K_2$) and `Rf8` to `{e8, f8}` ($K_2$) — both bipartite! Similarly after `O-O-O`, `Kc8` has `{a8, b8, c8}` ($P_3$) and `Rd8` has `{d8, e8}` ($K_2$).

**Theorem 4.2 (Post-Castling King-Triangle Trap on `(L4)`) `[T]`.**
- After pawnless `O-O` (`Kg8, Rf8`, `h8` empty): opening `h7` immediately creates the 3-move King triangle `{g8, h8, h7}`; opening `g7` creates `{g8, h8, g7}`; opening `f7` before `O-O` exposes the 4-move manual alternative `Ke8-f7, Rh8-g8, Rg8-f8, Kf7-g8` (parity shift $4 - 1 = 3$, odd!), while opening `f7` after `O-O` exposes the 7-move King cycle `Kg8-f7-e6-d6-d5-e6-f7-g8`. Keeping `f7, g7, h7` all frozen leaves `Kg8` unmateable by knights alone (with flight square `h8`).
- After pawnless `O-O-O` (`Kc8, Rd8`, `a8, b8` empty): opening `a7`, `b7`, or `c7` immediately creates a 3-move King triangle (`{b8, a8, a7}`, `{c8, b8, b7}`, `{c8, b8, c7}`), and opening `d7` exposes `Kc8-d7-e6-...`. Keeping `a7..d7` frozen leaves `Kc8` unmateable by knights alone (with flight square `b8`). $\blacksquare$

### 3.4 Single-Right (`{K}`, `{Q}`) vs. Four-Right (`{K, Q, k, q}`) Vampires

Theorem 2.2 resolves the directional comparison cleanly:
- **On any fixed board $x$ where all 6 king/rook home squares are occupied, four-right `{K, Q, k, q}` is STRICTLY EASIER to be a vampire than single-right `{K}` or `{Q}`**, because every missing castling right enlarges $\text{Reach}(s_0^B, (x, S))$!
  - Specifically, if both `Ke1` and `Ke8` sit next to a latent King triangle (e.g., `{e1, d1, e2}` and `{e8, d8, e7}`), a `{K, k}` or `{K, Q, k, q}` vampire can survive where `{K}`-only fails (because dropping `k` unlocks `Ke8`).
- **Can `{K}`-only vampires STILL exist?** Mathematically, Theorem 2.2 + Theorem 2.1 leave **two** non-excluded regimes for a `{K}`-only vampire:
  - **Regime A (Inherited / Rook-Stripped):** `Ke8` never moved (and stays locked even when `k, q` are absent — i.e., `Ke8` has no reachable King triangle!), while `Ra1, Ra8, Rh8` are stripped via `(L2)` rook-cage toggles at `startpos`. Every such board $x$ is ALREADY a `{K, Q, k, q}` vampire too!
  - **Regime B (Intrinsic `{K}`-only):** Impossible at `{K, Q, k, q}` because at least one of `{Ra1, Ra8, Rh8}` was captured via `(L1)` or ended displaced on `{b1, a2, b8, a7, g8, h7}`, OR `Ke8` moved via `(L3')` / `(L4)`. Every `(L1)/(L3')/(L4)` move consumes captures from $c = 32 - n$, while `(L4)` runs straight into Theorem 4.2.

---

## 4. Opening Cage, Pawn-Lock & Slider-Cage Anatomy

### 4.1 Unconditional Opening Theorems (Zero Splicing Gaps)

**Lemma 1.1 (Universal Move-1 Commutation) `[T]`.**
For every legal game $G: s_0 \xrightarrow{w_1} v_1 \xrightarrow{b_1} v_2 \to \dots \to M$, the sequence `0... b_1 1. w_1` from $s_0^B$ is ALWAYS legal and reaches $\bar{v}_2 = (\text{board}(v_2), B, \{K, Q, k, q\}, \emptyset)$ (no legal EP capture exists at $v_2$ or $\bar{v}_2$).

*Proof.* Every legal $w_1$ operates solely within ranks 1–4; every legal $b_1$ operates solely within ranks 5–8. Origin, transit, destination, and attack squares on kings (`e1` vs `e8`) are 100% disjoint, and neither side has any pawn on its 5th rank to execute EP. $\blacksquare$

**Theorem 1.2 (No Move-1 Double Pawn Push) `[T]`.**
In EVERY legal game $G: s_0 \to M$ reaching a vampire $M$, neither $w_1$ nor $b_1$ can be a 2-square pawn push.

*Proof.* Since the shortest checkmate in chess has length 4 plies, $L(G) \ge 4$, so $v_1 \neq M$ and $v_2 \neq M$, and no EP capture is legal at $v_1$ or $v_2$.
- If $w_1 = x2\text{-}x4$ ($x \in \{a..h\}$): from $s_0^B$, play `0... Nf6 1. x3 Ng8 2. x4` (4 plies, ranks 1–4 disjoint from `f6, g8`). This reaches the exact board, `cr = {K, Q, k, q}`, and `stm = B` of $v_1$ with identical legal continuations; appending $v_1 \to \dots \to M$ yields $s_0^B \to M$.
- If $b_1 = y7\text{-}y5$ ($y \in \{a..h\}$): from $s_0^B$, play `0... y6 1. w_1 y5` (3 plies, ranks 1–4 disjoint from `y6, y5`). This reaches the exact board, `cr`, and `stm = W` of $v_2$; appending $v_2 \to \dots \to M$ yields $s_0^B \to M$. $\blacksquare$

**Theorem 1.3 (Move-1 `{a, f, h}`-Only Opening Cage) `[T]`.**
In EVERY legal game $G: s_0 \to M$ reaching a vampire $M$:
$$w_1 \in \{\text{Na3, Nc3, Nf3, Nh3, a3, f3, h3}\}, \qquad b_1 \in \{\text{Na6, Nc6, Nf6, Nh6, a6, f6, h6}\}.$$

*Proof.* By Theorem 1.2, only 1-step pawn pushes and knight moves survive.
- **Exclusion of $w_1 \in \{\text{b3, c3, d3, e3, g3}\}$:** Each immediately unlocks a 3-move non-king, non-rook slider triangle on ranks 1–3, giving an explicit 8-ply path from $s_0^B$ to $v_1$ (preserving `{K, Q, k, q}`, `stm = B`, zero checks, disjoint from Black's knight shuttle):
  - `b3`: `0... Nh6 1. b3 Ng8 2. Bb2 Nh6 3. Ba3 Ng8 4. Bc1` (`Bb2, Ba3` miss `Ke8` `(5,8)` and `h6, g8`).
  - `c3`: `0... Nh6 1. c3 Ng8 2. Qc2 Nh6 3. Qb3 Ng8 4. Qd1`.
  - `d3`: `0... Na6 1. d3 Nb8 2. Bd2 Na6 3. Be3 Nb8 4. Bc1`.
  - `e3`: `0... Nh6 1. e3 Ng8 2. Be2 Nh6 3. Bd3 Ng8 4. Bf1`.
  - `g3`: `0... Na6 1. g3 Nb8 2. Bg2 Na6 3. Bh3 Nb8 4. Bf1`.
- **Exclusion of $b_1 \in \{\text{b6, c6, d6, e6, g6}\}$ (given surviving $w_1$):** By Lemma 1.1, `0... b_1 1. w_1` reaches $\bar{v}_2$ (`stm = B`). Execute the 5-ply sequence $T_B(1), S_W(1), T_B(2), S_W(2), T_B(3)$ (7 plies total from $s_0^B$, reaching $v_2$ with `stm = W`, `cr = {K, Q, k, q}`), where:
  - White's 2-move shuttle $S_W$ on ranks 1–3 is `Ng1-f3-g1` if $w_1 \in \{\text{a3, Na3, Nc3}\}$, and `Nb1-c3-b1` if $w_1 \in \{\text{f3, h3, Nf3, Nh3}\}$.
  - Black's 3-move slider triangle $T_B$ on ranks 6–8 is `Bc8-b7-a6-c8` (`b6`), `Qd8-c7-b6-d8` (`c6`), `Bc8-d7-e6-c8` (`d6`), `Bf8-e7-d6-f8` (`e6`), or `Bf8-g7-h6-f8` (`g6`). By exact `(f, r)` coordinates, every intermediate square of $T_B$ has $f \pm r$ disjoint from `Ke1` `(5,1)` ($f+r = 6, f-r = 4$) and lies on ranks 6–8, completely disjoint from $S_W$ and $w_1$ on ranks 1–3. $\blacksquare$

**Theorem 1.4 (Move-1 `f`-Pawn Castling-Lock Theorem) `[T]`.**
Let $G: s_0 \to M$ be any game reaching a vampire $M$.
1. If $w_1 = \text{f3}$, then EITHER $\{K, Q\} \cap \text{cr}(M) \neq \emptyset$ OR White executes a castling move (`O-O`/`O-O-O`) during $G$.
2. If $b_1 = \text{f6}$, then EITHER $\{k, q\} \cap \text{cr}(M) \neq \emptyset$ OR Black executes a castling move (`O-O`/`O-O-O`) during $G$.

*Proof.* Notice that `f2` `(6,2)` is diagonally adjacent to `e3` `(5,3)`, opening the 7-move King odd cycle `e1-f2-e3-d3-e4-e3-f2-e1` (using triangle `{e3, d3, e4}`), and `f7` `(6,7)` opens `e8-f7-e6-d6-d5-e6-f7-e8` (triangle `{e6, d6, d5}`) and `e8-f7-e6-d6-e5-e6-f7-e8` (triangle `{e6, d6, e5}`).
1. Suppose $w_1 = \text{f3}$, $\{K, Q\} \cap \text{cr}(M) = \emptyset$, and White never castles in $G$. From $s_0^B$, play the 16-ply sequence:
   `0... Na6 1. f3 Nb8 2. Kf2 Na6 3. Ke3 Nb8 4. Kd3 Na6 5. Ke4 Nb8 6. Ke3 Na6 7. Kf2 Nb8 8. Ke1`.
   Check attacks: `Na6` `(1,6)` attacks `{b8, c7, c5, b4}`, `Nb8` attacks `{a6, c6, d7}`, rank-7 pawns attack rank 6 only — ZERO overlap with `{e1, f2, e3, d3, e4}`. After `8. Ke1` (16 plies = even), the state is `(board(v_1), B, {k, q}, ∅)`. Appending $v_1 \to \dots \to M$ (which never uses White castling and ends with $K, Q \notin \text{cr}(M)$) yields a legal game $s_0^B \to M$.
2. Suppose $b_1 = \text{f6}$, $w_1 \in \{\text{Na3, Nc3, Nf3, Nh3, a3, f3, h3}\}$, $\{k, q\} \cap \text{cr}(M) = \emptyset$, and Black never castles in $G$. From $s_0^B$, play `0... f6 1. w_1` (2 plies $\to \bar{v}_2$), then execute Black's 7-move King cycle paired with 3 repetitions (6 plies) of a disjoint White knight shuttle $S_W$ (15 plies total $\to (board(v_2), W, \{K, Q\}, \emptyset)$):
   - If $w_1 \neq \text{Nc3}$: Black plays `Ke8-f7-e6-d6-d5-e6-f7-e8` (note `Nf3` attacks `e5, g5`, NOT `d5, d6, e6, f7`!). White uses $S_W = \text{Ng1-h3-g1}$ for $w_1 \in \{\text{a3, Na3}\}$ (`Nh3` attacks `{g5, f4, f2, g1}`) and $S_W = \text{Nb1-a3-b1}$ for $w_1 \in \{\text{f3, h3, Nf3, Nh3}\}$ (`Na3` attacks `{b5, c4, c2, b1}`).
   - If $w_1 = \text{Nc3}$ (`Nc3` attacks `d5`, NOT `e5`!): Black plays `Ke8-f7-e6-d6-e5-e6-f7-e8`, and White uses $S_W = \text{Ng1-h3-g1}$ (disjoint from `{f7, e6, d6, e5}`).
   Appending $v_2 \to \dots \to M$ yields a legal game $s_0^B \to M$. $\blacksquare$

### 4.2 Complete 8-File Mid-Game Unlock Table & Local Blocking Loopholes

Beyond Move 1, moving or vacating any home pawn $x2$ (mirror $x7$) has the following exact unlock anatomy:

| File | 1-step `x2-x3` immediate unlock | 2-step `x2-x4` or `1+1` | Exact local blocking loophole (to trap sliders in bipartite cages) |
| :---: | :--- | :--- | :--- |
| **`a`** | `Ra1` on `{a1, a2}` (with `Nb1` out: `{b1, a1, a2}` = $P_3$, **bipartite**!) | Split/merge + `Ra1` triangle `{a1, a2, a3}` (if $Q \notin \text{cr}$) | Safe at `a3` unconditionally (no slider unlocked). |
| **`b`** | `Bc1` on `{c1, b2, a3}` (**3-move `B` triangle**) AND `{b2, c3, d4...}` (**5-move `B` cycle**) | Same + split/merge + `Ra1-b1` on `{b1, b2, b3}` | **Knight-Plug Loophole:** play `a2-a3` AND park `Nc3` permanently on `c3` BEFORE `b2-b3` (`Bc1` trapped in `{c1, b2}`), OR pre-capture `Bc1` on `c1`! |
| **`c`** | `Qd1` on `{d1, c2, b3, a4}` (**3-move `Q` triangle**) AND `{c2, d3, e4...}` (**5-move `Q` cycle**) | Same + split/merge | Must permanently block BOTH `b3` AND `d3` (AND keep `b2` or `b1` occupied, else `{c2, b1, b2}` is a `Q` triangle!), OR pre-capture `Qd1` on `d1`. |
| **`d`** | `Bc1` on `{c1, d2, e3...}` (**3-move `B` triangle**) + `Qd1` on `{d2, c3, b4}` & `{d2, e3, f4}` | Same + `Qd1` on `{d1, d2, d3}` + `Ke1` on `d2` | Must permanently block BOTH `c3` AND `e3`, OR pre-capture BOTH `Bc1, Qd1`. |
| **`e`** | **DOUBLE:** `Bf1` on `{f1, e2, d3...}` AND `Qd1` on `{d1, e2, f3...}` | Same + `Ke1` on `{e1, e2, e3, d3}` | **Cascade Collapse `[T]`:** Even if `f3` is plugged by `f2-f3` AND `d3` by `Nd3`, `f2` is now empty so `Qd1` escapes via `Qd1-e2-f2-g3-h4-f2-e2-d1` (7-move cycle) if `g2` stayed, or `Qd1-e2-f2-g2-e2-d1` (`{e2, f2, g2}` collinear triple!) if `g2-g3` was played! Only blocking `d3` AND `g3` (freezing BOTH knights) or pre-capturing `Qd1` stops it! |
| **`f`** | `Ke1` on `e1-f2-e3-d3-e4-e3-f2-e1` (**7-move `K` cycle**, blocked ONLY if $K$ or $Q$ intact or White castles!) | Split/merge + `Ke1` on `{e1, f2, f3, e3}` | Safe at `f3` ONLY while `Ke1` is locked by `K` or `Q` (or `e3, g3` permanently blocked/attacked). |
| **`g`** | `Bf1` on `{f1, g2, h3}` (**3-move `B` triangle**) AND `{g2, f3, e4...}` (**5-move `B` cycle**) | Same + split/merge + `Rh1-g1` on `{g1, g2, g3}` | **Fianchetto Lock:** play BOTH `f2-f3` AND `h2-h3` BEFORE `g2-g3` $\implies$ `Bf1` is strictly trapped in `{f1, g2}` ($K_2$, bipartite)! |
| **`h`** | `Rh1` on `{h1, h2}` (with `Ng1` out: `{g1, h1, h2}` = $P_3$, **bipartite**!) | Split/merge + `Rh1` triangle `{h1, h2, h3}` (if $K \notin \text{cr}$) | Safe at `h3` unconditionally (no slider unlocked). |

### 4.3 Order-Reversal Collapse of the Fianchetto & Knight-Plug Locks `[T-cond]`

Does the `{f3, h3} -> g3` Fianchetto Lock actually protect a vampire? **Generically NO — because the game $s_0^B \to M$ is NOT obliged to play `h3` before `g3`!**

**Theorem 3.2 (Order-Reversal Splicing of `h3` and `g3`) `[T-cond]`.**
Suppose in $G: s_0 \to M$, White plays `w_j = h2-h3` at move $j$ and `w_k = g2-g3` at move $k > j$ (with `Bf1` still on `f1` at move $j$). Assume:
- **(H1 — Passenger Transport):** Some reversible Black knight passenger `0... Na6` (or `0... Nh6`, or baton handoff) replays $w_1, b_1, \dots, w_{j-1}, b_{j-1}$ in sync from $s_0^B$ without blocking/check collision and can return on move $j$.
- **(H2 — Order Commutation on $[j, k)$):** Replacing `h3` by `g3` during moves $j \dots k-1$ leaves all moves $b_j, w_{j+1}, \dots, b_{k-1}$ legal (i.e., `h3` was not tactically needed to block/attack/vacate `h2` before move $k$, and `g3` was not occupied during moves $j \dots k-1$).

Then $M \in \text{Reach}(s_0^B)$ (so $M$ is **NOT** a vampire)!

*Proof (Exact Ply-Count Verification).*
From $s_0^B$:
1. Play `0... Na6` (`1` Black move, `stm = W`), then replay `w_1, b_1, ..., w_{j-1}, b_{j-1}` in exact sync (`j - 1` White, `j - 1` Black).
2. At move $j$ (`stm = W`, `h3` still empty, `Bf1` on `f1`), replace `w_j = h3, b_j` with the 8-ply block:
   `g3 (W), Nb8 (B), Bg2 (W), Na6 (B), Bh3 (W), Nb8 (B), Bf1 (W), b_j (B)` (`4` White, `4` Black — exact sync restored, `Na6` home, `Bf1` home, `g3` played instead of `h3`!).
3. Replay `w_{j+1}, b_{j+1}, ..., w_{k-1}, b_{k-1}` in exact sync (`k - j - 1` each).
4. At move $k$ (`stm = W`), replace `w_k = g3` with `h3` (`1` White move).
Count total moves: $w^* = (j-1) + 4 + (k-j-1) + 1 = k + 3$, $b^* = 1 + (j-1) + 4 + (k-j-1) = k + 3$. Since $w^* = b^*$, the game starts at $s_0^B$ and ends at `stm = B` with the **exact** state $v_{2k-1}$ (same board, `cr`, `stm`, `ep`)! Appending $v_{2k-1} \to \dots \to M$ yields $s_0^B \to M$. $\blacksquare$

*(Identical order-reversal splicing applies to the `{a3, Nc3} -> b3` Knight-Plug Lock by swapping `a3 <-> b3` or `Nc3 <-> b3`, and to pre-captured slider traps by swapping the pawn move BEFORE the slider's capture!)*

---

## 5. Minimum Captures, Promotion Constraints & Bottleneck Geometry of `(29, 11..16)` and `(28, 6..16)`

### 5.1 Exact Promotion Capacity Formula

Partition the $c = 32 - n$ captures into four types: $k_{pp}$ (pawn takes pawn), $k_{np}$ (non-pawn takes pawn), $k_{pn}$ (pawn takes non-pawn), $k_{nn}$ (non-pawn takes non-pawn), so $c_p = k_{pp} + k_{np}$ and $c_o = k_{pn} + k_{nn}$. Let $c_p^W, c_p^B$ be White/Black pawns captured, and $k_p^W, k_p^B$ captures made by White/Black pawns. Define color file-evacuation counts:
$$E_W := c_p^W + k_p^W, \qquad E_B := c_p^B + k_p^B, \qquad E_W + E_B = 2k_{pp} + k_{np} + k_{pn}.$$

**Theorem 4.1 (Color-Stratified Promotion Capacity) `[T]`.**
Let $q_W, q_B$ be the numbers of White and Black promotions ($q = q_W + q_B$, $m = 16 - p = c_p + q$). Then:
1. $q_W = 0$ if $E_B = 0$, and $q_W \le E_B + k_p^W$ if $E_B \ge 1$.
2. $q_B = 0$ if $E_W = 0$, and $q_B \le E_W + k_p^B$ if $E_W \ge 1$.
3. Summing gives $q \le c_p + 2(k_{pp} + k_{pn})$ and
   $$m = 16 - p \le 4k_{pp} + 2k_{np} + 2k_{pn}.$$
   In particular, if $k_{pp} = k_{np} = k_{pn} = 0$ (all captures non-pawn takes non-pawn), then $m = 0$ ($p = 16$); if $k_{pn} = 1$ alone ($c = 1, c_p = 0$), then $E_B = 0 \implies q_W = 0$ and $m = q_B \le 1$.

*Proof.* A White pawn can promote only on a file from which Black's original pawn has been removed (at most $E_B$ such files). If $E_B = 0$, every file retains a Black pawn blocking rank 8, so $q_W = 0$. If $E_B \ge 1$, every promoting White pawn either never captured (hence started on one of the $\le E_B$ Black-vacated files, contributing $\le E_B$) or made at least one capture (contributing $\le k_p^W$). Symmetry gives (2), and summing gives (3). $\blacksquare$

### 5.2 The Pawn-Capture Parity Switch & The Double-Cancellation Trap

Suppose a Black pawn $P$ on `x7` is captured on `x7` by a White knight $N$ in $G: s_0 \to M$. Compare with advancing `x7-x6` ($\Delta b = +1$) and capturing $P$ on `x6`:
- **Case A ($N$ survives capturing $P$ and continues from $u \to \text{capture} \to v$):** Because knight path parity depends ONLY on endpoints $(u, v)$ (not on whether the intermediate capture occurs on `x7` or `x6`), $\Delta w \equiv 0 \pmod 2$, while `x7-x6` gives $\Delta b = +1 \implies$ **net parity flip $\Delta b - \Delta w \equiv 1 \pmod 2$!**
- **Case B (Double-Cancellation Trap — $N$ dies immediately on the capture square, recaptured by a surviving Black knight $N_B$):**
  - Moving `x7 -> x6` flips the square color of $N$'s death square (`x7` vs `x6`), changing $N$'s parity by $\Delta w = +1$ while $N_B$'s parity stays $0 \pmod 2$! Thus $\Delta b - \Delta w = (+1) - (+1) = 0 \pmod 2$ — **THE PARITY FLIP CANCELS OUT!**
  - **Resolution:** Advance `x7-x5` (2 steps in 1 move: $\Delta b = +1$!) instead of `x7-x6`. Because `x5` has the **EXACT SAME square color** as `x7`, $N$'s death on `x5` gives $\Delta w = 0 \pmod 2$, restoring the net parity flip $\Delta b - \Delta w = (+1) - 0 = 1 \pmod 2$!

### 5.3 Promoting-Pawn Bottleneck (Mandatory at `(29, 11..12)` and `(28, 6..11)`)

Any position with $p < n - 16$ forces at least $q_{\min}(n, p) = n - p - 16 \ge 1$ promotions. Every promoting pawn $P$ faces a **triple parity barrier**:
1. **Rank-2 Exit Barrier:** Leaving rank 2 via `x2-x4` cannot be EP-captured (since $P$ survives to promote!), so splitting `x2-x4` $\to$ `x2-x3` + `x3-x4` flips parity unless `x2-x4` was a forced check interposition (already requiring an active slider!) or `x2-x3` gave check to Black's king on rank 4 (already requiring an active king!). Leaving via `x2-x3` + `x3-x4` similarly merges to `x2-x4` unless `x3` was tactically required between the two moves. Thus, inside a locked cage, a promoting pawn must normally exit rank 2 via a diagonal capture `x2 x y3` (consuming a capture!).
2. **Rank-8 Arrival Barrier:** Promoting on `(f', 8)` requires vacating both `(f', 8)` (impossible on `e8` if $k$ or $q \in \text{cr}$, on `a8` if $q \in \text{cr}$, on `h8` if $k \in \text{cr}$) and `(f', 7)` (unlocking `Bc8, Qd8, Bf8` unless pre-captured!).
3. **Mandatory Promotion Piece Choice:** Promoting to `Q`, `R`, or `B` along the just-cleared file `{(f', 8), (f', 7), (f', 6)}` immediately yields a 3-move slider triangle — EXCEPT in two narrow escape hatches: (i) **underpromotion to Knight (`=N`)**, or (ii) **promoting to `Q/R/B` on the checkmating final ply itself (`...=Q#`, `...=R#`, `...=B#`)**, where the new slider never receives another turn!

### 5.4 Layer-by-Layer Bottleneck Anatomy of `(29, 11..16)` and `(28, 6..16)`

For `n = 29` ($c = 3$ captures), the 6 surviving layers decompose as follows:

| Layer `(n, p)` | $m = 16-p$ | Feasible $(c_p, c_o, q)$ | Dominant Structural Bottleneck |
| :--- | :---: | :--- | :--- |
| **`(29, 16)`** | 0 | `(0, 3, 0)` | All 16 pawns alive, 0 promotions. Only 3 non-pawn captures; Knight-only checkmates fail the 2-knight budget + order-reversal (see Foil 1 below); pawnless castling fails Theorem 4.2. |
| **`(29, 15)`** | 1 | `(1, 2, 0)`, `(0, 3, 1)` | Either 1 captured pawn (hit by Pawn-Capture Parity Switch) + 2 non-pawn captures; or 1 forced promotion with $c_p = 0$ (requires $k_{pn} \ge 1$). |
| **`(29, 14)`** | 2 | `(2, 1, 0)`, `(1, 2, 1)`, `(0, 3, 2)` | Tightest smothered-mate zone (`2` pawns + `1` knight sacrificed — see Foil 2 below, killed by BOTH `g7-g6` switch and `exf6` + `Nxf6#`!). |
| **`(29, 13)`** | 3 | `(3, 0, 0)` .. `(0, 3, 3)` | Note `(3, 0, 0)`: ALL 6 sliders + 4 rooks + 4 knights remain alive! Removing any of `{b7, c7, d7, e7, g7}` immediately unlocks live rank-8 sliders. |
| **`(29, 12)`** | 4 | `(3, 0, 1)` .. `(0, 3, 4)` | **At least 1 promotion forced** ($q \ge 1$): hits Triple Promotion Barrier (§5.3). |
| **`(29, 11)`** | 5 | `(3, 0, 2)` .. `(0, 3, 5)` | **At least 2 promotions forced** ($q \ge 2$); note `(0, 3, 5)` IS kinematically feasible via Theorem 4.1 (`2` White + `1` Black pawn captures of knights $\implies m \le 6$), but must pass the Triple Promotion Barrier twice! |

For `n = 28` ($c = 4$ captures), the 11 surviving layers `p = 6..16` split into:
- **`(28, 12..16)` ($q_{\min} = 0$):** One extra capture over `n = 29` allows, e.g., capturing 2 rank-8 sliders (`Qd8, Bf8`) + 2 pawns, OR stripping 3 corner rooks via `(L1)` + 1 capture. Yet every pawn capture still faces §5.2, every `{b,c,d,e,g}` pawn push still faces §4.3 Order-Reversal, and every pawnless castle faces Theorem 4.2.
- **`(28, 6..11)` ($q_{\min} = 12 - p \in \{1..6\}$ forced promotions):** Increasingly crushed by §5.3 as $q_{\min}$ climbs from 1 (`p=11`) to 6 (`p=6`), explaining why `p = 0..5` ($q_{\min} \ge 7$) already closed top-down.

### 5.5 Two Coordinate-Verified Smothered-Mate Foils (Why Naive `{K, Q, k, q}` Vampires Collapse)

To stress-test our necessary conditions, we constructed the two tightest conceivable `{K, Q, k, q}` smothered-mate vampire candidates and verified why BOTH fail:

1. **Foil 1 — `(30, 16)` Fianchetto-Lock Smothered Mate (`cr = {K, Q, k, q}`, `Ng7#`):**
   - Board: White's `Nb1` died on `f8`, `Ng1` mates on `g7#`; Black's `Bf8` died on `f8`, pawns on `f6, g6, h6`, `Nb8` plugs `f8` (via `b8-c6-e5-f3-g5-h7-f8`), `Ng8` plugs `f7` (via `g8-h6-f7`). Legal checkmate (`Ke8` boxed by `Qd8, Nf8, d7, e7, Nf7`; zero Black attackers on `g7`)!
   - **Parity Trap:** Inside the locked cage, White's knight parity is `(b1:1 + g1:0) -> (f8:0 + g7:0)` = **ODD**, and Black's parity is `3 pawn moves (ODD) + knights (b8:0 + g8:1 -> f8:0 + f7:1 = EVEN)` = **ODD**. Since $w \equiv b \pmod 2$ and `stm = B`, the locked-cage path ONLY reaches $M$ from **`s_0^B`**, NOT from `s_0`!
   - **Why it is NOT a vampire (confirming `W(30)=B(30)`):** Playing `g7-g6` BEFORE `h7-h6` (Theorem 3.2 Order-Reversal) lets `Bf8` execute `Bf8-g7-h6-f8` (+3 Black moves), flipping Black's parity to EVEN and reaching $M$ from $s_0$!

2. **Foil 2 — `(29, 14)` `Nf6#` Smothered Mate (`cr = {K, Q, k, q}`):**
   - Crucial coordinate fact: the 4 knight-check squares to `Ke8` `(5,8)` are **`{c7, g7, d6, f6}`** — **`g7` IS check (`(-2, +1)`), while `e7` is NOT check (`(0, +1)`)!**
   - Consequently, any attempt to build the `(29, 14)` `Nf6#` smothered mate (removing `e7, g7` pawns and plugging `e7` with `Ne7` while keeping `f7, d7, Qd8, Bf8` intact) hits an inescapable double trap:
     - **Path A (Capture `g7` on `g7`):** `Nxg7+` gives check to frozen `Ke8`, forcing immediate recapture and killing White Knight #1. Removing `e7` without leaving `e7` open to `Qd8/Bf8` requires `Nxe7` followed immediately by `Nxe7`, killing White Knight #2 — leaving **ZERO White knights** to deliver `Nf6#`!
     - **Path B (Move `g7-g6` first, then capture on `g6`):** Because `f7` remains on `f7` (`f6` empty until `Nf6#`), playing `g7-g6` (even after `h7-h6`!) **immediately unlocks `Bf8` onto the 7-square diagonal `{g7, f6, e5, d4, c3, b2, a1}`**, creating the 5-move Bishop odd cycle `Bf8-g7-f6-e5-g7-f8`! Moreover, `e7` ALSO admits an independent diagonal-capture parity switch (`Nf6+ exf6 ... Nxf6#`, adding $+1$ Black pawn move while keeping White's death-square color fixed since `f6` `(6,6)` and `e7` `(5,7)` are both dark/even!).
   - Thus `(29, 14)` smothered mates collapse on BOTH the 2-knight check-budget AND two independent parity flips (`Bf8` diagonal + `e7xf6` switch).

---

## 6. Exact Open Mathematical Gaps for the Swarm Pincer `[O]`

To upgrade the conditional obstructions (`§4.3, §5.2, §5.3`) into an **unconditional pure-math proof of zero vampires**, exactly **three sharp mathematical gaps** remain:

1. **Gap G1 (Universal Passenger-Transport Lemma):** Prove (or construct a counterexample game!) that along ANY legal game $G: s_0 \to M$ up to the *first* mid-game parity-breaking event $t^*$ (first non-`{a,f,h}` pawn move, first double push / 1+1 merge, first pawn capture, or first non-bipartite piece unlock), at least one reversible knight passenger (or baton handoff between `Nb8, Ng8`, or symmetrically `Nb1, Ng1` via $\tau$) can reach ply $t^*$ without check/blocking collision — OR classify the exact forced-check knight sequences that block passenger transport.
2. **Gap G2 (Forced-Order / Tactical-Hold Classification):** Determine whether any legal checkmate $M$ can *force* a blocking move (`h7-h6` before `g7-g6`, `Nc3` before `b2-b3`, or a rank-3 pawn hold blocking `x2-x3-x4` $\to$ `x2-x4`) in **EVERY** legal game $s_0 \to M$ (not merely one game $G$), simultaneously blocking order-reversal, pawn-capture parity switches, and double-push splits/merges.
3. **Gap G3 (Mid-Range Piece-Count Pincer `4 <= n <= 29`):** Because low-$n$ checkmates (`n = 4..26`) require $c = 6..28$ captures, proving a **Retrograde Endgame Triangle Theorem** (that any reachable checkmate at low $n$ has an unavoidable late-game slider/king odd cycle spliceable from $s_0^B$ via Gap G1, OR that the minimal-capture budget to strip sliders while avoiding §5.2 Pawn-Capture Parity Switches forces an upper bound $c_{\max}$ on parity-locked games) would close the entire lower half of the 302-cell window from below!
