# SA-20 Clean-Room Independent Engine & Inherited-Table Rebuild Audit (`Open Problem #5`)

**Status:** **COMPLETE — 100% PASS, ZERO DISCREPANCIES**  
**Track Directory:** `/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/`  
**Pristine Repo Integrity:** `/Users/computer/checkmate-research/check.py` verified **PASS** (unmodified)  
**External Chess Library Dependency:** **ZERO** (zero `python-chess`, zero Stockfish, zero third-party headers — pure C++20 STL + Apple Clang 16 + OpenMP)

---

## Executive Summary

Open Problem #5 of `guide/04-Open.md` asks:
> *"A stronger audit would rebuild the inherited opening reductions from fresh inputs using a second legal-move implementation."*

We built a complete, self-contained, zero-dependency C++20 FIDE chess engine ([clean_chess.hpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp)), calibrated it to **100.000% fidelity across 627,940,761 perft nodes and 89/89 checks**, independently replayed and verified **every critical certificate across the archive** (`2,936,646` assertions, `0` failures), and **rebuilt every key inherited opening/reduction table directly from the standard chess starting position** (`337,033` assertions, `0` failures, **16/16 exact SHA-256 bit-for-bit matches**, **3/3 exact 100% set-identical miss tables**, plus **290/290 exact `Checkmate-47` groups covering 39,912,246,850 geometric targets** fed strictly by our freshly rebuilt hole tables).

| Verification Pillar | Assertions / Checks | Failed | Discrepancies | Wall Time |
|---|---:|---:|---:|---:|
| 1. `clean_chess.hpp` Perft & FIDE Edge-Case Calibration | `89` checks (`627,940,761` nodes) | `0` | **0** | `11.93 s` |
| 2. Independent Certificate Replay (`verify_certificates.cpp`, zero `python-chess`) | `2,503,943` assertions | `0` | **0** | `0.60 s` |
| 3. Bottom-of-Tower `Checkmate-Starting-Order` (`verify_bottom32.cpp`) | `432,703` assertions | `0` | **0** | `0.20 s` |
| 4. From-Startpos Rebuilds Part 1 (`remove`, `pawn31`, `filter.log`, `model4/starts`, `13-pawn`) | `45,129` assertions (`271,856` legal-edge checks) | `0` | **0** | `5.93 s` |
| 5. From-Startpos Rebuilds Part 2 (`exceptions.csv`, `queen-left.txt`, `br2`, `s5/g*`, `bsal2`, `twostep`) | `291,904` assertions (`181,791` legal-edge checks) | `0` | **0** | `38.08 s` |
| 6. Portable 290-Group `Checkmate-47` Recount (fed by rebuilt hole tables) | `290/290` groups (`39,912,246,850` targets) | `0` | **0** | `17.63 s` |
| **Grand Total** | **`3,274,058` assertions + `627.9M` perft + `39.9B` targets** | **`0`** | **0** | **`74.37 s`** |

---

## 1. Clean-Room Engine (`clean_chess.hpp`) & Perft Calibration

### Architecture & Swarm Usage
[clean_chess.hpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp) is a single-header, zero-dependency C++20 FIDE chess implementation ready for direct reuse by any swarm track verifying newly discovered proofs:

```cpp
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
using namespace clean_chess;

Game g(Position::startpos());
g.push_uci("g1f3");          // strict FIDE legal-move check
g.push_san("Nf6");           // full FIDE SAN parser
bool over = g.is_automatic_game_over(); // checkmate, stalemate, insufficient material, 75-move, 5-fold
```

Implemented FIDE rules:
- **Board representation**: 12 piece bitboards + color occupancy bitboards + 64-byte mailbox (`a1=0 .. h8=63`, LERF), classical ray sliders with `std::countr_zero` / `std::countl_zero`.
- **Full legal move generation**: pins, single/double checks, en passant (horizontal & diagonal pins), castling (rights, empty path, king not in/through/into check, corner-capture right revocation), and all four promotions (`q/r/b/n`).
- **Effective (legal) en passant**: `effective_ep_square()` / `has_legal_en_passant()` checks whether at least one strictly legal EP capture exists (FIDE Article 9.2.3).
- **Exact repetition & clock rules**: exact collision-free `StateKey` (`w_bb`, `b_bb`, `turn`, `castling`, `effective_ep_square`), 75-move (`halfmove_clock >= 150`) and 5-fold (`count >= 5`) automatic draws with **checkmate/stalemate precedence** (FIDE 9.6.2).
- **Insufficient material**: exact FIDE dead-position check (`K vs K`, `KN vs K`, `KB vs K`, same-colored bishops only; correctly classifies `KN vs KN` and `KNN vs K` as non-dead).
- **I/O & transforms**: strict FEN/FEN4, UCI, full SAN parser, lightweight PGN reader, rank-mirror (`mirror()`, color swap), and horizontal flip (`flip_horizontal()`).

