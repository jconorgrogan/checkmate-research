# Counting checkmates in chess

> [!IMPORTANT]
> **Status Update (Dec 26, 2026)**
> - **Why this README updated overnight:** Our Dec 25 proof claimed universal checkmate symmetry (`W = B`), assuming castling rights could not lock checkmates into unmatched "vampires." Overnight hostile cross-model auditing (`gpt-6.3-astra`) **refuted the castling-flags version (`V_leg`)** with **36,268+ certified checkmate vampires** (starting at 20 plies, including all four castling rights intact) and exact odd White-vs-Black imbalances inside closed templates (`+3` across 30,337 mates; `+103` across 5,931 mates).
> - **Board-only `White = Black` (`V_{board+stm}`, ignoring castling flags) remains unrefuted:** Every single one of those **36,268** full-state exceptions pairs cleanly once castling flags are dropped (zero board-only counterexamples found anywhere), leaving **4 concrete outer-boundary gaps**. We are currently sweeping live and exhaustively through every single remaining boundary case (all 16,875 no-castling frames and all remaining single-side castling clans and castling exits) and expect a verified update by the end of the hour (~9:00 AM EST).
> - **Already proved & independently verified below:** Exact even parity for 2 of the 16 castling clans (`Kk` and `Qq`, zero unresolved states), a proved global 16-mate Black surplus in Chess960 `#65`/`#891`, 8/9/10-piece beyond-tablebase fortress draw certificates, and 21 unified Lean 4 modules (`0` errors/warnings/`sorry`).

**Can every reachable mate be reflected into a reachable mate for the other color?** With castling rights retained, **no**. Our cold-audited search for counterexamples overturned our earlier answer: a mating diagram can be reachable from White-first with one set of castling rights while its reflection is unreachable without giving up a right. On finite full-state checkmate families we even observe exact odd Winner-vs-Loser imbalances (`15,170 W` vs `15,167 B` on `E31`, `3,017 W` vs `2,914 B` on locked `GX`), while unrestricted global full-state equality and global board-only equality remain explicitly open.

Count each endpoint once, however many games lead to it. Reflect ranks, exchange colors and switch the turn. This operation, τ, also exchanges castling rights and reflects the en passant square. It takes a White-first game to a Black-first game. The difficulty is getting back to a **White-first** game.

[Symmetry and draw rules](UNIVERSAL_WB_THEOREM.md) · [Vampires, counts and parity](VAMPIRE_PARITY_REPORT.md) · [Master executive ledger](MASTER_EXECUTIVE_REPORT.md) · [Fortress certificates](certificates/README.md) · [Bound tables](data/Updated-Supply-Bounds-Master.csv)

## Four distinct chess state spaces

Every theorem, census, and refutation in this repository is strictly scoped to one of four state spaces (never conflated):

1. **`V_leg` (Full-State Legal Graph):** piece placement, side to move, castling rights, and **legally effective** en passant (target present only when a legal en passant capture exists); orthodox moves without automatic draws.
2. **`V_FEN` (Raw-FEN Legal Graph):** placement, turn, castling rights, and **raw** en passant target after every double pawn push (even without an adjacent capturer); no move counters.
3. **`V_{board+stm}` & `V_{0,leg}` (Board+Turn Projection & No-Castling Chess):** endpoints projected to placement and turn (forgetting rights and en passant after the game), and legal chess played with castling disabled from move 1 (`cr = 0`).
4. **`V_full` (Official FIDE Chess):** full legal play with the 75-move quiet clock (checkmate precedence on ply 150), 5-fold repetition, and dead positions.

Here `n` counts all men, including kings, and `p` counts pawns of both colors. `W` and `B` count distinct checkmates delivered by White and Black in a given layer. A **vampire** is a reachable state whose τ-mirror cannot be reached from the same starter. A **cage** is a set of positions where piece geometry restricts which side could have started.

**Epistemic status tags:** `[T]` deductive proof under stated hypotheses · `[T(Lean)]` Lean 4 kernel-verified within the encoded model · `[T[int]]` internal computational/structural proof with explicit dependencies · `[C]` finite computation · `[O]` honestly open · `[X]` proved false / refuted.

