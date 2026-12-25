# SA-18 Report: Lifting the 30-Piece Pairing Theorems to Full Ordinary FIDE Chess

**Agent:** `SA-18` (`30-Piece FIDE Automatic-Draws Lifter`)  
**Writable Workspace:** `/Users/computer/checkmate-work/tracks/t18_fide_30p/`  
**Independent Replay Verifier:** `/Users/computer/checkmate-work/tracks/t18_fide_30p/verify_fide_30p.py` (CPython 3.12.7, `chess==2.0.0`, `assert __debug__`, TRUE-`KQkq` replay, exit code `0`)  
**Environment:** `/Users/computer/checkmate-work/.venv/bin/python` (never `-O`), Apple clang++ 16.0.0 (`-O3 -std=c++20 -I/Users/computer/checkmate-work/include`).  
**Epistemic Tags:** `T` = exhaustively machine-verified theorem within exact stated scope; `C` = stratified/sampled computation; `O` = open gap (genuine clock-excess or unproved open-file extension where unconditional $L \le 150$ remains open).  
**Revision Note (Post-SA-27 Gate-3 Audit):** Patched all 5 blockers identified in `/Users/computer/checkmate-work/reports/t27_qc_t18.md` (`Rook falls after C` corrected to `<= 3` $F3$-style; `erasure/second.cpp` 1-free-rook extension downgraded to `O` while retaining `T` fixed-wing `MAX_CLOCK <= 36`; `audit_wave4_valid` run & logged on tags `11` & `21` + non-`f.cpp` Phase-1 `init` clock `<= 45` accounted for; Theorem 2 & Theorem 4 hypotheses/proofs tightened; `verify_fide_30p.py` hardened to TRUE-`KQkq` with post-move non-termination, `promotion is None`, `solreverse` 126 quiet, `sol30rook/retro`, strict `DROP2`, and `third_sealed_q.txt`; mandatory suffix loop-erasure & L25 `+1,588` arithmetic fixed).

---

## 1. Executive Summary & Headline Scoreboard

We audited and lifted **every** 30-piece pairing theorem and finite certificate family across:
- **Target A:** $W_0(30) = B_0(30)$ (`Checkmate-30-Proof`: `bothrooks`, `queenknight`, `cornerknights`, `erasure/{retake,second,qxp,wide,locked,finish,last}`, `rook-after-C`, `qq/{full,repair,loop}`) and the no-castling cutoffs at 29p..26p (`Checkmate-Layers/double.py`, `Checkmate-30-Proof/third.py`).
- **Target B:** `Checkmate-47` (`verify6.py`, `bigger.cpp`, `new.cert`, `alt65`, `removed`, `two.py`) and `Four-Diagonals` (`sol44`, `solcap30`, `sol30rook`, `solreverse`, `model4/newseeds.py`, `wave4/unlock`, `wave4/late/{f,valid,runner,last,alt,closing}`), plus the 31p helper table `w5c3/joins.cert`.

### 1.1 Headline Results

| Component / Theorem | Scope / Size | Prior FIDE Status | New Verified FIDE Status | Exact Clock / Quiet-Run Guarantee | Status |
|---|---:|---|---|---|---|
| **Target A — Pre-$D$ Quiet-Closed $W_0(30)=B_0(30)$** (`bothrooks`, `queenknight`, `cornerknights`, `erasure/retake`) | **189.1M+** targets (+ 1-free-rook extensions) | Unbounded (`while`/BFS depth unchecked) | **100% Unconditionally FIDE-Closed ($L \le 150$)** via tightened Quiet-Closed Half-Clock Lemma (Thm 2) + 1-free-rook & 2-ply check-escape closures! | `bothrooks <= 38`, `queenknight <= 36` (all $\le 73$); `FREEROOK_CK <= 11`, `FREEROOK_RETAKE <= 37` (all $\le 75$, zero 32p/31p dep.) | `T` |
| **Target A — Other Pre-$D$ Branches** (`Rook falls after C`, `erasure/second.cpp`) | 4 bullets + **59.11M** home-rook targets | Unbounded | **Sharp $F3$-Style FIDE Bounds** (1-free-rook closure of `second` & quiet-closed BFS of `Rook after C` remain open for unconditional $L \le 150$) | `Rook after C <= 3` ($L \le 146/147$, Bullet 3 ends at `clk=3`, upstream `front <= 147` discharged by `SA-6`); `second.cpp` home-rook `<= 36`, `escaped=0` ($L \le 113/114$ inside home-rook graph) | `T` (bounded) / `O` (unconditional $L \le 150$) |
| **Target A — 28p & 27p Cutoffs** (`Checkmate-Layers/double.py`, `third.py` captures & displaced advances) | **7,600** transitions (`6,000 + 600 + 1,000`) | Unaudited | **100% Unconditionally FIDE-Closed ($L \le 150$)** via Exact Quiet Eccentricity (Thm 3)! | `double.py`: `4,900` `c=0`, `700` ply-1 reset, `400` `ecc <= 26` (`1+26=27<<149`); `third.py` cap `ecc<=13`, disp `ecc<=28` | `T` |
| **Target A — Post-$D$ / Open-Slider $W_0(30)=B_0(30)$** (`qxp`, `wide`, `locked+finish+last`, `qq+repair+loop`, `third.py` ord-adv unlocked BQ) | **10.71B** targets + **3,700** `third.py` | Unbounded | **Sharp $F3$-Style FIDE Theorems** (`clock == 0` parity-obstructed + unlocked sliders) | `qxp/wide <= 15` ($L \le 134/135$), `locked <= 5` (`last <= 6`, $L \le 143/144$), `qq+repair+loop <= 21` ($L \le 128/129$), `third.py` ord `c=1` ($L \le 148/149$) | `T` (`qq` `C`) / `O` for $L \to 150$ |
| **Target B — `Checkmate-47/verify6.py` (30p $\le 12$-pawn reduction)** | **7,556** branches | Unaudited (`stationary` uncertified, `extra42` 18 + `bc` 36 excess) | **7,520 / 7,556 (`99.52%`) Zero-Overhead Unconditional FIDE ($L \le 150$)**; **36 / 7,556 (`bc36`) optimal `c=1`**! | **+3,577 new zero-overhead `c=0` certs** (`stationary` **4,230/4,230** incl. **7,042** explicit TRUE-`KQkq` games + `38` alt-origin; `extra42` **42/42**); `bc36` **72** standalone games (`36 c=0` + `36 c=1`, `c=0` proved impossible for Starter B, $L \le 148/149$) | `T` (`7,520`), `T` sharp min `c=1` (`bc36`) |
| **Target B — `Four-Diagonals` Finite Certificate Tables** (`sol44`, `solcap30`, `sol30rook`, `solreverse`, `model4/newseeds`, `last.py`, `alt.py`) | **117,566** branches | `1,631` clock-excess rows (`28+530+140+933`) | **117,566 / 117,566 (`100.00%`) Unconditionally FIDE-Closed ($L \le 150$)**! | **+1,588 repaired `c=0` certs** (`24+491+140+933`) + `39` forced 3rd cap + `4` forced reset in $\le 2$ plies (`1,588+39+4 = 1,631`); ALL upstream 32p/31p clock premises ($\le 145$) discharged by `SA-6` (`<= 45`)! | `T` |
| **Target B — `Four-Diagonals` Open-Slider Bulk Graphs** (`wave4/unlock`, `wave4/late/{f,valid,runner,closing}`) | **1.388B+** targets + **363k** replies | Unbounded | **Sharp $F3$-Style FIDE Theorems** (`valid.cpp` tags `01,02,11,21` **93.6–94.5%** `c=0`!) | `unlock`: `91.4%` zero-overhead, `max=4` ($L \le 145/146$); `f.cpp <= 4`; `valid.cpp (01,02,11,21)` propagation `<= 11` (`f`-seeds `<= 15`, `runner <= 20` [$L \le 129/130$]; general Phase-1 `init <= 45` from `SA-6` gives `valid <= 56`, `runner <= 61` [$L \le 88/89$]); `closing <= 4` ($L \le 145/146$) | `T` (`01,02,11,21`, `f`, `unlock`, `closing`) / `O` for $L \to 150$ |

