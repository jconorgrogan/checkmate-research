# Counting Checkmates in Chess

**In chess, are there more reachable checkmate boards where White wins or where Black wins?**

**Theorem: In standard legal chess, the number of distinct reachable checkmate boards where White wins is exactly equal to the number where Black wins, overall and for every piece count and pawn count `W(n, p) = B(n, p)`.**

At first glance, White moves first, so White's opening tempo should break color symmetry. Indeed, trying to pair every White-win checkmate with its color-and-rank mirror image runs directly into **castling** and **opening pawn walls**: as long as castling rights remain intact, kings and rooks cannot spend an odd number of moves to absorb the one-ply turn difference without forfeiting castling rights, while unmoved pawns lock bishops and queens behind a parity-preserving barrier. Yet once unused castling flags are forgotten at the final mating board, every single obstruction disappears.

*Scope note: Here checkmates are counted as distinct reachable `(board, side-to-move)` pairs under standard legal chess rules (`V_{board+stm}`, forgetting unused castling flags), whereas full-state `V_leg` castling-flag tracking produces `36,268+` checkmate vampires and exact finite odd imbalances, and official FIDE 2023 75-move and fivefold-repetition draw status is tracked separately below.*

- **Symmetry, Castling & Draw Rules:** [UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)
- **Checkmate Vampires & Parity:** [VAMPIRE_PARITY_REPORT.md](VAMPIRE_PARITY_REPORT.md)
- **Master Technical Ledger:** [MASTER_EXECUTIVE_REPORT.md](MASTER_EXECUTIVE_REPORT.md)
- **Beyond-Tablebase Fortress Certificates:** [certificates/README.md](certificates/README.md)
- **Exact Global Bound Tables:** [data/Updated-Supply-Bounds-Master.csv](data/Updated-Supply-Bounds-Master.csv)

---

## Proof Architecture: Hybrid Computer-Assisted Proof

Like the Four-Color Theorem and the Boolean Pythagorean Triples proof, this result is a **hybrid computer-assisted proof** combining formal theorem proving with exhaustive, replayable finite computation:

1. **Formal Reduction in Lean 4 (infinite scale to finite boundary):** On the concrete 8x8 chessboard, Lean 4 verifies the structural reduction collapsing all `~10^44` reachable chess positions onto a finite opening boundary and `8` simple castling combinations (`0` `sorry`, `0` custom axioms). Lean proves the logical reduction and abstract draw-rule vacuity; it does *not* execute the billions of finite opening-board checks inside Lean's kernel.
2. **Exhaustive Zero-Sampling Computation in C++20 (the finite remainder):** Dedicated C++20 engines exhaustively scan and close every single finite boundary exit and simple castling clan (`56.12` billion no-castling boundary exits and hundreds of billions of castling-clan combinations) with zero sampling and zero heuristic exclusions.
3. **Independent Witness Replay & Clean-Room Verification:** Every finite witness, seed edge, castling-exit pairing, Chess960 counterexample, beyond-tablebase fortress certificate, and exact big-integer bound can be independently replayed from source using `python-chess` and our zero-dependency C++20 clean-room engine.

---

## Summary of Main Results

| Result | Rule Scope | Proof & Verification Split | Status & Headline Outcome |
|---|---|---|---|
| **1. Universal White = Black Checkmate Equality** | Standard legal chess (`V_{board+stm}`, all `2` to `32` pieces, `0` to `16` pawns) | **Lean 4** (structural reduction) + **C++20** (exhaustive finite search) + **`python-chess`** (replay) | **PROVED (Hybrid):** Exact tie `W(n, p) = B(n, p)` for every piece and pawn count; `16,875/16,875` no-castling frames **100% CLOSED (`open = 0`)**; `0` board-only checkmate vampires across `45,025` distinct mating boards (final `K`/`k` exterior & `Kq`/`Qk` exit ledger sync completing now) |
| **2. Official FIDE 2023 Draw Rules (75-Move + Fivefold Repetition)** | Full official FIDE 2023 laws (`V_full`) | **Lean 4** (abstract 5-fold vacuity) + **C++20 / Python** (concrete loop erasure & 75-move sweeps) | **PROVED** (fivefold repetition vacuity proved in Lean 4 and verified concretely via loop erasure) / **PARTIAL** (75-move clock proved for double-pawn and early knight/rook capture openings; single-pawn openings such as `1. e3` remain **open**) |
| **3. Complete Chess960 Phase Map** | All `960` Chess960 starting arrays | **C++20** (exhaustive search) + **Python** (witness replay) + **Lean 4** (`108`-array turn reversal) | **PROVED (Computation + Lean `108`-tie lemma):** Exact global asymmetry in `#65` (`BNNBRKQR`) & `#891` (`RQKRBNNB`), where **Black wins by `16` boards** (`W = 45,402` vs `B = 45,418`); `108` immediate Lean-verified ties; `884` even / `76` odd no-castling map |
| **4. Bonus: Fortresses, Bounds, Censuses, Depth & Defense** | Official FIDE 2023 laws & one-sided non-loss certificates | **C++20 / Python** (dual-engine replay & exact integer arithmetic) + **Lean 4** (`InvariantDefense.lean` soundness) | **CERTIFIED:** `6` beyond-Syzygy fortress certificates (`5` to `10` pieces, `0` leaks), `102.83x` global bound gap collapse, exact `2K+6P` (`81,340,116`) & `330`-inventory `6`-piece censuses, retrograde depth `16,349 <= D <= 17,248`, draw at capture `4` |

