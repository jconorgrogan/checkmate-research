# SA-30 Report: Universal Closure of 30-Piece Branch I (`I-postD P×N` + `I-preD P×N` Across All 11 Castling Tags)

**Status:** **100% CLOSED & INDEPENDENTLY VERIFIED (Round-2 Patch — Zero Skipped `O-O`)** (`verify_t30.py`, `assert __debug__`, no `-O`, `65.29s`, exit `0`).
**Writable Workspace:** `/Users/computer/checkmate-work/tracks/t30_branchI_close/`
**Read-Only Repos Untouched:** `/Users/computer/checkmate-research/`, `/Users/computer/checkmate-work/extracted/`, `/Users/computer/checkmate-work/tracks/t07_30p_14to16/`.

---

## 1. Executive Summary & Scoreboard

Building on cold-audited `SA-7` (`t07_30p_14to16.md`, PASS from `SA-24`), `SA-30` closes **100.000% of every remaining displaced-pawn branch of 30-piece Branch I** (`Nxd1` / `Nxf1` officer-first captures across all 11 non-`00` castling tags `Q01..Q22, B02, B12, B22`, pawn counts `0..16`):

1. **Part 1 — `I-postD P×N` (`448 / 448` distinct, `1,372 / 1,372` raw) -> `100.000%` CLOSED (`0` open):**
   - `363` Depth-0 2-starter join games (`726` full FIDE `chess.Board()` games) + `85` exhaustive depth $\le 3$ continuation trees (`949` D1 + `6,200` D2 + `56` D3 = `7,205` 2-starter leaf pairs = `14,410` full FIDE `chess.Board()` games, max FIDE `halfmove_clock = 42`, `0` draws, plus `334` verified non-mate forced-3rd-capture leaves).
   - Combined `I-postD` closure (with `SA-7`): **`292,706 / 292,706 = 100.000%` CLOSED**.
2. **Part 2 — `I-preD P×N` Castling Lift (`qxp_castling.cpp` + `wide` across all `386` oriented sweeps & all 11 tags) -> `100.000%` CLOSED:**
   - First proves `I-preD P×O == I-preD P×N` identically across all 64 opening-step masks (no enemy rook, bishop, or queen can occupy a pawn capture square before `D`).
   - Lifts `Checkmate-30-Proof/erasure/qxp.cpp` & `wide.cpp` to all 11 castling tags using strictly verified single-turn seeds (**ZERO blind dual-turn injection**), supplemented by **`48` verified 2-starter extra seeds (`96` full FIDE `chess.Board()` games, `0` draws)** closing all 21 non-locked major sweeps (`B*2 c2xb3 [U=a1]`, `Q** g2xh3 [U=g1]`, `Q** f3xg4/h3xg4 [U=h2]`).
   - Directly closes **`2,453,194,186 / 2,458,350,680`** active `pawn31` candidates and **`437,041,092 / 437,042,715`** `wide` candidates before `D`, leaving strictly:
     - `51` omitted reserved home-diagonal sweeps (`229,363,500` pre-$D$ cands) $\to$ Part 3 Mode 3K,
     - `27` unreserved corner-trapped home-edge sweeps (`4,383,836` cands) $\to$ Part 3 Mode 2K1,
     - `6` genuinely parity-locked trapped-knight sweeps (`769,560` cands: `Q*2 c2xb3 [U=a1]` and `B*2 g2xh3 [U=g1]`) $\to$ Part 3 Mode 2K2 + Mode 2K-Trap-Adv,
     - **`3,098` mutually-blocked dead-end sinks** (`3,042` across 169 small sweeps + `56` non-`U=g1` sinks inside `B*2 g2xh3`; containing all `1,623` `wide_bad`) $\to$ **`3,098 / 3,098 = 100.000%` CLOSED (`0` open, `0` skipped `O-O`)** in pure `python-chess` (`routes_qxp_sinks.py`: `1,360` Depth-1 incl. all `338 / 338` depth-1 `B*2` `O-O` moves certified in `qxp_d1_oo_338.cert`; `close_1738_qxp_sinks.py`: `1,738` Depth-2 / 3-ply split / 5-cycle / 6- and 8-ply rook-untrap incl. all `224 / 224` depth-2 `B*2` `O-O` moves certified in `qxp_d2_oo_224.cert`).