> **Cross-Swarm Interface (`SA-6` Discharge):** Every conditional 32p/31p clock premise required by our 30p zero-overhead lemmas (32p boundary clock $\le 145$; 31p `front.cpp` / `step.cpp` / `qlate.cpp` / non-1075 seed clock $\le 146$; `valid.cpp` tags `11` & `21` for `extra42_repaired` + `stationary_alt38` needing `<= 148`, verified `<= 45 + 11 = 56 << 148`) is **discharged with $>90$ plies of margin** by `SA-6`'s verified global bounds (`W(32) <= 42`, `W(31) <= 45`, tag-`00` `step <= 50`; see `/Users/computer/checkmate-work/reports/t06_fide_lift.md`).

---

## 2. Rigorous FIDE-Lifting Toolkit (Three Theorems)

Under Full Ordinary FIDE Chess (FIDE Laws Articles 5.2.2, 9.6.1, 9.6.2, matching `python-chess 2.0.0` `claim_draw=False`), a spliced game $W = P_{\text{new}} \cdot S$ must satisfy: (i) every move is legal with no premature mate/stalemate/dead position, (ii) castling rights at the join contain all rights exercised in $S$ and effective en passant matches, (iii) every full state $k = (\text{pieces}, \text{turn}, \text{rights}, \text{ep}_{\text{eff}})$ repeats $\le 4$ times, and (iv) every non-terminal halfmove clock is $\le 149$ (and $\le 150$ at checkmate, which takes precedence over the 75-move auto-draw).

### Theorem 1 — Zero-Overhead Splicing & Mandatory Loop Erasure (`T`)
If $P_{\text{new}}$ is FIDE-legal from TRUE `KQkq` (internal clock $\le 149$, rep $\le 4$, non-terminal join state), matches pieces/turn/effective-EP and has live castling rights containing all rights exercised in $S$ (`rights(P_new) >= rights_used(S)`), and satisfies $\text{clock}(P_{\text{new}}) \le \text{clock}(P_{\text{orig}})$ (in particular $\text{clock}(P_{\text{new}}) = 0$ immediately after a capture or pawn move), then **iterative full-state loop erasure** applied to $P_{\text{new}} \cdot S$ (specifically $G_{\text{alt}} + \text{loop\_erase}(S)$ in the live state space $K_{\text{alt}}$, as formally machine-checked in Lean 4 `Splicing.lean`!) yields a **simple** ($\text{max\_rep} = 1 \le 4$) Full Ordinary FIDE-legal game to the exact same checkmate placement for **all** $L \le 150$, with zero clock overhead. *(Irreversible moves forbid cross-reset loops, so excising any repeated full state strictly reduces clocks inside one quiet epoch and preserves checkmate.)*

> **Mandatory Suffix Loop-Erasure Remark (Why Verbatim $P_{\text{new}} \cdot S$ Is Insufficient):**
> Verbatim concatenation $P_{\text{new}} \cdot S$ **without** full-state loop erasure can trigger 5-fold repetition in TWO concrete ways verified during our Gate-3 audit (`SA-27`):
> 1. **Non-zero prefix clock ($c_{\text{new}} > 0$):** On `bc36_fide.cert` line 2 (`i=230, tag=02, starter=0, clk=1`), appending the 15-ply suffix `a7a8 d1c2 a8a7` $+ 3 \times (\text{c2d1 a7a8 d1c2 a8a7})$ avoids 5-fold on Starter A (`clk=0`) but triggers **`is_fivefold_repetition() == True` at suffix ply 15** on verbatim $P_{\text{new}} \cdot S$.
> 2. **Unreserved castling-right drop (`drop_but_home`):** Across the `12,812` TRUE-`KQkq` games replayed in `clean_chess.hpp`, `1,010` games drop an unreserved rook castling right while returning that rook to its home square (`stationary_clock0: 16`, `sol44_repaired: 4`, `solcap30_repaired: 88`, `sol30rook_repaired: 280`, `solreverse_repaired: 471`, `sol44 orig: 145`, `new.cert: 6`). Even when `clock == 0`, verbatim $P_{\text{new}} \cdot S$ can collapse two distinct castling-right states of $S$ into one repeated full state in $K_{\text{alt}}$.
> Applying Theorem 1's full-state loop erasure ($G_{\text{alt}} + \text{loop\_erase}(S)$ in $K_{\text{alt}}$, matching Lean 4 `Splicing.lean`) rigorously eliminates **both** mechanisms ($\text{max\_rep} = 1 \le 4$) while weakly decreasing every halfmove clock.

