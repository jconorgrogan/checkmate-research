# SA-49 (`t49_six_piece_rq`) Pause Checkpoint

**Timestamp:** 2026-12-25 17:47 EST  
**Status:** PAUSED cleanly per user directive. All local processes stopped (`NONE`), both Colab VMs (`t49_vm1`, `t49_vm2`) terminated (`colab sessions`: empty; `colab usage`: `0.00/hr`, `Active assignments: 0`, balance `4957.73 CU`), pristine `/Users/computer/checkmate-research/check.py` verified PASS, Mac disk `8.8 GiB` free.

---

## 1. Exact Proved Checkpoint Scoreboard (`157 / 164` Pawnless `K+{R,Q}` Inventories, `0` Unresolved)

- **Convention:** Standard FIDE chess from White-first initial array, automatic draws active (`halfmove_clock <= 150` at mate, 5-fold repetition), placement-only (`rights` merged — matching `Guard-Proof`, `t16_six_piece`, `t37_six_piece_kb2`, and `Supply-Bounds.csv`). Pointwise `W = B` proved via verified 2-square White pawn starter-swap prefixes.
- **Disjointness:** 100% verified (`0` overlap) against `Guard-Proof` (`140` invs, `0` B/R/Q), `SA-16` (`154` invs, `w=1` + `K+{N,B}^+`), and `SA-37` (`36` invs, `K+P+B+...`, `0` R/Q).
- **Master Exact CSV:** [six_piece_rq_exact_157_checkpoint.csv](file:///Users/computer/checkmate-work/tracks/t49_six_piece_rq/six_piece_rq_exact_157_checkpoint.csv)
- **Depth-5 Pawnless Exclusions TSV (`16` dual-verified FENs):** [pawnless_fail5_fens_checkpoint.tsv](file:///Users/computer/checkmate-work/tracks/t49_six_piece_rq/pawnless_fail5_fens_checkpoint.tsv)

| Family | Scope | Done / Total | Geometric Mates | `fail1` | `fail2` | `fail3` | `fail4` | `fail5` | `fail6` | Exact Reachable / Winner | Exact Both Colors (`W = B`) | Odd Invs |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **`B1`** (`w=2` Rooks) | `NR, BR, RR` vs `K+2` | **30 / 30 (100%)** | 807,617,844 | 78,377,844 | 2 | 0 | 0 | 0 | 0 | **729,239,998** | 1,458,479,996 | 4 |
| **`B2`** (`w=2` Queens) | `NQ, BQ, RQ, QQ` vs `K+2` | **40 / 40 (100%)** | 6,551,072,072 | 1,862,292,278 | 14 | 0 | 0 | 0 | 0 | **4,688,779,780** | 9,377,559,560 | 4 |
| **`C1`** (`w=3` Rooks) | `K+{N,B,R}^3` (`>=1 R`) vs `K+1` | **24 / 24 (100%)** | 2,259,396,688 | 373,759,420 | 88 | 66 | 0 | 0 | 0 | **1,885,637,114** | 3,771,274,228 | 2 |
| **`C2`** (`w=3` Queens) | `K+{N,B,R,Q}^3` (`>=1 Q`) vs `K+1` | **40 / 40 (100%)** | 24,087,361,136 | 8,032,637,384 | 420 | 384 | 0 | 0 | 0 | **16,054,722,948** | 32,109,445,896 | 6 |
| **`A1`** (`w=4` Rooks) | `K+{N,B,R}^4` (`>=1 R`) vs `K` | **10 / 10 (100%)** | 1,704,085,092 | 317,543,282 | 1,540 | 3,345 | 0 | 0 | 0 | **1,386,536,925** | 2,773,073,850 | 3 |
| **`A2`** (`w=4` Queens) | `K+{N,B,R,Q}^4` (`>=1 Q`) vs `K` | **13 / 20 (65%)** | 10,483,734,896 | 3,660,409,638 | 438 | 11,185 | 0 | **16** | 0 | **6,823,313,619** | 13,646,627,238 | 3 |
| **TOTAL (`SA-49` Exact)** | **Pawnless `K+{R,Q}`, `0` unres** | **157 / 164 (95.7%)** | **45,893,267,728** | **14,325,019,846** | **2,502** | **14,980** | **0** | **16** | **0** | **31,568,230,384** | **63,136,460,768** | **22** |

### Completed Complete Class Milestones
- **100% of ALL `w = 2` pawnless `K+{R,Q}` (`70 / 70` = `5,418,019,778` / winner)** -> completes `100 / 100` `w = 2` pawnless 6-piece chess.
- **100% of ALL `w = 3` pawnless `K+{R,Q}` (`64 / 64` = `17,940,360,062` / winner)** -> completes `84 / 84` `w = 3` pawnless 6-piece chess.
- **100% of ALL pawnless Rook-only (`64 / 64` = `A1 + B1 + C1` = `4,001,414,037` / winner)** -> completes `195 / 195` pawnless queenless 6-piece chess.

---

## 2. Key Verified Mathematical Discoveries (Strictly Dual-Verified)

1. **16 First-Ever Pawnless (`m = 6, p = 0`) Depth-5 Retrograde Exclusions (`NNQQ`: 4, `NBQQ`: 12):**
   - Canonical family: `1Q6/k1Q5/N1K5/...` + `h`-file mirrors, where the 4th officer defends `Na6` (`N` on `{c5, b4}` -> `4` in `NNQQ`; `B` on `{b5, c4, d3, e2, f1, c8}` -> `12` in `NBQQ`).
   - Exact 5-ply proof: forced `b7-b8=Q#` -> `ka8-a7` -> `b6-b7+` -> `ka7-a8` (double check `Qc7 + Pb6` on `a7`) or `kb8-a8` after `a8xNa7` (double check `Qc7 + Na6` on `b8`) -> `0` legal 5-ply predecessors (`fail4 = 0`, `fail5 = 16`, `fail6 = 0`).
   - Independently verified `16 / 16` in BOTH `python-chess==2.0.0` (NO `-O`) and `SA-20`'s zero-dependency `clean_chess.hpp` ([verify_excl49.cpp](file:///Users/computer/checkmate-work/tracks/t49_six_piece_rq/verify_excl49.cpp)).
   - *Predicted on resume:* The remaining `7` `A2` inventories (`NRQQ`, `NQQQ`, etc.) will contain additional instances of this exact same depth-5 family (`R` defending `Na6` on `a1..a5`/`d6..h6`, `Q` defending `Na6`).
2. **22 Genuinely Odd Exact Checkmates (Castling-Forced Symmetry Breaking):**
   - `BRRR, NBRR, NNRQ, NNRR, RQQb, RQQn, RQbq, RQbr, RQrq, RQrr, RRQQ, RRQb, RRQn, RRQq, RRQr, RRRQ, RRRq, RRRr, RRbq, RRbr, RRrq, RRrr` (plus odd `fail3` counts in `NBRR, BBRR, NRRR, RRRQ, BBRQ, RRQQ`). Independently confirmed bit-for-bit on `RRrr` (`26,495,905`) in `clean_enum49` (`clean_chess.hpp`).
   - Includes the unique 1-in-1.89B `RRRr` witness `8/8/8/8/8/8/3R3R/2KR2kr b` (`...g2xNh1=r O-O-O#`, [wit_C1_final.tsv](file:///Users/computer/checkmate-work/tracks/t49_six_piece_rq/wit_C1_final.tsv)).
3. **Clean-Room Cross-Checks (`0` Diff & `FAIL=0`):**
   - Full independent enumerator [clean_enum49.cpp](file:///Users/computer/checkmate-work/tracks/t49_six_piece_rq/clean_enum49.cpp) (`clean_chess.hpp`, zero shared code): **0 diff** across `BRbb, NRqq, RRqq, NRnn, RRrr, NNNR, NNNQ` (plus pawned `PPPR, PPBR` at depth 6, confirming `2` brand-new depth-4 exclusions in `PPBR`, strictly separated from the `157` exact pawnless total).
   - Clean-room FIDE witness replayer [verify_witnesses49.cpp](file:///Users/computer/checkmate-work/tracks/t49_six_piece_rq/verify_witnesses49.cpp) (`clean_chess.hpp`): **100% PASS (`FAIL = 0`)** across all prefix books (`open_v2`, `bv`, `extra`, `extra2`, `8p..8p5`, `pp`, `unwall`, `castle`, `castle_sac`, `castle_bp`) and every batch witness file.
4. **Separate Non-Exact Scans (Strictly Excluded from `31.568B` Exact Sum):**
   - Retained castling rights (`rights > 0`) depth-4 scans saved in `rights_*.csv` (`f2_r = f3_r = f4_r = 0` on every scanned inventory).
   - Partial `A2b1` Stage-1 depth-4 UB saved in `s1_A2b1_partial.csv` (`NQQQ, NRRQ, BQQQ, NBRQ`: `3.492B` pass, `f4 = 0`, NOT yet closed to `0` unres).
   - Pawned Rook Phase-1B depth-6 UB scan (`PPPR, PPNR, PPBR, PNNR, PPRR` = `131.2M` pass, `PPBR` `f4 = 2`, `f5 = f6 = 0`).

---

## 3. Exact Remaining Work to Resume & Complete `164 / 164` (~35–45 min wall-clock)

Only **`7 / 164`** pawnless inventories remain (all `w = 4` Queens in `A2`):
- **Group 1 (`A2b1`, 5 invs):** `NQQQ`, `NRRQ`, `BQQQ`, `NBRQ`, `BRRQ`
- **Group 2 (`A2b2b`, 2 invs):** `NRQQ`, `BRQQ`

### Resume Commands
1. Use full `PFX4` (including `prefixes_p0_w4_open_v2.txt` and `prefixes_p0_w4_8p5.txt` — pack updated `t49_turbo_v3.tgz` if using a Colab High-RAM VM for `A2b1` while Mac runs `A2b2b` `NRQQ, BRQQ`).
2. Run `sweep49_kw 4` -> `finish49_v3` (`s2fast -> s2a -> fast -> ultra`) -> `sweep49_rights` -> `verify_witnesses49`.
3. Run `./verify_excl49` (and `python-chess==2.0.0` NO `-O`) on any positions surviving `ultra` in `NQQQ`, `NRQQ`, etc. to dual-verify every remaining pawnless depth-5 exclusion!
4. Run final master aggregation, clean-room audit suite (including 2–3 extra `clean_enum49` Queen checks + `witnesses_rq_sample.pgn` + `check.py`), stop any resumed Colab VMs cleanly, and write `/Users/computer/checkmate-work/reports/t49_six_piece_rq.md`.
