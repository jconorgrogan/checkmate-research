# SA-38 Final Report: Castling-Allowed Domino Collapse at 29p/8p, 28p/4p, and 27p/0–1p — Full-Layer Proof of $W(29,8) = B(29,8)$

**Track:** `t38_domino_29_27`  
**Workspace:** `/Users/computer/checkmate-work/tracks/t38_domino_29_27/`  
**Master Verifier:** [verify_t38.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/verify_t38.py) (`assert __debug__`, no `-O`, exit `0`) + clean-room C++20 engine [verify_certs_clean.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/verify_certs_clean.cpp) (`#ifdef NDEBUG #error`, using `/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp`).  
**Scope / FIDE Clock Accounting:** All headline theorems hold in the **legal move graph omitting automatic 75-move and fivefold-repetition draws**, matching the exact inherited scope of `Checkmate-31-Equality`, `Checkmate-47`, `SA-3` (`t03`), `SA-4` (`t04`), `SA-7` (`t07`), and `SA-19` (`t19`). All **`22,818`** newly constructed explicit startpos-to-target games (and all **`11,409`** $J$-mirrors) additionally pass full FIDE draw checks (`max halfmove_clock = 31`, `0` 75-move draws, `0` fivefold repetitions) under both `clean_chess.hpp` and `python-chess==2.0.0`.  
**Dependency Independence:** Every headline result below depends **only** on already cold-audited **PASS** Wave-1 modules (`SA-3`/`t03`, `SA-4`/`t04`, `SA-7`/`t07`, `SA-19`/`t19`, plus archived `Checkmate-47`/`Mirror-Proof`/`Checkmate-31-Equality`) together with standalone `t38` certificates and C++20 sweeps. **Zero reliance** is placed on `t01`/`t02` (pending `SA-39`/`SA-40` audit), which independently cross-check the single-triple `13p` side.

---

## 1. Headline Scoreboard (Castling Allowed, Legal Move Graph)

| Material / Pawn Class | Published Baseline (`Checkmate-47` / `Four-Diagonals`) | After Wave-1 `SA-19` (`t19`, PASS) | **Stage 1: Pure Wave-1 PASS Domino (`t03+t04+t07+t19` alone)** | **Stage 2: Post-`t38` Complete Non-Double-Home Closure** | Reduction vs `SA-19` |
|---|---|---|---|---|---|
| **`29p / 8p`** | `30 / 70` empty-4 sets (`1,515,150` layouts) | `20 / 70` sets (`1,008,075` layouts) | `4 / 70` sets (`abcd, bcdh, cdef, efgh`; `202,500` layouts, `−79.91%`) | **`0 / 70` sets (`0` layouts) — $W(29, 8) = B(29, 8)$ PROVED!** ★ | **`−100.00%`** |
| **`28p / 4p`** | `23 / 28` empty-6 sets (`5,175` layouts) | `22 / 28` sets (`4,950` layouts) | `10 / 28` sets (`ab,ad,ae,ag,cd,de,dh,ef,eh,gh`; `2,250` layouts, `−54.55%`) | **`2 / 28` sets (`de, gh`; `450` layouts; `26/28` proved paired!)** | **`−90.91%`** |
| **`27p / 0–1p`** | Restricted (`Four-Diagonals`) | `35 / 94` Cap-2 shapes (`20` 13p + `15` 3+3) | `18 / 94` shapes (`3` 13p + `15` 3+3) | **`3 / 94` shapes (`0/54` 13p + `3/40` DH 3+3: `(af,be),(af,bg),(ah,bg)`)** | **`−91.43%`** |

### Main Theorems Proved

1. **Theorem 1 (Full-Layer Castling-Allowed Pairing at 29 Pieces, 8 Pawns — $W(29,8) = B(29,8)$):**  
   In the legal move graph omitting automatic draws (conditional on the archived castling reductions `Checkmate-47` / `Mirror-Proof` / `Checkmate-31-Equality` and cold-audited PASS Wave-1 tracks `t03`, `t04`, `t07`, `t19`), every reachable 29-piece checkmate with **8 pawns** (castling allowed) has a reachable $J$-mirror. Combined with `Checkmate-47` (`29p / 0–7p`), this completely closes **`29p / 0–8p`** across all 70 empty-4 file sets:
   $$W(29, p) = B(29, p) \qquad \forall\, p \in \{0, 1, 2, 3, 4, 5, 6, 7, 8\}.$$

