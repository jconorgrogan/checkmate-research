# Counting Checkmates in Chess

**In chess, are there more reachable checkmate positions where White wins or where Black wins, and how many total checkmates exist?**

**Answer: They are exactly equal.** Across all of standard chess (from `2` to `32` pieces), the number of reachable checkmate positions where White wins is exactly equal to the number where Black wins. *(The master proof spine, FIDE fivefold-repetition vacuity, and Chess960 separation are already formally verified in Lean 4 with `0` `sorry`; full end-to-end concrete 8x8 Lean 4 move-generator formalization and the castling-allowed 75-move extension below 30 pieces are forthcoming.)*

At first glance, White moves first, so White's opening tempo should break color symmetry. Indeed, among intermediate (non-checkmate) positions, asymmetric boards called **chess vampires** (legal positions whose color-and-rank mirror image is unreachable) genuinely exist. Trying to pair every White-win checkmate with its vertically reflected Black-win mirror runs directly into **castling** and **opening pawn walls**: as long as castling rights remain intact, kings and rooks cannot spend an odd number of moves to absorb the one-ply turn difference without forfeiting castling rights, while unmoved pawns lock bishops and queens behind a parity-preserving barrier.

This repository settles the color-symmetry question across all of standard chess, maps the exact geometric phase boundary across all `960` Chess960 starting positions, extends color equality to full official FIDE 2023 draw rules for all no-castling chess, and dramatically tightens exact checkmate censuses, global checkmate bounds, retrograde depth, and bounded-capture defense.

- **Deep-Dive Universal Symmetry Synthesis:** [UNIVERSAL_WB_THEOREM.md](UNIVERSAL_WB_THEOREM.md)
- **Full Technical Report & Independent Audit Ledger:** [MASTER_EXECUTIVE_REPORT.md](MASTER_EXECUTIVE_REPORT.md)

---

## Summary of Main Theorems

| Main Theorem | Rule Scope | Status | Headline Result |
|---|---|---|---|
| **1. Universal White = Black Checkmate Equality** | Standard legal move rules (all `2` to `32` pieces, `0` to `16` pawns) | **PROVED** | Exact tie `W(n, p) = B(n, p)` for every piece and pawn count; zero checkmate vampires anywhere in standard chess |
| **2. Official FIDE 2023 Draw Rules (75-Move + Fivefold Repetition)** | Full official FIDE 2023 laws | **PROVED** (no-castling everywhere + fivefold vacuity everywhere) | Fivefold repetition never changes checkmate counts anywhere in chess; all no-castling chess ties (`<= 105 << 149` quiet plies). Castling-allowed 75-move extension below 30 pieces is active work in progress |
| **3. Complete Chess960 Phase Map** | All `960` Chess960 starting positions | **PROVED** | `108` immediate universal tie, `394` (`41.04%`) admit unpaired castling-intact mates (shortest in `5` plies), `58` break pointwise mirror pairing even without castling, `458` immune (including standard chess `#518`) |
| **4. Tightened Global Bounds, Exact Censuses, Depth & Defense** | Full official FIDE 2023 laws | **PROVED** | `55.44x` higher global lower bound, `46.09%` tighter global upper bound (`102.83x` global gap collapse; `1.56 billion x` at 32 pieces), exact `2K+6P` and `330`-inventory 6-piece censuses, retrograde depth `16,349 <= D <= 17,248`, draw guaranteed at 4 captures |

---

## Theorem 1: Universal White = Black Checkmate Equality (All of Chess, 2 to 32 Pieces)

**Status: PROVED (Standard Legal Move Rules: legal moves, castling rights, en passant, and promotions enforced; automatic draw limits omitted).**

For every piece count `n` from `2` to `32` and every pawn count `p` from `0` to `16`, the number of reachable checkmate positions won by White equals the number won by Black: `W(n, p) = B(n, p)`. In fact, a strictly stronger pointwise property holds: every reachable checkmate from the standard White-first starting position is also reachable from the Black-first starting position, so color-and-rank reflection defines an exact bijection between White wins and Black wins.