### Theorem 2 — Quiet-Closed Half-Clock Lemma (`T`, Tightened)
Let $\mathcal{C}$ be a set of nonchecking move-graph states satisfying:
1. **Zero castling rights (or right-loss closure):** `castling_rights == 0` throughout $\mathcal{C}$ (as holds for all of $W_0(30) = B_0(30)$), or equivalently $\mathcal{C}$ is also closed under all quiet moves that forfeit castling rights (since forfeiting castling rights does not reset `halfmove_clock`).
2. **Complete quiet closure:** $\mathcal{C}$ is 100% closed under **all** FIDE-legal 1-ply nonchecking quiet moves AND **all** 2-ply quiet check-escape bridges (an opponent quiet check followed by a quiet escape without capture or pawn move).
3. **No counter-check escapes:** No quiet check-escape originating from a quiet check reached in 1 ply from $\mathcal{C}$ can simultaneously deliver check to the opponent's king (verified directly in our Target A applications: `Ke8` has `0` quiet escapes and `Ke1 <-> Kd1` cannot deliver check to `Ke8`).
4. **Uniform prefix clock bound:** Every state $s \in \mathcal{C}$ has a FIDE-legal opposite-starter prefix $P_{\text{new}}(s)$ with $\text{clock}(P_{\text{new}}(s)) \le K$.

Then if $K \le 73$ (or $K \le 75$ when no 2-ply quiet check escape exists at all, e.g., both kings boxed in behind intact rank-2/rank-7 pawns), **every** Full Ordinary FIDE game $G$ whose current quiet epoch stays inside $\mathcal{C}$ until the next irreversible move or checkmate lifts **unconditionally ($L \le 150$)** to Full Ordinary FIDE Chess!

**Proof.** Let $s_0 \in \mathcal{C}$ be the first state in the quiet epoch inside $\mathcal{C}$ (clock $c_0 \ge 0$), and let $s_0, s_1, \dots, s_m$ be the quiet segment in $G$ up to the first irreversible move (pawn push or capture, $m \le 149 - c_0$) or checkmate ($m \le 150 - c_0$). By hypotheses (1)–(3), every nonchecking state $s_k$ ($0 \le k \le m$) lies in $\mathcal{C}$, and no two consecutive states $(s_{k-1}, s_k)$ can both be in check.
1. If $m \le 149 - K$ (or $m \le 150 - K$ if $s_m$ is checkmate): splice $P_{\text{new}}(s_0)$ at $s_0$ and apply Theorem 1 loop erasure. The join epoch has clock $\le K + m \le 149$ (or $\le 150$ at mate).
2. Otherwise $m \ge 150 - K$ (or $151 - K$ at mate). Consider index $j = 74$ (or $j = 75$ if $K \le 75$ and no quiet check escape exists):
   - If $s_j$ is nonchecking, $s_j \in \mathcal{C}$ and $\text{clock}_G(s_j) = c_0 + j \ge 74 \ge K \ge \text{clock}(P_{\text{new}}(s_j))$, so Theorem 1 applies directly at $s_j$.
   - If $s_j$ is a quiet check, since $j < m$, $s_j \to s_{j+1}$ is a quiet check escape; by hypothesis (3) (no quiet counter-check escapes), $s_{j-1}$ cannot also be checking, so $s_{j-1}$ is nonchecking in $\mathcal{C}$ with $\text{clock}_G(s_{j-1}) \ge j - 1 = 73 \ge K \ge \text{clock}(P_{\text{new}}(s_{j-1}))$, and Theorem 1 applies directly at $s_{j-1}$. $\square$

### Theorem 3 — Exact Quiet-Eccentricity / Forced-Reset Theorem (`T`)
At any join state $s$ with opposite-starter prefix clock $c_{\text{new}}$:
- **(3a) Forced Early Reset:** If every FIDE-legal rights-preserving continuation from $s$ executes an irreversible move (capture or pawn push) within $\le r$ plies and $c_{\text{new}} + r \le 150$ (in our applications $r \in \{1, 2\}$, $c_{\text{new}} \le 1$), then the splice lifts unconditionally ($L \le 150$).
- **(3b) Exact Quiet Eccentricity:** Let $\mathcal{Q}(s)$ be the exact connected component of $s$ under **all** FIDE-legal non-pawn, non-capture, non-castling moves, and let $\text{ecc}_{\text{quiet}}(s) = \max_{u \in \mathcal{Q}(s)} \text{dist}_{\mathcal{Q}}(s, u)$ be its exact finite BFS eccentricity. If $c_{\text{new}} + \text{ecc}_{\text{quiet}}(s) \le 149$, then replacing the first post-join quiet segment $[s, u]$ (where $u$ is the last state before the next irreversible move or checkmate) by a shortest quiet path from $s$ to $u$ in $\mathcal{Q}(s)$ plus Theorem 1 loop erasure lifts **unconditionally ($L \le 150$)**! *(Suggested by `SA-5`; strictly verified by exhaustive finite BFS over ALL active pieces — NEVER assumed without proof.)*

---

## 3. Target A — Complete FIDE Audit & Lift of $W_0(30) = B_0(30)$ and 29p..26p Cutoffs

### 3.1 Target A Seed Certificates (`T` — 100% TRUE-`KQkq` FIDE-Verified)
Verified directly in `verify_fide_30p.py` (`[A1]`):
- `bothrooks/seeds.txt`: **16/16 PASS** (`end_clk <= 11`, `max_clk = 12`, `max_rep = 1`, zero ep).
- `queenknight/seeds.txt`: **8/8 PASS** (`end_clk <= 9`, `max_clk = 18`, `max_rep = 1`, zero ep).
- `cornerknights/removal.txt`: **4/4 PASS** (`end_clk <= 11`, `max_clk = 11`, `max_rep = 1`, zero ep).
- `erasure/remove` (edge-pawn removal seeds for `erasure/seed.py`): **12/12 PASS** (`end_clk <= 11`, `max_clk = 11`, `max_rep = 1`; all 24 `seed.py` mirrored seeds also verified `end_clk <= 9`, `max_clk = 18`, `max_rep <= 2`).
- `Checkmate-Layers/Checkmate-31-Proof/remove` (32 rank-2 removal seeds): **32/32 PASS** (`max_clk = 9`, `max_rep = 1`).

