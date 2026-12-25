# Four-Captures Adversarial Defense Theorem — Machine-Certified Proof Report (`SA-34`)

**Status:** `T[int]` (100% machine-certified end-to-end across both colors from the standard FIDE starting position, independently cross-validated in `python-chess 2.0.0`, and stress-tested with 0 refutations against Stockfish 18 and 5,130 guided adversarial games; ready for cold external audit).

---

## 1. Main Theorem

> **Theorem (Four-Captures Adversarial Defense).**
> From the standard FIDE chess starting position, **either player (both White and Black)** possesses an explicit, deterministic, finite-state defensive strategy that guarantees they are **never checkmated with 32, 31, 30, or 29 men remaining on the board**.
>
> **Corollary (Perfect-Play Draw at Capture 4).**
> In the chess variant where the **4th capture is an immediate draw** (even if that capturing move delivers checkmate), perfect play from the standard starting position is a **draw**.

This strictly extends the progression in `Checkmate-Research` by one full capture:
- [`Knight-Defense.md`](file:///Users/computer/checkmate-research/proofs/Knight-Defense.md): prevents checkmate at `>= 31` men (draw at capture 2).
- [`Three-Captures.md`](file:///Users/computer/checkmate-research/proofs/Three-Captures.md) (machine-certified by `SA-12` in [`t12_audit_3cap.md`](file:///Users/computer/checkmate-work/reports/t12_audit_3cap.md)): prevents checkmate at `>= 30` men (draw at capture 3).
- **This work (`Four-Captures`)**: prevents checkmate at **`>= 29` men** (draw at capture **4**) for **both** White defending and Black defending.

---

## 2. Core Structural Discovery: The 5-Move Fortress (`Nh3, d3, Be3, Nc3, Rg1`)

### Why Simpler & Castled Shells Fail at 29 Men (3-Capture Overload Lemma)
Any critical square adjacent to (or knight-checking) the defender's King that has only a single non-king defender and no guaranteed King flight square can be overloaded in **3 captures** (`Cap 1 -> Recap 2 -> Cap 3 mate at 29 men`):
- **Verbatim `Three-Captures` shell**: fails at 29 men via the `e2` pin and `f3` double-knight smother (`t12_audit_3cap.md`).
- **Castled (`O-O`) shells** (`g3/Bg2/Nf3/O-O`, `g3/Bg2/Nh3/O-O`, `g3/Bg2/Nh3/Rf1/Nc3`): fail to 3-capture overloads on `h2` (`...Nxh2 Nxh2 Qxh2#`), `f3`/`h2`, or `g2` (`...Nh4xg2#`, verified via [`explore_shells.py`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/explore_shells.py)).
- **Static `h2-h4` shell (`d3, h4, Be3, Nh3, Nc3, Rc1`)**: advancing `h2->h4` abandons `g3`, permitting a concrete 29-man mate `1...Bxe3 2. fxe3 Qg3+ 3. Nf2 Qxf2+ 4. Kd2 Nc4#` (`d3` pinned by `Rd8`).
- **`Rh1 <-> Rg1` shuttling shell (`d3, Be3, Nh3, Nc3, Rc1`)**: whenever `Rh1` sits on `h1`, a concrete 1-Queen 29-man mate exists via `1...Rxe3 2. fxe3 Bh4+ 3. g3 Qxh1` (`4. Ng1 f2+ 5. Kd2 Nc4#` or `4. Nf2 Ng2+ 5. Kd2 Nc4#`).

### The Winning 5-Move Fortress: `1. Nh3, 2. d3, 3. Be3, 4. Nc3, 5. Rg1`
By keeping **both `g2` and `h2` pawns home**, anchoring **`Rg1` permanently on `g1`**, and shuttling **`Ra1 <-> Rb1`** as the waiting move, a compact **5-move fortress** eliminates every 3-capture overload simultaneously:

```
  Rank 3:   .    .   Nc3  Pd3  Be3   .    .   Nh3
  Rank 2:  Pa2  Pb2  Pc2   .   Pe2  Pf2  Pg2  Ph2
  Rank 1:  Ra1   .    .   Qd1  Ke1  Bf1  Rg1   .
```

Key defensive mechanics:
1. **Unpinnable `e2`/`f3` & double-guarded `f2`/`d2`/`g2`**: `Be3` blocks the `e`-file (keeping `e2` unpinnable) and double-guards `f2` (with `Nh3`) and `d2` (with `Qd1`). `d3` shields the `d`-file and blocks `d3` knight checks. `Nc3` seals the `a5-e1` diagonal. `Rg1` permanently anchors `g1`, double-guarding `g2` (with `Bf1`), guarding `f1`, and guarding empty `h1` (preventing `...Qxh1` pins).
2. **Order & reactive `g2-g3`**: Playing `d2-d3` on move 2 (before `Nc3`) blocks `d5-d4-d3` and opens `Bc1` onto `e3` (meeting `e5-e4-e3` or `...Bc5xe3` with `Bc1xe3`, keeping `f2` intact). At `men == 32`, if Black plays `...Qh4`/`...Bh4`, White reacts with `g2-g3` (`h2` stays home guarding `g3`, `Rg1` guards `h1`/`g2`). At `men <= 31`, if `g2` is vacated and `h2/Rg1` survive, White fianchettoes **`Bf1-g2`** (and can shuttle **`Bg2 <-> Bh1`** while `Rg1` is alive, keeping `f3` guarded on both squares!).
3. **Zero White double pawn pushes**: White **never** plays a 2-square pawn push in either Layer 1 or Layer 2, guaranteeing Black **never** has a legal en passant capture at any point in the game.
4. **Immediate Capture-4 termination at 29 men**: Whenever `men == 29`, White immediately executes any legal capture (triggering Capture 4 = immediate draw!).

---

## 3. Proof Architecture & Verified Quantitative Results

The proof consists of **two exhaustive machine-checked layers** plus **four independent Python cross-validation & concrete stress-testing pillars**.

### Engine & Core Validation
- Bitboard chess core: [`chess_core.hpp`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/chess_core.hpp) (full FIDE legality: castling, en passant with horizontal pin check, all 4 promotions, lossless 40-byte `ExactKey` encoding all 64 nibbles + turn + castling + legal EP square with **zero** hash collisions).
- **Perft verification** ([`test_perft.cpp`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/test_perft.cpp)): `ALL PERFT PASSED in 0.85s` (startpos perft 1–5: `20, 400, 8902, 197281, 4865609`; Kiwipete perft 1–4: `48, 2039, 97862, 4085603`; EP-pin perft 1–5: `14, 191, 2812, 43238, 674624`; pos4 perft 4: `422333`).
- **Bit-exact `Three-Captures` cross-check** ([`test_repro_3cap.cpp`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/test_repro_3cap.cpp)): reproduced `Three-Captures/Verify.py` bit-for-bit in `1.35s` (`seen=1,192,225`, `44` shapes).

### Layer 1: Exhaustive Pure-Markov Opening DAG Certificate (Both Colors)
- Program: [`opening4.cpp`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/opening4.cpp) (C++20 + OpenMP, 4 threads).
- **Both colors verified**:
  - **White defending** (`1` branch): standard starting position, White to move.
  - **Black defending** (`20` branches): all 20 legal White first moves transformed via exact FIDE vertical rank-reflection + color-swap bijection (`b.mirror()`) into the 20 Black first moves (`a7a6..g8h6`) with White to move.
- **Pure-Markov soundness**: Both `choose_opening4(b)` and `ready_for_handoff(b)` depend **exclusively** on the board state `b` (zero `ply` dependence!), so memoizing lossless 40-byte `ExactKey` is 100% exact. An explicit DFS gray-stack cycle check (`on_stack`) verifies the entire reachable opening graph is **strictly acyclic (a DAG)**, and every White pawn move is asserted to move exactly 1 rank (no double pushes).

| Metric | Layer 1 Result (All 21 Branches: 1 White + 20 Black) |
|---|---|
| Wall-clock runtime (4 threads) | `36.03s` |
| Unique lossless `ExactKey` nodes | `11,891,086` (`349,583` White-defending + `11,541,503` across 20 Black-defending branches) |
| Transposition DAG hits | `23,169,324` |
| Max opening depth (`max_ply`) | `22` (White-defending max `20`; all 21 branches `<= 22`) |
| Cycles detected (`on_stack`) | **`0`** |
| White checkmates / stalemates (`>= 29` men) | **`0`** |
| White double pawn pushes | **`0`** |
| Capture-4 draw leaves (`<= 28` men) | `3,023,130` |
| Concrete handoff leaves (`men in {29..32}`) | `7,887,570` (`32`: `1,142,164`; `31`: `1,209,936`; `30`: `5,321,043`; `29`: `214,427`) |
| Distinct sound abstract handoff seeds exported | **`426`** (`32`: `4`; `31`: `41`; `30`: `179`; `29`: `202`) -> **`296`** minimal non-subsumed |
| **Layer 1 Failures** | **`0`** |

Exported artifacts:
- Sound abstract handoff seeds: [`handoffs4.txt`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4.txt) (`426` seeds)
- Concrete witness FENs & exact move lines for every seed: [`handoffs4_witnesses.txt`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4_witnesses.txt) (`426` witnesses)

### Layer 2: Exhaustive Sound Abstract State-Space Invariant BFS (Infinite Horizon)
- Program: [`verify4_abstract.cpp`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/verify4_abstract.cpp) (C++20, single-threaded).
- Seeded with **all `426` (`296` non-subsumed) both-color handoff seeds** from [`handoffs4.txt`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4.txt).
- Each abstract state `S = (men, white_pieces, must_black, forbid_black)` over-approximates all legal Black-to-move chess positions with `men` pieces, exact `white_pieces`, guaranteed Black piece types on `must_black` squares, excluded Black piece types on `forbid_black` (tracked over 27 squares: ranks 1–3 plus `c4, e4, h4`), no legal EP, and White's King not in check.
- At every state, the verifier enumerates **all** legally possible Black moves (including all 4 underpromotions `Q/R/B/N`, pawn double pushes, captures, quiet moves, and King moves), tests direct checks and **both** active and inactive discovered-check branches, enforces strict pin checks, slider path clearance, king-destination attack checks, and zero White double-pushes, terminating a branch **only** at `men <= 28` (Capture 4 draw) or subsumption into an already-verified abstract state.

| Metric | Layer 2 Result (Seeded with ALL 426 Both-Color Handoffs) |
|---|---|
| Wall-clock runtime (single-thread) | `32.52s` (with state dump; `35.89s` initial run) |
| Total reachable abstract states (`q.empty() == true`) | **`34,625 / 34,625`** (`5,156` unique `(men, white, must)` cores) |
| States by `men` | `32`: `4` · `31`: `129` · `30`: `5,578` · `29`: `28,914` |
| Worst-case legal adversarial transitions verified | **`71,013,793`** |
| Capture-4 exit transitions (`<= 28` men) | **`41,047,591`** |
| White King squares ever visited | `{e1: 34231, c1: 224, d2: 120, d1: 27, f1: 23}` (strictly ranks 1–2, files `c–f`) |
| `must_black` squares ever tracked | `{a1, b1, c2, g2, h1}` (strictly ranks 1–2) |
| Maximum White piece rank across all states | Rank `4` (never reaches ranks 5–8) |
| **Layer 2 Failures** | **`0`** |

Exported closed automaton certificate:
- [`closed_states4.txt`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt) (`34,625` closed invariant states, 4.1 MB).

---

## 4. Independent Python Cross-Validation & Concrete Stress-Testing (`python-chess 2.0.0` + Stockfish 18)

To rule out any C++ engine bug, policy bug, or abstraction-to-concrete mismatch, we wrote a completely independent Python auditor ([`audit4_concrete.py`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/audit4_concrete.py), run via `python-chess 2.0.0` without `-O` so all assertions are active) implementing the entire strategy and abstract verifier from scratch in Python. **All 4 pillars passed with 0 failures (`91.92s` total):**

1. **Pillar 1 — Concrete Witness Replay & 20-for-20 Mirror Bijection (`1.12s`, `0` failures)**:
   - Verified 20-for-20 exact FIDE symmetry under `chess.Board.mirror()` (board placement, side to move, castling rights, and legal EP) across all 20 legal White first moves.
   - Replayed all **`426`** concrete witness move sequences from [`handoffs4_witnesses.txt`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4_witnesses.txt) on `chess.Board`: **100% Python/C++ opening move agreement**, **100% 4-field FEN match**, **0 White double pawn pushes**, **0 legal EP**, **100% `must_black`/`forbid_black` verification**, and **100% subsumption** into [`closed_states4.txt`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt).
2. **Pillar 2 — Independent Python Abstract Certificate Re-Verifier & Concrete Simulation-Relation Audit (`44.18s`, `0` failures)**:
   - Independently re-verified **`533` closed states** (all `4` 32-man, all `129` 31-man, `200` random 30-man, `200` random 29-man): **`1,150,614` abstract transitions** (`329,284` Cap-4 exits), **`0` failures**, **`0` non-subsumed post-states**.
   - Directly tested the concrete simulation relation on legal `python-chess` boards instantiated from abstract states: **`1,876` concrete moves** (including **`160` live Black `O-O` and `O-O-O` castling transitions**), **`0` failures**.
3. **Pillar 3 — End-to-End Concrete Guided King-Zone Adversarial Fuzzing (`37.96s`, `0` failures)**:
   - Ran the exact deterministic Two-Layer Defender (Layer 1 Pure-Markov opening -> Layer 2 34,625-state finite automaton) directly on `chess.Board` for **both White defending and unmirrored Black defending**, asserting the abstract state invariant at **every single ply**:
     - `1,500` White-defending games from startpos (`1,498` Cap-4 draws, `2` survived 70 plies)
     - `1,500` unmirrored Black-defending games from startpos cycling across all 20 White first moves (`1,500` Cap-4 draws)
     - `2,130` games (`426 × 5`) starting directly from all `426` handoff witness FENs (`2,130` Cap-4 draws)
   - Total: **`5,130` concrete games (`79,780` plies)**, **`0` checkmates at `>= 29` men**, **`0` illegal moves**, **`0` invariant violations**.
4. **Pillar 4 — Live Stockfish 18 Adversarial Stress-Test (`7.70s`, `0` failures)**:
   - Played Stockfish 18 (`/opt/homebrew/bin/stockfish`, attacker restricted via `searchmoves` to non-captures at 29 men so Stockfish tries maximally to checkmate without triggering Capture 4!) against our deterministic Two-Layer Defender:
     - White defending from standard startpos (depth 12): Cap-4 draw in 53 plies.
     - Unmirrored Black defending against **all 20 legal White first moves** (depth 10): `17` Cap-4 draws, `3` survived 50 plies (`0` mates).
     - `20` sampled handoff witness FENs (depth 10): `17` Cap-4 draws, `2` FIDE draws, `1` survived 50 plies (`0` mates).
   - Total: **`41` Stockfish 18 games**, **`0` refutations**, **`0` invariant violations**.

---

## 5. Soundness Audit (Zero-Self-Deception Gates 1–4)

Every potential loophole in the formal-to-FIDE bridge was explicitly audited:

1. **En Passant**: Asserted in both Layer 1 (`opening4.cpp`) and Layer 2 (`verify4_abstract.cpp`) that White never moves a pawn 2 ranks (`abs(vr - ur) == 1`). Therefore Black never has a legal en passant capture in any reachable position.
2. **Black Castling (`O-O` / `O-O-O`)**: Across all `34,625` closed states, White's King stays strictly inside `{c1, d1, d2, e1, f1}` (never `a`-file, `h`-file, or rank `>= 3`), White pieces never exceed rank 4, and rank 8 has zero `must_black` and zero `forbid_black` constraints. Whenever Black legally castles `O-O` (`Ke8-g8, Rh8-f8`), `h8` has `BIT_R` allowed and `f8, g8` are unoccupied by White/`must_black`, so the quiet move `Rh8-f8` is enumerated in `verify4_abstract.cpp` and produces the exact same `direct_check`, `active_disc` (`e8` is on the top edge of the board, so vacating `e8` cannot uncover any slider toward ranks 1–2!), `can_pin`, `can_att_kdest`, and `nxt` state as `O-O` (and symmetrically `Ra8-d8` subsumes `O-O-O`). Directly validated on `160` live Black castling transitions in Pillar 2.
3. **Underpromotions (`Q/R/B/N`)**: All 4 promotion piece types are explicitly enumerated for both quiet pawn pushes to rank 1 and diagonal captures onto rank 1.
4. **Capture-or-Quiet Dichotomy at 29 Men**: At `men_now == 29`, `is_ok` permits a non-pawn White move `wu -> wv` onto a square `wv` not provably empty (`!forb_all_after_b[wv]`), provided geometry, slider path clearance, pin checks, and check/king-destination safety hold. Soundness proof: for any non-pawn piece `N, B, R, Q, K`, capture geometry equals quiet-move geometry. Since Black's turn just ended, Black's King cannot legally occupy `wv` (as `wu` already attacks `wv` along the clear path!). Thus in any concrete position, either `wv` is empty (so `wu -> wv` is legal quiet and transitions to `nxt`) or `wv` holds a non-King Black piece (so `wu x wv` is legal — for `K`, `can_att_kdest` proves no other Black piece attacks `wv` — and triggers Capture 4 = immediate draw at `28` men!). White pawns are explicitly excluded (`if (w_pt == PT_P || C.men_now >= 30) return false`).
5. **Subsumption & Finite-State Strategy Semantics**: `is_subsumed(s)` checks `old_f[i] ⊆ s.f[i]` for all 27 squares (same `CoreKey`), meaning `Concrete(s) ⊆ Concrete(old_f)`. The certified defensive strategy is the **finite-state automaton** over the `34,625` closed states: upon reaching `nxt` subsumed by `old_id`, the defender updates its state register to `old_id` (forgetting extra forbidden knowledge) and follows `old_id`'s verified move table, which is guaranteed legal on all `P ∈ Concrete(nxt) ⊆ Concrete(old_id)`.
6. **Pure-Markov Layer-1 DAG**: Removing all `ply` thresholds from `ready_for_handoff(b)` guarantees `ExactKey` memoization has zero path-order dependence; gray-stack cycle detection confirms 0 cycles.
7. **50-Move / 75-Move / Repetition / Stalemate / Insufficient Material**: Every FIDE draw rule terminates the game without checkmating the defender, strictly helping the defender.
8. **Forced vs. Posited**: Zero external physical/chess assumptions are smuggled in — only standard FIDE rules and the theorem's own statement (`men >= 29` / draw at capture 4). The proof establishes **existence** of a deterministic defensive strategy for both colors via explicit construction and exhaustive machine verification; no claims are made about `>= 28` men (Five-Captures), which remains open.

---

## 6. Reproducibility Commands

All artifacts live cleanly inside [`/Users/computer/checkmate-work/tracks/t34_four_captures/`](file:///Users/computer/checkmate-work/tracks/t34_four_captures/). No external directories (`checkmate-research/`, `extracted/`, `t12_audit_3cap/`) were modified.

```bash
DIR=/Users/computer/checkmate-work/tracks/t34_four_captures

# 1. Verify C++ bitboard move generator (Perft + Three-Captures reproduction)
g++ -std=c++20 -O3 $DIR/test_perft.cpp -o $DIR/test_perft && $DIR/test_perft
g++ -std=c++20 -O3 $DIR/test_repro_3cap.cpp -o $DIR/test_repro_3cap && $DIR/test_repro_3cap

# 2. Run Layer 1: Exhaustive Pure-Markov Opening DAG (White + all 20 Black mirrors)
g++ -std=c++20 -O3 -Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include \
    -L/opt/homebrew/opt/libomp/lib -lomp $DIR/opening4.cpp -o $DIR/opening4
$DIR/opening4

# 3. Run Layer 2: Exhaustive Sound Abstract Invariant BFS on all 426 handoff seeds
g++ -std=c++20 -O3 $DIR/verify4_abstract.cpp -o $DIR/verify4_abstract
$DIR/verify4_abstract $DIR/handoffs4.txt --dump-states $DIR/closed_states4.txt

# 4. Run Layer 3: 4-Pillar Independent Python (python-chess 2.0.0) + Stockfish 18 Audit
/Users/computer/checkmate-work/.venv/bin/python $DIR/audit4_concrete.py
```