3. **Part 3 — Post-$D$ `locked_castling` (`4.89 BILLION` states) + `B*2` Pre-$D$ `O-O` (`60.9M` states) -> `100.000%` CLOSED (`0` open, `0` skipped `O-O`):**
   - `locked_castling.cpp` evaluates all `2,603` post-$D$ jobs (`4,886,272,362` candidates across Modes 3K / 2K1 / 2K2 / 2K-Trap-Adv): `2,118 / 2,603` jobs hit `0` misses directly (`4,886,061,770` closed at Depth 0; `210,592` raw misses).
   - `close_locked_residuals.cpp` (strict v5, 4 OpenMP threads, zero checking-move route shortcuts, explicit `O-O` closure) closes **`209,526 / 210,592` (`99.4938%`)**, explicitly proving **ALL `14,047 / 14,047` legal post-$D$ `B*2` `O-O` moves** (`14,034` via 2-ply `close_b2_oo_pxn_v2` + `D` + White knight/`Ra1` + `13` via 10-ply `close_b2_oo_pxn_v2` + `D` + `Kh1/Kh2` 5-cycle + Black wait; `0 oo_fail`), with all `940 / 940` smothered mates independently verified in `python-chess` as genuine 0-castle checkmates on non-`00` tags (strictly belonging to already-proved tag `00`).
   - `close_final_locked_open.py` + `solve_last20_locked.py` close **ALL `1,066 / 1,066` remaining states (`0` open out of `4,886,272,362`, `0` skipped `O-O`!)**:
     - `1,056 / 1,066` via `9,296` independently replayable `s5` continuation witnesses (`locked_final_1056.cert`: `372` `CHK_S5_4PLY_RK` + `6` `CHK_S5_4PLY` + `8,914` `S5_4PLY` + `4` `S5_4PLY_AT_SPLIT`, plus `3,820` direct 2-ply `s5`),
     - **ALL `94 / 94` legal post-$D$ `O-O` moves** on `locked_residuals_open.err` (including `idx=964, 965`) explicitly certified in `locked_final_oo_94.cert` (`92` `OO_B2_2PLY_N` + `2` `OO_B2_10PLY`) and independently replayed in `verify_t30.py`,
     - `10 / 10` remaining corner-double-locked states (`20` failing `(b, m)` pairs) via **`40 / 40` explicit 2-starter full FIDE `chess.Board()` games** (`locked_last20_games.txt`, max `57` plies, max FIDE `halfmove_clock = 34`, `0` draws).
   - `close_b2_oo_pxn_v2.cpp` independently rebuilds and verifies exact `Checkmate-30-Proof/expandf` totals (`B02=217,611,920`, `B12=87,044,680`, `B22=87,044,720`) and closes **ALL `29 / 29` `B02/B12/B22` pre-$D$ `O-O` cases (`60,925,940 / 60,925,940` candidates, `0` misses)**.
4. **Exact TDD Pawn-Layout Impact (Independently Base-$2^{80}$ Verified):**

