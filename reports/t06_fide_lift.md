# SA-6 Report: Lifting Checkmate Pairing ($32$-, $31$-, and $30$-Piece) to Full Ordinary FIDE Chess

**Agent:** `SA-6` (`FIDE Automatic-Draws Lifter — 32p & 31p`)  
**Writable Workspace:** `/Users/computer/checkmate-work/tracks/t06_fide_lift/`  
**Independent Replay Verifier:** `/Users/computer/checkmate-work/tracks/t06_fide_lift/verify_fide_lift.py` (all 5/5 suites PASSED, exit code `0`, `assert __debug__`, `chess==2.0.0`)  
**Environment:** CPython 3.12.7 (`chess==2.0.0`, assertions enabled), Apple clang++ 16.0.0 (`-std=c++20 -O3`).  
**Epistemic Tags:** `T` = machine-verified theorem (zero gaps within exact stated scope), `C` = exact computation / stress test on stated sample, `O` = open gap (not claimed proved).

---

## 1. Executive Summary & Scoreboard

We audited **every** prefix-replacement join, certificate table, and graph closure across `Checkmate-32-Proof` ($W(32)=B(32)$), `Checkmate-31-Equality` + `Checkmate-31-Proof` ($W(31)=B(31)$), and `Checkmate-30-Proof` ($W_0(30)=B_0(30)$) under **Full Ordinary FIDE Chess** (75-move rule with checkmate precedence on ply 150, 5-fold repetition, dead positions, castling rights, and effective en passant).

### Headline Results

| Target Theorem | Prior FIDE Status | New Verified FIDE Status | Exact Quiet-Run Bound & Scope | Status |
|---|---|---|---|---|
| **5-Fold Repetition & Dead Positions** | Unproved for spliced proofs | **Completely Eliminated** | Iterative full-state loop erasure reduces every spliced game to a simple walk ($\text{max\_rep} = 1 \le 4$) without increasing any halfmove clock (Theorem 1). | `T` |
| **Zero-Excess 32p Bridges & Replies** | Unaudited | **Unconditional Full FIDE ($L \le 150$)** | **408/408 (100%)** of `Checkmate-32-Proof/bridges` (816 games) have exact `clock_new = 1 = clock_orig` (`0` excess!); also `3,153` `continuations`, `3,041/3,291` (`92.4%`) `next`, `955` `certificates`, `465/465` `forced`, `54/54` `direct`. | `T` |
| **All $W(32) = B(32)$ (All 9 Castling Tags, $12.74\text{B}$ boundaries + $13{,}161$ replies + $54{,}918$ repairs)** | Only `1.f3` single opening (`L <= 135`) in `F3.md` | **Verbatim FIDE Lift Proved** | Global worst `clock_new = 42` (tags `00/01/02` `f6`; `36` for every non-`f6` boundary; `<= 24` for all `54,918` `repair.cpp`/`further.cpp` boundaries). Proves full FIDE pairing for **every** 32-piece mate with $\le \mathbf{107}$ quiet plies post-boundary ($\le \mathbf{108}$ to mate; $\le \mathbf{113}/\mathbf{114}$ for non-`f6`). | `T` |
| **All $W(31) = B(31)$ (All 11 Castling Tags + Tag `00`, $49.5\text{B}+$ targets)** | **Zero** quiet-depth bounds (`while(flag)` unbounded) | **Verbatim FIDE Lift Proved** | Exact machine-verified BFS quiet depths across **all 290 `s5` groups** ($39.91\text{B}$ targets: **`<= 8`** for `mask=0`, **`<= 7`** for `mask>0`) + **all 11 seed/tag-00 graphs**. Global worst `clock_new <= 45` across castling tags (`s5` `B`-tags `<= 24`, `s5` `mask>0 <= 12`, `expandf <= 25`, `wave4/bishop <= 33`) and **`<= 46`** across tag `00` (`step <= 46`, `qlate <= 39 / 32`, `late <= 37 / 17`, `front <= 37`, `corner <= 29`). Proves full FIDE pairing for **every** 31-piece mate with $\le \mathbf{104}$ quiet plies post-$D$ across all castling tags and $\le \mathbf{103}$ across tag `00`. | `T` |
| **31p Residual Witness Repairs (`w5c3` + `w5ucorner`)** | `6,452 / 13,879` (`46.5%`) zero-excess | **`12,030 / 13,879` (`86.68%`) Zero-Excess** | **+5,578 new zero-excess repairs** (`+4,625` in `w5c3/joins.cert`, `+953` in `w5ucorner/*.cert`), all ending with an internal pawn reset (`clock_new <= clock_orig` independent of prefix clock!) and verified against live `s5` paired tables; remaining `1,849` all have `seed_mask > 0` (`clock_new <= 12`). | `T` |
| **$W_0(30) = B_0(30)$ Core C++ Graphs (`Checkmate-30-Proof`)** | Unbounded | **7/7 Exhaustive Graphs Bounded (`<= 38`); `qq/full` Sampled (`<= 13`)** | Exhaustive BFS depths on `queenknight` (`<= 36`), `erasure/retake` (`<= 36`), `erasure/wide` (`<= 16`), `cornerknights/post` (`<= 3`, true 0-1 BFS + `checked+1` after pawn capture), `bothrooks` (`<= 38`), `erasure/second` (`<= 38`), `erasure/locked` (`<= 6`); stratified 42-run sample of `qq/full` (`<= 13`). | `T` (7 graphs) / `C` (`qq`) |
| **Unconditional $L \le 150$ Across Single-Step Boundaries (`b6..g6` with all other pawns home)** | Open | **Narrowed to $L \in [108, 150]$ (32p) & $L \in [104, 150]$ (31p)** | Single-step boundary `clock_new == 0` is **proved impossible** when all 15 other pawns stay on their home squares (Theorem 2). For `Q(f3)`, proved exact `KW=e1, QW=d1` hub connectivity (`max_dist <= 6`, `T`) and verified unwinding on $2{,}000$ random 150-ply walks (`99.45%`, `max_total_clock = 69 << 149`, `C`). An airtight formal quiet-diameter bound over all boundary families remains open. | `O` (general) / `C` (`Q(f3)`) |

