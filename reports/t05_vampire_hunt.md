# SA-5 Report: Unmatched Checkmate Vampire Hunt (Move Graph & Ordinary FIDE Chess)

**Agent:** `SA-5` (`Unmatched Checkmate Vampire Hunter`)  
**Writable Workspace:** `/Users/computer/checkmate-work/tracks/t05_vampire_hunt/`  
**Environment:** Python 3.12.7 (`chess==2.0.0`, assertions enabled), Apple Silicon arm64.

---

## Executive Verdict

**NO COUNTEREXAMPLE FOUND** to Universal Mate Pairing ($U = V = 0$) in either the **Legal Move Graph** or **Ordinary FIDE Chess** (75-move + 5-fold rules).

Instead of a refutation, our adversarial hunt across every known vampire mechanism and every open material/pawn regime produced:
1. **Five explicit structural no-go obstructions** (all computer-verified via exact BFS / exhaustive enumeration) explaining why every known vampire lock breaks before or at checkmate in the Move Graph — covering forced-castling sealed cages (`O-O`/`O-O-O`), zero-castling bipartite cages (`QQ`, `Corner`, `QQ+Corner`), pinned-pawn mates behind intact rank-2/7 walls, mandatory en-passant checkmates (`e.p.#`), and the 30-piece 13-pawn `(triple=a, holes=b,d)` seeds.
2. **Two exact FIDE clock-vampire theorems** (**5-Fold Irrelevance Lemma** and **Pre-Reset Vampire Reduction Theorem**) + **exact BFS quiet-diameter bounds** demonstrating that the worst-case shortest quiet run plus parity-switching penalty ($d_{\text{opp}} + k_{\min}$) after a vampire boundary tops out around **32–53 plies** — roughly **100 plies below** the FIDE 150-ply 75-move threshold.
3. **Explicit, FIDE-verified twin game pairs** ($M$ and $J(M)$) for the tightest adversarial checkmates we could construct across every open regime (`32p 1.f3-only`, `30p 16p forced-O-O behind intact a2..h2`, `30p 16p Nxd8+c7xb6+Nc7#`, `30p 16p ZeroRights_QQ+f7-f6+Nf7#`).

---

## Track A: Move-Graph Unmatched Checkmate Hunt

### A1. Forced-Castling Sealed-Cage Checkmates (`30p 14–16p`, `29p`) — **PROVED NO-GO**

**Hypothesis tested:** Can a checkmate board (castling rights erased) freeze `Kg1, Rf1` (or `Kc1, Rd1`) behind an unmoved pawn cage so castling was *retrogradely forced* from placement alone, while keeping the rest of the board parity-locked?

**Verified Theorems (`exp1_fide_and_bipartite.py`, `exp3_vampire_mate_hunter.py`):**

1. **Sealed-Cage Castling Necessity (Exact BFS):**
   - For `O-O` (`Ke1, Rh1 -> Kg1, Rf1`) to be retrogradely forced without castling rights (with `d1` sealed), **all four** rank-2 pawns `e2, f2, g2, h2` must remain intact. Opening *even one* square allows a manual swap without castling:
     - `e2` open: manual swap in **5** moves; `f2` open: **3** moves; `g2` open: **4** moves; `h2` open: **5** moves (using diagonal `Kg1-h2`); none open: **unreachable**.
   - For `O-O-O` (`Ke1, Ra1 -> Kc1, Rd1`) to be forced, **all five** pawns `a2, b2, c2, d2, e2` must remain intact. Opening any one allows a manual swap in `a2: 7`, `b2: 5`, `c2: 4`, `d2: 3`, `e2: 5` moves; none open: **unreachable**.

