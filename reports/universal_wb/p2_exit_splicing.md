# P2 — Universal Non-Starved First-Exit Splicing Theorem (Doors 1–5 & Exact 30-Bucket Lock onto $\partial^+ \mathcal{C}_{\text{ext}}$ — Q2 Round-3 Audited Edition)

> Historical Archive Notice (Dec 26, 2026): Wave-4 `P1` to `P3`'s `2,064`-config cage and claimed full-state universal proof were refuted (`[X]`) by `V1`, `F2`, `F3`, `A05`, and `A07`. Universal clockless board-only `W(n, p) = B(n, p)` is instead closed cleanly by [`C1` to `C15`](../closure/README.md) (`C15` `PASS`), while full-state `V_leg` `W = B` remains open.

**Author:** P2 — Universal First-Exit Splicing Theorist (Doors 1–5)  
**Scope:** Standard legal chess move graph $G = (V_{\mathrm{leg}}, E)$ (`n = 2..32`; FIDE legal move generation: castling, promotion, en passant, check, and checkmate strictly enforced; automatic draws omitted; raw-FEN $V_{\mathrm{FEN}}$ divergences tracked explicitly).  
**Contract Lock:** Locked 100% char-for-char onto `P1`'s Extended Parity-Locked Cage $\mathcal{C}_{\text{ext}}$ (including `G3-Seal` corner-sealed states on all 4 corners and all **30** mutually exclusive non-guardrail exit buckets `X0_CR0`–`X10c`; [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md)) and `P3`'s Starved Door-6 & Seam Closure ([p3_starved_door6.md](file:///Users/computer/checkmate-work/reports/universal_wb/p3_starved_door6.md)), closing **all Round-1 & Round-2 blocking bugs (`CE-1`–`CE-5c` AND `CE-R2-1`–`CE-R2-3`)** surfaced by Cold Adversarial Auditor `Q2` ([qc_p2_exit_splicing.md](file:///Users/computer/checkmate-work/reports/universal_wb/qc_p2_exit_splicing.md)) as well as all catches from `R1`, `R2`, `R3`, and `R4`.  
**Workspace & Clean-Room Verifiers (`0` compiler warnings under `-Wall -Wextra -Werror -UNDEBUG`, `100%` pass):** `/Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/`
- [verify_cage_geometry.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_cage_geometry.cpp) (`clean_chess.hpp`, `-std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror`; upgraded CHECK 4 auditing **all 6** Black piece types attacking `h1` under `O-O`, catching `144` open-`h`-file `rh8` configs!)
- [verify_congestion_bfs.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_congestion_bfs.cpp) (`135/135` 4-knight congestion + Door 4 + `8/8` Case 4B `Nf2 + {g4,e5}` knight congestion w/ max pawn clutter; `0` warnings!)
- [verify_clutter_and_rook_shuttles.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_clutter_and_rook_shuttles.cpp) (`108/108` heavy-clutter, 1-knight, and 0-knight + corner-rook shuttle configs; `0` warnings!)
- [verify_splicing_witnesses.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_splicing_witnesses.cpp) (`37/37` flagship dual-starter pairs across Doors 1–5; `0` warnings!)
- [verify_q2_remediations.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/verify_q2_remediations.cpp) (**`31/31` dual-starter regression pairs** closing every single one of `Q2`'s Round-1 & Round-2 counterexamples `CE-1`–`CE-5c` and `CE-R2-1`–`CE-R2-3` + variants; `0` warnings!)
- [cross_check_python.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing/cross_check_python.py) (`python-chess 2.0.0`, `assert __debug__`, no `-O` — **`43/43` independent dual-engine cross-checks**, including **all 31** `Q2` remediation witnesses!)

---

## 1. Executive Summary, Generalized Cutset Criterion `(B1)/(B2)/(B3-k)`, & Main Theorem

Let $\mathcal{C}_{\text{ext}} \subset V_{\mathrm{leg}}$ be `P1`'s backward-closed, castling-free, EP-free Extended Parity-Locked Cage (including `G3-Seal` on all 4 corners `{a1, h1, a8, h8}` with either a White or Black sealing knight), and let $\mathcal{P} := R(s_0) \cap R(s_0^\dagger)$ be the forward-closed Paired Sea ($s_0^\dagger = \tau(s_0)$).

A state $u \in \mathcal{C}_{\text{ext}}$ lies in the **Non-Starved Regime** if **both** White and Black possess at least one **legal, check-free, castling-right-preserving reversible 2-move shuttle** $(a, a^{-1})$ at $u$ (or at its check-free immediate predecessor $u_{-1}$ when $u$ is in check): specifically, a quiet non-pawn move $x \to y$ that neither clears any bit of $\mathrm{cr}(u)$ nor places either king in check (so $y \to x$ is immediately legal back to the identical board and $\mathrm{cr}$).

### Generalized Cutset Criterion `(B1) / (B2) / (B3-k)` (Bounded-Depth Zero-Mate Pocket Reduction `[T]`)

**Proposition 1.1 (Acyclic Bounded-Depth Zero-Mate Pocket Cutset Lemma):**  
Since $\mathcal{C}_{\text{ext}}$ is backward-closed with $\mathcal{C}_{\text{ext}} \cap \mathcal{M} = \emptyset$ (`P1` Theorems C0–C1) and $\mathcal{P}$ is forward-closed, proving $R(s_0) \cap \mathcal{M} \subseteq \mathcal{P}$ (hence $W(n, p) = B(n, p)$ for all $n, p$) reduces to showing that every first-exit edge $e = (u, m, v) \in \partial^+ \mathcal{C}_{\text{ext}}$ satisfies at least one of:
- **(B1) Direct 1-Step Collapse:** $v \in \mathcal{P}$.
- **(B2) Castling-Free `cr = 0` Sink (`X0_CR0`):** Every legal walk $s_0 \leadsto v \leadsto m^*$ is castling-free with $\mathrm{cr}(v) = 0$, proving $R(v) \cap \mathcal{M} \subseteq \mathcal{P}$ via `SA-19` (`[C/Audited]`).
- **(B3-$k$) Finite Bounded-Depth Zero-Mate Pocket Collapse ($k \ge 1$):** There exists a finite subset $D(v) \subseteq R(v)$ containing $v$ such that:
  1. $D(v) \cap \mathcal{M} = \emptyset$ (**zero checkmates** anywhere inside the pocket $D(v)$),
  2. Every directed walk starting at $v$ that stays inside $D(v)$ has length $< k$ (equivalently, $D(v)$ is acyclic of depth $\le k - 1$ — every path of length $k$ exits $D(v)$!), and
  3. Every outgoing legal edge $(x, m', y)$ with $x \in D(v)$ and $y \notin D(v)$ lands in $\mathcal{P}$ ($y \in \mathcal{P}$).

*Proof.* Any legal walk $s_0 \leadsto u \xrightarrow{e} v \leadsto m^* \in \mathcal{M}$ cannot terminate inside $D(v)$ by (1), and cannot stay inside $D(v)$ for $k$ or more steps by (2); hence its first vertex outside $D(v)$ lies in $\mathcal{P}$ by (3), and by forward-closure of $\mathcal{P}$ we get $m^* \in \mathcal{P}$. *(Notice `(B3-1)` with $D(v) = \{v\}$ is `P1`'s original 1-ply leaf criterion $v \notin \mathcal{M}, N^+(v) \subseteq \mathcal{P}$.)* $\blacksquare$

### Main Theorem (Universal Non-Starved First-Exit Splicing Theorem — All 30 `P1` Buckets, Zero Seam Abyss `[T]` + `SA-19` for `X0_CR0`)

> **Theorem P2 (Exact Closure of ALL 30 Exit Buckets of $\partial^+ \mathcal{C}_{\text{ext}}$ for Every Non-Starved $u \in \mathcal{C}_{\text{ext}}$):**  
> Let $G_{<t}: s_0 \leadsto u$ be **any** legal prefix game staying inside $\mathcal{C}_{\text{ext}}$ (with $\mathrm{cr}(u) \neq 0$) such that $u$ lies in the **Non-Starved Regime** (including **every `Non-Starved(u) -> Starved(v)` transition** where the exit move $e$ itself kills the opponent's last free shuttle!), and let $e = (u, m, v) \in \partial^+ \mathcal{C}_{\text{ext}}$ be **any** first exit move across **Doors 1–5** (spanning all **30** mutually exclusive non-guardrail `P1` buckets `X0_CR0`–`X10c`). Then $e$ satisfies the Generalized Cutset Criterion `(B1)/(B2)/(B3-k)` ($k \le 6$) with exact preservation of `(board, stm, cr(v), eff_ep(v))`:
> 1. **Criterion `(B2)` — Castling-Free `cr = 0` Sink (`1` bucket):** `X0_CR0` (`SA-19` Theorem 1 + 16-ply all-rook-stripper, `[C/Audited]`).
> 2. **Pure Criterion `(B1)` — Direct Depth-0 Collapse ($v \in \mathcal{P}$, `25` buckets):**
>    - **`X1_CASTLE_OO`** (Door 4, including `cr(v) -> 0`, Case 4B `Nf2` + `{g4,e5}` knight congestion, and Case 4C **open-`h`-file `rh8` attacking `h1`** via Retroactive Pre-`h7xg6` `O-O` Reordering [`CE-2`]!),
>    - **ALL 4 immediate-mate exit types** `X2a (Nxc7#)`, `X2b (Nxg7#)`, `X2c (Nxf7#)`, `X2d (Rh1xh8#)` (and mirrors),
>    - `X3a`, `X3b_NOEP`, **`X3c`** (including `CE-3b` check-evasion `e7xf6` killing the opponent's last shuttle via Knight-Swap AND `CE-5a` Regime-II dead-`Qd1`/`Bf1` via Direct Knight Liquidation!),
>    - `X4a` (including all **`209,237`** checking `Nxp+` exits with $|E^{**}| = 0$), `X4b` (including all **`2,736`** checking `c6xd7+`/`d3xe2+`),
>    - `X5a`, `X5b`, `X6a`, `X6b`, `X6c`,
>    - `X7a`, `X7b`, `X7c`, `X8a`, `X8b`, **`X9a`** (including `CE-4a` on `G3-Seal(a1)` via Pre-Seal `Qd1-c1-b1-d1`!), **`X9b`** (including `CE-4b` on `G3-Seal(h1)` via Pre-Seal `Rh1-g1-f1-h1`!),
>    - `X10a_NOCHK`, **`X10b`** (including `CE-5c` non-checking open-file `Ra1xra8`/`Rh1xrh8` with `bf8` alive AND all **`2,484`** checking `Rh1xrh8+`), **`X10c`** (including all **`124,211`** checking `Nxf6+`/`Nxf7+` exits), plus broad-cage promotions (`=Q/=R/=B/=N`).
> 3. **Hybrid Criterion `(B1)` / `(B3-6)` — Sealed-Corner Last-Shuttle-Capture Seam (`2` buckets):**
>    - **`X8c_UNSEAL_H_CORNER_F_MOVE`:** Quiet `f2-f3` (both White `Nh1` AND Black `nh1` [`CE-4c`] via 13-ply Conjugated Unseal 7-Cycle!) and non-starved-$v$ `f2xe3` close at Depth 0 `(B1)`; capturing `f2xe3` killing Black's last knight (`CE-3a` = `P3`'s `$v_{\text{starve-X8c}}$`) lies strictly in $\mathcal{U}$ and closes unconditionally by **Finite Zero-Mate Pocket `(B3-6)`** (`Depth 2` on `Nh1-f2` or `Ke1-f2` [`Ke1-f2-g3-f3-f2`], `Depth 4` on every non-checking unplugged 2nd-push continuation [incl. Ply-1 Black outer captures `a7xNb6/f7xNe6/h7xNg6`], `Depth 5` if Ply 4 checks `Ke8`, and **`Depth 6`** when `WN2` plugs `f2` via `Ng4-f2` [`CE-R2-1`])!
>    - **`X6d_OUTER_CAP_GUARD_BREAK`:** All unsealed `X6d` exits (including `a2xb3` w/ `WQ=0` killing Black's last knight!) and all non-starved-$v$ sealed-corner `b3xc4`/`g3xf4` exits close at Depth 0 `(B1)`; sealed-corner `b3xc4`/`g3xf4` killing Black's last knight (`CE-3c`) closes identically by **Finite Zero-Mate Pocket `(B3-6)`** (including the `Nd4-b3` Depth-6 plug branch `CE-R2-2`)!
> 4. **Pure Finite Zero-Mate Pocket `(B3-k)` (`2` buckets):**
>    - **`X3b_INNER_PAWN_DOUBLE_EP` (`(B3-1)` — 1-Ply Dead-End Leaf):** $v_{\text{ep}} \notin \mathcal{M}$ and **100% of 1-ply replies $N^+(v_{\text{ep}}) \subseteq \mathcal{P}$ unconditionally** — patched (`CE-5b`) to work even when **`Qd1` AND `Bf1` are BOTH dead under full `KQkq` with `a2` & `h2` both home**!
>    - **`X10a_NONPAWN_CAP_KNIGHT_CHK` (`(B3-3)` — Depth-3 Zero-Mate Pocket, Unconditionally Closed Even When Starved at $u$!):** Even when `qd8` and/or `bf8` are ALREADY dead (`CE-1`, where $w_1 = v_1 + \texttt{c7xd6}$ and $w_2 = v_1 + \texttt{e7xd6}$ genuinely lie in $\mathcal{U}$!) **or** when the attacker is Shuttle-Starved at $u$ (`CE-R2-3`: sole White knight on rank 8 `Ng8 x nf6+`!), **zero** checkmates exist in the pocket, every King evasion (`Ke8-d8`, `Ke8-f8`) enters $\mathcal{P}$ at Depth 1, **every non-checking White depth-2 move (including `CE-1`'s `w_1 + a2-a3` and `w_1 + f2-f3`, explicitly disproving `Q2` line 66!) enters $\mathcal{P}$ at Depth 2**, and even a checking ply-2 move under pawn-sealed `g1` (`f3+h3`) enters $\mathcal{P}$ at **Depth 3**!
>
> **Exact Seam Accounting (`1 + 25 + 2 + 2 = 30` buckets, ZERO `Non-Starved(u) -> Starved(v)` seam abyss!):**  
> **`11` full buckets (`X0_CR0, X2a, X2b, X2c, X2d, X3b_EP, X4b, X6a, X6b, X6c, X10a_CHK`) close unconditionally even when Shuttle-Starved at $u$** (as Steps 0–3 of `X10a_CHK` start directly from $s_0^\dagger$ and require zero shuttles at $u$, verified on `Q2`'s `CE-R2-3` `#Q31`!), leaving **at most `19` buckets** where true Shuttle-Starved-$u$ exits exist — all `19` of which are independently closed in `P3` ([p3_starved_door6.md](file:///Users/computer/checkmate-work/reports/universal_wb/p3_starved_door6.md)).

---

### Complete Q2 Cold-Audit Remediation Ledger (`6/6` Blocking Bugs & `9/9` Counterexamples Closed & Dual-Engine Verified!)

| Q2 Bug & Counterexample | Root Failure Caught by `Q2` | Exact Mathematical Remediation Proved Here | Dual-Engine Witnesses (`clean_chess.hpp` + `python-chess`) |
|---|---|---|---|
| **Bug #1 · `CE-1`** (`X10a_CHK`, `qd8+bf8` dead) | `w_1 = v_1 + c7xd6` & `w_2 = v_1 + e7xd6` stay in $\mathcal{U}$ when `qd8, bf8` are dead (refuting 1-ply `B3`). | **Depth-3 Zero-Mate Pocket `(B3-3)`** (§3.5.3): `Ke8-d8/f8` close at Depth 1; **ALL non-checking ply-2 White moves close ALREADY at Depth 2** via Pre-Capture `Qd8-c7-b6-d8` / `Qd8-e7-f6-d8` / `Bf8-g7-h6-f8` + sealing move (`Nf4-h3` / `h2-h3` / `a2xb3`) LAST (**disproving Q2's `w_1+a2a3, w_1+f2f3 in U` claim!**); checking ply-2 under `f3+h3`-sealed `ng1` closes at Depth 3! | `#Q1–#Q8`, `#Q26` (`9` pairs, incl. Q2's exact `31p` `CE-1` + `c7d6+a2a3`, `c7d6+f2f3`, `e7d6+a2a3`, `e7d6+f2f3`, `c7d6+h3g5`, `g7xf6`, & Depth-3 checking ply-2!) |
| **Bug #2 · `CE-2`** (`X1_CASTLE_OO`, open `h`-file `rh8` + Case 4B `{g4,e5}`) | CHECK 4 only checked knights, missing `rh8` down open `h`-file (`144` configs); Case 4B omitted `{g4,e5}` knight congestion. | Upgraded CHECK 4 to **all 6 piece types** (`rh8(open-h)=144`, all other non-knights `0`); **Case 4C Retroactive Pre-`h7xg6` `O-O` Reordering** runs `O-O` + Corridor 5-Cycle while `h7` shields `h1` (§3.4); certified `8/8` Case 4B `{g4,e5}` knight congestion + max pawn clutter in `verify_congestion_bfs.cpp`! | `#Q9` (Q2's exact `29p` `CE-2` vs `36p`, `cr=k`) + `verify_cage_geometry` CHECK 4 + `verify_congestion_bfs` (`8/8`) |
| **Bug #3 + R2-Bug #1 · `CE-3a/b/c`, `CE-R2-1/2`** (`Non-Starved(u) -> Starved(v)` Seam & `(B3-6)`) | Forward cycles crashed when `e` killed last shuttle; Round-2 caught `Ng4-f2`/`Nd4-b3` plugging `f2`/`b3` at Depth 4–5 (`CE-R2-1`, `CE-R2-2`). | **Zero Seam Abyss!** `CE-3b` (`#Q13`) & unsealed `X6d` (`#Q16`) close at **Depth 0 `(B1)`**; `CE-3a` (`X8c` `f2xe3` = `$v_{\text{starve-X8c}}$`) & `CE-3c` (sealed `X6d` `b3xc4`) close unconditionally via **Finite Zero-Mate Pocket `(B3-6)`** (§3.3.3), explicitly closing `Ke1-f2` at Depth 2 (`#Q29`), Ply-1 outer captures `a7xNb6` at Depth 4 (`#Q30`), and `Ng4-f2`/`Nd4-b3` plugs at **Depth 6** (`#Q27`, `#Q28`)! | `#Q10–#Q16`, `#Q27–#Q30` (`11` pairs!) |
| **Bug #4 · `CE-4a/b/c`** (`G3-Seal` on `X9a`, `X9b`, Black `nh1` on `X8c`) | `G3-Seal(a1/h1)` traps `(Rb1,Qd1)` on $P_3$ and `Rg1` on $K_2$; `X8c` cycle assumed White `Nh1`. | **Retroactive Pre-Seal Reordering** closes `CE-4a` (`Nxc1 + Qd1-c1-b1-d1` before `a2xb3`) and `CE-4b` (`Nxf1 + Rh1-g1-f1-h1` before `h2xg3`) at Depth 0 `(B1)`; **13-ply Conjugated Black-Unseal 7-Cycle** (`a, nh1-f2, Rg1-h1, nf2-g4, Rh1-h2, ng4-e5, Rh2-h3, ne5-g4, Rh3-h1, ng4-f2, Rh1-g1, nf2-h1, a^{-1}`) closes `CE-4c` at Depth 0 `(B1)`! | `#Q17–#Q19` (`3` pairs: Q2's exact `24p` `CE-4a`, `24p` `CE-4b`, and `21p` `CE-4c`!) |
| **Bug #5 · `CE-5a/b/c`** (`X3c` dead `Qd1`, `X3b_EP` dead `Qd1+Bf1`, `X10b` non-check `R x R`) | `X3c` Reg II assumed alive `Qd1`; `X3b_EP` spacer crashed w/ dead `Qd1+Bf1` & `KQkq`; `X10b` omitted non-check `Ra1xra8`/`Rh1xrh8`. | **`CE-5a`:** Direct Knight Liquidation (`BN1` kills `Qd1/Bf1/f2`, `WN1` toggles `BN1` color + kills `a7`, `c2xBN2(d3)` last — Depth 0 `B1` even under `KQkq`!). **`CE-5b`:** Save `c3-c4` as spacer (non-EP); `a7-a5, a5xWN1(b4), c2-c3, b4xc3` (`d4xc3 e.p.`); **`Qd1` sacrifice on `d4` + `f2xBN2(e3)` spacer** (`d4xe3 e.p.`) — works with `Qd1+Bf1` BOTH dead, full `KQkq`, `a2/h2` home! **`CE-5c`:** Guard G3 guarantees Black's shuttle survives `Ra1xra8`/`Rh1xrh8`, closing via `Ra8-a7-a6-a8` / `Rh8-h7-h6-h8` (`B1`). | `#Q20–#Q25` (`6` pairs: Q2's exact `27p` `CE-5a`, all `3` `CE-5b` replies under `Qd1+Bf1` dead + `KQkq` + `a2/h2` home, and both `CE-5c` open-file `R x R`!) |
| **Bug #6 + R2-Bug #2 · `CE-R2-3`, 30-Bucket Seam & Hygiene** | Combined Row 29, stale `P1` check counts, `3` warnings; Round-2 refuted `"0 starved-u"` on `X10a_CHK` via `CE-R2-3` (`Ng8xnf6+`). | Split Section 4 into **30 distinct rows** char-for-char locked to `P1`; synced all 4 check counts (`209,237 / 2,736 / 2,484 / 124,211`); proved `X10a_CHK` closes unconditionally even when starved at $u$ (`CE-R2-3`, `#Q31` $\implies$ **`11` unconditional + `19` `P3` residual = `30`**); **`0` warnings** under `-Wall -Wextra -Werror`! | `#Q31` + full 6-script `-Wall -Wextra -Werror -UNDEBUG` + `python-chess` clean-room run (`68` C++20 + `43` Python pairs!) |

---

## 2. Structural Foundations Inside $\mathcal{C}_{\text{ext}}$: Connectivity, Shadow-Reachability, and Conjugated Evacuation

### Lemma 2.1 (Zero-Pin, No-Counter-Check, and Exact Sealable-Corner Geometry `[T]` + Exhaustive C++20 Check)

Across all `3,728` outer-pawn configurations of $\mathcal{C}_{\text{ext}}$ (encompassing all `2,064` `P1` Regime I + II configurations plus home-file returns) and all valid king/officer placements (`verify_cage_geometry.cpp`):
1. **Zero Pins & Zero Non-Knight Checks Inside $\mathcal{C}_{\text{ext}}$ and Across Door 1:** With `{b2, c2, d2, e2, g2, b7, c7, d7, e7, g7}` intact (or after vacating any single inner pawn on Door 1), **zero** rank-1 or rank-8 sliders attack or pin along any ray to `{Ke1, Kd1, Ke8, Kd8}` (`0` violations verified).
2. **No Counter-Checks Inside $\mathcal{C}_{\text{ext}}$:** If $u \in \mathcal{C}_{\text{ext}}$ has a king in check (necessarily a single-knight check from `{d6, f6, c6, e6}` or `{d3, f3, c3, e3}`), its immediate predecessor $u_{-1} \in \mathcal{C}_{\text{ext}}$ is **guaranteed check-free**. Likewise, no check-evasion exit $e: u \to v$ from in-check $u \in \mathcal{C}_{\text{ext}}$ can deliver counter-check.
3. **Exact Quiet Knight-Graph Connectivity (`CHECK 1`):** Avoiding pawns, static back-rank pieces `{c1..f1, c8..f8}`, and enemy king-check squares, the quiet knight graph of White knights consists of a single main connected component of size **$\ge 34$ squares** (or $\ge 30$ with worst-case corner rooks added, independently verified by `Q2`) containing **100% of all empty rank 2–7 squares** (`0` rank 2–7 squares can ever be disconnected!), plus at most the isolated back-rank corner/edge squares:
   - When $K_B = e8$: **$\{a1, g1, h1, a8, g8, h8\}$** (`a1` sealed by `a2xb3`; `h1` by `h2xg3`/`f2xg3`; `g1` by `f2-f3 + h2-h3`; and Black mirrors).
   - When $K_B = d8$ (`f7` intact): **$\{a1, g1, h1, a8, b8, h8\}$** (where `b8` is temporarily isolated for a *White* knight only when `a7-a6` blocks `a6` and `c6` checks `Kd8`; trivially entered before `Ke8-d8` or `a7-a6`). $\blacksquare$

---

### Lemma 2.2 (Direct-Assembly Shadow-Reachability Lemma Inside $\mathcal{C}_{\text{ext}}$ `[T]`)

Let $u \in \mathcal{C}_{\text{ext}} \cap R(s_0)$ lie in the **Non-Starved Regime** (both sides possess a legal check-free CR-preserving reversible shuttle $S_W, S_B$).
1. **Check-Free Case:** If $u$ is check-free, then its turn-flipped shadow $\rho(u) := (B(u), \overline{\mathrm{stm}(u)}, \mathrm{cr}(u), \varnothing)$ satisfies **$\rho(u) \in R(s_0^\dagger)$** (i.e., $u \in \mathcal{Q}$).
2. **In-Check Case:** If $u$ is in check via knight move $m_{\mathrm{chk}}: u_{-1} \to u$, then $u_{-1} \in \mathcal{C}_{\text{ext}}$ is check-free (Lemma 2.1(2)) and **$\rho(u_{-1}) \in R(s_0^\dagger)$**.

*Proof (Direct 4-Stage Assembly from $s_0^\dagger$ inside $\mathcal{C}_{\text{ext}}$).* Assemble `(B(u), cr(u))` from $s_0^\dagger$ (`stm = B`, `cr = KQkq`) using exclusively moves inside $\mathcal{C}_{\text{ext}}$ while keeping the surviving shuttle pieces $S_W, S_B$ free until the end: (1) clear every `0` bit of `cr(u)` and capture every missing frozen officer in `{Qd1, Bf1, qd8, bf8}` check-free (stepping `Ke1-d1`/`Ke8-d8` after placing any `b1`/`b8` knight); (2) before playing any corner-sealing pawn move (`a2xb3`, `h2xg3`/`f2xg3`, `f2-f3+h2-h3`, and mirrors), place any knight + companion corner rook (`Rb1`/`Rg1`, White or Black sealing knight) destined for that sealed corner and execute all outer-pawn pushes and pure-diagonal/Regime-II captures; (3) route surviving knights in the single connected component ($\ge 30$ squares) and corner rooks/kings to their exact $u$-squares, padding with $S_W$ or $S_B$ shuttles; (4) because every move preserves $\Phi_{\text{ext}}$ (`P1` Theorem C0) and $\Phi_{\text{ext}}(s_0^\dagger) = 1 \neq 0 = \Phi_{\text{ext}}(u)$, reaching `(B(u), cr(u))` from $s_0^\dagger$ forces $\mathrm{stm}(\text{end}) = \overline{\mathrm{stm}(u)}$, i.e., **identically $\rho(u)$**. The in-check case applies (1) to check-free $u_{-1}$ (where the checking knight itself and the defender's shuttle are both free). $\blacksquare$

---

### Lemma 2.3 (Conjugated Evacuation-Cycle Lemma `E · C · E^{-1}` `[T]` + `251/251` Clean-Room BFS Certification)

Let $v \in V_{\mathrm{leg}}$ be a check-free, EP-free state immediately after a Door 1, Door 3, or Door 4 exit where one side (WLOG White) has an unlocked slider/rook/king odd cycle $C = (w_1, b, w_2, b^{-1}, \dots, w_{2k+1})$ of $2k+1$ quiet CR-preserving White moves interleaved with $2k$ quiet CR-preserving Black moves, **except** that up to 4 knights (of either color) currently sit on or attack squares of $C$.

If there exists a reversible, check-free, CR-preserving quiet evacuation walk $E = (m_1, \dots, m_r)$ starting from $\rho(v)$ (`stm = !v.turn`) and ending at a state $v_E$ with `stm = WHITE` in which all cycle squares of $C$ are clear and Black has a non-interfering shuttle $b \leftrightarrow b^{-1}$, then the **conjugated walk**
$$\Gamma := E \cdot C \cdot E^{-1}$$
is a strictly legal, zero-capture, zero-pawn, CR-preserving walk from **$\rho(v)$ to exact $v$** (proving $v \in \mathcal{P}$ whenever $\rho(v) \in R(s_0^\dagger)$).

*Proof.* When `v.turn == BLACK` (`rho(v).turn == WHITE`), $|E| = r$ is even, $|C| = 4k+1$ is odd, and $|E^{-1}| = r$ is even, returning exact board/CR at `BLACK`. When `v.turn == WHITE` (`rho(v).turn == BLACK`), $|E| = r$ is odd (`m_r` Black), $|C|$ ends on `BLACK`, and $E^{-1}$ starts on `m_r^{-1}` (Black!) and ends on `m_1^{-1}` (Black!), returning exact board/CR at `WHITE`. Certified across **`135/135`** 4-knight blocking configs + **`8/8`** Door-4 Case 4B `Nf2 + {g4,e5}` congestion configs (`verify_congestion_bfs.cpp`) + **`108/108`** heavy-clutter, 1-knight, and 0-knight + corner-rook shuttle configs (`verify_clutter_and_rook_shuttles.cpp`) = **`251/251` (100%, `0` failures, max `25` plies)**! $\blacksquare$

---

## 3. Complete Door-by-Door Proof Across Doors 1–5 (Locked to All 30 `P1` Buckets & All Q2 Remediations)

By $\tau$-symmetry, we state White-side exits (Black-side exits follow identically via $\tau$).

### 3.1 Door 1 — Inner Pawn Release (`X3a, X3b_NOEP, X3c, X4a, X4b, X2a, X2b`)

Let $p \in \mathcal{S}_W = \{b2, c2, d2, e2, g2\}$ be the released inner pawn.

#### Case 1.1: Quiet Push `X3a` (`x2-x3`) & Non-EP Double Push `X3b_NOEP` (`x2-x4`)
1. **Unplugged Alive Slider (`Bc1/Qd1/Bf1` alive and cycle squares pawn-free):** $u$ is check-free $\implies \rho(u) \in R(s_0^\dagger)$ (Lemma 2.2). For `X3b_NOEP`, apply Door 2 Double-Push Split (§3.2) or the slider 3-cycle. For `X3a`, lift $\rho(u) \xrightarrow{b} \bullet \xrightarrow{m} \bullet \xrightarrow{b^{-1}} \rho(v)$ (or use Pre-Plug Assembly if $b$ collides with `x3`) and run Lemma 2.3 (`E · C · E^{-1}`) with `Bc1-b2-a3`, `Qd1-c2-b3`, `Bc1-d2-e3`, `Bf1-e2-d3`, `Bf1-g2-h3`, or `R1`'s 9-move `(Qd1, Bf1)` cycle (`Qd1-e2-f2, Bf1-e2, Qf2-g1-f1-f2, Be2-f1, Qf2-e2-d1`).
2. **Pawn-Plugged Slider (`a3+b3`, `h3+f3+g3`, `a2xb3+c3`, `f2xe3+d3`) or Passing Outer Pawn (`a2xb3xc4+b3`, `f2xe3xd4+e3`, `h2xg3xf4+g3`):** Apply **Pre-Plug Reordering** (`x2-x3` + 3-cycle BEFORE the plugging outer-pawn move, Witness #6) or **Pawn-Identity Swap** (`M4` Lemma 6: e.g., `e2-e3 + Bf1-e2-d3-f1 + e3xd4 + f2xe3`, Witness #7).
3. **Dead Slider (`Bf1` or `Qd1` missing):** Apply **Pre-Capture Reordering** (`x2-x3` + 3-cycle BEFORE capturing `Bf1`/`Qd1`, Witness #4).

#### Case 1.2: Inner Pawn Capture `X3c` (`x2 x y3`) — Including `CE-3b` (`Non-Starved(u) -> Starved(v)`) & `CE-5a` (Dead-Slider Regime II)!
1. **7 Universal 3-Cycle Releasers (`b2xc3, c2xd3, d2xc3, d2xe3, e2xd3, e2xf3, g2xf3`):**
   - **Subcase `Non-Starved(v)` with alive slider:** Even when $u$ is in check (e.g., `e7xf6` evading `Nf6+`), apply `M10` Thm 3.5(3)'s 6-ply check-resolution lift (`b, m_chk, e, a, b^{-1}, a^{-1}`) to reach $\rho(v) \in R(s_0^\dagger)$, followed by Lemma 2.3's 3-cycle (Witness #8).
   - **Subcase `Non-Starved(u) -> Starved(v)` (`CE-3b` Fix — `e` captures opponent's last free shuttle!):** Because $u$ was Non-Starved, the capturing side STILL has its free shuttle $S_{\text{mover}}$ at $v$, and the captured knight `BN2` was alive at $u$!
     * If the opponent's other knight `BN1` died by a White non-pawn: flip `BN1`'s capture-square color early from $s_0^\dagger$ (`B1`).
     * If `BN1` died on an outer-pawn capture (e.g., `CE-3b`: `e7xf6` killing `WN2` after `a7xb6` killed `WN1`!): **Retroactive Knight-Swap from $s_0^\dagger$!** Execute `e7 x WN1(f6)` + **`Bf8-e7-d6-f8`** (3-cycle!) **FIRST** while `WN2` is still alive (and before `qd8`/`bf8` die, if missing in $v$!), then let `WN2` capture any missing `qd8`/`bf8` and die on `a7 x WN2(b6)` LAST (`stm = W`, exact $v$!). Dual-engine verified on Q2's verbatim 14-ply `CE-3b` (`#Q13`: `14p vs 19p`, `cr = KQkq`, Depth 0 `B1`!).
     * If `BN1` is alive and sealed (e.g., `g8` by `f7-f6+h7-h6`, `a8`/`h8` by `G3-Seal`): execute `x2 x BN2(y3)` + slider 3-cycle while `BN1` is STILL FREE (and before `Qd1`/`Bf1` die if missing!), kill any missing slider, park the mover's surviving shuttle $S_W$ (or unlocked slider `Qd1-c2`) off-square, walk `BN1` into its corner and execute Black's sealing move (`h7-h6`/`a7xb6`/`h7xg6`), then return $S_W$ (or `Qc2-d1`) **LAST** (`stm = B`, exact $v$, Depth 0 `B1`!).
2. **3 Self-Blocking Edge Captures (`b2xa3, c2xb3, g2xh3`):** Unlock the `KQkq`-safe perpendicular **5-cycles** (`Bc1-b2-c3-d4-b2-c1`, `Qd1-c2-c3-c4-c2-d1`, `Bf1-g2-f3-e4-g2-f1`; Witnesses #1–3), using Knight-Swap when the slider is dead and both opponent knights die (Witness #5) and Pre-Plug Reordering if an outer pawn blocks a 5-cycle square.
3. **Regime-II Pawn Capture (`c2xd3, e2xd3, b2xc3, d2xc3` & mirrors) — `CE-5a` Fix (Works EVEN With `Qd1` & `Bf1` BOTH Dead Under Full `KQkq`!):**
   - In Regime II `X3c`, BOTH the Regime-II White outer pawn (`f2` or `a2`) and Black outer pawn (`a7` or `f7`) AND all 4 knights are dead in $v$.
   - **Direct Knight Liquidation (Depth 0 `(B1)`, ZERO sliders and ZERO surviving shuttles needed!):** For `c2xd3`/`e2xd3` (with `f2, a7` dead; mirrors for `b2xc3`/`d2xc3` with `a2, f7` dead): from $s_0^\dagger$, clear any `0` bits of `cr(v)` (`Ra1-b1-a1`, `rh8-g8-h8`), let `BN1` capture `Nb1`, any dead `Qd1`/`Bf1`, and `f2` on `f2`; let `WN1` capture `a7` on `a7` and capture `BN1` on a **freely toggleable Light or Dark square** (e.g., `c5` vs `e4`, flipping parity directly!); let `BN2` capture `WN1`, hop onto `d3` (check-free against `Ke1`), and finish with **`c2 x BN2(d3)`** (or `e2 x BN2(d3)`) LAST! Dual-engine verified on Q2's verbatim 27-ply `CE-5a` (`#Q20`: `27p vs 24p`, `cr = Kq`, Depth 0 `B1`!). *(Aligned 100% with `P3`'s Escape Hatch D.)*

#### Case 1.3: Knight Captures Inner Pawn (`X4a`, `X2a: Nxc7#`, `X2b: Nxg7#`) — Including ALL **`209,237`** Checking `Nxp+` (`|E**| = 0`) & Immediate Checkmates!
From $s_0^\dagger$, inject the parity flip **BEFORE ply $t$** via **Early-Pawn-Push Surgery** (`0` quiet moves required after ply $t$!):
1. **Standard Files (`b7, c7, e7, g7`, rank-6 `x6` empty):** Push `1... x7-x6` (`+1` Black move; before `Ke8-d8` if `Kd8`), capture `N x x6` (zero check to `Ke8`), assemble $u \setminus \{p\}$, and deliver quiet `N -> x7` / `x7+` / `x7#` (Witnesses #9–10).
2. **Check-Collision File (`Nxd7` with locked `Ke8`):** Push **`1... d7-d5`** + **`Nxd5`** (bypassing `Nxd6+` check, Witness #34).
3. **Occupied-Rank-6 Subcase (`h7xg6` on `Nxg7#`, `a7xb6` on `Nxb7#`, `f7xe6` on `Nxe7`):** **3-Move Gadget** (`1... g7-g6, WN1xg6, h7xg6, ..., WN2g7#`; Witness #11, `27p vs 28p`, full `KQkq`).

#### Case 1.4: Regime-II Outer Pawn Captures Inner Pawn (`X4b`, including ALL **`2,736`** Checking `c6xd7+` / `d3xe2+`)
**Pawn-Pre-Push Injection (`M10` Thm 4.3(2)):** Replace `(c5-c6, c6xd7+)` with `(d7-d6, c5xd6, d6-d7+)` (and mirrors `c6xb7, d6xc7, d6xe7`). Requires **0 knights, 0 sliders, and 0 shuttles**, preserving full `KQkq` (Witness #36: `23p vs 24p`).

---

### 3.2 Door 2 — Double Pawn Push & 2nd Edge Push (`X5a, X5b, X3b_NOEP, X3b_EP`)

1. **`X5a` (`a2-a4, f2-f4, h2-h4`) & `X3b_NOEP`:** `verify_cage_geometry.cpp` CHECK 5 certifies Black pawns in $\mathcal{C}_{\text{ext}}$ reach **only `{c4, d4}`** on rank 4, so `X5a` has strictly `0` legal EP exits. $u$ is check-free $\implies \rho(u) \in R(s_0^\dagger)$; split `x2-x4` via $\rho(u) \xrightarrow{b} \bullet \xrightarrow{\texttt{x2-x3}} \bullet \xrightarrow{b^{-1}} \bullet \xrightarrow{\texttt{x3-x4}} v$ (Witness #12; or Direct Pre-Split `x2-x3, x3-x4` at Moves 1–2 if Black's sole shuttle collides with `x3`).
2. **`X5b` (2nd straight outer push `a3-a4, f3-f4, h3-h4`):** In the Non-Starved Regime, **Double-Push Compression** replaces `(x2-x3, x3-x4)` by `x2-x4` (`-1` White move, `eff_ep == none`), routing `Nb1`/`Ng1` around `a4`/`h4` even when `Ra2+Na1` or `Rh2+Nh1` (Witness #13: `15p vs 14p`). *(Note: in the Starved Regime II, `P3` independently discovered the 16-orbit 1-ply $\mathcal{U}$-leaf family `$v_{\text{starve-X5b}}$`, closed by `P3` via Criterion `(B3-1)`.)*
3. **`X3b_INNER_PAWN_DOUBLE_EP` — Unconditional Criterion `(B3-1)` Closure (`CE-5b` Fixed for Dead `Qd1 + Bf1` Under Full `KQkq` & `a2, h2` Home!):**
   - Occurs **exclusively** in Regime II when Black has a pawn on `c4` (`f7xe6xd5xc4`, `a2` dead; White plays `b2-b4` or `d2-d4`) or `d4` (`a7xb6xc5xd4`, `f2` dead; White plays `c2-c4` or `e2-e4`). As proved at Gate 1, active `eff_ep` locks $v_{\text{ep}} \in \mathcal{U}$, yet $v_{\text{ep}} \notin \mathcal{M}$ and **every** 1-ply reply $v_{\text{ep}} \xrightarrow{m'} w$ lies in $\mathcal{P}$ unconditionally (even with **`Qd1` & `Bf1` BOTH dead, full `KQkq`, `a2 & h2` BOTH home, and `0` knights!**):
   - **Reply Class 1 — Any Non-EP Reply $m'$ (e.g., `h7-h6`, `f7-f6`):** Clear `eff_ep = none`! **Save the 2nd push (`c3-c4`, `e3-e4`, `b3-b4`, `d3-d4`) as White's spacer right after `c5xd4`/`d5xc4` and right before $m'$!**
     * For `c2-c4` (`d2-d4`): play `c2-c3` (`d2-d3`) at Move 1 (`BN1` reaches `Qd1` via `e3 -> d1` avoiding `c3`!), execute `a7xb6, f2xe3, b6xc5, e3xd4, c5xd4`, then **`W: c3-c4`** (SPACER!), then **`B: m'`**! Dual-engine verified with `Qd1+Bf1` BOTH dead, full `KQkq`, `a2 & h2` BOTH home (`#Q21`: `32p vs 27p`!).
     * For `e2-e4` (`b2-b4`): execute `f2xe3xd4` (`a2xb3xc4`) FIRST (vacating `e3`/`b3`), play `e2-e3` (`b2-b3`) while knights are alive, finish `a7xb6xc5xd4` (`f7xe6xd5xc4`), then **`W: e3-e4`** (`b3-b4`), then **`B: m'`**!
   - **Reply Class 2A — EP Capture `c2-c4, d4xc3 e.p.` (and mirror `d2-d4, c4xd3 e.p.`):** `a7` ends on `c3` with `c2, f2` dead! From $s_0^\dagger$, let `BN1` kill `Qd1, Bf1, f2`, let `WN1` kill `BN1` on a **freely toggleable Light/Dark square** (exact parity flip!), let `BN2` kill `WN2`, let `WN1` kill `BN2` on `b4` right after `a7-a5`, then finish **`B: a5 x WN1(b4)` $\to$ `W: c2-c3` (SPACER!) $\to$ `B: b4 x c2(c3)`**! Dual-engine verified with `Qd1+Bf1` BOTH dead, full `KQkq`, `a2 & h2` BOTH home (`#Q22`: `32p vs 27p`!). *(Mirror for `d2-d4, c4xd3 e.p.`: `f7-f5, f5xWN1(e4), d2-d3, e4xd3`.)*
   - **Reply Class 2B — EP Capture `e2-e4, d4xe3 e.p.` (and mirror `b2-b4, c4xb3 e.p.`):** `a7` ends on `e3` with `e2, f2` dead!
     * **When `Qd1` is dead in $v$ (`CE-5b` worst case, `Qd1+Bf1` BOTH dead, `KQkq`, `a2/h2` home!):** **Queen Sacrifice on `d4` + `f2 x BN2(e3)` Spacer!** From $s_0^\dagger$: push `e2-e3`, deploy `Qd1-g4` (leaving `Qd1` alive to toggle parity!), let `BN1` kill `Bf1` and **`e3`** (vacating `e3`!), let **`Qd1` capture `BN1` on a freely toggleable Light/Dark square** (e.g., `f5` vs `f4`), park `BN2` on vacated `e3`, execute `a7xWN1(b6)` & `b6xWN2(c5)`, then finish **`W: Qd1 -> d4` (SPACER #1!) $\to$ `B: c5 x Qd1(d4)` (`Qd1` dies!) $\to$ `W: f2 x BN2(e3)` (SPACER #2!) $\to$ `B: d4 x f2(e3)`**! Dual-engine verified with `Qd1+Bf1` BOTH dead, full `KQkq`, `a2 & h2` BOTH home (`#Q23`: `32p vs 29p`!).
     * **When `Qd1` is alive in $v$** (note `Bc1` is ALWAYS alive for `b2-b4, c4xb3 e.p.`): if `Bf1` is alive, use `e2-e3 + Bf1-e2-d3-f1` + Pawn-Identity Swap (Witness #14); if `Qd1` is alive and `Bf1` is dead (for `e2-e4, d4xe3 e.p.`), **`Qd1` itself is alive** and provides both the legal 5-cycle **`Qd1-e2-d3-c4-e2-d1`** parity flip AND the `Qd1-e2-d1` spacer! *(For `b2-b4, c4xb3 e.p.`, `Bc1` is ALWAYS alive in $\mathcal{C}_{\text{ext}}$, so `b2-b3 + Bc1-b2-a3-c1 + b3xc4 + a2xb3 + f7xe6xd5xc4 + c4xb3` with `Bc1-b2-c1` spacer always works, Witness #14!)*

---

### 3.3 Door 3 — Non-Castling Rook/King/Queen Odd-Cycle Release & `G3-Seal` (`X0_CR0, X6d, X7a–X8c, X9a, X9b, X2c, X2d`)

1. **`X0_CR0` (Non-Castling `cr -> 0`):** Closed unconditionally by Criterion `(B2)` (`SA-19` Theorem 1 + 16-ply all-rook-stripper). Strictly disjoint from `X1_CASTLE_OO`.
2. **King Release (`X7a: Ke1-f2`, `X7b`, `X7c: f2-f3 [cr_W=0]`, `X8a: rook drops last cr_W w/ f2 vac`, unsealed `X6d: f2xe3/g3 [cr_W=0]`):**
   - **Combined King/Rook Odd-Cycle Theorem (`verify_cage_geometry.cpp` CHECK 2 — `2,676/2,676` certified, `0` failures; also confirmed by `Q2` with open-file `ra8/rh8` rays added!):** Across all `2,676` reachable `f2`-vacated configs of $\mathcal{C}_{\text{ext}}$, **`2,672`** admit a pawn-free, pawn-unattacked King odd walk of length `5/7/11`, and the exact **`4` tube-trapped configs** (`{a2/a3, f2xe3, h2xg3 | a7/a6, f6, h7xg6xf5}`) have all 4 knights dead, `h2, h3` empty, and `WK = 0`, immediately unlocking **`Rh1-h2-h3-h1`** (Witness #18: `27p vs 34p`, `cr = k`).
   - If `X7c` (`f2-f3`) seals Black's last knight on `g1` (because `h2-h3` was already played), run `f2-f3` + `Ke1` odd-cycle BEFORE `h2-h3` and play `h2-h3` LAST (`B1`).
3. **3-Collinear Corner Rook Release, `G3-Seal`, & `Non-Starved(u) -> Starved(v)` Seam (`X6d, X8b, X8c` — Closing `CE-3a`, `CE-3c`, `CE-4c`!):**
   - **Unsealed `X8b` & Unsealed `X6d` (`a2xb3` w/ `WQ=0`, `h2xg3` w/ `WK=0`, `f2xe3/g3` w/ `cr_W=0`):**
     * Standard `Non-Starved(v)` exits immediately unlock `{a1, a2, a3}`, `{h1, h2, h3}`, `{h1, g1, f1}`, or `Ke1` odd-cycle (with Pre-Seal Reordering if `Ng1` is sealed on `g1` by `f2-f3+h2-h3`, Witness #17).
     * **Unsealed `X6d` killing Black's last knight (`Non-Starved(u) -> Starved(v)`):** Closes at **Depth 0 `(B1)`**! From $s_0^\dagger$, execute `a2 x BN1(b3)` (or `h2 x BN1(g3)` or `f2 x BN1(e3)`) **FIRST** while `BN2` is alive, run **`Ra1-a2-a3-a1`** (or `Rh1-h2-h3-h1` or `Ke1` odd-cycle) using `BN2` as shuttle, then kill `BN2` via the second outer capture (e.g., `h2 x BN2(g3)`) LAST! (If `BN1` is alive & sealed on `g1/a8/h8/g8`, park `Ra1` on `a2` / `Ke1` on `f2`, seal `BN1`, and return `Ra2-a1` / `Kf2-e1` LAST!) Dual-engine verified (`#Q16`: `13p vs 16p`, `cr = Kkq`, Depth 0 `B1`!).
   - **`X8c_UNSEAL_H_CORNER_F_MOVE` (`f2-f3` or `f2xe3` unsealing `G3-Seal(h1)` `N@h1 + Rg1 + h2xg3`, `WK = 0, WQ = 1`) — ALL 3 Regimes Closed (`CE-3a`, `CE-4c`):**
     * **Regime 3A — White `Nh1` + `Non-Starved(v)` (`f2-f3`, or `f2xe3` with another Black shuttle surviving):** 13-ply Conjugated Unseal 7-Cycle from $\rho(v)$ (`Nh1-f2, b, Rg1-h1, b^{-1}, Rh1-h2, b, Rh2-h3, b^{-1}, Rh3-h1, b, Rh1-g1, b^{-1}, Nf2-h1`; Witness #37: `19p vs 30p`, Depth 0 `B1`!).
     * **Regime 3B — BLACK Sealing Knight `nh1` on `h1` (`CE-4c` Fix!):** `nh1` itself IS a Black knight and immediately becomes Black's own unsealed shuttle! From $\rho(v)$ (`stm = W`), using ANY White shuttle $a \leftrightarrow a^{-1}$ (e.g., `Nb1-a3-b1`), execute the **13-Ply Conjugated Black-Unseal 7-Cycle**:
       $$\texttt{a, nh1-f2, Rg1-h1, nf2-g4, Rh1-h2, ng4-e5, Rh2-h3, ne5-g4, Rh3-h1, ng4-f2, Rh1-g1, nf2-h1, } a^{-1}$$
       landing on **exact $v$ (`stm = B`, `0` other Black shuttles needed!)** — or wrap inside Lemma 2.3 if knights block `{g4, e5, h3}` (or run Pre-Seal `h2xg3 + Rh1-h2-h3-h1 + Rh1-g1 + f2-f3 + ng4-f2-h1`). Dual-engine verified on Q2's verbatim 21-ply `CE-4c` (`#Q19`: `21p vs 36p`, `cr = Qk`, Depth 0 `B1`!).
     * **Regime 3C — `f2xe3` Killing Black's Last Knight (`CE-3a` = `P3`'s `$v_{\text{starve-X8c}}$`!):** As proved at Gate 1 (independently confirmed by `P3` Theorem 3.2 and refined via `Q2`'s `CE-R2-1`), `CE-3a` itself — and continuations keeping `Nh1` on `h1` with $\le 1$ Black outer move (or $\le 3$ Black outer moves if White's free knight `WN2` plugs `f2` via `Ng4-f2`, forcing `3` post-`f2xe3` White moves `Nd3-f2, Nf2-h1, Ng4-f2`!) — **genuinely lies in $\mathcal{U}$**. **Exact Closure by Finite Zero-Mate Pocket `(B3-6)`:**
       - *Zero checkmates anywhere inside Depth `<= 6` pocket $D(v)$:* At Depths 0–5 inside $D(v)$, all 10 inner pawns stay intact (`b7, c7, d7, e7, g7` unpinnable), `Rg1` is boxed on `g1`, `Nh1` is on `h1`, and White has at most 1 free knight (`WN2`). Quiet checks `d6+/f6+` have legal unpinnable inner-pawn captures (`c7, e7, g7`); capturing `Nxc7#/Nxg7#/Nxf7#` exits $D(v)$ immediately into $\mathcal{P}$ via Early-Pawn-Push (`1...c6`/`1...g6`/`1...f5`, keeping `Nh1` sealed on `h1`!). And when `WN2` plugs `f2` (`CE-R2-1`), `Nh1` has `0` legal moves and `Nf2` only jumps to `{d1, d3, e4, g4, h3}` (zero checks to `Ke8`!). Hence $D(v) \cap \mathcal{M} = \emptyset$.
       - *Exact Ply-by-Ply Collapse into $\mathcal{P}$ (Bounded Depth $k = 6$):*
         * **Ply 1 (`B: m_1`):** Any Black inner-pawn move, double push, or `ra8-b8`/`rh8-g8` enters $\mathcal{P}$ immediately (`P3` Thm 3.2). Only a single-rank move of a rank-7 outer pawn stays in $D(v)$: either a single push $m_1 \in \{a7\text{-}a6, f7\text{-}f6, h7\text{-}h6\}$ **or** a home outer capture $m_1 \in \{a7\text{x}Nb6, f7\text{x}Ne6, h7\text{x}Ng6\}$ (which kills `WN2`, eliminating the `WN2`-plug branch so closure occurs by Depth 4!).
         * **Ply 2 (`W: m_2`):**
           - **`Nh1-f2`** (actual unseal!) enters $\mathcal{P}$ immediately (`h2xg3 + Rh1-h2-h3-h1 + Rh1-g1 + Nd3 + f2xe3 + m_1 + Nd3-f2`; `#Q10`: `25p vs 20p`!).
           - **`Ke1-f2`** (when `WQ = 0`) enters $\mathcal{P}$ **immediately at Depth 2** (`f2xe3` **FIRST** while `BN2` is alive — leaving `g3` empty! — then `Rh1-g1`, `Ng1 -> h1`, the 4-move odd-parity King loop **`Ke1-f2-g3-f3-f2`** using `BN2` as Black shuttle, `m_1`, and **`h2 x BN2(g3)` LAST**; `#Q29`: `25p vs 36p`!).
           - Any White inner pawn push / double push / `e3-e4` / `g3-g4` / `N x pawn` enters $\mathcal{P}$ immediately (Split-Odd-Cycle Transport / PKC / Early-Pawn-Push keeping `Nh1` sealed!). If $m_2$ checks `Ke8` (`Nb5-d6+`), every Ply-3 reply enters $\mathcal{P}$ at Depth 3. Only quiet non-checking `WN2` (incl. `Ng4-f2` plugging `f2`!), `a2-a3`, or `Ra1-b1` stays in $D(v)$.
         * **Ply 3 (`B: m_3`):** Only a 2nd distinct rank-7 outer push/capture in $\{a7, f7, h7\}$ stays in $D(v)$ (`a6-a5` compresses; `b6-b5` commutes via PKC!).
         * **Ply 4 (`W: m_4`):**
           - Every **non-checking** legal White move $m_4$ that leaves **`f2` empty** enters $\mathcal{P}$ immediately (`h2xg3 + Rh1-h2-h3-h1 + Rh1-g1 + m_2 + m_4 + Nd3 + f2xe3 + m_1 + Nd3-f2 + m_3 + Nf2-h1`; `#Q11`: `27p vs 22p`, and with Ply-1 `a7xNb6` `#Q30`: `27p vs 34p`!). `Ke1-f2` at Ply 4 closes immediately via the same `f2xe3`-first `Ke1-f2-g3-f3-f2` loop as Ply 2 (`#Q29`).
           - If $m_4$ checks `Ke8` (`Nb5-d6+`/`Ne4-f6+`), `w_4` is NOT mate, and 100% of Depth-5 replies enter $\mathcal{P}$ via pre-seal `c7xd6 + Qd8-c7-b6-d8` keeping `Nh1` on `h1` (`#Q12`: `28p vs 29p`!).
           - **ONLY** when `WN2` occupies **`f2`** at Depth 4 (`m_2` or `m_4 = \texttt{Ng4-f2}`, `CE-R2-1`!) can $w_4$ stay in $D(v)$ (because placing `N1@h1` AND `N2@f2` strictly after `f2xe3` requires `3` White moves `Nd3-f2, Nf2-h1, Ng4-f2`, impossible with `<= 2` Black moves!).
         * **Ply 5 (`B: m_5`, with `WN2` plugging `f2`):** Only the 3rd distinct rank-7 outer push/capture (e.g., `h7-h6`, `CE-R2-1` Depth 5) stays in $D(v)$; every other Black move exits into $\mathcal{P}$ immediately.
         * **Ply 6 (`W: m_6`, `stm = B` — 100% FORCED EXIT INTO $\mathcal{P}$!):** Neither `Nh1` (`0` moves) nor `Nf2` can check `Ke8` in 1 move! If $m_6$ vacates `f2`, closure needs only 2 post-`f2xe3` White moves; if $m_6$ keeps `WN2` on `f2` (e.g., `Ra1-b1`, `a3-a4`, inner push), Black's **3** outer moves `{m_1, m_3, m_5}` supply the exact 3 tempos for **`f2xe3` $\to$ `m_1` $\to$ `Nd3-f2` $\to$ `m_3` $\to$ `Nf2-h1` $\to$ `m_5` $\to$ `Ng4-f2`** (executing $m_6$ before `f2xe3`)! Dual-engine verified on `Q2`'s exact `CE-R2-1 + Ra1-b1` (`#Q27`: `29p vs 36p`, `cr = kq`!).
   - **Sealed-Corner `X6d` (`b3xc4` / `g3xf4` on `G3-Seal(a1)` / `G3-Seal(h1)` — `CE-3c` & `CE-R2-2` Fix!):**
     * When Black retains a shuttle at $v$: closes at Depth 0 `(B1)` via the 13-ply Conjugated Unseal 7-Cycle (`Na1-b3, b, Rb1-a1, b^{-1}, Ra1-a2, b, Ra2-a3, b^{-1}, Ra3-a1, b, Ra1-b1, b^{-1}, Nb3-a1`; mirror for Black `na1`!).
     * When `b3xc4` (`g3xf4`) kills Black's last knight (`CE-3c`, `CE-R2-2`): **IDENTICAL Finite Zero-Mate Pocket `(B3-6)`** to `CE-3a` (`a2xb3 + Ra1-a2-a3-a1 + Ra1-b1 + Nc5/Nd4 + b3xc4 + m_1 + Nc5-b3 [+ m_3 + Nb3-a1 [+ m_5 + Nd4-b3]]`, note `Ke1` cannot even reach `b3`!). Dual-engine verified on `Q2`'s verbatim `CE-3c` (`#Q14` Depth-2 unseal: `25p vs 20p`, `#Q15` Depth-4 unplugged: `27p vs 22p`) AND `Q2`'s exact `CE-R2-2 + Rh1-g1` (`#Q28` Depth-6 `Nd4-b3` plug: `29p vs 32p`, `cr = kq`!).
4. **`X9a` (`N x Bc1` / `N x bc8`) & `X9b` (`N x Bf1` w/ `WK=0`) — Including `CE-4a` & `CE-4b` on `G3-Seal`!**
   - **Unsealed `X9a`:** If `Qd1` alive, unlocks `Qd1-c1-b1-d1` (`KQkq`-safe; `9/9` congested configs certified; Witness #16). If `Qd1` dead, Pre-Capture Reordering kills `Bc1` + runs `Qd1-c1-b1-d1` BEFORE `Nxd1` (`P1` `E2`).
   - **`X9a` on `G3-Seal(a1)` (`CE-4a` Fix!):** Because `a2xb3` already killed `BN1`, the sealing knight on `a1` is White `Na1`, and `(Rb1, Qd1)` is trapped on bipartite $P_3$! **Retroactive Pre-Seal Reordering from $s_0^\dagger$:** Capture `Bc1` (`Nb3xc1`), step `Nc1-b3`, run **`Qd1-c1-b1-d1`** (3-cycle — BEFORE `Ra1-b1`, `Na1@a1`, and `a2xb3`, and before `Nxd1` if `Qd1` dead!), THEN seal `a1` (`Ra1-b1`, `Nb1->a1`, `a2 x BN1(b3)`), and route `BN2` via `b4 -> a2 -> c1` LAST! Dual-engine verified on Q2's verbatim 24-ply `CE-4a` (`#Q17`: `24p vs 27p`, `cr = Kkq`, Depth 0 `B1`!).
   - **Unsealed `X9b`:** Unlocks `Rh1-g1-f1-h1` (`WK = 0`; Pre-Seal if `Ng1` sealed on `g1` by `f3+h3`, Witness #17).
   - **`X9b` on `G3-Seal(h1)` (`CE-4b` Fix!):** **Retroactive Pre-Seal Reordering from $s_0^\dagger$:** Evacuate `Ng1`, capture `Bf1` (`Ne3xf1`) + step `Nf1-e3`, run **`Rh1-g1-f1-h1`** (3-cycle — clears `WK -> 0`, BEFORE `Nh1@h1` and `h2xg3`!), slide `Rh1-g1`, walk `Ng1 -> h1`, seal via `h2 x BN1(g3)`, and step `Ne3-f1` LAST! Dual-engine verified on Q2's verbatim 24-ply `CE-4b` (`#Q18`: `24p vs 23p`, `cr = Qkq`, Depth 0 `B1`!).
5. **Immediate Checkmates `X2c (Nxf7# / Nxf2#)` & `X2d (Rh1xh8# / rh8xRh1#)`:** `X2c` via Early-Pawn-Push `f2-f3` + `Nxf3` + quiet `Nf2#` (Witness #19: `24p vs 27p`, `MATE#`); `X2d` via `rh8-g8-f8-h8` before `Rh1xh8#` (`P1` `E6d`).

---

### 3.4 Door 4 — Castling Execution (`X1_CASTLE_OO`, Including `cr -> 0`, `Nf2` Congestion, & Open-`h`-File `rh8` `CE-2`!)

By `P1` Theorem C2, every Door 4 exit on $\partial^+ \mathcal{C}_{\text{ext}}$ is **`O-O`** (`O-O-O` is impossible inside $\mathcal{C}_{\text{ext}}$; Witness #22 additionally certifies `O-O-O`).

**Theorem 3.1 (Airtight First-Exit Castling Splicing Theorem — Closing `R2`, `R3`, AND `Q2` Bug #2 `CE-2` `[T]`):**  
For **every** Non-Starved state $u \in \mathcal{C}_{\text{ext}}$ where White legally plays $e = \texttt{O-O}$ reaching $v$ (whether `cr(v) != 0` **or** `cr(v) == 0` where `SA-19` does not apply!):
1. **Zero Check, Zero Mate, Zero Pins, Zero `O-O` Shuttle-Interference:** Because all 10 inner pawns are intact in $u$, $u$ is check-free ($\rho(u) \in R(s_0^\dagger)$), neither `O-O` nor any move of the Corridor 5-Cycle ever checks `Ke8`/`Kd8` (`verify_cage_geometry.cpp` CHECK 4: `0` checks), zero pins exist, and **`0`** shuttle-interference cases exist for the 3-ply lift $\rho(u) \xrightarrow{b} \bullet \xrightarrow{\texttt{O-O}} \bullet \xrightarrow{b^{-1}} \rho(v)$ (CHECK 4b: `0`).
2. **Exhaustive ALL-6-Piece-Type Classification of `h1`-Attackers at $v$ (Upgraded `verify_cage_geometry.cpp` CHECK 4):**
   Across all `3,728` outer-pawn configurations of $\mathcal{C}_{\text{ext}}$, checking **all 6 Black piece types (`P, N, B, R, Q, K`)** right after `O-O`:
   - `pawn = 0`, `B/Q = 0`, `K = 0`, `ra8 = 0`, `otherR(g8) = 0`.
   - **ONLY TWO possible `h1`-attackers exist on the entire chessboard:**
     1. A **Black knight on `f2`** (`Nf2`, when `f2` vacated), and/or
     2. **Black's rook `rh8` on `h8`/`h7` down an open `h`-file** (`h2` and `h7` BOTH off file `h`; **`144 / 3,728`** configs!).
3. **Complete 3-Case Closure (All Depth 0 `(B1)`!):**
   - **Case 4A (`h1` unattacked at $v$):** Execute `M2` Thm D2's 9-ply Corridor 5-Cycle from $\rho(v)$ (`stm = W`): `Kg1-h1, b, Rf1-e1, b^{-1}, Re1-g1, b, Rg1-f1, b^{-1}, Kh1-g1` $\to$ exact $v$ (`stm = B`).
   - **Case 4B (`h1` attacked ONLY by `Nf2`, `h`-file closed):** Execute our **9-Ply Evacuated Corridor 5-Cycle** from $\rho(v)$ (`stm = W`):
     $$\texttt{1. Rf1-e1} \;\; \texttt{Nf2-g4} \;\; \texttt{2. Kg1-h1} \;\; \texttt{Ng4-y} \;\; \texttt{3. Re1-g1} \;\; \texttt{Ny-g4} \;\; \texttt{4. Rg1-f1} \;\; \texttt{Ng4-f2+} \;\; \texttt{5. Kh1-g1}$$
     with `y in {e5, h6, f6}` (`Kh1-g1` legally evades `Ng4-f2+`, working even when `Nf2` is Black's sole knight and under `cr(v) -> 0`; Witnesses #20–21). Whenever knights occupy `g4` and/or `e5` (even under maximum `{a3, f3, h3, a6, f6, h6}` pawn clutter!), wrap the 9-ply cycle inside Lemma 2.3's conjugated evacuation $E \cdot C_{\text{OO}} \cdot E^{-1}$ — **`8/8` all `{g4, e5}` knight-blocking combinations exhaustively certified in `verify_congestion_bfs.cpp`**!
   - **Case 4C (Open `h`-file `rh8` attacking `h1` — `CE-2` Fix, works for BOTH `BK = 1` and `BK = 0`, even with `Nf2`, even when Starved!):** **Retroactive Pre-`h7xg6` `O-O` Reordering from $s_0^\dagger$!**
     1. While **`h7` still stands on `h7` (shielding `h1` from `rh8`!)** and `f2` still stands on `f2` (blocking `Nf2`!): clear any `0` bits of `WQ/BQ/BK`, capture `Bf1` on `f1` with `BN1` and step `BN1` off `{f1, g3}` (e.g., `f1-g3-e4` so `f1` is unattacked!), evacuate `Ng1`, and play **`O-O`**!
     2. Immediately execute the unobstructed 9-ply Corridor 5-Cycle (`Kg1-h1, b, Rf1-e1, b^{-1}, Re1-g1, b, Rg1-f1, b^{-1}, Kh1-g1`) while `h7` shields `h1` (flipping White parity by `+1`!).
     3. **After** `Kg1` and `Rf1` return home: execute `h2xg3` / `g3xf4`, `h7xg6` / `g6xf5`, any other outer-pawn/dead-officer moves, route surviving knights (including `Nf2` if `f2` vacated) and corner rooks (`Ra1-b1`, `ra8-b8`), landing on **exact $v$ (`stm = B`, exact `cr(v)`)**!
     Dual-engine verified on Q2's verbatim 29-ply `CE-2` (`#Q9`: `29p vs 36p`, `cr = k`, Depth 0 `B1`!).
   - **Exact BTM/WTM Mirror for Black `O-O` (`R2` Catch):** Mirror sequences starting on `stm(\rho(v)) = B` and ending on `stm(v) = W` (certified in `verify_congestion_bfs.cpp`). $\blacksquare$

---

### 3.5 Door 5 — Mobile-Piece Captures, Pawn-Knight Commutation, & Broad-Cage Promotions (`X6a, X6b, X6c, X10a_NOCHK, X10a_CHK, X10b, X10c`)

1. **`X6a`, `X6b`, `X6c`, & Broad-Cage Promotions (`=Q/=R/=B/=N`):** Closed unconditionally via Pawn-Knight Commutation (`(x2-x3, x3xy4) <-> (x2xy3, y3-y4)`, plus `g3`-overlap swap Witness #30), `P1` `E4` rank-4 collapse for `X6c`, and pre-promotion Pawn-Knight Commutation for broad-cage promotions including trapped `a8=B` (Witness #31). Zero opponent shuttles required.
2. **`X10a_NOCHK` (Non-Checking `N x N`, `R x N`, `K x N`):** Opposite-color capture of the doomed Black knight + seal-last ordering (park the non-checking capturing piece first, walk any trapped Black knight into `g1`/`a1`/`h1`, execute White's sealing move LAST; Witness #25).
3. **`X10a_CHK` (Checking `N x N+`, Non-Mate — Complete Depth-3 Zero-Mate Pocket Theorem `(B3-3)`, Closing `Q2` Bug #1 `CE-1`!):**
   - **Step 0 — Immediate Depth-0 `(B1)` Cases:**
     * If `v` is Non-Starved (`Non-Starved(v)`), OR Black's King stands on **`d8`** (`BK = BQ = 0`: `ra8, rh8` are alive and `WN1` cannot simultaneously block `Ke8-d8` on `e8` AND block both `ra8-b8` and `rh8-g8`!), OR either non-checking knight (`BN1` or `WN1`) was killed by an enemy non-pawn (allowing opposite-color kill toggle early from $s_0^\dagger$ while keeping `WN2 x BN2+` last!) $\implies$ **$v \in \mathcal{P}$ at Depth 0 (`B1`)**!
   - **Step 1 — Remaining Starved-$v$ States ($v \in \mathcal{U}$, `Ke8` on `e8`, `WN2 x BN2(d6/f6)+`):**
     All 10 inner pawns are intact in $u$, so `d6`/`f6` is attacked by unpinnable rank-7 inner pawns $\implies v \notin \mathcal{M}$. Inspect EVERY legal 1-ply reply $v \xrightarrow{m_1} w$ (`stm(w) = W`):
     * **King Evasions (`Ke8-d8` or `Ke8-f8` — Depth 1 $\in \mathcal{P}$!):** Drops `BK = BQ = 0`! From $s_0^\dagger$, capture `BN2` on an **opposite-color square** (Light vs Dark `d6/f6`, flipping Black parity by `+1`!), assemble all remaining pieces with `WN2` one hop from `d6`/`f6` (`b5`) and Black's King on `f8`/`d8`, and finish with the 3-ply check-evasion tail **`B: Kf8-e8` $\to$ `W: Nb5-d6+` $\to$ `B: Ke8-f8`** (`stm = WHITE`, exact `w`, even if `ra8`/`rh8` are sealed!). Dual-engine verified on `CE-1` (`#Q1: Ke8-f8`, `#Q2: Ke8-d8`, both `32p vs 37p`!).
     * **Inner-Pawn Captures (`c7xd6`, `e7xd6`, `g7xf6`):**
       - If the unlocked rank-8 slider (`qd8` for `c7xd6`; `qd8` or `bf8` for `e7xd6`; `bf8` for `g7xf6`) is **ALIVE**: closes at **Depth 1** (`w \in \mathcal{P}` via park-slider + seal + slider-return; Witnesses #32–33).
       - If the unlocked rank-8 slider(s) are **ALREADY DEAD** (e.g., `CE-1` with `qd8` & `bf8` dead!): $w$ genuinely lies in $\mathcal{U}$ (`Q2`'s retrograde proof). At $w$ (`stm = W`), White has at most 1 knight `WN1`, all 5 White inner pawns are intact, and **`d8` or `f8` is EMPTY** (and unattacked by any single knight checking from `d6`/`f6`) $\implies$ **ZERO Depth-2 moves $m_W: w \to w'$ can deliver checkmate!**
   - **Step 2 — Depth-2 Closure for ALL Non-Checking White Moves $m_W: w \to w'$ (`stm(w') = B`, Explicitly Disproving `Q2` Line 66 on `CE-1`!):**
     Since neither `BN1` nor `WN1` was killed by a non-pawn (Step 0), `BN1` is either (i) killed by a White outer pawn (`a2xb3`, `f2xe3`, `h2xg3`, `f2xg3`), OR (ii) alive and sealed (on `g1` by `Nh3` or `f2-f3+h2-h3`; on `a1`/`h1` by `Nb3`/`Ng3`; on `a8`/`h8` by `Nb6`/`Ng6` or `G3-Seal(a8/h8)`; or on `g8` by `f7-f6+h7-h6`). For **EVERY non-checking White move $m_W$** (including `a2-a3`, `f2-f3`, `Nh3-g5`, inner pushes, double pushes!):
     1. From $s_0^\dagger$, execute `WN2 x BN2(d6/f6)+` + **`m_1` (`c7xd6` / `e7xd6` / `g7xf6`) FIRST while `qd8` & `bf8` are ALIVE** (and before any blocking outer-pawn move `a7xb6`/`f7-f6`/`h7-h6`!),
     2. Immediately execute the unobstructed `KQkq`-safe **3-cycle** (**`Qd8-c7-b6-d8`** for `c7xd6`; **`Qd8-e7-f6-d8`** for `e7xd6`; **`Bf8-g7-h6-f8`** for `g7xf6`), flipping Black parity by `+1`!
     3. Let `WN1` kill any dead `qd8`/`bf8`, execute $m_W$ (if not the sealing move), and finish with **White's final move into $w'$** (`stm = B`):
        - If `BN1` sealed by White piece/pawn (`Nh3`, `h2-h3`, `Nb3`, `Ng3`, `Nb6`, `Ng6`): walk `BN1` into its corner (`nh3-g1`, etc.) and play White's sealing move (`Nf4-h3`, `h2-h3`, etc.) **LAST**!
        - If `BN1` killed by White outer pawn (`a2xb3`, `f2xe3`, `h2xg3`): hop `BN1` onto `b3`/`e3`/`g3` and play `a2xBN1(b3)` **LAST**!
        - If `BN1` sealed by Black move (`a7xb6`, `h7xg6`, `f7-f6+h7-h6`): execute Black's sealing move penultimate and play $m_W$ **LAST**!
     Dual-engine verified on **all 6** `CE-1` / `g7xf6` Depth-2 targets (`#Q3: w_1+a2a3`, `#Q4: w_1+f2f3`, `#Q5: w_2+a2a3`, `#Q6: w_2+f2f3`, `#Q7: w_1+Nh3-g5`, `#Q8: g7xf6+a2a3` — explicitly disproving `Q2`'s line 66 claim `w_1 + a2-a3, w_1 + f2-f3 in U`!)!
   - **Step 3 — Depth-3 Closure for Checking Ply-2 White Moves ($m_W = \texttt{WN1 -> f6+/d6+}$ under Pawn-Sealed `g1` `f3+h3`):**
     When `m_W` checks `Ke8`, $m_W$ must be played last into $w'$, so $w'$ may stay in $\mathcal{U}$ — yet $w' \notin \mathcal{M}$ (`d8`/`f8` empty + unpinnable `e7/g7/c7` captures!). At Depth 3 ($w' \xrightarrow{m''} w''$, `stm = W`): King evasions (`Ke8-d8/f8`) close via Step 1; inner-pawn captures (`g7xWN1(f6)` / `e7xWN1(f6)` / `c7xWN1(d6)`) execute **`m''` + `Bf8-g7-h6-f8` (or `Qd8` 3-cycle) FIRST** using `WN1`, then let `WN2` kill `qd8, bf8`, seal `BN1` on `g1` via `f2-f3 + h2-h3`, and finish with **`BN2 -> d6`, `WN2 x BN2(d6)+`, `m_1 (c7 x WN2(d6))` LAST** (`stm = W`, exact $w''$!). Dual-engine verified (`#Q26`: `38p vs 39p`, `cr = KQkq`!). $\blacksquare$
4. **`X10b_CAP_ROOK` (Non-Mate `N x R` & Open-File `R x R` — Including `CE-5c` & All **`2,484`** Checking `Rh1xrh8+`!):**
   - **`N x ra8` / `N x rh8`:** Toggle `ra8` (`a8` vs `b8`, `+1` Black move, clearing `BQ -> 0`) while Black knights are alive, capture on `b8`, assemble the rest, and step the White knight onto `a8` LAST (Witness #28: `7p vs 24p`; works even when `ra8` was Black's last shuttle!).
   - **Open-File `Rh1 x rh8+` (`2,484` checks, `bf8` dead):** `BK = 0` in $v$ unlocks `rh8-g8-f8-h8` 3-cycle BEFORE capture.
   - **Non-Checking Open-File `Ra1 x ra8` & `Rh1 x rh8` (`bf8` alive — `CE-5c` Fix!):** Inside $\mathcal{C}_{\text{ext}}$, Guard G3 forces `BQ = 1` whenever `a7` is off the `a`-file and `BK = 1` whenever `h7` is off the `h`-file — so the captured `ra8`/`rh8` was **locked** at $u$ and was NEVER Black's shuttle! Thus Black's shuttle survives at $v$, and `Ra1 x ra8` (`Rh1 x rh8`) opens the unobstructed 8-square vertical highway `{a1..a8}` (`{h1..h8}`), immediately closing at Depth 0 `(B1)` via **`Ra8-a7-a6-a8`** (**`Rh8-h7-h6-h8`**)! Dual-engine verified (`#Q24: Ra1xra8`, `11p vs 18p`, `cr = Kk`; `#Q25: Rh1xrh8` w/ `bf8` alive, `11p vs 18p`, `cr = Qq`!).
5. **`X10c_NONPAWN_CAP_OUTER_PAWN` (Non-Mate `N x {a,f,h}`-Pawn & Open-File `R x {a7,a6,h7,h6}` — Including All **`124,211`** Checking `Nxf6+`/`Nxf7+`!):**
   - `Nxa7`/`Nxh7`: `1... a7-a6` + `Nxa6` (`h7-h6` + `Nxh6`); `Nxf7`: **`1... f7-f5` + `Nxf5`** (`R1` Catch #2, Witness #26); pushed `Nxa6/Nxh6/Nxf6+` (`124,211` checks!): delete push + capture on home square (`Nxf7`, Witness #35); displaced `Nxb6/Nxe6/Nxg6`: keep `a7` home (`Nxa7` + mobile Black piece captures doomed `WN1` on Dark, Witness #27); open-file `Ra1 x a7/a6` / `Rh1 x h7/h6`: vertical rook 3-cycle (`Ra7-a6-a5-a7`).

---

## 4. Complete 30-Bucket Closure Matrix (Locked Char-for-Char to `P1` & `P3`, Zero Seam Abyss!)

| # | Exact `P1` `ExitClass` Bucket | Door | Non-Starved-$u$ Closure (`P2`, Incl. `Non-Starved(u)->Starved(v)`!) | Closed Even When Starved at $u$? | Exact Starved-$u$ Residual Handed Off to `P3` |
|---|---|---:|---|:---:|---|
| 1 | `X0_CR0` | 3 | **CLOSED (`B2`)** — `SA-19` + 16-ply stripper | **YES** | **None** |
| 2 | `X1_CASTLE_OO` | 4 | **CLOSED (`B1`)** — Case 4A / 4B (`Nf2`+`{g4,e5}` BFS) / **4C Pre-`h7xg6` `O-O` (`CE-2`)**, incl. `cr->0` | *Partial* (`4C` yes) | Starved-$u$ closed-`h`-file `O-O` (closed in `P3`) |
| 3 | `X2a_IMM_MATE_NXC` | 1 | **CLOSED (`B1`)** — `1...c6, Nxc6` + quiet `Nc7#` | **YES** | **None** |
| 4 | `X2b_IMM_MATE_NXG` | 1 | **CLOSED (`B1`)** — `1...g6` + 3-Move Gadget (`h7xg6`) | **YES** | **None** |
| 5 | `X2c_IMM_MATE_NXF` | 3 | **CLOSED (`B1`)** — `Nxd8, Kd8, f7-f6, Nxf6` + `Nf7#` | **YES** | **None** |
| 6 | `X2d_IMM_MATE_RXH` | 3 | **CLOSED (`B1`)** — `rh8-g8-f8-h8` before `Rh1xh8#` | **YES** | **None** |
| 7 | `X3a_INNER_PAWN_SINGLE` | 1 | **CLOSED (`B1`)** — 3-cycle / Pre-Plug / Pre-Cap / Pawn-ID Swap | No | Starved $u$ (closed in `P3`) |
| 8 | `X3b_INNER_PAWN_DOUBLE_NOEP` | 1/2 | **CLOSED (`B1`)** — Split `x2-x3-x4` or Slider 3-cycle | No | Starved $u$ (closed in `P3`) |
| 9 | `X3b_INNER_PAWN_DOUBLE_EP` | 2 | **CLOSED (`B3-1`)** — 1-Ply Leaf; all replies $\in \mathcal{P}$ (**`CE-5b` patched for dead `Qd1+Bf1`, `KQkq`, `a2/h2` home!**) | **YES** | **None** |
| 10 | `X3c_INNER_PAWN_CAPTURE` | 1 | **CLOSED (`B1`)** — 3-/5-cycles, **Knight-Swap (`CE-3b`)**, **Direct Knight Liq. (`CE-5a`)**, Check-Lift | *Partial* (`Reg II` yes) | Starved-$u$ Reg I `X3c` (closed in `P3`) |
| 11 | `X4a_KNIGHT_CAP_INNER_PAWN` | 1 | **CLOSED (`B1`)** — `x7-x6` / `d7-d5` / 3-Move Gadget (incl. all **`209,237`** checks!) | No | Starved $u$ (closed in `P3`) |
| 12 | `X4b_OUTER_P_CAP_INNER_PAWN` | 1 | **CLOSED (`B1`)** — Pawn-Pre-Push Injection (incl. all **`2,736`** checks!) | **YES** | **None** |
| 13 | `X5a_OUTER_DOUBLE` | 2 | **CLOSED (`B1`)** — Split `x2-x3-x4` (`0` legal EP) | No | Starved $u$ (closed in `P3`) |
| 14 | `X5b_OUTER_COMPRESS` | 2 | **CLOSED (`B1`)** — Compress `x2-x4` (incl. `Ra2+Na1`) | No | Starved $u$ (incl. `P3`'s `$v_{\text{starve-X5b}}$` via `B3-1`) |
| 15 | `X6a_PKC_PUSH_THEN_CAP` | 5 | **CLOSED (`B1`)** — Pawn-Knight Commutation (+ `g3`-overlap swap) | **YES** | **None** |
| 16 | `X6b_PKC_CAP_THEN_PUSH` | 5 | **CLOSED (`B1`)** — Pawn-Knight Commutation (`E3`) | **YES** | **None** |
| 17 | `X6c_PKC_HOME_FILE_RETURN` | 5 | **CLOSED (`B1`)** — `P1` `E4` rank-4 collapse | **YES** | **None** |
| 18 | `X6d_OUTER_CAP_GUARD_BREAK` | 3 | **CLOSED (`B1` / `B3-6`)** — Unsealed & non-starved-$v$ (`B1`, incl. last-knight kill `#Q16`); sealed `b3xc4`/`g3xf4` killing last knight (`CE-3c`, `CE-R2-2`) by **Pocket (`B3-6`)**! | No | Starved $u$ (closed in `P3`) |
| 19 | `X7a_KING_TO_F2_F7` | 3 | **CLOSED (`B1`)** — Combined King/Rook (`2,676/2,676`) | No | Starved $u$ (closed in `P3`) |
| 20 | `X7b_KING_GUARD_BREAK` | 3 | **CLOSED (`B1`)** — Rook 3-cycle / Combined King-Rook | No | Starved $u$ (closed in `P3`) |
| 21 | `X7c_F_PUSH_NO_CR` | 3 | **CLOSED (`B1`)** — Combined King/Rook (+ pre-`h2-h3` if sealing `g1`) | No | Starved $u$ (closed in `P3`) |
| 22 | `X8a_ROOK_LAST_CR_F_VAC` | 3 | **CLOSED (`B1`)** — Combined King/Rook (`2,676/2,676`) | No | Starved $u$ (closed in `P3`) |
| 23 | `X8b_ROOK_3_COLLINEAR` | 3 | **CLOSED (`B1`)** — Rook 3-cycle + Pre-Seal (`Ng1` by `f3+h3`) | No | Starved $u$ (closed in `P3`) |
| 24 | `X8c_UNSEAL_H_CORNER_F_MOVE` | 3 | **CLOSED (`B1` / `B3-6`)** — Quiet `f2-f3` (W `Nh1` & **B `nh1` `CE-4c`** via 13-ply Cycle) & non-starved-$v$ `f2xe3` (`B1`); `f2xe3` killing last knight (`CE-3a`, `CE-R2-1`) by **Pocket (`B3-6`)** (incl. Depth-2 `Ke1-f2` `#Q29` & Ply-1 `a7xNb6` `#Q30`)! | No | Starved $u$ (closed in `P3` Thm 3.2!) |
| 25 | `X9a_KNIGHT_CAP_BC` | 3 | **CLOSED (`B1`)** — `Qd1-c1-b1-d1` + **Pre-Seal Reordering on `G3-Seal(a1)` (`CE-4a`)** | *Partial* (`Qd1` dead) | Starved $u$ w/ `Qd1` alive (closed in `P3`) |
| 26 | `X9b_KNIGHT_CAP_BF_NO_KCR` | 3 | **CLOSED (`B1`)** — `Rh1-g1-f1-h1` + **Pre-Seal Reordering on `G3-Seal(h1)` (`CE-4b`)** | No | Starved $u$ (closed in `P3`) |
| 27 | `X10a_NONPAWN_CAP_KNIGHT_NOCHK` | 5 | **CLOSED (`B1`)** — Opp-color toggle + seal-last ordering | No | Starved $u$ (closed in `P3`) |
| 28 | `X10a_NONPAWN_CAP_KNIGHT_CHK` | 5 | **CLOSED (`B3-3`)** — Depth-1 (`Ke8-d8/f8` & live slider), **Depth-2 (ALL non-checking ply-2 incl. `CE-1` `w_1+a2a3/f2f3`!)**, Depth-3 (checking ply-2 `#Q26`), incl. starved-$u$ `CE-R2-3` (`#Q31`)! | **YES** (Steps 0–3 need `0` shuttles at $u$!) | **None** |
| 29 | `X10b_CAP_ROOK` | 5 | **CLOSED (`B1`)** — Rook toggle (`N x R`), `rh8-g8-f8-h8` (all **`2,484`** `Rh1xrh8+`), & **non-checking `Ra1xra8`/`Rh1xrh8` highway (`CE-5c`)**! | No | Starved $u$ (closed in `P3`) |
| 30 | `X10c_NONPAWN_CAP_OUTER_PAWN` | 5 | **CLOSED (`B1`)** — `x7-x6` / `f7-f5` / delete-push (all **`124,211`** checks!) / `Nxa7`+Dark-cap / `R`-highway | No | Starved $u$ (closed in `P3`) |

**Exact Handoff Contract (`P2` $\leftrightarrow$ `P3`):**  
- **ZERO `Non-Starved(u) -> Starved(v)` seam abyss!** Every legal first exit from **every** Non-Starved $u \in \mathcal{C}_{\text{ext}}$ across **all 30** `P1` buckets is 100% closed inside `P2` (`1 (B2) + 25 pure (B1) + 2 hybrid (B1/B3-6) + 2 pure (B3-1/B3-3) = 30`).
- **`11` full buckets** (`X0_CR0, X2a, X2b, X2c, X2d, X3b_EP, X4b, X6a, X6b, X6c, X10a_CHK`) close unconditionally even when Shuttle-Starved at $u$ (verified on `Q2`'s `CE-R2-3` `#Q31` where White's sole knight sits on rank 8 `Ng8 x nf6+`!), leaving **at most `19` buckets** where true Shuttle-Starved-$u$ exits exist — all `19` of which are independently verified closed in `P3` (`23,980 / 23,980` pairs, including exact convergence on `$v_{\text{starve-X8c}}$` = `CE-3a`!).

---

## 5. Honest Forced-vs-Open Accounting (Gate 4) & Clean-Room Reproduction

- **Proved Unconditionally (`[T]` + Clean-Room Verified in C++20 `clean_chess.hpp` [`-Wall -Wextra -Werror -UNDEBUG`, `0` warnings] & Dual-Engine Cross-Checked in `python-chess 2.0.0` [`assert __debug__`]):**
  - Proposition 1.1 (Generalized Bounded-Depth Zero-Mate Pocket Cutset Lemma `(B3-k)`) and Lemmas 2.1–2.3 (`3,728` outer-pawn configs, `2,676/2,676` Door-3 Combined King/Rook configs, all-6-piece-type Door-4 `h1`-attack audit catching `144` open-`h`-file `rh8` configs, `251/251` congested knight/clutter/Door-4 Case 4B `{g4,e5}` BFS certifications).
  - Exact closure of **all 29 non-`X0_CR0` buckets** of $\partial^+ \mathcal{C}_{\text{ext}}$ across **100% of all Non-Starved-$u$ states** (including every `Non-Starved(u) -> Starved(v)` exit and all `G3-Seal` states), with **`37 + 31 = 68` end-to-end C++20 dual-starter witness pairs** and **`43` independent `python-chess 2.0.0` dual-engine cross-checks** (closing **all Round-1 & Round-2** `Q2` counterexamples `CE-1`–`CE-5c` and `CE-R2-1`–`CE-R2-3`).
- **Proved Conditionally on `SA-19` (`[C/Audited]`):**
  - Priority-0 bucket `X0_CR0` (non-castling `cr -> 0` exits) via Criterion `(B2)` (`SA-19` Theorem 1 + 16-ply all-rook-stripper).
- **Explicit Residual Handed Off to `P3`:**
  - True **Shuttle-Starved-$u$** exits on the `19` non-unconditional buckets listed in Section 4 (independently closed in [p3_starved_door6.md](file:///Users/computer/checkmate-work/reports/universal_wb/p3_starved_door6.md)).

### Clean-Room Reproduction Commands (`0` Warnings under `-Wall -Wextra -Werror`, `100%` Pass)
```bash
cd /Users/computer/checkmate-work/tracks/universal_wb/p2_exit_splicing
for src in verify_cage_geometry verify_congestion_bfs verify_clutter_and_rook_shuttles verify_splicing_witnesses verify_q2_remediations; do
  clang++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror -I/Users/computer/checkmate-work/include ${src}.cpp -o ${src} && ./${src}
done
/Users/computer/checkmate-work/.venv/bin/python cross_check_python.py
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-research/check.py
```