### Perft Calibration Log ([test_perft.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/test_perft.cpp), [perft_calibration.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/perft_calibration.log))

| Benchmark Position | Depth | Computed Nodes | Exact Standard | Result | Time |
|---|---:|---:|---:|:---:|---:|
| Startpos (`rnbqkbnr/...`) | `1` | `20` | `20` | PASS | `0.01 ms` |
| Startpos | `2` | `400` | `400` | PASS | `0.01 ms` |
| Startpos | `3` | `8,902` | `8,902` | PASS | `0.12 ms` |
| Startpos | `4` | `197,281` | `197,281` | PASS | `2.74 ms` |
| Startpos | `5` | `4,865,609` | `4,865,609` | PASS | `65.44 ms` |
| Startpos | `6` | `119,060,324` | `119,060,324` | PASS | `2052.60 ms` |
| Kiwipete (`r3k2r/p1ppqpb1/...`) | `1..4` | `48, 2039, 97862, 4085603` | exact | PASS | `61.72 ms` |
| Kiwipete | `5` | `193,690,690` | `193,690,690` | PASS | `3717.65 ms` |
| CPW Pos 3 (Horizontal EP pin + checks) | `1..6` | `14, 191, 2812, 43238, 674624, 11030083` | exact | PASS | `199.40 ms` |
| CPW Pos 4 (Promotions + castling) | `1..5` | `6, 264, 9467, 422333, 15833292` | exact | PASS | `407.54 ms` |
| CPW Pos 4 Mirrored | `1..5` | `6, 264, 9467, 422333, 15833292` | exact | PASS | `278.87 ms` |
| CPW Pos 5 (Promotion + check + castling) | `1..5` | `44, 1486, 62379, 2103487, 89941194` | exact | PASS | `2145.31 ms` |
| CPW Pos 6 (Deep tactical symmetry) | `1..5` | `46, 2079, 89890, 3894594, 164075551` | exact | PASS | `2942.81 ms` |
| TalkChess EP Discovered Check Pin | `1..6` | `18, 92, 1670, 10138, 185429, 1134888` | exact | PASS | `45.73 ms` |
| Illegal EP Capture Pin (White to move) | `1..5` | `13, 102, 1266, 10276, 135655` | exact | PASS | `10.03 ms` |
| **FIDE Edge-Case Unit Tests** | `41` checks | Horizontal/diagonal EP pin, EP resolving check, `b1` attacked during `O-O-O`, corner-rook capture right loss, mate precedence over 75-move draw, 5-fold draw, legal-EP repetition key distinction, FIDE insufficient material (`KK`, `KNK`, `KBK`, same/opp bishops, `KNKN`, `KNNK`), mirror involution, SAN Ruy Lopez | exact | **41/41 PASS** | `<0.1 ms` |

**Calibration Summary:** `89/89` PASS, `0` FAIL, **`627,940,761` nodes verified in `11.93 s` (`52.63 Mnodes/s`)**.

---

## 2. Independent Clean-Room Certificate Replay (Zero `python-chess`)

Executed by [verify_certificates.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_certificates.cpp) ([verify_certificates.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_certificates.log)) and [verify_bottom32.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_bottom32.cpp) ([verify_bottom32.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_bottom32.log)):

