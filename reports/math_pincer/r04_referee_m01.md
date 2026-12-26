# Adversarial Mathematical Referee Report: Audit of `m01_bottom_up_pincer.md`

**Referee:** R4 — Ruthless Cold Adversarial Mathematical Referee (Strict Zero-Computation Hand Audit)  
**Target Manuscript:** `/Users/computer/checkmate-work/reports/math_pincer/m01_bottom_up_pincer.md` (`M1`)  
**Overall Verdict:** **MAJOR REVISIONS REQUIRED — TWO HEADLINE REFUTATIONS (`P_trap` / `P_trap_cr0` in Theorem 5(4); Theorem 3C Case 2 & stated BCEL via $P_{\mathrm{kill}}$) + MULTIPLE CONCRETE PROOF/COORDINATE BUGS** (while the core atlas Theorem 2, liquidation core $B_{\mathrm{core}}$, Whitney ear decomposition Lemma 3.1, and sparse-board exact counts $W_{\mathrm{cr}\neq 0}(4,0)=22$ and $W_{|\mathrm{cr}|\ge 2}(5,0)=7$ survive).

---

## 1. Executive Scorecard (Every Headline Result Graded)

| M1 Result | Grade | Summary of Referee Findings |
| :--- | :--- | :--- |
| **Theorem 1** (Symmetry & Forward-Closure Pairing) | **VERIFIED** | 100% rigorous; zero gaps. |
| **Theorem 2** (92-State `KQkq` Hub Atlas: Props 2.1–2.4 + Bonus Prop 2.5) | **VERIFIED** | All 92 hub states and bonus king-triangulation paths verified ply-by-ply; zero errors. |
| **Theorem 3A** (Phantom-Removal Replay Lemma) | **PATCHABLE MINOR GAP** | Statement holds (clarify "unobstructed except at $s_X$"), but proof's claim that "$\mathrm{ep}$ match since $X$ never moves" fails under FIDE strict-EP when $X$ shields a pinned rank-5/4 pawn for an unplayed e.p. capture. |
| **Lemma 3.1** (2-Vertex-Connectivity of $G_W$) | **VERIFIED** | 14-cycle, all 13 open ears, 30 distinct vertices, all knight edges, and all 13 back-rank access squares verified by coordinates; zero errors. |
| **Theorem 3B** (Universal Knight-Only Theorem) | **VERIFIED** | 100% rigorous (strict-EP glitch cannot arise with zero pawn moves). |
| **Theorem 3C** (First Non-Knight Move Escape Theorem) | **REFUTED (Case 2) / PATCHABLE MAJOR GAP (Cases 3–5)** | **Case 2 proof (`P_{t_N} ∈ H`) is REFUTED** by an explicit 8-move counterexample $P_{\mathrm{kill}} \in \mathrm{Reach}(\mathrm{startpos}_W) \setminus \mathrm{Reach}(\mathrm{startpos}_B)$ (`n=30, p=16, KQkq`). **Cases 3–5 proofs fail** on trapped-knight last-ply deadlocks (`{a1,c1}` blocked by `b3` or `{a8,c8}` blocked by `b6`). Also $\mathcal{A}_{\mathrm{cage}}$ needlessly includes `b2xa3, g2xh3, c2xb3`. |
| **Lemma 4.1** (52-Ply Check-Free Liquidation Core $B_{\mathrm{core}}$) | **VERIFIED** | All 52 plies hand-verified square-by-square; zero illegal moves, zero checks, `KQkq` intact. |
| **Lemma 4.2** (Canonical 3-Piece Hubs $C_Q, C_R$) | **VERIFIED** | Shared 8-move prefix and both branches verified ply-by-ply; zero errors. |
| **Theorem 4A** ($n \le 3$ Pairing — Lemmas 5.1 & 5.2) | **PATCHABLE MINOR GAP** | Theorem statement TRUE, but 3 coordinate bugs in Lemmas 5.1–5.2: missing `wK = a6` (omits 6 mates), illegal checking retraction `Qh2` against `bK = b8`, and illegal walk `bK -> c8` into check from `Qh3`. |
| **Theorem 4B** ($n = 4, \mathrm{cr}\neq 0$ Classification: `22` mates) | **PATCHABLE MINOR GAP** | Exact count **$W_{\mathrm{cr}\neq 0}(4,0)=B_{\mathrm{cr}\neq 0}(4,0)=22$** and $p=0$ independently **VERIFIED**. Minor gaps: omits explicit exclusion of `KQ`/`kq` at $n=4$ and Black 4th piece `bQ/bR/bB/bN` in Case 1B; 3 coordinate typos in Part 3 constructions (`Qd4->Qxa8` illegal, `Qa4` checks `Ke8`, `Qd3/Qe4` attack `g3/g2`). |
| **Corollary 4B′** ($W(n,p)=B(n,p)$ for all $n \le 4$) | **PATCHABLE MINOR GAP** | Correctly flagged as conditional on external `cr = 0` theorem; must specify EP convention since 4-piece `cr = 0` double-push checkmates exist (`wK c6, wQ c4, wP b2-b4#, bK a5`, raw-FEN `ep = b3`). |
| **Theorem 4C** ($n = 5, |\mathrm{cr}|\ge 2$ Classification: `7` mates & Thresholds) | **VERIFIED** | All `7` mates (`3` `kq`, `4` `KQ`, `0` cross-side, `0` $|\mathrm{cr}|\ge 3$) and sharp thresholds $n \ge 4, 5, 6, 8$ independently **VERIFIED** (minor notes: explicitly dismiss `wK` blocking `bR` on `b8/c8/g8` in `kq`, inherit Theorem 4B's `Qd3` fix in `KQ`, and note `n=8, KQkq` modifies Lemma 4.1's sweep to preserve `Bc1`). |
| **Theorem 5** (Non-Hub Parity-Cage Obstructions) | **REFUTED (Item 4)** | Items 1 (`P_1`), 2 (`P_2`), 3 (`P_3`, `n=32, cr=0`), and 5 (`P_evil5`, `n=31, cr=kq`) are **VERIFIED**. **Item 4 (`P_trap` and `P_trap_cr0`, M1's flagship `n=28, cr=0` trap) is COMPLETELY REFUTED**: both lie in $\mathcal{H}$ via M4's 5-cycle `Bc8-b7-c6-d5-b7-c8` (and `Bc1-b2-c3-d4-b2-c1`). |
| **Section 6.2** (BCEL Conjecture & Cage $\mathcal{L}$) | **REFUTED AS STATED** | $P_{\mathrm{kill}}$ directly refutes BCEL (line 464): $P_0,\dots,P_{14} \in \mathcal{L}$, ply $t^* = 15$ is $N \times N$, yet $P_{15} = P_{\mathrm{kill}} \notin \mathcal{H}$. Cage $\mathcal{L}$ (lines 459–463) also falsely places `b2->a3, g2->h3, c2->b3` inside 2-vertex bipartite bishop/queen stars. |

---

## 2. Refutation #1: Complete Destruction of `P_trap` and `P_trap_cr0` (Theorem 5, Item 4)

### 2.1 Why M1's Claim Collapses
In Section 0 (line 19) and Section 6.1 (lines 450–453), M1 claims that `P_trap` ($n = 28, p = 16, \mathrm{cr} = KQkq$, White to move, formed by `b2xa3, g2xh3, b7xa6, g7xh6` capturing all four knights) and `P_trap_cr0` (`P_trap` plus `Ra1-b1, Rh1-g1, Ra8-b8, Rh8-g8`, $\mathrm{cr} = 0$) lie in $\mathrm{Reach}(\mathrm{startpos}_W) \setminus \mathrm{Reach}(\mathrm{startpos}_B)$. M1's proof asserts:
> *"Meanwhile `Bc1` is trapped on the 2-vertex bipartite graph $\{c1, b2\}$ (blocked by `a3, d2`), `Bf1` on $\{f1, g2\}$ (blocked by `h3, e2`), `Bc8` on $\{c8, b7\}$, `Bf8` on $\{f8, g7\}$."*

This is **blatantly false**. Opening `b2` gives `Bc1` full access to the perpendicular long diagonal **`b2-c3-d4-e5-f6-g7`** (`c3, d4, e5, f6, g7` are ALL empty in `P_trap`!). Likewise `Bf1` accesses `g2-f3-e4-d5-c6-b7`, `Bc8` accesses `b7-c6-d5-e4-f3-g2`, and `Bf8` accesses `g7-f6-e5-d4-c3-b2`. Every single bishop admits an odd **5-cycle** (using a 3-cycle on its open diagonal) without moving any king, rook, or pawn.

*(Secondary sloppiness: on line 452, M1 also inverted all four square colors — `a3` ($1+3=4$) and `h6` ($8+6=14$) are **dark**, while `h3` ($8+3=11$) and `a6` ($1+6=7$) are **light**.)*

### 2.2 Explicit Ply-by-Ply Proof That BOTH `P_trap` and `P_trap_cr0` Lie in $\mathcal{H}$

1. **Reachability of `P_trap` from $\mathrm{startpos}_W$:** Play the 10-move collision-free, check-free game:
   `1. Nc3 Nc6 2. Na4 Na5 3. Nc5 Nc4 4. Na6 Na3 5. bxa3 bxa6 6. Nf3 Nf6 7. Nh4 Nh5 8. Nf5 Nf4 9. Nh6 Nh3 10. gxh3 gxh6`
   This reaches `P_trap` $= (B(P_{\mathrm{trap}}), W, KQkq, \mathrm{None}) \in \mathrm{Reach}(\mathrm{startpos}_W)$.

2. **Reachability of `P_trap` from $\mathrm{startpos}_B$ via the 5-Cycle:**
   Because the board $B(P_{\mathrm{trap}})$ is $\Phi$-symmetric ($\Phi(B(P_{\mathrm{trap}})) = B(P_{\mathrm{trap}})$), applying $\Phi$ to the 10-move game above immediately proves
   $$(B(P_{\mathrm{trap}}), B, KQkq, \mathrm{None}) \in \mathrm{Reach}(\mathrm{startpos}_B).$$
   From $(B(P_{\mathrm{trap}}), B, KQkq, \mathrm{None})$, append the 9-ply sequence (5 Black plies via `Bc8`'s 5-cycle `c8-b7-c6-d5-b7-c8` interleaved with 4 White plies `Bc1 <-> Bb2`):
   - **Ply 1 (B):** `Bc8-b7` (`b7` empty; attacks `h1`, not `Ke1`)
   - **Ply 2 (W):** `Bc1-b2` (`b2` empty; attacks `h8`, not `Ke8`)
   - **Ply 3 (B):** `Bb7-c6` (`c6` empty; no check to `e1`)
   - **Ply 4 (W):** `Bb2-c1` (`c1` empty; no check)
   - **Ply 5 (B):** `Bc6-d5` (`d5` empty; no check to `e1`)
   - **Ply 6 (W):** `Bc1-b2` (`b2` empty; no check)
   - **Ply 7 (B):** `Bd5-b7` (`c6, b7` empty; no check to `e1`)
   - **Ply 8 (W):** `Bb2-c1` (`c1` empty; no check)
   - **Ply 9 (B):** `Bb7-c8` (`c8` empty; no check)

   Note that `b7, c6, d5` are light squares and `c1, b2` are dark squares, so `Bc8` and `Bc1` can never collide. After Ply 9, every piece sits on its exact `P_trap` square, no king/rook/pawn moved (`cr = KQkq`, `ep = None`), and **`stm = W`**. Hence **`P_trap` $\in \mathrm{Reach}(\mathrm{startpos}_B)$, so `P_trap` $\in \mathcal{H}$!**

3. **Forward Closure Kills `P_trap_cr0`:** From `P_trap` $\in \mathcal{H}$, play `1. Rb1 Rb8 2. Rg1 Rg8` (`b1, b8, g1, g8` empty, zero checks, $\mathrm{cr} \to 0$, $\mathrm{stm} = W$). By Theorem 1 (forward closure of $\mathcal{H}$), **`P_trap_cr0` $\in \mathcal{H}$!**

4. **Cascade Damage to $\mathcal{A}_{\mathrm{cage}}$ (line 230) and Cage $\mathcal{L}$ (lines 459–463):**
   Not only do `b2xa3` and `g2xh3` open `KQkq`-preserving 5-cycles (`Bc1: c1-b2-c3-d4-b2-c1` and `Bf1: f1-g2-f3-e4-g2-f1`), **`c2xb3` ALSO breaks out of M1's claimed 2-vertex queen star `{d1, c2}`** via the `KQkq`-preserving 5-cycle **`Qd1-c2-c3-d3-c2-d1`** (all squares empty, zero checks to `e8`). Thus M1's cage definition $\mathcal{L}$ (condition 3: `Bc1 ∈ {c1, b2}`, `Bf1 ∈ {f1, g2}`, `Qd1 ∈ {d1, c2}`) is factually wrong on all three captures.

*(Note: Items 1, 2, 3, and 5 of Theorem 5 — `P_1`, `P_2`, `P_3` at `n=32, cr=0`, and `P_evil5` at `n=31, cr=kq` — were all independently verified and stand.)*

---

## 3. Refutation #2: Counterexample $P_{\mathrm{kill}}$ Killing Theorem 3C Case 2 & M1's Stated BCEL Conjecture

### 3.1 The Counterexample State $P_{\mathrm{kill}}$
Define the legal chess state $P_{\mathrm{kill}}$ (`n = 30, p = 16, cr = KQkq, stm = B, ep = None`):
- **White (15):** `Ra1, Qd1, Ke1, Bf1, Rh1`; knights on **`b3`** (light) and **`d6`** (dark, giving check to `Ke8`); all 8 pawns unmoved on `a2..h2`. (`Bc1` is missing.)
- **Black (15):** `Ra8, Bc8, Qd8, Ke8, Bf8, Rh8`; single surviving knight on **`c1`** (dark); all 8 pawns unmoved on `a7..h7`. (One Black knight is missing.)

### 3.2 Proof That $P_{\mathrm{kill}} \in \mathrm{Reach}(\mathrm{startpos}_W)$ via a Knight-Only Prefix Ending in $N \times N$
Play the following 15-ply (8-move) legal knight-only game from $\mathrm{startpos}_W$:
`1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nd4 Ne4 7. Nb5 Nd6 8. Nxd6+`

Ply-by-ply verification:
- `1. b1-a3, b8-c6`; `2. a3-c4, c6-d4`; `3. c4-a5, d4-b3`; `4. g1-f3, b3xc1` (captures `Bc1`; `KQkq` intact; `c1` does not check `e1`);
- `5. a5-b3, g8-f6`; `6. f3-d4, f6-e4`; `7. d4-b5, e4-d6`; `8. b5xd6+` (captures `Ng8` on `d6`, giving check to `Ke8`).

Every intermediate square is empty; no premature check occurs; ply $t_N = t^* = 15$ is the first $N \times N$ capture, with $P_0, \dots, P_{14} \in \mathcal{L}$ and zero non-knight moves.

### 3.3 Airtight Proof That $P_{\mathrm{kill}} \notin \mathrm{Reach}(\mathrm{startpos}_B)$ (Hence $P_{\mathrm{kill}} \notin \mathcal{H}$)
Suppose for contradiction that some legal game from $\mathrm{startpos}_B$ reaches $P_{\mathrm{kill}}$ in $T$ plies.
1. **Knight-Only Forcing:** All 16 pawns stand on their home squares (zero pawn moves ever occurred). Since `cr = KQkq`, `Ra1, Ke1, Rh1, Ra8, Ke8, Rh8` never moved. Because all 16 pawns never moved, all back-rank bishops and queens (including `Bc1` prior to capture) were completely boxed in and never moved. Hence **every ply in the game is a knight move**.
2. **White Parity:** Both White knights survive, mapping `{b1 (light), g1 (dark)} -> {b3 (light), d6 (dark)}`. Whether or not the two knights swapped identities, their total move count $m_W$ is **even** (`even+even` or `odd+odd`). Because the game starts from $\mathrm{startpos}_B$ and ends at $\mathrm{stm} = B$, we must have $m_B = m_W$, so **$m_B$ must be even**.
3. **Final Two Plies Forcing:** In $P_{\mathrm{kill}}$, `Ke8` is in check from White's knight on `d6`, so ply $T$ (White's last move) MUST move a White knight onto `d6`. Consequently, White's other knight is **already on `b3`** throughout Black's last ply $T - 1$. Now consider which Black knight moved at ply $T - 1$:
   - **Cannot be the surviving knight landing on `c1`:** The four knight neighbors of `c1` are `a2` (unmoved White pawn), `e2` (unmoved White pawn), `b3` (already occupied by White's knight), and `d3` (attacks `Ke1`, so a Black knight cannot legally stand on `d3` at the start of Black's turn!). Thus `c1` has **zero legal incoming moves** at ply $T - 1$.
   - **Must be the soon-to-be-captured Black knight:** Hence the second Black knight was still alive at ply $T - 1$ and was captured at ply $T$ — which forces it to die on **`d6` (dark)**!
4. **Parity Contradiction:** Black's two knights therefore mapped `{b8 (dark), g8 (light)} -> {c1 (dark), d6 (dark)}`. Regardless of which knight went where, `(dark->dark) + (light->dark) = even + odd = ODD`, so $m_B$ is **odd** — contradicting $m_B = m_W$ even!

Therefore **$P_{\mathrm{kill}} \in \mathrm{Reach}(\mathrm{startpos}_W) \setminus \mathrm{Reach}(\mathrm{startpos}_B)$**, i.e., **$P_{\mathrm{kill}} \notin \mathcal{H}$!** $\blacksquare$

### 3.4 Exact Scope of Damage Caused by $P_{\mathrm{kill}}$ & Trapped-Knight Deadlocks in Theorem 3C
1. **Theorem 3C Case 2 proof (lines 208–211) is REFUTED:** M1 explicitly claims to prove $P_{t_N} \in \mathcal{H}$ by routing from $H_{-N}(\mathrm{stm}_0)$. $P_{\mathrm{kill}}$ proves $P_{t_N} \notin \mathcal{H}$ (and in fact $P_{\mathrm{kill}}$ is unreachable from $H_{-N}$ for *both* starting turns). Moreover, M1's fixed routing order ("move the non-checking knight to $v$ first; then move `Nb1` to $u$") fails even without check whenever $u$ is a back-rank leaf whose unique safe neighbor is $v$ (e.g., `u = a8, v = b6`). *(Patchability note: if $t_1 > t_N$ — as in checkmates, since $P_{\mathrm{kill}}$ has legal pawn captures `c7xd6` and `e7xd6` — Black's mandatory check-evasion ply $t_N + 1$ escapes into $\mathcal{H}$, so Case 2 may be salvageable at ply $t_N + 1$, NOT at $t_N$.)*
2. **Stated BCEL Conjecture (line 464) is REFUTED AS STATED:** BCEL asserts that if $t^*$ is the first ply where $P_{t^*} \notin \mathcal{L}$ or an $N \times N$ occurs, then $P_{t^*} \in \mathcal{H}$ (making an exception only for double pawn pushes). $P_{\mathrm{kill}}$ satisfies $P_0, \dots, P_{14} \in \mathcal{L}$ and has $N \times N$ at $t^* = 15$, yet $P_{15} \notin \mathcal{H}$. BCEL must be rewritten to delay interception to $t^* + 1$ on checking $N \times N$ captures (and to remove `b2xa3, g2xh3, c2xb3` from $\mathcal{L}$).
3. **Theorem 3C Cases 3, 4, 5 proofs have a major trapped-knight last-ply gap:**
   - **Case 3 (line 212):** Take $m_{t_1} = a7{\to}a5$ with `Ra1, Bc1` captured, Black's two knights on `a1, c1`, White's knight on `b3`, `cr = Kkq`, `stm = W`. This is legally reachable (`bN1->xa1, bN2->xc1, wN1->b3, a7-a5`), yet $\widetilde{P}_{t_1}$ is **unreachable** from M1's post-push hub $(B_0 + a7{\to}a5, \mathrm{stm}_0)$ because once `a7-a5` is already spent, Black has **zero legal last moves** into $\widetilde{P}_{t_1}$ (`kq` freezes `Ra8, Ke8, Rh8`, `b7..h7` freeze `Bc8, Qd8, Bf8`, and `b3` traps both knights on `a1, c1`!). *(Patch: keep `a7-a6` until before trapping, and play `a6-a5` / `a7-a5` on the final ply.)*
   - **Cases 4 & 5 (lines 213–227):** Exact same failure for $m_{t_1} = b2{\to}b3$ or $b2{\times}c3$ when `Bc1, Ra8` are missing, White's knights sit on `a8, c8`, and Black's knight sits on `b6` (`cr = KQk`, `stm = B`). Once `b2` is already moved and `Bc1` is removed, White has zero legal last moves into $P_{t_1}$ from M1's post-move hub! *(Patch: flip parity via `Ra8 -> b8` before playing $m_{t_1}$ on the final ply.)*

