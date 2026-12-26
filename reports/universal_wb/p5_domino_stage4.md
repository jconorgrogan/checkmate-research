# Stage-4 Castling-Allowed Domino Closure (`P5`): Five New Full Layers Closed (`29p/11p`, `28p/6..7p`, `27p/2..3p`)

**Verdict:** **PASS (EXIT 0 — 49.93s full standalone clean-room verification, 26/26 SHA-256 verified artifacts)**  
**Track / Workspace:** `/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/`  
**Master Verifier:** [`verify_stage4.py`](file:///Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/verify_stage4.py) (logged verbatim in [`verify_stage4.log`](file:///Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/verify_stage4.log))

---

## 1. Executive Summary & Headline Theorems

Building on the signed-off Stage-3 baseline (`t38_stage3_domino.md`, untouched and SHA-256 verified 18/18), Stage 4 eliminates **100.000% of all remaining `nb = 5` Capture-3 exits** (`25,802` raw post-$D$ exits across `19,227` unique targets plus all `5,840` pre-$D$ `PRED_3C_UU` / `PRED_3E_UL` frame-captures spanning `54,870,758` concrete 29-piece states) across the entire castling-allowed chess move graph (`W(30) = B(30)` convention: legal moves, castling rights, en passant, promotions enforced; omitting 75-move/5-fold draw termination, while **all newly constructed Stage-4 `startpos` proof games are strictly FIDE draw-free** with `max_hm = 54`, `0` 5-fold repetitions, and `0` 4th captures).

Separating **Pure Depth-0** closures (ZERO 4th-capture pruning anywhere) from **Depth-1 audited closures** (Gate-4 forced-vs-posited accounting):

### Theorem 1 — Stage 4A (Pure Depth-0, Zero 4th-Capture Pruning)
- **`W(29, 11) = B(29, 11)`** (**`0 / 56`** empty-3 sets surviving; **ALL `29p / 0..11p` castling-allowed layers closed unconditionally at Depth 0!**)
- Every single post-$D$ `(5, 11)` exit (`6,622` raw / `4,545` unique), every single post-$D$ `(5, 13)` exit (`3,506` raw / `2,528` unique), `12,136 / 12,154` post-$D$ `(5, 12)` targets, 100% of pre-$D$ `P1 (N x P)` (`52,405,948` Depth-0 proved + `3,282` proved 0-predecessor retrograde-impossible), and 100% of pre-$D$ `P2 (R u S)`, `P3 (Stepped)`, and `P4-unres` (`2,406,308` Depth-0 proved) are closed with explicit **both-starter (`S_W` and `S_B`) `startpos` proof games** maintaining `piece_count >= 29` at every ply.
- The **only** two Depth-0 parity-locked `nb = 5` families across all of `W(30) = B(30)` are:
  1. **`P4-locked` (`H x H x H` pre-$D$, `55,220` states):** strictly `empty = {a, f, h}`, `lp = 13`, `g >= 3`.
  2. **`T31_OXP35-18` (`18` post-$D$ `a2xb3`/`f2xg3` targets):** strictly `nb = 5`, `lp = 12`, `turn = BLACK`.
- Because both families satisfy `lp >= 12`, `min_lp(29p) = 12` holds unconditionally at **Pure Depth 0**, proving **`W(29, 11) = B(29, 11)`** with zero 4th-capture pruning!

### Theorem 2 — Stage 4B Grand Slam (Depth 0 + Depth-1 `P4-locked` + Depth-1 `T31_OXP35-18`)
Expanding both Depth-0 parity-locked families by 1 ply closes every `req_cr`-preserving quiet exit at Depth 0 (`533,585 / 533,585` quiet `D`-exits for `P4-locked`; `473 / 473` quiet exits for `T31_OXP35-18`, all verified 4× with `>= 29` pieces at every ply) and exhaustively audits every `C4` (28-piece) capture (`89,035` in `P4-locked` with `0 PxP, 0 EP, 0 castles, min_nb = 4, min_lp = 10`; `63` in `T31_OXP35-18` with `0 PxP, 0 EP, 0 castles, min_nb = 4, min_lp = 9`). Propagating both surviving `nb >= 6` 29-piece exits and all `89,098` audited `C4` 28-piece exits under exact $J$-closed reachability proves **FIVE NEW FULL CASTLING-ALLOWED LAYERS CLOSED (`0` surviving layouts)**:

1. **`W(29, 11) = B(29, 11)`** — `0 / 56` empty-3 sets (**ALL `29p / 0..11p` CLOSED!**)
2. **`W(28, 6) = B(28, 6)`** — `0 / 56` intact-3 sets
3. **`W(28, 7) = B(28, 7)`** — `0` surviving states (**ALL `28p / 0..7p` CLOSED!**)
4. **`W(27, 2) = B(27, 2)`** — `0 / 8` intact-1 files
5. **`W(27, 3) = B(27, 3)`** — `0` surviving states (**ALL `27p / 0..3p` CLOSED!**)

---

## 2. Stage-3 → Stage-4A → Stage-4B Scoreboard

| Castling-Allowed Layer | Stage 3 Baseline (`t38_stage3`) | Stage 4A (Pure Depth 0, 0 `C4` Pruning) | Stage 4B Grand Slam (Depth 0 + Depth-1 `P4L` & `OXP35-18`) |
|---|---|---|---|
| **`29p / 0..10p`** | **CLOSED** (`0/56`) | **CLOSED** (`0/56`) | **CLOSED** (`0/56`) |
| **`29p / 11p`** | OPEN (`20/56` e3, `48,600,000`) | **CLOSED (`0/56`)** | **CLOSED (`0/56`)** |
| **`29p / 12p`** | `10/28` e2 (`113.9M`) + `150` `nb=5` sigs | `10/28` e2 (`113.9M`) + `4` `nb=5` sigs | **`10/28` e2 (`18/28` CLOSED!) · `113,906,250` (`0` `nb=5` sigs)** |
| **`28p / 0..5p`** | **CLOSED** (`0`) | **CLOSED** (`0`) | **CLOSED** (`0`) |
| **`28p / 6p`** | OPEN (`15/56` intact-3, `50,625`) | `1/56` intact-3 (`3,375`) | **CLOSED (`0/56`)** |
| **`28p / 7p`** | OPEN (`137` surviving states) | `3` surviving states | **CLOSED (`0` states)** |
| **`28p / 8p`** | `51/70` intact-4 (`2,581,875`) | `46/70` intact-4 (`2,328,750`) | **`46/70` intact-4 (`24/70` CLOSED!) · `2,328,750` (`0` from `C4`)** |
| **`27p / 0..1p`** | **CLOSED** (`0/94`) | **CLOSED** (`0/94`) | **CLOSED** (`0/94`) |
| **`27p / 2p`** | OPEN (`7/8` files, `105`) | `2/8` files (`30`) | **CLOSED (`0/8`)** |
| **`27p / 3p`** | OPEN (`23` surviving states) | `4` surviving states | **CLOSED (`0` states)** |
| **`27p / 4p`** | `28/28` intact-2 (`6,300`) | `28/28` intact-2 (`6,300`) | `28/28` intact-2 (`6,300`; `ef` also hit by `OXP35 C4`) |
| **`26p / 0p`** | `252` `nb=5` + `166` `nb=6` sigs | `10` `nb=5` + `166` `nb=6` sigs | **`0` `nb=5` sigs** + `166` `nb=6` (`10/28` e2) + **`4` `28p-C4` sigs (`bcde, bcef`)** |

**Exact Newly Closed Partial Sub-Masks (Stage 4B):**
- **`29p / 12p` (`18 / 28` empty-2 sets CLOSED):** only `ab ac bc cd de df ef fg fh gh` (`10/28`) survive.
- **`28p / 8p` (`24 / 70` intact-4 sets CLOSED):** `abdf abfh acdf acdh acef aceg aceh acfg acfh adfg adfh bcdf bcef bceg bceh bcfg bcfh bdeg bdfg bdfh cdfg cdfh cefg cefh` are 100% closed (`0` surviving layouts), with **zero** `28p/8p` contribution from `P4-locked` or `OXP35-18` `C4` captures (`min_lp(C4) = 9 > 8`).

---

## 3. Complete `nb = 5` Exit Ledger & Exact Reconciliation vs Stage 3

Stage 3's `sigs_*.txt` (`20 + 1` audited groups across `W(30) = B(30)`) contained `nb = 5` exits in **exactly 8 groups**: 6 post-$D$ groups (`25,802` raw exits after Stage 3's `122` `(5, 10)` closures) and 2 pre-$D$ groups (`PRED_3C_UU` and `PRED_3E_UL`). All other 13 groups (`PRED_I_DS`, `PRED_QBC_AND_W5SIX`, `PRED_3B`, `NXR_612`, `T48_3B`, `T30_LOCKED_SKELETONS`, `T03/T04/T07`, `T30 Parts 1–3`, `T29`) already satisfied `min_nb >= 6`.

