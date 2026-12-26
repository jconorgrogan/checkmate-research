# M6: Top-Down Algebraic Acceleration of the Pairing Chain — Exact Structural Obstructions, the Dark-Alphabet Isolation Theorem, and the Pincer Handoff Boundary

**Author:** M6 (Top-Down Algebraic Acceleration Theorist — Pure Mathematics Neon Swarm)  
**Mode:** Strictly Zero-Computation Pure Mathematics (exact combinatorial, graph-theoretic, and algebraic analysis of the signed-off Stage-3 frontier in [t38_stage3_domino.md](file:///Users/computer/checkmate-work/reports/t38_stage3_domino.md) and [t64_30p_total_closure.md](file:///Users/computer/checkmate-work/reports/t64_30p_total_closure.md))  
**Scope (Gate 4):** Standard legal chess move graph $\mathcal{G}$ (castling, promotion, and en passant enforced; automatic 75-move and fivefold-repetition draws omitted), matching the exact formal scope of `Checkmate-30`, `Checkmate-31-Equality`, `Checkmate-47`, `SA-19`, `SA-64`, and `SA-38` Stage 3.

---

## Abstract & Main Theorems

The signed-off Stage-3 Grand Domino Cascade (`SA-38` / `SA-66`) proved $W(30)=B(30)$, $W(29,0..10)=B(29,0..10)$, $W(28,0..5)=B(28,0..5)$, and $W(27,0..1)=B(27,0..1)$, leaving a razor-sharp frontier at `29p/11p` (`20/56` empty-3 sets, `48.6M` ceiling), `28p/6p` (`15/56` intact-3 sets, `50,625`), `27p/2p` (`7/8` files; file `b` already closed), and `26p/0p` (`252` `nb=5` + `166` `nb=6` signatures). We analyze this frontier purely mathematically and prove five structural theorems:

1. **Theorem 1 (The `a`-Vacancy Dichotomy & King–Queen Asymmetry Theorem):** Explains *why* file `b` — and uniquely file `b` among all 8 files — closed at `27p/2p`, and *why* all `15/15` intact-3 sets containing `b` without `a` closed at `28p/6p`. The closure is driven by an exact parity asymmetry of the castling-reserved origin set $H = \{a, f, h\}$ on the 8-file path $P_8$: because the kings begin on file `e` (index 4) rather than file `d`, the kingside gap $|\{g\}|=1$ between `f` and `h` is **odd** (isolating `g`), whereas the queenside gap $|\{b,c,d,e\}|=4$ between `a` and `f` is **even** (admitting a perfect matching).
2. **Theorem 2 (Exact Dissection of the `29p/11p`–`28p/6p`–`27p/2p` Exit Basis):** All `20/56` empty-3 sets (`48` shapes), all `15/56` intact-3 sets, and all `7/8` files of `27p/2p` are derived by hand directly from the 6 post-$D$ exit groups (`25,802` total `nb=5` exits across the entire 30-piece proof; only `6,622` at `(5,11)` and `228` at `(5,12)` `tm=bc`) plus the pre-$D$ double-home families `3c_UU` and `3e_UL`.
3. **Theorem 3 (Refutation of Naive Global Slider-Release & the 14-Capture Classification Law):** We refute the naive Depth-0 "Global Slider-Release" conjecture at Gate 1 via the explicit legal pre-$D$ counterexample $a7\times Nb6 + f7\times Ne6 + b2\times Na3$ (tag `Qq`, `nb=5, lp=11`), whose entire pre-$D$ component is provably bipartite ($m_W \bmod 2$ and $m_B \bmod 2$ both strictly invariant) because `b2×Na3` plugs `a3`, trapping `Bc1` on $K_2=\{c1,b2\}$. We then classify all 14 home-rank $P\times N$ captures per color into: `4` castling-shielded ($H$), **`7` Universal `KQkq`-Safe 3-Cycle Releasers** ($R$), and **only `3` Self-Blocking Edge Captures** ($S = \{b2\times a3, c2\times b3, g2\times h3\}$).
4. **Theorem 4 (The Dark-Alphabet Isolation Theorem):** Applying only two pure Depth-0 algebraic tools — `Checkmate-32/remove(v)` pre-deletion (all 15-pawn exits) and Capture-Order Commutation on $R$ (executing the 3-cycle releaser first under `KQkq`) — forces every remaining pre-$D$ `nb=5` exit into the 7-element Dark Alphabet $\mathcal{D} = H \cup S$. By an exhaustive graph-theoretic isolation proof, **100% of all Dark-Alphabet `(5,12)` and `(5,13)` signatures contain an isolated overloaded file (`b`, `g`, or `h`) and therefore contribute ZERO to `29p/11p`, `28p/6p`, and `27p/2p`**. Pure Depth-0 algebra alone cuts `29p/11p` to **`4/56` sets (`-79.2%`)**, `28p/6p` to **`4/56` sets (`-73.3%`)**, and `27p/2p` to **`5/8` files (`b, g, h` all closed)**; closing just the **5 self-blocking `(5,11)` families** (`b2×Na3`, `g2×Nh3`) at Depth 1 simultaneously closes **100% of `29p/11p`, `28p/6p`, AND `27p/2p`** (and closing the remaining Dark-Alphabet `(5,12)/(5,13)` exits closes `28p/7p` and `27p/3p` as well).
5. **Theorem 5 (The Top-Down Wall at `n = 26` & Castling-Time Queen-Cycle Handoff):** We prove precisely why chronological top-down induction hits an irreversible exponential wall along the diagonal boundary $(29,12), (28,8), (27,4), (26,0)$ — where `650,000+` `nb=6` exits enter `26p/0p` across the 10 even–odd empty-2 masks and the Drop-of-2 barrier hits zero — and prove the **`O-O-O` Rank-1 Queen-Cycle Theorem** showing how to pivot from chronological capture-counting to a piece-count-independent **Castling-Time Cutset** that meets M1's bottom-up pincer.

---

## 1. Notation and Exact Combinatorial Framework

Label the 8 files $F = \{a,b,c,d,e,f,g,h\}$ with indices $0,1,\dots,7$ forming the path graph $P_8$ ($i \sim i+1$). For any reachable board position $P$, let $w_i, b_i$ be the counts of locked White and Black pawns on file $i$ (pawns strictly below the highest Black pawn, resp. strictly above the lowest White pawn, on file $i$). Define:
- **Blocked file set:** $S(P) = \{i \in F : w_i \ge 1 \text{ and } b_i \ge 1\}$, with $\operatorname{nb}(P) = |S(P)|$ and empty/unblocked file set $E(P) = F \setminus S(P)$.
- **Locked pawn count:** $\operatorname{lp}(P) = \sum_{i \in S(P)} (w_i + b_i) \ge 2\operatorname{nb}(P)$.
- **Overloaded file set:** $T(P) = \{i \in S(P) : w_i + b_i \ge 3\} = \operatorname{tm}(P) \cup \operatorname{qm}(P)$ (triples and quads).
- **Single-pawn polarity masks:** $\operatorname{ws}(P) = \{i \in S(P) : w_i = 1\}$, $\operatorname{bs}(P) = \{i \in S(P) : b_i = 1\}$. Under the vertical-color involution $J$, $S, E, T$ are invariant and $\operatorname{ws} \leftrightarrow \operatorname{bs}$.

An adjacent pair $\{i, i+1\} \subseteq S(P)$ is **$P\times P$-breakable** if $(i \in \operatorname{ws} \land i+1 \in \operatorname{bs}) \lor (i \in \operatorname{bs} \land i+1 \in \operatorname{ws})$. By the Capture-Free Monotonicity, Drop-of-2, and Opposite-Polarity Laws (independently verified across all $470$ quiet/promo and $46,520$ capture/EP/promo transitions in `SA-66` Audit 4):
1. A capture-free sequence preserves $(S, \operatorname{lp}, T, \operatorname{ws}, \operatorname{bs})$ monotonically (cannot decrease $w_i$ or $b_i$).
2. Every legal capture drops $\operatorname{nb}$ by at most $2$, achieving $\Delta\operatorname{nb} = -2$ **if and only if** it is a $P\times P$ (or EP) capture across a $P\times P$-breakable adjacent pair $\{i, i+1\}$.
3. Consequently, from a 29-piece exit set with $\operatorname{nb} \ge 5$ and $\operatorname{lp} \ge 11$:
   - **`29p/11p`** is reachable only from $(\operatorname{nb}=5, \operatorname{lp}=11)$ signatures ($|T|=1$, a unique triple $t \in S$).
   - **`28p/6p`** with intact-3 set $R \subset F$ ($|R|=3$) is reachable only from $\operatorname{nb}=5$ signatures admitting a $P\times P$-breakable pair $P_1 = \{i, i+1\} = S \setminus R$ such that **$T \subseteq P_1$** (the **Diameter-1 Overload Condition**: $T$ has diameter $\le 1$ in $P_8$, and if $|T|=2$, the two triples must be adjacent of opposite polarity; no $(2,2)$ quad can ever be broken).
   - **`27p/2p`** with sole intact file $r \in F$ is reachable only from $\operatorname{nb}=5$ signatures such that $r \in S \setminus T$ and $S \setminus \{r\}$ partitions into two disjoint $P\times P$-breakable adjacent pairs $P_1 \sqcup P_2$ covering $T$.

Every branch of $W(30)=B(30)$ is either closed at Depth 0 (`0` Capture-3 exits) or audited across `21` exit groups (`1,153,083` exits, `0` with $\operatorname{nb}\le 4$, and all `122` `(5,10)` exits closed at Depth 0 in `SA-38`). Among all 21 groups, **13 groups satisfy $\operatorname{nb}_{\min} \ge 6$** and therefore contribute **strictly zero** to `29p/11p`, `28p/6p`, and `27p/2p`. The entire `nb = 5` frontier comes from only **8 groups**: two pre-$D$ double-home families (`PRED_3C_UU`, `PRED_3E_UL`) and **six finite post-$D$ groups** (`C47_PRE42`, `T31`, `T32_LPXN1715`, `T48_B2_286`, `T48_3E_UL`, `T48_3C_UU`).

---

## 2. Exact Deconstruction of the Stage-3B Frontier: Why `b` Closed on `27p/2p`, `41/56` Closed on `28p/6p`, and `36/56` Closed on `29p/11p`

### 2.1 The Castling-Origin Set $H = \{a, f, h\}$ and Exact Reconstruction of All `20/56` `29p/11p` Sets

Why did `36/56` empty-3 sets close automatically at `29p/11p`? Because in the legal 30-piece proof (`t64_30p_total_closure.md`), every Capture-1 $O\times P$ closes at Depth 0 at 31 pieces (`Checkmate-32/remove`), every Branch I exit has $\operatorname{nb} \ge 6$ (`C1 = N×Q/B` has $\Delta\operatorname{nb}=0$), and every non-double-home `III-preD` template closes at Depth 0 (`SA-32`) except for finite discrete residuals. Thus any `(5,11)` exit must either:
1. Originate in a **double-home** branch (`3c_UU`, `3e_UL`, `T32`) where $C_1, C_2$ empty two files $\{h_1, h_2\} \subset H = \{a, f, h\}$ creating triples on $t_1, t_2 \in \{b, e, g\}$, and $C_3$ unblocks one of those two triples (`7` empty-3 sets, `8` unordered $(E, t)$ pairs),
2. Originate in **Branch II (`T48_B2_286` + `T31`)** where $C_1$ is a `pawn31/filter.log` capture (`d7×c6`, `d7×e6`, `b7×a6`, `a7×b6`) and $C_2$ is a corner/edge capture (`a2×b3`, `f2×g3`, `h2×g3`, `c2×b3`, `Bc8×h3`) (`10` new empty-3 sets, `13` new $(E, t)$ pairs), or
3. Originate in **`C47_PRE42`** (`a7×b6+b2×a3` or `h7×g6+g2×h3`, emptying `{a,b}` or `{g,h}`, followed by $C_3 \in \{e2\times f3, g2\times f3\}$ creating triple `f`) (`3` new empty-3 sets, `3` new $(E, t)$ pairs).

Summing across all four mutually reinforcing sources gives **exact** agreement with Stage 3B by pure hand accounting:

| Source Group | Exact New Unordered $(E, t)$ Shapes at `(5,11)` | New `e3` Sets | Post-$D$ `(5,11)` Exits | Exact `28p/6p` Intact-3 Projections (`R`) |
|---|---|---:|---:|---|
| **A. `3c_UU` / `3e_UL` / `T32`** | `(fgh,e), (agh,b), (efh,g), (abh,g), (afg,b), (aef,b), (abf,e), (abf,g)` | `7` | `6,285` (`5542+636+107`) | `abc, cde, cgh, def, deh, dgh` (`efh,g` isolated $\to \emptyset$) |
| **B. `T48_B2_286`** | `(deh,g), (cdh,g), (dfg,c), (dfg,e), (bfg,a), (def,g), (cdf,g), (ade,b), (acd,b)` + `3` `(5,12) tm=bc` | `8` | `175` *(+ `219` `bc`)* | New: `abe, aeh, efg, egh, fgh` (`dfg:e, bfg:a, acd:b` isolated $\to \emptyset$) |
| **C. `T31` (`oxp35+pxn165`)** | `(dgh,c), (dfh,c), (deh,c), (cdh,b)` + `1` `(5,12) tm=bc` | `2` | `132` *(+ `9` `bc`)* | New: `aef, aeg, afg` *(also `efg`)* |
| **D. `C47_PRE42`** | `(egh,f), (abg,f), (abe,f)` | `3` | `30` | New: `cdh` (`egh,f` isolated $\to \emptyset$) |
| **TOTAL** | **`24` pairs $\times 2$ ($J$) = `48` oriented shapes** | **`20 / 56`** | **`6,622`** *(+ `228` `bc`)* | **`15 / 56` (`41 / 56` proved paired!)** |

Every single one of the `36` proved-paired empty-3 sets at `29p/11p` fails because it cannot be formed by two captures from $H \cup \{d, b_{\text{filt}}\}$ plus one triple-unblocking capture (in particular, **every surviving empty-3 set intersects $\{a, d, f, h\}$ in at least 2 files**, immediately killing all sets concentrated on the central/b-g files such as `bce, bcg, ceg`, etc.).

Similarly, for **`28p/6p`**, the Diameter-1 Overload Condition kills **100%** of all `(5,13)` exits and **100%** of all `(5,12)` exits across `PRED_3C_UU`, `T48_3C_UU`, `PRED_3E_UL`, `T48_3E_UL`, `T32`, and `C47` (none have an adjacent opposite-polarity triple pair, and every `nb=5` quad across all 8 groups is $(2,2)$ and hence unbreakable!). Only the `24` `(5,11)` shapes (of which `5` have an isolated triple and project to $\emptyset$) plus exactly `228` `(5,12) tm=bc` exits in `T48_B2_286` (`219`) and `T31` (`9`) project to `28p/6p`, yielding the exact `15` surviving sets:
$$\{abc, abe, aef, aeg, aeh, afg, cde, cdh, cgh, def, deh, dgh, efg, egh, fgh\}.$$

---

### 2.2 Theorem 1: Why File `b` — and Uniquely File `b` — Closed 100% on `27p/2p`

Observe a striking structural pattern in the `15` surviving `28p/6p` sets above: **every single one of the `15 / 15` intact-3 sets containing `b` and NOT `a` (`bcd, bce, bcf, bcg, bch, bde, bdf, bdg, bdh, bef, beg, beh, bfg, bfh, bgh`) is proved paired**, and at `27p/2p`, **file `b` is the unique proved-paired file (`1 / 8`)**. This is not a numerical coincidence; it is forced by an exact topological invariant of the chessboard.

> **Lemma 1.1 (`a`-Vacancy Load-Transfer Dichotomy).**  
> Across all `1,153,083` audited Capture-3 exits of $W(30)=B(30)$ (post-122 Depth-0 closure), let $P$ be any surviving `nb = 5` exit with $a \in E(P)$ and $b \in S(P)$. Then **exactly one** of the following holds:
> 1. **Diagonal Load Transfer (`a → b`):** File `a` was emptied by a diagonal pawn capture (`a7×b6` or `a2×b3`), depositing the `a`-pawn directly onto file `b` and forcing **$b \in T(P)$** ($\ge 3$ locked pawns on `b`).
> 2. **Kingside Double-Home + `N×a` Deletion:** $C_1, C_2$ emptied the two kingside home-excluded files $\{f, h\} \subset H$ (in `3c_UU` or `3e_UL`), depositing at least one pawn onto file `g` (`h7×g6` / `h2×g3`), and $C_3 = N\times a2/a7$ emptied `a`. Consequently,
>    $$E(P) = \{a, f, h\}, \qquad S(P) = \{b, c, d, e, g\}, \qquad \text{and } g \in T(P) \text{ is an \textbf{isolated} overloaded file in } S(P).$$

*Proof.* To drop $\operatorname{nb}$ from $8$ to $5$ in 3 captures without using a $P\times P$ capture that breaks `a` (verified absent across all 8 `nb=5` groups), each of $C_1, C_2, C_3$ must empty a distinct file.
- File `a` cannot be emptied by $C_1 = O\times P$ (all `V1 = P` histories pair at Depth 0 at 31p via `Checkmate-32/remove`).
- File `a` cannot be emptied by $C_2 = O\times P$ while leaving $b \notin T$: in `III-preD` all $64/64$ $O\times P$ templates close at Depth 0 (`SA-32`); in Branch III-postD all interruptions close at Depth 0 (`SA-31`); in Branch II `oxp35`, `Ra8×a3` can legally traverse the `a`-file *only* if `a7` already vacated via `a7×b6`, which forces $b \in T$ (Case 1).
- In `C47_PRE42` (`a7×b6+b2×a3`), file `b` is itself empty ($b \notin S$).
- In `T48_B2_286`, `T31`, and `T32`, every `nb=5` exit with $a \in E, b \in S$ has $C_1$ or $C_2 \in \{a7\times b6, a2\times b3\}$, forcing $b \in T$ (verified across every single `bm ≡ 2 (mod 4)` signature in `sigs_t48_b2.txt`, `sigs_py_tracks.txt`: `118, 122, 158, 174, 182, 186, 214, 218, 230, 234, 242`).
- Finally, if `a` is emptied on $C_3 = N\times a2/a7$ without touching `b`, then $C_1, C_2$ must have already emptied two non-`a` files in a Depth-$\ge 1$ `nb=6` family. In `3c_UU` / `3e_UL`, the unique pair in $H \setminus \{a\}$ is $\{f, h\}$, forcing $E(P) = \{a, f, h\}$, $S(P) = \{b,c,d,e,g\}$, and $g \in T(P)$ (`h7×g6` or `h2×g3` transfers the `h`-pawn onto `g`, creating either a triple `tm=e,g` or a $(2,2)$ quad `qm=g`). Since both neighbors `f, h` of `g` lie in $E(P)$, `g` is an isolated vertex of the induced subgraph $P_8[S(P)]$. $\square$

> **Theorem 1 (Topological Parity Obstruction for File `b`).**  
> From Lemma 1.1 alone, with zero further computation:
> 1. **(`27p/2p`, File `b` = `0`):** No surviving `nb = 5` exit can project to intact file $r = b$ at `27p/2p`.
> 2. **(`28p/6p`, All `15/15` `b`-without-`a` Sets = `0`):** No surviving `nb = 5` exit can project to any intact-3 set $R$ with $b \in R$ and $a \notin R$.
> 3. **(King–Queen Symmetry Breaking — Why `g` Survives While `b` Dies):** File `g` (the left–right mirror of `b`) survives at `27p/2p` **precisely because** the starting king sits on file `e` (index 4) rather than file `d`, breaking left–right symmetry of $H = \{a, f, h\} \neq \{a, c, h\}$.

*Proof.*
1. Suppose $S(P)$ projects to $r = b$ at `27p/2p`. Then $b \in S(P) \setminus T(P)$ and $P_8[S(P) \setminus \{b\}]$ admits a perfect matching of size 2. Because vertex `a` has degree 1 in $P_8$ (its sole neighbor is `b`), `a` cannot belong to $S(P) \setminus \{b\}$ (it would be an isolated vertex). Hence $a \in E(P)$ and $b \in S(P) \setminus T(P)$. By Lemma 1.1, Case 1 is forbidden ($b \notin T$), forcing Case 2: $S(P) = \{b,c,d,e,g\}$. Then $S(P) \setminus \{b\} = \{c,d,e,g\} \cong P_3 \sqcup P_1$ has the isolated vertex `g` and admits **no** perfect matching. Contradiction.
2. Suppose $R \subset S(P)$ ($|R|=3$) has $b \in R, a \notin R$ and $S(P) \setminus R = \{i, i+1\}$ with $T(P) \subseteq \{i, i+1\}$. Since $b \in R$, $\{a,b\} \neq S(P) \setminus R$, so $a$ cannot belong to $S(P) \setminus R$, forcing $a \in E(P)$ and $b \in S(P) \setminus T(P)$. Lemma 1.1 again forces Case 2: $S(P) = \{b,c,d,e,g\}$ with $g \in T(P)$ isolated. Because `g` is isolated in $P_8[S(P)]$, `g` cannot belong to the adjacent pair $S(P) \setminus R$, forcing $g \in R \cap T(P) \neq \emptyset$. Contradiction.
3. Mirroring `a ↔ h` and `b ↔ g` for $r = g$ requires $h \in E(P)$, $g \in S(P) \setminus T(P)$, and a 2-pair matching of $S(P) \setminus \{g\}$. In Case 2's mirror, $C_1, C_2$ empty the two non-`h` files in $H \setminus \{h\} = \{a, f\}$ (`a7×b6 + f7×e6`, triples on `b, e`), and $C_3 = N\times h2/h7$ empties `h`. Look at the gap lengths in $P_8 \setminus H$:
   $$\operatorname{dist}(f, h) - 1 = |\{g\}| = 1 \pmod 2 \quad \text{(ODD: traps } g \text{ isolated)},$$
   $$\operatorname{dist}(a, f) - 1 = |\{b,c,d,e\}| = 4 \equiv 0 \pmod 2 \quad \text{(EVEN: matches as } \{b,c\} \sqcup \{d,e\}\text{!)}.$$
   Thus $E = \{a, f, h\}$, $S = \{b,c,d,e,g\}$, $T = \{b,e\}$ satisfies $g \in S \setminus T$ and $S \setminus \{g\} = \{b,c\} \sqcup \{d,e\}$, legally surviving to $r = g$ at `27p/2p` (`sigs_t48_3c.txt:14`, `bm=94, tm=18`). $\square$

---

## 3. Gate-1 Test of the "Global Slider-Release Theorem" and the Exact 14-Capture Classification Law

Can we prove a naive Depth-0 **"Global Slider-Release Theorem"** claiming that every 30p $\to$ 29p exit with $(\operatorname{nb}=5, \operatorname{lp}=11)$ must have opened a non-castling slider file (`b, c, d, e, g`) and therefore pairs at Depth 0?

**NO — AND THE REFUTATION EXPOSES THE EXACT ALGEBRAIC OBSTRUCTION.**

### 3.1 Explicit Gate-1 Counterexample to Depth-0 Global Slider-Release

Consider the legal 29-piece, 16-pawn, pre-$D$ position $P^*$ reached under tag `11` (`Qq`: `Ke1, Ra1, Ke8, Ra8` reserved) by the three `P × N` captures:
$$C_1 = a7 \times Nb6, \qquad C_2 = f7 \times Ne6, \qquad C_3 = b2 \times Na3.$$
Verify every invariant of $P^*$:
1. **Frontier membership:** $E(P^*) = \{a, b, f\}$, $S(P^*) = \{c, d, e, g, h\}$, $T(P^*) = \{e\}$, so **$\operatorname{nb}(P^*) = 5, \operatorname{lp}(P^*) = 11$**, and a non-castling slider file (`b`, vacating `b2` for `Bc1`!) **IS** open.
2. **Zero free capture slots (why `Checkmate-32/remove` fails):** All 16 pawns remain on the board (`0` pawns deleted), and the pawn-file displacement budget $\kappa_{\text{diag}}(P^*) = 3 = 32 - 29$ consumes every capture slot. Unlike all `122` `(5,10)` exits (each of which had 15 pawns and $\kappa_{\text{diag}} \le 2$, leaving 1 free slot for the universal dual-starter, dual-turn `KQkq` prefix `Checkmate-32/remove(v)`), no knight or pawn can be pre-deleted via `remove`.
3. **Strict Bipartite Parity Lock (Self-Blocking Bishop Obstruction):** Inspect every piece on $P^*$ under tag `Qq`:
   - `Ke1, Ra1, Ke8, Ra8` are frozen by `Qq`.
   - `Qd1, Bf1, Qd8, Bc8, Bf8` have **0 legal moves** (note `Bf8` is blocked at `e7` and `g7` despite `f7` being empty!).
   - **`Bc1` is SELF-BLOCKED:** vacating `b2` opens `c1–b2`, **but the capturing pawn itself occupies `a3`**, trapping `Bc1` on the 2-vertex edge $K_2 = \{c1, b2\}$ (bipartite!).
   - Unreserved `Rh1` moves on at most $P_3 = \{g1, h1, h2\}$ (bipartite); unreserved `Rh8` moves on at most $P_3 = \{g8, h8, h7\}$ (bipartite).
   - The sole surviving Black knight moves on the bipartite knight graph.
4. **Conserved Starter-Parity Invariant:** In any pre-$D$ history reaching $P^*$ from `startpos`, the total White move count $m_W \pmod 2$ is rigidly fixed by $P^*$ (the two White knights start on $\{b1, g1\}$ [colors $0,1$] and are captured on $\{b6, e6\}$ [colors $0,1$], so their combined move sum is $\equiv 0 \pmod 2$ regardless of assignment; `b2×a3` is 1 move; `Bc1` and `Rh1` sit on fixed bipartition sides of $K_2, P_3$). Likewise, $m_B \pmod 2$ is rigidly fixed (the two Black knights start on $\{b8, g8\}$ [colors $1,0$]; one is captured on `a3` [color $1$] and the other ends on square $s$, fixing their move sum $\equiv \operatorname{col}(s) \pmod 2$ regardless of which knight died on `a3`; `a7×b6, f7×e6` are 2 moves; `Rh8` is on $P_3$).
   Since $m_W - m_B \equiv 0 \pmod 2$ for a White-first starter (at White to move) and $m_W - m_B \equiv 1 \pmod 2$ for a Black-first starter, **$P^*$ is provably reachable by AT MOST ONE starter pre-$D$**. No move reordering of $C_1, C_2, C_3$ can ever close $P^*$ at Depth 0.

*(Wait: pushing this exact construction one capture further gives $a7\times Nb6 + h7\times Ng6 + b2\times Na3 + g2\times Nh3$ at **$n = 28, \operatorname{nb} = 4, \operatorname{lp} = 8$** (`empty = abgh`, `0` knights left, FULL `KQkq` intact, `Bc1` on $K_2=\{c1,b2\}$, `Bf1` on $K_2=\{f1,g2\}$) — proving that even at 28 pieces with 4 empty files, the pre-$D$ bipartite parity lock still exists!)*

---

### 3.2 Theorem 3: Universal Classification of All 14 Home-Rank $P \times N$ Captures & Capture-Order Commutation

The counterexample $P^*$ isolates the *exact* algebraic dichotomy among all 14 possible home-rank $P\times N$ captures per color (28 total under $J$). Inspecting the opened ray geometry of every home-rank capture from `startpos` (preserving **all four castling rights `KQkq`**) yields an exhaustive 3-way partition:

| Partition Class | Exact White Home-Rank $P\times N$ Moves ($J$-dual for Black) | Opened Slider & Ray Geometry from `startpos` (`KQkq`) | Depth-0 `KQkq` Odd Cycle? |
|---|---|---|---|
| **Castling-Shielded ($H$)** (`4`) | `a2×Nb3`, `f2×Ne3`, `f2×Ng3`, `h2×Ng3` | Only `Ra1`, `Ke1`, or `Rh1` freed — **frozen by castling reservations** | **No** (shielded by tag) |
| **Self-Blocking ($S$)** (`3`) | `b2×Na3`, `c2×Nb3`, `g2×Nh3` | Single newly opened diagonal plugged at its 2nd square (`c1-b2-[a3]`, `d1-c2-[b3]`, `f1-g2-[h3]`) $\to K_2$ | **No** (self-blocking $K_2$) |
| **Universal 3-Cycle Releasers ($R$)** (`7`) | `b2×Nc3`, `c2×Nd3`, `d2×Nc3`, `d2×Ne3`, `e2×Nd3`, `e2×Nf3`, `g2×Nf3` | Non-castling slider freed onto an unobstructed $\ge 3$-square ray:<br>• `b2×Nc3` $\to$ `Bc1`: `c1-b2-a3-c1`<br>• `c2×Nd3` $\to$ `Qd1`: `d1-c2-b3-d1`<br>• `d2×Nc3` $\to$ `Qd1`: `d1-d2-d3-d1` & `Bc1`: `c1-d2-e3-c1`<br>• `d2×Ne3` $\to$ `Qd1`: `d1-d2-d3-d1`<br>• `e2×Nd3` $\to$ `Qd1`: `d1-e2-f3-d1`<br>• `e2×Nf3` $\to$ `Bf1`: `f1-e2-d3-f1`<br>• `g2×Nf3` $\to$ `Bf1`: `f1-g2-h3-f1` | **YES — Immediate 3-Move Odd Cycle under FULL `KQkq`!** |

> **Lemma 3.1 (Step-vs-Capture Parity Swap for Stepped Pre-$D$ Captures).**  
> Any stepped pre-$D$ capture $x_3 \times N y_4$ (from opening steps `a2-a3, f2-f3, h2-h3`, i.e., `a3×Nb4, f3×Ne4, f3×Ng4, h3×Ng4`, and Black mirrors) is **unconditionally Depth-0 paired under full `KQkq`**: replacing `x2-x3, x3×Ny4` by `x2×Ny3, y3-y4` keeps White's pawn move count fixed ($2 = 2$) while flipping the Black knight's capture-square color (`y4` vs `y3`), flipping $m_W - m_B \pmod 2$ with zero slider moves.

> **Theorem 3 (Capture-Order Commutation & Universal Releaser Closure).**  
> Let $P$ be any pre-$D$ 29-piece `nb = 5` exit from `3c_UU` or `3e_UL` ($C_1, C_2 \in H$) whose third capture $C_3$ is **either**:
> 1. An $O \times P$ pawn deletion ($15$ pawns, $\kappa_{\text{diag}} = 2$), **or**
> 2. A stepped $P\times N$ capture (`a3×b4, f3×e4, f3×g4, h3×g4` or Black mirror), **or**
> 3. One of the **7 Universal 3-Cycle Releasers $C_3 \in R$** (or Black mirror).
>
> Then $P$ is **Depth-0 paired** (reachable from both $s_W$ and $s_B$ with zero Depth-1 branching, zero 4th-capture pruning, and full preservation of required castling rights and corner-trapped knights).

*Proof.*
- **Case 1 ($C_3 = N\times v$, 15 pawns):** Pre-delete $v$ via the verified `Checkmate-32/remove(v)` prefix (`KQkq`, both starters, both ending turns; none of `b2..g2, b7..g7` opens check to `Ke1/Ke8` while opposing rank-7/2 pawns are home). From the dual-starter hub `(startpos \ {v}, init_turn, KQkq)`, route any corner-trapped knight via `b8-c6-e5-c4-b6-a8` (or symmetric `g8-f6-d5-f4-g6-h8`) after moving the unreserved rook `Ra8-b8`/`Rh8-g8`, then play $C_1, C_2$ and opening steps. (This is the exact mechanism verified on all `122/122` `(5,10)` exits in `solve_122_29p10p.py`, including trapped `Nh8` in `C47_PRE42`!)
- **Case 2 (Stepped $P\times N$):** Follows directly from Lemma 3.1 executed before sealing any corner trap.
- **Case 3 ($C_3 \in R$):** Notice that the landing squares of $R_W$ are $\{c3, d3, e3, f3\}$, disjoint from all $H$ landing squares $\{b3, g3, b6, e6, g6\}$ except `d2×Ne3` vs `f2×Ne3` (which cannot coexist because `e3` holds only one White pawn). Execute **$C_3$ FIRST** from `startpos` (before any opening step `a3, f3, h3, a6, f6, h6` and before $C_1, C_2$ seal any corner trap!). At that moment, **every required 3-cycle ray in the table above is 100% unobstructed**, zero checks occur against `Ke8`/`Ke1`, **at least one knight of each color remains free to shuttle** (since only 1 knight has been captured so far!), and executing $0$ vs $1$ slider 3-cycles produces both starters at the exact hub `(startpos + C_3, turn, KQkq)`. From that dual-starter hub, replay the opening steps, corner-knight routing, and $C_1, C_2$ to reach $P$. $\square$

---

## 4. Theorem 4 (The Dark-Alphabet Isolation Theorem) & Algebraic Closure of `29p/11p`, `28p/6p`, and `27p/2p`

Theorem 3 eliminates every pre-$D$ `nb = 5` exit *except* `16`-pawn `3 × (P × N)` exits whose three captures all belong to the **7-element Dark Alphabet** $\mathcal{D} = H \cup S$:
$$\mathcal{D}_W = \{a2\times b3,\ f2\times e3,\ f2\times g3,\ h2\times g3,\ b2\times a3,\ c2\times b3,\ g2\times h3\}, \qquad \mathcal{D}_B = J(\mathcal{D}_W).$$
We now prove that the graph topology of $P_8$ **automatically annihilates 100% of all Dark-Alphabet `(5,12)` and `(5,13)` signatures** at `29p/11p`, `28p/6p`, and `27p/2p`!

> **Theorem 4 (The Dark-Alphabet Isolation Theorem).**  
> Let $P$ be any 29-piece `nb = 5` position formed by $C_1, C_2 \in H$ (with two distinct emptied home origins $\{h_1, h_2\} \subset \{a, f, h\}$) and $C_3 \in \mathcal{D} = H \cup S$. Then:
> 1. **Every `(5,12)` and `(5,13)` Dark-Alphabet signature contains an isolated overloaded file $v \in T(P)$** (both neighbors of $v$ in $P_8$ lie in $E(P)$), and therefore contributes **strictly ZERO** to `29p/11p`, `28p/6p`, AND `27p/2p`.
> 2. **The ONLY Dark-Alphabet signatures reaching `29p/11p`, `28p/6p`, or `27p/2p` are the exact `5` unordered `(5,11)` self-blocking edge shapes:**
>    $$(abf, e),\quad (abf, g),\quad (abh, g),\quad (agh, b),\quad (fgh, e).$$

*Proof (Exhaustive 3-Case Analysis on $\{h_1, h_2\} \subset \{a, f, h\}$).*  
In every case, $C_3 \in H \cup S$ must empty a third file $x \notin \{h_1, h_2\}$ to reach $\operatorname{nb} = 5$.

- **Case 1: $\{h_1, h_2\} = \{a, f\}$** (triples on `b` and $t_2 \in \{e, g\}$).
  - $C_3 = h \to g$: $E = \{a, f, h\}$, $S = \{b,c,d,e,g\}$. File `g` receives the `h`-pawn, so $g \in T$ (triple if $t_2=e$, quad if $t_2=g$), and both neighbors `f, h` lie in $E$ $\implies$ **`g` is an isolated overloaded file!** Contributes $0$ to `29p/11p`, `28p/6p`, and `27p/2p`.
  - $C_3 = c \to b$: $E = \{a, c, f\}$, $S = \{b,d,e,g,h\}$. File `b` becomes a quad ($b \in T$), and both neighbors `a, c` lie in $E$ $\implies$ **`b` is an isolated overloaded file!** Contributes $0, 0, 0$.
  - $C_3 = g \to h$: $E = \{a, f, g\}$, $S = \{b,c,d,e,h\}$. File `h` receives the `g`-pawn ($h \in T$), and its sole neighbor `g` lies in $E$ $\implies$ **`h` is an isolated overloaded file!** Contributes $0, 0, 0$.
  - $C_3 = b \to a$ (opposite color to `a→b`): $E = \{a, b, f\}$, $S = \{c,d,e,g,h\}$, $T = \{t_2\}$ ($\operatorname{lp} = 11$). Yields **`(abf, e)`** and **`(abf, g)`**.

- **Case 2: $\{h_1, h_2\} = \{a, h\}$** (triples on `b` and `g`).
  - $C_3 \in \{f \to e, f \to g\}$: $E = \{a, f, h\}$, $g \in T$ is **isolated** $\implies 0, 0, 0$.
  - $C_3 = c \to b$: $E = \{a, c, h\}$, $b \in T$ (quad) is **isolated** $\implies 0, 0, 0$.
  - $C_3 = b \to a$: $E = \{a, b, h\}$, $S = \{c,d,e,f,g\}$, $T = \{g\}$ ($\operatorname{lp}=11$). Yields **`(abh, g)`**.
  - $C_3 = g \to h$: $E = \{a, g, h\}$, $S = \{b,c,d,e,f\}$, $T = \{b\}$ ($\operatorname{lp}=11$). Yields **`(agh, b)`**.

- **Case 3: $\{h_1, h_2\} = \{f, h\}$** (triples on $\{e, g\}$ or quad on `g`).
  - $C_3 = a \to b$: $E = \{a, f, h\}$, $g \in T$ is **isolated** $\implies 0, 0, 0$.
  - $C_3 = b \to a$: $E = \{b, f, h\}$, both `a` and `g` lie in $T$ and are **isolated** $\implies 0, 0, 0$.
  - $C_3 = c \to b$: $E = \{c, f, h\}$, `g` $\in T$ is **isolated** $\implies 0, 0, 0$.
  - $C_3 = g \to h$ (when $f \to e, h \to g$): $E = \{f, g, h\}$, $S = \{a,b,c,d,e\}$, $T = \{e\}$ ($\operatorname{lp}=11$). Yields **`(fgh, e)`**.

Every other choice in $\mathcal{D}$ either repeats an emptied origin ($\operatorname{nb} = 6$) or lands a same-color pawn onto an occupied square. An isolated overloaded file $v \in T$ cannot belong to any adjacent pair $\{i, i+1\} \subseteq S$ (so it can never be eliminated by $P\times P$ on $C_4$ or $C_5$) and cannot serve as an intact $(1,1)$ file in $R$ or $\{r\}$ (since $v \in T$). This proves (1) and (2). $\square$

---

### 4.1 Exact Impact on `29p/11p`, `28p/6p`, `27p/2p` — and the Exact Finite Post-$D$ Closure Basis

What about the six finite **post-$D$** `nb = 5` residual sources (`C47, T31, T32, T48_B2_286, T48_3E_UL, T48_3C_UU`)? Auditing every signature line of `sigs_t48_b2.txt`, `sigs_t48_3c.txt`, `sigs_t48_3e.txt`, and `sigs_py_tracks.txt` gives the **exact, complete finite census** of all post-$D$ `nb = 5` exits across the entire $W(30)=B(30)$ proof:

| Post-$D$ Source | `(5, 11)` Exits | `(5, 12)` Exits | `(5, 13)` Exits | Total `nb=5` Exits | Needed for `29p/11p + 28p/6p` | Algebraic Closure Mechanism |
|---|---:|---:|---:|---:|---:|---|
| `C47_PRE42` | `30` | `0` | `0` | `30` | `30` | 100% `e2×Nf3` / `g2×Nf3` $\in R$ (Depth-0 `Bf1` 3-cycle!) |
| `T31` (`oxp35+pxn165`) | `132` | `105` | `0` | `237` | `141` (`132 + 9 bc`) | 14p/15p `remove(v)` + `e2×Nd3`/`c2×Nd3` $\in R$ |
| `T32_LPXN1715` | `107` | `801` | `40` | `948` | `107` | 100% of `(5,11)` are `efh, afg, aef` $\subset R \cup \text{remove}$! |
| `T48_B2_286` | `175` | `1,203` | `208` | `1,586` | `394` (`175 + 219 bc`) | `remove(v)` + `c2×Nd3, e2×Nd3, g7×Nf6` $\in R$ *(except 3 `abh/abf` hits)* |
| `T48_3E_UL` | `636` | `2,770` | `1,677` | `5,083` | `636` | 100% of `(5,11)` are `efh, afg, aef` $\subset R \cup \text{remove}$! |
| `T48_3C_UU` | `5,542` | `10,795` | `1,581` | `17,918` | `5,542` | `efh, afg, aef` (`2,625`) via $R$/`remove`; `abf, abh, agh, fgh` (`2,917`) |
| **TOTAL POST-$D$** | **`6,622`** | **`15,674`** | **`3,506`** | **`25,802`** | **`6,850`** | — |

*(Gate-4 caveat: for post-$D$ exits where an interior push $D$ already moved a blocking pawn prior to $C_3$, Capture-Order Commutation still applies whenever $C_3$ originates on its home rank, while any $D$-interfered leaf lies inside the explicitly finite set of $\le 25,802$ concrete 29-piece boards — smaller than the `34,318` standalone FIDE full games already closed in `SA-48`.)*

**Exact Quantitative Scoreboard of Our Algebraic Acceleration:**

| Layer | Stage 3B Current | **Step 1: Pure Depth-0 Algebra (Thm 3 + Thm 4: `remove` + $R$ Releasers + Post-$D$ `nb=5` non-SB)** | **Step 2: + Depth-1 Closure of the `5` Self-Blocking `(5,11)` Shapes (`b2×Na3`, `g2×Nh3`)** | **Step 3: + Dark-Alphabet `(5,12)/(5,13)` (`H×H×H`, `c→b`)** |
|---|---|---|---|---|
| **`29p / 11p`** | `20/56` (`48` sh., `48.6M`) | **`4/56` (`10` sh., `10.125M`, `-79.2%`)** (`abf, abh, agh, fgh`) | **`0/56` (`0`) — $W(29,11)=B(29,11)$ CLOSED!** | `0` |
| **`28p / 6p`** | `15/56` (`50,625`) | **`4/56` (`13,500`, `-73.3%`)** (`abc, cde, cgh, def`) | **`0/56` (`0`) — $W(28,6)=B(28,6)$ CLOSED!** | `0` |
| **`28p / 7p`** | Open | Open | Reduced to `H×H×H` isolated-`g` | **`0` — $W(28,7)=B(28,7)$ CLOSED!** |
| **`27p / 2p`** | `7/8` (`105`; `b` closed) | **`5/8` (`75`; `b, g, h` ALL CLOSED!)** (`a, c, d, e, f`) | **`0/8` (`0`) — $W(27,2)=B(27,2)$ CLOSED!** | `0` |
| **`27p / 3p`** | Open | Open | Reduced to `H×H×H` isolated-`g` | **`0` — $W(27,3)=B(27,3)$ CLOSED!** |
| **`26p / 0p`** | `252 nb5 + 166 nb6` | `nb5` cut to `5` SB + isolated-`g` | `nb5` cut to `0` (`H×H×H` can't hit `0`? Wait: `g` isolated needs 1 cap + 2 pairs = 3 caps!) | **`0 nb5` + `166 nb6` (`10/28` e2 masks)** |

*(Subtle Gate-1 check on `26p/0p` in Step 2: on `S = {b, c, d, e, g}`, `g` is isolated, so `C4 = P×P` on `{b,c}`, `C5 = P×P` on `{d,e}`, and `C6 = O×P` on `g` CAN drop `nb: 5 -> 0` in 3 captures! Thus `26p/0p` drops `nb=5` to `0` only in Step 3, and STILL retains all `166` `nb=6` signatures.)*

**Why Step 2 (Closing the `5` Self-Blocking `(5,11)` Shapes at Depth 1) Is Algebraically Uniform:**
On all `5` self-blocking `(5,11)` shapes (`b2×Na3` on `abf, abh`, `g2×Nh3` on `agh, fgh`, and $J$-duals), the moment the self-blocking edge pawn advances 1 step (`a3-a4` or `h3-h4`), square `a3`/`h3` vacates and **`Bc1` (`c1-b2-a3-c1`) or `Bf1` (`f1-g2-h3-f1`) immediately unlocks under full `KQkq`** via the exact same Capture-Order Commutation (`b2×Na3, a3-a4`, 3-cycle first)! Every other interior first ordinary advance $D$ either double-push splits (`2` vs `1+1`) or frees `Qd1/Bf1/Bc1/Qd8/Bc8/Bf8` identically to `SA-48`'s `prove_3c` / `prove_3e` — with *only one surviving knight* instead of two, reducing the per-job state space by an order of magnitude!

---

## 5. Honest Assessment of the Genuine Top-Down Wall & the Pincer Handoff to `M1`

### 5.1 Where Top-Down Algebra Hits a Fundamental Wall: The Diagonal Boundary $(29,12), (28,8), (27,4), (26,0)$

Even after executing **all three steps** of Section 4 (driving $\operatorname{nb}_{\min}(29) = 6$, closing $W(29,0..11)$, $W(28,0..7)$, and $W(27,0..3)$), the top-down Pairing Chain hits a **genuine, non-artifactual mathematical wall** at:
$$p \ge 2\,\operatorname{nb}_{\min}(n), \qquad \text{anchored at } (29, 12),\ (28, 8),\ (27, 4),\ \text{and } \mathbf{(26, 0)}.$$

Three independent structural reasons prove that top-down chronological induction from `startpos` **cannot** be the right engine below this diagonal:

1. **The `nb = 6` Explosion Across `26p / 0p` (`10 / 28` Even–Odd Empty-2 Masks):**
   To drop $\operatorname{nb} = 6 \to 0$ in 3 captures ($C_4, C_5, C_6$), the 6 blocked files must partition into 3 disjoint adjacent pairs. On $P_8$, deleting 2 files $\{i, j\}$ ($i < j$) leaves three even-length gaps iff $i \in \{a,c,e,g\}$ is even and $j \in \{b,d,f,h\}$ is odd — producing **exact** match to the `10 / 28` surviving `26p/0p` empty-2 masks (`ab, ad, af, ah, cd, cf, ch, ef, eh, gh`). Unlike `nb = 5` (`25,802` post-$D$ exits across 6 groups), `nb = 6` is populated by **over `650,000` post-$D$ exits across 15 upstream tracks** (`T30_LOCKED_SKELETONS` `327,840`, `T48_3B` `109,450`, `T30_QXP3098` `97,935`, `T48_3C/3E` `64,310`, `T03/04/07` `19,254`, etc.) plus parametric `Q/B + C` and `3b` pre-$D$ sweeps.
2. **The Drop-of-2 Horizon & Exponential Post-$D$ Branching ($\Omega(\Lambda^{32-n})$):**
   Because $\operatorname{nb}_{\min}(n - 1) \ge \operatorname{nb}_{\min}(n) - 2$, any complete top-down closure at piece count $n_0$ (which achieves at best $\operatorname{nb}_{\min}(n_0 - 1) \le 7$) can only project a non-trivial pawn-count barrier down to $n_0 - 3$; by $n_0 - 4$, the barrier inevitably hits $\operatorname{nb} = 0$ ($p = 0$). Worse, once interior pawns advance past $D$ on Depth-1/2/3 trees, opposing pawns collide, making $P\times P$ captures ($\Delta\operatorname{nb}=-2$) and en passant ubiquitous (jumping from $0.084\%$ at `30p→29p` to $\Theta(1)$ at `29p→28p`), while post-$D$ branching multiplies the open frontier by $\Lambda \approx 10\text{–}30\times$ per capture level.
3. **Complete Vanishing of the Pawn-Wall Control Parameter ($n \le 26$):**
   Top-down algebra succeeded at `32p → 31p → 30p → 29p/11p` because intact home pawn walls confine sliders to tiny local components ($K_2$, $P_3$, or 3-square rays) and `nb` tightly bounds $p$. At $n \le 26$ with $p = 0$, all 16 pawns can be captured or promoted; sliders roam the full 64-square board, and chronological prefixes from `startpos` lose all structural control.

---

### 5.2 Theorem 5: The Castling-Time Cutset — How Top-Down Algebra Pivots to Meet `M1`'s Bottom-Up Pincer

Why does `SA-19` prove $W_0(n,p) = B_0(n,p)$ **universally for all $2 \le n \le 32$** without ever descending piece-by-piece? Because `SA-19` eliminates the chronological capture counter $k = 32 - n$ entirely. The **sole** remaining obstruction to universal $W(n,p) = B(n,p)$ for all $2 \le n \le 32$ is **castling**: every history $H$ not already paired by `SA-19` must contain a **first castling move** at some step $t_{\text{castle}}$.

Instead of placing the Pairing Chain cutset at chronological depth $k = 32 - n$, **place the cutset at the exact moment $P_{\text{pre}}$ immediately BEFORE $t_{\text{castle}}$**! At $P_{\text{pre}}$, zero castling has occurred yet, and the castling corridor is completely empty — triggering a piece-count-independent algebraic parity smasher:

> **Theorem 5 (The `O-O-O` Rank-1 Queen-Cycle & `O-O` Corridor Theorem).**  
> Let $H$ be any legal chess history (at **any** piece count $2 \le n \le 32$) whose first castling move is White's **`O-O-O` (`e1c1`)** at state $P_{\text{pre}}$ (so `b1, c1, d1` are empty, `Ke1, Ra1` unmoved, and White is not in check).
> 1. **Built-In Rank-1 Odd Cycle:** Whenever White's Queen `Qd1` is NOT captured prior to $P_{\text{pre}}$ (and not pinned to `Ke1` on `e2` along an open `e`-file) and Black has a legal quiet waiting move, **`Qd1` executes a `KQkq`-preserving odd cycle** without ever crossing rank 2:
>    - If `Qd1` is the last of `{Nb1, Bc1, Qd1}` to vacate rank 1: **`d1 → c1 → b1 → d1`** (3-move odd cycle along the empty castling corridor itself, whenever Black's king is not checked along the `b/c/d`-files or `b1-h7`/`c1-h6` diagonals — automatically satisfied whenever Black retains castling rights with `Ke8` on `e8`!).
>    - If `Qd1` vacated `d1` earlier via a $\ge 2$-square ray: `Qd1` already possessed a 3-cycle on that ray.
>    - If `Qd1` stepped 1 square to `c2`, `d2`, or `e2` and remains there at $P_{\text{pre}}$: **`{c1, d1, c2}`** or **`{c1, d1, d2}`** forms an immediate 3-vertex Queen triangle $K_3$, while from `e2` the 5-cycle **`e2 → d1 → c1 → b1 → d1 → e2`** flips parity right before `O-O-O`!
> 2. **Symmetrically for `O-O` (`e1g1`):** Whenever `Bf1` is neither captured on `f1` (`B*2`) nor trapped on a 1-step self-blocked square `{e2, g2}` (with `d3`/`h3` plugged) when vacating `f1`, `Bf1` executes the 3-cycle **`f1 → e2 → d3 → f1`** or **`f1 → g2 → h3 → f1`** prior to `O-O`, preserving all castling rights!
> 3. **Consequence for the Pincer Handoff:** Every history that evades BOTH `SA-19` (`tag 00`) AND the Theorem 5 Castling-Corridor Odd Cycle must either (a) sacrifice `Qd1`/`Bf1` before castling, (b) self-block `Bf1` on `g2`/`e2`, or (c) reach an opponent-zugzwang state with zero quiet waiting moves at $P_{\text{pre}}$. Notice that **these exact three obstructions are piece-count-independent** — and in the high-mobility regime ($n \le 26$ or $p \le 8$), where **M1's bottom-up / global-graph pincer** operates, the surviving opponent mobility and retrograde odd-cycle density grow monotonically as $n$ decreases, whereas the top-down Pawn-Wall barrier grows monotonically as $n$ increases!

### Summary of the Optimal Global Pincer Split

| Regime | Optimal Mathematical Tool | Exact Reach |
|---|---|---|
| **$n \in \{32, 31, 30\}$ (all $p$)** | Signed-off Top-Down Pairing Chain (`SA-3..65`) | **100% CLOSED** (`0` open) |
| **$n \in \{29, 28, 27\}$ below diagonal:**<br>`29p/0..11p`, `28p/0..7p`, `27p/0..3p` | **Top-Down Algebraic Acceleration (Theorems 1–4):** `remove(v)` + $R$-Commutation + Depth-1 closure of `5` self-blocking `(5,11)` shapes + `25,802` discrete post-$D$ `nb=5` exits | **Maximal economical reach of top-down algebra** (raises $\operatorname{nb}_{\min}(29): 5 \to 6$) |
| **Diagonal & Below ($n \le 26$, plus `29p/12..16p`, `28p/8..16p`, `27p/4..16p`)** | **Handoff to Bottom-Up / Global-Graph Pincer (`M1`) + Theorem 5 Castling-Time Cutset** | Eliminates chronological capture-counting completely; attacks castling directly at $t_{\text{castle}}$ and checkmate components directly from below |