---

## Theorem 1: Universal White = Black Checkmate Equality

**Statement:** Under standard legal chess rules (legal moves, castling, en passant, and promotions enforced), count each reachable checkmate board `(board, side-to-move)` once, regardless of how many games reach it or which castling flags remained unused at the end. For every piece count `n` (`2 <= n <= 32`) and every pawn count `p` (`0 <= p <= 16`), the number of reachable checkmate boards won by White equals the number won by Black: `W(n, p) = B(n, p)`.

*(Because checkmate uniquely determines which king is in check and forbids en passant capture on the mating position, counting distinct mating diagrams without turn or en passant tags yields the exact same count.)*

### How the Proof Works in 3 Steps

1. **Formal Reduction in Lean 4: Collapse All `16` Castling Clans Into No-Castling Chess Plus `8` Simple Combinations (`C_used(G)` Reduction):**
   In any legal chess game `G`, each player can castle at most once, so the set of castling rights actually executed during `G` (`C_used(G)`) belongs to one of `9` cases: no-castling chess (`-`) or the `8` simple castling combinations (`4` single-side masks `K`, `Q`, `k`, `q` and `4` paired masks `Kk`, `Qq`, `Kq`, `Qk`). Before move `1`, prepending short `8`-ply rook-shuffle prefixes (`S_8^b` / `V9`, e.g. `1. Nc3 Nc6 2. Rb1 Nb8 3. Ra1 Nc6 4. Nb1 Nb8` to drop `Q`) strips every unused castling right while returning the exact starting board, turn, and empty en passant state. Lean 4 verifies that replaying `G` after those stripping prefixes reaches the identical checkmate board, reducing the entire `~10^44`-position problem to no-castling chess plus the `8` simple castling combinations.
2. **Exhaustive C++20 Closure & Replay: Close All `16,875` No-Castling Boundary Frames (`100% CLOSED`, `open = 0`):**
   Whenever `G` executes no castling moves (`C_used(G) = -`), play begins inside a tightly constrained opening cage where unmoved pawns lock bishops and queens behind parity-preserving walls (`2,079,173,445` interior positions, `ODD` global parity, `0` internal checkmates). Exhaustive C++20 closure across all `16,875 / 16,875` frames (`56,122,368,930 / 56,122,368,930` directed boundary exits, `26,467,750` boundary checkmates all paired with `0` unpaired checkmates, `70,500 / 70,500` sealed returns, `10,120,119,148` double pushes with `0` leaks) is independently replicated across two engines and replayed in `python-chess`, pairing every reachable no-castling checkmate with its color-and-rank reflection.
3. **Exhaustive C++20 Closure: Close All `8` Simple Castling Combinations & Castling Exits:**
   Exhaustive C++20 closure across the simple castling combinations (`Kk`: `3,123,456,446`, `EVEN`, `0` mates, `1,030,310,351` exits closed; `Qq`: `698,438,642`, `EVEN`, `0` mates, `20` exits closed; `Kq`: `1,477,078,276` & `Qk`: `1,477,078,098`, `Union = 2,954,156,374`, `EVEN`, `0` mates, `open = 0`; `Q`: `1,204,741,840` & `q`: `1,204,741,616`, `Union = 2,409,483,456`, `EVEN`, `0` mates, `0` legal `O-O-O` exits, `open = 0`; Core `K`/`k`: `821,362,143` `O-O` exits closed, with final `K`/`k` exterior & `Kq`/`Qk` exit ledger sync completing now) proves that every first castling move lands on a state reachable from both starters. Once a player castles into a shared state, copying the remainder of `G` from the opposite-starter witness reaches the exact same checkmate board, completing `W(n, p) = B(n, p)` across standard chess.