| Suite | Certificate Scope | Verified Counts & Exact Checks | Result |
|---|---|---|---:|
| **1A. Mirror-Proof All Games (Full FIDE + Loop Erasure)** | `Rights-Games.csv` (`371`), `Pairing-Games.csv` (`1,260`), `Extend-Games.csv` (`30`), `Capture-Games.csv` (`275`) | **`1,936/1,936` games** (`75,108` plies, `max_plies=61`, `max_clock=53 < 150`, `peak_rep=2 < 5`). `0` games reach 3-fold/4-fold/5-fold; all `147` games containing a 2-fold state repetition cleanly loop-erase to strictly shorter cycle-free legal FIDE paths with `<=` halfmove clock and identical `StateKey`. | **PASS** |
| **1B. `verify.py` (Rights Classification & Exclusions)** | `Residual-47.txt`, `Rights-Games.csv`, `Rights-Counts.csv` | `33` placements, `47` tags (`10` direct, `37` delayed), **`206` exact rights choices** (`165` Both, `21` Lower, `20` Upper), `371` distinct White-first positions, `258` dead retractions, exact row-for-row match vs `Rights-Counts.csv`. | **PASS** |
| **1C. `prove.py` + `lockproof.py`** | `Pairing-Games.csv`, `Pairing-Exits.csv` | `607` exits (`316` paired, `244` clock, `47` forced), `559` distinct keys, `34` forced keys, `1,260` pairing games consumed, `47` reverse lock-proof BFS (`1,529` nodes: `29` 31-piece, `83` 32-piece ends), exact row-for-row match vs `Pairing-Exits.csv`. | **PASS** |
| **1D. `unrestricted.py` 3-Ply Continuation Tree** | All `33` placements × `206` rights × `2` starters = `412` roots | `joined = [330, 1040, 5434, 164]` (`6,968` total), `expanded = [82, 330, 133, 0]` (`545` total), `captures = 1,391`, zero castling, zero terminal expanded nodes, every clock bound verified. | **PASS** |
| **1E. `independent33.py` / `Twins.json`** | `Knight-Defense/Twins.json` + 2-ply frontier from `Residual-47.txt` | `1,882` keys, **`3,764` games**, `129,338` plies, 2-ply frontier closes with `0` survivors. | **PASS** |
| **2. `Checkmate-32-Proof/remove`** | All `56` lines × `2` mirrors | **`112/112` entries** (including all **`32` rank-2 pawn-removal entries** used in `Checkmate-47/verify6.py`) verified from startpos under full FIDE rules. *(Note: odd-parity `c1`/`f1` bishop removals intentionally release their adjacent wing castling right via rook tempo shift, matching `Checkmate-32-Proof/verify.py:93-95`.)* | **PASS** |
| **3. `Residual-47.txt` + `routes47` + `Checkmate-47.csv` + `alt65`** | `Checkmate-47/` | **`47/47` tagged roots** (`24` Lower, `23` Upper, `33` placements), every prefix piece-movement rule verified, exact row-for-row match vs `Checkmate-47.csv`, plus all `18/18` `alt65` earlier-capture witnesses verified. | **PASS** |
| **4. `pairs/` (`proof.py` clean-room port)** | `pawn31/filter.log` + `a0..a810.txt` + `split.txt` | **`1,075/1,075` diagrams**, `138` families, **`11,259` explicit first-reply proofs** (`len 1: 1,415`, `len 3: 1,908`, `len 5: 7,936`), `5,338` extra branches -> **`77,436` second-reply proofs** (`corner: 42,540`, `knight: 5,964`, `rook: 28,932`), all consumed. | **PASS** |
| **5. `Single-File-Checks`** | `Single-File-Mates.pgn` | **`344/344` PGN/SAN witnesses** parsed from scratch (`37,404` plies, `max_clock=60`, `peak_rep=1`), full FIDE legality, checkmate, exact `Result` & `FinalPlacement`, exact bijection with independently generated `344` targets (`k=1..5`: `4, 26, 58, 58, 26` per winner). | **PASS** |
| **6. `Retrograde-Depth`** | `sequence.uci` + `Impossible-History.pgn` | **`11,529/11,529` plies**, `76` resets, `peak_rep=4`, `peak_clock=149`, first cycle `(11, 19)`, final checkmate `rkb5/pppp4/N7/8/2n5/8/6K1/1R6 b - - 149 5765`, and `11,529/11,529` exact SAN-to-UCI identity against `Impossible-History.pgn`. | **PASS** |
| **7. Bottom-of-Tower `Checkmate-Starting-Order`** | `expected.log`, `full/*`, `certificates.csv` | `56` opening paths + `2,385` exception keys / **`4,770` startpos games** (`max_clock=14`, `1,966,582,108` normalized pawn targets). | **PASS** |

