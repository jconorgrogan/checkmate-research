# Master Executive Technical Report & Cold-Audited Truth Ledger

**Date:** December 26, 2026 (Phase 3 / Phase 4 Zero-Overclaim Revision)  
**Repository:** `jconorgrogan/checkmate-research`  
**Audit Standard:** Every result below reflects the final cold adversarial Phase-3 (`A01–A10`) and Phase-4 (`P4-Lean`) verification pass under Gates 1–4 (no smuggled premises, exact prose-to-theorem lock, cold adversarial break-testing, and explicit forced-vs-posited accounting across all four chess state spaces).

> **Important Revision Notice (Superseding Dec 25, 2026 Release):** The earlier Dec 25 release erroneously claimed an unconditional universal all-of-chess `W = B` certificate (`E₃`) and cited the Wave-4 Lean snapshot (`15` files, `292` declarations). Subsequent vampire discovery (`V1`), cold refereeing (`P2-11` / `R5`), and ten adversarial Phase-3 audits (`A01–A10`) **refuted (`[X]`)** full-state pointwise checkmate symmetry `E₃`, the `Ψ = τ ∘ T_*` global balance conjecture, `P1–P3`'s global 7-axis lifting, `F4`/`M11`, and `P2-03`'s global exterior completeness proof. This document replaces all superseded headline claims with the verified final ledger.
>
> **Companion Documents:** **[README.md](README.md)** · **[UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)** · **[VAMPIRE_PARITY_REPORT.md](VAMPIRE_PARITY_REPORT.md)** · **[certificates/README.md](certificates/README.md)** · **[A10 Master Publication Blueprint](reports/phase3/a10_astra_master_publication_blueprint.md)**

---

## 0. Master Merged Global Checkmate Supply Bounds (`data/Updated-Supply-Bounds-Master.csv`)

These archived per-winner supply bounds (independent of `E₃`) remain verified to the exact integer by [`data/verify_master_csv.py`](data/verify_master_csv.py) (strictly without `-O`, cross-checking `Baseline-Supply-Bounds.csv`, `t08`, `t09`, `t15`, `t16`, `t17`, and `t37` — strictly excluding paused tracks `t25` and `t49`):