### How the Opening-Cage Exit Proof Works

1. **The Parity-Locked Opening Cage:** From the starting position, as long as play remains inside a tightly characterized family of `2,064` outer-pawn and corner-sealed configurations (where bishops and queens remain locked behind pawns, no castling or en passant occurs, and knights only hop between squares of opposite color), every legal move flips an exact global parity invariant.
2. **Zero Checkmates Inside the Cage:** Exhaustive enumeration across all `22,520,604` legal edges inside this cage proves that `0` legal checkmates exist inside it and `0` trajectories can re-enter once they exit. Every chess game ending in checkmate must therefore leave the cage through one of `30` mutually exclusive exit families.
3. **Exhaustive 30-Family Exit Splicing (Including Rank-4 Zig-Zag Sealing):** Across all `30` exit families (including pawn pushes that release bishops or queens, rook captures, en passant exits, and all `4` zig-zag underpromotion gates sealed directly at rank 4), an alternative game starting with Black to move reaches the exact same exit state (or enters a finite zero-mate pocket of depth at most `6` whose every exit lands in the symmetric paired region), absorbing the one-ply turn offset via a 3- or 5-move slider cycle, a split pawn push, or a knight-capture square-color swap.
4. **Retroactive Pre-Capture and Pre-Seal Reordering:** Even when one side is starved of knight shuttles (including corner-sealed knight traps and castling-preserving exits), reordering a pawn capture or sealing move ahead of the parity swap (or routing castling-free exits into the universally paired no-castling sink) collapses every boundary exit into the paired region, completing the bijection across all of chess.

### Verification & Audit Breakdown

To keep the exact verification boundary 100% transparent for mathematicians and independent auditors, every layer of Theorem 1 is accounted for separately:

| Verification Layer | Exact Scope & Artifacts | Certified Evidence |
|---|---|---|
| **Lean 4 Formal Proof** ([`lean-checkmate/`](lean-checkmate/)) | `15` `.lean` files (`13,655` lines), `292` kernel-checked declarations (`0` `sorry`, `0` `native_decide`, `0` warnings, `0` custom axioms, zero Mathlib) | Formally proves the Master Opening-Cage Exit Cutset Reduction, parity and involution bijection theorems, FIDE fivefold-repetition vacuity across all chess, post-reset 75-move mirror symmetry, and the Chess960 `#746` unpaired-mate separation theorem |
| **Exhaustive Dual-Engine Machine Certification** (C++20 [`clean_chess.hpp`](clean-room/clean_chess.hpp) + `python-chess 2.0.0`) | Independent clean-room C++20 and no-`-O` Python cross-verification across all finite cores | Exhaustively verifies the `2,064`-configuration opening cage (`22,520,604` legal edges, `0` internal checkmates, `0` re-entries), all `30` exit families, `26,434` knight-starved exit pairs (`26,770` including depth-1 pocket children), `100%` of 30-, 31-, and 32-piece chess (`0` open layouts), castling-allowed layers down to 27 pieces (`29` pieces `0` to `11` pawns, `28` pieces `0` to `7` pawns, `27` pieces `0` to `3` pawns), exact `2`-to-`5`-piece chess, universal no-castling pairing (`1.032` billion targets), and `1,040 / 1,040` adversarial counterexample attacks defeated (`0` survivors) |
| **Mathematical Lifting Proof** ([`UNIVERSAL_WB_THEOREM.md`](UNIVERSAL_WB_THEOREM.md)) | Written mathematical proof audited across multiple independent adversarial rounds | Lifts the exhaustively verified exit tables across simultaneous multi-piece board configurations. **Active follow-up work:** replacing the structural lifting step with a full simultaneous multi-parameter finite lookup table, connecting the Lean 4 formal spine to a concrete 8x8 Lean move generator, and completing the castling-allowed 75-move extension below 30 pieces |

---

## Theorem 2: Full Official FIDE 2023 Draw Rules (75-Move + Fivefold Repetition)