| Bucket / Union | Total Layouts (0–16p) | 13 Pawns | 14 Pawns | 15 Pawns | 16 Pawns |
|---|---:|---:|---:|---:|---:|
| Branch I (L1 baseline) | 64,878,518,730 | 0 | 1,365,190,005 | 22,677,938,100 | 40,835,390,625 |
| Branch I (`SA-7` L2b) | 47,214,140,625 | 0 | 0 | 6,378,750,000 | 40,835,390,625 |
| **Branch I (`SA-30` — intact only)** | **2,562,890,625** | **0** | **0** | **0** | **2,562,890,625** |
| *Branch I Reduction (`SA-7` $\to$ `SA-30`)* | **-44,651,250,000 (-94.57%)** | 0 | 0 | **-6,378,750,000 (-100%)** | **-38,272,500,000 (-93.72%)** |
| Branch II + III (`SA-7` L2) | 252,615,375,000 | 455,625,000 | 9,901,406,250 | 73,947,937,500 | 168,310,406,250 |
| All 30p Union (L1 baseline) | 355,022,919,811 | 1,498,590,000 | 26,977,843,336 | 145,345,689,600 | 181,200,796,875 |
| All 30p Union (`SA-7` L2b) | 267,227,015,625 | 455,625,000 | 9,901,406,250 | 75,669,187,500 | 181,200,796,875 |
| **All 30p Union (`SA-30`)** | **255,178,265,625** | **455,625,000** | **9,901,406,250** | **73,947,937,500** | **170,873,296,875** |
| *Global 30p Reduction (`SA-7` $\to$ `SA-30`)* | **-12,048,750,000 (-4.51%)** | 0 | 0 | **-1,721,250,000** | **-10,327,500,000** |

The ONLY remaining layouts in 30-piece Branch I are the exact $15^8 = 2,562,890,625$ **16-pawn intact** (`I-preD O×O`, zero displaced pawns) layouts handled by `SA-29`. At 0–15 pawns, Branch I is now **provably empty (`0`)**.

---

## 2. Detailed Breakdown by Component

### 2.1 Part 1: `448` Distinct (`1,372` Raw) Open `I-postD P×N` States
- Source set reconstructed independently from `t07_30p_14to16/i_postd_small.txt` (`599` distinct) minus `i_postd_599_s5.cert` (`151` closed): `124 s5_dir + 252 s5_fc + 68 w5c3_fc + 4 w5uc_fc = 448` distinct states.
- **Depth-0 explicit 2-starter join games (`363 / 448`):**
  - `close_448_ipostd.py` $\to$ `ipostd_depth0_paths.txt` (`348` states = `696` full FIDE games),
  - `close_100_s5dir.py` $\to$ `ipostd_extra_d0.txt` (`15` states = `30` full FIDE games).
- **Exhaustive continuation trees (`85 / 448`, genuinely first-move-parity-locked `s5_dir`):**
  - `close_100_s5dir.py` $\to$ `ipostd_tree_cert.txt`: `85` verified root games (one starter) + exhaustive traversal of every legal quiet tag-preserving continuation (including `O-O` in `B*2`, explicitly closed!) terminating at:
    - `949` Depth-1 + `6,200` Depth-2 + `56` Depth-3 = `7,205` opposite-starter verified full FIDE leaf games (`14,410` verified leaf games),
    - `334` verified `FC2` non-mate forced-3rd-capture leaves (zero quiet tag-preserving escapes).
  - Total explicit FIDE games replayed and verified from `chess.Board()` in Part 1: **`15,136` games** (`0` FIDE 75-move or 5-fold draws).

### 2.2 Part 2: `I-preD P×N` Castling Lift (`qxp_castling.cpp` + `wide` + `3,098` Sinks)
- **Prerequisites (`prep_pawn31_table.py`, `prep_s5_table.py`):**
  - `pawn31_meta.txt`: `138` verified `pawn31` families (all `756` `pawn31/allseeds` games replayed, `1,075` exact round-trip `pawn31/filter.log` residuals, `4,608` slider-safety checks passed).
  - `s5_bad_table.txt`: `61,038` total rows (`60,683` from all `290` `s5/*.out` files + `355` open `wave4/bishop` `B02 d=45` parents).
- **48 Verified 2-Starter Extra Seeds (`gen_qxp_extra_seeds.py` $\to$ `qxp_extra_seeds.txt`, `qxp_extra_games.txt`):**
  - When a trapped knight `U` is immobile (`U in {a1, g1, h2}`), the bipartite parity invariant $C(L) - t \pmod 2$ is conserved inside the pre-$D$ BFS graph; hence both knight-color parities require explicit 2-starter seeds.
  - All `48` pairs (`96` full FIDE games) are verified from `chess.Board()` at their exact single `end_turn = 0` (`0` draws, exact `castling_rights`, `0` EP), covering `B02/B12/B22 c2xb3 (U=a1)` (12 pairs), `Q01..Q22 g2xh3 (U=g1)` (12 pairs), `Q01..Q22 f3xg4 (U=h2)` (12 pairs), and `Q01..Q22 h3xg4 (U=h2)` (12 pairs).
