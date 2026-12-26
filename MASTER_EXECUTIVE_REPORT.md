# Master Executive Technical Report & Cold-Audited Truth Ledger

**Date:** December 26, 2026 (Final `C1` to `C15` Hybrid Closure & `C15` Turn 5 `PASS` Release)
**Repository:** `jconorgrogan/checkmate-research`
**Authoritative Audit Verdict:** **`C15` Gate 1 to 4 `PASS` (Hybrid Computer-Assisted Proof Trust Model)** across all 15 closure tracks (`C1` to `C15`), unified Lean `4.37.1` formalization (`31` `.lean` files, `28` library modules, `42,762` lines, `2,894` explicit source declarations), and all Phase-3 / Phase-4 cold adversarial audits (`A01` to `A10`, `P4-Lean`).

> **Authoritative Status Summary (Superseding All Earlier Interim Releases):**
> - **PROVED (Hybrid Computer-Assisted Proof, `C15` `PASS`):** Under clockless standard legal chess (`V_{board+stm}`, ignoring unused castling flags at mate), reachable checkmate boards are 100% mirror-symmetric (`Mate k -> Mate (rev k)`) and **`W(n, p) = B(n, p)`** for every `2 <= n <= 32`, `0 <= p <= 16`. In addition, **`|R_{0,leg}(s_0)| mod 2 = 1` (ODD)** and **`|R_{board+stm}(s_0)| mod 2 = 1` (ODD)**, with exact White-start-only count **`2,079,173,445`** (`0` unpaired checkmates), and all **`9 / 16`** simple Buchanan castling clans are closed at **`open = 0`** (`16,367,085,537` ODD, `2,336,106,313` paired castling exits, `0` unpaired checkmates).
> - **Explicit Trust Boundary:** Lean `4.37.1` proves the concrete 8x8 structural reduction (`Checkmate.Chess.C13.board_only_master`, depending only on `propext` and `Quot.sound`) *conditional on `HA_exit`, `HB1`, and `HB2`*; zero-sampling C++20 engines (`C1` to `C11`) discharge all three at `open = 0`; clean-room verifier `C15` audits checksums, arithmetic, Lean signatures/axioms, prior-castle non-overlap (`18,943`-position exhaustive reverse BFS), and `150+` million replayed plies. Billion-state C++20 Core tables, dense enumerations, and negative reachability sweeps are trusted as cross-checked C++20 computations, not executed inside Lean's kernel.
> - **Strictly Separated Open / Refuted Domains:** Full-state `V_leg` pointwise symmetry `E_3` (`[X]`) and `Psi = tau o T_*` (`[X]`) remain refuted (`36,268+` checkmate vampires), and global `W_{V_leg} = B_{V_leg}` across all 16 castling masks remains **OPEN**. Official FIDE 2023 fivefold repetition vacuity is proved in Lean 4 + loop erasure, while 75-move closure (`C14`) is partial (single-pawn openings such as `1. e3` remain **OPEN**). Note also that `W = B` is a combinatorial theorem about reachable checkmate endpoints and does not determine whether chess is a draw under optimal play.
>
> **Companion Documents:** **[README.md](README.md)** · **[UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)** · **[VAMPIRE_PARITY_REPORT.md](VAMPIRE_PARITY_REPORT.md)** · **[reports/closure/README.md](reports/closure/README.md)** · **[C15 Authoritative Verdict](reports/closure/c15_independent_cleanroom_verifier.md)** · **[certificates/README.md](certificates/README.md)**

---

## Part I: Final Hybrid Closure of Board-Only `W(n, p) = B(n, p)` & Global Odd Parity (`C1` to `C15`, `C15` `PASS`)

### 1. Exact `9 / 16` Closed Buchanan Castling Clans (Effective EP, `open = 0`)