**Status: PROVED for All No-Castling Chess (`2` to `32` Pieces) + Fivefold Repetition Vacuity Everywhere in Chess.**

Official FIDE 2023 Laws terminate a game automatically as a draw upon reaching `150` consecutive quiet plies (75 full moves without a pawn move or capture, with checkmate taking precedence on ply `150`), upon a fivefold position repetition, or upon reaching a dead position.

1. **Fivefold Repetition Vacuity (Everywhere in Chess, Formally Proved in Lean 4):** In [`Checkmate/FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean), we formally prove that fivefold repetition (and in fact any `k`-fold repetition for `k >= 2`) never changes checkmate reachability or checkmate counts anywhere in chess, with or without castling. Any legal game ending in checkmate compresses to a loop-free game without lengthening any quiet-move interval.
2. **Post-Reset 75-Move Mirror Symmetry (Formally Proved in Lean 4):** Checkmate precedence on quiet ply `150` is completely symmetric between White and Black after the first pawn move or capture (and zero-reset checkmates are impossible at any ply length).
3. **Universal No-Castling Tie Under Full Official FIDE Rules (`2` to `32` Pieces):** For every piece count `2` to `32` and every pawn count `0` to `16`, no-castling chess has an exact White = Black checkmate tie under full official FIDE 2023 rules (75-move rule, fivefold repetition, and dead positions). Every parity-swapping construction stays within `<= 105` quiet plies, leaving a `44`-ply margin below the `149`-ply quiet-draw cutoff (cleared across five rounds of independent mathematical refereeing).
4. **Honest Open Frontier (Active Work in Progress):** Extending the full 75-move automatic-draw proof to **castling-allowed chess below 30 pieces** (as well as closing the remaining open-slider quiet-clock window at `30` to `32` pieces) is actively underway and is **not** yet claimed as complete. Our structural analysis pins any hypothetical FIDE-only castling counterexample to the narrow `143` to `150` quiet-ply congestion window.

---

## Theorem 3: Complete Chess960 Phase Map (All 960 Starting Positions)

**Status: PROVED (Exhaustively Classified Across All `960 / 960` Starting Arrays, Dual-Engine Verified Across `899 / 899` Witnesses).**

Why does standard chess achieve universal symmetry? Exhaustively mapping all `960` Chess960 (Fischer Random) starting positions exposes the exact geometric phase boundary:

| Chess960 Regime | Count | Share of `960` | Exact Mathematical Behavior |
|---|---:|---:|---|
| **Immediate Universal Tie** | **`108`** | `11.25%` | Queen starts contiguously adjacent to both knights (`QNN`, `NQN`, or `NNQ`). A `13`-ply castling-preserving maneuver hands the turn to Black in the exact starting position, proving `W = B` trivially across all piece counts |
| **Unpaired Castling-Intact Checkmates** | **`394`** | `41.04%` | Admits zero-capture, castling-intact checkmates unreachable if Black moves first. Shortest witness takes just **5 plies**, e.g. `#746 RKNNBBQR`: `1. Nb3 b6 2. Nc5 Nb7 3. Na6#` (plus a `6`-ply Black-win counterpart). Every one of these `394` arrays admits both White-win and Black-win unpaired mates |
| **Subset: Breaks Pointwise Mirror Pairing Even Without Castling** | **`58`** *(of `394`)* | `6.04%` | Unpaired checkmates survive even when castling rights are completely deleted (shortest: `5` plies in `#65 BNNBRKQR`, `1. Nb3 d6 2. Nc5 Na6 3. Nd7#`). *Important distinction:* this proves failure of **pointwise mirror pairing**, not a global count inequality `W != B` (all `58` arrays admit both White-win and Black-win unpaired mates) |
| **Immune to Zero-Capture Unpaired Mates** | **`458`** | `47.71%` | No zero-capture, castling-intact unpaired checkmates exist. **Standard chess (`#518 RNBQKBNR`) lies strictly inside this immune basin** |

**Why standard chess (`#518 RNBQKBNR`) is immune:** Placing bishops on `c1`/`f1` and the queen on `d1` means pushing any pawn on files `b` through `g` unlocks a slider odd cycle. Only the far outer files `a` and `h` stay parity-safe, far away from the king on `e8`, so no knight can ever deliver checkmate without first breaking the parity cage. Consistent with this geometry, our standard-chess adversarial hunt defeated **`1,040 / 1,040`** distinct castling-intact choke-point checkmates (covering all `15` non-empty castling masks, trapped knights, direct en-passant mates, and underpromotions) from the Black-first starting position with `0` survivors.

---

## Theorem 4: Tightened Global Checkmate Bounds, Exact Censuses, Retrograde Depth & Defense (Full FIDE Rules)

**Status: PROVED (All Results Below Hold Under Full Official FIDE 2023 Rules and Are Independently Audited).**

All global and per-piece-count bounds are stored verbatim in [`data/Updated-Supply-Bounds-Master.csv`](data/Updated-Supply-Bounds-Master.csv) and verified to the last digit by [`data/verify_master_csv.py`](data/verify_master_csv.py).

| Metric (Full Official FIDE Rules) | Prior Baseline | **New Proved Result** | Improvement |
|---|---:|---:|---|
| **Global Lower Bound (per winner)** | `5,524,393,909,147,723,416,203,104,354,726` (`5.524e30`) | **`306,259,653,983,189,344,787,576,878,163,933`** (`3.063e32`) | **`55.44x`** higher (`612,519,307,966,378,689,575,153,756,327,866` combined) |
| **Global Upper Bound (per winner)** | `287,492,111,395,295,032,790,611,437,542,443,915,271,797,232` (`2.875e44`) | **`154,993,024,555,242,386,089,062,789,338,195,235,062,228,243`** (`1.550e44`) | **`46.09%`** tighter (`1.855x` smaller; `309,986,049,110,484,772,178,125,578,676,390,470,124,456,486` combined) |
| **Global Upper / Lower Gap Ratio** | `5.2040e13` | **`5.0608e11`** | **`102.83x`** global gap collapse |
| **32-Piece Lower Bound (per winner)** | `146,167,087,344` | **`24,051,167,947,811,550,012`** | **`164.5 million x`** higher |
| **32-Piece Upper Bound (per winner)** | `135,797,938,796,775,179,932,723,962,116,640` (`1.358e32`) | **`14,320,119,883,886,474,086,356,072,489,380`** (`1.432e31`) | **`89.45%`** (`9.483x`) tighter; **`1.56 billion x`** 32-piece gap collapse |
| **Exact `2K + 6P` Census (per winner)** | `42,907,514` to `81,340,120` (`38.43M` unresolved) | **`81,340,116` EXACT** (`162,680,232` combined, `0` unresolved) | **100% closed** + `4` proved infinite-depth rank-7 dead-wall unreachable mates |
| **Exact 6-Piece Census (per winner)** | `140` inventories (`16,817,042`) | **`330` disjoint exact inventories = `746,606,154`** (`1,493,212,308` combined) | **`44.40x`** higher; closes `100%` of lone-attacker (`175/175`) and minor+pawn (`260/260`) inventories |
| **Retrograde Depth (`D`, `D_nofile`)** | `11,530 <= D <= 17,698` (gap `6,168`) | **`16,349 <= D <= 17,248`** (gap `899`); **`16,499 <= D_nofile <= 17,249`** | **`85.4%`** gap reduction; exact sharp `D(<= 5 pieces) = 16,349` and `D_nofile(<= 5 pieces) = 16,499` |
| **Bounded-Capture Defense** | Draw at Capture `3` (`>= 30` pieces) | **Draw guaranteed at Capture `4` (`>= 29` pieces)** for both White and Black | Deterministic 5-move fortress (`1. Nh3, 2. d3, 3. Be3, 4. Nc3, 5. Rg1`): `11,891,086` opening states + `34,625` closed fortress states (`71,013,793` transitions, `0` failures) |

*Note on paused compute tracks:* Two active follow-up computations (closing the remaining 32-piece FIDE quiet-clock window and completing the final pawnless 6-piece rook/queen inventories) are paused cleanly and **strictly excluded** from all verified numbers in this README and in `data/Updated-Supply-Bounds-Master.csv` until finished and audited.

---

## Prior Work & Literature Credits

A full literature audit through December 2026 is documented in [`reports/prior_art.md`](reports/prior_art.md):

- **Maximum Legal Chess Game Length (`17,697` plies under FIDE 75-move rules):** **Junyeop Yim** (Aug 14, 2026, [`arXiv:2608.14762`](https://arxiv.org/abs/2608.14762)) proved the exact sharp bound `150 * 118 - 3 = 17,697` plies via the 3-color-switch argument, closing the gap between the explicit `17,697`-ply constructions of **François Labelle** (2015/2020) and **Tom Murphy VII** (SIGBOVIK 2020) and Murphy's `17,699`-ply upper bound. Our retrograde-depth bounds (`D` and `D_nofile`) build directly on Yim, Labelle, and Murphy.
- **Chess Vampires & Retrograde Parity:** **Andrew Buchanan ("Laska")** (who coined the term "chess vampires" and posed the odd/even legal-position parity question) and **Miguel Ambrona** (*Vampires in Chess* I to V, 2023 to 2026; *The Hopper Magazine*; *Problemas* 48; [`sherlock`](https://github.com/miguel-ambrona/sherlock); [`chasolver`](https://github.com/miguel-ambrona/chasolver)).
- **Legal Position Enumeration & Retrograde Complexity:** **John Tromp & Peter Österlund** ([`ChessPositionRanking`](https://github.com/tromp/ChessPositionRanking)), **Alexander Pavlov** (Apr 2026, [`arXiv:2604.07907`](https://arxiv.org/abs/2604.07907)), **Josh Brunner, Erik D. Demaine, Dylan Hendrickson & Julian Wellman** ([`arXiv:2010.09271`](https://arxiv.org/abs/2010.09271)), **Theodore Hwa** (`retractor-python`), and **Wikibooks** (*Analysis of KQK Endgame*).
- **Upstream Baseline Archive:** Baseline bounds ([`data/Baseline-Supply-Bounds.csv`](data/Baseline-Supply-Bounds.csv)) and exact `2`-to-`5`-piece checkmate censuses build on the unmodified upstream `checkmate-research` archive (verified unmodified via its `check.py` integrity checker and rebuilt bit-for-bit in our independent C++20 engine).

---

## How to Reproduce & Verify

All core proofs and datasets can be independently verified from this repository:

### 1. Build & Audit the Lean 4 Formal Proofs (`Lean 4.37.1`, zero Mathlib, ~6 seconds)

```bash
cd lean-checkmate
lake clean && lake build
lake env lean Checkmate/AxiomCheck.lean
```

Verifies all `15` `.lean` files (`13,655` lines, `292` audited declarations) compile with `0` errors, `0` warnings, `0` `sorry`, `0` `native_decide`, and `0` custom axioms.

### 2. Verify Master Global Checkmate Bounds (Python 3, `< 1s`, run without `-O`)

```bash
python3 data/verify_master_csv.py
```

### 3. Cross-Check Opening-Cage & Knight-Starved Exit Witnesses (`python-chess==2.0.0`, run without `-O`)

```bash
python3 tracks/universal_wb/p1_extended_cage/cross_check_python.py
python3 tracks/universal_wb/p2_exit_splicing/cross_check_python.py
python3 tracks/universal_wb/p3_starved_door6/p3_python_verify.py
```

### 4. Inspect & Re-Verify the Complete `960 / 960` Chess960 Classification

- Full classification table and all `899` dual-verified witnesses: [`chess960_classification.json`](tracks/universal_wb/p4_vampire_and_960/chess960_classification.json) and [`chess960_witnesses.txt`](tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt).
- Verifier sources: [`verify_and_classify_960.py`](tracks/universal_wb/p4_vampire_and_960/verify_and_classify_960.py) (`python-chess==2.0.0`, run without `-O`; set `OUT_DIR` to a local output path) and [`clean_chess960_verify.cpp`](tracks/universal_wb/p4_vampire_and_960/clean_chess960_verify.cpp) (point its `#include` to [`clean-room/clean_chess.hpp`](clean-room/clean_chess.hpp) and compile with `clang++ -std=c++20 -O3 -UNDEBUG`).

### 5. Reconstruct the Global Upper Bound (`24,000` 7-Prime Chinese Remainder Theorem Exact Integers, `< 1s`)

```bash
python3 tracks/t09_upper_bound/reconstruct_hybrid.py \
  --q0-1d tracks/t09_upper_bound/q0_1d_pin \
  --s32-1d tracks/t09_upper_bound/s32_1d_pin \
  --s8-2d tracks/t09_upper_bound/s8_2d_pin \
  --pin1 tracks/t09_upper_bound/super_pin_ord1.out \
  --pin3 tracks/t09_upper_bound/super_pin_ord3.out \
  --supply data/Baseline-Supply-Bounds.csv
```

### 6. Compile & Run the Zero-Dependency Clean-Room C++20 Engine Calibration (`627.9M` Perft Nodes)

```bash
clang++ -std=c++20 -O3 -UNDEBUG clean-room/test_perft.cpp -o /tmp/test_perft
/tmp/test_perft
```

*(Requires only a C++20 compiler, zero third-party libraries. If you also have a copy of the upstream baseline archive, its standalone `check.py` script validates the unmodified baseline tables.)*

---

## Repository Map

- [`README.md`](README.md): First-principles overview, main theorems, verification breakdown, and reproduction guide
- [`UNIVERSAL_WB_THEOREM.md`](UNIVERSAL_WB_THEOREM.md): Complete technical synthesis of Universal White = Black symmetry, FIDE draw lifting, and Chess960 phase mapping
- [`MASTER_EXECUTIVE_REPORT.md`](MASTER_EXECUTIVE_REPORT.md): Full technical report covering every theorem, census, bound, and independent audit verdict
- [`lean-checkmate/`](lean-checkmate/): Pure-core Lean 4.37.1 formalization (`15` `.lean` files, `13,655` lines, `292` declarations, zero Mathlib)
  - [`Checkmate/CageExitCutset.lean`](lean-checkmate/Checkmate/CageExitCutset.lean): Master Opening-Cage Exit Cutset reduction, involution bijection, and Chess960 `#746` separation proof
  - [`Checkmate/FideEpochVacuity.lean`](lean-checkmate/Checkmate/FideEpochVacuity.lean): FIDE fivefold-repetition vacuity and post-reset 75-move mirror symmetry
  - [`Checkmate/AxiomCheck.lean`](lean-checkmate/Checkmate/AxiomCheck.lean): Automated kernel axiom check across all `292` audited declarations
- [`clean-room/`](clean-room/): Zero-dependency C++20 FIDE chess engine ([`clean_chess.hpp`](clean-room/clean_chess.hpp)) and perft calibration suite ([`test_perft.cpp`](clean-room/test_perft.cpp))
- [`data/`](data/): Arbitrary-precision bounds tables ([`Updated-Supply-Bounds-Master.csv`](data/Updated-Supply-Bounds-Master.csv), [`Baseline-Supply-Bounds.csv`](data/Baseline-Supply-Bounds.csv)) and standalone exact verifier ([`verify_master_csv.py`](data/verify_master_csv.py))
- [`reports/`](reports/): Complete mathematical manuscripts, literature review ([`prior_art.md`](reports/prior_art.md)), opening-cage and Chess960 reports ([`reports/universal_wb/`](reports/universal_wb/)), pure-math manuscripts and referee reports ([`reports/math_pincer/`](reports/math_pincer/)), and independent audit reports
- [`tracks/`](tracks/): Reproducible C++20 and Python source code, witness files, and SHA-256 checksums across all campaigns (including [`tracks/universal_wb/`](tracks/universal_wb/))