2. **Theorem 2 (26 / 28 Intact-Pair Sets Closed at `28p / 4p` & 91 / 94 Cap-2 Shapes Closed at `27p / 0–1p`):**  
   Closing all 15 non-double-home Capture-2 shapes surviving Stage 1 (`3/3` single-triple `13p` shapes `[(b,cd),(c,ab),(f,gh)]` + `1/1` non-27p `13p` `BxP` shape `(c,dh)` + `12/15` two-triple `(3+3)` shapes) leaves **only the 3 double-home `(3+3)` shapes** `(af, be)`, `(af, bg)`, and `(ah, bg)` (where Capture 1 and Capture 2 are both home diagonals on `{a,f,h}` or stepped `a/f/h` captures):
   - At **`28p / 4p`**, **`26 / 28`** empty-6 sets are proved paired; **only 2 sets remain** (intact pairs `de` and `gh`, exact rank-refined ceiling **`450`** layouts vs `4,950` in `SA-19` and `5,175` published).
   - At **`27p / 0–1p`**, **0 / 54** single-triple (`30p/13p`) shapes survive and **only 3 / 40** two-triple (`30p/14p`, `3+3`) shapes survive (`(af,be), (af,bg), (ah,bg)`).

---

## 2. Gate 1 Anti-Smuggling Audit (`forced3` Exits, Drop-of-2 Law, and Pre-$D$ Zero-`P×P` Proof)

Projecting a 30-piece closure down to `29p/8p`, `28p/4p`, or `27p/0–1p` is **only** valid for branches closed by:
- **(a)** true opposite-starter joins (`paired`) preserving required castling rights and legal EP, **or**
- **(b)** forced 3rd-capture (`forced3`) exits whose **every** legal 3rd-capture reply at 29 pieces preserves at least **`nb >= 5` blocked files** (`>= 10` locked pawns at 29p, `>= 6` at 28p, `>= 2` at 27p — strictly impossible for `29p/8p` [`nb <= 4`], `28p/4p` [`nb <= 2`], and `27p/0–1p` [`nb == 0`]).

### 2.1 Drop-of-2 & Opposite-Polarity Law
Starting from `nb = 6` blocked files at 30p, reaching `29p/8p` (`nb <= 4`), `28p/4p` (`nb <= 2`), or `27p/0–1p` (`nb == 0`) requires **every** remaining capture (Captures 3, 4, and for 27p also 5) to reduce `nb` by the maximum possible drop of **2**. A single capture reduces `nb` by 2 **if and only if** it is a pawn-takes-pawn (`P×P` or en passant) capture between two adjacent blocked files `{f₁, f₂}` where the capturing file has a **single** locked pawn of the capturing color and the victim file has a **single** locked pawn of the victim color. In particular:
- Every `O×O`, `O×P`, and `P×O` 3rd capture reduces `nb` by at most `1` (`6 -> >= 5`).
- Two adjacent triple files with the **same polarity** (`122`+`122` or `112`+`112`) **cannot** break simultaneously (Way A requires opposite polarity `(112, 122)`).
- **Pre-$D$ Zero-`P×P` Lemma:** Before the first ordinary advance $D$, the only pawns off their home ranks are Capture 1 on `{b6, e6, g6}` (or `{b3, e3, g3}`) and optional single-stepped edge/`f` pawns on `{a3, f3, h3, a6, f6, h6}` (whose stepped `P×N` captures land only on `{b4, e4, g4, b5, e5, g5}`). Since no two files in `{b, e, g}` are adjacent, **zero `P×P` 3rd captures exist pre-$D$**; every pre-$D$ 3rd capture preserves `nb >= 5`.

### 2.2 Exhaustive Audit of Every Upstream `forced3` Exit (`stage1_audit_and_recount.py`)

