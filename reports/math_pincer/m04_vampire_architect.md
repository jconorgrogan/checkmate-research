# M4 — Adversarial Vampire Architect: Pure-Math Analysis of Mechanisms 1–3 & Exact Escape-Hatch Lemmas

**Author:** M4 (Adversarial Vampire Architect, Pure-Math Neon Swarm)  
**Constraint Compliance:** 100% pure mathematics (zero computation, zero scripts, every board state and move sequence verified ply-by-ply by hand).

---

## Executive Verdict

**Honest Outcome:** **No checkmate vampire was found across Mechanisms 1–3.** Every adversarial attempt to break $W = B$ (or construct even a single reachable checkmate $M$ whose color-flip mirror $\tau(M)$ is unreachable) failed against sharp, structural **Escape-Hatch Lemmas** that we prove completely below.

Crucially, the adversarial search uncovered **three genuine subtleties** that any rigorous proof of $W = B$ must handle (and proved why naive arguments fail):
1. **Non-checkmate vampires DO exist even with captures** (we construct an explicit 6-ply non-checkmate vampire $P_V$ showing that a captured knight does **not** break global parity when captured by a pawn on a *fixed* square!).
2. **All 6 candidate "self-plugging diagonal captures"** (`b2xa3, c2xb3, g2xh3, b7xa6, c7xb6, g7xh6`) fail to trap their liberated sliders because of **cross-diagonal and orthogonal 3-/5-cycles** (`Bc1-b2-c3-d4-b2-c1`, `Qd1-c2-c3-c4-c2-d1`, `Bf1-g2-f3-e4-g2-f1`).
3. **Our deadliest boundary-vampire candidate (V1)** — starving Black of all reversible moves via fixed-square knight captures `f2xe3, e3xd4` before freeing `Qd1` with `e2-e3` for `Qd1-f3-f7#` — is defeated by **two independent exact escape hatches**: **Pawn-Identity Commutation** (`e2-e3, [Bf1-e2-d3-f1], e3xd4, f2xe3`) and **Direct Path Swap** (`e2xd3, d3-d4, f2xe3`), both verified ply-by-ply below.

Together, **Theorems 0–7** completely close Mechanisms 1, 2, and 3 and isolate the exact remaining technical lemma (**General First-Exit Splicing Lemma**) required to complete a pure-math proof of $W = B$.

---

## 0. Preliminaries & Exact Mirror-Startpos Reduction

Let a chess position $P = (B, \text{stm}, C, \text{ep})$ consist of piece placement $B$, side to move $\text{stm} \in \{W, B\}$, castling rights $C \subseteq \{K, Q, k, q\}$, and legal en passant target square $\text{ep}$. Let $\tau$ denote the color-flip + rank-reflection involution (`1 <-> 8`, files `a..h` fixed, piece colors swapped, $K \leftrightarrow k$, $Q \leftrightarrow q$, $\text{stm}$ flipped, $\text{ep}$ rank reflected `3 <-> 6`).

Denote square coordinates by $(f, r) \in \{1,\dots,8\}^2$ (`a=1..h=8`), and define square color parity by
$$\operatorname{col}(f, r) := (f + r) \bmod 2 \in \{0\text{ (Dark)}, 1\text{ (Light)}\}.$$
Because $(f + (9-r)) \equiv (f + r) + 1 \pmod 2$, $\tau$ flips the color of every square (`a1` Dark $\leftrightarrow$ `a8` Light).

Let $S_W = (\text{startpos}, W, KQkq, \varnothing)$ and $S_B = \tau(S_W) = (\text{startpos}, B, KQkq, \varnothing)$.

### Theorem 0 (Exact Reformulation of Vampires)
Because every legal rule of `8x8` chess (normal moves, captures, castling, double pawn pushes, en passant, promotion, check, checkmate) commutes identically with $\tau$:
$$S_W \xrightarrow{*} \tau(M) \iff \tau(S_W) \xrightarrow{*} \tau(\tau(M)) \iff S_B \xrightarrow{*} M.$$
Thus $M$ is a **vampire** if and only if $M$ is reachable from exactly one of $\{S_W, S_B\}$.

**Remark on En Passant in Checkmates:** In any checkmate position $M$, the side to move has $0$ legal moves, hence under FIDE/legal-EP semantics $\text{ep}(M) = \varnothing$ automatically. Even under pseudo-legal FEN EP semantics (recording $\text{ep}$ whenever the final move is a double push `X2-X4#`), such a mate requires either the enemy king to have entered ranks 4–5 or a slider to deliver discovered mate, both of which already break parity early (see §4).

**Parity Constraint:** In any game from $S_W$ (White moves first) of $W$ White moves and $B$ Black moves:
- Reaching a Black-to-move position requires $W - B = 1$ (odd);
- Reaching a White-to-move position requires $W - B = 0$ (even).