## Executive scoreboard

| Question | Cold-audited status | Authoritative Phase 3 / Phase 4 evidence |
|---|---|---|
| Does τ pair every standard full-state mate (`V_leg` / `V_FEN`)? | **`[X]` Refuted.** Pointwise full-state symmetry (`E₃`) fails already at `(30,16)`, even under automatic draws. | [`M_VAMP_30`](VAMPIRE_PARITY_REPORT.md#one-mate-two-questions) (29-ply `Kkq`), `M_B_VAMP_30` (28-ply `KQk`), and [`A04`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) certifying `21,626/21,626` `P2-01` exports (`0` ghosts) plus `14,863` omitted mates. |
| Does the outer-pawn switch `Ψ = τ ∘ T_*` restore full-state `W = B`? | **`[X]` Refuted on closed families; `[O]` globally.** No winner-reversing bijection exists on complete `E31` or locked `GX`. | [`A04`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md): complete `E31` (`Ra2 ∪ Rb1`, `M=0..12`, `0` unknowns) = **`15,170 W` vs `15,167 B` (`30,337` ODD, `Δ = +3`)**; complete locked `GX` (`30,15`) = **`3,017 W` vs `2,914 B` (`5,931` ODD, `Δ = +103`)**. Unrestricted `W_{V_leg}(31,16) ≠ B_{V_leg}(31,16)` stays `[O]`. |
| After projecting to board + turn (`V_{board+stm}`), is `W(n,p) = B(n,p)`? | **`[O]` Globally unrefuted (`0` board-only checkmate vampires found); `[X]` for submitted universal proof.** | [`A05`](reports/phase3/a05_astra_board_only_wb_audit.md): **`36,268/36,268` (`100%`)** of `A04`'s full-state checkmate vampires pair at `Kk` & `cr=0`; `1,355,830` Tier-1 pair records (`0` unresolved in primary cut). Four surgical micro-gaps remain before global `[T]` closure. |
| What are the exact parities of Buchanan's symmetric Tier-1 castling clans `Kk` and `Qq`? | **`[T[int]]` BOTH SOLVED EXACTLY (`open = 0`, zero `P1`/`P2-03` dependency). Both are EVEN with `0` checkmates.** | [`A01`](reports/phase3/a01_astra_kk_clan_exact.md) (`Kk`, `cr=5`): **`3,123,456,446`** (`EVEN`, `0` mates). [`A02`](reports/phase3/a02_astra_qq_clan_exact.md) (`Qq`, `cr=10`): **`698,438,642`** effective-EP / **`3,943,425,956`** raw-FEN (`EVEN`, `0` mates). |
| Are no-castling (`V_{0,leg}`, `V_{0,FEN}`) and `V_{board+stm}` position counts odd? | **`[C]` Exact interior + boundary; `[O]` global exterior completeness (`[X]` for `P2-03` completeness proof).** | [`A03`](reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md): **`2,079,173,445` (ODD)** (`V_{0,leg}` / `V_{board+stm}`) and **`12,199,293,373` (ODD)** (`V_{0,FEN}`) replicated across 3 engines + Lean 4 (`VampireInvolutionTower.lean`), `0` new vampires across `119/119` adversarial triage cases; global exterior remains `[O]`. |
| What is the parity of all standard `V_leg` positions across all 16 castling clans? | **`[O]` Globally open.** Known-core grand total flips from ODD to **EVEN** after Phase-3 fixes. | [`A07`](reports/phase3/a07_astra_v7_goe_h4h5_kqkq_audit.md): **`22,766,285,188`** Core / **`22,766,525,330`** Expanded (**EVEN**) after `V5` underpromotion (`-6,384`), `V7` 4-way closure (`1,820,004 → 1,721,233`), and `H4/H5` (`+23,858,416` core, `+240,142` pockets). |
| What changes under Official FIDE automatic draws (`V_full`)? | **`[T(Lean)]` Repetition vacuity (`k ≥ 2`); `[T[int]]` no-castling draw argument needs re-budgeting (`117` proposed); `[X]` for `F4`/`M11` & raw `S_8^b` stripping; `[O]` castling-allowed `V_full`.** | [`Chess/Rules.lean`](lean-checkmate/Checkmate/Chess/Rules.lean#L3272), [`FideValueVacuity.lean`](lean-checkmate/Checkmate/FideValueVacuity.lean#L1819), [`A05`](reports/phase3/a05_astra_board_only_wb_audit.md) §3, and [`A10`](reports/phase3/a10_astra_master_publication_blueprint.md) (`P2-11` `B01–B14`). |
| Does `W = B` hold in every Chess960 starting array? | **`[X]` Refuted globally at `(32,16)`.** Complete `960/960` mixed-scope parity map (`884` even / `76` odd). | [`A08`](reports/phase3/a08_astra_chess960_audit_and_expansion.md): `[T]` `#65 BNNBRKQR` & `#891 RQKRBNNB` have **`W = 45,402` vs `B = 45,418` (`Δ = −16`)** across all `49,845,260/49,845,260` exits; `[T]` `10/10` odd `(32,16,KQkq)` arrays; `[T]` `476/960` `Class S₀` global even (`108` Lean 4); `484/960` `[T]`/`[C]` inside conservative cage `D(A)`. |
| Can machine-synthesized certificates prove 8×8 fortresses beyond 7- and 8-piece Syzygy? | **`[C]` 6/6 dual-engine verified (`0` leaks, exact SHA-256); `[T(Lean)]` abstract soundness + 7-state control.** | [`A09`](reports/phase3/a09_astra_fortress_third_party_audit.md) & [`certificates/`](certificates/README.md): `4/4` `P2-15` certs (5p, 8p, 9p) + **2 new beyond-8p-Syzygy certs**: **10-piece chain** (`50.8 KiB`, `11,892` states, `1.26×10¹¹×` ratio) and **9-piece OCB White `+1`** (`28.4 KiB`, `6,222` states, **`0` atomic exits**). |

---

## Highlights of Phase 3 & Phase 4 cold-audited findings

### 1. Full-state checkmate vampires, `Ψ` refutation, and 20-ply world-minimum tie (`A04`)
* **Catalog verification (`[T/C]`):** All **21,626 / 21,626** exported records in `P2-01` (`15,474` at `31,16` + `5,772` at `30,16` + `380` at `30,15`) passed individual forward replay and clock-unpruned opposite-start exclusion (`0` ghosts, `0` paired, `0` limits, `0` unresolved). However, `P2-01` missed **4,816** double-check `Rb1` vampires (including `404` at `M = 6`, refuting the claimed `M ≤ 5` cutoff) and **10,047** `Ra2` vampires.
* **Refutation of `Ψ = τ ∘ T_*` (`[X]`):** Combining `Ra2` locks with free-switch geometric routing (`G5`, `G6a`, `G6f`, where pulling the f-pawn back from `f3` to `f2` opens `f3` as a knight staging square and creates a second starter history) yields exact odd imbalances on closed finite templates (`M = 0..12`, `0` unknowns):
  * **Complete `E31` (`Ra2 ∪ Rb1`):** **`15,170 W` vs `15,167 B`** (**`30,337` ODD**, exact `Δ = +3`, `502,840` candidates, `798,157` replays). No winner-reversing bijection exists on `E31`.
  * **Complete Locked `(30,15)` `g2×f3` GX (mobile light bishop):** **`3,017 W` vs `2,914 B`** (**`5,931` ODD**, exact `Δ = +103`, `412,751` candidates).
* **Shortest documented games (`[T/C]`):** Three distinct endpoints tie at **20 plies** for Black (`M_B_VAMP_31` with `KQk`, `M_KQKQ_30_B` / `M_KQkq_30` with `KQkq`, and a new 20-ply locked `Ra2` `Ψ`-orphan), with White counterparts at 21 plies and zero vampires by ply 19 across those tested E and relaxed F envelopes. Global unrestricted `W_{V_leg}(31,16) ≠ B_{V_leg}(31,16)` and global shortest game remain `[O]`. See [VAMPIRE_PARITY_REPORT.md](VAMPIRE_PARITY_REPORT.md#the-mate-catalog) and [`a04_astra_psi_and_vleg_checkmate_audit.md`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md).

### 2. Buchanan's symmetric Tier-1 castling clans solved exactly (`A01`, `A02`)
Both self-reflecting Tier-1 castling clans are now closed over the entire clockless legal graph with **`open = 0`** and **zero dependency** on `P1`, `P2-03`, or sampled completeness:
* **`Kk` (`cr = 5`, [`A01`](reports/phase3/a01_astra_kk_clan_exact.md), `[T[int]]`):** Exact `|U_{Kk}| = 3,123,456,446` (`1,561,730,679` WTM + `1,561,725,767` BTM) → **`|R(s_0)|_{Kk} ≡ 0 (mod 2)` (EVEN)**, **`0` checkmates**. Combines `3,120,095,216` core (`3,115,422,576` V4 + `4,672,640` H4/H5) + `3,361,230` exterior leaks across 9 families up to Depth 5 ([`final_total.tsv`](data/phase3/a01_kk_final_total.tsv)).
* **`Qq` (`cr = 10`, [`A02`](reports/phase3/a02_astra_qq_clan_exact.md), `[T[int]]`):** Exact Effective-EP `|U_{Qq}| = 698,438,642` (`349,219,846` WTM + `349,218,796` BTM) → **`|R(s_0)|_{Qq} ≡ 0 (mod 2)` (EVEN)**; Exact Raw-FEN `|U^{FEN}_{Qq}| = 3,943,425,956` (`1,971,711,219` WTM + `1,971,714,737` BTM, **EVEN**); **`0` checkmates**. Combines `698,406,900` core (`697,296,940` V4 + `1,107,720` H4/H5 + `2,240` Regime II) + `31,742` exterior leaks across 24 strata up to Depth 3 ([`summary.json`](data/phase3/a02_qq_summary.json)).

### 3. No-castling odd parity audit (`A03`) & 16-clan atlas correction (`A07`)
* **Rights-free cage & hostile audit (`A03`):** The interior BFS and boundary census replicate exactly across three independent engines plus Lean 4's combinatorial core ([`VampireInvolutionTower.lean`](lean-checkmate/Checkmate/VampireInvolutionTower.lean#L8120)): **`2,079,173,445` (ODD)** (`V_{0,leg}` / `V_{board+stm}`) and **`12,199,293,373` (ODD)** (`V_{0,FEN}`, adding `10,120,119,148` raw double pushes + `780` `A_+(R3)` records). All **119/119** adversarial triage cases (`94` pairer misses + `25` phantom records) were resolved in `python-chess 2.1.0` with **`0` new vampires**. However, [`A03`](reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md) **refuted (`[X]`)** `P2-03`'s submitted global exterior completeness proof (`Program 1` sampled `<0.0005%` of `56,122,368,930` directed boundary edges, castling-corridor counterexamples, `V6 §4.4` same-turn reflection counterexample), so global exterior completeness remains **`[O]`**.
* **16-clan atlas fixes (`A07`):** Discovered **10,656 knight-underpromotion games (`h1=N`/`a1=N`)** removing `6,384` false vampires from `V5` (`19,648 → 13,264`, matching `A02` digit-for-digit on `Qq`), completed full 4-way closure of `V7` across **2,082,410** distinct pocket candidates (`0` limited / `0` skipped; historical `1,820,004 → 1,721,233` ODD after removing `41,739` GoEs and `57,032` paired non-vampires), and added exact `H4/H5` (`C_ext^+ \ C_ext`: `+23,858,416` core with `0` impact on `cr = 0`, plus `+240,142` extended `H4/H5` pockets). The **known-core grand total flips from ODD (`22,742,531,927`) to EVEN**: **`22,766,285,188`** Core / **`22,766,525,330`** Expanded ([`master_exact.tsv`](data/phase3/a07_16clan_master_exact.tsv)). Global `V_leg` parity across all 16 clans stays **`[O]`**.

### 4. Board-only standard chess (`A05`)
* **Zero board-only checkmate vampires found (`[C]`):** **`36,268 / 36,268` (`100%`)** of `A04`'s full-state checkmate vampires pair at `Kk` and `cr = 0`. Exhaustive finite Tier-1 pairing registered **1,355,830** literal pair records (`0` unresolved in the primary cut) across all `1,198,792` min-0 `X1_CASTLE_OO` short-castle landings, `841,480` Regime I `(0,0)` + `H4/H5` exits, `272,400` Regime II exits/replies, and `156,000` castles + `320` mates in the 3-ply `Dual-Seal MechE` tree.
* **Honest scope (`[O]` globally):** [`A05`](reports/phase3/a05_astra_board_only_wb_audit.md) rejects the earlier claimed universal proof (`[X]`) and isolates four surgical micro-gaps required for global `[T]` closure (see [UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md#1-counting-mating-diagrams)), while `A01`'s zero-mate theorem on `Kk` already discharges A05's 32 exact-`Kk` Ra2/Ra7 targets by implication.

### 5. Chess960 global `W ≠ B` & complete `960/960` map (`A08`)
* **`[T]` Global `(32,16)` `W ≠ B`:** Starting arrays `#65` (`BNNBRKQR`) and `#891` (`RQKRBNNB`) satisfy **`W = 45,402` vs `B = 45,418` (`Δ = −16`)** across the entire `(32,16)` layer (board-only, no-castling-start, and full legal rights), closing all **`49,845,260 / 49,845,260`** canonical exits (`0` unpaired).
* **`[T]` Odd-total `(32,16,KQkq)` arrays:** All **10/10** arrays (`#64/#895` `Δ = −23`; `#397/#760`, `#398/#756`, `#448/#703`, `#493/#568` `Δ = −3` each) verified across `263,625,535` exits with `104/104` dual residuals replayed in `python-chess`.
* **Complete `960/960` mixed-scope no-castling parity map (`884` EVEN / `76` ODD):** **`476/960`** `[T]` global `Class S₀` even parity (including **`108/960`** Lean 4 kernel-proved Class-S even parity with rights intact) + **`484/960`** `[T]`/`[C]` inside conservative cage `D(A)` (`238` literal searches + `246` verified transfers = `408` even + `76` odd; global maximality beyond `476` stays `[O]`). Refutes (`[X]`) the naive `J`-fixed-point rule on `16` arrays (`[T]` exact identity: `R ≡ U_in ≡ F + M mod 2`). See [`a08_astra_chess960_audit_and_expansion.md`](reports/phase3/a08_astra_chess960_audit_and_expansion.md) and [`a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv).

### 6. Beyond-Syzygy machine-synthesized 8×8 fortresses (`P2-15` + `A09`)
Six closed defensive policy certificates prove one-sided non-loss for Black from explicit White-to-move seeds (never claiming reciprocal draw evaluation or reachability from move 1), verified line-by-line by two independent engines (`astra_independent_verifier.cpp` + `python-chess 2.1.0`) with **zero** leaks, **zero** discrepancies across **2,364,051** transcript records, and exact SHA-256 agreement. All six `.json.gz` files and verifiers live in [`certificates/`](certificates/README.md).

| Certificate | Material (White vs Black) | White Balance | Size | Seeds | States | Certified Transitions | Atomic Exits | Signature-Space Ratio |
|---|---|---:|---:|---:|---:|---:|---|---:|
| [`5f`](certificates/cert_5p_kq_krp_f7.json.gz) | `KQ` vs `KRP` (`f7`) | `+3` | 53.3 KiB | 3 | 14,110 | 94,935 | 2,977 bare W king | `9.73 × 10⁴×` |
| [`5g`](certificates/cert_5p_kq_krp_g7.json.gz) | `KQ` vs `KRP` (`g7`) | `+3` | 102.7 KiB | 4 | 27,610 | 198,563 | 5,344 bare W king | `4.97 × 10⁴×` |
| [`8R`](certificates/cert_8p_kqph5_kr3p.json.gz) | `KQP` vs `KR3P` (>7p Syzygy) | `+2` | 234.8 KiB | 4 | 59,174 | 329,214 | 1,010 bare, 25 stale, 25 W mate | `3.08 × 10⁸×` |
| [`9R`](certificates/cert_9p_kqph5_kr4p.json.gz) | `KQP` vs `KR4P` (>8p Syzygy) | `+1` | 94.7 KiB | 2 | 23,411 | 125,648 | 1,099 bare, 18 stale | `7.99 × 10⁹×` |
| [`10R`](certificates/cert_10p_chain.json.gz) *(New `A09`)* | `KQP` vs `KR5P` (>8p Syzygy) | `0` | 50.8 KiB | 1 | 11,892 | 66,699 | 932 bare, 3 stale | **`1.26 × 10¹¹×`** |
| [`9B`](certificates/cert_9p_ocb.json.gz) *(New `A09`)* | `KB3P` vs `KB2P` OCB (>8p Syzygy) | `+1` | 28.4 KiB | 1 | 6,222 | 40,979 | **`0` (pure perpetual closed loop)** | `6.01 × 10¹⁰×` |

`[C]` [`synth_certificates.cpp`](tracks/phase2/p2_15/synth_certificates.cpp), [`verify_fortress_cert.py`](tracks/phase2/p2_15/verify_fortress_cert.py), and [`A09`](reports/phase3/a09_astra_fortress_third_party_audit.md) verify all six certificates. `[T(Lean)]` [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean#L1131) proves finite verifier soundness and checks a repaired 7-state finite control with a zero-axiom 2-ply blunder witness (`miniKQvsKRP_bad_policy_loses`); the large certificates have no Lean instantiation.

---

## Earlier results retained from Waves 1–4

These are archived per-winner supply bounds, finite censuses, and construction results. The bounds apply separately to each color under the archive's automatic-draw conventions. Adding two matching bounds does not require equality of the true counts.

| Quantity | Archived result |
|---|---:|
| Global lower, per winner | `306,259,653,983,189,344,787,576,878,163,933` |
| Global upper, per winner | `154,993,024,555,242,386,089,062,789,338,195,235,062,228,243` |
| 32 men, lower | `24,051,167,947,811,550,012` |
| 32 men, upper | `14,320,119,883,886,474,086,356,072,489,380` |
| Two kings and six pawns | `81,340,116` per winner, four rank-seven dead walls excluded |
| Six men | `746,606,154` per winner across `330` disjoint exact inventories (`175/175` lone-attacker, `260/260` minor-plus-pawn) |
| Retrograde depth | `16,349 ≤ D ≤ 17,248` and `16,499 ≤ D_nofile ≤ 17,249` (lower endpoints exact through five men) |
| Bounded-capture defense | Capture-four guarantee (`≥ 29` men): `11,891,086` opening states + `34,625` fortress states (`71,013,793` transitions) |

Relative to the [baseline](data/Baseline-Supply-Bounds.csv), the global lower bound rose by `55.44×` and the upper fell by `46.09%` (`102.83×` global gap collapse). [Check the arithmetic](data/verify_master_csv.py) with assertions enabled. The paused 32-man quiet-clock (`t25`) and pawnless six-man rook/queen (`t49`) tracks remain strictly excluded.

The six-man subtotal combines `140` earlier inventories with [154 additions](reports/t16_six_piece.md) and [36 more](reports/t37_six_piece_kb2.md). The [depth analysis](reports/t33_exact_depth.md) and [capture-budget defense](reports/t34_four_captures.md) use their own definitions of depth and safety. The [supply table](data/Updated-Supply-Bounds-Master.csv) gives exact per-winner counts of `0`, `580`, `711,326`, and `278,509,456` for two through five men respectively; at 32 men the upper/lower ratio narrows by `1.56 × 10⁹×`.

Earlier high-material work also supplies reusable reductions and witnesses ([`t53_qc_t35.md`](reports/t53_qc_t35.md), [`t62_qc_t51.md`](reports/t62_qc_t51.md), [`qc_p5_domino_stage4.md`](reports/universal_wb/qc_p5_domino_stage4.md), [`t19_pairing_29p.md`](reports/t19_pairing_29p.md)). None of those layout reductions certifies exact-rights pairing at 30 or 31 men; see [UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md).

---

## Unified Lean 4.37.1 formal verification (`A06` + `P4-Lean`)

The unified pure-core Lean 4 library (`lean-checkmate/`, Lean `4.37.1`, Lake `5.0.0`, zero Mathlib or external dependencies) contains **23 `.lean` files** (**21** substantive library modules + [`Checkmate.lean`](lean-checkmate/Checkmate.lean) + [`Checkmate/AxiomCheck.lean`](lean-checkmate/Checkmate/AxiomCheck.lean)) totaling **41,531 lines** (**40,225** library lines), **1,584** source theorems (**1,197** public), and **2,133** kernel theorems (**1,184** zero-axiom).

* **Cold unified build (`lake clean && lake build`):** `EXIT=0`, **47 jobs**, **52s**, **0 errors**, **0 warnings**, **0 forbidden tokens** (`sorry`, `admit`, `axiom`, `native_decide`, `unsafe`, `implemented_by`, `extern`, `partial`, `ofReduceBool`, `trustCompiler`, `set_option`).
* **Exhaustive axiom verification:** **`1,232 / 1,232`** `#print axioms` checks in [`Checkmate/AxiomCheck.lean`](lean-checkmate/Checkmate/AxiomCheck.lean) (`EXIT=0`, `404` zero-axiom, `388` `[propext]`, `183` `[propext, Quot.sound]`, `257` standard classical) and full `Lean.collectAxioms` across all 22 compiled modules confirm **0 non-standard axioms** and **0 `Classical.choice`** across all **7 choice-free modules** (`Chess/Basic`, `Chess/Attacks`, `Chess/Rules`, `FideValueVacuity`, `VampireParity`, `VampireInvolutionTower`, `Chess960Parity`) **and** all authored Part 8 declarations in [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean) after `A09` §7 repairs. See [`reports/phase4/p4_lean_final_verification.md`](reports/phase4/p4_lean_final_verification.md) and [`reports/phase3/a06_astra_lean4_full_audit.md`](reports/phase3/a06_astra_lean4_full_audit.md).
* **Exact scope discipline:**
  * [`Chess/Rules.lean`](lean-checkmate/Checkmate/Chess/Rules.lean#L3272): concrete 8×8 move generation (`20`/`400` perft by `rfl`), mirror laws, Fool's Mate witness, and `k`-fold repetition vacuity (`k ≥ 2`). Cutset pairing requires discharging every exit hypothesis externally.
  * [`VampireParity.lean`](lean-checkmate/Checkmate/VampireParity.lean#L620) & [`VampireInvolutionTower.lean`](lean-checkmate/Checkmate/VampireInvolutionTower.lean#L8120): turn-flipping parity laws and odd parity of the explicit `C0ReachModel` (connecting the model to all reachable chess states is external).
  * [`Chess960Parity.lean`](lean-checkmate/Checkmate/Chess960Parity.lean#L2921): verifies `M_VAMP_30`, `M_B_VAMP_30`, the 38-ply projected mirror, and all 108 Class-S 13-ply turn reversals; retrograde exclusions and `#65` enumeration are external.
  * [`FideValueVacuity.lean`](lean-checkmate/Checkmate/FideValueVacuity.lean#L1819) & [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean#L1131): abstract `EpochGame` value contraction (with explicit counterexample foils) and repaired Part 8 finite fortress safety (strictly-prior history convention, `SeededFortress`, and zero-axiom blunder witness `miniKQvsKRP_bad_policy_loses`).

---

## Reading the evidence & revision record

Start with the two complete games in [VAMPIRE_PARITY_REPORT.md](VAMPIRE_PARITY_REPORT.md), the authoritative Phase-3 audit reports in [`reports/phase3/`](reports/phase3/a10_astra_master_publication_blueprint.md), and the Lean verification ledger in [`reports/phase4/p4_lean_final_verification.md`](reports/phase4/p4_lean_final_verification.md). Key reproducers and data exports are staged under [`tracks/phase2/`](tracks/phase2/p2_01/p2_01_dual_verify_python.py), [`data/phase3/`](data/phase3/a07_16clan_master_exact.tsv), and [`certificates/`](certificates/README.md) (including [`cr_c0w1_bfs.cpp`](tracks/phase2/p2_12/cr_c0w1_bfs.cpp), [`p2_13_audit_prize_a.cpp`](tracks/phase2/p2_13/p2_13_audit_prize_a.cpp), and [`chess960_classification.json`](tracks/universal_wb/p4_vampire_and_960/chess960_classification.json)).

| Retired statement `[X]` | Decisive refutation |
|---|---|
| Every standard mate pairs with castling flags intact (`E₃`) | `M_VAMP_30` (29-ply `Kkq`) and `M_B_VAMP_30` (28-ply `KQk`) preserve the opening tempo obstruction through mate (`V1`, `A04`). |
| The outer-pawn switch `Ψ = τ ∘ T_*` balances all full-state checkmate vampires | Refuted by `Ra2` locks and free-switch geometric routing (`G5`, `G6a`, `G6f`): complete `E31` is `15,170 W` vs `15,167 B` (`Δ = +3`, ODD) and locked `GX` is `3,017 W` vs `2,914 B` (`Δ = +103`, ODD) (`A04`). |
| The original 2,064-frame cage (`P1–P3`) and `F4`/`M11` settle all histories | Omitted `f2×g3×h4` / `f7×g6×h5` origins (`2,064 → 2,432`), check-exposing knight moves (`+3.19M` Part B boards), `P2-11` `B01–B14`, and raw `S_8^b` clock/repetition collisions (`F2`, `F3`, `A05`, `A07`, `A10`). |
| `P2-03` proves global exterior completeness for `cr = 0` & `V_{board+stm}` | `Program 1` sampled `<0.0005%` of `56.12B` boundary edges; `94` constructor failures, castling-corridor attacks, and `V6 §4.4` same-turn reflection counterexample (`A03`). |
| `V5` has `19,648` vampires, `V7` records are automatically reachable, and naive `J`-fixed-point parity holds in Chess960 | `10,656` knight-underpromotion games remove `6,384` false `V5` vampires (`A07`, `A02`); `V7` loses `41,739` GoEs + `57,032` paired states (`A07`); `J` fails on `16` Chess960 arrays (`A08`). |
| Every Chess960 array satisfies `W = B` in every layer | `#65 BNNBRKQR` & `#891 RQKRBNNB` have `W − B = −16` across the entire `(32,16)` layer (`A08`). |

| Open question `[O]` | What would settle it |
|---|---|
| Universal standard board-only pairing `W(n,p) = B(n,p)` | Close the 4 surgical micro-gaps in [`A05`](reports/phase3/a05_astra_board_only_wb_audit.md) §10 (Case A castling-free coverage, non-castle/checked Tier-1 exits, post-cut owed-bit worklist, and diagnostic residuals). |
| Global full-state mate balance `W_{V_leg}(31,16) ≠ B_{V_leg}(31,16)` | Close the complements `R_{31}` and `R_{15}` outside `E31` and locked `GX` (`A04` §10). |
| Global parity of `V_{0,leg}`, `V_{0,FEN}`, `V_{board+stm}`, and all-16-clan `V_leg` | Prove global exterior completeness beyond the `cr = 0` cage (`A03`) and close the remaining Tier-1/Tier-2 clans beyond `Kk` and `Qq` (`A01`, `A02`, `A07`). |
| Official FIDE (`V_full`) castling-allowed `W = B` | Construct clock- and repetition-safe prefixes/suffixes without relying on raw `S_8^b` stripping (`A05` §3, `A10`). |
| Global maximality of the `484` non-`S₀` Chess960 arrays | Discharge external boundary/re-entry obligations beyond the conservative cage `D(A)` (`A08` §6). |
| Exact global checkmate count | Close the `5.06 × 10¹¹×` gap between independent per-winner lower and upper bounds. |

The vampire question follows Andrew Buchanan and Miguel Ambrona, with the parity challenge brought to our attention by Elliot Glazer. The depth and enumeration work builds on earlier game-length constructions, upper bounds, and the upstream census archive. See [prior work](reports/prior_art.md) for attribution.