---

## 4. Audit of Theorem 2 (92-State Atlas), Lemma 3.1, Lemma 4.1 ($B_{\mathrm{core}}$), and Lemma 4.2 ($C_Q, C_R$)

- **Theorem 2 (Props 2.1–2.4 + Bonus Prop 2.5):** **100% VERIFIED.** Every single move sequence in Prop 2.1 (20 states; note `Bb2` attacking `Nf6` on move 4 is harmless and legal), Prop 2.2 (32 states; all 8 files, `ep = None` even under raw-FEN pseudo-EP), Prop 2.3 (all 8 lines for $H_{-Ng1}, H_{-Nb1}$ verified ply-by-ply; counts $(4,4), (8,7), (7,6), (6,6)$ exact, zero checks), Prop 2.4 (all 8 knight paths $P_a \dots P_h$ verified on ranks 3–5 disjoint from `{b8, a6}`), and Prop 2.5 (king walk `e8-f7-e6-e5-f5-e6-f7` disjoint from `Na3` attacks) is completely legal and exact.
- **Theorem 3A (Phantom-Removal Replay Lemma):** **PATCHABLE MINOR GAP.**
  1. Line 153 wording "unobstructed ray across $s_X$" should state "unobstructed *except at $s_X$*".
  2. Line 157 proof claim "$\mathrm{ep}$ match since $X$ never moves" is **false under FIDE strict-EP**: if $X = wP\,d2$ shields `wK d1` along the `d`-file from `bR d8` while `wP d5` blocks the ray, then after `e7-e5` at ply $t < t_X$, Condition (2) holds (since `wP d5` blocks the ray), yet in $P_t$ the capture `d5xe6 e.p.` is legal ($\mathrm{ep}(P_t) = e6$) whereas in $P'_t$ (without `d2`) it is illegal ($\mathrm{ep}(P'_t) = \mathrm{None}$). The theorem remains **true** because if `m_{t+1}` actually plays `d5xe6 e.p.`, Condition (2) fails at ply $t+1 < t_X$; otherwise `ep` clears on the next ply, and at $t_X$ the non-pawn capture $m_{t_X}$ yields $\mathrm{ep}(P'_{t_X}) = \mathrm{ep}(P_{t_X}) = \mathrm{None}$.
- **Lemma 3.1 (Whitney Ear Decomposition of $G_W$):** **100% VERIFIED.** Initial 14-cycle $C_1$ (all 14 edges valid knight jumps, 14 distinct vertices in $G_W$) plus all 13 open ears (every endpoint pair distinct and previously added, every internal vertex new, total $14+1+2+1+1+1+1+2+1+2+1+1+1+1 = 30$ covering $\{a3..h6\}\setminus\{d6,f6\}$) and all 13 rank-7/8 safe access squares verified by coordinates.
- **Theorem 3B:** **100% VERIFIED.**
- **Lemma 4.1 (52-Ply Liquidation Core $B_{\mathrm{core}}$):** **100% VERIFIED.** Every ply from `1. c3 c6` through `26. Qd1 Ng8` (and the `24. Qd2 Ng8 25. Qd1` branch) was tracked board-by-board: all 12 White and 12 Black captures land on the exact occupied squares, every quiet square (`c3` move 15, `c6` move 19, `e5` moves 20–21, `d2` move 22, `e7` move 23) was cleared earlier, zero checks occur, and `KQkq` is untouched.
- **Lemma 4.2 ($C_Q, C_R$):** **100% VERIFIED.** All 8 prefix moves and both branches (`C_Q(B/W)` and `C_R(W/B)`) are completely legal and check-free (except the legal undefended `11. Qg7+ Kxg7`).

---

## 5. Audit of Theorems 4A, 4B, Corollary 4B′, and Theorem 4C (Sparse-Board Checkmates)

### 5.1 Theorem 4A ($n \le 3$) — Three Concrete Coordinate Bugs in Lemmas 5.1 & 5.2
The theorem ($W(2,0)=B(2,0)=0$, $W(3,1)=B(3,1)=0$, $W(3,0)=B(3,0)$, $\mathrm{cr}=0$ forced) is **TRUE**, but Lemmas 5.1 and 5.2 contain three concrete bugs:
1. **Omitted Case in Lemma 5.1 (line 319):** For `bK = a8` (`f_B = 1`) and `wQ` on rank 8, M1 writes `wK ∈ {b6, c6, c7, c8}`, **omitting `wK = a6`** (missing the 6 legal checkmates `bK a8, wK a6, wQ ∈ {c8, d8, e8, f8, g8, h8}`, while also needlessly listing `wK = c6`, which yields 0 rank-8 mates). *(Fix: include `a6` with `b6`; the retraction `(f, 1)` or `h3` still leaves `b8` free.)*
2. **Illegal Checking Retraction in Lemma 5.1 (line 317):** For `f_B = 2, f = 8` (`bK = b8, wQ = h8`), M1 retracts `wQ` to `x' = (8, 2) = h2`. **ILLEGAL:** `h2(8,2)` lies on the diagonal `h2-b8` (`|8-2| = |2-8| = 6`) and **directly checks `bK = b8`**, violating Lemma 5.1's requirement that `$x'$ does not attack $k_B$`! *(Fix: `x' = h1` already works without exception, since `h1` attacks `a8`, NOT `b8` or `c8`, leaving `Kb8-c8` legal.)*
3. **Illegal Walk Through Check in Lemma 5.2 Step 1 (line 333):** For `x' = h3` (`bK = a8`), M1 instructs Black to walk `a8 -> b8 -> c8 -> d8` before dropping `wQ` to `h1`. **ILLEGAL:** `h3(8,3)` lies on the diagonal `h3-c8` (`|8-3| = |3-8| = 5`), so **`bK` walks into check on `c8`**! *(Fix: after `1... Kb8`, immediately play `2. Qh1`, which attacks neither `b8` nor `c8`.)*
*(Also note: Lemma 5.1 should explicitly note that `bK` must lie on an edge in any 3-piece mate before invoking dihedral symmetry to place `bK` on rank 8.)*

### 5.2 Theorem 4B ($n = 4, \mathrm{cr} \neq 0$) — Exact Count `22` Independently Verified, Minor Proof/Move Bugs
Independent exhaustive check over all 64 squares for `bK`, all piece types `wQ, wR, wB, wN, wP, bQ, bR, bB, bN, bP`, and all castling subsets confirms:
- **$W_{\mathrm{cr}\neq 0}(4, p) = B_{\mathrm{cr}\neq 0}(4, p) = 0$ for all $p \ge 1$** — **VERIFIED.**
- **$W_{\mathrm{cr}\neq 0}(4, 0) = B_{\mathrm{cr}\neq 0}(4, 0) = 22$** — **VERIFIED** (Case 1A: 2 `q` rook mates + 3 `k` rook mates + 6 `Qe7` mates + 3 `q` rank-8 queen mates + 4 `k` rank-8 queen mates = **18**; Case 1B: 1 quiet `wK e1, wRh1, wQh3, bKg2` + 3 blocker-capture `Qxa7#, Qxh7#, Qxb1#` = **4**; total **22**, with 0 discovered checkmates by `wR` including promotion checks).

**Minor Gaps / Coordinate Typos to Patch in Theorem 4B:**
1. **Unstated Exclusions:** Line 349 rules out cross-side $|\mathrm{cr}| = 2$ at $n = 4$, but forgets to explicitly rule out same-side `KQ` (`wK e1, Ra1, Rh1, bK` — zero legal last White moves) and `kq` (`bK e8, Ra8, Rh8, wK` — no check). Line 377 likewise omits stating why the 4th piece $X$ in Case 1B cannot be a Black piece `bQ/bR/bB/bN` (zero legal last White moves preserving `Q`/`K`).
2. **Three Illegal/Checking Moves in Part 3 Constructions:**
   - **Line 401 (`cr = k`):** `2. Qd4 Nh5 3. Qxa8` is **ILLEGAL** (`d4(4,4)` does not attack `a8(1,8)`! Fix: `2. Qd5 Nh5 3. Qxa8`).
   - **Line 402:** Parking `wQ` on `a4` is **ILLEGAL** (`a4(1,4)` attacks `Ke8(5,8)` along `a4-e8`! Fix: park `wQ` on `a3`).
   - **Line 411 (`wK e1, wRh1, wQh3, bKg2`):** Triangulating `wQ` on `d3-d4-e4` while `bK` oscillates `g2 <-> g3` is **ILLEGAL** (`Qd3` attacks `g3` along rank 3, and `Qe4` checks `Kg2` along `e4-g2`! Fix: triangulate `wQ` on `{a5, b5, c5}` while `bK` oscillates `g2 <-> g3`, move `Qc5-c8` when `bK` is on `g3`, then after `Kg3-g2` play `Qc8-h3#`).

### 5.3 Corollary 4B′ ($n \le 4$ Complete Pairing)
Properly disclosed as relying on the external `cr = 0` theorem $W_0(n,p) = B_0(n,p)$. One EP-scope caveat: while Theorem 4B has $p = 0$ (hence `ep = None` under both EP conventions), **$n = 4, p = 1, \mathrm{cr} = 0$ DOES admit legal double-push checkmates** with raw-FEN pseudo-EP $\neq \mathrm{None}$ (e.g., `wK c6, wQ c4, wP b2-b4#, bK a5`, where raw-FEN `ep = b3`). Thus Corollary 4B′ inherits whichever EP convention the external `cr = 0` theorem proves.

### 5.4 Theorem 4C ($n = 5, |\mathrm{cr}| \ge 2$ & Castling Thresholds) — VERIFIED
Independent verification confirms every count and threshold:
- $|\mathrm{cr}| \ge 3$ at $n=5$: **0**; cross-side $|\mathrm{cr}| = 2$ at $n=5$: **0**; `cr = kq` at $n=5$: **3** (`Qe7` with `wK ∈ {d6, e6, f6}`, verified that even placing `wK` on `b8/c8/g8` to shield `wQ/wR` from `bR` still leaves `f7/d7/e7` unguarded); `cr = KQ` at $n=5$: **4** (verified that no legal `bK` square has neighborhood intersecting both $A=\{a1..a8,b1..d1\}$ and $H=\{h1..h8,f1,g1\}$, so adding the second rook neither creates new mates nor breaks any of the 4 mates of Case 1B); **$p \ge 1$: 0**; **Grand total = 7**.
- Sharp thresholds $n \ge 4$ ($|\mathrm{cr}| \ge 1$), $n \ge 5$ (same-side $|\mathrm{cr}|=2$), $n \ge 6$ (cross-side: `wK e1, wRa1, wQe7, wBc5, bK e8, bRa8`, `c5` is dark matching `Bc1`), and $n \ge 8$ (`KQkq`: adding `Rh1, Rh8`) are all **VERIFIED**. *(Tiny housekeeping note: for the `n=8, KQkq` construction on line 428, note that Lemma 4.1's sweep captures `Bc1` on move 13, so the sweep from $H_B(e,6)$ must be trivially modified to spare `Bc1`; and `cr = KQ` inherits Theorem 4B's `Qd3` fix.)*

### 5.5 Minor Non-Theorem Error in Section 7 Taxonomy Table
On line 486, the illustrative $n = 5$ double-check example (`bK h8, wR a8, wK f8 -> e7#` escaping `bB b4+ / bN d6+`) is triple-broken: `bN d6` does not attack `f8`, `wK f8 -> e7` stays on `bB b4`'s checking diagonal `b4-f8`, and `bK h8` still has `Kh7` and `Kg7`. (All other Section 7 examples, including the clever 4-piece zero-predecessor pawn mate `wK b6, wP b7, wP c7, bK a8`, check out.)

---

## 6. Bottom-Line Patch List for M1

1. **Delete `P_trap` and `P_trap_cr0` from Theorem 5** (both are in $\mathcal{H}$; `P_3` at `n=32, cr=0` and `P_evil5` at `n=31, cr=kq` remain valid non-hub obstructions).
2. **Shrink $\mathcal{A}_{\mathrm{cage}}$ and $\mathcal{L}$** by moving `b2xa3, g2xh3, c2xb3` (and Black mirrors) OUT of the cage and INTO the triangulating hub captures (using the 5-cycles of `Bc1`, `Bf1`, `Qd1`).
3. **Fix Theorem 3C Case 2 and BCEL** against $P_{\mathrm{kill}}$ (interception after a checking $N \times N$ can only happen at $t_N + 1$, never $t_N$), and **patch the trapped-knight last-ply routing gap in Cases 3–5** (save $m_{t_1}$ for the last ply and use `a7-a6` or `Ra1->b1`/`Ra8->b8` to flip parity whenever two same-color knights are trapped on `{a1, c1}` or `{a8, c8}`).
4. **Apply the minor coordinate/rigor patches** to Theorem 3A (strict-EP invariant), Lemmas 5.1–5.2 (`wK = a6`, `Qh1` not `Qh2`, `Kb8 + Qh1` not `c8` into `Qh3`), Theorem 4B (`KQ`/`kq`/Black-$X$ exclusions, `Qd5`, `Qa3`, `{a5,b5,c5}->c8->h3#`), and Section 7 line 486.