In any game from $S_B$ (Black moves first) of $W'$ White moves and $B'$ Black moves:
- Reaching a Black-to-move position requires $W' - B' = 0$ (even);
- Reaching a White-to-move position requires $W' - B' = -1$ (odd).

Hence, if every legal move sequence from the `startpos` board to $P$ satisfies a fixed invariant $W - B \equiv c \pmod 2$, then $P$ is a **strict parity vampire** (reachable from at most one of $S_W, S_B$).

---

## 1. Warmup Warning: Non-Checkmate Vampires WITH Captures Do Exist!

Before classifying checkmates, we record an exact caveat that disproves the naive claim *"any captured knight destroys knight-parity"*:

> **Refined Knight-Capture Parity Principle:** Capturing a knight destroys parity **only** if the knight can be captured on two squares of *opposite* colors (e.g., by another knight, slider, or king). If the knight is forced to be captured by a pawn on a **unique fixed square** $s$, total knight move parity remains 100% invariant!

**Proof:** White's two knights start on `b1` (Light, $1$) and `g1` (Dark, $0$). If one White knight is captured on a fixed square $s$ and the other ends on $t$, then regardless of which knight died on $s$:
- Assignment 1 (`b1 -> s, g1 -> t`): $(\operatorname{col}(b1)\oplus\operatorname{col}(s)) + (\operatorname{col}(g1)\oplus\operatorname{col}(t)) \equiv 1 + 0 + \operatorname{col}(s) + \operatorname{col}(t) \pmod 2$.
- Assignment 2 (`g1 -> s, b1 -> t`): $(\operatorname{col}(g1)\oplus\operatorname{col}(s)) + (\operatorname{col}(b1)\oplus\operatorname{col}(t)) \equiv 0 + 1 + \operatorname{col}(s) + \operatorname{col}(t) \pmod 2$.
Both assignments yield the **exact same parity**!

### Explicit Hand-Verified Non-Checkmate Vampire $P_V$ (with Capture)
Play from $S_W$: `1. Nc3 Nf6 2. Na4 Ng8 3. Nb6 axb6` (6 plies, **White to move**).
- **Board $P_V$:** White has `Ra1, Bc1, Qd1, Ke1, Bf1, Ng1, Rh1` and pawns `a2..h2` (`Nb1` missing). Black has `ra8, nb8, bc8, qd8, ke8, bf8, ng8, rh8` and pawns `b6, b7..h7` (`a7` on `b6`). Castling: `KQkq`. STM: White.
- **Ply-by-ply verification from $S_W$:** `1. Nb1-c3` (+1,+2), `1... Ng8-f6` (-1,-2), `2. Nc3-a4` (-2,+1), `2... Nf6-g8` (+1,+2), `3. Na4-b6` (+1,+2), `3... a7xb6` (pawn capture). All 6 plies legal, zero checks.
- **Proof $P_V$ is unreachable from $S_B$ (so $\tau(P_V)$ is unreachable from $S_W$):**
  1. `KQkq` locks `Ra1, Ke1, Rh1, ra8, ke8, rh8` to $0$ moves.
  2. All 15 pawns on `{a2..h2, b7..h7}` never moved; hence `Bc1, Qd1, Bf1, bc8, qd8, bf8` were permanently trapped and made $0$ moves.
  3. The Black pawn on `b6` must be `a7`, whose unique legal path `a7 -> b6` is the single capture `a7xb6` ($1$ Black move) of a White piece on `b6` (Dark, $0$).
  4. The only missing White piece is a White knight, so one White knight died on `b6` ($0$) and the other ended on `g1` ($0$). Thus White's total moves satisfy $W \equiv \operatorname{col}(b1) + \operatorname{col}(g1) + \operatorname{col}(b6) + \operatorname{col}(g1) \equiv 1 + 0 + 0 + 0 \equiv 1 \pmod 2$.
  5. Both Black knights ended on `{b8, g8}`, so Black's knight moves satisfy $B_N \equiv 0 \pmod 2$, giving total Black moves $B = B_N + 1 \equiv 1 \pmod 2$.
  6. Therefore every legal history to $P_V$ has $W - B \equiv 1 - 1 \equiv 0 \pmod 2$, contradicting $W - B = -1$ required to reach White-to-move from $S_B$. $\blacksquare$

This proves that fixed-square pawn captures of knights **genuinely belong** inside the strictly parity-locked subspace! We now analyze that entire extended subspace completely.

---

## 2. Mechanisms 1 & 2: The Exact Strictly Parity-Locked Subspace $\mathcal{L}$ & No-Parity-Locked-Checkmate Theorem