All nine simple castling clans are closed over the clockless legal graph (`V_leg`, legally effective EP) with **`open = 0`**, **`0` unpaired checkmates**, and **`0` prior-castle overlap** (verified by `C15`'s exhaustive `18,943`-position reverse BFS across all `4,725` non-bishop-blocked `K`/`k`/`Q`/`q` exterior candidates). *(Note: "0 unpaired checkmates" counts checkmates inside `U_c` lacking an opposite-starter witness; ordinary paired checkmates retaining castling rights, such as `1. Nc3 Nc6 2. Rb1 Rb8 3. Ra1 Ra8 4. Nb1 Nb8 5. f3 e5 6. g4 Qh4#` with `Kk`, certainly exist.)*

| Clan | Mask | Closure Tracks | Exact `\|U_c\|` (Effective EP) | Parity | Unpaired Checkmates | Paired Legal Castling Exits | Open |
|---|---:|---|---:|---|---:|---:|---:|
| `-` | `0` | [`C7`](reports/closure/c07_cr0_shard1.md) to [`C11`](reports/closure/c11_cr0_exterior_closure.md) | `2,079,173,445` | **ODD (`1`)** | `0` | `0` (`28,061,184,465` W-start / `56,122,368,930` reflected exits) | `0` |
| `K` | `1` | [`C3`](reports/closure/c03_k_pair_exact.md) + [`C4`](reports/closure/c04_k_pair_castle_exits.md) | `2,551,188,222` | EVEN (`0`) | `0` | `410,720,387` | `0` |
| `k` | `4` | [`C3`](reports/closure/c03_k_pair_exact.md) + [`C4`](reports/closure/c04_k_pair_castle_exits.md) | `2,551,188,952` | EVEN (`0`) | `0` | `410,721,560` | `0` |
| `Q` | `2` | [`C2`](reports/closure/c02_q_pair_exact.md) | `1,204,741,840` | EVEN (`0`) | `0` | `0` (raw FEN `6,938,164,341` ODD) | `0` |
| `q` | `8` | [`C2`](reports/closure/c02_q_pair_exact.md) | `1,204,741,616` | EVEN (`0`) | `0` | `0` (raw FEN `6,938,166,044` EVEN) | `0` |
| `Kk` | `5` | [`A01`](reports/phase3/a01_astra_kk_clan_exact.md) + [`C5`](reports/closure/c05_kk_qq_castle_exits.md) | `3,123,456,446` | EVEN (`0`) | `0` | `1,030,310,351` | `0` |
| `Qq` | `10` | [`A02`](reports/phase3/a02_astra_qq_clan_exact.md) + [`C5`](reports/closure/c05_kk_qq_castle_exits.md) | `698,438,642` | EVEN (`0`) | `0` | `20` (raw FEN `3,943,425,956` EVEN) | `0` |
| `Kq` | `9` | [`C1`](reports/closure/c01_kq_qk_exact.md) + [`C6`](reports/closure/c06_kq_qk_castle_exits.md) | `1,477,078,276` | EVEN (`0`) | `0` | `242,176,734` (incl. `52` `e8c8`; raw FEN `8,372,102,351` ODD) | `0` |
| `Qk` | `6` | [`C1`](reports/closure/c01_kq_qk_exact.md) + [`C6`](reports/closure/c06_kq_qk_castle_exits.md) | `1,477,078,098` | EVEN (`0`) | `0` | `242,177,261` (incl. `52` `e1c1`; raw FEN `8,372,099,975` ODD) | `0` |
| **9-Clan Disjoint Sum** | **9 / 16** | **`C1` to `C15`** | **`16,367,085,537`** | **ODD (`1`)** | **`0`** | **`2,336,106,313`** (`HB1`: `1,514,664,366`; `HB2`: `821,441,947`) | **`0`** |

### 2. No-Castling (`cr = 0`) & Board+Turn Odd Parity Closure (`C7` to `C11`, `C13`, `C15`)
* **Reports:** [`c07_cr0_shard1.md`](reports/closure/c07_cr0_shard1.md) · [`c07_cr0_full_unified.md`](reports/closure/c07_cr0_full_unified.md) · [`c08_cr0_shard2.md`](reports/closure/c08_cr0_shard2.md) · [`c09_cr0_shard3.md`](reports/closure/c09_cr0_shard3.md) · [`c10_cr0_shard4_and_returns.md`](reports/closure/c10_cr0_shard4_and_returns.md) · [`c11_cr0_exterior_closure.md`](reports/closure/c11_cr0_exterior_closure.md) (closing the Phase-3 open exterior obligation isolated in [`A03`](reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md)).
* **Exact Closure Metrics:** All `16,875 / 16,875` frames reconciled (`0` gaps, `0` overlaps); **`2,079,173,445`** reached White-start-only interior keys (`1,039,588,159` WTM + `1,039,585,286` BTM, `ODD`, `0` unpaired checkmates); **`28,061,184,465`** White-start / **`56,122,368,930`** reflected directed boundary exits closed (`open = 0`, `8/8` unified misses repaired); `215,664,500` checked parents; `790,590,275` checking exits; `26,467,750` boundary checkmates all paired; `70,500` sealed returns; `10,120,119,148` double pushes (`0` live first-exit EP, `0` leaks).
* **Global Parity Corollary:** **`|R_{0,leg}(s_0)| mod 2 = 1` (ODD)** and **`|R_{board+stm}(s_0)| mod 2 = 1` (ODD)**.

### 3. Unified Pure-Core Lean `4.37.1` Formalization (`C13` + `A06` + `P4-Lean`) `[T(Lean)]`
* **Reports & Artifacts:** [`c13_lean_board_only_master.md`](reports/closure/c13_lean_board_only_master.md) · [`a06_astra_lean4_full_audit.md`](reports/phase3/a06_astra_lean4_full_audit.md) · [`p4_lean_final_verification.md`](reports/phase4/p4_lean_final_verification.md) · [`lean-checkmate/`](lean-checkmate/).
* **Integrated Build Metrics (`C15` independently rebuilt from scratch):** **`31` `.lean` files (`28` library modules + `Checkmate.lean` + `AxiomCheck.lean` + `AxiomCheckC13.lean`), `42,762` lines, `2,894` explicit source declarations (`1,667` `theorem` incl. `99` `@[simp] theorem`, `921` `def`, `136` `abbrev`, `65` `instance`, `56` `inductive`, `49` `structure`), `61/61` Lake jobs PASS, `0` errors, `0` warnings, `0` `sorry`, `0` `native_decide`, `0` custom axioms, `1,302/1,302` `#print axioms` (`70/70` `Checkmate.Chess.C13.*` choice-free; `Checkmate.Chess.C13.board_only_master` depends only on `propext` and `Quot.sound`)**.
* **Scope lock:** Lean proves the concrete 8x8 reduction *conditional on `HA_exit`, `HB1`, and `HB2`*, plus abstract and concrete 5-fold draw vacuity (`FideEpochVacuity.lean`, `FideLoopErasure.lean`, `FideValueVacuity.lean`, `Chess/Rules.lean`), abstract fortress-verifier soundness (`InvariantDefense.lean`), `108` Class-S Chess960 ties (`Chess960Parity.lean`), and the combinatorial odd parity core (`VampireInvolutionTower.lean`).

### 4. Hostile Board-Only Hunter (`C12`) & Clean-Room Referee (`C15` Gate 1 to 4 `PASS`)
* **Hostile Hunter ([`c12_hostile_board_only_hunter.md`](reports/closure/c12_hostile_board_only_hunter.md)):** Tested **`45,025`** distinct adversarial mating boards (`50,533` mate rows, `53,986` pairs, `11,032,234` verified plies, including all `36,268` `A04` `V_leg` vampires, all `3,438` formerly open S02 castling landings (subsequently paired by `C4`), 4-corner knight traps, forced `e.p.`, and forced `=N` mates) -> **`0` board-only checkmate vampires**.
* **Clean-Room Referee ([`c15_independent_cleanroom_verifier.md`](reports/closure/c15_independent_cleanroom_verifier.md)):** **Gate 1 to 4 `PASS` (Hybrid Trust Model)**; `45/45` hostile self-tests PASS; `380/380` manifest SHA-256 + `21/21` `C4` checksums; `150+` million independently replayed plies across `468,453` unified `cr=0` seeds, `70,500` sealed returns, `1,886,374` `Kk`/`Qq` histories, `75,259` `Kq`/`Qk` sparse exits, `83,242` `K`/`k` castling certificates, `14,101` `Q`/`q` arrivals, `53,986` `C12` pairs, and `18,943` reverse-BFS prior-castle positions (`0` overlaps).

---

## Part II: Official FIDE 2023 Automatic Draws, Full-State `V_leg`, Chess960 & Beyond-Tablebase Fortresses

### 5. Official FIDE 2023 Draw Rules (`C14` + Lean 4) `[T(Lean)]` / `[T/C]` / `[O]`
* **Report:** [`c14_fide75_clock_safe_attack.md`](reports/closure/c14_fide75_clock_safe_attack.md).
* **Proved:** Fivefold repetition vacuity proved in Lean 4 + loop erasure; exact opening BFS (`25,452,174` full / `5,027,596` projected keys) proves opening quiet distance **`<= 29`** (`26` fixed-mask, finite directed diameter `<= 56`), repairs same-starter unused-right stripping under FIDE draws, and proves unconditional opposite-starter pairing for **double-pawn pushes** (`143,282,811` tests, `1,042` misses, `2,761` quiet replies) and **`N x R` / `N x N` / `R x N` openings** (`19.09M` a-rook, `19.09M` h-rook, `3.18M` knight keys).
* **Open / Refuted:** Single-pawn openings (such as `1. e3`), pawn captures of knights, and knight captures of queen remain **OPEN (`[O]`)** under the 75-move clock; earlier `F4`/`M11` remains refuted (`[X]`).

### 6. Full-State `V_leg` Checkmates & Remaining 7 Castling Clans (`A04`, `A07`) `[X]` / `[T/C]` / `[O]`
* **Reports:** [`a04_astra_psi_and_vleg_checkmate_audit.md`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) · [`a07_astra_v7_goe_h4h5_kqkq_audit.md`](reports/phase3/a07_astra_v7_goe_h4h5_kqkq_audit.md) · [`a07_16clan_master_exact.tsv`](data/phase3/a07_16clan_master_exact.tsv).
* **Full-State Checkmates:** Pointwise full-state symmetry `E_3` is **`[X]`** and `Psi = tau o T_*` is **`[X]`** (`36,268+` checkmate vampires; `21,626/21,626` `P2-01` exports certified; complete `E31` = `15,170 W` vs `15,167 B`, `30,337` ODD, `Delta = +3`; complete locked `(30, 15)` `GX` = `3,017 W` vs `2,914 B`, `5,931` ODD, `Delta = +103`). Shortest full-state vampires found in the searched `E`/`F` families tie at **`20` plies** (`M_B_VAMP_31`, `M_KQKQ_30_B`, locked `Ra2` `Psi`-orphan; not an unrestricted global minimum). Global `W_{V_leg} = B_{V_leg}` across all 16 masks remains **OPEN (`[O]`)**.
* **16-Clan Atlas:** `A07` known-core grand total across all 16 masks is **`22,766,285,188` Core / `22,766,525,330` Expanded (`EVEN`)** (`V5` cut `19,648 -> 13,264` via `10,656` knight underpromotions; `V7` closed `1,820,004 -> 1,721,233`; `H4/H5` adds `+23,858,416` core + `+240,142` extended pockets). While `9/16` clans are now completely closed at `open = 0` (`16,367,085,537` ODD), the exterior tails of the remaining 7 higher-mask clans (`KQ`, `kq`, `KQk`, `KQq`, `Kkq`, `Qkq`, `KQkq`) and global all-16-clan `V_leg` parity remain **OPEN (`[O]`)**.

### 7. Chess960 Global `(32, 16)` `W != B` & Complete `960/960` Mixed-Scope Map (`A08`) `[T]` / `[C]` / `[O]`
* **Report:** [`a08_astra_chess960_audit_and_expansion.md`](reports/phase3/a08_astra_chess960_audit_and_expansion.md) · [`a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv).
* **Confirmed:** On `#65 BNNBRKQR` and `#891 RQKRBNNB`, **`W = 45,402` vs `B = 45,418` inside the `4,872,008`-state rigid base, transferring an exact global difference `W - B = -16` to the full `(32, 16)` layer** (`W_layer = 45,402 + q`, `B_layer = 45,418 + q`, across board-only, `cr=0`-start, and full legal rules, whereas final-mask-zero gives `Delta = 0`, and the global sum over all material layers is separate; `49,845,260 / 49,845,260` canonical exits closed, `0` unpaired). All `10/10` odd-total `(32, 16, KQkq)` arrays (`263,625,535` exits, `104/104` dual residuals replayed) pass audit. Complete `960/960` no-castling parity map is **mixed-scope (`476` global `S_0` + `484` restricted cage `D(A)` = `884` even / `76` odd)**, including `108/960` Lean 4 Class-S ties; naive `J`-fixed-point rule refuted (`[X]`) on `16` arrays (`[T]` `R = F + M mod 2`).

### 8. Localized Beyond-Syzygy 8x8 FIDE Fortress Policies (`P2-15` + `A09`) `[C]` / `[T(Lean)]`
* **Report & Artifacts:** [`a09_astra_fortress_third_party_audit.md`](reports/phase3/a09_astra_fortress_third_party_audit.md) · [`certificates/README.md`](certificates/README.md).
* **Confirmed:** Six **localized one-sided non-loss defensive policies for Black from explicit White-to-move seeds** (`5p` `5f`/`5g`, `8p` `8R`, `9p` `9R`, `10p` `10p_chain` [`50.8 KiB`, `11,892` states, `1.26 x 10^11 x` ratio], and `9p` OCB `9p_ocb` [White `+1`, `28.4 KiB`, `6,222` states, `0` atomic exits, pure perpetual closed loop]): `142,419` states, `856,038` transitions, `2,364,051` dual-engine transcript records, `0` leaks, exact SHA-256 agreement between C++20 and `python-chess 2.1.0`. Lean `4.37.1` proves abstract verifier soundness in [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean), while C++20 and `python-chess` verify the concrete chess JSON certificates.

---

## Part III: Master Merged Global Checkmate Supply Bounds (`data/Updated-Supply-Bounds-Master.csv`)

These per-winner supply bounds (under official FIDE 2023 rules, independent of `E_3`) are checked by [`data/verify_master_csv.py`](data/verify_master_csv.py) (an exact arithmetic and table-consistency verifier run without `-O` over `Baseline-Supply-Bounds.csv` and constructive/exclusion reports `t08`, `t09`, `t15`, `t16`, `t17`, and `t37`, strictly excluding paused tracks `t25` and `t49`, not a full regeneration of every underlying construction):

| Metric | Baseline (`Supply-Bounds.csv`) | **Cold-Audited Master Merged** | Exact Improvement |
|---|---:|---:|---|
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` | **`306,259,653,983,189,344,787,576,878,163,933`** | **`55.4377x`** (`+3.007353 x 10^32`) |
| **Global Lower Bound (both winners)** | `11,048,787,818,295,446,832,406,208,709,452` | **`612,519,307,966,378,689,575,153,756,327,866`** | **`55.4377x`** (`+6.014705 x 10^32`) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** | **`-46.0879%`** (`1.8549x` tighter) |
| **Global Upper Bound (both winners)** | `574,984,222,790,590,065,581,222,875,084,887,830,543,594,464` | **`309,986,049,110,484,772,178,125,578,676,390,470,124,456,486`** | **`-46.0879%`** (`1.8549x` tighter) |
| **Global Upper / Lower Gap Ratio** | `5.2040 x 10^13` | **`5.0608 x 10^11`** | **`102.83x`** global gap collapse |

### Improved Individual Material Layers (Per Winner, Exact Integers)

| Men | Old `lower_each` | **New `lower_each`** | Old `upper_each` | **New `upper_each`** | Audit Sign-Off |
|---:|---:|---:|---:|---:|---|
| **6** | `16,817,042` | **`746,606,154`** (`44.40x`) | `108,488,089,388` | **`86,709,202,152`** (`-20.07%`) | `t44`, `t60`, `t67` |
| **8** | `3,532,150,148` | **`3,570,582,750`** (`+38.43M`) | `2,661,900,223,601,514` | **`1,858,413,392,929,282`** (`-30.18%`) | `t57`, `t67` |
| **7, 9..25** | *(unchanged)* | *(unchanged)* | `Supply-Bounds` | **Tightened `-25.48%` to `-66.70%`** (`Super-Pin ord1/ord3`) | `t67` PASS |
| **26** | `80,456,737` | **`1,996,976,793,445,546,329,578,573,947,538`** (`2.48e22x`) | `9.598074e42` | **`2,803,069,690,645,884,600,735,348,281,686,141,848,741,919`** (`-70.80%`) | `t52`, `t67` |
| **27** | `23,592,182` | **`25,665,721,492,124,440,113,066,566,508,610`** (`1.09e24x`) | `8.786283e43` | **`32,440,262,649,081,436,082,403,975,891,994,939,813,713,485`** (`-63.08%`) | `t52`, `t67` |
| **28** | `5.612211e28` | **`273,128,683,898,530,475,924,147,297,674,670`** (`4,866.69x`) | `1.823172e44` | **`112,504,720,918,735,719,885,029,146,876,936,620,925,561,423`** (`-38.29%`) | `t52`, `t67` |
| **32** | `146,167,087,344` | **`24,051,167,947,811,550,012`** (`1.645e8x`) | `1.357979e32` | **`14,320,119,883,886,474,086,356,072,489,380`** (`-89.45%`) | `t42` PASS |

---

## Part IV: Archived Wave 1 to 4 Foundations & Superseding Disposition Ledger

Historical Wave 1 to 4 pillars remain preserved in `reports/` with explicit archive notices and superseding dispositions from [`A10`](reports/phase3/a10_astra_master_publication_blueprint.md) and [`C15`](reports/closure/c15_independent_cleanroom_verifier.md):

| Historical Pillar / Track | Preserved Valid Scope | Superseding Disposition (`A10` + `C1`-`C15`) |
|---|---|---|
| `t08` / `t52` (Global LB `55.44x`) & `t09` / `t67` (Global UB `-46.09%`) | **VALID (`[C]`/`[T]`)** per-winner supply bounds in `Updated-Supply-Bounds-Master.csv` | Unchanged (independent of `E_3`). |
| `t17` / `t42` (32p LB `164.5Mx` & UB `-89.45%`) | **VALID (`[C]`/`[T]`)** `1.56 x 10^9 x` 32p gap collapse | Unchanged. |
| `t15` / `t57` (`2K+6P` = `81,340,116`) & `t16,t37` / `t44,t60` (6p `330` invs = `746,606,154`) | **VALID (`[C]`)** exact per-winner censuses | Unchanged (`t49` stays strictly excluded). |
| `t10,t33` / `t26,t54` (Retrograde depth `16,349 <= D <= 17,248`) | **VALID (`[C]`/`[T]`)** exact through 5 men | Unchanged. |
| `t12,t34` / `t59` (Capture-4 defense `>= 29` men) | **VALID (`[C]`)** `11.89M` L1 + `34,625` L2 states | Unchanged; extended by localized 8p/9p/10p fortress policies (`P2-15` + `A09`). |
| `t20` (Clean-room `clean_chess.hpp`) | **VALID (`[C]`)** `627.9M` perft, `16/16` SHA-256 | Unchanged. |
| `t01`-`t04`, `t07`, `t29`-`t32`, `t48`, `t64`, `t38`, `P5` | **SCOPED (`[C]`/`[T]`)** finite layout reductions & dual-replayed witnesses | Do **not** infer full-state `E_3` or unrestricted FIDE clocks (`A10`). |
| `t19` / `t22` (`SA-19`) & `M8` / `R2` | **ARCHIVED / SUPERSEDED FOR BOARD-ONLY** | Clockless board-only `W = B` is now closed cleanly by `C1`-`C15` (`C15` `PASS`); 75-move analysis is updated in `C14` (`R2` stamped with archive notice). |
| `P1`-`P3` / `Q1`-`Q3` (Extended Cage `2,064`, Splicing, 7-Axis Lifting) | **HISTORICAL WITNESSES ONLY (`[X]` as global proof)** | Refuted by `V1`, `F2`, `F3`, `V13`, `A05`; all `qc_p1`..`qc_p6` stamped with archive notices. |
| `P4` / `Q4` (`#518` & `960/960` opening classes) | **SCOPED FINITE DATA** | Superseded by `A08` (`#65`/`#891` global `(32, 16)` `Delta = -16`, `960/960` mixed-scope parity map). |
| `P6` / `Q6` (Lean 4 Wave 4: `15` files, `292` checks) | **SUPERSEDED BY UNIFIED `C13` + `P4-Lean`** | Expanded to **`31` `.lean` files (`28` library modules), `42,762` lines, `2,894` explicit source declarations, `61/61` Lake jobs, `1,302/1,302` `#print axioms`** (`C13`, `C15`). |
| `F4` / `M11` (Claimed universal FIDE castling proof) | **REFUTED (`[X]`)** | Rejected by cold referee `P2-11` / `R5` (`B01`-`B14`); `FideCutset.lean` remains conditional. |
| `A03` & `A05` (Phase-3 open exterior / castling-exit obligations) | **CLOSED BY `C1` to `C15` (`C15` `PASS`)** | Preserved byte-for-byte so `A03`'s pinned SHA-256 matches `C15`'s `evidence.json`; superseding closure dispositions are indexed in [`reports/phase3/README.md`](reports/phase3/README.md). |

---

## Part V: Paused In-Progress Checkpoints (Strictly Segregated from Signed-Off Totals)

1. **`t25_fide32_diam` (`SA-25`, 32-Piece Quiet-Diameter Closer):** [`tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md`](tracks/t25_fide32_diam/PAUSE_CHECKPOINT.md). Scoped subset (`f6` W0 `2,039,620/2,039,620`, B0 `2,039,062`) audited in `P2-14` with noted caveats; global 32-man clock closure remains paused and outside signed totals.
2. **`t49_six_piece_rq` (`SA-49`, 6-Piece Pawnless `K+{R,Q}` Census):** [`tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md`](tracks/t49_six_piece_rq/PAUSE_CHECKPOINT.md), [`six_piece_rq_exact_157_checkpoint.csv`](tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv), [`pawnless_fail5_fens_checkpoint.tsv`](tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv). Paused at `157/164` inventories (`31,568,230,384`/winner); strictly excluded from `data/Updated-Supply-Bounds-Master.csv`.
