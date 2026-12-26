> Historical Archive Notice (Dec 25, 2026): This referee log predates the Dec 26 Phase 3 refutations of full-state E_3 / Psi and the Dec 26 C1-C15 hybrid board-only closure. See README.md, MASTER_EXECUTIVE_REPORT.md, and reports/closure/c15_independent_cleanroom_verifier.md for authoritative current status.

# Q1 — Cold Adversarial Audit Report for `P1` (Extended Cage $\mathcal{C}_{\text{ext}}$: Theorems C0, C1, C2)

**Auditor:** Q1 — Ruthless Cold Adversarial Auditor  
**Targets Audited:**
- Report: [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md)
- C++20 Verifier: [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp)
- Python Verifier: [cross_check_python.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/cross_check_python.py)
- Clean-Room Engine: [clean_chess.hpp](file:///Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp)

**Independent Audit Scripts (Scratch, Zero Shared Code with `P1`):**
- Python (`python-chess 2.0.0`, `assert __debug__`): [audit_python.py](file:///Users/computer/.gemini/antigravity/brain/9e8ae466-0fdd-4935-9005-b8e9835500b1/scratch/audit_python.py)
- C++20 (`clean_chess.hpp`, `-std=c++20 -O3 -UNDEBUG -Wall -Wextra`): [audit_cpp.cpp](file:///Users/computer/.gemini/antigravity/brain/9e8ae466-0fdd-4935-9005-b8e9835500b1/scratch/audit_cpp.cpp)

---

## Overall Verdict: **FINAL PASS** *(Round-2 Re-Audit Verified — All 4 Round-1 Defects Resolved Cleanly; 0 Remaining Blocking Defects)*

> [!NOTE]
> **Round-1 History:** Round-1 returned `FAIL` solely on 3 Gate-2 code/prose/handoff defects + 1 minor witness-replay gap (all core mathematical theorems C0, C1, C2 and witnesses E1–E10 already passed 100% in Round 1). See the Round-2 Re-Audit section appended at the end of this report for complete Round-2 verification of every fix.

> [!IMPORTANT]
> **Mathematical Bottom Line:** Q1 actively attempted to break every link of Theorems C0, C1, C2, `G3-Seal`, `Phi_ext`, and `E1`–`E10`. **Zero mathematical counterexamples exist** to Theorem C0 (backward-closure, castling/EP-freeness, $\Phi_{\text{ext}}$ invariance), Theorem C1 (zero reachable checkmates in $\mathcal{C}_{\text{ext}}$), or Theorem C2 (exact 4 immediate-mate exit types, zero promotion exits, exhaustive exit partition). In particular, the cross-track `G3-Seal + Nxc1` (`X9a`) and `G3-Seal + Nxf1` (`X9b`) states **are** genuinely in $\mathcal{P}$ via retroactive pre-seal splicing (verified with explicit 27-ply `s0B` proof games below).
>
> However, **Gate-2 (Exact Prose-to-Code Lock)** fails on **3 concrete, easily fixable defects** (one real Part C filter bug dropping 82 sealed-corner mate boards that the prose claims are included; a 5x `"29-bucket"` vs actual `30`-bucket count contradiction; and a misleading forward-cycle handoff description for `X9a`/`X9b` on `G3-Sealed` corners that would trip up `P2`/`P3`), plus 1 minor witness-replay gap on `E4`.

---

## Exact Defects Blocking `FINAL PASS`

### Defect 1 (Blocking — Code Bug + False Gate-2 Prose Claim in Part C)
- **Location:**
  - [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp#L1160-L1161)
  - [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L164-L167) (and line 40)
- **What Happened:** In Part C (`Exhaustive Immediate-Mate Exit Enumeration`), `check_v` evaluates the **post-capture** board `vp` (after the mating knight `N1` has already jumped onto `tsq`) and filters:
  ```cpp
  if (bf.seal_a && !(vp.pieces(KNIGHT) & bb_sq(A8))) return;
  if (bf.seal_h && !(vp.pieces(KNIGHT) & bb_sq(H8))) return;
  ```
  Whenever the sealing knight itself executes the mate (`Na8 x c7#` or `Nh8 x f7#`), `a8` or `h8` becomes **empty** in `vp`, so lines 1160–1161 **silently drop it from Part C**.
- **Independent Measurement (`audit_cpp.cpp`, Audit Test 3):**
  - Exact boards dropped by lines 1160–1161: **`82` sealed-corner immediate-mate exit boards** — **`49` `Na8 x c7#` boards** and **`33` `Nh8 x f7#` boards**!
  - Yet [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L165-L167) explicitly claims:
    - `X2a (N x c7# / N x c2#): ... (9,024 exit boards in Part C; includes sealed-corner Na1 x c2#!)`
    - `X2c (N x f7# / N x f2# against Kd8/Kd1): ... (3,610 exit boards in Part C; includes sealed-corner Nh1 x f2#!)`
  - Those Part C counts (`393,800`, `9,024`, `3,610`) literally **exclude** `Na8 x c7#` / `Na1 x c2#` and `Nh8 x f7#` / `Nh1 x f2#` (they only keep sealed-corner boards where a *second* knight stayed on `a8`/`h8`).
  - *(Good news: when the filter is fixed to permit `a8` empty on `tsq == C7` and `h8` empty on `tsq == F7`, all 82 recovered boards fall strictly inside `X2a` and `X2c`, with **`0` unexpected 5th immediate-mate exit types**.)*
- **Required Fix:** Update [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp#L1160-L1161) to allow `A8` empty when `tsq == C7` (or `H8` empty when `tsq == F7`, not both simultaneously), re-run, and update the Part C board counts in `p1_extended_cage.md` verbatim.

### Defect 2 (Blocking — Gate-2 Bucket-Count Contradiction: `"29-bucket"` vs Actual `30` Buckets)
- **Location:** [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L13) (plus lines 40, 160, 169, 243) vs. [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp#L418-L452) and Section 5 table (lines 174–203).
- **What Happened:** Adding `X8c_UNSEAL_H_CORNER_F_MOVE` raised the number of non-guardrail exit classes in `enum ExitClass` (`EX_COUNT = 32`, minus 2 guardrails `EX_UNKNOWN` and `X2x_IMM_MATE_OTHER`) and in the Section 5 table to **`30`** (summing exactly to `19,874,608`), but five prose statements in `p1_extended_cage.md` still say **"29-bucket"**.
- **Required Fix:** Update all 5 occurrences of `"29-bucket"` in `p1_extended_cage.md` to `"30-bucket"`.

### Defect 3 (Blocking — Handoff Contract Defect for `P2`/`P3` on `G3-Seal` + `X9a`/`X9b`)
- **Location:** [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L59), [line 198](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L198) (`X9a_KNIGHT_CAP_BC`), and [line 199](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L199) (`X9b_KNIGHT_CAP_BF_NO_KCR`).
- **What Happened:** `P1` states that `X9a` *"immediately unlocks the `KQkq`-safe 3-cycle `Qd1-c1-b1-d1` ... or `Ra1-b1-c1-a1` if `WQ=0`"* and `X9b` *"Unlocks `Rh1-g1-f1-h1`"*.
- **Independent Audit Proof (`audit_python.py`, Test 3):**
  - On a **`G3-Sealed (a1)`** corner with a **White sealing knight** (`W_N @ a1`, `Rb1`, `Qd1`, `Ke1`, `a2 = b3`, `WK = 1`, `WQ = 0`) followed by `Na2 x Bc1` (`X9a`), once `c1` is vacated the local rank-1 moves on `{a1, b1, c1, d1}` are strictly **`['b1c1', 'd1c1']`** (a 3-vertex **bipartite** path `(c1,d1)-(b1,d1)-(b1,c1)`). Neither `Qd1-c1-b1-d1` nor `Ra1-b1-c1-a1` is available **forward** from `v`!
  - Symmetrically, on a **`G3-Sealed (h1)`** corner with a **White sealing knight** (`W_N @ h1`, `Rg1`, `Bf1`, `Ke1`, `h2 = g3`, `f2 = f2`, `WQ = 1`, `WK = 0`) followed by `Ne3 x Bf1` (`X9b`), once `f1` is vacated the local rank-1 move on `{f1, g1, h1}` is strictly **`['g1f1']`** ($K_2$, **bipartite**). `Rh1-g1-f1-h1` is **blocked forward** from `v`!
  - *(Note: Black sealing knights cannot occur in these transitions because `a2xb3` / `h2xg3` already killed 1 Black knight, leaving at most 1 Black knight which must execute `Nxc1`/`Nxf1`; double-sealed `a1+h1` has `kw = 2` so `0` Black knights remain.)*
  - **Crucial Confirmation (Both States ARE in $\mathcal{P}$!):** Q1 explicitly proved BOTH exit states belong to $\mathcal{P}$ by constructing clean-room `python-chess 2.0.0` paired games using **retroactive pre-seal splicing** (commuting `Nxc1` + `Qd1-c1-b1-d1`/`Ra1-b1-c1-a1` *before* `Ra1->b1, W_N->a1, a2xb3`, and commuting `Nxf1` + `Rh1-g1-f1-h1` *before* `Rh1->g1, W_N->h1, h2xg3`):
    - Sealed `a1` + `Na2xBc1` (`r1bqkb1r/pppppppp/8/8/8/1P3N2/1PPPPPPP/NRnQKB1R w Kkq -`): `s0W` (24p) == `s0B` (27p) exact 4-field FEN!
    - Sealed `h1` + `Ne3xBf1` (`r1bqkb1r/pppppppp/8/8/8/2N3P1/PPPPPPP1/R1BQKnRN w Qkq -`): `s0W` (24p) == `s0B` (27p) exact 4-field FEN!
- **Required Fix:** Explicitly document in `p1_extended_cage.md` (lines 59, 198, 199) that when `a1`/`h1` (or `a8`/`h8`) is `G3-Sealed` by a friendly knight, forward rank-1/8 3-cycles are blocked and `P2`/`P3` must close `X9a`/`X9b` via **retroactive pre-seal splicing** (executing `Nxc1`/`Nxf1` and the 3-cycle before `a2xb3`/`h2xg3` seals the corner).

### Minor Gap 4 (Non-Blocking Cleanup — `E4` Only Replays 3 of 4 Distinct Zig-Zag `s0W` Games)
- **Location:** [verify_c1_c2.cpp](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/verify_c1_c2.cpp#L1591-L1602), [cross_check_python.py](file:///Users/computer/checkmate-work/tracks/universal_wb/p1_extended_cage/cross_check_python.py#L72-L74), vs. [p1_extended_cage.md](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L41) & [line 219](file:///Users/computer/checkmate-work/reports/universal_wb/p1_extended_cage.md#L219).
- **Finding:** Both verifiers replay `a2xb3xa4`, `f2xe3xf4`, and `h2xg3xh4`, citing identical endpoint for `f2xg3xf4` without executing a separate `f2xg3xf4` game. Q1 explicitly replayed all 4 distinct `s0W` games (including `f2xg3xf4`, 15p `s0W` vs 16p `s0B`) in `audit_python.py` and verified exact 4-field FEN equality. Recommend adding the explicit 4th `f2xg3xf4` test to both verifiers for 100% literal prose-to-code parity.

---

## Detailed 6-Point Break-Test Ledger

| # | Audit Point | Independent Verification & Adversarial Attacks Run | Result |
|---|---|---|---|
| **1** | **Backward-Closure (`in_C_ext` Re-Entry Hunt)** | Line-by-line audit of `in_C_ext` + `parse_outer_pawns` (Regime I, Regime II `W1/W2/B1/B2`, `G1/G2/G3`, all 4 `G3-Seal` corners & double-sealed corners). Checked: (i) `a2xb3` / `h2xg3` unsealed + knight jump to `a1`/`h1` (impossible: `{b3,c2}` and `{f2,g3}` permanently block all knight entries; Regime I has all 16 pawns alive $\implies$ 0 promotions); (ii) `h2xg3 + f2-f4` double-push re-entry (`{a,g3,f4}` costs `cf+ch = 3 > 2`, rejected by `w_map`); (iii) promotion into Regime II (impossible: vacated enemy file is 5 files away, $\le 2$ capturable knights); (iv) `f2-f4` / `f2-f3` into Regime II `B2` (impossible by $f+r$ monotonicity); (v) 11 targeted depth-3 adversarial BFS re-entry attacks from `unsealed_a2xb3`, `unsealed_h2xg3`, `sealed_h1_f2f3`, `sealed_a1_{Na1xb3,Na1xc2,Rb1xa1,b3b4,Nxc1}`, `castle_OO`, `h2xg3_then_f2f4`, `reg2_c6xd7` (`audit_cpp.cpp` Audit Test 4). | **PASS** (`0` re-entries; backward-closure mathematically airtight) |
| **2** | **Theorem C1 (Hidden Checkmate Inside $\mathcal{C}_{\text{ext}}$)** | Independent C++20 sweep (`audit_cpp.cpp` Audit Tests 1–2): all `634,324` maximal-slider frames (incl. `Ra1@a2`, `Rh1@h2`, `Qd1`/`Bf1` dead) gave `0` slider checks, `0` B/Q moves, **`0` White rank-2 pins (`a2..h2`)**, **`0` Black rank-7 pins (`a7..h7`)**. All `320,032` single-knight-check states gave **`0` checkmates**. Explicitly ran un-move enumeration on all **`4,616` double-knight-check mate boards**: **`0` have any legal predecessor** in FIDE chess. | **PASS** (100% airtight) |
| **3** | **`Phi_ext` Parity & 5th Immediate-Mate Hunt** | Independent clean-room `Phi_ext` re-implementation checked `67,996` $\tau$-mirror states (`Phi_ext(tau(v)) == Phi_ext(v) ^ 1`, `0` violations) and `197,671` stay edges across ALL Regime II & sealed/double-sealed corners (`0` parity/castling/EP violations). Proved mathematically and verified computationally (after fixing Part C's `seal_a/seal_h` filter to recover all `82` `Na8xc7#`/`Nh8xf7#` mate boards) that **zero 5th immediate-mate exit type exists** (`Ra1xra8` blocked by mandatory `bc8`; `Rh1-h8` quiet impossible; `Rh1xN(h8)` blocked by `rg8+bf8`; Regime-II pawn checks have `0` knights so king captures undefended pawn; `Nxb7#` refuted by mandatory `bc8xb7`; `O-O` never checks). | **THEOREM PASS / PART C CODE FAIL** (Defect 1: 82 sealed-corner mate boards dropped by Part C lines 1160–1161) |
| **4** | **Concrete Witnesses (`E1`–`E10`), `E4` Zig-Zags, `E8`, `E9` (`P_kill_g1`), `E10`** | Independently replayed in `python-chess 2.0.0` (no `-O`): (i) ALL 4 distinct `E4` zig-zag games (`a2xb3xa4`, `f2xe3xf4`, explicit `f2xg3xf4`, `h2xg3xh4`) match exact raw 4-field FEN with `s0B` (16p); (ii) `E8` (`R4`'s `P_kill` in $\mathcal{P}$ via `Qd1-c1-b1-d1`, 15p vs 22p); (iii) `E9` (`P_kill_g1` audited against `Nxh3` Light-capture foil — proved **genuinely in $\mathcal{U}$** because last ply must be `N->d6+`, `Nh3` already traps `ng1` at ply $L-1$ since `f3` checks `Ke1`, forcing Black's 2nd knight to die on Dark `d6` $\implies m_W$ even, $m_B$ odd; AND constructed explicit `s0B` proof games via `qd8-c7-b6-d8` and `qd8-e7-f6-d8` confirming BOTH legal replies `c7xd6` and `e7xd6` enter $\mathcal{P}$!); (iv) `E10a/b/c` verified ply-by-ply inside $\mathcal{C}_{\text{ext}}$ with constant `Phi_ext`; (v) Cross-track `G3-Seal(a1)+Nxc1` and `G3-Seal(h1)+Nxf1` proved in $\mathcal{P}$ via retroactive pre-seal 27-ply `s0B` games. | **PASS** (Minor Gap 4 on explicit 4th `E4` replay; Defect 3 on `X9a`/`X9b` handoff prose) |
| **5** | **Fresh Recompile, Verifiers & `check.py`** | Freshly compiled `verify_c1_c2.cpp` with `g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra` (`0` compiler warnings, `0` failures); ran `cross_check_python.py` (`python-chess 2.0.0`, no `-O`, `13/13` passed); ran `/Users/computer/checkmate-research/check.py` read-only (exit `0`). Every numeric count in `p1_extended_cage.md` matches stdout verbatim (including `30` bucket counts summing to `19,874,608` + `2,645,996` stay = `22,520,604`). | **PASS** (compilation/reproducibility clean; counts match stdout verbatim) |
| **6** | **Gate-2 Prose-to-Code Lock** | Full line-by-line cross-audit of `p1_extended_cage.md` against `verify_c1_c2.cpp` and `cross_check_python.py`. | **FAIL** (Defects 1, 2, 3 + Minor Gap 4 listed above) |

---

## Concise Fix Checklist for `P1` to Reach `FINAL PASS`

1. **Fix `verify_c1_c2.cpp` lines 1160–1161 (Part C):** Allow `A8` empty when `tsq == C7` (or `H8` empty when `tsq == F7`, not both) so all `49` `Na8xc7#` and `33` `Nh8xf7#` sealed-corner immediate-mate exit boards are included in Part C; re-run and update the Part C counts (`393,800`, `9,024`, `3,610`) in `p1_extended_cage.md`.
2. **Fix `"29-bucket"` $\to$ `"30-bucket"`** in `p1_extended_cage.md` (lines 13, 40, 160, 169, 243).
3. **Update `X9a`/`X9b` handoff prose** in `p1_extended_cage.md` (lines 59, 198, 199) to note that `G3-Sealed` corners with a friendly sealing knight block forward rank-1/8 3-cycles and close via **retroactive pre-seal splicing** (before `a2xb3`/`h2xg3`).
4. *(Recommended cleanup)* Add the explicit 4th `s0W` replay (`f2xg3xf4`) to `E4` in `verify_c1_c2.cpp` and `cross_check_python.py`.

---

## Round-2 Cold Re-Audit & Final Sign-Off

**Round-2 Verdict: `FINAL PASS`** *(100% Airtight — 0 Blocking Defects, 0 Compiler Warnings, 0 Stale Strings)*

### Verification of All 4 Round-1 Fixes
1. **Fix 1 — Part C Sealing-Knight Departure Filter (`verify_c1_c2.cpp` L1161–1174 & `p1_extended_cage.md` L40, L164–167, L243):** **VERIFIED PASS.**
   - Recompiled `verify_c1_c2.cpp` from scratch with `g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -I/Users/computer/checkmate-work/include` (`0` warnings, `0` failures).
   - Fresh stdout matches `p1_extended_cage.md` verbatim: **`394,776`** knight-capture exit boards tested, recovering all **`82`** sealing-knight departure mates (**`49` `Na8xc7#`** + **`33` `Nh8xf7#`**); target-square totals **`Nxc7#: 9,073`** (`9,024 + 49`), **`Nxf7#: 3,643`** (`3,610 + 33`), **`Nxg7#: 3,398`**, **`0` unexpected 5th mate types** (`X2x_IMM_MATE_OTHER = 0`). Matches Q1's independent `audit_cpp.cpp` count verbatim.
2. **Fix 2 — Bucket Count Lock (`29-bucket` $\to$ `30-bucket`):** **VERIFIED PASS.**
   - All 5 locations in `p1_extended_cage.md` (L13, L40, L160, L169, L243) updated to `30-bucket`. Automated `grep -nE '29-bucket|393,800|9,024|3,610'` returned `0` stale strings. All `30` non-guardrail exit buckets sum verbatim to `19,874,608` (`+ 2,645,996` stay `= 22,520,604` edges).
3. **Fix 3 — `X9a`/`X9b` Retroactive Pre-Seal Splicing Handoff (`p1_extended_cage.md` L59, L198, L199):** **VERIFIED PASS.**
   - Report now explicitly distinguishes unsealed forward 3-cycles from `G3-Sealed` corners with a friendly sealing knight (`W_N@a1 + Rb1` / `B_N@a8 + rb8` for `X9a`, where `{b1c1, d1c1}` is bipartite; `W_N@h1 + Rg1` / `B_N@h8 + rg8` for `X9b`, where `{f1, g1}` is $K_2$ bipartite) and mandates **retroactive pre-seal splicing** (executing `Nxc1`/`Nxf1` + the 3-cycle before `a2xb3`/`h2xg3` seals the corner), matching Q1's clean-room 27-ply `s0B` proof games.
4. **Fix 4 — Explicit 4th `E4` Zig-Zag Replay (`f2xg3xf4`):** **VERIFIED PASS.**
   - Verified `E4c` (`f2xg3, g3xf4`) explicitly replayed and asserted in both `verify_c1_c2.cpp` (L1609–1621) and `cross_check_python.py` (L75–77).

### Round-2 Fresh Execution Summary
- `g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra` fresh compile + run of `verify_c1_c2.cpp`: **PASS** (`0` warnings, `ALL ASSERTIONS PASSED WITH 0 FAILURES!`).
- `/Users/computer/checkmate-work/.venv/bin/python cross_check_python.py` (`python-chess 2.0.0`, no `-O`, `assert __debug__`): **PASS** (`0` failures).
- `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-research/check.py` (read-only): **PASS** (exit `0`).

**Final Sign-Off:** `P1` (`C0`, `C1`, `C2`, `E1`–`E10`, `verify_c1_c2.cpp`, `cross_check_python.py`, `p1_extended_cage.md`) is cleared with **`FINAL PASS`** for downstream handoff to `P2` and `P3`.