Define the **10 slider-blocking pawns**
$$\mathcal{S} := \{b2, c2, d2, e2, g2,\; b7, c7, d7, e7, g7\}$$
and the **6 non-slider-blocking pawns**
$$\mathcal{N} := \{a2, f2, h2,\; a7, f7, h7\}.$$

### Lemma 1 (Zero-Exception 5-File Slider-Liberation Lemma)
From `startpos` (ranks 3–6 initially empty), if **any** pawn $p \in \mathcal{S}$ vacates its starting square by **any** legal mechanism (single push, double push, capture left, capture right, or being captured), then the slider immediately behind $p$ gains an odd-length closed walk (length $3$ or length $5$) returning to its starting square without affecting `KQkq`, using only empty squares on ranks 1–4 (White) or 5–8 (Black).

**Exhaustive Case-by-Case Proof (White side; Black side by $\tau$):**
1. **`b2` vacates:**
   - If `a3` is empty (`b2-b3`, `b2-b4`, `b2xc3`, or `b2` captured): `Bc1 -> b2 -> a3 -> c1` (**3-cycle** on `c1-b2-a3`).
   - If `a3` is plugged by `b2xa3`: `Bc1 -> b2 -> c3 -> d4 -> b2 -> c1` (**5-cycle** using the perpendicular diagonal `b2-c3-d4`, all empty!).
2. **`c2` vacates:**
   - If `b3` is empty (`c2-c3`, `c2-c4`, `c2xd3`, or `c2` captured): `Qd1 -> c2 -> b3 -> d1` (**3-cycle** on `d1-c2-b3`).
   - If `b3` is plugged by `c2xb3`: `Qd1 -> c2 -> c3 -> c4 -> c2 -> d1` (**5-cycle** using the orthogonal `c`-file `c2-c3-c4`, all empty!).
3. **`d2` vacates:**
   - If `e3` is empty (`d2-d3`, `d2-d4`, `d2xc3`, or `d2` captured): `Bc1 -> d2 -> e3 -> c1` (**3-cycle** on `c1-d2-e3`).
   - If `e3` is plugged by `d2xe3`: `Qd1 -> d2 -> d3 -> d1` (**3-cycle** on the `d`-file `d1-d2-d3`, all empty!).
4. **`e2` vacates:**
   - If `d3` is empty (`e2-e3`, `e2-e4`, `e2xf3`, or `e2` captured): `Bf1 -> e2 -> d3 -> f1` (**3-cycle** on `f1-e2-d3`).
   - If `d3` is plugged by `e2xd3`: `Qd1 -> e2 -> f3 -> d1` (**3-cycle** on `d1-e2-f3`, all empty!).
5. **`g2` vacates:**
   - If `h3` is empty (`g2-g3`, `g2-g4`, `g2xf3`, or `g2` captured): `Bf1 -> g2 -> h3 -> f1` (**3-cycle** on `f1-g2-h3`).
   - If `h3` is plugged by `g2xh3`: `Bf1 -> g2 -> f3 -> e4 -> g2 -> f1` (**5-cycle** using the perpendicular diagonal `g2-f3-e4`, all empty!).