### 3.1 Post-$D$ `nb = 5` Inventory (100.000% Integer Match vs Stage 3)

| Source Group | Raw `(5,11)` | Raw `(5,12)` | Raw `(5,13)` | Raw Total | Stage-4 Extraction File |
|---|---:|---:|---:|---:|---|
| `C47_PRE42_FORCED7_AND_ROOK3` | `30` | `0` | `0` | `30` | `exits_py.txt` |
| `T31_OXP35_AND_B2PXN165` | `132` | `105` | `0` | `237` | `exits_py.txt` |
| `T32_LPXN1715_OXN720_2C` | `107` | `801` | `40` | `948` | `exits_py.txt` |
| `T48_B2_286` | `175` | `1,203` | `208` | `1,586` | `exits_t48_b2.txt` |
| `T48_3C_UU` | `5,542` | `10,795` | `1,581` | `17,918` | `exits_t48_3c.txt` |
| `T48_3E_UL` | `636` | `2,770` | `1,677` | `5,083` | `exits_t48_3e.txt` |
| **TOTAL RAW POST-$D$ `nb = 5`** | **`6,622`** | **`15,674`** | **`3,506`** | **`25,802`** | **0 discrepancy vs Stage 3 `sigs_*.txt`** |
| **DEDUPLICATED UNIQUE TARGETS** | **`4,545`** | **`12,154`** | **`2,528`** | **`19,227`** | `postd_targets_19227.txt` |
| **CLOSED AT PURE DEPTH 0** | **`4,545 / 4,545`** | **`12,136 / 12,154`** | **`2,528 / 2,528`** | **`19,209 / 19,227`** | `certs_postd_nb5.txt` (`76,836` 4× games) |
| **CLOSED AT DEPTH 1 (`T31_OXP35`)** | **`0`** | **`18 / 18`** | **`0`** | **`18 / 18`** | `certs_postd_oxp35_d1.txt` (`473` quiet = `1,892` 4× games) + `oxp35_d1_c4_sigs.txt` (`63` `C4`) |