### 3.2 Pre-$D$ Restricted-Geometry Branches (4 Unconditionally Closed `T` + 2 Bounded `T`/Open `O`)

Two critical **Gate-1 / Gate-3 hazards** were caught and explicitly addressed:
1. **2-Ply Quiet Check-Escape Bridge Hazard (`Qd1` missing):** When `Qd1` is absent (`bothrooks`, `queenknight`, `erasure/second`), an Upper knight can give quiet check to `Ke1/Kd1` and Lower's king can escape quietly (`e1<->d1`, which never delivers check to `Ke8`, satisfying Theorem 2 hypothesis 3!). In `bothrooks` (`victim=2,3`, i.e., `a1/h1` missing), `audit_closure_br.cpp` detected `670` such 2-ply escapes crossing into a 160-state pocket outside the 1-ply nonchecking BFS; adding 2-ply check-escape edges directly into `audit_bothrooks_closed.cpp` closed `bothrooks` with `escaped_outside = 0`. Both `queenknight` (`audit_closure_qk.cpp`: `16,413,750` 2-ply escapes tested) and `erasure/second` (`audit_second_closure.cpp`) verified `escaped_outside = 0`.
2. **Open-File Rook Hazard (edge pawn removed):** Whenever an edge pawn (`a7, h7, a2, h2`) is captured (`cornerknights d=0`, `erasure/retake`, `erasure/second`), that wing's rook escapes `{h, h^1, h^8}` onto ranks 3–6! We built and exhaustively verified the full **1-free-rook quiet-closed C++ BFS** for `cornerknights` (`FREEROOK_CK`) and `erasure/retake` (`FREEROOK_RETAKE`). For `erasure/second.cpp`, the 1-free-rook state space is $> 5 \times 10^9$ states; our earlier `m = 0` retraction script `verify_second_retraction.py` was refuted on `m > 0` boards by `SA-27` (pushed edge pawns block the naive L-corridor, and non-trap retractions reach `14 > 10` plies), so `erasure/second.cpp`'s 1-free-rook extension is honestly marked **Open (`O`)** while its fixed-wing home-rook graph remains proved `T` (`MAX_CLOCK = 36`).

| Branch (`Checkmate-30-Proof`) | Original Targets | Verified Domain & Proof Tool | Exact `MAX_CLOCK` | 2-Ply Escapes Outside | Upstream 32p/31p Dep. | FIDE Verdict |
|---|---:|---|---:|---:|---|---|
| **`bothrooks/`** (`Q`, then `NxR`) | 81,132,000 | Full 2-ply check-escape graph (`audit_bothrooks_closed.cpp`, all 4 victims: `355.8M` states each, `castling_rights == 0`) | **38** (`a8,h8: 38`; `a1: 36`; `h1: 37`; `mask>0 <= 8`) | **0** | **None** | **100% Unconditionally FIDE-Closed (`38 <= 73`, `T`)** |
| **`queenknight/`** (`Q`, then `off x N`) | 107,100,000 | Full 2-ply check-escape graph (`audit_queenknight.cpp` + `audit_closure_qk.cpp`, `l=0,1`, `castling_rights == 0`) | **36** (`l=0: 32`, `l=1: 36`, `valid_bad=0`) | **0** (`16.41M` tested) | **None** | **100% Unconditionally FIDE-Closed (`36 <= 73`, `T`)** |
| **`cornerknights/`** (`C`, then `off x N`, both `d=1` trapped & `d=0` `Rb8xa8`) | 464,000 | `pre.cpp` (`max=36<<149` resets at `a7xb6`/`h7xg6`) + **1-free-rook quiet-closed graph** (`audit_freerook_ck.cpp`: `Ra8/Rh8` on all 37 empty squares, `4.28M`/`8.58M` states) | **11** (`mixed=0: 11`, `mixed=1: 9`; kings boxed in) | **0** (kings sealed) | **None** | **100% Unconditionally FIDE-Closed (`11 <= 75`, `T`)** |
| **`erasure/retake.cpp`** (`C`, then `N x displaced pawn on Y`) | 420,750 | **1-free-rook quiet-closed graph** (`audit_freerook_retake.cpp`: `Ra8/Rh8` on all 38 empty squares, `164.39M` states/wing) | **37** (`wing=0: 36`, `wing=1: 37`; `mask>0 <= 8`; kings boxed in) | **0** (kings sealed) | **None** | **100% Unconditionally FIDE-Closed (`37 <= 75`, `T`)** |
| **Rook falls after `C`** (`Checkmate-30-Proof/README.md` L72–81, 4 bullets) | All 4 bullets | Bullet 1 ends at `U cap Y` (`clk=0`); Bullets 2 & 4 end at `clk <= 2`; **Bullet 3 ("When L took": `U cap Y`, `L rook out`, `U NZ-X`, `L rook back`) ends at `clk == 3`** (edge pawn displaced `X -> Y`; 31p `front.cpp` requires knight on captured rook square so moving off exits `front.cpp`) | **3** (`0` to `3`) | N/A (not quiet-closed via `front.cpp`) | 31p `front.cpp` tag `00` $\le 146$ (**discharged by `SA-6` `<= 26` / `<= 45`**) | **Sharp $F3$-Style (`L <= 146/147`, `T`); unconditional $L \le 150$ `O`** (needs quiet-closed BFS over trapped-corner + missing-rook) |
| **`erasure/second.cpp`** (`Q`, then `N x adv. edge pawn`) | 59,109,000 | Fixed-wing home-rook graph (`audit_second_closure.cpp`: `533.72M` states/wing, `MAX_CLOCK=36`, `escaped_outside=0`; `audit_second_unreached.cpp`: 100% of `192`/`400` unreached are `t=1` isolated traps `u=(a8,h8), v=(b6,g6)`) | **36** (home-rook graph); 1-free-rook **open** | **0** (home-rook) | **None** | **Home-rook `MAX_CLOCK <= 36` (`T`, $L \le 113/114$); 1-free-rook unconditional $L \le 150$ `O`** (needs exhaustive 1-free-rook C++ BFS or complete `m > 0` retraction proof) |

### 3.3 No-Castling Cutoffs (`Checkmate-Layers/double.py` & `Checkmate-30-Proof/third.py`)