| Upstream Module | `forced3` Mechanism | Cases Audited | Legal 3rd-Cap Replies Checked | **`min_nb_after` at 29p** | Verdict |
|---|---|---:|---:|---:|---|
| **`SA-3` (`t03`)** | `Nxf3+` / `Nxf6+` checks on reserved king | `48` configs | `96` tag-preserving | **`6`** (`(6,6):70, (6,7):10, (7,6):16`) | **GATE 1 PASS** |
| **`SA-4` (`t04`)** | All `forced3` branches (`9,457`) | `9,457` branches | `13,678` tag-pres + `310` right-losing = `13,988` | **`6`** (`(6,6,12):450, (6,6,13):13,228`) | **GATE 1 PASS** |
| **`SA-4` (`t04`)** | `Ke1-f2` checks (`direct_remove.cert`) | `626` checks | `1,186` tag-preserving (also D0 paired) | **`6`** | **GATE 1 PASS** |
| **`SA-7` (`t07`)** | `I-preD` `ipred_on_chk2740` | `2,740` checks | `5,480` replies | **`7`** | **GATE 1 PASS** |
| **`SA-7` (`t07`)** | `I-preD` `Nxf3+`/`Nxf6+` & Branch I `L2b` | all Branch I | all replies / `0` `nb<=6` words | **`7`** | **GATE 1 PASS** |
| **`SA-7` (`t07`)** | `B2` (`7,376` closed) & `B3b` (`92,909` closed) | `100,285` | `0` `forced3` used (100% true joins) | N/A (paired) | **GATE 1 PASS** |
| **`SA-38` (`t38`)** | All D1–D5 capture / check-cap / EP exits across `930` roots | `930` roots | `1,888` direct + `187` chk-cap + `147` EP = **`2,222`** | **`5`** (`>= 5` everywhere!) | **GATE 1 PASS** |

---

## 3. Stage 2 Complete Closure Ledger (Non-Double-Home `29p/8p`, `28p/4p`, `27p/0–1p`)

After Stage 1 (pure Wave-1 PASS `SA-3 + SA-4 + SA-7 + SA-19`), every surviving `nb == 6` Capture-2 branch capable of reaching `29p/8p`, `28p/4p`, or `27p/0–1p` falls into one of three buckets (Branch I is `0` by `SA-7` Theorem A; `lp <= 12` is `0` for all continuations by `Checkmate-47` + `Mirror-Proof` + `SA-19` Theorem 3):

### 3.1 `III-preD` (`B3a`) — `55` Reaching `(3+3)` Templates Partitioned Cleanly

| Template Family | Count | Reaches `29p/8p`? | Shapes Covered | Method & Verification Result |
|---|---:|---|---|---|
| **`NONHOME_PAWN31` (`r29`)** (`a7xb6+d2xc3`, `f7xe6+c2xd3`, `h7xg6+e2xf3`) | `3` (`22` groups) | **YES (ALL `r29`!)** | `(ad,bc)`, `(cf,de)`, `(eh,fg)` | **`p2k_preD_33.cpp`:** **`2,800,245 / 2,800,245`** targets, **`0` misses (100% CLOSED!)** |
| **`NONHOME_PAWN31` (CatB Upper)** | `14` (`94` groups) | No (`28p/27p` only) | non-DH `(3+3)` | **`p2k_preD_33.cpp`:** **`7,171,770 / 7,171,770`** targets, **`0` misses (100% CLOSED!)** |
| **`NONHOME_PAWN31` (CatA Lower, non-`r29`)** | `14` (`92` groups) | No (`28p/27p` only) | non-DH `(3+3)` | **`p2k_preD_33.cpp`:** **`14,554,615`** targets, **`31` misses** (ALL `h7xg6+c2xb3` tags `10,12`) $\longrightarrow$ **ALL `31/31` CLOSED** by explicit dual-starter games (`4` D0 in `certs_591_pxn.txt` + `27` D1/D2 in `certs_non_dh_259.txt` / `certs_non_dh_175_ext.txt`, **`0` misses!**) |
| **`STEPPED_CAP2`** (`a3xb4/f3xe4/f3xg4/h3xg4`, `a6xb5/f6xe5/f6xg5/h6xg5`) | `12` (`6` U + `6` L) | **NO (`0` `r29`!)** | **ONLY** `(af,be), (af,bg), (ah,bg)` | `p2k_preD_stepped.cpp`: `6/6` Upper closed (`1,659,740`, `0` misses); `6` Lower `99.981%` closed (`3,043,822`, `565` misses) — **NOT needed for Stage 2** (strictly inside the 3 surviving DH shapes). |
| **`DOUBLE_HOME`** (`6` opp + `6` same) | `12` | **NO (`0` `r29`!)** | **ONLY** `(af,be), (af,bg), (ah,bg)` | **Exact remaining frontier** for `28p/4p` (`de, gh`) & `27p/0–1p` (`3/94`). |

