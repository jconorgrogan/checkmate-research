# Chess vampires and the parity of legal positions

Andrew Buchanan ("Laska") asked whether the number of legal chess positions is odd or even. Miguel Ambrona's examples and passage analyses show how a game can retain a trace of who moved first. Elliot Glazer drew attention to the parity problem. Here we separate three quantities that can otherwise look surprisingly alike:

* **Position parity** counts every distinct reachable state once, modulo two.
* **Mate imbalance** subtracts Black wins from White wins among distinct checkmates.
* **Turn imbalance** subtracts positions with Black to move from positions with White to move. At mate, White to move means Black has won.

**Closure Headline (`C15` Gate 1 to 4 `PASS`, Hybrid Computer-Assisted Proof Trust Model):** Both no-castling legal chess (`R_{0,leg}`) and standard board-plus-turn chess (`R_{board+stm}`) are now **PROVED ODD** (`|R_{0,leg}(s_0)| mod 2 = 1` and `|R_{board+stm}(s_0)| mod 2 = 1`), with exact exclusive White-start-only cardinality **`2,079,173,445`** (`1,039,588,159` WTM + `1,039,585,286` BTM) and **`0` unpaired checkmates**. All **`9 / 16`** simple Buchanan castling clans (`-`, `K`, `Q`, `k`, `q`, `Kk`, `Qq`, `Kq`, `Qk`) are completely closed at **`open = 0`** with **`0` unpaired checkmates** (`9`-clan disjoint sum **`16,367,085,537` ODD**, **`2,336,106,313`** paired legal castling exits), closing universal board-only **`W(n, p) = B(n, p)`**. Meanwhile, full-state `V_leg` (retaining unused castling flags) admits `36,268+` checkmate vampires (`E_3` `[X]` and `Psi` `[X]` refuted), and both global all-16-clan `V_leg` parity and global `W_{V_leg} = B_{V_leg}` remain **OPEN (`[O]`)**. Note also that `W = B` is a combinatorial theorem about reachable checkmate endpoints and does not determine whether chess is a draw under optimal play.