- **Sweep Totals (`qxp_castling.cpp` $\to$ `qxp_castling.log`, `386` sweeps across all 11 tags):**
  - `51` omitted `pawn31` reserved home diagonals: `229,363,500` pre-$D$ candidates $\to$ handed off to Part 3 Mode 3K.
  - `335` active `pawn31` sweeps: `2,458,350,680` candidates; `2,453,194,186` closed directly before `D`, leaving:
    - `4,383,836` corner-trapped home-edge states (`27` sweeps) $\to$ handed off to Part 3 Mode 2K1,
    - `769,560` parity-locked trapped-knight states (`6` sweeps: `Q*2 c2xb3 U=a1` = `419,760`, `B*2 g2xh3 U=g1` = `349,800`) $\to$ handed off to Part 3 Mode 2K2 & Mode 2K-Trap-Adv,
    - **`3,098` small mutually-blocked dead-end sinks** (`3,042` across 169 small sweeps + `56` non-`U=g1` sinks in `B*2 g2xh3`; stored in `qxp_all_3098_sinks.txt`).
  - `78` `wide` advanced-diagonal sweeps: `437,042,715` candidates; `437,041,092` closed directly; all `1,623` `wide_bad` are a strict subset of the `3,098` sinks (`0` wide-only misses).
- **100% Sink Closure (`3,098 / 3,098` $\to$ `0` open, `0` skipped `O-O`):**
  - `routes_qxp_sinks.py` (exact `s5/routes.py` 1/3/5-ply + forced check + tag-drop + capture + **explicit 11-ply `Kh1/Kh2` 5-cycle closure of ALL `338 / 338` depth-1 `B*2` `O-O` moves** saved to `qxp_d1_oo_338.cert`): closes **`1,360 / 3,098`**, leaving `1,738` sinks (`qxp_sinks_after_routes.txt`) where the side to move has ONLY pawn pushes.
  - `close_1738_qxp_sinks.py` (3-ply 2-step pawn splits, 11-ply slider 5-cycles, Depth-2 `qxp`/`s5`/checking-square `pre_sq->d+`+`PxN`/`wide`, universal 6- and 8-ply rook-untrap, plus **explicit 14-ply `Kh1/Kh2` 5-cycle [`176`] & 8-ply rook-untrap [`48`] closure of ALL `224 / 224` depth-2 `B*2` `O-O` moves** saved to `qxp_d2_oo_224.cert`): closes **`1,738 / 1,738` (`0` open)**.

### 2.3 Part 3: Post-$D$ `locked_castling` (`4.89B`) + Residuals + `B*2` Pre-$D$ `O-O` (`60.9M`)

| Mode | Scope | Jobs | Zero-Miss Jobs | Post-$D$ Candidates | Depth-0 Misses | Closed by v4 + Final Cert + 40 Games | Still Open |
|---|---|---:|---:|---:|---:|---:|---:|
| M0 (`3K`) | 51 omitted reserved home diags | 1,188 | 988 | 4,764,507,700 | 152,193 | 152,193 | **0** |
| M1 (`2K1`) | 27×2 unreserved corner-trapped | 1,272 | 1,010 | 105,473,586 | 45,662 | 45,662 | **0** |
| M2 (`2K2`) | 6 locked `Q*2 c2xb3 (U=a1)` / `B*2 g2xh3 (U=g1)` | 137 | 114 | 15,521,516 | 12,737 | 12,737 | **0** |
| M3 (`2K-Adv`) | 6 displaced advances (`b3-b4`/`h3-h4`) via `s5` | 6 | 6 | 769,560 | 0 | 0 | **0** |
| **Total Post-$D$** | **All 11 castling tags** | **2,603** | **2,118** | **4,886,272,362** | **210,592** | **210,592** | **0** |
| `B*2 O-O` (`v2`) | `B02` (9), `B12` (10), `B22` (10) pre-$D$ `O-O` | 29 | 29 | 60,925,940 | 0 | 0 | **0** |