*(Note: No second pawn can "pre-plug" these rank-3/4 squares to prevent the odd cycle, because in the alternate game from $S_B$ we simply vacate $p \in \mathcal{S}$ first while ranks 3–6 are completely open — unless $p$'s landing square is temporarily occupied by an adjacent pawn, which is completely resolved by Lemma 6 below.)* $\blacksquare$

### Lemma 2 (Missing-Pawn & Pawn-Knight Commutation Lemmas)
- **(Lemma 2a — Missing Pawn Toggle):** If any pawn $p$ is missing in $M$ (captured), then in an alternate game $p$ can first advance 1 square (`X2-X3` or `X7-X6`) before being captured on rank 3/6 instead of rank 2/7. If captured by a surviving knight (whose endpoint is fixed), this keeps the capturer's knight-move parity unchanged while adding $+1$ pawn move to $p$'s owner, flipping $W - B \pmod 2$ (and if $p \in \mathcal{S}$, also triggering Lemma 1!). If captured by a pawn (`d6xc7`), moving `c7-c6` commutes `d5-d6, d6xc7` to `d5xc6, c6-c7`.
- **(Lemma 2b — Double-Push Split):** Any pawn advancing $\ge 2$ ranks via a straight push from its starting rank (`X2-X4` vs `X2-X3-X4`) flips its own move count by $+1 \pmod 2$.
- **(Lemma 2c — Pawn-Knight Commutation):** If any pawn makes at least $1$ vertical single push and at least $1$ diagonal capture of an enemy knight, then inside the $2 \times 2$ sub-grid containing the consecutive `(push, capture)` or `(capture, push)` pair, replacing
  $$(f, r) \to (f, r+1) \xrightarrow{\times N} (f\pm 1, r+2) \quad \text{with} \quad (f, r) \xrightarrow{\times N} (f\pm 1, r+1) \to (f\pm 1, r+2)$$
  keeps the pawn's move count and endpoint identical, while flipping the square color of the captured enemy knight from $\operatorname{col}(f\pm 1, r+2)$ to $\operatorname{col}(f\pm 1, r+1) = 1 - \operatorname{col}(f\pm 1, r+2)$, thereby flipping the enemy's total knight-move parity mod 2. (The intermediate squares on ranks 3–6 are empty at `startpos`, so there are zero boundary obstructions.) $\blacksquare$

### Lemma 3 (Square-Color Bound on Pure-Diagonal Chains in $\mathcal{N}$)
Suppose all 10 pawns in $\mathcal{S}$ remain untouched on ranks 2 and 7, and no pawn in $\mathcal{N} = \{a2, f2, h2, a7, f7, h7\}$ makes a double push, gets captured after a free push, or combines a vertical push with a knight capture (Lemma 2). Then every moved pawn in $\mathcal{N}$ is either:
- pushed exactly 1 square straight (`a3, f3, h3, a6, f6, h6`), OR
- moved solely along diagonal captures (preserving square color at every step!).

Checking the starting square colors of $\mathcal{N}$:
- White: `a2` (Light, $1$), `f2` (Dark, $0$), `h2` (Dark, $0$).
- Black: `a7` (Dark, $0$), `f7` (Light, $1$), `h7` (Light, $1$).

Since each side has only $2$ knights that can enter ranks 3–6 without breaking parity:
1. A pure-diagonal pawn from `f2` or `h2` (Dark) can capture at most Black's $2$ knights (reaching rank 4: e.g., `f2xe3, e3xd4` or `h2xg3, g3xf4`); it can **never** capture a pure-diagonal pawn from `f7` or `h7` (Light, opposite color!), and Black's Dark `a7` pawn would need $3$ captures (`b6, c5, d4`) to meet `f2`, exceeding White's $2$ knights.
2. The **only** inter-color pure-diagonal meeting occurs on Light squares between White's `a2` (`a2xb3, b3xc4`) and Black's `f7` (`f7xe6, e6xd5`):
   - Either White plays `c4xd5` (killing `f7` on `d5`), exhausting **all 4 knights**, leaving White's `a2` pawn on `d5` (which may advance one final step `d5-d6` with fixed knight capture colors `{b3, c4}` since `d5` is the maximum rank `f7` can reach — still blocked on `d6` by `d7`, attacking only `c7, e7`, never `d8/e8`!); OR
   - Black plays `d5xc4` (killing `a2` on `c4`), exhausting **all 4 knights**, leaving Black's `f7` pawn on `c4` (which may advance `c4-c3`, attacking only `b2, d2`, never `d1/e1`!).

In **all** cases, no pawn in $\mathcal{L}$ can ever reach rank 7 (White) or rank 2 (Black), nor attack `{e8, d8, e1, d1}`. $\blacksquare$

### Lemma 4 (Open-Center King 5-/7-Cycle & Rook 3-Cycle Lemmas)
1. **King Escape Odd Cycle:** If Black's `f7` pawn vacates `f7` and Black does **not** retain `k` or `q` castling rights (so `ke8` is allowed to move), then `ke8` immediately acquires an odd closed walk on initially empty rank-5/6/7 squares:
   - If `f6` is empty (`f7xe6` or `f7xg6` or `f7` captured): `Ke8 -> f7 -> g6 -> f6 -> f7 -> e8` (**5-cycle**, or `Ke8 -> f7 -> e6 -> f6 -> f7 -> e8` if `g6` is occupied).
   - If `f6` is occupied (`f7-f6`): `Ke8 -> f7 -> e6 -> d6 -> e5 -> e6 -> f7 -> e8` (**7-cycle**; every step has Chebyshev distance $1$, and `f7, e6, d6, e5` are all empty!).
   *(Symmetric for White's `Ke1` via `f2`.)*
2. **Rook Escape 3-Cycle:**
   - If `a2` vacates `a2` (other than `a2-a3`, which leaves `Ra1` in the bipartite tree `{a2, a1, b1}`) and `Q` castling right is lost, `Ra1` gains `Ra1 -> a2 -> a3 -> a1` (**3-cycle**).
   - If `Bc1` is missing (and `Q` lost) or `Bf1` is missing (and `K` lost), stepping `Nb1`/`Ng1` out immediately yields `Ra1 -> b1 -> c1 -> a1` or `Rh1 -> g1 -> f1 -> h1` (**3-cycle**). (Even if `Q` is retained while `Bc1` is missing, `Qd1` gains `Qd1 -> c1 -> b1 -> d1` once `Nb1` steps out!)
   - If `O-O` is played (losing `KQ`), immediately after `O-O` White has `Kg1-h1`, `Rf1-e1-g1-f1` (**3-cycle**!), `Kh1-g1` (total $2$ king moves + $3$ rook moves = $+5 \equiv 1 \pmod 2$). $\blacksquare$

### Theorem 5 (Complete No-Knight-Cage / No-Parity-Locked-Checkmate Theorem)
Define the **extended strictly parity-locked subspace $\mathcal{L}$** to consist of all histories using only:
- arbitrary moves of the 4 knights (with any knight capture occurring only on a fixed square of a pure-diagonal pawn in $\mathcal{N}$);
- single pushes `{a2-a3, f2-f3, h2-h3, a7-a6, f7-f6, h7-h6}` (with `Ke1` locked by `K`/`Q` if `f2` vacates, and `ke8` locked by `k`/`q` if `f7` vacates);
- pure-diagonal fixed-square captures by $\mathcal{N}$ (Lemma 3);
- bipartite rook toggles on `{a1, b1, a2}` / `{h1, g1, h2}` (and Black mirrors);
- captures of completely paralyzed sliders (`Qd1, Bf1, qd8, bf8`) on their starting squares (keeping `K`/`k` intact if `Bf1`/`bf8` is captured, so `Rh1`/`rh8` stays locked; and never capturing `Bc1`/`bc8` while `Qd1`/`qd8` or `Ra1`/`ra8` can move onto `c1`/`c8`);
- bipartite king toggles on `{e1, d1}` / `{e8, d8}` (when `Qd1`/`qd8` is captured on `d1`/`d8` while `f2`/`f7` remains on its starting square).

**Claim:** **ZERO legal checkmate positions exist inside $\mathcal{L}$.**

**Proof:** By symmetry ($\tau$), suppose Black's king is checkmated inside $\mathcal{L}$.
1. Inside $\mathcal{L}$, all 10 pawns in $\mathcal{S}$ remain on their starting squares; all sliders `Bc1, Qd1, Bf1, Ra1, Rh1` remain confined to ranks 1–2 (so no White slider can ever check or pin any Black piece on ranks 6–8); by Lemma 3 no White pawn can attack `e8` or `d8`.
2. Hence the checkmate must be delivered solely by a **White knight**, and Black's king must stand on either **`e8`** or **`d8`**.
3. **Case 1 (Black king on `e8`):** The 4 knight-check squares to `e8` are `c7, g7, d6, f6`.
   - `c7` and `g7` are occupied by unmoved Black pawns (`c7, g7 \in \mathcal{S}`).
   - `d6` is attacked by Black's unmoved `c7` and `e7` pawns (`c7` is a knight's move from `e8` and can never be pinned; `e7` cannot be pinned since no White Q/R can leave ranks 1–2). Thus `cxd6` and `exd6` are legal!
   - `f6` is attacked by Black's unmoved `e7` and `g7` pawns (`g7` is a knight's move from `e8` and can never be pinned). Thus `exf6` and `gxf6` are legal!