Verified by `verify_fide_30p.py` (`[A2]`) and exact C++ BFS (`fast_quiet_ecc.cpp`):
1. **`Checkmate-Layers/double.py` (28p two-frozen-corner cutoff — ALL 6,000 / 6,000 `T` 100% FIDE-Closed):**
   - `4,900` transitions (`4,400` opposite + `400` same-capturer + `100` expanded): **`clock == 0`** (Theorem 1, zero EP).
   - `700` transitions (`same, push by opponent`, `clock == 1`): **0 legal quiet moves on ply 1** (`ply1_zero_quiet_reset`, Theorem 3a: forced reset at clock `1 << 150`).
   - `400` transitions (`expanded`, `clock == 1`, `200` exact symmetry classes): exhaustive C++ quiet-move BFS (`fast_quiet_ecc.cpp`) verified **`capped = 0`, `max_states = 19,404`, `MAX_QUIET_ECC = 26`** -> $1 + 26 = 27 \ll 149$ (Theorem 3b).
2. **`Checkmate-30-Proof/third.py` (28p/27p frozen-corner + `Qd1`-absent cutoffs — 12,600 transitions):**
   - **Captures (600 / 600 — `T` 100% FIDE-Closed):** `200` stationary 3rd loss (pre-removal) + `200` `N_takes_P` (`clock == 0`) + `200` `rook_takes_N` (`clock == 1`, `100` sym classes): C++ BFS verified **`capped = 0`, `max_states = 576`, `MAX_QUIET_ECC = 13`** -> $1 + 13 = 14 \ll 149$.
   - **Displaced advances (1,000 / 1,000 — `T` 100% FIDE-Closed):** `200` `clock == 0` + `800` `clock == 1` (`800` boards in `third_sealed_q.txt`, checked in `verify_fide_30p.py`): C++ BFS verified **`capped = 0`, `max_states = 40,356`, `MAX_QUIET_ECC = 28`** -> $1 + 28 = 29 \ll 149$.
   - **Ordinary advances (`Qd1` removed, 11,000):** `5,200` `clock == 0` (Thm 1) + `700` ply-1 zero-quiet forced reset (Thm 3a) + `1,000` (`800` unique) sealed-BQ boards with C++ BFS **`capped = 0`, `max_states = 30,240`, `MAX_QUIET_ECC = 37`** ($1 + 37 = 38 \ll 149$, Thm 3b) = **6,900 / 11,000 unconditionally FIDE-closed**; `400` sealed-BQ boards with free rook+knight (`>50k` states, still bounded) + **`3,700` unlocked-BQ boards** at `c_new = 1` vs `c_orig = 0` (sharp $F3$-style FIDE theorem: holds whenever next reset occurs in $\le 148$ quiet plies, or mate in $\le 149$).

### 3.4 Post-$D$ / Open-Slider Branches of $W_0(30) = B_0(30)$ — Exact $F3$-Style FIDE Bounds & Irreducible Obstructions

| Branch | Targets | `clock == 0` Fraction | Exact `MAX_CLOCK` | Sharp FIDE Post-Join Allowance | Structural Reason for Gap (`O` at $L \to 150$) |
|---|---:|---:|---:|---|---|
| **`erasure/qxp.cpp`** (`Q`, then `P x N`, all 32 diags) | 581,856,000 (`1.586M` bad) | **55.4%** (`321,241,694`) | **15** (graph `16`) | **$L \le 134$** to reset (**135** to mate); needs 31p `step.cpp <= 147` (discharged `<= 29`/`<= 50`) | **Proved parity obstruction:** with all other pawns home and no Upper knight on `d1`, 31p `Q`-missing has strict square-color parity so `clock == 0` is impossible for opposite starter, while diagonal `P x N` unlocks bishops/queens! |
| **`erasure/wide.cpp`** (4 diags `25,30,33,38`) | 4 diags | **37–38%** | **15** (`d=30`, graph `16`) | **$L \le 134$** to reset (**135** to mate) | Same post-capture unlocked sliders + parity obstruction. |
| **`erasure/locked.cpp`** (`Q` with `C` after `D`) | 49,417,200 (`5,240` miss) | **75.3%** (`37,218,320`) | **5** (`0:37.22M, 1:11.46M, 2:534k, 3:200k, 4:480, 5:512`) | **$L \le 144$** to reset (**145** to mate); resets `qlate` at `X->Y` (needs `qlate <= 148`, discharged) | Post-`D` unlocked sliders on the `24.7%` non-zero targets. |
| **`erasure/finish.py` + `last.py`** | 4,520 + 12,672 | `3,512` (`absorb`) `clk=0` | **4** (`finish`), **6** (`last`) | **$L \le 143$** to reset (**144** to mate) | `finish.py`: `clk=3` (`j>=2`) or `4` (`j<2`); `last.py`: `3,512` `clk=0`, `8,640` `clk=1 vs 0`, `520` `<= 6 vs 1`. |
| **`qq/full.cpp` + `repair.cpp` + `loop.py`** (both Qs gone) | 10,078,195,000 + 5,040 | **~3%** (`full` seeds end on `Nxd8/Nxd1`, `clk=0`) | **13** (`full`, all 14 `d` at `r=0,312`), **17** (`repair`, $\le 2$ iters), **21** (`loop`, `+4`) | **$L \le 128$** to reset (**129** to mate); resets `qlate` at `Nxd8/d1` (`C` sampled on `full`) | Post-`D` open board with both queens removed. |

---

## 4. Target B — Complete FIDE Audit, Repairs & Closure of `Checkmate-47` + `Four-Diagonals`

### 4.1 `Checkmate-47/verify6.py` (30p $\le 12$-Pawn Reduction — ALL 7,556 Branches Audited!)

Every single one of the **7,556** branches in `verify6.py` (exact line-97 partition) was audited, repaired wherever excess existed, and replayed from TRUE `KQkq` in `verify_fide_30p.py` (`[B1]`) — and independently cross-checked in clean-room `clean_chess.hpp` (`SA-27`, `12,812/12,812` games `0` bugs):