### 3.2 Discrete Surviving Targets (`B2` + `B3-postD` + `III_preD_miss31` = `930` Non-DH Roots)

Every single one of the **`930`** non-double-home discrete root targets (including **100% of all `127`** `r29` discrete targets!) is closed by explicit startpos-to-target games verified by **both** clean-room `clean_chess.hpp` and `python-chess==2.0.0`, with every capture/check-cap/EP exit along the D0–D5 proof trees verified `nb >= 5`:

| Target Class | Root Targets | Reaches `29p/8p` | Max Depth | Certificate File(s) | Full Startpos Games (`clean_chess` + `pychess`) | Remaining Open |
|---|---:|---:|---:|---|---:|---:|
| **`B3_fc`** (`(1,1)` forced-check `PxN`) | `100` | `30` | D0 | `certs_591_pxn.txt` | `200` | **`0`** |
| **`B2_ply2` `BxP`** (`('13p','c','dh')`) | `45` | `45` | D0–D2 | `certs_b2_45_bxp.txt` + `certs_b2_45_bxp_d2rem.txt` | `504 + 4,464 = 4,968` | **`0`** |
| **`B2_ply1` `r29` `PxN`** (`(b,cd),(c,ab),(f,gh),(ad,bc)`) | `52` | `52` | D0–D1 | `certs_591_pxn.txt` (`18`) + `certs_r29_34_vampires.txt` (`34`) | `36 + 1,106 = 1,142` | **`0`** |
| **`B3_dir`** non-DH (`(0,2)` `PxN`) | `356` | `0` | D0 | `certs_b3dir_356.txt` | `712` | **`0`** |
| **`B2_ply1`** non-DH non-`r29` `PxN` | `346` | `0` | D0–D5 | `certs_591_pxn.txt` (`114`) + `certs_non_dh_259.txt` + `certs_non_dh_175_ext.txt` + `certs_non_dh_final82.txt` | `15,796` *(incl. `31` miss31)* | **`0`** |
| **`III_preD_miss31`** (`h7xg6 + c2xb3`) | `31` | `0` | D0–D2 | `certs_591_pxn.txt` (`4`) + `certs_non_dh_259.txt` + `certs_non_dh_175_ext.txt` | *(counted above)* | **`0`** |
| **TOTAL NON-DH DISCRETE ROOTS** | **`930`** | **`127 / 127`** | **D0–D5** | **8 cert files (`11,409` distinct dual-starter boards)** | **`22,818` full games (`+ 11,409` $J$-mirrors)** | **`0`** |

*(Double-home discrete targets still open inside the 3 remaining shapes `(af,be), (af,bg), (ah,bg)`: `62` `B2_ply1` + `356` `B3_dir`; none reach `29p/8p`.)*

---

## 4. Dual-Engine Verification Summary & Reproduction

Running the standalone master verifier (without `-O`, assertions enforced in both Python and C++20):
```bash
OMP_NUM_THREADS=4 /Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t38_domino_29_27/verify_t38.py
```
independently verifies all 6 checks (exited `0`):
0. **Pristine repo untouched:** `/Users/computer/checkmate-research/check.py` exits `0`.
1. **Gate 1 `forced3` audit + Stage 1 domino recount:** `t03` (`48` configs, `min_nb=6`), `t04` (`9,457` branches, `13,988` replies, `min_nb=6`; `626` `Kf2` checks, `min_nb=6`), `t07` (`2,740` checks, `min_nb=7`; Branch I `0` `nb<=6` words), Stage 1 exact totals (`4/70`, `10/28`, `18/94`).
2. **Fresh C++20 compile (`-UNDEBUG`) & execution of `p2k_preD_33.cpp`:** `27,326,875` targets (`r29`: `2,800,245`, `0` misses; CatB Upper: `7,171,770`, `0` misses; CatA Lower: `17,354,860`, exact `31` misses all in `h7xg6_L_c2xb3` tags `10, 12`, decoded directly from stdout).
3. **Clean-room `clean_chess.hpp` full startpos replay (`verify_certs_clean.cpp`, `-UNDEBUG`):** **`22,818` full games + `11,409` $J$-mirrors verified, `0` failures, `max_hm = 31`, `draw75 = 0`, `rep5 = 0`**.
4. **Independent `python-chess` replay + exhaustive 930-root recursive proof-tree coverage:** all `22,818` games replayed (`11,409` distinct dual-starter boards); all `930 / 930` roots (`127` `r29` + `803` non-DH non-`r29`) 100% covered (`paired_D0=610, D1=4828, D2=3543, D3=1203, D4=258, D5=1749`, `0` uncovered leaves); all `2,222` capture/check-cap/EP exits (`1,888 + 187 + 147`) strictly satisfy **`min_nb_after = 5 >= 5`**.
5. **Exact Stage 2 domino recount:** `29p/8p -> 0/70 (0 layouts)`, `28p/4p -> 2/28 (de, gh; 450 layouts)`, `27p/0–1p -> 3/94 (0 13p + 3 DH 3+3)`.