4. **Case 2 (Black king on `d8`):** Here `qd8` was captured and `ke8` moved to `d8`, so `kq` castling rights are **lost**. The 4 knight-check squares to `d8` are `b7, c6, e6, f7`.
   - `b7` is occupied by Black's unmoved `b7` pawn.
   - `c6` is attacked by Black's unmoved `b7` and `d7` pawns (`b7` is a knight's move from `d8`, unpinnable) $\Rightarrow$ `bxc6` is legal!
   - `e6` is attacked by Black's unmoved `d7` pawn (cannot be pinned since no White Q/R can leave ranks 1–2) $\Rightarrow$ `dxe6` is legal!
   - `f7`: since `kq` castling rights are lost, Lemma 4(1) forbids `f7` from having vacated `f7` inside $\mathcal{L}$; thus `f7` is still occupied by Black's `f7` pawn!

In every case, no legal checkmate is possible inside $\mathcal{L}$. $\blacksquare$

**Immediate Consequence:** **Every** reachable checkmate $M$ in `8x8` chess MUST exit $\mathcal{L}$ at some first ply $t \le T$.

---

## 3. Adversarial Boundary Attack: Reversible-Move Starvation (Candidate V1) & Lemma 6

Having proved that Mechanisms 1 & 2 produce zero checkmates inside $\mathcal{L}$, our sharpest remaining weapon as an adversary was a **Boundary Vampire**:
- Stay inside $\mathcal{L}$ until the defender (Black) has **zero reversible moves left** (`kq` intact, `b7..g7` untouched, both Black knights dead on fixed pawn-capture squares!),
- Force the attacker's (White's) first exit from $\mathcal{L}$ (`e2-e3`) to be **blocked** until the exact move that kills Black's second knight (`e3xd4`),
- Leave Black with **only 3 irreversible pawn moves** (`f7xe6, a7-a6, h7-h6`) — matching White's minimum remaining 3 moves (`e2-e3`, `Qd1-f3`, `Qf3-f7#`) with **zero slack** for any 3-cycle!