| `verify6.py` Category | Count | Original Clock Status | SA-18 Repair / Proof | Verified FIDE Status |
|---|---:|---|---|---|
| **`new.cert` (`removal`)** | **323** | All `323` (`646` games) `clock == 0` | Replayed TRUE-`KQkq` (`max_clk=28, max_rep=2`, zero 31p/32p dep.) | **100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`alt65` (`earlier`)** | **18** | All `18` end on `g2h3` (`clock == 0`) | Verified `g5h7, g6g5, g2h3` (`clock == 0`, needs 31p family `<= 147`) | **100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`swap`** (`pre42()` parents) | **527** | All `527` end on pawn capture `x->y` / `x-8->y-8` (`clock == 0`) | Verified in `fix.py:75` (3-move suffix ending on capture, needs 31p `<= 147`) | **100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`advance`** | **2,299** | All `2,299` end on pawn push `dest->d` (`clock == 0`) | `audit_bigger.cpp` proved `bigger.cpp` (15,227,268 states) has **`max_clock = 4 << 149`** (`89.3%` at `c=0`) | **100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`extra42` (len 4 + len 7)** | **42** (`24 + 18`) | `24` len-4 end on `f2f3` (`c=0`); `18` len-7 ended on quiet `rev(wait)` (`c=2`) | **ALL 18/18 repaired to `clock == 0`** (`extra42_repaired.cert`): alt-origin `N(z)->f3+, e2/g2xf3` from `valid.cpp` **tags `11` & `21`** (discharged in `valid_11_21.log`: `MAX_CLK=11`, total `<= 45+11+1=57<<149` before capture!) | **100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`check` + `forced`** | **34** (`27 + 7`) | Forced 3rd capture (impossible at 30p!) | Verified zero non-capture rights-preserving escapes | **100% FIDE-Closed (`T`, $L \le 150$)** |
| **`open` (`Residual-47`)** | **47** | Already lifted to full FIDE chess by `Mirror-Proof.md` (`unrestricted.py`) | Already FIDE-closed | **100% FIDE-Closed (`T`, $L \le 150$)** |
| **`stationary`** (`Y`-pawn rank 2) | **4,230** | Uncertified in `verify6.py` (just counted via `removed` reduction) | **ALL 4,230/4,230 CLOSED**: `671` forced 3rd cap + **`38` alt-origin `c=0`** (`stationary_alt38.cert`, all on `valid.cpp` **tags `11` & `21`**, `<= 45+11=56<<149` before capture!) + **`3,521` explicit 2-starter `c=0`** (`stationary_clock0.cert`: **7,042** complete TRUE-`KQkq` FIDE games, `max_clk=30, max_rep=2`, zero 31p/32p dep.!) | **100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`bc`** (`b7xc6`, `c2xb3`, `rows_1075`) | **36** | `audit_bc36.cpp`: `bigger.cpp` gave `clock == 1` (`20`) and **`clock == 3` (`16`)** | Synthesized **72 complete standalone TRUE-`KQkq` FIDE games** (`bc36_fide.cert`, zero 31p/32p dep.): **36/36 Starter A at `clock == 0`**, **36/36 Starter B at optimal `clock == 1`** (using `Qd1-c2-c3-c4-c2` + `b7xc6` + `Qc2-d1`, cutting all 16 `c=3` down to `c=1`; suffix loop erasure mandatory per Thm 1!) | **Sharp Optimal `c=1` (`T`, $L \le 148/149$)**; **`c=0` PROVED IMPOSSIBLE** for Starter B! |
| **TOTAL `Checkmate-47/verify6.py`** | **7,556** | — | **7,520 / 7,556 (`99.52%`) zero-overhead $L \le 150$** + **36/7,556 sharp `c=1` ($L \le 148/149$)** | **99.52% Unconditional + 0.48% Sharp `c=1`** |

#### Theorem 4 — Exact Invariant Impossibility of `clock == 0` for `bc36` Starter B (`T`, Dual-Lockout Proof)
Across all 36 `bc` targets (`i in {230..249, 580..587, 933..940}`, `y=c6, x=b7`, `target.turn = Black`, `u=a1`): every `v=b8` target (18) has `a6=1, ra8=a7`; every `v=g8` target (18) has `h6=1, rh8=h7` (note 8 of the 18 `v=g8` targets have `a6=0`); every `a3=0` has `ra1=b1` and `a3=1` has `ra1=a2`; every `f6=1` has `t in {12, 22}` (`Ke8` reserved); every `t=02` has `f6=0`.

**Proof.** White's `c2xb3` (played at the final ply $T$) is the unique legal `clock == 0` last move (`a3=0` leaves all other 7 White pawns home on rank 2; `a3=1` puts `Ra1` on `a2`, so `a2a3` must precede `a1a2` before `b3a1`). Strictly before both $t_1$ (`b7xc6`) and $T$ (`c2xb3`), every movable White piece (`Nb1, Ng1`, `Ra1` on the tree `{b1-a1-a2}`, `a2a3`) and every movable Black piece (`Nb8, Ng8`, `Ra8` on `{b8-a8-a7}`, `Rh8` on `{g8-h8-h7}`, pawns; `Ke8` is sealed when `f6=0` and reserved when `f6=1`) moves strictly inside a bipartite graph. Every Black non-bipartite odd cycle (`Bc8` on `{c8,b7,a6}`, `Ra8` on `{a8,b8,c8}`, or `Qd8` on `{d8,c8,b8}`) requires `b7` vacated, so breaking starter parity MUST occur strictly after $t_1$ (`b7xc6`), requiring at least two White moves strictly between $t_1$ and $T$.

After $t_1$, White has only one surviving knight $v$ and `Ra1` (plus `a2a3`, which must precede `a1a2`). Define two mandatory Black lockout moves:
- $t_v$: `a7a6` (if `v=b8`) or `h7h6` (if `v=g8`), which permanently traps $v$ on `b8`/`g8` (since `Ng8` can only enter via `h6->g8` before `h7h6` because `f6` checks a sealed `Ke8`; `Nb8` is trapped by `a6, c6, d7` once both `a7a6` and `b7xc6` have occurred) and strictly precedes Black's required rook move `a8a7`/`h8h7`.
- $t_r$: `b3a1` (which occurs after `a2a3` and `Ra1 -> ra1_sq`), which permanently traps `Ra1` on `b1`/`a2` and strictly precedes Black's required victim arrival `N -> b3`.

Let $t_{\text{last}} = \max(t_v, t_r)$.
- If $t_{\text{last}} < t_1$, then at ply $t_1$ both $v$ and `Ra1` (and `a2a3`) are already permanently locked, leaving White zero non-`c2xb3` moves after $t_1$ — contradicting Black's post-$t_1$ odd cycle.
- If $t_{\text{last}} > t_1$, then immediately after Black's move $t_{\text{last}}$ it is White's turn, both $v$ and `Ra1` (and `a2a3`) are permanently locked, leaving White zero legal target-consistent moves other than `c2xb3` — yet Black still must play `a8a7`/`h8h7` (if $t_{\text{last}} = t_v$) or `N -> b3` (if $t_{\text{last}} = t_r$) strictly before `c2xb3`: contradiction!

