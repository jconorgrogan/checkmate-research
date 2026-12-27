# Counting Checkmates in Chess

**In chess, are there more reachable checkmate boards where White wins or where Black wins?**

**Theorem (Hybrid Computer-Assisted Proof): In clockless standard legal chess, the number of distinct reachable checkmate boards where White wins is exactly equal to the number where Black wins, overall and for every piece count and pawn count `W(n, p) = B(n, p)` (`2 <= n <= 32`, `0 <= p <= 16`).**

At first glance, White moves first, so White's opening tempo should break color symmetry. Indeed, trying to pair every White-win checkmate with its color-and-rank mirror image runs directly into **castling** and **opening pawn walls**: as long as castling rights remain intact, kings and rooks cannot spend an odd number of moves to absorb the one-ply turn difference without forfeiting castling rights, while unmoved pawns lock bishops and queens behind a parity-preserving barrier. **The surprise is where that asymmetry actually lives:** on the **visible 64-square board**, checkmates are 100% mirror-symmetric (`Mate k -> Mate (rev k)`). The asymmetry only lives in the **hidden castling rights (4 bits, 16 masks)**, where `36,268+` one-sided checkmate vampires and exact odd imbalances arise when you track those invisible history bits separately. (Verified under independent clean-room audit `C15` Gate 1 to 4 `PASS`.)

*Scope note: Here checkmates are counted as distinct reachable `(board, side-to-move)` pairs under standard clockless legal chess rules (`V_{board+stm}`, ignoring unused castling flags at mate), whereas full-state `V_leg` castling-flag tracking produces `36,268+` checkmate vampires and leaves global `W_{V_leg} = B_{V_leg}` across all 16 masks open, and official FIDE 2023 automatic draw rules (`V_full`) are tracked separately below. Note also that `W = B` is a combinatorial theorem about reachable checkmate endpoints and does not determine whether chess is a draw under optimal play.*

- **Symmetry, Castling & Draw Rules:** [UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)
- **Checkmate Vampires & Parity:** [VAMPIRE_PARITY_REPORT.md](VAMPIRE_PARITY_REPORT.md)
- **Master Technical Ledger:** [MASTER_EXECUTIVE_REPORT.md](MASTER_EXECUTIVE_REPORT.md)
- **Authoritative Closure Reports (`C1` to `C15`, `C15` PASS):** [reports/closure/README.md](reports/closure/README.md) · [c15_independent_cleanroom_verifier.md](reports/closure/c15_independent_cleanroom_verifier.md)
- **Beyond-Tablebase Fortress Certificates:** [certificates/README.md](certificates/README.md)
- **Exact Global Bound Tables:** [data/Updated-Supply-Bounds-Master.csv](data/Updated-Supply-Bounds-Master.csv)

---

## Proof Architecture: Hybrid Computer-Assisted Proof (`C15` Gate 1 to 4 `PASS`)

Like the Four-Color Theorem and the Boolean Pythagorean Triples proof, this result is a **hybrid computer-assisted proof** with an explicit trust boundary combining formal theorem proving, exhaustive finite C++20 computation, and independent clean-room verification:

1. **Formal Reduction in Lean `4.37.1` (the full `~10^44`-position chess state space to a finite boundary):** On the concrete 8x8 chessboard, [`BoardOnlyMasterReduction.lean`](lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean) (`Checkmate.Chess.C13.board_only_master`, depending only on `propext` and `Quot.sound`, `0` `sorry`, `0` custom axioms) proves the exact structural reduction collapsing all `~10^44` reachable chess positions onto three explicit finite computational hypotheses: `HA_exit` (no-castling boundary exits), `HB1` (two-bit castling clans `Kk`, `Qq`, `Kq`, `Qk`), and `HB2` (one-bit castling clans `K`, `Q`, `k`, `q`). In addition, Lean `4.37.1` proves concrete 8x8 fivefold-repetition reachability vacuity ([`Chess/Rules.lean`](lean-checkmate/Checkmate/Chess/Rules.lean#L3272): `fide_chess_fideReach_kfold_eq_75only`) alongside abstract draw-rule vacuity ([`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean#L700)). **Lean proves this conditional reduction and draw-rule vacuity; Lean does *not* execute the billion-state C++20 enumerations inside Lean's kernel.**
2. **Exhaustive Zero-Sampling C++20 Computation (`C1` to `C11`, `open = 0`):** Zero-sampling C++20 engines exhaustively discharge `HA_exit`, `HB1`, and `HB2` with **`open = 0`** across all `16,875 / 16,875` no-castling frames (`28,061,184,465` White-start / `56,122,368,930` reflected boundary exits) and all `8` nonempty simple castling clans (`2,336,106,313` paired legal castling exits). Billion-state Core tables, dense enumerations, and negative reachability sweeps are trusted as cross-checked C++20 computations across compilers and operating systems.
3. **Independent Clean-Room Verification (`C15` Gate 1 to 4 `PASS`):** Independent clean-room referee [`C15`](reports/closure/c15_independent_cleanroom_verifier.md) passed `45/45` hostile self-tests, verified `380/380` manifest SHA-256 digests + `21/21` `C4` checksums, ran an exhaustive `18,943`-position reverse-BFS prior-castle exclusion across all `4,725` non-bishop-blocked exterior candidates (`0` prior-castle overlaps), independently rebuilt the integrated `31`-file Lean `4.37.1` project (`61/61` Lake jobs, `1,302/1,302` `#print axioms`), and replayed `150+` million witness plies in `python-chess`.

---

## Summary of Main Results

| Result | Rule Scope | Proof & Verification Split | Status & Headline Outcome |
|---|---|---|---|
| **1. Universal White = Black Checkmate Equality** | Clockless standard legal chess (`V_{board+stm}`, all `2 <= n <= 32`, `0 <= p <= 16`) | **Lean `4.37.1`** (conditional reduction `board_only_master`) + **C++20** (`C1`-`C11`, `open = 0`) + **`C15`** clean-room replay (`150+`M plies) | **PROVED (Hybrid, `C15` `PASS`):** Exact mirror-identical checkmate sets (`Mate k -> Mate (rev k)`) and `W(n, p) = B(n, p)` for every `(n, p)`; `0` unpaired checkmates across all `9/16` closed simple clans; `0` board-only checkmate vampires across `45,025` adversarial mating boards (`C12`) |
| **2. Global No-Castling & Board+Turn Odd Parity Bonus** | Clockless no-castling (`R_{0,leg}`) and board+turn (`R_{board+stm}`) graphs | **Lean `4.37.1`** (`board_parity`, `vampire_count`, `c0_w1_parity_odd`) + **C++20** (`C1`-`C11`) + **`C15`** reverse-BFS exclusion | **PROVED (Hybrid, `C15` `PASS`):** `\|R_{0,leg}(s_0)\| mod 2 = 1` (**ODD**) and `\|R_{board+stm}(s_0)\| mod 2 = 1` (**ODD**); exact White-start-only count **`2,079,173,445`** (`1,039,588,159` WTM + `1,039,585,286` BTM); `9/16` closed Buchanan clans sum to **`16,367,085,537`** (`ODD`) |
| **3. Full-State Castling-Flag Vampires (`V_leg`)** | Full legal state retaining unused castling flags (`V_leg`) | **Lean `4.37.1`** (forward checkmate witnesses) + **C++20 / Python** (`A04` exhaustive closed templates) | **`E_3` `[X]` & `Psi` `[X]` REFUTED / GLOBAL `W = B` OPEN:** `36,268+` checkmate vampires (shortest found in searched families: `20` plies), exact odd imbalances on complete `E31` (`+3`) and locked `GX` (`+103`); global `W_{V_leg} = B_{V_leg}` across all 16 masks remains **OPEN** |
| **4. Official FIDE 2023 Draw Rules (75-Move + 5-Fold)** | Official FIDE 2023 mandatory draw laws (`V_full`) | **Lean `4.37.1`** (concrete 8x8 `Chess/Rules.lean` & abstract `FideEpochVacuity.lean` 5-fold vacuity) + **Python/C++20** (`C14` exact BFS & transport) | **5-FOLD PROVED / 75-MOVE PARTIAL (GLOBAL OPEN):** Concrete 8x8 fivefold-repetition reachability vacuity (`fide_chess_fideReach_kfold_eq_75only`) and abstract vacuity proved in Lean 4 + loop erasure; `C14` proves opening quiet distance `<= 29`, same-starter stripping, and unconditional pairing for double-pawn pushes and `N x R` / `N x N` / `R x N` openings; single-pawn openings (such as `1. e3`) remain **OPEN** |
| **5. Complete Chess960 Phase Map** | All `960` Chess960 starting arrays | **C++20** (exhaustive search) + **Python** (`python-chess` replay) + **Lean `4.37.1`** (`108` Class-S arrays) | **PROVED (`#65`/`#891` GLOBAL `(32,16)` ASYMMETRY):** `W = 45,402` vs `B = 45,418` inside the `4,872,008`-state rigid base, transferring an exact global difference `W - B = -16` to the full `(32, 16)` layer; `10/10` odd `KQkq` starts; mixed-scope `884` even / `76` odd (`476` global `S_0` + `484` restricted cage `D(A)`) |
| **6. Bonus: Fortresses, Bounds, Censuses, Depth & Defense** | Localized non-loss defensive policies & official FIDE supply bounds | **C++20 / Python** (dual-engine replay & exact arithmetic checks) + **Lean `4.37.1`** (`InvariantDefense.lean` abstract soundness) | **CERTIFIED:** `6` localized one-sided Black non-loss fortress policies (`5` to `10` pieces, `0` leaks), `102.83x` global bound gap collapse, exact `2K+6P` (`81,340,116`) & `330`-inventory `6`-piece censuses, retrograde depth `16,349 <= D <= 17,248`, draw at capture `4` |

---

## Chiral Mates (Hidden-History Asymmetry)

A **Chiral Mate** (called a *checkmate vampire* in [earlier reports](VAMPIRE_PARITY_REPORT.md)) is a reachable checkmate whose mirror is unreachable when we track unused castling rights. To mirror a position, flip the ranks, swap colors and the side to move, and give each castling right to the opposite color. Nobody can castle after mate, yet those four invisible bits can still tell us who moved first.

In the two games below, the pawns restrict which pieces can move, and the kings and rooks tied to the surviving rights must stay home, leaving no way to spend the extra turn the mirror needs. Forget the rights at mate and every board pairs again against its mirror, sometimes by a different route.

| Black wins in 20 plies · `KQkq` | White wins in 29 plies · `Kkq` |
|---|---|
| [![Black queen on g3 mates White on e1](assets/chiral_mate_kqkq_20ply.png)](assets/chiral_mate_kqkq_20ply.svg) | [![White queen on g6 mates Black on e8](assets/chiral_mate_mvamp30_29ply.png)](assets/chiral_mate_mvamp30_29ply.svg) |

*Pieces by Cburnett via python-chess ([CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/)). Click either board for the SVG.*

**`M_KQkq_30`** retains all four rights and ties for shortest [in the searched families](VAMPIRE_PARITY_REPORT.md#3-shortest-found-full-state-vampires-20-plies-in-searched-families-a04). The unrestricted minimum remains open.

```pgn
1. Na3 Nf6 2. Nc4 Ne4 3. Nb6 axb6 4. Nf3 Nc6 5. Ne5 Na7 6. Nc4 Nc3
7. Na5 Ncb5 8. Nc6 dxc6 9. f3 Qd6 10. h3 Qg3# 0-1
```

**`M_VAMP_30`** is the original 29-ply example. Its [mirror board is reachable in 38 plies](VAMPIRE_PARITY_REPORT.md#one-mate-two-questions) with only `k`, while the exact mirror requires `KQk`.

```pgn
1. Na3 Na6 2. Rb1 Nc5 3. Nc4 Nb3 4. Na5 Na1 5. Nc6 Nf6 6. Nxd8 Ne4
7. Ne6 Nc5 8. Nf3 Ne4 9. Nfd4 Nc5 10. Nb5 Ne4 11. Nc3 Nc5 12. Na4 Ncb3
13. cxb3 f6 14. Qc2 h6 15. Qg6# 1-0
```

### Global Chiral Symmetry / Cancellation Conjecture

**Local symmetry already fails.** The [A04 audit](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) found odd imbalances in two closed families.

| Family | White wins | Black wins | Δ (White − Black) |
|---|---:|---:|---:|
| Complete `E31` | 15,170 | 15,167 | +3 |
| Locked `GX` (30 pieces, 15 pawns) | 3,017 | 2,914 | +103 |

**Conjecture (open).** Across all 16 castling-right masks, White-winning and Black-winning Chiral Mates cancel exactly, giving `W = B` in clockless full-state chess (`V_leg`). Every other mate already has a mirror partner, so any uncancelled difference would be a permanent net imbalance in the full count.

The stronger [Chiral Balance Conjecture](CHIRAL_MATES.md) asks whether `N(a, b) = N(b, a)`, where `N` counts mirror pairs with `a` reachable White-winning masks and `b` Black-winning masks. For `M_KQkq_30`, [replay and retrograde analysis](scripts/verify_chiral_balance.py) give **14/16 for White and 16/16 for Black**. Whether the full distribution balances remains open.

> **[Natural Chess](NATURAL_CHESS.md)** ends on king capture. Even without castling records,
> 341,088 king-first wins with all pawns home have no reachable mirror.
> Replay the seven-ply win and [check the counts](scripts/verify_natural_chess.py).

## Theorem 1: Universal Board-Only `W(n, p) = B(n, p)` & Exact Global Parity

**Statement:** Under clockless standard legal chess rules (legal moves, castling, legal effective en passant, and promotions enforced), count each reachable checkmate board `(board, side-to-move)` once, forgetting unused castling flags at the terminal board. For every piece count `n` (`2 <= n <= 32`) and every pawn count `p` (`0 <= p <= 16`), the reachable checkmate sets are mirror-identical (`Mate k -> Mate (rev k)`) and **`W(n, p) = B(n, p)`**. Moreover, both the pure no-castling reachable set and the standard board-plus-turn reachable set have **ODD** cardinality (`|R_{0,leg}(s_0)| mod 2 = 1` and `|R_{board+stm}(s_0)| mod 2 = 1`), with exact White-start-only cardinality **`2,079,173,445`**.

*(A legal checkmate uniquely determines the side to move because exactly one king is in check. The mated player has no legal reply, so the terminal position has no legally effective en passant target. Consequently, counting distinct mating diagrams gives the same result as retaining turn and effective en passant.)*

### How the Hybrid Proof Closes All `~10^44` Positions in 3 Steps

1. **Formal Lean `4.37.1` Reduction ([`BoardOnlyMasterReduction.lean`](lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean#L164)):**
   In any legal game `G`, each player castles at most once, so the set of castling rights actually executed during `G` (`C_used(G)`) lies in one of `9` simple masks: `-` (no castles) or the `8` nonempty combinations (`K`, `Q`, `k`, `q`, `Kk`, `Qq`, `Kq`, `Qk`). Prepending short `8`-ply rook-shuffle prefixes (`S_8^b` / `V9`, verified in [`V9Strippers.lean`](lean-checkmate/Checkmate/V9Strippers.lean)) strips every unused right while restoring the exact starting board, turn, and empty en passant state. Lean `4.37.1` proves (`board_only_master`, using only `propext` and `Quot.sound`) that `HA_exit`, `HB1`, and `HB2` imply `Mate k -> Mate (rev k)`, `W(n, p) = B(n, p)` for all `(n, p)`, and `|R_{board+stm}| mod 2 = |U_{0,leg}| mod 2`.
2. **Discharging `HA_exit` across All `16,875 / 16,875` No-Castling Frames (`C7` to `C11`, `open = 0`):**
   Exhaustive C++20 closure across all `16,875 / 16,875` opening-cage frames closes **`2,079,173,445`** White-start-only interior states (`1,039,588,159` WTM + `1,039,585,286` BTM, `ODD`, **`0` unpaired checkmates**), **`28,061,184,465`** White-start / **`56,122,368,930`** reflected directed boundary exits (`26,467,750` boundary checkmates all paired), **`70,500`** sealed returns, and **`10,120,119,148`** double pushes with **`0` leaks** and **`open = 0`**.
3. **Discharging `HB1` and `HB2` across All `8` Simple Castling Clans (`A1`, `A2`, `C1` to `C6`, `open = 0`):**
   Exhaustive C++20 closure across all four two-bit clans (`HB1`: **`1,514,664,366`** paired legal castling exits across `Kk`, `Qq`, `Kq`, `Qk`) and all four one-bit clans (`HB2`: **`821,441,947`** paired legal castling exits across `K`, `k`, plus `0` legal `O-O-O` exits across `Q`, `q`) closes every simple clan at **`open = 0`** with **`0` unpaired checkmates**, and `C15`'s exhaustive `18,943`-position reverse-BFS search confirms **`0` prior-castle overlaps** across all `4,725` non-bishop-blocked exterior candidates.

### Exact `9 / 16` Closed Buchanan Castling Clan Ledger (`C15` Turn 5 `PASS`)

All counts below use legally effective en passant (`V_leg`). Note that "zero unpaired checkmates" counts checkmates inside `U_c` lacking an opposite-starter witness; ordinary paired checkmates retaining castling rights (for example `1. Nc3 Nc6 2. Rb1 Rb8 3. Ra1 Ra8 4. Nb1 Nb8 5. f3 e5 6. g4 Qh4#` with `Kk`) certainly exist.

| Clan | Mask | Tracks | Exact `\|U_c\|` (Effective EP) | Parity | Unpaired Checkmates | Paired Legal Castling Exits | Open |
|---|---:|---|---:|---|---:|---:|---:|
| `-` | `0` | `C7` to `C11` | `2,079,173,445` | **ODD** | `0` | `0` (`28,061,184,465` W-start / `56,122,368,930` reflected boundary exits) | `0` |
| `K` | `1` | `C3` + `C4` | `2,551,188,222` | EVEN | `0` | `410,720,387` | `0` |
| `k` | `4` | `C3` + `C4` | `2,551,188,952` | EVEN | `0` | `410,721,560` | `0` |
| `Q` | `2` | `C2` | `1,204,741,840` | EVEN | `0` | `0` (raw FEN `6,938,164,341` ODD) | `0` |
| `q` | `8` | `C2` | `1,204,741,616` | EVEN | `0` | `0` (raw FEN `6,938,166,044` EVEN) | `0` |
| `Kk` | `5` | `A1` + `C5` | `3,123,456,446` | EVEN | `0` | `1,030,310,351` | `0` |
| `Qq` | `10` | `A2` + `C5` | `698,438,642` | EVEN | `0` | `20` (raw FEN `3,943,425,956` EVEN) | `0` |
| `Kq` | `9` | `C1` + `C6` | `1,477,078,276` | EVEN | `0` | `242,176,734` (incl. `52` `e8c8`; raw FEN `8,372,102,351` ODD) | `0` |
| `Qk` | `6` | `C1` + `C6` | `1,477,078,098` | EVEN | `0` | `242,177,261` (incl. `52` `e1c1`; raw FEN `8,372,099,975` ODD) | `0` |
| **9-Clan Disjoint Sum** | **9 / 16** | **`C1` to `C15`** | **`16,367,085,537`** | **ODD** | **`0`** | **`2,336,106,313`** (`HB1`: `1,514,664,366`; `HB2`: `821,441,947`) | **`0`** |

### Verification & Audit Breakdown

| Verification Layer | Method | Exact Scope & Artifacts | Certified Evidence |
|---|---|---|---|
| **Unified Lean `4.37.1` Proof Suite** ([`lean-checkmate/`](lean-checkmate/)) | **Lean `4.37.1` Kernel** (zero Mathlib) | `31` `.lean` files (`28` library modules + `Checkmate.lean` + `AxiomCheck.lean` + `AxiomCheckC13.lean`), `42,762` lines, `2,894` explicit source declarations (`1,667` `theorem` incl. `99` `@[simp] theorem`, `921` `def`, `136` `abbrev`, `65` `instance`, `56` `inductive`, `49` `structure`) | **`61/61` Lake jobs PASS**, `0` errors, `0` warnings, `0` `sorry`, `0` custom axioms, **`1,302/1,302`** `#print axioms` (`70/70` `Checkmate.Chess.C13.*` choice-free; `board_only_master` uses only `propext` and `Quot.sound`) |
| **Exhaustive C++20 Discharges (`HA_exit`, `HB1`, `HB2`)** ([`tracks/closure/`](tracks/closure/)) | **Zero-Sampling C++20 Search** | All `16,875` `cr=0` frames + all `8` nonempty simple castling clans | **`open = 0`** everywhere (`56,122,368,930` reflected `cr=0` exits, `2,336,106,313` paired castling exits, `0` unpaired checkmates); billion-state Core/table/negative-reachability layers trusted as cross-checked C++20 computations |
| **Hostile Board-Only Vampire Hunter (`C12`)** ([`c12_hostile_board_only_hunter.md`](reports/closure/c12_hostile_board_only_hunter.md)) | **C++20 Inverse Audit + `python-chess` Replay** | `45,025` distinct adversarial mating boards (`50,533` mate rows, `53,986` pairs, `11,032,234` verified plies), incl. all `36,268` `V_leg` vampires, all `3,438` formerly open S02 castling landings (subsequently paired by `C4`), 4-corner traps, forced `e.p.` and `=N` mates | **`0` board-only checkmate vampires** (whereas full-state `V_leg` admits `36,268+` checkmate vampires, shortest found in searched families = `20` plies) |
| **Independent Clean-Room Referee (`C15`)** ([`c15_independent_cleanroom_verifier.md`](reports/closure/c15_independent_cleanroom_verifier.md)) | **Clean-Room Python + `python-chess` + Isolated Lean Rebuild** | End-to-end Gate 1 to 4 verification across `C1` to `C14` + `A1` to `A3` + Lean `4.37.1` | **Gate 1 to 4 `PASS` (Hybrid Trust Model):** `45/45` hostile self-tests, `380/380` manifest SHA-256 + `21/21` `C4` checksums, `150+` million replayed plies (`468,453` `cr=0` seeds, `70,500` sealed returns, `1,886,374` `Kk`/`Qq` histories, `75,259` `Kq`/`Qk` sparse exits, `83,242` `K`/`k` certificates, `14,101` `Q`/`q` arrivals, `53,986` `C12` pairs), and `18,943`-position exhaustive reverse-BFS prior-castle exclusion (`0` overlaps) |
| **Official FIDE 2023 Draw Rules (`C14`)** ([`c14_fide75_clock_safe_attack.md`](reports/closure/c14_fide75_clock_safe_attack.md)) | **Lean `4.37.1` (concrete 8x8 & abstract 5-fold) + Exact BFS & Transport (75-move)** | Fivefold repetition + 75-move quiet clock under `V_full` | Concrete 8x8 fivefold-repetition reachability vacuity (`Chess/Rules.lean`: `fide_chess_fideReach_kfold_eq_75only`) and abstract vacuity (`FideEpochVacuity.lean`) proved in Lean 4 + loop erasure; `C14` proves opening quiet distance `<= 29`, same-starter stripping, and unconditional pairing for double-pawn pushes and `N x R` / `N x N` / `R x N` openings; single-pawn openings (such as `1. e3`) remain **OPEN** |

---

## Why Standard Chess Ties: The Chess960 Contrast

Mapping all `960` Chess960 (Fischer Random) starting arrays via **exhaustive C++20 search + Python witness replay** (plus a **Lean 4** turn-reversal lemma on `108` immediate-tie arrays) shows why standard chess (`#518 RNBQKBNR`) achieves universal board-only `W = B` symmetry while nearby variants break it ([`A08`](reports/phase3/a08_astra_chess960_audit_and_expansion.md)):

- **Global `(32, 16)` `W != B` Counterexample (`#65 BNNBRKQR` & `#891 RQKRBNNB`):** Exhaustive closure of all `49,845,260 / 49,845,260` canonical exits (`0` unpaired) proves **`W = 45,402` vs `B = 45,418` inside the `4,872,008`-state rigid base, transferring an exact global difference `W - B = -16` to the full `(32, 16)` layer** (`W_layer = 45,402 + q`, `B_layer = 45,418 + q`, across board-only, `cr=0`-start, and full legal rules, whereas filtering full-rights play for final-mask-zero gives `Delta = 0`, and the global sum over all material layers is separate).
- **Odd-Total `(32, 16, KQkq)` Arrays:** All `10 / 10` odd arrays (`#64/#895` `Delta = -23`; `#397/#760`, `#398/#756`, `#448/#703`, `#493/#568` `Delta = -3` each) are verified across `263,625,535` exits with `104/104` dual residuals replayed in `python-chess`.
- **Complete `960 / 960` Mixed-Scope Phase Map:** `108 / 960` arrays (`QNN`, `NQN`, or `NNQ` back-rank blocks) admit a Lean 4 verified `13`-ply castling-preserving turn reversal giving an immediate universal tie; overall the mixed-scope no-castling parity map splits **`884` even / `76` odd (`476` global `S_0` + `484` restricted cage `D(A)`)**.

---

## Bonus Results: Fortresses, Global Bounds, Censuses, Depth & Defense

### 1. Localized Beyond-Tablebase Fortress Policies ([`certificates/`](certificates/README.md))

Six compact machine-synthesized certificates provide **localized one-sided non-loss defensive policies for Black from explicit White-to-move seeds** (`142,419` states, `856,038` certified transitions, `2,364,051` dual-engine transcript records, `0` leaks, exact SHA-256 agreement between [`astra_independent_verifier.cpp`](certificates/astra_independent_verifier.cpp) and `python-chess 2.1.0`). Lean `4.37.1` proves abstract verifier soundness in [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean), while C++20 and `python-chess` verify the concrete chess JSON certificates (these are localized one-sided defensive policies from explicit seeds, not full tablebase proofs of all 9- or 10-piece positions).

| ID | Material (White vs Black) | White Balance | Size | States | Certified Transitions | Atomic Exits | Signature-Space Ratio |
|---|---|---:|---:|---:|---:|---|---:|
| [`5f`](certificates/cert_5p_kq_krp_f7.json.gz) | `KQ` vs `KRP` (`f7`) | `+3` | 53.3 KiB | 14,110 | 94,935 | 2,977 bare W king | `9.73 x 10^4 x` |
| [`5g`](certificates/cert_5p_kq_krp_g7.json.gz) | `KQ` vs `KRP` (`g7`) | `+3` | 102.7 KiB | 27,610 | 198,563 | 5,344 bare W king | `4.97 x 10^4 x` |
| [`8R`](certificates/cert_8p_kqph5_kr3p.json.gz) | `KQP` vs `KR3P` (>7p Syzygy) | `+2` | 234.8 KiB | 59,174 | 329,214 | 1,010 bare, 25 stale, 25 W mate | `3.08 x 10^8 x` |
| [`9R`](certificates/cert_9p_kqph5_kr4p.json.gz) | `KQP` vs `KR4P` (>8p Syzygy) | `+1` | 94.7 KiB | 23,411 | 125,648 | 1,099 bare, 18 stale | `7.99 x 10^9 x` |
| [`10R`](certificates/cert_10p_chain.json.gz) | `KQP` vs `KR5P` (>8p Syzygy) | `0` | 50.8 KiB | 11,892 | 66,699 | 932 bare, 3 stale | **`1.26 x 10^11 x`** |
| [`9B`](certificates/cert_9p_ocb.json.gz) | `KB3P` vs `KB2P` OCB (>8p Syzygy) | `+1` | 28.4 KiB | 6,222 | 40,979 | **`0` (pure perpetual closed loop)** | `6.01 x 10^10 x` |

### 2. Tightened Global Checkmate Supply Bounds, Exact Censuses, Retrograde Depth & Defense

All global and per-piece-count supply bounds hold under full official FIDE 2023 rules and are stored verbatim in [`data/Updated-Supply-Bounds-Master.csv`](data/Updated-Supply-Bounds-Master.csv), checked by [`data/verify_master_csv.py`](data/verify_master_csv.py) (an exact arithmetic and table-consistency verifier over the constructive and exclusion reports `t08`, `t09`, `t15`, `t16`, `t17`, and `t37`, not a regeneration of every underlying construction).

| Metric (Full Official FIDE Rules) | Prior Baseline | Proved Result | Improvement |
|---|---:|---:|---|
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` | **`306,259,653,983,189,344,787,576,878,163,933`** | **`55.44x`** higher (`612.52e30` combined) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** | **`46.09%`** tighter (`102.83x` global gap collapse) |
| **32-Piece Bounds (per winner)** | `1.46e11` to `1.358e32` | **`24,051,167,947,811,550,012`** to **`14,320,119,883,886,474,086,356,072,489,380`** | **`1.56 billion x`** 32-piece gap collapse |
| **Exact `2K + 6P` Census (per winner)** | `42,907,514` to `81,340,120` | **`81,340,116` EXACT** (`162,680,232` combined) | **100% closed** (`4` infinite-depth dead walls excluded) |
| **Exact 6-Piece Census (per winner)** | `140` inventories (`16,817,042`) | **`330` disjoint exact inventories = `746,606,154`** | **`44.40x`** higher (`175/175` lone-attacker, `260/260` minor+pawn) |
| **Retrograde Depth (`D`, `D_nofile`)** | `11,530 <= D <= 17,698` | **`16,349 <= D <= 17,248`**; **`16,499 <= D_nofile <= 17,249`** | **`85.4%`** gap reduction; exact through `5` pieces |
| **Bounded-Capture Defense** | Draw at Capture `3` (`>= 30` pieces) | **Draw guaranteed at Capture `4` (`>= 29` pieces)** | `11,891,086` opening states + `34,625` fortress states (`0` failures) |

---

## How to Reproduce & Verify

### Reproducibility Scope of This GitHub Checkout

This repository is structured as a **formal-proof, source, verifier, summary-ledger, and SHA-256 audit archive**:

- **Directly runnable standalone inside this GitHub checkout:**
  1. Unified Lean `4.37.1` build + `AxiomCheck.lean` & `AxiomCheckC13.lean` (`61` jobs, `1,302` axiom checks, `34/34` Lean project inputs (`31` source files + `3` configuration files) present & matching).
  2. `C15` clean-room verifier unit-test suite (`45/45` hostile self-tests).
  3. [`data/verify_master_csv.py`](data/verify_master_csv.py) (exact arithmetic & table-consistency verification).
  4. All `6` beyond-Syzygy fortress certificates + `SHA256SUMS` + [`certificates/verify_fortress_cert.py`](certificates/verify_fortress_cert.py) (`142,419` states / `856,038` transitions).
  5. [`clean-room/test_perft.cpp`](clean-room/test_perft.cpp) (standard chess C++20 perft + FIDE edge cases).
  6. [`data/phase3/a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv) (`408` even + `76` odd restricted-cage summary) & `108` Chess960 Class-S return witnesses ([`chess960_witnesses.txt`](tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt)).
  7. `C7`'s `8` repaired no-castling boundary exits ([`open_full_witnesses.tsv`](tracks/closure/c07_cr0_engine_and_shard1/out/open_full_witnesses.tsv)) & `C12`'s `29` displayed appendix witness pairs ([`c12_hostile_board_only_hunter.md`](reports/closure/c12_hostile_board_only_hunter.md)).
- **Omitted from Git for repository size (archived by SHA-256):** Multi-GB binary state tables, full witness dumps, and Phase 5 intermediate inputs (for example `mixed.bin`, `exterior.bin`, `post.bin`, `Kq.bin`, `Qk.bin`, `seeds_full.tsv`, and multi-MB certificate logs) are not stored in Git, so end-to-end regeneration of every binary artifact cannot be run purely from files inside this GitHub checkout alone. Their exact SHA-256 digests are archived in the per-track `SHA256SUMS` manifests, [`evidence.json`](tracks/closure/c15_independent_cleanroom_verifier/evidence.json), and [`turn5_freeze.json`](tracks/closure/c15_independent_cleanroom_verifier/turn5_freeze.json).

For Python chess verification commands below, install `python-chess` first (`pip install chess==2.0.0`). Every command block runs from the repository root (subshells keep your working directory unchanged).

### 1. Build & Audit the Unified Lean `4.37.1` Formal Proofs (Zero Mathlib)

```bash
(cd lean-checkmate && lake clean && lake build && lake env lean Checkmate/AxiomCheck.lean && lake env lean Checkmate/AxiomCheckC13.lean)
```

Verifies all `31` `.lean` files in [`lean-checkmate/`](lean-checkmate/) (`28` library modules + `Checkmate.lean` + `AxiomCheck.lean` + `AxiomCheckC13.lean`, `34/34` Lean project inputs (`31` source files + `3` configuration files), `42,762` lines, `2,894` explicit source declarations [`1,667` `theorem` incl. `99` `@[simp] theorem`, `921` `def`, `136` `abbrev`, `65` `instance`, `56` `inductive`, `49` `structure`], `61/61` Lake jobs) compile with `0` errors, `0` warnings, `0` `sorry`, `0` `native_decide`, and `0` custom axioms across `1,302/1,302` `#print axioms` (`70/70` `Checkmate.Chess.C13.*` choice-free, `board_only_master` using only `propext` and `Quot.sound`).

### 2. Run the `C15` Independent Clean-Room Self-Test Suite (`45/45` Hostile Tests)

```bash
(cd tracks/closure/c15_independent_cleanroom_verifier && python3 -B -m unittest -v test_verify_closure_master)
```

### 3. Verify Master Global Checkmate Supply Bounds (`< 1s`, run without `-O`)

```bash
python3 data/verify_master_csv.py
```

*(Exact arithmetic and table-consistency verifier over the constructive and exclusion reports `t08`, `t09`, `t15`, `t16`, `t17`, and `t37`.)*

### 4. Verify Localized Beyond-Tablebase Fortress Certificates

Requires `pip install chess==2.0.0` (verified with both `python-chess` `2.0.0` and `2.1.0`):

```bash
(cd certificates && shasum -a 256 -c SHA256SUMS && python3 verify_fortress_cert.py cert_10p_chain.json.gz && python3 verify_fortress_cert.py cert_9p_ocb.json.gz)
```

### 5. Run Clean-Room Standard Chess C++20 Perft & FIDE Edge-Case Tests

```bash
clang++ -std=c++20 -O3 -UNDEBUG clean-room/test_perft.cpp -o /tmp/test_perft && /tmp/test_perft
```

### 6. Inspect Chess960 Verification Artifacts & Witnesses

- Complete `960 / 960` mixed-scope audit (`#65`/`#891` global `(32, 16)` `W - B = -16`, `10/10` odd `KQkq` arrays, `476` global `S_0` + `484` restricted cage `D(A)`): [`reports/phase3/a08_astra_chess960_audit_and_expansion.md`](reports/phase3/a08_astra_chess960_audit_and_expansion.md).
- Restricted-cage `484`-array parity summary (`408` even + `76` odd): [`data/phase3/a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv).
- All `108` Class-S 13-ply return witnesses (also kernel-verified in [`Chess960Parity.lean`](lean-checkmate/Checkmate/Chess960Parity.lean#L2921)): [`tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt`](tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt).
- *(Historical note: [`tracks/universal_wb/p4_vampire_and_960/chess960_classification.json`](tracks/universal_wb/p4_vampire_and_960/chess960_classification.json) preserves the earlier Wave-4 `108/394/458` taxonomy superseded by `A08`.)*

---

## Repository Map

- [`README.md`](README.md): First-principles overview, main theorems, hybrid trust boundary, and reproduction guide
- [`UNIVERSAL_WB_THEOREM.md`](UNIVERSAL_WB_THEOREM.md): Complete technical synthesis of board-only `W = B` closure, castling reduction, full-state `V_leg`, FIDE 2023 draw rules, and Chess960
- [`VAMPIRE_PARITY_REPORT.md`](VAMPIRE_PARITY_REPORT.md): Full-state checkmate vampires, odd castling-locked imbalances, exact `9/16` closed Buchanan clans, and parity analysis
- [`MASTER_EXECUTIVE_REPORT.md`](MASTER_EXECUTIVE_REPORT.md): Master technical ledger covering every theorem, closure track (`C1` to `C15`), census, bound, and independent audit verdict
- [`lean-checkmate/`](lean-checkmate/): Unified pure-core Lean `4.37.1` formalization (`31` `.lean` files, `28` library modules, `42,762` lines, `2,894` explicit source declarations, zero Mathlib), including [`BoardOnlyMasterReduction.lean`](lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean), [`V9Strippers.lean`](lean-checkmate/Checkmate/V9Strippers.lean), [`Trajectory.lean`](lean-checkmate/Checkmate/Trajectory.lean), [`Reach.lean`](lean-checkmate/Checkmate/Reach.lean), [`Branches.lean`](lean-checkmate/Checkmate/Branches.lean), [`Cage.lean`](lean-checkmate/Checkmate/Cage.lean), [`CageDefense.lean`](lean-checkmate/Checkmate/CageDefense.lean), [`CageExitCutset.lean`](lean-checkmate/Checkmate/CageExitCutset.lean), [`Chess/Rules.lean`](lean-checkmate/Checkmate/Chess/Rules.lean), [`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean), [`FideValueVacuity.lean`](lean-checkmate/Checkmate/FideValueVacuity.lean), [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean), [`AxiomCheck.lean`](lean-checkmate/Checkmate/AxiomCheck.lean), and [`AxiomCheckC13.lean`](lean-checkmate/Checkmate/AxiomCheckC13.lean)
- [`reports/closure/`](reports/closure/README.md): Finalized closure reports `C1` to `C15` and the authoritative `C15` Gate 1 to 4 `PASS` verdict
- [`reports/phase3/`](reports/phase3/README.md): Byte-for-byte preserved Phase 3 cold audits `A01` to `A10` (retaining `A03`'s pinned SHA-256) with post-Phase-3 closure index
- [`tracks/closure/`](tracks/closure/README.md): Source, verifier, summary-ledger, and SHA-256 audit archive for closure tracks `C1` to `C15` (`C15` clean-room verifier suite, C++20/Python sources, summary ledgers, and `SHA256SUMS` manifests)
- [`certificates/`](certificates/): All `6` dual-engine certified localized beyond-tablebase fortress policies (`5` to `10` pieces), `SHA256SUMS`, and standalone verifiers
- [`clean-room/`](clean-room/): Zero-dependency C++20 FIDE chess engine ([`clean_chess.hpp`](clean-room/clean_chess.hpp)) and perft calibration suite ([`test_perft.cpp`](clean-room/test_perft.cpp))
- [`data/`](data/): Arbitrary-precision bounds tables ([`Updated-Supply-Bounds-Master.csv`](data/Updated-Supply-Bounds-Master.csv), [`Baseline-Supply-Bounds.csv`](data/Baseline-Supply-Bounds.csv)), Phase 3 summary tables, and exact arithmetic/consistency verifier ([`verify_master_csv.py`](data/verify_master_csv.py))
- [`reports/`](reports/): Mathematical manuscripts, literature review ([`prior_art.md`](reports/prior_art.md)), Phase 3 / Phase 4 audits, and closure reports (`reports/closure/`)
- [`tracks/`](tracks/): Source code, witness files, summary ledgers, and SHA-256 checksums across all campaigns

*Literature & Attribution: The checkmate vampire and parity questions trace to Andrew Buchanan ("Laska") and Miguel Ambrona (*Vampires in Chess* I to V), with the parity challenge brought to our attention by Elliot Glazer; maximum game-length and retrograde bounds build on Junyeop Yim (`arXiv:2608.14762`), Francois Labelle, Tom Murphy VII, John Tromp, and the upstream `checkmate-research` archive. Full attribution is documented in [`reports/prior_art.md`](reports/prior_art.md).*