| Metric | Baseline (`Supply-Bounds.csv`) | **Cold-Audited Master Merged** | Exact Improvement |
|---|---:|---:|---|
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` | **`306,259,653,983,189,344,787,576,878,163,933`** | **`55.4377×`** (`+3.007353 × 10³²`) |
| **Global Lower Bound (both winners)** | `11,048,787,818,295,446,832,406,208,709,452` | **`612,519,307,966,378,689,575,153,756,327,866`** | **`55.4377×`** (`+6.014705 × 10³²`) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** | **`-46.0879%`** (`1.8549×` tighter) |
| **Global Upper Bound (both winners)** | `574,984,222,790,590,065,581,222,875,084,887,830,543,594,464` | **`309,986,049,110,484,772,178,125,578,676,390,470,124,456,486`** | **`-46.0879%`** (`1.8549×` tighter) |
| **Global Upper / Lower Gap Ratio** | `5.2040 × 10¹³` | **`5.0608 × 10¹¹`** | **`102.83×`** global gap collapse |

### Improved Individual Material Layers (Per Winner, Exact Integers)

| Men | Old `lower_each` | **New `lower_each`** | Old `upper_each` | **New `upper_each`** | Audit Sign-Off |
|---:|---:|---:|---:|---:|---|
| **6** | `16,817,042` | **`746,606,154`** (`44.40×`) | `108,488,089,388` | **`86,709,202,152`** (`-20.07%`) | `t44`, `t60`, `t67` |
| **8** | `3,532,150,148` | **`3,570,582,750`** (`+38.43M`) | `2,661,900,223,601,514` | **`1,858,413,392,929,282`** (`-30.18%`) | `t57`, `t67` |
| **7, 9..25** | *(unchanged)* | *(unchanged)* | `Supply-Bounds` | **Tightened `-25.48%` to `-66.70%`** (`Super-Pin ord1/ord3`) | `t67` PASS |
| **26** | `80,456,737` | **`1,996,976,793,445,546,329,578,573,947,538`** (`2.48e22×`) | `9.598074e42` | **`2,803,069,690,645,884,600,735,348,281,686,141,848,741,919`** (`-70.80%`) | `t52`, `t67` |
| **27** | `23,592,182` | **`25,665,721,492,124,440,113,066,566,508,610`** (`1.09e24×`) | `8.786283e43` | **`32,440,262,649,081,436,082,403,975,891,994,939,813,713,485`** (`-63.08%`) | `t52`, `t67` |
| **28** | `5.612211e28` | **`273,128,683,898,530,475,924,147,297,674,670`** (`4,866.69×`) | `1.823172e44` | **`112,504,720,918,735,719,885,029,146,876,936,620,925,561,423`** (`-38.29%`) | `t52`, `t67` |
| **32** | `146,167,087,344` | **`24,051,167,947,811,550,012`** (`1.645e8×`) | `1.357979e32` | **`14,320,119,883,886,474,086,356,072,489,380`** (`-89.45%`) | `t42` PASS |

---

## Part I — Cold-Audited Phase 3 & Phase 4 Pillars (`A01–A10`, `P4-Lean`)

### 1. Exact Buchanan Clan Solutions — `Kk` (`A01`) & `Qq` (`A02`) `[T[int]]`
* **`Kk` (`cr = 5`, [`a01_astra_kk_clan_exact.md`](reports/phase3/a01_astra_kk_clan_exact.md)):** Complete clockless legal-graph solution with **`open = 0`** and zero dependency on `P1`/`P2-03`: **`|U_{Kk}| = 3,123,456,446`** (`1,561,730,679` WTM + `1,561,725,767` BTM) → **`|R(s_0)|_{Kk} ≡ 0 (mod 2)` (EVEN)**, **`0` checkmates** (`3,120,095,216` core + `3,361,230` exterior leaks across 9 families through Depth 5; [`a01_kk_final_total.tsv`](data/phase3/a01_kk_final_total.tsv)).
* **`Qq` (`cr = 10`, [`a02_astra_qq_clan_exact.md`](reports/phase3/a02_astra_qq_clan_exact.md)):** Complete clockless legal-graph solution with **`open = 0`** and zero dependency on `P1`/`P2-03`: **`|U_{Qq}| = 698,438,642`** (`349,219,846` WTM + `349,218,796` BTM) → **`|R(s_0)|_{Qq} ≡ 0 (mod 2)` (EVEN)**; exact Raw-FEN **`|U^{FEN}_{Qq}| = 3,943,425,956`** (**EVEN**); **`0` checkmates** (`698,406,900` core + `31,742` exterior leaks across 24 strata through Depth 3; [`a02_qq_summary.json`](data/phase3/a02_qq_summary.json)).

### 2. No-Castling (`cr = 0`) & Board+Turn Odd Parity Audit (`A03`) `[C]` / `[O]`
* **Report:** [`a03_astra_hostile_audit_cr0_odd_parity.md`](reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md).
* **Confirmed:** Exact `W1` interior BFS (**`2,079,173,445`**, ODD) and raw-EP boundary sum (**`12,199,293,373`**, ODD, incl. `10,120,119,148` double pushes + `780` `A_+(R3)` records) replicated across 3 independent engines plus Lean 4's combinatorial core (`VampireInvolutionTower.lean`). All **119/119** adversarial triage cases (`94` pairer misses + `25` phantoms) independently dual-paired in `python-chess 2.1.0` with **`0` new vampires**.
* **Refuted (`[X]`) / Open (`[O]`):** `P2-03`'s submitted global completeness proof fails (`Program 1` sampled `<0.0005%` of `56,122,368,930` directed boundary edges, castling-corridor attacks, `V6 §4.4` same-turn reflection counterexample). Global exterior completeness remains **`[O]`**.

### 3. Full-State `V_leg` Checkmates — `E₃` Refuted & `Ψ` Shattered (`A04`) `[X]` / `[T/C]` / `[O]`
* **Report:** [`a04_astra_psi_and_vleg_checkmate_audit.md`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md).
* **Confirmed:** Pointwise full-state symmetry `E₃` is **`[X]`** (even under automatic draws); all **`21,626 / 21,626`** `P2-01` exports certified (`0` ghosts); **20-ply world-minimum tie** in tested E/F envelopes (`M_B_VAMP_31`, `M_KQKQ_30_B`, and new 20-ply locked `Ra2` `Ψ`-orphan).
* **`Ψ` Refuted (`[X]`) with Exact Odd `W ≠ B`:** Complete `E31` (`Ra2 ∪ Rb1`, `M=0..12`, `0` unknowns) = **`15,170 W` vs `15,167 B` (`30,337` ODD, `Δ = +3`)** (recovering `4,816` omitted `Rb1` double checks and `10,047` `Ra2` mates); complete locked `(30,15)` `g2×f3` GX = **`3,017 W` vs `2,914 B` (`5,931` ODD, `Δ = +103`)**. Unrestricted `W_{V_leg}(31,16) ≠ B_{V_leg}(31,16)` remains **`[O]`**.

### 4. Board-Only Standard Chess `W(n,p) = B(n,p)` (`A05`) `[C]` / `[O]`
* **Report:** [`a05_astra_board_only_wb_audit.md`](reports/phase3/a05_astra_board_only_wb_audit.md).
* **Confirmed:** **`0` board-only checkmate vampires found anywhere**; **`36,268 / 36,268` (`100%`)** of `A04`'s full-state checkmate vampires dual-pair at `Kk` & `cr = 0`; **`1,355,830`** Tier-1 literal pair records (`0` unresolved in primary cut) covering `1,198,792` min-0 `X1_CASTLE_OO`, `841,480` Regime I `(0,0)` + `H4/H5`, `272,400` Regime II exits/replies, and `156,000` castles + `320` mates in 3-ply `Dual-Seal MechE`.
* **Honest Scope:** Submitted universal proof `[X]`; global board-only equality `[O]` pending 4 explicit micro-gaps (Case A castling-free coverage, remaining Tier-1 non-castle/checked first exits, post-cut worklist with owed bits, and diagnostic residuals). Under Official FIDE (`V_full`), raw `S_8^b` prefix stripping is `[X]` and `F4`/`M11` is `[X]` (`P2-11` `B01–B14`).

### 5. 16-Clan Atlas, `V5` Knight Underpromotion, `V7` Closure & `H4/H5` (`A07`) `[T/C]` / `[O]`
* **Report:** [`a07_astra_v7_goe_h4h5_kqkq_audit.md`](reports/phase3/a07_astra_v7_goe_h4h5_kqkq_audit.md) · [`a07_16clan_master_exact.tsv`](data/phase3/a07_16clan_master_exact.tsv).
* **Confirmed:** `10,656` knight-underpromotion games (`h1=N`/`a1=N`) cut `V5` `19,648 → 13,264` (`-6,384`, matching `A02` on `Qq`); full 4-way closure of `2,082,410` pocket candidates (`0` limited / `0` skipped) corrects historical `V7` `1,820,004 → 1,721,233` (`ODD`, `-41,739` GoEs, `-57,032` paired); exact `H4/H5` adds `+23,858,416` core (`0` impact on `cr = 0`) + `+240,142` extended pockets. **Known-core grand total flips from ODD to EVEN (`22,766,285,188` Core / `22,766,525,330` Expanded)**; global all-clan parity stays **`[O]`**.

### 6. Chess960 Global `W ≠ B` & Complete `960/960` Map (`A08`) `[T]` / `[C]` / `[O]`
* **Report:** [`a08_astra_chess960_audit_and_expansion.md`](reports/phase3/a08_astra_chess960_audit_and_expansion.md) · [`a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv).
* **Confirmed:** `[T]` Global `(32,16)` `W ≠ B` on `#65 BNNBRKQR` & `#891 RQKRBNNB` (**`W = 45,402` vs `B = 45,418`, `Δ = −16`**, `49,845,260/49,845,260` exits closed, `0` unpaired); `[T]` `10/10` odd-total `(32,16,KQkq)` arrays (`263,625,535` exits, `104/104` dual residuals replayed); `[T]` `476/960` `Class S₀` global no-castling even parity (incl. `108/960` Lean 4 Class-S); `484/960` `[T]`/`[C]` inside conservative cage `D(A)` (`884` even / `76` odd mixed-scope; global maximality beyond `476` is `[O]`); naive `J`-fixed-point rule refuted (`[X]`) on `16` arrays (`[T]` `R ≡ F + M mod 2`).