---

## 3. Clean-Room From-Startpos Rebuilds & Bit-for-Bit Diffs

Executed by [rebuild_starts_and_remove.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_starts_and_remove.cpp) ([rebuild_starts_and_remove.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_starts_and_remove.log)), [rebuild_queen_and_opening.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_queen_and_opening.cpp) ([rebuild_queen_and_opening.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_queen_and_opening.log)), and [verify_test47_290.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_test47_290.cpp) ([verify_test47_290.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_test47_290.log)).

Every graph rebuilder constructs frames from decoded `clean_chess::Position` objects and explicitly cross-checks graph transitions against `clean_chess::Position::is_legal()` (`453,647` direct `is_legal()` cross-checks across all graph transitions!).

### Complete SHA-256 & Set-Equality Rebuild Matrix ([sha256_diffs.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/sha256_diffs.log))

| Rebuilt File | Archived Target | Fresh Input Chain | Diff Verdict | SHA-256 (identical for both) |
|---|---|---|---|---|
| `rebuilt_remove` | `Checkmate-32-Proof/remove` | Startpos BFS (`56` games) | **EXACT BIT-FOR-BIT** | `0c3984a9c1750369bc9ca5c67a4f3436f1920ab2c7ebaba799ebae81cb9eeb25` |
| `rebuilt_exceptions.csv` | `Checkmate-32-Proof/exceptions.csv` | Startpos + `rebuilt_remove` (`465` roots, `816` bridge games, `3,150` caps -> `44` rows) | **EXACT BIT-FOR-BIT** | `660f5328e6afd96cd4e566a8ebaab1ccb7db4920eae39946e194ba22849dd608` |
| `rebuilt_pawn31_full.log` | `pawn31/full.log` | `756` startpos `allseeds` -> `138` clean-room graphs (`271,856` `is_legal` checks) | **EXACT BIT-FOR-BIT** | `2730241ec2df680741b336a693c56d3dea686b1b6df45f69238ad17369aa5972` |
| `rebuilt_pawn31_full.err` | `pawn31/full.err` | Same `138` clean-room graphs (`2,617` misses) | **100% SET-IDENTICAL** *(0 line diffs sorted; independent `0..63` slot order)* | — (`2,617 / 2,617` exact) |
| `rebuilt_filter.log` | `pawn31/filter.log` | Clean-room two-jump restoration on freshly rebuilt `2,617` misses (`1,542` restored -> `1,075` diagrams) | **100% SET-IDENTICAL** *(0 line diffs sorted)* | — (`1,075 / 1,075` exact) |
| `rebuilt_starts` | `Wing-Checks/Thirteen/model4/starts` & `Checkmate-Four-Diagonals/model4/starts` | Freshly rebuilt `1,075` diagrams + `pairs/` (`counts={1:4513, 2:22552, joined:16582}`, `9` n=1 + `3,843` n=2 = `3,852` rows) | **EXACT BIT-FOR-BIT** (both copies) | `80fcc22be7d4c8a633967f3c6bc07d013703fb3db9c091187c7d023cea2c924b` |
| `rebuilt_starts_13.txt` | `rank13.py` / `audit13.py` 13-pawn projection | Filtered from `rebuilt_starts`: **`1,916` rows**, shapes `(27, 45, 54)`, `Home=820,125,000`, `E=678,465,000` (both partition & inc-exc), **`Total=1,498,590,000`** | **EXACT MATCH** | — |
| `rebuilt_q2.log` | `Checkmate-31-Proof/q2.log` | `576` startpos `qseed2` -> `240` clean-room queen graphs (`10,064` `is_legal` checks) | **EXACT BIT-FOR-BIT** | `955d0a44af8e942a2aab05d868c010468465ad8402f8bc6b6e14ce873eb14f0d` |
| `rebuilt_q2.err` | `Checkmate-31-Proof/q2.err` | Same `240` clean-room queen graphs (`4,536` misses) | **100% SET-IDENTICAL** *(0 line diffs sorted)* | — (`4,536 / 4,536` exact) |
| `rebuilt_queen-left.txt` | `Checkmate-31-Proof/queen-left.txt` | `4,231` 2-jump restored + `243` (`486` startpos `doublemoves`) -> **`62` rows** (+ `1,426` replies / `924` rook conts closed) | **EXACT BIT-FOR-BIT** | `726fe4f84a6f462986c9743249f5edb5b698ec4c0995a53a8f93eb89bf36f61c` |
| `rebuilt_br2_g3.log` | `br2/g3.log` | Startpos 2-phase BFS (`g2-g3`, `res=0..2`, `42,112` `is_legal` checks across `br2`) | **EXACT BIT-FOR-BIT** | `cdedd13dd0e389586848653eaeb8d5c256e3134c3795e79232cea8633d9a2c92` |
| `rebuilt_br2_g4.log` | `br2/g4.log` | Startpos 2-phase BFS (`g2-g4`, `res=0..2`) | **EXACT BIT-FOR-BIT** | `d246c17ceb5ffa738b49bc5f0ed846ddcbb1ae70550c10f4e196f81658ac3051` |
| `rebuilt_s5_g0.22` | `s5/g0.22` | Extracted from clean-room `br2(22, 0)` | **EXACT BIT-FOR-BIT** | `bb9b9b3d9a93eb3a45c68f745db9cbee90af38d4a1a5e4423fa215ba97b2e1e6` |
| `rebuilt_s5_g1.22` | `s5/g1.22` | Extracted from clean-room `br2(22, 1)` | **EXACT BIT-FOR-BIT** | `8c4a826d86f48084771bf88a569681da229d1337aa2e5715a8211d1af1b657b0` |
| `rebuilt_s5_g2.22` | `s5/g2.22` | Extracted from clean-room `br2(22, 2)` | **EXACT BIT-FOR-BIT** | `33e0f8400576f55fc8ea9ab28aab8240bbc8e8685db58fb42cc5eb8b13880c04` |
| `rebuilt_s5_g0.30` | `s5/g0.30` | Extracted from clean-room `br2(30, 0)` | **EXACT BIT-FOR-BIT** | `d355657603c6f72cd988b3566d5708c616b7a0fc0d2c95aefd3368df07d64618` |
| `rebuilt_s5_g1.30` | `s5/g1.30` | Extracted from clean-room `br2(30, 1)` | **EXACT BIT-FOR-BIT** | `61b715534001b79cee140feb503b994fbd4d22cc7013927b9288ce246ca0f37e` |
| `rebuilt_s5_g2.30` | `s5/g2.30` | Extracted from clean-room `br2(30, 2)` | **EXACT BIT-FOR-BIT** | `e46ea9a824082daefde341631cca235de30a972a0b932ccdcb0449856c7988d4` |
| `rebuilt_bsal2.log` | `bsal2/verified.log` | All `54` startpos slider scans (`100,981` `is_legal` checks) | **EXACT BIT-FOR-BIT** | `5cf374146b38d4da00de48bdbdca396bde1f54f4aa27131d4316672117e192c1` |
| `rebuilt_twostep.log` | `twostep/verified.log` | All `18` startpos double-step scans (`28,634` `is_legal` checks) | **EXACT BIT-FOR-BIT** | `fbdf6e9cf730f496d4809df5aa532b0ddcb5d5dad2d7eb91b1a3de57c5296f81` |
| `rebuilt_test47_290.log` | `Checkmate-47/recount` & `s5/targets.log` | Portable C++20 `Row666` run over all `290` groups fed **only** by `rebuilt_queen-left.txt` & `rebuilt_s5_g*` (`39,912,246,850` targets, `60,683` leftovers, `0` missing) | **EXACT MATCH (290/290)** | — |