### 3.2 Pre-$D$ `nb = 5` Exhaustive Closure (`PRED_3C_UU` [26 pair-tags, + `3c_LL` by $J$] & `PRED_3E_UL` [96 pair-tags])

Non-knight 3rd captures on `3c_UU` / `3e_UL` pre-$D$ frames: Queens, Bishops, and Kings are walled in behind home pawns (`d2, e2, b2, g2` / `d7, e7, b7, g7`), and any open-file Rook capture (`Ra1xa7/a6`, `Rh1xh7/h6`, `Ra8xa2/a3`, `Rh8xh2/h3`) captures exclusively on an already-unblocked `a` or `h` file, leaving `nb_after = nb_before >= 6` (`0` `nb = 5` exits). All remaining pre-$D$ `nb = 5` captures are `N x P` (15-pawn) and `P x N` (16-pawn), closed exhaustively:

| Pre-$D$ Class | Prover | Jobs | Proved States | Verified Dual-Starter Seeds | Retrograde-Impossible (`W=B=∅`) | Misses |
|---|---|---:|---:|---:|---:|---:|
| **`P1` (`N x P`, quiet 2-knight)** | `prove_pred_15p.cpp` | `760` | `49,694,104` | `73,882` (`147,764` games) | `3,162` (1-ply 0-origin) | **`0`** |
| **`P1` (`N x P`, in-check replies)** | `prove_pred_15p.cpp` | (same) | `2,711,844` | (via pre-check quiet parent) | `120` (2-ply `3c_UU` forced-quiet) | **`0`** |
| **`P2` (`R u S`, incl. M4/R3 5-cycles)** | `prove_pred_16p.cpp` | `1,360` | `2,122,787` | `16,487` (`32,974` games) | `0` | **`0`** |
| **`P3` (Stepped `P x N`, Lemma 3.1)** | `prove_pred_16p.cpp` | (same) | `201,443` | (included above) | `0` | **`0`** |
| **`P4-unres` (Unreserved `H x H x H`)** | `prove_pred_16p.cpp` | (same) | `82,078` | (included above) | `0` | **`0`** |
| **`P4-locked` (`H x H x H`, Depth-1)** | `prove_pred_16p.cpp` | (same) | `55,220` (`533,585` quiet `D`-exits) | `19,784` (`2,254` D-groups) | `0` | **`0`** |
| **`P4-locked` audited `C4` (28p)** | `prove_pred_16p.cpp` | — | `89,035` captures | `p4l_c4_sigs.txt` (`pxp=0, ep=0, lc=0, min_nb=4, min_lp=10`) | — | **`0`** |

