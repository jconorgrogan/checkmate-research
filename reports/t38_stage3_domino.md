# Track `t38` Stage 3 (`SA-38`): Grand Domino Cascade from Full 30-Piece Closure ($W(30)=B(30)$) — Proving $W(29,0..10)=B(29,0..10)$, $W(28,0..5)=B(28,0..5)$, and $W(27,0..1)=B(27,0..1)$ (Castling Allowed, Move Graph)

**Track:** `/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/` *(all signed-off Stage-2 files in `t38_domino_29_27/` and `reports/t38_domino_29_27.md` remain 100% untouched, SHA-256 verified)*  
**Date:** 2026-12-25  
**Master Clean-Room Verifier:** [verify_stage3.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/verify_stage3.py) ([verify_stage3.log](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/verify_stage3.log)) — `Python 3.12` (`chess==2.0.0`, `assert __debug__`, no `-O`), Apple Clang C++20 (`clean_chess.hpp`, `-UNDEBUG`, `OMP_NUM_THREADS=4`, all `9/9` C++ sources reject `-DNDEBUG`), exits `0` in `49.57s`.  
**Archive Integrity:** Read-only archive `/Users/computer/checkmate-research/` untouched (`/Users/computer/checkmate-research/check.py` exits `0`).

---

## 1. Executive Summary & Headline Theorems