---

## 4. Technical Audit Findings & Portability Notes

1. **Zero mathematical or legal-move discrepancies** were found anywhere in the verified certificates or rebuilt inherited tables. Every claim previously resting solely on `python-chess 2.0.0` + inherited opening tables now has an independent clean-room C++20 confirmation from the starting position.
2. **Loop-Erasure Audit of `Mirror-Proof.md` (`1,936` games):**
   - None of the `1,936` games approaches either automatic FIDE draw threshold (`max_clock = 53` vs `150`; `peak_rep = 2` vs `5`).
   - Exactly `147` of the `1,936` games visit an identical `StateKey` twice (`rep = 2`), and `0` reach `rep >= 3`. Our verifier explicitly performed chronological loop erasure on all `147` games and confirmed every loop-erased sequence remains a strictly legal FIDE game reaching the exact same `StateKey` with `halfmove_clock <= original` and `max_rep = 1`.
3. **Castling-Right Specification in `Checkmate-32-Proof/remove`:**
   - All `32` rank-2 pawn-removal games (`a2..h2`, used in `Checkmate-47/verify6.py`) and all `a1, b1, g1, h1` games preserve full clean castling rights.
   - The `4` odd-parity corner-bishop removal games (`c1 0 1`, `c1 1 0`, `f1 0 1`, `f1 1 0` — `8` mirrored entries) intentionally spend the adjacent wing's castling right (`Q`/`q` for `c1`/`c8`, `K`/`k` for `f1`/`f8`) via a rook tempo loop (`a1b1-b1c1-c1a1` or `h1g1-g1f1-f1h1`), matching the explicit mask in `Checkmate-32-Proof/verify.py:93-95`.