### Candidate Vampire V1 (Position $M_{\mathrm{V1}}$)
- **White (15):** `Ra1, Bc1, Ke1, Bf1, Rh1`, pawns `a2, b2, c2, d2, g2, h2, e3, d4`, knight `Ne5`, queen `Qf7`.
- **Black (14):** `ra8, bc8, qd8, ke8, bf8, rh8`, pawns `a6, b7, c7, d7, e7, e6, g7, h6` (both Black knights dead).
- **State:** Castling `KQkq`, EP `none`, **Black to move (Checkmate!)**.
- **Checkmate verification:** `Qf7` checks `ke8` adjacently; `Kxf7` is illegal because `Ne5` protects `f7`; `d8, f8, d7, e7` are occupied by Black's `qd8, bf8, d7, e7`; no Black piece attacks `f7` (`qd8` blocked, `bf8` orthogonal, `rh8` on rank 8, pawns move forward, both Black knights dead).

#### Reachability of $M_{\mathrm{V1}}$ from $S_W$ (21 plies — 11 White, 10 Black, hand-verified)
```text
1. Nf3 Nf6    2. Ng5 Ng8    3. Ne6 Nf6    4. Na3 Ng4    5. Nc4 Ne3
6. fxe3 Nc6   7. Ne5 Nd4    8. exd4 fxe6  9. e3 a6     10. Qf3 h6
11. Qf7#
```
*(Every ply verified: `Ne6` and `Ne3` give no check; `f2xe3` and `e3xd4` kill both Black knights on `e3` [D] and `d4` [D]; `f7xe6` kills `Ne6` and clears the `f`-file; `e2-e3`, `Qd1-f3`, `Qf3-f7#` delivers mate with `KQkq` intact!)*

### Why Candidate V1 Fails — Two Independent Exact Escape Hatches!

#### Lemma 6 (Pawn-Identity Commutation Escape Hatch)
Whenever a pawn $p' \in \mathcal{N}$ passes through the single-push target square $s$ of an adjacent slider-blocking pawn $p \in \mathcal{S}$ to reach any destination $(u, v)$ (e.g., `f2xe3, e3xd4, e2-e3`, or `a2xb3, b3xc4, b2-b3`, or `h2xg3, g3xf4, g2-g3`), the two identical White pawns can **swap identities**:
$$f2\times e3,\; e3\times d4,\; e2\text{-}e3 \quad\Longleftrightarrow\quad e2\text{-}e3,\; [Bf1\text{-}e2\text{-}d3\text{-}f1],\; e3\times d4,\; f2\times e3.$$
Because $e2$ vacates `e2` on ply 2 (while **both** opponent knights are still alive!), White executes the 3-cycle `Bf1-e2-d3-f1` immediately, then `e2` continues along the exact tail of `f2`'s trajectory (`e3xd4`, or any higher continuation), and finally `f2` fills `e3` via `f2xe3`. Capture squares (`{e3, d4}`), final pawn placement, and castling rights are **100% unchanged**!

#### Proof $M_{\mathrm{V1}}$ IS Reachable from $S_B$ — Escape Hatch 1 (Pawn-Identity Commutation + `Bf1` 3-Cycle, 28 plies)
```text
1... Nf6   2. e3 Ng8    3. Be2 Nf6   4. Bd3 Ng8   5. Bf1 Nc6
6. Nf3 Nd4 7. exd4 Nf6  8. Ng5 Ng8   9. Ne6 Nf6  10. Na3 Ng4
11. Nc4 Ne3 12. Ne5 fxe6 13. fxe3 a6 14. Qf3 h6  15. Qf7#
```
*(Wait: indexing from $S_B$ with Black first: `B1: Nf6, W1: e3, B2: Ng8, W2: Be2, B3: Nf6, W3: Bd3, B4: Ng8, W4: Bf1, B5: Nc6, W5: Nf3, B6: Nd4, W6: exd4, B7: Nf6, W7: Ng5, B8: Ng8, W8: Ne6, B9: Nf6, W9: Na3, B10: Ng4, W10: Nc4, B11: Ne3, W11: Ne5, B12: fxe6, W12: fxe3, B13: a6, W13: Qf3, B14: h6, W14: Qf7#` — 14 Black moves, 14 White moves = 28 plies, Black to move, exact board $M_{\mathrm{V1}}$ and `KQkq`!)*