- **`close_locked_residuals.cpp` (strict v5, 4 threads):** Re-runs all `485` non-zero jobs keeping exact single-turn `seen` bitsets at both turns; closes `209,526 / 210,592` (`99.4938%`) via Depth-1 `seen`, verified `s5` `d2`/`wide` reductions, non-checking 3/5-ply `routes.py` knight staging (with exact post-`m` `un_after` check on `Ke1<->Kd1` waits), **ALL `14,047 / 14,047` legal post-$D$ `B*2` `O-O` moves** (`14,034` 2-ply + `13` 10-ply `Kh1/Kh2` 5-cycle from `close_b2_oo_pxn_v2`), and `940` genuine 0-castle smothered mates on non-`00` tags (every single one of the `940` audited in `python-chess` via `locked_smothered_audit.txt`).
- **`close_final_locked_open.py` + `solve_last20_locked.py`:** Closes all `1,066 / 1,066` remaining states (`0` open, `0` skips, `0` skipped `O-O`):
  - `378 / 378` `chk_unres_escape` (`Ng8-f6+ Ke8-f7` on `Q01/Q02/B02`) via 4-ply `s5` witnesses (`372 CHK_S5_4PLY_RK` + `6 CHK_S5_4PLY`),
  - `678 / 678` `A == T` `d2_1`/`d2_2` states via `8,914` exact 4-ply `s5` witnesses (`[PxN, N(z2->z1), D1, N(z1->X)]`),
  - **ALL `94 / 94` legal post-$D$ `O-O` moves** on `locked_residuals_open.err` (`92` `OO_B2_2PLY_N` + `2` `OO_B2_10PLY` on `idx=964, 965`) explicitly certified in `locked_final_oo_94.cert`,
  - `10 / 10` double-corner-locked `2K1` states (`20` failing `(b, m)` pairs) via `40 / 40` explicit 2-starter full FIDE `chess.Board()` games (`locked_last20_games.txt`, using the unlocked `Bf8`/`Bf1` 5-move odd bishop cycle for opposite-starter parity; max `57` plies, max FIDE `halfmove_clock = 34`, `0` draws).

---

## 3. Gates 1–4 Epistemic & Adversarial Audit