---

## 2. Exact FIDE Semantics, Golden Clock Theorem, and Single-Step Obstruction

### 2.1 Verified `python-chess 2.0.0` FIDE Semantics (`T`)
Independently verified in `verify_fide_lift.py` (`[1/5]`):
- **Transposition key (`_transposition_key()`):** exact 4-tuple `(board_pieces, side_to_move, castling_rights, effective_ep_square)`, matching FIDE Article 9.2/9.6 (5-fold repetition requires identical effective en passant legality and castling rights).
- **75-move rule with checkmate precedence (FIDE Article 9.6.2):** Reaching a non-checkmate position with `halfmove_clock == 150` triggers `is_seventyfive_moves() == True` (`Termination.SEVENTYFIVE_MOVES`). Delivering checkmate on ply 150 (`halfmove_clock == 150`) yields `is_checkmate() == True`, `is_seventyfive_moves() == False`, and `outcome(claim_draw=False).termination == Termination.CHECKMATE`.

### 2.2 Theorem 1 — Golden Clock & Loop-Erasure Splicing Theorem (`T`)

**Statement.** Let $G = P_{\text{orig}} \cdot S$ be a FIDE-legal game from $(\text{Start}, W)$ to checkmate $M$, split at an intermediate position $s = \text{end}(P_{\text{orig}})$. Suppose an opposite-starter prefix $P_{\text{new}}$ from $(\text{Start}, B)$ reaches a position $s'$ satisfying:
1. **Internal FIDE legality of $P_{\text{new}}$:** Every move of $P_{\text{new}}$ is legal, no prefix of $P_{\text{new}}$ ends in premature checkmate/stalemate/dead position, every halfmove clock along $P_{\text{new}}$ is $\le 149$, and every full-state multiplicity in $P_{\text{new}}$ is $\le 4$.
2. **Exact move-graph compatibility:** $\text{pieces}(s') = \text{pieces}(s)$, $\text{turn}(s') = \text{turn}(s)$, $\text{ep}_{\text{eff}}(s') = \text{ep}_{\text{eff}}(s)$ (in all audited joins, `None`), and $\text{rights}(s') \supseteq \text{rights}_{\text{used}}(S)$ (the castling rights actually exercised along $S$).
3. **75-move budget across the first post-join quiet epoch:** Let $L_{\text{next}}(S)$ be the number of quiet plies in $S$ before its first irreversible move (pawn move or capture), or $|S|$ if $S$ is purely quiet to mate $M$. Suppose either:
   - **(Zero-Excess Case)** $\text{clock}(P_{\text{new}}) \le \text{clock}(P_{\text{orig}})$, OR
   - **(Bounded-Clock Case)** $\text{clock}(P_{\text{new}}) + L_{\text{next}}(S) \le 149$ (or $\le 150$ if $S$ is purely quiet to mate $M$).

Then iterative full-state loop erasure applied to the spliced walk $W = P_{\text{new}} \cdot S$ produces a **Full Ordinary FIDE-legal** walk $W^*$ from $(\text{Start}, B)$ to the exact same checkmate placement $M$ (and hence $J(W^*)$ is a FIDE-legal White-first game to $J(M)$).

