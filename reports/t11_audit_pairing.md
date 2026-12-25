# SA-11 Cold Adversarial Audit Report — Pairing Chain & `reduction.md`

**Auditor:** `SA-11` (Gate 3 Cold Red-Team)  
**Target Chain:** `Checkmate-32` $\to$ `Checkmate-31-Proof` $\to$ `Checkmate-Layers` $\to$ `Checkmate-30` $\to$ `Checkmate-Three-Steps` $\to$ `Checkmate-Four-Diagonals` $\to$ `Checkmate-31-Equality` $\to$ `Checkmate-47` $\to$ `Mirror-Proof` / `Knight-Defense` $\to$ `reduction.md` & `Wing-Checks/Thirteen` (13-pawn ceiling `1,498,590,000`)  
**Environment:** Apple Silicon macOS (arm64), CPython 3.12.7, `python-chess==2.0.0` (with `__debug__=True`), Apple Clang 16.0.0 (`-I/Users/computer/checkmate-work/include` shim for `<bits/stdc++.h>`). Pristine repo `/Users/computer/checkmate-research` untouched and verified via `check.py`.  
**Audit Scripts (writable dir):** `/Users/computer/checkmate-work/tracks/t11_audit_pairing/` (`attack_1075_pairs.py`, `attack_reduction_late.py`, `attack_c47_and_mirror.py`, `audit_wave4_and_deep_chain.py`, `test6_mac.cpp`).

---

## Executive Verdict