`[T]` marks a deductive proof under the stated hypotheses. `[T(Lean)]` means Lean `4.37.1` kernel-verified within the encoded model. `[T(Hybrid)]` marks a hybrid computer-assisted proof combining Lean 4 reduction with exhaustive C++20 computation and independent `C15` audit (billion-state C++20 Core tables, dense enumerations, and negative reachability sweeps are trusted as cross-checked C++20 computations and are not executed inside Lean's kernel). `[C]` marks a finite computation, `[O]` an open question, and `[X]` a refuted claim.

## Why vampires determine parity

Play from the usual start `s` without automatic draw limits. Reflect ranks, exchange colors, and switch turns, carrying castling rights and en passant along. Call this involution `tau`. A **vampire** is a reachable position `x` for which `tau x` is unreachable (equivalently `x` is reachable from `s` and unreachable from the same array with Black starting). A **checkmate vampire** also ends the game in mate. In `(n, p)`, `n` is the number of men including kings and `p` is the number of surviving pawns.

Let `R` be the set reachable from `s`, and `U = R \ tau R`. In a finite universe retaining the turn, `tau` has no fixed point. It pairs the elements of `R cap tau R`, so **`|R| = 2j + |U|`** for some integer `j` `[T]`. The [Lean 4 proof](lean-checkmate/Checkmate/VampireParity.lean#L620) is `card_reachable_mod2_eq_vampires_mod2_of_turn` (explicitly requiring turn-flip / fixed-point freedom; bare diagrams without turn have fixed points such as the starting array). For checkmates, the checked king determines the turn.

We distinguish four state spaces strictly:
* **`V_leg`**: board, turn, castling rights, and **legally effective** en passant.
* **`V_FEN`**: board, turn, castling rights, and **raw** en passant target after every double push (ignoring move counters).
* **`V_{board+stm}` & `V_{0,leg}`**: projected board + turn at the endpoint, and no-castling chess starting with empty rights (`cr = 0`).
* **`V_full`**: Official FIDE 2023 75-move / 5-fold draw rules.

## One mate, two questions

The original vampire study (`V1`) gives this 29-ply game, `M_VAMP_30`:

```text
1. Na3 Na6 2. Rb1 Nc5 3. Nc4 Nb3 4. Na5 Na1 5. Nc6 Nf6 6. Nxd8 Ne4
7. Ne6 Nc5 8. Nf3 Ne4 9. Nd4 Nc5 10. Nb5 Ne4 11. Nc3 Nc5 12. Na4 Nb3
13. cxb3 f6 14. Qc2 h6 15. Qg6#

r1b1kb1r/ppppp1p1/4NpQp/8/N7/1P6/PP1PPPPP/nRB1KB1R b Kkq -
```

In this trapped-knight pattern (mechanism E), `cxb3` removes the last black knight able to make waiting moves while the knight on `a1` is trapped. Preserving castling rights prevents king or rook waiting moves. The reverse search reports `793` states, maximum depth 5, `518` dead ends, and a single entry into the all-pawns-home opening cage with White-start parity, excluding the opposite starter with `Kkq` `[C]`. The companion `M_B_VAMP_30` takes 28 plies with `KQk`. Both fit Official FIDE automatic draws ([`audit_f4_mechanisms_results.json`](tracks/phase2/p2_10/audit_f4_mechanisms_results.json): clock maxima `13` and `11`, final clock `1`, max repetition `1`).

```text
r1b1kb1r/pppppppp/4N3/8/N7/1n6/PPPPPPPP/nRBQKB1R w Kkq -
```

`[T(Lean)]` [`Chess960Parity.lean`](lean-checkmate/Checkmate/Chess960Parity.lean#L2179) kernel-checks forward reachability and checkmate for both positions under both en passant conventions, plus a 38-ply game to the reflected **board** with `k` instead of `KQk` ([`tau_mvamp30_board_only_paired_38ply`](lean-checkmate/Checkmate/Chess960Parity.lean#L2258)). Thus `E_3` (pointwise full-state checkmate symmetry) is **refuted `[X]`**, while [board-only pairing](UNIVERSAL_WB_THEOREM.md#1-board-only-standard-chess-hybrid-closure) is now **PROVED (`[T(Hybrid)]`, `C15` `PASS`)** with **`0` board-only checkmate vampires**!

## The mate catalog

### 1. Certification of `P2-01` exports (`21,626 / 21,626`, `0` ghosts)
Cold-audited verification in [`A04`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) individually replayed and ran clock-unpruned opposite-start exclusion on every single exported record from `P2-01` (closing `A10`'s concern about `p2_01_common.hpp`'s one-predecessor shortcut [`p2_01_common.hpp`](tracks/phase2/p2_01/p2_01_common.hpp#L656) and [`p2_01_dual_verify_python.py`](tracks/phase2/p2_01/p2_01_dual_verify_python.py)):

| Men, pawns | `P2-01` export file | White wins | Black wins | Total | `A04` Ghosts / Paired / Unresolved |
|---|---|---:|---:|---:|---:|
| `31, 16` | [`vampires_31p_all_exact.txt`](tracks/phase2/p2_01/vampires_31p_all_exact.txt) (contains [`vampires_31p.txt`](tracks/phase2/p2_01/vampires_31p.txt)) | 7,737 | 7,737 | 15,474 | `0 / 0 / 0` |
| `30, 16` | [`vampires_30p.txt`](tracks/phase2/p2_01/vampires_30p.txt) | 2,886 | 2,886 | 5,772 | `0 / 0 / 0` |
| `30, 15` | [`vampires_30_15_gxf3.txt`](tracks/phase2/p2_01/vampires_30_15_gxf3.txt) | 190 | 190 | 380 | `0 / 0 / 0` |
| **Union** | **Balanced under `Psi` on this subset (`Delta = 0`)** | **10,813** | **10,813** | **21,626** | **`0 / 0 / 0`** |

### 2. Refutation of `Psi = tau o T_*` and exact odd imbalances (`A04`)
Define `T_*` on a mate by choosing the first file in `(a, f, h)` on the mating side whose home and one-step squares hold one friendly pawn and one vacancy, toggling that pawn, and setting `Psi = tau o T_*`. While `Psi` is an involution on the restricted `21,626`-row export above, [`A04`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) **refuted (`[X]`)** `Psi` on complete closed templates (`M = 0..12`, **`0` unknowns**):

| Complete closed template (`M = 0..12`, `0` unknowns) | Candidates | White wins | Black wins | Total | `Delta = W - B` | Parity | Status |
|---|---:|---:|---:|---:|---:|---|---|
| **`E31` (`Rb1` arm)** (`15,474` old + **`4,816`** omitted double checks, sharp max `M = 6`) | 348,120 | 10,145 | 10,145 | 20,290 | `0` | Even | `[T/C]` |
| **`E31` (`Ra2` arm)** (previously omitted rook arm) | 154,720 | 5,025 | 5,022 | 10,047 | **`+3`** | **ODD** | `[T/C]` |
| **Complete `E31` (`Ra2 U Rb1`, `798,157` replays)** | **502,840** | **15,170** | **15,167** | **30,337** | **`+3`** | **ODD** | **`[T/C]` (no bijection exists)** |
| **Locked `Ra2` `E30` (modes 2 to 8)** | 7,372 | 8 | 8 | 16 | `0` | Even | `[T/C]` |
| **Complete Locked `(30, 15)` `g2 x f3` GX (mobile light bishop)** | **412,751** | **3,017** | **2,914** | **5,931** | **`+103`** | **ODD** | **`[T/C]` (no bijection exists)** |

* **Why `E31` has exact `Delta = +3`:** On the `Ra2` arm, `8 W / 8 B` mates are syntactically locked (all three files `a, f, h` blocked), `5,001 W / 5,001 B` have canonical partners, `13 W / 13 B` fail their first switch `f` but succeed on `h`, and **exactly 3 White wins (`G5` at `M=5`, `G6a` and `G6f` at `M=6`, see [`a04_e31_missing.tsv`](data/phase3/a04_e31_missing.tsv))** have only `f` free, yet pulling `f3 -> f2` opens `f3` as a knight staging square for `Nh4`, making the toggled mate reachable from **both** starters (`P`) rather than being an opposite-color vampire!
* **Why `P2-01` missed `4,816` `Rb1` mates:** `p2_01_deep_31p.cpp` rejected checking knights before testing double check (`Nf7-d6+` uncovering `Qg6` or `Qh5`), missing `4,816` valid `Rb1` vampires including `404` at `M = 6` (refuting `P2-01`'s claimed `M <= 5` cutoff).
* **Global unrestricted `V_leg` balance stays `[O]`:** `Delta(31, 16) = +3 + Delta(R_{31})` and `Delta(30, 15) = +103 + Delta(R_{15})`. Whether global `W_{V_leg}(n, p) = B_{V_leg}(n, p)` fails or cancels across all 16 castling masks remains **OPEN (`[O]`)**. Meanwhile, under board-only projection (`V_{board+stm}`), all `36,268 / 36,268` of these `V_leg` checkmate vampires pair (`C12` tested `45,025` distinct adversarial mating boards with `0` board-only checkmate vampires), and `C1`-`C15` close universal board-only `W = B`.

### 3. Shortest found full-state vampires (`20` plies in searched families, `A04`)
Three distinct full-state checkmate vampires tie at **`20` plies** (Black wins; White counterparts take 21 plies) as the **shortest found in the searched `E` and relaxed `F` envelopes** (`0` vampires by ply 19 in those searched families; not an unrestricted global minimum across all chess):

1. **`M_B_VAMP_31` (`KQk`, 20 plies):** `b1a3 b8c6 a3c4 a8b8 c4b6 c6a5 b6a8 g8f6 g1f3 f6g4 f3e5 g4e3 e5c4 a5c6 c4b6 c7b6 f2f3 d8c7 h2h3 c7g3` ([`retro_verify_seeds.py`](tracks/phase2/p2_01/retro_verify_seeds.py)).
2. **`M_KQKQ_30_B` / `M_KQkq_30` (`KQkq`, 20 plies, Mechanism F):** `1. Na3 Nf6 2. Nc4 Ne4 3. Nb6 axb6 4. Nf3 Nc6 5. Ne5 Na7 6. Nc4 Nc3 7. Na5 Nb5 8. Nc6 dxc6 9. f3 Qd6 10. h3 Qg3#` (`r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq -`, [`verify_p2_04_python.py`](tracks/phase2/p2_04/verify_p2_04_python.py)).
3. **Locked `Ra2` `Psi`-orphan (`KQk`, 20 plies, new in `A04`):** `b1a3 a7a6 a3c4 a8a7 c4b6 b8c6 b6a8 c6e5 g1h3 e5g4 h3f4 g4h6 f4d5 g8f6 d5b6 c7b6 f2f3 d8c7 h2h3 c7g3` (`N1b1kb1r/rp1ppppp/pp3n1n/8/8/5PqP/PPPPP1P1/R1BQKB1R w KQk -`).

## The rights-free cage: Global Odd Parity Closed (`C7` to `C11`, `C13`, `C15` `PASS`)

In the rights-free opening cage (`C0W1` / `W1`), the twelve `b` to `g` pawns and four bishops stay home, and king/queen/rook/seal/knight constraints fix the starter by a parity invariant with zero internal checkmates.

* **Exact `C0W1` interior (`C11`, `A03`, `V6`, `P2-12`):** `480` strata, `16,875` frames, `2,327,464,500` candidates (`2,082,209,125` static legal minus `3,034,750` double checks minus `930` zero-indegree GoEs) yield **`1,039,588,159` WTM + `1,039,585,286` BTM = `2,079,173,445` (ODD)** (`Delta_turn = +2,873`, **`0` unpaired checkmates**).
* **Complete exterior closure (`C7` to `C11`, `open = 0`, superseding `A03`'s Phase-3 open gap):** All `16,875 / 16,875` physical frames and all **`28,061,184,465`** White-start / **`56,122,368,930`** reflected directed boundary exits are exhaustively closed (`10,120,054,822` split doubles, `2,387,651,540` prepayments, `15,553,009,642` propagated edges, `468,453` local anchors, `8/8` unified repairs; `215,664,500` checked parents, `790,590,275` checking exits, `26,467,750` boundary checkmates all paired, `70,500` sealed returns, `10,120,119,148` double pushes, `0` leaks).
* **Lean `4.37.1` lock (`C13` + `VampireInvolutionTower`, unified `lean-checkmate/`):** Integrated across **`31` `.lean` files (`28` library modules + `Checkmate.lean` + `AxiomCheck.lean` + `AxiomCheckC13.lean`), `42,762` lines, `2,894` explicit source declarations (`1,667` `theorem` incl. `99` `@[simp] theorem`, `921` `def`, `136` `abbrev`, `65` `instance`, `56` `inductive`, `49` `structure`), `61/61` Lake jobs PASS, `0` errors, `0` warnings, `0` `sorry`, `0` custom axioms, and `1,302/1,302` `#print axioms`**. [`c0_w1_parity_odd`](lean-checkmate/Checkmate/VampireInvolutionTower.lean#L8120) proves `cardP finiteTypeC0State C0ReachModel % 2 = 1` (`[propext, Quot.sound]`), and [`BoardOnlyMasterReduction.lean`](lean-checkmate/Checkmate/BoardOnlyMasterReduction.lean#L164) proves `|R_{board+stm}| mod 2 = |U_{0,leg}| mod 2` (`board_parity`, `vampire_count`, conditional on `HA_exit`, `HB1`, `HB2`). Because every reached `C0W1` cage state retains all 16 pawns and all four home bishops, no prior-castle opposite history can enter it, proving `|U_{0,leg}| = 2,079,173,445`.

| Exclusive Set | Exact Cardinality | Reachable Parity | Global Status (`C15` Turn 5 `PASS`) |
|---|---:|---|---|
| `U_{0,leg}` (pure & full zero-rights slice) | **`2,079,173,445`** | **`\|R_{0,leg}(s_0)\| mod 2 = 1` (ODD)** | **PROVED (`[T(Hybrid)]`, `C15` `PASS`, `open = 0`)** |
| `U_{board+stm}` (projected board + turn) | **`2,079,173,445`** | **`\|R_{board+stm}(s_0)\| mod 2 = 1` (ODD)** | **PROVED (`[T(Hybrid)]`, `C15` `PASS`, `open = 0`)** |
| `U_{0,FEN}` (raw EP on `cr = 0`) | `12,199,293,373` (Core + `10,120,119,148` DP + `780` `A+`) | ODD (Core+boundary) | `[C]` Core+boundary exact; raw-FEN converse global proof separate (`[O]`) |

## Exact closure of `9 / 16` Buchanan castling clans (`C1` to `C15`, `C15` `PASS`)

All nine simple castling clans (`-`, `K`, `Q`, `k`, `q`, `Kk`, `Qq`, `Kq`, `Qk`) are now completely solved over the clockless legal graph (`V_leg`, legally effective EP) with **`open = 0`**, **`0` unpaired checkmates**, and **`0` prior-castle overlap** (verified by `C15`'s exhaustive `18,943`-position reverse BFS across all `4,725` non-bishop-blocked `K`/`k`/`Q`/`q` exterior candidates). *(Parenthetical reminder: "0 unpaired checkmates" counts checkmates inside `U_c` lacking an opposite-starter witness; ordinary paired checkmates retaining castling rights, such as `1. Nc3 Nc6 2. Rb1 Rb8 3. Ra1 Ra8 4. Nb1 Nb8 5. f3 e5 6. g4 Qh4#` with `Kk`, certainly exist.)*

| Clan | Mask | Tracks | Exact `\|U_c\|` (Effective EP) | `mod 2` | Unpaired Checkmates | Paired Legal Castling Exits | Raw FEN Total (where closed) | Open |
|---|---:|---|---:|---:|---:|---:|---|---:|
| `-` | `0` | `C7`-`C11` | `2,079,173,445` | `1` (ODD) | `0` | `0` (`56,122,368,930` reflected exits) | `12,199,293,373` Core+DP+A+ | `0` |
| `K` | `1` | `C3`+`C4` | `2,551,188,222` | `0` (EVEN) | `0` | `410,720,387` | Unresolved | `0` |
| `k` | `4` | `C3`+`C4` | `2,551,188,952` | `0` (EVEN) | `0` | `410,721,560` | Unresolved | `0` |
| `Q` | `2` | `C2` | `1,204,741,840` | `0` (EVEN) | `0` | `0` | `6,938,164,341` (ODD) | `0` |
| `q` | `8` | `C2` | `1,204,741,616` | `0` (EVEN) | `0` | `0` | `6,938,166,044` (EVEN) | `0` |
| `Kk` | `5` | `A1`+`C5` | `3,123,456,446` | `0` (EVEN) | `0` | `1,030,310,351` | Unresolved | `0` |
| `Qq` | `10` | `A2`+`C5` | `698,438,642` | `0` (EVEN) | `0` | `20` | `3,943,425,956` (EVEN) | `0` |
| `Kq` | `9` | `C1`+`C6` | `1,477,078,276` | `0` (EVEN) | `0` | `242,176,734` (incl. `52` `e8c8`) | `8,372,102,351` (ODD) | `0` |
| `Qk` | `6` | `C1`+`C6` | `1,477,078,098` | `0` (EVEN) | `0` | `242,177,261` (incl. `52` `e1c1`) | `8,372,099,975` (ODD) | `0` |
| **9-Clan Disjoint Sum** | **9/16** | **`C1`-`C15`** | **`16,367,085,537`** | **`1` (ODD)** | **`0`** | **`2,336,106,313`** (`HB1`: `1,514,664,366`; `HB2`: `821,441,947`) | *(partial)* | **`0`** |

*(Note: Individual `K`/`k`, `Q`/`q`, and `Kq`/`Qk` masks are exchanged in mirror pairs by `tau`; their mirror-union reachable parities are EVEN, while their individual `|U_c|` counts are exact effective-EP subtotals inside `V_leg`.)*

## Remaining 7 of 16 castling clans & known-core 16-clan atlas (`A07`)

Cold-audited consolidation in [`A07`](reports/phase3/a07_astra_v7_goe_h4h5_kqkq_audit.md) audited all `43,776` Regime II states (`V5`), all **`2,082,410`** distinct pocket candidates (`1,820,004` historical `V7` + `262,406` extended `H4/H5` pockets, `0` limited, `0` skipped), and the exact `H4/H5` cage patch across all 16 castling clans (`10,656` knight-underpromotion games `h1=N`/`a1=N` cutting `V5` `19,648 -> 13,264`; historical `V7` `1,820,004 -> 1,721,233`; exact `H4/H5` adding `+23,858,416` core + `+240,142` extended pockets).

The table below combines the **`9 / 16` EXACT CLOSED FULL CLANS** (`C1`-`C15`, `C15` `PASS`) with the `A07` known-core totals ([`a07_16clan_master_exact.tsv`](data/phase3/a07_16clan_master_exact.tsv)) for the **`7 / 16` remaining higher-mask clans** (`KQ`, `kq`, `KQk`, `KQq`, `Kkq`, `Qkq`, `KQkq`) whose exterior tails remain open in full-state `V_leg`:

| Mask | Rights | `A07` Known Core (`V4+V5+V6+V7+H4/H5`) | `A07` Expanded Core | Exact Full-Clan `\|U_c\|` (`C1`-`C15` `PASS`) | Full-Clan Status |
|---:|---|---:|---:|---:|---|
| `0` | `-` | `2,079,173,445` | `2,079,173,445` | **`2,079,173,445` (ODD)** | **EXACT CLOSED (`C7`-`C11`, `open = 0`, `0` unpaired checkmates)** |
| `1` | `K` | `2,550,596,723` | `2,550,596,723` | **`2,551,188,222` (EVEN)** | **EXACT CLOSED (`C3`+`C4`, `open = 0`, `0` unpaired checkmates)** |
| `2` | `Q` | `1,204,734,791` | `1,204,734,791` | **`1,204,741,840` (EVEN)** | **EXACT CLOSED (`C2`, `open = 0`, `0` unpaired checkmates)** |
| `3` | `KQ` | `1,048,796,372` | `1,048,796,372` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| `4` | `k` | `2,550,597,596` | `2,550,597,596` | **`2,551,188,952` (EVEN)** | **EXACT CLOSED (`C3`+`C4`, `open = 0`, `0` unpaired checkmates)** |
| `5` | `Kk` | `3,120,095,216` | `3,120,095,216` | **`3,123,456,446` (EVEN)** | **EXACT CLOSED (`A1`+`C5`, `open = 0`, `0` unpaired checkmates)** |
| `6` | `Qk` | `1,476,759,352` | `1,476,759,352` | **`1,477,078,098` (EVEN)** | **EXACT CLOSED (`C1`+`C6`, `open = 0`, `0` unpaired checkmates)** |
| `7` | `KQk` | `1,282,539,924` | `1,282,603,597` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| `8` | `q` | `1,204,734,564` | `1,204,734,564` | **`1,204,741,616` (EVEN)** | **EXACT CLOSED (`C2`, `open = 0`, `0` unpaired checkmates)** |
| `9` | `Kq` | `1,476,759,396` | `1,476,759,396` | **`1,477,078,276` (EVEN)** | **EXACT CLOSED (`C1`+`C6`, `open = 0`, `0` unpaired checkmates)** |
| `10` | `Qq` | `698,408,020` | `698,408,020` | **`698,438,642` (EVEN)** | **EXACT CLOSED (`A2`+`C5`, `open = 0`, `0` unpaired checkmates)** |
| `11` | `KQq` | `607,272,521` | `607,303,442` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| `12` | `kq` | `1,048,797,520` | `1,048,797,520` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| `13` | `Kkq` | `1,282,543,252` | `1,282,606,909` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| `14` | `Qkq` | `607,271,328` | `607,302,287` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| `15` | `KQkq` | `527,205,168` | `527,256,100` | *(exterior `[O]`)* | Core exact (`A07`), exterior `[O]` |
| **Total** | **All 16** | **`22,766,285,188` (EVEN)** | **`22,766,525,330` (EVEN)** | **`16,367,085,537` (9 closed)** | **Global all-16-clan `V_leg` parity `[O]`** |

*(In `A07`'s table, `Qq` Core `698,408,020` includes the `1,120` `V7` Fam1 active-EP states that `A02` accounts under exterior: `698,406,900 + 1,120 = 698,408,020`, matching digit-for-digit.)*

## Chess960 parity

Chess960 labels its starting arrays `SP0` through `SP959`. With rights intact, [`all_108_classS_chess960_even_parity`](lean-checkmate/Checkmate/Chess960Parity.lean#L2921) proves global zero-vampire even parity in Lean 4 for all **108 Class-S** starts via a 13-ply turn reversal. With castling disabled (`cr = 0`), [`A08`](reports/phase3/a08_astra_chess960_audit_and_expansion.md) completes a **`960/960` mixed-scope classification (`476` global `S_0` + `484` restricted cage `D(A)` = `884` EVEN / `76` ODD)** ([`a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv)):

| Group | Starts | Scope | Even | Odd | Evidence |
|---|---:|---|---:|---:|---|
| **`Class S_0`** | **476** | **`[T]` Global no-castling chess** | 476 | 0 | [`p2_13_verify_s0_476.cpp`](tracks/phase2/p2_13/p2_13_verify_s0_476.cpp) & `A08` §4 (`296/116/52/12` at lengths `13/17/21/25`) |
| `PURE-HOME` (`PH`) | 68 | `[T]`/`[C]` inside restricted cage `D(A)` (`[O]` globally) | 32 | 36 | [`pure_home_68_exact_results.csv`](tracks/phase2/p2_13/pure_home_68_exact_results.csv) (`1,506,810,340` sum) |
| `DEAD-ONLY` | 76 | `[T]`/`[C]` inside restricted cage `D(A)` (`[O]` globally) | 68 | 8 | Literal search (`12` overlaps; supersedes [`p2_13_dead_only_76.py`](tracks/phase2/p2_13/p2_13_dead_only_76.py)) |
| `seal` / `P1` / `P2` / `P3` | 340 | `[T]`/`[C]` inside restricted cage `D(A)` (`[O]` globally) | 308 | 32 | `94` literal searches + `246` verified transfers (`#518` = `2,079,173,445` odd, now globally closed by `C7`-`C11`) |
| **All 960 (Mixed Scope)** | **960** | **`476` global `S_0` + `484` restricted cage `D(A)`** | **884** | **76** | **`A08` §5; global maximality beyond `476` (+ `#518`) is `[O]`** |

* **Refutation of naive `J`-fixed-point rule (`[X]`):** On `16` arrays (`DEAD`: `406, 742`; `P1`: `37, 38, 53, 390, 758, 906, 918, 922`; `P2`: `54, 902`; `P3`: `55, 71, 882, 898`), the unmatched term `M = |S \ J(S)|` is odd, refuting `R = F (mod 2)`. `A08` §2 proves the exact corrected identity **`R = U_in = F + M (mod 2)` (`[T]`)**.
* **Global `(32, 16)` checkmate asymmetry (`[T]`):** Separately from position parity, [`#65` and `#891`](UNIVERSAL_WB_THEOREM.md#4-chess960) satisfy **`W = 45,402` vs `B = 45,418` inside the `4,872,008`-state rigid base, transferring an exact global difference `W - B = -16` to the full `(32, 16)` layer** (`W_layer = 45,402 + q`, `B_layer = 45,418 + q`, across board-only, `cr=0`-start, and full legal rules, whereas final-mask-zero gives `Delta = 0`, and the global sum over all material layers is separate). All **10/10** odd-total `(32, 16, KQkq)` starts (`#64/#895` `Delta = -23`; `#397/#760`, `#398/#756`, `#448/#703`, `#493/#568` `Delta = -3` each; [`p2_13_audit_64_332_all10.cpp`](tracks/phase2/p2_13/p2_13_audit_64_332_all10.cpp)) are certified across `263,625,535` exits with `104/104` dual residuals `python-chess` replayed.