### 7. Beyond-Syzygy 8×8 FIDE Fortresses (`P2-15` + `A09`) `[C]` / `[T(Lean)]`
* **Report & Artifacts:** [`a09_astra_fortress_third_party_audit.md`](reports/phase3/a09_astra_fortress_third_party_audit.md) · [`certificates/README.md`](certificates/README.md).
* **Confirmed:** `4/4` `P2-15` certificates (5p, 8p, 9p: `124,305` states, `748,360` transitions, `2,094,894` records) + **2 new beyond-8p-Syzygy certificates** (**10-piece `10p_chain`**: `50.8 KiB`, `11,892` states, `1.26×10¹¹×` ratio; **9-piece OCB `9p_ocb`, White `+1`**: `28.4 KiB`, `6,222` states, **`0` atomic exits — pure perpetual closed loop**) 100% third-party dual-engine verified (`0` leaks, exact SHA-256 match). All `A09` §7 Lean Part 8 repairs implemented and kernel-verified in `P4-Lean`.

### 8. Unified Pure-Core Lean 4.37.1 Formalization (`A06` + `P4-Lean`) `[T(Lean)]`
* **Reports:** [`a06_astra_lean4_full_audit.md`](reports/phase3/a06_astra_lean4_full_audit.md) · [`p4_lean_final_verification.md`](reports/phase4/p4_lean_final_verification.md).
* **Metrics:** **`23` `.lean` files (`21` library modules + `Checkmate.lean` + `Checkmate/AxiomCheck.lean`), `41,531` total lines (`40,225` library lines), `1,584` source theorems (`1,197` public) / `2,133` kernel theorems (`1,184` zero-axiom)**. Cold build `EXIT=0` (`47` jobs, `52s`, `0` errors, `0` warnings, `0` forbidden tokens), **`1,232 / 1,232`** `#print axioms` checks (`0` non-standard axioms, `0` `Classical.choice` across all 7 choice-free modules AND `InvariantDefense.lean` Part 8).