- **Genuine Soundness / Correctness Bugs Found:** **0** across every audited mathematical link, certificate verifier, and red-flag attack surface. Every targeted attack (1,075-list / `pairs/proof.py` / `model4/newseeds.py` completeness, `reduction.md` home-diagonal rank/capture & 54-shape / `1,498,590,000` bound, `Checkmate-47` / `Mirror-Proof` en passant, castling reservation, clock & 5-fold repetition splicing) **survived exhaustive adversarial testing** with zero counterexamples.
- **Concrete Findings That MUST Be Flagged (Portability Defect, Unchecked Prose Bridge, Hard Scope Limit, Fragile Assertions, Exact Trust Boundary):**
  1. **Critical Scope Lock (No Paraphrase Drift):** **Only** `Mirror-Proof` (`unrestricted.py`, `rights.py`) is proved under full FIDE rules (automatic 5-fold repetition, 75-move draw, dead position), and **only** for continuations passing through the 33 placements in `Residual-47.txt`. **Every preceding link** (`Checkmate-32`, `Checkmate-31-Equality`, `Checkmate-30`, `Four-Diagonals`, `Checkmate-47`, and `reduction.md` / `1,498,590,000`) holds strictly in the **legal move graph omitting automatic draws**. Splicing longer quiet prefixes or ~30-ply early-removal prefixes does **not** control the 75-move clock outside `Mirror-Proof`.
  2. **Unchecked Prose Bridge (`Checkmate-47/verify6.py` lines 25–26):** All **4,230** "stationary" officer-takes-Lower-Y-pawn cases (`971` from 1,075-list + `3,259` from `wave4/late`) are **not** replayed from `c.Board()` by certificate; `verify6.py` short-circuits `if dst < 16: return` and invokes the prose early-removal argument. Our independent check verified `0` violations across all `4,230` target states (all kings/queens/bishops home, `0` checks created by removing `dst`, `0` bishop/queen/king intervening moves in the 1,075 list), but the full prefix replay from the initial array remains an analytical prose step rather than an explicit move-by-move certificate.
  3. **Code Portability Bug (`Checkmate-47/test.cpp` lines 148 & 165):** Uses GNU libstdc++-only `std::bitset::_Find_first()` / `_Find_next()`, which fails to compile under Apple Clang / libc++ (`run6.sh full` breaks on macOS). Patching those two loops in a temp copy allowed us to run `test.cpp` live on 8 representative groups (~1.01B targets): all 8 matched `s5/targets.log` bit-for-bit (`0` misses).
  4. **Three Subtle Code-Fragility Sites (Sound Here Only By Geometry, Not Enforced Directly by Code):**
     - `filter.py` / `pairs/proof.py`: `key(board)` omits `ep_square`, and `pairs/proof.py` never asserts `not p.has_legal_en_passant()` or `not g.has_legal_en_passant()` on the *original* target boards (only on the replayed alternative). Audited exhaustively: `0` legal en passant opportunities arise anywhere across all 1,075 rows, all 11,259 covered ply-1 moves, all 5,338 extra ply-1 moves, and all 77,436 ply-2 quiet moves.
     - `wave4/late/runner.py` line 77 (`stage(a, k, k^1)`): Does not guard against staging a rank-2/rank-7 rook (`a2, h2, a7, h7`, `digit == 4`) horizontally onto `b2, g2, b7, g7` (outside `valid.cpp`'s target domain). Audited exhaustively across all `28,216` rows: `0` domain violations ever pass `good()`, because `b2/g2/b7/g7` is only vacant when `D` originated on that square (`s == k^1`), which `good()` line 34 rejects.
     - `Knight-Defense/mirror/verify.py` `last()` (auxiliary forced-starter check, independent of `unrestricted.py`): omits non-pawn un-captures of knights. Audited across all 41 forced roots and all 47 forced-exit BFS trees with a full non-pawn-uncapture-enabled retraction: `0` extra predecessors and `0` parity differences (forced mathematically because `< 8` pawn files with 16 pawns requires a pawn capture of the sole missing enemy knight).
  5. **Explicit Trust Boundary:** All 8 short replay suites + 7 critical C++ graph engines (`bigger.cpp`, all 138 `pawn31/step.cpp` families, all 24 `early` `step.cpp ... all` advanced diagonals, `wave4/unlock/both.cpp`, `wave4/late/f.cpp`, all 18 `twostep` scans, 12/54 `bsal2` scans, 8/290 `test.cpp` groups) were **independently rebuilt and matched bit-for-bit on this machine**. The remaining un-rebuilt multi-billion-state C++ graph sweeps (`Checkmate-32` `rights`/`fast` `pre.bin` & `465` `forced.csv`, `Checkmate-31` `front`/`queen`/`corner`/`late`/`qlate`, `Checkmate-30` `qq`/`erasure`/`expandf`/`bothrooks`/`queenknight`/`cornerknights`, `early/better.cpp`, `br2`, `wave4/late/valid.cpp` + `possible.cpp`, `wave4/bishop/export.cpp`, and `282/290` groups of `s5/plus.cpp`/`test.cpp`) remain the exact computational trust boundary.

---

## Detailed Audit by Red-Flag Target

### 1. `model4/newseeds.py` vs `Checkmate-Three-Steps/pairs/` (`a0..a810.txt`, `split.txt`, `proof.py`) & `pawn31/filter.py`

**Script:** `/Users/computer/checkmate-work/tracks/t11_audit_pairing/attack_1075_pairs.py` + section 1 of `attack_reduction_late.py`.

**Questions Attacked:**
- Does `pairs/proof.py` actually close **every** ply-2 quiet continuation from the `5,338` `extra` quiet moves `mm` (or does a forcing-check capture on ply 3 escape)?
- Could `key()` omitting `ep_square` hide a legal en passant mismatch at ply 1 (`covered` or `extra`) or ply 2?
- Could castling, promotion, rights-losing captures, or out-of-domain starts in `validate_start()` / `newseeds.py`'s `other()` leak through?
- Does `pairs/proof.py` or `newseeds.py` rely on `filter.py`'s `1,542` two-jump restorations (out of `2,617` `full.err`), and are all `1,542` restorations valid?

**Exhaustive Results:**
- **Rebuilt `pawn31/step.cpp` from scratch (`pawn31/replay.py --run`):** All `756` seed histories in `allseeds`, all `138` families, and all `2,617` rows of `full.err` reproduced **bit-for-bit**.
- **Audited `filter.py` (`2,617 -> 1,075`):** Confirmed `filter.log` (`1,075`) $\subset$ `full.err` (`2,617`), and all `1,542` restored boards are reached at ply 0 by valid 4-ply quiet paths from starts strictly outside `full.err` with `0` en passant issues and `0` domain issues.
- **Audited all `1,075` rows $\times$ all `22,315` ply-1 legal moves:**
  - `4,613` ply-1 captures: `4,513` rights-preserving (all fed to `newseeds.py` `j == 1`) + `100` rights-losing (moving/capturing a reserved king/rook, contradicting tag `t`).
  - `1,105` ply-1 quiet rights-losing moves (contradicting tag `t`).
  - `11,259` ply-1 quiet moves in `covered` (`a0..a810.txt`, `split.txt`): **0** castling, **0** promotions, **0** legal en passant captures, **0** targets with `has_legal_en_passant()`, **0** `step.cpp` domain violations in start `a`, **0** uses of the `1,542` `filter.py`-restored boards (every single `a` is directly outside `full.err`!).
  - `5,338` ply-1 quiet `extra` moves (not in `covered`): all `5,338` have `not q.is_check()`, `not q.has_legal_en_passant()`, and enumerate `114,238` ply-2 legal moves:
    - `22,552` rights-preserving ply-2 captures (`j == 2` in `newseeds.py`): `16,582` joined via `other()` (all `16,582` audited: **0** domain violations, **0** ep mismatches, **0** uses of `filter.py`-restored boards) and `5,970` retained into `model4/starts`.
    - `1,696` rights-losing ply-2 captures (contradicting tag `t`).
    - `12,554` rights-losing ply-2 quiet moves (contradicting tag `t`).
    - **`77,436` rights-preserving ply-2 quiet moves:** **100% (`77,436 / 77,436`)** paired directly at ply 2 by `pairs/proof.py` (`42,540` corner, `28,932` rook, `5,964` knight) — **ZERO** forcing-check exits on ply 2, **ZERO** ply-3 leakage, **0** castling, **0** promotions, **0** targets with `has_legal_en_passant()`, **0** `step.cpp` domain violations.

**Verdict for Red Flag #1:** **SURVIVED COMPLETELY.** No ply-3 capture or en passant / castling loophole escapes `pairs/proof.py` + `newseeds.py`.

---

### 2. `reduction.md` Home-Diagonal Rank & Capture Audit (`wave4/late`, `model4/starts`, `rank13.py`)

**Scripts:** `/Users/computer/checkmate-work/tracks/t11_audit_pairing/attack_reduction_late.py` + section 2 of `audit_wave4_and_deep_chain.py`.

**Questions Attacked:**
- Can Upper pawn on $W \in \{f, h\}$ take a permitted opening single step before `D`, and then Lower `Y`-pawn capture onto `W` (passing or colliding with Upper `W`-pawn), or produce a 13-pawn shape or rank layout missed by `reduction.md`'s 54 shapes and `rank13.py`'s `1,498,590,000` bound?
- Can any of the `28,216` `wave4/late` residuals or `14,134` forcing-knight-check exits produce a non-`[0,0,2,2,2,2,2,3]` 13-pawn layout, an inverted `21`/`121`/`212` file, a lone-pawn 13-pawn layout, or a shape outside `A | B` (`27` home shapes)?
- Can officer-first captures (`Nxd1`, `Nxf1`), the `44` straight-boundary branches, the `6` `six.txt` knight-exchange branches, or the displaced-pawn advance `D` (`b6-b5`, `e6-e5`, `g6-g5`) produce an excluded 13-pawn layout?
- Are the `268` rows in `model4/starts` with `min_blocked_pawns == 12` (which `rank13.py` skips via `if sum(map(len, locked)) != 13: continue`) genuinely 100% paired before promotions?

**Exhaustive Results:**
1. **Pre-`D` four-home-diagonal transitions (`5,184` exhaustive pawn/officer transitions across all subsets of permitted opening single steps on $a, f, h$):**
   - **0** pawn color inversions (`Black` below `White`).
   - **0** unexpected `min_blocked <= 12` outcomes (only `Officer takes Lower Y` and `Lower Y takes on X`).
   - **0** `min_blocked == 13` outcomes outside `[0,0,2,2,2,2,2,3]` or outside the `27` shapes `A | B`.
   - Specifically for $W \in \{f, h\}$ (`f7xg6` $\implies W=h$, `h7xg6` $\implies W=f$): even if Upper $W$-pawn steps to rank 6 (`h6`/`f6`) before `D`, Lower `g2` stays on rank 2 before `D` (capturing onto rank 3) or at most rank 4 via `D = g2-g4` (still capturing onto rank 5 $< 6$); if Upper $W$-pawn makes `D` to rank 5, Lower `g2` stays on rank 2 (capturing onto rank 3 $< 5$). Lower `Y` can never pass Upper `W`.
2. **All `28,216` `wave4/late/*.vleft` residuals + all `14,134` forcing-knight-check exits:**
   - Audited all `84,931` direct rights-preserving captures + all `24,654` rights-preserving replies to all `14,134` forcing checks:
     - **0** `pvp` (pawn-takes-pawn or en passant), **0** en passant issues, **0** castling moves, **0** pawn color inversions, **0** non-`[0,0,2,2,2,2,2,3]` 13-pawn layouts, **0** 13-pawn shapes outside `A | B` (`38,230` direct + `5,198` forced `min_p == 13` outcomes all lie inside `A | B`!).
     - All `3,582` direct `min_p == 12` captures are Upper knight taking Lower `Y`-pawn (100% handled by `verify6.py` `victim()`).
     - All `2,341` forced-check `min_p == 12` captures are `f7xe6` (`1,666` `e2xf3`) and `f7xg6` (`675` `g2xf3`), 100% closed by `verify6.py` (`2,299 + 24 + 18 = 2,341`).
     - Verified `wave4/late/possible.cpp` (`178` excluded parents): inspected representative boards across all tags (`10/11/20/21` only; `0` in `01/02/12/22`) and verified they are genuine restricted-opening zugzwang / no-predecessor states (e.g. `h7` occupied by White knight while Black's `h8` and `g1` knights and reserved `a8` rook have zero legal restricted moves, leaving no legal Black move preceding White's `D`).
     - Rebuilt `step.cpp ... all` (all `24` advanced-diagonal runs for displaced-pawn `D` = `b6-b5`, `e6-e5`, `g6-g5`): matched `full.err` bit-for-bit (`0` new misses when `a6/f6/h6` is occupied).
     - Rebuilt `wave4/unlock/both.cpp` (all `3` tags `10, 11, 12`, `200,290` targets, `0` misses) and `wave4/late/f.cpp`: matched stored logs bit-for-bit.
3. **All `3,843` (`n == 2`) rows of `model4/starts` + `rank13.py` / `audit13.py`:**
   - Distribution of `min_blocked_pawns`: `{12: 268, 13: 1916, 14: 604, 15: 970, 16: 85}`. **0** color inversions.
   - Traced every unjoined `min_blocked <= 12` capture in the `1,075` list: `101` `Lower_Y_takes_on_X` (`4 b7xa6 + 36 b7xc6 + 14 g7xf6 + 19 g7xh6 + 28 h6xg5`, closed by `bigger.cpp` + `alt65` + `Residual-47` / `Mirror-Proof`) and `292` `officer_takes_Lower_Y` (closed by `verify6.py`). **`OTHER: 0`**. Thus skipping `min_blocked == 12` in `rank13.py` cannot leak a lone-pawn 13-pawn mate.
4. **Officer-first (`Nxd1`, `Nxf1`), `44` straight-boundary, and `six.txt` branches:**
   - Officer-first: by `Checkmate-47`'s `two.py` + `audit2.py` (`0` `pvp` across all `60,683` post-`D` residuals, `29,727` checks, `288` corner ply-2 expansions, `115+230` `w5c3` nodes, `90+316` forced exits), Capture 2 involves an officer $\implies$ at most 1 pawn pair breaks across two captures $\implies \ge 14$ blocked pawns (cannot reach 13 pawns).
   - `44` straight-boundary branches: all `750 + 1,921` quiet replies paired (`sol44`) and all `814` second-capture interruptions paired (`solcap30` `530` + `w5cap` `104` + `sol30rook` `180`, including `3` next-move checks at 30 men).
   - `six.txt`: all 6 positions already have 2 captures spent (`a2xb3` taking a knight) and **15 blocked pawns** (`b2, b3, b7` + 6 intact pairs), so impossible to reach 13 pawns without a 3rd capture, and all `1,198` first ordinary advances are paired (`sol30fixed` + `w5six` + `w5again`).
   - `rank13.py` vs `audit13.py`: verified exact bitmask logic (`mask(s)` preserves non-passing rank monotonicity for both `112` and `122`) and exact inclusion-exclusion agreement (`820,125,000 + 678,465,000 = 1,498,590,000`).

**Verdict for Red Flag #2:** **SURVIVED COMPLETELY** (conditional on the inherited opening reductions and omitting automatic draws, exactly as `reduction.md` states).

---

### 3. `Checkmate-47` (`bigger.cpp`, `verify6.py`, `two.py`, `run6.sh`) & `Knight-Defense` / `Mirror-Proof` (`check.sh`, `unrestricted.py`, `prove.py`, `verify.py`)

**Scripts:** Temp replays in `tracks/t11_audit_pairing/{kd_run,c47_run}/` + `attack_c47_and_mirror.py` + `audit_wave4_and_deep_chain.py`.

#### Independent Replay Reproduction
| Suite | Command / Component | Result on This Machine |
|---|---|---|
| `Knight-Defense` | `bash check.sh` (`opening`, `independent33`, `geometry31`, `rights`, `mirror/run.sh`, `sha256sum -c checks.sha256`) | **PASS — 100% bit-for-bit** |
| `Checkmate-47` | `bash run6.sh` (`exchange`, compiled `bigger.cpp`, `verify6`, `layout6`, `start47`, `two`, `audit2`, `diff check6.log`) | **PASS — 100% bit-for-bit** |
| `Checkmate-47` (`test.cpp`) | Portable patch for `_Find_first`/`_Find_next`; 8/290 groups (`Q02/Q12/Q22.18`, `B02.22`, `B12.30`, `B22.46`, `Q11.22`, `Q01.46`) | **PASS — 8/8 match `s5/targets.log`, `0` misses** |
| `Checkmate-31-Equality` | `bash run5.sh` + `w5c3/check.py --recompute-gaps` | **PASS — 100% bit-for-bit** |
| `Checkmate-Four-Diagonals` | `bash check.sh` + live rebuilds of `wave4/unlock/both.cpp` & `wave4/late/f.cpp` | **PASS — 100% bit-for-bit** |
| `Checkmate-Three-Steps` | `bash check.sh` + live rebuilds of `step.cpp ... all` (24 runs), `twostep` (18/18), `bsal2` (12/54) | **PASS — 100% bit-for-bit** |
| `Checkmate-30-Proof` | `bash check.sh` + live rebuild of `pawn31/replay.py --run` (all 138 `step.cpp` families) | **PASS — 100% bit-for-bit** |
| `Checkmate-Layers`, `31`, `32` | Short `check.sh` across all three nested archives | **PASS — 100% bit-for-bit** |

#### Line-by-Line Logic Audit
1. **En Passant Handling:**
   - `Mirror-Proof/unrestricted.py`: Root asserts `not (p.pawns & WHITE & BB_RANK_4)` (impossible for Black to have legal ep); `alt()` asserts `not p.has_legal_en_passant()` at every visited depth 0–3 node; `replay()` asserts `not b.has_legal_en_passant()` for all `1,936` games; `full(p)` tracks `p.ep_square if p.has_legal_en_passant() else None` for repetition counting. **Airtight.**
   - `Checkmate-47/bigger.cpp`, `verify6.py`, `fix.py`: Audited all `6,768` seed frames in `bigger.cpp` (`0` constraint/domain violations), all `527` `swap()` joins + `27` checks from `pre42()` (`0` domain, `0` ep, `0` castling), all `18` `alt65` joins (`0` domain), and `run()` asserts `not a.has_legal_en_passant()` on every replayed path. **Airtight.**
   - `Checkmate-31-Equality/s5`: All `60,683` `s5/*.out` boards have `ep = 0`; `s5/routes.py` `key()` explicitly includes effective `ep_square`.
2. **Castling Rights Reservation:**
   - `Mirror-Proof/unrestricted.py` tests **all** `206` geometrically possible subsets of corner rooks $\times 2$ starters = `412` root cases without relying on the 2-digit tag reduction; `assert not p.is_castling(m)` holds at every expanded node (depths 0–2), so any move changing `p.castling_rights` genuinely destroys a required future castle or terminal right. `Knight-Defense/rights.py` further verifies all `7,640` surplus-rights deletions (max quiet clock `53 < 150`).
   - `Checkmate-31-Equality`: Found **`647` legal castling moves (`e1g1`)** in `s5/*.out` (`B02/B12/B22`). Verified `625` are directly paired by `s5/routes.py` (which explicitly keeps `b.is_castling(m)`), and the `22` in `.gap` (`B02.41/42/46`, `B12.46`) are **100% paired immediately at ply 1** by `w5ucorner/verify.py` (`0` expanded to ply 2, `0` giving check).
3. **Quiet-Clock & 5-Fold Repetition Soundness (`unrestricted.py` & `Mirror-Proof.md` / `Knight-Defense.md`):**
   - Verified `python-chess 2.0.0` `Board.mirror()` preserves `halfmove_clock` while flipping turn/colors/ranks/rights.
   - Audited all `6,968` joins in `unrestricted.py`:
     - Depth 0: `330` direct (`82` expanded)
     - Depth 1: `770` direct + `270` via `prev` pawn/capture reset (`330` expanded)
     - Depth 2: `1,511` direct + `3,923` via `prev` reset (`133` expanded)
     - Depth 3: `54` direct + `110` via `prev` reset (`0` expanded)
   - Maximum `halfmove_clock` across all `1,936` games (and `7,640` submask replays): **`53`** (`<< 150`); maximum game length: **`61`** plies; maximum `d` ever seen in the continuation tree: **`20`** (`max_ext_d = 21 << 140`).
   - **Splicing & Loop Erasure Proof Check:** When splicing `G_alt` (length $\le 61$, clock $\le 21$, ending at join with `clock_alt <= p.halfmove_clock <= clock_orig`) to the original suffix `O_suf` reaching checkmate:
     - Every extended intermediate ply (at most 2 quiet plies before a reset) has clock $\le 21 < 150$.
     - Deleting loops between identical `(board_fen, turn, castling_rights, effective_ep)` **separately before and after the join** (as stated in `Knight-Defense.md` line 78) cannot remove any irreversible pawn move or capture, strictly decreases quiet clocks, preserves both the join state and exact terminal castling rights, and bounds total occurrences of any state in the combined game by $\le 1 + 1 = 2 < 5$.
     - Checkmate takes precedence over a 75-move draw at ply 150, and a legal continuation to mate rules out any intermediate dead position. **100% sound under FIDE rules.**
4. **No Circularity Found:** Every stage uses strictly earlier layers or non-circular targets (`filter.py` starts outside `full.err`; `pairs/proof.py` and `newseeds.py` start outside `full.err`; `bigger.cpp` seeds come from `step.cpp` outside `holes`; `verify6.py` `swap`/`alt65` start in `step.cpp` outside `bad`; `w5c3`/`w5ucorner`/`s5/routes` start outside `missing`; `Mirror-Proof/unrestricted.py` replays all `1,936` games from `chess.Board()`).

---

## Exact Trust Boundary Map (What Is Replayed vs Inherited)

| Proof Layer | Independently Verified / Rebuilt by SA-11 | Remaining Un-rebuilt Computational / Analytic Trust Boundary |
|---|---|---|
| **33-board theorem (`Mirror-Proof` / `Knight-Defense`)** | **100% verified from scratch:** all `1,936` games (`7,640` submask replays) in `python-chess 2.0.0` + all `3,764` games (`129,338` plies) in standalone 0x88 `independent33.py`. | **None** for the 33-board theorem itself (only standard Python 3 + `chess 2.0.0` / 0x88 verifier). |
| **`Checkmate-47` (`12` pawns at `30` men; `pvp`-free)** | **Rebuilt:** `bigger.cpp` (`15.23M` cases) + `verify6.py`, `two.py`, `audit2.py`, `start47.py`, `layout6.py`. **Spot-checked:** `test.cpp` (`8/290` groups, ~1.01B targets). | (a) Prose early-removal prefix replay for `4,230` stationary `dst < 16` cases (target geometry verified 100%, full prefix replay from start is analytical prose); (b) Inherited `s5/*.out`, `wave4/late/*.vleft`, `queen-left.txt`, `s5/g*.{22,30}`; (c) Omits automatic draws. |
| **`Checkmate-31-Equality`** | **Replayed:** `run5.sh`, `w5c3 --recompute-gaps`, `w5ucorner`, `w5cap`, `w5six`, `w5again`, `s5/extra.py`, `geometry31.py`, all `647` `s5` castling moves. | `282/290` un-rebuilt groups of `s5/plus.cpp` / `test.cpp` (`39.91B` targets), `287/290` groups of `s5/routes.py`, inherited `queen-left.txt` (`62`) and `br2` (`50`). Omits automatic draws. |
| **`Checkmate-Four-Diagonals`** | **Replayed:** `check.sh`, `sol44`, `solcap30`, `sol30rook`, `solreverse`, `model4/newseeds.py` + `include.cpp`. **Rebuilt:** `wave4/unlock/both.cpp`, `wave4/late/f.cpp`. **Audited:** all `28,216` `vleft`, all `14,134` forced checks, `runner.py` rook staging, `possible.cpp` `178` exclusions. | Un-rebuilt `wave4/late/valid.cpp` + `possible.cpp` (`656` groups, `1.388B` targets) and `runner/last/alt/closing` full re-runs; un-rebuilt `wave4/bishop/export.cpp` (`288.7M`); un-rebuilt `global/base/*/pre.bin`. Omits automatic draws. |
| **`Checkmate-Three-Steps`** | **Replayed:** `check.sh`, `pairs/proof.py`. **Rebuilt:** ALL `24` `early` `step.cpp ... all` advanced diagonals, ALL `18` `twostep` scans, `12/54` `bsal2` scans. | Un-rebuilt `early/better.cpp` (`644` groups, `35.7M`), `br2` (`50` misses), remaining `42/54` `bsal2` scans. Omits automatic draws. |
| **`Checkmate-30-Proof` / `Layers` / `31` / `32`** | **Replayed:** all 4 short `check.sh` suites. **Rebuilt:** ALL `138` `pawn31/step.cpp` families (`2,617` misses) from `756` replayed seed histories. | Un-rebuilt multi-GB C++ sweeps (`Checkmate-32` `rights`/`fast` `pre.bin` & `10.78B` boundaries $\to$ `465` `forced.csv`; `Checkmate-31` `front`/`queen`/`corner`/`late`/`qlate`; `Checkmate-30` `qq` `10.08B`, `erasure`, `expandf` `391.7M`, `bothrooks`, `queenknight`, `cornerknights`). Omits automatic draws. |
| **`reduction.md` & `Wing-Checks/Thirteen`** | **Replayed & Audited:** `count13.py`, `rank13.py`, `audit13.py`, exhaustive `pre-D` (`5,184`), `wave4/late` (`28,216` + `14,134`), `model4/starts` (`3,843`), all `268` `min_p==12` rows. | Conditional on the entire pairing chain above (especially `Checkmate-47` + `Mirror-Proof`) and strictly scoped to the legal move graph **omitting automatic draws**. |