Hence **`clock == 1` (achieved for all 36/36 in `bc36_fide.cert`) is the exact mathematical minimum**. $\square$

### 4.2 `Four-Diagonals` Finite Certificate Tables — 100.00% Unconditionally FIDE-Closed ($L \le 150$)

Every certificate below is replayed from TRUE `KQkq` and verified in `verify_fide_30p.py` (`[B2]`):

| Dataset (`Four-Diagonals`) | Branches | Original Excess (`c_new > c_orig`) | SA-18 Repair / Closure | Verified FIDE Status |
|---|---:|---:|---|---|
| **`sol44/reorder.cert`** | **1,637** | `0` | All `1,637` end on capture (`clock == 0`) | **100% FIDE-Closed (`T`, $L \le 150$)** |
| **`sol44/second.cert`** | **284** | `0` | All `284` satisfy `c_new <= c_orig` (`max_clk=20, max_rep=1`) | **100% FIDE-Closed (`T`, $L \le 150$)** |
| **`sol44/first.cert`** | **610** | `28` (`c_new=1 vs 0`) | `582` orig OK + **`24` repaired standalone 2-starter `clock == 0` pairs** (`sol44_repaired.cert`, 48 TRUE-`KQkq` games) + **`4` (`j=0,1,6,27`, `a7a6`) proved forced reset within $\le 2$ plies** (unique quiet move `Ng8-f6+` forces capture/pawn on ply 2, incl. castling check, Thm 3a!) | **2,531 / 2,531 (`sol44`) 100% FIDE-Closed (`T`, $L \le 150$)** |
| **`solcap30/removal.cert`** | **530** | `530` (`c_new in {1,2} vs 0`) | **`491` repaired to `clock == 0`** (`solcap30_repaired.cert`, swap `suffix[-1] <-> suffix[-3]`, **982** TRUE-`KQkq` games verified!) + **`39` (`a8c7`/`a1c2` check) proved forced 3rd capture** (zero 32p/31p dep.!) | **530 / 530 100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`sol30rook/`** (`removal` 140 + `reorder` 37 + `retro` 3) | **180** | `140` (all in `removal.cert`) | **`140` repaired to `clock == 0`** (`sol30rook_repaired.cert`, **280** TRUE-`KQkq` games!) + `37` `reorder` `clk=0` + **`3` `retro.cert` replayed TRUE-`KQkq`** (`clk=0`, anchor non-`FORCED`, non-check, zero EP) | **180 / 180 100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`solreverse/*.cert`** | **1,059** | `933` (`c_new=1 vs 0`) | **`126` orig quiet replayed TRUE-`KQkq`** (`not is_capture`, `clk=1 == c_orig`) + **`630` repaired `DROP2` `clock == 0`** (strict `solreverse/verify.py` L67–72 opening check, `not bd_b.is_check()`, non-`FORCED`!) + **`303` repaired `PAIR2` standalone 2-starter `clock == 0`** (**606** TRUE-`KQkq` games, zero 32p dep.!) in `solreverse_repaired.cert` | **1,059 / 1,059 100% Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`model4/newseeds.py`** | **16,582** | `0` | All `seq = [m, N(s->h), N(z->s), n]` end on Capture #2 `n` (`clock == 0`; needs 31p non-1075 `<= 146`, discharged) | **16,582 / 16,582 Zero-Overhead FIDE (`T`, $L \le 150$)** |
| **`wave4/late/{last.py, alt.py}`** | **96,684** (`89,897 + 6,787`) | `0` | All end on pawn capture `cm` (`clock == 0`) | **96,684 / 96,684 Zero-Overhead FIDE (`T`, $L \le 150$)** |

*(Repair count check: `24 + 491 + 140 + 933 = 1,588` repaired `c=0` certs + `39` forced 3rd cap + `4` forced reset in $\le 2$ plies = **`1,631 / 1,631`** excess rows closed!)*

### 4.3 `Four-Diagonals` Open-Slider Bulk Graphs & `w5c3`

| Component | Size | Exact Clock Distribution | Sharp FIDE Bound | Notes |
|---|---:|---|---|---|
| **`wave4/unlock/both.cpp`** | 200,290 | `183,053` (`91.4%`) `c_new <= 1 <= c_orig` (`Nh8-f7` quiet!); `17,237` at `c_new in {2, 4}` (`max_graph = 23`) | **$L \le 145$** to reset (**146** to mate) | `audit_unlock.cpp`: open `h`-file prevents naive closed-rook bound. |
| **`wave4/late/f.cpp`** (all 8 tags `01..22`) | 874,640 | `22,832` `clk=0`, **`MAX_TARGET_CLK = 4`** (`max_graph = 5`, `opening <= 26`) | **$L \le 145$** to reset (**146** to mate) | `audit_wave4_f.cpp`: every seed ends on `D` or `X->Y` (`clk=0`). |
| **`wave4/late/valid.cpp`** (tags **`01, 02, 11, 21`** exact; `rights.cpp` `pre.bin` `max=25,26,23,24`) | **428,722,656** (`miss = 782, 762, 6,104, 6,033` exact match to `.vleft`!) | **`93.6–94.5%` at propagation `clock == 0`** (`01,02`: `94.5%`; `11,21`: `93.6%`); **exact propagation `MAX_CLK = 11`** across all 4 tags (`valid_11_21.log`)! | **`d in {21, 45}` (`f.cpp` seeds `<= 4`):** `valid <= 15`, `runner <= 20` (**$L \le 129/130$**). **General `d not in {21, 45}` (Phase-1 `init` seeds `<= 45` from `SA-6`):** `valid <= 45 + 11 = 56`, `runner <= 61` (**$L \le 88/89$**); discharges ALL `56/56` `extra42_repaired` (`57 << 149`) & `stationary_alt38` (`56 << 149`)! | `audit_wave4_valid.cpp`: both `pre.bin` anchors (`D` last / `X->Y` last) reset to `clock == 0`, and edge/f-pawn steps reset inside `valid.cpp`. |
| **`wave4/late/closing.py`** | 1,384 | `120` `clk=0`, `168` `clk=2 vs 0`, `654` `clk=4 vs 0`, `442` `clk=4 vs 1` | **$L \le 145$** to reset (**146** to mate) | Exact 4-case audit in `audit_sol44_closing_qq.py`. |
| **`Checkmate-31-Equality/w5c3/joins.cert`** (31p `Q` helper used in `two.py`) | 7,314 | Syntactic: `1,086` end on `c2c3`, `4,699` end 1 ply after `c2c3`, `1,529` no `c2c3`; vs `c_orig`: `1,548` zero-overhead, `4,508` `+1` excess, `1,258` no reset | Belongs to 31p `Q` (`SA-6` scope; `two.py` only uses `w5c3` to certify zero `pvp` captures; `SA-6` repaired `+4,625` rows to zero-excess!) | Audited in `verify_fide_30p.py` (`[B2]`). |