#### Proof $M_{\mathrm{V1}}$ IS Reachable from $S_B$ — Escape Hatch 2 (Direct Path Swap, 22 plies, ZERO 3-cycles needed!)
Swapping `e2 -> d3 -> d4` (`e2xd3, d3-d4`) with `f2 -> e3` (`f2xe3`) shifts the Black knight capture squares from `{e3[D], d4[D]}` (color sum $0$) to `{d3[L], e3[D]}` (color sum $1$), directly flipping Black's knight-move parity by $1$:
```text
B1: Nc6   W1: Nf3
B2: Nb4   W2: Ng5
B3: Nd3+  W3: exd3   (e2 captures checking knight on d3 — legal!)
B4: Nf6   W4: d4
B5: Ng8   W5: Ne6
B6: Nf6   W6: Na3
B7: Ng4   W7: Nc4
B8: Ne3   W8: Ne5
B9: fxe6  W9: fxe3
B10: a6   W10: Qf3
B11: h6   W11: Qf7#
```
*(11 Black moves, 11 White moves = 22 plies from $S_B$, every ply hand-verified, exact position $M_{\mathrm{V1}}$!)*

#### Attempted Patch (`c2xb3, b3xa4` without adjacent pawn swap) — Also Killed!
To avoid Pawn-Identity Commutation, we tested keeping `a2, b2, d2, e2, f2, g2, h2` all unmoved and moving only `c2 -> a4` (`c2xb3, b3xa4`, unique path!), hoping `b3` would trap `Qd1` until `b3xa4` killed Black's 2nd knight. This fails immediately by **Lemma 1(2)**: right after `c2xb3` (while Black's 2nd knight is still alive!), `Qd1` moves up the orthogonal `c`-file via the 5-cycle `Qd1 -> c2 -> c3 -> c4 -> c2 -> d1`!

Similarly, for any exit via `Ke1` (`f2`) or `Ra1`/`Rh1` (`a2`/`h2`), the opening square (`f2`, `a2`, `h2`) is vacated on the **first** knight capture while the opponent's **second** knight is still alive, allowing the King 5-/7-cycle or Rook 3-cycle to execute *between* the two captures. And if two separate pawns (`a2xb3` and `h2xg3`) kill the two knights, we simply execute the one opening the escaping rook first!

---

## 4. Mechanism 3: Forced Castling (`O-O#`, `O-O-O#`) & En Passant (`e.p.#`) Tempo-Locks