| Gate | Requirement | SA-30 Compliance & Honest Accounting |
|---|---|---|
| **Gate 1 (No Smuggled Premises)** | Zero rabbit-in-the-hat assumptions, zero blind dual-turn seed injection, exact `s5/plus.cpp:56` (`digit >= 2`) & `req_mask` compliance, zero skipped legal `O-O`. | Every seed in `qxp_castling`, `locked_castling`, and `close_b2_oo_pxn_v2` is injected strictly at its exact verified single `end_turn`. During internal self-audit of `close_locked_residuals.cpp` v3, we caught and removed an unsound `try_routes_3_5` fallback inside the checking-move branch (`378` `chk_unres_escape` states), then re-closed all `378` via exact `s5` 4-ply witnesses. Following cold audit `SA-58` (`t58_qc_t30.md`), we eliminated ALL `14,609` skipped legal `B*2` `O-O` moves (`338` depth-1 `qxp` + `224` depth-2 `qxp` + `14,047` post-$D$ `locked_residuals` incl. all `94` in `locked_residuals_open.err`), fixed the latent `un_after` check on `Ke1<->Kd1` waits, and hardened `check_s5_board()` to enforce turn, castling rights, and `not has_legal_en_passant()` internally. All `940` smothered mates were audited individually in `python-chess`. |
| **Gate 2 (Exact Prose-to-Theorem Lock)** | Exact domain alignment between code, certificates, and headline claims. | Headline claims strictly separate **displaced-pawn Branch I** (`100%` closed; `14p = 0`, `15p = 0`, `44,651,250,000` cut) from **intact 16-pawn Branch I** (`2,562,890,625 = 15^8` layouts, owned by `SA-29`). Every C++ file enforces `#ifdef NDEBUG #error`; every Python verifier enforces `assert __debug__` and runs without `-O`. |
| **Gate 3 (Independent Verification)** | Standalone end-to-end replay without `-O`. | `/Users/computer/checkmate-work/tracks/t30_branchI_close/verify_t30.py` independently verifies all 5 parts in `65.29s` (replaying `15,136 + 96 + 40 = 15,272` full FIDE `chess.Board()` games, all `3,098` `qxp` sinks, all `338` depth-1 `O-O` certs, all `224` depth-2 `O-O` certs, all `940` smothered mates, all `9,296` `s5` witnesses, all `94` post-$D$ `O-O` certs, and both base-$2^{80}$ TDD counts, with ZERO skipped `O-O`) and exits `0`. |
| **Gate 4 (Forced vs. Posited Accounting)** | Separate what is unconditionally FIDE-proved from inherited upstream conventions. | **Unconditionally FIDE draw-free (`is_seventyfive_moves()==False`, `is_fivefold_repetition()==False`):** all `15,272` explicit full `chess.Board()` games (all `448` `I-postD P×N`, all `48` `qxp` extra seeds, and all `20` final locked targets). **Inherited move-graph reachability convention (matching `Checkmate-30-Proof` & `Checkmate-31-Equality`):** the C++ BFS sweeps (`qxp_castling`, `locked_castling`, `close_b2_oo_pxn_v2`), `s5` pairings, and `Checkmate-30-Proof` tag-`00` reduction operate on the standard chess move graph (ignoring automatic 75-move/5-fold draw halts along long BFS paths); tag-drop reductions terminate by strict descent in the finite castling-tag poset down to `Checkmate-30-Proof` tag `00`. |

---

## 4. Verification Command & Key Files

```bash
/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t30_branchI_close/verify_t30.py
```

Key artifacts in `/Users/computer/checkmate-work/tracks/t30_branchI_close/`:
- **Master verifier:** `verify_t30.py` (`verify_t30.log`)
- **Part 1 (`448` `I-postD P×N`):** `close_448_ipostd.py`, `close_100_s5dir.py`, `ipostd_depth0_paths.txt`, `ipostd_extra_d0.txt`, `ipostd_tree_cert.txt`
- **Part 2 (`I-preD P×N` `qxp` + `wide`):** `prep_pawn31_table.py`, `pawn31_meta.txt`, `prep_s5_table.py`, `s5_bad_table.txt`, `gen_qxp_extra_seeds.py`, `qxp_extra_seeds.txt`, `qxp_extra_games.txt`, `qxp_castling.cpp`, `qxp_castling.log`, `qxp_all_3098_sinks.txt`, `close_qxp_sinks.py`, `routes_qxp_sinks.py`, `qxp_d1_oo_338.cert`, `qxp_sinks_after_routes.txt`, `close_1738_qxp_sinks.py`, `qxp_d2_oo_224.cert`
- **Part 3 (`locked_castling` + residuals + `B*2 O-O`):** `locked_castling.cpp`, `locked_castling.log`, `close_locked_residuals.cpp`, `close_locked_residuals_v5.log`, `locked_residuals_open.err`, `locked_smothered_audit.txt`, `close_final_locked_open.py`, `locked_final_1056.cert`, `locked_final_oo_94.cert`, `solve_last20_locked.py`, `locked_last20_games.txt`, `close_b2_oo_pxn_v2.cpp`, `close_b2_oo_pxn_v2.log`
- **Part 4 (Exact TDD recount):** `compute_tdd_sa30.py`, `bdd_branchI_SA30.{txt,tdd}`, `bdd_all_SA30.{txt,tdd}`