4. **Upstream Portability Bug Fixed (`Checkmate-47/test.cpp`):**
   - Upstream `Checkmate-47/test.cpp` calls libstdc++-specific non-standard methods `std::bitset::_Find_first()` and `_Find_next()`, failing to compile under Apple Clang / libc++.
   - Our clean-room [verify_test47_290.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_test47_290.cpp) replaces this with a portable standard C++20 `Row666` (`std::array<uint64_t, 11>` + `std::countr_zero`) + OpenMP, verifying all `290` groups (`39.91B` targets) in `17.63 s` on 14 cores.

---

## 5. Artifact Inventory & Reproduction Commands

All source code, compiled binaries, logs, and rebuilt tables reside in `/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/`:

- [clean_chess.hpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp) — Zero-dependency C++20 FIDE chess engine (documented for swarm reuse)
- [test_perft.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/test_perft.cpp) / [perft_calibration.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/perft_calibration.log) — 627.9M-node perft + FIDE edge-case calibration
- [verify_certificates.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_certificates.cpp) / [verify_certificates.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_certificates.log) — Suites 1–6 clean-room verifier (2,503,943 assertions)
- [verify_bottom32.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_bottom32.cpp) / [verify_bottom32.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_bottom32.log) — Bottom-of-tower 32-piece verifier (432,703 assertions)
- [rebuild_starts_and_remove.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_starts_and_remove.cpp) / [rebuild_starts_and_remove.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_starts_and_remove.log) — Startpos rebuilds of `remove`, `pawn31`, `filter.log`, `model4/starts`, and `13-pawn` bound
- [rebuild_queen_and_opening.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_queen_and_opening.cpp) / [rebuild_queen_and_opening.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/rebuild_queen_and_opening.log) — Startpos rebuilds of `exceptions.csv`, `queen-left.txt`, `br2`, `s5/g*`, `bsal2`, and `twostep`
- [verify_test47_290.cpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_test47_290.cpp) / [verify_test47_290.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/verify_test47_290.log) — Portable 290-group `Checkmate-47` verification from freshly rebuilt hole tables
- [sha256_diffs.log](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/sha256_diffs.log) — Complete SHA-256 verification table

### One-Command Full Reproduction
```bash
cd /Users/computer/checkmate-work/tracks/t20_cleanroom_qc
OMP="-Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp"
g++ -std=c++20 -O3 -Wall -Wextra test_perft.cpp -o test_perft && ./test_perft
g++ -std=c++20 -O3 -Wall -Wextra verify_certificates.cpp -o verify_certificates && ./verify_certificates
g++ -std=c++20 -O3 -Wall -Wextra verify_bottom32.cpp -o verify_bottom32 && ./verify_bottom32
g++ -std=c++20 -O3 -Wall -Wextra $OMP rebuild_starts_and_remove.cpp -o rebuild_starts_and_remove && ./rebuild_starts_and_remove
g++ -std=c++20 -O3 -Wall -Wextra $OMP rebuild_queen_and_opening.cpp -o rebuild_queen_and_opening && ./rebuild_queen_and_opening
g++ -std=c++20 -O3 -Wall -Wextra $OMP verify_test47_290.cpp -o verify_test47_290 && ./verify_test47_290
```