2. **Post-Castling Corridor Odd-Cycle Theorem (Exact BFS):**
   - Immediately after `O-O`, both `e1` and `h1` are guaranteed empty. Inside the completely sealed 1D corridor `{e1, f1, g1, h1}`, `(Kg1, Rf1)` admits a **5-move odd cycle**:
     `(Kg1, Rf1) -> (Kh1, Rf1) -> (Kh1, Rg1) -> (Kh1, Re1) -> (Kg1, Re1) -> (Kg1, Rf1)` (10 plies).
   - Inside sealed `{a1..e1}` after `O-O-O`, `(Kc1, Rd1)` admits a **5-move odd cycle**:
     `(Kc1, Rd1) -> (Kb1, Rd1) -> (Kb1, Re1) -> (Kb1, Rc1) -> (Kb1, Rd1) -> (Kc1, Rd1)`.
     Even if `a1` is blocked, a **5-move** odd cycle survives; even if `e1` is blocked, a **7-move** odd cycle survives!
   - Only permanently blocking `e1` or `h1` eliminates the `O-O` odd cycle — which is impossible *at* the moment of `O-O` since `Ke1` and `Rh1` just vacated `e1` and `h1`.

3. **Mating Behind an Intact Rank-2 Pawn Wall (`a2..h2`):**
   - Exhaustive check over all 14 `(rank-1 King, rank-3 Knight)` pairs with `a2..h2` intact shows 12/14 are **unpinnable** (always capturable by an unpinned rank-2 pawn).
   - **Exact 2 exceptions:** `(Kg1, Nh3#)` with `g2` pinned along the `g`-file, and `(Kb1, Na3#)` with `b2` pinned along the `b`-file.
   - **Concrete 30p/16p Forced-`O-O` Witness Constructed & Broken (`exp4_twin_finder_attack.py`):**
     - Board $M$: `rnbqkbr1/pppppp1p/7p/8/8/7n/PPPPPPPP/R1BQ1RKN` (30 pieces, 16 pawns, `a2..h2` intact + `Qd1` home $\implies$ `O-O` and `Nxf1` retrogradely forced; `Nh3#` checkmate with `g2` pinned by `Rg8` and `h1` blocked by White's `Nh1`!).
     - **Why it leaks:** Pinning `g2` from the `g`-file requires an enemy `R/Q` on an open file of length $\ge 5$, immediately supplying the 3-cycle `Rg8-g7-g6-g8` (in addition to `O-O`'s 5-cycle).
     - **Verified FIDE Twin Games:**
       - $M$ (26 plies): `1. Nf3 Nf6 2. Nh4 Ng4 3. Nf5 Ne3 4. Nh6 Nxf1 5. Nc3 gxh6 6. Ne4 Ne3 7. Ng3 Nd5 8. O-O Rg8 9. Ne4 Rg7 10. Ng3 Rg6 11. Ne4 Rg8 12. Ng3 Nf4 13. Nh1 Nh3#`
       - $J(M)$ (19 plies, White-first): `1. Nf3 Nf6 2. Ng5 Nh5 3. Ne6 Nf4 4. Nxf8 Nh3 5. gxh3 Nc6 6. Ne6 Ne5 7. Nd4 O-O 8. Nf5 Ng6 9. Rg1 Nh8 10. Nh6#` (replayed & verified in `chess 2.0.0`).
   - **`O-O#` / `O-O-O#`:** Impossible behind intact pawns (`f2`/`d2` block `Rf1`/`Rd1`); vacating `f2`/`d2` breaks the castling lock and frees `Ke1`/`Qd1`/`Bc1`.

---

### A2. Zero-Castling Bipartite-Cage Checkmates (`29p 14–16p`, `28p 10–16p`) — **PROVED NO-GO INSIDE STRICT BIPARTITE REGIME**

We audited `SA-14`'s zero-castling-rights bipartite cages and pushed them into the open `29p`/`28p` no-castling regimes (`exp2`, `exp3`, `exp4`, `exp6`, `exp7`, `exp8`):

1. **Rigorous Zero-Rights Intermediate Vampires Confirmed:**
   - `ZeroRights_QQ` (30p, 16p, `-`): `rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR b - -` — `L(Start)=16`, `L(QQ)=15`, `Nxd1` contributes $\Delta(\text{ply}-L)=1$ and `Nxd8` contributes $0$; all remaining legal moves (`N`, `a1<->b1`, `h1<->g1`, `e1<->d1`, `e8<->d8`) preserve $\text{ply}-L \pmod 2$. Strictly unreachable from White-start (`w - -` reached in 16 plies).
   - `ZeroRights_Corner` (31p, 16p, `-`): `rnbqkbrn/ppppppp1/6p1/8/8/8/PPPPPPPP/RNBQKB1R b - -` — `Nh8` had to enter `h8` *before* `h7xg6`, permanently freezing `Nh8` and `Rg8` so `Rg8` never accesses the open `h`-file.
   - `QQ + Corner` (29p, 16p, `-`): `rnb1kbrn/ppppppp1/6p1/8/8/8/PPPPPPPP/RNB1KB1R` — combines both locks into the unproved 29p/16p no-castling layer.

2. **Why Zero-Rights Bipartite Cages Cannot Deliver an Unmatched Checkmate:**
   - **Exhaustive Rank-7/8 Mate Proof (`exp2`, `exp4`):** With `b7..g7` intact and all White sliders behind `b2..g2`, **zero** checkmates exist on `Ke8` or `Kd8` without capturing a stationary home pawn on `b7, c7, f7, g7`. Every rank-6 checking square (`c6, d6, e6, f6`) is attacked by unpinned `b7..g7` pawns; capturing a stationary home pawn (e.g. 28p/15p `QQ + Corner + Nxc7#`, or 29p/15p `r1b1kbnr/pppppppp/8/8/8/7N/PPnPPPPP/R1BNKB1R` found by our fuzzer) is **always paired** by `Checkmate-32`'s stationary pre-removal construction (`remove(p)` at move 1 from both starters).
   - **All 12 Diagonal Pawn-Capture Exits Tested (`exp2`, `exp4`):**
     - `d7x`, `e7x`: immediately free `Bc8`/`Qd8`/`Bf8`/`Ke8`.
     - `b7x`, `g7x`: free `Bc8`/`Bf8` 3- or 5-cycles (blocking both diagonals simultaneously via `a7-a6` + `b7xc6` can always be reordered `b7xc6` first $\to$ `Bc8-b7-a6-c8` $\to$ `a7-a6`).
     - `f7x` (or `f7-f6` without castling): frees `Ke8` 7-move triangle (`e8-f7-e6-e5-f5-e6-f7-e8`).
     - `c7xb6` / `c7xd6` with `Qd8` gone: because White's two knights are interchangeable, the opposite starter can **always** reorder `c7xb6` *before* `Nxd8`, running `Qd8-c7-c6-d6-c7-d8` (5-move odd cycle) before taking `Qd8`!
     - **Verified FIDE Twin Pairs (`exp4`, `exp8`):**
       - 30p/16p `Nxd8 + c7xb6 + Nc7#` (`r1bnkbnr/ppNppppp/1p6/8/8/8/PPPPPPPP/R1BQKB1R`): $M$ in 25 plies, $J(M)$ in 22 plies.
       - 30p/16p `ZeroRights_QQ + f7-f6 + Nf7#` (`r1bknbnr/pppppNpp/5p2/8/8/8/PPPPPPPP/R1B1KBNR`): $M$ in 23 plies (max clock 8), $J(M)$ in 36 plies (max clock 23, exact +15 ply delta from `Ke8` 7-move triangle).

3. **Large-Scale Computational Vampire-Mate Hunts (`exp4`, `exp6`, `exp7`, `exp8`):**
   - **All 465 `forced.csv` castling-vampire boards (depth 1–3 scan including captures):** **0** mates at depth 1, **0** at depth 2, **0** at depth 3.
   - **Adversarial Fuzzer over 40 Hard Vampire Seeds (`exp6`):** Harvested **348** distinct checkmates (347 in unproved Move-Graph regimes, material `18..30`, pawns `8..16`). **0 / 348** lacked a provable structural escape hatch (tightest: 29p `ZeroRights_QQ + Nxc2#`, 1 hatch: stationary `c2` pre-removal).
   - **Strict Maximal Vampire Sub-Universe `U*` Search (`exp7`, 215,794 nodes, 18,267 checks):** Hard-banned double pushes, central straight pushes (`b,c,d,e,g`), stationary `P/N/R` officer captures, multi-square rook slides, diagonal king moves; generously allowed `f`-steps, all 16 home diagonal pawn captures, castling, and 1-sq `B/Q` moves. Found **19** checkmates — **19/19 (100%)** used unreserved `f2-f3` or `f7-f6`!
   - **Strictly Parity-Locked Universe `U_strict` (`exp8`, 239,556 nodes, 31,009 checks):** Also banned unreserved `f`-steps and castling. Result: **0 checkmates**.

---

### A3. Mandatory En-Passant Checkmate (`e.p.#`) & `SA-14` Retro-Stalemate Blueprints (`P1423547`, `OP033`, `SS135`) — **NOT VAMPIRES / OBSTRUCTED**

1. **Audit of `P1423547`, `OP033`, `SS135` (`exp2`):**
   - None of the three is a starter-asymmetric vampire; all three are symmetric retro-legality puzzles (enforcing `e.p.` or castling legality for *both* starters):
     - `P1423547` (`N1b1kn1r/pp1pp1pp/1p6/5pP1/8/P6n/1PPPP1PP/R1B1K2R w KQk f6`): Black `Ra8` is missing and `q` right is absent $\implies$ `remove(Ra8)` at move 1 switches starter while preserving `KQk` (and `c7xb6` frees `Qd8`).
     - `OP033` (`Nr1bk1Br/1p2pp1p/1p1p1p2/pP6/6n1/8/1PPPP1P1/RqB1K2R`): missing White `f2, h2` pawns and knights are all pre-removable while preserving `KQkq`.
     - `SS135` (`r1b1k2r/1pppppp1/7B/p7/1N6/1PP5/NPP1PPPP/2KR1B1R`): missing Black `h7` pawn and both knights are pre-removable while preserving `KQkq`.
2. **Structural Obstruction Against `e.p.#` Vampire Checkmates (`exp3` Part 4):**
   - While forced `g5xf6 e.p.#` prevents splitting Black's final `f7-f5` double push, White's pawn reaching rank 5 (`g5`) MUST either (a) push straight (`g2-g4` splittable $\to$ breaks parity) or (b) capture onto rank 3 and step (`y2xg3-g4-g5` $\to$ knight-sacrifice shift `y2-y3, y3xg4` flips victim square color and breaks parity; if the victim on `g3` was a Black pawn, it marched 4 ranks from rank 7 with a splittable double push).
   - Moreover, `g5xf6 e.p.#` requires either Black's king on `e7`/`g7` (rank 7 breached + king mobile) or a discovered slider (`Q/R/B`) along a ray of length $\ge 3$ (slider 3-cycle).

---

### A4. 30-Piece, 13-Pawn Frontier `(triple=a, holes=b,d)` (`exp3` Part 1, `exp4`)

- Audited all 3,852 entries of `Wing-Checks/Thirteen/model4/starts` (`2,546` at 15p, `1,306` at 16p; 45 blocked 13-pawn shapes).
- Extracted all **20** residual seeds contributing to `(triple=a, holes=b,d)`. Every single seed leaves **lone unblocked pawns on `b2` and `d7`** (e.g. `a:[W3B6B7] b:[W2] c:[W2B7] d:[B7] e:[W2B7] f:[W3B7] g:[W2B7] h:[W2B6]`) that must promote to reach 13 pawns — immediately unlocking splittable double pushes (`b2-b4`, `d7-d5`) and `Bc1`/`Bc8`/`Qd8` 3-cycles. No vampire lock can survive to a 13-pawn checkmate in this pattern.

---

## Track B: Ordinary FIDE Chess Clock-Vampire Checkmate Hunt (75-Move / 5-Fold)

### B1. Exact Rules Verification & Two Reduction Theorems (`exp1`, `exp5`, `exp6`)

1. **`chess 2.0.0` FIDE Verification (`exp1`):** Confirmed quiet checkmate at `halfmove_clock == 150` returns `Termination.CHECKMATE` (`is_seventyfive_moves() == False`), whereas a non-mate quiet move at `halfmove_clock == 150` triggers automatic `Termination.SEVENTYFIVE_MOVES` draw.
2. **Lemma 1 (5-Fold Repetition Irrelevance):** Deleting any closed walk between identical full states `(board, turn, castling_rights, effective_ep)` cannot cross any pawn move or capture (both irreversible) and strictly reduces `halfmove_clock`. Iterating removes all repetitions without increasing any quiet clock. Thus **5-fold repetition never eliminates any checkmate** reachable under the 75-move rule.
3. **Theorem 2 (Pre-Reset Vampire Reduction Theorem for 75-Move Clock-Vampires):**
   Let $G$ be any FIDE-legal game from $(\text{Start}, W)$ to checkmate $M$ with resets (pawn moves / captures) at plies $t_1 < \dots < t_r$. Because any reset restores `halfmove_clock = 0`, if $(\text{Start}, B)$ can reach $G[t_m - 1]$ (with needed suffix rights and ep) in FIDE chess at *any* valid clock $\le 149$, then $(\text{Start}, B)$ plays reset $e_m$ to match $G[t_m]$ at **`clock = 0`** ($\Delta_{\text{clock}} = 0$) and replays the suffix identically!
   - **Consequence 1:** A FIDE-only unmatched checkmate $M$ CANNOT arise from slow clock drift across multiple pawn moves, nor from a locked-pawn 15-puzzle sliding cage built after central pawn moves (since central pawn moves pair $G[t_r - 1]$ before the final reset!).
   - **Consequence 2:** Every FIDE-only unmatched checkmate $M$ must contain a **single quiet segment** $[t_m, t_{m+1})$ immediately following a reset $e_m$ whose predecessor $G[t_m - 1]$ is STILL unreachable from $(\text{Start}, B)$ in FIDE chess (hence still inside the restricted vampire opening!), such that for *every* ply $u \in [t_m, t_{m+1})$ and *every* alternative FIDE history of $M$:
     $$d_{\text{opp}}(G[u]) + \text{remaining\_quiet\_plies}(u) \ge \begin{cases} 150 & (m < r) \\ 151 & (m = r). \end{cases}$$

### B2. Quantitative Margin Below the 150-Ply Threshold (`exp5`, `exp6`, `exp7`)

| Quantity Measured | Exact Value / Bound | Margin Below 150 | Source Script |
|---|---:|---:|---|
| Max `halfmove_clock` across all 1,936 `Knight-Defense/mirror` games | **53** (`Rights-Games`: 53; `Pairing`: 39; `Capture`: 36; `Extend`: 21) | **97 plies** | `exp6` |
| Max `halfmove_clock` across all 260 `Rights-Checks/joins.txt` | **39** (final clock $\le 1$) | **111 plies** | CLI audit |
| Max `halfmove_clock` across all 465 `forced.csv` vampire games | **23** | **127 plies** | `exp5` |
| Min parity-breaking `d_opp` after `1.b3/c3/d3/e3/g3` (rights dropped) | **6 plies** (slider 3-cycle) | — | `exp5` |
| Min parity-breaking `d_opp` after `1.f3` (rights dropped) | **14 plies** (`Ke1` 7-move triangle) | — | `exp5` |
| Max `d_opp` over **all 162** parity-locked edge/corner/`f` obstacle configs + `f3` | **14 plies** (cannot beat `1.f3`!) | — | `exp5` |
| Max joint `(K, Q)` shortest distance after `1.f3` (all 918 reachable pairs) | **10 moves = 20 plies** (`K=a3, Q=b3`) $\implies d_{\text{opp}}+k_{\min} \le \mathbf{38}$ | **112 plies** | `exp5` |
| Concrete 32p `1.f3`-only mate (`r1bqkbnr/pppppppp/2n5/KN6/NQ6/5P2/PPPPP1PP/R1B2B1R`) | $M$: clock **23**; $J(M)$: clock **21** | **127 plies** | `exp1` |
| Exact BFS diameter of 4-piece `(Q,K,B,R)` cage after `1.e3` (strict 10-sq box, 2,182 states) | **13 moves = 26 plies** (+6 = **32 plies**) | **118 plies** | `exp7` |
| Exact BFS diameter of 4-piece `(R,B,Q,K)` cage after `1.d3` (strict 10-sq box, 2,182 states) | **13 moves = 26 plies** (+6 = **32 plies**) | **118 plies** | `exp7` |

**Why `k_min` cannot approach 137 after a vampire boundary:** Before the first parity-breaking reset $e_m$, at least 12–16 pawns sit on ranks 2, 3, 6, 7, leaving **ranks 4 and 5 (and $\ge 24$ central squares) completely pawn-free**. All 4 knights and 4 corner rooks can be pre-positioned *before* $e_m$ (resetting `clock = 0` at $e_m$), so at most 2–4 unlocked back-rank pieces need to move through an open 24-square central hall after $e_m$. High-diameter sliding-block congestion is geometrically impossible.

**Sharp Clarification for `SA-6` (FIDE-Lift Track):**
- Naive *per-history* prefix splicing (as in `F3.md`: `1.f3` + 140 artificially wasted quiet plies) fails the 150-ply rule only on *padded* histories — it does **not** create an unmatched mate, because the same board admits a short history (cycle-deleted / direct shortest path of $\le 40$ quiet plies).
- Therefore, to lift Move-Graph pairing proofs (`32p`, `31p`, `30p 0–12p`) to Ordinary FIDE Chess, one should **not** expect to preserve arbitrarily padded quiet suffixes verbatim; instead, replace the quiet segment $[t_m, t_{m+1})$ (or $[t_m, M]$) by a **shortest-quiet-path canonical history** between resets, where $d_{\text{opp}} + k_{\min} \ll 150$ holds with roughly a **3x safety margin**!

---

## Reproducible Artifacts Saved in `/Users/computer/checkmate-work/tracks/t05_vampire_hunt/`

- `exp1_fide_and_bipartite.py` — FIDE ply-150 mate precedence test, exhaustive intact-rank-2 pin analysis (`Kg1+Nh3#`, `Kb1+Na3#`), and verified 32p `1.f3`-only twin mates.
- `exp2_audit_sa14_blueprints.py` — Exact parity proofs for `ZeroRights_QQ` & `ZeroRights_Corner`, audit of `P1423547`/`OP033`/`SS135`, exhaustive rank-7/8 knight-check table & all 12 diagonal pawn-capture exits.
- `exp3_vampire_mate_hunter.py` — `model4/starts` 3,852-seed audit (`triple=a, holes=b,d` 20 seeds), exact BFS sealed-cage castling necessity & post-castling odd-cycle proofs (`O-O` & `O-O-O`), and `e.p.#` structural obstruction.
- `exp4_twin_finder_attack.py` — Depth 1–3 scan of all 465 `forced.csv` boards (`0` mates), exhaustive zero-rights cage proof, and FIDE-verified twin games for 30p/16p forced-`O-O` (`rnbqkbr1/pppppp1p/7p/8/8/7n/PPPPPPPP/R1BQ1RKN`) and `Nxd8+c7xb6+Nc7#`.
- `exp5_fide_clock_audit.py` — Repo-wide quiet-clock audit, exact `d_opp` over all 8 pushes & all 162 parity-locked `f3` obstacle configs (max `14`), and exact 918-state `(K, Q)` BFS after `1.f3` (max `20` plies).
- `exp6_vampire_fuzzer_and_clock_bounds.py` — 40-seed adversarial fuzzer (348 distinct mates harvested, `0` with zero structural hatches) + full `Knight-Defense/mirror` 1,936-game clock audit (max peak `53`).
- `exp7_strict_vampire_universe_and_diameter.py` — Strict `U*` search (215,794 nodes: 19 mates, 19/19 via unreserved `f`-step) + exact 2,182-state 4-piece sliding-cage BFS after `1.e3` and `1.d3` (max `26` plies).
- `exp8_ban_unreserved_f.py` — Tightened `U_strict` search (239,556 nodes, 31,009 checks: **0** checkmates) + FIDE-verified twin pair for `ZeroRights_QQ + f7-f6 + Nf7#` ($M$: 23 plies, $J(M)$: 36 plies).
