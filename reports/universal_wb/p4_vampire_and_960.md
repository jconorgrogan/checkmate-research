# P4 — Adversarial Standard-Chess Vampire Hunt & Complete 960-Position Chess960 Phase-Boundary Classification

**Author:** Agent `P4` (Adversarial Standard-Chess Vampire Hunter & Chess960 Phase-Boundary Mapper)  
**Workspace Artifacts:** `/Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/`  
**Verification Standard:** Clean-room dual-engine cross-verification across C++20 `clean_chess.hpp` (`clang++ -std=c++20 -O3 -UNDEBUG`) + scratch C++20 Chess960 verifier AND `python-chess` 2.0.0 (`/Users/computer/checkmate-work/.venv/bin/python`, strictly **no `-O`**).  
**Status Discipline:** All claims strictly tagged (`T` proved / `C` computed / `F` forced from stated premises / `X` refuted).

---

## Executive Scoreboard

| Mission Part | Scope & Target | Verified Outcome | Dual-Engine Cross-Check |
| :--- | :--- | :--- | :--- |
| **Part 1 — Standard Chess (`#518 RNBQKBNR`) Red-Team Vampire Hunt** | **`1,040`** distinct adversarial `cr != 0` checkmates (`40` bespoke torture tests across Families `F1–F7` including `R4`'s `P_kill` / corner-trapped knights + `1,000` automated choke-point checkmates evenly harvested across **all `22 / 22` seeds** in 5 pools, covering all **`15 / 15`** non-empty castling masks) | **`0` vampires found — `1,040 / 1,040` defeated** with explicit legal `s0^dagger -> M` witnesses (`0.461 s` C++20 `-Wall -Wextra`, `0` warnings) | **`1,040 / 1,040` PASSED** in both `clean_chess.hpp` (`-UNDEBUG`) and `python-chess` (no `-O`), matching exact `(board, stm, cr, eff_ep)` 4-tuple |
| **Part 2A — Clean-Room Audit of `M9`'s `#746 RKNNBBQR` Claims** | `P1` (`5` plies, `KQkq`), `22`-ply `S_0' -> board(P1)` (`KQ`), `Phi(P2)` (`8` plies, `KQkq`) | **ALL `3 / 3` CONFIRMED** + **NEW shorter `6`-ply Black-side vampire** (`b2b3 c8b6 c2c3 b6c4 d1b2 c4a3`, `KQkq`, 32p) | **PASSED** in both `python-chess` (`chess960=True`) and scratch C++20 verifier (`-Wall -Wextra`, `0` warnings) |
| **Part 2B — Exact `960 / 960` Chess960 Phase-Boundary Classification** | Complete partition of all `960` FIDE Chess960 starting arrays for the 0-capture `{K,Q,k,q}` bipartite cage $\mathcal{B}_0(A)$ | **`108` Class S** (`QNN/NQN/NNQ`, `W = B` trivially via `13`-ply $S_0 \to S_0'$) · **`394` Class V** (bipartite `{K,Q,k,q}` vampires, **`0` W-vs-B asymmetry**: every single array admits BOTH W-win & B-win witnesses) · **`458` Class I** (non-triple immune; **`#518 RNBQKBNR` sits strictly in Class I**) | **`899 / 899` witnesses PASSED** in both `python-chess` and C++20 (`3` M9 + `108` Class S + `394` W-side + `394` B-side); **`0` left-right mirror diffs** across all 6 subclasses |
| **Part 2C — Chess960 No-Castling Pointwise Pairing Failure ($\neg\mathcal{E}_3$ at `cr = ∅`)** | Sub-classification of the `394` Class V arrays when castling rights are **completely dropped (`cr = ∅`)** | **`336` Pure-Castling-Only** · **`32` Mixed (Both Pure & Hard)** · **`26` Hard-Board-Only** $\implies$ **`58 / 960` (`6.04%`)** unconditionally break no-castling pointwise mirror pairing ($\neg\mathcal{E}_3$ / Chess960 `SA-19` failure — hard board-only `cr = ∅` checkmate vampires exist; shortest: **5 plies** in `#65 BNNBRKQR`). *Note:* global count inequality $W_0 \neq B_0$ ($\neg\mathcal{E}_1$) is **NOT** claimed (all `58` arrays admit both W-win and B-win board-only vampires) | Unbounded exhaustive 2D+Center+Unlabeled-Rook BFS in `verify_and_classify_960.py` across all `58` Hard-Board arrays (`116` side checks, `allow_castling=T/F`): **`0` leaks** (`max_states = 94`, `max_diameter = 10`); all-`u_w` audit across all `26` V3 arrays: **`0` leaks** |

---

# Part 1: Adversarial Standard-Chess Vampire Hunt (`RNBQKBNR`, `#518`)

## 1.1 Methodology & Targeted Choke-Point Coverage

Rather than sampling random games (which overwhelmingly trigger trivial early opening double-pushes or slider cycles), we constructed an **adversarial choke-point gauntlet** specifically engineered to starve every standard parity-flip escape hatch identified in `M3`, `M4`, `M6`, `M10`, and cold referee `R4`'s `P_kill` lead:

1. **40 Bespoke Diabolical Checkmates (`F1–F7`):** Built and verified in [build_adversarial_suite.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/build_adversarial_suite.py) and exported to [adversarial_suite_bespoke.json](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/adversarial_suite_bespoke.json) / [bespoke_suite.txt](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/bespoke_suite.txt):
   - **`F1_DarkAlphabet` (8 cases):** Exact `M6` `a7xNb6 + f7xNg6 + b2xNa3` (`29p, 16P, KQkq`), 0-knight `28p`/`27p` trapped-bishop fortresses (`KQkq`, `Qq`, `Kk`), `c2xb3 + g2xh3`, and Black-win (`0-1`) `Qf2#`.
   - **`F2_Door6_Starved` (9 cases):** Exact `M4` Candidate `V1` (`29p, 16P, KQkq`), pure `{a,f,h}` 0-knight `Bxg6#`, 0-Black-knight pawn mate `exf7#`, 0-White-knight Black pawn mate `exf2#`, frozen back-rank captures (`Nxc8, Nxd8, Nxf8`) + promotion checkmates (`f8=Q#`, `f8=R#`, and **underpromotion `f8=N#` with `KQ` intact and `0` Black knights!**).
   - **`F3_RegimeB_SingleCR` (6 cases):** Single-castling-right `{K}`, `{Q}`, `{k}` checkmates reached strictly via `M3` pawnless loss channels `L1` (`Nxa8`), `L2` (`Rb1-a1` / `Rg1-h1` / `Rb8-a8`), `L3'` (`Nxd8 Kxd8` / `Kd8` king cages), and `L4` (pawnless `O-O` after `Nxf8` / `Nxd1+Nxf1`).
   - **`F4_EnPassant` (3 cases):** Direct discovered checkmate **`exf6 e.p.#` retaining ALL FOUR castling rights `KQkq`** (`F4_01`, 23p, 51p), its Black-win counterpart **`exf3 e.p.#` retaining `KQkq`** (`F4_03`, 24p, 50p), and `M10` Lemma P3 `E6 + immediate gxh3 e.p.` (`F4_02`, 27p, `KQkq`).
   - **`F5_Fianchetto_Smothered` (3 cases):** `M3` Foil 1 (`29p, KQkq, Ng7#`), 32-piece 0-capture `KQkq` smothered mate `Nd6#` (`9` plies), and 30p knight-plug `Nd6#`.
   - **`F6_TrappedKnights_R4` (6 cases):** Exact `R4` `P_kill` prefix (`1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nbd4 Ne4 7. Nb5 Nd6 8. Nxd6+`) continued with `exd6` and `cxd6` (`KQkq`), trapped `nc1` + 0 free Black knights (`f2xNe3`), true 0-quiet-move corner-trapped `na1` (`Kkq`), true 0-quiet-move corner-trapped White `Nh8` (`KQq`, Black-win `Qf2#`), and **double back-rank trapped knights `nc1 + nf1` (`KQkq`)**.
   - **`F7_AntiEscapeHatch` (5 cases):** Post-Round-1 torture tests specifically built to break our first 7 solver layers — `P_kill` with **`4. a3` (no `4. Nf3` and no `a3-a4`!)** (`F7_01`), 0-knight pure `{a,f,h}` with **zero 1+1 pawn pushes** (`F7_02`), 0-knight with **zero `e2-e3`** opening only **`12. d3` (5-cycle ONLY, zero 3-cycles!)** (`F7_03`), `R4` trapped `nc1` + frozen `f2xNe3` (never pushes `e3-e4`) + `10. d3` 5-cycle only (`F7_04`), and `M4 V1` double-capture `f2xe3, e3xd4` with **zero `e2-e3` and zero `e3-e4`** + `12. d3` (`F7_05`).
2. **1,000 Automated Guided Choke-Point Checkmates (`200` per pool × 5 pools, ALL `22 / 22` seeds at exact quota):** Harvested in C++20 [redteam_vampire_hunter.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/redteam_vampire_hunter.cpp) via biased `cr != 0` rollouts from all 22 adversarial seed prefixes (`40` mates per seed in the two 5-seed pools `Auto_R4_TrappedKnights` and `Auto_Hardcore_TrappedAndFrozen` — including `DoubleTrapped_Nc1Nf1` and `ZeroKnight_FrozenE3_d3` — and `50` mates per seed in the three 4-seed pools `Auto_M6_DarkAlpha`, `Auto_Door6_Starved`, `Auto_RegimeB_SingleCR`), keeping trapped knights pinned on `{a1, c1, f1, h8}` and deduplicating on exact 4-tuple `StateKey`.

### Impossibility Mini-Theorem (`T` — Castling Checkmate `O-O#` / `O-O-O#` with `cr != 0`)
> **Proposition 1.1 (`T`).** *In standard `8×8` chess, no legal checkmate $M$ delivered by `O-O#` or `O-O-O#` can satisfy $\mathrm{cr}(M) \ne \emptyset$.*
>
> **Proof.** Castling strips both of the mover's own castling rights. Hence $\mathrm{cr}(M) \ne \emptyset$ requires the mated opponent to retain at least one castling right, fixing the mated King on its home square (`e8` for Black, `e1` for White). By color symmetry, assume White castles (`e1 -> g1/c1`, `h1/a1 -> f1/d1`) against `Ke8`. None of the destination squares `{c1, d1, f1, g1}` attacks `e8`. Moreover, vacating `{e1, a1, h1}` cannot discover a line attack onto `e8`: all three squares lie on the rank-1 board edge (leaving zero squares behind them on any vertical or diagonal ray toward `e8`), and neither `a1` nor `h1` is collinear with `e8` along any orthogonal or diagonal ray. Hence `O-O#` / `O-O-O#` can never deliver check to an unmoved enemy King. $\square$

*(By contrast, direct discovered **`e.p.#` with ALL FOUR castling rights `KQkq`** DOES exist for both winners — explicitly verified in `F4_01` and `F4_03`, and both defeated from $s_0^\dagger$!)*

---

## 1.2 Scoreboard & Dual-Engine Verification (`1,040 / 1,040` Defeated, `0` Vampires)

Every one of the **`1,040`** distinct adversarial checkmates was attacked from $s_0^\dagger$ (Black moves first) in C++20 [redteam_vampire_hunter.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/redteam_vampire_hunter.cpp) (`-UNDEBUG`) and then **independently replayed and cross-verified in Python** via [dual_verify_part1.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/dual_verify_part1.py) (`python-chess`, no `-O`) against [redteam_results.txt](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/redteam_results.txt) (machine summary in [part1_dual_verified_summary.json](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/part1_dual_verified_summary.json)):

- **Total distinct checkmates tested (`StateKey` 4-tuple unique):** **`1,040`** (`507` W-win, `533` B-win; piece counts `20p–32p`, with `854 / 1,040` in the `25–30p` choke band; all **`22 / 22`** automated seeds at exact quota: `40 × 10 + 50 × 12 = 1,000`).
- **Castling-mask coverage:** **All `15 / 15` non-empty subsets of `{K, Q, k, q}`:** `KQkq` (179), `K` (176), `KQ` (110), `Q` (110), `KQk` (69), `k` (65), `KQq` (65), `Kkq` (58), `kq` (49), `q` (44), `Kq` (33), `Qkq` (28), `Qq` (19), `Kk` (19), `Qk` (16).
- **Defeated (verified `s0^dagger -> M`, exact 4-field match):** **`1,040 / 1,040` (`100.0%`)** — **`0` surviving vampire candidates** (`C`, empirical falsification across targeted choke points; does not by itself constitute a global proof of `W = B`).

### Breakdown by Adversarial Family

| Family | Tested | Defeated | Surviving | Notes |
| :--- | :---: | :---: | :---: | :--- |
| `F1_DarkAlphabet` (bespoke) | 8 | **8** | 0 | `M6` `28–29p` 0-knight fortresses (`KQkq`, `Qq`, `Kk`, W+B) |
| `F2_Door6_Starved` (bespoke) | 9 | **9** | 0 | `M4 V1`, pure `{a,f,h}`, `exf7#`, `exf2#`, `f8=Q/R/N#`, `Nxc8+Nxf8` |
| `F3_RegimeB_SingleCR` (bespoke) | 6 | **6** | 0 | Single-CR `{K}/{Q}/{k}` via `L1/L2/L3'/L4` |
| `F4_EnPassant` (bespoke) | 3 | **3** | 0 | `KQkq` direct `exf6 e.p.#` & `exf3 e.p.#`, `M10 P3` `gxh3 e.p.` |
| `F5_Fianchetto_Smothered` (bespoke) | 3 | **3** | 0 | `M3` Foil 1 `Ng7#`, 32p/30p smothered `Nd6#` |
| `F6_TrappedKnights_R4` (bespoke) | 6 | **6** | 0 | `R4` `P_kill` (`exd6`/`cxd6`), `na1`, `Nh8`, double `nc1+nf1` |
| `F7_AntiEscapeHatch` (bespoke) | 5 | **5** | 0 | `P_kill` `4.a3`, 0-knight `0` 1+1 pushes, `d2-d3` 5-cycle only |
| `Auto_R4_TrappedKnights` | 200 | **200** | 0 | Guided rollouts from all 5 `R4` trapped-knight seeds (`40` each, incl. `DoubleTrapped_Nc1Nf1`) |
| `Auto_Hardcore_TrappedAndFrozen` | 200 | **200** | 0 | Guided rollouts from all 5 seeds (`40` each: `P_kill 4.a3/4.h3`, `Nxh8`, `ZeroKnight_FrozenE3_d3`) |
| `Auto_M6_DarkAlpha` | 200 | **200** | 0 | Guided rollouts from all 4 `M6` 0-knight seeds (`50` each) |
| `Auto_Door6_Starved` | 200 | **200** | 0 | Guided rollouts from all 4 `E6` starved seeds (`50` each) |
| `Auto_RegimeB_SingleCR` | 200 | **200** | 0 | Guided rollouts from all 4 Regime-B `{K}/{Q}/{k}` seeds (`50` each) |
| **TOTAL** | **1,040** | **1,040** | **0** | **100% dual-engine verified (`clean_chess.hpp` + `python-chess`)** |

---

## 1.3 Winning Escape-Hatch Taxonomy & Why Every Choke Point Broke

Every candidate fell to one of **10 clean-room constructive parity-flip mechanisms** (`S2–S10`):

| Escape-Hatch Layer | Count | Mechanism & Which Choke Points It Defeated |
| :--- | :---: | :--- |
| **`S4` Order-Reversal & Early Double-Push Split** | 433 | `429` `S4_OrderReversal` (pulls a slider-opening pawn push `e2-e3`, `d2-d3`, `b2-b3`, `e7-e6`, `c2-c3`, etc. to ply 0/1 while knights are alive, runs a 3-/5-cycle, replays game: `F1_03/06`, `F3_06`, `F4_02/03`, `F6_01/02/05`, `F7_02/04`) + `4` `S4_EarlyBlackDoublePushSplit`. |
| **`S6` Odd-Ply Passenger Knight Transport** | 242 | Carries a Black knight shuttle (`g8f6`) across knight-capture sequences so a White 3-/5-cycle flips parity on an odd ply right as a slider wakes up (`F1_01/02/04/05/07/08` — breaks all `M6` `b2xNa3` / `c2xNb3` / `g2xNh3` fortresses!). |
| **`S3` Zipper + Mid-Game Odd Cycle** | 212 | Direct `(b_k, w_k)` zipper from $s_0^\dagger$ up to any slider/king/stripped-rook odd cycle (`F2_05/06/07`, `F3_01–05`, `F4_01`, `F5_01/02`). |
| **`S2` Zipper + Double-Push Split** | 79 | Splits an early or mid-game pawn double-push `x2-x4` into `x2-x3` + `x3-x4` (`+1` move on the pushing side). |
| **`S7` Wall-Hopping Zipper + Shuttle Bridge** | 56 | Bridges across mid-game capture/check walls by pulling a future Black move or launching a reversible shuttle bridge (`F6_03`, `F6_04`, `F6_06`). |
| **`S8A` Delayed-Single-Move Sync Bridge** | 6 | **NEW:** Skips one early White move (`4. Nf3` or `4. a3`) to enter exact `(W, B)` sync across a check/capture wall (`8. Nxd6+ cxd6` in `R4`'s `P_kill`!), drops the delayed move *after* `cxd6`, and immediately executes Black's newly freed `Qd8-a5-b6-d8` 3-cycle (`F7_01`). |
| **`S10` Step-vs-Capture Knight Color Swap** | 6 | **NEW:** Generalized `M4` Lemma 2c / `M6` Lemma 3.1. Whenever a pawn captures a knight and later pushes 1 step (`f2xNe3, ..., e3-e4` or `h7xNg6, ..., g6-g5`), swaps to `(f2-f3, f3xNe4)` / `(h7-h6, h6xNg5)` on the **opposite-color square**, shifting the knight's route parity by $\pm 1$ with **zero slider cycles needed** (`F2_03`, `F2_04`, `F2_08`, `F2_09`, `F7_03`, `F7_05`). |
| **`S5B` 1+1 Pawn Merge** | 4 | Merges two single pushes into one double push (`-1` move). |
| **`S9A` Split-Odd-Cycle Transport** | 1 | **NEW:** Pulls a late White slider-opener (`12. e3`) to ply 1, runs legs 1–2 of a White 3-/5-cycle (`Bf1-e2-c4`) while Black still has knights on ply 4–6, parks `Bf1` on `c4`, replays **all 22 plies of knight captures in exact original `(W,B)` order** (no zippering across captures!), and replaces `12. e3` with leg 3 (`Bc4-f1`) (`F2_02`). |
| **`S7B` `M4` Direct Path Swap** | 1 | Exact `f2xe3, e3xd4, e2-e3` $\leftrightarrow$ `e2xd3, d3-d4, f2xe3` color-flip witness (`F2_01`, 22 plies). |

### Key Structural Diagnosis of Cold Referee `R4`'s `P_kill` Lead
We specifically tested `R4`'s non-checkmate vampire `P_kill` (`1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nbd4 Ne4 7. Nb5 Nd6 8. Nxd6+`, `KQkq`, `30p`) and **every trapped-knight variant** (`4. Nf3`, `4. a3`, `4. h3`, `Nxa1`, `Nxh8`, double `Nxc1 + Nxf1`): **`368` `R4` trapped-knight checkmates** (`8` bespoke [`F6_01..06`, `F7_01`, `F7_04`] + `360` automated across all 9 trapped-knight seeds, including **`203` exact `P_kill` checkmates** = `3` bespoke + `200` automated). **Why `P_kill` fails to become a checkmate vampire (`0 / 368` trapped-knight survivors; `0 / 203` exact `P_kill` survivors):**
1. **Before `8. Nxd6+`:** Once `6. Nbd4` vacates `b3`, Black's `nc1` is **not actually trapped on `c1`** — both `Nc1-b3-c1` and `Nc1-d3-c1` are legal quiet 2-move shuttles (directly exploited by `F6_01`, `F6_03`, `F6_06`!). Even in true 0-quiet-move corner traps (`na1` behind `Nb3+c2` in `F6_04`, `Nh8` behind `Nf6+g7` in `F6_05`), `b3` or `f6` must vacate or an opening slider wakes up before mate lands.
2. **At `8. Nxd6+`:** `P_kill` is a non-checkmate vampire only *because* Black is instantaneously in check. To continue toward checkmate with `KQkq` intact, Black **must** play `8... cxd6` or `8... exd6` — which immediately unlocks `Qd8` (3-cycle `Qd8-a5-b6-d8`) or `Bf8`!
3. **Forced delayable White move before `8. Nxd6+` (`T`):** Reaching `b5` with `Nb1` from `b1` takes an *even* number of knight hops (`b1` and `b5` are both light squares), whereas Black's `b8-c6-d4-b3-c1` (`4`) + `g8-f6-e4-d6` (`3`) takes `7` moves. Hence White *must* spend at least one non-`Nb1` move (`4. Nf3`, `4. a3`, `4. h3`, etc.) before `8. Nxd6+` — which **`S8A_DelayW`** systematically delays across `8. Nxd6+ cxd6` and pairs with `Qd8`'s newly awakened 3-cycle!

### Showcase Hardest Verified `s0^dagger -> M` Witnesses (Dual-Engine Verified)
- **`F2_02` (0-Knight Pure `{a,f,h}` Door-6, `28p`, `KQkq`, `S9A_Split3Cycle_W_e2e3_k22`, 34p):**  
  `0... Nf6 1. e3 Ng8 2. Be2 Nf6 3. Bc4 Ng8 4. Nf3 Nc6 5. Ng5 Na5 6. Ne6 fxe6 7. Nc3 Nb3 8. axb3 Nf6 9. Na4 Nh5 10. Nc5 Ng3 11. hxg3 a6 12. Nd3 a5 13. Nf4 a4 14. Ng6 hxg6 15. Bf1 g5 16. Bd3 e5 17. Bg6#`
- **`F2_03` (0-Black-Knight Door-6 Pawn Mate `exf7#`, `29p`, `KQkq`, `S10_KnightCapColorSwap`, 24p):**  
  `0... Nf6 1. Nf3 Nc6 2. Nc3 Na5 3. Na4 Nb3 4. Nc5 Ng4 5. axb3 Nf6 6. Nd3 Ne4 7. Ng5 a6 8. f3 h6 9. fxe4 a5 10. e5 h5 11. e6 a4 12. exf7#`
- **`F2_04` (0-White-Knight Door-6 Black Pawn Mate `exf2#`, `29p`, `KQkq`, `S10_KnightCapColorSwap`, 21p):**  
  `0... Nf6 1. Nc3 Nc6 2. Na4 Na5 3. Nb6 axb6 4. Nf3 Nc4 5. Ne5 Ng4 6. a3 f6 7. h3 fxe5 8. a4 e4 9. h4 e3 10. a5 exf2#`
- **`F7_01` (`R4` `P_kill` with `4. a3`, no `4. Nf3`, `29p`, `KQkq`, `S8A_DelayW_a2a3_landAt16`, 33p):**  
  `0... Nc6 1. Na3 Nd4 2. Nc4 Nb3 3. Na5 Nxc1 4. Nb3 Nf6 5. Nd4 Ne4 6. Nb5 Nd6 7. Nxd6+ cxd6 8. a3 Qa5 9. Nf3 Qb6 10. Ng1 Qd8 11. f3 Qa5 12. Nh3 Qb4 13. Nf4 Qa4 14. h3 Qc4 15. Ng6 Qg4 16. Nh4 Qg3#`
- **`F7_03` (0-Knight, ZERO `e2-e3`, `12. d3` 5-Cycle Only, `28p`, `KQkq`, `S10_KnightCapColorSwap`, 28p):**  
  `0... Nc6 1. Nf3 Na5 2. Ng5 Nb3 3. Ne6 fxe6 4. Nc3 Nf6 5. axb3 Ng4 6. Na4 Nh6 7. Nc5 Nf5 8. Ne4 Ng3 9. Ng5 a6 10. hxg3 h6 11. d3 hxg5 12. Qd2 g4 13. Qg5 a5 14. Qg6#`
- **`F7_04` (`R4` Trapped `nc1` + Frozen `f2xNe3` + `10. d3` 5-Cycle Only, `28p`, `KQkq`, `S4_OrderReversal_W_d2d3`, 42p):**  
  `0... Nf6 1. d3 Ng8 2. Na3 Nc6 3. Nc4 Nd4 4. Na5 Nb3 5. Nf3 Nxc1 6. Nb3 Nf6 7. Nh4 Ng4 8. Ng6 fxg6 9. Qd2 Ne3 10. Qc3 Ng4 11. Qb4 Ne3 12. Qd2 Ng4 13. Qd1 Ne3 14. Nd4 a6 15. fxe3 g5 16. Qd2 g4 17. Nf5 g3 18. Qc3 a5 19. Qxg7 a4 20. Nh6 a3 21. Qf7#`

---

# Part 2: Clean-Room Verification & Complete `960 / 960` Chess960 Phase-Boundary Map

## 2.1 Independent Clean-Room Verification of `M9` (`#746 RKNNBBQR`) + New 6-Ply B-Side Vampire

Both [verify_and_classify_960.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/verify_and_classify_960.py) (`python-chess`, `chess960=True`, no `-O`) and our independent scratch C++20 Chess960 verifier [clean_chess960_verify.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/clean_chess960_verify.cpp) (`-UNDEBUG`) **confirmed 100% of `M9`'s claims on Scharnagl SP `#746` (`RKNNBBQR`)** and improved `M9`'s Black-side witness from `8` plies down to **`6` plies**:

| Witness (SP `#746 RKNNBBQR`) | Start | Plies | Final Castling | Verified SAN & UCI | Status |
| :--- | :---: | :---: | :---: | :--- | :---: |
| **`M9` `P1` (W-win Pure Castling Vampire)** | $S_0$ (WTM) | **5** | `KQkq` | `1. Nb3 b6 2. Nc5 Nb7 3. Na6#` (`c1b3 b7b6 b3c5 d8b7 c5a6`) | **`T` CONFIRMED** (dual-engine) |
| **`M9` `W22` (Broken-Castling `board(P1)`)** | $S_0'$ (BTM) | **22** | `KQ` | `0... b6 1. Ne3 Kb7 2. Nd1 Ka6 3. Ne3 Ka5 4. Nd1 Kb5 5. Ne3 Ka6 6. Nd1 Kb7 7. Ne3 Kb8 8. Nd1 Nb7 9. Nb3 Nd8 10. Nc5 Nb7 11. Na6#` | **`T` CONFIRMED** (exact `board_fen()` match to `P1`) |
| **`M9` $\Phi(P_2)$ (B-win Pure Castling Vampire)** | $S_0$ (WTM) | **8** | `KQkq` | `1. b3 Nc6 2. Nb2 Na5 3. Ncd3 Nc4 4. Nc1 Na3#` (`b2b3 d8c6 d1b2 c6a5 c1d3 a5c4 d3c1 c4a3`) | **`T` CONFIRMED** (dual-engine) |
| **NEW `P4` `B6` (Shorter B-win Vampire!)** | $S_0$ (WTM) | **6** | `KQkq` | `1. b3 Nb6 2. c3 Nc4 3. Nb2 Na3#` (`b2b3 c8b6 c2c3 b6c4 d1b2 c4a3`) | **`T` NEW SHORTEST** (`c` $\in F_{\text{safe}} = \{a,b,c\}$, `na3` checks `Kb1` and guards `c2`) |

---

## 2.2 Exact Structural Theory of the 0-Capture `{K,Q,k,q}` Bipartite Cage $\mathcal{B}_0(A)$

For any FIDE Chess960 starting array $A \in \{\text{0..959}\}$ (`R-K-R`, opposite-color bishops `B_1, B_2`, queen `Q`, knights `N_1, N_2`):

> **Theorem 2.1 (Exact Characterization of $\mathcal{B}_0(A)$, `T` + `C`).**
> Let $C_Q \subseteq \{0,\dots,7\}$ be the connected component of `Q` inside $\{x : A[x] \in \{Q, N_1, N_2\}\}$ on rank 1/8.
> 1. **Q-Triple Collapse (Class S):** If $|C_Q| = 3$ (the block `QNN`, `NQN`, or `NNQ` appears contiguously on rank 1/8), then vacating both knights gives `Q` a 3-square horizontal line on rank 1/8 and hence a 3-cycle with **0 pawn moves and `{K,Q,k,q}` intact**, yielding an explicit **13-ply witness $S_0 \to^{13} S_0'$** preserving `{K,Q,k,q}`. Therefore **$W = B$ holds unconditionally and universally** for all such arrays (`0` vampires of any kind). The exact count is $6 \times 3 \times 6 = \mathbf{108 / 960}$ (`11.25%`).
> 2. **Exact Safe Single-Step Pawn Set $F_{\text{safe}}(A)$ (when $|C_Q| \le 2$):** In any 0-capture game preserving `{K,Q,k,q}`, `K`, `R_q`, `R_k` are strictly frozen on their home squares, and `Q` can move horizontally only within $C_Q$ ($|C_Q| \le 2$, strictly bipartite). A single-step pawn push on file $f$ unlocks a non-castling slider odd cycle (3-, 5-, or 7-cycle) **if and only if**:
>    $$|f - x_{B_1}| = 1 \quad\text{or}\quad |f - x_{B_2}| = 1 \quad\text{or}\quad \min_{x \in C_Q} |f - x| \le 1.$$
>    *(Crucial boundary case verified: even edge bishops `Ba1`/`Bh1` or `Bb1`/`Bg1` unlock a 5-cycle such as `Bb1-a2-b3-c4-a2-b1` when `a2-a3` is pushed, and `Q` sliding onto an adjacent vacated knight square in $C_Q$ activates every file within distance $\le 1$ of $C_Q$.)*  
>    Let $F_{\text{safe}}(A)$ be the complement of these slider-releasing files. Inside the **0-capture `{K,Q,k,q}` bipartite cage $\mathcal{B}_0(A)$** (32 pieces, `cr = KQkq`, only 1-step pawn pushes on $f \in F_{\text{safe}}(A)$, plus any knight moves and 1-step $C_Q$ queen shuffles):
>    - **Both** $m_W \bmod 2$ and $m_B \bmod 2$ are **exact invariants of the board position** (`knights` are bipartite on the 8×8 board, `Q` in $|C_Q| \le 2$ is bipartite on $C_Q$, and each 1-step pawn on $F_{\text{safe}}(A)$ moves at most once).
>    - Consequently, **EVERY checkmate $M \in \mathcal{B}_0(A)$ reachable from $S_0$ is an UNCONDITIONAL `{K,Q,k,q}` Chess960 checkmate vampire** (since $S_0 \to M$ forces $m_W - m_B = 1$ [W-win] or $0$ [B-win], whereas $S_0' \to M$ forces $m_W' - m_B' = 0$ [W-win] or $-1$ [B-win], contradicting $m_W' \equiv m_W$, $m_B' \equiv m_B \pmod 2$). $\square$

---

## 2.3 Exact Complete Partition of All `960 / 960` Chess960 Starting Positions

Running our exact exhaustive classifier [verify_and_classify_960.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/verify_and_classify_960.py) and cross-verifying **all `899 / 899` witnesses** in C++20 [clean_chess960_verify.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/clean_chess960_verify.cpp) yields the **complete, 100% left-right mirror-symmetric (`0` diffs across all 6 subclasses!) phase map** of all `960` Chess960 arrays (full data in [chess960_classification.json](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/chess960_classification.json) and [chess960_witnesses.txt](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt)):

| Class / Subclass | Exact Count | Share of `960` | Exact Mathematical Meaning | Verification |
| :--- | :---: | :---: | :--- | :--- |
| **Class S (`QNN / NQN / NNQ`)** | **108** | **11.25%** | $S_0 \to^{13} S_0'$ with `{K,Q,k,q}` intact $\implies$ **`W = B` holds unconditionally** (`0` vampires) | `108 / 108` 13-ply witnesses verified in Python + C++20 |
| **Class V (Admits $\mathcal{B}_0(A)$ `{K,Q,k,q}` Vampires)** | **394** | **41.04%** | Admits unconditional 0-capture `{K,Q,k,q}` bipartite checkmate vampires (**BOTH W-win AND B-win in ALL `394 / 394` arrays; `0` W-vs-B asymmetric arrays!**) | **`788 / 788`** (`394` W + `394` B) legal PGNs + exact $\mathcal{B}_0(A)$ invariant verified in Python + C++20 |
| $\quad\hookrightarrow$ **V1 · Pure-Castling-Only** | **336** | **35.00%** | Every $\mathcal{B}_0(A)$ mate unlocks a back-rank/center parity-flipping return cycle once castling rights are dropped (includes `#746 RKNNBBQR` & `#4 QBBNNRKR`) | Abstract full-relaxation return BFS across all `336` arrays (`allow_castling=T/F`, `0` diffs) + concrete full-game `22`-ply (`#746`, `KQ`) & `14`-ply single-bit (`#4`, `KQk`) `S_0' -> board(P)` PGNs |
| $\quad\hookrightarrow$ **V2 · Mixed (Both Pure & Hard)** | **32** | **3.33%** | Same starting array admits **both** a Pure-Castling vampire **and** a Hard Board-Only (`cr = ∅`) vampire (e.g., `#8 QBNNBRKR`, `#81 BNNBRKRQ`) | Unconditional lock (`T`): unbounded exhaustive 2D+Center+Unlabeled-Rook BFS (`0` leaks) |
| $\quad\hookrightarrow$ **V3 · Hard-Board-Only** | **26** | **2.71%** | **EVERY** $\mathcal{B}_0(A)$ mate remains unconditionally unreachable from $S_0'$ **EVEN WHEN CASTLING RIGHTS ARE COMPLETELY DROPPED (`cr = ∅`)**! | Unconditional lock (`T`): unbounded exhaustive 2D+Center+Unlabeled-Rook BFS (`0` leaks across all `116` side checks, `max_states = 94`, `max_diameter = 10`; `0 / 26` leaks across all attacking-side subsets `u_w <= F_safe(A)`) |
| **Class I (Non-Triple Immune to $\mathcal{B}_0(A)$)** | **458** | **47.71%** | No 0-capture `{K,Q,k,q}` bipartite checkmate exists in $\mathcal{B}_0(A)$. **Standard Chess `#518 RNBQKBNR` sits strictly inside Class I!** | Exhaustive check of all $(sq_m, u_b, \text{plug}, q_{\text{pos}})$ in $\mathcal{B}_0(A)$ |
| **Total Immune to $\mathcal{B}_0(A)$ (`S + I`)** | **566** | **58.96%** | Immune to 0-capture `{K,Q,k,q}` bipartite vampires (note: Class I does not rule out *capture-based* vampires; that remains open outside `#518`) | Exact complement of Class V (`566 + 394 = 960`) |

> **Epistemic Scope Note (V1 vs V2/V3):** Because the 2D+Center+Unlabeled-Rook BFS is a strict *relaxation* of legal Chess960 play, a `0`-leak result proves the `58` Hard-Board (`V2 + V3`) locks **unconditionally (`T`)**. Conversely, the `336` `V1` Pure-Castling-Only unlock classification is certified by exact abstract return-to-board BFS across all `336` arrays (with `0` `allow_castling=T/F` diffs), complemented by concrete dual-verified full-game `S_0' -> board(P)` PGNs on `#746 RKNNBBQR` (`22` plies, `KQ`) and `#4 QBBNNRKR` (`14` plies, `KQk`).

### Exact King-File Symmetry Table (`0` Mirror Diffs Under `a <-> h`)

| King File | Total | Class S (`Q`-Triple) | Class V (Total) | V1 Pure-Only | V2 Mixed | V3 Hard-Only | Class I (Immune) |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`b`** | 108 | 24 | **38** | 37 | 1 | 0 | 46 |
| **`c`** | 168 | 18 | **90** | 78 | 6 | 6 | 60 |
| **`d`** | 204 | 12 | **69** | 53 | 9 | 7 | 123 |
| **`e`** | 204 | 12 | **69** | 53 | 9 | 7 | 123 |
| **`f`** | 168 | 18 | **90** | 78 | 6 | 6 | 60 |
| **`g`** | 108 | 24 | **38** | 37 | 1 | 0 | 46 |
| **TOTAL** | **960** | **108** | **394** | **336** | **32** | **26** | **458** |

### Shortest-Witness Ply Distributions Inside Class V (`394` Arrays)
- **White-side (`1-0`) verified witnesses:** `5` plies (**197** arrays), `7` plies (131), `9` plies (30), `11` plies (14), `13` plies (22).
- **Black-side (`0-1`) verified witnesses:** `6` plies (**238** arrays), `8` plies (108), `10` plies (22), `12` plies (26).
- **W-vs-B Asymmetry in $\mathcal{B}_0(A)$:** **`0 / 960`** — every single Class V array admits BOTH a White-win and a Black-win unconditional `{K,Q,k,q}` vampire! (Because Chess960 starting arrays are rank-symmetric between White and Black, every White smother-mate template reflects to Black, needing at most 1 extra White safe-file tempo push to adjust parity — hence `5` plies for White vs `6` plies for Black.)

---

## 2.4 Major New Discovery: `58 / 960` Chess960 Positions Unconditionally Break No-Castling Pointwise Mirror Pairing ($\neg\mathcal{E}_3$ at `cr = ∅` / Chess960 `SA-19` Failure)!

In standard chess (`#518`), `SA-19` / `M2` proved **universal pointwise mirror pairing** at `cr = ∅` ($\mathcal{E}_3$: zero board-only / castling-free checkmate vampires exist, which implies global count equality $W_0 = B_0$). In Chess960, **`58 / 960` (`6.04%`)** starting arrays (`26` Hard-Board-Only + `32` Mixed) **unconditionally break pointwise mirror pairing ($\neg\mathcal{E}_3$ / Chess960 `SA-19` failure) even when castling is disallowed (`cr = ∅`)**, admitting explicit 5-ply 0-capture checkmates that remain **strictly unreachable from $S_0'$ even if castling rights are deleted (`cr = ∅`)**! *(Epistemic boundary: because all `58` arrays admit BOTH White-win `1-0` and Black-win `0-1` board-only vampires, global cardinality inequality $W_0 \neq B_0$ [$\neg\mathcal{E}_1$] is **NOT** claimed or proved here.)*

### Textbook 5-Ply Hard Board-Only (`cr = ∅`) Vampire — SP `#65 BNNBRKQR` (`T`)
- **White-win witness (`5` plies, `32` pieces, `0` captures, `cr = KQkq`, $F_{\text{safe}} = \{a, d\}$):**  
  `1. Nb3 d6 2. Nc5 Na6 3. Nd7#` (`c1b3 d7d6 b3c5 b8a6 c5d7`)  
  FEN: `b1nbrkqr/pppNpppp/n2p4/8/8/8/PPPPPPPP/BN1BRKQR b KQkq - 3 3`
- **Black-win witness (`6` plies, `32` pieces, `0` captures, `cr = KQkq`):**  
  `1. a3 Nb6 2. d3 Nc4 3. Nc3 Nd2#` (`a2a3 c8b6 d2d3 b6c4 b1c3 c4d2`)
- **Unconditional Proof (`T`, valid even with `cr = ∅`):** Because all 32 pieces survive and only `d7-d6` pushed on rank 7 (with `a2..h2` untouched on rank 2):
  1. On rank 1 (`Ba1, Nb1, Nc1, Bd1, Re1, Kf1, Qg1, Rh1`), `Ba1` and `Bd1` are blocked by `a2..e2`, and `{Re1, Kf1, Qg1, Rh1}` occupy all 4 squares `{e1, f1, g1, h1}` behind `{e2, f2, g2, h2}` with immovable `Bd1` on `d1` (blocking `O-O-O`) and immovable `Qg1` on `g1` (blocking `O-O`). **Only `Nb1, Nc1` can ever move** $\implies m_W \bmod 2$ is strictly conserved regardless of castling rights.
  2. On rank 8 (`ba8, nb8, nc8, bd8, re8, kf8, qg8, rh8`), `d7-d6` vacates only `d7`, which `bd8` cannot use (diagonal blocked by `c7, e7`) and `{re8, kf8, qg8, rh8}` cannot reach. **Only `d7-d6`, `nb8`, `nc8` can ever move** $\implies m_B \bmod 2$ is strictly conserved regardless of castling rights.
  3. Thus $m_W' + m_B' \equiv m_W + m_B \equiv 3 + 2 \equiv 1 \pmod 2$, contradicting $m_W' = m_B'$ ($m_W' + m_B' \equiv 0 \pmod 2$) required for any legal path from $S_0'$ (BTM) to `board(P)` (BTM) — **even with `cr = ∅`**! $\square$

### Complete List of All `26` Hard-Board-Only Arrays (Every $\mathcal{B}_0(A)$ Mate Breaks Pointwise Mirror Pairing $\neg\mathcal{E}_3$ Even at `cr = ∅`)
`#55 NNBRQKRB`, `#65 BNNBRKQR`, `#70 NNBRKBQR`, `#71 NNBRKQRB`, `#135 NRBQNKRB`, `#151 NRBNQKRB`, `#248 NBRKBQNR`, `#252 NBRKQNBR`, `#264 NBRKBNQR`, `#268 NBRKNQBR`, `#332 NBRQKRBN`, `#348 NBRKQRBN`, `#423 RNBQNKRB`, `#439 RNBNQKRB`, `#604 RBQNKRBN`, `#605 RQNBKRBN`, `#620 RBNQKRBN`, `#621 RNQBKRBN`, `#706 BRKQNBNR`, `#722 BRKNQBNR`, `#802 BRKQNBRN`, `#818 BRKNQBRN`, `#882 BRQKRBNN`, `#886 RQBKRBNN`, `#891 RQKRBNNB`, `#898 BRKQRBNN`.

### Bonus Showcase: Single-Bit Pure Castling Vampire — SP `#4 QBBNNRKR` (`5` plies vs `14` plies)
Unlike `#746 RKNNBBQR` (which required `22` plies dropping both `{k, q}`), SP `#4 QBBNNRKR` exhibits a **1-bit pure castling vampire** where dropping **only Black's queenside rook bit `q`** (preserving `KQk`) via the 3-move back-rank rook cycle `Rf8-e8-d8-f8` reaches the exact checkmate board from $S_0'$ in **`14` plies**:
- **`S_0 -> P` (`5` plies, `cr = KQkq`):** `1. Ne3 g6 2. Nf5 Ng7 3. Nh6#` (`d1e3 g7g6 e3f5 e8g7 f5h6`)
- **`S_0' -> board(P)` (`14` plies, `cr = KQk`):** `0... g6 1. Ne3 Nc6 2. Nf5 Ng7 3. Ne3 Re8 4. Nf5 Rd8 5. Ne3 Rf8 6. Nf5 Nd8 7. Nh6#` (`g7g6 d1e3 d8c6 e3f5 e8g7 f5e3 f8e8 e3f5 e8d8 f5e3 d8f8 e3f5 c6d8 f5h6`) — **verified in `python-chess` (`chess960=True`, no `-O`)**.

### Sample Verified Class S (`Q`-Triple, `13`-ply $S_0 \to S_0'$) Witness
- **SP `#0 BBQNNRKR` (`13` plies, `cr = KQkq`, exact startpos with `BTM`):**  
  `1. Nc3 Nc6 2. Nd3 Nd6 3. Qd1 Nd8 4. Qe1 Nc6 5. Qc1 Nd8 6. Nd1 Ne8 7. Ne1` (`d1c3 d8c6 e1d3 e8d6 c1d1 c6d8 d1e1 d8c6 e1c1 c6d8 c3d1 d6e8 d3e1` — verified in both Python and C++20; all `108 / 108` Class S arrays verified identically).

---

## 2.5 Why Standard Chess (`#518 RNBQKBNR`) Sits Strictly in Class I (Immune)

In `#518 RNBQKBNR`: `B` occupies `{c, f}` and `Q` occupies `d` (`C_Q = {d}`), so the slider-releasing files are `{b, d}` (from `Bc1`), `{e, g}` (from `Bf1`), and `{c, d, e}` (from `Qd1`) — leaving **`F_safe(#518) = {a, h}`**! Pushing `a7-a6` or `h7-h6` only vacates `{a7, h7}`, while Black's King sits on **`e8`** (distance $\ge 3$ files from `{a, h}`!), flanked by `{d7, e7, f7}` which ALL unlock sliders (`Qd8` / `Bf8` / `Bc8`). Hence no knight can ever check `Ke8` without first touching a slider-releasing file or making a capture — placing standard chess strictly in the **`458`-array Class I immune basin**, directly explaining why `0 / 1,040` adversarial standard-chess candidates survived in Part 1 while `394 / 960` Chess960 arrays fall trivially in 5–13 plies!

---

## 2.6 Reproducible Artifact Index
- [build_adversarial_suite.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/build_adversarial_suite.py) — builds & verifies all `40` bespoke Part 1 adversarial checkmates (`F1–F7`).
- [redteam_vampire_hunter.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/redteam_vampire_hunter.cpp) — C++20 `clean_chess.hpp` 10-layer `s0^dagger` solver + `1,000`-mate automated choke-point harvester across all `22 / 22` seeds (`1,040 / 1,040` defeated in `0.461 s`, `0` `-Wall -Wextra` warnings).
- [dual_verify_part1.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/dual_verify_part1.py) — independent `python-chess` (no `-O`) cross-verifier of all `1,040 / 1,040` `(s0, s0^dagger)` pairs in [redteam_results.txt](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/redteam_results.txt).
- [verify_and_classify_960.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/verify_and_classify_960.py) — exact `960 / 960` Chess960 classifier + M9 verifier + Gate-3 full-relaxation unlabeled-rook/2D+Center/`allow_castling=T/F`/all-`u_w` V3/`#4` 14-ply audits (`python-chess`, `chess960=True`, no `-O`), outputting both [chess960_classification.json](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/chess960_classification.json) and [chess960_witnesses.txt](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/chess960_witnesses.txt).
- [clean_chess960_verify.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/clean_chess960_verify.cpp) — independent scratch C++20 Chess960 engine cross-verifying all `899 / 899` Part 2 witnesses (`-UNDEBUG -Wall -Wextra`, `0` warnings).