---

## 4. Technical Architecture & Key Mathematical Ingredients

1. **Dual-Verified `180`-Hub Library (`build_hubs.py` -> `hubs_stage4.txt`):**
   Constructs and verifies **`180` dual-starter, dual-turn `startpos` hubs (`360` FIDE draw-free games)** in both `python-chess==2.0.0` and `clean_chess.hpp -UNDEBUG`:
   - `REM_P` (32): `Checkmate-32/remove(v)` single-pawn removals across all 16 home pawns for both turns (closing `P1: N x P`).
   - `REM_O` (16): single-officer removals (`Ra1, Bc1, Qd1, Bf1, Rh1, Ra8, Bc8, Qd8, Bf8, Rh8`, etc.) for post-$D$ `O x P` / `R x N` / `B x N` / `Q x N` exits.
   - `PXN` (48): ALL `10/14` Depth-0 home-diagonal captures (`R u S`), incorporating **`M4`/`R3`'s `KQkq`-safe 5-cycles** (`Bc1-b2-c3-d4-b2-c1`, `Bf1-g2-f3-e4-g2-f1`, `Qd1-c2-c3-c4-c2-d1`, plus their Black mirrors) that refuted `M6`'s conjectured dark-edge blocks (`b2xa3, c2xb3, g2xh3` and Black mirrors), confirming the true Dark Alphabet is strictly $\mathcal{D}_{\text{true}} = H$ alone.
   - `STEP` (24): Lemma-3.1 stepped pawn captures (`a3xb4, f3xe4, f3xg4, h3xg4`, etc.) for `P3` and `P4-locked` `D`-exits.
   - `PUSH1` / `PUSH2` (44): single and double pawn-push hubs for `P4-locked` Depth-1 `D`-exits.
   - `UNRES_H` (16): unreserved `H`-capture hubs (`Ra/Rh` 3-cycles and `Ke1/Ke8` 5-cycles) closing `P4-unres`.
2. **Universal Constructive Seeder (`hub_loader.hpp`):**
   Evacuates home knights before pawn/rook steps, supports reversible 1-step non-knight piece shuttles (`sh_u/sh_v`) when 0 free knights remain, ranks central `pre_ct <-> alt_ct` staging squares ahead of rank 1/8 to keep corner rook shuttles free, and handles 4-ply interleaved opposite-color finales (`finale_mode = 5, 6`).