---

## Part II — Archived Wave 1–4 Foundations & Superseding Disposition Ledger

Historical Wave 1–4 pillars remain preserved in `reports/` with explicit superseding dispositions from [`A10`](reports/phase3/a10_astra_master_publication_blueprint.md):

| Historical Pillar / Track | Preserved Valid Scope | Superseding Phase-3 Disposition |
|---|---|---|
| `t08` / `t52` (Global LB `55.44×`) & `t09` / `t67` (Global UB `-46.09%`) | **VALID (`[C]`/`[T]`)** — per-winner supply bounds in `Updated-Supply-Bounds-Master.csv` | Unchanged (independent of `E₃`). |
| `t17` / `t42` (32p LB `164.5M×` & UB `-89.45%`) | **VALID (`[C]`/`[T]`)** — `1.56 × 10⁹×` 32p gap collapse | Unchanged. |
| `t15` / `t57` (`2K+6P` = `81,340,116`) & `t16,t37` / `t44,t60` (6p `330` invs = `746,606,154`) | **VALID (`[C]`)** — exact per-winner censuses | Unchanged (`t49` stays strictly excluded). |
| `t10,t33` / `t26,t54` (Retrograde depth `16,349 ≤ D ≤ 17,248`) | **VALID (`[C]`/`[T]`)** — exact through 5 men | Unchanged. |
| `t12,t34` / `t59` (Capture-4 defense `≥ 29` men) | **VALID (`[C]`)** — `11.89M` L1 + `34,625` L2 states | Unchanged; extended by 8p/9p/10p fortresses (`P2-15` + `A09`). |
| `t20` (Clean-room `clean_chess.hpp`) | **VALID (`[C]`)** — `627.9M` perft, `16/16` SHA-256 | Unchanged. |
| `t01–t04, t07, t29–t32, t48, t64`, `t38`, `P5` (30p & Stage-4 layout reductions) | **SCOPED (`[C]`/`[T[int]]`)** — finite layout reductions & dual-replayed witnesses (`P5` `158,176` replays) | Do **not** infer full-state `E₃` or unrestricted FIDE clocks (`A10`). |
| `t19` / `t22` (`SA-19` no-castling descent) & `M8` / `R2` (FIDE no-castling) | **SCOPED (`[T[int]]`)** — conditional on imported reductions; `M8` clock ceiling needs re-budgeting (`105 → 117` proposed under `B13`) | `A05` §2.3 & `A10` note clock re-budgeting and final-zero-mask distinction. |
| `P1–P3` / `Q1–Q3` (Extended Cage `2,064`, Splicing, 7-Axis Lifting) | **HISTORICAL WITNESSES ONLY (`[X]` as global proof)** | Refuted by `V1` (`E₃`), `F2` (`H4/H5`), `F3` (`+3.19M` check-exposed Part B boards), `V13`, and `A05`. |
| `P4` / `Q4` (`#518` `1,040` attacks & `960/960` opening classes) | **SCOPED FINITE DATA (`108/394/458`, `899` replays)** | Extended and superseded by `A08` (`#65` global `Δ = −16`, `960/960` parity map). |
| `P6` / `Q6` (Lean 4 Wave 4: `15` files, `292` checks) | **SUPERSEDED BY UNIFIED `P4-Lean`** | Expanded to **`23` files, `41,531` lines, `1,584` source / `2,133` kernel theorems, `1,232/1,232` checks** (`A06`, `P4-Lean`). |
| `F4` / `M11` (Claimed universal FIDE castling proof) | **REFUTED (`[X]`)** | Rejected by cold referee `P2-11` / `R5` (`B01–B14`); `FideCutset.lean` patched as conditional reduction (`P4-Lean`). |

---

## Part III — Paused In-Progress Checkpoints (Strictly Segregated from Signed-Off Totals)

1. **`t25_fide32_diam` (`SA-25`, 32-Piece Quiet-Diameter Closer):** [`tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md`](tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md). Scoped subset (`f6` W0 `2,039,620/2,039,620`, B0 `2,039,062`) audited in `P2-14` with noted caveats; global 32-man clock closure remains paused and outside signed totals.
2. **`t49_six_piece_rq` (`SA-49`, 6-Piece Pawnless `K+{R,Q}` Census):** [`tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md`](tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md), [`six_piece_rq_exact_157_checkpoint.csv`](tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv), [`pawnless_fail5_fens_checkpoint.tsv`](tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv). Paused at `157/164` inventories (`31,568,230,384`/winner); strictly excluded from `data/Updated-Supply-Bounds-Master.csv`.