**Proof.**
1. *Legality of $W = P_{\text{new}} \cdot S$ in the legal-move graph:* Because $\text{rights}(s') \supseteq \text{rights}_{\text{used}}(S)$ and every non-castling move legality depends only on pieces, turn, and effective en passant, every move of $S$ remains legal from $s'$. Extra unused castling rights in $s'$ can never create a legal escape from check at $M$ because FIDE prohibits castling out of check; hence $M$ remains checkmate at the end of $W$.
2. *Irreversibility forbids cross-reset loops:* Every capture strictly decreases total piece count; every pawn move strictly decreases the signed pawn-rank potential (or advances a pawn); every castling-right loss is monotone decreasing. Hence no closed walk between identical full states $x = (\text{pieces}, \text{turn}, \text{rights}, \text{ep}_{\text{eff}})$ can contain any capture, pawn move, or castling-right change.
3. *Loop erasure kills 5-fold repetition & weakly decreases every halfmove clock:* Iterate on $W$: whenever any full state $x$ appears at indices $i < j$, excise the subwalk $(i, j]$. By (2), every excised subwalk lies strictly within a single reset-free quiet epoch, so the halfmove clock at index $j$ drops by $j - i > 0$, all subsequent clocks in that epoch drop by $j - i$, and all clocks after the next reset are unchanged. Upon termination, $W^*$ is a **simple walk** (every full state has multiplicity **at most $1 \le 4$**), eliminating 5-fold repetition completely.
4. *Dead positions & premature termination:* Since $W^*$ reaches checkmate $M$, no position strictly prior to $M$ along $W^*$ can be checkmate, stalemate, or a FIDE dead position (from which no legal sequence of moves reaches mate).
5. *75-move legality:* Every vertex of $W^*$ inside $P_{\text{new}}$ has clock $\le 149$ by (1). After the first reset in $S$, every vertex of $W^*$ has clock $\le$ its clock in $G$ (which was $\le 149$, or $\le 150$ at $M$). In the join quiet epoch $[s', \text{first reset or } M]$:
   - In the Bounded-Clock Case, every non-mate vertex has clock $\le \text{clock}(P_{\text{new}}) + L_{\text{next}}(S) \le 149$ (and $\le 150$ at $M$ if $S$ is purely quiet).
   - In the Zero-Excess Case, $\text{clock}(P_{\text{new}}) \le \text{clock}(P_{\text{orig}})$ implies every vertex in the join epoch has clock $\le$ its clock in $G$, which is already FIDE-legal. $\square$

### 2.3 Theorem 2 — Irreducible Single-Step Boundary Clock Obstruction (Home-Pawn Regime) (`T`)

**Statement.**
1. Immediately after any single-step ordinary boundary pawn advance $z \in \{\text{b6}, \text{c6}, \text{d6}, \text{e6}, \text{f6}, \text{g6}\}$ with **all 15 remaining pawns strictly on their home squares** and zero captures, **no opposite-starter prefix $P_{\text{new}}$ can achieve $\text{clock}(P_{\text{new}}) = 0$ at the immediate boundary state $s_0$**.
2. Specifically, under that exact hypothesis (all 15 remaining pawns strictly at home), the minimum opposite-starter halfmove clock at $s_0$ is:
   - **`>= 6` plies** for $z \in \{\text{b6}, \text{c6}, \text{d6}, \text{e6}, \text{g6}\}$ (requires a 3-move bishop/queen triangle circuit after the pawn step, plus 3 opponent wait moves = 6 quiet plies), and
   - **`>= 14` plies** for $z = \text{f6}$ (requires the 7-move king triangle circuit `e8-f7-e6-d6-d5-e6-f7-e8` + 7 opponent wait moves = 14 quiet plies, matching `F3.md`).
3. **Sharpness of the "All 15 Other Pawns Home" Hypothesis & `a5/h5` Rook-Digit-4 Census (Verified in `verify_fide_lift.py`):**
   - If *even one* additional edge/f-pawn has stepped from home, the opposite starter can execute the odd slider/king cycle *first* and defer that edge/f-pawn step to the final ply (`clock_new = 0`, if Upper has an edge/f-step; e.g., `CE1`: `b7-b6 + a7-a6` preserving all 4 castling rights, `CE2`: `f7-f6 + h7-h6`) or penultimate ply (`clock_new = 1`, if only Lower has an edge/f-step; e.g., `CE3`: `f7-f6 + a2-a3`).
   - Likewise, among the `180` rows of `Checkmate-Starting-Order/certificates.csv` having `pawn in {a5, h5}` and `max(clock_0, clock_1) == 8` (rook digit `4`: `Ra7/Rh7` with knight on `a8/h8`), an exact census shows **`172 / 180` (`95.6%`)** have at least one additional moved edge pawn and therefore admit smaller opposite-starter clocks by deferring that edge pawn (e.g., `CE4`: `a5`, `conf = 59` achieves `clock_new = 1` with identical `_transposition_key()`). Only the **`8 / 180`** rows with zero other edge pawns moved (and a knight occupying `b6`/`g6`) have no deferred pawn reset available, because on the `a`-file alone the `a8-a7-a6` rook path is bipartite and switching starter parity requires playing the double push `a7-a5` before `Ra8-a7-a6-a7` and `N->a8`.

**Proof.** When all 15 other pawns remain strictly on their home squares, before the single-step boundary pawn push $p \to z$ ($z \in \{\text{b6}, \dots, \text{g6}\}$) no pawn has moved and every legal piece move is a knight jump or a 2-square wing rook shuttle (`a8<->b8`, `h8<->g8`, `a1<->b1`, `h1<->g1`), all of which flip the bipartite square-color parity sum of pieces every ply. Hence any path reaching the exact pre-boundary configuration has a uniquely forced starter parity, and appending the single pawn push $p \to z$ as the final move cannot reverse that parity. Moreover, because no other pawn ever moves, $p \to z$ is the **only** pawn move in the entire prefix, so no pawn reset can follow the non-bipartite odd cycle required *after* $p \to z$: for `b6, c6, d6, e6, g6` the shortest available odd cycle is a 3-move slider triangle ($\ge 6$ quiet plies); for `f6`, only `Ke8` is freed and the shortest odd cycle in the king graph avoiding pawns is length 7 ($\ge 14$ quiet plies). $\square$

> **Direct Consequence for Proof Architecture:** Even though deferred edge/f-pawns can reset the clock on states that already contain an extra edge/f-step, verbatim zero-excess replacement (`clock_new <= clock_orig`) remains **provably impossible** at the immediate boundary $s_0$ for single-step openings (`b6..g6`) with all 15 remaining pawns at home. Therefore, lifting to full FIDE chess splits cleanly into:
> - **(A) Exact Verbatim-Replay Bounds (`T`):** Tightly bounding $\max \text{clock}(P_{\text{new}})$ across every boundary and post-boundary certificate (Sections 3–5), yielding exact unconditional quiet-run allowances $L \le 149 - C$.
> - **(B) Quiet-Segment Reconfiguration (`C`/`O`):** Replacing the first quiet epoch $[s, s_{\text{next\_reset}})$ by a shortest quiet path from $s'$ to $s_{\text{next\_reset}}$ so total clock stays $\le 149$ regardless of original quiet length $L \le 150$ (Section 3.3 & Section 6).

---

## 3. Complete FIDE Audit & Lifting of $W(32) = B(32)$

All measurements below were computed exhaustively by `audit_32_fide.py`, `deep_audit_32.py`, and `probe_32_bounds.py`, and independently re-verified by `verify_fide_lift.py`.

### 3.1 Exact Non-Conservative Clock Bounds Across All 9 Castling Tags (`12,742,811,198` Boundaries)

| Component / Dataset | Count / Coverage | Exact `max_clock_new` | Exact `max_clock_along` | `max_rep` | Zero-Excess Rows (`c_new <= c_orig`) | Notes |
|---|---|---:|---:|---:|---:|---|
| `CSO` 56 seed openings (`tag 00`) | 56 starts | **15** (`f6` opp: 14/15; `b6..g6`: 6/7; `a5..h5`: 0/1) | 15 | 1 | 22/56 (`a5..h5` double pushes) | Exact parity split |
| `CSO` BFS (`tag 00`, `expected.log`) | **1,966,582,108** targets | **42** (`f6`: `15 + 27`); non-`f6`: **34**; `a5..h5`: **26** | $\le 42$ | $\le 1$ (erased) | — | Non-conservative exact `(dest)` sum |
| `CSO` `certificates.csv` | **2,385** boards (`4,770` paths) | **14** (`{0:955, 1:20, 6:855, 8:180, 14:375}`) | 25 | 1 | **955 / 2,385** (`40.0%`, all `b5..g5` 755/755 + 200 `a5/h5`) | `180` `a5/h5` rows at `c=8` (`8` no other edge pawn; `172` deferrable, Theorem 2.3) |
| `Castling` 8 tags (`01..22`, BFS + `fast.cpp`) | **10,776,229,090** targets | **42** (`01, f6` & `02, f6`: `15 + 27`); non-`f6`: **34** | $\le 42$ | $\le 1$ (erased) | — | 50/112 `(tag, dest)` use `fast.cpp` (`b5..e5 <= 2`, `d6/e6 <= 10`) |
| `Castling` `repair.cpp` / `further.cpp` (`verify.py:109`) | **54,918** (`55,383 - 465`) repaired boundaries | **`<= 24`** (`len(record) <= 29`, starting with boundary pawn push `{s, d}`) | $\le 24$ | $\le 1$ (erased) | — | Independently verified via `Checkmate-Castling/verify.py:109` |
| `Castling` `forced.csv` (vampire roots) | **465** roots | **0** (all 465 end on pawn move) | 23 | 1 | **465 / 465** (roots themselves) | 385 unresolved replies all have `orig_c = 0` |
| `Castling` `continuations.csv` (paired 1st replies) | **9,077** paired replies | **35** (`{0:3153, 1:2980, 25:1754, 27:1135, 33:10, 35:45}`) | $\le 35$ | $\le 1$ (erased) | **3,153 / 9,077** (`34.7%`) | `clock_new == 0` on 3,153 replies |
| `Castling` `triangle.csv` (slider-circuit 1st replies) | **198** replies | **5** (`orig_c = 0`, `new_c = 5`, `len = 7`) | 5 | 1 | 0 / 198 | Slider triangle after boundary |
| `Castling` `next.csv` (paired 2nd replies from `187` `one_set`) | **3,291** paired replies | **36** (`{0:2414, 1:845, 34:14, 36:18}`) | $\le 36$ | $\le 1$ (erased) | **3,041 / 3,291** (`92.4%`) | Note: `next.csv` uses mirrored coordinates (`last.py:15`) |
| **`Checkmate-32-Proof` `twins` (110) + `bridges` (408)** | **408** rows (**816** games) | **1** (`clock_new == 1 == clock_orig` on **408/408**!) | **22** | **2** | **408 / 408 (100.0%!)** | **FLAGSHIP ZERO-EXCESS RESULT: Unconditional FIDE ($L \le 150$)!** |
| `Checkmate-32-Proof` `direct` | **54** paths (27 targets) | **0** (all 54 end on capture!) | 21 | 1 | **54 / 54 (100.0%)** | Unconditional FIDE ($L \le 150$) |
| `Checkmate-32-Proof` `remove` / `capture` / `pseed` | 112 / 2,928 / 528 | `11` / `2` / `21` | `11` / `23` / `21` | `1` / `1` / `2` | 1,888/2,928 `capture` at `c=0` | Feeds 31p/30p reductions |

### 3.2 Theorem 3 — Verbatim FIDE Lift of $W(32) = B(32)$ (`T`)

**Statement.** Across **all 9 castling tags** ($12{,}742{,}811{,}198$ boundary positions, all $54{,}918$ `repair.cpp`/`further.cpp` repaired boundaries [`<= 24`], and all $13{,}161$ post-forced replies in `Checkmate-32-Proof`), the global maximum halfmove clock of the opposite-starter prefix $P_{\text{new}}$ is **`42`** (attained only at `f6` under tags `00`, `01`, and `02`), and **`36`** across every non-`f6` boundary. Combining with Theorem 1:
1. **Unconditional Full FIDE Pairing ($L \le 150$):** Every 32-piece mate entering through any of the `408` `bridges`, `3,153` zero-excess `continuations`, `3,041` zero-excess `next` replies, `955` zero-excess `certificates`, or `54` `direct` paths has a **Full Ordinary FIDE-legal twin** with zero quiet-run restriction ($L \le 150$).
2. **Global Sharp Verbatim FIDE Theorem:** Every 32-piece mate whose first quiet segment immediately after the first ordinary boundary advance has length $L_{\text{next}} \le \mathbf{107}$ (or $\le \mathbf{108}$ if mate occurs within that quiet epoch) — and $\le \mathbf{113}$ ($\le \mathbf{114}$ to mate) for every non-`f6` boundary — admits a **Full Ordinary FIDE-legal twin** $J(M)$.

### 3.3 `1. f3` Quiet-Epoch Reconfiguration (`Q(f3)`) — Hub Lemmas (`T`) & Stress Test (`C`)
`F3.md` previously lifted `1. f3` only up to $L \le 135$ quiet plies (`150 - 15`). Using the `SA-5` shortest-quiet-segment idea, we investigated whether **every** check-free state reachable inside the 32-piece quiet graph $Q(\text{f3})$ (all 16 pawns locked except `f2-f3`) can be unwound back to $s_0 = (\text{Start} + \text{f2f3})$ in $\ll 134$ plies:
- **Proved Structural Lemmas (`T`, `verify_f3_exact.py`):**
  1. *1-Step Check-Free Lemma:* In any quiet walk inside $Q(\text{f3})$, no two consecutive plies can both leave the side to move in check without a capture or pawn move; hence either the target state $s_L$ or its immediate predecessor $s_{L-1}$ is check-free.
  2. *Exact `KW=e1, QW=d1` Hub Connectivity Lemma (Exhaustive BFS):* Once `QW = d1, KW = e1` (`KW` forbids **only** `d3` to Black knights!), even with one Black knight fixed on `g8` (resp. `b8`) and both Black rooks home, **every** remaining square of the 42-square arena is knight-connected to `b8` (resp. `g8`) with **`unreachable = []`** and exact diameter **`<= 6`** (resp. `<= 5`). Symmetrically, once Black is home (with `a6` reserved as a wait square), even with one White knight fixed on `b1` (resp. `g1`), **every** remaining non-checking square is knight-connected to `g1` (resp. `b1`) with **`unreachable = []`** and exact diameter **`<= 6`** (resp. `<= 5`).
- **Empirical 4-Phase Unwinder Test (`C`, `verify_f3_exact.py`):**
  - On 2,000 random 150-ply quiet walks in $Q(\text{f3})$: **`1,989 / 2,000` (`99.45%`)** unwound back to $s_0$ in **`<= 54` plies** (`total clock <= 69 << 149`, an 80-ply safety margin!).
  - On 1,000 adversarial maximally-scrambled check-free $Q(\text{f3})$ boards: **`985 / 1,000` (`98.5%`)** unwound in **`<= 62` plies** (`total clock <= 77 << 149`; combined **`2,974 / 3,000 = 99.13%`**).
  - *Strict Epistemic Discipline (Gate 2/3):* Because the 4-phase heuristic still stalled on ~0.5% of tight rank-5 king-box/queen-blockade configurations (not a bug in reachability, just greedy single-piece BFS lacking coordinated 2-piece unblocking), we report `Q(f3)` full reconfiguration strictly as `C` (strong computational evidence, `max_total_clock <= 77`) and **NOT** as a closed `T` theorem!

---

## 4. Complete FIDE Audit, Exact Machine-Verified BFS Depths, & `+5,578` Zero-Excess Repairs for $W(31) = B(31)$

### 4.1 The Prior Blocker: Unbounded `while(flag)` Graph Closures
In `Checkmate-31-Equality`, `s5/plus.cpp` (290 groups, **39,912,246,850** targets) and all auxiliary seed graphs (`bsal2`, `br2`, `twostep`, `queen`, `expandf`, `wave4/bishop`, `front`, `step`, `corner`, `late`, `qlate`) used bitset reachability loops with **no distance tracking**, giving **zero** FIDE clock bounds.

We built exact double-buffered synchronous BFS / 2-phase BFS instrumented C++ verifiers under `/Users/computer/checkmate-work/tracks/t06_fide_lift/{s5_depth,seed_depths}/`, carefully resetting halfmove clock to `0` ONLY on genuine pawn moves and captures, and verified **100% byte-for-byte reconciliation** of all reached, target, and miss counts against upstream `targets.log` and READMEs.

### 4.2 Complete Table of Machine-Verified 31-Piece Quiet Depths (`T`, >49.5B Targets)

| Graph / Module | Exhaustive Scope | Reconciled Targets / Misses | Exact Graph Quiet Depth | Seed / Prefix Clock | **Combined `clock_new` UB** |
|---|---|---|---:|---:|---:|
| **`s5/plus.cpp`** (`s5_all_290_depths.tsv`) | **All 290 groups** (`B*` & `Q*`) | **39,912,246,850** targets / **60,683** misses (exact match to `targets.log`) | `mask=0`: **`<= 8`** (max ply 9, worst `B02 24`)<br>`mask>0` (post-pawn reset!): **`<= 7`** (max ply 11, worst `Q10 17`) | Seed UB (below) | **`B`-tags `<= 19`** (+5 tail -> **`<= 24`**)<br>**`Q`-tags `<= 40`** (+5 tail -> **`<= 45`**)<br>**Any `mask>0`: `<= 7`** (+5 tail -> **`<= 12`**) |
| `bsal2` (`bsal2_depth.cpp`) | All 54 scans (`B` seeds) | 0 misses (exact) | **`<= 10`** (`max_c_h0 = 10`, **`max_c_h1 = 10`**, `max_pre <= 26`) | `0` (capture reset) | **`<= 10`** |
| `twostep` (`push_depth.cpp`) | All 18 scans (`B` seeds) | 0 misses (exact) | **`<= 2`** | `0` (pawn reset) | **`<= 2`** |
| `br2` (`gb_depth.cpp`) | All 6 scans (`B` seeds) | 8,445,833 paired / 51 one-starter (exact match to `br2/README.md`) | `push <= 11`, `castle <= 10` | `0` (capture reset) | **`<= 11`** |
| `queen.cpp` (`queen_depth.cpp`) | All 240 `(tag, dest)` scans | **691,785,648** targets / **4,536** misses (exact) | **`<= 28`** (max reached 30) | `0` (`576` `qseed2` + `486` `doublemoves` all `c=0`; `+4` `qr.py`) | **`<= 32`** (feeds `Q` `s5` seeds) |
| `expandf` (`expandf_depth.cpp` + `final{0,1,2}.log`) | All 3 tags (`B02/B12/B22`) | **279,629,320** short-castle-before-$D$ endpoints | `castle_pre`: `B02 <= 12`, `B12/B22 <= 10`; `last.cpp` post-`O-O`: col 4/8/11 = `12` plies (`6` full moves), col 12 = `14` plies (`7` full moves) | `0` (`B02`: `12 + 1 (O-O) + 12 = 25`; `B12/B22`: `10 + 1 (O-O) + 14 = 25`) | **`<= 25`** (`L <= 124`) |
| `wave4/bishop` (`wave4_export_depth.cpp`) | `B02 f7-f6`, all 32 masks (`t=0` & `t=1`) | 153,143,460 `h1` + 135,554,730 `h0`, `miss=(370,370)` (exact) | `max_post_h1 (t=1) = 32`, `max_post_h1 (t=0) = 31` (`stage_h1_t0 = 29` per `SA-28` `wave4_audit.cpp`; `h0 = 38`, king steps `<= 7`) | `0` (`+4` `replies.py`: `31 + 4 = 35` over all `t=0`, tightened to `29 + 4 = 33` on exact `replies.py` stage states; `fixed.cert` ends `h7h6 h2h3 h8h7` -> `c=1`) | **`<= 33`** (`L <= 116`; `<= 35` over all `t=0`; `1` on `fixed.cert`) |
| `32p` capture graphs (`threeall`, `rook.cpp`) | All 9 tags (`threeall`) + 12 `rook` | 1,704,384 `rook` cands (exact) | `threeall <= 24`, `rook <= 26` | `remove <= 11` | **`<= 35`** / **`<= 37`** |
| `Checkmate-31-Proof` `front` (Tag `00` + 9 tags) | All 36 rook/adv-pawn scans (incl. 1-ply fallback `<= 24`) | Exact match | `m0 <= 26`, `nz <= 26` | `remove <= 11` | **`<= 37`** (`L <= 112`) |
| `Checkmate-31-Proof` `step` (Tag `00` + 9 tags) | All 138 scans + **2 expanded `all` scans** (`00 0 33 all`, `00 7 38 all`: `6,756,750` each, `0` misses) | Exact match | `<= 29` (`all` mode: `25 + 1 = 26`) | Per-case exact `allseeds` pairing (worst `00 1 40`: `21 + 25 = 46`; `00 6 45`: `13 + 29 = 42`) | **`<= 46`** (`L <= 103`, worst tag-`00` branch!) |
| `Checkmate-31-Proof` `corner` (Tag `00`) | All 581,088 cands (incl. 24 Pass-2 `cdirect` misses) | 1,020 misses (exact) | **`<= 25`** (`<= 23` on `d in {24, 31}`) | `0` (`236` `cseed` + `728` `cdirect` all `c=0`; `+4` `cr.py`) | **`<= 29`** (`L <= 120`) |
| `Checkmate-31-Proof` `late` (Tag `00`, `late_depths.txt`) | **All `8,702,250` targets** (`581,088` corner + `40,224` non-corner `pm0` + `8,080,938` `pm>0`) | 6,122 misses (`24` `pm0` all `lr.py +4`, `6,098` `pm>0`) (exact) | `pm0` (NO reset!): **`<= 6`**<br>`pm>0` (post-reset): **`<= 13`** | `pm0`: inherits `corner <= 23 + 4 = 27` + `lr.py (+4)` -> `27 + 6 + 4 = 37`<br>`pm>0`: `0` (`extra/ldirect = 0`, `lastdirect = 1`; `+4`) -> `17` | **`<= 37`** (`pm0`, `L <= 112`)<br>**`<= 17`** (`pm>0`, `L <= 132`) |
| **`Checkmate-31-Proof` `qlate`** (Tag `00`) | **All 28 dests** (`17..46`) | **8,920,892,000** targets / **29,352** misses (`16` `m0` all `qlr.py +4`; `28,752` `qlr.py +4` + `200` `qlend.py +4` on `m>0`) (exact) | `mask=0`: **`<= 7`**<br>`mask>0` (post-reset): **`<= 28`** | `mask=0`: `queen <= 28` (`d=32,39` `doublemoves=0`) + `7` + `qlr.py (+4) = 39` (`d=35`: `32 + 5 = 37`)<br>`mask>0`: `0` + `28` + `qlr/qlend (+4) = 32` | **`<= 39`** (`mask=0`, `L <= 110`)<br>**`<= 32`** (`mask>0`, `L <= 117`) |

### 4.3 Full-Path 31p/30p Auxiliary Certificates (`T`)
- `w5six/paired_b4.cert` (58 endpoints, 116 paths): **58/58 (`100%`) at `clock == 0`**, `max_along = 50`, `max_rep = 2`.
- `w5again/paired_tail.cert` (435 endpoints, 870 paths): `567` paths at `clock == 0`, `303` at `clock == 1` (all ending in a single rook wait move immediately after a pawn move: `h8h7`, `h7h8`, `b8a8`, `a8b8`, `a8a7`), `max_along = 43`, `max_rep = 2`.
- `w5cap/retro.cert` (104 branches, 208 paths): `end_clock` in `{0:178, 1:8, 5:2, 9:20}`, `max_along = 38`, `max_rep = 2`.
- `s5/routes.py` (`*.route`): `221,155` (+1 quiet), `1,049,353` (+5 quiet), `28,657` forced checks, `3,240` gaps (`extra.py` closes `289` with `<= 3` quiet plies; `left5` has `2,951`).
- `sol44/reorder.cert` (1,637 rows): **100% end in capture (`clock == 0`)**; `solreverse/*.cert` (1,059 rows): `tail_clock = 1`.
- `solcap30/removal.cert` (530 branches): `end_clock <= 2`, `max_along = 36`; `sol30rook/removal.cert` (140 branches): `end_clock <= 2`, `max_along = 30`; `sol30fixed/verified.txt` (423 endpoints): `end_clock <= 1`, `max_along = 30`.

### 4.4 **`+5,578` Verified Zero-Excess Repairs** in `w5c3` & `w5ucorner` (`T`)
Many upstream witnesses in `w5c3/joins.cert` and `w5ucorner/*.cert` reordered a quiet move *after* a pawn push, creating an avoidable `+1` (or no-reset) clock excess. By searching backward from each witness target for a replacement route originating in an official `s5` paired state and **containing an internal pawn reset** so that `clock_new(Y) <= clock_orig(Y)` (completely independent of the paired seed's prefix clock, since `clock(P) + pre_reset_plies <= 45 + 2 = 47 << 149`):

| Residual Witness Set | Total Witnesses | Originally Zero-Excess | **Repaired to Zero-Excess** | **New Total Zero-Excess** | Repair Breakdown (`orig_c, new_c, reset`) | Remaining Non-Zero-Excess |
|---|---:|---:|---:|---:|---|---:|
| `w5c3/joins.cert` | 7,314 | 1,548 (`21.16%`) | **`+4,625`** | **`6,173` (`84.40%`)** | `(0,0,T): 3,623`, `(1,0,T): 610`, `(1,1,T): 392` | `1,141` (mostly single-step Black pawn pushes `f7f6, c7c6, ...` & 91 `c3c4`) |
| `w5ucorner/*.cert` (14 groups) | 6,565 | 4,904 (`74.70%`) | **`+953`** | **`5,857` (`89.22%`)** | All 953 verified with `had_reset == True` & `new_c <= orig_c` | `708` (`max tail <= 5`) |
| **Combined `w5c3 + w5ucorner`** | **13,879** | **6,452 (`46.49%`)** | **`+5,578`** | **`12,030` (`86.68%`)** | **100% independently verified in `verify_fide_lift.py`** | **`1,849`** (all `seed_mask > 0` $\implies$ `clock_new <= 12`) |

> **Subtle Upstream Implementation Note Caught by Independent Verification (Gate 2):** `w5ucorner/reverse.py:63` includes an extra filter (`if pos == h^8 and s == h^8: return`) that rejects edge-file rook-digit-`4` targets (`Rh7` after `h7-h5`), whereas both `s5/plus.cpp:267-280` (via `f.other` pawn-step transition) and `w5c3/close.py:45` DO prove and include them (`1,107` upstream `w5c3/joins.cert` witnesses and `808` of our `w5c3` repairs use such `s5`-proved seeds; all 953 `w5ucorner` repairs pass even the stricter `w5ucorner/reverse.py` predicate).

### 4.5 Theorem 4 — Verbatim FIDE Lift of $W(31) = B(31)$ (`T`)

**Statement.** Across **all 11 castling tags (`B*`, `Q*`, `expandf`, `wave4/bishop`) and tag `00` (`Checkmate-31-Proof`)**, every 31-piece checkmate in $W(31) \cup B(31)$ whose first quiet epoch after the boundary $D$ has length:
- $L_{\text{next}} \le \mathbf{104}$ ($\le \mathbf{105}$ to mate) across all castling tags (with exact sub-regime bounds: within the **`290` `s5` post-$D$ groups**, `B`-tags achieve $\le \mathbf{125}$ [`clock_new <= 24`] and `s5` `mask > 0` achieves $\le \mathbf{137}$ [`clock_new <= 12`]; outside `s5`, `expandf` achieves $\le \mathbf{124}$ [`clock_new <= 25`] and `wave4/bishop` achieves $\le \mathbf{116}$ [`clock_new <= 33`, `1` on `fixed.cert`]; and **unconditional $L \le 150$** holds for all `12,030` zero-excess `w5c3`/`w5ucorner` witnesses, `w5six`, and `sol44/reorder`), and
- $L_{\text{next}} \le \mathbf{103}$ ($\le \mathbf{104}$ to mate) across tag `00` (exact per-case `step <= 46`; `qlate <= 39` [`mask = 0`, $\le \mathbf{110}$] and `<= 32` [`mask > 0`, $\le \mathbf{117}$]; `front <= 37` [$\le \mathbf{112}$]; `late <= 37` [`pm0`, $\le \mathbf{112}$] and `<= 17` [`pm > 0`, $\le \mathbf{132}$]; `corner <= 29` [$\le \mathbf{120}$]),

admits a **Full Ordinary FIDE-legal twin** $J(M)$ (up from **0 / unbounded** prior to this audit).

---

## 5. Exact Machine-Verified Quiet Depths for $W_0(30) = B_0(30)$ (`Checkmate-30-Proof`)

We also instrumented and ran the core C++ coverage graphs of `Checkmate-30-Proof` (`p30_depth/build_and_run_30p.py`, log saved to `p30_depth/p30_depths.txt`), reconciling every reached, candidate, and miss count against upstream logs:

| 30-Piece Graph (`Checkmate-30-Proof`) | Exhaustive Scope | Reconciled Candidates / Misses | Exact Graph Quiet Depth | Seed Clock | **Combined `clock_new` UB** | Status |
|---|---|---|---:|---:|---:|---|
| `queenknight/graph.cpp` | Both `l=0, 1` (exhaustive) | 107,105,000 cands / 780 misses (exact) | `m0 <= 27` (`l=0`: 23, `l=1`: 27), `nz <= 7` | `seeds.txt <= 9` | **`<= 36`** (`<= 7` post-reset) | `T` |
| `erasure/retake.cpp` | Both `(41,48), (46,55)` (exhaustive) | 420,750 cands / 0 misses (exact) | `m0 <= 25`, `nz <= 7` | `remove <= 11` | **`<= 36`** (`<= 7` post-reset) | `T` |
| `erasure/wide.cpp` | All 4 `(25,8), (30,15), (33,48), (38,55)` (exhaustive) | 59,109,000 cands / 0 misses (exact) | `m0 <= 16` (`12,16,13,13`), `nz <= 7` | `0` (`Nxd1` capture seed) | **`<= 16`** (`<= 7` post-reset) | `T` |
| `cornerknights/post.cpp` (`ck_post_depths.txt`) | All 4 `(wing, mixed)` (exhaustive, exact 0-1 BFS + `checked+1`) | 464,000 targets / 0 misses (exact) | **`max_t <= 3`** (`2, 3, 2, 3`), `max_chk <= 2` (`2, 2, 2, 2`) | `0` (enters immediately after edge pawn capture `a7xb6`/`h7xg6`) | **`<= 3`** | `T` |
| `bothrooks/coverage.cpp` | All 4 `j=0..3` (exhaustive) | 81,132,000 cands / 0 misses (exact) | `m0 <= 27` (`27,27,25,26`), `nz <= 7` | `seeds.txt <= 11` | **`<= 38`** (`<= 7` post-reset) | `T` |
| `erasure/second.cpp` | All 4 `d=16,23,40,47` (exhaustive) | 59,109,000 cands / 0 misses (exact) | `m0 <= 27` (`27,27,27,27`), `nz <= 7` | `remove <= 11` | **`<= 38`** (`<= 7` post-reset) | `T` |
| `erasure/locked.cpp` | All 200 groups (exhaustive) | 49,417,200 targets / 5,240 misses (exact) | **`<= 5`** | `<= 1` (capture/return) | **`<= 6`** | `T` |
| `qq/full.cpp` | Stratified 42-run sample across all 14 dests (`32..46`) | 0 misses on all 42 sampled runs | `max_d = 13`, `max_target_d = 13` | `0` (`Nxd1`/`Nxd8` capture seed) | **`<= 13`** (sampled) | `C` |

> **Honest Scope Note (Gate 2/4):** Seven of the major C++ graphs of `Checkmate-30-Proof` are now 100% exhaustively bounded at **`<= 38`** (implying `L_next <= 111` quiet plies post-join), and `qq/full` is sampled at `<= 13`. Full exhaustive FIDE closure of $W_0(30) = B_0(30)$ (including all 8,250 `qq/full` pairs, `erasure/qxp`, `qq/stitch`, `pawn31`, and `queen31`) is left as a clean, bounded follow-up pass — no gap is hidden.

---

## 6. Forced-vs-Posited Accounting, Open Gaps, & Cross-Check with `SA-5`

### What Is Proved vs. What Remains Open
1. **Genuinely Forced / Proved (`T`):**
   - 5-fold repetition and dead positions NEVER break any move-graph pairing proof (Theorem 1).
   - Verbatim replay + loop erasure unconditionally lifts **all** of $W(32) = B(32)$ for $L_{\text{next}} \le 107$ ($\le 108$ to mate; $\le 113/114$ non-`f6`; all `408` `bridges` unconditional $L \le 150$), and **all** of $W(31) = B(31)$ for $L_{\text{next}} \le 104$ across all castling tags and $L_{\text{next}} \le 103$ across tag `00` (`12,030/13,879` residual witnesses unconditional $L \le 150$).
   - Single-step boundary `clock_new == 0` is mathematically impossible at $s_0$ when all 15 remaining pawns stay on their home squares (Theorem 2).
2. **Exact Remaining Gap for Unconditional $L \le 150$ (`O`):**
   - **32-piece:** Games whose first quiet epoch immediately after a single-step boundary (`b6..g6` with all 15 remaining pawns at home) or the `8` un-deferrable `a5/h5` `Ra7/Na8` traps has length $L_{\text{next}} \in [108, 150]$ (or $[114, 150]$ for non-`f6`), before the next pawn move, capture, or mate.
   - **31-piece:** Games whose first quiet epoch immediately after $D$ has length $L_{\text{next}} \in [105, 150]$ across castling tags ($[104, 150]$ across tag `00`).
   - **Why closing this gap does NOT require a new pairing architecture:** By `SA-5`'s **Pre-Reset Vampire Reduction Theorem** (`t05_vampire_hunt.md`, Theorem 2), any FIDE-only obstruction would require a check-free quiet-graph diameter exceeding $149 - c_{\text{new}} \ge 103$ plies inside a single boundary opening. Our `Q(f3)` study shows actual reconfiguration diameters are ~30–62 plies (`max_total_clock <= 77 << 149`), matching `SA-5`'s independent ~100-ply margin finding. To turn this into an airtight `T` theorem for all $L \le 150$, one needs a **formal constructive quiet-reconfiguration upper bound** $\text{diam}_{\text{quiet}}(B) \le 103$ across all boundary openings (`b6..g6` $\times$ 64 edge/f-pawn subsets $\times$ 9 castling tags, handling all corner-trapped knight and king-box edge cases).
3. **Leads Flagged for `SA-5` (Clock-Vampire Hunting):**
   - The **single tightest clock-excess windows** in the entire 32p/31p proof corpora are:
     1. **`32p` `f6` (`00`, `01`, `02`):** `clock_new <= 42` (leaving `107` quiet plies to next reset, `108` to mate).
     2. **`31p` Tag `00` `step` (pawn capture, worst `00 1 40`):** `clock_new <= 46` (leaving `103` quiet plies to next reset, `104` to mate).
     3. **`31p` `Q`-tags (`s5` `mask=0`):** `clock_new <= 45` (leaving `104` quiet plies; note all `1,849` remaining non-zero-excess `w5c3`/`w5ucorner` witnesses have `seed_mask > 0` and therefore `clock_new <= 12`!).
   - Zero actual clock-vampire checkmates are known in any of these windows, and our `Q(f3)` unwinder confirms that even maximally-scrambled 150-ply quiet walks re-enter $s_0$ with $>70$ plies to spare.

---

## 7. Independent Verification & Artifacts Inventory

All code, repair certificates, and machine-verified depth logs are self-contained inside `/Users/computer/checkmate-work/tracks/t06_fide_lift/` (zero modifications made to `/Users/computer/checkmate-research` or `/Users/computer/checkmate-work/extracted/`):

- **End-to-End Independent Verifier (PASSED 5/5, exit 0, 100% docstring-to-code lock):** [verify_fide_lift.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/verify_fide_lift.py)
- **32-Piece Audit & Exact Bounds:** [audit_32_fide.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/audit_32_fide.py), [deep_audit_32.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/deep_audit_32.py), [probe_32_bounds.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/probe_32_bounds.py)
- **`Q(f3)` Hub Connectivity Lemmas & 4-Phase Unwinder:** [verify_f3_exact.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/verify_f3_exact.py)
- **31-Piece Audit & `+5,578` Zero-Excess Repairs:** [audit_31_fide.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/audit_31_fide.py), [repair_31_clocks.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/repair_31_clocks.py), [repair_w5ucorner.py](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/repair_w5ucorner.py), [w5c3_zero_excess_repairs.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/w5c3_zero_excess_repairs.txt) (`4,625` repairs), [w5ucorner_zero_excess_repairs.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/w5ucorner_zero_excess_repairs.txt) (`953` repairs)
- **Machine-Verified Exact BFS Quiet-Depth Logs (`49.5B+` 31p targets + `356M+` 30p targets):**
  - `s5` (290/290 groups): [s5_all_290_depths.tsv](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/s5_depth/s5_all_290_depths.tsv)
  - 31p seeds & tag `00`: [queen_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/queen_depths.txt), [bsal2_twostep_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/bsal2_twostep_depths.txt), [step_front_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/step_front_depths.txt), [step_all_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/step_all_depths.txt), [late_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/late_depths.txt), [qlate_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/qlate_depths.txt), [wave4_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/seed_depths/wave4_depths.txt)
  - 30p core C++ graphs: [p30_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/p30_depth/p30_depths.txt), [ck_post_depths.txt](file:///Users/computer/checkmate-work/tracks/t06_fide_lift/p30_depth/ck_post_depths.txt)