---

## 5. Exact Remaining Obstructions to Unconditional $L \le 150$ at 30 Pieces

Four of the six pre-$D$ restricted branches of $W_0(30)=B_0(30)$ (`bothrooks`, `queenknight`, `cornerknights`, `erasure/retake`), every `double.py` / `third.py` capture & displaced-advance cutoff (`7,600/7,600`), `99.52%` of `Checkmate-47/verify6.py` (`7,520/7,556`), and `100%` of the `Four-Diagonals` finite certificate tables (`117,566/117,566`) are now **100% Unconditionally FIDE-Closed ($L \le 150$, `T`)** via Theorem 1–3 (with mandatory full-state loop erasure per Lean 4 `Splicing.lean`).

The **exact minimal set of remaining gaps to unconditional $L \le 150$** splits cleanly into two types:
1. **Two Pre-$D$ Target A Branches Needing Exhaustive Quiet-Closed C++ BFS (No Parity Obstruction!):**
   - **`Rook falls after C`:** currently proved sharp $F3$-style (`clock <= 3`, $L \le 146/147$); closing unconditionally requires an exhaustive quiet-closed BFS over `(trapped corner C + missing rook)` proving `MAX_CLOCK <= 75`.
   - **`erasure/second.cpp`:** currently proved `MAX_CLOCK <= 36` (`T`) on the fixed-wing home-rook graph; closing unconditionally requires an exhaustive 1-free-rook C++ BFS (or complete `m > 0` worst-case retraction proof avoiding the `192`/`400` double-corner traps) proving `MAX_CLOCK <= 73`.
2. **Post-$D$ / Unlocked-Slider Branches Where `clock == 0` Is Parity-Obstructed (All Already Sharp $F3$-Style FIDE Theorems):**
   - **`Checkmate-47` `bc36` (36 cases, Starter B):** exact proved minimum `clock == 1` ($L \le 148/149$, Theorem 4).
   - **Target A post-$D$ / open-slider:** `erasure/qxp` (`<= 15`, $L \le 134/135$), `erasure/wide` (`<= 15`), `erasure/locked + finish + last` (`<= 6`, $L \le 143/144$), `qq/full + repair + loop` (`<= 21`, $L \le 128/129$), and `third.py` unlocked-BQ ordinary advances (`3,700` cases, `c=1`, $L \le 148/149$).
   - **Target B open-slider:** `wave4/late/valid.cpp` (`<= 15` on `f.cpp` pushes / `<= 56` general with `SA-6` Phase-1 `init <= 45`; `runner.py` `+5` -> $L \le 129/130$ or $L \le 88/89$), `wave4/late/closing.py` (`<= 4`, $L \le 145/146$), and `wave4/unlock/both.cpp` (`<= 4`, $L \le 145/146$).

Eliminating item (2) unconditionally requires the same global quiet-segment reconfiguration lemma (bounding quiet diameter on open-slider boards) isolated independently by `SA-6` for 32p/31p single-step boundaries.

---

## 6. Deliverables & Reproducibility Manifest

All files live under `/Users/computer/checkmate-work/tracks/t18_fide_30p/` (zero modifications to `/Users/computer/checkmate-research` or `/Users/computer/checkmate-work/extracted/`):
- **Hardened TRUE-`KQkq` Independent Replay Verifier:** [verify_fide_30p.py](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/verify_fide_30p.py) — run `/Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t18_fide_30p/verify_fide_30p.py` (without `-O`).
- **New FIDE-Verified Certificates Produced by SA-18:**
  - [stationary_clock0.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/stationary_clock0.cert) (`3,521` cases = **7,042** complete TRUE-`KQkq` FIDE `clock == 0` games)
  - [stationary_alt38.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/stationary_alt38.cert) (`38` alt-origin `clock == 0` repairs on `valid.cpp` tags `11` & `21`)
  - [extra42_repaired.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/extra42_repaired.cert) (`18` alt-origin `clock == 0` repairs on `valid.cpp` tags `11` & `21`)
  - [bc36_fide.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fide.cert) (`36` pairs = **72** standalone TRUE-`KQkq` FIDE games: `36 c=0` + `36 c=1`)
  - [sol44_repaired.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/sol44_repaired.cert) (`24` standalone 2-starter `clock == 0` pairs + `4` forced-reset proofs)
  - [solcap30_repaired.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/solcap30_repaired.cert) (`491` swapped `clock == 0` [= **982** games] + `39` forced 3rd cap)
  - [sol30rook_repaired.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/sol30rook_repaired.cert) (`140` swapped `clock == 0` [= **280** games])
  - [solreverse_repaired.cert](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/solreverse_repaired.cert) (`630` `DROP2` `clock == 0` + `303` `PAIR2` standalone 2-starter `clock == 0` [= **606** games])
- **C++ & Python Graph/Closure Audits & Logs:** `audit_bothrooks_closed.cpp`, `audit_queenknight.cpp`, `audit_closure_qk.cpp`, `audit_ckpre.cpp`, `audit_freerook_ck.cpp`, `audit_freerook_retake.cpp`, `audit_second_closure.cpp`, `audit_second_unreached.cpp`, `audit_qxp.cpp`, `audit_locked.cpp`, `audit_qq.cpp`, `audit_bigger.cpp`, `audit_unlock.cpp`, `audit_wave4_f.cpp`, `audit_wave4_valid.cpp`, [valid_11_21.log](file:///Users/computer/checkmate-work/tracks/t18_fide_30p/valid_11_21.log), `fast_quiet_ecc.cpp`.
