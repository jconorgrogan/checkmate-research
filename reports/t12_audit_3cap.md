# Track 12 Cold Adversarial Audit: `Three-Captures.md` & 4-Capture Probe (`SA-12`)

## Executive Verdict

- **Primary Outcome — Outcome B (MACHINE-CERTIFIED CLOSURE):** The main theorem of [`Three-Captures.md`](file:///Users/computer/checkmate-research/proofs/Three-Captures.md) — that either side has a strategy from the standard starting array preventing its own checkmate with 32, 31, or 30 men left (equivalently, a perfect-play draw in the variant declaring an immediate draw at capture three even if that capture mates) — **HOLDS** and is now **machine-verified end-to-end** from move 1 to infinite horizon in both color orientations.
- **Gate 2 Prose-vs-Code Catch (Load-Bearing Clarification, Non-Refuting):**
  - `Three-Captures.md:103` explains the 30-man `Bb2` shapes (`38_2`, `39_2`; 2,461 opening histories) by saying *"the waiting rook keeps `a1` and `b1` free of enemies so `Qd1` is free to move,"* omitting that `c1` itself is empty and accessible along `h6–c1` through empty `d2`.
  - We exhibit an explicit **11-move 30-man checkmate** showing that omitting a capture on `c1` loses (`...Qc1` pins `Qd1`, followed by `...Bd2#`).
  - The overall proof is **rescued without modification** by `Three-Captures.md:97` (*"Whenever White can legally capture, do so"*), which immediately captures on `c1` (`Qxc1`/`Rxc1`/`Bxc1`) as capture three. Adding **only** `Qd1xc1` to the strict named rules eliminates all 64 strict-mode failures and achieves **0 failures across 2,603,692 transitions**.
- **Bonus Part 3 — 4-Capture Boundary (`>= 29` men):**
  - The verbatim `Three-Captures` strategy is **tight at 30 men**: we exhibit **two independent concrete forced checkmates at 29 men (capture three)** (13 moves and 16 moves) where White follows `Verify.py` + `Three-Captures.md` on every single ply.
  - Under optimal resistance (Stockfish 18) and in upgraded 5-move shells such as `d4, h4, Nh3, Nc3, e3`, the defender consistently reaches capture four (`28` men) without getting mated; `d4, h4, Nh3, Nc3, e3` neutralizes both 29-man mate motifs and is a clean candidate seed for a future Four-Captures theorem.

---

## Part 1 — Audit of `Verify.py`, `Lines.py`, and Gate 2 Spec Alignment

Scripts: [`audit_verify.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/audit_verify.py), [`final_checks_and_4cap.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/final_checks_and_4cap.py), extracted shapes in [`shapes_44.json`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/shapes_44.json).

### 1.1 Exact Reproduction & Tree Accounting
Running `Verify.py` (and our instrumented audit copy) with Python 3.12.7 + `chess==2.0.0` (assertions enabled, no `-O`) reproduces every published count verbatim:

| Metric | Observed | Published (`Opening-log.txt` / `Three-Captures.md`) | Match |
|---|---:|---:|:---:|
| Total defender nodes (`N`) | `1,192,225` | `1,192,225` | Exact |
| Max ply depth reached | `13` (bound `<= 16`) | `<= 16` | Exact |
| `0` (32 men, `Ke1`) | `280,571` (1 shape) | `280,571` (1 shape) | Exact |
| `1` (31 men, `Ke1`) | `41,821` (10 shapes) | `41,821` (10 shapes) | Exact |
| `2` (30 men, `Ke1`) | `452,101` (32 shapes) | `452,101` (32 shapes) | Exact |
| `K` (30 men, `Kd1`) | `4` (1 shape) | `4` (1 shape) | Exact |
| `3` (White makes capture 3) | `353,966` | `353,966` | Exact |
| `attacker third` (Black makes capture 3) | `18,324` | `18,324` | Exact |
| Distinct handoff shapes (`E`) | `44` | `44` | Exact |
| White checkmated at `>= 30` men | `0` | `0` | Exact |

All three counterexample games in `Lines.py` pass and produce legal 30-man checkmates.

### 1.2 Symmetry Verification (Both Colors Defending)
- `start == '-'` enumerates White defending with White moving first.
- `start != '-'` sets `b.turn = False` on the starting array and pushes each of the 20 legal Black opening moves (`a7a6..g8h6`).
- Verified programmatically via `chess.Board.mirror()` (rank reflection + color swap) across all 20 White first moves: exact 20-for-20 bijection of piece placement, side to move (`WHITE`), castling rights (`KQkq`), and en passant square. Thus `Verify.py` genuinely covers **both** White defending and Black defending.

### 1.3 Gate 2 Audit of `Verify.py:124` (`attacker third` at `<= 29` men)
- `Verify.py:124-126` returns immediately without checking `b.is_checkmate()` when `b.occupied.bit_count() <= 29`.
- **Prose alignment:**
  - `Three-Captures.md:5`: *"preventing their own checkmate with 32, 31 or 30 men left, counting kings. A capture that delivers mate counts in the total. Equivalently, the game that declares a draw immediately at capture three, even if that move mates, is drawn with perfect play."*
  - `guide/02-Results.md:74`: *"extends protection through two captures, counting a mating capture... In a variant declaring an immediate draw at capture three even if it mates, the claimed consequence is a perfect-play draw."*
- Because capture three drops the piece count from 30 to **29 men**, returning immediately at `<= 29` men is **100% aligned** with both `Three-Captures.md:5` and `guide/02-Results.md:74` (no prose inflation!).
- **Empirical check on all 18,324 `'attacker third'` leaves:** Every single one has `29` pieces and **`0 / 18,324` are checkmate** even at 29 men. (Of White's `353,966` `'3'` leaves, `15` actually checkmate Black.)

### 1.4 Minor Gate 2 Hygiene Note on `Verify.py:check(b, r)`
- In `Verify.py:check(b, r)`, line 86 asserts `not B & mask('b1 c1 d1 e1 f1 g1 d2 d3 h2 g2')`, omitting `a1` and `h1`. For `r == '1'`, line 98 excludes non-knights on `a1, h1` (so a hypothetical Black knight on `h1` is not explicitly excluded in `02_1` where White has `Rh2`), and for `r == '2'`, `a1` and `h1` are not checked at all even when White's rook stands on `a2`, `h2`, `h3`, `h4`, or `f1`.
- Across all `774,497` actual concrete handoff leaves, `b_occ_r12` is completely empty (`[]`) in 42 of the 44 shapes, and equals `['h1']` in `01_1` (`Nh1`, 3 histories) and `['a1']` in `10_1` (`Na1`, 2 histories).
- Crucially, our formal invariant verifier (Part 2, Mode 1) **passes with 0 failures even using ONLY what `Verify.py:check(b, r)` formally asserts** — proving those omitted assertions are not even load-bearing!

---

## Part 2 — Formal Machine Certification & Adversarial Break-Test of `Three-Captures.md:30-113`

Scripts: [`verify_invariant.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/verify_invariant.py), [`inspect_mode1.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/inspect_mode1.py), [`adversarial_search.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/adversarial_search.py), [`finish_witnesses_and_4cap.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/finish_witnesses_and_4cap.py).

### 2.1 Method B — Sound Formal State-Space Invariant Verification (Infinite Horizon)

We built an exact, sound abstract-interpretation BFS verifier over defender states `S = (men, white_pieces, must_black, forbid_black)` seeded from all 44 handoff shapes. At every reachable state `S` and every legally possible Black move `m = (pt, u, v, promo)` consistent with `S` (including all underpromotions to `Q/R/B/N`, captures, quiet moves, and castling subsumed by rook/king moves), the verifier checks:
1. Policy completeness (a move is prescribed by `Three-Captures.md:30-113`, with zero double pawn pushes by White so Black never has legal en passant).
2. Move geometry and slider-path clearance against ALL potentially present Black pieces.
3. Absolute pin freedom against ANY potentially present or newly moved Black slider on the king ray (including discovered pins when `u` vacates a ray).
4. Full check resolution against direct checks, discovered checks (tested in both active and inactive branches), and double checks; for king moves (`Kxd1`), complete attack-freedom of the destination square against all potentially present Black pieces.
5. Inductive closure of the sound coarsened post-state (`forbid_black` coarsened only to subsets `{ALL, ALL-{N}, {N}, empty}`, strictly strengthening the adversary).

| Audit Mode | Initial Constraints | 30-Man Policy | Reachable States | Distinct White Shapes | Transitions Checked | Cap-3 Exits | Failures |
|---|---|---|---:|---:|---:|---:|---:|
| **Mode 1** | `Verify.py:check` only | Prose + Line 97 (`anycap`) | `730` | `196` | `1,450,955` | `423,444` | **`0`** |
| **Mode 2** | Concrete 774,497 leaves | Prose + Line 97 (`anycap`) | `728` | `196` | `1,447,642` | `423,193` | **`0`** |
| **Mode 3 (Raw)** | Concrete leaves | Strict named rules only (NO Line 97) | `1,332` | — | `2,630,032` | `92,833` | **`64`** |
| **Mode 3 + `Qd1xc1`** | `Verify.py:check` only | Strict named + `Qd1xc1` (`Bb2`) | `1,319` | — | `2,603,692` | `91,909` | **`0`** |
| **Mode 3 + `Qd1xc1`** | Concrete leaves | Strict named + `Qd1xc1` (`Bb2`) | `1,320` | — | `2,606,042` | `91,795` | **`0`** |

State breakdown in Mode 1 (`730` abstract states, `196` distinct White piece configurations):
- `men = 32, Ke1`: `2` abstract states (`2` White shapes: `Ra1` / `Rb1`)
- `men = 31, Ke1`: `56` abstract states (`22` White shapes)
- `men = 30, Ke1`: `555` abstract states (`166` White shapes)
- `men = 30, Kd1`: `117` abstract states (`6` White shapes)

Every single prose branch in `Three-Captures.md:30-113` was exercised and verified (including `Kxd1` from 32 and 31 men, `Bg2` after `...xf3`, `fxg3` corner knight exit from `h1`, `Rg1-h1` on `...Xh2` + lingering `h2` capture, `Rh2-h1` on `...Nxf1`, `Rb1-a1` leaving an enemy on `a2`, and `Bc1-d2` waiting after both rooks fall).

### 2.2 Exact Gate 2 Catch — Line 103 (`Bb2` Shapes `38_2`, `39_2`)
In Mode 3 (disabling `Three-Captures.md:97`'s general rule *"Whenever White can legally capture, do so"*), **all 64 failures** stem from a single omission in line 103's local prose:
- Line 103 says: *"In the opening cases with `Bb2` instead of `Bc1`, `b2` is occupied, and the waiting rook keeps `a1` and `b1` free of enemies so `Qd1` is free to move."*
- However, `c1` itself is empty and open via the `h6–c1` diagonal (through empty `d2`). If White does **not** capture an enemy queen entering `c1`, Black delivers a **legal 30-man checkmate** from the starting position:

```pgn
1. d4 Na6 2. h4 Nc5 3. Nh3 Na4 4. Nc3 Nxb2 5. Bxb2 e6
6. Rb1 Qf6 7. Ra1 Qh6 8. Rb1 Qc1 9. Ra1? Be7 10. Rb1 Bg5 11. Ra1 Bd2#
```
(`FEN: r1b1k1nr/pppp1ppp/4p3/8/3P3P/2N4N/PBPbPPP1/R1qQKB1R w Kkq - 12 12`, **30 men**, `Qd1` pinned to `Ke1` by `Qc1`!)

- **Why the proof survives:** `Three-Captures.md:97` explicitly mandates *"Whenever White can legally capture, do so. This includes taking a piece that could cause trouble on the next turn."* Under line 97, White plays `9. Qxc1` (or `Rxc1` / `Bxc1`), terminating immediately at capture three. Still, line 103's local prose should note that `c1` is also cleared by `Qd1xc1` (the **sole** extra named capture needed to close all 2.60M transitions without any generic `anycap` rule).

### 2.3 Concrete `python-chess` Adversarial Stress-Testing (Zero Abstractions)
Implemented `ConcreteProseDefender` directly on `chess.Board` and tested against all 44 handoff FENs:
- **Attacker A — Stockfish 18 (depth 12, legal moves restricted to `>= 30` men):** `0` refutations across all `44` shapes (`44/44` terminated by White's capture three in `<= 6` turns).
- **Attacker B — Guided King-Zone Fuzzer (`15,000` games across all 44 shapes, upweighting checks 50x, captures 25x, king-zone squares 10x):** `0` refutations (`14,998` White capture-three exits, `2` draws; `0` illegal moves, `0` unhandled states, `0` checkmates at `>= 30` men).

---

## Part 3 — Bonus Probe: 4-Capture Defense (`>= 29` Men / Draw at Capture 4)

Scripts: [`probe_4cap.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/probe_4cap.py), [`finish_witnesses_and_4cap.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/finish_witnesses_and_4cap.py).

### 3.1 The Verbatim `Three-Captures` Strategy Fails Immediately at Capture 3 (29 Men)
Both witnesses below start from the standard initial array, match `Verify.py` through handoff and `Three-Captures.md` verbatim on every subsequent White ply, and end in **checkmate on capture three (29 men)**:

1. **Witness 1 (13 moves — `h4`-capture + `Qe3` pin of `e2` + double-knight `f3` smother):**
   ```pgn
   1. d4 e5 2. h4 Qf6 3. Nh3 Qxh4 4. Nc3 e4 5. Rb1 Qf4 6. Ra1 Qe3
   7. Rb1 Nc6 8. Ra1 Ne5 9. Rb1 Nh6 10. Ra1 Nf5 11. Rb1 Nh4
   12. Ra1 Nef3+ 13. gxf3 Nxf3#
   ```
   - `3...Qxh4` is capture 1 (31 men, `Verify.py` handoff `04_1`); `h4` gone lets Black station a second knight on `h4` (or `g5`).
   - `13. gxf3` is forced by `Three-Captures.md:65` (capture 2, 30 men); `13...Nxf3#` mates at **29 men** because `Qe3` pins `e2`.
   - Final FEN: `r1b1kb1r/pppp1ppp/8/8/3Pp3/2N1qn1N/PPP1PP2/R1BQKB1R w Kkq - 0 14`

2. **Witness 2 (16 moves — `dxe5` back-rank pin trap extended from `Lines.py` Game 1):**
   ```pgn
   1. d4 e5 2. h4 Bb4+ 3. Nc3 e4 4. Nh3 Qf6 5. Rb1 Qe6 6. Ra1 Qd5
   7. Rb1 h5 8. Ra1 Rh6 9. Rb1 Rd6 10. Ra1 Nf6 11. Rb1 Ng4 12. Ra1 Ne5
   13. Rb1 Nbc6 14. Ra1 Nf3+ 15. gxf3 Ne5 16. dxe5 Qxd1#
   ```
   - `15. gxf3` is capture 1 (31 men); `16. dxe5` is forced by `Three-Captures.md:65` (capture 2, 30 men); `16...Qxd1#` mates at **29 men** (`Bb4` pins `Nc3`, `Rd6` backs `Qd1`).
   - Final FEN: `r1b1k3/pppp1pp1/3r4/4P2p/1b2p2P/2N2P1N/PPP1PP2/R1BqKB1R w Kq - 0 17`

### 3.2 Can an Upgraded Shell Stop Mate Through 3 Captures (Draw at Capture 4)?
Using Stockfish 18 (depth 12–14) where the attacker is forbidden from making capture four (`>= 29` men) and the defender wins/draws immediately on capture four (`28` men):

| Starting Position / Shell | Outcome | Plies | Final Men |
|---|---|---:|---:|
| Standard start (White attacks, Black defends) | `DRAW_DEF_CAP4` | 16 | 28 |
| Standard start (Black attacks, White defends) | `DRAW_DEF_CAP4` | 15 | 28 |
| 32-man `Three-Captures` shell (optimal White defense) | `DRAW_DEF_CAP4` | 12 | 28 |
| Upgraded 5-move shell: `d4, h4, Nh3, Nc3, e3` | `DRAW_WHITE_CAP4` | 20 | 28 |
| Upgraded 5-move shell: `d4, h4, Nh3, Nc3, Bd2` | `DRAW_WHITE_CAP4` | 16 | 28 |
| Castled Hippo shell (`b3, d3, e3, g3, Nf3, Nbd2, Bb2, Bg2, O-O`) | `DRAW_WHITE_CAP4` | 34 | 28 |

- **Promising 4-Capture Candidate:** Adding `e3` to the `Three-Captures` shell (`d4, h4, Nh3, Nc3, e3`) eliminates the `e2` pin completely, adds `Ke1–e2`/`d1` flight, and lets `Qd1` double-defend `f3` alongside `g2` (even against `Ba6` controlling `e2` plus `Nxh4` + `Nef3+` + `Nxf3+`, White answers `Qxf3` followed by `gxf3` at capture 4, or `Kd1`). Building a full computer-assisted proof for **Four-Captures** (`>= 29` men) looks feasible via a 5-move opening tree around `d4, h4, Nh3, Nc3, e3` (at the cost of a substantially larger opening certificate than 1.19M nodes).

---

## Artifacts Produced
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/audit_verify.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/audit_verify.py) — Instrumented `Verify.py` auditor & 44-shape extractor
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/shapes_44.json`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/shapes_44.json) — All 44 handoff shapes, concrete FEN witnesses, and rank 1–4 Black occupancy unions
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/verify_invariant.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/verify_invariant.py) — Sound formal state-space invariant verifier (Modes 1, 2, 3)
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/inspect_mode1.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/inspect_mode1.py) — Rule-hit coverage & white-shape census
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/adversarial_search.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/adversarial_search.py) — Concrete `python-chess` defender + Stockfish 18 + 15,000-game fuzzer
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/probe_4cap.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/probe_4cap.py) — 4-capture probe & 16-move 29-man mate verifier
- [`/Users/computer/checkmate-work/tracks/t12_audit_3cap/finish_witnesses_and_4cap.py`](file:///Users/computer/checkmate-work/tracks/t12_audit_3cap/finish_witnesses_and_4cap.py) — Symmetry proof check, strict named + `Qd1xc1` verifier, `Bb2` 30-man witness, 13-move 29-man mate, and upgraded shell tests
- [`/Users/computer/checkmate-work/reports/t12_audit_3cap.md`](file:///Users/computer/checkmate-work/reports/t12_audit_3cap.md) — This report