---

## 5. Forced-vs-Inherited Accounting & Exact Remaining Frontier (Gate 4)

- **Inherited dependencies (exact, no silent gaps):**
  - Move-graph scope (omitting automatic 75-move and 5-fold repetition draws) inherited from `Checkmate-31-Equality`, `Checkmate-47`, `SA-3` (`t03`), `SA-4` (`t04`), `SA-7` (`t07`), and `SA-19` (`t19`).
  - `Checkmate-32-Proof/remove(h2)` 4 seed games (re-verified directly from `startpos` in both `clean_chess.hpp` and `python-chess`).
  - `t03/holes_exact.txt` (`1,075` exact `pawn31` residuals, already cold-audited PASS in `t21_qc_t03.md`).
  - **Pending-audit tracks `t01`/`t02` (`SA-1`/`SA-2`) are NOT used.** Even after `t01`/`t02` pass audit, the 3 remaining shapes for `28p/4p` and `27p/0–1p` are exclusively `(3+3)` double-home `14p` shapes (`0` `13p` shapes remain).
- **Exact remaining frontier to push `28p/4p -> 0/28` and `27p/0–1p -> 0/94`:**
  Closing the **3 double-home `(3+3)` shapes** `(af, be)`, `(af, bg)`, `(ah, bg)` requires:
  1. Castling-tag lift of `Checkmate-Layers/double.py` for the `12` `DOUBLE_HOME` pre-$D$ templates (`6` opposite-color + `6` same-color),
  2. Closing the `565` trapped-corner Lower `STEPPED_CAP2` misses (out of `3,043,822`; `6/6` Upper already `0` misses),
  3. Closing the `62` double-home `B2_ply1` targets + `356` double-home `B3_dir` targets.

---

## 6. Key Artifacts Index (`/Users/computer/checkmate-work/tracks/t38_domino_29_27/`)

- [verify_t38.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/verify_t38.py) — Standalone 6-check master verifier (exit `0`).
- [verify_certs_clean.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/verify_certs_clean.cpp) — Clean-room `clean_chess.hpp` full-game + $J$-mirror verifier (`22,818` games, `max_hm=31`, `0` draws).
- [stage1_audit_and_recount.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage1_audit_and_recount.py) — Gate 1 `forced3` audit (`t03/t04/t07`) + exact Stage 1 domino recount.
- [p2k_preD_33.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/p2k_preD_33.cpp) & [p2k_preD_stepped.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/p2k_preD_stepped.cpp) — C++20/OpenMP `pawn31` pre-$D$ provers (`27,326,875` `NONHOME_PAWN31` targets + `4,703,562` `STEPPED_CAP2` targets).
- [astar_2cap_591.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/astar_2cap_591.cpp), [astar_bxp_45.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/astar_bxp_45.cpp), [astar_from_remove_h2.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/astar_from_remove_h2.cpp), [astar_b3dir_356.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/astar_b3dir_356.cpp), [astar_2cap_vampire.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/astar_2cap_vampire.cpp) — C++20 dual-starter witness generators.
- Certificate files (`22,818` verified full startpos games): `certs_591_pxn.txt`, `certs_b2_45_bxp.txt`, `certs_b2_45_bxp_d2rem.txt`, `certs_r29_34_vampires.txt`, `certs_b3dir_356.txt`, `certs_non_dh_259.txt`, `certs_non_dh_175_ext.txt`, `certs_non_dh_final82.txt`.