### Theorem 7 (Elimination of `O-O#`, `O-O-O#`, and `e.p.#` Vampires)
1. **`O-O-O#`:** Requires the `d`-file to be open (`d2` vacated), immediately triggering Lemma 1(3) (`Bc1` 3-cycle or `Qd1` 3-cycle on ply 2 while both opponent knights are alive).
2. **`O-O#`:** Requires the `f`-file to be open (`f2` and `f7` both vacated) and Black's king on the `f`-file (having moved from `e8`, losing `kq`), immediately triggering Lemma 4(1) (Black's king 5-/7-cycle through `f7` and ranks 5–6). Moreover, even if `Bf1` was removed by a Black knight capture on `f1`, that Black knight is still alive immediately after `Nxf1 -> g3`, allowing White to play `O-O` and execute `Kg1-h1 / Rf1-e1-g1-f1 / Kh1-g1` (Lemma 4(2)) before that knight is captured (shielding the `f`-file with a knight while Black's king later steps to the `f`-file).
3. **`e.p.#`:** Suppose White delivers `X5xY6 e.p.#` (or Black delivers `X4xY3 e.p.#`).
   - Any pawn reaching rank 5 (White) or rank 4 (Black) has moved 3 ranks from its starting rank. If it started in $\mathcal{S}$, Lemma 1 fires immediately; if it made a double push, Lemma 2b splits `X2-X4` vs `X2-X3-X4` (`1... Nf6 2. X3 Ng8 3. X4`, 4 plies from $S_B$); if it combined a push and a knight capture, Lemma 2c flips parity.
   - The **only** way a pawn can reach rank 4/5 inside $\mathcal{L}$ is via 3 pure-diagonal captures: `f7xe6, e6xd5, d5xc4` (against `a2xb3, b3xc4`, exhausting all 4 knights). Now check every possible enemy double push that `c4` could capture en passant:
     - `b2-b4` followed by `c4xb3 e.p.`: Here `b2 \in \mathcal{S}` is missing in $M$. Replace `(b2-b4, c4xb3 e.p.)` with `b2-b3` on ply 2 (while all 4 knights are alive!) + `Bc1-b2-a3-c1` (Lemma 1) + **normal capture `c4xb3`** later! Exact same landing square `b3`, exact same captured `b2` pawn, exact same move count (`1 + 1`)!
     - `d2-d4` followed by `c4xd3 e.p.`: Identically replaced by `d2-d3` on ply 2 + `Bc1-d2-e3-c1` + **normal capture `c4xd3`**!
   - Finally, can a pure-diagonal pawn inside $\mathcal{L}$ **ever** capture `a2-a4`, `f2-f4`, or `h2-h4` en passant? **No — by square-color parity!**
     - Capturing `a2-a4` requires a Black pawn on `b4` (Dark); no White piece inside $\mathcal{L}$ can reach `b4` without moving `a2` (`f2, h2` are $\ge 4$ files away).
     - Capturing `f2-f4` requires a Black pawn on `e4` (Light) or `g4` (Light); without moving `f2`, White's `h2` pawn is Dark (wrong color!) and `a2` is $\ge 4$ files from `e4` (reaches `e6`, not `e4`).
     - Capturing `h2-h4` requires a Black pawn on `g4` (Light); without moving `h2`, White's `f2` pawn is Dark (wrong color!) and `a2` is too far. $\blacksquare$

---

## 5. Immediate Opening-Move Reduction & Exact Remaining Gap for Proving `W = B`

Our Escape-Hatch Lemmas already prove **unconditionally** that no checkmate reached by a game starting with any of the 13 parity-breaking first moves of White (`a4..h4, b3, c3, d3, e3, g3`) — or any of the 13 parity-breaking first moves of Black (`a5..h5, b6, c6, d6, e6, g6`) after one of White's 7 $\mathcal{L}$-moves (`Na3, Nc3, Nf3, Nh3, a3, f3, h3`) — can ever be a vampire:
- **White double push `1. X4`:** From $S_B$, `1... Nf6 2. X3 Ng8 3. X4` reaches `(after 1. X4, B)` in 4 plies (no Black pawn on rank 4, so EP is inactive), then replay $G$ verbatim.
- **White slider-opening single push `1. e3` (likewise `b3, c3, d3, g3`):** From $S_B$, `1... Nf6 2. e3 Ng8 3. Be2 Nf6 4. Bd3 Ng8 5. Bf1` reaches `(after 1. e3, B)` in 8 plies with zero repetitions and `KQkq` intact, then replay $G$ verbatim.
- **Black double push after $\mathcal{L}$-move `1. w1 X5`:** From $S_B$, `1... X6 2. w1 X5` reaches `(after 1. w1 X5, W)` in 3 plies, then replay $G$ verbatim.
- **Black slider-opening single push after $\mathcal{L}$-move `1. w1 e6` (likewise `b6, c6, d6, g6`):** From $S_B$, `1... e6 2. w1 Be7 3. N_free->Y Bd6 4. N_free->home Bf8` (choosing `Nb1-c3-b1` when `w1 \in \{Nf3, Nh3, f3, h3\}` and `Ng1-f3-g1` when `w1 \in \{Na3, Nc3, a3\}`) reaches `(after 1. w1 e6, W)` in 7 plies with `KQkq` intact, then replay $G$ verbatim.

### Exact Remaining Technical Gap (The First-Exit Splicing Lemma)
By Theorem 5, every game $G$ from $S_W$ to a checkmate $M$ has a **first exit ply** $t \le T$ where move $m_t$ leaves $\mathcal{L}$. To complete a 100% airtight proof that **no checkmate vampires exist anywhere in `8x8` chess** (hence $W = B$ via the bijection $\tau$), the remaining work reduces cleanly to proving one single lemma:

> **Target Lemma (General First-Exit Splicing Lemma):** For every legal prefix $G_{<t} = (w_1, b_1, \dots)$ inside $\mathcal{L}$ followed by a first exit $m_t \notin \mathcal{L}$ leading to a checkmate $M$, the parity-flipping gadget associated with $m_t$ (Lemmas 1–4, 6, Theorem 7) can be spliced into $G$ to produce a legal game $G'$ from $S_B$ reaching the exact state $(P_t, \text{stm}(P_t))$ (or a later checkpoint of $G$), without violating check legality, move-order dependencies $W_j \to B_j$ inside $G_{<t}$ (which are absorbed by inserting $+2$ reversible opponent moves prior to $W_j$ and $+2$ reversible own moves after $B_j$), or any piece-blocking constraint on ranks 3–6.

Every adversarial attempt we designed to obstruct this splicing — knight cages, `f`-pawn cages, self-plugging captures, fixed-square knight starvation (Candidate V1), `O-O#`/`O-O-O#`, and `e.p.#` — collapsed completely under Lemmas 1–6 and Theorem 7. This is strong structural evidence that **no checkmate vampires exist in `8x8` chess** and that $\tau$ is a true bijection between $W$ and $B$.
