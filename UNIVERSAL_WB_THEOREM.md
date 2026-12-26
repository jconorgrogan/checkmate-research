# Universal Color Symmetry ($W = B$) in Chess — Complete Cage-Exit Cutset Synthesis

**Repository:** `jconorgrogan/checkmate-research`  
**Date:** December 25–26, 2026  
**Audit Standard:** Every single component of the Universal $W = B$ architecture (`P1–P6`, `SA-19`, `M8`) passed independent cold adversarial auditing (`Q1–Q5`, `SA-56`, `SA-22`, `R2`) with **`FINAL PASS`** across Gates 1–4.

---

## 1. Strict Gate-4 Epistemic Summary (What Is Exhaustively Machine-Verified vs. Structurally Proved vs. Open)

We enforce zero conflation between epistemic tiers, legal move graph vs. official FIDE automatic-draw rules, and pointwise mirror pairing ($\mathcal{E}_3$) vs. global cardinality equality ($W = B$):

| Tier | Claim / Result | Exact Scope | Epistemic Status | Prover & Cold Audit |
|---|---|---|---|---|
| **Tier 1 (Machine-Certified Unconditional Layers)** | Exact checkmate equality $W(n, p) = B(n, p)$ for **$n \in \{2,3,4,5\}$** (all $p$, Full FIDE), **$n \in \{30,31,32\}$** (all $p = 0..16$), **$n = 29$ ($p = 0..11$)**, **$n = 28$ ($p = 0..7$)**, and **$n = 27$ ($p = 0..3$)** | Legal Move Graph (`2..5p`: Full FIDE) | **`[T]` Exhaustively Machine-Certified** | `Baseline`, [`t64`/`t65`](reports/t65_qc_t64.md), [`t38`/`t66`](reports/t66_qc_t38_stage3.md), [`P5`/`Q5` FINAL PASS](reports/universal_wb/qc_p5_domino_stage4.md) |
| **Tier 1 (Machine-Certified No-Castling All-of-Chess)** | Universal no-castling pairing $W_0(n, p) = B_0(n, p)$ for **all $2 \le n \le 32$, $0 \le p \le 16$** (Global Castling-Necessity Theorem) + sharp `4p 0p` `O-O#` obstruction (`FIDE`) | Legal Move Graph (`O-O#`: Full FIDE) | **`[T]` Exhaustively Machine-Certified** | [`t19`/`t22` PASS](reports/t22_qc_t19.md) (`1.032B` targets) |
| **Tier 2 (Full Official FIDE No-Castling Tie)** | **$W_0^{\mathrm{FIDE}}(n, p) = B_0^{\mathrm{FIDE}}(n, p)$ for all $2 \le n \le 32, 0 \le p \le 16$** ($\le 105 \ll 149$ quiet plies) + complete **$k$-fold repetition vacuity** ($k \ge 2$) across all worlds | **Full Official FIDE Chess** (75-move + 5-fold + dead pos.) | **`[T[int]]` Pure-Math (5-Round Refereed)** + **`[T]` Lean 4 Vacuity** | [`M8`](reports/math_pincer/m08_fide_draws_parity.md) · [`R2` FINAL PASS](reports/math_pincer/r02_referee_m08_m02_m10.md) · [`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean) |
| **Tier 3 (All-of-Chess Castling-Allowed Cage-Exit Cutset Proof)** | **Universal $W(n, p) = B(n, p)$ for ALL $2 \le n \le 32, 0 \le p \le 16$** (zero checkmate vampires anywhere in chess: $\mathcal{M} \cap R(s_0) \subseteq \mathcal{P}$) via Lean 4 Cutset Spine (`P6`) + Extended Cage (`P1`) + Non-Starved Exit Splicing (`P2`) + Starved Door-6 Core & 7-Axis Formal Lifting (`P3`) + `SA-19` `cr = 0` Sink | Legal Move Graph (castling, promotion, EP enforced; automatic draws omitted) | **`[T]` Lean Spine + `[T]`/`[C]` Exhaustive Core + `[T[int]]` 7-Axis Formal Lifting** | [`P6`/`SA-56`](reports/universal_wb/qc_p6_lean4_wave4.md) · [`P1`/`Q1`](reports/universal_wb/qc_p1_extended_cage.md) · [`P2`/`Q2`](reports/universal_wb/qc_p2_exit_splicing.md) · [`P3`/`Q3`](reports/universal_wb/qc_p3_starved_door6.md) — **all `FINAL PASS`** |
| **Tier 4 (Boundary & Falsification Map)** | Complete **`960 / 960` Chess960 phase map** (`108` Class S, `394` Class V incl. `58` breaking $\neg\mathcal{E}_3$ at `cr = ∅`, `458` Class I containing standard chess `#518`) + **`1,040 / 1,040`** standard-chess red-team vampire defeats | Legal Move Graph (`960/960` & `#518`) | **`[T]`/`[C]` Dual-Engine Certified** | [`P4`](reports/universal_wb/p4_vampire_and_960.md) · [`Q4` FINAL PASS](reports/universal_wb/qc_p4_vampire_and_960.md) |
| **Honest `[O]` Residual Frontier** | (1) Full simultaneous multi-parameter Cartesian computer table inside `P3` (dense Regime-II + `2–3` congested knights + arbitrary `cr` + displaced `K/R` + dead sliders + `k=2,3` blockers simultaneously — closed structurally by `P3` Thm 4.1 `[T[int]]`, not by a raw lookup table).<br>(2) Full FIDE automatic-draw lifting for castling-allowed chess (`Worlds 2–3`, beyond `W_0^{FIDE}` & `t06`/`t35`/`t51`'s bounded lifts) — pinned by `M8` Thm 5 to quiet epochs in `[143, 150]`. | Cross-product computer table / Worlds 2–3 FIDE 75-move rule | **`[O]` Open** | Explicitly scoped in [`P3` §4.7 & §7](reports/universal_wb/p3_starved_door6.md) and [`M8` Thm 5](reports/math_pincer/m08_fide_draws_parity.md) |

---

## 2. Architecture of the Cage-Exit Cutset Proof

Let $G = (V_{\mathrm{leg}}, E)$ be the directed legal chess move graph (FIDE legal moves, castling rights, promotions, and effective en passant enforced), let $s_0$ be standard White-first `startpos`, let $\tau$ be the rank-reflection and color-swap involution ($\tau(s_0) = s_0^\dagger$, Black-first `startpos`), let $\mathcal{P} := R(s_0) \cap R(s_0^\dagger)$ be the forward-closed, $\tau$-invariant **Paired Sea**, and let $\mathcal{M} = \mathcal{M}_W \sqcup \mathcal{M}_B$ be the set of checkmates.

```text
Standard startpos s_0
   │
   ▼  (100% castling-free, EP-free, parity-locked Phi_ext, ZERO checkmates: P1 Thm C0–C1)
┌─────────────────────────────────────────────────────────────────────────┐
│  Extended Parity-Locked Cage  C_ext  (2,064 outer-pawn configs + G3-Seal)│
└──────────────────────────────────┬──────────────────────────────────────┘
                                   │  First exit e = (u, m, v) ∈ ∂⁺C_ext
                                   │  (30 mutually exclusive buckets X0..X10c: P1 Thm C2)
          ┌────────────────────────┼────────────────────────┐
          ▼                        ▼                        ▼
   (B1) Direct Collapse     (B2) cr = 0 Sink        (B3-k) Finite Depth ≤ 6
        v ∈ P               X0_CR0 (non-castling)    Zero-Mate Pocket Π(v)
   • 25 Non-Starved         • Prefix s_0 ~> u is    • Π(v) ∩ M = ∅, acyclic
     buckets (P2)             castling-free         • Every exit of Π(v) lands in P
   • Exhaustive Starved     • cr(v) = 0 forbids     • X3b_EP (B3-1), v_{starve-X5b} (B3-1),
     core + Lifting (P3)      future castling       • Dead-slider X3a/X3c (B3-2),
   • 11/30 buckets even     • Closed by SA-19 +     • X10a_CHK / P_kill_g1 (B3-3),
     when Starved at u        16-ply rook-stripper  • Sealed-corner X8c / X6d (B3-6)
          │                        │                        │
          └────────────────────────┴────────────────────────┘
                                   ▼
                 All reachable checkmates M ∩ R(s_0) ⊆ P
       ⟹  τ restricts to an exact bijection  W(n, p) = B(n, p)  ∀ (n, p)
```

---

## 3. Pillar-by-Pillar Verified Evidence

### 3.1 Lean 4 Wave-4 Formal Spine (`P6` / `SA-56` `FINAL PASS`)
- **Modules:** [`lean-checkmate/Checkmate/CageExitCutset.lean`](lean-checkmate/Checkmate/CageExitCutset.lean) (`1,777` lines, `36` audited declarations, `12` axiom-free) & [`lean-checkmate/Checkmate/FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean) (`1,274` lines, `30` audited declarations, `5` axiom-free, `21` `Classical.choice`-free).
- **Total Lean 4 Codebase (Waves 1–4):** **`15` `.lean` files, `13,655` lines, `292` audited declarations** in [`AxiomCheck.lean`](lean-checkmate/Checkmate/AxiomCheck.lean) (`46` completely axiom-free, `105` `Classical.choice`-free, `246` strictly subsets of `{propext, Classical.choice, Quot.sound}`), **`0` `sorry`, `0` warnings, `0` custom axioms, `0` `native_decide`, `0` Mathlib**.
- **Key Kernel-Checked Theorems:**
  - `SymGameGraph.cage_exit_cutset_implies_wb_eq` & `SymGameGraph.cage_exit_cutset_noCastle_sink` (enforcing Referee `R3`'s path-level `noCastlingUsed` + `¬ isCastle u v` lock, paired with separation counterexample `terminal_crZero_not_sufficient_without_noCastlingUsed`).
  - `SymGameGraph.cage_exit_cutset_imp_mateSystem` & `toy_cage_cutset_mateSystem_nonvacuity` (non-vacuous subtype bridge `MateSystem { v : V // G.isMate v }`).
  - `SymGameGraph.bipartite_parity_cage_sound` & `chess960_rknnbbqr_P1_unpaired` (kernel-verified 5-ply Chess960 `RKNNBBQR` checkmate vampire across all 4 identical-knight permutations).
  - `SplitMateSystem.vampire_conservation_and_mod2` & `vampire_conservation_indexed_by_castling_requirement` (smuggle-free charge neutrality) + `k4_sigma_parity_and_mod4`.
  - `EpochGraph.Walk.simple_path_compression`, `EpochGraph.fide_kfold_vacuity`, `chessRules_fide_kfold_vacuity`, & `SymEpochGraph.post_reset_150_tau_symmetry` (complete FIDE $k$-fold vacuity for all $k \ge 2$ and exact ply-150 $\tau$-symmetry).
- **Reports & Audit:** [`reports/universal_wb/p6_lean4_wave4.md`](reports/universal_wb/p6_lean4_wave4.md) · [`reports/universal_wb/qc_p6_lean4_wave4.md`](reports/universal_wb/qc_p6_lean4_wave4.md) (**FINAL PASS**) · [`reports/universal_wb/lean4_axioms_wave4.txt`](reports/universal_wb/lean4_axioms_wave4.txt).

### 3.2 Step 1 — Extended Parity-Locked Cage `C_ext` (`P1` / `Q1` `FINAL PASS`)
- **State Predicate (`C0`):** Purely state-level $\tau$-symmetric predicate covering **`2,064`** outer-pawn configurations (`1,936` Regime I + `128` Regime II cross-color pure-diagonal meetings) + exact **`G3-Seal`** corner traps on all four corners `{a1, h1, a8, h8}`. Audited across **`22,520,604`** legal edges (`2,645,996` stay edges with `0` parity/EP/castling violations; `89,724` sealed-corner states; `2,197,494` exit-continuation steps with **`0` re-entries**).
- **Zero Internal Checkmates (`C1`):** Audited across **`634,324`** maximal-slider 0-knight frames (`0` B/Q moves, `0` non-knight checks, `0` pins, `0` legal `O-O-O`) + **`320,032`** single-knight-check states (incl. `856` sealed-corner checks): **`0` checkmates inside $\mathcal{C}_{\text{ext}}$**.
- **Exact 30-Bucket Exit Contract (`C2`):** **`19,874,608`** exit edges partitioned with **`0` unclassified (`EX_UNKNOWN = 0`)**, exact `4` immediate-mate exit types (`Nxc7#, Nxg7#, Nxf7#, Rh1xh8#`; `0` unexpected mates across `394,776` knight-capture boards incl. all `82` sealing-knight departure mates), **`0` promotion exits**, and **all `4` zig-zag underpromotion gates (`X6c`) closed directly at rank 4** (`a2xb3xa4`, `f2xe3xf4`, `f2xg3xf4`, `h2xg3xh4`).
- **Source, Reports & Audit:** [`tracks/universal_wb/p1_extended_cage/`](tracks/universal_wb/p1_extended_cage/) · [`p1_extended_cage.md`](reports/universal_wb/p1_extended_cage.md) · [`qc_p1_extended_cage.md`](reports/universal_wb/qc_p1_extended_cage.md) (**FINAL PASS**).

### 3.3 Step 2 — Universal Non-Starved Exit Splicing (`P2` / `Q2` `FINAL PASS`, 3 Rounds)
- **Theorem P2:** Closes **all `30 / 30` mutually exclusive `P1` exit buckets** across 100% of Non-Starved $u \in \mathcal{C}_{\text{ext}}$ (including `Non-Starved(u) -> Starved(v)` seams!) under `(B1)/(B2)/(B3-k)` ($k \le 6$):
  - `1` `(B2)` bucket (`X0_CR0` via `SA-19`),
  - `25` pure `(B1)` Depth-0 buckets (including open-`h` `rh8` `O-O` via Retroactive Pre-`h7xg6` Reordering, `G3-Seal` `X9a`/`X9b` via Pre-Seal Reordering, Black `nh1` `X8c` via 13-ply Conjugated Unseal 7-Cycle, dead-slider `X3c`, and `X10b` non-check `R×R`),
  - `2` hybrid `(B1)/(B3-6)` sealed-corner last-shuttle-capture buckets (`X8c` `f2xe3` and `X6d` `b3xc4`/`g3xf4`, closing Depth-6 `Ng4-f2`/`Nd4-b3` plugs),
  - `2` pure `(B3-k)` buckets (`X3b_EP` at `(B3-1)` even with `Qd1+Bf1` dead + `KQkq`, and `X10a_CHK` at `(B3-3)` even with `qd8+bf8` dead or starved-$u$).
- **Unconditional Starved Closure:** **`11 / 30`** buckets close unconditionally even when Shuttle-Starved at $u$, handing strictly `19` residual buckets to `P3`.
- **Verification:** `5/5` C++20 verifiers compile cleanly with `-Wall -Wextra -Werror -UNDEBUG` (`0` warnings), **`68 / 68`** C++20 dual-starter pairs + **`43 / 43`** `python-chess 2.0.0` pairs + **`251 / 251`** congestion BFS configs PASS.
- **Source, Reports & Audit:** [`tracks/universal_wb/p2_exit_splicing/`](tracks/universal_wb/p2_exit_splicing/) · [`p2_exit_splicing.md`](reports/universal_wb/p2_exit_splicing.md) · [`qc_p2_exit_splicing.md`](reports/universal_wb/qc_p2_exit_splicing.md) (**FINAL PASS**).

### 3.4 Step 3 — Starved Door-6 & 7-Axis Formal Lifting (`P3` / `Q3` `FINAL PASS`, 3 Rounds)
- **Exhaustive Starvation Classification & Zero-Mutual-Trap Theorem:** Audited **`357,168`** exact `P1` `C_ext` configurations (`215,864` with $|B_N| \ge 1$, `85,108` with $|B_N| = 2$) $\times$ `64` squares for `k = 0, 1, 2, 3` blockers: exact `k=0` traps (`3` zero-move, `6` zero-reversible), exact `k=1,2,3` blocker squares (`14`/`30`/`35`), and **`0` mutual 2-Black-knight traps** (forcing every non-static trap to be piece-assisted by an opponent knight!).
- **Exhaustively Machine-Certified Core (`[T]`/`[C]`):**
  - **`26,434 / 26,434`** primary dual-starter pairs (**`26,770`** incl. `336` `v_{starve-X5b}` `(B3-1)` children, `0` failed): `1,488 / 1,488` knightless `KQkq` configs (`23,433` exits) + `132 / 132` newly reachable `BQ=0/BK=0` Regime-II states (`120` `K_2` + `12` `P_3` = **`2,392 / 2,392`** exits incl. **`16 / 16` `X8a`**) + `536` Modes S2–S5 & seam cases + `13` Part-1B pairs + all `10` Round-1 & `2` Round-2 `Q3` counterexamples + all `9` piece-assisted traps (`b8, b1, h7, a2, g1`, 32p `b8+g8`, `f1, f8, e1`).
  - **`240,640`-state Guard-G2-Clean Zero-Mate Sweep** across all 3 sealed-corner `(B3-6)` pockets (`CE-P3-3a`, `CE-P3-3b`, `v_{starve-X8c}`): **`0` pocket mates, `0` 1-ply exit mates**.
  - Independent `python-chess 2.0.0` (no `-O`) replay of all **`2,452 / 2,452`** `Q3` remediation witnesses (`0` errors, `max_hm = 16 < 150`).
- **Formal Lifting Theorem 4.1 (`[T[int]]`) & Honest `[O]` Boundary:** Lifts closure structurally across all 7 axes of $\mathcal{C}_{\text{ext}}$ with all 5 finite obstruction classes explicitly closed (`(B3-2)` dead-slider `X3a`/`X3c` + 2-knight Depth-1 `(B1)` mates, `(B3-3)` dead-slider `P_kill_g1`, `(B3-6)` sealed-corner pockets + Depth-4 `CE-R2-P3-1` + Depth-5 `bf8`-dead `CE-P3-5a`, `BQ=0/BK=0` Reg-II, piece-assisted traps), while honestly tagging full simultaneous Cartesian cross-product enumeration as `[O]`.
- **Source, Reports & Audit:** [`tracks/universal_wb/p3_starved_door6/`](tracks/universal_wb/p3_starved_door6/) · [`p3_starved_door6.md`](reports/universal_wb/p3_starved_door6.md) · [`qc_p3_starved_door6.md`](reports/universal_wb/qc_p3_starved_door6.md) (**FINAL PASS**).

### 3.5 Full-FIDE No-Castling Universal Tie (`M8` / `R2` `FINAL PASS`, 5 Rounds)
- **Theorems (`T[int]` + Lean 4 `FideEpochVacuity.lean`):**
  1. Zero-reset checkmate is impossible at any ply length; every checkmate game has a first truly unlocking reset.
  2. Post-reset 150-ply checkmate precedence is 100% $\tau$-symmetric (`startpos` `149`-vs-`150` parity never reaches mate).
  3. **Complete $k$-fold Repetition Vacuity ($k \ge 2$):** Fivefold (and even twofold) repetition never alters checkmate reachability or counts in any chess world (with or without castling).
  4. **Unconditional Full-FIDE No-Castling Tie:** $W_0^{\mathrm{FIDE}}(n, p) = B_0^{\mathrm{FIDE}}(n, p)$ holds for **all** `n = 2..32, p = 0..16` via Early Prefix+Epoch Replacement with uniform bound **$\le 105 \ll 149$ quiet plies** (all 5 rounds of hand-refereeing cleared, including Commuting-Diamond Subcase IIb for sealed-wing `Nxc1/f1/c8/f8` and Lemma 5.2 Subcase (c)(3)).
  5. **Five Necessary Conditions for a FIDE-Only Castling Vampire:** Any hypothetical Worlds 2–3 FIDE-only vampire must trap every unlocking epoch inside the tight `[143, 150]` congestion window.
- **Reports & Audit:** [`reports/math_pincer/m08_fide_draws_parity.md`](reports/math_pincer/m08_fide_draws_parity.md) · [`reports/math_pincer/r02_referee_m08_m02_m10.md`](reports/math_pincer/r02_referee_m08_m02_m10.md) (**FINAL PASS**).

### 3.6 Independent Unconditional Stage-4 Domino Layers (`P5` / `Q5` `FINAL PASS`)
- Eliminated **100.000% of all remaining `nb = 5` Capture-3 exits** (`25,802` raw / `19,227` unique post-$D$ targets + `5,840` pre-$D$ `PRED_3C_UU`/`PRED_3E_UL` frame-captures spanning **`54,870,758`** concrete 29-piece states + `3,282` retrograde-impossible states + `89,098` audited Depth-1 `C4` captures).
- **Five More Full Castling-Allowed Layers Closed (`0` surviving layouts):**
  - **`W(29, 11) = B(29, 11)`** (closed unconditionally at **Pure Depth 0**, zero 4th-capture pruning!),
  - **`W(28, 6) = B(28, 6)`** & **`W(28, 7) = B(28, 7)`** (`28p / 0..7p` all closed),
  - **`W(27, 2) = B(27, 2)`** & **`W(27, 3) = B(27, 3)`** (`27p / 0..3p` all closed).
- Verified via **`158,176 / 158,176`** independent dual-engine replays (`79,088` C++20 `clean_chess.hpp` + `79,088` `python-chess 2.0.0`, `max_hm = 54`, `0` draws), `26/26 SHA256SUMS` deterministic invariance, `9/9` `-DNDEBUG` rejections. *(Note: the `12.12 MB` `certs_postd_nb5.txt` certificate dump is omitted from git to keep every tracked file `< 5 MB`; compile and run `solve_postd_nb5.cpp` to regenerate it deterministically against `SHA256SUMS`.)*
- **Source, Reports & Audit:** [`tracks/universal_wb/p5_domino_stage4/`](tracks/universal_wb/p5_domino_stage4/) · [`p5_domino_stage4.md`](reports/universal_wb/p5_domino_stage4.md) · [`qc_p5_domino_stage4.md`](reports/universal_wb/qc_p5_domino_stage4.md) (**FINAL PASS**).

### 3.7 Complete `960 / 960` Chess960 Phase Boundary & Standard-Chess Red-Team Hunt (`P4` / `Q4` `FINAL PASS`)
- **Why Standard Chess `#518` Ties While Variants Break:** Exhaustive classification of all `960` Chess960 starting arrays under the 0-capture `{K, Q, k, q}` bipartite cage $\mathcal{B}_0(A)$:
  - **`108` Class S (`QNN/NQN/NNQ`):** Universal `W = B` trivially via 13-ply $S_0 \to S_0'$.
  - **`394` Class V (Bipartite Checkmate Vampires):** Every single array admits both W-win and B-win castling-intact checkmate vampires (`336` Pure-Castling-Only + `32` Mixed + `26` Hard-Board-Only). Critically, **`58 / 960` (`6.04%`)** arrays unconditionally break **even no-castling pointwise mirror pairing ($\neg\mathcal{E}_3$ at `cr = ∅`)** — shortest witness is **5 plies** in `#65 BNNBRKQR` *(strictly noting that global count inequality $W_0 \neq B_0$ is NOT claimed because all `58` arrays admit both W-win and B-win board-only vampires)*.
  - **`458` Class I (Non-Triple Immune):** Zero 0-capture bipartite checkmate vampires; **standard chess `#518 RNBQKBNR` sits strictly inside Class I**.
  - Verified across **`899 / 899`** dual-engine Chess960 witnesses (`python-chess` + `clean_chess960_verify.cpp`), `0` BFS leaks across all `58` Hard-Board arrays (`116` side checks, `allow_castling=T/F`), and `0` left-right mirror discrepancies.
- **Standard-Chess `#518` Red-Team Gauntlet:** **`1,040 / 1,040`** distinct adversarial `cr != 0` checkmates (`40` bespoke `F1–F7` torture mates + `1,000` automated choke-point mates across all `22 / 22` seeds and all `15 / 15` non-empty castling masks) defeated from $s_0^\dagger$ (`0` vampires), dual-engine verified in `clean_chess.hpp` and `python-chess 2.0.0`, plus Proposition 1.1 (`[T]`: `O-O#`/`O-O-O#` with `cr != 0` is impossible).
- **Source, Reports & Audit:** [`tracks/universal_wb/p4_vampire_and_960/`](tracks/universal_wb/p4_vampire_and_960/) · [`p4_vampire_and_960.md`](reports/universal_wb/p4_vampire_and_960.md) · [`qc_p4_vampire_and_960.md`](reports/universal_wb/qc_p4_vampire_and_960.md) (**FINAL PASS**).

---

## 4. Pure-Math Pincer & Cold Referee Corpus (`reports/math_pincer/`)

All 10 pure-mathematical research papers (`M1–M10`) and 4 ruthless hand-only mathematical referee audits (`R1–R4`) that motivated, stress-tested, and sharpened the Cage-Exit Cutset program are preserved verbatim:

| Paper / Referee | Topic | Role in Campaign |
|---|---|---|
| [`m01_bottom_up_pincer.md`](reports/math_pincer/m01_bottom_up_pincer.md) · [`r04`](reports/math_pincer/r04_referee_m01.md) | Sparse-board bottom-up pincer & parity cages | `R4` surfaced `P_kill` lead, leading `P1` to discover true `P_kill_g1` & `(B3-3)` |
| [`m02_game_homotopy_surgery.md`](reports/math_pincer/m02_game_homotopy_surgery.md) · [`r02`](reports/math_pincer/r02_referee_m08_m02_m10.md) | Game-homotopy, commutation 2-cells, 1-ply surgery | Unified parity equation $\Delta\beta = +1$, $C_7$ King lemma, corridor 5-cycles |
| [`m03_vampire_necessary_conditions.md`](reports/math_pincer/m03_vampire_necessary_conditions.md) · [`r01`](reports/math_pincer/r01_referee_m09_m04_m03.md) | Castling-vampire necessary conditions & jammed band | Pawnless right-loss channels `L1–L4` audited in `P1` & `P4` |
| [`m04_vampire_architect.md`](reports/math_pincer/m04_vampire_architect.md) · [`r01`](reports/math_pincer/r01_referee_m09_m04_m03.md) | Adversarial vampire mechanisms 1–3 & escape lemmas | Door-6 Candidate `V1`, step-vs-capture knight color swap, dark meetings |
| [`m05_axiomatic_consequences.md`](reports/math_pincer/m05_axiomatic_consequences.md) · [`r03`](reports/math_pincer/r03_referee_m06_m05_m07.md) | Conservation laws, mod-4 laws, independence audit | Formalized smuggle-free in `CageExitCutset.lean` (`P6` / `SA-56` FINAL PASS) |
| [`m06_top_down_algebraic.md`](reports/math_pincer/m06_top_down_algebraic.md) · [`r03`](reports/math_pincer/r03_referee_m06_m05_m07.md) | Top-down algebraic acceleration & Dark Alphabet | `R3` caught path-level `noCastlingUsed` lock (`cage_exit_cutset_noCastle_sink`) |
| [`m07_pawn_geometry_counting.md`](reports/math_pincer/m07_pawn_geometry_counting.md) · [`r03`](reports/math_pincer/r03_referee_m06_m05_m07.md) | Pawn-capture transport, $P_8$-rigidity & entropy scaling | Structural geometry of pawn-wall obstructions |
| [`m08_fide_draws_parity.md`](reports/math_pincer/m08_fide_draws_parity.md) · [`r02`](reports/math_pincer/r02_referee_m08_m02_m10.md) | FIDE 75-move & 5-fold parity analysis | **`FINAL PASS` (Round 5):** proves $W_0^{\mathrm{FIDE}}(n,p)=B_0^{\mathrm{FIDE}}(n,p)$ & $k$-fold vacuity |
| [`m09_miniature_chess_parity.md`](reports/math_pincer/m09_miniature_chess_parity.md) · [`r01`](reports/math_pincer/r01_referee_m09_m04_m03.md) | Miniature & Chess960 parity phase transitions | Discovered `#746 RKNNBBQR` 5-ply vampire; generalized to `960/960` in `P4` & Lean `P6` |
| [`m10_graph_parity_core.md`](reports/math_pincer/m10_graph_parity_core.md) · [`r02`](reports/math_pincer/r02_referee_m08_m02_m10.md) | Graph-theoretic parity-core & $K_4 = \langle\tau,\rho\rangle$ theory | Blueprint for `CageExitCutset.lean` (`P6`) and Extended Cage `C_ext` (`P1–P3`) |