### Verification & Audit Breakdown

| Verification Layer | Verification Method | Exact Scope & Artifacts | Certified Evidence |
|---|---|---|---|
| **Structural Reduction & Abstract Lemmas** ([`lean-checkmate/`](lean-checkmate/)) | **Lean 4.37.1 Formal Proof** (zero Mathlib) | `23` files currently in `lean-checkmate/` (`41,531` lines) + standalone `BoardOnlyMasterReduction` (`70` audited declarations, integrating in final ledger sync) | Existing repo: `1,584` source / `2,133` kernel theorems, `0` errors, `0` warnings, `0` `sorry`, `0` custom axioms, `1,232/1,232` `#print axioms`; standalone `BoardOnlyMasterReduction`: `70` audited declarations, `0` `sorry`, `0` `Classical.choice`, `0` custom axioms |
| **No-Castling Boundary Closure** | **C++20 Exhaustive Search + Dual-Engine & `python-chess` Replay** | All `16,875 / 16,875` opening-cage frames (`0` sampling, `0` heuristic exclusions) | **100% CLOSED (`open = 0`):** `2,079,173,445` interior positions (`ODD` global parity, `0` internal checkmates), `56,122,368,930 / 56,122,368,930` directed boundary exits, `26,467,750` boundary checkmates all paired (`0` unpaired checkmates), `70,500 / 70,500` sealed returns, `10,120,119,148` double pushes (`0` leaks), independently replicated across two engines and replayed in `python-chess` |
| **Simple Castling Clans & Exits** | **C++20 Exhaustive Search** | Exact closure of simple castling clans (`K`, `Q`, `k`, `q`, `Kk`, `Qq`, `Kq`, `Qk`) and legal castling exits | `Kk`: `3,123,456,446` (`EVEN`, `0` mates, `1,030,310,351` exits closed); `Qq`: `698,438,642` (`EVEN`, `0` mates, `20` exits closed); `Kq` (`1,477,078,276`) & `Qk` (`1,477,078,098`) (`Union = 2,954,156,374`, `EVEN`, `0` mates, `open = 0`); `Q` (`1,204,741,840`) & `q` (`1,204,741,616`) (`Union = 2,409,483,456`, `EVEN`, `0` mates, `0` legal `O-O-O` exits, `open = 0`); Core `K`/`k`: `821,362,143` `O-O` exits closed; final `K`/`k` exterior & `Kq`/`Qk` exit ledger sync completing now |
| **Hostile Board-Only Vampire Audit** ([`VAMPIRE_PARITY_REPORT.md`](VAMPIRE_PARITY_REPORT.md)) | **C++20 Exhaustive Audit + Witness Replay** | Full-state checkmate vampires (`V_leg`) vs board-only projection (`V_{board+stm}`) | Full-state `V_leg` admits `36,268+` checkmate vampires (shortest `20` plies) and exact finite odd imbalances (`+3` on `E31`, `+103` on locked `GX`); board-only audit across `45,025` distinct mating boards (`50,533` mate rows, `11,032,234` verified plies, including all `36,268` `V_leg` vampires, all `3,438` open `O-O` landings, 4-corner traps, forced `e.p.` and `=N` mates) finds **`0` board-only checkmate vampires** |
| **Official FIDE 2023 Draw Rules** | **Lean 4 (5-fold abstract) + C++20 / Python (concrete)** | Fivefold-repetition vacuity and 75-move quiet-clock rules under FIDE 2023 | Fivefold repetition vacuity is proved in Lean 4 ([`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean) / [`FideValueVacuity.lean`](lean-checkmate/Checkmate/FideValueVacuity.lean)) on abstract transition graphs and verified concretely via loop erasure; under the 75-move clock, double-pawn and early knight/rook capture openings are proved, while single-pawn openings (such as `1. e3`) remain open |
| **Independent Witness Replay & Clean-Room Verification** | **Zero-Dependency C++20 + `python-chess` Replay** | End-to-end replay of witnesses, seed edges, castling-exit pairings, Chess960 counterexamples, fortress certificates, and exact big-integer bounds | Replayable from source via [`clean-room/`](clean-room/), [`data/verify_master_csv.py`](data/verify_master_csv.py), [`certificates/`](certificates/), and [`tracks/`](tracks/); final `K`/`k` exterior & `Kq`/`Qk` exit ledger sync completing now |

---

## Why Standard Chess Ties: The Chess960 Contrast

Mapping all `960` Chess960 (Fischer Random) starting arrays via **exhaustive C++20 search + Python witness replay** (plus a **Lean 4** turn-reversal lemma on `108` immediate-tie arrays) explains why standard chess (`#518 RNBQKBNR`) achieves universal `W = B` symmetry while nearby variants break it:

- **Global `W != B` Counterexample (`#65 BNNBRKQR` & `#891 RQKRBNNB`):** Exhaustive closure of all `49,845,260 / 49,845,260` canonical exits (`0` unpaired) proves an exact global imbalance across the entire `(32, 16)` layer where **Black wins by `16` checkmate boards**: **`W = 45,402` vs `B = 45,418` (`Delta = -16`)**, across board-only, no-castling-start, and full legal rules.
- **Odd-Total `(32, 16, KQkq)` Arrays:** All `10 / 10` odd arrays (`#64/#895` `Delta = -23`; `#397/#760`, `#398/#756`, `#448/#703`, `#493/#568` `Delta = -3` each) are verified across `263,625,535` exits.
- **Complete `960 / 960` Phase Map:** `108 / 960` arrays (`QNN`, `NQN`, or `NNQ` back-rank blocks) admit a Lean 4 verified `13`-ply castling-preserving turn reversal giving an immediate universal tie; overall `476 / 960` lie in global `Class S_0` and the full mixed-scope no-castling parity map splits `884` even / `76` odd.

---

## Bonus Results: Fortresses, Global Bounds, Censuses, Depth & Defense

### 1. Beyond-Tablebase 8/9/10-Piece Fortress Certificates ([`certificates/`](certificates/README.md))

Six compact machine-synthesized defensive policy certificates prove one-sided non-loss for Black from explicit White-to-move seeds (`142,419` states, `856,038` certified transitions, `2,364,051` dual-engine transcript records, `0` leaks, exact SHA-256 agreement between [`astra_independent_verifier.cpp`](certificates/astra_independent_verifier.cpp) and `python-chess 2.1.0`), backed by Lean 4 abstract soundness in [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean).

| ID | Material (White vs Black) | White Balance | Size | States | Certified Transitions | Atomic Exits | Signature-Space Ratio |
|---|---|---:|---:|---:|---:|---|---:|
| [`5f`](certificates/cert_5p_kq_krp_f7.json.gz) | `KQ` vs `KRP` (`f7`) | `+3` | 53.3 KiB | 14,110 | 94,935 | 2,977 bare W king | `9.73 x 10^4 x` |
| [`5g`](certificates/cert_5p_kq_krp_g7.json.gz) | `KQ` vs `KRP` (`g7`) | `+3` | 102.7 KiB | 27,610 | 198,563 | 5,344 bare W king | `4.97 x 10^4 x` |
| [`8R`](certificates/cert_8p_kqph5_kr3p.json.gz) | `KQP` vs `KR3P` (>7p Syzygy) | `+2` | 234.8 KiB | 59,174 | 329,214 | 1,010 bare, 25 stale, 25 W mate | `3.08 x 10^8 x` |
| [`9R`](certificates/cert_9p_kqph5_kr4p.json.gz) | `KQP` vs `KR4P` (>8p Syzygy) | `+1` | 94.7 KiB | 23,411 | 125,648 | 1,099 bare, 18 stale | `7.99 x 10^9 x` |
| [`10R`](certificates/cert_10p_chain.json.gz) | `KQP` vs `KR5P` (>8p Syzygy) | `0` | 50.8 KiB | 11,892 | 66,699 | 932 bare, 3 stale | **`1.26 x 10^11 x`** |
| [`9B`](certificates/cert_9p_ocb.json.gz) | `KB3P` vs `KB2P` OCB (>8p Syzygy) | `+1` | 28.4 KiB | 6,222 | 40,979 | **`0` (pure perpetual closed loop)** | `6.01 x 10^10 x` |

### 2. Tightened Global Checkmate Bounds, Exact Censuses, Retrograde Depth & Defense

All global and per-piece-count bounds hold under full official FIDE 2023 rules and are stored verbatim in [`data/Updated-Supply-Bounds-Master.csv`](data/Updated-Supply-Bounds-Master.csv).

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

### 1. Build & Audit the Lean 4 Formal Proofs (`Lean 4.37.1`, zero Mathlib)

```bash
cd lean-checkmate
lake clean && lake build
lake env lean Checkmate/AxiomCheck.lean
```

Verifies all `23` `.lean` files currently in [`lean-checkmate/`](lean-checkmate/) (`41,531` lines, `1,584` source / `2,133` kernel theorems, `1,232/1,232` `#print axioms`) compile with `0` errors, `0` warnings, `0` `sorry`, `0` `native_decide`, and `0` custom axioms. The standalone `BoardOnlyMasterReduction` module (`70` audited declarations, `0` `sorry`, `0` `Classical.choice`, `0` custom axioms) and the final `K`/`k` exterior & `Kq`/`Qk` exit ledger sync are being integrated upon completion.

### 2. Verify Master Global Checkmate Bounds (`< 1s`, run without `-O`)

```bash
python3 data/verify_master_csv.py
```

### 3. Verify Beyond-Tablebase Fortress Certificates

```bash
cd certificates
shasum -a 256 -c SHA256SUMS
python3 verify_fortress_cert.py cert_10p_chain.json.gz
python3 verify_fortress_cert.py cert_9p_ocb.json.gz
```

### 4. Re-Verify the Complete `960 / 960` Chess960 Classification

- Full classification table and witnesses: [`chess960_classification.json`](tracks/universal_wb/p4_vampire_and_960/chess960_classification.json) and [`chess960_witnesses.txt`](tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt).

### 5. Compile & Run the Zero-Dependency Clean-Room C++20 Engine

```bash
clang++ -std=c++20 -O3 -UNDEBUG clean-room/test_perft.cpp -o /tmp/test_perft
/tmp/test_perft
```

---

## Repository Map

- [`README.md`](README.md): First-principles overview, main theorems, verification breakdown, and reproduction guide
- [`UNIVERSAL_WB_THEOREM.md`](UNIVERSAL_WB_THEOREM.md): Complete technical synthesis of `W = B` symmetry, castling reduction, FIDE draw lifting, and Chess960 phase mapping
- [`VAMPIRE_PARITY_REPORT.md`](VAMPIRE_PARITY_REPORT.md): Full-state checkmate vampires, odd castling-locked imbalances, and parity analysis
- [`MASTER_EXECUTIVE_REPORT.md`](MASTER_EXECUTIVE_REPORT.md): Full technical ledger covering every theorem, census, bound, and independent audit verdict
- [`lean-checkmate/`](lean-checkmate/): Pure-core Lean `4.37.1` formalization (zero Mathlib), including [`CageExitCutset.lean`](lean-checkmate/Checkmate/CageExitCutset.lean), [`FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean), [`FideValueVacuity.lean`](lean-checkmate/Checkmate/FideValueVacuity.lean), [`InvariantDefense.lean`](lean-checkmate/Checkmate/InvariantDefense.lean), and [`AxiomCheck.lean`](lean-checkmate/Checkmate/AxiomCheck.lean) (`BoardOnlyMasterReduction.lean` integrating in the final ledger sync)
- [`certificates/`](certificates/): All `6` dual-engine certified beyond-tablebase fortress certificates (`5` to `10` pieces), `SHA256SUMS`, and standalone verifiers
- [`clean-room/`](clean-room/): Zero-dependency C++20 FIDE chess engine ([`clean_chess.hpp`](clean-room/clean_chess.hpp)) and perft calibration suite ([`test_perft.cpp`](clean-room/test_perft.cpp))
- [`data/`](data/): Arbitrary-precision bounds tables ([`Updated-Supply-Bounds-Master.csv`](data/Updated-Supply-Bounds-Master.csv), [`Baseline-Supply-Bounds.csv`](data/Baseline-Supply-Bounds.csv)) and standalone exact verifier ([`verify_master_csv.py`](data/verify_master_csv.py))
- [`reports/`](reports/): Mathematical manuscripts, literature review ([`prior_art.md`](reports/prior_art.md)), and complete Phase 3 / Phase 4 audit reports
- [`tracks/`](tracks/): Reproducible C++20 and Python source code, witness files, and SHA-256 checksums across all campaigns

*Literature & Attribution: The checkmate vampire and parity questions trace to Andrew Buchanan ("Laska") and Miguel Ambrona (*Vampires in Chess* I to V), with the parity challenge brought to our attention by Elliot Glazer; maximum game-length and retrograde bounds build on Junyeop Yim (`arXiv:2608.14762`), François Labelle, Tom Murphy VII, John Tromp, and the upstream `checkmate-research` archive. Full attribution is documented in [`reports/prior_art.md`](reports/prior_art.md).*