Building strictly on the **100% cold-audited 30-piece move-graph closure** ($W(30,p) = B(30,p)$ for all $p = 0..16$, signed off across `SA-3/21`, `SA-7/24`, `SA-29/43`, `SA-30/58`, `SA-31/45`, `SA-32/41`, `SA-48/63`, and `SA-64/65`, plus `SA-19/22`'s universal no-castling theorem $W_0(n,p) = B_0(n,p)$ for all $2 \le n \le 32$), we execute an **exhaustive Gate-1 Capture-3 exit audit** across **every single pre-$D$ waiting family and every Depth-$\ge 1$ / forced-3rd-capture / check-capture / EP / lose-tag exit** of the entire $W(30)=B(30)$ proof (**`1,153,083`** audited 30-piece $\to$ 29-piece Capture-3 exits across `21` exhaustive groups), then close the **sole `122`** `(nb=5, lp=10)` 29-piece exits at **Depth 0** via explicit dual-starter FIDE-draw-free startpos proof games.

### Headline Results (Legal Move Graph, Castling Allowed)

1. **Global Gate-1 Capture-3 Invariant (`0` Exits with `nb <= 4`):**  
   Across all **`1,153,083`** audited 30p $\to$ 29p Capture-3 exits of the complete $W(30)=B(30)$ proof (including every pre-$D$ waiting family `I-DS`, `Q/B+C`, `w5six`, `3b`, `3c_UU`, `3e_UL`, every `t48` / `t30` / `t29` / `t31` / `t32` / `t03` / `t04` / `t07` / `Checkmate-47` Depth-$\ge 1$ capture & forced-check exit, and all `288` `I-preD f3/f6` forced-3rd-capture replies):
   - **`0`** exits have `lose_castles != 0` on pruned `lose_tag` branches;
   - **`0`** exits have `nb_after <= 4` (`min_nb_after == 5` globally!);
   - Exactly **`122`** exits (all from `T31` [`61`] and `Checkmate-47/pre42` [`61`]) reach `(nb_after = 5, lp_after = 10)` (5 intact pairs = 10 locked pawns); every other exit across the entire 30-piece proof satisfies **`nb_after >= 5` AND `lp_after >= 11`**.

2. **Theorem 1 — Immediate Pure `W(30)=B(30)` Domino Closure (Zero Extra 29p Solving):**  
   Because `min_nb_after >= 5` globally across all `1,153,083` Capture-3 exits, and any single legal capture (normal, EP, or promotion-capture) reduces the number of blocked files `nb` by **at most `2`**:
   - At **29 pieces** (`0` further captures): `nb >= 5` $\implies$ `lp >= 10` $\implies$ **$W(29, 8) = B(29, 8)$** (re-confirmed) and **$W(29, 9) = B(29, 9)$ (NEW!)**.
   - At **28 pieces** (`1` further capture `C4`): `nb' >= 5 - 2 = 3` $\implies$ `lp' >= 6` $\implies$ **$W(28, 4) = B(28, 4)$ (`2/28 -> 0/28`, NEW!)** and **$W(28, 5) = B(28, 5)$ (NEW!)**.
   - At **27 pieces** (`2` further captures `C4, C5`): `nb'' >= 5 - 4 = 1` $\implies$ `lp'' >= 2` $\implies$ **$W(27, 0..1) = B(27, 0..1)$ (`3/94 -> 0/94`, NEW!)**.

3. **Theorem 2 — Depth-0 Closure of All `122 / 122` `(nb=5, lp=10)` Exits $\Longrightarrow$ Full Closure of `W(29, 10) = B(29, 10)`:**  
   Every one of the **`122`** `(nb=5, lp=10)` 29-piece exits removes a single stationary/advanced White home pawn `v ∈ {c2, e2, f2, h2}` while leaving `Ke1, Ke8, Qd1, Qd8, Bc1, Bf1, Bf8` home. Pre-deleting `v` via the verified `Checkmate-32/remove` table (`KQkq`, both starters, both turns) closes **ALL `122 / 122`** targets at **Depth 0** ([certs_122_29p10p.txt](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/certs_122_29p10p.txt)), dual clean-room verified by **`488 / 488`** full `clean_chess.hpp` startpos replays (`122×2` direct + `122×2` explicit $J$-reflections) and **`244 / 244`** independent `python-chess` replays (`max_hm = 51 < 150`, `max_len = 66`, `0` FIDE draws, `0` EP).  
   Consequently, EVERY surviving 29-piece exit satisfies **`nb >= 5` AND `lp >= 11`**, proving:
   $$W(29, p) = B(29, p)\ \forall\, p \in \{0,\dots,10\}, \qquad W(28, p) = B(28, p)\ \forall\, p \in \{0,\dots,5\}, \qquad W(27, p) = B(27, p)\ \forall\, p \in \{0, 1\}.$$

4. **Theorem 3 — Exact $J$-Closed Stage-3 Castling-Allowed Ceilings at `29p/11p`, `28p/6p`, `27p/2p`, and `26p/0p`:**
   - **`29p / 11p`**: Drops from `310,837,500` (pure `W(30)=B(30)`) to **`48,600,000`** (**`-84.36%`** vs pure 30p; **`-91.43%`** vs naive `567,000,000` locked-triple space): only **`20 / 56`** empty-3 sets survive (**`36 / 56` empty-3 sets proved paired!**), `48` oriented `(empty-3, triple)` shapes.
   - **`28p / 6p`**: Drops from `189,000` (full `56 × 15^3`) $\to$ `74,250` (`22/56`, pure 30p) $\to$ **`50,625`** (**`-73.21%`**!): **`41 / 56` intact-3 sets are now proved paired**, leaving only **`15 / 56`** surviving intact-3 sets (`abc, abe, aef, aeg, aeh, afg, cde, cdh, cgh, def, deh, dgh, efg, egh, fgh`).
   - **`27p / 2p`**: Drops from `120` (`8 × 15`) to **`105`** (**`7 / 8`** intact-1 files `a, c, d, e, f, g, h` survive; **file `b` is now proved 100% paired at `27p / 2p`!**).
   - **`26p / 0p`**: Restricted strictly to **`252 / 356`** $J$-closed `nb=5` signatures (`32 / 56` empty-3 masks) + **`166 / 598`** $J$-closed `nb=6` signatures (`10 / 28` empty-2 masks: `ab, ad, af, ah, cd, cf, ch, ef, eh, gh`) capable of dropping `nb -> 0` in 3 captures (`C4, C5, C6`).

---

## 2. Complete Castling-Allowed Progression Scoreboard (Archive $\to$ Stage 2 $\to$ Stage 3)

| Layer (`n`, `p`) | Published Archive (`guide/02`) | `SA-19` (`t19`) | `SA-38` Stage 2 (`t38`) | **Stage 3A: Pure `W(30)=B(30)` Domino** | **Stage 3B: + `122/122` Depth-0 Closure** | Status |
|---|---|---|---|---|---|---|
| **`30p / 0..16p`** | `0..12p` (`355.0B` open) | `0..12p` | `0..13p` (`SA-7/1/2`) | **`0` (`W(30)=B(30)`)** | **`0` (`W(30)=B(30)`)** | **CLOSED** (`SA-3..65`) |
| **`29p / 0..7p`** | Closed | Closed | Closed | **`0`** | **`0`** | **CLOSED** |
| **`29p / 8p`** | `30/70` (`1,515,150`) | `20/70` (`1,008,075`) | **`0/70` (`0`)** | **`0/70` (`0`)** | **`0/70` (`0`)** | **CLOSED** |
| **`29p / 9p`** | Open | Open | Open | **`0` layouts** | **`0` layouts** | **NEW FULL CLOSURE** |
| **`29p / 10p`** | Open (`42,525,000` full) | Open | Open | `7/56` (`5,315,625`) | **`0/56` (`0` layouts)** | **NEW FULL CLOSURE** |
| **`29p / 11p`** | Open (`567.0M` triple-only) | Open | Open | `20/56` (`310,837,500`) | **`20/56` (`48,600,000`, `48` shapes)** | **36/56 sets paired (-91.4%)** |
| **`28p / 0..3p`** | Closed | Closed | Closed | **`0`** | **`0`** | **CLOSED** |
| **`28p / 4p`** | `23/28` (`5,175`) | `22/28` (`4,950`) | `2/28` (`450`) | **`0/28` (`0` layouts)** | **`0/28` (`0` layouts)** | **NEW FULL CLOSURE** |
| **`28p / 5p`** | Open | Open | Open | **`0` layouts** | **`0` layouts** | **NEW FULL CLOSURE** |
| **`28p / 6p`** | Open (`189,000` full) | Open | Open | `22/56` (`74,250`) | **`15/56` (`50,625`)** | **41/56 sets paired (-73.2%)** |
| **`27p / 0..1p`** | Restricted (`Four-Diags`) | `35/94` shapes | `3/94` shapes | **`0/94` (`0` layouts)** | **`0/94` (`0` layouts)** | **NEW FULL CLOSURE** |
| **`27p / 2p`** | Open (`120` full) | Open | Open | `7/8` (`105`, `b` paired) | **`7/8` (`105`, file `b` paired)** | **1/8 file paired** |
| **`26p / 0p`** | Open | Castling forced | Castling forced | `259 nb5 + 166 nb6` | **`252 nb5 + 166 nb6` (`10/28` e2)** | **18/28 e2 masks closed** |

---

## 3. Complete Gate-1 Capture-3 Exit Audit Ledger Across 100% of `W(30) = B(30)`

Every single branch of the cold-audited $W(30)=B(30)$ proof (`t64_30p_total_closure.md` §2, Rows `0..III-preD.7`) is accounted for below. Branches closed 100% at **Depth 0** (no Capture-3 pruning) emit `0` exits into 29 pieces:
- **Zero-exit Depth-0 branches:** Tag `00` (`SA-19` Thm 1: universally paired for all $2 \le n \le 32$), Straight `44` `solcap30`/`w5cap` (`sol30rook`'s `3` branches audited below), Capture-1 `V1 ∈ {P, R, Bc, unres Bf}` (`Checkmate-32`/`front.cpp`/`bishop.py`/`wave4/unlock`), `I-postD` `SA-7` (`291,334`), `I-preD` stationary `O×P`/`a3,h3,a6,h6`/`NxR`/`Bc/Bf`, `I/III-unlock` (`SA-64` `572,900`), `II`/`III-postD` `SA-7` (`7,376`+`92,909`), `Mirror-Proof` (`47` rows, `0` Capture-3 pruning), `III-preD` `2a_retake`/`2b`/`2c_adv`/`3a` boomerang/`44 Upper PxN`/`3b_unres`.

Every branch that **does** prune Capture-3 / forced-3rd-capture / pre-$D$ 3rd-capture exits was audited directly in `clean_chess.hpp` (`-UNDEBUG`) or `python-chess` (`assert __debug__`):

| # | Audit Group / `W(30)=B(30)` Source | Tool (in `stage3/`) | Audited 30p $\to$ 29p Exits | `P×P` | `EP` | `lose_castles` | `min_nb` | `min_lp` | `nb <= 4` | `(5, 10)` |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | **Pre-$D$ `I-DS`** (`Q+Q, Q+B, B+B`, 64 masks) | `audit_t64_pred` (`clean_chess`) | `2,624` | `0` | `0` | `0` | **`7`** | **`14`** | `0` | `0` |
| 2 | **Pre-$D$ `Q/B+C` + `w5six`** (`a2xb3`, 352 frames, covers all `60,885` `t64` kn-chk forced3) | `audit_t64_pred` (`clean_chess`) | `14,528` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 3 | **Pre-$D$ `3b`** (256 frames, covers all `t64` `3b` kn-chk forced3) | `audit_t64_pred` (`clean_chess`) | `5,376` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 4 | **Pre-$D$ `3c_UU`** (128 frames, covers all `t64` `3c` kn-chk forced3) | `audit_t64_pred` (`clean_chess`) | `2,688` | `0` | `0` | `0` | **`5`** | **`11`** | `0` | `0` |
| 5 | **Pre-$D$ `3e_UL`** (256 frames, covers all `t64` `3e` kn-chk forced3) | `audit_t64_pred` (`clean_chess`) | `10,752` | `0` | `0` | `0` | **`5`** | **`11`** | `0` | `0` |
| 6 | **`t48` `nxr_612`** (`16,534` leaf paths + `189` forced checks) | `audit_nxr_612` (`clean_chess`) | `2,561` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 7 | **`t48` `b2_286`** (D1+D2+D3 + `351` chk, `FINAL_FAILS=0`) | `audit_t48_b2_286` (`clean_chess`) | `3,802` | `0` | `0` | `0` | **`5`** | **`11`** | `0` | `0` |
| 8 | **`t48` `3c_dbl_home_UU`** (Ph 0+1+2, `9,299` D0 + `3,761` chk, `TOTAL_FAILS=0`) | `audit_t48_3c` (`clean_chess`) | `32,934` | `0` | `0` | `0` | **`5`** | **`11`** | `0` | `0` |
| 9 | **`t48` `3b`** (D1+D2 + `14,720` chk, `FINAL_FAILS=0`, `0` EP in `d1_bfs` live-asserted) | `audit_t48_3b` (`clean_chess`) | `109,450` | `30` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 10 | **`t48` `3e_dbl_home_UL`** (Ph 0+1+2, `4,644` chk, `TOTAL_FAILS=0`) | `audit_t48_3e` (`clean_chess`) | `31,376` | `32` | `0` | `0` | **`5`** | **`11`** | `0` | `0` |
| 11 | **`t30` `locked` D1 superset** (all `210,592` misses / `8,032` skeletons) | `audit_t30_locked_skeletons` | `327,840` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 12 | **`t31` `oxp35` D1/D2 + `b2_pxn165` D1** | `audit_py_tracks.py` | `864` | `0` | `0` | `0` | **`5`** | **`10`** | `0` | **`61`** |
| 13 | **`t32` `lpxn1715` + `oxn720` + `2c` `f3/f6`** | `audit_py_tracks.py` | `6,172` | `0` | `0` | `0` | **`5`** | **`11`** | `0` | `0` |
| 14 | **`Checkmate-47` `pre42` + `forced7` + `sol30rook3`** (`c47_stats6 == exlog2`) | `c47_bigger` + `audit_py_tracks.py` | `200` | `0` | `0` | `0` | **`5`** | **`10`** | `0` | **`61`** |
| 15 | **`t03` (`48`) + `t04` (`9,457`) + `t07` `ipred_on` (`2,740`)** | `audit_py_tracks.py` | `19,254` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 16 | **`t30` Part 1 `ipostd85`** (`85` trees + `334` `FC2`) | `audit_py_tracks.py` | `3,158` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 17 | **`t30` Part 2 `qxp3098`** (`3,098` D1 + `1,738` D2) | `audit_py_tracks.py` | `97,935` | `906` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 18 | **`t30` Part 3 `locked1066`** (D2 trees) | `audit_py_tracks.py` | `3,940` | `0` | `0` | `0` | **`6`** | **`12`** | `0` | `0` |
| 19 | **`t29` `close83`** (trapped-waiter `O×N`) | `audit_py_tracks.py` | `6,524` | `0` | `0` | `0` | **`7`** | **`14`** | `0` | `0` |
| 20 | **`t29` `DS` post-$D$** (`95,542` + `5,000` gap/fc) | `audit_py_tracks.py` | `470,817` | `0` | `0` | `0` | **`7`** | **`14`** | `0` | `0` |
| 21 | **`t07` `I-preD` `f3/f6` forced3** (all `64` step masks $\times$ `Q/B` tags) | `verify_certs_122` (`clean_chess`) | `288` | `0` | `0` | `0` | **`7`** | **`14`** | `0` | `0` |
| — | **GLOBAL TOTAL (`21 / 21` Groups)** | **`verify_stage3.py`** | **`1,153,083`** | **`968`** | **`0`** | **`0`** | **`5`** | **`10` $\to$ `11`** | **`0`** | **`122 -> 0`** |

*Note on `T48_3B` `ep_on_quiet = 70`:* Live assertion `assert(!nxt.has_legal_en_passant())` inside `audit_t48_3b.cpp` (`d1_bfs` branch) confirms `0` of those `70` legal-EP quiet leaves matched via `d1_bfs`; all `70` matched through exact `effective_ep_square()` comparisons.

---

## 4. Depth-0 Closure of ALL `122 / 122` `(nb = 5, lp = 10)` Exits (`W(29, 10) = B(29, 10)`)

The **`122`** distinct `(nb = 5, lp = 10)` 29-piece exits in [py_low_and_510_hits.txt](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/py_low_and_510_hits.txt) decompose into exactly `5` move classes, every one leaving `Ke1, Ke8, Qd1, Qd8, Bc1, Bf1, Bf8` on home squares and removing a single White home pawn `v ∈ {c2, e2, f2, h2}`:

| Source Group | Capture-3 Move | Count | Target In Check? | `Checkmate-32/remove(v)` Prefix | Depth-0 Closed | Dual Clean-Room Replays (`clean_chess` + `python-chess`) |
|---|---|---:|---|---|---:|---|
| `T31` `oxp35` D2 | `a1c2+` | `36` | Yes (`Nc2+`) | `remove(c2)` (`KQkq`, 2 starters $\times$ 2 turns) | **`36 / 36`** | `144` C++ (incl. $J$) + `72` Py |
| `T31` `b2_pxn165` D1 | `a1c2+` | `18` | Yes (`Nc2+`) | `remove(c2)` (`KQkq`, 2 starters $\times$ 2 turns) | **`18 / 18`** | `72` C++ (incl. $J$) + `36` Py |
| `T31` `b2_pxn165` D1 | `h1f2` | `7` | No | `remove(f2)` (`KQkq`, 2 starters $\times$ 2 turns) | **`7 / 7`** | `28` C++ (incl. $J$) + `14` Py |
| `C47` `pre42` | `g1e2` | `42` | No | `remove(e2)` (`KQkq`, 2 starters $\times$ 2 turns) | **`42 / 42`** | `168` C++ (incl. $J$) + `84` Py |
| `C47` `pre42` | `g1f3+` | `15` | Yes (`Nf3+`) | `remove(f2)` (`KQkq`, 2 starters $\times$ 2 turns) | **`15 / 15`** | `60` C++ (incl. $J$) + `30` Py |
| `C47` `pre42` | `g1h3` | `4` | No | `remove(h2)` (`KQkq`, 2 starters $\times$ 2 turns) | **`4 / 4`** | `16` C++ (incl. $J$) + `8` Py |
| **TOTAL** | — | **`122`** | `69` check / `53` quiet | `16` verified `remove` prefixes | **`122 / 122`** | **`488` C++ (`clean_chess.hpp`) + `244` Py (`max_hm=51`, `max_len=66`, `0` draws)** |

- **Construction ([solve_122_29p10p.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/solve_122_29p10p.py)):** Pre-removes `v ∈ {c2, e2, f2, h2}` with `KQkq` intact (`0` slider checks on `Ke1`/`Ke8`), plays the two remaining captures (`d7xc6+Bc8xh3`, `b7xc6+a2xb3`, `g7xf6+h2xg3`, `h7xg6+g2xh3`, or `a7xb6+b2xa3`) and routes knights/rooks quietly, ending on Black's quiet move `-> c2+/f3+/e2/f2/h3` (delivering check on the final ply when required). Choosing `init_turn ∈ {w, b}` from `remove(v)` guarantees exact parity for BOTH White-first and Black-first starters at **Depth 0** (`0` 4th-capture pruning).

---

## 5. Exact Surviving vs. Proved-Paired Sets at `29p/11p`, `28p/6p`, `27p/2p`, `26p/0p` (Stage 3B, $J$-Closed)

All lower-layer projections close the `885` surviving `nb <= 6` signatures under vertical-color involution $J$ (`swap(w_single_mask, b_single_mask)`, yielding `954` $J$-closed signatures) so no $J$-dual orientation can ever be missed:

- **`29p / 11p` (`20 / 56` empty-3 sets survive, `36 / 56` proved paired, `48` oriented `(empty-3, triple)` shapes, exact ceiling `48,600,000`):**  
  Surviving 20 empty-3 sets: `abe, abf, abg, abh, acd, ade, aef, afg, agh, bfg, cdf, cdh, def, deh, dfg, dfh, dgh, efh, egh, fgh`.
- **`28p / 6p` (`15 / 56` intact-3 sets survive, `41 / 56` proved paired, exact ceiling `50,625`):**  
  - Surviving 15 intact-3 sets: `abc, abe, aef, aeg, aeh, afg, cde, cdh, cgh, def, deh, dgh, efg, egh, fgh`.  
  - Proved-paired 41 intact-3 sets: `abd, abf, abg, abh, acd, ace, acf, acg, ach, ade, adf, adg, adh, afh, agh, bcd, bce, bcf, bcg, bch, bde, bdf, bdg, bdh, bef, beg, beh, bfg, bfh, bgh, cdf, cdg, cef, ceg, ceh, cfg, cfh, deg, dfg, dfh, efh`.
- **`27p / 2p` (`7 / 8` intact-1 files survive, exact ceiling `105`):**  
  - Surviving 7 files: `a, c, d, e, f, g, h`.  
  - **Proved-paired file (`1 / 8`):** **`b`** (`0` layouts).
- **`26p / 0p`:** `252 / 356` $J$-closed `nb=5` signatures (`32/56` empty-3 masks) + `166 / 598` $J$-closed `nb=6` signatures (`10/28` empty-2 masks: `ab, ad, af, ah, cd, cf, ch, ef, eh, gh`; the other `18/28` empty-2 masks cannot reach `26p/0p` from `nb=6`).

---

## 6. Exact Gate 1–4 Scope, Dependencies & 1-Command Reproduction

- **Gate 4 Scope (Move Graph vs. FIDE Automatic Draws):** All theorems hold in the **legal chess move graph** (castling, promotion, and en passant enforced; omitting automatic 75-move and fivefold-repetition draws — exact convention of `Checkmate-30.md`, `Checkmate-31-Equality.md`, `Checkmate-47.md`, `t19`, `t48`, and `t64`). All `122 × 4 = 488` newly constructed Stage-3 prefix games in `certs_122_29p10p.txt` additionally satisfy strict FIDE draw freedom (`max_hm = 51 < 150`, `max_rep < 5`, `0` draws).
- **Inherited Cold-Audited Dependencies:** Pristine published archive (`/Users/computer/checkmate-research/check.py` exit `0`), `SA-19/22` ($W_0(n,p)=B_0(n,p)$), and the complete cold-audited $W(30)=B(30)$ chain (`SA-3/21`, `SA-7/24`, `SA-29/43`, `SA-30/58`, `SA-31/45`, `SA-32/41`, `SA-48/63`, `SA-64/65`).
- **One-Command Clean-Room Reproduction (`49.57s`, `OMP_NUM_THREADS=4`, no `-O`):**
  ```bash
  cd /Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3
  shasum -a 256 -c SHA256SUMS
  OMP_NUM_THREADS=4 /Users/computer/checkmate-work/.venv/bin/python verify_stage3.py
  ```

### Canonical Stage-3 Artifact Manifest ([SHA256SUMS](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/SHA256SUMS))

| Artifact | Purpose | SHA-256 |
|---|---|---|
| [audit_stats.hpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp) | Clean-room `clean_chess.hpp` `PawnSig` + `ExitAudit` Gate-1 header | `ce50e15642a5e581410fa4086cf632b1ff2acf99f4c43da480e39825f39621f4` |
| [audit_t64_pred.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_t64_pred.cpp) | Exhaustive pre-$D$ 3rd-cap auditor (`I-DS`, `Q/B+C`, `w5six`, `3b`, `3c`, `3e`) | `6b32c756b07bdf6ff4be31ce9f392bfcd8a2d42b77dba000d8f7cca917797284` |
| [audit_nxr_612.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_nxr_612.cpp) | `clean_chess.hpp` auditor for `t48/nxr_612.cert` + `189` forced checks | `79e61a151ad321fd86554b677afef1075afb022e7567b072093dbdd1963db151` |
| [gen_t48_audits.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/gen_t48_audits.py) | Generator for read-only instrumented `t48` `clean_chess.hpp` auditors | `aaa27f7adc0eacbfedf2dd35ddd8cdccd993dd54d51f5e2b806f3a49a5e965c8` |
| [audit_t48_b2_286.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_t48_b2_286.cpp) | Instrumented `clean_chess.hpp` auditor for `t48` `b2_286` (`3,802` caps) | `35978abbfdec4dccfeb605e962529c00dd201b41724b9af623257817963896d8` |
| [audit_t48_3c.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_t48_3c.cpp) | Instrumented `clean_chess.hpp` auditor for `t48` `3c_UU` (`32,934` caps) | `17bb13cbbf5bbfe78ff1695067e047cf0e6340c2f5d7825a7744b121931c1821` |
| [audit_t48_3b.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_t48_3b.cpp) | Instrumented `clean_chess.hpp` auditor for `t48` `3b` (`109,450` caps, EP-asserted) | `ec06bdc63836056708d97fd60ada1f857f2254f2aadd6abf51e5f95f9937f075` |
| [audit_t48_3e.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_t48_3e.cpp) | Instrumented `clean_chess.hpp` auditor for `t48` `3e_UL` (`31,376` caps) | `a8acc63563d5be3b395dc3584181e91fc09ea517b7ab8ad24297c9e8eff28496` |
| [audit_t30_locked_skeletons.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_t30_locked_skeletons.cpp) | Exhaustive `8,032`-skeleton superset auditor for `t30` `210,592` locked D1 misses | `81cc2ef45aa33ac51a5083439b8d67b580b923e43b99ad370ca8348b78a3ad4f` |
| [c47_bigger.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/c47_bigger.cpp) | Local `-DNDEBUG`-guarded `Checkmate-47/bigger.cpp` (`exlog2` exact match) | `0341a3991026af1a01a6fe478c06631309ef32503410c539c57f5ed7975cfe9a` |
| [audit_py_tracks.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_py_tracks.py) | Complete Python Gate-1 Capture-3 auditor (`t31, t32, C47, t03/04/07, t30, t29`) | `c1f0a4b61d6cbeb00cbe03409101cbba0a91267dac7d971191ac770243165bbe` |
| [py_low_and_510_hits.txt](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/py_low_and_510_hits.txt) | Exact list of all `122` `(nb=5, lp=10)` 29-piece exits (`0` `nb<=4`) | `6f8b0906e3388e7ce828efe6d7ea30f9b541336b31fd1bd970a6a320670c2026` |
| [solve_122_29p10p.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/solve_122_29p10p.py) | Depth-0 `remove(v)` constructive solver for all `122` `(5,10)` exits | `d2266277488e0c544af6d24eb1620525aa951880353779d59b601dcc28723806` |
| [certs_122_29p10p.txt](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/certs_122_29p10p.txt) | Explicit BOTH-starter startpos proof games for all `122` `(5,10)` exits (`244` games) | `f59772dfb11a6e0063e766e72f33d34556c7160e0042e747e9e14b39a9dd3f7e` |
| [verify_certs_122.cpp](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/verify_certs_122.cpp) | `clean_chess.hpp` replayer (`488` full games incl. $J$-duals + `288` `f3/f6` forced3) | `d55e68efb9d82d3f3c2c1bcdfe62b179628fad9ab9f061775d22575aa82794c8` |
| [stage3_domino_cascade.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/stage3_domino_cascade.py) | Exact $J$-closed domino cascade engine (Regimes A & B, `29p..26p`) | `5bbcb5b65e5239b9ae6f79221b0e005c6be9162dc620948459c1aa0aea1186b6` |
| [verify_stage3.py](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/verify_stage3.py) | Standalone end-to-end clean-room master verifier (`exit 0`) | `f5706ad98e3d016f7913d31c4c28185ed95dee0322b5d964eeb6902f105714d9` |
| [verify_stage3.log](file:///Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/verify_stage3.log) | Exact verbatim master verification log (`49.57s`, `EXIT 0`) | `1d29a390e8b35822d23a5e31b34cf070f1a1ae707e2e2440bc21f87390b7ef26` |