3. **Elementary FIDE Retrograde Impossibility (`prove_pred_15p.cpp`):**
   - `3,162` quiet `P1` states have zero empty legal origin squares for `last_mover` (`is_retrograde_impossible` checks all legal reverse piece moves/captures/pawn pushes), so `W = B = ∅`.
   - `120` in-check `3c_UU` states (`v in {a2, h2}`, `k1 in {a1, h1}`, `k2 in {d3+, f3+}`) contain all 16 Black pieces on board (so `v_home` was never captured by Black off its file and both White knights were already captured by Black's two `3c_UU` pawn captures), forcing the checking move to be a quiet move from a 1-ply retrograde-impossible predecessor; hence `W = B = ∅` unconditionally.
4. **Exact Depth-1 Closures for the Only Two Parity-Locked Families:**
   - **`P4-locked` (`55,220` states):** Every quiet `D`-exit (`533,585` transitions across `2,254` `D`-groups, including `Nh8-f7`/`Nh1-f2` corner-unlock moves routing to `UNRES_H`) closes at Depth 0 (`MISS_P4L = 0`). All `89,035` `C4` captures (including forced knight-check replies) have `0 PxP, 0 EP, 0 castles, min_nb = 4, min_lp = 10` (`p4l_c4_sigs.txt`).
   - **`T31_OXP35-18` (`18` `lp = 12, turn = BLACK` targets):** Unreachable from `S_B` at Depth 0 because `Nf6+` attacks `d7` blocking `Ke8-d7`, locking `N@g8` behind `h7-h6`. In `solve_oxp35_d1.cpp`, all `473 / 473` `req_cr`-preserving quiet Black exits (`turn = WHITE`) close at Depth 0 from `PXN:d7c6` (`1,892` 4× verified games, using an optional `Bc8-d7` intermediate stop for parity alignment and a 7-ply `Rh1->g1, Ne4-f2` finale for `Nh1-f2`), while all `63 / 63` `C4` captures have `0 PxP, 0 EP, 0 castles, min_nb = 4, min_lp = 9` (`oxp35_d1_c4_sigs.txt`).

---

## 5. Gate 1–4 Clean-Room Verification & Reproduction

Run the entire standalone clean-room verification suite from scratch with a single command (zero `-O` in Python, strict `-UNDEBUG` in C++20, `OMP_NUM_THREADS=4`):

```bash
cd /Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4 && \
/Users/computer/checkmate-work/.venv/bin/python verify_stage4.py
```

**Verified Gate Results (`verify_stage4.log`, `49.93s`, EXIT 0):**
1. **Pristine Boundaries:** `/Users/computer/checkmate-research/check.py` exited `0`; Stage-3 `SHA256SUMS` matched **18 / 18** files byte-for-byte.
2. **Assertion Hygiene:** All **9 / 9** Stage-4 C++20 files (`hub_loader.hpp`, `dump_t48_{b2,3c,3e}.cpp`, `prove_pred_{15p,16p}.cpp`, `solve_postd_nb5.cpp`, `solve_oxp35_d1.cpp`, `verify_certs_postd.cpp`) strictly rejected `-DNDEBUG` (`#ifdef NDEBUG #error`) and compiled cleanly with `-UNDEBUG`.
3. **Dual Clean-Room Post-$D$ Replay:**
   - **C++20 `clean_chess.hpp` (`verify_certs_postd`, `0.92s`):** `25,802` raw exits -> `19,227 / 19,227` unique targets; `76,836` Depth-0 4× games (`>= 29p` every ply) + `1,892` Depth-1 4× games (`>= 29p` every ply) + `63 / 63` `C4` exact line-for-line match.
   - **Independent `python-chess==2.0.0` (`4` workers, `2.69s`):** **`39,364` full `chess.Board()` replays** (`38,418` Depth-0 + `946` Depth-1), `max_hm = 54`, `0` 4th captures, `0` FIDE 75-move or 5-fold draws, exact board/turn/castling/0-EP on every game.
4. **Pre-$D$ Clean-Room Provers:** `prove_pred_15p` (`11.36s`, `760/760`, `MISS = 0`) and `prove_pred_16p` (`9.45s`, `1,360/1,360`, `MISS_D0 = 0`, `MISS_P4L = 0`).
5. **Exact Cascade & Manifest:** `stage4_domino_cascade.py` asserted all Stage 4A and Stage 4B headlines (`stage4_domino_summary.json`); `shasum -a 256 -c SHA256SUMS` passed **26 / 26**.

---

## 6. SHA-256 Artifact Manifest (`SHA256SUMS`)

```text
ce03209083bfd335248953f1108bac9eeae5f357fe1e238300fabbbe3ffe8319  build_hubs.py
2fd3e25cf6260c24eff03c9ee674cb373eaa68084b44665eb9e09e89b14ad789  hubs_stage4.txt
d42fb894446b6d2dba99eed7692a2452c87be3bb782df284b83355368f92274e  hub_loader.hpp
48b4fd0513b6b091b6e569066a91a68780ed2c5899cd7413b16dc6830c112d65  gen_extractors.py
95d5bec35906a96504775be3e34e0fe7caaf0b80778ce7b94df9fb9c82dee9f2  dump_t48_b2.cpp
f41965be3eb39ea811684f1f25b739ab59d34e3d07bdbd0cfdca16c99112e2c8  dump_t48_3c.cpp
0f2f428a878dca14e50d825cbf13e242f3ae11635b8c5aa5a0a0d13cdaaf59ce  dump_t48_3e.cpp
e2258a67e49a52f344ce4c3ae85ed244cef923d3af15c74f7a847c6f8e28e5cf  extract_py_nb5.py
d4a223f3e8a6d05c6757cdc97cb3709c21686a755647fbb0d48e378a88416115  dump_postd_targets.py
3820a20f444dbd776eafe8d0c8e944e02e8f6d927d50b113487f136e72bdafa6  exits_py.txt
19c9a1514091f16ee464f880ecdd93898c36df1bc8c00940bc2cff6f4d89ea00  exits_t48_b2.txt
f114f21d344451eb0e9943ce15f7621c80cdc77db7736baf2dc5e6d871f89a47  exits_t48_3c.txt
a67e0a1b6ad1d5f925769d54d0ec79f424da02ae0bd923a1c5e7488db395fa29  exits_t48_3e.txt
3362f932681ad546e9cf14fd5996adda2144f88ab4bab039521bda4ad3ebce6c  postd_targets_19227.txt
4f3fba43dbf0a90271274684a1091f0652a68e9bbe424ae3c0249bd0a0496410  prove_pred_15p.cpp
24d31c9b54c817c4aa66e78bcc34487712bd63cd17ad661851cc3ce15a644cc9  prove_pred_16p.cpp
fed1bc2e01ae6b1f59d017141e1ab42cd877bbf8905621019a287a8b1bdbd192  p4l_c4_sigs.txt
429497af30e9109e5aac691cb2c2833281a5724d7bb1feb30f6588895e201782  solve_postd_nb5.cpp
2f863d6839afd8b6e5089d58740b03d735a1dc82fa076f6c54b6015a13557e34  certs_postd_nb5.txt
3169037491563700d60305c686594d24504125daad36a0b6379aef61d7dbcf91  solve_oxp35_d1.cpp
c5daf3435667d0e314a1c740fc5536924ec847106444ec90b7af29bb7a4b74e1  certs_postd_oxp35_d1.txt
1a0136dcc9e7c7e1f1c5452d197341f0a53203d0df19fd9593a2a71f1bb1bfe4  oxp35_d1_c4_sigs.txt
ccf24012e20fa6463d44055100f5105eb6c61e7bd6fbb7381603e9a67ced3299  verify_certs_postd.cpp
aa1f8ad9eb592c08d21d2b98592322fee81d2ac3bab4da3ddd7bff5349c05ae6  stage4_domino_cascade.py
7211608272f8c6c4903eeddd317c346d4b6d8bf99cd92052bca86844fde027d6  stage4_domino_summary.json
414eb1f033a59b2cbab04507c6f43e394bba33bdc526994a3c40272894e872b8  verify_stage4.py
```
